/*
 *  		PROPRIETARY NOTICE (Combined)
 *
 *  This source code is unpublished proprietary information
 *  constituting, or derived under license from AT&T's Unix(r) System V.
 *
 *
 *
 *		Copyright Notice
 *
 *  Notice of copyright on this source code product does not indicate
 *  publication.
 *
 *  	(c) 1986, 1987, 1988, 1989  Sun Microsystems, Inc.
 *  	(c) 1983, 1984, 1985, 1986, 1987, 1988, 1989  AT&T.
 *		All rights reserved.
 */

#pragma ident	"@(#)nfs_subr.c	1.31	92/08/26 SMI"	/* SVr4.0 1.14	*/

#include <sys/param.h>
#include <sys/types.h>
#include <sys/systm.h>
#include <sys/cred.h>
#include <sys/proc.h>
#include <sys/user.h>
#include <sys/time.h>
#include <sys/buf.h>
#include <sys/vfs.h>
#include <sys/vnode.h>
#include <sys/socket.h>
#include <sys/socketvar.h>
#include <sys/stat.h>
#include <sys/uio.h>
#include <sys/tiuser.h>
#include <sys/swap.h>
#include <sys/errno.h>
#include <sys/debug.h>
#include <sys/kmem.h>
#include <sys/kstat.h>
#include <sys/cmn_err.h>
#include <sys/vtrace.h>
#include <sys/session.h>

#include <netinet/in.h>
#include <rpc/types.h>
#include <rpc/xdr.h>
#include <rpc/auth.h>
#include <rpc/clnt.h>

#include <nfs/nfs.h>
#include <nfs/nfs_clnt.h>
#include <nfs/rnode.h>
#include <vm/pvn.h>
#include <sys/ddi.h>

#include <kerberos/krb.h>

extern struct vnodeops nfs_vnodeops;

STATIC long	authget(mntinfo_t *, cred_t *, AUTH **);
STATIC void	authfree(AUTH *);
STATIC long	clget(mntinfo_t *, cred_t *, CLIENT **);
STATIC void	clfree(CLIENT *);
void		rp_addhash(rnode_t *);
STATIC void	add_free(register rnode_t *, int);
STATIC void	rm_free(register rnode_t *);
STATIC rnode_t	*rfind(fhandle_t *, struct vfs *);

extern int 	nrnode;		/* max rnodes to alloc, set in machdep.c */
extern void	rpc_revoke_key(register AUTH *, int);
extern void	clnt_clts_reopen(register CLIENT *, struct knetconfig *);
extern void	clnt_clts_init(CLIENT *, struct netbuf *, register int,
				struct cred *);
extern int	clnt_tli_kcreate(register struct knetconfig *, struct netbuf *,
				u_long, u_long, u_int, int, struct cred *,
				CLIENT **);
extern void	clnt_clts_kdestroy(register CLIENT *);
extern int	clnt_clts_settimers(CLIENT *, struct rpc_timers *,
				struct rpc_timers *, unsigned int,
				void (*)(), caddr_t, u_long);
extern void	uprintf(char *, ...);

/*
 * Mutex to protect the following variables:
 *	rtable
 *	r_hash	(in rnode)
 *	ractive
 *	rreactive
 *	rnhash
 *	rnpages
 */

kmutex_t nfs_rtable_lock;
kmutex_t nfs_flock_lock;

/*
 * Client side utilities
 */

/*
 * client side statistics
 */
struct {
	kstat_named_t	cltoomany;		/* Client handle cache misses */
	kstat_named_t	clgets;			/* client handle gets */
	kstat_named_t	calls;			/* client requests */
	kstat_named_t	badcalls;		/* rpc failures */
	kstat_named_t	reqs[RFS_NPROC];	/* count of each request */
} clstat = {
	{ "cltoomany",	KSTAT_DATA_ULONG },
	{ "clgets",	KSTAT_DATA_ULONG },
	{ "calls",	KSTAT_DATA_ULONG },
	{ "badcalls",	KSTAT_DATA_ULONG },
	{
		{ "null",	KSTAT_DATA_ULONG },
		{ "getattr",	KSTAT_DATA_ULONG },
		{ "setattr",	KSTAT_DATA_ULONG },
		{ "root",	KSTAT_DATA_ULONG },
		{ "lookup",	KSTAT_DATA_ULONG },
		{ "readlink",	KSTAT_DATA_ULONG },
		{ "read",	KSTAT_DATA_ULONG },
		{ "wrcache",	KSTAT_DATA_ULONG },
		{ "write",	KSTAT_DATA_ULONG },
		{ "create",	KSTAT_DATA_ULONG },
		{ "remove",	KSTAT_DATA_ULONG },
		{ "rename",	KSTAT_DATA_ULONG },
		{ "link",	KSTAT_DATA_ULONG },
		{ "symlink",	KSTAT_DATA_ULONG },
		{ "mkdir",	KSTAT_DATA_ULONG },
		{ "rmdir",	KSTAT_DATA_ULONG },
		{ "readdir",	KSTAT_DATA_ULONG },
		{ "statfs",	KSTAT_DATA_ULONG }
	}
};

kstat_named_t *clstat_ptr = (kstat_named_t *) &clstat;
ulong_t	clstat_ndata = sizeof (clstat) / sizeof (kstat_named_t);

#define	MAXCLIENTS	6
struct chtab {
	uint	ch_timesused;
	bool_t	ch_inuse;
	CLIENT	*ch_client;
} chtable[MAXCLIENTS];

/*
 * Client handle used to keep the pagedaemon from deadlocking waiting for mem.
 * Fix for bugid 1026717 by maleski 90/01/07.
 */
struct chtab  *ch_pagedaemon = (struct chtab *)NULL;

/*
 * chtable_lock protects both chtable[] and ch_pagedaemon.
 */
STATIC kmutex_t chtable_lock;

u_int authdes_win = (60*60);	/* one hour -- should be mount option */

struct desauthent {
	mntinfo_t *da_mi;
	uid_t da_uid;
	short da_inuse;
	AUTH *da_auth;
} desauthtab[MAXCLIENTS];
int nextdesvictim;
STATIC kmutex_t desauthtab_lock;	/* Lock to protect DES auth cache */

u_int authkerb_win = (60*60);	/* one hour -- should be mount option */

struct kerbauthent {
	mntinfo_t *ka_mi;
	uid_t ka_uid;
	short ka_inuse;
	AUTH *ka_auth;
} kerbauthtab[MAXCLIENTS];
int nextkerbvictim;
STATIC kmutex_t kerbauthtab_lock;	/* Lock to protect KERB auth cache */

