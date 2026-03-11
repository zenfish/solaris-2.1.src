/*
 * Copyright (c) 1983 Eric P. Allman
 * Copyright (c) 1988 Regents of the University of California.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms are permitted provided
 * that: (1) source distributions retain this entire copyright notice and
 * comment, and (2) distributions including binaries display the following
 * acknowledgement:  ``This product includes software developed by the
 * University of California, Berkeley and its contributors'' in the
 * documentation or other materials provided with the distribution and in
 * all advertising materials mentioning features or use of this software.
 * Neither the name of the University nor the names of its contributors may
 * be used to endorse or promote products derived from this software without
 * specific prior written permission.
 * THIS SOFTWARE IS PROVIDED ``AS IS'' AND WITHOUT ANY EXPRESS OR IMPLIED
 * WARRANTIES, INCLUDING, WITHOUT LIMITATION, THE IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.
 */

#include <pwd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <signal.h>
#include <errno.h>
#include "sendmail.h"
#include <sys/file.h>
#include "flock.h"
#include <string.h>
#include <fcntl.h>
#include <ndbm.h>

#include <rpcsvc/nis.h>
#include <rpcsvc/nislib.h>
#include <nsswitch.h>
#include "zns.h"

#include <rpcsvc/ypclnt.h>


static char *nisplusmatch();
static char *nispluslookup();
static char *yellowlookup();


/* Default ns_switch struct  for name service switch for sendmail */

#define	DEF_ACTION {1, 0, 0, 0}


static struct __nsw_lookup lkp2 =  { "nis", DEF_ACTION, NULL, NULL};
static struct __nsw_lookup lkp1 = { "nisplus", DEF_ACTION, NULL, &lkp2};
static struct __nsw_lookup lkp0 =  { "files", DEF_ACTION, NULL, &lkp1};
static struct __nsw_switchconfig sendmail_default = { 0, "sendmail", 3, &lkp0};

static struct __nsw_lookup *sendmail_nsw = NULL;


