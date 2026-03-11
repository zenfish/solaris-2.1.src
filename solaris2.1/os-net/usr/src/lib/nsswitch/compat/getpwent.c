/*
 *	getpwent.c
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)getpwent.c	1.6	92/07/14 SMI"

/*
 * External bindings. These bindings are only available to dynamically
 * linked applications (the normal way). To set these for statically
 * linked applications results in too many instances of the well defined
 * name.
 */
#ifdef	PIC
#pragma weak _getpwnam = compat_getpwnam
#pragma weak _getpwuid = compat_getpwuid
#pragma weak _getpwent = compat_getpwent
#pragma weak _setpwent = compat_setpwent
#pragma weak _endpwent = compat_endpwent
#endif

/*
 * All internal bindings must be to within this file.
 */
#define	_getpwnam compat_getpwnam
#define	_getpwuid compat_getpwuid
#define	_getpwent compat_getpwent
#define	_setpwent compat_setpwent
#define	_endpwent compat_endpwent

/*
 * lib/nsswitch/compat/getpwent.c -- name-service-switch backend for getpwnam()
 *   et al that does 4.x compatibility.  It looks in /etc/passwd; if it finds
 *   passwd entries there that begin with "+" or "-", it consults other
 *   services.  By default it uses NIS (YP), but the user can override this
 *   with a "passwd_compat" entry in /etc/nsswitch.conf, e.g.
 *			passwd_compat: nisplus
 *
 * This code tries to produce the same results as the 4.x code, even when
 *   the latter seems ill thought-out (mostly in the handling of netgroups,
 *   "-", and the combination thereof).  Bug-compatible, in other words.
 *   Though we do try to be more reasonable about the format of "+" and "-"
 *   entries here, i.e. you don't have to pad them with spurious colons and
 *   bogus uid/gid values.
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

#include <pwd.h>
#include <shadow.h>		/* For PASSWD (pathname to passwd file) */

#include <nsswitch.h>
#include <malloc.h>
#include <memory.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "compat_common.h"

static struct passwd	*compat_fgetpwent(FILE *);

/*
 * Routines to recursively invoke the "passwd_compat" backend(s).  The
 *   "yellow" in the names is a holdover from the days when YP was the one
 *   and only choice; I can't think of a better name that's succinct.
 */
static void		setyellowent();
static void		endyellowent();
static struct passwd	*getyellowent();
static struct passwd	*getnamefromyellow(const char *);
static struct passwd	*getuidfromyellow (uid_t);


typedef DEFINE_STR_BUF(struct passwd) pwbuf_t;

static struct pwjunk {
	FILE		*pwf;		/* pointer into /etc/passwd */
	strset_t	ss;
	pwbuf_t		buf_norm;	/* Buffer for the result returned    */
					/*   to the frontend		     */
	pwbuf_t		buf_plus;	/* Fields from a "+" entry that will */
					/*   override getyellow...() fields. */
	enum {
		GETENT_FILE,
		GETENT_GROUP,
		GETENT_ALL,
		GETENT_DONE
	}		 state;
} *__pwjunk;

static struct pwjunk *
getpwjunk()
{
	struct pwjunk *pj = __pwjunk;

	if (pj == 0) {
		__pwjunk = pj = (struct pwjunk *) calloc(1, sizeof (*pj));
	}
	return (pj);
}


/*
 * ==== need blurb here
 */

