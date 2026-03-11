/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*
 * +++++++++++++++++++++++++++++++++++++++++++++++++++++++++
 *		PROPRIETARY NOTICE (Combined)
 *
 * This source code is unpublished proprietary information
 * constituting, or derived under license from AT&T's UNIX(r) System V.
 * In addition, portions of such source code were derived from Berkeley
 * 4.3 BSD under license from the Regents of the University of
 * California.
 *
 *
 *
 *		Copyright Notice
 *
 * Notice of copyright on this source code product does not indicate
 * publication.
 *
 *	(c) 1986, 1987, 1988, 1989, 1990  Sun Microsystems, Inc
 *	(c) 1983, 1984, 1985, 1986, 1987, 1988, 1989  AT&T.
 *		All rights reserved.
 *
 */

#ifndef	_VM_AS_H
#define	_VM_AS_H

#pragma ident	"@(#)as.h	1.41	92/07/14 SMI"
/*	From: SVr4.0 "kernel:vm/as.h	1.11"			*/

#include <vm/seg.h>
#include <vm/faultcode.h>
#include <vm/hat.h>

#ifdef	__cplusplus
extern "C" {
#endif

/*
 * VM - Address spaces.
 */

/*
 * Each address space consists of a list of sorted segments
 * and machine dependent address translation information.
 *
 * All the hard work is in the segment drivers and the
 * hardware address translation code.
 *
 * The address space lock (a_lock) is a long term lock which serializes
 * access to certain operations (as_map, as_unmap) and protects the
 * underlying generic segment data (seg.h) along with some fields in the
 * address space structure as shown below:
 *
 *	address space structure 	segment structure
 *
 *	a_segs				s_base
 *	a_size				s_size
 *					s_as
 *					s_next
 *					s_prev
 *					s_ops
 *					s_data
 *
 * The address space contents lock (a_contents) is a short term
 * lock that protects most of the data in the address space structure.
 * This lock is always acquired after the "a_lock" in all situations
 * except while dealing with a_claimgap to avoid deadlocks.
 *
 * The following fields are protected by this lock:
 *
 *	a_paglck
 *	a_claimgap
 *	a_seglast
 *
 * The address space lock (a_lock) is always held prior to any segment
 * operation.  Some segment drivers use the address space lock to protect
 * some or all of their segment private data, provided the version of
 * "a_lock" (read vs. write) is consistent with the use of the data.
 *
 * The remaining fields (a_vbits, a_hat, a_hrm, and a_rss) are
 * protected by the hat layer.
 */
struct as {
	kmutex_t a_contents;	/* protect certain fields in the structure */
	u_char	a_paglck: 1;	/* lock mappings into address space */
	u_char	a_claimgap: 1;	/* serialize access to ranges from as_gap */
	u_char	: 6;
	u_char	a_vbits;	/* a_vbits, a_hat, a_rss, and a_hrm */
	kcondvar_t a_cv;		/* used by as_rangelock */
	struct	hat *a_hat;	/* are protected by the hat_mutex */
	struct	hrmstat *a_hrm; /* ref and mod bits */
	int	a_rss;		/* pages used by this address space */
	struct	seg *a_seglast;	/* last segment hit on the address space */
	krwlock_t a_lock;	/* protects a_segs, a_size, serializes access */
	struct	seg *a_segs;	/* segments in this address space */
	size_t	a_size;		/* size of address space */
};

#ifdef _KERNEL

/*
 * Flags for as_gap.
 */
#define	AH_DIR		0x1	/* direction flag mask */
#define	AH_LO		0x0	/* find lowest hole */
#define	AH_HI		0x1	/* find highest hole */
#define	AH_CONTAIN	0x2	/* hole must contain `addr' */

extern struct as kas;		/* kernel's address space */

/*
 * Macros for address space locking.
 */
#define	AS_LOCK_ENTER(as, lock, type)	rw_enter((lock), (type));

#define	AS_LOCK_EXIT(as, lock)		rw_exit((lock));

#define	AS_LOCK_DESTROY(as, lock)	rw_destroy((lock));

/*
 * Macros to test lock states.
 */
#define	AS_LOCK_HELD(as, lock)		RW_LOCK_HELD((lock))

#define	AS_READ_HELD(as, lock)		RW_READ_HELD((lock))

#define	AS_WRITE_HELD(as, lock)		RW_WRITE_HELD((lock))


#if defined(__STDC__)

extern struct	seg *as_segat(struct as *, caddr_t);
extern void	as_rangelock(struct as *);
extern void	as_rangeunlock(struct as *);
extern struct	as *as_alloc();
extern void	as_free(struct as *);
extern struct	as *as_dup(struct as *);
extern int	as_addseg(struct as *, struct seg *);
extern faultcode_t as_fault(struct hat *, struct as *, caddr_t, u_int,
		    enum fault_type, enum seg_rw);
extern faultcode_t as_faulta(struct as *, caddr_t, u_int);
extern int	as_setprot(struct as *, caddr_t, u_int, u_int);
extern int	as_checkprot(struct as *, caddr_t, u_int, u_int);
extern int	as_unmap(struct as *, caddr_t, u_int);
extern int	as_map(struct as *, caddr_t, u_int, int ((*)()), caddr_t);
extern int	as_gap(struct as *, u_int, caddr_t *, u_int *, int, caddr_t);
extern int	as_memory(struct as *, caddr_t *, u_int *);
extern u_int	as_swapout(struct as *);
extern int	as_incore(struct as *, caddr_t, u_int, char *, u_int *);
extern int	as_ctl(struct as *, caddr_t, u_int, int, int, caddr_t,
		    ulong *, size_t);
extern u_int	as_getprot(struct as *, caddr_t, caddr_t *);
extern int	as_exec(struct as *, caddr_t, int, struct as *, caddr_t, u_int);

#else

extern struct	seg *as_segat(/* as, addr */);
extern void	as_rangelock(/* as */);
extern void	as_rangeunlock(/* as */);
extern struct	as *as_alloc();
extern void	as_free(/* as */);
extern struct	as *as_dup(/* as */);
extern int	as_addseg(/* as, seg */);
extern faultcode_t as_fault(/* hat, as, addr, size, type, rw */);
extern faultcode_t as_faulta(/* as, addr, size */);
extern int	as_setprot(/* as, addr, size, prot */);
extern int	as_checkprot(/* as, addr, size, prot */);
extern int	as_unmap(/* as, addr, size */);
extern int	as_map(/* as, addr, size, crfp, crargsp */);
extern int	as_gap(/* as, minlen, basep, lenp, flags, addr */);
extern int	as_memory(/* as, addrp, sizep */);
extern u_int	as_swapout(/* as */);
extern int	as_incore(/* as, addr, size, vecp, sizep */);
extern int	as_ctl(/* as, addr, size, func, attr, arg, bitmap, pos */);
extern u_int	as_getprot(/* as, addr, naddrp */);
extern int	as_exec(/* as, ostka, stksz, nas, nstka, hatflag */);

#endif	/* __STDC__ */

#endif	/* _KERNEL */

#ifdef	__cplusplus
}
#endif

#endif	/* _VM_AS_H */
