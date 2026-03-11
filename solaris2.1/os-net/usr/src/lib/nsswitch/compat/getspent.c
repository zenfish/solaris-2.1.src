/*
 *	getspent.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)getspent.c	1.6	92/07/14 SMI"

/*
 * External bindings. These bindings are only available to dynamically
 * linked applications (the normal way). To set these for statically
 * linked applications results in too many instances of the well defined
 * name.
 */
#ifdef	PIC
#pragma weak _getspnam = compat_getspnam
#pragma weak _getspent = compat_getspent
#pragma weak _setspent = compat_setspent
#pragma weak _endspent = compat_endspent
#endif

/*
 * All internal bindings must be to within this file.
 */
#define	_getspnam compat_getspnam
#define	_getspent compat_getspent
#define	_setspent compat_setspent
#define	_endspent compat_endspent

/*
 * lib/nsswitch/compat/getspent.c -- name-service-switch backend for getspnam()
 *   It looks in /etc/shadow; if it finds shadow entries there that begin
 *   with "+" or "-", it consults other services.  By default it uses NIS (YP),
 *   but the user can override this with a "passwd_compat" entry in
 *   /etc/nsswitch.conf, e.g.
 *			passwd_compat: nisplus
 * The main criterion for this code is that it behave in the same way as
 * the code for getpwnam() and friends (in getpwent.c).  Note that it uses
 * the same nsswitch.conf entry, not a separate entry for "shadow_compat".
 *
 * Caveats:
 *    -	More than one source may be specified, with the usual switch semantics,
 *	but having multiple sources here is definitely odd.
 *    -	People who recursively specify "compat" deserve what they get.
 *    -	Entries that begin with "+@" or "-@" are interpreted using
 *	getnetgrent() and innetgr(); these functions always use the
 *	NIS netgroup maps, so the semantics will be pretty weird if
 *	the passwd_compat entry is anything other than "nis".
 */

#include <shadow.h>

#include <nsswitch.h>
#include <malloc.h>
#include <memory.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "compat_common.h"

/*
 * Routines to recursively invoke the "passwd_compat" backend(s).  The
 *   "yellow" in the names is a holdover from the days when YP was the one
 *   and only choice; I can't think of a better name that's succinct.
 */
static void		 setyellowent();
static void 		 endyellowent();
static struct spwd	*getyellowent();
static struct spwd	*getnamefromyellow(const char *);


typedef DEFINE_STR_BUF(struct spwd) spbuf_t;

static struct spjunk {
	FILE		*spf;		/* pointer into /etc/shadow */
	strset_t	ss;
	spbuf_t		buf_norm;	/* Buffer for the result returned    */
					/*   to the frontend		     */
	spbuf_t		buf_plus;	/* Fields from a "+" entry that will */
					/*   override getyellow...() fields. */
	enum {
		GETENT_FILE,
		GETENT_GROUP,
		GETENT_ALL,
		GETENT_DONE
	}		state;
	/*
	 * Cruft for our very own fgetspent().  This has been bolted on late
	 *   in the piece, so buf_norm and buf_plus above don't know anything
	 *   about it;  hence we waste memory and CPU, but so be it.
	 */
	char		in_line[BUFSIZ];
	struct spwd	in_spwd;
} *__spjunk;

#ifdef	DEBUG
static FILE	*logf;	/* Keep separate from spjunk, so can report errors? */
#endif	DEBUG

static struct spwd	*compat_fgetspent(struct spjunk *);