struct unixauthent {
	struct unixauthent *ua_next;
	AUTH *ua_auth;
};
struct unixauthent *unixauthtab = NULL;	/* list of avail UNIX auth handles */
struct unixauthent *unixauthlist;	/* list of all UNIX auth handles */
STATIC kmutex_t unixauthtab_lock; /* Lock to protect UNIX auth cache */

STATIC long
authget(mi, cr, ap)
	mntinfo_t *mi;
	cred_t *cr;
	AUTH **ap;
{
	int i;
	AUTH *auth;
	register struct unixauthent *ua;
	register struct desauthent *da;
	int authflavor;
	cred_t *savecred;
	long stat;
	register char *p;
	register struct kerbauthent *ka;
	char kname[ANAME_SZ + INST_SZ + 1];
	int kstat;

	if (ap == NULL)
		return (EINVAL);
	*ap = (AUTH *)NULL;

	authflavor = mi->mi_authflavor;
	for (;;) switch (authflavor) {
	case AUTH_NONE:
		/*
		 * XXX: should do real AUTH_NONE, instead of AUTH_UNIX
		 */
	case AUTH_UNIX:
		mutex_enter(&unixauthtab_lock);
		if ((ua = unixauthtab) != NULL) {
			unixauthtab = ua->ua_next;
		}
		mutex_exit(&unixauthtab_lock);

		if (ua == NULL) {
			/* overflow of unix auths */
			*ap = authkern_create();
			return ((*ap != NULL) ? 0 : EINTR);	/* XXX */
		}

		if (ua->ua_auth == NULL) {
			ua->ua_auth = authkern_create();
		}
		*ap = ua->ua_auth;
		return ((*ap != NULL) ? 0 : EINTR);	/* XXX */

	case AUTH_DES:
		mutex_enter(&desauthtab_lock);
		for (da = desauthtab; da < &desauthtab[MAXCLIENTS]; da++) {
			if (da->da_mi == mi && da->da_uid == cr->cr_uid &&
			    !da->da_inuse && da->da_auth != NULL) {
				da->da_inuse = 1;
				mutex_exit(&desauthtab_lock);
				*ap = da->da_auth;
				return (0);
			}
		}
		mutex_exit(&desauthtab_lock);

		/*
		 *  A better way would be to have a cred paramater to
		 *  authdes_create.
		 */
		savecred = curthread->t_cred;
		curthread->t_cred = cr;
		stat = (long) authdes_create(mi->mi_netname, authdes_win,
					&mi->mi_syncaddr,
					mi->mi_knetconfig->knc_rdev,
					(des_block *)NULL,
					mi->mi_rpctimesync,
					&auth);
		curthread->t_cred = savecred;
		*ap = auth;

		if (stat != 0) {
			cmn_err(CE_WARN,
				"authget: authdes_create failure, stat %ld\n",
				stat);
			return (stat);
			/* authflavor = AUTH_UNIX; */
			/* continue; */
		}

		i = MAXCLIENTS;
		mutex_enter(&desauthtab_lock);
		do {
			da = &desauthtab[nextdesvictim++];
			nextdesvictim %= MAXCLIENTS;
		} while (da->da_inuse && --i > 0);

		if (da->da_inuse) {
			mutex_exit(&desauthtab_lock);
			/* overflow of des auths */
			return (stat);
		}
		da->da_inuse = 1;
		mutex_exit(&desauthtab_lock);

		if (da->da_auth != NULL) {
			auth_destroy(da->da_auth);	/* should reuse!!! */
		}

		da->da_auth = auth;
		da->da_uid = cr->cr_uid;
		da->da_mi = mi;
		return (stat);

	case AUTH_KERB:
		mutex_enter(&kerbauthtab_lock);
		for (ka = kerbauthtab; ka < &kerbauthtab[MAXCLIENTS]; ka++) {
			if (ka->ka_mi == mi && ka->ka_uid == cr->cr_uid &&
			    !ka->ka_inuse && ka->ka_auth != NULL) {
				ka->ka_inuse = 1;
				mutex_exit(&kerbauthtab_lock);
				*ap = ka->ka_auth;
				return (0);
			}
		}
		mutex_exit(&kerbauthtab_lock);

		/* separate principal name and instance */
		(void) strncpy(kname, mi->mi_netname, ANAME_SZ + INST_SZ);
		kname[ANAME_SZ + INST_SZ] = '\0';	/* ensure null */
		for (p = kname; *p && *p != '.'; p++)
			;
		if (*p)
			*p++ = '\0';

		/*
		 *  A better way would be to have a cred paramater to
		 *  authkerb_create.
		 */
		savecred = curthread->t_cred;
		curthread->t_cred = cr;
		stat = (long) authkerb_create(kname, p, NULL, authkerb_win,
				&mi->mi_syncaddr, &kstat,
				mi->mi_knetconfig->knc_rdev,
				mi->mi_rpctimesync,
				&auth);
		curthread->t_cred = savecred;
		*ap = auth;

		if (stat != 0) {
			cmn_err(CE_WARN,
			"authget: authkerb_create failure; err %ld, kstat %d\n",
				stat, kstat);
			return (stat);
			/* authflavor = AUTH_UNIX; */
			/* continue; */
		}

		i = MAXCLIENTS;
		mutex_enter(&kerbauthtab_lock);
		do {
			ka = &kerbauthtab[nextkerbvictim++];
			nextkerbvictim %= MAXCLIENTS;
		} while (ka->ka_inuse && --i > 0);

		if (ka->ka_inuse) {
			mutex_exit(&kerbauthtab_lock);
			/* overflow of kerb auths */
			return (stat);
		}
		ka->ka_inuse = 1;
		mutex_exit(&kerbauthtab_lock);

		if (ka->ka_auth != NULL) {
			auth_destroy(ka->ka_auth);	/* should reuse!!! */
		}

		ka->ka_auth = auth;
		ka->ka_uid = cr->cr_uid;
		ka->ka_mi = mi;
		return (stat);

	default:
		/*
		 * auth create must have failed, try AUTH_NONE
		 * (this relies on AUTH_NONE never failing)
		 */
		printf("authget: unknown authflavor %d\n", authflavor);
		authflavor = AUTH_NONE;
	}
}

