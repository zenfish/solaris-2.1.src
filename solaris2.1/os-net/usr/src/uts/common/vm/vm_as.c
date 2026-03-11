/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*
 * +++++++++++++++++++++++++++++++++++++++++++++++++++++++++
 * 		PROPRIETARY NOTICE (Combined)
 *
 * This source code is unpublished proprietary information
 * constituting, or derived under license from AT&T's UNIX(r) System V.
 * In addition, portions of such source code were derived from Berkeley
 * 4.3 BSD under license from the Regents of the University of
 * California.
 *
 *
 *
 * 		Copyright Notice
 *
 * Notice of copyright on this source code product does not indicate
 * publication.
 *
 * 	(c) 1986, 1987, 1988, 1989, 1990  Sun Microsystems, Inc
 * 	(c) 1983, 1984, 1985, 1986, 1987, 1988, 1989  AT&T.
 *		All rights reserved.
 *
 */

#ident	"@(#)vm_as.c	1.55	92/07/14 SMI"
/*	From:	SVr4.0	"kernel:vm/vm_as.c	1.28"		*/

/*
 * VM - address spaces.
 */

#include <sys/types.h>
#include <sys/t_lock.h>
#include <sys/param.h>
#include <sys/errno.h>
#include <sys/systm.h>
#include <sys/mman.h>
#include <sys/sysmacros.h>
#include <sys/debug.h>
#include <sys/cpuvar.h>
#include <sys/sysinfo.h>
#include <sys/kmem.h>
#include <sys/inline.h>
#include <sys/user.h>
#include <sys/cmn_err.h>

#include <vm/hat.h>
#include <vm/as.h>
#include <vm/seg.h>
#include <vm/seg_vn.h>
#include <vm/seg_kmem.h>

extern int	valid_va_range();

/*
 * Variables for maintaining the free list of address space structures.
 */
STATIC struct as *as_freelist;
STATIC int as_freeincr = 8;

/*
 * Lock (mutex) to protect free list of address space structures.
 */
extern kmutex_t as_kmemlock;

/*
 * Find a segment containing addr.  as->a_seglast is used as a
 * cache to remember the last segment hit we had here.  We
 * first check to see if seglast is another hit, and if not we
 * determine whether to start from the head of the segment list
 * (as->a_segs) or from seglast and in which direction to search.
 */
struct seg *
as_segat(as, addr)
	register struct as *as;
	register caddr_t addr;
{
	register struct seg *seg, *sseg;
	register struct seg *start_seg;
	register forward;

	ASSERT(AS_READ_HELD(as, &as->a_lock));

	if (as->a_segs == NULL)		/* address space has no segments */
		return (NULL);

	start_seg = as->a_seglast;
	if (start_seg == NULL)
		start_seg = as->a_segs;

	seg = start_seg;
	forward = 0;
	if (seg->s_base <= addr) {
		if (addr < (seg->s_base + seg->s_size))
			return (seg);	/* seglast contained addr */
		sseg = as->a_segs->s_prev;
		if ((addr - seg->s_base) >
		    ((sseg->s_base + sseg->s_size) - addr)) {
			seg = sseg;
			sseg = start_seg;
		} else {
			seg = start_seg->s_next;
			sseg = as->a_segs;
			forward++;
		}
	} else {
		if ((addr - as->a_segs->s_base) > (seg->s_base - addr)) {
			seg = seg->s_prev;
			sseg = as->a_segs->s_prev;
		} else {
			sseg = seg;
			seg = as->a_segs;
			forward++;
		}
	}
	do {
		if (seg->s_base <= addr &&
		    addr < (seg->s_base + seg->s_size)) {
			as->a_seglast = seg;
			return (seg);
		}
		if (forward) {
			seg = seg->s_next;
			if (seg->s_base > addr)
				break;
		} else {
			seg = seg->s_prev;
			if (addr > (seg->s_base + seg->s_size))
				break;
		}
	} while (seg != sseg);
	return (NULL);
}

/*
 * Serialize all searches for holes in an address space to
 * prevent two or more threads from allocating the same virtual
 * address range.  The address space must not be "read/write"
 * locked by the caller since we may block.
 */
void
as_rangelock(as)
	register struct as *as;
{
	mutex_enter(&as->a_contents);
	while (as->a_claimgap)
		cv_wait(&as->a_cv, &as->a_contents);
	as->a_claimgap = 1;
	mutex_exit(&as->a_contents);
}

/*
 * Release hold on "claimgap" and signal any other blocked threads.
 */
void
as_rangeunlock(as)
	register struct as *as;
{
	mutex_enter(&as->a_contents);
	as->a_claimgap = 0;
	cv_broadcast(&as->a_cv);
	mutex_exit(&as->a_contents);
}

/*
 * Wait for virtual addresses to become available in the specified
 * address space.  "a_claimgap" must be held by the caller and it is
 * re-acquired before returning to the caller.
 */