static struct passwd *
pwcopy(SRC, OVERRIDE, DST)
	struct passwd	*SRC;
	struct passwd	*OVERRIDE;	/* NULL means just copy *SRC */
	pwbuf_t		*DST;
{
	size_t		pw_name, pw_passwd, pw_gecos, pw_dir, pw_shell,
			pw_age, pw_comment;

	DECLARE_VARS(struct passwd)

	/*
	 * Piece together a new passwd struct in DST->str:
	 *   pw_uid and pw_gid always come from *SRC; they're integers, so
	 *	can simply be assigned,
	 *   pw_name always comes from *SRC.  It's a string, so we save a
	 *	copy in DST->buf and point pw_name at that copy (we could
	 *	probably assume that *SRC won't change and thus save ourselves
	 *	a malloc and string copy, but we'll play it safe).
	 *   pw_passwd, pw_age (?), pw_gecos, pw_comment(?), pw_dir and
	 *	pw_shell are overridden by the values in *OVERRIDE if they
	 *	were non-empty (it is assumed that the values in *OVERRIDE
	 *	are stored somewhere safe, so we don't re-copy them).
	 *	If overriding doesn't occur, we treat these fields in
	 *	the same way as pw_name.
	 */

	USESRC(pw_name	 );
	CHOOSE(pw_passwd );
	CHOOSE(pw_gecos	 );
	CHOOSE(pw_dir	 );
	CHOOSE(pw_shell	 );
	CHOOSE(pw_age	 );
	CHOOSE(pw_comment);

	GETBUF();

	PUTDST(pw_name	 );
	PUTDST(pw_passwd );
	PUTDST(pw_gecos	 );
	PUTDST(pw_dir	 );
	PUTDST(pw_shell	 );
	PUTDST(pw_age	 );
	PUTDST(pw_comment);

	/* ==== if FAILED then free and return 0? */

	DST->str.pw_uid = SRC->pw_uid;	/* uid and gid can't be overridden */
	DST->str.pw_gid = SRC->pw_gid;

	return (&DST->str);
}

#ifdef	notdef	/* Not used at present; see _endpwent() */
static void
free_pwbufs(pj)
	struct pwjunk *pj;
{
	AXEBUF(pj->buf_norm);
	AXEBUF(pj->buf_plus);
}
#endif	notdef

static void
pwsave(pj, pw)
	struct pwjunk *pj;
	struct passwd *pw;
{
	(void) pwcopy(pw, (struct passwd *)0, &pj->buf_plus);
	/* This copies a few things we don't need (chiefly pw_name), but */
	/*   the inefficiency should be slight				 */
}

static struct passwd *
pwdup_basic(pj, pw)
	struct pwjunk *pj;
	struct passwd *pw;
{
	return (pwcopy(pw, (struct passwd *)0, &pj->buf_norm));
}

static struct passwd *
pwdup_doplus(pj, pw)
	struct pwjunk *pj;
	struct passwd *pw;
{
	return (pwcopy(pw, &pj->buf_plus.str, &pj->buf_norm));
}

void
_setpwent(errp)
	int *errp;
{
	struct pwjunk *pj = getpwjunk();

	*errp = __NSW_SUCCESS;	/* === ?? Rely on front-end for this ?? */
	if (pj == 0) {
		*errp = __NSW_UNAVAIL;
		return;
	}
	pj->state = GETENT_FILE;
	if (pj->pwf == 0) {
		pj->pwf = fopen(PASSWD, "r");
	} else {
		rewind(pj->pwf);
	}
	if (pj->pwf == 0) {
		*errp = __NSW_UNAVAIL;
		return;
	}
	/* ==== don't have to do setyellowent(), right? */
	__strset_free(&pj->ss);
}

void
_endpwent(errp)
	int	*errp;
{
	struct pwjunk *pj = getpwjunk();

	*errp = __NSW_SUCCESS;	/* === ?? Rely on front-end for this? */
	if (pj == 0) {
		/* Odd, but don't flag an error on endpwent() */
		return;
	}
	pj->state = GETENT_FILE;
	if (pj->pwf != 0) {
		(void) fclose(pj->pwf);
		pj->pwf = 0;
	}
	endyellowent();
	/* free_pwbufs(pj);	Breaks assumptions in e.g. /usr/bin/login */
	__strset_free(&pj->ss);
	__ugroup_end_gr();
	/* ==== Are there other data structures to free?  Should we also */
	/*   free the pwjunk struct?					 */
}