static struct spjunk *
getspjunk()
{
	struct spjunk	*sj = __spjunk;

	if (sj == 0) {
#ifdef	DEBUG
#ifdef undef
		struct stat dummy;
		/* Really want to do this stat(), but can't append */
		/*   sys/stat.h right now, so we'll cheat.  ====== */
		if (stat("/tmp/log_shadow", &dummy) >= 0) {
#else
		if (0 != (logf = fopen("/tmp/log_shadow", "r"))) {
			fclose(logf);
#endif undef
			logf = fopen("/tmp/log_shadow", "a");
			if (logf != 0) {
				setvbuf(logf, NULL, _IOLBF, 80);
				/* Though I think the "80" is ignored */
			}
		}
#endif	DEBUG
		__spjunk = sj = (struct spjunk *)calloc(1, sizeof (*sj));
	}
	return (sj);
}


/*
 * ==== need blurb here
 */

static struct spwd *
spcopy(SRC, OVERRIDE, DST)
	struct spwd	*SRC;
	struct spwd	*OVERRIDE;	/* NULL means just copy *SRC */
	spbuf_t		*DST;
{
	size_t		sp_namp, sp_pwdp;
	DECLARE_VARS(struct spwd)

	/*
	 * Piece together a new spwd struct in DST->str:
====> explain fields
	 */

	USESRC(sp_namp);
	CHOOSE(sp_pwdp);

	GETBUF();

	PUTDST(sp_namp);
	PUTDST(sp_pwdp);

	/* ==== if FAILED then free and return 0? */

	/*
	 * With this definition of SETDST, /etc/shadow can override any of
	 *   the numeric fields returned by the getyellow...() routines;
	 *   that may or may not be a good thing.
	 */
#define	SETDST(field)						\
	if (OVERRIDE != 0 && OVERRIDE->field != -1) {		\
		DST->str.field = OVERRIDE->field;		\
	} else {						\
		DST->str.field = SRC->field;			\
	}

	SETDST(sp_lstchg);
	SETDST(sp_min);
	SETDST(sp_max);
	SETDST(sp_warn);
	SETDST(sp_inact);
	SETDST(sp_expire);
	if (OVERRIDE != 0 && OVERRIDE->sp_flag != 0) {
		/* It just had to be different... ^ */
		DST->str.sp_flag = OVERRIDE->sp_flag;
	} else {
		DST->str.sp_flag = SRC->sp_flag;
	}

	return &DST->str;
}

#ifdef	notdef	/* Not used at present; see _endpwent() */
static void
free_spbufs(sj)
	struct spjunk *sj;
{
	AXEBUF(sj->buf_norm);
	AXEBUF(sj->buf_plus);
}
#endif	notdef

static void
spsave(sj, sp)
	struct spjunk *sj;
	struct spwd   *sp;
{
	(void) spcopy(sp, (struct spwd *)0, &sj->buf_plus);
}

static struct spwd *
spdup_basic(sj, sp)
	struct spjunk *sj;
	struct spwd   *sp;
{
	return spcopy(sp, (struct spwd *)0, &sj->buf_norm);
}

static struct spwd *
spdup_doplus(sj, sp)
	struct spjunk *sj;
	struct spwd *sp;
{
	return spcopy(sp, &sj->buf_plus.str, &sj->buf_norm);
}

void
_setspent(errp)
	int *errp;
{
	struct spjunk *sj = getspjunk();

	*errp = __NSW_SUCCESS;	/* === ?? Rely on front-end for this ?? */
	if (sj == 0) {
		*errp = __NSW_UNAVAIL;
		return;
	}
	sj->state = GETENT_FILE;
	if (sj->spf == 0) {
		sj->spf = fopen(SHADOW, "r");
	} else {
		rewind(sj->spf);
	}
	if (sj->spf == 0) {
		*errp = __NSW_UNAVAIL;
		return;
	}
	/* ==== don't have to do setyellowent(), right? */
	__strset_free(&sj->ss);
}

void
_endspent(errp)
	int	*errp;
{
	struct spjunk *sj = getspjunk();

	*errp = __NSW_SUCCESS;	/* === ?? Rely on front-end for this? */
	if (sj == 0) {
		/* Odd, but don't flag an error on endspent() */
		return;
	}
	sj->state = GETENT_FILE;
	if (sj->spf != 0) {
		(void) fclose(sj->spf);
		sj->spf = 0;
	}
	endyellowent();
	/* free_spbufs(sj);	Breaks assumptions in e.g. /usr/bin/login */
	__strset_free(&sj->ss);
	__ugroup_end_gr();
	/* ==== Are there other data structures to free?  Should we also */
	/*   free the spjunk struct?					 */
}

struct spwd *
_getspent(errp)
	int *errp;
{
	struct spjunk *sj = getspjunk();
	struct spwd   *sp;
	char *user;

	/* ==== Can/should we __strset_free() whenever we find we're */
	/*	about to move to GETENT_DONE ?			     */

#ifdef	DEBUG
	if (logf) {
		fprintf(logf,
			"[%4d] --> getspent(uid %d, euid %d, gid %d, egid %d)\n",
			getpid(), getuid(), geteuid(), getgid(), getegid());
	}
#endif	DEBUG
	if (sj == 0) {
		*errp = __NSW_UNAVAIL;
#ifdef	DEBUG
		if (logf) {
			fprintf(logf,
				"[%4d] <-- getspent UNAVAIL from spjunk\n",
				getpid());
		}
#endif	DEBUG
		return 0;
	}

	for (;;) {
		switch (sj->state) {

		    case GETENT_FILE:
			if (sj->spf == 0 &&
			    (sj->spf = fopen(SHADOW, "r")) == 0) {
				/* State is still GETENT_FILE */
				*errp = __NSW_UNAVAIL;
#ifdef	DEBUG
		if (logf) {
			fprintf(logf,
				"[%4d] <-- getspent UNAVAIL (fopen refused)\n",
				getpid());
		}
#endif	DEBUG
				return 0;
			}
			sp = compat_fgetspent(sj);
			if (sp == 0) {
				if (feof(sj->spf)) {
					sj->state = GETENT_DONE;
					*errp = __NSW_NOTFOUND;
#ifdef	DEBUG
		if (logf) {
			fprintf(logf,
				"[%4d] <-- getspent UNAVAIL (fgetspent = 0)\n",
				getpid());
		}
#endif	DEBUG
					return 0;
				} else {
					continue;
				}
			}
			switch (sp->sp_namp[0]) {
			    case '+':
				spsave(sj, sp);
				if (sp->sp_namp[1] == '@' &&
				    ! __ugroup_all_in(sp->sp_namp + 2)) {
					__ugroup_set_gr(sp->sp_namp + 2);
					sj->state = GETENT_GROUP;
				} else if (sp->sp_namp[1] == '\0' ||
					    sp->sp_namp[1] == '@') {
					setyellowent();
					sj->state = GETENT_ALL;
				} else if (! __strset_in(&sj->ss,
							    sp->sp_namp+1) &&
					    0 != (sp = getnamefromyellow
						    (sp->sp_namp + 1))) {
					/* State is still GETENT_FILE */
					*errp = __NSW_SUCCESS;
#ifdef	DEBUG
		if (logf) {
			fprintf(logf,
				"[%4d] <-- getspent SUCCESS (+user)\n",
				getpid());
		}
#endif	DEBUG
					return spdup_doplus(sj, sp);
				} /* Else state is still GETENT_FILE */
				break;
			    case '-':
				if (sp->sp_namp[1] == '@') {
					if (__ugroup_all_in(sp->sp_namp+2)) {
						/* everybody was subtracted */
						sj->state = GETENT_DONE;
#ifdef	DEBUG
		if (logf) {
			fprintf(logf,
				"[%4d] <-- getspent NOTFOUND (-@*)\n",
				getpid());
		}
#endif	DEBUG
						*errp = __NSW_NOTFOUND;
						return 0;
					} else {
						__ugroup_set_gr(sp->sp_namp+2);
						while (__ugroup_next_u(&user)){
							__strset_add(&sj->ss,
								    user);
						}
						__ugroup_end_gr();
					}
				} else {
					__strset_add(&sj->ss, sp->sp_namp+1);
				}
				/* State is still GETENT_FILE */
				break;
			    default:
				if (! __strset_in(&sj->ss, sp->sp_namp)) {
					/* State is still GETENT_FILE */
					*errp = __NSW_SUCCESS;
#ifdef	DEBUG
		if (logf) {
			fprintf(logf,
				"[%4d] <-- getspent SUCCESS (vanilla)\n",
				getpid());
		}
#endif	DEBUG
					return spdup_basic(sj, sp);
				}
				break;
			}
			break;

		    case GETENT_ALL:
			sp = getyellowent();
			if (sp == 0) {
				endyellowent();
				sj->state = GETENT_FILE;
				/* Or maybe GETENT_DONE? */
			} else if (! __strset_in(&sj->ss, sp->sp_namp)) {
				/* State is still GETENT_ALL */
				*errp = __NSW_SUCCESS;
#ifdef	DEBUG
		if (logf) {
			fprintf(logf,
				"[%4d] <-- getspent SUCCESS (ALL)\n",
				getpid());
		}
#endif	DEBUG
				return spdup_doplus(sj, sp);
			} /* Else state is still GETENT_ALL */
			break;

		    case GETENT_GROUP:
			if (__ugroup_next_u(&user) == 0) {
				__ugroup_end_gr();
				sj->state = GETENT_FILE;
			} else if (! __strset_in(&sj->ss, user) &&
				    0 != (sp = getnamefromyellow(user))) {
				/* State is still GETENT_GROUP */
				*errp = __NSW_SUCCESS;
#ifdef	DEBUG
		if (logf) {
			fprintf(logf,
				"[%4d] <-- getspent SUCCESS (+@)\n",
				getpid());
		}
#endif	DEBUG
				return spdup_doplus(sj, sp);
			}
			/* State is still GETENT_GROUP */
			break;

		    case GETENT_DONE:
			*errp = __NSW_NOTFOUND;
#ifdef	DEBUG
		if (logf) {
			fprintf(logf,
				"[%4d]<-- getspent NOTFOUND (All Done)\n",
				getpid());
		}
#endif	DEBUG
			return 0;
		}

	}
}

static struct spwd *
do_getspnam(errp, sj, name)
	int *errp;
	struct spjunk *sj;
	char *name;
{
	struct spwd *sp;

	while ((sp = compat_fgetspent(sj)) != 0 || !feof(sj->spf)) {
		if (sp == 0) {
			/* Bad entry but not end of file */
			continue;
		}
		switch (sp->sp_namp[0]) {
		    case '+':
			spsave(sj, sp);
			/*
			 * Possible optimization, not done at present:
			 *   If we have do a getnamefromyellow(name) but don't
			 *   immediately return the result, keep the bits
			 *   around for the next '+' entry we encounter.
			 */
			if (sp->sp_namp[1] == '@') {
				char group[256];

				strncpy(group, sp->sp_namp + 2, sizeof group);

				if (0 != (sp = getnamefromyellow(name)) &&
				    ! __ugroup_in(group, name)) {
					sp = 0;
				}
			} else if (sp->sp_namp[1] == '\0' ||
				    strcmp(sp->sp_namp+1, name) == 0) {
				sp = getnamefromyellow(name);
			} else {
				sp = 0;
			}
			if (sp != 0) {
				return spdup_doplus(sj, sp);
			}
			break;
		    case '-':
			/*
			 * With the logic below, "-foo" or "-@bar" (where the
			 *   netgroup "bar" contains the user "foo") will
			 *   disable even a local entry for "foo" that occurs
			 *   later in /etc/shadow.  Pretty weird, but it's
			 *   what the YP code has done since day 1.  If you
			 *   insist on using "-" entries, put them after any
			 *   local entries.
			 */
			if (sp->sp_namp[1] == '@') {
				/* "-@group" */
				if (__ugroup_in(sp->sp_namp+2, name)) {
					*errp = __NSW_NOTFOUND;
					return 0;
				}
			} else if (strcmp(sp->sp_namp+1, name) == 0) {
				/* "-user" */
				*errp = __NSW_NOTFOUND;
				return 0;
			}
			break;
		    default:
			/* Normal shadow entry, not "+" or "-" magic */
			if (strcmp(sp->sp_namp, name) == 0) {
				return spdup_basic(sj, sp);
			}
		}
	}
	*errp = __NSW_NOTFOUND;
	return 0;
}

struct spwd *
_getspnam(errp, name)
	int *errp;
	char *name;
{
	struct spjunk *sj = getspjunk();
	struct spwd   *sp;
	int dummy;

/* ====== whaddabout recursion-proofing? */
#ifdef	DEBUG
	if (logf) {
		fprintf(logf,
			"[%4d] --> getspnam(uid %d, euid %d, gid %d, egid %d)\n",
			getpid(), getuid(), geteuid(), getgid(), getegid());
	}
#endif	DEBUG
	*errp = __NSW_SUCCESS;	/* ==== ?? Rely on front-end for this? */
	if (sj == 0) {
		*errp = __NSW_UNAVAIL;
#ifdef	DEBUG
		if (logf) {
			fprintf(logf,
				"[%4d] <-- getspnam UNAVAIL from spjunk\n",
				getpid());
		}
#endif	DEBUG
		return 0;
	}
	_setspent(errp);
	if (*errp == __NSW_UNAVAIL) {
#ifdef	DEBUG
		if (logf) {
			fprintf(logf,
				"[%4d] <-- getspnam UNAVAIL from setspent\n",
				getpid());
		}
#endif	DEBUG
		return 0;
	}
	sp = do_getspnam(errp, sj, name);
#ifdef	DEBUG
	if (logf) {
		int pid = getpid();
		fprintf(logf, "[%4d] <-- getspnam %d 0x%08x\n",
			pid, *errp, sp);
		if (sp != 0) {
			fprintf(logf,
		"[%4d] ... 0x%08x 0x%08x %d %d %d %d %d %d %d\n",
				pid, sp->sp_namp, sp->sp_pwdp, sp->sp_lstchg,
				sp->sp_min, sp->sp_max, sp->sp_warn,
				sp->sp_inact, sp->sp_expire, sp->sp_flag);
			fprintf(logf, "[%4d] ... \"%s\"  \"%s\"\n",
				pid, sp->sp_namp, sp->sp_pwdp);
		}
	}
#endif	DEBUG
	_endspent(&dummy);
	return sp;
}

/* ====================================================================== */

#undef	_getspnam	/* Unnecessary, but good idiot-proofing */
#undef	_getspent
#undef	_setspent
#undef	_endspent

#undef	getspnam	/* Probably also unnecessary (not defined) */
#undef	getspent
#undef	setspent
#undef	endspent

#define	getspnam	getnamefromyellow
#define	getspent	getyellowent
#define	setspent	setyellowent
#define	endspent	endyellowent

/*
 * === front-end code, mindlessly duplicated (and modified in small but
 *   confusing ways) from usr/src/lib/libc/port/gen/getspent.c
 */

#include <dlfcn.h>
#include <limits.h>

#include <errno.h>

#ifdef	DEBUG2
#include <syslog.h>
#endif	DEBUG2

typedef struct translator {
	struct spwd *(*spnam)();
	struct spwd *(*spgetent)();
	void *(*spsetent)();
	void *(*spendent)();
	char	module_name[_POSIX_PATH_MAX];
	void	*module_handle;
	struct translator *next;
} translator_t;

/* default policy is just "nis" */
#define	DEF_ACTION {1, 0, 0, 0}
static struct __nsw_lookup lkp1
	= { "nis", DEF_ACTION, NULL, NULL};
static struct __nsw_switchconfig spwd_default
	= { 0, __NSW_PASSWD_COMPAT_DB, 1, &lkp1 };

static translator_t *xlate_list = NULL;
static struct __nsw_switchconfig *conf = NULL;
static int set_flag = 0;

/* the following two are directly set/used only by the *ent() routines */
static struct __nsw_lookup *cur_ns = NULL;
static translator_t *cur_xlate;

static char *spskip();

#ifdef undef	/* ==== */
static FILE *spf = NULL;
static char *line = 0;
static struct spwd spwd;
#endif undef

static translator_t *load_xlate();
static struct spwd *callit();

/*
 * This routine now acts as the user interface that goes through
 * the modules which implement the back-ends for each naming system in
 * the order specified by the configuration, until the name is
 * resolved, a hard error encountered or it runs out of all modules.
 */

static struct spwd *
getspnam(name)
#ifdef __STDC__
register const char *name;
#else
register char *name;
#endif
{
	struct	translator   *xlate; /* pointer to translator list */
	char	*cur_module;
	struct	__nsw_lookup *lkp;
	struct	spwd *spwd = NULL;
	int	nserr;

	setspent();
	for (lkp = conf->lookups; lkp; lkp = lkp->next) {
		cur_module = lkp->service_name;
		nserr = __NSW_SUCCESS;
		xlate = load_xlate(&nserr, cur_module);
		if (!xlate && __NSW_ACTION(lkp, nserr) == __NSW_RETURN)
			break;
		if (!xlate)
			continue;
		nserr = __NSW_SUCCESS;
		spwd = callit(xlate, name, &nserr);
		if (__NSW_ACTION(lkp, nserr) == __NSW_RETURN)
			break;
	}
	/* __nsw_freeconfig(conf); free mem */
	endspent();
	return (spwd);
}

static void
setspent()
{
	enum __nsw_parse_err pserr;
	int	nserr = __NSW_SUCCESS;
	translator_t *xlate;

	if (!conf &&
		(conf = __nsw_getconfig(__NSW_PASSWD_COMPAT_DB,
					&pserr)) == NULL)
		conf = &spwd_default;
	/*
	 * if getspent was the previous call and it was in the
	 * naming service other than the "first" one, "endspent" it
	 * and reset the current naming service to the first one.
	 */
	if (cur_ns && (cur_ns != conf->lookups)) {
		xlate = load_xlate(&nserr, cur_ns->service_name);
		if (xlate && xlate->spendent)
			(*(xlate->spendent))(&nserr);
	}
	/*
	 * set the first naming service as the current one, and
	 * load its op vector.
	 */
	cur_ns = conf->lookups;
	if (cur_ns) {
		cur_xlate = load_xlate(&nserr, cur_ns->service_name);
		if (cur_xlate && cur_xlate->spsetent)
			(*(cur_xlate->spsetent))(&nserr);
	} else
		cur_xlate = NULL;
	set_flag = 1;
}

static struct spwd *
getspent()
{
	struct spwd *sp = NULL;
	int nserr;

	if (!set_flag)
		setspent();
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
		|| (!cur_xlate->spgetent
			&& __NSW_ACTION(cur_ns, __NSW_UNAVAIL) == __NSW_CONTINUE)) {
		cur_ns = cur_ns->next;
		nserr = __NSW_SUCCESS;
		cur_xlate = load_xlate(&nserr, cur_ns->service_name);
		goto repeat;
	}
	nserr = __NSW_SUCCESS;
	if (cur_xlate->spgetent)
		sp = (*(cur_xlate->spgetent))(&nserr);
	else
		nserr = __NSW_UNAVAIL;
	if (__NSW_ACTION(cur_ns, nserr) == __NSW_RETURN)
		return (sp);
	/*
	 * The getent failed and the action points to the next naming service,
	 * or the policy setter is a weirdo and asked to continue on
	 * success. Again go to the next naming service.
	 */
	if (cur_xlate->spendent)
		(*(cur_xlate->spendent))(&nserr);
	if (cur_ns->next == NULL)
		return (NULL);
	cur_ns = cur_ns->next;
	cur_xlate = load_xlate(&nserr, cur_ns->service_name);
	if (cur_xlate && cur_xlate->spsetent)
		(*(cur_xlate->spsetent))(&nserr);
	goto repeat;
}