void
as_rangewait(as, cvp)
	struct as *as;
	kcondvar_t *cvp;
{
	ASSERT(as->a_claimgap);

	mutex_enter(&as->a_contents);
	as->a_claimgap = 0;
	cv_broadcast(&as->a_cv);
	cv_wait(cvp, &as->a_contents);
	while (as->a_claimgap)
		cv_wait(&as->a_cv, &as->a_contents);
	as->a_claimgap = 1;
	mutex_exit(&as->a_contents);
}

/*
 * Wakeup all waiting threads.
 */
void
as_rangebroadcast(as, cvp)
	struct as *as;
	kcondvar_t *cvp;
{
	mutex_enter(&as->a_contents);
	cv_broadcast(cvp);
	mutex_exit(&as->a_contents);
}

/*
 * Allocate and initialize an address space data structure.
 * We call hat_alloc to allow any machine dependent
 * information in the hat structure to be initialized.
 */
struct as *
as_alloc()
{
	register struct as *as;

	mutex_enter(&as_kmemlock);
	as = (struct as *)kmem_fast_alloc((caddr_t *)&as_freelist,
	    sizeof (*as_freelist), as_freeincr, KM_SLEEP);
	mutex_exit(&as_kmemlock);
	struct_zero((caddr_t)as, sizeof (*as));

	/*
	 * Initialize locks in the address space data structure.
	 */
	rw_init(&as->a_lock, "as rwlock", RW_DEFAULT, DEFAULT_WT);
	mutex_init(&as->a_contents, "as contents lock",
					MUTEX_DEFAULT, DEFAULT_WT);
	hat_alloc(as, NULL);	/* create hat for default system mmu */
	return (as);
}

/*
 * Free an address space data structure.
 * Need to free the hat first and then
 * all the segments on this as and finally
 * the space for the as struct itself.
 */
void
as_free(as)
	register struct as *as;
{

	AS_LOCK_ENTER(as, &as->a_lock, RW_WRITER);
	hat_free(NULL, as);
	while (as->a_segs != NULL)
		seg_unmap(as->a_segs);

	AS_LOCK_EXIT(as, &as->a_lock);
	AS_LOCK_DESTROY(as, &as->a_lock);
	mutex_enter(&as_kmemlock);
	kmem_fast_free((caddr_t *)&as_freelist, (caddr_t)as);
	mutex_exit(&as_kmemlock);
}

struct as *
as_dup(as)
	register struct as *as;
{
	register struct as *newas;
	register struct seg *seg, *sseg, *newseg;
	register int error;

	AS_LOCK_ENTER(as, &as->a_lock, RW_READER);
	newas = as_alloc();
	sseg = seg = as->a_segs;

	if (seg != NULL) {
		do {
			newseg = seg_alloc(newas, seg->s_base, seg->s_size);
			if (newseg == NULL) {
				AS_LOCK_EXIT(as, &as->a_lock);
				as_free(newas);
				return (NULL);
			}
			if (SEGOP_DUP(seg, newseg) != 0) {
				/*
				 * We call seg_free() on the new seg
				 * because the segment is not set up
				 * completely; i.e. it has no ops.
				 */
				AS_LOCK_EXIT(as, &as->a_lock);
				seg_free(newseg);
				as_free(newas);
				return (NULL);
			}
			newas->a_size += seg->s_size;
			seg = seg->s_next;
		} while (seg != sseg);
	}

	error = hat_dup(as, newas);
	AS_LOCK_EXIT(as, &as->a_lock);
	if (error != 0) {
		as_free(newas);
		return (NULL);
	}
	return (newas);
}

/*
 * Add a new segment to the address space, sorting
 * it into the proper place in the linked list.
 */
int
as_addseg(as, newseg)
	register struct as *as;
	register struct seg *newseg;
{
	register struct seg *seg;
	register caddr_t base;
	register caddr_t eaddr;

	seg = as->a_segs;
	if (as->a_seglast == NULL)
		as->a_seglast = seg;

	if (seg == NULL) {
		newseg->s_next = newseg->s_prev = newseg;
		as->a_segs = newseg;
	} else {
		struct seg *sseg;

		/*
		 * Figure out where to add the segment to keep list sorted
		 * by initializing start and stop segments for the search.
		 */
		base = newseg->s_base;
		eaddr = base + newseg->s_size;

		seg = as->a_seglast;
		if (seg->s_base + seg->s_size <= base)
			sseg = as->a_segs;
		else {
			sseg = seg;
			seg = as->a_segs;
		}

		do {
			if (base < seg->s_base) {
				if (eaddr > seg->s_base)
					return (-1);
				break;
			}
			if (base < seg->s_base + seg->s_size)
				return (-1);
			seg = seg->s_next;
		} while (seg != sseg);

		newseg->s_next = seg;
		newseg->s_prev = seg->s_prev;
		seg->s_prev = newseg;
		newseg->s_prev->s_next = newseg;

		if (base < as->a_segs->s_base)
			as->a_segs = newseg;		/* newseg is at front */
	}
	as->a_seglast = newseg;				/* update seg hint */
	return (0);
}

