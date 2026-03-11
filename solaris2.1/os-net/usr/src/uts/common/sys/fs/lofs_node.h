/*
 * Copyright (c) 1989, 1990, 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)lofs_node.h	1.2	92/07/14 SMI"	/* SunOS-4.1.1 */

/*
 * Loop-back file information structure.
 */

#ifndef _SYS_FS_LOFS_NODE_H
#define	_SYS_FS_LOFS_NODE_H

/*
 * The lnode is the "inode" for loop-back files.  It contains
 * all the information necessary to handle loop-back file on the
 * client side.
 */
typedef struct lnode {
	struct lnode	*lo_next;	/* link for hash chain */
	struct vnode	lo_vnode;	/* place holder vnode for file */
	struct vnode	*lo_vp;		/* pointer to real vnode */
	kmutex_t	lo_protect;	/* protects contents of lnode */
} lnode_t;

/*
 * Convert between vnode and lnode
 */
#define	ltov(lp)	(&((lp)->lo_vnode))
#define	vtol(vp)	((struct lnode *)((vp)->v_data))
#define	realvp(vp)	(vtol(vp)->lo_vp)

#endif	/* _SYS_FS_LOFS_NODE_H */