static void
endspent()
{
	int nserr;

	if (cur_xlate && cur_xlate->spendent)
		(*(cur_xlate->spendent))(&nserr);
	cur_ns = NULL;
	cur_xlate = NULL;
	set_flag = 0;
}


/*
 * compat_fgetspent() should return "+" and "-" entries without complaining.
 *
 * The fgetspent() in libc/port/gen/getspent.c is too rigid ("+" won't cut it;
 * you have to follow it with a herd of colons);  rather than doing the right
 * thing (fixing it), I've created yet another copy here and munged it a bit.
 * Since this is just bolted on, it does things like having its own file-
 * static variables and saving state that we'll save anyway in spcopy().
 *
 * ==== this version doesn't log errors to syslog;  ?? should rehabilitate the
 *	previous compat/getspent.c which did do this.
 */

static struct spwd *
compat_fgetspent(sj)
	struct spjunk	*sj;
{
	FILE		*f = sj->spf;
	char		*p;
	char		*end;
	long		x;
	int		ypentry;

	if (f == 0) {
		return 0;	/* Idiot-proofing */
	}
	p = fgets(sj->in_line, sizeof (sj->in_line), f);
	if (p == NULL) {
		return (NULL);
	}
	/* ====== Check for overly long lines */

	/* Set and forget defaults */
	sj->in_spwd.sp_pwdp	= "";
	sj->in_spwd.sp_lstchg	= -1;
	sj->in_spwd.sp_min	= -1;
	sj->in_spwd.sp_max	= -1;
	sj->in_spwd.sp_warn	= -1;
	sj->in_spwd.sp_inact	= -1;
	sj->in_spwd.sp_expire	= -1;
	sj->in_spwd.sp_flag	=  0;	/* There's one in every bunch */