SCCSID(@(#)alias.c 1.27 91/01/25 SMI); /* from UCB 5.21 6/1/90 */

/*
**  ALIAS -- Compute aliases.
**
**	Scans the alias file for an alias for the given address.
**	If found, it arranges to deliver to the alias list instead.
**	Uses libdbm database if -DDBM.
**
**	Parameters:
**		a -- address to alias.
**		sendq -- a pointer to the head of the send queue
**			to put the aliases in.
**
**	Returns:
**		none
**
**	Side Effects:
**		Aliases found are expanded.
**
**	Notes:
**		If NoAlias (the "-n" flag) is set, no aliasing is
**			done.
**
**	Deficiencies:
**		It should complain about names that are aliased to
**			nothing.
*/


#ifdef NDBM
static DBM *aliasdb;
#define	DATUM datum
#endif

alias(a, sendq)
	register ADDRESS *a;
	ADDRESS **sendq;
{
	register char *p;
	extern char Arpa_TSyserr[];
	extern char *aliaslookup();
	struct __nsw_lookup *lk;
	int nserr;

	check_ns_domain();

# ifdef DEBUG
	if (tTd(27, 1))
		printf("alias(%s)\n", a->q_paddr);
# endif

	/* don't realias already aliased names */
	if (bitset(QDONTSEND, a->q_flags))
		return (1);

	CurEnv->e_to = a->q_paddr;

	/*
	**  Look up this name
	*/

	p = NULL;

	if (!NoAlias) {
		nserr = 0;
		for (lk = sendmail_nsw; !p && lk; lk = lk->next) {
			nserr = __NSW_UNAVAIL;
			if (strcmp(lk->service_name, "files") == 0)
				p = aliaslookup(&nserr, a->q_user);
			else if (strcmp(lk->service_name, "nisplus") == 0)
				p = nispluslookup(&nserr, a);
			else if (strcmp(lk->service_name, "nis") == 0)
				p = yellowlookup(&nserr, a);
			if (__NSW_ACTION(lk, nserr) == __NSW_RETURN)
				break;
		}

		if (nserr == __NSW_UNAVAIL) {
			message(Arpa_TSyserr,
			    "can't access alias via name service \"%s\"",
			    lk->service_name);
			return (0);
		}
	}

	if (p == NULL)
		return (1); /* have no alias */

	/*
	**  Match on Alias.
	**	Deliver to the target list.
	*/

# ifdef DEBUG
	if (tTd(27, 1))
		printf("%s (%s, %s) aliased to %s\n",
		    a->q_paddr, a->q_host, a->q_user, p);
# endif
	message(Arpa_Info, "aliased to %s", p);
	AliasLevel++;
	sendtolist(p, a, sendq);
	AliasLevel--;
	return (1); /* got an alias match */
}
/*
**  ALIASLOOKUP -- look up a name in the alias file.
**
**	Parameters:
**		name -- the name to look up.
**
**	Returns:
**		the value of name.
**		NULL if unknown.
**
**	Side Effects:
**		none.
**
**	Warnings:
**		The return value will be trashed across calls.
*/

char *
aliaslookup(nserr, name)
	int *nserr;
	char *name;
{
# ifdef NDBM
	DATUM rhs, lhs;

	if (aliasdb == NULL) {
		*nserr = __NSW_UNAVAIL;
		return (NULL);
	}
	/* create a key for fetch */
	lhs.dptr = name;
	lhs.dsize = strlen(name) + 1;
	rhs = dbm_fetch(aliasdb, lhs);
	if (rhs.dptr)
		*nserr = __NSW_SUCCESS;
	else
		*nserr = __NSW_NOTFOUND;
	return (rhs.dptr);
# else NDBM
	register STAB *s;

	s = stab(name, ST_ALIAS, ST_FIND);
	if (s == NULL)
		return (NULL);
	return (s->s_alias);
# endif NDBM
}


static char *ypDomain = NULL;
static char *nisDomain = NULL;


/*
 * CHECK_NS_DOMAIN -- check to see if the default nis or nis+ domain has been
 *			set.  Set it to the default if it hasn't been set.
 *
 *	Side Effects:
 *		May set the variables ypDomain and nisDomain.
 */
check_ns_domain()
{
	static int ns_checked = FALSE;
	enum __nsw_parse_err pserr;
	static struct __nsw_switchconfig *nsw_conf = NULL;

	if (ns_checked)
		return;
	if ((nsw_conf = __nsw_getconfig(__NSW_MAIL_ALIASES_DB, &pserr)) == NULL)
		nsw_conf = &sendmail_default;
	sendmail_nsw = nsw_conf->lookups;

	if (ypDomain == NULL)
		yp_get_default_domain(&ypDomain);
	if (nisDomain == NULL)
		nisDomain = nis_local_directory();
	ns_checked = TRUE;
	return;
}

char  *macvalue();
/*
**  NAME_SERVICE_MATCH --look up any token in the Network Information Services.
**			or nis+
**
**	Parameters:
**		string - string to look up
**		mac - macro to use as name of map
**
**	Returns:
**		True if the value was found in the database
**
**	Side Effects:
**		If token is found, enter into cache.
**		Note the careful copying of the string, converting it
**		to lower case before doing the NIS lookup, and then converting
**		it back to original case in the symbol table.
**
**	Warnings:
**		Will hang forever if no name server responds
*/



name_service_match(string, mac)
char *string;
char mac;
{
	int insize, outsize;
	register STAB *s;
	char *mapname, *result, *lowered;

	struct __nsw_lookup *lk;

	if (mac == 'y')
	{
		/*
		 * handle the special host name mapping macro.
		 */
		struct hostinfo *h, *lookuphost();

		h = lookuphost(string);
		errno = 0;
		return (h->h_exists &&
			(h->h_down == 0 || h->h_errno != ENAMESER));
	}
	mapname = macvalue(mac, CurEnv);
	if (mapname == NULL) return (FALSE);
	lowered = newstr(string);
	makelower(lowered);
	s = stab(lowered, ST_YP, ST_FIND);
	if (s != NULL) {
		if (bitnset(mac, s->s_value.sv_bitmap2.positive)) {
			free(lowered);
			return (TRUE);
		}
		if (bitnset(mac, s->s_value.sv_bitmap2.negative)) {
			free(lowered);
			return (FALSE);
		}
	} else s = stab(lowered, ST_YP, ST_ENTER);
	insize = strlen(lowered);
	check_ns_domain();

	for (lk = sendmail_nsw; lk; lk = lk->next) {
		int nserr;
		nserr = __NSW_UNAVAIL;
		if (strcmp(lk->service_name, "nisplus") == 0 &&
		    nisDomain != NULL) {
			result = nisplusmatch(&nserr, lowered, mapname,
					    nisDomain);
			if (result != NULL)  {
# ifdef DEBUG
				if (tTd(27, 1))
					printf("NIS+ found %s value for %s\n",
					    result, lowered);
# endif DEBUG
				setbitn(mac, s->s_value.sv_bitmap2.positive);
				free(result);
				return (TRUE);
			}
		}

		if (strcmp(lk->service_name, "nis") == 0 && ypDomain != NULL) {

# ifdef DEBUG
			if (tTd(27, 1))
				printf("NIS lookup of %s in map %s\n",
				    lowered, mapname);
# endif DEBUG
			if (!(yp_match(ypDomain, mapname, lowered,
					insize, &result, &outsize) &&
			    yp_match(ypDomain, mapname, lowered,
					insize+1,  &result, &outsize))) {
# ifdef DEBUG
				if (tTd(27, 1))
					printf("NIS found %s value for %s\n",
					    result, lowered);
# endif DEBUG
				setbitn(mac, s->s_value.sv_bitmap2.positive);
				free(result);
				return (TRUE);
			}
		}
		if (__NSW_ACTION(lk, nserr) == __NSW_RETURN)
			break;
	}

	setbitn(mac, s->s_value.sv_bitmap2.negative);
	errno = 0;
	return (FALSE);
}

/*
** MAPUSERNAME -- look up a string in the NIS with replacement
**
**	Parameters:
**		map -- name of the NIS map to use
**		buf -- input buffer
**		bufsize -- size of input buffer
**
**	Side Effects:
**		changes buffer to be its value in the map
*/
mapusername(map, buf, bufsize)
    char *map, *buf;
    int bufsize;
{
	int insize, outsize;
	char *result, *lowered;
	struct __nsw_lookup *lk;

	check_ns_domain();

	lowered = newstr(buf);
	makelower(lowered);
	insize = strlen(lowered);

	for (lk = sendmail_nsw; lk; lk = lk->next) {
		int nserr;
		nserr = __NSW_UNAVAIL;
		if (strcmp(lk->service_name, "nisplus") == 0 &&
		    nisDomain != NULL) {

			result = nisplusmatch(&nserr, lowered, map, nisDomain);
			if (result != NULL)  {
				outsize = strlen(result);
				free(lowered);
				if (outsize >= bufsize)
					outsize = bufsize - 1;
				strncpy(buf, result, outsize);
				buf[outsize] = '\0';
				return;
			}
		}


		if (strcmp(lk->service_name, "nis") == 0 &&
		    ypDomain != NULL) {

			if (!(yp_match(ypDomain, map, lowered, insize,
					&result, &outsize) &&
				yp_match(ypDomain, map, lowered, insize+1,
					    &result, &outsize)))
			{
# ifdef DEBUG
				if (tTd(27, 1))
					printf("NIS found %s value for %s\n",
					    result, buf);
# endif DEBUG
				free(lowered);
				if (outsize >= bufsize) outsize = bufsize - 1;
				strncpy(buf, result, outsize);
				buf[outsize] = '\0';
			}
		}
		if (__NSW_ACTION(lk, nserr) == __NSW_RETURN)
			break;
	}
	errno = 0;
	free(lowered);
	return;
}

extern char *NISplusAliasMap;

#define	REVERSE_LOOKUP "REVERSE."

/*
 * NISPLUSMATCH -- match a name in the nis map "map"
 *		do a special case for the map named "mail.byaddr"
 *		and make the search backwards if the map begins
 *		with the string "REVERSE."
 */

static char *
nisplusmatch(nserr, name, map, domain)
	int *nserr;
	char *name;
	char *map;
	char *domain;
{
	nis_result *nis_res;
	char mapbuf[NIS_MAXNAMELEN];
	int col = ALIAS_COL;
	char *res;

	if (!check_table(map, domain)) {
		*nserr = __NSW_UNAVAIL;
		return (NULL);
	}

	if (strcmp(map, "mail.byaddr") == 0) {
		sprintf(mapbuf, "%s%s", REVERSE_LOOKUP,
			NISplusAliasMap ? NISplusAliasMap : "");
		map = mapbuf;
	}

	if (strncmp(map, REVERSE_LOOKUP, strlen(REVERSE_LOOKUP)) == 0) {
		map = map + strlen(REVERSE_LOOKUP);
		col = EXPANSION_COL;
	}

	nis_res = nis_mailias_match(name, map, domain, col);
	if (nis_res->status == NIS_SUCCESS) {
		*nserr = __NSW_SUCCESS;
		if (col == EXPANSION_COL) {
			res = (strdup(ALIAS(NIS_RES_OBJECT(nis_res))));
		}
		else
			res = (strdup(EXPN(NIS_RES_OBJECT(nis_res))));
	} else {
		/* XXX do we need to map NIS_S_NOTFOUND to NSW_NOTFOUND ??? */
		if (nis_res->status == NIS_NOTFOUND)
			*nserr = __NSW_NOTFOUND;
		else	*nserr = __NSW_UNAVAIL;
		res = NULL;
	}
	nis_freeresult(nis_res);
	return (res);
}


/*
**   NISPLUSLOOKUP -- look up a name in the NIS plus aliases database.
**
**	Parameters:
**		a -- the address to look up.
**
**	Returns:
**		the value of name.
**		NULL if unknown.
**
**	Side Effects:
**
**	Warnings:
**		The return value will be trashed across calls.
*/

char *
nispluslookup(nserr, a)
	int *nserr;
	register ADDRESS *a;
{
	char *result;
	extern char *NISplusAliasMap;

		/*
		 * if we did not find a local alias, then
		 * try a remote alias through NIS+.
		 */
	if (NISplusAliasMap == NULL || *NISplusAliasMap == '\0') {
		*nserr = __NSW_UNAVAIL;
		return (NULL);
	}

	check_ns_domain();
	if (nisDomain == NULL) {
		*nserr = __NSW_UNAVAIL;
		return (NULL);
	}
# ifdef DEBUG
		    if (tTd(27, 1))
			printf("NIS domain is %s\n", nisDomain);
# endif DEBUG
	if (bitset(QWASLOCAL, a->q_flags)) {
		*nserr = __NSW_SUCCESS;
		return (NULL);
	}

	result = nisplusmatch(nserr, a->q_user, NISplusAliasMap, nisDomain);

	if (result == NULL || result[0] == '\0') {
		errno = 0;
		return (NULL);
	}

# ifdef DEBUG
	if (tTd(27, 1))
		printf("%s maps to %s\n", a->q_user, result);
# endif DEBUG
	a->q_flags |= QDOMAIN;
	return (result);
}


/*
**  YELLOWLOOKUP -- look up a name in the NIS.
**
**	Parameters:
**		a -- the address to look up.
**
**	Returns:
**		the value of name.
**		NULL if unknown.
**
**	Side Effects:
**		sets
**
**	Warnings:
**		The return value will be trashed across calls.
*/

static char *
yellowlookup(nserr, a)
	int *nserr;
	register ADDRESS *a;
{
	char *result;
	int insize, outsize;
	int rc;
	extern char *AliasMap;

		/*
		 * if we did not find a local alias, then
		 * try a remote alias through NIS.
		 */
	if (AliasMap == NULL || *AliasMap == '\0') {
		*nserr = __NSW_UNAVAIL;
		return (NULL);
	}

	check_ns_domain();

	if (ypDomain == NULL) {
		*nserr = __NSW_UNAVAIL;
		return (NULL);
	}
# ifdef DEBUG
		    if (tTd(27, 1))
			printf("NIS domain is %s\n", ypDomain);
# endif DEBUG

	if (bitset(QWASLOCAL, a->q_flags)) {
		*nserr = __NSW_SUCCESS;
		return (NULL);
	}
	insize = strlen(a->q_user) + 1;
	rc = yp_match(ypDomain, AliasMap, a->q_user, insize, &result, &outsize);
	if (rc == YPERR_KEY) { /* try again with insize - 1 */
		rc = yp_match(ypDomain, AliasMap, a->q_user, insize - 1,
		    &result, &outsize);
	}
	if (rc != 0) { /* lookup failed, map out error code */
		errno = 0;
		if (rc == YPERR_KEY)
			*nserr = __NSW_NOTFOUND;
		else	*nserr = __NSW_UNAVAIL;
		return (NULL);
	}

# ifdef DEBUG
	if (tTd(27, 1))
		printf("%s maps to %s\n", a->q_user, result);
# endif DEBUG
	a->q_flags |= QDOMAIN;

	*nserr = __NSW_SUCCESS;
	return (result);
}
/*
**  INITALIASES -- initialize for aliasing
**
**	Very different depending on whether we are running DBM or not.
**
**	Parameters:
**		aliasfile -- location of aliases.
**		init -- if set and if DBM, initialize the DBM files.
**
**	Returns:
**		none.
**
**	Side Effects:
**		initializes aliases:
**		if DBM:  opens the database.
**		if ~DBM: reads the aliases into the symbol table.
*/

# define DBMMODE	0644

initaliases(aliasfile, init)
	char *aliasfile;
	bool init;
{
#ifdef NDBM
	int atcnt;
	time_t modtime;
	bool automatic = FALSE;
	char buf[MAXNAME];
#endif NDBM
	struct stat stb;
	static bool initialized = FALSE;

	if (initialized)
		return;
	initialized = TRUE;

	if (aliasfile == NULL || stat(aliasfile, &stb) < 0)
	{
		if (aliasfile != NULL && init)
			syserr("Cannot open %s", aliasfile);
		NoAlias = TRUE;
		errno = 0;
		return;
	}

# ifdef NDBM
	/*
	**  Check to see that the alias file is complete.
	**	If not, we will assume that someone died, and it is up
	**	to us to rebuild it.
	*/

	if (!init)
		aliasdb = dbm_open(aliasfile, O_RDWR, DBMMODE);
	atcnt = SafeAlias * 2;
	if (atcnt > 0)
	{
		while (!init && atcnt-- >= 0 && aliaslookup("@") == NULL)
		{
			/*
			**  Reinitialize alias file in case the new
			**  one is mv'ed in instead of cp'ed in.
			**
			**	Only works with new DBM -- old one will
			**	just consume file descriptors forever.
			**	If you have a dbmclose() it can be
			**	added before the sleep(30).
			*/
			dbm_close(aliasdb);
			sleep(30);
# ifdef NDBM
			aliasdb = dbm_open(aliasfile, O_RDWR, DBMMODE);
# endif NDBM
		}
	}
	else
		atcnt = 1;

	/*
	**  See if the DBM version of the file is out of date with
	**  the text version.  If so, go into 'init' mode automatically.
	**	This only happens if our effective userid owns the DBM
	**	version or if the mode of the database is 666 -- this
	**	is an attempt to avoid protection problems.  Note the
	**	unpalatable hack to see if the stat succeeded.
	*/

	modtime = stb.st_mtime;
	(void) strcpy(buf, aliasfile);
	(void) strcat(buf, ".pag");
	stb.st_ino = 0;
	if (!init && (stat(buf, &stb) < 0 ||
		stb.st_mtime < modtime ||
		atcnt < 0))
	{
		errno = 0;
		if (AutoRebuild &&
		    ((stb.st_mode & 0777) == 0666 || stb.st_uid == geteuid()))
		{
			init = TRUE;
			automatic = TRUE;
			message(Arpa_Info, "rebuilding alias database");
#ifdef LOG
			if (LogLevel >= 7)
				syslog(LOG_INFO, "rebuilding alias database");
#endif LOG
		}
		else
		{
#ifdef LOG
			if (LogLevel >= 7)
				syslog(LOG_INFO, "alias database out of date");
#endif LOG
			message(Arpa_Info,
			    "Warning: alias database out of date");
		}
	}


	/*
	**  If necessary, load the DBM file.
	**	If running without DBM, load the symbol table.
	*/

	if (init)
	{
#ifdef LOG
		if (LogLevel >= 6)
		{
			extern char *username();

			syslog(LOG_NOTICE, "alias database %srebuilt by %s",
				automatic ? "auto" : "", username());
		}
#endif LOG
		readaliases(aliasfile, TRUE, modtime);
	}
# else NDBM
	readaliases(aliasfile, init, modtime);
# endif NDBM
}
/*
**  READALIASES -- read and process the alias file.
**
**	This routine implements the part of initaliases that occurs
**	when we are not going to use the DBM stuff.
**
**	Parameters:
**		aliasfile -- the pathname of the alias file master.
**		init -- if set, initialize the DBM stuff.
**
**	Returns:
**		none.
**
**	Side Effects:
**		Reads aliasfile into the symbol table.
**		Optionally, builds the .dir & .pag files.
*/

static
readaliases(aliasfile, init, modtime)
	char *aliasfile;
	bool init;
	time_t modtime;
{
	register char *p;
	char *rhs;
	bool skipping;
	int naliases, bytes, longest;
	FILE *af;
	void (*oldsigint)();
	ADDRESS al, bl;
	register STAB *s;
	char line[BUFSIZ];

	if ((af = fopen(aliasfile, "r+")) == NULL)
	{
# ifdef DEBUG
		if (tTd(27, 1))
			printf("Can't open %s\n", aliasfile);
# endif
		errno = 0;
		NoAlias++;
		return;
	}

# ifdef NDBM
#ifdef FLOCK
	/* see if someone else is rebuilding the alias file already */
	if (sflock(fileno(af), LOCK_EX | LOCK_NB) < 0 && errno == EWOULDBLOCK)
	{
		/* yes, they are -- wait until done and then return */
		message(Arpa_Info, "Alias file is already being rebuilt");
		if (OpMode != MD_INITALIAS)
		{
			/* wait for other rebuild to complete */
			(void) sflock(fileno(af), LOCK_EX);
		}
		(void) fclose(af);
		errno = 0;
		return;
	}
#endif
# endif NDBM

	/*
	**  If initializing, create the new DBM files, then reopen them
	**  in case they did not previously exist.
	*/

	if (init)
	{
		oldsigint = signal(SIGINT, SIG_IGN);
		(void) strcpy(line, aliasfile);
		(void) strcat(line, ".dir");
		if (close(creat(line, DBMMODE)) < 0)
		{
			syserr("cannot make %s", line);
			(void) signal(SIGINT, oldsigint);
			return;
		}
		(void) strcpy(line, aliasfile);
		(void) strcat(line, ".pag");
		if (close(creat(line, DBMMODE)) < 0)
		{
			syserr("cannot make %s", line);
			(void) signal(SIGINT, oldsigint);
			return;
		}
		if ((aliasdb = dbm_open(aliasfile, O_RDWR, DBMMODE)) == NULL)
		{
			syserr("cannot open database %s", aliasfile);
			(void) signal(SIGINT, oldsigint);
			return;
		}

	}

	/*
	**  Read and interpret lines
	*/

	FileName = aliasfile;
	LineNumber = 0;
	naliases = bytes = longest = 0;
	skipping = FALSE;
	while (fgets(line, sizeof (line), af) != NULL)
	{
		int lhssize, rhssize;

		LineNumber++;
		p = strchr(line, '\n');
		if (p != NULL)
			*p = '\0';
		switch (line[0])
		{
		    case '#':
		    case '\0':
			skipping = FALSE;
			continue;

		    case ' ':
		    case '\t':
			if (!skipping)
				syserr(
				"Non-continuation line starts with space");
			skipping = TRUE;
			continue;
		}
		skipping = FALSE;

		/*
		**  Process the LHS
		**	Find the final colon, and parse the address.
		**	It should resolve to a local name -- this will
		**	be checked later (we want to optionally do
		**	parsing of the RHS first to maximize error
		**	detection).
		*/

		for (p = line; *p != '\0' && *p != ':' && *p != '\n'; p++)
			continue;
		if (*p++ != ':')
		{
			syserr("missing colon");
			continue;
		}
		if (parseaddr(line, &al, 0, ':') == NULL)
		{
			syserr("illegal alias name");
			continue;
		}
		loweraddr(&al);

		/*
		**  Process the RHS.
		**	'al' is the internal form of the LHS address.
		**	'p' points to the text of the RHS.
		*/

		rhs = p;
		for (;;)
		{
			register char c;

			if (init && CheckAliases)
			{
				/* do parsing & compression of addresses */
				while (*p != '\0')
				{
					extern char *DelimChar;

					while (isspace(*p) || *p == ',')
						p++;
					if (*p == '\0')
						break;
					if (parseaddr(p, &bl, -1, ',') == NULL)
						usrerr("%s... bad address", p);
					p = DelimChar;
				}
			}
			else
			{
				p = &p[strlen(p)];
				if (p[-1] == '\n')
					*--p = '\0';
			}

			/* see if there should be a continuation line */
			c = fgetc(af);
			if (!feof(af))
				(void) ungetc(c, af);
			if (c != ' ' && c != '\t')
				break;

			/* read continuation line */
			if (fgets(p, sizeof (line) - (p - line), af) == NULL)
				break;
			LineNumber++;
		}
		if (al.q_mailer != LocalMailer)
		{
			syserr("cannot alias non-local names");
			continue;
		}

		/*
		**  Insert alias into symbol table or DBM file
		*/

		lhssize = strlen(al.q_user) + 1;
		rhssize = strlen(rhs) + 1;

# ifdef NDBM
		if (init)
		{
			DATUM key, content;

			key.dsize = lhssize;
			key.dptr = al.q_user;
			content.dsize = rhssize;
			content.dptr = rhs;
			dbm_store(aliasdb, key, content, DBM_REPLACE);
			free(al.q_user);
			al.q_user = NULL;
		}
		else
# endif NDBM
		{
			s = stab(al.q_user, ST_ALIAS, ST_ENTER);
			s->s_alias = newstr(rhs);
		}

		/* statistics */
		naliases++;
		bytes += lhssize + rhssize;
		if (rhssize > longest)
			longest = rhssize;
	}

# ifdef NDBM
	if (init)
	{
		/* add the distinquished alias "@" */
		DATUM key, value;
		char last_modified[16];

		/*
		 * Add the special NIS entries. We can do this
		 * without harm even if this host is not itself a NIS
		 * server.
		 */
		key.dptr = "YP_LAST_MODIFIED";
		key.dsize = strlen(key.dptr);
		sprintf(last_modified, "%10.10d", modtime);
		value.dptr = last_modified;
		value.dsize = strlen(value.dptr);
		dbm_store(aliasdb, key, value, DBM_REPLACE);

		key.dptr = "YP_MASTER_NAME";
		key.dsize = strlen(key.dptr);
		value.dptr = macvalue('w', CurEnv);
		value.dsize = strlen(value.dptr);
		dbm_store(aliasdb, key, value, DBM_REPLACE);

		key.dsize = 2;
		key.dptr = "@";
		dbm_store(aliasdb, key, key, DBM_REPLACE);

		/* restore the old signal */
		(void) signal(SIGINT, oldsigint);
	}
# endif NDBM

	/* closing the alias file drops the lock */
	(void) fclose(af);
	CurEnv->e_to = NULL;
	FileName = NULL;
	message(Arpa_Info, "%d aliases, longest %d bytes, %d bytes total",
			naliases, longest, bytes);
# ifdef LOG
	if (LogLevel >= 8)
		syslog(LOG_INFO, "%d aliases, longest %d bytes, %d bytes total",
			naliases, longest, bytes);
# endif LOG
}
/*
**  FORWARD -- Try to forward mail
**
**	This is similar but not identical to aliasing.
**
**	Parameters:
**		user -- the name of the user who's mail we would like
**			to forward to.  It must have been verified --
**			i.e., the q_home field must have been filled
**			in.
**		sendq -- a pointer to the head of the send queue to
**			put this user's aliases in.
**
**	Returns:
**		none.
**
**	Side Effects:
**		New names are added to send queues.
*/

forward(user, sendq)
	ADDRESS *user;
	ADDRESS **sendq;
{
	char buf[MAXPATHLEN];
	extern bool safefile();

# ifdef DEBUG
	if (tTd(27, 1))
		printf("forward(%s)\n", user->q_paddr);
# endif DEBUG

	if (user->q_mailer != LocalMailer || bitset(QBADADDR, user->q_flags))
		return;
# ifdef DEBUG
	if (user->q_home == NULL)
		syserr("forward: no home");
# endif DEBUG

	/* good address -- look for .forward file in home */
	define('z', user->q_home, CurEnv);
	expand("\001z/.forward", buf, &buf[sizeof (buf) - 1], CurEnv);
	if (!safefile(buf, user->q_uid, S_IREAD))
		return;

	/* we do have an address to forward to -- do it */
	include(buf, "forwarding", user, sendq);
}
