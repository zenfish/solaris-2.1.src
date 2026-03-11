/*
 *	getgrent.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)getgrent.c	1.6	92/07/14 SMI"

/*
 * External bindings. These bindings are only available to dynamically
 * linked applications (the normal way). To set these for statically
 * linked applications results in too many instances of the well defined
 * name.
 */
#ifdef	PIC
#pragma weak _getgrgid = compat_getgrgid
#pragma weak _getgrnam = compat_getgrnam
#pragma weak _getgrent = compat_getgrent
#pragma weak _setgrent = compat_setgrent
#pragma weak _endgrent = compat_endgrent
#endif

/*
 * All internal bindings must be to within this file.
 */
#define	_getgrgid compat_getgrgid
#define	_getgrnam compat_getgrnam
#define	_getgrent compat_getgrent
#define	_setgrent compat_setgrent
#define	_endgrent compat_endgrent

/*
 * lib/nsswitch/compat/getgrent.c -- name-service-switch backend for getgrnam()
 *   et al that does 4.x compatibility.  It looks in /etc/group; if it finds
 *   group entries there that begin with "+" or "-", it consults other
 *   services.  By default it uses NIS (YP), but the user can override this
 *   with a "group_compat" entry in /etc/nsswitch.conf, e.g.
 *			group_compat: nisplus
 *
 * This code tries to produce the same results as the 4.x code, even when
 *   the latter seems ill thought-out.  Bug-compatible, in other words.
 *   Though we do try to be more reasonable about the format of "+" and "-"
 *   entries here, i.e. you don't have to pad them with spurious colons and
 *   bogus uid/gid values.
 *
 * Caveats:
 *    -	More than one source may be specified, with the usual switch semantics,
 *	but having multiple sources here is definitely odd.
 *    -	People who recursively specify "compat" deserve what they get.
 */

#include <grp.h>

#include <nsswitch.h>
#include <malloc.h>
#include <memory.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "compat_common.h"
#ifdef undef	/* ==== */
#include <sys/types.h>
#endif undef

static const char GROUP[] = "/etc/group";

static struct group	*compat_fgetgrent(FILE *);

/*
 * Routines to recursively invoke the "group_compat" backend(s).  The
 *   "yellow" in the names is a holdover from the days when YP was the one
 *   and only choice; I can't think of a better name that's succinct.
 */
static void		 setyellowent();
static void		 endyellowent();
static struct group	*getyellowent();
static struct group	*getnamefromyellow(const char *);
static struct group	*getgidfromyellow(gid_t);


typedef DEFINE_STR_BUF(struct group) grbuf_t;

static struct grjunk {
	FILE		*grf;
	strset_t	ss;
	grbuf_t 	buf_plus;
	grbuf_t		buf_norm;
	enum {
		GETENT_FILE,
		GETENT_ALL,
		GETENT_DONE
	}		state;
} *gr_junk;

static struct grjunk *
getgrjunk()
{
	struct grjunk *gj = gr_junk;

	if (gj == 0) {
		gr_junk = gj = (struct grjunk *) calloc(1, sizeof (*gj));
	}
	return (gj);
}


/*
 * ==== need blurb here
 */

static struct group *
grcopy(SRC, OVERRIDE, DST)
	struct group	*SRC;
	struct group	*OVERRIDE;	/* NULL means just copy *src */
	grbuf_t		*DST;
{
	/* Variable-names here are required by the macros in compat_common.h */
	size_t		gr_name, gr_passwd, gr_mem;
	DECLARE_VARS(struct group)

	/*
	 *  Piece together a new group struct in dst->str:
	 *    gr_gid always comes from *src; it's an integer, so can simply
	 *	be assigned,
	 *    gr_name always comes from *src.  It's a string, so we save a
	 *	copy in dst->buf and point gr_name at that copy (we could
	 *	probably assume that *src won't change and thus save ourselves
	 *	a malloc and string copy, but we'll play it safe).
	 *    gr_passwd and gr_mem[] are overridden by the values in *override
	 *	if they were non-empty (it is assumed that the values in
	 *	*override are stored somewhere safe, so we don't re-copy them).
	 *	If overriding doesn't occur, we treat these fields in the same
	 *	way as gr_name.
	 */

	USESRC(gr_name);
	CHOOSE(gr_passwd);
	CHOOSEXX(gr_mem);

	GETBUF();

	PUTDST(gr_name);
	PUTDST(gr_passwd);
	PUTDSTXX(gr_mem);

	/* ==== if FAILED then free and return 0? */

	DST->str.gr_gid = SRC->gr_gid;	/* gid can't be overridden */

	return (&DST->str);
}