STATIC void
authfree(auth)
	AUTH *auth;
{
	register struct unixauthent *ua;
	register struct desauthent *da;
	register struct kerbauthent *ka;

	switch (auth->ah_cred.oa_flavor) {
	case AUTH_NONE: /* XXX: do real AUTH_NONE */
	case AUTH_UNIX:
		for (ua = unixauthlist; ua != NULL; ua = ua->ua_next) {
			if (ua->ua_auth == auth) {
				mutex_enter(&unixauthtab_lock);
				ua->ua_next = unixauthtab;
				unixauthtab = ua;
				mutex_exit(&unixauthtab_lock);
				return;
			}
		}
		auth_destroy(auth);	/* was overflow */
		break;
	case AUTH_DES:
		mutex_enter(&desauthtab_lock);
		for (da = desauthtab; da < &desauthtab[MAXCLIENTS]; da++) {
			if (da->da_auth == auth) {
				da->da_inuse = 0;
				mutex_exit(&desauthtab_lock);
				return;
			}
		}
		mutex_exit(&desauthtab_lock);
		auth_destroy(auth);	/* was overflow */
		break;
	case AUTH_KERB:
		mutex_enter(&kerbauthtab_lock);
		for (ka = kerbauthtab; ka < &kerbauthtab[MAXCLIENTS]; ka++) {
			if (ka->ka_auth == auth) {
				ka->ka_inuse = 0;
				mutex_exit(&kerbauthtab_lock);
				return;
			}
		}
		mutex_exit(&kerbauthtab_lock);
		auth_destroy(auth);	/* was overflow */
		break;
	default:
		printf("authfree: unknown authflavor %d\n",
			auth->ah_cred.oa_flavor);
		break;
	}
}

/*
 *  Revoke all rpc credentials (of the selected auth type) for the given uid
 *  from the auth cache.  Must be root to do this if the requested uid is not
 *  the effective uid of the requestor.
 *
 *  Called from nfssys()
 *  Returns error number
 */
int
nfs_revoke_auth(authtype, uid, cr)
	int authtype;			/* auth type to revoke (from auth.h) */
	uid_t uid;			/* uid of credential to revoke */
	cred_t *cr;			/* cred of requestor */
{
	register struct desauthent *da;
	register struct kerbauthent *ka;
	int error = 0;

	if (uid != cr->cr_uid && !suser(cr))
		return (EPERM);

	switch (authtype) {
	    case AUTH_DES:
		mutex_enter(&desauthtab_lock);
		for (da = desauthtab; da < &desauthtab[MAXCLIENTS]; da++) {
			if (uid == da->da_uid)
				rpc_revoke_key(da->da_auth, 1);
		}
		mutex_exit(&desauthtab_lock);
		break;

	    case AUTH_KERB:
		mutex_enter(&kerbauthtab_lock);
		for (ka = kerbauthtab; ka < &kerbauthtab[MAXCLIENTS]; ka++) {
			if (uid == ka->ka_uid)
				rpc_revoke_key(ka->ka_auth, 0);
		}
		mutex_exit(&kerbauthtab_lock);
		break;

	    default:
		/* not an auth type with cached creds */
		error = EINVAL;
		break;
	}

	return (error);
}


STATIC long
clget(mi, cr, newcl)
	mntinfo_t *mi;
	cred_t *cr;
	CLIENT **newcl;
{
	register struct chtab *ch;
	int retrans;
	CLIENT *client;
	register int error;

	if (newcl == NULL)
		return (EINVAL);
	*newcl = NULL;

	/*
	 * If soft mount and server is down just try once.
	 */
	retrans = !mi->mi_hard && mi->mi_down ? 1 : mi->mi_retrans;

	/*
	 * If the pagedaemon wants a handle, then give it its pre-allocated
	 * handle.  If the pagedaemon gets here first and there isn't one yet,
	 * then it has to take its chances... XXX
	 */

	/*
	 * proc_pageout is the proc entry of the pageout daemon
	 * cf proc.h and os/main.c
	 */
	if ((ttoproc(curthread) == proc_pageout) &&
	    (ch_pagedaemon != (struct chtab *)NULL)) {
		ch = ch_pagedaemon;
	pagedaemon_use:
		mutex_enter(&chtable_lock);
		if (ch->ch_inuse) {
			cmn_err(CE_PANIC,
			    "clget:  pagedaemon needs > 1 cl handle\n");
		}
		ch->ch_inuse = TRUE;
		mutex_exit(&chtable_lock);
		clnt_clts_reopen(ch->ch_client, mi->mi_knetconfig);
		clnt_clts_init(ch->ch_client, &mi->mi_addr, retrans, cr);
		error = authget(mi, cr, &ch->ch_client->cl_auth);
		if (error || ch->ch_client->cl_auth == NULL) {
			cmn_err(CE_PANIC,
		"clget: authget failure for page_daemon client, stat %d\n",
				error);
			/* NOTREACHED */
		}
		ch->ch_timesused++;
		*newcl = ch->ch_client;
		return (0);
	}

	/*
	 * Find an unused handle or create one
	 */
	clstat.clgets.value.ul++;
	mutex_enter(&chtable_lock);
	for (ch = chtable; ch < &chtable[MAXCLIENTS]; ch++) {
		if (!ch->ch_inuse) {
			ch->ch_inuse = TRUE;
			mutex_exit(&chtable_lock);
			if (ch->ch_client == NULL) {
				error =
				    clnt_tli_kcreate(mi->mi_knetconfig,
					&mi->mi_addr, NFS_PROGRAM,
					NFS_VERSION, 0,
					retrans, cr, &ch->ch_client);
				if (error != 0) {
					cmn_err(CE_WARN,
			"clget: null client in chtable, ch=%x, error %d\n",
						(int)ch, error);
					return (error);
				}
				auth_destroy(ch->ch_client->cl_auth); /* XXX */
			} else {
				clnt_clts_reopen(ch->ch_client,
					mi->mi_knetconfig);
				clnt_clts_init(ch->ch_client,
				    &mi->mi_addr, retrans, cr);
			}
			error = authget(mi, cr, &ch->ch_client->cl_auth);
			if (error || ch->ch_client->cl_auth == NULL) {
				cmn_err(CE_WARN,
				"clget: authget failure in chtable, stat %d\n",
					error);
				(void) clnt_clts_kdestroy(ch->ch_client);
				ch->ch_client = NULL;
				return ((error != 0) ? error : EINTR);
			}
			ch->ch_timesused++;
			*newcl = ch->ch_client;
			return (0);
		}
	}
	mutex_exit(&chtable_lock);

	/*
	 * If we get here, and pagedaemon doesn't have it's handle yet,
	 * create one, and then if curproc == pageout daemon, use it now,
	 * otherwise create one for curproc and use that
	 */
	if (ch_pagedaemon == (struct chtab *)NULL) {
		ch = (struct chtab *)kmem_zalloc(sizeof (struct chtab),
							KM_SLEEP);
		error = clnt_tli_kcreate(mi->mi_knetconfig, &mi->mi_addr,
		    NFS_PROGRAM, NFS_VERSION, 0, retrans, cr, &ch->ch_client);
		if (error != 0) {
			cmn_err(CE_WARN,
	"clget: clnt_tli_kcreate error %d (page daemon client handle)\n",
				error);
			kmem_free((caddr_t) ch, sizeof (struct chtab));
			return (error);
		}
		auth_destroy(ch->ch_client->cl_auth); /* XXX */
		ch->ch_client->cl_auth = NULL;
		mutex_enter(&chtable_lock);
		if (ch_pagedaemon == (struct chtab *)NULL) {
			ch_pagedaemon = ch;
			mutex_exit(&chtable_lock);
		} else {
			mutex_exit(&chtable_lock);
			clnt_destroy(ch->ch_client);
			kmem_free((caddr_t)ch, sizeof (struct chtab));
		}
		if (ttoproc(curthread) == proc_pageout) {
			goto pagedaemon_use;
		}
	}

	/*
	 * If we got here there are no available handles
	 * To avoid deadlock, don't wait, but just grab another
	 */
	clstat.cltoomany.value.ul++;
	error = clnt_tli_kcreate(mi->mi_knetconfig, &mi->mi_addr, NFS_PROGRAM,
			NFS_VERSION, 0, retrans, cr, &client);
	if (error != 0) {
		cmn_err(CE_WARN, "clget: clnt_tli_kcreate returned error %d\n",
			error);
		return (error);
	}
	auth_destroy(client->cl_auth);	 /* XXX */
	error = authget(mi, cr, &client->cl_auth);
	if (error || client->cl_auth == NULL) {
		cmn_err(CE_WARN,
			"clget: authget failure out of chtable, stat %d\n",
			error);
		(void) clnt_clts_kdestroy(client);
		return ((error != 0) ? error : EINTR);
	}
	*newcl = client;
	return (0);
}