/*
 * Handle a ``fault'' at addr for size bytes.
 */
faultcode_t
as_fault(hat, as, addr, size, type, rw)
	struct hat *hat;
	struct as *as;
	caddr_t addr;
	u_int size;
	enum fault_type type;
	enum seg_rw rw;
{
	register struct seg *seg;
	register caddr_t raddr;			/* rounded down addr */
	register u_int rsize;			/* rounded up size */
	register u_int ssize;
	register faultcode_t res = 0;
	register caddr_t addrsav;
	struct seg *segsav;

	switch (type) {

	case F_SOFTLOCK:
		CPU_STAT_ADD_K(CPU, cpu_vminfo.softlock, 1);
		break;

	case F_PROT:
		CPU_STAT_ADD_K(CPU, cpu_vminfo.prot_fault, 1);
		break;

	case F_INVAL:
		CPU_STAT_ADD_K(CPU, cpu_vminfo.as_fault, 1);
		break;
	}

	raddr = (caddr_t)((u_int)addr & PAGEMASK);
	rsize = (((u_int)(addr + size) + PAGEOFFSET) & PAGEMASK) - (u_int)raddr;

	AS_LOCK_ENTER(as, &as->a_lock, RW_READER);
	seg = as_segat(as, raddr);
	if (seg == NULL) {
		AS_LOCK_EXIT(as, &as->a_lock);
		return (FC_NOMAP);
	}

	addrsav = raddr;
	segsav = seg;

	for (; rsize != 0; rsize -= ssize, raddr += ssize) {
		if (raddr >= seg->s_base + seg->s_size) {
			seg = seg->s_next;	/* goto next seg */
			if (raddr != seg->s_base) {
				res = FC_NOMAP;
				break;
			}
		}
		if (raddr + rsize > seg->s_base + seg->s_size)
			ssize = seg->s_base + seg->s_size - raddr;
		else
			ssize = rsize;
		res = SEGOP_FAULT(hat, seg, raddr, ssize, type, rw);
		if (res != 0)
			break;
	}

	/*
	 * If we were SOFTLOCKing and encountered a failure,
	 * we must SOFTUNLOCK the range we already did. (Maybe we
	 * should just panic if we are SOFTLOCKing or even SOFTUNLOCKing
	 * right here...)
	 */
	if (res != 0 && type == F_SOFTLOCK) {
		for (seg = segsav; addrsav < raddr; addrsav += ssize) {
			if (addrsav >= seg->s_base + seg->s_size)
				seg = seg->s_next;	/* goto next seg */
			/*
			 * Now call the fault routine again to perform the
			 * unlock using S_OTHER instead of the rw variable
			 * since we never got a chance to touch the pages.
			 */
			if (raddr > seg->s_base + seg->s_size)
				ssize = seg->s_base + seg->s_size - addrsav;
			else
				ssize = raddr - addrsav;
			(void) SEGOP_FAULT(hat, seg, addrsav, ssize,
			    F_SOFTUNLOCK, S_OTHER);
		}
	}
	AS_LOCK_EXIT(as, &as->a_lock);
	return (res);
}

/*
 * Asynchronous ``fault'' at addr for size bytes.
 */
faultcode_t
as_faulta(as, addr, size)
	struct as *as;
	caddr_t addr;
	u_int size;
{
	register struct seg *seg;
	register caddr_t raddr;			/* rounded down addr */
	register u_int rsize;			/* rounded up size */
	register faultcode_t res = 0;

	raddr = (caddr_t)((u_int)addr & PAGEMASK);
	rsize = (((u_int)(addr + size) + PAGEOFFSET) & PAGEMASK) - (u_int)raddr;

	AS_LOCK_ENTER(as, &as->a_lock, RW_READER);
	seg = as_segat(as, raddr);
	if (seg == NULL) {
		AS_LOCK_EXIT(as, &as->a_lock);
		return (FC_NOMAP);
	}

	for (; rsize != 0; rsize -= PAGESIZE, raddr += PAGESIZE) {
		if (raddr >= seg->s_base + seg->s_size) {
			seg = seg->s_next;	/* goto next seg */
			if (raddr != seg->s_base) {
				res = FC_NOMAP;
				break;
			}
		}
		res = SEGOP_FAULTA(seg, raddr);
		if (res != 0)
			break;
	}
	AS_LOCK_EXIT(as, &as->a_lock);
	return (res);
}

/*
 * Set the virtual mapping for the interval from [addr : addr + size]
 * in address space `as' to have the specified protection.
 * It is ok for the range to cross over several segments,
 * as long as they are contiguous.
 */