#ifdef	notdef	/* Not used at present; see _endgrent() */
static void
free_grbufs(gj)
	struct grjunk *gj;
{
	AXEBUF(gj->buf_norm);
	AXEBUF(gj->buf_plus);
}
#endif	notdef

static void
grsave(gj, gr)
	struct grjunk *gj;
	struct group  *gr;
{
	(void) grcopy(gr, (struct group *)0, &gj->buf_plus);
}

static struct group *
grdup_basic(gj, gr)
	struct grjunk *gj;
	struct group  *gr;
{
	return (grcopy(gr, (struct group *)0, &gj->buf_norm));
}

static struct group *
grdup_doplus(gj, gr)
	struct grjunk *gj;
	struct group  *gr;
{
	return (grcopy(gr, &gj->buf_plus.str, &gj->buf_norm));
}


void
_setgrent(errp)
	int *errp;
{
	struct grjunk *gj = getgrjunk();

	*errp = __NSW_SUCCESS;	/* ==== ?? Rely on front-end for this ?? */
	if (gj == 0) {
		*errp = __NSW_UNAVAIL;
		return;
	}
	gj->state = GETENT_FILE;
	if (gj->grf == 0) {
		gj->grf = fopen(GROUP, "r");
	} else {
		rewind(gj->grf);
	}
	if (gj->grf == 0) {
		*errp = __NSW_UNAVAIL;
		return;
	}
	/* ==== don't have to do setyellowent(), right? */
	__strset_free(&gj->ss);
}

void
_endgrent(errp)
	int *errp;
{
	struct grjunk *gj = getgrjunk();

	*errp = __NSW_SUCCESS;	/* ==== ?? Rely on front-end for this? */
	if (gj == 0) {
		/* Odd, but don't flag an error on endgrent() */
		return;
	}
	gj->state = GETENT_FILE;
	if (gj->grf != 0) {
		(void) fclose(gj->grf);
		gj->grf = NULL;
	}
	endyellowent();
	/* free_grbufs(gj);	Likely to break assumptions in AT&T code */
	__strset_free(&gj->ss);
	/* ==== Are there other data structures to free?  Should we also */
	/*   free the grjunk struct?					 */
}

struct group *
_getgrent(errp)
	int *errp;
{
	struct grjunk *gj = getgrjunk();
	struct group *gr;

	/* ==== Can/should we __strset_free() whenever we find we're */
	/*	about to move to GETENT_DONE ?			     */

	if (gj == 0) {
		*errp = __NSW_UNAVAIL;
		return (0);
	}

	for (;;) {
		switch (gj->state) {

		    case GETENT_FILE:
			if (gj->grf == 0 &&
			    (gj->grf = fopen(GROUP, "r")) == 0) {
				/* State is still GETENT_FILE */
				*errp = __NSW_UNAVAIL;
				return (0);
			}
			gr = compat_fgetgrent(gj->grf);
			if (gr == 0) {
				if (feof(gj->grf)) {
					gj->state = GETENT_DONE;
					*errp = __NSW_NOTFOUND;
					return (0);
				} else {
					continue;
				}
			}
			switch (gr->gr_name[0]) {
			    case '+':
				grsave(gj, gr);
				if (gr->gr_name[1] == '\0') {
					setyellowent();
					gj->state = GETENT_ALL;
				} else if (! __strset_in(&gj->ss,
							    gr->gr_name+1) &&
					    0 != (gr = getnamefromyellow
						    (gr->gr_name + 1))) {
					/* State is still GETENT_FILE */
					*errp = __NSW_SUCCESS;
					return (grdup_doplus(gj, gr));
				} /* Else state is still GETENT_FILE */
				break;
			    case '-':
				__strset_add(&gj->ss, gr->gr_name+1);
				/* State is still GETENT_FILE */
				break;
			    default:
				if (! __strset_in(&gj->ss, gr->gr_name)) {
					/* State is still GETENT_FILE */
					*errp = __NSW_SUCCESS;
					return (grdup_basic(gj, gr));
				}
				break;
			}
			break;

		    case GETENT_ALL:
			gr = getyellowent();
			if (gr == 0) {
				endyellowent();
				gj->state = GETENT_FILE;
				/* Or maybe GETENT_DONE? */
			} else if (! __strset_in(&gj->ss, gr->gr_name)) {
				/* State is still GETENT_ALL */
				*errp = __NSW_SUCCESS;
				return (grdup_doplus(gj, gr));
			} /* Else state is still GETENT_ALL */
			break;

		    case GETENT_DONE:
			*errp = __NSW_NOTFOUND;
			return (0);
		}
	}
}

