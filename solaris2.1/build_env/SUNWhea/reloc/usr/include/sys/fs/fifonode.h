/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ifndef	_SYS_FS_FIFONODE_H
#define	_SYS_FS_FIFONODE_H

#pragma ident	"@(#)fifonode.h	1.12	92/07/14 SMI"	/* SVr4.0 1.15	*/

#ifdef	__cplusplus
extern "C" {
#endif

/*
 * Each FIFOFS object is identified by a struct fifonode/vnode pair.
 */
struct fifonode {
	struct vnode	fn_vnode;	/* represents the fifo/pipe */
	struct vnode	*fn_mate;	/* the other end of a pipe */
	struct vnode	*fn_realvp;	/* node being shadowed by fifo */
	ulong		fn_ino;		/* node id for pipes */
	short		fn_wcnt;	/* number of writers */
	kcondvar_t	fn_wcnt_cv;
	short		fn_rcnt;	/* number of readers */
	kcondvar_t	fn_rcnt_cv;
	short		fn_open;	/* open count of node */
	struct vnode	*fn_unique;	/* new vnode created by CONNLD */
	kcondvar_t	fn_unique_cv;
	ushort		fn_flag;	/* flags as defined below */
	time_t		fn_atime;	/* creation times for pipe */
	time_t		fn_mtime;
	time_t		fn_ctime;
	struct fifonode	*fn_nextp;	/* next link in the linked list */
	struct fifonode	*fn_backp;	/* back link in linked list */
	struct fifolock	*fn_lock;	/* pointer to per fifo lock */
};

struct fifolock {
	int	flk_ref;		/* number of fifonodes using this */
	kmutex_t	flk_lock;
};

/*
 * Valid flags for fifonodes.  The flags FIFOLOCK and FIFOWANT have been
 * replaced by the fn_lock mutex in the fifonode.
 */
#define	ISPIPE		  01	/* fifonode is that of a pipe */
#define	FIFOSEND	  04	/* file descriptor at stream head of pipe */
#define	FIFOPASS	0100	/* CONNLD passed a new vnode in fn_unique */

#ifdef XENIX_MERGE
extern int fifo_rdchk();
#endif /* XENIX_MERGE */

/*
 * Macros to convert a vnode to a fifnode, and vice versa.
 */
#define	VTOF(vp) ((struct fifonode *)((vp)->v_data))
#define	FTOV(fp) (&(fp)->fn_vnode)

#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_FS_FIFONODE_H */
