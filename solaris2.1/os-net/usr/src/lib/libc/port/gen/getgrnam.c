/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/* Copyright (c) 1991 Sun Microsystems, Inc. */

#ident	"@(#)getgrnam.c	1.17	92/07/14 SMI"        /* SVr4.0 1.16  */

/*	3.0 SID #	1.2	*/
/*LINTLIBRARY*/
#ifdef __STDC__
	#pragma weak getgrnam = _getgrnam
	#pragma weak getgrgid = _getgrgid
	#pragma weak getgrent = _getgrent
	#pragma weak fgetgrent = _fgetgrent
	#pragma weak endgrent = _endgrent
	#pragma weak setgrent = _setgrent
#endif
#include "synonyms.h"
#include "shlib.h"
#include <sys/types.h>
#include <grp.h>
#include <stdlib.h>
#include <string.h>
#include <dlfcn.h>
#include <limits.h>
#include <nsswitch.h>

#ifdef	DEBUG
#include <syslog.h>
#endif	DEBUG

#define	CL	':'
#define	CM	','
#define	NL	'\n'
#define TRUE	1
#define FALSE	0
#define MAXGRP 200

/* Private interface used by initgroups() */
extern int __getgroupsbymember(const char *, gid_t[], int, int);
/* Private interface used by nisaddcred -- like __getgroupsbymember(),	*/
/*   but always looks only at "nisplus", not at what nsswitch.conf says	*/
extern int __getnisgroupsbymember(uid_t, const char *, gid_t, int, gid_t[]);

static char *line;
static int size;

static struct group *intergrp;
/* ==== It's pretty senseless separating intergrp and agr_mem, but let's */
/*	not try to fix *that* one right now.  Ditto the #define agr_mem. */
typedef struct _grjunk {
	char	*_agr_mem[MAXGRP];
} grjunk_t;
	
static grjunk_t *__grjunk;

#define agr_mem (_gr->_agr_mem)

typedef struct translator {
	struct group *(*grnam)();
	struct group *(*grgid)();
	struct group *(*grgetent)();
	void *(*grsetent)();
	void *(*grendent)();
	int   (*getbymember)();
	char	module_name[_POSIX_PATH_MAX];
	void	*module_handle;
	struct translator	*next;
} translator_t;

static translator_t *xlate_list = NULL;
static struct __nsw_switchconfig *conf = NULL;
static int set_flag = 0;

/* the following two are directly set/used only by the *ent() routines */
static struct __nsw_lookup *cur_ns = NULL;
static translator_t *cur_xlate;

static translator_t *load_xlate();
static struct group *getgrnamgid();
static struct group *callit();
static struct group *grinterpret();
static struct _grjunk *setgrjunk();
static void cleanup();

typedef struct namgid {
	int	u_type;
	union {
		char *nam;
		gid_t gid;
	} u;
} namgid_t;

#define INT 1
#define STRING 2

/* default policy is the same as in SunOS 4.1 except the + crock */
#define DEF_ACTION {1, 0, 0, 0}
static struct __nsw_lookup lkp2 = { "nis", DEF_ACTION, NULL, NULL};
static struct __nsw_lookup lkp1 = { "files", DEF_ACTION, NULL, &lkp2};
static struct __nsw_switchconfig group_default = { 0, "group", 2, &lkp1 };

static int ggbm(struct __nsw_lookup *, const char *, gid_t[], int, int);

/*
 * __getgroupsbymember(uname, gid_array, maxgids, numgids):
 *	Private interface for initgroups.  It returns the group ids of
 *	groups of which the specified user is a member.
 * Arguments:
 *   uname	Username of the member
 *   gid_array	Space in which to return the gids.  The first [numgids]
 *		elements are assumed to already contain valid gids.
 *   maxgids	Maximum number of elements in gid_array.
 *   numgids	Number of elements (normally 0 or 1) that already contain
 *		valid gids.
 * Return value:
 *   number of valid gids in gid_array (may be zero)
 *	or
 *   -1 (and errno set appropriately) on errors (none currently defined)
 */
