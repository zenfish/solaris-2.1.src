/*	@(#)nfs_export.c 1.11 88/02/08 SMI	*/

/*
 *		PROPRIETARY NOTICE (Combined)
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

#ident	"@(#)nfs_export.c	1.14	92/08/14 SMI"	/* SVr4.0 1.7	*/

#include <sys/types.h>
#include <sys/param.h>
#include <sys/time.h>
#include <sys/vfs.h>
#include <sys/vnode.h>
#include <sys/socket.h>
#include <sys/errno.h>
#include <sys/uio.h>
#include <sys/proc.h>
#include <sys/user.h>
#include <sys/file.h>
#include <sys/tiuser.h>
#include <sys/kmem.h>
#include <sys/pathname.h>
#include <sys/debug.h>
#include <netinet/in.h>
#include <rpc/types.h>
#include <rpc/auth.h>
#include <rpc/auth_unix.h>
#include <rpc/auth_des.h>
#include <nfs/nfs.h>
#include <nfs/export.h>
#include <rpc/clnt.h>
#include <sys/systm.h>

STATIC void	freenames(struct export *);
STATIC void	freekerbnames(struct export *);
STATIC void	exportfree(struct exportinfo *);
int		unexport(fsid_t *, struct fid *);
int		loadaddrs(struct exaddrlist *);
int		loadrootnames(struct export *);
int		loadkerbnames(struct export *);
int		findexivp(struct exportinfo **, struct vnode *, struct vnode *,
			cred_t *);
int		makefh(register fhandle_t *, struct vnode *,
			struct exportinfo *);

extern size_t   strlen(const char *);

#define	eqfsid(fsid1, fsid2)	\
	(bcmp((char *)fsid1, (char *)fsid2, (uint_t) sizeof (fsid_t)) == 0)

#define	eqfid(fid1, fid2)	\
	((fid1)->fid_len == (fid2)->fid_len && \
	bcmp((char *)(fid1)->fid_data, (char *)(fid2)->fid_data,  \
	(uint_t)(fid1)->fid_len) == 0)

#define	exportmatch(exi, fsid, fid)	\
	(eqfsid(&(exi)->exi_fsid, fsid) && eqfid((exi)->exi_fid, fid))

struct exportinfo *exported;	/* the list of exported filesystems */

/*
 * exported_lock	Read/Write lock that protects the exportinfo list.
 *			This lock must be held when searching or modifiying
 *			the exportinfo list.
 *
 * exi_lock		Read/Write lock that protects the data within the
 *			exportinfo structure.  Must have a write lock to
 *			delete an exportinfo structure.
 */
static krwlock_t exported_lock;

struct exportfs_args {
	char *dname;
	struct export *uex;
};

/*
 * Initialization routine for export routines. Should only be called once.
 */
int
nfs_exportinit()
{

	rw_init(&exported_lock, "exported_lock", RW_DEFAULT, DEFAULT_WT);
	return (0);
}

/*
 * Exportfs system call
 */