int
as_setprot(as, addr, size, prot)
	struct as *as;
	caddr_t addr;
	u_int size;
	u_int prot;
{
	register struct seg *seg;
	register u_int ssize;
	register caddr_t raddr;			/* rounded down addr */
	register u_int rsize;			/* rounded up size */
	register int error = 0;

	raddr = (caddr_t)((u_int)addr & PAGEMASK);
	rsize = (((u_int)(addr + size) + PAGEOFFSET) & PAGEMASK) - (u_int)raddr;

	if (raddr + rsize < raddr)		/* check for wraparound */
		return (ENOMEM);

	AS_LOCK_ENTER(as, &as->a_lock, RW_READER);
	seg = as_segat(as, raddr);
	if (seg == NULL) {
		AS_LOCK_EXIT(as, &as->a_lock);
		return (ENOMEM);
	}

	for (; rsize != 0; rsize -= ssize, raddr += ssize) {
		if (raddr >= seg->s_base + seg->s_size) {
			seg = seg->s_next;	/* goto next seg */
			if (raddr != seg->s_base) {
				error = ENOMEM;
				break;
			}
		}
		if ((raddr + rsize) > (seg->s_base + seg->s_size))
			ssize = seg->s_base + seg->s_size - raddr;
		else
			ssize = rsize;
		error = SEGOP_SETPROT(seg, raddr, ssize, prot);
		if (error != 0)
			break;
	}
	AS_LOCK_EXIT(as, &as->a_lock);
	return (error);
}

/*
 * Check to make sure that the interval from [addr : addr + size]
 * in address space `as' has at least the specified protection.
 * It is ok for the range to cross over several segments, as long
 * as they are contiguous.
 */
int
as_checkprot(as, addr, size, prot)
	struct as *as;
	caddr_t addr;
	u_int size;
	u_int prot;
{
	register struct seg *seg;
	register u_int ssize;
	register caddr_t raddr;			/* rounded down addr */
	register u_int rsize;			/* rounded up size */
	register int error = 0;

	raddr = (caddr_t)((u_int)addr & PAGEMASK);
	rsize = (((u_int)(addr + size) + PAGEOFFSET) & PAGEMASK) - (u_int)raddr;

	if (raddr + rsize < raddr)		/* check for wraparound */
		return (ENOMEM);

	AS_LOCK_ENTER(as, &as->a_lock, RW_READER);
	seg = as_segat(as, raddr);
	if (seg == NULL) {
		AS_LOCK_EXIT(as, &as->a_lock);
		return (ENOMEM);
	}

	for (; rsize != 0; rsize -= ssize, raddr += ssize) {
		if (raddr >= seg->s_base + seg->s_size) {
			seg = seg->s_next;	/* goto next seg */
			if (raddr != seg->s_base) {
				error = ENOMEM;
				break;
			}
		}
		if ((raddr + rsize) > (seg->s_base + seg->s_size))
			ssize = seg->s_base + seg->s_size - raddr;
		else
			ssize = rsize;

		error = SEGOP_CHECKPROT(seg, raddr, ssize, prot);
		if (error != 0)
			break;
	}
	AS_LOCK_EXIT(as, &as->a_lock);
	return (error);
}

int
as_unmap(as, addr, size)
	register struct as *as;
	caddr_t addr;
	u_int size;
{
	register struct seg *seg, *seg_next;
	register caddr_t raddr, eaddr;
	register u_int ssize;
	caddr_t obase;

	raddr = (caddr_t)((u_int)addr & PAGEMASK);
	eaddr = (caddr_t)(((u_int)(addr + size) + PAGEOFFSET) & PAGEMASK);

	AS_LOCK_ENTER(as, &as->a_lock, RW_WRITER);
	seg = as->a_segs;
	if (seg != NULL) {
		for (; raddr < eaddr; seg = seg_next) {
			/*
			 * Save next segment pointer since seg can be
			 * destroyed during the segment unmap operation.
			 * We also have to save the old base below.
			 */
			seg_next = seg->s_next;

			if (raddr >= seg->s_base + seg->s_size) {
				if (seg->s_base >= seg_next->s_base)
					break;		/* looked at all segs */
				continue;		/* not there yet */
			}

			if (eaddr <= seg->s_base)
				break;			/* all done */

			if (raddr < seg->s_base)
				raddr = seg->s_base;	/* skip to seg start */

			if (eaddr > (seg->s_base + seg->s_size))
				ssize = seg->s_base + seg->s_size - raddr;
			else
				ssize = eaddr - raddr;

			obase = seg->s_base;
			if (SEGOP_UNMAP(seg, raddr, ssize) != 0) {
				AS_LOCK_EXIT(as, &as->a_lock);
				return (-1);
			}

			as->a_size -= ssize;
			raddr += ssize;

			/*
			 * Carefully check to see if we
			 * have looked at all the segments.
			 */
			if (as->a_segs == NULL || obase >= seg_next->s_base)
				break;
		}
	}
	AS_LOCK_EXIT(as, &as->a_lock);
	return (0);
}

