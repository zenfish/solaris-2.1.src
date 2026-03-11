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

#ident	"@(#)nfs_xdr.c	1.18	92/08/14 SMI"	/* SVr4.0 1.6	*/


#include <sys/param.h>
#include <sys/types.h>
#include <sys/systm.h>
#include <sys/user.h>
#include <sys/vnode.h>
#include <sys/file.h>
#include <sys/dirent.h>
#include <sys/vfs.h>
#include <sys/stream.h>
#include <sys/debug.h>
#include <sys/t_lock.h>
#include <rpc/types.h>
#include <rpc/xdr.h>
#include <nfs/nfs.h>
#include <netinet/in.h>
#include <vm/hat.h>
#include <vm/as.h>
#include <vm/seg.h>
#include <vm/seg_map.h>
#include <vm/seg_kmem.h>
#include <sys/strsubr.h>

/*
 *	Info necessary to free the mapping which is also dynamically allocated.
 */
struct rrokinfo {
	void		(*func)();
	mblk_t		*arg;
	int		done;
	struct vnode	*vp;
	char		*map;
	char		*data;
	u_int		count;
	kcondvar_t	cv;
	kmutex_t	lock;
	frtn_t		frtn;
};

STATIC void 	rrokfree(struct rrokinfo *);
STATIC void 	rrokwakeup(struct rrokinfo *);

extern mblk_t *esballoca(unsigned char *, int, int, frtn_t *);
extern struct 	xdr_ops xdrmblk_ops;

extern bool_t	xdrmblk_getmblk(register XDR *, register mblk_t **,
			register u_int *);
extern bool_t	xdrmblk_putmblk(register XDR *, register mblk_t *, u_int);
extern size_t	strlen(const char *);

/*
 * These are the XDR routines used to serialize and deserialize
 * the various structures passed as parameters accross the network
 * between NFS clients and servers.
 */

/*
 * File access handle
 * The fhandle struct is treated a opaque data on the wire
 */
bool_t
xdr_fhandle(xdrs, fh)
	XDR *xdrs;
	fhandle_t *fh;
{
	if (xdr_opaque(xdrs, (caddr_t)fh, NFS_FHSIZE)) {
		return (TRUE);
	}
	return (FALSE);
}


/*
 * Arguments to remote write and writecache
 */
bool_t
xdr_writeargs(xdrs, wa)
	XDR *xdrs;
	struct nfswriteargs *wa;
{
	if (xdr_fhandle(xdrs, &wa->wa_fhandle) &&
	    xdr_long(xdrs, (long *)&wa->wa_begoff) &&
	    xdr_long(xdrs, (long *)&wa->wa_offset) &&
	    xdr_long(xdrs, (long *)&wa->wa_totcount) &&
	    (xdrs->x_op == XDR_DECODE && xdrs->x_ops == &xdrmblk_ops) ?
	    xdrmblk_getmblk(xdrs, &wa->wa_mblk, (u_int *)&wa->wa_count) :
	    xdr_bytes(xdrs, &wa->wa_data, (u_int *)&wa->wa_count,
			NFS_MAXDATA)) {
		return (TRUE);
	}
	return (FALSE);
}


/*
 * File attributes
 */
