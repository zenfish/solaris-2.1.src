/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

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
 *	(c) 1986,1987,1988,1989,1990,1991  Sun Microsystems, Inc.
 *	(c) 1983,1984,1985,1986,1987,1988,1989  AT&T.
 *		All rights reserved.
 */

#ifndef	_NFS_RNODE_H
#define	_NFS_RNODE_H

#pragma ident	"@(#)rnode.h	1.16	92/09/16 SMI"	/* SVr4.0 1.3	*/
/*	rnode.h 1.23 88/08/19 SMI */

#ifdef	__cplusplus
extern "C" {
#endif

/*
 * Remote file information structure.
 *
 * The rnode is the "inode" for remote files.  It contains all the
 * information necessary to handle remote file on the client side.
 *
 * Note on file sizes:  we keep two file sizes in the rnode: the size
 * according to the client (r_size) and the size according to the server
 * (r_attr.va_size).   They can differ because we modify r_size during a
 * write system call (nfs_rdwr), before the write request goes over the
 * wire (before the file is actually modified on the server).  If an OTW
 * request occurs before the cached data is written to the server the file
 * size returned from the server (r_attr.va_size) may not match r_size.
 * r_size is the one we use, in general.  r_attr->va_size is only used to
 * determine whether or not our cached data is valid.
 *
 * Each rnode has 3 locks associated with it (not including the rnode
 * hash table and free list locks):
 *
 *	r_rwlock:	Serializes nfs_write and nfs_setattr requests
 *			and allows nfs_read requests to proceed in parallel.
 *			Serializes reads/updates to directories.
 *
 *	r_statelock:	Protects all fields in the rnode except for
 *			those listed below.  This lock is intented
 *			to be held for relatively short periods of
 *			time (not accross entire putpage operations,
 *			for example).
 *
 * The following members are protected by the mutex rpfreelist_lock:
 *	r_freef
 *	r_freeb
 *
 * The following members are protected by the mutex rtable_lock:
 *	r_hash
 *
 * The following members are protected by the mutex mi_async_lock
 *	r_iocnt
 *
 * Note: r_iocnt was a field used to fix bug # 1085421 (data corruption).
 *	 It tracks the number of outstanding async write ops. We chose to
 *	 protect this with mi_async_lock instead of r_statelock, to avoid
 *	 having to acquire two locks when queuing requests. Dequeuing requests
 *	 still requires two lock operations.
 *
 * Lock ordering:
 * 	r_rwlock > r_statelock
 */
typedef struct rnode {
	struct rnode	*r_freef;	/* free list forward pointer */
	struct rnode	*r_freeb;	/* free list back pointer */
	struct rnode	*r_hash;	/* rnode hash chain */
	struct vnode	r_vnode;	/* vnode for remote file */
	krwlock_t	r_rwlock;	/* serializes write/setattr requests */
	kmutex_t	r_statelock;	/* protects (most of) rnode contents */
	fhandle_t	r_fh;		/* file handle */
	daddr_t		r_nextr;	/* next byte read offset (read-ahead) */
	u_short		r_flags;	/* flags, see below */
	short		r_error;	/* async write error */
	struct cred	*r_cred;	/* current credentials */
	struct cred	*r_unlcred;	/* unlinked credentials */
	char		*r_unlname;	/* unlinked file name */
	struct vnode	*r_unldvp;	/* parent dir of unlinked file */
	u_long		r_size;		/* client's view of file size   */
	struct vattr	r_attr;		/* cached vnode attributes */
	struct timeval	r_attrtime;	/* time attributes become invalid */
	cnt_t		r_iocnt;	/* # of outstanding async write ops */
	long		r_opencnt;	/* count of open references */
} rnode_t;

/*
 * Flags
 */
#define	RATTRVALID	(1<<0)	/* Attributes in the rnode are valid */
#define	REOF		(1<<1)	/* EOF encountered on read */
#define	RDIRTY		(1<<2)	/* dirty pages from write operation */
#define	RACTIVE		(1<<3)	/* rnode is active (used in nfs_inactive) */

/*
 * Convert between vnode and rnode
 */
#define	RTOV(rp)	(&(rp)->r_vnode)
#define	VTOR(vp)	((rnode_t *)((vp)->v_data))
#define	VTOFH(vp)	(&(VTOR(vp)->r_fh))
#define	RTOFH(rp)	(&(rp)->r_fh)

#ifdef	__cplusplus
}
#endif

#endif	/* _NFS_RNODE_H */