int
as_map(as, addr, size, crfp, argsp)
	struct as *as;
	caddr_t addr;
	u_int size;
	int (*crfp)();
	caddr_t argsp;
{
	register struct seg *seg;
	register caddr_t raddr;			/* rounded down addr */
	register u_int rsize;			/* rounded up size */
	int error;

	raddr = (caddr_t)((u_int)addr & PAGEMASK);
	rsize = (((u_int)(addr + size) + PAGEOFFSET) & PAGEMASK) - (u_int)raddr;

	if (raddr + rsize < raddr)		/* check for wraparound */
		return (ENOMEM);

	AS_LOCK_ENTER(as, &as->a_lock, RW_WRITER);
	if (as->a_size + rsize > u.u_rlimit[RLIMIT_VMEM].rlim_cur) {
		AS_LOCK_EXIT(as, &as->a_lock);
		return (ENOMEM);
	}

	seg = seg_alloc(as, addr, size);
	if (seg == NULL) {
		AS_LOCK_EXIT(as, &as->a_lock);
		return (ENOMEM);
	}

	/*
	 * Remember that this was the most recently touched segment.
	 * If the create routine merges this segment into an existing
	 * segment, seg_free will adjust the a_seglast hint.  The
	 * "a_contents" lock is not required to update a_seglast since
	 * the address space is "write" locked.
	 */
	as->a_seglast = seg;
	error = (*crfp)(seg, argsp);

	/*
	 * If some error occurred during the create function, destroy
	 * this segment.  Otherwise, if the address space is locked,
	 * establish memory locks for the new segment.
	 */
	if (error != 0) {
		seg_free(seg);
		AS_LOCK_EXIT(as, &as->a_lock);
	} else {
		/*
		 * Add size now so as_unmap will work if as_ctl fails.
		 */
		as->a_size += rsize;

		mutex_enter(&as->a_contents);
		if (as->a_paglck) {
			mutex_exit(&as->a_contents);
			AS_LOCK_EXIT(as, &as->a_lock);
			error = as_ctl(as, addr, size, MC_LOCK, 0,
			    (caddr_t)NULL, (ulong *)NULL, (size_t)NULL);
			if (error != 0)
				(void) as_unmap(as, addr, size);
		} else {
			mutex_exit(&as->a_contents);
			AS_LOCK_EXIT(as, &as->a_lock);
		}
	}
	return (error);
}

/*
 * Find a hole of at least size minlen within [base, base + len].
 * If flags specifies AH_HI, the hole will have the highest possible address
 * in the range. Otherwise, it will have the lowest possible address.
 * If flags specifies AH_CONTAIN, the hole will contain the address addr.
 * If an adequate hole is found, base and len are set to reflect the part of
 * the hole that is within range, and 0 is returned. Otherwise,
 * -1 is returned.
 * XXX This routine is not correct when base+len overflows caddr_t.
 */
/* VARARGS5 */
int
as_gap(as, minlen, basep, lenp, flags, addr)
	struct as *as;
	register u_int minlen;
	caddr_t *basep;
	u_int *lenp;
	int flags;
	caddr_t addr;
{
	register caddr_t lobound = *basep;
	register caddr_t hibound = lobound + *lenp;
	register struct seg *sseg;
	register struct seg *lseg, *hseg;
	register caddr_t lo, hi;
	register int forward;

	AS_LOCK_ENTER(as, &as->a_lock, RW_READER);
	if ((sseg = as->a_segs) == NULL) {
		if (valid_va_range(basep, lenp, minlen, flags & AH_DIR)) {
			AS_LOCK_EXIT(as, &as->a_lock);
			return (0);
		} else {
			AS_LOCK_EXIT(as, &as->a_lock);
			return (-1);
		}
	}

	/*
	 * Set up to iterate over all the inter-segment holes in the given
	 * direction.  lseg is NULL for the lowest-addressed hole and hseg is
	 * NULL for the highest-addressed hole.  If moving backwards, we reset
	 * sseg to denote the highest-addressed segment.
	 */
	forward = (flags & AH_DIR) == AH_LO;
	if (forward) {
		lseg = NULL;
		hseg = sseg;
	} else {
		sseg = sseg->s_prev;
		hseg = NULL;
		lseg = sseg;
	}
	for (;;) {
		/*
		 * Set lo and hi to the hole's boundaries.  (We should really
		 * use MAXADDR in place of hibound in the expression below,
		 * but can't express it easily; using hibound in its place is
		 * harmless.)
		 */
		lo = (lseg == NULL) ? 0 : lseg->s_base + lseg->s_size;
		hi = (hseg == NULL) ? hibound : hseg->s_base;
		/*
		 * If the iteration has moved past the interval from lobound
		 * to hibound it's pointless to continue.
		 */
		if ((forward && lo > hibound) || (!forward && hi < lobound))
			break;
		else if (lo > hibound || hi < lobound)
			goto cont;
		/*
		 * Candidate hole lies at least partially within the allowable
		 * range.  Restrict it to fall completely within that range,
		 * i.e., to [max(lo, lobound), min(hi, hibound)].
		 */
		if (lo < lobound)
			lo = lobound;
		if (hi > hibound)
			hi = hibound;
		/*
		 * Verify that the candidate hole is big enough and meets
		 * hardware constraints.
		 */
		*basep = lo;
		*lenp = hi - lo;
		if (valid_va_range(basep, lenp, minlen,
		    forward ? AH_LO : AH_HI) &&
		    ((flags & AH_CONTAIN) == 0 ||
		    (*basep <= addr && *basep + *lenp > addr))) {
			AS_LOCK_EXIT(as, &as->a_lock);
			return (0);
		}

	cont:
		/*
		 * Move to the next hole.
		 */
		if (forward) {
			lseg = hseg;
			if (lseg == NULL)
				break;
			hseg = hseg->s_next;
			if (hseg == sseg)
				hseg = NULL;
		} else {
			hseg = lseg;
			if (hseg == NULL)
				break;
			lseg = lseg->s_prev;
			if (lseg == sseg)
				lseg = NULL;
		}
	}
	AS_LOCK_EXIT(as, &as->a_lock);
	return (-1);
}

