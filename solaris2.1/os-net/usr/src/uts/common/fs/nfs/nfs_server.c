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
 *	(c) 1986, 1987, 1988, 1989, 1990, 1991, 1992  Sun Microsystems, Inc.
 *	(c) 1983, 1984, 1985, 1986, 1987, 1988, 1989  AT&T.
 *		All rights reserved.
 */


/* SVr4.0 1.21 */
#pragma ident	"@(#)nfs_server.c	1.38	92/10/14 SMI"

#include <sys/param.h>
#include <sys/types.h>
#include <sys/systm.h>
#include <sys/cred.h>
#include <sys/proc.h>
#include <sys/user.h>
#include <sys/buf.h>
#include <sys/vfs.h>
#include <sys/vnode.h>
#include <sys/pathname.h>
#include <sys/uio.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/errno.h>
#include <sys/socket.h>
#include <sys/sysmacros.h>
#include <sys/siginfo.h>
#include <netinet/in.h>
#include <sys/tihdr.h>
#include <sys/tiuser.h>
#include <sys/statvfs.h>
#include <sys/t_kuser.h>
#include <sys/kmem.h>
#include <sys/kstat.h>
#include <rpc/types.h>
#include <rpc/auth.h>
#include <rpc/auth_unix.h>
#include <rpc/auth_des.h>
#include <rpc/auth_kerb.h>
#include <rpc/svc.h>
#include <rpc/xdr.h>
#include <nfs/nfs.h>
#include <nfs/export.h>
#include <sys/dirent.h>
#include <sys/cmn_err.h>
#include <sys/debug.h>
#include <vm/hat.h>
#include <vm/as.h>
#include <vm/seg.h>
#include <vm/seg_map.h>
#include <vm/seg_kmem.h>
#include <sys/vtrace.h>

#include <sys/stropts.h>
#include <sys/strsubr.h>

/*
 * rpc service program version range supported
 */
#define	VERSIONMIN	2
#define	VERSIONMAX	2

/*
 * Some "over the wire" UNIX file types.  These are encoded
 * into the mode.  This needs to be fixed in the next rev.
 */
#define	IFMT		0170000		/* type of file */
#define	IFCHR		0020000		/* character special */
#define	IFBLK		0060000		/* block special */
#define	IFSOCK		0140000		/* socket */

/*
 *	Returns true iff exported filesystem is read-only to the given host.
 *	This can happen in two ways:  first, if the default export mode is
 *	read only, and the host's address isn't in the rw list;  second,
 *	if the default export mode is read-write but the host's address
 *	is in the ro list.  The optimization (checking for EX_EXCEPTIONS)
 *	is to allow us to skip the calls to hostinlist if no host exception
 *	lists were loaded.
 *
 *	Note:  this macro should be as fast as possible since it's called
 *	on each NFS modification request.
 *
 *	NFS Fastpath NOTE:
 *	1) It is assumed that the service request argument is only used
 *	   to get the transport which is then passed to svc_getrpccaller().
 */
#define	rdonly(exi, req)						\
	((((exi)->exi_export.ex_flags & EX_RDONLY) &&			\
	    ((((exi)->exi_export.ex_flags & EX_EXCEPTIONS) == 0) ||	\
		!hostinlist(svc_getrpccaller((req)->rq_xprt), 		\
		    &(exi)->exi_export.ex_rwaddrs))) ||			\
	(((exi)->exi_export.ex_flags & EX_RDWR) &&			\
	    (((exi)->exi_export.ex_flags & EX_EXCEPTIONS) &&		\
		hostinlist(svc_getrpccaller((req)->rq_xprt),		\
		    &(exi)->exi_export.ex_roaddrs))))

struct rfsspace {
	struct rfsspace *rs_next;
	caddr_t		rs_dummy;
};