int
__getgroupsbymember(uname, gid_array, maxgids, numgids)
	const char	*uname;
	gid_t		gid_array[];
	int		maxgids;
	int		numgids;
{
	int		totalgids;

	setgrent();
	if (conf == 0) {
		return (numgids);
	}
	totalgids = ggbm(conf->lookups, uname, gid_array, maxgids, numgids);
	endgrent();
	return (totalgids);
}

/* Can't find a way to make this readonly and position-independent.  Oh well */
static struct __nsw_lookup just_nisplus = { "nisplus", DEF_ACTION, NULL, NULL};

int
__getnisgroupsbymember(uid, username, basegid, maxgids, gidlist)
	uid_t		uid;		/* Unused */
	const char	*username;
	gid_t		basegid;	/* Unused */
	int		maxgids;
	gid_t		*gidlist;	/* Array[maxgids] */
{
	return (ggbm(&just_nisplus, username, gidlist, maxgids, 0));
}

static int
ggbm(lkp, uname, gid_array, maxgids, numgids)
	struct	__nsw_lookup *lkp;
	const char	*uname;
	gid_t		gid_array[];
	int		maxgids;
	int		numgids;
{
	/*
	 * The semantics get confusing if there are multiple instances of
	 *   the same group with different membership.  If, for example
	 *   		nsswitch.conf specifies "files nis"
	 *		/etc/group contains "foo::200:alf,bert"
	 *		NIS group.byname contains "foo::200:charlie"
	 *   then getgrnam() and getgrgid() will swear up and down that
	 *   "foo" contains only "alf" and "bert", whereas the current
	 *   implementation of this function will also give membership
	 *   rights to "charlie".
	 * It is possible to implement more consistent semantics -- basically,
	 *   keep a list (hash table, whatever) of all groups visited so far,
	 *   and ignore any further instances of those groups.  However, this
	 *   makes it difficult to do less inefficient implementations (such
	 *   as the YP netid hack).
	 * Life gets even more confusing if there are inconsistent mappings
	 *   from groupname to gid, but in that case even getgrnam() and
	 *   getgrgid() may return inconsistent results.
	 * In any case, we've lived with the inconsistent semantics at least
	 *   since the dawn of YP, so we may as well continue ling with them.
	 * And so ends my catechism.
	 */

	for ( ;  lkp != 0 && numgids < maxgids;  lkp = lkp->next) {
		struct translator	*xlate;
		struct group		*gr;
		int			nserr = __NSW_SUCCESS;

		xlate = load_xlate(&nserr, lkp->service_name);
		if (xlate == 0) {
			if (__NSW_ACTION(lkp, nserr) == __NSW_RETURN) {
				break;
			} else {
				continue;
			}
		}

		if (xlate->getbymember != 0) {
			/* Try the fast way */
			int ngids;
			nserr = __NSW_SUCCESS;
			ngids = (*xlate->getbymember)
				(&nserr, uname, gid_array, numgids, maxgids);
			if (ngids >= 0) {
				numgids = ngids;
				continue;
			}
			/* OK, we'll try the hard way... */
		}

		/* OK, we'll do it the hard way */
		nserr = __NSW_SUCCESS;
		if (xlate->grsetent != 0) {
			(*xlate->grsetent)(&nserr);
		}
		while (nserr == __NSW_SUCCESS && numgids < maxgids) {
			char **memp;

			nserr = __NSW_SUCCESS;
			gr = (*xlate->grgetent)(&nserr);
			if (gr == 0) {
				break;
			}
			for (memp = gr->gr_mem;  *memp != 0;  memp++) {
				if (strcmp(*memp, uname) == 0) {
					break;
				}
			}
			if (*memp != 0) {
				/* uname is in this group */
				gid_t	gid = gr->gr_gid;
				int	i;

				/* Do we already know about this group? */
				for (i = 0;  i < numgids;  i++) {
					if (gid_array[i] == gid) {
						break;
					}
				}
				if (i >= numgids) {
					/* Nope;  add it */
					gid_array[numgids++] = gid;
				}
			}
		}
		if (xlate->grendent != 0) {
			int dummy = __NSW_SUCCESS;
			(*xlate->grendent)(&dummy);
		}
		if (__NSW_ACTION(lkp, nserr) == __NSW_RETURN) {
			break;
		}
	}
	return numgids;
}