STATIC void
clfree(cl)
	CLIENT *cl;
{
	register struct chtab *ch;

	authfree(cl->cl_auth);
	cl->cl_auth = NULL;
	mutex_enter(&chtable_lock);
	/*
	 * If we're deallocating the pagedaemon's allotted handle, just hang
	 * onto it instead.
	 */
	if (ch_pagedaemon != (struct chtab *)NULL) {
		if (cl == ch_pagedaemon->ch_client) {
			ch_pagedaemon->ch_inuse = FALSE;
			if (ttoproc(curthread) != proc_pageout)
				cmn_err(CE_PANIC,
				    "clfree: paged doesn't own its handle\n");
			mutex_exit(&chtable_lock);
			return;
		}
	}
	for (ch = chtable; ch < &chtable[MAXCLIENTS]; ch++) {
		if (ch->ch_client == cl) {
			ch->ch_inuse = FALSE;
			mutex_exit(&chtable_lock);
			return;
		}
	}
	mutex_exit(&chtable_lock);
	/* destroy any extra allocated above MAXCLIENTS */
	CLNT_DESTROY(cl);
}

char *rfsnames[] = {
	"null", "getattr", "setattr", "unused", "lookup", "readlink", "read",
	"unused", "write", "create", "remove", "rename", "link", "symlink",
	"mkdir", "rmdir", "readdir", "fsstat" };

/*
 * This table maps from NFS protocol number into call type.
 * Zero means a "Lookup" type call
 * One  means a "Read" type call
 * Two  means a "Write" type call
 * This is used to select a default time-out as given below.
 */
static char call_type[] = {
	0, 0, 1, 0, 0, 0, 1,
	0, 2, 2, 2, 2, 2, 2,
	2, 2, 1, 0 };

/*
 * Minimum time-out values indexed by call type
 * These units are in "eights" of a second to avoid multiplies
 */
static unsigned int minimum_timeo[] = {
	6, 7, 10 };

/*
 * Similar table, but to determine which timer to use
 * (only real reads and writes!)
 */
static char timer_type[] = {
	0, 0, 0, 0, 0, 0, 1,
	0, 2, 0, 0, 0, 0, 0,
	0, 0, 1, 0 };

/*
 * Back off for retransmission timeout, MAXTIMO is in hz of a sec
 */
#define	MAXTIMO	(20*HZ)
#define	backoff(tim)	((((tim) << 1) > MAXTIMO) ? MAXTIMO : ((tim) << 1))

#define	MIN_NFS_TSIZE 512	/* minimum "chunk" of NFS IO */
#define	REDUCE_NFS_TIME (HZ/2)	/* rtxcur we try to keep under */
#define	INCREASE_NFS_TIME (HZ/3*8) /* srtt we try to keep under (scaled*8) */

/*
 * Function called when rfscall notices that we have been
 * re-transmitting, or when we get a response without retransmissions.
 * Return 1 if the transfer size was adjusted down - 0 if no change.
 */
int
nfs_feedback(flag, which, mi)
	int flag;
	int which;
	register mntinfo_t *mi;
{
	int kind;
	int r = 0;

	mutex_enter(&mi->mi_lock);
	if (flag == FEEDBACK_REXMIT1) {
		if (mi->mi_timers[NFS_CALLTYPES].rt_rtxcur != 0 &&
		    mi->mi_timers[NFS_CALLTYPES].rt_rtxcur < REDUCE_NFS_TIME)
			goto done;
		if (mi->mi_curread > MIN_NFS_TSIZE) {
			mi->mi_curread /= 2;
			if (mi->mi_curread < MIN_NFS_TSIZE)
				mi->mi_curread = MIN_NFS_TSIZE;
			r = 1;
		}

		if (mi->mi_curwrite > MIN_NFS_TSIZE) {
			mi->mi_curwrite /= 2;
			if (mi->mi_curwrite < MIN_NFS_TSIZE)
				mi->mi_curwrite = MIN_NFS_TSIZE;
			r = 1;
		}
	} else if (flag == FEEDBACK_OK) {
		kind = timer_type[which];
		if (kind == 0 ||
		    mi->mi_timers[kind].rt_srtt >= (u_short) INCREASE_NFS_TIME)
			goto done;
		if (kind == 1) {
			if (mi->mi_curread >= mi->mi_tsize)
				goto done;
			mi->mi_curread +=  MIN_NFS_TSIZE;
			if (mi->mi_curread > mi->mi_tsize/2)
				mi->mi_curread = mi->mi_tsize;
		} else if (kind == 2) {
			if (mi->mi_curwrite >= mi->mi_stsize)
				goto done;
			mi->mi_curwrite += MIN_NFS_TSIZE;
			if (mi->mi_curwrite > mi->mi_tsize/2)
				mi->mi_curwrite = mi->mi_tsize;
		}
	}
done:
	mutex_exit(&mi->mi_lock);
	return (r);
}