bool_t
xdr_fattr(xdrs, na)
	XDR *xdrs;
	register struct nfsfattr *na;
{
	register long *ptr;

	if (xdrs->x_op == XDR_ENCODE) {
		ptr = XDR_INLINE(xdrs, 17 * BYTES_PER_XDR_UNIT);
		if (ptr != NULL) {
			IXDR_PUT_ENUM(ptr, na->na_type);
			IXDR_PUT_LONG(ptr, na->na_mode);
			IXDR_PUT_LONG(ptr, na->na_nlink);
			IXDR_PUT_LONG(ptr, na->na_uid);
			IXDR_PUT_LONG(ptr, na->na_gid);
			IXDR_PUT_LONG(ptr, na->na_size);
			IXDR_PUT_LONG(ptr, na->na_blocksize);
			IXDR_PUT_LONG(ptr, na->na_rdev);
			IXDR_PUT_LONG(ptr, na->na_blocks);
			IXDR_PUT_LONG(ptr, na->na_fsid);
			IXDR_PUT_LONG(ptr, na->na_nodeid);
			IXDR_PUT_LONG(ptr, na->na_atime.tv_sec);
			IXDR_PUT_LONG(ptr, na->na_atime.tv_usec);
			IXDR_PUT_LONG(ptr, na->na_mtime.tv_sec);
			IXDR_PUT_LONG(ptr, na->na_mtime.tv_usec);
			IXDR_PUT_LONG(ptr, na->na_ctime.tv_sec);
			IXDR_PUT_LONG(ptr, na->na_ctime.tv_usec);
			return (TRUE);
		}
	} else {
		ptr = XDR_INLINE(xdrs, 17 * BYTES_PER_XDR_UNIT);
		if (ptr != NULL) {
			na->na_type = IXDR_GET_ENUM(ptr, enum nfsftype);
			na->na_mode = IXDR_GET_LONG(ptr);
			na->na_nlink = IXDR_GET_LONG(ptr);
			na->na_uid = IXDR_GET_LONG(ptr);
			na->na_gid = IXDR_GET_LONG(ptr);
			na->na_size = IXDR_GET_LONG(ptr);
			na->na_blocksize = IXDR_GET_LONG(ptr);
			na->na_rdev = IXDR_GET_LONG(ptr);
			na->na_blocks = IXDR_GET_LONG(ptr);
			na->na_fsid = IXDR_GET_LONG(ptr);
			na->na_nodeid = IXDR_GET_LONG(ptr);
			na->na_atime.tv_sec = IXDR_GET_LONG(ptr);
			na->na_atime.tv_usec = IXDR_GET_LONG(ptr);
			na->na_mtime.tv_sec = IXDR_GET_LONG(ptr);
			na->na_mtime.tv_usec = IXDR_GET_LONG(ptr);
			na->na_ctime.tv_sec = IXDR_GET_LONG(ptr);
			na->na_ctime.tv_usec = IXDR_GET_LONG(ptr);
			return (TRUE);
		}
	}
	if (xdr_enum(xdrs, (enum_t *)&na->na_type) &&
	    xdr_u_long(xdrs, &na->na_mode) &&
	    xdr_u_long(xdrs, &na->na_nlink) &&
	    xdr_u_long(xdrs, &na->na_uid) &&
	    xdr_u_long(xdrs, &na->na_gid) &&
	    xdr_u_long(xdrs, &na->na_size) &&
	    xdr_u_long(xdrs, &na->na_blocksize) &&
	    xdr_u_long(xdrs, &na->na_rdev) &&
	    xdr_u_long(xdrs, &na->na_blocks) &&
	    xdr_u_long(xdrs, &na->na_fsid) &&
	    xdr_u_long(xdrs, &na->na_nodeid) &&
	    xdr_timeval(xdrs, &na->na_atime) &&
	    xdr_timeval(xdrs, &na->na_mtime) &&
	    xdr_timeval(xdrs, &na->na_ctime)) {
		return (TRUE);
	}
	return (FALSE);
}

/*
 * Arguments to remote read
 */
bool_t
xdr_readargs(xdrs, ra)
	XDR *xdrs;
	struct nfsreadargs *ra;
{
	if (xdr_fhandle(xdrs, &ra->ra_fhandle) &&
	    xdr_long(xdrs, (long *)&ra->ra_offset) &&
	    xdr_long(xdrs, (long *)&ra->ra_count) &&
	    xdr_long(xdrs, (long *)&ra->ra_totcount)) {
		return (TRUE);
	}
	return (FALSE);
}

STATIC void
rrokfree(rip)
	struct rrokinfo *rip;
{

	mutex_enter(&rip->lock);
	while (rip->done == 0)
		cv_wait(&rip->cv, &rip->lock);
	mutex_exit(&rip->lock);

	/*
	 * Unlock and release the mapping.
	 */
	(void) as_fault(kas.a_hat, &kas, rip->data,
			rip->count, F_SOFTUNLOCK, S_READ);
	(void) segmap_release(segkmap, rip->map, 0);
	VN_RELE(rip->vp);
	mutex_destroy(&rip->lock);
	(void) freeb(rip->arg);
}

/*
 * Wake up user process to free mapping and vp (rrokfree)
 */
