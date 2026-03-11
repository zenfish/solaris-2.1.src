/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ifndef	_SYS_FS_RF_VFS_H
#define	_SYS_FS_RF_VFS_H

#pragma ident	"@(#)rf_vfs.h	1.14	92/09/14 SMI"	/* SVr4.0 1.4	*/

#include <sys/list.h>
#include <sys/types.h>
#include <sys/vnode.h>
#include <sys/vfs.h>
#include <sys/t_lock.h>
#include <sys/thread.h>
#include <sys/rf_cirmgr.h>

#ifdef	__cplusplus
extern "C" {
#endif

/*
 * RFS-specific part of VFS.
 */
typedef struct rf_vfs {
	struct rf_vfs	*rfvfs_prev;
	struct rf_vfs	*rfvfs_next;
	vfs_t		*rfvfs_vfsp;	/* to vfs for resource */
	vnode_t		*rfvfs_rootvp;	/* root vnode when mntproc NULL */
	int		rfvfs_refcnt;	/* n sndds active in resource */
	ushort		rfvfs_flags;	/* flags, below */
	long		rfvfs_mntid;	/* "index" from static table days */
	ls_elt_t	rfvfs_sdhash;	/* to hash chains for free sndds */
	char		rfvfs_name[MAXDNAME + 1];
					/* resource name */
} rf_vfs_t;
/*
 * flags in rf_vfs
 */
#define	MFREE		0x0
#define	MFUMOUNT	0x40
#define	MLINKDOWN	0x80
#define	MCACHE		0x100

/*
 * Async flags.
 */
#define	UNMOUNT_PROGRESS	0x01


/*
 * list header for RFS dependent VFSs
 */
typedef struct rf_head {
	rf_vfs_t  *rfh_prev;
	rf_vfs_t  *rfh_next;
} rf_head_t;
extern rf_head_t	rf_head;

/*
 * for rfs mounts, mount system call gets a pointer to one
 * of these as its "dataptr" arg
 */
typedef struct rf_mountdata {
	ushort		rfm_flags;	/* RFS-specific flags */
	rf_token_t	rfm_token;
} rf_mountdata_t;
/*
 * flags in rf_mountdata_t
 */
#define	MS_CACHE	0x8

/*
 * generic mount flags of interest
 */
#define	MS_FLAGS_TO_RFS(flags)	((flags) & MS_RDONLY)

/*
 * Give a pointer to an rf_vfs structure, yield ptr to corresponding VFS
 */
#define	RFTOVF(rf_vfsp)		((vfs_t *)((rf_vfsp)->rfvfs_vfsp))
/*
 * Given a pointer to a VFS, yield ptr to corresponding rf_vfs structure
 */
#define	VFTORF(vfsp)		((rf_vfs_t *)((vfsp)->vfs_data))
/* Is this an rf_vfs vnode pointer? */
#define	ISRFSVP(vp)		((vp)->v_op == &rf_vnodeops)
/* Is this a rf_vfst vfs pointer? */
#define	ISRFSVFSP(vfsp)		((vfsp)->vfs_op == &rf_vfsops)

#if defined(_KERNEL)

extern struct vfsops rf_vfsops;
extern struct vnodeops rf_vnodeops;
extern struct vnodeops *rf_vnopsp;

/*
 * MT locking in RFS.  The following are all adaptive mutexes, listed in
 * increasing hierarchical order.  We assume everywhere that p_lock and v_lock
 * are at higher priorities than all RFS locks.
 *
 * rf_admin_lock protects rf_sys and recovery-level data structures.
 *
 * rf_vfs_lock protects the linked list of rfs_vfs structures on the client,
 * and the mutable members of each structure.
 *
 * rf_resource_lock protects the linked lists of rf_resource and sr_mount
 * structures on the server, and the mutable contents of each structure.
 *
 * rf_comm_lock protects most mutable communications data structures.  These
 * include the sndd, rcvd, rd_user and gdp tables, and associated free lists
 * and counters, and the volatile contents of each structure, except for some
 * in the send descriptor.  We use a single lock because the data structures
 * are accessed randomly, sad to say.
 *
 * Not shown is the sndd sd_rw_lock, which has a priority just less than
 * rf_comm_lock.  See rf_comm.h.
 *
 * rf_disp_lock protects data structures used in dispatching arriving
 * messages and those accessed at streams level.  These include rfsr_msgs,
 * rfsr_idle, rfsr_nidle, rfsr_active, rfsr_nactive, rfsr_nservers,
 * rfsr_freelinks, rfsr_linkpool, rf_daemon_flag, rfd_strayq, rfa_workq,
 * rf_sync_lock, and some fields in the receive descriptor and gdp structure.
 * See rf_comm.h.
 */
extern kmutex_t	rf_admin_lock;
extern kmutex_t	rfcl_findsndd_mon;	/* blocking monitor for sndd matches */
extern kmutex_t	rf_vfs_lock;
extern kmutex_t	rf_resource_lock;
extern kmutex_t	rf_comm_lock;
extern kmutex_t	rf_disp_lock;

/* Protected by rf_admin_lock. */
extern kcondvar_t	rf_recovery_cv;
extern kcondvar_t	rf_state_cv;
extern kcondvar_t	rf_udaemon_cv;

/* Protected by rf_resource_lock. */
extern kcondvar_t	srmck_cv;

/* Protected by rf_comm_lock. */
extern kcondvar_t	reserved_rd_cv;

/* Protected by rf_disp_lock. */
extern kcondvar_t	rfsr_disp_cv;
extern kcondvar_t	rf_tmo_cv;

extern int rfs_type;

extern rf_vfs_t *findrfvfs();
extern int	rf_vp_preSVR4();

#endif

#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_FS_RF_VFS_H */
