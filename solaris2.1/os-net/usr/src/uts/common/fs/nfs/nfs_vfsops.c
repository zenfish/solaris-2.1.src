/*
 *		PROPRIETARY NOTICE (Combined)
 *
 * This source code is unpublished proprietary information
 * constituting, or derived under license from AT&T's Unix(r) System V.
 *
 *
 *
 *		Copyright Notice
 *
 * Notice of copyright on this source code product does not indicate
 * publication.
 *
 *	(c) 1986, 1987, 1988, 1989, 1990, 1991  Sun Microsystems, Inc.
 *	(c) 1983, 1984, 1985, 1986, 1987, 1988, 1989  AT&T.
 *		All rights reserved.
 */

#pragma ident	"@(#)nfs_vfsops.c	1.28	92/08/26 SMI"
/* SVr4.0 1.16 */

#include <sys/param.h>
#include <sys/types.h>
#include <sys/systm.h>
#include <sys/cred.h>
#include <sys/proc.h>
#include <sys/user.h>
#include <sys/vfs.h>
#include <sys/vnode.h>
#include <sys/pathname.h>
#include <sys/uio.h>
#include <sys/tiuser.h>
#include <sys/sysmacros.h>
#include <sys/kmem.h>
#include <sys/kstat.h>
#include <netinet/in.h>
#include <rpc/types.h>
#include <rpc/xdr.h>
#include <rpc/auth.h>
#include <rpc/clnt.h>
#include <nfs/nfs.h>
#include <nfs/nfs_clnt.h>
#include <nfs/rnode.h>
#include <nfs/mount.h>
#include <sys/mount.h>
#include <sys/ioctl.h>
#include <sys/statvfs.h>
#include <sys/errno.h>
#include <sys/debug.h>
#include <sys/cmn_err.h>
#include <sys/utsname.h>
#include <sys/bootconf.h>
#include <sys/modctl.h>

extern vnode_t *makenfsnode(fhandle_t *, struct nfsfattr *, vfs_t *);

extern kmutex_t 	nfs_rtable_lock;
extern int 		nfsdump_maxcount;
extern int 		module_keepcnt;
extern fhandle_t 	nfsdump_fhandle;
extern struct netbuf 	nfsdump_addr;
extern struct knetconfig nfsdump_cf;

extern kstat_named_t *clstat_ptr;
extern kstat_named_t *svstat_ptr;
extern ulong_t clstat_ndata;
extern ulong_t svstat_ndata;
kstat_t *nfs_client_kstat;
kstat_t *nfs_server_kstat;

#define	MAPSIZE	(256/NBBY)

static char nfs_minmap[MAPSIZE];	/* Map for minor device allocation */
static kmutex_t minmap_lock;		/* Lock for minor device map */

int	dump_config(struct pathname *, cred_t *, int *);
STATIC int nfsrootvp(vnode_t **, register vfs_t *, struct knetconfig *,
			struct netbuf *, struct netbuf *, fhandle_t *,
			char *, char *, int, int, cred_t *);

static	void	pathconf_rele(struct mntinfo *);
static	int	pathconf_get(struct mntinfo *, struct nfs_args *);

extern vnode_t	*makenfsnode(fhandle_t *, struct nfsfattr *, vfs_t *);
extern int	vfs_getnum(register char *, int);
extern int	nfstsize();
extern void	nfs_async_stop(register struct vfs *);
extern void	vfs_putnum(register char *, int);
extern int	check_rtable(struct vfs *);
extern void	rp_addhash(rnode_t *);
extern int	rfscall(register mntinfo_t *, int, xdrproc_t, caddr_t,
			xdrproc_t, caddr_t, cred_t *, int *);
extern int	clkset(time_t);
extern void	getfsname(char *, char *);
extern u_int	kobj_getsymvalue(char *, int);
extern size_t	strlen(const char *);
extern char	*strcpy(register char *, register char *);

/*
 * nfs vfs operations.
 */
STATIC	int	nfs_mount(vfs_t *, vnode_t *, struct mounta *, cred_t *);
STATIC	int	nfs_unmount(vfs_t *, cred_t *);
STATIC	int	nfs_root(vfs_t *, vnode_t **);
STATIC	int	nfs_statvfs(register vfs_t *, struct statvfs *);
STATIC	int	nfs_sync(/* vfs_t *, short, cred_t * */);	/* XXX - chs */
STATIC	int	nfs_vget(vfs_t *, vnode_t **, fid_t *);
STATIC	int	nfs_mountroot(vfs_t *, whymountroot_t);
STATIC	int	nfs_swapvp(vfs_t *, vnode_t **, char *);

struct vfsops nfs_vfsops = {
	nfs_mount,
	nfs_unmount,
	nfs_root,
	nfs_statvfs,
	nfs_sync,
	nfs_vget,
	nfs_mountroot,
	nfs_swapvp
};

/*
 * Initialize the vfs structure
 */

int nfsfstyp;