STATIC void
rrokwakeup(rip)
	struct rrokinfo *rip;
{
	mutex_enter(&rip->lock);
	rip->done = 1;
	cv_signal(&rip->cv);
	mutex_exit(&rip->lock);
}

/*
 * Status OK portion of remote read reply
 */
bool_t
xdr_rrok(xdrs, rrok)
	XDR *xdrs;
	struct nfsrrok *rrok;
{
	if (xdr_fattr(xdrs, &rrok->rrok_attr)) {
		if (xdrs->x_op == XDR_ENCODE && rrok->rrok_map) {
			/* server side */
			struct rrokinfo *rip;
			mblk_t *mp;

			while (!(mp = allocb(sizeof (*rip), BPRI_LO)))
				if (strwaitbuf(sizeof (*rip), BPRI_LO)) {
					return (FALSE);
				}
			rip = (struct rrokinfo *) mp->b_rptr;
			rip->func = rrokfree;
			rip->arg = mp;
			rip->done = 0;
			rip->vp = rrok->rrok_vp;
			rip->map = rrok->rrok_map;
			rip->data = rrok->rrok_data;
			rip->count = rrok->rrok_count;
			mutex_init(&rip->lock, "xdr_rrok", MUTEX_DEFAULT, NULL);
			cv_init(&rip->cv, "nfs rip", CV_DEFAULT, NULL);
			xdrs->x_public = (caddr_t)rip;

			rip->frtn.free_func = rrokwakeup;
			rip->frtn.free_arg = (char *)rip;
			mp = esballoca((unsigned char *)rip->data, rip->count,
					BPRI_LO, &rip->frtn);
			if (mp == NULL) {
				rip->done = 1;
				rrokfree(rip);
				return (FALSE);
			}
			mp->b_wptr += rip->count;

			if (xdrs->x_ops != &xdrmblk_ops ||
			    !xdrmblk_putmblk(xdrs, mp, rip->count)) {
				/*
				 * Try it the old, slow way.
				 */
				rip->done = 1;
				if (xdr_bytes(xdrs, &rrok->rrok_data,
				    (u_int *)&rrok->rrok_count, NFS_MAXDATA)) {
					return (TRUE);
				}
			} else {
				return (TRUE);
			}
		} else {			/* client side */
			if (xdr_bytes(xdrs, &rrok->rrok_data,
			    (u_int *)&rrok->rrok_count, NFS_MAXDATA)) {
				return (TRUE);
			}
		}
	}
	return (FALSE);
}

struct xdr_discrim rdres_discrim[2] = {
	{ (int)NFS_OK, xdr_rrok },
	{ __dontcare__, NULL_xdrproc_t }
};

/*
 * Reply from remote read
 */
bool_t
xdr_rdresult(xdrs, rr)
	XDR *xdrs;
	struct nfsrdresult *rr;
{
	if (xdr_union(xdrs, (enum_t *)&(rr->rr_status),
		(caddr_t)&(rr->rr_ok), rdres_discrim, xdr_void)) {
		return (TRUE);
	}
	return (FALSE);
}

/*
 * File attributes which can be set
 */
bool_t
xdr_sattr(xdrs, sa)
	XDR *xdrs;
	struct nfssattr *sa;
{
	if (xdr_u_long(xdrs, &sa->sa_mode) &&
	    xdr_u_long(xdrs, &sa->sa_uid) &&
	    xdr_u_long(xdrs, &sa->sa_gid) &&
	    xdr_u_long(xdrs, &sa->sa_size) &&
	    xdr_timeval(xdrs, &sa->sa_atime) &&
	    xdr_timeval(xdrs, &sa->sa_mtime)) {
		return (TRUE);
	}
	return (FALSE);
}

struct xdr_discrim attrstat_discrim[2] = {
	{ (int)NFS_OK, xdr_fattr },
	{ __dontcare__, NULL_xdrproc_t }
};

/*
 * Reply status with file attributes
 */
bool_t
xdr_attrstat(xdrs, ns)
	XDR *xdrs;
	struct nfsattrstat *ns;
{
	if (xdr_union(xdrs, (enum_t *)&(ns->ns_status),
		(caddr_t)&(ns->ns_attr), attrstat_discrim, xdr_void)) {
		return (TRUE);
	}
	return (FALSE);
}