/*
 * Return the next range within [base, base + len] that is backed
 * with "real memory".  Skip holes and non-seg_vn segments.
 * We're lazy and only return one segment at a time.
 */
int
as_memory(as, basep, lenp)
	struct as *as;
	caddr_t *basep;
	u_int *lenp;
{
	register struct seg *seg, *sseg;
	register caddr_t addr, eaddr;
	caddr_t segend;
	struct seg *cseg = NULL;

	AS_LOCK_ENTER(as, &as->a_lock, RW_READER);
	/* XXX - really want as_segatorabove? */

	mutex_enter(&as->a_contents);
	if (as->a_seglast == NULL)
		as->a_seglast = as->a_segs;
	sseg = seg = as->a_seglast;
	mutex_exit(&as->a_contents);

	addr = *basep;
	eaddr = addr + *lenp;

	if (seg == NULL) {
		AS_LOCK_EXIT(as, &as->a_lock);
		return (EINVAL);
	}

	do {
		if (seg->s_ops != &segvn_ops)
			continue;
		if (seg->s_base <= addr &&
		    addr < (segend = (seg->s_base + seg->s_size))) {
			/* found a containing segment */
			mutex_enter(&as->a_contents);
			as->a_seglast = seg;
			mutex_exit(&as->a_contents);
			*basep = addr;
			if (segend > eaddr)
				*lenp = eaddr - addr;
			else
				*lenp = segend - addr;
			AS_LOCK_EXIT(as, &as->a_lock);
			return (0);
		} else if (seg->s_base > addr) {
			if (cseg == NULL || cseg->s_base > seg->s_base) {
				/*
				 * Save closest seg above the range.
				 * We have to keep scanning because
				 * we started with the hint instead
				 * of the beginning of the list.
				 */
				cseg = seg;
			}
		}
	} while ((seg = seg->s_next) != sseg);

	if (cseg == NULL) {		/* no valid segs within range */
		AS_LOCK_EXIT(as, &as->a_lock);
		return (EINVAL);
	}

	/*
	 * Only found a close segment, see if there's
	 * a valid range we can return.
	 */
	if (cseg->s_base >= eaddr) {	/* closest segment is out of range */
		AS_LOCK_EXIT(as, &as->a_lock);
		return (ENOMEM);
	}

	mutex_enter(&as->a_contents);
	as->a_seglast = cseg;		/* reset hint */
	mutex_exit(&as->a_contents);

	*basep = cseg->s_base;
	if (cseg->s_base + cseg->s_size > eaddr)
		*lenp = eaddr - cseg->s_base;	/* segment contains eaddr */
	else
		*lenp = cseg->s_size;	/* seg is between addr and eaddr */
	AS_LOCK_EXIT(as, &as->a_lock);
	return (0);
}

/*
 * Swap the pages associated with the address space as out to
 * secondary storage, returning the number of bytes actually
 * swapped.
 *
 * The value returned is intended to correlate well with the process's
 * memory requirements.  Its usefulness for this purpose depends on
 * how well the segment-level routines do at returning accurate
 * information.
 */
u_int
as_swapout(as)
	register struct as *as;
{
	register struct seg *seg, *sseg;
	register u_int swpcnt = 0;

	/*
	 * Kernel-only processes have given up their address
	 * spaces.  Of course, we shouldn't be attempting to
	 * swap out such processes in the first place...
	 */
	if (as == NULL)
		return (0);

	AS_LOCK_ENTER(as, &as->a_lock, RW_READER);

	/*
	 * Free all mapping resources associated with the address
	 * space.  The segment-level swapout routines capitalize
	 * on this unmapping by scavanging pages that have become
	 * unmapped here.
	 */
	hat_swapout(as);

	/*
	 * Call the swapout routines of all segments in the address
	 * space to do the actual work, accumulating the amount of
	 * space reclaimed.
	 */
	sseg = seg = as->a_segs;
	if (seg != NULL) {
		do {
			register struct seg_ops *ov = seg->s_ops;

			/*
			 * We have to check to see if the seg has
			 * an ops vector because the seg may have
			 * been in the middle of being set up when
			 * the process was picked for swapout.
			 */
			if ((ov != NULL) && (ov->swapout != NULL))
				swpcnt += SEGOP_SWAPOUT(seg);
		} while ((seg = seg->s_next) != sseg);
	}
	AS_LOCK_EXIT(as, &as->a_lock);
	return (swpcnt);
}