struct {
	kstat_named_t	calls;			/* client requests */
	kstat_named_t	badcalls;		/* rpc failures */
	kstat_named_t	reqs[RFS_NPROC];	/* count of each request */
} svstat = {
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

kstat_named_t *svstat_ptr = (kstat_named_t *) &svstat;
ulong_t svstat_ndata = sizeof (svstat) / sizeof (kstat_named_t);

struct nfs_svc_args {
	int fd;
};

void		rfs_dispatch(struct svc_req *, register SVCXPRT *);
static	void	map_type(register struct vattr *,
			register struct nfsfattr *);
static	void	mblk_to_iov(register mblk_t *, register struct iovec *);

STATIC void 	rfs_getattr(fhandle_t *, register struct nfsattrstat *,
			struct exportinfo *, struct svc_req *, cred_t *);
STATIC void 	rfs_setattr(struct nfssaargs *, register struct nfsattrstat *,
			struct exportinfo *, struct svc_req *, cred_t *);
STATIC void 	rfs_lookup(struct nfsdiropargs *, register struct nfsdiropres *,
			struct exportinfo *, struct svc_req *, cred_t *);
STATIC void 	rfs_readlink(fhandle_t *, register struct nfsrdlnres *,
			struct exportinfo *, struct svc_req *, cred_t *);
STATIC void 	rfs_rlfree(struct nfsrdlnres *);
STATIC void 	rfs_read(register struct nfsreadargs *,
			register struct nfsrdresult *, struct exportinfo *,
			struct svc_req *, cred_t *);
STATIC void 	rfs_rdfree(struct nfsrdresult *);
STATIC void 	rfs_write(struct nfswriteargs *, struct nfsattrstat *,
			register struct exportinfo *, struct svc_req *,
			cred_t *);
STATIC void 	rfs_create(struct nfscreatargs *, struct nfsdiropres *,
			struct exportinfo *, struct svc_req *, cred_t *);
STATIC void 	rfs_remove(struct nfsdiropargs *, enum nfsstat *,
			struct exportinfo *, struct svc_req *, cred_t *);
STATIC void 	rfs_rename(struct nfsrnmargs *, enum nfsstat *,
			struct exportinfo *, struct svc_req *, cred_t *);
STATIC void 	rfs_link(struct nfslinkargs *, enum nfsstat *,
			struct exportinfo *, struct svc_req *, cred_t *);
STATIC void 	rfs_symlink(struct nfsslargs *, enum nfsstat *,
			struct exportinfo *, struct svc_req *, cred_t *);
STATIC void 	rfs_mkdir(struct nfscreatargs *, struct nfsdiropres *,
			struct exportinfo *, struct svc_req *, cred_t *);
STATIC void 	rfs_rmdir(struct nfsdiropargs *, enum nfsstat *,
			struct exportinfo *, struct svc_req *, cred_t *);
STATIC void 	rfs_readdir(struct nfsrddirargs *,
			register struct nfsrddirres *, struct exportinfo *,
			struct svc_req *, cred_t *);
STATIC void 	rfs_rddirfree(struct nfsrddirres *);
STATIC void 	rfs_statfs(fhandle_t *, register struct nfsstatfs *,
			struct exportinfo *, struct svc_req *);
STATIC void 	rfs_null(caddr_t *, caddr_t *);
STATIC void 	rfs_error(caddr_t *, caddr_t *);
STATIC void 	nullfree(void);
STATIC void 	rfsput(struct rfsspace *);

STATIC void nfsfp_start(struct file *);
STATIC void nfsfp_stop(struct file *);

/*
 * NFS Fastpath enable
 * When this variable is set to 1, the NFS fastpath code will be enabled
 * The NFS fast path is ON by default.
 */
int	nfs_fastpath = 1;

int		hostinlist(struct netbuf *, struct exaddrlist *);
int		checkauth(struct exportinfo *, struct svc_req *,
			cred_t *, int);

extern struct vnode *	fhtovp(fhandle_t *, struct exportinfo *);
extern void		rpc_adjustque(vnode_t *, ulong, ulong);
extern void		releasef(file_t *);
extern bool_t		svc_register(SVCXPRT *, u_long, u_long, void (*)(),
				int);
extern void		svc_unregister(u_long, u_long);
extern int		svc_kerb_reg(SVCXPRT *, char *, char *, char *);
extern int		makefh(register fhandle_t *, struct vnode *,
				struct exportinfo *);
extern int		nfstsize();
extern size_t		strlen(const char *);
extern int		nfs_exportinit();

STATIC int	nfsd_count = 0;

/*
 * The next two variables control the streams flow control parameters
 * for the transport endpoint.  The high water mark is set to stop
 * after 9 full size write requests.  The low water mark is set to
 * resume at 4 approximately 9k requests.
 */
ulong	nfs_hiwat = (ulong)82944;	/* 9 * (9 * 1024) */
ulong	nfs_lowat = (ulong)36864;	/* 4 * (9 * 1024) */

int	nfs_hi_low_mark = 0;
kmutex_t nfsd_sync_lock;

/*
 * NFS Server system call.
 * Does all of the work of running a NFS server.
 * uap->fd is the fd of an open transport provider
 */
nfs_svc(uap)
	struct nfs_svc_args *uap;
{
	struct file *fp;
	SVCXPRT *xprt;
	klwp_t *lwp;
	u_long vers;

	/*
	 * XXX - Should pass in thread highwater mark as argument
	 *	This rouinte needs to be setup to support multithreading
	 *	and multiple invocations by the user (i.e. robust).
	 */

	if (getf(uap->fd, &fp))
		return (EBADF);

	/*
	 * We don't need this lock any more, since there is really no
	 * user context, so we shouldn't have any contention for this fp.
	 * Since we have to release the lock before we exit(), we might
	 * as well do so now.
	 */
	releasef(fp);

	/* Now, release client memory; we never return back to user */
	relvm(curproc);

	mutex_enter(&nfsd_sync_lock);

	/* Create a transport handle. */
	if (svc_tli_kcreate(fp, 0, &xprt) != 0) {
		mutex_exit(&nfsd_sync_lock);
		exit(CLD_EXITED, 0);
	}

	if (nfs_hi_low_mark == 0) {
		rpc_adjustque(fp->f_vnode, nfs_hiwat, nfs_lowat);
		nfs_hi_low_mark = 1;
	}
	mutex_exit(&nfsd_sync_lock);

	for (vers = VERSIONMIN; vers <= VERSIONMAX; vers++) {
		(void) svc_register(xprt, NFS_PROGRAM, vers, rfs_dispatch,
		    FALSE);
	}

	mutex_enter(&nfsd_sync_lock);
	nfsd_count++;
	if (nfs_fastpath == 1 && nfsd_count == 1) {
		/*
		 * Start up the fastpath
		 */
		nfsfp_start(fp);
	}
	mutex_exit(&nfsd_sync_lock);
	(void) svc_kerb_reg(xprt, "nfs", "*", 0);
	svc_run(xprt);

	/*
	 * Shutdown this nfsd if svc_run() returns.
	 */
	mutex_enter(&nfsd_sync_lock);
	if (--nfsd_count == 0) {
		for (vers = VERSIONMIN; vers <= VERSIONMAX; vers++) {
			svc_unregister(NFS_PROGRAM, vers);
		}

		/*
		 * Turn off the fast path.  We always call the stop
		 * routine in case somebody messed with the
		 * nfs_fastpath variable after fastpath had been
		 * enabled.
		 */
		nfsfp_stop(fp);
	}
	mutex_exit(&nfsd_sync_lock);
	SVC_DESTROY(xprt);

	/*
	 * The following code implements
	 * sigclearall(ttoproc(curthread));
	 */
	lwp = ttolwp(curthread);
	lwp->lwp_error = EINTR;
	lwp->lwp_cursig = 0;
	if (lwp->lwp_curinfo) {
		kmem_free((caddr_t)lwp->lwp_curinfo,
		    sizeof (*lwp->lwp_curinfo));
		lwp->lwp_curinfo = NULL;
	}
	exit(CLD_EXITED, 0);
}


/*
 * These are the interface routines for the server side of the
 * Network File System.  See the NFS protocol specification
 * for a description of this interface.
 *
 * NFS Fastpath NOTE:
 *	1) It is assumed that the service request argument is only passed
 *	   to the rdonly() routine and that the client address is
 *	   the only datum accessed via the transport handle located in
 *	   the service request structure.
 */


/*
 * Get file attributes.
 * Returns the current attributes of the file with the given fhandle.
 */
/*ARGSUSED*/
STATIC void
rfs_getattr(fhp, ns, exi, req, cr)
	fhandle_t *fhp;
	register struct nfsattrstat *ns;
	struct exportinfo *exi;
	struct svc_req *req;
	cred_t *cr;
{
	int error;
	register struct vnode *vp;
	struct vattr va;

	TRACE_0(TR_FAC_NFS, TR_RFS_GETATTR_START,
		"rfs_getattr_start:");

	vp = fhtovp(fhp, exi);
	if (vp == NULL) {
		ns->ns_status = NFSERR_STALE;
		TRACE_1(TR_FAC_NFS, TR_RFS_GETATTR_END,
			"rfs_getattr_end:(%s)", "stale");
		return;
	}
	va.va_mask = AT_ALL;	/* we want all the attributes */
	TRACE_1(TR_FAC_NFS, TR_VOP_GETATTR_START,
		"vop_getattr_start:(%K)", callee());
	error = VOP_GETATTR(vp, &va, 0, cr);
	TRACE_1(TR_FAC_NFS, TR_VOP_GETATTR_END,
		"vop_getattr_end:(%K)", callee());
	if (!error) {
		vattr_to_nattr(&va, &ns->ns_attr);
		map_type(&va, &ns->ns_attr);
	}
	ns->ns_status = puterrno(error);
	VN_RELE(vp);

	TRACE_1(TR_FAC_NFS, TR_RFS_GETATTR_END,
		"rfs_getattr_end:(%s)", "done");
}

/*
 * Set file attributes.
 * Sets the attributes of the file with the given fhandle.  Returns
 * the new attributes.
 */
STATIC void
rfs_setattr(args, ns, exi, req, cr)
	struct nfssaargs *args;
	register struct nfsattrstat *ns;
	struct exportinfo *exi;
	struct svc_req *req;
	cred_t *cr;
{
	int error;
	int flag;
	register struct vnode *vp;
	struct vattr va;

	TRACE_0(TR_FAC_NFS, TR_RFS_SETATTR_START,
		"rfs_setattr_start:");

	vp = fhtovp(&args->saa_fh, exi);
	if (vp == NULL) {
		ns->ns_status = NFSERR_STALE;
		TRACE_1(TR_FAC_NFS, TR_RFS_SETATTR_END,
			"rfs_setattr_end:(%s)", "stale");
		return;
	}
	if (rdonly(exi, req) || (vp->v_vfsp->vfs_flag & VFS_RDONLY)) {
		error = EROFS;
	} else {
		sattr_to_vattr(&args->saa_sa, &va);

		/*
		 * Allow System V-compatible option to set access and
		 * modified times if root, owner, or write access.
		 *
		 * XXX - Until an NFS Protocol Revision, this may be
		 *	 simulated by setting the client time in the
		 *	 tv_sec field of the access and modified times
		 *	 and setting the tv_nsec field of the modified
		 *	 time to an invalid value (1000000).  This
		 *	 may be detected by servers modified to do the
		 *	 right thing, but will not be disastrous on
		 *	 unmodified servers.
		 * XXX - 1000000 is actually a valid tv_nsec value,
		 *	 so we must look in the pre-converted nfssaargs
		 *	 field instead.
		 * XXX - For now, va_mtime.tv_nsec == -1 flags this in
		 *	 VOP_SETATTR(), but not all file system setattrs
		 *	 respect this convention (for example, s5setattr).
		 */
		if ((va.va_mtime.tv_sec != -1) &&
		    (args->saa_sa.sa_mtime.tv_usec == 1000000)) {
			va.va_mtime = hrestime;
			va.va_atime = va.va_mtime;
			flag = 0;
		} else
			flag = ATTR_UTIME;

		if (va.va_mode != (mode_t) -1)
			va.va_mask |= AT_MODE;
		if (va.va_uid != -1)
			va.va_mask |= AT_UID;
		if (va.va_gid != -1)
			va.va_mask |= AT_GID;
		if (va.va_size != (ulong) -1)
			va.va_mask |= AT_SIZE;
		if (va.va_atime.tv_sec != -1)
			va.va_mask |= AT_ATIME;
		if (va.va_mtime.tv_sec != -1)
			va.va_mask |= AT_MTIME;

		TRACE_0(TR_FAC_NFS, TR_VOP_SETATTR_START,
			"vop_setattr_start:rfs_setattr");
		error = VOP_SETATTR(vp, &va, flag, cr);
		TRACE_0(TR_FAC_NFS, TR_VOP_SETATTR_END,
			"vop_setattr_end:rfs_setattr");
		if (!error) {
			va.va_mask = AT_ALL;	/* get everything */
			TRACE_1(TR_FAC_NFS, TR_VOP_GETATTR_START,
				"vop_getattr_start:(%K)", callee());
			error = VOP_GETATTR(vp, &va, 0, cr);
			TRACE_1(TR_FAC_NFS, TR_VOP_GETATTR_END,
				"vop_getattr_end:(%K)", callee());
			if (!error) {
				vattr_to_nattr(&va, &ns->ns_attr);
				map_type(&va, &ns->ns_attr);
			}
		}
	}
	ns->ns_status = puterrno(error);
	VN_RELE(vp);

	TRACE_1(TR_FAC_NFS, TR_RFS_SETATTR_END,
		"rfs_setattr_end:(%s)", "done");
}

/*
 * Directory lookup.
 * Returns an fhandle and file attributes for file name in a directory.
 */
/*ARGSUSED*/
STATIC void
rfs_lookup(da, dr, exi, req, cr)
	struct nfsdiropargs *da;
	register struct  nfsdiropres *dr;
	struct exportinfo *exi;
	struct svc_req *req;
	cred_t *cr;
{
	int error;
	register struct vnode *dvp;
	struct vnode *vp;
	struct vattr va;
	fhandle_t *fp = &da->da_fhandle;

	TRACE_0(TR_FAC_NFS, TR_RFS_LOOKUP_START,
		"rfs_lookup_start:");

	/*
	 *	Disallow NULL paths
	 */
	if ((da->da_name == (char *) NULL) || (*da->da_name == '\0')) {
		dr->dr_status = NFSERR_ACCES;
		TRACE_1(TR_FAC_NFS, TR_RFS_LOOKUP_END,
			"rfs_lookup_end:(%s)", "access");
		return;
	}

	dvp = fhtovp(&da->da_fhandle, exi);
	if (dvp == NULL) {
		dr->dr_status = NFSERR_STALE;
		TRACE_1(TR_FAC_NFS, TR_RFS_LOOKUP_END,
			"rfs_lookup_end:(%s)", "stale");
		return;
	}

	/*
	 * Fix bug 1064433,
	 * Not allow lookup beyond root.
	 * The file handler refers to the mount point itself
	 * if the fh_data and fh_xdata are equal.
	 */
	if (!strcmp(da->da_name, "..") &&
	    (fp->fh_len == fp->fh_xlen) &&
	    (!bcmp(fp->fh_data, fp->fh_xdata, fp->fh_len))) {
		dr->dr_status = NFSERR_NOENT;
		VN_RELE(dvp);
		TRACE_1(TR_FAC_NFS, TR_RFS_LOOKUP_END,
			"rfs_lookup_end:(%s)", "noent");
		return;
	}


	/*
	 * do lookup.
	 */

	TRACE_1(TR_FAC_NFS, TR_VOP_LOOKUP_START,
		"vop_lookup_start:(%K)", callee());
	error = VOP_LOOKUP(dvp, da->da_name, &vp, (struct pathname *) NULL,
	    0, (struct vnode *) 0, cr);
	TRACE_1(TR_FAC_NFS, TR_VOP_LOOKUP_END,
		"vop_lookup_end:(%K)", callee());

	if (error)
		vp = (struct vnode *)NULL;
	else {
		va.va_mask = AT_ALL;	/* we want everything */
		TRACE_1(TR_FAC_NFS, TR_VOP_GETATTR_START,
			"vop_getattr_start:(%K)", callee());
		error = VOP_GETATTR(vp, &va, 0, cr);
		TRACE_1(TR_FAC_NFS, TR_VOP_GETATTR_END,
			"vop_getattr_end:(%K)", callee());
		if (!error) {
			vattr_to_nattr(&va, &dr->dr_attr);
			map_type(&va, &dr->dr_attr);
			error = makefh(&dr->dr_fhandle, vp, exi);
		}
	}
	dr->dr_status = puterrno(error);
	if (vp) {
		VN_RELE(vp);
	}
	VN_RELE(dvp);

	TRACE_1(TR_FAC_NFS, TR_RFS_LOOKUP_END,
		"rfs_lookup_end:(%s)", "done");
}

/*
 * Read symbolic link.
 * Returns the string in the symbolic link at the given fhandle.
 * NOTE: The Fastpath has its own version of this routine.  If there
 *	are any bugs fixed here, also fix them in nfsfp_rfs_readlink().
 */
/*ARGSUSED*/
STATIC void
rfs_readlink(fhp, rl, exi, req, cr)
	fhandle_t *fhp;
	register struct nfsrdlnres *rl;
	struct exportinfo *exi;
	struct svc_req *req;
	cred_t *cr;
{
	int error;
	struct iovec iov;
	struct uio uio;
	struct vnode *vp;
	struct vattr va;

	TRACE_0(TR_FAC_NFS, TR_RFS_READLINK_START,
		"rfs_readlink_start:");

	vp = fhtovp(fhp, exi);
	if (vp == NULL) {
		rl->rl_status = NFSERR_STALE;
		TRACE_1(TR_FAC_NFS, TR_RFS_READLINK_END,
			"rfs_readlink_end:(%s)", "stale");
		return;
	}

	va.va_mask = AT_MODE;
	error = VOP_GETATTR(vp, &va, 0, cr);
	if (error) {
		VN_RELE(vp);
		rl->rl_status = puterrno(error);
		return;
	}
	if (MANDLOCK(vp, va.va_mode)) {
		VN_RELE(vp);
		rl->rl_status = NFSERR_ACCES;
		return;
	}

	/*
	 * Allocate data for pathname.  This will be freed by rfs_rlfree.
	 */
	rl->rl_data = (char *)kmem_alloc((u_int)MAXPATHLEN, KM_SLEEP);

	/*
	 * Set up io vector to read sym link data
	 */
	iov.iov_base = rl->rl_data;
	iov.iov_len = NFS_MAXPATHLEN;
	uio.uio_iov = &iov;
	uio.uio_iovcnt = 1;
	uio.uio_segflg = UIO_SYSSPACE;
	uio.uio_loffset = 0;
	uio.uio_resid = NFS_MAXPATHLEN;

	/*
	 * read link
	 */
	TRACE_0(TR_FAC_NFS, TR_VOP_READLINK_START,
		"vop_readlink_start:");
	error = VOP_READLINK(vp, &uio, cr);
	TRACE_0(TR_FAC_NFS, TR_VOP_READLINK_END,
		"vop_readlink_end:");

	/*
	 * Clean up
	 */
	if (error) {
		kmem_free((caddr_t)rl->rl_data, (u_int)NFS_MAXPATHLEN);
		rl->rl_count = 0;
		rl->rl_data = NULL;
	} else {
		rl->rl_count = NFS_MAXPATHLEN - uio.uio_resid;
	}
	rl->rl_status = puterrno(error);
	VN_RELE(vp);

	TRACE_1(TR_FAC_NFS, TR_RFS_READLINK_END,
		"rfs_readlink_end:(%s)", "done");
}

/*
 * Free data allocated by rfs_readlink
 */
STATIC void
rfs_rlfree(rl)
	struct nfsrdlnres *rl;
{

	if (rl->rl_data) {
		kmem_free((caddr_t)rl->rl_data, (u_int)NFS_MAXPATHLEN);
		rl->rl_data = NULL;
	}
}

int nfsreadmap = 1;

/*
 * Read data.
 * Returns some data read from the file at the given fhandle.
 */
/*ARGSUSED*/
STATIC void
rfs_read(ra, rr, exi, req, cr)
	register struct nfsreadargs *ra;
	register struct nfsrdresult *rr;
	struct exportinfo *exi;
	struct svc_req *req;
	cred_t *cr;
{
	register struct vnode *vp;
	register int error;
	struct vattr va;
	struct iovec iov;
	struct uio uio;
	int offset;
	char *savedatap;

	TRACE_0(TR_FAC_NFS, TR_RFS_READ_START,
		"rfs_read_start:");

	/*
	 * XXX - There needs to be a check to make sure the client is not
	 * trying to read more than NFS_MAXDATA and somehow return an error
	 * to the client.  Currently, xdr_bytes() catches it, the send
	 * reply fails, and error messages are printed on the server's console.
	 */

	rr->rr_data = NULL;
	rr->rr_count = 0;
	rr->rr_map = NULL;
	vp = fhtovp(&ra->ra_fhandle, exi);
	if (vp == NULL) {
		rr->rr_status = NFSERR_STALE;
		TRACE_1(TR_FAC_NFS, TR_RFS_READ_END,
			"rfs_read_end:(%s)", "stale");
		return;
	}
	if (vp->v_type != VREG)
		error = EISDIR;
	else {
		TRACE_1(TR_FAC_NFS, TR_VOP_RWLOCK_START,
			"vop_rwlock_start:(%K)", callee());
		VOP_RWLOCK(vp, 0);
		TRACE_1(TR_FAC_NFS, TR_VOP_RWLOCK_END,
			"vop_rwlock_end:(%K)", callee());
		/* everything but AT_NBLOCKS */
		va.va_mask = AT_STAT|AT_TYPE|AT_BLKSIZE;
		TRACE_1(TR_FAC_NFS, TR_VOP_GETATTR_START,
			"vop_getattr_start:(%K)", callee());
		error = VOP_GETATTR(vp, &va, 0, cr);
		TRACE_1(TR_FAC_NFS, TR_VOP_GETATTR_END,
			"vop_getattr_end:(%K)", callee());
	}
	if (error)
		goto bad;

	/*
	 * This is a kludge to allow reading of files created
	 * with no read permission.  The owner of the file
	 * is always allowed to read it.
	 */
	if (cr->cr_uid != va.va_uid) {
		TRACE_1(TR_FAC_NFS, TR_VOP_ACCESS_START,
			"vop_access_start:(%K)", callee());
		error = VOP_ACCESS(vp, VREAD, 0, cr);
		TRACE_1(TR_FAC_NFS, TR_VOP_ACCESS_END,
			"vop_access_end:(%K)", callee());
		if (error) {
			/*
			 * Exec is the same as read over the net because
			 * of demand loading.
			 */
			TRACE_1(TR_FAC_NFS, TR_VOP_ACCESS_START,
				"vop_access_start:(%K)", callee());
			error = VOP_ACCESS(vp, VEXEC, 0, cr);
			TRACE_1(TR_FAC_NFS, TR_VOP_ACCESS_END,
				"vop_access_end:(%K)", callee());
		}
		if (error) {
			goto bad;
		}
	}

	if (MANDLOCK(vp, va.va_mode)) {
		error = EACCES;
		goto bad;
	}

	if (ra->ra_offset >= va.va_size) {
		rr->rr_count = 0;
		vattr_to_nattr(&va, &rr->rr_attr);
		goto done;			/* hit EOF */
	}

	/*
	 * Check whether we can do this with segmap,
	 * which would save the copy through the uio.
	 */
	offset = ra->ra_offset & MAXBOFFSET;
	if (nfsreadmap && (offset + ra->ra_count <= MAXBSIZE) &&
	    (vp->v_flag & VNOMAP) == 0) {
		faultcode_t fault_error;

		TRACE_0(TR_FAC_NFS, TR_SEGMAP_GETMAP_START,
			"segmap_getmap_start:rfs_read");
		rr->rr_map = segmap_getmap(segkmap, vp,
		    (u_int)(ra->ra_offset & MAXBMASK));
		TRACE_0(TR_FAC_NFS, TR_SEGMAP_GETMAP_END,
			"segmap_getmap_end:rfs_read");
		rr->rr_data = rr->rr_map + offset;
		rr->rr_count = MIN(va.va_size - ra->ra_offset, ra->ra_count);
		/*
		 * Fault in and lock down the pages.
		 */
		TRACE_0(TR_FAC_NFS, TR_AS_FAULT_START,
			"as_fault_start:rfs_read");
		fault_error = as_fault(kas.a_hat, &kas, rr->rr_data,
		    (u_int)rr->rr_count, F_SOFTLOCK, S_READ);
		TRACE_0(TR_FAC_NFS, TR_AS_FAULT_END,
			"as_fault_end:rfs_read");
		if (fault_error == 0) {
			VN_HOLD(vp);
			rr->rr_vp = vp;
			vattr_to_nattr(&va, &rr->rr_attr);
			goto done;
		} else {
			if (FC_CODE(fault_error) == FC_OBJERR)
				error = FC_ERRNO(fault_error);
			else
				error = EIO;
			(void) segmap_release(segkmap, rr->rr_map, 0);
			/* Fall through and try just doing a read */
		}
	}
	rr->rr_map = NULL;

	/*
	 * Allocate space for data.  This will be freed by xdr_rdresult
	 * when it is called with x_op = XDR_FREE.
	 */
	rr->rr_data = kmem_alloc((u_int)ra->ra_count, KM_SLEEP);

	/*
	 * Set up io vector
	 */
	iov.iov_base = rr->rr_data;
	iov.iov_len = ra->ra_count;
	uio.uio_iov = &iov;
	uio.uio_iovcnt = 1;
	uio.uio_segflg = UIO_SYSSPACE;
	uio.uio_loffset = ra->ra_offset;
	uio.uio_resid = ra->ra_count;
	/*
	 * For now we assume no append mode and
	 * ignore totcount (read ahead)
	 */
	TRACE_0(TR_FAC_NFS, TR_VOP_READ_START,
		"vop_read_start:rfs_read");
	error = VOP_READ(vp, &uio, IO_SYNC, cr);
	TRACE_0(TR_FAC_NFS, TR_VOP_READ_END,
		"vop_read_end:rfs_read");
	if (error) {
		goto bad;
	} else {
		/*
		 * Get attributes again so we can send the latest access
		 * time to the client side for his cache.
		 */
		va.va_mask = AT_ALL;
		TRACE_1(TR_FAC_NFS, TR_VOP_GETATTR_START,
			"vop_getattr_start:(%K)", callee());
		error = VOP_GETATTR(vp, &va, 0, cr);
		TRACE_1(TR_FAC_NFS, TR_VOP_GETATTR_END,
			"vop_getattr_end:(%K)", callee());
		if (error)
			goto bad;
	}
	vattr_to_nattr(&va, &rr->rr_attr);
	rr->rr_count = ra->ra_count - uio.uio_resid;
	/*
	 * free the unused part of the data allocated
	 * NO!! FIX THIS!	XXX
	 */
	if (uio.uio_resid) {
		savedatap = rr->rr_data;
		rr->rr_data = kmem_alloc ((u_int)rr->rr_count, KM_SLEEP);
		bcopy (savedatap, rr->rr_data, rr->rr_count);
		kmem_free(savedatap, (u_int)ra->ra_count);
	}
bad:
	if (error && rr->rr_data != NULL) {
		kmem_free(rr->rr_data, (u_int)ra->ra_count);
		rr->rr_data = NULL;
		rr->rr_count = 0;
	}
done:
	rr->rr_status = puterrno(error);
	if (vp->v_type == VREG) {
		TRACE_1(TR_FAC_NFS, TR_VOP_RWUNLOCK_START,
			"vop_rwunlock_start:(%K)", callee());
		VOP_RWUNLOCK(vp, 0);
		TRACE_1(TR_FAC_NFS, TR_VOP_RWUNLOCK_END,
			"vop_rwunlock_end:(%K)", callee());
	}
	VN_RELE(vp);

	TRACE_1(TR_FAC_NFS, TR_RFS_READ_END,
		"rfs_read_end:(%s)", "done");
}

/*
 * Free data allocated by rfs_read.
 */
STATIC void
rfs_rdfree(rr)
	struct nfsrdresult *rr;
{

	if (rr->rr_map == NULL && rr->rr_data != NULL) {
		kmem_free(rr->rr_data, (u_int)rr->rr_count);
		rr->rr_data = NULL;
	}
}

#define	MAX_IOVECS	12

/*
 * Write data to file.
 * Returns attributes of a file after writing some data to it.
 */
STATIC void
rfs_write(wa, ns, exi, req, cr)
	struct nfswriteargs *wa;
	struct nfsattrstat *ns;
	register struct exportinfo *exi;
	struct svc_req *req;
	cred_t *cr;
{
	register int error;
	register struct vnode *vp;
	register long rlimit;
	struct vattr va;
	struct iovec iov[MAX_IOVECS];
	struct uio uio;

	TRACE_0(TR_FAC_NFS, TR_RFS_WRITE_START,
		"rfs_write_start:");

	vp = fhtovp(&wa->wa_fhandle, exi);
	if (vp == NULL) {
		ns->ns_status = NFSERR_STALE;
		TRACE_1(TR_FAC_NFS, TR_RFS_WRITE_END,
			"rfs_write_end:(%s)", "stale");
		return;
	}
	if (rdonly(exi, req))
		error = EROFS;
	else if (vp->v_type != VREG)
		error = EISDIR;
	else {
		va.va_mask = AT_UID|AT_MODE;
		TRACE_1(TR_FAC_NFS, TR_VOP_GETATTR_START,
			"vop_getattr_start:(%K)", callee());
		error = VOP_GETATTR(vp, &va, 0, cr);
		TRACE_1(TR_FAC_NFS, TR_VOP_GETATTR_END,
			"vop_getattr_end:(%K)", callee());
	}
	if (!error) {
		if (cr->cr_uid != va.va_uid) {
			/*
			 * This is a kludge to allow writes of files created
			 * with read only permission.  The owner of the file
			 * is always allowed to write it.
			 */
			TRACE_1(TR_FAC_NFS, TR_VOP_ACCESS_START,
				"vop_access_start:(%K)", callee());
			error = VOP_ACCESS(vp, VWRITE, 0, cr);
			TRACE_1(TR_FAC_NFS, TR_VOP_ACCESS_END,
				"vop_access_end:(%K)", callee());
		}
		if (MANDLOCK(vp, va.va_mode))
			error = EACCES;
		if (!error) {
			TRACE_1(TR_FAC_NFS, TR_VOP_RWLOCK_START,
				"vop_rwlock_start:(%K)", callee());
			VOP_RWLOCK(vp, 1);
			TRACE_1(TR_FAC_NFS, TR_VOP_RWLOCK_END,
				"vop_rwlock_end:(%K)", callee());
			if (wa->wa_data) {
				struct iovec iov;

				iov.iov_base = wa->wa_data;
				iov.iov_len = wa->wa_count;
				uio.uio_iov = &iov;
				uio.uio_iovcnt = 1;
				uio.uio_segflg = UIO_SYSSPACE;
				uio.uio_loffset = wa->wa_offset;
				uio.uio_resid = wa->wa_count;
				rlimit = u.u_rlimit[RLIMIT_FSIZE].rlim_cur -
				    wa->wa_offset;
				if (rlimit < uio.uio_resid && rlimit > 0)
					uio.uio_resid = rlimit;
				/*
				 * The limit is checked on the client. We
				 * should allow any size writes here.
				 */
				uio.uio_limit =
				    u.u_rlimit[RLIMIT_FSIZE].rlim_cur;

				/*
				 * for now we assume no append mode
				 */
				TRACE_1(TR_FAC_NFS, TR_VOP_WRITE_START,
					"vop_write_start:(%s)", "sync");
				error = VOP_WRITE(vp, &uio, IO_SYNC, cr);
				TRACE_1(TR_FAC_NFS, TR_VOP_WRITE_END,
					"vop_write_end:(%s)", "sync");
			} else {
				register mblk_t *m;
				register struct iovec *iovp;
				register int iovcnt;

				iovcnt = 0;
				for (m = wa->wa_mblk; m; m = m->b_cont)
					iovcnt++;

				if (iovcnt > MAX_IOVECS) {
					iovp = (struct iovec *)
		kmem_alloc((u_int)(sizeof (struct iovec) * iovcnt), KM_SLEEP);
				} else {
					iovp = &iov[0];
				}

				mblk_to_iov(wa->wa_mblk, iovp);
				uio.uio_iov = iovp;
				uio.uio_iovcnt = iovcnt;
				uio.uio_segflg = UIO_SYSSPACE;
				uio.uio_loffset = wa->wa_offset;
				uio.uio_resid = MIN(wa->wa_count, NFS_MAXDATA);

				rlimit = u.u_rlimit[RLIMIT_FSIZE].rlim_cur -
				    wa->wa_offset;
				if (rlimit < uio.uio_resid && rlimit > 0)
					uio.uio_resid = rlimit;
				/*
				 * The limit is checked on the client. We
				 * should allow any size writes here.
				 */
				uio.uio_limit =
				    u.u_rlimit[RLIMIT_FSIZE].rlim_cur;
				/*
				 * For now we assume no append mode.
				 */
				TRACE_1(TR_FAC_NFS, TR_VOP_WRITE_START,
					"vop_write_start:(%s)", "iov sync");
				error = VOP_WRITE(vp, &uio, IO_SYNC, cr);
				TRACE_1(TR_FAC_NFS, TR_VOP_WRITE_END,
					"vop_write_end:(%s)", "iov sync");
				if (iovcnt > MAX_IOVECS) {
					kmem_free((caddr_t)iovp,
				    (u_int)(sizeof (struct iovec) * iovcnt));
				}
			}
			TRACE_1(TR_FAC_NFS, TR_VOP_RWUNLOCK_START,
				"vop_rwunlock_start:(%K)", callee());
			VOP_RWUNLOCK(vp, 1);
			TRACE_1(TR_FAC_NFS, TR_VOP_RWUNLOCK_END,
				"vop_rwunlock_end:(%K)", callee());
		}
	}

	if (!error) {
		/*
		 * Get attributes again so we send the latest mod
		 * time to the client side for his cache.
		 */
		va.va_mask = AT_ALL;	/* now we want everything */
		TRACE_1(TR_FAC_NFS, TR_VOP_GETATTR_START,
			"vop_getattr_start:(%K)", callee());
		error = VOP_GETATTR(vp, &va, 0, cr);
		TRACE_1(TR_FAC_NFS, TR_VOP_GETATTR_END,
			"vop_getattr_end:(%K)", callee());
	}
	ns->ns_status = puterrno(error);
	if (!error)
		vattr_to_nattr(&va, &ns->ns_attr);

	VN_RELE(vp);

	TRACE_1(TR_FAC_NFS, TR_RFS_WRITE_END,
		"rfs_write_end:(%s)", "sync");
}

static void
mblk_to_iov(m, iovp)
	register mblk_t *m;
	register struct iovec *iovp;
{

	while (m != NULL) {
		iovp->iov_base = (caddr_t) m->b_rptr;
		iovp->iov_len = (m->b_wptr - m->b_rptr);
		iovp++;
		m = m->b_cont;
	}
}

/*
 * Create a file.
 * Creates a file with given attributes and returns those attributes
 * and an fhandle for the new file.
 */
STATIC void
rfs_create(args, dr, exi, req, cr)
	struct nfscreatargs *args;
	struct  nfsdiropres *dr;
	struct exportinfo *exi;
	struct svc_req *req;
	cred_t *cr;
{
	register int error;
	struct vattr va;
	struct vnode *vp;
	register struct vnode *dvp;
	register char *name = args->ca_da.da_name;
	struct vnode *tvp;
	int mode;
	int lookup_ok = 0;

	TRACE_0(TR_FAC_NFS, TR_RFS_CREATE_START,
		"rfs_create_start:");

	/*
	 *	Disallow NULL paths
	 */
	if (name == (char *) NULL || (*name == '\0')) {
		dr->dr_status = NFSERR_ACCES;
		TRACE_1(TR_FAC_NFS, TR_RFS_CREATE_END,
			"rfs_create_end:(%s)", "access");
		return;
	}

	sattr_to_vattr(&args->ca_sa, &va);
	/*
	 * This is a completely gross hack to make mknod
	 * work over the wire until we can wack the protocol
	 */
	if ((va.va_mode & IFMT) == IFCHR) {
		va.va_type = VCHR;
		if (va.va_size == (u_long)NFS_FIFO_DEV)
			va.va_type = VFIFO;	/* xtra kludge for named pipe */
		else
			va.va_rdev = (dev_t)va.va_size;
		va.va_size = 0;
	} else if ((va.va_mode & IFMT) == IFBLK) {
		va.va_type = VBLK;
		va.va_rdev = (dev_t)va.va_size;
		va.va_size = 0;
	} else if ((va.va_mode & IFMT) == IFSOCK) {
		va.va_type = VFIFO;
		va.va_mode |= VSUID;
	} else
		va.va_type = VREG;

	va.va_mode &= ~IFMT;

	/*
	 * XXX - Should get exclusive flag and use it.
	 */
	dvp = fhtovp(&args->ca_da.da_fhandle, exi);
	if (dvp == NULL) {
		dr->dr_status = NFSERR_STALE;
		TRACE_1(TR_FAC_NFS, TR_RFS_CREATE_END,
			"rfs_create_end:(%s)", "stale");
		return;
	}

	/* set the va_mask bits before create */
	va.va_mask = AT_TYPE|AT_MODE;
	if (va.va_size != (ulong) -1)
		va.va_mask |= AT_SIZE;
	if (va.va_uid != -1)
		va.va_mask |= AT_UID;
	if (va.va_gid != -1)
		va.va_mask |= AT_GID;
	if (va.va_atime.tv_sec != -1)
		va.va_mask |= AT_ATIME;
	if (va.va_mtime.tv_sec != -1)
		va.va_mask |= AT_MTIME;

	/*
	 * Why was the choice made to use VWRITE as the mode to the
	 * call to VOP_CREATE ? This results in a bug.  When a client
	 * opens a file that already exists and is RDONLY, the second
	 * open fails with an EACESS because of the mode.
	 * bug ID 1054648.
	 */
	mode = VWRITE;
	if ((va.va_size == (ulong) -1) || (va.va_type != VREG)) {
		TRACE_1(TR_FAC_NFS, TR_VOP_LOOKUP_START,
			"vop_lookup_start:(%K)", callee());
		error = VOP_LOOKUP(dvp, name, &tvp, (struct pathname *)NULL, 0,
				    (struct vnode *)NULL, cr);
		TRACE_1(TR_FAC_NFS, TR_VOP_LOOKUP_END,
			"vop_lookup_end:(%K)", callee());
		if (!error) {
			struct vattr at;

			lookup_ok = 1;
			at.va_mask = AT_MODE;
			TRACE_1(TR_FAC_NFS, TR_VOP_GETATTR_START,
				"vop_getattr_start:(%K)", callee());
			error = VOP_GETATTR(tvp, &at, 0, cr);
			TRACE_1(TR_FAC_NFS, TR_VOP_GETATTR_END,
				"vop_getattr_end:(%K)", callee());
			if (!error)
				mode = (at.va_mode & S_IWUSR) ? VWRITE : VREAD;
			VN_RELE(tvp);
		}
	}

	if (!lookup_ok) {
		if (rdonly(exi, req)) {
			error = EROFS;
		} else if (va.va_type != VREG && va.va_type != VFIFO &&
		    va.va_type != VXNAM && !suser(cr)) {
			error = EPERM;
		} else {
			error = 0;
		}
	}
	if (!error) {
		TRACE_0(TR_FAC_NFS, TR_VOP_CREATE_START,
			"vop_create_start:rfs_create");
		error = VOP_CREATE(dvp, name, &va, NONEXCL, mode, &vp, cr);
		TRACE_0(TR_FAC_NFS, TR_VOP_CREATE_END,
			"vop_create_end:rfs_create");
		if (!error) {
			va.va_mask = AT_ALL;
			TRACE_1(TR_FAC_NFS, TR_VOP_GETATTR_START,
				"vop_getattr_start:(%K)", callee());
			error = VOP_GETATTR(vp, &va, 0, cr);
			TRACE_1(TR_FAC_NFS, TR_VOP_GETATTR_END,
				"vop_getattr_end:(%K)", callee());
			if (!error) {
				vattr_to_nattr(&va, &dr->dr_attr);
				map_type(&va, &dr->dr_attr);
				error = makefh(&dr->dr_fhandle, vp, exi);
			}
			VN_RELE(vp);
		}
	}
	dr->dr_status = puterrno(error);
	VN_RELE(dvp);

	TRACE_1(TR_FAC_NFS, TR_RFS_CREATE_END,
		"rfs_create_end:(%s)", "done");
}

/*
 * Remove a file.
 * Remove named file from parent directory.
 */
STATIC void
rfs_remove(da, status, exi, req, cr)
	struct nfsdiropargs *da;
	enum nfsstat *status;
	struct exportinfo *exi;
	struct svc_req *req;
	cred_t *cr;
{
	int error;
	register struct vnode *vp;

	TRACE_0(TR_FAC_NFS, TR_RFS_REMOVE_START,
		"rfs_remove_start:");

	/*
	 *	Disallow NULL paths
	 */
	if ((da->da_name == (char *) NULL) || (*da->da_name == '\0')) {
		*status = NFSERR_ACCES;
		TRACE_1(TR_FAC_NFS, TR_RFS_REMOVE_END,
			"rfs_remove_end:(%s)", "access");
		return;
	}

	vp = fhtovp(&da->da_fhandle, exi);
	if (vp == NULL) {
		*status = NFSERR_STALE;
		TRACE_1(TR_FAC_NFS, TR_RFS_REMOVE_END,
			"rfs_remove_end:(%s)", "stale");
		return;
	}
	if (rdonly(exi, req))
		error = EROFS;
	else {
		TRACE_0(TR_FAC_NFS, TR_VOP_REMOVE_START,
			"vop_remove_start:rfs_remove");
		error = VOP_REMOVE(vp, da->da_name, cr);
		TRACE_0(TR_FAC_NFS, TR_VOP_REMOVE_END,
			"vop_remove_end:rfs_remove");
	}

	*status = puterrno(error);
	VN_RELE(vp);

	TRACE_1(TR_FAC_NFS, TR_RFS_REMOVE_END,
		"rfs_remove_end:(%s)", "done");
}

/*
 * rename a file
 * Give a file (from) a new name (to).
 */
STATIC void
rfs_rename(args, status, exi, req, cr)
	struct nfsrnmargs *args;
	enum nfsstat *status;
	struct exportinfo *exi;
	struct svc_req *req;
	cred_t *cr;
{
	int error;
	register struct vnode *fromvp;
	register struct vnode *tovp;

	TRACE_0(TR_FAC_NFS, TR_RFS_RENAME_START,
		"rfs_rename_start:");

	/*
	 *	Disallow NULL paths
	 */
	if ((args->rna_from.da_name == (char *) NULL) ||
	    (*args->rna_from.da_name == '\0') ||
	    (args->rna_to.da_name == (char *) NULL) ||
	    (*args->rna_to.da_name == '\0')) {
		*status = NFSERR_ACCES;
		TRACE_1(TR_FAC_NFS, TR_RFS_RENAME_END,
			"rfs_rename_end:(%s)", "access");
		return;
	}

	fromvp = fhtovp(&args->rna_from.da_fhandle, exi);
	if (fromvp == NULL) {
		*status = NFSERR_STALE;
		TRACE_1(TR_FAC_NFS, TR_RFS_RENAME_END,
			"rfs_rename_end:(%s)", "from stale");
		return;
	}
	if (rdonly(exi, req)) {
		error = EROFS;
		goto fromerr;
	}
	tovp = fhtovp(&args->rna_to.da_fhandle, exi);
	if (tovp == NULL) {
		*status = NFSERR_STALE;
		VN_RELE(fromvp);
		TRACE_1(TR_FAC_NFS, TR_RFS_RENAME_END,
			"rfs_rename_end:(%s)", "to stale");
		return;
	}
	TRACE_0(TR_FAC_NFS, TR_VOP_RENAME_START,
		"vop_rename_start:rfs_rename");
	error = VOP_RENAME(fromvp, args->rna_from.da_name,
		tovp, args->rna_to.da_name, cr);
	TRACE_0(TR_FAC_NFS, TR_VOP_RENAME_END,
		"vop_rename_end:rfs_rename");
	VN_RELE(tovp);

fromerr:
	VN_RELE(fromvp);
	*status = puterrno(error);

	TRACE_1(TR_FAC_NFS, TR_RFS_RENAME_END,
		"rfs_rename_end:(%s)", "done");
}

/*
 * Link to a file.
 * Create a file (to) which is a hard link to the given file (from).
 */
STATIC void
rfs_link(args, status, exi, req, cr)
	struct nfslinkargs *args;
	enum nfsstat *status;
	struct exportinfo *exi;
	struct svc_req *req;
	cred_t *cr;
{
	int error;
	register struct vnode *fromvp;
	register struct vnode *tovp;

	TRACE_0(TR_FAC_NFS, TR_RFS_LINK_START,
		"rfs_link_start:");

	/*
	 *	Disallow NULL paths
	 */
	if ((args->la_to.da_name == (char *) NULL) ||
	    (*args->la_to.da_name == '\0')) {
		*status = NFSERR_ACCES;
		TRACE_1(TR_FAC_NFS, TR_RFS_LINK_END,
			"rfs_link_end:(%s)", "access");
		return;
	}

	fromvp = fhtovp(&args->la_from, exi);
	if (fromvp == NULL) {
		*status = NFSERR_STALE;
		TRACE_1(TR_FAC_NFS, TR_RFS_LINK_END,
			"rfs_link_end:(%s)", "from stale");
		return;
	}
	tovp = fhtovp(&args->la_to.da_fhandle, exi);
	if (tovp == NULL) {
		*status = NFSERR_STALE;
		VN_RELE(fromvp);
		TRACE_1(TR_FAC_NFS, TR_RFS_LINK_END,
			"rfs_link_end:(%s)", "to stale");
		return;
	}
	if (rdonly(exi, req))
		error = EROFS;
	else {
		TRACE_0(TR_FAC_NFS, TR_VOP_LINK_START,
			"vop_link_start:rfs_link");
		error = VOP_LINK(tovp, fromvp, args->la_to.da_name, cr);
		TRACE_0(TR_FAC_NFS, TR_VOP_LINK_END,
			"vop_link_end:rfs_link");
	}

	*status = puterrno(error);
	VN_RELE(fromvp);
	VN_RELE(tovp);

	TRACE_1(TR_FAC_NFS, TR_RFS_LINK_END,
		"rfs_link_end:(%s)", "done");
}

/*
 * Symbolicly link to a file.
 * Create a file (to) with the given attributes which is a symbolic link
 * to the given path name (to).
 */
STATIC void
rfs_symlink(args, status, exi, req, cr)
	struct nfsslargs *args;
	enum nfsstat *status;
	struct exportinfo *exi;
	struct svc_req *req;
	cred_t *cr;
{
	int error;
	struct vattr va;
	register struct vnode *vp;

	TRACE_0(TR_FAC_NFS, TR_RFS_SYMLINK_START,
		"rfs_symlink_start:");

	/*
	 *	Disallow NULL paths
	 */
	if ((args->sla_from.da_name == (char *) NULL) ||
	    (*args->sla_from.da_name == '\0')) {
		*status = NFSERR_ACCES;
		TRACE_1(TR_FAC_NFS, TR_RFS_SYMLINK_END,
			"rfs_symlink_end:(%s)", "access");
		return;
	}

	sattr_to_vattr(&args->sla_sa, &va);
	va.va_type = VLNK;
	va.va_mask = AT_ALL;
	vp = fhtovp(&args->sla_from.da_fhandle, exi);
	if (vp == NULL) {
		*status = NFSERR_STALE;
		TRACE_1(TR_FAC_NFS, TR_RFS_SYMLINK_END,
			"rfs_symlink_end:(%s)", "stale");
		return;
	}
	if (rdonly(exi, req))
		error = EROFS;
	else {
		TRACE_0(TR_FAC_NFS, TR_VOP_SYMLINK_START,
			"vop_symlink_start:rfs_symlink");
		error = VOP_SYMLINK(vp, args->sla_from.da_name,
		    &va, args->sla_tnm, cr);
		TRACE_0(TR_FAC_NFS, TR_VOP_SYMLINK_END,
			"vop_symlink_end:rfs_symlink");
	}
	*status = puterrno(error);
	VN_RELE(vp);

	TRACE_1(TR_FAC_NFS, TR_RFS_SYMLINK_END,
		"rfs_symlink_end:(%s)", "done");
}

/*
 * Make a directory.
 * Create a directory with the given name, parent directory, and attributes.
 * Returns a file handle and attributes for the new directory.
 */
STATIC void
rfs_mkdir(args, dr, exi, req, cr)
	struct nfscreatargs *args;
	struct  nfsdiropres *dr;
	struct exportinfo *exi;
	struct svc_req *req;
	cred_t *cr;
{
	int error;
	struct vattr va;
	struct vnode *dvp;
	register struct vnode *vp;
	register char *name = args->ca_da.da_name;

	TRACE_0(TR_FAC_NFS, TR_RFS_MKDIR_START,
		"rfs_mkdir_start:");

	/*
	 *	Disallow NULL paths
	 */
	if ((name == (char *) NULL) || (*name == '\0')) {
		dr->dr_status = NFSERR_ACCES;
		TRACE_1(TR_FAC_NFS, TR_RFS_MKDIR_END,
			"rfs_mkdir_end:(%s)", "access");
		return;
	}

	sattr_to_vattr(&args->ca_sa, &va);
	va.va_type = VDIR;
	/*
	 * Should get exclusive flag and pass it on here
	 */
	vp = fhtovp(&args->ca_da.da_fhandle, exi);
	if (vp == NULL) {
		dr->dr_status = NFSERR_STALE;
		TRACE_1(TR_FAC_NFS, TR_RFS_MKDIR_END,
			"rfs_mkdir_end:(%s)", "stale");
		return;
	}
	if (rdonly(exi, req))
		error = EROFS;
	else {
		/* set vattr mask bits before mkdir */
		va.va_mask = AT_TYPE|AT_MODE;
		if (va.va_size != (ulong) -1)
			va.va_mask |= AT_SIZE;
		if (va.va_uid != -1)
			va.va_mask |= AT_UID;
		if (va.va_gid != -1)
			va.va_mask |= AT_GID;
		if (va.va_atime.tv_sec != -1)
			va.va_mask |= AT_ATIME;
		if (va.va_mtime.tv_sec != -1)
			va.va_mask |= AT_MTIME;

		TRACE_0(TR_FAC_NFS, TR_VOP_MKDIR_START,
			"vop_mkdir_start:rfs_mkdir");
		error = VOP_MKDIR(vp, name, &va, &dvp, cr);
		TRACE_0(TR_FAC_NFS, TR_VOP_MKDIR_END,
			"vop_mkdir_end:rfs_mkdir");
		if (!error) {
			/*
			 * Attribtutes of the newly created directory should
			 * be returned to the client.
			 */
			va.va_mask = AT_ALL; /* We want everything */
			TRACE_1(TR_FAC_NFS, TR_VOP_GETATTR_START,
				"vop_getattr_start:(%K)", callee());
			error = VOP_GETATTR(dvp, &va, 0, cr);
			TRACE_1(TR_FAC_NFS, TR_VOP_GETATTR_END,
				"vop_getattr_end:(%K)", callee());
			if (!error) {
				vattr_to_nattr(&va, &dr->dr_attr);
				error = makefh(&dr->dr_fhandle, dvp, exi);
			}
			VN_RELE(dvp);
		}
	}
	dr->dr_status = puterrno(error);
	VN_RELE(vp);

	TRACE_1(TR_FAC_NFS, TR_RFS_MKDIR_END,
		"rfs_mkdir_end:(%s)", "done");
}

/*
 * Remove a directory.
 * Remove the given directory name from the given parent directory.
 */
STATIC void
rfs_rmdir(da, status, exi, req, cr)
	struct nfsdiropargs *da;
	enum nfsstat *status;
	struct exportinfo *exi;
	struct svc_req *req;
	cred_t *cr;
{
	int error;
	register struct vnode *vp;

	TRACE_0(TR_FAC_NFS, TR_RFS_RMDIR_START,
		"rfs_rmdir_start:");

	/*
	 *	Disallow NULL paths
	 */
	if ((da->da_name == (char *) NULL) || (*da->da_name == '\0')) {
		*status = NFSERR_ACCES;
		TRACE_1(TR_FAC_NFS, TR_RFS_RMDIR_END,
			"rfs_rmdir_end:(%s)", "access");
		return;
	}

	vp = fhtovp(&da->da_fhandle, exi);
	if (vp == NULL) {
		*status = NFSERR_STALE;
		TRACE_1(TR_FAC_NFS, TR_RFS_RMDIR_END,
			"rfs_rmdir_end:(%s)", "stale");
		return;
	}
	if (rdonly(exi, req))
		error = EROFS;
	else {
		/*
		 *	VOP_RMDIR now takes a new third argument (the current
		 *	directory of the process).  That's because someone
		 *	wants to return EINVAL if one tries to remove ".".
		 *	Of course, NFS servers have no idea what their
		 *	clients' current directories are.  We fake it by
		 *	supplying a vnode known to exist and illegal to
		 *	remove.
		 */
		TRACE_0(TR_FAC_NFS, TR_VOP_RMDIR_START,
			"vop_rmdir_start:rfs_rmdir");
		error = VOP_RMDIR(vp, da->da_name, rootdir, cr);
		TRACE_0(TR_FAC_NFS, TR_VOP_RMDIR_END,
			"vop_rmdir_end:rfs_rmdir");
	}
	*status = puterrno(error);
	VN_RELE(vp);

	TRACE_1(TR_FAC_NFS, TR_RFS_RMDIR_END,
		"rfs_rmdir_end:(%s)", "done");
}

/*ARGSUSED*/
STATIC void
rfs_readdir(rda, rd, exi, req, cr)
	struct nfsrddirargs *rda;
	register struct nfsrddirres  *rd;
	struct exportinfo *exi;
	struct svc_req *req;
	cred_t *cr;
{
	int error;
	int iseof;
	struct iovec iov;
	struct uio uio;
	register struct vnode *vp;

	TRACE_0(TR_FAC_NFS, TR_RFS_READDIR_START,
		"rfs_readdir_start:");

	vp = fhtovp(&rda->rda_fh, exi);
	if (vp == NULL) {
		rd->rd_status = NFSERR_STALE;
		TRACE_1(TR_FAC_NFS, TR_RFS_READDIR_END,
			"rfs_readdir_end:(%s)", "stale");
		return;
	}
	TRACE_1(TR_FAC_NFS, TR_VOP_RWLOCK_START,
		"vop_rwlock_start:(%K)", callee());
	VOP_RWLOCK(vp, 0);
	TRACE_1(TR_FAC_NFS, TR_VOP_RWLOCK_END,
		"vop_rwlock_end:(%K)", callee());
	if (vp->v_type != VDIR) {
		error = ENOTDIR;
		goto bad;
	}
	/*
	 * check read access of dir.  we have to do this here because
	 * the opendir doesn't go over the wire.
	 */
	TRACE_1(TR_FAC_NFS, TR_VOP_ACCESS_START,
		"vop_access_start:(%K)", callee());
	error = VOP_ACCESS(vp, VREAD, 0, cr);
	TRACE_1(TR_FAC_NFS, TR_VOP_ACCESS_END,
		"vop_access_end:(%K)", callee());
	if (error) {
		goto bad;
	}

	if (rda->rda_count == 0) {
		rd->rd_size = 0;
		rd->rd_eof = FALSE;
		rd->rd_entries = NULL;
		rd->rd_bufsize = 0;
		goto bad;
	}

	rda->rda_count = MIN(rda->rda_count, NFS_MAXDATA);

	/*
	 * Allocate data for entries.  This will be freed by rfs_rdfree.
	 */
	rd->rd_entries = (struct dirent *)kmem_alloc((u_int)rda->rda_count,
	    KM_SLEEP);
	rd->rd_bufsize = rda->rda_count;

	/*
	 * Set up io vector to read directory data
	 */
	iov.iov_base = (caddr_t)rd->rd_entries;
	iov.iov_len = rda->rda_count;
	uio.uio_iov = &iov;
	uio.uio_iovcnt = 1;
	uio.uio_segflg = UIO_SYSSPACE;
	uio.uio_loffset = rda->rda_offset;
	uio.uio_resid = rda->rda_count;

	/*
	 * read directory
	 */
	TRACE_0(TR_FAC_NFS, TR_VOP_READDIR_START,
		"vop_readdir_start:rfs_readdir");
	error = VOP_READDIR(vp, &uio, cr, &iseof);
	TRACE_0(TR_FAC_NFS, TR_VOP_READDIR_END,
		"vop_readdir_end:rfs_readdir");

	/*
	 * Clean up
	 */
	if (error) {
		rd->rd_size = 0;
		goto bad;
	}

	/*
	 * set size and eof
	 */
	if (rda->rda_count && uio.uio_resid == rda->rda_count) {
		rd->rd_size = 0;
		rd->rd_eof = TRUE;
	} else {
		rd->rd_size = rda->rda_count - uio.uio_resid;
		if (iseof)
			rd->rd_eof = TRUE;
		else
			rd->rd_eof = FALSE;
	}

bad:
	TRACE_1(TR_FAC_NFS, TR_VOP_RWUNLOCK_START,
		"vop_rwunlock_start:(%K)", callee());
	VOP_RWUNLOCK(vp, 0);
	TRACE_1(TR_FAC_NFS, TR_VOP_RWUNLOCK_END,
		"vop_rwunlock_end:(%K)", callee());
	VN_RELE(vp);

	rd->rd_status = puterrno(error);

	TRACE_1(TR_FAC_NFS, TR_RFS_READDIR_END,
		"rfs_readdir_end:(%s)", "done");
}

STATIC void
rfs_rddirfree(rd)
	struct nfsrddirres *rd;
{

	kmem_free((caddr_t)rd->rd_entries, (u_int)rd->rd_bufsize);
	rd->rd_entries = NULL;
}

/*ARGSUSED*/
STATIC void
rfs_statfs(fh, fs, exi, req)
	fhandle_t *fh;
	register struct nfsstatfs *fs;
	struct exportinfo *exi;
	struct svc_req *req;
{
	int error;
	struct statvfs sb;
	register struct vnode *vp;

	TRACE_0(TR_FAC_NFS, TR_RFS_STATFS_START,
		"rfs_statfs_start:");

	vp = fhtovp(fh, exi);
	if (vp == NULL) {
		fs->fs_status = NFSERR_STALE;
		TRACE_1(TR_FAC_NFS, TR_RFS_STATFS_END,
			"rfs_statfs_end:(%s)", "stale");
		return;
	}
	error = VFS_STATVFS(vp->v_vfsp, &sb);
	fs->fs_status = puterrno(error);
	if (!error) {
		fs->fs_tsize = nfstsize();
		fs->fs_bsize = sb.f_frsize;
		fs->fs_blocks = sb.f_blocks;
		fs->fs_bfree = sb.f_bfree;
		fs->fs_bavail = sb.f_bavail;
	}
	VN_RELE(vp);

	TRACE_1(TR_FAC_NFS, TR_RFS_STATFS_END,
		"rfs_statfs_end:(%s)", "done");
}

/*ARGSUSED*/
STATIC void
rfs_null(argp, resp)
	caddr_t *argp;
	caddr_t *resp;
{
	/* do nothing */
	/* return (0); */
}

/*ARGSUSED*/
STATIC void
rfs_error(argp, resp)
	caddr_t *argp;
	caddr_t *resp;
{
	/* return (EOPNOTSUPP); */
}

STATIC void
nullfree()
{
}

#ifdef TRACE
char rfscallnames[][20] = {
	"RFS_NULL",	"RFS_GETATTR",	"RFS_SETATTR",	"RFS_ROOT",
	"RFS_LOOKUP",	"RFS_READLINK",	"RFS_READ",	"RFS_WRITECACHE",
	"RFS_WRITE",	"RFS_CREATE",	"REMOVE",	"RFS_RENAME",
	"RFS_LINK",	"RFS_SYMLINK",	"RFS_MKDIR",	"RFS_RMDIR",
	"RFS_READDIR",	"RFS_STATFS"
};
#endif

/*
 * rfs dispatch table
 * Indexed by version, proc
 */

struct rfsdisp {
	void	  (*dis_proc)();	/* proc to call */
	xdrproc_t dis_xdrargs;		/* xdr routine to get args */
	int	  dis_argsz;		/* sizeof args */
	xdrproc_t dis_xdrres;		/* xdr routine to put results */
	int	  dis_ressz;		/* size of results */
	void	  (*dis_resfree)();	/* frees space allocated by proc */
	int	  dis_idempotent;	/* idempotent or not */
} rfsdisptab[][RFS_NPROC]  = {
	{
	/*
	 * VERSION 2
	 * Changed rddirres to have eof at end instead of beginning
	 */
	/* RFS_NULL = 0 */
	{rfs_null, xdr_void, 0,
	    xdr_void, 0, nullfree, 1},
	/* RFS_GETATTR = 1 */
	{rfs_getattr, xdr_fhandle, sizeof (fhandle_t),
	    xdr_attrstat, sizeof (struct nfsattrstat), nullfree, 1},
	/* RFS_SETATTR = 2 */
	{rfs_setattr, xdr_saargs, sizeof (struct nfssaargs),
	    xdr_attrstat, sizeof (struct nfsattrstat), nullfree, 0},
	/* RFS_ROOT = 3 *** NO LONGER SUPPORTED *** */
	{rfs_error, xdr_void, 0,
	    xdr_void, 0, nullfree, 1},
	/* RFS_LOOKUP = 4 */
	{rfs_lookup, xdr_diropargs, sizeof (struct nfsdiropargs),
	    xdr_diropres, sizeof (struct nfsdiropres), nullfree, 1},
	/* RFS_READLINK = 5 */
	{rfs_readlink, xdr_fhandle, sizeof (fhandle_t),
	    xdr_rdlnres, sizeof (struct nfsrdlnres), rfs_rlfree, 1},
	/* RFS_READ = 6 */
	{rfs_read, xdr_readargs, sizeof (struct nfsreadargs),
	    xdr_rdresult, sizeof (struct nfsrdresult), rfs_rdfree, 1},
	/* RFS_WRITECACHE = 7 *** NO LONGER SUPPORTED *** */
	{rfs_error, xdr_void, 0,
	    xdr_void, 0, nullfree, 1},
	/* RFS_WRITE = 8 */
	{rfs_write, xdr_writeargs, sizeof (struct nfswriteargs),
	    xdr_attrstat, sizeof (struct nfsattrstat), nullfree, 0},
	/* RFS_CREATE = 9 */
	{rfs_create, xdr_creatargs, sizeof (struct nfscreatargs),
	    xdr_diropres, sizeof (struct nfsdiropres), nullfree, 0},
	/* RFS_REMOVE = 10 */
	{rfs_remove, xdr_diropargs, sizeof (struct nfsdiropargs),
	    xdr_enum, sizeof (enum nfsstat), nullfree, 0},
	/* RFS_RENAME = 11 */
	{rfs_rename, xdr_rnmargs, sizeof (struct nfsrnmargs),
	    xdr_enum, sizeof (enum nfsstat), nullfree, 0},
	/* RFS_LINK = 12 */
	{rfs_link, xdr_linkargs, sizeof (struct nfslinkargs),
	    xdr_enum, sizeof (enum nfsstat), nullfree, 0},
	/* RFS_SYMLINK = 13 */
	{rfs_symlink, xdr_slargs, sizeof (struct nfsslargs),
	    xdr_enum, sizeof (enum nfsstat), nullfree, 0},
	/* RFS_MKDIR = 14 */
	{rfs_mkdir, xdr_creatargs, sizeof (struct nfscreatargs),
	    xdr_diropres, sizeof (struct nfsdiropres), nullfree, 0},
	/* RFS_RMDIR = 15 */
	{rfs_rmdir, xdr_diropargs, sizeof (struct nfsdiropargs),
	    xdr_enum, sizeof (enum nfsstat), nullfree, 0},
	/* RFS_READDIR = 16 */
	{rfs_readdir, xdr_rddirargs, sizeof (struct nfsrddirargs),
	    xdr_putrddirres, sizeof (struct nfsrddirres), rfs_rddirfree, 1},
	/* RFS_STATFS = 17 */
	{rfs_statfs, xdr_fhandle, sizeof (fhandle_t),
	    xdr_statfs, sizeof (struct nfsstatfs), nullfree, 1},
	}
};

struct rfsspace *rfsfreesp = NULL;
kmutex_t	rfsfreesp_lock;		/* serialize access to rfsfreesp */

int rfssize = 0;

caddr_t
rfsget()
{
	caddr_t ret;

	mutex_enter(&rfsfreesp_lock);
	if (rfsfreesp) {
		ret = (caddr_t)rfsfreesp;
		rfsfreesp = rfsfreesp->rs_next;
		mutex_exit(&rfsfreesp_lock);
	} else {
		mutex_exit(&rfsfreesp_lock);
		ret = kmem_alloc((u_int)rfssize, KM_SLEEP);
	}
	return (ret);
}

STATIC void
rfsput(rs)
	struct rfsspace *rs;
{
	mutex_enter(&rfsfreesp_lock);
	rs->rs_next = rfsfreesp;
	rfsfreesp = rs;
	mutex_exit(&rfsfreesp_lock);
}

/*
 *	If nfs_portmon is set, then clients are required to use privileged
 *	ports (ports < IPPORT_RESERVED) in order to get NFS services.
 *
 *	N.B.:  this attempt to carry forward the already ill-conceived
 *	notion of privileged ports for TCP/UDP is really quite ineffectual.
 *	Not only is it transport-dependent, it's laughably easy to spoof.
 *	If you're really interested in security, you must start with secure
 *	RPC instead.
 */
int nfs_portmon = 1;
const char *nfs_weak_auth_msg = "nfs_server: weak authentication";
const char *nfs_bad_args_msg = "nfs_server: bad getargs";
const char *nfs_bad_sendreply = "nfs_server: bad sendreply";

void
rfs_dispatch(req, xprt)
	struct svc_req *req;
	register SVCXPRT *xprt;
{
	int which;
	int vers;
	caddr_t args = NULL;
	caddr_t res = NULL;
	register struct rfsdisp *disp = NULL;
	struct cred *cr = NULL;
	int error = 0;
	int anon_ok = 0;
	struct exportinfo *exi = NULL;
	register int dupstat;
	label_t qsave;
	struct dupreq *dr;


	which = req->rq_proc;
	if (which < 0 || which >= RFS_NPROC) {
		TRACE_1(TR_FAC_NFS, TR_RFS_DISPATCH_START,
			"rfs_dispatch_start:(%s)",
			"bad");
		svcerr_noproc(req->rq_xprt);
		error++;
		printf("nfs_server: bad proc number\n");
		goto done;
	}
	TRACE_1(TR_FAC_NFS, TR_RFS_DISPATCH_START,
		"rfs_dispatch_start:(%s)",
		rfscallnames[which]);

	vers = req->rq_vers;
	if (vers < VERSIONMIN || vers > VERSIONMAX) {
		svcerr_progvers(req->rq_xprt, (u_long)VERSIONMIN,
		    (u_long)VERSIONMAX);
		error++;
		printf("nfs_server: bad version number\n");
		goto done;
	}
	vers -= VERSIONMIN;
	disp = &rfsdisptab[vers][which];

	/*
	 * Clean up as if a system call just started
	 */
	ttolwp(curthread)->lwp_error = 0;

	/*
	 * Allocate args struct and deserialize into it.
	 */
	args = rfsget();
	bzero(args, (u_int)disp->dis_argsz);
	TRACE_0(TR_FAC_NFS, TR_SVC_GETARGS_START,
		"svc_getargs_start:");
	if (! SVC_GETARGS(xprt, disp->dis_xdrargs, args)) {
		svcerr_decode(xprt);
		error++;
		TRACE_1(TR_FAC_NFS, TR_SVC_GETARGS_END,
			"svc_getargs_end:(%s)", "bad");
		printf("%s\n", (char *)nfs_bad_args_msg);
		goto done;
	}
	TRACE_1(TR_FAC_NFS, TR_SVC_GETARGS_END,
		"svc_getargs_end:(%s)", "good");

	/*
	 * Find export information and check authentication,
	 * setting the credential if everything is ok.
	 */
	if (which != RFS_NULL) {
		/*
		 * XXX: this isn't really quite correct. Instead of doing
		 * this blind cast, we should extract out the fhandle for
		 * each NFS call. What's more, some procedures (like rename)
		 * have more than one fhandle passed in, and we should check
		 * that the two fhandles point to the same exported path.
		 */
		fhandle_t *fh = (fhandle_t *) args;

		/*
		 * Fix for bug 1038302 - corbin
		 * There is a problem here if anonymous access is
		 * disallowed.  If the current request is part of the
		 * client's mount process for the requested filesystem,
		 * then it will carry root (uid 0) credentials on it, and
		 * will be denied by checkauth if that client does not
		 * have explicit root=0 permission.  This will cause the
		 * client's mount operation to fail.  As a work-around,
		 * we check here to see if the request is a getattr or
		 * statfs operation on the exported vnode itself, and
		 * pass a flag to checkauth with the result of this test.
		 *
		 * The filehandle refers to the mountpoint itself if
		 * the fh_data and fh_xdata portions of the filehandle
		 * are equal.
		 */

		if ((which == RFS_GETATTR || which == RFS_STATFS) &&
		    (fh->fh_len == fh->fh_xlen) &&
		    (bcmp(fh->fh_data, fh->fh_xdata, fh->fh_len) == 0)) {
			anon_ok = 1;
		}

		cr = crget();

		TRACE_0(TR_FAC_NFS, TR_FINDEXPORT_START,
			"findexport_start:");
		exi = findexport(&fh->fh_fsid, (struct fid *) &fh->fh_xlen);
		TRACE_0(TR_FAC_NFS, TR_FINDEXPORT_END,
			"findexport_end:");
		if (exi != NULL && !checkauth(exi, req, cr, anon_ok)) {
			svcerr_weakauth(xprt);
			error++;
			printf("%s\n", (char *)nfs_weak_auth_msg);
			goto done;
		}
	}

	/*
	 * Allocate results struct.
	 */
	res = rfsget();
	bzero(res, (u_int)disp->dis_ressz);

	svstat.reqs[which].value.ul++;

	/*
	 * Need to catch exiting nfsd here to release held resources
	 */
	qsave = ttolwp(curthread)->lwp_qsav;
	if (setjmp(&ttolwp(curthread)->lwp_qsav)) {
		crfree(cr);
		if (exi != NULL)
			rw_exit(&exi->exi_lock);
		TRACE_0(TR_FAC_NFS, TR_RFS_SVC_FREEARGS_START,
			"rfs_svc_freeargs_start:");
		(void) SVC_FREEARGS(xprt, disp->dis_xdrargs, args);
		TRACE_0(TR_FAC_NFS, TR_RFS_SVC_FREEARGS_END,
			"rfs_svc_freeargs_end:");
		rfsput((struct rfsspace *)args);
		if (disp->dis_resfree != nullfree)
			(*disp->dis_resfree)(res);
		rfsput((struct rfsspace *)res);
		ttolwp(curthread)->lwp_qsav = qsave;
		longjmp(&ttolwp(curthread)->lwp_qsav);
	}

#define	T_DONTPEND	TRESERVED1
#define	T_WOULDBLOCK	TRESERVED3

	if (!disp->dis_idempotent) {
		TRACE_0(TR_FAC_NFS, TR_SVC_DUP_START,
			"svc_dup_start:");
		dupstat = SVC_DUP(xprt, req, res, disp->dis_ressz, &dr);
		TRACE_0(TR_FAC_NFS, TR_SVC_DUP_END,
			"svc_dup_end:");

		switch (dupstat) {
		case DUP_ERROR:
			svcerr_systemerr(xprt);
			/*FALLTHROUGH*/
		case DUP_INPROGRESS:
			TRACE_1(TR_FAC_NFS, TR_SVC_DUPFOUND,
				"svc_dupfound:(%s)", "in-progress");
			error++;
			break;
		case DUP_NEW:
		case DUP_DROP:
			curthread->t_flag |= T_DONTPEND;
			TRACE_1(TR_FAC_NFS, TR_RFS_PROC_START,
				"rfs_proc_start:(%s)", "non-idem");
			(*disp->dis_proc)(args, res, exi, req, cr);
			TRACE_0(TR_FAC_NFS, TR_RFS_PROC_END,
				"rfs_proc_end:");
			curthread->t_flag &= ~T_DONTPEND;
			if (curthread->t_flag & T_WOULDBLOCK) {
				curthread->t_flag &= ~T_WOULDBLOCK;
				error++;
				TRACE_1(TR_FAC_NFS, TR_SVC_DUPDONE_START,
					"svc_dupdone_start:(%s)", "drop");
				SVC_DUPDONE(xprt, dr, res, disp->dis_ressz,
					    DUP_DROP);
				TRACE_1(TR_FAC_NFS, TR_SVC_DUPDONE_END,
					"svc_dupdone_end:(%s)", "drop");
			} else {
				TRACE_1(TR_FAC_NFS, TR_SVC_DUPDONE_START,
					"svc_dupdone_start:(%s)", "done");
				SVC_DUPDONE(xprt, dr, res, disp->dis_ressz,
					    DUP_DONE);
				TRACE_1(TR_FAC_NFS, TR_SVC_DUPDONE_END,
					"svc_dupdone_end:(%s)", "done");
			}
			break;
		case DUP_DONE:
			TRACE_1(TR_FAC_NFS, TR_SVC_DUPFOUND,
				"svc_dupfound:(%s)", "done");
			break;
		}

	} else {
		curthread->t_flag |= T_DONTPEND;
		TRACE_1(TR_FAC_NFS, TR_RFS_PROC_START,
			"rfs_proc_start:(%s)", "idem");
		(*disp->dis_proc)(args, res, exi, req, cr);
		TRACE_0(TR_FAC_NFS, TR_RFS_PROC_END,
			"rfs_proc_end:");
		curthread->t_flag &= ~T_DONTPEND;
		if (curthread->t_flag & T_WOULDBLOCK) {
			curthread->t_flag &= ~T_WOULDBLOCK;
			error++;
		}
	}

	ttolwp(curthread)->lwp_qsav = qsave;

done:
	if (exi != NULL)
		rw_exit(&exi->exi_lock);

	/*
	 * Free arguments struct
	 */
	TRACE_0(TR_FAC_NFS, TR_RFS_SVC_FREEARGS_START,
		"rfs_svc_freeargs_start:");
	if (!SVC_FREEARGS(xprt, disp != NULL ? disp->dis_xdrargs : NULL,
	    args)) {
		printf("nfs_server: bad freeargs\n");
		error++;
	}
	TRACE_0(TR_FAC_NFS, TR_RFS_SVC_FREEARGS_END,
		"rfs_svc_freeargs_end:");

	if (args != NULL) {
		rfsput((struct rfsspace *)args);
	}

	/*
	 * Serialize and send results struct
	 */
	if (!error) {
		TRACE_0(TR_FAC_NFS, TR_RFS_SVC_SENDREPLY_START,
			"rfs_svc_sendreply_start:");

		if (!svc_sendreply(xprt, disp->dis_xdrres, res)) {
			printf("%s\n", (char *)nfs_bad_sendreply);
			error++;
		}

		TRACE_0(TR_FAC_NFS, TR_RFS_SVC_SENDREPLY_END,
			"rfs_svc_sendreply_end:");
	}

	/*
	 * Free results struct
	 */
	if (res != NULL) {
		if (disp->dis_resfree != nullfree) {
			TRACE_0(TR_FAC_NFS, TR_RFS_SVC_FREERES_START,
				"rfs_svc_freeres_start:");
			(*disp->dis_resfree)(res);
			TRACE_0(TR_FAC_NFS, TR_RFS_SVC_FREERES_END,
				"rfs_svc_freeres_end:");
		}
		rfsput((struct rfsspace *)res);
		TRACE_0(TR_FAC_NFS, TR_RFS_SVC_FREERES_END,
			"rfs_svc_freeres_end:");

	}

	if (cr) {
		TRACE_0(TR_FAC_NFS, TR_RFS_CRFREE_START,
			"rfs_crfree_start:");
		crfree(cr);
		TRACE_0(TR_FAC_NFS, TR_RFS_CRFREE_END,
			"rfs_crfree_end:");
	}

	svstat.badcalls.value.ul += error;
	svstat.calls.value.ul++;

	TRACE_0(TR_FAC_NFS, TR_RFS_DISPATCH_END,
		"rfs_dispatch_end:");
}

void
sattr_to_vattr(sa, vap)
	register struct nfssattr *sa;
	register struct vattr *vap;
{
	vap->va_mask = 0;
	vap->va_mode = sa->sa_mode;
	vap->va_uid = sa->sa_uid;
	vap->va_gid = sa->sa_gid;
	vap->va_size = sa->sa_size;
	vap->va_atime.tv_sec  = sa->sa_atime.tv_sec;
	vap->va_atime.tv_nsec = sa->sa_atime.tv_usec*1000;
	vap->va_mtime.tv_sec  = sa->sa_mtime.tv_sec;
	vap->va_mtime.tv_nsec = sa->sa_mtime.tv_usec*1000;
}

static void
map_type(vap, na)
	register struct vattr *vap;
	register struct nfsfattr *na;
{

	if (vap->va_type == VFIFO && (vap->va_mode & VSUID) != 0) {
		na->na_type = (enum nfsftype) 6;
		na->na_mode &= ~IFMT;
		na->na_mode |= IFSOCK;
	}
}

/*
 * Convert an fhandle into a vnode.
 * Uses the file id (fh_len + fh_data) in the fhandle to get the vnode.
 * WARNING: users of this routine must do a VN_RELE on the vnode when they
 * are done with it.
 */
struct vnode *
fhtovp(fh, exi)
	fhandle_t *fh;
	struct exportinfo *exi;
{
	register struct vfs *vfsp;
	struct vnode *vp;
	int error;

	TRACE_0(TR_FAC_NFS, TR_FHTOVP_START,
		"fhtovp_start:");

	if (exi == NULL) {
		TRACE_1(TR_FAC_NFS, TR_FHTOVP_END,
			"fhtovp_end:(%s)", "exi NULL");
		return (NULL);	/* not exported */
	}
	vfsp = getvfs(&fh->fh_fsid);
	if (vfsp == NULL) {
		TRACE_1(TR_FAC_NFS, TR_FHTOVP_END,
			"fhtovp_end:(%s)", "getvfs NULL");
		return (NULL);
	}
	error = VFS_VGET(vfsp, &vp, (struct fid *)&(fh->fh_len));
	if (error || vp == NULL) {
		TRACE_1(TR_FAC_NFS, TR_FHTOVP_END,
			"fhtovp_end:(%s)", "VFS_GET failed or vp NULL");
		return (NULL);
	}
	TRACE_1(TR_FAC_NFS, TR_FHTOVP_END,
		"fhtovp_end:(%s)", "end");
	return (vp);
}

/*
 *	Determine whether two addresses are equal.
 *
 *	This is not as easy as it seems, since netbufs are opaque addresses
 *	and we're really concerned whether the host parts of the addresses
 *	are equal.  The solution is to check the supplied mask, whose address
 *	bits are 1 if we should compare the corresponding bits in addr1 and
 *	addr2, and 0 otherwise.
 */
eqaddr(addr1, addr2, mask)
	struct netbuf *addr1;
	struct netbuf *addr2;
	struct netbuf *mask;
{
	register char *a1, *a2, *m, *mend;

	if ((addr1->len != addr2->len) || (addr1->len != mask->len))
		return (0);

	for (a1 = addr1->buf,
		a2 = addr2->buf,
		m = mask->buf,
		mend = mask->buf + mask->len; m < mend; a1++, a2++, m++)
		if (((*a1) & (*m)) != ((*a2) & (*m)))
			return (0);
	return (1);
}

hostinlist(na, addrs)
	struct netbuf *na;
	struct exaddrlist *addrs;
{
	int i;

	for (i = 0; i < addrs->naddrs; i++) {
		if (eqaddr(na, &addrs->addrvec[i], &addrs->addrmask[i])) {
			return (1);
		}
	}
	return (0);
}

/*
 * Check to see if the given name corresponds to a
 * root user of the exported filesystem.
 * Used for AUTH_DES
 */
rootname(ex, netname)
	struct export *ex;
	char *netname;
{
	int i;
	uint_t namelen;

	namelen = strlen(netname) + 1;
	for (i = 0; i < ex->ex_des.nnames; i++) {
		if (bcmp(netname, ex->ex_des.rootnames[i], namelen) == 0) {
			return (1);
		}
	}
	return (0);
}

/*
 * Check to see if the given name corresponds to a
 * root user of the exported filesystem.
 * Kerberos principal name is "root"
 * Instance is the client's machine name.
 * Used for AUTH_KERB
 */
kerbrootname(ex, akcc)
	struct export *ex;
	struct authkerb_clnt_cred *akcc;
{
	int i;
	uint_t namelen;

	if (bcmp(akcc->pname, "root", 5) != 0) {
		/* not a root user */
		goto notroot;
	}

	/* now check the instance for machine name match */
	namelen = strlen(akcc->pinst) + 1;
	for (i = 0; i < ex->ex_kerb.nnames; i++) {
		if (bcmp(akcc->pinst, ex->ex_kerb.rootnames[i], namelen) == 0) {
			return (1);
		}
	}

notroot:
	return (0);
}

/*
 * Fix for bug 1038302 - corbin
 * Added anon_ok argument.
 */
checkauth(exi, req, cr, anon_ok)
	struct exportinfo *exi;
	struct svc_req *req;
	cred_t *cr;
	int anon_ok;
{
	struct authunix_parms *aup;
	struct authdes_cred *adc;
	struct authkerb_clnt_cred *akcc;
	int flavor;
	short grouplen;

	/*
	 *	Check for privileged port number
	 *	N.B.:  this assumes that we know the format of a netbuf.
	 */
	if (nfs_portmon) {
		struct sockaddr *ca;
		ca = (struct sockaddr *) svc_getrpccaller(req->rq_xprt)->buf;

		if ((ca->sa_family == AF_INET) &&
		    (ntohs(((struct sockaddr_in *) ca)->sin_port) >=
		    IPPORT_RESERVED)) {
			printf("NFS request from unprivileged port.\n");
			return (0);
		}
	}

	/*
	 * Set uid, gid, and gids to auth params
	 */
	flavor = req->rq_cred.oa_flavor;
	if (flavor != exi->exi_export.ex_auth) {
		flavor = AUTH_NULL;

#ifdef notdef_XXXX
		/*
		 * Fix for bug 1038302 - corbin
		 * only allow anon override if credentials are of the
		 * correct flavor.  XXX is this really necessary?
		 */
		anon_ok = 0;
#endif /* notdef_XXXX */
	}
	switch (flavor) {
	case AUTH_NULL:
		cr->cr_uid = exi->exi_export.ex_anon;
		cr->cr_gid = exi->exi_export.ex_anon;
		cr->cr_ngroups = 0;
		break;

	case AUTH_UNIX:
		aup = (struct authunix_parms *)req->rq_clntcred;
		if (aup->aup_uid == 0 &&
		    !hostinlist(svc_getrpccaller(req->rq_xprt),
		    &exi->exi_export.ex_unix.rootaddrs)) {
			cr->cr_uid = exi->exi_export.ex_anon;
			cr->cr_gid = exi->exi_export.ex_anon;
			cr->cr_ngroups = 0;
		} else {
			cr->cr_uid = aup->aup_uid;
			cr->cr_gid = aup->aup_gid;
			bcopy((caddr_t)aup->aup_gids, (caddr_t)cr->cr_groups,
			    aup->aup_len * sizeof (cr->cr_groups[0]));
			cr->cr_ngroups = aup->aup_len;
		}
		break;


	case AUTH_DES:
		adc = (struct authdes_cred *)req->rq_clntcred;
		if (adc->adc_fullname.window > exi->exi_export.ex_des.window) {
			return (0);
		}
		/*
		 *  XXX
		 *  cr->cr_groups is a gid_t[], while the corresponding
		 *  argument to authdes_getucred is int[].  This works
		 *  ok with present definition of gid_t, but might not
		 *  work if it is changed.
		 */
		if (!authdes_getucred(adc, &cr->cr_uid, &cr->cr_gid,
		    &grouplen, (gid_t *)cr->cr_groups)) {
			if (rootname(&exi->exi_export,
			    adc->adc_fullname.name)) {
				cr->cr_uid = 0;
			} else {
				cr->cr_uid = exi->exi_export.ex_anon;
			}
			cr->cr_gid = exi->exi_export.ex_anon;
			grouplen = 0;
		} else if ((cr->cr_uid == 0) && !rootname(&exi->exi_export,
		    adc->adc_fullname.name)) {
			cr->cr_uid = cr->cr_gid = exi->exi_export.ex_anon;
			grouplen = 0;
		}
		cr->cr_ngroups = grouplen;
		break;

	case AUTH_KERB:
		akcc = (struct authkerb_clnt_cred *)req->rq_clntcred;
		if (akcc->window > exi->exi_export.ex_kerb.window) {
			return (0);
		}
		/*
		 *  XXX
		 *  cr->cr_groups is a gid_t[], while the corresponding
		 *  argument to authkerb_getucred is int[].  This works
		 *  ok with present definition of gid_t, but might not
		 *  work if it is changed.
		 */
		if (!authkerb_getucred(req, &cr->cr_uid,
		    &cr->cr_gid, &grouplen, (int *)cr->cr_groups)) {
			if (kerbrootname(&exi->exi_export, akcc)) {
				cr->cr_uid = 0;
			} else {
				cr->cr_uid = exi->exi_export.ex_anon;
			}
			cr->cr_gid = exi->exi_export.ex_anon;
			grouplen = 0;
		} else if ((cr->cr_uid == 0) &&
		    !kerbrootname(&exi->exi_export, akcc)) {
			cr->cr_uid = cr->cr_gid = exi->exi_export.ex_anon;
			grouplen = 0;
		}
		cr->cr_ngroups = grouplen;
		break;

	default:
		return (0);
	}

	/*
	 *  Even if anon access is disallowed via ex_anon==-1, we allow this
	 *  access if anon_ok is set.  So set creds to the default "nobody"
	 *  id.
	 */
	if (cr->cr_uid == (uid_t) -1) {
		cr->cr_uid = UID_NOBODY;
		cr->cr_gid = GID_NOBODY;
	} else {
		/* creds are valid even if anonymous, so set flag */
		anon_ok = 1;
	}

	/*
	 * Set real UID/GID to effective UID/GID
	 * corbin 6/19/90 - Fix bug 1029628
	 */
	cr->cr_ruid = cr->cr_uid;
	cr->cr_rgid = cr->cr_gid;

	return (anon_ok);
}

/*
 * NFS Server initialization routine.  This routine should only be called
 * once.  It performs the following tasks:
 *	- Initialize the rfssize variable
 *	- Initialize all locks
 *	- Call sub-initialization routines (localize access to variables)
 */
int
nfs_srvinit()
{
	int i;
	int error;
	struct rfsdisp *dis;

	for (i = 0; i < 1 + VERSIONMAX - VERSIONMIN; i++)
		for (dis = &rfsdisptab[i][0]; dis < &rfsdisptab[i][RFS_NPROC];
		    dis++) {
			rfssize = MAX(rfssize, dis->dis_argsz);
			rfssize = MAX(rfssize, dis->dis_ressz);
		}

	error = nfs_exportinit();
	if (error != 0) {
		return (error);
	}

	mutex_init(&rfsfreesp_lock, "rfsfreesp_lock", MUTEX_DEFAULT, NULL);
	mutex_init(&nfsd_sync_lock, "nfsd_sync_lock", MUTEX_DEFAULT, NULL);

	return (0);
}

#if	defined(sparc) && defined(SYSV)
/*
 *
 * NFS Fastpath
 * This is a fastpathed version of an NFS server.  The approach was
 * minimalistic, both towards code paths and MT lock usage.  Requests
 * are passed to and from the IP stream module.  This layer was chosen
 * versus the NIU stream driver so that IP fragmentation would be handled.
 * The need for this fastpath exists because of the inefficiencies of the
 * current streams/UDP/KTLI/RPC/XDR implementation.  Once these subsystems are
 * fixed, then the need for this fastpath should disappear.
 *
 * The fastpath handles only the following types of NFS Requests:
 *	- Using the UDP protocol, addressed to port 2049
 *	- Using the RPC authentication flavor AUTH_NULL or AUTH_UNIX
 *
 * NOTES:
 * 1) For sparc architectures, we use XDR overlays where possible instead of
 *    XDR inlining.
 * 2) Currently only works with version 2 of the NFS protocol.
 * 3) Currently only works with version 2 of the RPC protocol.
 *
 */
#include <inet/led.h>
#include <inet/mib2.h>

/*
 * The number of bytes to save at the beginning of a reply for Network
 * protocol headers.  This saves us from having to allocate an mblk to
 * attach to the front of the reply.  If we start using a driver that
 * needs more, then increase this size.
 * Note:
 * 1) Size chosen works for UDP, IP, Ethernet Headers and also gurantees
 *    that the start of the IP header will be double word aligned.
 */
#define	MAXSZ_NIU_HDR	((int)LALIGN(64))

/*
 * mblk_t macros
 */
#define	MBLK_LEN(mp)	((int)((mp)->b_wptr - (mp)->b_rptr))

/*
 * IP/UDP related declarations
 */
/*
 * The number of bytes that an IP address uses in a netbuf style address
 */
#define	IP_NETBUF_SIZE		16

/*
 * RPC related declarations
 */
#define	XDR_RNDUP(A)	RNDUP((A))

/*
 * This structure is used for overlaying over-the-wire authentication
 * credential and verifier headers.
 */
typedef struct {
	enum_t	oa_flavor;
	u_int	oa_length;
} nfsfp_otw_opaque_auth;

/*
 * This definition is used instead of "struct rpc_msg" to eliminate any
 * dependency on the compilers representation for unions.  It allows
 * overlaying this structure instead of using XDR for sparcs.
 */
typedef struct {
	u_long			rm_xid;
	enum msg_type		rm_direction;
	u_long			cb_rpcvers;
	u_long			cb_prog;
	u_long			cb_vers;
	u_long			cb_proc;
	nfsfp_otw_opaque_auth	otw_oa;
} nfsfp_rpc_call_hdr;

/*
 * Accepted RPC reply header for AUTH_UNIX and AUTH_NONE verifiers
 */
typedef struct {
	u_long			rm_xid;
	enum msg_type		rm_direction;
	enum reply_stat		rp_stat;
	nfsfp_otw_opaque_auth	otw_ov;
	enum accept_stat 	ar_stat;
} nfsfp_rpc_acc_reply_hdr;

/*
 * The RPC header sizes
 */
#define	SZ_RPC_CALL_HDR		sizeof (nfsfp_rpc_call_hdr)
#define	SZ_RPC_REPLY_HDR	sizeof (nfsfp_rpc_acc_reply_hdr)

/*
 * COPIED FROM common/rpc/svc_clts.c
 * Transport private data.
 * Kept in xprt->xp_p2.
 */
struct udp_data {
	int	ud_flags;			/* flag bits, see below */
	kmutex_t ud_flags_lock;			/* mutex for ud_flags */
	u_long 	ud_xid;				/* id */
	struct  t_kunitdata *ud_inudata;
	XDR	ud_xdrin;			/* input xdr stream */
	XDR	ud_xdrout;			/* output xdr stream */
	char	ud_verfbody[MAX_AUTH_BYTES];	/* verifier */
	frtn_t	ud_frtn;			/* message free routine */
	kcondvar_t ud_cv;
};

/*
 * Server RPC statistics
 */
extern struct {
	kstat_named_t   rscalls;
	kstat_named_t   rsbadcalls;
	kstat_named_t   rsnullrecv;
	kstat_named_t   rsbadlen;
	kstat_named_t   rsxdrcall;
} rsstat;

/*
 * NFS related declarations
 */
/*
 * VERSION 2 PROTOCOL DEPENDENCY
 * The arg size limit doesn't include RFS_WRITE data.
 */
#define	NFS_FP_VERSION			2
#define	MAX_NFS_ARG_SIZE		1352

/*
 * Maximum size for diroparg style arguments
 */
#define	NFS_MAX_DIROPARGS_SZ	\
		XDR_RNDUP(sizeof (struct nfsdiropargs) + NFS_MAXNAMLEN)

/*
 * Information required to track an NFS request.
 */
struct nfsfp_req {
	nfsfp_rpc_call_hdr *rpc_hdrp;	/* RPC Header for this request */
	queue_t		*str_quep;	/* Stream queue pointer	*/
	mblk_t		*ud_ind_mblkp;	/* Unitdata Indication header */
	mblk_t		*base_in_mblkp;	/* First input mblk	*/
	mblk_t		*in_mblkp;	/* Current input mblk	*/
	struct nfsfp_req *nextp;
};
typedef struct nfsfp_req nfsfp_req;

/*
 * NFS server information.  The request queue is allocated at initialization
 * time and does not grow (see nfsfp_start()).  Threads are dynamically
 * allocated.  The following variables are used to bound and control the
 * number of threads running.
 *	NFS_FP_QUE_PER_THREAD
 *		Bounds the number of NFS requests that get queued.  Set it
 *		such that requests that have a low probability of getting
 *		serviced at server saturation will fall on the floor and
 *		not soak up server cycles.
 *	NFS_THREAD_TIMEOUT
 *		How often a check is made to see if one thread needs to
 *		go away.  Typically, unused threads will be freed slowly.
 */
#define	NFS_FP_QUE_PER_THREAD	12
#define	NFS_FP_THREAD_TIMEOUT	(300 * HZ)	/* 5 minutes	*/
#define	NFS_FP_TH_PER_CPU_LGMEM	12
#define	NFS_FP_TH_PER_CPU_SMMEM	6
#define	NFS_FP_LARGE_SERVER_MEM	(28 * 1024 * 1024)
#define	NFSD_STACK_SIZE		(8 * 1024)	/* 8 KB stack size per nfsd */

typedef struct {
	u_short		fp_num_threads;
	u_short		fp_thread_hiwat;
	u_short		fp_thread_lowat;
	u_short		fp_thread_running;
	u_short		fp_nfs_portmon;
	nfsfp_req	*fp_req_que_head;
	nfsfp_req	*fp_req_que_tail;
	nfsfp_req	*fp_free_req_que_head;
	kmutex_t	*fp_req_que_lock;
	kcondvar_t	*fp_asleep;
} nfsfp_info_t;

STATIC int		nfsfp_req_que_size = 0;
STATIC nfsfp_req	*nfsfp_req_que = NULL;
STATIC nfsfp_info_t	nfsfp_globals;
int			nfsd_thread_hiwat = 0;
int			nfsd_thread_lowat = 0;
int			nfsd_thread_pri = 60;
#ifdef	TRACE
int			nfsfp_queued_req = 0;
#endif

/*
 * Info necessary to free the mapping which is also dynamically allocated.
 */
typedef struct {
	mblk_t		*mp;
	struct vnode	*vp;
	char		*map;
	char		*data;
	u_int		count;
	frtn_t		frtn;
} nfsfp_rrokinfo;

/*
 * NFS Procedure information
 *	1) NULL dis_xdrargs implies arguments are overlayable.
 *	2) No dis_xdrres because we overlay all results (one way or the other)
 */
typedef struct {
	void	  (*dis_proc)();	/* proc to call */
	caddr_t	  (*dis_xdrargs)();	/* xdr equiv routine to get args */
	int	  dis_argsz;		/* sizeof args */
	bool_t	  (*dis_xdrres)();	/* xdr equiv routine to put results */
	int	  dis_ressz;		/* size of results */
	bool_t	  idempotent;		/* TRUE if idempotent	*/
} nfsfp_rfsdisp;

extern int	(*nfsfp_entry)();

/*
 * NFS Server Locks
 *	nfsfp_req_que_lock
 *		Protects globals associated with the NFS request cache
 *	nfsd_fp_asleep
 *		Conditional variable used by threads to sleep waiting for
 *		incoming packets.
 */
STATIC kmutex_t	nfsfp_req_que_lock;
STATIC kcondvar_t nfsd_fp_asleep;

STATIC int nfsfp_que_req(queue_t *, mblk_t *);
STATIC void nfsfp_proc_req(void);
STATIC int nfsfp_bld_creds(nfsfp_req *, cred_t *);
STATIC enum auth_stat nfsfp_svcauth_unix(nfsfp_req *, u_int, cred_t *);
STATIC void nfsfp_getclnt_addr(mblk_t *, SVCXPRT *);
STATIC mblk_t *nfsfp_alloc_reply_buf(nfsfp_req *, const nfsfp_rfsdisp *);
STATIC void nfsfp_send_reply(nfsfp_req *, mblk_t *,
	const nfsfp_rfsdisp *);
STATIC caddr_t nfsfp_xdr_overlay(nfsfp_req *, caddr_t, u_int);
STATIC int nfsfp_mblk_load(nfsfp_req *, caddr_t, u_int);
STATIC void nfsfp_lcopy(u_long *, u_long *, u_int);
STATIC mblk_t * nfsfp_getnext_mblk(mblk_t *);
STATIC int nfsfp_checkauth(struct svc_req *, enum_t, struct export *,
	cred_t *);
STATIC void nfsfp_rfs_readlink(fhandle_t *, struct nfsrdlnres *,
	struct exportinfo *, struct svc_req *, cred_t *);
STATIC char * nfsfp_xdr_pad_str(char *, size_t);
STATIC caddr_t nfsfp_xdr_diropargs(nfsfp_req *, caddr_t);
STATIC caddr_t nfsfp_xdr_diropargs_copy(nfsfp_req *, caddr_t, char *);
STATIC caddr_t nfsfp_xdr_creatargs(nfsfp_req *, caddr_t);
STATIC caddr_t nfsfp_xdr_rnmargs(nfsfp_req *, caddr_t);
STATIC caddr_t nfsfp_xdr_linkargs(nfsfp_req *, caddr_t);
STATIC caddr_t nfsfp_xdr_slargs(nfsfp_req *, caddr_t);
STATIC caddr_t nfsfp_xdr_writeargs(nfsfp_req *, caddr_t);
STATIC bool_t nfsfp_xdr_rddirres(mblk_t *, int);
STATIC bool_t nfsfp_xdr_rdlnres(mblk_t *, int);
STATIC void nfsfp_rrokfree(nfsfp_rrokinfo *);
STATIC void nfsfp_free_rdres(struct vnode *, char *, char *, u_int);
STATIC bool_t nfsfp_xdr_rdresult(mblk_t *, int);
STATIC bool_t nfsfp_xdr_gen_res(mblk_t *, int);
STATIC void nfsfp_svcerr_auth(nfsfp_req *, enum auth_stat);
STATIC void nfsfp_svcerr_decode(nfsfp_req *);
STATIC void nfsfp_svcerr_systemerr(nfsfp_req *);

/*
 * VERSION 2 PROTOCOL DEPENDENCY
 * rfs dispatch table indexed by procedure
 *
 * NOTE:
 * 1) For RFS_READDIR, always allocate the largest possible reply buffer.
 * 2) Use all the regular rfs_* NFS remote procedures except for rfs_readlink()
 */
const nfsfp_rfsdisp nfsfp_rfsdisptab[RFS_NPROC]  = {
	/* RFS_NULL = 0 */
	{rfs_null, NULL, 0,
	    NULL, 0, TRUE},
	/* RFS_GETATTR = 1 */
	{rfs_getattr, nfsfp_xdr_overlay, sizeof (fhandle_t),
	    nfsfp_xdr_gen_res, sizeof (struct nfsattrstat), TRUE},
	/* RFS_SETATTR = 2 */
	{rfs_setattr, nfsfp_xdr_overlay, sizeof (struct nfssaargs),
	    nfsfp_xdr_gen_res, sizeof (struct nfsattrstat), FALSE},
	/* RFS_ROOT = 3 *** NO LONGER SUPPORTED *** */
	{rfs_error, NULL, 0,
	    NULL, 0, TRUE},
	/* RFS_LOOKUP = 4 */
	{rfs_lookup, nfsfp_xdr_diropargs, NFS_MAX_DIROPARGS_SZ,
	    nfsfp_xdr_gen_res, sizeof (struct nfsdiropres), TRUE},
	/* RFS_READLINK = 5 */
	{nfsfp_rfs_readlink, nfsfp_xdr_overlay, sizeof (fhandle_t),
	    nfsfp_xdr_rdlnres, sizeof (struct nfsrdlnres) + NFS_MAXPATHLEN,
		TRUE},
	/* RFS_READ = 6 */
	{rfs_read, nfsfp_xdr_overlay, sizeof (struct nfsreadargs),
	    nfsfp_xdr_rdresult, sizeof (struct nfsrdresult), TRUE},
	/* RFS_WRITECACHE = 7 *** NO LONGER SUPPORTED *** */
	{rfs_error, NULL, 0,
	    NULL, 0, TRUE},
	/* RFS_WRITE = 8 */
	{rfs_write, nfsfp_xdr_writeargs, sizeof (struct nfswriteargs),
	    nfsfp_xdr_gen_res, sizeof (struct nfsattrstat), FALSE},
	/* RFS_CREATE = 9 */
	{rfs_create, nfsfp_xdr_creatargs,
		XDR_RNDUP(sizeof (struct nfscreatargs) + NFS_MAXNAMLEN),
	    nfsfp_xdr_gen_res, sizeof (struct nfsdiropres), FALSE},
	/* RFS_REMOVE = 10 */
	{rfs_remove, nfsfp_xdr_diropargs, NFS_MAX_DIROPARGS_SZ,
	    nfsfp_xdr_gen_res, sizeof (enum nfsstat), FALSE},
	/* RFS_RENAME = 11 */
	{rfs_rename, nfsfp_xdr_rnmargs,
		sizeof (struct nfsrnmargs) + 2 * XDR_RNDUP(NFS_MAXNAMLEN),
	    nfsfp_xdr_gen_res, sizeof (enum nfsstat), FALSE},
	/* RFS_LINK = 12 */
	{rfs_link, nfsfp_xdr_linkargs,
		sizeof (struct nfslinkargs) + XDR_RNDUP(NFS_MAXNAMLEN),
	    nfsfp_xdr_gen_res, sizeof (enum nfsstat), FALSE},
	/* RFS_SYMLINK = 13 */
	{rfs_symlink, nfsfp_xdr_slargs, sizeof (struct nfsslargs) +
		XDR_RNDUP(NFS_MAXNAMLEN + NFS_MAXPATHLEN),
	    nfsfp_xdr_gen_res, sizeof (enum nfsstat), FALSE},
	/* RFS_MKDIR = 14 */
	{rfs_mkdir, nfsfp_xdr_creatargs,
		sizeof (struct nfscreatargs) + XDR_RNDUP(NFS_MAXNAMLEN),
	    nfsfp_xdr_gen_res, sizeof (struct nfsdiropres), FALSE},
	/* RFS_RMDIR = 15 */
	{rfs_rmdir, nfsfp_xdr_diropargs, NFS_MAX_DIROPARGS_SZ,
	    nfsfp_xdr_gen_res, sizeof (enum nfsstat), FALSE},
	/* RFS_READDIR = 16 */
	{rfs_readdir, nfsfp_xdr_overlay, sizeof (struct nfsrddirargs),
	    nfsfp_xdr_rddirres, sizeof (struct nfsrddirres) + NFS_MAXDATA,
		TRUE},
	/* RFS_STATFS = 17 */
	{rfs_statfs, nfsfp_xdr_overlay, sizeof (fhandle_t),
	    nfsfp_xdr_gen_res, sizeof (struct nfsstatfs), TRUE},
};

/*
 * NFS FASTPATH ENTRY POINT
 * Called by the NFS Fast Path stream module to queue an NFS request.
 * Returns:
 *	 0 - Indicates that the request was *not* processed by the fastpath
 *		and needs to be sent upstream.
 *	 1 - Indicates that the request was processed by the fastpath.
 *
 * NOTES:
 * 1) The entry has not been placed on the streams queue referenced by qp.
 * 2) The request has a T_UNITDATA_IND M_PROTO header
 */
STATIC int
nfsfp_que_req(qp, mp)
	register queue_t	*qp;
	register mblk_t		*mp;
{
	register nfsfp_req	*reqp;
	register nfsfp_rpc_call_hdr *rpc_hdrp;
	register mblk_t		*mp_rpcp;
	register mblk_t		*mpt;
	register enum_t		oa_flavor;
	register nfsfp_info_t	*infop;

	TRACE_0(TR_FAC_NFS, TR_NFSFP_QUE_REQ_START, "nfsfp_que_req start:");

	/*
	 * If the first data mblock doesn't have enough bytes then do a
	 * pullupmsg().  If that fails, punt and return the request to the
	 * stream.
	 * XXX - The loop back interface typically passes in an empty
	 *	 mblock, it would save some cycles to quickly spin off
	 *	 zero length mblocks before checking size.
	 */
	mp_rpcp = mp->b_cont;
	if (MBLK_LEN(mp_rpcp) < SZ_RPC_CALL_HDR) {
		if (pullupmsg(mp_rpcp, SZ_RPC_CALL_HDR) == 0) {
			return (0);
		}
	}

	/*
	 * If any of the data mblocks are not aligned for XDR operations, or
	 * the lengths are not multiples of 4 bytes (XDR REC SIZE) then
	 * punt and return the request to the stream.
	 * XXX - The only way to get it aligned for XDR operations is to
	 *	 allocate a new mblock and copy all the data to it.
	 *	 Fix so that fast path can deal with this.
	 */
	for (mpt = mp_rpcp; mpt != NULL; mpt = mpt->b_cont) {
		if ((!OK_32PTR((mpt)->b_rptr)) ||
		    ((MBLK_LEN(mpt) & 0x3) != 0)) {
			return (0);
		}
	}

	/*
	 * Cast the RPC request header pointer over the mblock data and
	 * validate the header and check if caller is using a privileged
	 * port number.  Make sure we can handle the authentication flavor.
	 * NOTE: We are assuming the format of the address passed in to
	 *	 us (namely that it came from UDP).
	 */
	rpc_hdrp = (nfsfp_rpc_call_hdr *)mp_rpcp->b_rptr;
	infop = &nfsfp_globals;
	oa_flavor = rpc_hdrp->otw_oa.oa_flavor;

#define	src_port(mp)	(((struct sockaddr_in *)((mp)->b_rptr +		\
			    sizeof (struct T_unitdata_ind)))->sin_port)

	if ((rpc_hdrp->rm_direction != CALL) ||
	    (rpc_hdrp->cb_rpcvers != RPC_MSG_VERSION) ||
	    (rpc_hdrp->cb_prog != NFS_PROGRAM) ||
	    (rpc_hdrp->cb_vers != NFS_FP_VERSION) ||
	    (rpc_hdrp->cb_proc >= RFS_NPROC) ||
	    ((src_port(mp) >= IPPORT_RESERVED) &&
	    (infop->fp_nfs_portmon == 1)) ||
	    ((oa_flavor != AUTH_NONE) && (oa_flavor != AUTH_UNIX))) {
		/*
		 * Error Detected, or we cannot handle the authentication
		 * flavor.  Spit the request back into the stream to
		 * let the higher levels do the processing.
		 */
		TRACE_1(TR_FAC_NFS, TR_NFSFP_QUE_REQ_END,
			"nfsfp_que_req_end:(%s)",
			"can't handle");
		return (0);
	}

	/*
	 * At this point, the fast path can handle the request.
	 * - Increment mblock data pointer to indicate that the RPC header
	 *   has been consumed.
	 * - Detach the ud_ind_mblkp from the rest of the request.
	 * - Get the NFS request queue lock.
	 * - Allocate an entry off free request queue, if not available
	 *   then this request is sent upstream.  [NOTE: Ok since generic
	 *   NFS server and fastpath use the same non-idempotent cache].
	 * - Initialize NFS request entry
	 *
	 * NOTES:
	 * 1) stream queue pointer is saved so that we can figure out
	 *    how to send the reply back down the stream.
	 */
	mp_rpcp->b_rptr += SZ_RPC_CALL_HDR;
	mp->b_cont = NULL;

	mutex_enter(infop->fp_req_que_lock);

	if ((reqp = infop->fp_free_req_que_head) == NULL) {
		mutex_exit(infop->fp_req_que_lock);
		TRACE_1(TR_FAC_NFS, TR_NFSFP_QUE_REQ_END,
			"nfsfp_que_req_end:(%s)", "que full");
		return (0);
	}
	infop->fp_free_req_que_head = reqp->nextp;

	reqp->rpc_hdrp = rpc_hdrp;
	reqp->str_quep = qp;
	reqp->ud_ind_mblkp = mp;
	reqp->base_in_mblkp = reqp->in_mblkp = mp_rpcp;
	reqp->nextp = NULL;

	/*
	 * Add the request to the end of the request queue
	 * and wakeup a sleeping thread.
	 */
	if (infop->fp_req_que_head == NULL) {
		infop->fp_req_que_head = reqp;
	} else {
		infop->fp_req_que_tail->nextp = reqp;
	}
	infop->fp_req_que_tail = reqp;