int
rfscall(mi, which, xdrargs, argsp, xdrres, resp, cr, douprintf)
	register mntinfo_t		*mi;
	int				which;
	xdrproc_t			xdrargs;
	caddr_t				argsp;
	xdrproc_t			xdrres;
	caddr_t				resp;
	cred_t				*cr;
	int				*douprintf;
{
	CLIENT				*client;
	register enum clnt_stat		status;
	struct rpc_err			rpcerr;
	struct timeval			wait;
	cred_t				*newcred;
	int				timeo;	/* in units of HZ, 20ms. */
	int				my_rsize, my_wsize;
	bool_t				tryagain;
	u_long				xid = alloc_xid();
	k_sigset_t			smask;
	int				access_retry = 0;
	CLIENT				*client_tmp = NULL;
	void				sigintr();
	void				sigunintr();

	clstat.calls.value.ul++;
	clstat.reqs[which].value.ul++;

	TRACE_2 (TR_FAC_NFS, TR_RFSCALL_START,
		"rfscall_start:which %d server %x",
		which, &mi->mi_addr);

	rpcerr.re_errno = 0;
	rpcerr.re_status = RPC_SUCCESS;
	newcred = NULL;

	/*
	 * Remember the transfer sizes in case
	 * nfs_dynamic changes * them underneath us.
	 */
	my_rsize = mi->mi_curread;
	my_wsize = mi->mi_curwrite;

retry:
	rpcerr.re_errno = clget(mi, cr, &client);
	if (rpcerr.re_errno != 0) {
		rpcerr.re_status = RPC_FAILED;
		return (rpcerr.re_errno);
	}
	if (access_retry) {
		access_retry = 0;
		clfree(client_tmp);
	}

	mutex_enter(&mi->mi_lock);
	timeo = clnt_clts_settimers(client,
	    &(mi->mi_timers[timer_type[which]]),
	    &(mi->mi_timers[NFS_CALLTYPES]),
	    (minimum_timeo[call_type[which]]*HZ)>>3,
	    (void (*)()) 0, (caddr_t)mi, xid);
	mutex_exit(&mi->mi_lock);

	/*
	 * If hard mounted fs, retry call forever unless hard error occurs.
	 */

	do {
		tryagain = FALSE;
		wait.tv_sec = timeo / HZ;
		wait.tv_usec = 1000000/HZ * (timeo % HZ);
		/*
		 * Mask out all signals except SIGHUP, SIGINT, SIGQUIT
		 * and SIGTERM. (Preserving the existing masks).
		 * Mask out SIGINT if mount option nointr is specified.
		 */
		sigintr(&smask, mi->mi_int);
		status = CLNT_CALL(client, which, xdrargs, argsp,
		    xdrres, resp, wait);

		/*
		 * restore original signal mask
		 */
		sigunintr(&smask);

		switch (status) {
		case RPC_SUCCESS:
			(void) nfs_feedback(FEEDBACK_OK, which, mi);
			break;

		/*
		 * Unrecoverable errors: give up immediately
		 */
		case RPC_AUTHERROR:
		case RPC_CANTENCODEARGS:
		case RPC_CANTDECODERES:
		case RPC_VERSMISMATCH:
		case RPC_PROCUNAVAIL:
		case RPC_PROGUNAVAIL:
		case RPC_PROGVERSMISMATCH:
		case RPC_CANTDECODEARGS:
			break;

		case RPC_INTR:
			if (mi->mi_int) {
				rpcerr.re_status = RPC_INTR;
				rpcerr.re_errno = EINTR;
			} else
				tryagain = TRUE;
			break;

		default:		/* probably RPC_TIMEDOUT */
			if (!mi->mi_hard)
				break;

			tryagain = TRUE;
			timeo = backoff(timeo);
			mutex_enter(&mi->mi_lock);
			if (!mi->mi_printed) {
				mi->mi_printed = 1;
				mutex_exit(&mi->mi_lock);
	printf("NFS server %s not responding still trying\n", mi->mi_hostname);
			} else {
				mutex_exit(&mi->mi_lock);
			}
			if (*douprintf &&
			    curproc->p_sessp->s_vp) {
				*douprintf = 0;
	uprintf("NFS server %s not responding still trying\n", mi->mi_hostname);
			}

			/*
			 * If doing dynamic adjustment of transfer
			 * size and if it's a read or write call
			 * and if the transfer size changed while
			 * retransmitting or if the feedback routine
			 * changed the transfer size,
			 * then exit rfscall so that the transfer
			 * size can be adjusted at the vnops level.
			 */
			if (mi->mi_dynamic && timer_type[which] != 0 &&
				(mi->mi_curread != my_rsize ||
				mi->mi_curwrite != my_wsize ||
				nfs_feedback(FEEDBACK_REXMIT1, which, mi))) {
				/*
				 * On read or write calls, return
				 * back to the vnode ops level if
				 * the transfer size changed.
				 */
				clfree(client);
				if (newcred != NULL)
					crfree(newcred);
				return (ENFS_TRYAGAIN);
			}
		}
	} while (tryagain);

	if (status != RPC_SUCCESS) {
		clstat.badcalls.value.ul++;
		mi->mi_down = 1;
		if (status != RPC_INTR) {
			CLNT_GETERR(client, &rpcerr);
			printf("NFS %s failed for server %s: %s\n",
				rfsnames[which], mi->mi_hostname,
				clnt_sperrno(status));
			if (curproc->p_sessp->s_vp) {
				uprintf("NFS %s failed for server %s: %s\n",
					rfsnames[which], mi->mi_hostname,
					clnt_sperrno(status));
			}
		}
	} else if (resp && *(int *)resp == EACCES &&
	    newcred == NULL && cr->cr_uid == 0 && cr->cr_ruid != 0) {
		/*
		 * Boy is this a kludge!  If the reply status is EACCES
		 * it may be because we are root (no root net access).
		 * Check the real uid, if it isn't root make that
		 * the uid instead and retry the call.
		 */
		newcred = crdup(cr);
		cr = newcred;
		cr->cr_uid = cr->cr_ruid;
		/* Fix bug 1041409, clfree(client); */
		access_retry = 1;
		client_tmp = client;
		goto retry;
	} else if (mi->mi_hard) {
		mutex_enter(&mi->mi_lock);
		if (mi->mi_printed) {
			mi->mi_printed = 0;
			mutex_exit(&mi->mi_lock);
			printf("NFS server %s ok\n", mi->mi_hostname);
		} else {
			mutex_exit(&mi->mi_lock);
		}
		if (*douprintf == 0) {
			uprintf("NFS server %s ok\n", mi->mi_hostname);
			*douprintf = 1;
		}
	} else {
		mi->mi_down = 0;
	}

	clfree(client);
	if (newcred != NULL) {
		crfree(newcred);
	}
	/*
	 *	This ``should never happen'', but if it ever does it's
	 *	a disaster, since callers of rfscall rely only on re_errno
	 *	to indicate failures.
	 */
	if (rpcerr.re_status != RPC_SUCCESS && rpcerr.re_errno == 0) {
		cmn_err(CE_PANIC, "rfscall: re_status %d, re_errno 0\n",
			rpcerr.re_status);
	}

	TRACE_1 (TR_FAC_NFS, TR_RFSCALL_END, "rfscall_end:errno %d",
		rpcerr.re_errno);

	return (rpcerr.re_errno);
}