int
nfsinit(vswp, fstyp)
	struct vfssw *vswp;
	int fstyp;
{
	vswp->vsw_vfsops = &nfs_vfsops;
	nfsfstyp = fstyp;

	if ((nfs_client_kstat = kstat_create("nfs", 0, "nfs_client", "misc",
	    KSTAT_TYPE_NAMED, clstat_ndata,
	    KSTAT_FLAG_VIRTUAL | KSTAT_FLAG_WRITABLE)) != NULL) {
		nfs_client_kstat->ks_data = (void *) clstat_ptr;
		kstat_install(nfs_client_kstat);
	}

	if ((nfs_server_kstat = kstat_create("nfs", 0, "nfs_server", "misc",
	    KSTAT_TYPE_NAMED, svstat_ndata,
	    KSTAT_FLAG_VIRTUAL | KSTAT_FLAG_WRITABLE)) != NULL) {
		nfs_server_kstat->ks_data = (void *) svstat_ptr;
		kstat_install(nfs_server_kstat);
	}
	return (0);
}

/*
 * nfs mount vfsop
 * Set up mount info record and attach it to vfs struct.
 */
STATIC int
nfs_mount(vfsp, mvp, uap, cr)
	vfs_t *vfsp;
	vnode_t *mvp;
	struct mounta *uap;
	cred_t *cr;
{
	char *data = uap->dataptr;
	int datalen = uap->datalen;
	int error;
	vnode_t *rtvp = NULL;		/* the server's root */
	mntinfo_t *mi;			/* mount info, pointed at by vfs */
	fhandle_t fh;			/* root fhandle */
	struct nfs_args args;		/* nfs mount arguments */
	struct netbuf addr;		/* server's address */
	int hlen;			/* length of hostname */
	char shostname[HOSTNAMESZ];	/* server's hostname */
	int nlen;			/* length of netname */
	char netname[MAXNETNAMELEN+1];	/* server's netname */
	struct netbuf syncaddr;		/* AUTH_DES time sync addr */
	struct knetconfig *knconf;	/* transport knetconfig structure */

	module_keepcnt++;

	if (!suser(cr)) {
		module_keepcnt--;
		return (EPERM);
	}

	if (mvp->v_type != VDIR) {
		module_keepcnt--;
		return (ENOTDIR);
	}

	/*
	 * get arguments
	 */
	if (datalen != sizeof (args)) {
		module_keepcnt--;
		return (EINVAL);
	}

	if (copyin(data, (caddr_t)&args, sizeof (args))) {
		module_keepcnt--;
		return (EFAULT);
	}

	/*
	 * For now, only check the llock flag on remount.
	 * Remounts need to save the pathconf information.
	 * Part of the infamous static kludge.
	 */
	if (uap->flags & MS_REMOUNT) {
		if ((mi = VFTOMI(vfsp)) != NULL)
			mi->mi_llock = ((args.flags & NFSMNT_LLOCK) != 0);
		module_keepcnt--;
		return (pathconf_get((struct mntinfo*)vfsp->vfs_data, &args));
	}

	mutex_enter(&mvp->v_lock);
	if (mvp->v_count != 1 || (mvp->v_flag & VROOT)) {
		mutex_exit(&mvp->v_lock);
		module_keepcnt--;
		return (EBUSY);
	}
	mutex_exit(&mvp->v_lock);

	/* make sure things are zeroed for errout: */
	addr.buf = NULL;
	syncaddr.buf = NULL;

	/*
	 * A valid knetconfig structure is required.
	 */
	if ((args.flags & NFSMNT_KNCONF) == 0) {
		module_keepcnt--;
		return (EINVAL);
	}

	/*
	 *	Allocate space for a knetconfig structure and
	 *	its strings and copy in from user-land.
	 */
	knconf = (struct knetconfig *) kmem_alloc(sizeof (*knconf),
						KM_SLEEP);
	if (copyin((caddr_t) args.knconf, (caddr_t) knconf,
		sizeof (*knconf)) == -1) {
		kmem_free((caddr_t) knconf, sizeof (*knconf));
		module_keepcnt--;
		return (EFAULT);
	} else {
		size_t nmoved_tmp;
		char *p, *pf;

		pf = (char *) kmem_alloc(KNC_STRSIZE, KM_SLEEP);
		p = (char *) kmem_alloc(KNC_STRSIZE, KM_SLEEP);
		error = copyinstr((caddr_t) knconf->knc_protofmly, pf,
			KNC_STRSIZE, &nmoved_tmp);
		if (!error) {
			error = copyinstr((caddr_t) knconf->knc_proto,
			    p, KNC_STRSIZE, &nmoved_tmp);
			if (!error) {
				knconf->knc_protofmly = pf;
				knconf->knc_proto = p;
			} else {
				kmem_free((caddr_t) pf, KNC_STRSIZE);
				kmem_free((caddr_t) p, KNC_STRSIZE);
				kmem_free((caddr_t) knconf, sizeof (*knconf));
				module_keepcnt--;
				return (error);
			}
		} else {
			kmem_free((caddr_t) pf, KNC_STRSIZE);
			kmem_free((caddr_t) p, KNC_STRSIZE);
			kmem_free((caddr_t) knconf, sizeof (*knconf));
			module_keepcnt--;
			return (error);
		}
	}

	/*
	 * Get server address
	 */
	if (copyin((caddr_t) args.addr, (caddr_t) &addr, sizeof (addr))) {
		addr.buf = (char *) NULL;
		error = EFAULT;
	} else {
		char *userbufptr = addr.buf;

		addr.buf = (char *) kmem_alloc(addr.len, KM_SLEEP);
		addr.maxlen = addr.len;
		if (copyin(userbufptr, addr.buf, addr.len)) {
			kmem_free((caddr_t) addr.buf, addr.len);
			addr.buf = (char *) NULL;
			error = EFAULT;
		}
	}
	if (error)
		goto errout;

	/*
	 * Get the root fhandle
	 */
	if (copyin((caddr_t)args.fh, (caddr_t)&fh, sizeof (fh))) {
		error = EFAULT;
		goto errout;
	}

	/*
	 * Get server's hostname
	 */
	if (args.flags & NFSMNT_HOSTNAME) {
		error = copyinstr(args.hostname, shostname,
			sizeof (shostname), (u_int *)&hlen);
		if (error) {
			goto errout;
		}
	} else
		(void) strncpy(shostname, "unknown-host", sizeof (shostname));


	if (args.flags & (NFSMNT_SECURE | NFSMNT_KERBEROS)) {
		/*
		 * If using AUTH_DES or AUTH_KERB, get time sync netbuf ...
		 */
		if (args.syncaddr == (struct netbuf *) NULL)
			error = EINVAL;
		else {
			if (copyin((caddr_t) args.syncaddr, (caddr_t) &syncaddr,
				sizeof (syncaddr))) {
				syncaddr.buf = (char *) NULL;
				error = EFAULT;
			} else {
				char *userbufptr = syncaddr.buf;

				syncaddr.buf = (char *) kmem_alloc(syncaddr.len,
				    KM_SLEEP);
				syncaddr.maxlen = syncaddr.len;
				if (copyin(userbufptr, syncaddr.buf,
					syncaddr.len)) {
					kmem_free((caddr_t) syncaddr.buf,
						syncaddr.len);
					syncaddr.buf = (char *) NULL;
					error = EFAULT;
				}
			}

			/*
			 * ... and server's netname
			 */
			if (!error)
				error = copyinstr(args.netname, netname,
					sizeof (netname), (u_int *) &nlen);
		}
	} else {
		nlen = -1;
	}
	if (error)
		goto errout;

	/*
	 * Get root vnode.
	 */
	error = nfsrootvp(&rtvp, vfsp, knconf, &addr, &syncaddr, &fh,
			shostname, netname, nlen, args.flags, cr);
	if (error)
		goto errout;

	/*
	 * Set option fields in mount info record
	 */
	mi = VTOMI(rtvp);
	mi->mi_noac = ((args.flags & NFSMNT_NOAC) != 0);
	mi->mi_nocto = ((args.flags & NFSMNT_NOCTO) != 0);
	mi->mi_llock = ((args.flags & NFSMNT_LLOCK) != 0);
	if (args.flags & NFSMNT_RETRANS) {
		mi->mi_retrans = args.retrans;
		if (args.retrans < 0) {
			error = EINVAL;
			goto errout;
		}
	}
	if (args.flags & NFSMNT_TIMEO) {
		/*
		 * With dynamic retransmission, the mi_timeo is used only
		 * as a hint for the first one. The deviation is stored in
		 * units of hz shifted left by two, or 5msec. Since timeo
		 * was in units of 100msec, multiply by 20 to convert.
		 * rtxcur is in unscaled ticks, so multiply by 5.
		 */
		mi->mi_timeo = args.timeo;
		mi->mi_timers[3].rt_deviate = (args.timeo * HZ * 2) / 5;
		mi->mi_timers[3].rt_rtxcur = args.timeo * HZ / 10;
		if (args.timeo <= 0) {
			error = EINVAL;
			goto errout;
		}
	}
	if (args.flags & NFSMNT_GRPID) {
		mi->mi_grpid = 1;
	}
	if (args.flags & NFSMNT_RSIZE) {
		if (args.rsize <= 0) {
			error = EINVAL;
			goto errout;
		}
		mi->mi_tsize = MIN(mi->mi_tsize, args.rsize);
		mi->mi_curread = mi->mi_tsize;
	}
	if (args.flags & NFSMNT_WSIZE) {
		if (args.wsize <= 0) {
			error = EINVAL;
			goto errout;
		}
		mi->mi_stsize = MIN(mi->mi_stsize, args.wsize);
		mi->mi_curwrite = mi->mi_stsize;
	}
	if (args.flags & NFSMNT_ACREGMIN) {
		if (args.acregmin < 0) {
			mi->mi_acregmin = ACMINMAX;
		} else if (args.acregmin == 0) {
			error = EINVAL;
			printf("nfs_mount: acregmin == 0\n");
			goto errout;
		} else {
			mi->mi_acregmin = MIN(args.acregmin, ACMINMAX);
		}
	}
	if (args.flags & NFSMNT_ACREGMAX) {
		if (args.acregmax < 0) {
			mi->mi_acregmax = ACMAXMAX;
		} else if (args.acregmax < mi->mi_acregmin) {
			error = EINVAL;
			printf("nfs_mount: acregmax < acregmin\n");
			goto errout;
		} else {
			mi->mi_acregmax = MIN(args.acregmax, ACMAXMAX);
		}
	}
	if (args.flags & NFSMNT_ACDIRMIN) {
		if (args.acdirmin < 0) {
			mi->mi_acdirmin = ACMINMAX;
		} else if (args.acdirmin == 0) {
			error = EINVAL;
			printf("nfs_mount: acdirmin == 0\n");
			goto errout;
		} else {
			mi->mi_acdirmin = MIN(args.acdirmin, ACMINMAX);
		}
	}
	if (args.flags & NFSMNT_ACDIRMAX) {
		if (args.acdirmax < 0) {
			mi->mi_acdirmax = ACMAXMAX;
		} else if (args.acdirmax < mi->mi_acdirmin) {
			error = EINVAL;
			printf("nfs_mount: acdirmax < acdirmin\n");
			goto errout;
		} else {
			mi->mi_acdirmax = MIN(args.acdirmax, ACMAXMAX);
		}
	}

	if (mi->mi_noac) {
		mi->mi_acregmin = 0;
		mi->mi_acregmax = 0;
		mi->mi_acdirmin = 0;
		mi->mi_acdirmax = 0;
	}
	error = pathconf_get(mi, &args);	/* static pathconf kludge */

errout:
	if (error) {
		if (rtvp) {
			VN_RELE(rtvp);
		}
		kmem_free((caddr_t) knconf->knc_protofmly, KNC_STRSIZE);
		kmem_free((caddr_t) knconf->knc_proto, KNC_STRSIZE);
		kmem_free((caddr_t) knconf, sizeof (*knconf));
		if (addr.buf)
			kmem_free((caddr_t) addr.buf, addr.len);
		if (syncaddr.buf)
			kmem_free((caddr_t) syncaddr.buf, syncaddr.len);
		module_keepcnt--;
	}
	return (error);
}

