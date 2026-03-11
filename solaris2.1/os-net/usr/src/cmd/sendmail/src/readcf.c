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

#include "sendmail.h"
#include <rpcsvc/nis.h>
#include <rpcsvc/nislib.h>

SCCSID(@(#)readcf.c 1.26 91/01/25 SMI); /* from UCB 5.21 6/1/90 */


/*
**  READCF -- read control file.
**
**	This routine reads the control file and builds the internal
**	form.
**
**	The file is formatted as a sequence of lines, each taken
**	atomically.  The first character of each line describes how
**	the line is to be interpreted.  The lines are:
**		Dxval		Define macro x to have value val.
**		Cxword		Put word into class x.
**		Fxfile [fmt]	Read file for lines to put into
**				class x.  Use scanf string 'fmt'
**				or "%s" if not present.  Fmt should
**				only produce one string-valued result.
**		Fx|cmd		Read standard output of cmd for lines
**				to put into
**				class x.  1st word on line goes in.
**		Hname: value	Define header with field-name 'name'
**				and value as specified; this will be
**				macro expanded immediately before
**				use.
**		Sn		Use rewriting set n.
**		Rlhs rhs	Rewrite addresses that match lhs to
**				be rhs.
**		Mname, arg = val, ...
**				Define mailer.  name = internal name,
**				rest are keyword arguments.
**		Oxvalue		Set option x to value.
**		Pname = value	Set precedence name to value.
**		Tname		Declare trusted users
**
**
**	Parameters:
**		cfname -- control file name.
**
**	Returns:
**		none.
**
**	Side Effects:
**		Builds several internal tables.
*/

#define	NUM_OF_L_ARG	1 /* number of "L" lookup argument */

readcf(cfname)
	char *cfname;
{
	FILE *cf;
	int ruleset = 0;
	char *q;
	char **pv;
	struct rewrite *rwp = NULL;
	char buf[MAXLINE];
	register char *p;
	extern char **prescan();
	extern char **copyplist();
	extern char *next_word();
	char exbuf[MAXLINE];
	char pvpbuf[PSBUFSIZE];
	extern char *fgetfolded();
	extern char *munchstring();

	cf = fopen(cfname, "r");
	if (cf == NULL)
	{
		extern char *ConfFile2;
		/*
		 * For Sun's disk reorg, try the old file location if the new
		 * file location is not found.
		 */
		cfname = ConfFile2;
		cf = fopen(cfname, "r");
		if (cf == NULL)
		{
			syserr("cannot open %s", cfname);
			exit(EX_OSFILE);
		}
	}

	FileName = cfname;
	LineNumber = 0;
	while (fgetfolded(buf, sizeof (buf), cf) != NULL)
	{
		/* map $ into \001 (ASCII SOH) for macro expansion */
		for (p = buf; *p != '\0'; p++)
		{
			if (*p != '$')
				continue;

			if (p[1] == '$')
			{
				/* actual dollar sign.... */
				(void) strcpy(p, p + 1);
				continue;
			}

			/* convert to macro expansion character */
			*p = '\001';
		}

		/* interpret this line */
		switch (buf[0])
		{
		    case '\0':
		    case '#':		/* comment */
			break;

		    case 'R':		/* rewriting rule */
			for (p = &buf[1]; *p != '\0' && *p != '\t'; p++)
				continue;

			if (*p == '\0')
			{
				syserr("invalid rewrite line \"%s\"", buf);
				break;
			}

			/* allocate space for the rule header */
			if (rwp == NULL)
			{
				RewriteRules[ruleset] = rwp =
				    (struct rewrite *) xalloc(sizeof (*rwp));
			}
			else
			{
				rwp->r_next =
				    (struct rewrite *) xalloc(sizeof (*rwp));
				rwp = rwp->r_next;
			}
			rwp->r_next = NULL;

			/* expand and save the LHS */
			*p = '\0';
			expand(&buf[1], exbuf, &exbuf[sizeof (exbuf)], CurEnv);
			rwp->r_lhs = prescan(exbuf, '\t', pvpbuf);
			if (rwp->r_lhs != NULL)
				rwp->r_lhs = copyplist(rwp->r_lhs, TRUE);

			/* expand and save the RHS */
			while (*++p == '\t')
				continue;
			q = p;
			while (*p != '\0' && *p != '\t')
				p++;
			*p = '\0';
			expand(q, exbuf, &exbuf[sizeof (exbuf)], CurEnv);
			rwp->r_rhs = prescan(exbuf, '\t', pvpbuf);
			if (rwp->r_rhs != NULL)
				rwp->r_rhs = copyplist(rwp->r_rhs, TRUE);
			break;

		    case 'S':		/* select rewriting set */
			ruleset = atoi(&buf[1]);
			if (ruleset >= MAXRWSETS || ruleset < 0)
			{
				syserr("bad ruleset %d (%d max)",
				    ruleset, MAXRWSETS);
				ruleset = 0;
			}
			rwp = NULL;
			break;

		    case 'D':		/* macro definition */
			define(buf[1], newstr(munchstring(&buf[2])), CurEnv);
			break;

		    case 'H':		/* required header line */
			(void) chompheader(&buf[1], TRUE);
			break;

		    case 'F':		/* word class from file */
			/*
			 * this option should be phased out in favoure of
			 * the 'G' command which consult /etc/nsswitch.conf
			 * It is current only suppoted for backward
			 * compatibility.
			 */

			/*
			 * GNU replaced the "scanf string" feature with
			 * a "read class from shell cmd" feature.
			 * It might be more general, but we also
			 * need backward compatibility,
			 */
			fileclass(buf[1], &buf[2]);
			break;

		    case 'C':		/* word class */
			/* scan the list of words and set class for all */
			if (buf[1] != '\0') {
				char *word;

				p = next_word(&buf[2], &word);
				while (*word) {
					setclass(buf[1], word);
					p = next_word(p, &word);
				}
			}
			break;

		    case 'L':		/* lookup macro */
		    case 'G':		/* lookup class */
			if (buf[1] != '\0')
			{
				char answer[MAXFIELD];
				char *search_key;
				char *word;

				next_word(&buf[2], &search_key);
				if (lookup_data(search_key, answer,
				    MAXFIELD))  {
				/*
					XXX fail silently for now
					syslog(LOG_CRIT,
					    "can't Lookup \"%s\"", search_key);
				*/

					break;
				}

				if (buf[0] ==  'L')
					define(buf[1],
					    newstr(munchstring(answer)),
					    CurEnv);
				else { /* i.e buf[0] == 'G' */

					p = next_word(answer, &word);
					while (*word) {
						setclass(buf[1], word);
						p = next_word(p, &word);
					}
				}

			}
			break;

		    case 'M':		/* define mailer */
			makemailer(&buf[1]);
			break;

		    case 'O':		/* set option */
			setoption(buf[1], &buf[2], TRUE, FALSE);
			break;

		    case 'P':		/* set precedence */
			if (NumPriorities >= MAXPRIORITIES)
			{
				toomany('P', MAXPRIORITIES);
				break;
			}
			for (p = &buf[1];
				*p != '\0' && *p != '=' && *p != '\t'; p++)
				continue;
			if (*p == '\0')
				goto badline;
			*p = '\0';
			Priorities[NumPriorities].pri_name = newstr(&buf[1]);
			Priorities[NumPriorities].pri_val = atoi(++p);
			NumPriorities++;
			break;

		    case 'T':		/* trusted user(s) */
			p = &buf[1];
			while (*p != '\0')
			{
				while (isspace(*p))
					p++;
				q = p;
				while (*p != '\0' && !isspace(*p))
					p++;
				if (*p != '\0')
					*p++ = '\0';
				if (*q == '\0')
					continue;
				for (pv = TrustedUsers; *pv != NULL; pv++)
					continue;
				if (pv >= &TrustedUsers[MAXTRUST])
				{
					toomany('T', MAXTRUST);
					break;
				}
				*pv = newstr(q);
			}
			break;

		    default:
		    badline:
			syserr("unknown control line \"%s\"", buf);
		}
	}
	FileName = NULL;
}
/*
**  TOOMANY -- signal too many of some option
**
**	Parameters:
**		id -- the id of the error line
**		maxcnt -- the maximum possible values
**
**	Returns:
**		none.
**
**	Side Effects:
**		gives a syserr.
*/

toomany(id, maxcnt)
	char id;
	int maxcnt;
{
	syserr("too many %c lines, %d max", id, maxcnt);
}
/*
**  FILECLASS -- read members of a class from a file
**
**	Parameters:
**		class -- class to define.
**		filename -- name of file to read.  If it begins with
**			    '|', a pipe from that command is read instead.
**
**	Returns:
**		none
**
**	Side Effects:
**		puts the first word of each line in file filename (or each
**			line of output from program 'filename') into
**			the named class.
*/

fileclass(class, filename)
	int class;
	char *filename;
{
	register FILE *f;
	char *fmt;
	register char *p;
	char buf[MAXLINE];

	/*
	 * remove leading and trailing spaces and tabs
	 */
	for (p = filename; *p != '\0' && isspace(*p); p++)
		continue;
	for (filename = p; *p != '\0'; p++)
		continue;
	for (p--; isspace(*p) && p != filename; p--)
		*p = '\0';

	fmt = "%s";
	if ('|' == filename[0]) {
		/*
		 * if reading from a program, use entire line including
		 * arguments as command, and always use default format.
		 */
		f = popen(&filename[1], "r");
	} else {
		/*
		 * reading from a file, treat the optional argument as
		 * a scanf format string as in BSD.
		 */
		for (p = filename; *p != '\0' && !isspace(*p); p++)
			continue;
		if (*p != '\0') {
			*p = '\0';
			while (isspace(*++p))
				continue;
			fmt = p;
		}
		f = fopen(filename, "r");
	}
	if (f == NULL)
	{
		syserr("cannot open %s", filename);
		return;
	}

	while (fgets(buf, sizeof (buf), f) != NULL)
	{
		register STAB *s;
# ifdef SCANF
		char wordbuf[MAXNAME+1];

		if (sscanf(buf, fmt, wordbuf) != 1)
			continue;
		p = wordbuf;
# else SCANF
		p = buf;
# endif SCANF

		/*
		**  Break up the match into words.
		*/

		while (*p != '\0')
		{
			register char *q;

			/* strip leading spaces */
			while (isspace(*p))
				p++;
			if (*p == '\0')
				break;

			/* find the end of the word */
			q = p;
			while (*p != '\0' && !isspace(*p))
				p++;
			if (*p != '\0')
				*p++ = '\0';

			/* enter the word in the symbol table */
			s = stab(q, ST_CLASS, ST_ENTER);
			setbitn(class, s->s_class);
			continue;
		}
	}

	if ('|' == filename[0]) {
		(void) pclose(f);
	} else {
		(void) fclose(f);
	}
}
/*
**  MAKEMAILER -- define a new mailer.
**
**	Parameters:
**		line -- description of mailer.  This is in labeled
**			fields.  The fields are:
**			   P -- the path to the mailer
**			   F -- the flags associated with the mailer
**			   A -- the argv for this mailer
**			   S -- the sender rewriting set
**			   R -- the recipient rewriting set
**			   E -- the eol string
**			The first word is the canonical name of the mailer.
**
**	Returns:
**		none.
**
**	Side Effects:
**		enters the mailer into the mailer table.
*/

makemailer(line)
	char *line;
{
	register char *p;
	register struct mailer *m;
	register STAB *s;
	int i;
	char fcode;
	extern int NextMailer;
	extern char **makeargv();
	extern char *munchstring();
	extern char *DelimChar;
	extern long atol();

	/* allocate a mailer and set up defaults */
	m = (struct mailer *) xalloc(sizeof (*m));

	memset((char *) m, 0, sizeof (*m));

	m->m_mno = NextMailer;
	m->m_argvsize = 10000;

	/* collect the mailer name */
	for (p = line; *p != '\0' && *p != ',' && !isspace(*p); p++)
		continue;
	if (*p != '\0')
		*p++ = '\0';
	m->m_name = newstr(line);

	/* now scan through and assign info from the fields */
	while (*p != '\0')
	{
		while (*p != '\0' && (*p == ',' || isspace(*p)))
			p++;

		/* p now points to field code */
		fcode = *p;
		while (*p != '\0' && *p != '=' && *p != ',')
			p++;
		if (*p++ != '=')
		{
			syserr("`=' expected");
			return;
		}
		while (isspace(*p))
			p++;

		/* p now points to the field body */
		p = munchstring(p);

		/* install the field into the mailer struct */
		switch (fcode)
		{
		    case 'P':		/* pathname */
			m->m_mailer = newstr(p);
			break;

		    case 'F':		/* flags */
			for (; *p != '\0'; p++)
				setbitn(*p, m->m_flags);
			break;

		    case 'S':		/* sender rewriting ruleset */
		    case 'R':		/* recipient rewriting ruleset */
			i = atoi(p);
			if (i < 0 || i >= MAXRWSETS)
			{
				syserr("invalid rewrite set, %d max",
				    MAXRWSETS);
				return;
			}
			if (fcode == 'S')
				m->m_s_rwset = i;
			else
				m->m_r_rwset = i;
			break;

		    case 'E':		/* end of line string */
			m->m_eol = newstr(p);
			break;

		    case 'A':		/* argument vector */
			m->m_argv = makeargv(p);
			break;

		    case 'M':		/* maximum message size */
			m->m_maxsize = atol(p);
			break;

		    case 'L':		/* maximum length of argv */
			m->m_argvsize = atoi(p);
			break;
		}

		p = DelimChar;
	}

	if (m->m_eol == NULL)
	{
		if (strcmp(m->m_mailer, "[IPC]") == 0 ||
		    strcmp(m->m_mailer, "[TCP]") == 0)
			m->m_eol = "\r\n";
		else
			m->m_eol = "\n";
	}
	/* now store the mailer away */
	if (NextMailer >= MAXMAILERS)
	{
		syserr("too many mailers defined (%d max)", MAXMAILERS);
		return;
	}
	if (m->m_argv == NULL)
	{
		syserr("mailer %s does not have an argument vector",
			m->m_name);
		return;
	}
	Mailer[NextMailer++] = m;
	s = stab(m->m_name, ST_MAILER, ST_ENTER);
	s->s_mailer = m;
}
/*
**  MUNCHSTRING -- translate a string into internal form.
**
**	Parameters:
**		p -- the string to munch.
**
**	Returns:
**		the munched string.
**
**	Side Effects:
**		Sets "DelimChar" to point to the string that caused us
**		to stop.
*/

char *
munchstring(p)
	register char *p;
{
	register char *q;
	bool backslash = FALSE;
	bool quotemode = FALSE;
	static char buf[MAXLINE];
	extern char *DelimChar;

	for (q = buf; *p != '\0'; p++)
	{
		if (backslash)
		{
			/* everything is roughly literal */
			backslash = FALSE;
			switch (*p)
			{
			    case 'r':		/* carriage return */
				*q++ = '\r';
				continue;

			    case 'n':		/* newline */
				*q++ = '\n';
				continue;

			    case 'f':		/* form feed */
				*q++ = '\f';
				continue;

			    case 'b':		/* backspace */
				*q++ = '\b';
				continue;
			}
			*q++ = *p;
		}
		else
		{
			if (*p == '\\')
				backslash = TRUE;
			else if (*p == '"')
				quotemode = !quotemode;
			else if (quotemode || *p != ',')
				*q++ = *p;
			else
				break;
		}
	}

	DelimChar = p;
	*q++ = '\0';
	return (buf);
}
/*
**  MAKEARGV -- break up a string into words
**
**	Parameters:
**		p -- the string to break up.
**
**	Returns:
**		a char **argv (dynamically allocated)
**
**	Side Effects:
**		munges p.
*/

char **
makeargv(p)
	register char *p;
{
	char *q;
	int i;
	char **avp;
	char *argv[MAXPV + 1];

	/* take apart the words */
	i = 0;
	while (*p != '\0' && i < MAXPV)
	{
		q = p;
		while (*p != '\0' && !isspace(*p))
			p++;
		while (isspace(*p))
			*p++ = '\0';
		argv[i++] = newstr(q);
	}
	argv[i++] = NULL;

	/* now make a copy of the argv */
	avp = (char **) xalloc(sizeof (*avp) * i);
	memcpy((char *) avp, (char *) argv, sizeof (*avp) * i);

	return (avp);
}
/*
**  PRINTRULES -- print rewrite rules (for debugging)
**
**	Parameters:
**		none.
**
**	Returns:
**		none.
**
**	Side Effects:
**		prints rewrite rules.
*/

# ifdef DEBUG

printrules()
{
	register struct rewrite *rwp;
	register int ruleset;

	for (ruleset = 0; ruleset < 10; ruleset++)
	{
		if (RewriteRules[ruleset] == NULL)
			continue;
		printf("\n----Rule Set %d:", ruleset);

		for (rwp = RewriteRules[ruleset]; rwp != NULL;
		    rwp = rwp->r_next)
		{
			printf("\nLHS:");
			printav(rwp->r_lhs);
			printf("RHS:");
			printav(rwp->r_rhs);
		}
	}
}

# endif DEBUG
/*
**  SETOPTION -- set global processing option
**
**	Parameters:
**		opt -- option name.
**		val -- option value (as a text string).
**		safe -- set if this came from a configuration file.
**			Some options (if set from the command line) will
**			reset the user id to avoid security problems.
**		sticky -- if set, don't let other setoptions override
**			this value.
**
**	Returns:
**		none.
**
**	Side Effects:
**		Sets options as implied by the arguments.
*/

static BITMAP	StickyOpt;		/* set if option is stuck */
extern char	*NetName;		/* name of home (local) network */

setoption(opt, val, safe, sticky)
	char opt;
	char *val;
	bool safe;
	bool sticky;
{
	extern bool atobool();
	extern time_t convtime();
	extern int QueueLA;
	extern int RefuseLA;
	extern char *AliasMap;
	extern char *NISplusAliasMap;
	extern bool trusteduser();
	extern char *username();

# ifdef DEBUG
	if (tTd(37, 1))
		printf("setoption %c=%s", opt, val);
# endif DEBUG

	/*
	**  See if this option is preset for us.
	*/

	if (bitnset(opt, StickyOpt))
	{
# ifdef DEBUG
		if (tTd(37, 1))
			printf(" (ignored)\n");
# endif DEBUG
		return;
	}

	/*
	**  Check to see if this option can be specified by this user.
	*/

	if (!safe && getuid() == 0)
		safe = TRUE;
	if (!safe && strchr("bdeiLmMorRsvY", opt) == NULL)
	{
		if (opt != 'M' || (val[0] != 'r' && val[0] != 's'))
		{
#ifdef DEBUG
			if (tTd(37, 1))
				printf(" (unsafe)");
#endif
			if (getuid() != geteuid())
			{
				printf("(Resetting uid)\n");
				(void) setgid(getgid());
				(void) setuid(getuid());
			}
		}
	}
#ifdef DEBUG
	else if (tTd(37, 1))
		printf("\n");
#endif DEBUG

	switch (opt)
	{
	    case 'A':		/* set default alias file */
		if (val[0] == '\0')
			AliasFile = "aliases";
		else
			AliasFile = newstr(val);
		break;

	    case 'a':		/* look N minutes for "@:@" in alias file */
		if (val[0] == '\0')
			SafeAlias = 5;
		else
			SafeAlias = atoi(val);
		break;

	    case 'b':		/* number of recipients of "big" messages */
		RecipThreshold = atoi(val);
		break;

	    case 'B':		/* substitution for blank character */
		SpaceSub = val[0];
		if (SpaceSub == '\0')
			SpaceSub = ' ';
		break;

	    case 'c':		/* don't connect to "expensive" mailers */
		NoConnect = atobool(val);
		break;

	    case 'C':		/* checkpoint after N connections */
		CheckPointLimit = atoi(val);
		break;

	    case 'd':		/* delivery mode */
		switch (*val)
		{
		    case '\0':
			SendMode = SM_DELIVER;
			break;

		    case SM_QUEUE:	/* queue only */
#ifndef QUEUE
			syserr("need QUEUE to set -odqueue");
#endif QUEUE
			/* fall through..... */

		    case SM_DELIVER:	/* do everything */
		    case SM_FORK:		/* fork after verification */
			SendMode = *val;
			break;

		    default:
			syserr("Unknown delivery mode %c", *val);
			exit(EX_USAGE);
		}
		break;

	    case 'D':		/* rebuild alias database as needed */
		AutoRebuild = atobool(val);
		break;

	    case 'e':		/* set error processing mode */
		switch (*val)
		{
		    case EM_QUIET:	/* be silent about it */
		    case EM_MAIL:		/* mail back */
		    case EM_BERKNET:	/* do berknet error processing */
		    case EM_WRITE:	/* write back (or mail) */
			HoldErrs = TRUE;
			/* fall through... */

		    case EM_PRINT:	/* print errors normally (default) */
			ErrorMode = *val;
			break;
		}
		break;

	    case 'F':		/* file mode */
		FileMode = atooct(val) & 0777;
		break;

	    case 'f':		/* save Unix-style From lines on front */
		SaveFrom = atobool(val);
		break;

	    case 'g':		/* default gid */
		DefGid = atoi(val);
		break;

	    case 'H':		/* help file */
		if (val[0] == '\0')
			HelpFile = "sendmail.hf";
		else
			HelpFile = newstr(val);
		break;

	    case 'h':		/* Maximum Hop count */
		Maxhop = atoi(val);
		break;
	    case 'I':		/* use internet domain name server */
		UseNameServer = atobool(val);
		break;

	    case 'i':		/* ignore dot lines in message */
		IgnrDot = atobool(val);
		break;

	    case 'L':		/* log level */
		LogLevel = atoi(val);
		break;

	    case 'M':		/* define macro */
		define(val[0], newstr(&val[1]), CurEnv);
		sticky = FALSE;
		break;

	    case 'm':		/* send to me too */
		MeToo = atobool(val);
		break;

	    case 'n':		/* validate RHS in newaliases */
		CheckAliases = atobool(val);
		break;

# ifdef DAEMON
	    case 'N':		/* home (local?) network name */
		NetName = newstr(val);
		break;
# endif DAEMON

	    case 'o':		/* assume old style headers */
		if (atobool(val))
			CurEnv->e_flags |= EF_OLDSTYLE;
		else
			CurEnv->e_flags &= ~EF_OLDSTYLE;
		break;

	    case 'P':		/* postmaster copy address for returned mail */
		PostMasterCopy = newstr(val);
		break;

	    case 'q':		/* slope of queue only function */
		QueueFactor = atoi(val);
		break;

	    case 'Q':		/* queue directory */
		if (val[0] == '\0')
			QueueDir = "mqueue";
		else
			QueueDir = newstr(val);
		break;

	    case 'r':		/* read timeout */
		ReadTimeout = convtime(val);
		break;

	    case 'R':		/* remote mail delivery */
		RemoteServer = newstr(val);
		break;

	    case 'S':		/* status file */
		if (val[0] == '\0')
			StatFile = "sendmail.st";
		else
			StatFile = newstr(val);
		break;

	    case 's':		/* be super safe, even if expensive */
		SuperSafe = atobool(val);
		break;

	    case 'T':		/* queue timeout */
		TimeOut = convtime(val);
		break;

	    case 't':		/* time zone name */
		break;

	    case 'u':		/* set default uid */
		DefUid = atoi(val);
		setdefuser();
		break;

	    case 'v':		/* run in verbose mode */
		Verbose = atobool(val);
		break;

	    case 'x':		/* load avg at which to auto-queue msgs */
		QueueLA = atoi(val);
		break;

	    case 'X':		/* load avg at which to auto-reject	*/
				/* connections				*/
		RefuseLA = atoi(val);
		break;

	    case 'y':		/* work recipient factor */
		WkRecipFact = atoi(val);
		break;

	    case 'Y':		/* set NIS alias map */
		AliasMap = newstr(val);
		break;

	    case 'z':		/* work message class factor */
		WkClassFact = atoi(val);
		break;

	    case 'Z':		/* work time factor */
		WkTimeFact = atoi(val);
		break;
#ifdef ZNS
	    case '+':		/* NIS Plus aliases Map */
		NISplusAliasMap = newstr(val);
		break;
#endif

	    default:
		break;
	}
	if (sticky)
		setbitn(opt, StickyOpt);
	return;
}
/*
**  SETCLASS -- set a word into a class
**
**	Parameters:
**		class -- the class to put the word in.
**		word -- the word to enter
**
**	Returns:
**		none.
**
**	Side Effects:
**		puts the word into the symbol table.
*/

setclass(class, word)
	int class;
	char *word;
{
	register STAB *s;

	s = stab(word, ST_CLASS, ST_ENTER);
	setbitn(class, s->s_class);
}

char *next_word(buf, word)
char buf[];
char **word;
{
	register char *p;
	register char *wd;
	char last_char;

	p = buf;
	while (*p != '\0' && isspace(*p))
		p++;
	wd = p;
	while (*p != '\0' && !isspace(*p))
		p++;
	last_char = *p;
	*p = '\0';
	*word = wd;
	if (last_char) {
		p++;
		while (*p != '\0' && isspace(*p))
			p++;
	}
	return (p);
}


/*
**  LOOKUP_DATA - lookup value of macro/class
**
*/
#include <nsswitch.h>
#define	DEF_ACTION {1, 0, 0, 0}

#ifndef NSW_SENDMAILVARS_DB
/* this define should be in /usr/include/nsswitch.h */
#define	NSW_SENDMAILVARS_DB "sendmailvars"
#endif
#define	LOOKUP_TIMEOUT	/* we need this only if the time out code in the */
			/* name service e.g nis+ does not work, this can */
			/* be undef once, nis+ fast fail is working	 */
#ifdef LOOKUP_TIMEOUT
static jmp_buf CtxLookUpTimeOut;
static int LookUpTimeOut = 60; /* 60 seconds */
lookuptimeout()
{
	longjmp(CtxLookUpTimeOut, 1);
}
#endif

static struct __nsw_lookup lkp1 = { "nisplus", DEF_ACTION, NULL, NULL};
static struct __nsw_lookup lkp0 = { "files", DEF_ACTION, NULL, &lkp1};
static struct __nsw_switchconfig mailconf_default =
				    { 0, NSW_SENDMAILVARS_DB, 1, &lkp0};
static struct __nsw_lookup *mailconf_nsw = NULL;
lookup_data(search_key, answer_buf, bufsize)
char search_key[];
char answer_buf[];
int  bufsize;
{
	int nserr;
	enum __nsw_parse_err pserr;
	struct __nsw_switchconfig *nsw_conf = NULL;
	struct __nsw_lookup *lk;
	void *handle;


	if (!mailconf_nsw) {
		if (!(nsw_conf =
		    __nsw_getconfig(NSW_SENDMAILVARS_DB, &pserr))) {
			nsw_conf = &mailconf_default;
		}
		mailconf_nsw = nsw_conf->lookups;
	}

	for (lk = mailconf_nsw; lk; lk = lk->next) {
#ifdef LOOKUP_TIMEOUT
		EVENT *ev;
		ev = setevent(LookUpTimeOut, lookuptimeout, 0);
		if (setjmp(CtxLookUpTimeOut) != 0) {
			nserr = __NSW_UNAVAIL;
			answer_buf[0] = '\0';
		/*
			XXX faile siliently for now
			syslog(LOG_CRIT,
		"can't Lookup \"%s\", no response from name service \"%s\"",
			    search_key, lk->service_name);
		*/
			if (__NSW_ACTION(lk, nserr) == __NSW_RETURN)
				return (nserr);
			continue;
		}
#endif
		nserr = __NSW_UNAVAIL;
		if (strcmp(lk->service_name, "nisplus") == 0) {
			nisplus_TableLookUp(&nserr, search_key,
				    answer_buf, &bufsize);
		} else	{
			if (strcmp(lk->service_name, "files") == 0) {
				files_TableLookUp(&nserr, search_key,
				    answer_buf, &bufsize);
			} else	{
				syslog(LOG_CRIT,
			    "can't Lookup data via name service \"%s\"",
					lk->service_name);
			}
		}
#ifdef LOOKUP_TIMEOUT
		clrevent(ev);
#endif
		if (__NSW_ACTION(lk, nserr) == __NSW_RETURN)
				break;
	}
	return (nserr);
}

files_TableLookUp(nserrp, search_key, answer_buf, bufsizep)
int *nserrp;
char search_key[];
char answer_buf[];
int *bufsizep;
{
	extern char *fgetfolded();
	FILE *cf;
	char buf[MAXLINE];

	if ((search_key == NULL) || (answer_buf == NULL) || (*bufsizep <= 0)) {
		*nserrp = -1; /* bad param */
		return;
	}

	answer_buf[0] = '\0';
	cf = fopen(SENDMAIL_MAP_FILE, "r");
	if (cf == NULL)
	{
		*nserrp = __NSW_UNAVAIL;
		return;
	}

	*nserrp = __NSW_NOTFOUND;
	while (fgetfolded(buf, sizeof (buf), cf) != NULL) {
		char *p;
		char last_char;

		p = buf;
		if ((*p == '#') || (*p == ' ') || (*p == '\t'))
			continue; /* skip comment/blank line */
		/* find end of first field */
		while (*p) {
			if ((*p == ' ') || (*p == '\t'))
				break;
			p++;
		}

		last_char = *p;
		*p = '\0';
		if (!strcmp(buf, search_key)) {
			*nserrp = __NSW_SUCCESS;
			if (last_char)
				p++;
			/* strip leading spaces */
			while ((*p == ' ') || (*p == '\t'))
				p++;
			answer_buf[*bufsizep - 1]  = '\0';
			strncpy(answer_buf, p, *bufsizep - 1);
			*bufsizep = strlen(answer_buf) + 1;
			break;
		}
	}
	fclose(cf);
}