int
exportfs(uap, cr)
	register struct exportfs_args *uap;
	register cred_t *cr;
{
	struct vnode *vp;
	struct export *kex;
	struct exportinfo *exi;
	struct exportinfo *ex, *prev;
	struct fid *fid;
	struct vfs *vfs;
	int mounted_ro;
	int error;

	if (! suser(cr))
		return (EPERM);

	/*
	 * Get the vfs id
	 */
	error = lookupname(uap->dname, UIO_USERSPACE, FOLLOW,
		(struct vnode **) NULL, &vp);
	if (error)
		return (error);
	error = VOP_FID(vp, &fid);
	vfs = vp->v_vfsp;
	mounted_ro = vp->v_vfsp->vfs_flag & VFS_RDONLY;
	VN_RELE(vp);
	if (error)
		return (error);

	if (uap->uex == NULL) {
		error = unexport(&vfs->vfs_fsid, fid);
		freefid(fid);
		return (error);
	}
	exi = (struct exportinfo *) mem_alloc(sizeof (struct exportinfo));
	rw_init(&exi->exi_lock, "exportinfo rwlock", RW_DEFAULT, DEFAULT_WT);
	exi->exi_fsid = vfs->vfs_fsid;
	exi->exi_fid = fid;
	kex = &exi->exi_export;

	/*
	 * Load in everything, and do sanity checking
	 */
	if (copyin((caddr_t) uap->uex, (caddr_t) kex,
		(u_int) sizeof (struct export))) {
		error = EFAULT;
		goto error_return;
	}
	if (kex->ex_flags & ~EX_ALL) {
		error = EINVAL;
		goto error_return;
	}
	if (!(kex->ex_flags & EX_RDONLY) && mounted_ro) {
		error = EROFS;
		goto error_return;
	}
	if (kex->ex_flags & EX_EXCEPTIONS) {
		error = loadaddrs(&kex->ex_roaddrs);
		if (error)
			goto error_return;
		error = loadaddrs(&kex->ex_rwaddrs);
		if (error)
			goto error_return;
	}
	switch (kex->ex_auth) {
	case AUTH_UNIX:
		error = loadaddrs(&kex->ex_unix.rootaddrs);
		break;
	case AUTH_DES:
		error = loadrootnames(kex);
		break;
	case AUTH_KERB:
		error = loadkerbnames(kex);
		break;
	default:
		error = EINVAL;
	}
	if (error) {
		goto error_return;
	}

	/*
	 * Insert the new entry at the front of the export list
	 */
	rw_enter(&exported_lock, RW_WRITER);
	exi->exi_next = exported;
	exported = exi;

	/*
	 * Check the rest of the list for an old entry for the fs.
	 * If one is found then unlink it, wait until this is the
	 * only reference and then free it.
	 */
	prev = exported;
	for (ex = exported->exi_next; ex; prev = ex, ex = ex->exi_next) {
		if (exportmatch(ex, &exi->exi_fsid, exi->exi_fid)) {
			prev->exi_next = ex->exi_next;
			break;
		}
	}
	rw_exit(&exported_lock);
	if (ex) {
		rw_enter(&ex->exi_lock, RW_WRITER);
		exportfree(ex);
	}
	return (0);

error_return:
	freefid(exi->exi_fid);
	rw_destroy(&exi->exi_lock);
	mem_free((char *) exi, sizeof (struct exportinfo));
	return (error);
}


/*
 * Remove the exported directory from the export list
 */
unexport(fsid, fid)
	fsid_t *fsid;
	struct fid *fid;
{
	struct exportinfo **tail;
	struct exportinfo *exi;

	rw_enter(&exported_lock, RW_WRITER);
	tail = &exported;
	while (*tail != NULL) {
		if (exportmatch(*tail, fsid, fid)) {
			exi = *tail;
			*tail = (*tail)->exi_next;

			/*
			 * Grab write lock before freeing exportinfo struct
			 * Note:  Releasing the rw lock is not required
			 */
			rw_exit(&exported_lock);
			rw_enter(&exi->exi_lock, RW_WRITER);
			exportfree(exi);
			return (0);
		} else {
			tail = &(*tail)->exi_next;
		}
	}
	rw_exit(&exported_lock);
	return (EINVAL);
}

struct nfs_getfh_args {
	char *fname;
	fhandle_t *fhp;
};

/*
 * Get file handle system call.
 * Takes file name and returns a file handle for it.
 */
nfs_getfh(uap, cr)
	register struct nfs_getfh_args *uap;
	cred_t *cr;
{
	fhandle_t fh;
	struct vnode *vp;
	struct vnode *dvp;
	struct exportinfo *exi;
	int error;

	if (!suser(cr))
		return (EPERM);

	error = lookupname(uap->fname, UIO_USERSPACE, FOLLOW, &dvp, &vp);
	if (error == EINVAL) {
		/*
		 * if fname resolves to / we get EINVAL error
		 * since we wanted the parent vnode. Try again
		 * with NULL dvp.
		 */
		error = lookupname(uap->fname, UIO_USERSPACE,
			FOLLOW, (struct vnode **)NULL, &vp);
		dvp = NULL;
	}
	if (error == 0 && vp == NULL) {
		/*
		 * Last component of fname not found
		 */
		if (dvp) {
			VN_RELE(dvp);
		}
		error = ENOENT;
	}
	if (error)
		return (error);
	error = findexivp(&exi, dvp, vp, cr);
	if (!error) {
		error = makefh(&fh, vp, exi);
		rw_exit(&exi->exi_lock);
		if (!error) {
			if (copyout((caddr_t)&fh, (caddr_t)uap->fhp,
			    sizeof (fh)))
				error = EFAULT;
		}
	}
	VN_RELE(vp);
	if (dvp != NULL) {
		VN_RELE(dvp);
	}
	return (error);
}