#ifdef	TRACE
	nfsfp_queued_req++;
#endif

	cv_signal(infop->fp_asleep);
	mutex_exit(infop->fp_req_que_lock);

	TRACE_3(TR_FAC_NFS, TR_NFSFP_QUE_REQ_END,
		"nfsfp_que_req_end:(%s) entries on que %d reqp %x",
		"queued", nfsfp_queued_req, reqp);
	return (1);
}

/*
 * NFSD Thread Entry POINT
 *
 * Sleep waiting for a request. When awoken, process a queued NFS request.
 * This routine never returns.
 * NOTES:
 * 1) Space allocated for args_buf is a VERSION 2 PROTOCOL DEPENDENCY.
 */
STATIC void
nfsfp_proc_req()
{
	register nfsfp_req	*reqp;
	register const nfsfp_rfsdisp	*disp;
	register caddr_t	argsp;
	register mblk_t		*mp;
	register struct exportinfo *exi;
	register cred_t		*credp;
	register nfsfp_info_t	*infop;
	register int		proc_num;
	register int		tmp;
	struct dupreq		*dr;
	struct svc_req		svc_req;
	SVCXPRT			svc_xprt;
	struct udp_data		ud_data;
	u_long			args_buf[MAX_NFS_ARG_SIZE / sizeof (u_long)];

	reqp = NULL;
	credp = NULL;
	exi = NULL;

	/*
	 * Setup a pseudo svc_req structure.  This structure is used by the
	 * NFS remote procedures to determine the callers address.  We
	 * setup the remote address netbuf to reflect the callers address
	 * for each processed NFS request.
	 */
	bzero((caddr_t)&svc_req, sizeof (svc_req));
	bzero((caddr_t)&svc_xprt, sizeof (svc_xprt));
	bzero((caddr_t)&ud_data, sizeof (ud_data));
	svc_req.rq_prog = NFS_PROGRAM;
	svc_req.rq_vers = NFS_FP_VERSION;
	svc_req.rq_xprt = &svc_xprt;
	svc_xprt.xp_p2 = (caddr_t)&ud_data;
	infop = &nfsfp_globals;

	mutex_enter(infop->fp_req_que_lock);
	infop->fp_thread_running++;

forever:
	/*
	 * If there is an entry on the request queue, then pop it off.
	 * Else go to sleep.
	 */
	if ((reqp = infop->fp_req_que_head) == NULL) {
		infop->fp_thread_running--;
		tmp = cv_timedwait(infop->fp_asleep, infop->fp_req_que_lock,
			    NFS_FP_THREAD_TIMEOUT + lbolt);

		/*
		 * If the fastpath entry point has been set to
		 * NULL then kill all the threads.  If this thread timed
		 * out on the wait, then just kill this thread.
		 */
		if ((nfsfp_entry == NULL) || ((tmp <= 0) &&
		    (infop->fp_num_threads > infop->fp_thread_lowat))) {
			infop->fp_num_threads--;
			if (nfsfp_entry == NULL) {
				cv_signal(infop->fp_asleep);
			}
			mutex_exit(infop->fp_req_que_lock);
			thread_exit();
		}
		infop->fp_thread_running++;
		goto forever;
	}
	infop->fp_req_que_head = reqp->nextp;
	mutex_exit(infop->fp_req_que_lock);

	/*
	 * If thread high water mark has not been hit, and all the threads
	 * are running, and at least one requests is on the queue,
	 * then create a new thread.
	 */
	if ((infop->fp_num_threads < infop->fp_thread_hiwat) &&
	    (infop->fp_thread_running == infop->fp_num_threads) &&
	    (infop->fp_req_que_head != NULL)) {
		if (thread_create(NULL, NFSD_STACK_SIZE, nfsfp_proc_req,
		    NULL, 0, &p0, TS_RUN, nfsd_thread_pri) != NULL) {
			mutex_enter(infop->fp_req_que_lock);
			infop->fp_num_threads++;
			mutex_exit(infop->fp_req_que_lock);
		}
	}

	proc_num = reqp->rpc_hdrp->cb_proc;

	TRACE_2(TR_FAC_NFS, TR_NFSFP_PROC_REQ_START,
		"nfs_proc_req_start: proc_num %d resp %x",
		proc_num, reqp);

	dr = NULL;
	disp = &nfsfp_rfsdisptab[proc_num];

	/*
	 * Build the caller's credentials.
	 */
	credp = crget();
	if (nfsfp_bld_creds(reqp, credp) != 0) {
		goto done;
	}

	/*
	 * Set callers address in the psuedo service request structure
	 */
	nfsfp_getclnt_addr(reqp->ud_ind_mblkp, svc_req.rq_xprt);

	mp = nfsfp_alloc_reply_buf(reqp, disp);
	if (mp == NULL) {
		goto done;
	}

	/*
	 * Check for retransmission, do it here to avoid wasting time
	 * processing arguments.  Don't care how fast this request
	 * gets processed, but do want to save cycles for the next
	 * request.
	 */
	if (disp->idempotent == FALSE) {
		TRACE_0(TR_FAC_NFS, TR_SVC_DUP_START,
			"svc_dup_start:");

		svc_req.rq_proc = proc_num;
		ud_data.ud_xid = reqp->rpc_hdrp->rm_xid;
		tmp = svc_clts_kdup(&svc_req, (caddr_t)mp->b_wptr,
			disp->dis_ressz, &dr);

		TRACE_0(TR_FAC_NFS, TR_SVC_DUP_END, "svc_dup_end:");

		/*
		 * NOTE:
		 * 1) Cases DUP_NEW and DUP_DROP just fall through
		 */
		switch (tmp) {
		case DUP_ERROR:
			freemsg(mp);
			nfsfp_svcerr_systemerr(reqp);
			goto done;

		case DUP_INPROGRESS:
			/*
			 * Do not send a reply to the request, since
			 * it is in progress a reply will be
			 * forthcoming.
			 */
			freemsg(mp);
			svstat.badcalls.value.ul++;
			goto done;

		case DUP_DONE:
			/*
			 * Duplicate request, send the reply.
			 */
			mp->b_wptr += disp->dis_ressz;

			/*
			 * NOTE:  Assuming the format of a
			 *	T_unidata_ind structure equals the
			 *	format of a T_unitdata_req structure.
			 *	Bang the PRIM type.
			 */
			*(u_long *)(reqp->ud_ind_mblkp->b_rptr) =
				T_UNITDATA_REQ;
			reqp->ud_ind_mblkp->b_cont = mp;
			putnext(WR(reqp->str_quep), reqp->ud_ind_mblkp);
			goto done;
		}
	}

	/*
	 * If the procedure doesn't have an XDR argument routine, then
	 * it has no arguments.
	 */
	if (disp->dis_xdrargs != NULL) {
		/*
		 * Get the arguments to the RPC call (i.e. rfs_*)
		 * Do an overlay on the arguments where possible.
		 * If RPC arguments were directly not overlayable,
		 * then they contain strings.  Space for args that
		 * are not overlayed is allocated off of the stack.
		 *
		 * NOTES:
		 * 1) Write data stays in the mblks.
		 *    [RFE - some day do a pagecreate ... ]
		 */
		TRACE_1(TR_FAC_NFS, TR_NFSFP_XDR_ARG_START,
			"nfsfp_dis_xdr_start: proc_num %d", proc_num);

		argsp = (*disp->dis_xdrargs)(reqp, (caddr_t)args_buf,
			    disp->dis_argsz);

		TRACE_1(TR_FAC_NFS, TR_NFSFP_XDR_ARG_END,
			"nfsfp_dis_xdr_end: proc_num %d", proc_num);
		if (argsp == NULL) {
			freemsg(mp);
			nfsfp_svcerr_decode(reqp);
			printf("%s\n", (char *)nfs_bad_args_msg);
			goto done;
		}

		/*
		 * VERSION 2 PROTOCOL DEPENDENCY
		 * XXX: this isn't really quite correct. Instead of doing
		 * this blind cast, we should extract out the fhandle for
		 * each NFS call. What's more, some procedures (like rename)
		 * have more than one fhandle passed in, and we should check
		 * that the two fhandles point to the same exported path.
		 */
#define	fhp	((fhandle_t *)argsp)

		/*
		 * Perform final processing for the request.
		 * 	1) Get exportinfo structure
		 *	2) Do final verification of the credentials
		 */
		TRACE_0(TR_FAC_NFS, TR_FINDEXPORT_START,
			"findexport_start:");
		exi = findexport(&fhp->fh_fsid, (struct fid *)&fhp->fh_xlen);
		TRACE_0(TR_FAC_NFS, TR_FINDEXPORT_END,
			"findexport_end:");
		if ((exi != NULL) &&
		    (nfsfp_checkauth(&svc_req, reqp->rpc_hdrp->otw_oa.oa_flavor,
		    &exi->exi_export, credp) == 0)) {
			/*
			 * Fix for bug 1038302 - corbin
			 * There is a problem here if anonymous access is
			 * disallowed.  If the current request is part of the
			 * client's mount process for the requested filesystem,
			 * then it has root (uid 0) credentials on it, and
			 * will be denied by checkauth if that client does not
			 * have explicit root=0 permission.  This will cause the
			 * client's mount operation to fail.  As a work-around,
			 * we check here to see if the request is a getattr or
			 * statfs operation on the exported vnode itself, if
			 * so we allow processing to continue on the request.
			 *
			 * The filehandle refers to the mountpoint itself if
			 * the fh_data and fh_xdata portions of the filehandle
			 * are equal.
			 */
			if (!(((proc_num == RFS_GETATTR) ||
			    (proc_num == RFS_STATFS)) &&
			    (fhp->fh_len == fhp->fh_xlen) &&
			    (bcmp(fhp->fh_data, fhp->fh_xdata, fhp->fh_len) ==
			    0))) {
				freemsg(mp);
				nfsfp_svcerr_auth(reqp, AUTH_TOOWEAK);
				printf("%s\n", (char *)nfs_weak_auth_msg);
				goto done;
			}
		}
#undef	fhp
	}

	curthread->t_flag |= T_DONTPEND;
	(*disp->dis_proc)(argsp, mp->b_wptr, exi, &svc_req, credp);
	curthread->t_flag &= ~T_DONTPEND;
	if (curthread->t_flag & T_WOULDBLOCK) {
		curthread->t_flag &= ~T_WOULDBLOCK;
		svstat.badcalls.value.ul++;
		if (dr != NULL) {
			svc_clts_kdupdone(dr, (caddr_t)mp->b_wptr,
				disp->dis_ressz, DUP_DROP);
		}
		freemsg(mp);
	} else {
		if (dr != NULL) {
			/*
			 * Save the result first as the result buffer could be
			 * freed anytime after doing the send reply.
			 */
			svc_clts_kdupdone(dr, (caddr_t)mp->b_wptr,
				disp->dis_ressz, DUP_DONE);
		}
		nfsfp_send_reply(reqp, mp, disp);
	}

done:
	/*
	 * Free the input mblocks
	 */
	freemsg(reqp->base_in_mblkp);

	/*
	 * Release lock on exportinfo structure
	 */
	if (exi != NULL) {
		rw_exit(&exi->exi_lock);
		exi = NULL;
	}

	/*
	 * Free the credentials
	 */
	if (credp != NULL) {
		crfree(credp);
		credp = NULL;
	}

	/*
	 * Update bean counters
	 */
	svstat.reqs[proc_num].value.ul++;
	svstat.calls.value.ul++;
	rsstat.rscalls.value.ul++;

	TRACE_2(TR_FAC_NFS, TR_NFSFP_PROC_REQ_END,
		"nfs_proc_req_end: proc_num %d reqp %x",
		proc_num, reqp);

	/*
	 * Add the request queue entry to the free list, add to the front
	 * of the queue to try to help keep the CPU cache hot.
	 */
	mutex_enter(infop->fp_req_que_lock);
	reqp->nextp = infop->fp_free_req_que_head;
	infop->fp_free_req_que_head = reqp;

	goto forever;
}

