/*
 * Copyright (c) 1986-1991 by Sun Microsystems Inc.
 */

#pragma ident	"@(#)svcdesname.c	1.12	92/08/14 SMI" 

/*
 * svcdesname.c, server-side des authentication
 * netname conversion dependent stuff
 *
 */

#include <rpc/des_crypt.h>
#include <rpc/rpc.h>
#include <sys/types.h>
#include <rpc/trace.h>
#include <stdlib.h>
#include <string.h>

#ifdef KERNEL
#include <sys/kernel.h>
#define	gettimeofday(tvp, tzp)	(*(tvp) = time)
#else
#include <sys/syslog.h>
#endif

#ifndef NGROUPS
#define	NGROUPS 16
#endif

#define	USEC_PER_SEC ((u_long) 1000000L)
#define	BEFORE(t1, t2) timercmp(t1, t2, <)

/*
 * LRU cache of conversation keys and some other useful items.
 */
#define	AUTHDES_CACHESZ 64
struct cache_entry {
	des_block key;			/* conversation key */
	char *rname;			/* client's name */
	u_int window;			/* credential lifetime window */
	struct timeval laststamp;	/* detect replays of creds */
	char *localcred;		/* generic local credential */
};
extern struct cache_entry *_rpc_authdes_cache; /* [AUTHDES_CACHESZ] */

/*
 * Local credential handling stuff.
 * NOTE: bsd unix dependent.
 * Other operating systems should put something else here.
 */
#define	UNKNOWN 	-2	/* grouplen, if cached cred is unknown user */
#define	INVALID		-1 	/* grouplen, if cache entry is invalid */

struct bsdcred {
	uid_t uid;		/* cached uid */
	gid_t gid;		/* cached gid */
	short grouplen;		/* length of cached groups */
	short groups[NGROUPS];	/* cached groups */
};

/*
 * Map a des credential into a unix cred.
 * We cache the credential here so the application does
 * not have to make an rpc call every time to interpret
 * the credential.
 */

static const char __getucredstr[] = "authdes_getucred:";
static void __msgout2(const char *, const char *);

authdes_getucred(adc, uid, gid, grouplen, groups)
	const struct authdes_cred *adc;
	uid_t *uid;
	gid_t *gid;
	short *grouplen;
	gid_t *groups;
{
	unsigned sid;
	register int i;
	uid_t i_uid;
	gid_t i_gid;
	int i_grouplen;
	struct bsdcred *cred;

	trace1(TR_authdes_getucred, 0);
	sid = adc->adc_nickname;
	if (sid >= AUTHDES_CACHESZ) {
		__msgout2(__getucredstr, "invalid nickname");
		trace1(TR_authdes_getucred, 1);
		return (0);
	}
	cred = (struct bsdcred *)_rpc_authdes_cache[sid].localcred;
	if (cred == NULL) {
		cred = (struct bsdcred *)mem_alloc(sizeof (struct bsdcred));
		_rpc_authdes_cache[sid].localcred = (char *)cred;
		cred->grouplen = INVALID;
	}
	if (cred->grouplen == INVALID) {
		/*
		 * not in cache: lookup
		 */
		if (!netname2user(adc->adc_fullname.name, (uid_t *) &i_uid,
			(gid_t *)&i_gid, &i_grouplen, (gid_t *) groups)){
			__msgout2(__getucredstr, "unknown netname");
			/* mark as lookup up, but not found */
			cred->grouplen = UNKNOWN;
			trace1(TR_authdes_getucred, 1);
			return (0);
		}
		__msgout2(__getucredstr, "missed ucred cache");
		*uid = cred->uid = i_uid;
		*gid = cred->gid = i_gid;
		*grouplen = cred->grouplen = i_grouplen;
		for (i = i_grouplen - 1; i >= 0; i--) {
			cred->groups[i] = groups[i];	/* int to short */
		}
		trace1(TR_authdes_getucred, 1);
		return (1);
	} else if (cred->grouplen == UNKNOWN) {
		/*
		 * Already lookup up, but no match found
		 */
		trace1(TR_authdes_getucred, 1);
		return (0);
	}

	/*
	 * cached credentials
	 */
	*uid = cred->uid;
	*gid = cred->gid;
	*grouplen = cred->grouplen;
	for (i = cred->grouplen - 1; i >= 0; i--) {
		groups[i] = cred->groups[i];	/* short to int */
	}
	trace1(TR_authdes_getucred, 1);
	return (1);
}

static void
__msgout2(str, str2)
	const char *str, *str2;
{
	trace1(TR___msgout, 0);
#ifdef	KERNEL
		printf("%s %s", str, str2);
#else
		(void) syslog(LOG_DEBUG, "%s %s", str, str2);
#endif
	trace1(TR___msgout, 1);
}