/*
 * Strategy: if vp is in the export list, then
 * return the associated file handle. Otherwise, ".."
 * once up the vp and try again, until the root of the
 * filesystem is reached.
 */
findexivp(exip, dvp, vp, cr)
	struct exportinfo **exip;
	struct vnode *dvp;	/* parent of vnode want fhandle of */
	struct vnode *vp;	/* vnode we want fhandle of */
	cred_t *cr;		/* held credentials */
{
	struct fid *fid;
	int error;

	VN_HOLD(vp);
	if (dvp != NULL) {
		VN_HOLD(dvp);
	}
	for (;;) {
		error = VOP_FID(vp, &fid);
		if (error) {
			break;
		}
		*exip = findexport(&vp->v_vfsp->vfs_fsid, fid);
		freefid(fid);
		if (*exip != NULL) {
			/*
			 * Found the export info
			 */
			error = 0;
			break;
		}

		/*
		 * We have just failed finding a matching export.
		 * If we're at the root of this filesystem, then
		 * it's time to stop (with failure).
		 */
		if (vp->v_flag & VROOT) {
			error = EINVAL;
			break;
		}

		/*
		 * Now, do a ".." up vp. If dvp is supplied, use it,
		 * otherwise, look it up.
		 */
		if (dvp == NULL) {
			error = VOP_LOOKUP(vp, "..", &dvp,
			    (struct pathname *) 0, 0, (struct vnode *) 0, cr);

			if (error) {
				break;
			}
		}
		VN_RELE(vp);
		vp = dvp;
		dvp = NULL;
	}
	VN_RELE(vp);
	if (dvp != NULL) {
		VN_RELE(dvp);
	}
	return (error);
}

/*
 * Make an fhandle from a vnode
 */
makefh(fh, vp, exi)
	register fhandle_t *fh;
	struct vnode *vp;
	struct exportinfo *exi;
{
	struct fid *fidp;
	int error;

	ASSERT(RW_READ_HELD(&exi->exi_lock));

	error = VOP_FID(vp, &fidp);
	if (error || fidp == NULL) {
		/*
		 * Should be something other than EREMOTE
		 */
		return (EREMOTE);
	}
	if (fidp->fid_len > sizeof (fh->fh_data) ||
	    exi->exi_fid->fid_len > sizeof (fh->fh_xdata)) {
		freefid(fidp);
		return (EREMOTE);
	}
	bzero((caddr_t) fh, sizeof (*fh));
	fh->fh_fsid.val[0] = vp->v_vfsp->vfs_fsid.val[0];
	fh->fh_fsid.val[1] = vp->v_vfsp->vfs_fsid.val[1];
	fh->fh_len = fidp->fid_len;
	bcopy(fidp->fid_data, fh->fh_data, fidp->fid_len);
	fh->fh_xlen = exi->exi_fid->fid_len;
	bcopy(exi->exi_fid->fid_data, fh->fh_xdata, fh->fh_xlen);
	freefid(fidp);
	return (0);
}

/*
 * Find the export structure associated with the given filesystem
 * If found, then a read lock is placed on the structure
 */
struct exportinfo *
findexport(fsid, fid)
	fsid_t *fsid;
	struct fid *fid;
{
	struct exportinfo *exi;

	rw_enter(&exported_lock, RW_READER);
	for (exi = exported; exi != NULL; exi = exi->exi_next) {
		if (exportmatch(exi, fsid, fid)) {
			rw_enter(&exi->exi_lock, RW_READER);
			rw_exit(&exported_lock);
			return (exi);
		}
	}
	rw_exit(&exported_lock);
	return (NULL);
}

/*
 * Load from user space a list of exception addresses and masks
 */
loadaddrs(addrs)
	struct exaddrlist *addrs;
{
	char *tmp;
	int allocsize;
	register int i;
	struct netbuf *uaddrs;
	struct netbuf *umasks;

	if (addrs->naddrs > EXMAXADDRS)
		return (EINVAL);
	if (addrs->naddrs == 0)
		return (0);

	allocsize = addrs->naddrs * sizeof (struct netbuf);
	uaddrs = addrs->addrvec;
	umasks = addrs->addrmask;

	addrs->addrvec = (struct netbuf *) mem_alloc(allocsize);
	if (copyin((caddr_t)uaddrs, (caddr_t)addrs->addrvec,
	    (u_int)allocsize)) {
		mem_free((char *)addrs->addrvec, allocsize);
		return (EFAULT);
	}