int nfs_dynamic = 1;		/* global variable to enable dynamic retrans. */

/*
 * The pathconf information is kept on a linked list of kmemalloc'ed
 * structs. We search the list & add a new struct iff there is no other
 * struct with the same information.
 * See sys/pathconf.h for ``the rest of the story.''
 */
struct pathcnf *allpc = NULL;

static int
pathconf_get(mi, ap)
	struct mntinfo *mi;	/* mount info, pointed at by vfs */
	struct nfs_args *ap;	/* nfs mount arguments */
{
	register struct pathcnf *p;
	struct pathcnf pc;

	if (mi->mi_pathconf)
		pathconf_rele(mi);
	mi->mi_pathconf = NULL;
	if ((ap->flags & NFSMNT_POSIX) && ap->pathconf) {
		if (copyin((caddr_t)ap->pathconf, (caddr_t)&pc,
		    sizeof (pc)) != 0)
			return (EFAULT);
		if (_PC_ISSET(_PC_ERROR, pc.pc_mask))
			return (EINVAL);
		for (p = allpc; p; p = p->pc_next)
			if (PCCMP(p, &pc) == 0)
				break;
		if (p) {
			mi->mi_pathconf = p;
			p->pc_refcnt++;
		} else {
			p = (struct pathcnf *)
				kmem_alloc(sizeof (*p), KM_SLEEP);
			*p = pc;
			p->pc_next = allpc;
			p->pc_refcnt = 1;
			allpc = mi->mi_pathconf = p;
		}
	}
	return (0);
}


