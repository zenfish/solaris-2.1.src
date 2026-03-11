/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*
 * Copyright (c) 1989 by Sun Microsystems, Inc.
 */

#ident	"@(#)grow.c	1.20	92/07/14 SMI"	/* from SVr4.0 1.35 */

#include "sys/types.h"
#include "sys/bitmasks.h"
#include "sys/param.h"
#include "sys/psw.h"
#include "sys/sysmacros.h"
#include "sys/systm.h"
#include "sys/signal.h"
#include "sys/pcb.h"
#include "sys/user.h"
#include "sys/errno.h"
#include "sys/lock.h"
#include "sys/var.h"
#include "sys/proc.h"
#include "sys/tuneable.h"
#include "sys/debug.h"
#include "sys/cmn_err.h"
#include "sys/cred.h"
#include "sys/vnode.h"
#include "sys/vm.h"
#include "sys/file.h"
#include "sys/mman.h"

#include "vm/hat.h"
#include "vm/as.h"
#include "vm/page.h"
#include "vm/seg.h"
#include "vm/seg_dev.h"
#include "vm/seg_vn.h"

struct brka {
	caddr_t	nva;
};

/* ARGSUSED */
int
brk(uap, rvp)
	struct brka *uap;
	rval_t *rvp;
{
	size_t size;
	register caddr_t nva;			/* current break address */
	register caddr_t ova;			/* current break address */
	register int	change;			/* change in pages */
	register int	error;
	register struct proc *p = ttoproc(curthread);
	register struct as *as = p->p_as;

	mutex_enter(&p->p_lock);
	/*
	 * Serialize brk operations on an address space
	 */
	while (p->p_brkflag & P_BRKLOCK) {
		p->p_brkflag |= P_BRKWANTED;
		cv_wait(&p->p_brkflag_cv, &p->p_lock);
	}
	size = uap->nva - p->p_brkbase;
	nva = (caddr_t)roundup((u_int)(p->p_brkbase + size), PAGESIZE);
	ova = (caddr_t)roundup((u_int)(p->p_brkbase + p->p_brksize), PAGESIZE);

	if (size < 0 || (size > p->p_brksize &&
	    size > u.u_rlimit[RLIMIT_DATA].rlim_cur)) {
		mutex_exit(&p->p_lock);
		return (ENOMEM);
	}
	p->p_brkflag |= P_BRKLOCK;
	mutex_exit(&p->p_lock);

	change = nva - ova;

	if (change > 0) {
		/*
		 * Add new zfod mapping to extend UNIX data segment
		 */
		error = as_map(as, ova, (u_int)change,
				segvn_create, zfod_argsp);
		if (error) {
			mutex_enter(&p->p_lock);
			p->p_brkflag &= ~P_BRKLOCK;
			if (p->p_brkflag & P_BRKWANTED) {
				p->p_brkflag &= ~P_BRKWANTED;
				cv_broadcast(&p->p_brkflag_cv);
			}
			mutex_exit(&p->p_lock);
			return (error);
		}

	} else if (change < 0) {
#ifdef ASYNCIO
		/*
		 * Can't shrink the data space if there are any outstanding
		 * async I/O operations.
		 */
		if (p->p_aiocount) {
			mutex_exit(&p->p_lock);
			return (EINVAL);
		}
#endif /* ASYNCIO */
		/*
		 * Release mapping to shrink UNIX data segment.
		 * NOTE: change is negative.
		 */
		(void) as_unmap(as, ova + change, (u_int)(-change));
	}

	mutex_enter(&p->p_lock);
	p->p_brksize = size;
	p->p_brkflag &= ~P_BRKLOCK;
	if (p->p_brkflag & P_BRKWANTED) {
		p->p_brkflag &= ~P_BRKWANTED;
		cv_broadcast(&p->p_brkflag_cv);
	}
	mutex_exit(&p->p_lock);
	return (0);
}

/*
 * Grow the stack to include the SP.  Return 1 if successful, 0 otherwise.
 * This routine is machine dependent.
 */