/*
 * Determine whether data from the mappings in interval [addr : addr + size]
 * are in the primary memory (core) cache.
 */
int
as_incore(as, addr, size, vec, sizep)
	struct as *as;
	caddr_t addr;
	u_int size;
	char *vec;
	u_int *sizep;
{
	register struct seg *seg;
	register u_int ssize;
	register caddr_t raddr;		/* rounded down addr */
	register u_int rsize;		/* rounded up size */
	u_int isize;			/* iteration size */
	register int error = 0;		/* result, assume success */

	*sizep = 0;
	raddr = (caddr_t)((u_int)addr & PAGEMASK);
	rsize = ((((u_int)addr + size) + PAGEOFFSET) & PAGEMASK) - (u_int)raddr;

	if (raddr + rsize < raddr)		/* check for wraparound */
		return (ENOMEM);

	AS_LOCK_ENTER(as, &as->a_lock, RW_READER);
	seg = as_segat(as, raddr);
	if (seg == NULL) {
		AS_LOCK_EXIT(as, &as->a_lock);
		return (-1);
	}
	for (; rsize != 0; rsize -= ssize, raddr += ssize) {
		if (raddr >= seg->s_base + seg->s_size) {
			seg = seg->s_next;
			if (raddr != seg->s_base) {
				error = -1;
				break;
			}
		}
		if ((raddr + rsize) > (seg->s_base + seg->s_size))
			ssize = seg->s_base + seg->s_size - raddr;
		else
			ssize = rsize;
		*sizep += isize = SEGOP_INCORE(seg, raddr, ssize, vec);
		if (isize != ssize) {
			error = -1;
			break;
		}
		vec += btoc(ssize);
	}
	AS_LOCK_EXIT(as, &as->a_lock);
	return (error);
}

/*
 * Cache control operations over the interval [addr : addr + size] in
 * address space "as".
 */
int
as_ctl(as, addr, size, func, attr, arg, lock_map, pos)
	struct as *as;
	caddr_t addr;
	u_int size;
	int func;
	int attr;
	caddr_t arg;
	ulong *lock_map;
	size_t pos;
{
	register struct seg *seg;	/* working segment */
	register struct seg *sseg;	/* first segment of address space */
	register caddr_t raddr;		/* rounded down addr */
	register u_int rsize;		/* rounded up size */
	register u_int ssize;		/* size of seg */
	int error;			/* result */

	AS_LOCK_ENTER(as, &as->a_lock, RW_READER);

	/*
	 * If these are address space lock/unlock operations, loop over
	 * all segments in the address space, as appropriate.
	 */
	if (func == MC_LOCKAS) {
		if ((int)arg & MCL_FUTURE) {
			mutex_enter(&as->a_contents);
			as->a_paglck = 1;
			mutex_exit(&as->a_contents);
		}
		if (((int)arg & MCL_CURRENT) == 0) {
			AS_LOCK_EXIT(as, &as->a_lock);
			return (0);
		}

		sseg = seg = as->a_segs;
		if (seg == NULL) {
			AS_LOCK_EXIT(as, &as->a_lock);
			return (0);
		}
		do {
			error = SEGOP_LOCKOP(seg, seg->s_base,
			    seg->s_size, attr, MC_LOCK, lock_map, pos);
			if (error != 0)
				break;
			pos += seg_pages(seg);
		} while ((seg = seg->s_next) != sseg);

		AS_LOCK_EXIT(as, &as->a_lock);
		return (error);
	} else if (func == MC_UNLOCKAS) {
		mutex_enter(&as->a_contents);
		as->a_paglck = 0;
		mutex_exit(&as->a_contents);

		sseg = seg = as->a_segs;
		if (seg == NULL) {
			AS_LOCK_EXIT(as, &as->a_lock);
			return (0);
		}
		do {
			error = SEGOP_LOCKOP(seg, seg->s_base,
			    seg->s_size, attr, MC_UNLOCK, NULL, 0);
			if (error != 0)
				break;
		} while ((seg = seg->s_next) != sseg);

		AS_LOCK_EXIT(as, &as->a_lock);
		return (error);
	}

	/*
	 * Normalize addresses and sizes.
	 */
	raddr = (caddr_t)((u_int)addr & PAGEMASK);
	rsize = (((u_int)(addr + size) + PAGEOFFSET) & PAGEMASK) - (u_int)raddr;

	if (raddr + rsize < raddr) {		/* check for wraparound */
		AS_LOCK_EXIT(as, &as->a_lock);
		return (ENOMEM);
	}

	/*
	 * Get initial segment.
	 */
	if ((seg = as_segat(as, raddr)) == NULL) {
		AS_LOCK_EXIT(as, &as->a_lock);
		return (ENOMEM);
	}

	/*
	 * Loop over all segments.  If a hole in the address range is
	 * discovered, then fail.  For each segment, perform the appropriate
	 * control operation.
	 */
	while (rsize != 0) {

		/*
		 * Make sure there's no hole, calculate the portion
		 * of the next segment to be operated over.
		 */
		if (raddr >= seg->s_base + seg->s_size) {
			seg = seg->s_next;
			if (raddr != seg->s_base) {
				AS_LOCK_EXIT(as, &as->a_lock);
				return (ENOMEM);
			}
		}
		if ((raddr + rsize) > (seg->s_base + seg->s_size))
			ssize = seg->s_base + seg->s_size - raddr;
		else
			ssize = rsize;

		/*
		 * Dispatch on specific function.
		 */
		switch (func) {

		/*
		 * Synchronize cached data from mappings with backing
		 * objects.
		 */
		case MC_SYNC:
			if (error = SEGOP_SYNC(seg, raddr, ssize,
			    attr, (u_int)arg)) {
				AS_LOCK_EXIT(as, &as->a_lock);
				return (error);
			}
			break;

		/*
		 * Lock pages in memory.
		 */
		case MC_LOCK:
			if (error = SEGOP_LOCKOP(seg, raddr, ssize,
			    attr, func, lock_map, pos)) {
				AS_LOCK_EXIT(as, &as->a_lock);
				return (error);
			}
			break;

		/*
		 * Unlock mapped pages.
		 */
		case MC_UNLOCK:
			(void) SEGOP_LOCKOP(seg, raddr, ssize, attr, func,
			    (ulong *)NULL, (size_t)NULL);
			break;

		/*
		 * Store VM advise for mapped pages in segment layer.
		 */
		case MC_ADVISE:
			(void) SEGOP_ADVISE(seg, raddr, ssize, (int)arg);
			break;

		/*
		 * Can't happen.
		 */
		default:
			cmn_err(CE_PANIC, "as_ctl: bad operation %d", func);
			/* NOTREACHED */
		}

		rsize -= ssize;
		raddr += ssize;
	}
	AS_LOCK_EXIT(as, &as->a_lock);
	return (0);
}