void
vattr_to_sattr(vap, sa)
	register struct vattr *vap;
	register struct nfssattr *sa;
{
	long mask = vap->va_mask;

	if (!(mask & AT_MODE))
		sa->sa_mode = vap->va_mode = (mode_t) -1;
	else
		sa->sa_mode = vap->va_mode;
	if (!(mask & AT_UID))
		sa->sa_uid = vap->va_uid = -1;
	else
		sa->sa_uid = vap->va_uid;
	if (!(mask & AT_GID))
		sa->sa_gid = vap->va_gid = -1;
	else
		sa->sa_gid = vap->va_gid;
	if (!(mask & AT_SIZE))
		sa->sa_size = vap->va_size = (u_long) -1;
	else
		sa->sa_size = vap->va_size;
	if (!(mask & AT_ATIME))
		sa->sa_atime.tv_sec = sa->sa_atime.tv_usec = -1;
	else {
		sa->sa_atime.tv_sec  = vap->va_atime.tv_sec;
		sa->sa_atime.tv_usec = vap->va_atime.tv_nsec/1000;
	}
	if (!(mask & AT_MTIME))
		sa->sa_mtime.tv_sec = sa->sa_mtime.tv_usec = -1;
	else {
		sa->sa_mtime.tv_sec  = vap->va_mtime.tv_sec;
		sa->sa_mtime.tv_usec = vap->va_mtime.tv_nsec/1000;
	}
}

void
setdiropargs(da, nm, dvp)
	struct nfsdiropargs *da;
	char *nm;
	struct vnode *dvp;
{
	da->da_fhandle = *VTOFH(dvp);
	da->da_name = nm;
}

int
setdirgid(dvp, cr)
	struct vnode *dvp;
	cred_t *cr;
{
	rnode_t *rp;
	int gid;

	/*
	 * To determine the expected group-id of the created file:
	 *  1)	If the filesystem was not mounted with the Old-BSD-compatible
	 *	GRPID option, and the directory's set-gid bit is clear,
	 *	then use the process's gid.
	 *  2)	Otherwise, set the group-id to the gid of the parent directory.
	 */
	rp = VTOR(dvp);
	mutex_enter(&rp->r_statelock);
	if (!(VTOMI(dvp)->mi_grpid) && !(rp->r_attr.va_mode & VSGID))
		gid = (int)cr->cr_gid;
	else
		gid = (int)rp->r_attr.va_gid;
	mutex_exit(&rp->r_statelock);
	return (gid);
}

u_int
setdirmode(dvp, om)
	struct vnode *dvp;
	u_int om;
{
	rnode_t *rp;

	/*
	 * Modify the expected mode (om) so that the set-gid bit matches
	 * that of the parent directory (dvp).
	 */
	rp = VTOR(dvp);
	om &= ~VSGID;
	if (rp->r_attr.va_mode & VSGID)
		om |= VSGID;
	return (om);
}

/*
 * Mutex to protect the following variables:
 *	rpfreelist
 *	r_freef	(in rnode)
 *	r_freeb	(in rnode)
 *	rreuse
 *	rnew
 *	rnfree
 */
static kmutex_t rpfreelist_lock;
rnode_t *rpfreelist = NULL;
int rreuse, rnew, rnfree;

/*
 * Return a vnode for the given fhandle.
 * If no rnode exists for this fhandle create one and put it
 * in a table hashed by fh_fsid and fs_fid.  If the rnode for
 * this fhandle is already in the table return it. The rnode will
 * be flushed from the table when nfs_inactive calls runsave.
 */
struct vnode *
makenfsnode(fh, attr, vfsp)
	fhandle_t *fh;
	struct nfsfattr *attr;
	struct vfs *vfsp;
{
	register rnode_t *rp;
	register struct vnode *vp;
	char newnode = 0;

	mutex_enter(&nfs_rtable_lock);
	if ((rp = rfind(fh, vfsp)) == NULL) {
		mutex_enter(&rpfreelist_lock);
		if (rpfreelist &&
		    (RTOV(rpfreelist)->v_pages == NULL || rnew >= nrnode)) {
			rp = rpfreelist;
			rpfreelist = rpfreelist->r_freef;
			rm_free(rp);
			rreuse++;
			mutex_exit(&rpfreelist_lock);
			rp_rmhash(rp);
			rinactive(rp);
			ASSERT(RTOV(rp)->v_count == 0);
			/*
			 * destroy old locks before bzero'ing and
			 * recreating the locks below.
			 */
			rw_destroy(&rp->r_rwlock);
			mutex_destroy(&rp->r_statelock);
		} else {
			register rnode_t *trp;

			rnew++;
			mutex_exit(&rpfreelist_lock);
			mutex_exit(&nfs_rtable_lock);
			rp = (rnode_t *)kmem_alloc(sizeof (*rp), KM_SLEEP);
			mutex_enter(&nfs_rtable_lock);

			/*
			 * There may be a race condition if someone else
			 * alloc's the rnode while we're asleep, so we
			 * check again and recover if found
			 */
			if ((trp = rfind(fh, vfsp)) != NULL) {
				kmem_free((caddr_t)rp, sizeof (*rp));
				mutex_enter(&rpfreelist_lock);
				rnew--;
				mutex_exit(&rpfreelist_lock);
				rp = trp;
				goto rnode_found;
			}
		}
		bzero((caddr_t)rp, sizeof (*rp));
		ASSERT(rpfreelist == NULL || rpfreelist->r_freeb != NULL);
		ASSERT(rpfreelist == NULL || rpfreelist->r_freef != NULL);
		rw_init(&rp->r_rwlock, "rnode rwlock", RW_DEFAULT, NULL);
		mutex_init(&rp->r_statelock, "rnode state mutex", MUTEX_DEFAULT,
		    NULL);
		rp->r_fh = *fh;
		vp = RTOV(rp);
		VN_HOLD(vp);
		vp->v_op = &nfs_vnodeops;
		if (attr) {
			vp->v_type = n2v_type(attr);
			/*
			 * A translation here seems to be necessary
			 * because this function can be called
			 * with `attr' that has come from the wire,
			 * and been operated on by vattr_to_nattr().
			 * See nfsrootvp()->VOP_GETTATTR()->nfsgetattr()
			 * ->nfs_getattr_otw()->rfscall()->vattr_to_nattr()
			 * ->makenfsnode().
			 */
			if ((attr->na_rdev & 0xffff0000) == 0)
				vp->v_rdev = expdev(attr->na_rdev);
			else
				vp->v_rdev = n2v_rdev(attr);
		}
		vp->v_data = (caddr_t)rp;
		vp->v_vfsp = vfsp;
		rp_addhash(rp);
		newnode++;
	}
rnode_found:
	mutex_exit(&nfs_rtable_lock);
	if (attr) {
		if (!newnode) {
			timestruc_t mtime;

			mtime.tv_sec = attr->na_mtime.tv_sec;
			mtime.tv_nsec = attr->na_mtime.tv_usec*1000;
			nfs_cache_check(RTOV(rp), mtime, attr->na_size);
		}
		nfs_attrcache(RTOV(rp), attr);
	}
	ASSERT(rpfreelist == NULL || rpfreelist->r_freeb != NULL);
	ASSERT(rpfreelist == NULL || rpfreelist->r_freef != NULL);
	return (RTOV(rp));
}