/*
 * release the static pathconf information
 */

static void
pathconf_rele(mi)
	struct mntinfo *mi;
{
	if (mi->mi_pathconf) {
		if (!--mi->mi_pathconf->pc_refcnt) {
			register struct pathcnf *p;
			register struct pathcnf *p2;

			p2 = p = allpc;
			while (p && p != mi->mi_pathconf) {
				p2 = p;
				p = p->pc_next;
			}
			if (!p)
				cmn_err(CE_PANIC, "mi->pathconf");
			if (p == allpc)
				allpc = p->pc_next;
			else
				p2->pc_next = p->pc_next;
			kmem_free((caddr_t) p, (u_int) sizeof (*p));
			mutex_enter(&mi->mi_async_lock);
			mi->mi_pathconf = NULL;
			mutex_exit(&mi->mi_async_lock);
		}
	}
}

STATIC int
nfsrootvp(rtvpp, vfsp, kp, addr, syncaddr, fh, shostname, netname, nlen, flags,
	cr)
	vnode_t **rtvpp;		/* where to return root vp */
	register vfs_t *vfsp;		/* vfs of fs, if NULL make one */
	struct knetconfig *kp;		/* transport knetconfig structure */
	struct netbuf *addr;		/* server address */
	struct netbuf *syncaddr;	/* AUTH_DES time sync address */
	fhandle_t *fh;			/* swap file fhandle */
	char *shostname;		/* server's hostname */
	char *netname;			/* server's netname */
	int nlen;			/* length of netname, -1 if none */
	int flags;			/* mount flags */
	cred_t *cr;			/* locked user credentials */
{
	register vnode_t *rtvp = NULL;	/* the server's root */
	register mntinfo_t *mi = NULL;	/* mount info point at by vfs */
	struct vattr va;		/* root vnode attributes */
	struct nfsfattr na;		/* root vnode attributes in nfs form */
	struct statvfs sb;		/* server's file system stats */
	register int error;

	ASSERT(cr->cr_ref != 0);

	/*
	 * Create a mount record and link it to the vfs struct.
	 */
	mi = (mntinfo_t *)kmem_zalloc(sizeof (*mi), KM_SLEEP);
	mutex_init(&mi->mi_lock, "mi_lock", MUTEX_DEFAULT, NULL);
	mi->mi_hard = ((flags & NFSMNT_SOFT) == 0);
	mi->mi_int = ((flags & NFSMNT_INT) != 0);
	mi->mi_printed = 0;
	mi->mi_addr = *addr;
	if (flags & (NFSMNT_SECURE | NFSMNT_KERBEROS))
		mi->mi_syncaddr = *syncaddr;
	mi->mi_knetconfig = kp;
	mi->mi_retrans = NFS_RETRIES;
	mi->mi_timeo = NFS_TIMEO;

	mutex_enter(&minmap_lock);
	mi->mi_mntno = vfs_getnum(nfs_minmap, MAPSIZE);
	mutex_exit(&minmap_lock);
	if (mi->mi_mntno == -1) {
		/* too many mounts */
		cmn_err(CE_WARN, "nfsrootvp: too many nfs mounts\n");
		error = EIO;		/* XXX what errno? */
		goto bad;
	}

	bcopy(shostname, mi->mi_hostname, HOSTNAMESZ);
	mi->mi_acregmin = ACREGMIN;
	mi->mi_acregmax = ACREGMAX;
	mi->mi_acdirmin = ACDIRMIN;
	mi->mi_acdirmax = ACDIRMAX;
	mi->mi_netnamelen = nlen;
	if (nlen >= 0) {
		mi->mi_netname = (char *) kmem_alloc((u_int)nlen, KM_SLEEP);
		bcopy(netname, mi->mi_netname, (u_int)nlen);
	}
	mi->mi_authflavor =
		(flags & NFSMNT_SECURE) ? AUTH_DES :
		((flags & NFSMNT_KERBEROS) ? AUTH_KERB : AUTH_UNIX);
	mi->mi_rpctimesync = (flags & NFSMNT_RPCTIMESYNC) ? 1 : 0;

	mi->mi_dynamic = nfs_dynamic;

	/*
	 * Make a vfs struct for nfs.  We do this here instead of below
	 * because rtvp needs a vfs before we can do a getattr on it.
	 */
	vfsp->vfs_fsid.val[0] = mi->mi_mntno;
	vfsp->vfs_fsid.val[1] = nfsfstyp;
	vfsp->vfs_data = (caddr_t)mi;
	vfsp->vfs_fstype = nfsfstyp;

	/*
	 * Initialize fields used to support async putpage operations.
	 */
	mi->mi_async_reqs = mi->mi_async_tail = NULL;
	mi->mi_rthreads = 0;
	mi->mi_flag = 0;
	mutex_init(&mi->mi_async_lock, "nfs async_lock", MUTEX_DEFAULT, NULL);

	/*
	 * Make the root vnode, use it to get attributes,
	 * then remake it with the attributes.
	 */
	rtvp = makenfsnode(fh, (struct nfsfattr *)0, vfsp);
	mutex_enter(&rtvp->v_lock);
	if ((rtvp->v_flag & VROOT) != 0) {
		mutex_exit(&rtvp->v_lock);
		error = EINVAL;
		goto bad;
	}
	rtvp->v_flag |= VROOT;
	mutex_exit(&rtvp->v_lock);

	error = VOP_GETATTR(rtvp, &va, 0, cr);
	if (error)
		goto bad;
	vattr_to_nattr(&va, &na);
	rtvp = makenfsnode(fh, &na, vfsp);

	/*
	 * Remove extra reference count to vnode as the result of two calls
	 * to makenfsnode().
	 */
	VN_RELE(rtvp);
	mi->mi_rootvp = rtvp;

	/*
	 * Get server's filesystem stats.  Use these to set transfer
	 * sizes, filesystem block size, and read-only.
	 */
	error = VFS_STATVFS(vfsp, &sb);
	if (error)
		goto bad;
	mi->mi_tsize = min(NFS_MAXDATA, (u_int)nfstsize());
	mi->mi_curread = mi->mi_tsize;

	/*
	 * Set filesystem block size to maximum data transfer size
	 */
	mi->mi_bsize = NFS_MAXDATA;
	vfsp->vfs_bsize = mi->mi_bsize;

	/*
	 * Need credentials in the rtvp so nfs_bio can find them.
	 */
	if (rtvp->v_type != VREG) {
		crhold(cr);
		VTOR(rtvp)->r_cred = cr;
	} else
		VTOR(rtvp)->r_cred = NULL;

	*rtvpp = rtvp;
	return (0);
bad:
	if (rtvp) {
		VN_RELE(rtvp);
	}
	if (mi) {
		nfs_async_stop(vfsp);
		/*  free up the number we reserved */
		if (mi->mi_mntno != -1) {
			mutex_enter(&minmap_lock);
			vfs_putnum(nfs_minmap, mi->mi_mntno);
			mutex_exit(&minmap_lock);
		}
		if (mi->mi_netnamelen >= 0) {
			kmem_free((caddr_t)mi->mi_netname,
				(u_int)mi->mi_netnamelen);
		}
		mutex_destroy(&mi->mi_lock);
		mutex_destroy(&mi->mi_async_lock);
		kmem_free((caddr_t)mi, sizeof (*mi));
	}
	*rtvpp = NULL;
	return (error);
}