/*
 * This routine now acts as the user interface that goes through
 * the modules which implement the back-ends for each naming system in
 * the order specified by the configuration, until the name is
 * resolved, a hard error encountered or it runs out of all modules.
 */

struct group *
getgrgid(gid)
register gid_t gid;
{
	register namgid_t namgid;

	namgid.u_type = INT;
	namgid.u.gid = gid;
	return(getgrnamgid(namgid));
}

struct group *
getgrnam(nam)
#ifdef __STDC__
	const char *nam;
#else
	char *nam;
#endif
{
	register namgid_t namgid;

	namgid.u_type = STRING;
	namgid.u.nam = (char *)nam;
	return(getgrnamgid(namgid));
}

/*
 * This routine now acts as the user interface that goes through
 * the modules which implement the back-ends for each naming system in
 * the order specified by the configuration, until the name is
 * resolved, a hard error encountered or it runs out of all modules.
 */

static struct group *
getgrnamgid(namgid)
register namgid_t namgid;
{
	struct	translator   *xlate; /* pointer to translator list */
	char	*cur_module;
	struct	__nsw_lookup *lkp;
	struct	group *group = NULL;
	enum	__nsw_parse_err pserr;
	int	nserr;

	setgrent();
	for (lkp = conf->lookups; lkp; lkp = lkp->next) {
		cur_module = lkp->service_name;
		nserr = __NSW_SUCCESS;
		xlate = load_xlate(&nserr, cur_module);
		if (!xlate && __NSW_ACTION(lkp, nserr) == __NSW_RETURN)
			break;
		if (!xlate)
			continue;
		nserr = __NSW_SUCCESS;
		group = callit(xlate, namgid, &nserr);
		if (__NSW_ACTION(lkp, nserr) == __NSW_RETURN)
			break;
	}
	/* __nsw_freeconfig(conf); free mem */
	endgrent();
	return(group); 
}

void
setgrent()
{
	enum __nsw_parse_err pserr;
	int	nserr = __NSW_SUCCESS;
	translator_t *xlate;

	if (!conf &&
		(conf = __nsw_getconfig(__NSW_GROUP_DB, &pserr)) == NULL)
		conf = &group_default;	
	/*
	 * if getgrent was the previous call and it was in the
	 * naming service other than the "first" one, "endgrent" it
	 * and reset the current naming service to the first one.
	 */
	if (cur_ns && (cur_ns != conf->lookups)) {
		xlate = load_xlate(&nserr, cur_ns->service_name);
		if (xlate && xlate->grendent)
			(*(xlate->grendent))(&nserr);
	}
	/*
	 * set the first naming service as the current one, and
	 * load its op vector.
	 */
	cur_ns = conf->lookups;
	if (cur_ns) {
		cur_xlate = load_xlate(&nserr, cur_ns->service_name);
		if (cur_xlate && cur_xlate->grsetent)
			(*(cur_xlate->grsetent))(&nserr);
	} else
		cur_xlate = NULL;
	set_flag = 1;
}

struct group *
getgrent()
{
	struct group *gr = NULL;
	translator_t *xlate;
	int nserr;
	enum __nsw_parse_err  pserr;

	if (!set_flag)
		setgrent();	
repeat:
	nserr = __NSW_SUCCESS;
	if (!cur_xlate && cur_ns)
		cur_xlate = load_xlate(&nserr, cur_ns->service_name);
	/*
	 * success status returned by load_xlate is not the same as the
	 * success specified by the switch, hence take action only on
	 * non-success error codes from load_xlate.
	 */
	if (!cur_xlate
		&& ((__NSW_ACTION(cur_ns, nserr) == __NSW_RETURN)
			|| (cur_ns->next == NULL)))
		return(NULL);
	if (!cur_xlate
		|| (!cur_xlate->grgetent
			&& __NSW_ACTION(cur_ns, __NSW_UNAVAIL) == __NSW_CONTINUE)) {
		cur_ns = cur_ns->next;
		nserr = __NSW_SUCCESS;
		cur_xlate = load_xlate(&nserr, cur_ns->service_name);
		goto repeat;
	}
	nserr = __NSW_SUCCESS;
	if (cur_xlate->grgetent)
		gr = (*(cur_xlate->grgetent))(&nserr);
	else
		nserr = __NSW_UNAVAIL;
	if (__NSW_ACTION(cur_ns, nserr) == __NSW_RETURN)
		return(gr);
	/*
	 * The getent failed and the action points to the next naming service,
	 * or the policy setter is a weirdo and asked to continue on
	 * success. Again go to the next naming service.
	 */
	if (cur_xlate->grendent)
		(*(cur_xlate->grendent))(&nserr);
	if (cur_ns->next == NULL)
		return(NULL);
	cur_ns = cur_ns->next;
	cur_xlate = load_xlate(&nserr, cur_ns->service_name);
	if (cur_xlate && cur_xlate->grsetent)
		(*(cur_xlate->grsetent))(&nserr);
	goto repeat;
}