int
grow(sp)
	int *sp;
{
	register int	si;
	register int	ssize;
	register struct as *as;
	register struct proc *p = ttoproc(curthread);

	if (sp == 0)
		return (0);

	as = p->p_as;
	ssize = btoc(p->p_stksize);
	si = btoc((u_int)USRSTACK - (u_int)sp) - ssize + SINCR;

	if (si == 0)
		return (1);
	if (si < 0 && -si > ssize)
		si = -ssize;

	if (si > 0) {
		if (ctob(ssize + si) > u.u_rlimit[RLIMIT_STACK].rlim_cur) {
			return (0);
		}
		if (as_map(as, (caddr_t)((caddr_t)USRSTACK - ctob(ssize + si)),
		    (u_int)ctob(si), segvn_create, zfod_argsp) != 0) {
			return (0);
		}
		p->p_stksize += ctob(si);

		/*
		 * Ensure that translations are setup so as to avoid faults
		 * when this virtual address range is accessed by the user
		 * thread.
		 */
		(void) as_fault(as->a_hat, as,
		    (caddr_t)((caddr_t)USRSTACK - ctob(ssize + si)),
		    (u_int)ctob(si), F_INVAL, S_WRITE);
	} else {
		/*
		 * Release mapping to shrink UNIX stack segment
		 */
		(void) as_unmap(as, (caddr_t)((caddr_t)USRSTACK - ctob(ssize)),
			(u_int)ctob(-si));
		p->p_stksize -= ctob(-si);
	}

	return (1);

}

/* ARGSUSED */
int
getpagesize(uap, rvp)
	rval_t *rvp;
{

	rvp->r_val1 = PAGESIZE;
	return (0);
}

struct mmapa {
	caddr_t	addr;
	size_t	len;
	int	prot;
	int	flags;
	int	fd;
	off_t	pos;
};

int
smmap(uap, rvp)
	register struct mmapa *uap;
	rval_t *rvp;
{
	register struct vnode *vp;
	caddr_t addr;
	register size_t len;
	struct as *as = ttoproc(curthread)->p_as;
	struct file *fp;
	u_int prot, maxprot;
	u_int type;
	register u_int flags;
	register int error;
	int old_mmap;

	flags = uap->flags;
	type = flags & MAP_TYPE;

	if ((flags & ~(MAP_SHARED | MAP_PRIVATE | MAP_FIXED | _MAP_NEW |
	    MAP_NORESERVE)) != 0) { /* not implemented, but don't fail here */
		/* | MAP_RENAME */	/* not yet implemented, let user know */
		return (EINVAL);
	}

	if (type != MAP_PRIVATE && type != MAP_SHARED)
		return (EINVAL);

	len = uap->len;
	addr = uap->addr;

	/*
	 * Check for bad lengths and file position.
	 * We let the VOP_MAP routine check for negative lengths
	 * since on some vnode types this might be appropriate.
	 */
	if (uap->len == 0 || (uap->pos & PAGEOFFSET) != 0)
		return (EINVAL);

	if (error = getf(uap->fd, &fp))
		return (error);

	vp = fp->f_vnode;

	maxprot = PROT_ALL;		/* start out allowing all accesses */
	prot = uap->prot | PROT_USER;

	if (type == MAP_SHARED && (fp->f_flag & FWRITE) == 0) {
		/* no write access allowed */
		maxprot &= ~PROT_WRITE;
	}

	/*
	 * XXX - Do we also adjust maxprot based on protections
	 * of the vnode?  E.g. if no execute permission is given
	 * on the vnode for the current user, maxprot probably
	 * should disallow PROT_EXEC also?  This is different
	 * from the write access as this would be a per vnode
	 * test as opposed to a per fd test for writability.
	 */

	/*
	 * Verify that the specified protections are not greater than
	 * the maximum allowable protections.  Also test to make sure
	 * that the file descriptor does allows for read access since
	 * "write only" mappings are hard to do since normally we do
	 * the read from the file before the page can be written.
	 */
	if (((maxprot & prot) != prot) || (fp->f_flag & FREAD) == 0) {
		releasef(fp);
		return (EACCES);
	}

	/*
	 * See if this is an "old mmap call".  If so, remember this
	 * fact and convert the flags value given to mmap to indicate
	 * the specified address in the system call must be used.
	 * _MAP_NEW is turned set by all new uses of mmap.
	 */
	old_mmap = (flags & _MAP_NEW) == 0;
	if (old_mmap)
		flags |= MAP_FIXED;
	flags &= ~_MAP_NEW;

	/*
	 * If the user specified an address, do some simple checks here
	 */
	if ((flags & MAP_FIXED) != 0) {
		/*
		 * Use the user address.  First verify that
		 * the address to be used is page aligned.
		 * Then make some simple bounds checks.
		 */
		if (((int)addr & PAGEOFFSET) != 0) {
			releasef(fp);
			return (EINVAL);
		}
		if (valid_usr_range(addr, len) == 0) {
			releasef(fp);
			return (ENOMEM);
		}
	}

	/*
	 * Ok, now let the vnode map routine do its thing to set things up.
	 */
	if (error = VOP_MAP(vp, (offset_t)uap->pos, as, &addr, len,
	    prot, maxprot, flags, fp->f_cred)) {
		releasef(fp);
		return (error);
	}

	releasef(fp);
	rvp->r_val1 = (int)addr;	/* return starting address */
	return (0);
}