	/*
	 * The language we thing we're meant to parse for:
	 *   Normal entries must have a non-blank sp_namp field and must have
	 *	the full complement of colons (8, or 4 for some old format).
	 *      All other fields may be blank, but if non-blank they must be
	 *	valid (no garbage in numeric fields, and no trailing
	 *	whitespace).
	 *   YP entries ("+"/"-") may be the same as normal entries, or they
	 *	may consist of just a sp_namp field.
	 * This means that malformed entries such as "-shannon:" will be
	 * ignored, so shannon won't be kept off the system; is this OK?
	 */
	ypentry = (*p == '+') || (*p == '-');

	sj->in_spwd.sp_namp = p;
	p = spskip(p);
	if (sj->in_spwd.sp_namp[0] == '\0') {
		return NULL;			/* ==== right? */
	}
	if (*p == '\0') {
		return (ypentry ? &sj->in_spwd : NULL);
	}
	sj->in_spwd.sp_pwdp = p;
	p = spskip(p);

	x = strtol(p, &end, 10);
	if (*end != ':') {
		/* check for extraneous characters */
		return (NULL);		/* === Overly severe? */
	}
	if (end != p) {
		sj->in_spwd.sp_lstchg = x;
	}
	p = end + 1;

	x = strtol(p, &end, 10);
	if (*end != ':') {
		return (NULL);
	}
	if (end != p) {
		sj->in_spwd.sp_min = x;
	}
	p = end + 1;