struct passwd *
_getpwent(errp)
	int *errp;
{
	struct pwjunk *pj = getpwjunk();
	struct passwd *pw;
	char *user;

	/* ==== Can/should we __strset_free() whenever we find we're */
	/*	about to move to GETENT_DONE ?			     */

	if (pj == 0) {
		*errp = __NSW_UNAVAIL;
		return (0);
	}

	for (;;) {
		switch (pj->state) {

		    case GETENT_FILE:
			if (pj->pwf == 0 &&
			    (pj->pwf = fopen(PASSWD, "r")) == 0) {
				/* State is still GETENT_FILE */
				*errp = __NSW_UNAVAIL;
				return (0);
			}
			pw = compat_fgetpwent(pj->pwf);
			if (pw == 0) {
				if (feof(pj->pwf)) {
					pj->state = GETENT_DONE;
					*errp = __NSW_NOTFOUND;
					return (0);
				} else {
					continue;
				}
			}
			switch (pw->pw_name[0]) {
			    case '+':
				pwsave(pj, pw);
				if (pw->pw_name[1] == '@' &&
				    ! __ugroup_all_in(pw->pw_name + 2)) {
					__ugroup_set_gr(pw->pw_name + 2);
					pj->state = GETENT_GROUP;
				} else if (pw->pw_name[1] == '\0' ||
					    pw->pw_name[1] == '@') {
					setyellowent();
					pj->state = GETENT_ALL;
				} else if (! __strset_in(&pj->ss,
							pw->pw_name+1) &&
					    0 != (pw = getnamefromyellow
						    (pw->pw_name + 1))) {
					/* State is still GETENT_FILE */
					*errp = __NSW_SUCCESS;
					return (pwdup_doplus(pj, pw));
				} /* Else state is still GETENT_FILE */
				break;
			    case '-':
				if (pw->pw_name[1] == '@') {
					if (__ugroup_all_in(pw->pw_name+2)) {
						/* everybody was subtracted */
						pj->state = GETENT_DONE;
						*errp = __NSW_NOTFOUND;
						return (0);
					} else {
						__ugroup_set_gr(pw->pw_name+2);
						while (__ugroup_next_u(&user)){
							__strset_add(&pj->ss,
								    user);
						}
						__ugroup_end_gr();
					}
				} else {
					__strset_add(&pj->ss, pw->pw_name+1);
				}
				/* State is still GETENT_FILE */
				break;
			    default:
				if (! __strset_in(&pj->ss, pw->pw_name)) {
					/* State is still GETENT_FILE */
					*errp = __NSW_SUCCESS;
					return (pwdup_basic(pj, pw));
				}
				break;
			}
			break;

		    case GETENT_ALL:
			pw = getyellowent();
			if (pw == 0) {
				endyellowent();
				pj->state = GETENT_FILE;
				/* Or maybe GETENT_DONE? */
			} else if (! __strset_in(&pj->ss, pw->pw_name)) {
				/* State is still GETENT_ALL */
				*errp = __NSW_SUCCESS;
				return (pwdup_doplus(pj, pw));
			} /* Else state is still GETENT_ALL */
			break;

		    case GETENT_GROUP:
			if (__ugroup_next_u(&user) == 0) {
				__ugroup_end_gr();
				pj->state = GETENT_FILE;
			} else if (! __strset_in(&pj->ss, user) &&
				    0 != (pw = getnamefromyellow(user))) {
				/* State is still GETENT_GROUP */
				*errp = __NSW_SUCCESS;
				return (pwdup_doplus(pj, pw));
			}
			/* State is still GETENT_GROUP */
			break;

		    case GETENT_DONE:
			*errp = __NSW_NOTFOUND;
			return (0);
		}

	}
}