/*
 * Fill in the creds for this request using the clients credentials.
 * Later we will check against the exports information (which is
 * why we save the flavor).
 */
STATIC int
nfsfp_bld_creds(reqp, credp)
	register nfsfp_req	*reqp;
	cred_t			*credp;
{
	register enum auth_stat auth_status;
	register int	len;
	register enum_t	flavor;

	/*
	 * Verfiy that the credentials length is good
	 */
	len = reqp->rpc_hdrp->otw_oa.oa_length;
	flavor = reqp->rpc_hdrp->otw_oa.oa_flavor;
	if ((len < 0) || (len > MAX_AUTH_BYTES)) {
		nfsfp_svcerr_auth(reqp, AUTH_BADCRED);
		return (1);
	}

	if (flavor == AUTH_UNIX) {
		auth_status = nfsfp_svcauth_unix(reqp, len, credp);
		if (auth_status != AUTH_OK) {
			nfsfp_svcerr_auth(reqp, auth_status);
			return (1);
		}
	}
	return (0);
}

/*
 * Contains the functionality of KRPC AUTHENTICATE, _svcauth_unix(), and
 * part of the NFS checkauth function.  This eliminates copying
 * of credentials.  Cannot finish the creds since a valid exportinfo structure
 * is not yet available.
 */