/*
 * NFS_OK part of read sym link reply union
 */
bool_t
xdr_srok(xdrs, srok)
	XDR *xdrs;
	struct nfssrok *srok;
{
	if (xdr_bytes(xdrs, &srok->srok_data, (u_int *)&srok->srok_count,
	    NFS_MAXPATHLEN)) {
		return (TRUE);
	}
	return (FALSE);
}

struct xdr_discrim rdlnres_discrim[2] = {
	{ (int)NFS_OK, xdr_srok },
	{ __dontcare__, NULL_xdrproc_t }
};

/*
 * Result of reading symbolic link
 */
bool_t
xdr_rdlnres(xdrs, rl)
	XDR *xdrs;
	struct nfsrdlnres *rl;
{
	if (xdr_union(xdrs, (enum_t *)&(rl->rl_status),
		(caddr_t)&(rl->rl_srok), rdlnres_discrim, xdr_void)) {
		return (TRUE);
	}
	return (FALSE);
}

/*
 * Arguments to readdir
 */
bool_t
xdr_rddirargs(xdrs, rda)
	XDR *xdrs;
	struct nfsrddirargs *rda;
{
	if (xdr_fhandle(xdrs, &rda->rda_fh) &&
	    xdr_u_long(xdrs, &rda->rda_offset) &&
	    xdr_u_long(xdrs, &rda->rda_count)) {
		return (TRUE);
	}
	return (FALSE);
}

/*
 * Directory read reply:
 * union (enum status) {
 *	NFS_OK: entlist;
 *		boolean eof;
 *	default:
 * }
 *
 * Directory entries
 *	struct  direct {
 *		off_t   d_off;			* offset of next entry *
 *		u_long  d_fileno;		* inode number of entry *
 *		u_short d_reclen;		* length of this record *
 *		u_short d_namlen;		* length of string in d_name *
 *		char    d_name[MAXNAMLEN + 1];	* name no longer than this *
 *	};
 * are on the wire as:
 * union entlist (boolean valid) {
 * 	TRUE:	struct otw_dirent;
 *		u_long nxtoffset;
 *		union entlist;
 *	FALSE:
 * }
 * where otw_dirent is:
 * 	struct dirent {
 *		u_long	de_fid;
 *		string	de_name<NFS_MAXNAMELEN>;
 *	}
 */

#define	nextdp(dp)	((struct dirent *)((int)(dp) + (dp)->d_reclen))
#ifdef	SYSV
/* sizeof (struct dirent) is rounded up, so subtract 1 */
#define	MINDIRSIZ(dp)	(sizeof (struct dirent) - 1 + strlen((dp)->d_name))
#else
#define	MINDIRSIZ(dp)	(sizeof (struct dirent) - MAXNAMLEN + (dp)->d_namlen)
#endif

#ifdef	SYSV
#define	d_fileno	d_ino
#endif

/*
 * ENCODE ONLY
 */
bool_t
xdr_putrddirres(xdrs, rd)
	XDR *xdrs;
	struct nfsrddirres *rd;
{
	struct dirent *dp;
	char *name;
	int size;
	int xdrpos;
	u_int namlen;
	bool_t true = TRUE;
	bool_t false = FALSE;

	if (xdrs->x_op != XDR_ENCODE) {
		return (FALSE);
	}
	if (!xdr_enum(xdrs, (enum_t *)&rd->rd_status)) {
		return (FALSE);
	}
	if (rd->rd_status != NFS_OK) {
		return (TRUE);
	}

	xdrpos = XDR_GETPOS(xdrs);
	for (size = rd->rd_size, dp = rd->rd_entries;
		size > 0;
		size -= dp->d_reclen, dp = nextdp(dp)) {
		if (dp->d_reclen == 0 || MINDIRSIZ(dp) > dp->d_reclen) {
			return (FALSE);
		}
		if (dp->d_fileno == 0) {
			continue;
		}
		name = dp->d_name;
#ifdef	SYSV
		namlen = strlen(name);
#else
		namlen = dp->d_namlen;
#endif
		if (!xdr_bool(xdrs, &true) ||
		    !xdr_u_long(xdrs, &dp->d_fileno) ||
		    !xdr_bytes(xdrs, &name, &namlen, NFS_MAXNAMLEN) ||
		    !xdr_u_long(xdrs, (u_long *) &dp->d_off)) {
			return (FALSE);
		}
		if (XDR_GETPOS(xdrs) - xdrpos >= rd->rd_bufsize) {
			rd->rd_eof = FALSE;
			break;
		}
	}
	if (!xdr_bool(xdrs, &false)) {
		return (FALSE);
	}
	if (!xdr_bool(xdrs, &rd->rd_eof)) {
		return (FALSE);
	}
	return (TRUE);
}