static struct passwd *
do_getpwnam(errp, pj, name)
	int *errp;
	struct pwjunk *pj;
	char *name;
{
	struct passwd *pw;

	while ((pw = compat_fgetpwent(pj->pwf)) != 0 || !feof(pj->pwf)) {
		if (pw == 0) {
			/* Bad entry but not end of file */
			continue;
		}
		switch (pw->pw_name[0]) {
		    case '+':
			pwsave(pj, pw);
			/*
			 * Possible optimization, not done at present:
			 *   If we have do a getnamefromyellow(name) but don't
			 *   immediately return the result, keep the bits
			 *   around for the next '+' entry we encounter.
			 */
			if (pw->pw_name[1] == '@') {
				char group[256];

				strncpy(group, pw->pw_name+2, sizeof (group));

				if (0 != (pw = getnamefromyellow(name)) &&
				    ! __ugroup_in(group, name)) {
					pw = 0;
				}
			} else if (pw->pw_name[1] == '\0' ||
				    strcmp(pw->pw_name+1, name) == 0) {
				pw = getnamefromyellow(name);
			} else {
				pw = 0;
			}
			if (pw != 0) {
				return (pwdup_doplus(pj, pw));
			}
			break;
		    case '-':
			/*
			 * With the logic below, "-foo" or "-@bar" (where the
			 *   netgroup "bar" contains the user "foo") will
			 *   disable even a local entry for "foo" that occurs
			 *   later in /etc/passwd.  Pretty weird, but it's
			 *   what the YP code has done since day 1.  If you
			 *   insist on using "-" entries, put them after any
			 *   local entries.
			 */
			if (pw->pw_name[1] == '@') {
				/* "-@group" */
				if (__ugroup_in(pw->pw_name+2, name)) {
					*errp = __NSW_NOTFOUND;
					return (0);
				}
			} else if (strcmp(pw->pw_name+1, name) == 0) {
				/* "-user" */
				*errp = __NSW_NOTFOUND;
				return (0);
			}
			break;
		    default:
			/* Normal passwd entry, not "+" or "-" magic */
			if (strcmp(pw->pw_name, name) == 0) {
				return (pwdup_basic(pj, pw));
			}
		}
	}
	*errp = __NSW_NOTFOUND;
	return (0);
}

struct passwd *
_getpwnam(errp, name)
	int *errp;
	char *name;
{
	struct pwjunk *pj = getpwjunk();
	struct passwd *pw;
	int dummy;

/* ====== whaddabout recursion-proofing? */
	*errp = __NSW_SUCCESS;	/* ==== ?? Rely on front-end for this? */
	if (pj == 0) {
		*errp = __NSW_UNAVAIL;
		return (0);
	}
	_setpwent(errp);
	if (*errp == __NSW_UNAVAIL) {
		return (0);
	}
	pw = do_getpwnam(errp, pj, name);
	_endpwent(&dummy);
	return (pw);
}

static struct passwd *
do_getpwuid(errp, pj, uid)
	int		*errp;
	struct pwjunk	*pj;
	uid_t		uid;
{
	struct passwd *pw;

	while ((pw = compat_fgetpwent(pj->pwf)) != 0 || !feof(pj->pwf)) {
		if (pw == 0) {
			/* Bad entry but not end of file */
			continue;
		}
		switch (pw->pw_name[0]) {
		    case '+':
			pwsave(pj, pw);
			if (pw->pw_name[1] == '@') {
				char group[256];

				strncpy(group, pw->pw_name+2, sizeof (group));

				pw = getuidfromyellow(uid);
				if (pw &&
				    ! __ugroup_in(group, pw->pw_name)) {
					pw = 0;
				}
			} else if (pw->pw_name[1] == '\0') {
				pw = getuidfromyellow(uid);
			} else {
				pw = getnamefromyellow(pw->pw_name + 1);
				if (pw != 0 && pw->pw_uid != uid) {
					pw = 0;
				}
			}

			if (pw != 0) {
				return (pwdup_doplus(pj, pw));
			}
			break;

		    case '-':
			if (pw->pw_name[1] == '@') {
				char group[256];

				(void) strcpy(group, pw->pw_name + 2);

				pw = getuidfromyellow(uid);
				/*
				 * There's arguably a hole here if we have
				 * multiple usernames with the same uid and
				 * the netgroup contains only some of those
				 * usernames, but the fix (checking the uids
				 * of all users in the group) seems extreme.
				 */
				if (pw &&
				    __ugroup_in(group, pw->pw_name)) {
					*errp = __NSW_NOTFOUND;
					return (0);
				}
			} else if ((pw = getnamefromyellow(pw->pw_name + 1))
				    != 0 &&
				    uid == pw->pw_uid) {
				*errp = __NSW_NOTFOUND;
				return (0);
			}
			break;

		    default:
			if (pw->pw_uid == uid) {
				return (pwdup_basic(pj, pw));
			}
			break;
		}
	}
	*errp = __NSW_NOTFOUND;
	return (0);
}