/*
 * vfs operations
 */
STATIC int
nfs_unmount(vfsp, cr)
	vfs_t *vfsp;
	cred_t *cr;
{
	mntinfo_t *mi = VFTOMI(vfsp);
	vnode_t *vp;

	if (!suser(cr))
		return (EPERM);

	/*
	 * Wait until all asynchronous putpage operations on
	 * this file system are complete before flushing rnodes
	 * from the cache.
	 */
	nfs_async_stop(vfsp);

	rflush(vfsp);
	rinval(vfsp);

	vp = mi->mi_rootvp;
	mutex_enter(&nfs_rtable_lock);
	ASSERT(vp->v_count > 0);
	if (vp->v_count != 1) {
		mutex_exit(&nfs_rtable_lock);
		mutex_enter(&mi->mi_async_lock);
		mi->mi_flag &= ~NFS_UNMOUNT_INPROGRESS;
		mutex_exit(&mi->mi_async_lock);
		return (EBUSY);
	}

	/*
	 *	Release root vnode -- but first manually remove its identity
	 *	and pages, since VN_RELE() might decide to hang onto them
	 */
	rp_rmhash(VTOR(vp));
	if (check_rtable(vfsp)) {
		rp_addhash(VTOR(vp));
		mutex_exit(&nfs_rtable_lock);
		mutex_enter(&mi->mi_async_lock);
		mi->mi_flag &= ~NFS_UNMOUNT_INPROGRESS;
		mutex_exit(&mi->mi_async_lock);
		return (EBUSY);
	}

	mutex_exit(&nfs_rtable_lock);

	rinactive(VTOR(vp));
	VN_RELE(vp);

	mutex_enter(&minmap_lock);
	vfs_putnum(nfs_minmap, mi->mi_mntno);
	mutex_exit(&minmap_lock);
	pathconf_rele(mi);
	if (mi->mi_netnamelen >= 0) {
		kmem_free((caddr_t)mi->mi_netname, (u_int)mi->mi_netnamelen);
	}
	kmem_free((caddr_t) mi->mi_addr.buf, mi->mi_addr.len);
	if (mi->mi_authflavor == AUTH_DES)
		kmem_free((caddr_t) mi->mi_syncaddr.buf, mi->mi_syncaddr.len);
	kmem_free((caddr_t) mi->mi_knetconfig->knc_protofmly, KNC_STRSIZE);
	kmem_free((caddr_t) mi->mi_knetconfig->knc_proto, KNC_STRSIZE);
	kmem_free((caddr_t) mi->mi_knetconfig, sizeof (*mi->mi_knetconfig));
	mutex_destroy(&mi->mi_lock);
	mutex_destroy(&mi->mi_async_lock);
	kmem_free((caddr_t)mi, sizeof (*mi));
	module_keepcnt--;
	return (0);
}