void
endgrent()
{
	int nserr;

	if (cur_xlate && cur_xlate->grendent)
		(*(cur_xlate->grendent))(&nserr);
	cur_ns = NULL;
	cur_xlate = NULL;
	set_flag = 0;
}

struct group *
fgetgrent(f)
FILE *f;
{
	char *p;
	int len;
	long offset;
	char done;

	static struct group *grp;

	if (!grp && (grp = (struct group *)malloc(sizeof(struct group))) == NULL)
		return NULL;
	if (line == NULL)
		{
		size = BUFSIZ+1;
		if ((line = calloc((unsigned)size, sizeof(char))) == NULL)
			{
			cleanup();
			return(NULL);
			}
		}
	done = FALSE;
	while (!done)
		{
		offset = ftell(f);
		if ((p = fgets(line, size, f)) == NULL)
			return(NULL);
		len = strlen(p);
		if ((len <= size) && (p[len-1] == NL))
			done = TRUE;
		else
			{
/* ==== This code is *very* silly, but leave it alone for now */
			size *= 32;
			if ((line = realloc(line, (unsigned)size * sizeof(char))) == NULL)
				{
				cleanup();
				return(NULL);
				}
			fseek(f, offset, 0);
			}
		}
	if ((grp = grinterpret(p, 0)) == (struct group *)NULL)
		return(NULL);
	else
		return(grp);
}

static void
cleanup()
{
	if (line != NULL)
		{
		free(line);
		line = NULL;
		}
	(void) endgrent();
}

static char *
grskip(p, c)
char *p;
int c;
{
	while (*p != '\0' && *p != c && *p != '\n')
		++p;
	if (*p != '\0')
	 	*p++ = '\0';
	return(p);
}

static struct _grjunk *
setgrjunk()
{
	register struct _grjunk *_gr = __grjunk;

	if (_gr == 0)
		_gr = (struct _grjunk *)calloc(1, sizeof (*__grjunk));
	if (_gr == 0)
		return(0);
	__grjunk = _gr;
	return(__grjunk);
}

struct group *
grinterpret(val, len)
	char *val;
{
	char *p;
	register struct _grjunk *_gr = setgrjunk();
	int count;
	char **q;
	register int ypentry;
	char *end;
	long x;
	static char line[BUFSIZ + 1];
	/* ==== There's also a global char * called "line".  NOT a good idea */

	if (_gr == 0)
		return (0);
	if (val == (char *) NULL)
		return ((struct group *) NULL);
	else
		if (len == 0)
			p = val;
		else {
			int copylen = len < sizeof(line) ?  len : sizeof(line);

			p = line;
			(void) memcpy(p, val, copylen);
			p[copylen] = '\0';
		}

	/*
 	 * Set "ypentry" if this entry references the NIS;
	 * if so, null GIDs are allowed (because they will be filled in
	 * from the matching NIS entry).
	 */
	ypentry = (*p == '+');
	if (!intergrp && ((intergrp = (struct group *)calloc(1, sizeof(struct group))) == NULL))
		return(NULL);
	intergrp->gr_name = p;
	if (*p != '\0')
		p = grskip(p, CL);
	intergrp->gr_passwd = p;
	p = grskip(p, CL);
	if (*p == ':' && !ypentry)
		return (NULL);
	if (*p == '\0')
		x = 0;  /* not really, but .... */
	else {
		x = strtol(p, &end, 10);	
		p = end;
		if (*p++ != ':' && !ypentry)
		/* check for numberic value - must have stopped on the colon */
			return (NULL);
	}
	intergrp->gr_gid = x;
	(void) grskip(p, NL);
	intergrp->gr_mem = agr_mem;
	q = agr_mem;
	while (*p) {
		if (q < &agr_mem[MAXGRP-1])
			*q++ = p;
		p = grskip(p, CM);
	}
	*q = NULL;
	return(intergrp);
}