static struct group *
do_getgrnam(errp, gj, name)
	int *errp;
	struct grjunk *gj;
	char *name;
{
	struct group *gr;

	while ((gr = compat_fgetgrent(gj->grf)) != 0 || !feof(gj->grf)) {
		if (gr == 0) {
			/* Bad entry but not end of file */
			continue;
		}
		switch (gr->gr_name[0]) {
		    case '+':
			/* "+group" or just "+" for everything */
			grsave(gj, gr);
			if ((gr->gr_name[1] == '\0' ||
			    strcmp(gr->gr_name+1, name) == 0) &&
			    0 != (gr = getnamefromyellow(name))) {
				return (grdup_doplus(gj, gr));
			}
			break;
		    case '-':
			/* "-group" */
			if (strcmp(gr->gr_name + 1, name) == 0) {
				*errp = __NSW_NOTFOUND;
				return (0);
			}
			break;
		    default:
			/* Normal group entry, not "+" or "-" magic */
			if (strcmp(gr->gr_name, name) == 0) {
				return (grdup_basic(gj, gr));
			}
		}
	}
	*errp = __NSW_NOTFOUND;
	return (0);
}

struct group *
_getgrnam(errp, name)
	int *errp;
	char *name;
{
	struct grjunk *gj = getgrjunk();
	struct group *gr;
	int dummy;

/* ====== whaddabout recursion-proofing? */
	*errp = __NSW_SUCCESS;	/* ==== ?? Rely on front-end for this? */
	if (gj == 0) {
		*errp = __NSW_UNAVAIL;
		return (0);
	}
	_setgrent(errp);
	if (*errp == __NSW_UNAVAIL) {
		return (0);
	}
	gr = do_getgrnam(errp, gj, name);
	_endgrent(&dummy);
	return (gr);
}

static struct group *
do_getgrgid(errp, gj, gid)
	int		*errp;
	struct grjunk 	*gj;
	gid_t		gid;
{
	struct group *gr;

	while ((gr = compat_fgetgrent(gj->grf)) != 0 || !feof(gj->grf)) {
		if (gr == 0) {
			/* Bad entry but not end of file */
			continue;
		}
		switch (gr->gr_name[0]) {
		    case '+':
			grsave(gj, gr);
			if (gr->gr_name[1] == '\0') {
				gr = getgidfromyellow(gid);
			} else {
				gr = getnamefromyellow(gr->gr_name + 1);
				if (gr != 0 && gr->gr_gid != gid) {
					gr = 0;
				}
			}

			if (gr != 0) {
				return (grdup_doplus(gj, gr));
			}
			break;

		    case '-':
			if ((gr = getnamefromyellow(gr->gr_name + 1)) != 0 &&
			    gid == gr->gr_gid) {
				*errp = __NSW_NOTFOUND;
				return (0);
			}
			break;

		    default:
			if (gr->gr_gid == gid) {
				return (grdup_basic(gj, gr));
			}
			break;
		}
	}
	*errp = __NSW_NOTFOUND;
	return (0);
}

struct group *
_getgrgid(errp, gid)
	int	*errp;
	gid_t	gid;
{
	struct grjunk *gj = getgrjunk();
	struct group *gr;
	int dummy;

	*errp = __NSW_SUCCESS;	/* ==== ?? Rely on front-end for this? */
	if (gj == 0) {
		*errp = __NSW_UNAVAIL;
		return (0);
	}
	_setgrent(errp);
	if (*errp == __NSW_UNAVAIL) {
		return (0);
	}
	gr = do_getgrgid(errp, gj, gid);
	_endgrent(&dummy);
	return (gr);
}