/*
 * Rnode lookup stuff.
 * These routines maintain a table of rnodes hashed by fhandle so
 * that the rnode for an fhandle can be found if it already exists.
 * NOTE: RTABLESIZE must be a power of 2 for rtablehash to work!
 */

#define	BACK	0
#define	FRONT	1

#define	RTABLESIZE	64
#define	rtablehash(fh) \
	((fh->fh_data[2] ^ fh->fh_data[5] ^ fh->fh_data[15]) & (RTABLESIZE-1))

rnode_t *rtable[RTABLESIZE];
int ractive, rreactive, rnhash, rnpages;

/*
 * Put a rnode in the hash table
 */
void
rp_addhash(rp)
	rnode_t *rp;
{
	ASSERT(MUTEX_HELD(&nfs_rtable_lock));
	rp->r_hash = rtable[rtablehash(RTOFH(rp))];
	rtable[rtablehash(RTOFH(rp))] = rp;
	rnhash++;
}

/*
 * Remove a rnode from the hash table
 * The caller must have acquired the nfs_rtable_lock.
 */
void
rp_rmhash(rp)
	rnode_t *rp;
{
	register rnode_t *rt;
	register rnode_t *rtprev = NULL;

	ASSERT(MUTEX_HELD(&nfs_rtable_lock));
	rt = rtable[rtablehash(RTOFH(rp))];
	while (rt != NULL) {
		if (rt == rp) {
			if (rtprev == NULL) {
				rtable[rtablehash(RTOFH(rp))] = rt->r_hash;
			} else {
				rtprev->r_hash = rt->r_hash;
			}
			rnhash--;
			return;
		}
		rtprev = rt;
		rt = rt->r_hash;
	}
}

/*
 * Add an rnode to the front of the free list
 */
STATIC void
add_free(rp, front)
	register rnode_t *rp;
	int front;
{
	mutex_enter(&rpfreelist_lock);
	if (rp->r_freef == NULL) {
		if (rpfreelist == NULL) {
			rp->r_freef = rp;
			rp->r_freeb = rp;
			rpfreelist = rp;
		} else {
			rp->r_freef = rpfreelist;
			rp->r_freeb = rpfreelist->r_freeb;
			rpfreelist->r_freeb->r_freef = rp;
			rpfreelist->r_freeb = rp;
			if (front) {
				rpfreelist = rp;
			}
		}
		rnfree++;
	}
	ASSERT(rpfreelist == NULL || rpfreelist->r_freeb != NULL);
	ASSERT(rpfreelist == NULL || rpfreelist->r_freef != NULL);
	mutex_exit(&rpfreelist_lock);
}

/*
 * Remove an rnode from the free list
 * The caller must hold the rnode free list lock
 */
STATIC void
rm_free(rp)
	register rnode_t *rp;
{
	ASSERT(MUTEX_HELD(&rpfreelist_lock));
	if (rp->r_freef == NULL) {
		return;
	}
	if (rp->r_freef == rp) {
		rpfreelist = NULL;
	} else {
		if (rp == rpfreelist) {
			rpfreelist = rp->r_freef;
		}
		rp->r_freeb->r_freef = rp->r_freef;
		rp->r_freef->r_freeb = rp->r_freeb;
	}
	rp->r_freef = rp->r_freeb = NULL;
	rnfree--;
	ASSERT(rpfreelist == NULL || rpfreelist->r_freeb != NULL);
	ASSERT(rpfreelist == NULL || rpfreelist->r_freef != NULL);
}

/*
 * free resource for rnode
 */
void
rinactive(rp)
	rnode_t *rp;
{
	struct vnode *vp;
	extern int nfs_putapage();

	/*
	 * flush all pages associated with the vnode before re-using it.
	 *
	 * JRC - XXX - Does this cause a problem. Notice that credentials
	 * are being held on free rnodes (otherwise, what would I use for
	 * creds when I flushed the pages.)  Maybe, creds should only be
	 * saved if v_pages != NULL (in nfs_inactive()).
	 */
	vp = RTOV(rp);
	if (vp->v_pages != NULL) {
		/*
		 * XXX:  The following test should never be true but I
		 * have already fixed three separate bugs that cause it
		 * so I suppose that there may be more.  At any rate, I
		 * don't believe that there is any harm in truncing these
		 * pages here;  if we leave them they are likely to
		 * "turn up" in other files. (VLS)
		 */
		ASSERT(vp->v_type != VCHR);
		if ((vp->v_pages != NULL) && (vp->v_type != VCHR)) {
			mutex_enter(&rp->r_statelock);
			rp->r_flags &= ~RDIRTY;
			mutex_exit(&rp->r_statelock);

			(void) pvn_vplist_dirty(vp, 0, nfs_putapage,
				B_INVAL | B_TRUNC, CRED());
		}
	}
	mutex_enter(&rp->r_statelock);
	if (rp->r_cred) {
		crfree(rp->r_cred);
		rp->r_cred = NULL;
	}
	mutex_exit(&rp->r_statelock);
}

/*
 * Put an rnode on the free list.
 */
void
rfree(rp)
	register rnode_t *rp;
{
	if (RTOV(rp)->v_pages == NULL) {
		rinactive(rp);
		add_free(rp, FRONT);
	} else
		add_free(rp, BACK);
	mutex_enter(&rp->r_statelock);
	rp->r_flags &= ~RACTIVE;
	mutex_exit(&rp->r_statelock);
}

/*
 * Lookup a rnode by fhandle.
 */
STATIC rnode_t *
rfind(fh, vfsp)
	fhandle_t *fh;
	struct vfs *vfsp;
{
	register rnode_t *rt;
	struct vnode *vp;