STATIC enum auth_stat
nfsfp_svcauth_unix(reqp, auth_len, credp)
	register nfsfp_req	*reqp;
	u_int			auth_len;
	register cred_t		*credp;
{
	register u_long		*bufp;
	register u_long		length;
	u_long			raw_creds[(MAX_AUTH_BYTES +
				    2 * BYTES_PER_XDR_UNIT) / sizeof (u_long)];

	/*
	 * Do an overlay from the input mblk, or off the stack.  It is
	 * OK to go off the stack since we copy everything out of stack area.
	 * NOTES:
	 * 1) Go ahead and account for the verifier which is always
	 *	AUTH_NULL, as defined in the RPC proto spec.
	 */
	bufp = (u_long *)nfsfp_xdr_overlay(reqp, (caddr_t)raw_creds,
				auth_len + 2 * BYTES_PER_XDR_UNIT);
	if (bufp == NULL) {
		return (AUTH_BADCRED);
	}

	/*
	 * Skip over time stamp and get machine name string length.
	 */
	length = *(++bufp);

	/*
	 * Verify the machine name length is good and then
	 * skip over it and the machine name.
	 */
	if (length > MAX_MACHINE_NAME) {
		return (AUTH_BADCRED);
	}
	bufp += (XDR_RNDUP(length) / sizeof (u_long)) + 1;

	/*
	 * Grab the unix authentication parameters
	 */
	credp->cr_uid = (uid_t)(*bufp++);
	credp->cr_gid = (gid_t)(*bufp++);
	length = *bufp++;
	credp->cr_ngroups = (u_short)length;
	if (length > NGRPS) {
		return (AUTH_BADCRED);
	}
	nfsfp_lcopy(bufp, (u_long *)&credp->cr_groups[0],
	    length * sizeof (u_long));
	return (AUTH_OK);
}

