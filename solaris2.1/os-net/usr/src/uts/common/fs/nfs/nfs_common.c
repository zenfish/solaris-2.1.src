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

#pragma ident	"@(#)nfs_common.c	1.17	92/08/14 SMI"	/* SVr4.0 1.7 */

/*	nfs_common.c 1.4 88/09/19 SMI	*/

#include <sys/errno.h>
#include <sys/param.h>
#include <sys/types.h>
#include <sys/user.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/vfs.h>
#include <sys/vnode.h>
#include <rpc/types.h>
#include <nfs/nfs.h>
#include <nfs/nfssys.h>
#include <sys/mode.h>
#include <sys/cmn_err.h>

#ifndef BUILD_STATIC

/*
 * This is the loadable module wrapper.
 */
#include <sys/systm.h>
#include <sys/modctl.h>
#include "sys/syscall.h"
#include "sys/ddi.h"

extern struct vfsops nfs_vfsops;

extern int	nfssys(register struct nfssysa *, rval_t *); /* system call */
extern int	nfsinit(struct vfssw *, int);
extern int	nfs_srvinit();
extern int	nfs_clntinit();

static struct sysent nfssysent = {
	2,
	0,
	nfssys
};

/*
 * Module linkage information for the kernel.
 */
extern struct mod_ops mod_syscallops;

static struct modlsys modlsys = {
	&mod_syscallops,
	"nfssyscall, server and client",
	&nfssysent
};

static struct vfssw vfw = {
	"nfs",
	nfsinit,
	&nfs_vfsops,
	0
};
extern struct mod_ops mod_fsops;

static struct modlfs modlfs = {
	&mod_fsops,
	"network filesystem",
	&vfw
};

static struct modlinkage modlinkage = {
	MODREV_1, (void *)&modlsys, (void *)&modlfs, NULL
};

/*
 * can't unload for now.  You'd have to kill
 * the asyncd and biod and that might not
 * be safe to do.
 */
int module_keepcnt = 1;

/*
 * specfs - for getfsname only??
 *
 * misc/nfs_dlboot - when booting
 * diskless, nfs_dlboot will be brought in
 * while I/O is still possible.
 */
#ifndef lint
static char _depends_on[] = "fs/specfs misc/nfs_dlboot";
#endif lint

_init()
{
	int status;

	if ((status = nfs_srvinit()) != 0) {
		cmn_err(CE_WARN, "_init: nfs_srvinit failed\n");
		return (status);
	}
	if ((status = nfs_clntinit()) != 0) {
		cmn_err(CE_WARN, "_init: nfs_clntinit failed\n");
		return (status);
	}

	return (mod_install(&modlinkage));
}

_info(modinfop)
	struct modinfo *modinfop;
{
	return (mod_info(&modlinkage, modinfop));
}

#endif BUILD_STATIC

/*
 * General utilities
 */

/*
 * Returns the prefered transfer size in bytes based on
 * what network interfaces are available.
 */
nfstsize()
{
#ifdef	SYSV
	/*
	 *	Unfortunately, the networking architecture in System V doesn't
	 *	allow us to ask this question of the network interfaces.
	 */
	return (NFS_MAXDATA);
#else
	register struct ifnet *ifp;

	for (ifp = ifnet; ifp; ifp = ifp->if_next) {
		if (ifp->if_name[0] == 'e' && ifp->if_name[1] == 'c') {
			return (ECTSIZE);
		}
	}
	return (IETSIZE);
#endif
}

/*
 * Utilities used by both client and server.
 */

void
vattr_to_nattr(vap, na)
	register struct vattr *vap;
	register struct nfsfattr *na;
{

	na->na_type = (enum nfsftype)vap->va_type;

	if (vap->va_mode == (unsigned short) -1)
		na->na_mode = (unsigned long) -1;
	else
		na->na_mode = VTTOIF(vap->va_type) | vap->va_mode;

	if (vap->va_uid == (unsigned short) -1)
		na->na_uid = (unsigned long) -1;
	else
		na->na_uid = vap->va_uid;

	if (vap->va_gid == (unsigned short) -1)
		na->na_gid = (unsigned long) -1;
	else
		na->na_gid = vap->va_gid;

	na->na_fsid = vap->va_fsid;
	na->na_nodeid = vap->va_nodeid;
	na->na_nlink = vap->va_nlink;
	na->na_size = vap->va_size;
	na->na_atime.tv_sec  = vap->va_atime.tv_sec;
	na->na_atime.tv_usec = vap->va_atime.tv_nsec/1000;
	na->na_mtime.tv_sec  = vap->va_mtime.tv_sec;
	na->na_mtime.tv_usec = vap->va_mtime.tv_nsec/1000;
	na->na_ctime.tv_sec  = vap->va_ctime.tv_sec;
	na->na_ctime.tv_usec = vap->va_ctime.tv_nsec/1000;

	/*
	 * If the dev_t will fit into 16 bits then compress
	 * it, otherwise leave it alone. See comments in
	 * nfs_client.c.
	 */
	if (getminor(vap->va_rdev) <= 255 && getmajor(vap->va_rdev) <= 255)
		na->na_rdev = cmpdev(vap->va_rdev);
	else    na->na_rdev = vap->va_rdev;

	na->na_blocks = vap->va_nblocks;
	na->na_blocksize = vap->va_blksize;

	/*
	 * This bit of ugliness is a *TEMPORARY* hack to preserve the
	 * over-the-wire protocols for named-pipe vnodes.  It remaps the
	 * VFIFO type to the special over-the-wire type. (see note in nfs.h)
	 *
	 * BUYER BEWARE:
	 *  If you are porting the NFS to a non-Sun server, you probably
	 *  don't want to include the following block of code.  The
	 *  over-the-wire special file types will be changing with the
	 *  NFS Protocol Revision.
	 */
	if (vap->va_type == VFIFO)
		NA_SETFIFO(na);
}