	ASSERT(MUTEX_HELD(&nfs_rtable_lock));
	rt = rtable[rtablehash(fh)];
	while (rt != NULL) {
		if (bcmp((caddr_t)RTOFH(rt), (caddr_t)fh, sizeof (*fh)) == 0 &&
		    vfsp == RTOV(rt)->v_vfsp) {
			vp = RTOV(rt);
			mutex_enter(&vp->v_lock);
			if (++vp->v_count == 1) {
				mutex_exit(&vp->v_lock);
				/*
				 * reactivating a free rnode.
				 */
				rreactive++;
				if (vp->v_pages)
					rnpages++;
			} else {
				mutex_exit(&vp->v_lock);
				ractive++;
			}

			/*
			 * remove rnode from free list, if necessary.
			 */
			mutex_enter(&rpfreelist_lock);
			rm_free(rt);
			mutex_exit(&rpfreelist_lock);

			mutex_enter(&rt->r_statelock);
			rt->r_flags |= RACTIVE;
			mutex_exit(&rt->r_statelock);
			return (rt);
		}
		rt = rt->r_hash;
	}
	return (NULL);
}

/*
 * Invalidate all vnodes for this vfs.
 * NOTE:  assumes vnodes have been written already via rflush().
 * Called by nfs_unmount in an attempt to get the "mount info count"
 * back to zero.  This routine will be filled in if we ever have
 * an LRU rnode cache.
 */
void
rinval(vfsp)
	struct vfs *vfsp;
{
	register rnode_t *rp;
	register struct vnode *vp;

	mutex_enter(&nfs_rtable_lock);
	mutex_enter(&rpfreelist_lock);
	if (rpfreelist != NULL) {
		rp = rpfreelist;
		do {
			vp = RTOV(rp);
			if (vp->v_vfsp == vfsp && vp->v_count == 0) {
				rp_rmhash(rp);
				rinactive(rp);
			}
			rp = rp->r_freef;
		} while (rp != rpfreelist);
	}
	mutex_exit(&rpfreelist_lock);
	mutex_exit(&nfs_rtable_lock);
}

/*
 * return 1 if there is a vnode belonging to this vfs in the rtable cache.
 */
check_rtable(vfsp)
	struct vfs *vfsp;
{
	register rnode_t **rpp, *rp;
	register struct vnode *vp;

	ASSERT(MUTEX_HELD(&nfs_rtable_lock));
	for (rpp = rtable; rpp < &rtable[RTABLESIZE]; rpp++)
		for (rp = *rpp; rp != (rnode_t *)NULL; rp = rp->r_hash) {
			vp = RTOV(rp);
			if (vp->v_vfsp == vfsp && vp->v_count != 0)
				return (1);
		}
	return (0);
}

/*
 * Flush all vnodes in this (or every) vfs.
 * Used by nfs_sync and by nfs_unmount.
 */
void
rflush(vfsp)
	struct vfs *vfsp;
{
	register rnode_t **rpp, *rp;
	register struct vnode *vp;

	mutex_enter(&nfs_rtable_lock);
	for (rpp = rtable; rpp < &rtable[RTABLESIZE]; rpp++) {
		for (rp = *rpp; rp != (struct rnode *)NULL; rp = rp->r_hash) {
			vp = RTOV(rp);
			/*
			 * Don't bother sync'ing a vp if it
			 * is part of virtual swap device or
			 * if VFS is read-only
			 */
			if (IS_SWAPVP(vp) ||
			    (vp->v_vfsp->vfs_flag & VFS_RDONLY) != 0)
				continue;
			/*
			 * If this rnode has pages AND is not on the free
			 * list, flush any dirty pages via putpage.  There
			 * shouldn't be any dirty pages if it's on the free
			 * list, so don't call putpage in that case.
			 * See 1065617 for details.
			 */
			if ((vfsp == (struct vfs *)NULL ||
			    vp->v_vfsp == vfsp) &&
			    vp->v_pages != NULL &&
			    rp->r_freef == NULL && rp->r_freeb == NULL) {
				VN_HOLD(vp);
				(void) VOP_PUTPAGE(vp, (offset_t) 0, 0,
				    B_ASYNC, CRED());
				VN_RELE(vp);

			}
		}
	}
	mutex_exit(&nfs_rtable_lock);
}

static char prefix[] = ".nfs";

static kmutex_t newnum_lock;

char *
newname()
{
	char *news;
	register char *s, *p;
	register uint id;
	static uint newnum = 0;

	mutex_enter(&newnum_lock);
	if (newnum == 0)
		newnum = hrestime.tv_sec & 0xffff;
	id = newnum++;
	mutex_exit(&newnum_lock);

	news = (char *)kmem_alloc((u_int)NFS_MAXNAMLEN, KM_SLEEP);
	s = news;
	p = prefix;
	while (*p != '\0')
		*s++ = *p++;
	while (id != 0) {
		*s++ = "0123456789ABCDEF"[id & 0x0f];
		id >>= 4;
	}
	*s = '\0';
	return (news);
}

int
nfs_subrinit()
{
	int i;
	struct unixauthent *ua;

	mutex_init(&chtable_lock, "chtable_lock", MUTEX_DEFAULT, NULL);
	mutex_init(&unixauthtab_lock, "unixauthtab_lock", MUTEX_DEFAULT, NULL);
	for (i = 0; i < MAXCLIENTS; i++) {
		ua = (struct unixauthent *) kmem_alloc(sizeof (*ua), KM_SLEEP);
		if (ua == NULL)
			cmn_err(CE_PANIC, "nfs_subrinit: kmem_alloc\n");
		ua->ua_auth = NULL;
		ua->ua_next = unixauthtab;
		unixauthtab = ua;
	}
	unixauthlist = unixauthtab;
	mutex_init(&desauthtab_lock, "desauthtab_lock", MUTEX_DEFAULT, NULL);
	mutex_init(&kerbauthtab_lock, "kerbauthtab_lock", MUTEX_DEFAULT, NULL);
	mutex_init(&rpfreelist_lock, "rpfreelist_lock", MUTEX_DEFAULT, NULL);
	mutex_init(&nfs_rtable_lock, "nfs_rtable_lock", MUTEX_DEFAULT, NULL);
	mutex_init(&nfs_flock_lock, "nfs_flock_lock", MUTEX_DEFAULT, NULL);
	mutex_init(&newnum_lock, "newnum_lock", MUTEX_DEFAULT, NULL);

	return (0);
}

enum nfsstat
puterrno(error)
	int error;
{

	switch (error) {
	case EOPNOTSUPP:
		return (NFSERR_OPNOTSUPP);

	case ESTALE:
		return (NFSERR_STALE);

	default:
		return ((enum nfsstat) error);
	}
	/* NOTREACHED */
}

int
geterrno(status)
	enum nfsstat status;
{

	switch ((int) status) {
	case NFSERR_STALE:
		return (ESTALE);

	case NFSERR_OPNOTSUPP:
		return (EOPNOTSUPP);

	default:
		return ((int) status);
	}
	/* NOTREACHED */
}