/*
 * Set callers address in the psuedo service request structure
 */
STATIC void
nfsfp_getclnt_addr(mp, xprt)
	register mblk_t		*mp;
	register SVCXPRT	*xprt;
{
	register struct T_unitdata_ind *ud_p;

	ud_p = (struct T_unitdata_ind *)mp->b_rptr;
	xprt->xp_rtaddr.maxlen = xprt->xp_rtaddr.len = ud_p->SRC_length;
	xprt->xp_rtaddr.buf = (char *)(ud_p) + ud_p->SRC_offset;
}

/*
 * Allocate space for the reply.  Leave enough room for the lower layer
 * protocol headers at the front of the buffer.  Stick the RPC reply
 * header into the buffer.  Since this routine is called before any
 * work has been performed on the request, we punt if we cannot allocate
 * an mblock instead of retrying.
 */
STATIC mblk_t *
nfsfp_alloc_reply_buf(reqp, disp)
	register nfsfp_req	*reqp;
	register const nfsfp_rfsdisp	*disp;
{
	register mblk_t		*mp;
	register nfsfp_rpc_acc_reply_hdr *hdrp;

	if ((mp = allocb((MAXSZ_NIU_HDR + SZ_RPC_REPLY_HDR + disp->dis_ressz),
	    BPRI_LO)) != NULL) {
		mp->b_rptr = &mp->b_rptr[MAXSZ_NIU_HDR];

		/*
		 * Serialize the RPC reply header.
		 */
		hdrp = (nfsfp_rpc_acc_reply_hdr *)mp->b_rptr;
		hdrp->rm_xid = reqp->rpc_hdrp->rm_xid;
		hdrp->rm_direction = REPLY;
		hdrp->rp_stat = MSG_ACCEPTED;
		hdrp->otw_ov.oa_flavor = AUTH_NULL;
		hdrp->otw_ov.oa_length = 0;
		hdrp->ar_stat = SUCCESS;
		mp->b_wptr = (u_char *)hdrp + SZ_RPC_REPLY_HDR;
	}
	return (mp);
}