#ifdef	SYSV

#undef	DIRSIZ
#define	DIRSIZ(dp, namlen)	\
	(((sizeof (struct dirent) - 1 + (namlen + 1)) + 3) & ~3)

#else

#undef	DIRSIZ
#define	DIRSIZ(dp)	\
	(((sizeof (struct dirent) - 	\
	    (MAXNAMLEN + 1) + ((dp)->d_namlen+1)) + 3) & ~3)

#endif	/* SYSV */

/*
 * DECODE ONLY
 */
bool_t
xdr_getrddirres(xdrs, rd)
	XDR *xdrs;
	struct nfsrddirres *rd;
{
	struct dirent *dp;
	int size;
	bool_t valid;
	off_t offset = (off_t)-1;

	if (!xdr_enum(xdrs, (enum_t *)&rd->rd_status)) {
		return (FALSE);
	}
	if (rd->rd_status != NFS_OK) {
		return (TRUE);
	}

	size = rd->rd_size;
	dp = rd->rd_entries;
	for (;;) {
#ifdef  SYSV
		u_int namlen;
		/*
		 * Brought the definition of namelen here, 'cause we want to
		 * use it in the call to DIRSIZ. In SYSV, DIRSIZ takes 2 args.
		 */
#endif

		if (!xdr_bool(xdrs, &valid)) {
			return (FALSE);
		}
		if (valid) {
#ifdef	SYSV
			if (!xdr_u_long(xdrs, &dp->d_fileno) ||
			    !xdr_u_int(xdrs, &namlen) ||
			    (DIRSIZ(dp, namlen) > size) ||
			    !xdr_opaque(xdrs, dp->d_name, namlen)||
			    !xdr_u_long(xdrs, (u_long *) &dp->d_off)) {
				return (FALSE);
			}
			dp->d_reclen = DIRSIZ(dp, namlen);
			dp->d_name[namlen] = '\0';
			offset = dp->d_off;
#else	/* SYSV */
			if (!xdr_u_long(xdrs, &dp->d_fileno) ||
			    !xdr_u_short(xdrs, &dp->d_namlen) ||
			    (DIRSIZ(dp) > size) ||
			    !xdr_opaque(xdrs, dp->d_name, (u_int)dp->d_namlen)||
			    !xdr_u_long(xdrs, (u_long *) &dp->d_off)) {
				return (FALSE);
			}
			dp->d_reclen = DIRSIZ(dp);
			dp->d_name[dp->d_namlen] = '\0';
			offset = dp->d_off;
#endif	/* SYSV */
		} else {
			break;
		}
#ifdef	SYSV
		size -= DIRSIZ(dp, namlen);
#else
		size -= DIRSIZ(dp);
#endif	/* SYSV */
		if (size <= 0) {
			return (FALSE);
		}
		dp = nextdp(dp);
	}
	if (!xdr_bool(xdrs, &rd->rd_eof)) {
		return (FALSE);
	}
	rd->rd_size = (int)dp - (int)(rd->rd_entries);
	rd->rd_offset = offset;
	return (TRUE);
}

/*
 * Arguments for directory operations
 */
bool_t
xdr_diropargs(xdrs, da)
	XDR *xdrs;
	struct nfsdiropargs *da;
{
	if (xdr_fhandle(xdrs, &da->da_fhandle) &&
	    xdr_string(xdrs, &da->da_name, NFS_MAXNAMLEN)) {
		return (TRUE);
	}
	return (FALSE);
}

/*
 * NFS_OK part of directory operation result
 */
bool_t
xdr_drok(xdrs, drok)
	XDR *xdrs;
	struct nfsdrok *drok;
{
	if (xdr_fhandle(xdrs, &drok->drok_fhandle) &&
	    xdr_fattr(xdrs, &drok->drok_attr)) {
		return (TRUE);
	}
	return (FALSE);
}