u_int
as_getprot(as, addr, naddr)
	struct as *as;
	register caddr_t addr;
	caddr_t *naddr;
{
	register struct seg *seg;
	caddr_t eaddr;
	u_int prot;
	u_int nprot;

	ASSERT(AS_READ_HELD(as, &as->a_lock));

	/*
	 * Get initial segment.
	 */
	seg = as_segat(as, addr);
	ASSERT(seg != NULL);

	eaddr = seg->s_base + seg->s_size;
	SEGOP_GETPROT(seg, addr, 0, &prot);

	while ((addr += PAGESIZE) < eaddr) {
		SEGOP_GETPROT(seg, addr, 0, &nprot);
		if (nprot != prot)
			break;
	}
	*naddr = addr;
	return (prot);
}

/*
 * Special code for exec to move the stack segment from its interim
 * place in the old address to the right place in the new address space.
 */
/*ARGSUSED*/
int
as_exec(oas, ostka, stksz, nas, nstka, hatflag)
	struct as *oas;
	caddr_t ostka;
	int stksz;
	struct as *nas;
	caddr_t nstka;
	u_int hatflag;
{
	struct seg *stkseg;
	register int error;

	AS_LOCK_ENTER(oas, &oas->a_lock, RW_READER);
	stkseg = as_segat(oas, ostka);
	ASSERT(stkseg != NULL);
	ASSERT(stkseg->s_base == ostka && stkseg->s_size == stksz);
	if (oas->a_segs == stkseg)
		oas->a_segs = stkseg->s_next;
	if (oas->a_segs == stkseg)
		oas->a_segs = NULL;
	else {
		stkseg->s_prev->s_next = stkseg->s_next;
		stkseg->s_next->s_prev = stkseg->s_prev;
	}
	if (oas->a_seglast == stkseg)
		oas->a_seglast = oas->a_segs;
	stkseg->s_as = nas;
	stkseg->s_base = nstka;

#ifdef LOCKNEST
	(void) as_addseg(nas, stkseg);
#else
	/*
	 * It's ok to lock the address space we are about to exec to.
	 */
	AS_LOCK_ENTER(nas, &nas->a_lock, RW_WRITER);
	nas->a_size += stkseg->s_size;
	oas->a_size -= stkseg->s_size;
	(void) as_addseg(nas, stkseg);
	AS_LOCK_EXIT(nas, &nas->a_lock);
#endif
	error = hat_exec(oas, ostka, stksz, nas, nstka, hatflag);
	AS_LOCK_EXIT(oas, &oas->a_lock);
	return (error);
}