/* ====================================================================== */

#undef	_getgrnam	/* Unnecessary, but good idiot-proofing */
#undef	_getgrgid
#undef	_getgrent
#undef	_setgrent
#undef	_endgrent

#undef	getgrnam	/* Probably also unnecessary (not defined) */
#undef	getgrgid
#undef	getgrent
#undef	setgrent
#undef	endgrent

#define	getgrnam	getnamefromyellow
#define	getgrgid	getgidfromyellow
#define	getgrent	getyellowent
#define	setgrent	setyellowent
#define	endgrent	endyellowent

/*
 * === front-end code, mindlessly duplicated (and modified in small but
 *   confusing ways) from usr/src/lib/libc/port/gen/getgrnam.c
 */

#include <dlfcn.h>
#include <limits.h>

#include <errno.h>
#include <sys/param.h>

#ifdef	DEBUG
#include <syslog.h>
#endif	DEBUG

#define	CL	':'
#define	CM	','
#define	NL	'\n'
#define	TRUE	1
#define	FALSE	0
#define	MAXGRP 200

static char *line;
static int size;

static struct group *intergrp;
/* ==== It's pretty senseless separating intergrp and agr_mem, but let's */
/*	not try to fix *that* one right now.  Ditto the #define	agr_mem. */
typedef struct _grjunk {
	char	*_agr_mem[MAXGRP];
} grjunk_t;

static grjunk_t *__grjunk;

#define	agr_mem (_gr->_agr_mem)

typedef struct translator {
	struct group *(*grnam)();
	struct group *(*grgid)();
	struct group *(*grgetent)();
	void *(*grsetent)();
	void *(*grendent)();
	char	module_name[_POSIX_PATH_MAX];
	void	*module_handle;
	struct translator	*next;
} translator_t;

typedef struct namgid {
	int	u_type;
	union {
		char *nam;
		gid_t gid;
	} u;
} namgid_t;

#define	INT 1
#define	STRING 2

/* default policy is just "nis" */
#define	DEF_ACTION {1, 0, 0, 0}
static struct __nsw_lookup lkp1
	= { "nis", DEF_ACTION, NULL, NULL};
static struct __nsw_switchconfig group_default
	= { 0, __NSW_GROUP_COMPAT_DB, 1, &lkp1 };

static translator_t *xlate_list = NULL;
static struct __nsw_switchconfig *conf = NULL;
static int set_flag = 0;

/* the following two are directly set/used only by the *ent() routines */
static struct __nsw_lookup *cur_ns = NULL;
static translator_t *cur_xlate;

static translator_t *load_xlate();
static struct group *getgrnamgid();
static struct group *callit();

/*
 * This routine now acts as the user interface that goes through
 * the modules which implement the back-ends for each naming system in
 * the order specified by the configuration, until the name is
 * resolved, a hard error encountered or it runs out of all modules.
 */

static struct group *
getgrgid(gid)
register gid_t gid;
{
	register namgid_t namgid;

	namgid.u_type = INT;
	namgid.u.gid = gid;
	return (getgrnamgid(namgid));
}

static struct group *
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
	return (getgrnamgid(namgid));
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
	return (group);
}