struct xdr_discrim diropres_discrim[2] = {
	{ (int)NFS_OK, xdr_drok },
	{ __dontcare__, NULL_xdrproc_t }
};

/*
 * Results from directory operation
 */
bool_t
xdr_diropres(xdrs, dr)
	XDR *xdrs;
	struct nfsdiropres *dr;
{
	if (xdr_union(xdrs, (enum_t *)&(dr->dr_status),
		(caddr_t)&(dr->dr_drok), diropres_discrim, xdr_void)) {
		return (TRUE);
	}
	return (FALSE);
}

/*
 * Time structure
 */
bool_t
xdr_timeval(xdrs, tv)
	XDR *xdrs;
	struct timeval *tv;
{
	if (xdr_long(xdrs, &tv->tv_sec) &&
	    xdr_long(xdrs, &tv->tv_usec)) {
		return (TRUE);
	}
	return (FALSE);
}

/*
 * arguments to setattr
 */
bool_t
xdr_saargs(xdrs, argp)
	XDR *xdrs;
	struct nfssaargs *argp;
{
	if (xdr_fhandle(xdrs, &argp->saa_fh) &&
	    xdr_sattr(xdrs, &argp->saa_sa)) {
		return (TRUE);
	}
	return (FALSE);
}

/*
 * arguments to create and mkdir
 */
bool_t
xdr_creatargs(xdrs, argp)
	XDR *xdrs;
	struct nfscreatargs *argp;
{
	if (xdr_diropargs(xdrs, &argp->ca_da) &&
	    xdr_sattr(xdrs, &argp->ca_sa)) {
		return (TRUE);
	}
	return (FALSE);
}

/*
 * arguments to link
 */
bool_t
xdr_linkargs(xdrs, argp)
	XDR *xdrs;
	struct nfslinkargs *argp;
{
	if (xdr_fhandle(xdrs, &argp->la_from) &&
	    xdr_diropargs(xdrs, &argp->la_to)) {
		return (TRUE);
	}
	return (FALSE);
}

/*
 * arguments to rename
 */
bool_t
xdr_rnmargs(xdrs, argp)
	XDR *xdrs;
	struct nfsrnmargs *argp;
{
	if (xdr_diropargs(xdrs, &argp->rna_from) &&
	    xdr_diropargs(xdrs, &argp->rna_to)) {
		return (TRUE);
	}
	return (FALSE);
}

/*
 * arguments to symlink
 */
bool_t
xdr_slargs(xdrs, argp)
	XDR *xdrs;
	struct nfsslargs *argp;
{
	if (xdr_diropargs(xdrs, &argp->sla_from) &&
	    xdr_string(xdrs, &argp->sla_tnm, (u_int)MAXPATHLEN) &&
	    xdr_sattr(xdrs, &argp->sla_sa)) {
		return (TRUE);
	}
	return (FALSE);
}

/*
 * NFS_OK part of statfs operation
 */
xdr_fsok(xdrs, fsok)
	XDR *xdrs;
	struct nfsstatfsok *fsok;
{
	if (xdr_long(xdrs, (long *)&fsok->fsok_tsize) &&
	    xdr_long(xdrs, (long *)&fsok->fsok_bsize) &&
	    xdr_long(xdrs, (long *)&fsok->fsok_blocks) &&
	    xdr_long(xdrs, (long *)&fsok->fsok_bfree) &&
	    xdr_long(xdrs, (long *)&fsok->fsok_bavail)) {
		return (TRUE);
	}
	return (FALSE);
}

struct xdr_discrim statfs_discrim[2] = {
	{ (int)NFS_OK, xdr_fsok },
	{ __dontcare__, NULL_xdrproc_t }
};

/*
 * Results of statfs operation
 */
xdr_statfs(xdrs, fs)
	XDR *xdrs;
	struct nfsstatfs *fs;
{
	if (xdr_union(xdrs, (enum_t *)&(fs->fs_status),
		(caddr_t)&(fs->fs_fsok), statfs_discrim, xdr_void)) {
		return (TRUE);
	}
	return (FALSE);
}