struct passwd *
_getpwuid(errp, uid)
	int	*errp;
	uid_t	uid;
{
	struct pwjunk *pj = getpwjunk();
	struct passwd *pw;
	int dummy;

	*errp = __NSW_SUCCESS;	/* === ?? Rely on front-end for this? */
	if (pj == 0) {
		*errp = __NSW_UNAVAIL;
		return (0);
	}
	_setpwent(errp);
	if (*errp == __NSW_UNAVAIL) {
		return (0);
	}
	pw = do_getpwuid(errp, pj, uid);
	_endpwent(&dummy);
	return (pw);
}

/* ====================================================================== */

#undef	_getpwnam	/* Unnecessary, but good idiot-proofing */
#undef	_getpwuid
#undef	_getpwent
#undef	_setpwent
#undef	_endpwent

#undef	getpwnam	/* Probably also unnecessary (not defined) */
#undef	getpwuid
#undef	getpwent
#undef	setpwent
#undef	endpwent

#define	getpwnam	getnamefromyellow
#define	getpwuid	getuidfromyellow
#define	getpwent	getyellowent
#define	setpwent	setyellowent
#define	endpwent	endyellowent

/*
 * === front-end code, mindlessly duplicated (and modified in small but
 *   confusing ways) from usr/src/lib/libc/port/gen/getpwnam.c
 */

#include <dlfcn.h>
#include <limits.h>

#include <errno.h>
#include <sys/param.h>

#ifdef	DEBUG
#include <syslog.h>
#endif	DEBUG

typedef struct translator {
	struct passwd *(*pwnam)();
	struct passwd *(*pwuid)();
	struct passwd *(*pwgetent)();
	void *(*pwsetent)();
	void *(*pwendent)();
	char	module_name[_POSIX_PATH_MAX];
	void	*module_handle;
	struct translator	*next;
} translator_t;

static struct namuid {
	int	u_type;
	union {
		char *nam;
		uid_t uid;
	} u;
};

static struct passwd save_passwd;

#define	INT 1
#define	STRING 2

/* default policy is just "nis" */
#define	DEF_ACTION {1, 0, 0, 0}
static struct __nsw_lookup lkp1
	= { "nis", DEF_ACTION, NULL, NULL};
static struct __nsw_switchconfig passwd_default
	=  { 0, __NSW_PASSWD_COMPAT_DB, 1, &lkp1 };

static translator_t *xlate_list = NULL;
static struct __nsw_switchconfig *conf = NULL;
static int set_flag = 0;
static char *line = 0;

/* the following two are directly set/used only by the *ent() routines */
static struct __nsw_lookup *cur_ns = NULL;
static translator_t *cur_xlate;

static char *pwskip();
static struct passwd *getpwnamuid();
static struct passwd *callit();
static translator_t *load_xlate();

static struct passwd *
getpwuid(uid)
register uid_t uid;
{
	register struct namuid namuid;

	namuid.u_type = INT;
	namuid.u.uid = uid;
	return (getpwnamuid(namuid));
}

static struct passwd *
getpwnam(name)
#ifdef __STDC__
	const char *name;
#else
	char *name;
#endif
{
	register struct namuid namuid;

	namuid.u_type = STRING;
	namuid.u.nam = (char *)name;
	return (getpwnamuid(namuid));
}

/*
 * This routine now acts as the user interface that goes through
 * the modules which implement the back-ends for each naming system in
 * the order specified by the configuration, until the name is
 * resolved, a hard error encountered or it runs out of all modules.
 */

static struct passwd *
getpwnamuid(namuid)
register struct namuid namuid;
{
	struct	translator   *xlate; /* pointer to translator list */
	char	*cur_module;
	struct	__nsw_lookup *lkp;
	struct	passwd *passwd = NULL;
	int	nserr;

	setpwent();
	for (lkp = conf->lookups; lkp; lkp = lkp->next) {
		cur_module = lkp->service_name;
		nserr = __NSW_SUCCESS;
		xlate = load_xlate(&nserr, cur_module);
		if (!xlate && __NSW_ACTION(lkp, nserr) == __NSW_RETURN)
			break;
		if (!xlate)
			continue;
		nserr = __NSW_SUCCESS;
		passwd = callit(xlate, namuid, &nserr);
		if (__NSW_ACTION(lkp, nserr) == __NSW_RETURN)
			break;
	}
	/* __nsw_freeconfig(conf); free mem */
	endpwent();
	return (passwd);
}