/*
 * find root of nfs
 */
STATIC int
nfs_root(vfsp, vpp)
	vfs_t *vfsp;
	vnode_t **vpp;
{
	*vpp = VFTOMI(vfsp)->mi_rootvp;
	VN_HOLD(*vpp);
	return (0);
}

/*
 * Get file system statistics.
 */
STATIC int
nfs_statvfs(vfsp, sbp)
	register vfs_t *vfsp;
	struct statvfs *sbp;
{
	struct nfsstatfs fs;
	mntinfo_t *mi;
	fhandle_t *fh;
	int error = 0;
	int douprintf = 1;

	mi = VFTOMI(vfsp);
	fh = VTOFH(mi->mi_rootvp);
	error = rfscall(mi, RFS_STATFS, xdr_fhandle, (caddr_t)fh,
			xdr_statfs, (caddr_t)&fs, CRED(), &douprintf);
	if (!error) {
		error = geterrno(fs.fs_status);
	}
	if (!error) {
		mutex_enter(&mi->mi_lock);
		if (mi->mi_stsize) {
			mi->mi_stsize = MIN(mi->mi_stsize, fs.fs_tsize);
		} else {
			mi->mi_stsize = fs.fs_tsize;
			mi->mi_curwrite = mi->mi_stsize;
		}
		mutex_exit(&mi->mi_lock);
		sbp->f_bsize = fs.fs_bsize;
		sbp->f_frsize = fs.fs_bsize;
		sbp->f_blocks = fs.fs_blocks;
		sbp->f_bfree = fs.fs_bfree;
		sbp->f_bavail = fs.fs_bavail;
		sbp->f_files = (u_long)-1;
		sbp->f_ffree = (u_long)-1;
		sbp->f_favail = (u_long)-1;
		/*
		 *	XXX - This is wrong, should be a real fsid
		 */
		bcopy((caddr_t)&vfsp->vfs_fsid, (caddr_t)&sbp->f_fsid,
		    sizeof (fsid_t));
		strncpy(sbp->f_basetype, vfssw[vfsp->vfs_fstype].vsw_name,
			FSTYPSZ);
		sbp->f_flag = vf_to_stf(vfsp->vfs_flag);
		sbp->f_namemax = (u_long)-1;
	}
	return (error);
}