static void
setgrent()
{
	enum __nsw_parse_err pserr;
	int	nserr = __NSW_SUCCESS;
	translator_t *xlate;

	if (!conf &&
		(conf = __nsw_getconfig(__NSW_GROUP_COMPAT_DB,
					&pserr)) == NULL)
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

static struct group *
getgrent()
{
	struct group *gr = NULL;
	int nserr;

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
		return (NULL);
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
		return (gr);
	/*
	 * The getent failed and the action points to the next naming service,
	 * or the policy setter is a weirdo and asked to continue on
	 * success. Again go to the next naming service.
	 */
	if (cur_xlate->grendent)
		(*(cur_xlate->grendent))(&nserr);
	if (cur_ns->next == NULL)
		return (NULL);
	cur_ns = cur_ns->next;
	cur_xlate = load_xlate(&nserr, cur_ns->service_name);
	if (cur_xlate && cur_xlate->grsetent)
		(*(cur_xlate->grsetent))(&nserr);
	goto repeat;
}

static void
endgrent()
{
	int nserr;

	if (cur_xlate && cur_xlate->grendent)
		(*(cur_xlate->grendent))(&nserr);
	cur_ns = NULL;
	cur_xlate = NULL;
	set_flag = 0;
}


/*
 * compat_fgetgrent() should return "+" and "-" entries to us without
 *   complaining.
 * The fgetgrent() in libc/port/gen/getgrnam.c doesn't cut it;
 * rather than doing the right thing (fixing it), I've created yet another
 * copy here and munged it a bit.  Since this is just bolted on, it does
 * things like duplicating data (including all the group members) that we
 * keep up above -- not healthy for performance.
 * ====
 */
static void cleanup();
static struct group *grinterpret();

static struct group *
compat_fgetgrent(f)
FILE *f;
{
	char *p;
	int len;
	long offset;
	char done;

	if (f == 0) {
		return (0);	/* Idiot-proofing */
	}
	if (line == NULL)
		{
		size = BUFSIZ+1;
		if ((line = calloc((unsigned)size, sizeof (char))) == NULL)
			{
			cleanup();
			return (NULL);
			}
		}
	done = FALSE;
	while (!done)
		{
		offset = ftell(f);
		if ((p = fgets(line, size, f)) == NULL)
			return (NULL);
		len = strlen(p);
		if ((len <= size) && (p[len-1] == NL))
			done = TRUE;
		else
			{
/* ==== This code is *very* silly, but leave it alone for now */
			size *= 32;
			if ((line = realloc(line, (unsigned)size * sizeof (char))) == NULL)
				{
				cleanup();
				return (NULL);
				}
			fseek(f, offset, 0);
			}
		}
	return grinterpret(p, 0);
}

static void
cleanup()
{
	if (line != NULL)
		{
		free(line);
		line = NULL;
		}
	/* (void) endgrent();	===== ?? */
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
	return (p);
}

static struct _grjunk *
setgrjunk()
{
	register struct _grjunk *_gr = __grjunk;

	if (_gr == 0) {
		_gr = (struct _grjunk *)calloc(1, sizeof (*__grjunk));
		if (_gr == 0) {
			return (0);
		}
		__grjunk = _gr;
	}
	return (__grjunk);
}

static struct group *
grinterpret(val, len)
	char *val;
{
	char *p;
	register struct _grjunk *_gr = setgrjunk();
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
			int copylen = len < sizeof (line) ?  len : sizeof (line);

			p = line;
			(void) memcpy(p, val, copylen);
			p[copylen] = '\0';
		}

	/*
	 * Set "ypentry" if this entry references the NIS;
	 * if so, null GIDs are allowed (because they will be filled in
	 * from the matching NIS entry).
	 */
	ypentry = (*p == '+' || *p == '-');
	if (!intergrp && ((intergrp = (struct group *)calloc(1, sizeof (struct group))) == NULL))
		return (NULL);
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
	return (intergrp);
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
			return (xlate);
	memset(mp, 0, _POSIX_PATH_MAX);
	sprintf(mp, "%s%s%s", __NSW_LIB, module_name, ".so");
	mod_handle = dlopen(mp, RTLD_LAZY);
	if (mod_handle == NULL) {
		*nserr = __NSW_UNAVAIL;
#ifdef DEBUG
		syslog(LOG_ALERT, "%s\n", dlerror());
#endif
		return (NULL);
	}
	xlate = (translator_t *)malloc(sizeof (translator_t));
	if (xlate == NULL) {
		*nserr = __NSW_UNAVAIL; /* XXX: really means something else ! */
		return (NULL);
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
	*nserr = __NSW_SUCCESS;
	return (xlate);
}

/*
 * Do the actual work of calling the appropriate routine by
 * switching on namgid, return the group if successful;
 * otherwise NULL and error.
 */

static struct group *
callit(xlate, namgid, errp)
	translator_t	*xlate;
	namgid_t	namgid;
	int		*errp;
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
	return (gr);
}