	addrs->addrmask = (struct netbuf *) mem_alloc(allocsize);
	if (copyin((caddr_t)umasks, (caddr_t)addrs->addrmask,
	    (u_int)allocsize)) {
		mem_free((char *)addrs->addrmask, allocsize);
		mem_free((char *)addrs->addrvec, allocsize);
		return (EFAULT);
	}

	for (i = 0; i < addrs->naddrs; i++) {
		tmp = (char *) mem_alloc(addrs->addrvec[i].len);
		if (copyin(addrs->addrvec[i].buf, tmp,
		    (u_int) addrs->addrvec[i].len)) {
			register int j;

			for (j = 0; j < i; j++)
				mem_free((char *) addrs->addrvec[j].buf,
				    addrs->addrvec[j].len);
			mem_free(tmp, addrs->addrvec[i].len);
			mem_free((char *)addrs->addrmask, allocsize);
			mem_free((char *)addrs->addrvec, allocsize);
			return (EFAULT);
		} else
			addrs->addrvec[i].buf = tmp;
	}

	for (i = 0; i < addrs->naddrs; i++) {
		tmp = (char *) mem_alloc(addrs->addrmask[i].len);
		if (copyin(addrs->addrmask[i].buf, tmp,
		    (u_int) addrs->addrmask[i].len)) {
			register int j;

			for (j = 0; j < i; j++)
				mem_free((char *) addrs->addrmask[j].buf,
				    addrs->addrmask[j].len);
			mem_free(tmp, addrs->addrmask[i].len);
			for (j = 0; j < addrs->naddrs; j++)
				mem_free((char *) addrs->addrvec[j].buf,
				    addrs->addrvec[j].len);
			mem_free((char *)addrs->addrmask, allocsize);
			mem_free((char *)addrs->addrvec, allocsize);
			return (EFAULT);
		} else
			addrs->addrmask[i].buf = tmp;
	}
	return (0);
}

/*
 * Load from user space the root user names into kernel space
 * (AUTH_DES only)
 */
loadrootnames(kex)
	struct export *kex;
{
	int error;
	char *exnames[EXMAXROOTNAMES];
	int i;
	u_int len;
	char netname[MAXNETNAMELEN+1];
	u_int allocsize;

	if (kex->ex_des.nnames > EXMAXROOTNAMES)
		return (EINVAL);
	if (kex->ex_des.nnames == 0)
		return (0);

	/*
	 * Get list of names from user space
	 */
	allocsize =  kex->ex_des.nnames * sizeof (char *);
	if (copyin((char *)kex->ex_des.rootnames, (char *)exnames, allocsize))
		return (EFAULT);
	kex->ex_des.rootnames = (char **) mem_alloc(allocsize);
	bzero((char *) kex->ex_des.rootnames, allocsize);

	/*
	 * And now copy each individual name
	 */
	for (i = 0; i < kex->ex_des.nnames; i++) {
		error = copyinstr(exnames[i], netname, sizeof (netname), &len);
		if (error) {
			goto freeup;
		}
		kex->ex_des.rootnames[i] = mem_alloc(len + 1);
		bcopy(netname, kex->ex_des.rootnames[i], len);
		kex->ex_des.rootnames[i][len] = 0;
	}
	return (0);

freeup:
	freenames(kex);
	return (error);
}

/*
 * Load from user space the root user names into kernel space
 * (AUTH_KERB only)
 */
loadkerbnames(kex)
	struct export *kex;
{
	int error;
	char *exnames[EXMAXROOTNAMES];
	int i;
	u_int len;
	char netname[MAXNETNAMELEN+1];
	u_int allocsize;

	if (kex->ex_kerb.nnames > EXMAXROOTNAMES)
		return (EINVAL);
	if (kex->ex_kerb.nnames == 0)
		return (0);

	/*
	 * Get list of names from user space
	 */
	allocsize =  kex->ex_kerb.nnames * sizeof (char *);
	if (copyin((char *)kex->ex_kerb.rootnames, (char *)exnames, allocsize))
		return (EFAULT);
	kex->ex_kerb.rootnames = (char **) mem_alloc(allocsize);
	bzero((char *) kex->ex_kerb.rootnames, allocsize);