static void
setpwent()
{
	enum __nsw_parse_err pserr;
	int	nserr = __NSW_SUCCESS;
	translator_t *xlate;

	if (!conf &&
		(conf = __nsw_getconfig(__NSW_PASSWD_COMPAT_DB,
					&pserr)) == NULL)
		conf = &passwd_default;
	/*
	 * if getpwent was the previous call and it was in the
	 * naming service other than the "first" one, "endpwent" it
	 * and reset the current naming service to the first one.
	 */
	if (cur_ns && (cur_ns != conf->lookups)) {
		xlate = load_xlate(&nserr, cur_ns->service_name);
		if (xlate && xlate->pwendent)
			(*(xlate->pwendent))(&nserr);
	}
	/*
	 * set the first naming service as the current one, and
	 * load its op vector.
	 */
	cur_ns = conf->lookups;
	if (cur_ns) {
		cur_xlate = load_xlate(&nserr, cur_ns->service_name);
		if (cur_xlate && cur_xlate->pwsetent)
			(*(cur_xlate->pwsetent))(&nserr);
	} else
		cur_xlate = NULL;
	set_flag = 1;
}

static struct passwd *
getpwent()
{
	struct passwd *pw = NULL;
	int nserr;

	if (!set_flag)
		setpwent();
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
		|| (!cur_xlate->pwgetent
		&& __NSW_ACTION(cur_ns, __NSW_UNAVAIL) == __NSW_CONTINUE)) {
		cur_ns = cur_ns->next;
		nserr = __NSW_SUCCESS;
		cur_xlate = load_xlate(&nserr, cur_ns->service_name);
		goto repeat;
	}
	nserr = __NSW_SUCCESS;
	if (cur_xlate->pwgetent)
		pw = (*(cur_xlate->pwgetent))(&nserr);
	else
		nserr = __NSW_UNAVAIL;
	if (__NSW_ACTION(cur_ns, nserr) == __NSW_RETURN)
		return (pw);
	/*
	 * The getent failed and the action points to the next naming service,
	 * or the policy setter is a weirdo and asked to continue on
	 * success. Again go to the next naming service.
	 */
	if (cur_xlate->pwendent)
		(*(cur_xlate->pwendent))(&nserr);
	if (cur_ns->next == NULL)
		return (NULL);
	cur_ns = cur_ns->next;
	cur_xlate = load_xlate(&nserr, cur_ns->service_name);
	if (cur_xlate && cur_xlate->pwsetent)
		(*(cur_xlate->pwsetent))(&nserr);
	goto repeat;
}

static void
endpwent()
{
	int nserr;

	if (cur_xlate && cur_xlate->pwendent)
		(*(cur_xlate->pwendent))(&nserr);
	cur_ns = NULL;
	cur_xlate = NULL;
	set_flag = 0;
}


/*
 * compat_fgetpwent() should
 *  (1)	Return "+" and "-" entries to us without complaining,
 *  (2) Ideally, check for the same violations as the 4.x passwd routines
 *	(passwd line too long, etc) and complain to syslog.
 * The fgetpwent() in lib/libc/port/gen/getpwnam.c doesn't cut it wrt (1);
 * rather than doing the right thing (fixing it), I've created yet another
 * copy here and munged it a bit.  Since this is just bolted on, it does
 * things like having its own file-static variables (save_passwd and line).
 * We don't even try to get (2) right.  Grrr.  ====
 */