	x = strtol(p, &end, 10);
	if (*end != ':' && *end != '\n') {
		return (NULL);
	}
	if (end != p) {
		sj->in_spwd.sp_max = x;
	}
	/* check for old shadow format file */
	if (*end == '\n') {
		return (&sj->in_spwd);
	}
	p = end + 1;

	x = strtol(p, &end, 10);
	if (*end != ':') {
		return (NULL);
	}
	if (end != p) {
		sj->in_spwd.sp_warn = x;
	}
	p = end + 1;

	x = strtol(p, &end, 10);
	if (*end != ':') {
		return (NULL);
	}
	if (end != p) {
		sj->in_spwd.sp_inact = x;
	}
	p = end + 1;

	x = strtol(p, &end, 10);
	if (*end != ':') {
		return (NULL);
	}
	if (end != p) {
		sj->in_spwd.sp_expire = x;
	}
	p = end + 1;

	x = strtol(p, &end, 10);
	if (*end != '\n' && *end != ':') {
		/* ====     ^^^^^^^^^^^ Is this leniency worthwhile? */
		return (NULL);
	}
	if (end != p) {
		sj->in_spwd.sp_flag = x;
	}

	return (&sj->in_spwd);
}

static char *
spskip(p)
register char *p;
{
	while (*p && *p != ':' && *p != '\n')
		++p;
	if (*p == '\n')
		*p = '\0';
	else if (*p)
		*p++ = '\0';
	return (p);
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
#ifdef DEBUG2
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
	xlate->spnam = (struct spwd *(*)())dlsym(mod_handle, "_getspnam");
	xlate->spgetent = (struct spwd *(*)())dlsym(mod_handle, "_getspent");
	xlate->spsetent = (void *(*)())dlsym(mod_handle, "_setspent");
	xlate->spendent = (void *(*)())dlsym(mod_handle, "_endspent");
	*nserr = __NSW_SUCCESS;
	return (xlate);
}

/*
 * Do the actual work of calling backend routines.
 * return the spwd if successful;
 * otherwise NULL and error.
 */

static struct spwd *
callit(xlate, name, errp)
	translator_t	*xlate;
	const char	*name;
	int		*errp;
{
	struct spwd *sp = NULL;
#ifdef DEBUG2
	char *dl;
#endif

	*errp = __NSW_SUCCESS;
	if (!(xlate->spnam))
		*errp = __NSW_UNAVAIL;
	else
		sp = (*(xlate->spnam))(errp, name);
#ifdef DEBUG2
	dl = dlerror();
	if (dl)
		syslog(LOG_ALERT, "getspnam: backend %s\n", dl);
#endif
	return (sp);
}