static kmutex_t nfs_syncbusy;

/*
 * Flush dirty nfs files for file system vfsp.
 * If vfsp == NULL, all nfs files are flushed.
 */
/*ARGSUSED*/
STATIC int
nfs_sync(vfsp, flag, cr)
	vfs_t *vfsp;
	short flag;
	cred_t *cr;
{

	if (!(flag & SYNC_ATTR) && mutex_tryenter(&nfs_syncbusy) != 0) {
		rflush(vfsp);
		mutex_exit(&nfs_syncbusy);
	}
	return (0);
}

/*ARGSUSED*/
STATIC int
nfs_vget(vfsp, vpp, fidp)
	vfs_t *vfsp;
	vnode_t **vpp;
	fid_t *fidp;
{

	cmn_err(CE_WARN, "nfs_vget called\n");
	return (ENOSYS);
}

/*ARGSUSED*/
STATIC int
nfs_mountroot(vfsp, why)
	vfs_t *vfsp;
	whymountroot_t why;
{
	struct netbuf root_addr;
	vnode_t *rtvp;
	char root_hostname[SYS_NMLN+1];
	fhandle_t root_fhandle;
	int error;
	struct knetconfig *knconf;
	int size;
	char *root_path;
	struct pathname pn;
	char *name;
	int (*root_fptr)();
	cred_t *cr;
	static char	token[10];

#ifdef notyet
	int mod_id = 0;
#endif notyet

	/* do this BEFORE getfile which causes xid stamps to be initialized */
	clkset(-1L);		/* hack for now - until we get time svc? */

	if (why == ROOT_REMOUNT)
		/*
		 * Shouldn't happen.
		 */
		panic("nfs_mountroot: why == ROOT_REMOUNT\n");

	if (why == ROOT_UNMOUNT) {
		/*
		 * Nothing to do for NFS.
		 */
		return (0);
	}

	/*
	 * why == ROOT_INIT
	 */

	name = token;
	*name = 0;
	(void) getfsname("root", name);

	root_fptr = (int (*)()) kobj_getsymvalue("mount_root", 0);
	if (root_fptr == (int (*)()) NULL) {
		cmn_err(CE_WARN, "nfs_mountroot: `mount_root' not found\n");
		return (ENOSYS);		/* XXX */
	}

	pn_alloc(&pn);
	root_path = pn.pn_path;

	knconf = (struct knetconfig *) kmem_alloc(sizeof (*knconf), KM_SLEEP);

	if (error = (*root_fptr)(knconf, *name ? name : "root",
			&root_addr, &root_fhandle, root_hostname, root_path)) {
		cmn_err(CE_WARN, "nfs_mountroot: tp specfic failed %d\n",
			error);
		kmem_free((caddr_t) knconf, sizeof (*knconf));
		pn_free(&pn);
		return (error);
	}

#ifdef notyet
	/*
	 * We're done with it so unload it.
	 *
	 * XXX Better to let the swapper to push it out?
	 */
	if (mod_id != 0)
		if ((error = modunload(mod_id)) != 0)
			cmn_err(CE_WARN, "nfs_mountroot: modunload %d\n",
				error);
#endif

	cr = crgetcred();

	error = nfsrootvp(&rtvp, vfsp, knconf, &root_addr,
		(struct netbuf *)NULL, &root_fhandle, root_hostname,
		(char *)NULL, -1, 0, cr);

	crfree(cr);

	if (error) {
		vfs_unlock(vfsp);
		kmem_free((caddr_t) knconf, sizeof (*knconf));
		pn_free(&pn);
		return (error);
	}

	(void) vfs_lock(vfsp);

	vfs_add((vnode_t *)0, vfsp, 0);

	/*
	 * Set maximum attribute timeouts and turn off close-to-open
	 * consistency checking
	 */
	VFTOMI(vfsp)->mi_acregmin = ACMINMAX;
	VFTOMI(vfsp)->mi_acregmax = ACMAXMAX;
	VFTOMI(vfsp)->mi_acdirmin = ACMINMAX;
	VFTOMI(vfsp)->mi_acdirmax = ACMAXMAX;
	VFTOMI(vfsp)->mi_nocto = 1;

	vfs_unlock(vfsp);

	size = strlen(root_hostname);
	strcpy(rootfs.bo_name, root_hostname);
	rootfs.bo_name[size] = ':';
	strcpy(&rootfs.bo_name[size+1], root_path);

	pn_free(&pn);

	module_keepcnt++;

	return (0);
}