	/*
	 * And now copy each individual name
	 */
	for (i = 0; i < kex->ex_kerb.nnames; i++) {
		error = copyinstr(exnames[i], netname, sizeof (netname), &len);
		if (error) {
			goto freeup;
		}
		kex->ex_kerb.rootnames[i] = mem_alloc(len + 1);
		bcopy(netname, kex->ex_kerb.rootnames[i], len);
		kex->ex_kerb.rootnames[i][len] = 0;
	}
	return (0);

freeup:
	freekerbnames(kex);
	return (error);
}

/*
 * Figure out everything we allocated in a root user name list in
 * order to free it up. (AUTH_DES only)
 */
STATIC void
freenames(ex)
	struct export *ex;
{
	int i;

	for (i = 0; i < ex->ex_des.nnames; i++) {
		if (ex->ex_des.rootnames[i] != NULL) {
			mem_free((char *) ex->ex_des.rootnames[i],
				strlen(ex->ex_des.rootnames[i]) + 1);
		}
	}
	mem_free((char *) ex->ex_des.rootnames,
	    ex->ex_des.nnames * sizeof (char *));
}

/*
 * Figure out everything we allocated in a root user name list in
 * order to free it up. (AUTH_KERB only)
 */
STATIC void
freekerbnames(ex)
	struct export *ex;
{
	int i;

	for (i = 0; i < ex->ex_kerb.nnames; i++) {
		if (ex->ex_kerb.rootnames[i] != NULL) {
			mem_free((char *) ex->ex_kerb.rootnames[i],
				strlen(ex->ex_kerb.rootnames[i]) + 1);
		}
	}
	mem_free((char *) ex->ex_kerb.rootnames,
		ex->ex_kerb.nnames * sizeof (char *));
}


/*
 * Free an entire export list node
 */
STATIC void
exportfree(exi)
	struct exportinfo *exi;
{
	register int i;
	struct export *ex;

	ASSERT(RW_WRITE_HELD(&exi->exi_lock));

	ex = &exi->exi_export;
	switch (ex->ex_auth) {
	case AUTH_UNIX:
		for (i = 0; i < ex->ex_unix.rootaddrs.naddrs; i++) {
			mem_free(ex->ex_unix.rootaddrs.addrvec[i].buf,
			    ex->ex_unix.rootaddrs.addrvec[i].len);
			mem_free(ex->ex_unix.rootaddrs.addrmask[i].buf,
			    ex->ex_unix.rootaddrs.addrmask[i].len);
		}
		mem_free((char *)ex->ex_unix.rootaddrs.addrvec,
			(ex->ex_unix.rootaddrs.naddrs *
			sizeof (struct netbuf)));
		mem_free((char *)ex->ex_unix.rootaddrs.addrmask,
			(ex->ex_unix.rootaddrs.naddrs *
			sizeof (struct netbuf)));
		break;
	case AUTH_DES:
		freenames(ex);
		break;
	case AUTH_KERB:
		freekerbnames(ex);
		break;
	}
	if (ex->ex_flags & EX_EXCEPTIONS) {
		for (i = 0; i < ex->ex_roaddrs.naddrs; i++) {
			mem_free(ex->ex_roaddrs.addrvec[i].buf,
				ex->ex_roaddrs.addrvec[i].len);
			mem_free(ex->ex_roaddrs.addrmask[i].buf,
				ex->ex_roaddrs.addrmask[i].len);
		}
		mem_free((char *)ex->ex_roaddrs.addrvec,
			ex->ex_roaddrs.naddrs * sizeof (struct netbuf));
		mem_free((char *)ex->ex_roaddrs.addrmask,
			ex->ex_roaddrs.naddrs * sizeof (struct netbuf));

		for (i = 0; i < ex->ex_rwaddrs.naddrs; i++) {
			mem_free(ex->ex_rwaddrs.addrvec[i].buf,
				ex->ex_rwaddrs.addrvec[i].len);
			mem_free(ex->ex_rwaddrs.addrmask[i].buf,
				ex->ex_rwaddrs.addrmask[i].len);
		}
		mem_free((char *)ex->ex_rwaddrs.addrvec,
			ex->ex_rwaddrs.naddrs * sizeof (struct netbuf));
		mem_free((char *)ex->ex_rwaddrs.addrmask,
			ex->ex_rwaddrs.naddrs * sizeof (struct netbuf));
	}
	freefid(exi->exi_fid);
	rw_destroy(&exi->exi_lock);
	mem_free(exi, sizeof (struct exportinfo));
}