/*
 * Send a reply to an NFS request
 */
STATIC void
nfsfp_send_reply(reqp, mp, disp)
	register nfsfp_req	*reqp;
	register mblk_t		*mp;
	register const nfsfp_rfsdisp	*disp;
{
	register mblk_t		*ud_mp;

	TRACE_1(TR_FAC_NFS, TR_NFSFP_SEND_REPLY_START,
		"nfsfp_send_reply start: proc_num %d",
		reqp->rpc_hdrp->cb_proc);

	/*
	 * If this request doesn't have an XDR result routine, then it
	 * doesn't return an NFS status and we just send the results, otherwise
	 * XDR the results.
	 */
	if (disp->dis_xdrres != NULL) {
		/*
		 * VERSION 2 PROTOCOL DEPENDENCY
		 * Take advantage of the fact that all NFS replies, except for
		 * RFS_NULL, have an nfsstat in the beginning.
		 */
		if (*((enum nfsstat *)mp->b_wptr) == NFS_OK) {
			TRACE_1(TR_FAC_NFS, TR_NFSFP_XDR_RES_START,
				"nfsfp_dis_xdrres_start: proc_num %d",
				reqp->rpc_hdrp->cb_proc);
			if ((*disp->dis_xdrres)(mp, disp->dis_ressz)
			    == FALSE) {
				printf("%s\n", (char *)nfs_bad_sendreply);

				TRACE_2(TR_FAC_NFS, TR_NFSFP_XDR_RES_END,
				    "nfsfp_dis_xdrres_end:(%s): proc_num %d",
				    "failed", reqp->rpc_hdrp->cb_proc);
				freemsg(mp);
				svstat.badcalls.value.ul++;
				return;
			}
			TRACE_2(TR_FAC_NFS, TR_NFSFP_XDR_RES_END,
				"nfsfp_dis_xdrres_end:(%s): proc_num %d",
				"success", reqp->rpc_hdrp->cb_proc);
		} else {
			mp->b_wptr += BYTES_PER_XDR_UNIT;
		}
	}

	/*
	 * NOTE:  Assuming the format of a T_unidata_ind structure equals
	 *	  the format of a T_unitdata_req structure.  Bang the
	 *	  PRIM type.
	 */
	ud_mp = reqp->ud_ind_mblkp;
	*(u_long *)(ud_mp->b_rptr) = T_UNITDATA_REQ;
	ud_mp->b_cont = mp;
	putnext(WR(reqp->str_quep), ud_mp);

	TRACE_1(TR_FAC_NFS, TR_NFSFP_SEND_REPLY_END,
		"nfsfp_send_reply end: proc_num %d",
		reqp->rpc_hdrp->cb_proc);
}

/*
 * ARCHITECTURE DEPENDENCY
 * Return the address of the specified structure.
 * Verify that there is enough space in the current mblk to do an
 * overlay, if not we copy data out of the mblks into the specified
 * address.
 *
 * Return NULL if there are not enough bytes in the mblk chain.
 */
STATIC caddr_t
nfsfp_xdr_overlay(reqp, addrp, size)
	register nfsfp_req	*reqp;
	register caddr_t	addrp;
	register u_int		size;
{
	register mblk_t		*mp;
	register int		len;

	/*
	 * If we used up the current mblk, get next one on the list.
	 */
	mp = reqp->in_mblkp;
	len = MBLK_LEN(mp);
	if (len == 0) {
		mp = reqp->in_mblkp = nfsfp_getnext_mblk(mp->b_cont);
		if (mp == NULL) {
			/* This should never happen */
			return (NULL);
		}
		len = MBLK_LEN(mp);
	}

	/*
	 * If mblk has enough space for the overlay, then use it otherwise
	 * load the data from the mblks into area referenced by addrp.
	 */
	if (len >= size) {
		addrp = (caddr_t)mp->b_rptr;
		mp->b_rptr += size;
	} else {
		if (nfsfp_mblk_load(reqp, addrp, size) != 0) {
			return (NULL);
		}
	}

	return (addrp);
}

/*
 * ARCHITECTURE DEPENDENCY
 * Copy the specified number of bytes from the input mblk chain to the specified
 * address.  All spent mblks are *NOT* freed, and the last accessed mblk will
 * have the b_rptr updated.  Update input mblk to the current mblk
 * in use in the chain.
 * Returns:
 *	0 - SUCCESS
 *	1 - Not enough space in input mblk chain.
 *
 * NOTES:
 *	1) Size should be non-zero and a multiple of XDR units (4 bytes).
 */
STATIC int
nfsfp_mblk_load(reqp, to, size)
	register nfsfp_req	*reqp;
	register caddr_t	to;
	register u_int		size;
{
	register mblk_t		*mp;
	register int		len;

	mp = reqp->in_mblkp;
	do {
		len = MBLK_LEN(mp);
		if (len < size) {
			nfsfp_lcopy((u_long *)mp->b_rptr, (u_long *)to, len);
			to += len;
			size -= len;
			mp = nfsfp_getnext_mblk(mp->b_cont);
			if (mp == NULL) {
				/* This should never happen */
				return (1);
			}
		} else {
			nfsfp_lcopy((u_long *)mp->b_rptr, (u_long *)to, size);
			mp->b_rptr += size;
			size = 0;
		}
	} while (size > 0);
	reqp->in_mblkp = mp;
	return (0);
}

/*
 * ARCHITECTURE DEPENDENCY
 * Copy longs.  Pointers should be long aligned and count should be a
 * multiple of sizeof (u_long).
 * NOTES:
 *	1) count is in bytes.
 */
STATIC void
nfsfp_lcopy(fromp, top, count)
	register u_long	*fromp;
	register u_long	*top;
	register u_int	count;
{
	while (count) {
		*top++ = *fromp++;
		count -= sizeof (u_long);
	}
}

STATIC mblk_t *
nfsfp_getnext_mblk(mp)
	register mblk_t	*mp;
{
	if (mp != NULL) {
		/*
		 * Make sure the mblock is aligned on a 32bit pointer
		 * boudary.
		 */
		if (!OK_32PTR((mp)->b_rptr)) {
			while ((mp = msgpullup(mp, sizeof (u_long))) == NULL) {
				if (strwaitbuf(sizeof (u_long), BPRI_LO)) {
					return (NULL);
				}
			}
		}
	}
	return (mp);
}

/*
 * Verify that the client's credentials are kosher with respect to the
 * export info.  If not, modify credentials.
 * NOTE:
 * 1) Only handles AUTH_NONE and AUTH_UNIX cases.
 */
STATIC int
nfsfp_checkauth(svc_reqp, flavor, exportp, credp)
	struct svc_req		*svc_reqp;
	enum_t			flavor;
	register struct export	*exportp;
	register cred_t		*credp;
{
	int			anon_ok = 0;

	/*
	 * Check if the clients auth flavor matches the exported auth
	 * flavor, if not do null authentication.
	 */
	if ((flavor != exportp->ex_auth) || (flavor == AUTH_NULL)) {
		/*
		 * Proccesing for AUTH_NULL
		 */
		credp->cr_uid = exportp->ex_anon;
		credp->cr_gid = exportp->ex_anon;
		credp->cr_ngroups = 0;
	} else {
		/*
		 * Proccesing for AUTH_UNIX
		 */
		if ((credp->cr_uid == 0) &&
		    (!hostinlist(svc_getrpccaller(svc_reqp->rq_xprt),
		    &exportp->ex_unix.rootaddrs))) {
			credp->cr_uid = exportp->ex_anon;
			credp->cr_gid = exportp->ex_anon;
			credp->cr_ngroups = 0;
		}
	}

	/*
	 *  Even if anon access is disallowed via ex_anon==-1, we allow this
	 *  access if anon_ok is set.  So set creds to the default "nobody"
	 *  id.
	 */
	if (credp->cr_uid == (uid_t) -1) {
		credp->cr_uid = UID_NOBODY;
		credp->cr_gid = GID_NOBODY;
	} else {
		/* creds are valid even if anonymous, so set flag */
		anon_ok = 1;
	}

	/*
	 * Set real UID/GID to effective UID/GID
	 * corbin 6/19/90 - Fix bug 1029628
	 */
	credp->cr_ruid = credp->cr_uid;
	credp->cr_rgid = credp->cr_gid;

	return (anon_ok);
}

/*
 * NFS RPC Procedures modified to work optimally with the fastpath
 */
/*
 * Read symbolic link.
 * Returns the string in the symbolic link at the given fhandle.
 */
/*ARGSUSED*/
STATIC void
nfsfp_rfs_readlink(fhp, rl, exi, svc_reqp, cr)
	fhandle_t		*fhp;
	register struct nfsrdlnres *rl;
	struct exportinfo	*exi;
	struct svc_req		*svc_reqp;
	cred_t			*cr;
{
	int			error;
	struct iovec		iov;
	struct uio		uio;
	struct vnode		*vp;

	TRACE_0(TR_FAC_NFS, TR_RFS_READLINK_START,
		"nfsfp_rfs_readlink_start:");

	vp = fhtovp(fhp, exi);
	if (vp == NULL) {
		TRACE_1(TR_FAC_NFS, TR_RFS_READLINK_END,
			"nfsfp_rfs_readlink_end:(%s)", "fhtovp failed");
		rl->rl_status = NFSERR_STALE;
		return;
	}

	/*
	 * Set up io vector to read sym link data
	 * The data for the pathname is allocated after the nfsrdlnres
	 * struct when space is allocated for the arguments to this procedure.
	 * This approach eliminates a kmem_alloc/kmem_free call and allows
	 * an XDR overlay on the results.
	 */
	iov.iov_base = ((char *)rl) + 2 * BYTES_PER_XDR_UNIT;
	iov.iov_len = NFS_MAXPATHLEN;
	uio.uio_iov = &iov;
	uio.uio_iovcnt = 1;
	uio.uio_segflg = UIO_SYSSPACE;
	uio.uio_loffset = 0;
	uio.uio_resid = NFS_MAXPATHLEN;

	/*
	 * read link
	 */
	TRACE_0(TR_FAC_NFS, TR_VOP_READLINK_START,
		"vop_readlink_start:nfsfp_rfs_readlink");
	error = VOP_READLINK(vp, &uio, cr);
	TRACE_0(TR_FAC_NFS, TR_VOP_READLINK_END,
		"vop_readlink_end:nfsfp_rfs_readlink");

	/*
	 * Clean up
	 */
	if (error) {
		rl->rl_count = 0;
	} else {
		rl->rl_count = NFS_MAXPATHLEN - uio.uio_resid;
	}
	rl->rl_status = puterrno(error);
	VN_RELE(vp);

	TRACE_0(TR_FAC_NFS, TR_RFS_READLINK_END,
		"nfsfp_rfs_readlink_end:");
}

/*
 * ARCHITECTURE DEPENDENCY
 * NFS XDR routines
 */
/*
 * Zero any bytes at the end of an XDR string that are not part of the string
 * (XDR PADDING).
 */
STATIC char *
nfsfp_xdr_pad_str(str, str_len)
	register char	*str;
	register size_t	str_len;
{
	register size_t	rndup;

	rndup = str_len % BYTES_PER_XDR_UNIT;
	str += str_len;
	if (rndup != 0) {
		rndup = BYTES_PER_XDR_UNIT - rndup;
		while (rndup--) {
			*str++ = '\0';
		}
	}
	return (str);
}

/*
 * Equivalent of xdr_diropargs().  Perform an XDR overlay on the arguments.
 * This function is optimized for RFS_LOOKUP usage.
 *
 * NOTE:
 * 1) The storage referenced by addrp should be valid until the dispatched
 *    rfs_* procedure has returned.
 */
STATIC caddr_t
nfsfp_xdr_diropargs(reqp, addrp)
	register nfsfp_req	*reqp;
	register caddr_t	addrp;		/* For XDR decoded args */
{
	register struct nfsdiropargs *da;
	register char		*str;
	register long		str_len;
	register long		rndup_str_len;

	da = (struct nfsdiropargs *)nfsfp_xdr_overlay(reqp, addrp,
						sizeof (struct nfsdiropargs));
	if (da != NULL) {
		/*
		 * Note that the da_name address and the str_len coincide
		 * in the XDR stream.
		 */
		str_len = (long)(da->da_name);
		rndup_str_len = XDR_RNDUP(str_len);
		if ((str_len <= 0) || (str_len > NFS_MAXNAMLEN)) {
			return (NULL);
		}

		/*
		 * If the string length is not a multiple of
		 * BYTES_PER_XDR_UNIT bytes, then try the overlay because
		 * there is space for the NUL string terminator.  Otherwise,
		 * always copy the string to ensure that there is space for
		 * NUL termination.
		 */
		addrp += sizeof (struct nfsdiropargs);
		if (rndup_str_len != str_len) {
			str = (char *)nfsfp_xdr_overlay(reqp, addrp,
				rndup_str_len);
			if (str == NULL) {
				return (NULL);
			}
		} else {
			if (nfsfp_mblk_load(reqp, addrp, rndup_str_len) != 0) {
				return (NULL);
			}
			str = addrp;
		}
		*(str + str_len) = '\0';
		da->da_name = str;
	}

	return ((caddr_t)da);
}

/*
 * This routine is similar to nfsfp_xdr_diropargs() except that it never
 * tries to do an overlay.  This routine is called by other XDR routines
 * that cannot use nfsfp_xdr_diropargs() because of the way their data
 * structures are layed out.
 *
 * NOTE:
 * 1) The storage referenced by addrp should be valid until the dispatched
 *    rfs_* procedure has returned.
 */
STATIC caddr_t
nfsfp_xdr_diropargs_copy(reqp, addrp, strp)
	register nfsfp_req	*reqp;
	register caddr_t	addrp;		/* For XDR decoded args */
	register char		*strp;		/* For XDR decode name string */
{
	register struct nfsdiropargs *da;
	register long		str_len;
	register long		rndup_str_len;

	da = (struct nfsdiropargs *)addrp;
	if (nfsfp_mblk_load(reqp, (caddr_t)da, sizeof (struct nfsdiropargs))
	    != 0) {
		return (NULL);
	}

	str_len = (long)(da->da_name);
	rndup_str_len = XDR_RNDUP(str_len);
	if ((str_len <= 0) || (str_len > NFS_MAXNAMLEN)) {
		return (NULL);
	}

	/*
	 * Use the specified location for the name.
	 */
	if (nfsfp_mblk_load(reqp, strp, rndup_str_len) != 0) {
		return (NULL);
	}
	*(strp + str_len) = '\0';
	da->da_name = strp;

	return ((caddr_t)da);
}

/*
 * Equivalent of xdr_creatargs()
 *
 * NOTE:
 * 1) The storage referenced by addrp should be valid until the dispatched
 *    rfs_* procedure has returned.
 */
STATIC caddr_t
nfsfp_xdr_creatargs(reqp, addrp)
	register nfsfp_req	*reqp;
	register caddr_t	addrp;
{
	register struct nfscreatargs *ca;
	register struct nfsdiropargs *da;
	register long		str_len;
	register long		rndup_str_len;

	ca = (struct nfscreatargs *)addrp;
	if (nfsfp_xdr_diropargs_copy(reqp, (caddr_t)&ca->ca_da,
	    addrp + sizeof (struct nfscreatargs)) == NULL) {
		return (NULL);
	}

	if (nfsfp_mblk_load(reqp, (caddr_t)&ca->ca_sa,
	    sizeof (struct nfssattr)) != 0) {
		return (NULL);
	}

	return ((caddr_t)ca);
}

/*
 * Equivalent of xdr_rnmargs()
 *
 * NOTE:
 * 1) The storage referenced by addrp should be valid until the dispatched
 *    rfs_* procedure has returned.
 */
STATIC caddr_t
nfsfp_xdr_rnmargs(reqp, addrp)
	register nfsfp_req	*reqp;
	register caddr_t	addrp;
{
	register struct nfsrnmargs *ra;

	ra = (struct nfsrnmargs *)addrp;
	addrp += 2 * sizeof (struct nfsdiropargs);
	if (nfsfp_xdr_diropargs_copy(reqp, (caddr_t)&ra->rna_from, addrp)
	    == NULL) {
		return (NULL);
	}

	addrp += RNDUP(NFS_MAXNAMLEN);
	if (nfsfp_xdr_diropargs_copy(reqp, (caddr_t)&ra->rna_to, addrp)
	    == NULL) {
		return (NULL);
	}

	return ((caddr_t)ra);
}

/*
 * Equivalent of xdr_linkargs()
 *
 * NOTE:
 * 1) The storage referenced by addrp should be valid until the dispatched
 *    rfs_* procedure has returned.
 */
STATIC caddr_t
nfsfp_xdr_linkargs(reqp, addrp)
	register nfsfp_req	*reqp;
	register caddr_t	addrp;
{
	register struct nfslinkargs *la;

	la = (struct nfslinkargs *)addrp;
	if (nfsfp_mblk_load(reqp, (caddr_t)&la->la_from, sizeof (fhandle_t))
	    != 0) {
		return (NULL);
	}

	addrp += sizeof (fhandle_t) + sizeof (struct nfslinkargs);
	if (nfsfp_xdr_diropargs_copy(reqp, (caddr_t)&la->la_to, addrp)
	    == NULL) {
		return (NULL);
	}

	return ((caddr_t)la);
}