struct munmapa {
	caddr_t	addr;
	size_t	len;
};

/* ARGSUSED */
int
munmap(uap, rvp)
	struct munmapa *uap;
	rval_t *rvp;
{
	register caddr_t addr = uap->addr;
	register size_t len = uap->len;
	register struct proc *p = ttoproc(curthread);

	if (((int)addr & PAGEOFFSET) != 0 || ((int)len <= 0))
		return (EINVAL);

	if (valid_usr_range(addr, len) == 0)
		return (EINVAL);

	if (as_unmap(p->p_as, addr, len) != 0)
		return (EINVAL);

	return (0);
}

struct mprotecta {
	caddr_t	addr;
	size_t	len;
	int	prot;
};

/* ARGSUSED */
int
mprotect(uap, rvp)
	struct mprotecta *uap;
	rval_t *rvp;
{
	register caddr_t addr = uap->addr;
	register size_t len = uap->len;
	register u_int prot = uap->prot | PROT_USER;
	register int error;

	if (((int)addr & PAGEOFFSET) != 0)
		return (EINVAL);

	if (valid_usr_range(addr, len) == 0)
		return (ENOMEM);

	error = as_setprot(ttoproc(curthread)->p_as, addr, len, prot);

	return (error);
}

#define	MC_CACHE	128			/* internal result buffer */
#define	MC_QUANTUM	(MC_CACHE * PAGESIZE)	/* addresses covered in loop */

struct mincorea {
	caddr_t addr;
	size_t	len;
	char	*vec;
};

/* ARGSUSED */
int
mincore(uap, rvp)
	struct mincorea *uap;
	rval_t *rvp;
{
	register caddr_t addr = uap->addr;
	register caddr_t ea;			/* end address of loop */
	register struct as *as;			/* address space */
	u_int rl;				/* inner result length */
	char vec[MC_CACHE];			/* local vector cache */
	register int error;
	size_t	len = uap->len;

	/*
	 * Validate form of address parameters.
	 */
	if (((int)addr & PAGEOFFSET) != 0 || ((int)len <= 0))
		return (EINVAL);

	if (valid_usr_range(addr, len) == 0)
		return (ENOMEM);

	/*
	 * Loop over subranges of interval [addr : addr + len), recovering
	 * results internally and then copying them out to caller.  Subrange
	 * is based on the size of MC_CACHE, defined above.
	 */
	as = ttoproc(curthread)->p_as;
	for (ea = addr + len; addr < ea; addr += MC_QUANTUM) {
		error = as_incore(as, addr,
		    (u_int)MIN(MC_QUANTUM, ea - addr), vec, &rl);
		if (rl != 0) {
			rl = (rl + PAGESIZE - 1) / PAGESIZE;
			if ((error = copyout(vec, uap->vec, rl)) != 0)
				return (EFAULT);
			uap->vec += rl;
		}
		if (error != 0)
			return (ENOMEM);
	}
	return (0);
}
