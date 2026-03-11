/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ident	"@(#)swap_vfsops.c	1.7	92/08/27 SMI"

#include "sys/types.h"
#include "sys/param.h"
#include "sys/systm.h"
#include "sys/debug.h"
#include "sys/errno.h"
#include "sys/kmem.h"
#include "sys/inline.h"
#include "sys/file.h"
#include "sys/proc.h"
#include "sys/stat.h"
#include "sys/statvfs.h"
#include "sys/sysmacros.h"
#include "sys/var.h"
#include "sys/vfs.h"
#include "sys/vnode.h"
#include "sys/mode.h"
#include "sys/signal.h"
#include "sys/user.h"
#include "sys/uio.h"
#include "sys/cred.h"
#include "sys/fs/swapnode.h"
#include "sys/cmn_err.h"
#include "fs/fs_subr.h"
#include "vm/page.h"

/*
 * Define the routines in this file.
 */
int 	swap_swapvp();

/*
 * Define the vfs operations vector.
 */
struct vfsops swap_vfsops = {
	fs_nosys,	/* mount */
	fs_nosys,	/* unmount */
	fs_nosys, 	/* root */
	fs_nosys,	/* statvfs */
	fs_nosys, 	/* sync */
	fs_nosys,    	/* vget */
	fs_nosys,    	/* mountroot */
	swap_swapvp  	/* swapvp */
};

/*
 * swapfs_minfree is the amount of physical memory (actually remaining
 * availrmem) that we want to keep free for the rest of the system.  This
 * means that swapfs can only grow to availrmem - swapfs_minfree.  This
 * can be set as just constant value or a certain percentage of installed
 * physical swapory. We set this lower than we'd like here. We'll bump
 * it up to a safer value (swapfs_desfree) when (if) we add physical swap
 * devices in swapadd()
 */

int swapfs_desfree = btopr(7 * 512 * 1024); /* 3-1/2Mb */
int swapfs_minfree = btopr(2 * 1024 * 1024); /* 2Mb */

/*
 * swapfs_switch is the control for usage of swapfs.
 * If it's set at startup, the size of the swapfs vnode is set to 0
 * and the system will never use swapfs.
 */
int swapfs_switch = 0;

/* ARGSUSED */
int
swap_swapvp(vfsp, vpp, name)
	struct vfs *vfsp;
	struct vnode **vpp;
	char *name;
{
	extern struct vnode *makeswapvp();
	struct vattr vattr;

	SWAPFS_PRINT(SWAP_VFSOPS, "swap_swapvp: name %s\n", name, 0, 0, 0, 0);

	*vpp = makeswapvp();

	/*
	 * The size of the swapfs vnode is set to be the maximum usable limit
	 * possible, i.e.
	 *	physmem - swapfs_minfree
	 *
	 * If the patchable switch swapfs_switch is set, set the vnode size
	 * to 0.  This is how we control the usage of swapfs at startup.
	 */
	swapfs_minfree = MAX(swapfs_minfree, physmem >> 3);
	if (swapfs_switch) {
		vattr.va_size = 0;
	} else if (swapfs_minfree > physmem) {
		cmn_err(CE_WARN,
"swap_swapvp: swapfs disabled, value of swapfs_minfree (%d) is >physmem (%d)\n",
		    swapfs_minfree, physmem);
		vattr.va_size = 0;
	} else {
		vattr.va_size = ptob((u_int)physmem - swapfs_minfree);
	}
	SWAPFS_PRINT(SWAP_VFSOPS, "swap_swapvp: set size to %d\n",
	    vattr.va_size, 0, 0, 0, 0);
	vattr.va_mask = AT_SIZE;
	(void) VOP_SETATTR(*vpp, &vattr, 0, CRED());
	strcpy(name, "swapfs");
	return (0);
}