/*
 * Equivalent of xdr_slargs()
 *
 * NOTE:
 * 1) The storage referenced by addrp should be valid until the dispatched
 *    rfs_* procedure has returned.
 */
STATIC caddr_t
nfsfp_xdr_slargs(reqp, addrp)
	register nfsfp_req	*reqp;
	register caddr_t	addrp;
{
	register struct nfsslargs *sa;
	register u_long		rndup_str_len;
	u_long			str_len;

	sa = (struct nfsslargs *)addrp;

	addrp += sizeof (struct nfsslargs);
	if (nfsfp_xdr_diropargs_copy(reqp, (caddr_t)&sa->sla_from, addrp)
	    == NULL) {
		return (NULL);
	}

	/*
	 * Get the length of the new name string
	 */
	if (nfsfp_mblk_load(reqp, (caddr_t)&str_len, sizeof (u_long)) != 0) {
		return (NULL);
	}

	if ((str_len == 0) || (str_len > NFS_MAXPATHLEN)) {
		return (NULL);
	}

	rndup_str_len = XDR_RNDUP(str_len);
	addrp += RNDUP(NFS_MAXNAMLEN);

	/*
	 * Copy the string out of the mblock
	 */
	if (nfsfp_mblk_load(reqp, addrp, rndup_str_len) != 0) {
		return (NULL);
	}
	*(addrp + str_len) = '\0';
	sa->sla_tnm = addrp;

	/*
	 * Copy the sattrs out of the mblock
	 */
	if (nfsfp_mblk_load(reqp, (caddr_t)&sa->sla_sa,
	    sizeof (struct nfssattr)) != 0) {
		return (NULL);
	}

	return ((caddr_t)sa);
}

/*
 * Arguments to remote write as they appear over the wire
 */
struct nfsfp_otw_nfswriteargs {
	fhandle_t 	wa_fhandle;	/* handle for file */
	u_long		wa_begoff;	/* beginning byte offset in file */
	u_long		wa_offset;	/* current byte offset in file */
	u_long		wa_totcount;	/* total write cnt (to this offset) */
	u_long		wa_count;	/* size of this write */
};

/*
 * Copy the over-the-wire writeargs from the mblock to the passed in buffer and
 * fill in the relevant data.
 */
STATIC caddr_t
nfsfp_xdr_writeargs(reqp, addrp)
	register nfsfp_req	*reqp;
	register caddr_t	addrp;
{
	register struct nfswriteargs *wa;
	register mblk_t		*mp;
	register int		len;

	wa = (struct nfswriteargs *)addrp;
	if (nfsfp_mblk_load(reqp, (caddr_t)addrp,
	    sizeof (struct nfsfp_otw_nfswriteargs)) == 1) {
		return (NULL);
	}

	wa->wa_data = NULL;
	mp = wa->wa_mblk = reqp->in_mblkp;

	/* Consistency check */
	len = 0;
	while (mp) {
		len += MBLK_LEN(mp);
		mp = mp->b_cont;
	}
	if (len < wa->wa_count) {
		addrp = NULL;
	}
	return (addrp);
}

STATIC bool_t
nfsfp_xdr_gen_res(mp, size)
	register mblk_t	*mp;
	register int	size;
{
	mp->b_wptr += size;
	return (TRUE);
}

/*
 * For RFS_READDIR XDR encoding
 *
 * Do the equivalent of XDRing result into the output buffer.
 *
 * FORMAT OF OUTPUT ON THE WIRE (doesn't match protocol NFS
 * spec exactly):
 *
 *	rd_status (if not NFS_OK, then no data follows)
 *	TRUE - Indicates more entries
 *	FILE ID
 *	Name Length
 *	File Name (zero pad to XDR boundary)
 *	Cookie
 *	TRUE - Indicates more entries
 *	FILE ID
 *	Name Length
 *	File Name (zero pad to XDR boundary)
 *	Cookie
 *	...
 *	FALSE
 *	EOF Marker
 */
#define	nextdp(dp)	((struct dirent *)((int)(dp) + (dp)->d_reclen))

#ifdef	SYSV
#define	d_fileno	d_ino
#endif

STATIC bool_t
nfsfp_xdr_rddirres(mp, size)
	mblk_t			*mp;
	register int		size;
{
	register u_long		*bufp;
	register u_long		*end_bufp;
	register struct dirent	*dp;
	register struct nfsrddirres *rd;
	size_t			str_len;
	bool_t			eof;
	bool_t			retval;
	u_long			in_bufsize;
	caddr_t			in_buffer;

	/*
	 * Skipping rd_status since it is already in the reply buffer.
	 */
	bufp = (u_long *)(mp->b_wptr + BYTES_PER_XDR_UNIT);
	rd = (struct nfsrddirres *)(mp->b_wptr);

	/*
	 * Grab needed data from readdir result structure before XDR enoding
	 * results on top of the reply buffer.
	 */
	in_bufsize = rd->rd_bufsize;		/* Client requested size */
	dp = rd->rd_entries;
	in_buffer = (caddr_t)dp;
	size = rd->rd_size;
	eof = rd->rd_eof;

	/*
	 * Mark the end of the XDR buffer.  Leave room for the the rd_status,
	 * the final FALSE and eof plus assume a maximum size entry
	 * (max name len + 4 xdr units) which allows me to optimize and
	 * use copystr().
	 */
	end_bufp = (u_long *)((char*)bufp + in_bufsize -
		(7 * BYTES_PER_XDR_UNIT + XDR_RNDUP(NFS_MAXNAMLEN)));

	for (; ((size > 0) && (bufp <= end_bufp)); dp = nextdp(dp)) {
		if (dp->d_fileno == 0) {
			continue;
		}
		if (dp->d_reclen == 0) {
			retval = FALSE;
			goto done;
		}

		size -= dp->d_reclen;
		*bufp++ = (u_long)TRUE;
		*bufp++ = (u_long)(dp->d_fileno);

		/*
		 * Write out the real length of the string followed
		 * by the string.  String always follows string length.
		 * NOTE:
		 * 1) bufp is always on a word boundary.
		 */
		if (copystr(dp->d_name, (char *)(bufp + 1),
		    (size_t)(NFS_MAXNAMLEN + 1), &str_len) != 0) {
			retval = FALSE;
			goto done;
		}

		*bufp++ = (u_long)str_len;
		bufp = (u_long *)nfsfp_xdr_pad_str((char *)bufp, str_len);

		*bufp++ = (u_long)dp->d_off;
	}
	if (size > 0) {
		eof = FALSE;
	}

	*bufp++ = (u_long)FALSE;
	*bufp++ = (u_long)eof;

	/*
	 * Update the reply mblock write pointer with bufp.
	 */
	mp->b_wptr = (u_char *)bufp;
	retval = TRUE;

done:
	/*
	 * Free data allocated by rfs_readdir().
	 */
	if (in_buffer != NULL) {
		kmem_free(in_buffer, in_bufsize);
	}
	return (retval);
}

/*
 * XDR routine for RFS_READLINK, the only thing to do is to perform an
 * XDR PADDING on the name string.
 */
STATIC bool_t
nfsfp_xdr_rdlnres(mp, size)
	register mblk_t	*mp;
	register int	size;
{
	register struct nfsrdlnres *rl;

	rl = (struct nfsrdlnres *)mp->b_wptr;
	mp->b_wptr = (u_char *)nfsfp_xdr_pad_str(((char *)rl) +
		2 * BYTES_PER_XDR_UNIT, (size_t)rl->rl_count);
	return (TRUE);
}

STATIC void
nfsfp_rrokfree(rip)
	register nfsfp_rrokinfo *rip;
{
	nfsfp_free_rdres(rip->vp, rip->map, rip->data, rip->count);
	freeb(rip->mp);
}

STATIC void
nfsfp_free_rdres(vp, map, data, count)
	register struct vnode	*vp;
	register char		*map;
	register char		*data;
	register u_int		count;
{
	if (map == NULL) {
		if (data != NULL) {
			kmem_free(data, (u_int)count);
		}
	} else {
		/*
		 * Unlock and release the mapping.
		 */
		(void) as_fault(kas.a_hat, &kas, data, count, F_SOFTUNLOCK,
				S_READ);
		(void) segmap_release(segkmap, map, 0);
		VN_RELE(vp);
	}
}

/*
 * For read data, we use a loaned mblock to eliminate a data copy.
 */
STATIC bool_t
nfsfp_xdr_rdresult(mp, size)
	register mblk_t	*mp;
	register int	size;
{
	register struct nfsrdresult *rr;
	register nfsfp_rrokinfo *rip;
	register mblk_t 	*mp2;

	rr = (struct nfsrdresult *)mp->b_wptr;

	/*
	 * If the amount of data read exceeds NFS_MAXDATA, then report
	 * an error and return failure.
	 */
	if (rr->rr_count > NFS_MAXDATA) {
		nfsfp_free_rdres(rr->rr_vp, rr->rr_map, rr->rr_data,
		    rr->rr_count);
		printf("xdr_bytes: bad size FAILED\n");
		return (FALSE);
	}

	/*
	 * Update current mblock to indicate that the
	 * read results structure information is there.
	 */
	mp->b_wptr += size - 3 * BYTES_PER_XDR_UNIT;

	if (rr->rr_count > 0) {
		/*
		 * Allocate a mblk that will be used to store data used when
		 * the loaned mblk is freed.
		 */
		while (!(mp2 = allocb(sizeof (*rip), BPRI_LO))) {
			if (strwaitbuf(sizeof (*rip), BPRI_LO)) {
				nfsfp_free_rdres(rr->rr_vp, rr->rr_map,
				    rr->rr_data, rr->rr_count);
				return (FALSE);
			}
		}
		rip = (nfsfp_rrokinfo *) mp2->b_rptr;
		rip->mp = mp2;
		rip->vp = rr->rr_vp;
		rip->map = rr->rr_map;
		rip->data = rr->rr_data;
		rip->count = rr->rr_count;
		rip->frtn.free_func = nfsfp_rrokfree;
		rip->frtn.free_arg = (char *)rip;

		mp2 = esballoca((unsigned char *)rip->data, rip->count,
				BPRI_LO, &rip->frtn);
		if (mp2 == NULL) {
			nfsfp_rrokfree(rip);
			return (FALSE);
		}
		mp2->b_wptr += XDR_RNDUP(rip->count);
		mp->b_cont = mp2;
	} else {
		nfsfp_free_rdres(rr->rr_vp, rr->rr_map, rr->rr_data,
		    rr->rr_count);
	}
	return (TRUE);
}

/*
 * RPC error message routines
 *
 * New set of nfsfp_svcerr_* routines that use information in fastpath
 * request entries instead of the RPC transport handle.
 *
 * NOTES:
 *	1) Allocate an mblk for the reply.
 */
STATIC void
nfsfp_svcerr_auth(reqp, why)
	nfsfp_req	*reqp;
	enum auth_stat	why;
{
	register mblk_t	*mp;
	register u_long	*bufp;

	mp = allocb(MAXSZ_NIU_HDR + 5 * BYTES_PER_XDR_UNIT);
	if (mp != NULL) {
		/*
		 * Leave Room at the beginning of the buffer for the NIU header
		 */
		mp->b_rptr = &mp->b_rptr[MAXSZ_NIU_HDR];
		bufp = (u_long *)mp->b_rptr;
		*bufp++ = reqp->rpc_hdrp->rm_xid;
		*bufp++ = (u_long)REPLY;
		*bufp++ = (u_long)MSG_DENIED;
		*bufp++ = (u_long)AUTH_ERROR;
		*bufp++ = (u_long)why;
		mp->b_wptr = (u_char *)bufp;

		/*
		 * NOTE:  Assuming the format of a T_unidata_ind structure
		 *	  equals the format of a T_unitdata_req structure.
		 *	  Bang the PRIM type.
		 */
		*(u_long *)(reqp->ud_ind_mblkp->b_rptr) = T_UNITDATA_REQ;
		reqp->ud_ind_mblkp->b_cont = mp;
		putnext(WR(reqp->str_quep), reqp->ud_ind_mblkp);
	}
	svstat.badcalls.value.ul++;
}

STATIC void
nfsfp_svcerr_decode(reqp)
	nfsfp_req	*reqp;
{
	register mblk_t	*mp;
	register u_long	*bufp;

	mp = allocb(MAXSZ_NIU_HDR + 6 * BYTES_PER_XDR_UNIT);
	if (mp != NULL) {
		/*
		 * Leave Room at the beginning of the buffer for the NIU header
		 */
		mp->b_rptr = &mp->b_rptr[MAXSZ_NIU_HDR];
		bufp = (u_long *)mp->b_rptr;
		*bufp++ = reqp->rpc_hdrp->rm_xid;
		*bufp++ = (u_long)REPLY;
		*bufp++ = (u_long)MSG_ACCEPTED;
		*bufp++ = (u_long)AUTH_NULL;
		*bufp++ = 0;
		*bufp++ = (u_long)GARBAGE_ARGS;
		mp->b_wptr = (u_char *)bufp;

		/*
		 * NOTE:  Assuming the format of a T_unidata_ind structure
		 *	  equals the format of a T_unitdata_req structure.
		 *	  Bang the PRIM type.
		 */
		*(u_long *)(reqp->ud_ind_mblkp->b_rptr) = T_UNITDATA_REQ;
		reqp->ud_ind_mblkp->b_cont = mp;
		putnext(WR(reqp->str_quep), reqp->ud_ind_mblkp);
	}
	svstat.badcalls.value.ul++;
}

STATIC void
nfsfp_svcerr_systemerr(reqp)
	nfsfp_req	*reqp;
{
	register mblk_t	*mp;
	register u_long	*bufp;

	mp = allocb(MAXSZ_NIU_HDR + 6 * BYTES_PER_XDR_UNIT);
	if (mp != NULL) {
		/*
		 * Leave Room at the beginning of the buffer for the NIU header
		 */
		mp->b_rptr = &mp->b_rptr[MAXSZ_NIU_HDR];
		bufp = (u_long *)mp->b_rptr;
		*bufp++ = reqp->rpc_hdrp->rm_xid;
		*bufp++ = (u_long)REPLY;
		*bufp++ = (u_long)MSG_ACCEPTED;
		*bufp++ = (u_long)AUTH_NULL;
		*bufp++ = 0;
		*bufp++ = SYSTEM_ERR;
		mp->b_wptr = (u_char *)bufp;

		/*
		 * NOTE:  Assuming the format of a T_unidata_ind structure
		 *	  equals the format of a T_unitdata_req structure.
		 *	  Bang the PRIM type.
		 */
		*(u_long *)(reqp->ud_ind_mblkp->b_rptr) = T_UNITDATA_REQ;
		reqp->ud_ind_mblkp->b_cont = mp;
		putnext(WR(reqp->str_quep), reqp->ud_ind_mblkp);
	}
	svstat.badcalls.value.ul++;
}

/*
 * Startup the fastpath.
 * This routine is called by nfs_svc() when the nfsd's are kicked off.
 * It should only be called once per nfsd initialization phase.
 */
STATIC void
nfsfp_start(fp)
	struct file *fp;
{
	register nfsfp_info_t	*infop;
	register int		i;
	register int		error;
	int			retval;
	register nfsfp_req	*reqp;
	extern int		ncpus;
	extern int		maxmem;

	infop = &nfsfp_globals;
	bzero((caddr_t)infop, sizeof (nfsfp_info_t));

	/*
	 * Initialize fastpath locking and conditional variables.
	 */
	mutex_init(&nfsfp_req_que_lock, "NFS FP req que lock",
	    MUTEX_DEFAULT, NULL);
	cv_init(&nfsd_fp_asleep, "NFS FP asleep", CV_DEFAULT, NULL);
	infop->fp_req_que_lock = &nfsfp_req_que_lock;
	infop->fp_asleep = &nfsd_fp_asleep;
	infop->fp_nfs_portmon = nfs_portmon;

	/*
	 * Create the low water mark number of nfsd fastpath threads.
	 * NOTE:
	 * 1) Must be attached to process p0 to be considered a kernel thread.
	 * 2) The absolute minimum number of threads is 1 per CPU.  Didn't
	 *    want to have to cover the case where an NFS request comes in
	 *    and the first thread cannot be created for some reason.
	 * 3) If the hiwater mark is not set, then set it.
	 */
	if (nfsd_thread_lowat < 1) {
		nfsd_thread_lowat = 1 * ncpus;
	}
	if (nfsd_thread_hiwat == 0) {
		if (maxmem < NFS_FP_LARGE_SERVER_MEM) {
			nfsd_thread_hiwat = NFS_FP_TH_PER_CPU_LGMEM;
		} else {
			nfsd_thread_hiwat = NFS_FP_TH_PER_CPU_SMMEM;
		}
		nfsd_thread_hiwat *= ncpus;
	}
	infop->fp_thread_hiwat = nfsd_thread_hiwat;
	infop->fp_thread_lowat = nfsd_thread_lowat;

	/*
	 * Allocate memory for the request queue.  Since this is done before
	 * thread creation, we don't have to worry about getting the lock.
	 * The number of queue entries is based on the number of threads,
	 * this allows the queue size to scale as well as restricting the
	 * number of requests that can queue up on a saturated server with
	 * a low probability of being serviced in time.
	 */
	nfsfp_req_que_size = nfsd_thread_hiwat * NFS_FP_QUE_PER_THREAD;
	nfsfp_req_que = (nfsfp_req *)kmem_zalloc(
	    (nfsfp_req_que_size * sizeof (struct nfsfp_req)), KM_SLEEP);

	/*
	 * Put all the queue entries on the free list
	 */
	infop->fp_free_req_que_head = nfsfp_req_que;
	for (reqp = nfsfp_req_que;
	    reqp < (nfsfp_req_que + nfsfp_req_que_size - 1); reqp++) {
		reqp->nextp = reqp + 1;
	}

	for (i = 0; i < nfsd_thread_lowat; i++) {
		if (thread_create(NULL, NFSD_STACK_SIZE, nfsfp_proc_req,
		    NULL, 0, &p0, TS_RUN, nfsd_thread_pri) != NULL) {
			infop->fp_num_threads++;
		}
	}

	/*
	 * Initialize NFS fast path entry point.
	 */
	nfsfp_entry = nfsfp_que_req;

	/*
	 * If we got at least 1 thread created then continue with the
	 * initialization.  Otherwise, disable the fastpath.
	 */
	if (infop->fp_num_threads > 0) {
		/*
		 * Check to see if the fast path stream tap module
		 * has already been pushed, if not push it.
		 */
		error = strioctl(fp->f_vnode, I_FIND, "nfsfpmod", 0, K_TO_K,
			    CRED(), &retval);
		if ((error == 0) && (retval == 0)) {
			error = strioctl(fp->f_vnode, I_PUSH, "nfsfpmod", 0,
				    K_TO_K, CRED(), &retval);
		}

		if (error != 0) {
			cmn_err(CE_WARN,
			"nfs_svc: I_FIND/I_PUSH of nfsfpmod failed, error %d\n",
				error);
			nfs_fastpath = 0;
			nfsfp_stop(fp);
		}
	} else {
		nfsfp_stop(fp);
	}
}

/*
 * Stop the fastpath
 * This routine is called by nfs_svc() when nfsds are exiting.
 * It should only be called once, although it is robust enough to be
 * called more than once without dieing.
 */
STATIC void
nfsfp_stop(fp)
	struct file		*fp;
{
	register nfsfp_info_t	*infop;
	int			retval;

	infop = &nfsfp_globals;

	/*
	 * If the fast path hook is not set, then everything should have
	 * already been deallocated.
	 */
	if (nfsfp_entry == NULL) {
		return;
	}

	/*
	 * Disable the fastpath hook.
	 */
	nfsfp_entry = NULL;

	/*
	 * Wakeup all the sleeping threads so that they will see that
	 * the fast path entry point is NULL and then exit.
	 */
	mutex_enter(&nfsfp_req_que_lock);
	cv_broadcast(&nfsd_fp_asleep);
	while (infop->fp_num_threads > 0) {
		cv_wait(&nfsd_fp_asleep, &nfsfp_req_que_lock);
	}
	mutex_exit(&nfsfp_req_que_lock);

	/*
	 * Pop the nfsfpmod off the stream stack, ignore errors.
	 */
	(void) strioctl(fp->f_vnode, I_POP, "nfsfpmod", 0, K_TO_K, CRED(),
		    &retval);

	/*
	 * Release locking and conditional variables
	 */
	mutex_destroy(&nfsfp_req_que_lock);
	cv_destroy(&nfsd_fp_asleep);

	if (nfsfp_req_que != NULL) {
		kmem_free((caddr_t)nfsfp_req_que,
		    (nfsfp_req_que_size * sizeof (struct nfsfp_req)));
	}
	bzero((caddr_t)infop, sizeof (nfsfp_info_t));
}

#else	/* defined(sparc) && defined(SYSV) */
STATIC void
nfsfp_start(fp)
	struct file *fp;
{
}

STATIC void
nfsfp_stop(fp)
	struct file *fp;
{
}
#endif /* defined(sparc) && defined(SYSV) */
