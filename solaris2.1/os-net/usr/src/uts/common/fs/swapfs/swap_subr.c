/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ident	"@(#)swap_subr.c	1.6	92/07/14 SMI"

#include <sys/types.h>
#include <sys/param.h>
#include <sys/systm.h>
#include <sys/errno.h>
#include <sys/kmem.h>
#include <sys/vnode.h>

#include <vm/seg.h>
#include <sys/fs/swapnode.h>
#include <fs/fs_subr.h>

int swapfs_debug;

/*
 * swapfsvp is the global swapfs vnode.  This is used to for vnode operations
 * for swapfs
 */
struct vnode *swapfsvp = NULL;

struct vnode *
makeswapvp()
{
	struct swapnode *mp;
	struct vnode *vp;

	SWAPFS_PRINT(SWAP_SUBR, "makememvp\n", 0, 0, 0, 0, 0);

	mp = kmem_zalloc(sizeof (*mp), KM_SLEEP);
	vp = SWAPTOVP(mp);
	vp->v_op = &swap_vnodeops;
	vp->v_count = 1;
	vp->v_type = VREG;
	vp->v_flag |= VISSWAP;
	vp->v_data = (caddr_t) mp;
	swapfsvp = vp;
	return (vp);
}

swapinit()
{
	SWAPFS_PRINT(SWAP_SUBR, "swapinit\n", 0, 0, 0, 0, 0);
}