static translator_t *
load_xlate(nserr, module_name)
	int *nserr;
	char *module_name;
{
	struct  translator   *xlate;
	char    full_mod_name[_POSIX_PATH_MAX];
	char    *mp = full_mod_name;
	void    *mod_handle;

	for (xlate = xlate_list; xlate; xlate = xlate->next)
		if (strcmp(module_name, xlate->module_name) == 0)
			return(xlate);
	memset(mp, 0, _POSIX_PATH_MAX);
	sprintf(mp, "%s%s%s", __NSW_LIB, module_name, ".so");
	mod_handle = dlopen(mp, RTLD_LAZY);
	if (mod_handle == NULL) {
		*nserr = __NSW_UNAVAIL;
#ifdef DEBUG
		syslog(LOG_ALERT, "%s\n", dlerror());
#endif	
		return(NULL);
	}
	xlate = (translator_t *)malloc(sizeof(translator_t));
	if (xlate == NULL) {
		*nserr = __NSW_UNAVAIL; /* XXX: really means something else ! */
		return(NULL);
	}
	xlate->next = xlate_list;
	xlate_list = xlate;
	xlate->module_handle = mod_handle;
	strcpy(xlate->module_name, module_name);
	xlate->grnam = (struct group *(*)())dlsym(mod_handle, "_getgrnam");
	xlate->grgid = (struct group *(*)())dlsym(mod_handle, "_getgrgid");
	xlate->grgetent = (struct group *(*)())dlsym(mod_handle, "_getgrent");
	xlate->grsetent = (void *(*)())dlsym(mod_handle, "_setgrent");
	xlate->grendent = (void *(*)())dlsym(mod_handle, "_endgrent");
	xlate->getbymember = (int (*)())dlsym(mod_handle, "_getbymember");
	*nserr = __NSW_SUCCESS;
	return(xlate);
}

/*
 * Do the actual work of calling the appropriate routine by
 * switching on namgid, return the group if successful;
 * otherwise NULL and error.
 */

static struct group *
callit(xlate, namgid, errp)
translator_t *xlate;
namgid_t namgid;
int *errp;
{
	struct group *gr = NULL;
#ifdef DEBUG
	char *dl;
#endif

	*errp = __NSW_SUCCESS;
	switch (namgid.u_type) {
	case INT:
#ifdef DEBUG
		syslog(LOG_DEBUG, "getgrgid: in %s for %d\t", xlate->module_name, namgid.u.gid);
#endif
		if (!(xlate->grgid))
			*errp = __NSW_UNAVAIL;
		else
			gr = (*(xlate->grgid))(errp, namgid.u.gid);
#ifdef DEBUG
		if (gr)
			syslog(LOG_DEBUG, "succeds with %s\n", gr->gr_name);
		else
			syslog(LOG_DEBUG, "fails !\n");
#endif
		break;
	case STRING:
#ifdef DEBUG
		syslog(LOG_DEBUG, "getgrnam: in %s for %s\t", xlate->module_name, namgid.u.nam);
#endif
		if (!(xlate->grnam))
			*errp = __NSW_UNAVAIL;
		else
			gr = (*(xlate->grnam))(errp, namgid.u.nam);
#ifdef DEBUG
		if (gr)
			syslog(LOG_DEBUG, "succeds with %d\n", gr->gr_gid);
		else
			syslog(LOG_DEBUG, "fails !\n");
#endif
		break;
	default:
		break;
	}
#ifdef DEBUG
	dl = dlerror();
	if (dl)
		syslog(LOG_ALERT, "getgrnam: backend %s\n", dl);
#endif
	return(gr);
}