static struct passwd *
compat_fgetpwent(f)
FILE *f;
{
	register struct passwd *passwd;
	register char *p;
	register int ypentry = 0;
	char *end;
	long	x;

	if (f == 0) {
		return (0);	/* Idiot-proofing */
	}
	passwd = &save_passwd;

	if (!line && ((line  = malloc(BUFSIZ)) == NULL)) {
		/* errno = ENOMEM; ==== */
		return (NULL);
	}

	p = fgets(line, BUFSIZ, f);
	if (p == NULL)
		return (NULL);
	/* ====== Check for overly long lines */

	/*
	 * Set "ypentry" if this entry references the NIS;
	 * if so, null UIDs and GIDs are allowed (because they will be
	 * filled in from the matching NIS entry).
	 */
	ypentry = (*p == '+' || *p == '-');

	passwd->pw_name = p;
	p = pwskip(p);
	passwd->pw_passwd = p;
	p = pwskip(p);
	if (!ypentry && *p == ':') {
		/* check for non-null uid */
		/* errno = EINVAL; ==== */
		return (NULL);
	}
	x = strtol(p, &end, 10);
	if (!ypentry && end != strchr(p, ':')) {
		/* check for numeric value */
		/* errno = EINVAL; ==== */
		return (NULL);
	}
	p = pwskip(p);
	passwd->pw_uid = (x < 0 || x > MAXUID)? (UID_NOBODY): x;
	if (!ypentry && *p == ':') {
		/* check for non-null gid */
		/* errno = EINVAL; ==== */
		return (NULL);
	}
	x = strtol(p, &end, 10);
	if (!ypentry && end != strchr(p, ':')) {
		/* check for numeric value */
		/* errno = EINVAL; ==== */
		return (NULL);
	}
	p = pwskip(p);
	passwd->pw_gid = (x < 0 || x > MAXUID)? (UID_NOBODY): x;
	passwd->pw_comment = "";
	passwd->pw_gecos = p;
	p = pwskip(p);
	passwd->pw_dir = p;
	p = pwskip(p);
	passwd->pw_shell = p;
	(void) pwskip(p);

	p = passwd->pw_passwd;
	while (*p && *p != ',')
		p++;
	if (*p)
		*p++ = '\0';
	passwd->pw_age = p;
	return (passwd);
}

static char *
pwskip(p)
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
#ifdef	DEBUG
	{
		char *err = dlerror();
		syslog(LOG_ALERT, "%s\n", err == 0 ? "<null from dlerror>"
		     : err);
	}
#endif	DEBUG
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
	xlate->pwnam = (struct passwd *(*)())dlsym(mod_handle, "_getpwnam");
	xlate->pwuid = (struct passwd *(*)())dlsym(mod_handle, "_getpwuid");
	xlate->pwgetent = (struct passwd *(*)())dlsym(mod_handle, "_getpwent");
	xlate->pwsetent = (void *(*)())dlsym(mod_handle, "_setpwent");
	xlate->pwendent = (void *(*)())dlsym(mod_handle, "_endpwent");
	*nserr = __NSW_SUCCESS;
	return (xlate);
}

/*
 * Do the actual work of calling the appropriate routine by
 * switching on namuid, return the passwd if successful;
 * otherwise NULL and error.
 */

static struct passwd *
callit(xlate, namuid, errp)
	translator_t *xlate;
	struct namuid namuid;
	int *errp;
{
	struct passwd *pw = NULL;
#ifdef DEBUG
	char *dl;
#endif

	*errp = __NSW_SUCCESS;
	switch (namuid.u_type) {
	case INT:
#ifdef DEBUG
		syslog(LOG_DEBUG, "getpwuid: in %s for %d\t",
		     xlate->module_name, namuid.u.uid);
#endif
		if (!(xlate->pwuid))
			*errp = __NSW_UNAVAIL;
		else
			pw = (*(xlate->pwuid))(errp, namuid.u.uid);
#ifdef DEBUG
		if (pw)
			syslog(LOG_DEBUG, "succeeds with %s\n", pw->pw_name);
		else
			syslog(LOG_DEBUG, "fails !\n");
#endif
		break;
	case STRING:
#ifdef DEBUG
		syslog(LOG_DEBUG, "getpwnam: in %s for %s\t",
		     xlate->module_name, namuid.u.nam);
#endif
		if (!(xlate->pwnam))
			*errp = __NSW_UNAVAIL;
		else
			pw = (*(xlate->pwnam))(errp, namuid.u.nam);
#ifdef DEBUG
		if (pw)
			syslog(LOG_DEBUG, "succeeds with %d\n", pw->pw_uid);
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
		syslog(LOG_ALERT, "getpwnam: backend %s\n", dl);
#endif
	return (pw);
}