/*ARGSUSED*/
STATIC int
nfs_swapvp(vfsp, vpp, nm)
	vfs_t *vfsp;
	vnode_t **vpp;
	char *nm;
{
	struct netbuf swap_addr;
	char swap_hostname[SYS_NMLN+1];
	fhandle_t swap_fhandle;
	int error;
	struct knetconfig *knconf;
	int size;
	char *swap_path;
	struct pathname pn;
	char *name;
	int (*swap_fptr)();
	struct vattr va;
	cred_t *cr;
	int mod_id = 0;

	name = swapfile.bo_name;
	*name = 0;
	(void) getfsname("swap", name);


	swap_fptr = (int (*)()) kobj_getsymvalue("mount_swap", 0);
	if (swap_fptr == (int (*)()) NULL) {
		cmn_err(CE_WARN, "nfs_swapvp: `mount_swap' not found\n");
		return (ENOSYS);		/* XXX */
	}

	pn_alloc(&pn);
	swap_path = pn.pn_path;

	knconf = (struct knetconfig *) kmem_alloc(sizeof (*knconf), KM_SLEEP);

	if (error = (*swap_fptr)(knconf, *name ? name : "swap",
			&swap_addr, &swap_fhandle, swap_hostname, swap_path)) {
		printf("nfs_swap: tp specfic failed %d\n", error);
		kmem_free((caddr_t) knconf, sizeof (*knconf));
		pn_free(&pn);
		return (error);
	}

	cr = crgetcred();

	if (error = nfsrootvp(vpp, vfsp, knconf, &swap_addr,
			(struct netbuf *)NULL, &swap_fhandle,
			swap_hostname, (char *)NULL, -1, 0, cr)) {
		crfree(cr);
		kmem_free((caddr_t) knconf, sizeof (*knconf));
		pn_free(&pn);
		return (error);
	}

	(*vpp)->v_flag |= VISSWAP;

	size = strlen(swap_hostname);
	strcpy(swapfile.bo_name, swap_hostname);
	swapfile.bo_name[size] = ':';
	strcpy(&swapfile.bo_name[size+1], swap_path);

	/*
	 * Configure dump device
	 */
	if (dump_config(&pn, cr, &mod_id)) {
		/*
		 * No dump device, so make it the same as swap.
		 */
		(void) VOP_GETATTR(*vpp, &va, 0, cr);
		nfsdump_maxcount = va.va_size;
		nfsdump_fhandle = swap_fhandle;
		nfsdump_addr = swap_addr;
		nfsdump_cf = *knconf;
	}

	crfree(cr);

#ifdef notyet
	/*
	 * We're done with it so unload it.
	 *
	 * XXX Better to let the swapper push it out.
	 */
	if (mod_id != 0)
		if ((error = modunload(mod_id)) != 0)
			cmn_err(CE_WARN, "nfs_swapvp: modunload %d\n", error);
#endif
	pn_free(&pn);
	return (0);
}

int
dump_config(pn, cr, mod_idp)
	struct pathname *pn;
	cred_t *cr;
	int *mod_idp;
{
	char dump_hostname[SYS_NMLN+1];
	int error;
	int size;
	char *dump_path;
	char *name;
	char txprt[128];
	int (*dump_fptr)();
	struct vattr va;
	vfs_t *dumpvfsp;

	name = dumpfile.bo_name;
	*name = 0;
	(void) getfsname("dump", name);

	strcpy(txprt, "nfs_dlboot");

	dump_fptr = (int (*)()) kobj_getsymvalue("mount_dump", 0);
	if (dump_fptr == (int (*)()) NULL && *mod_idp != 0) {
		return (ENOSYS);
	}
	/*
	 * The symbol is not in the kernel (yet)
	 * and the module is not loaded, so load
	 * the module and try looking it up again.
	 */
	if ((*mod_idp = modload("misc", txprt)) == 0) {
		return (ENOENT);
	}

	dump_fptr = (int (*)()) kobj_getsymvalue("mount_dump", 0);
	if (dump_fptr == (int (*)()) NULL) {
		return (ENOSYS);		/* XXX */
	}

	dump_path = pn->pn_path;

	if (error = (*dump_fptr)(&nfsdump_cf, *name ? name : "dump",
			&nfsdump_addr, &nfsdump_fhandle,
			dump_hostname, dump_path)) {
		return (error);
	}

	dumpvfsp = (vfs_t *) kmem_alloc(sizeof (vfs_t), KM_SLEEP);
	VFS_INIT(dumpvfsp, &nfs_vfsops, (caddr_t)0);
	if (error = nfsrootvp(&dumpfile.bo_vp, dumpvfsp,
			&nfsdump_cf, &nfsdump_addr, (struct netbuf *)NULL,
			&nfsdump_fhandle, dump_hostname, (char *)NULL,
			-1, 0, cr)) {
		kmem_free((caddr_t) dumpvfsp, sizeof (vfs_t));
		return (error);
	}

	(void) VOP_GETATTR(dumpfile.bo_vp, &va, 0, cr);
	nfsdump_maxcount = 0;

	size = strlen(dump_hostname);
	strcpy(dumpfile.bo_name, dump_hostname);
	dumpfile.bo_name[size] = ':';
	strcpy(&dumpfile.bo_name[size+1], dump_path);
	strcpy(dumpfile.bo_fstype, "nfs");

	return (0);
}

/*
 * Initialization routine for VFS routines.  Should only be called once
 */
int
nfs_vfsinit()
{
	mutex_init(&minmap_lock, "minmap_lock", MUTEX_DEFAULT, NULL);
	mutex_init(&nfs_syncbusy, "nfs_syncbusy", MUTEX_DEFAULT, NULL);
	return (0);
}
