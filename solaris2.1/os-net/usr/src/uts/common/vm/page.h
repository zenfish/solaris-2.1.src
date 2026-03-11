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

#ifndef	_VM_PAGE_H
#define	_VM_PAGE_H

#pragma ident	"@(#)page.h	1.57	92/09/01 SMI"
/*	From:	SVr4.0	"kernel:vm/page.h	1.19"		*/

#ifdef	__cplusplus
extern "C" {
#endif

#if defined(_KERNEL) || defined(_KMEMUSER)
/*
 * Shared/Exclusive lock.
 */
typedef enum {
	SE_NOSTAT,
	SE_STAT			/* XXX - Not yet supported */
} se_type_t;

typedef enum {
	SE_SHARED,		/* shared lock (value > 0)	*/
	SE_EXCL			/* exclusive lock (value == -1) */
} se_t;

#if defined(_LOCKTEST) || defined(_MPSTATS)
#define	SE_DEFAULT	SE_STAT
#else
#define	SE_DEFAULT	SE_NOSTAT
#endif

#endif	/* _KERNEL | _KMEMUSER */

typedef int	selock_t;

#ifdef _KERNEL

/*
 * This is a global readers/writer lock which protects the identities
 * of all pages in the system.  The write version of this lock is
 * required to change the identity of any page in the system, while
 * the readers version is required to lookup up a page based on its
 * name [vp, off].  Thus, this lock protects the global hash lists for
 * pages as well as all pre-vnode page lists (i.e., pages associated
 * with each vnode).
 *
 * The following fields in the page structure are protected (i.e., locked)
 * by this lock:
 *
 *	p_vnode
 *	p_offset
 *	p_hash
 *	p_vpnext
 *	p_vpprev
 */
extern selock_t  page_idlock;

/*
 * This is a global mutex lock for the logical page free list.  The
 * logical free list, in this implementation, is maintained as two
 * separate physical lists - the cache list and the free list.
 *
 * The following fields in the page structure are protected (i.e., locked)
 * by this lock:
 *
 *	p_free
 *	p_age
 */
extern kmutex_t  page_freelock;

/*
 * Macros to acquire and release the page free list lock.
 */
#define	page_freelock_enter()	mutex_enter(&page_freelock)
#define	page_freelock_exit()	mutex_exit(&page_freelock)

/*
 * Macros to acquire and release the page logical lock.
 */
#define	page_struct_lock(PP)	mutex_enter(&page_llock)
#define	page_struct_unlock(PP)	mutex_exit(&page_llock)

/*
 * This global mutex controls the use of the "page locking monitor" and
 * is used to implement the "primitives" for page sleep/wakeup.
 */
extern kmutex_t  page_sync_lock;

/*
 *
 *	The following table provides information on which locks must
 *	be held to read and write fields in the page structure along
 *	with the pre-conditions for acquiring those locks:
 *
 *
 *	field		read			write		pre-condition
 *	======================================================================
 *	p_vnode		p_selock(S) ||		p_selock(E) &&	   none
 *	p_offset	page_idlock		page_idlock(E)
 *	======================================================================
 *	p_vpnext
 *	p_vpprev	page_idlock		page_idlock(E)	   none
 *	p_hash
 *	======================================================================
 *	p_next		p_iolock		p_iolock	   p_selock
 *	p_prev
 *	======================================================================
 *	p_lckcnt	page_llock		page_llock	   p_selock
 *	p_cowcnt
 *	======================================================================
 *	p_nrm		hat_mutex		hat_mutex	   none
 *	p_mapping
 *	======================================================================
 *	p_free		page_freelock		page_freelock	   page_idlock
 *	======================================================================
 *
 *	where:
 *		E --> exclusive version of the lock
 *		S --> shared version of the lock
 *
 *
 *	The following invariants are true when no global locks are held:
 *
 *	1.	if (p_free)
 *		then
 *			p_selock == UNLOCKED && p_iolock == UNLOCKED &&
 *			p_mod == 0 && p_ref == 0 && p_mapping == NULL
 *
 *	2.	if (p_vnode != NULL)
 *		then
 *			page is on the vp list and hash list.
 *
 *	3.	if (p_iolock == LOCKED)
 *		then
 *			p_selock != UNLOCKED
 *
 *	4.	if (p_selock == EXCLUSIVE)
 *		then
 *			p_iolock is not held by any other process (i.e.,
 *			we can acquire it without blocking)
 */


/*
 *	MT locking primitives used to implement page locking are:
 *
 *		mutex_init
 *		mutex_enter
 *		mutex_tryenter
 *		mutex_exit
 *
 *		cv_wait
 *		cv_broadcast
 *
 *		sema_init
 *		sema_p
 *		sema_v
 *		sema_tryp
 */

#endif	/* _KERNEL */

#include <sys/t_lock.h>
#include <vm/hat.h>

/*
 * VM - Ram pages.
 *
 * Each physical page has a page structure, which is used to maintain
 * these pages as a cache.  A page can be found via a hashed lookup
 * based on the [vp, offset].  If a page has an [vp, offset] identity,
 * then it is entered on a doubly linked circular list off the
 * vnode using the vpnext/vpprev pointers.   If the p_free bit
 * is on, then the page is also on a doubly linked circular free
 * list using next/prev pointers.  If the "p_selock" and "p_iolock"
 * are held, then the page is currently being read in (exclusive p_selock)
 * or written back (shared p_selock).  In this case, the next/prev pointers
 * are used to link the pages together for a consecutive i/o request.  If
 * the page is being brought in from its backing store, then other processes
 * will wait for the i/o to complete before attaching to the page since it
 * will have an "exclusive" lock.
 *
 * Each page structure has the locks described below along with
 * the fields they protect:
 *
 *	p_selock	This is a per-page shared/exclusive lock that is
 *			used to implement the logical shared/exclusive
 *			lock for each page.  The "shared" lock is normally
 *			used in most cases while the "exclusive" lock is
 *			required to destroy or retain exclusive access to
 *			a page (e.g., while reading in pages).  The appropriate
 *			lock is always held whenever there is any reference
 *			to a page structure (e.g., during i/o).
 *
 *				p_vnode
 *				p_offset
 *
 *	p_iolock	This is a binary semaphore lock that provides
 *			exclusive access to the i/o list links in each
 *			page structure.  It is always held while the page
 *			is on an i/o list (i.e., involved in i/o).
 *
 *				p_next
 *				p_prev
 *
 * The following fields are protected by the global page_llock:
 *
 *	p_lckcnt
 *	p_cowcnt
 *
 * The following fields are also protected by the global page_idlock:
 *
 *	p_vnode
 *	p_offset
 *	p_hash
 *	p_vpnext
 *	p_vpprev
 *
 * The following fields are protected by the global page_freelock:
 *
 *	p_free
 *	p_age
 *
 * The following fields are protected by the hat layer lock:
 *
 *	p_nrm
 *	p_mapping
 */

typedef struct page {
	u_char	p_free: 1,		/* on free list */
		p_age: 1,		/* on age free list */
		: 6;
	u_char	p_nrm;			/* non-cache, ref and mod bits */
	kcondvar_t p_cv;		/* page struct's condition var */
	struct	hment *p_mapping;	/* hat specific translation info */
	selock_t p_selock;		/* shared/exclusive lock on the page */
	struct	vnode *p_vnode;		/* logical vnode this page is from */
	u_int	p_offset;		/* offset into vnode for this page */
	struct	page *p_hash;		/* hash by [vnode, offset] */
	struct	page *p_vpnext;		/* next page in vnode list */
	struct	page *p_vpprev;		/* prev page in vnode list */
	ksema_t	p_iolock;		/* protects the i/o list links */
	struct	page *p_next;		/* next page in free/intrans lists */
	struct	page *p_prev;		/* prev page in free/intrans lists */
	u_short	p_lckcnt;		/* number of locks on page data */
	u_short	p_cowcnt;		/* number of copy on write lock */
	u_int	p_pagenum;		/* physical page number */
} page_t;

/*
 * Each segment of physical memory is described by a memseg struct. Within
 * a segment, memory is considered contiguous. The segments from a linked
 * list to describe all of physical memory. The list is ordered by increasing
 * physical addresses.
 */
struct memseg {
	page_t *pages, *epages;		/* [from, to] in page array */
	u_int pages_base, pages_end;	/* [from, to] in page numbers */
	struct memseg *next;		/* next segment in list */
};

#ifdef _KERNEL

/*
 * Flags used while creating pages.
 */
#define	PG_EXCL		0x0001
#define	PG_WAIT		0x0002
#define	PG_PHYSCONTIG	0x0004		/* NOT SUPPORTED */

#define	PAGE_HASHSZ	page_hashsz

#define	se_nolock(x)		(*(x) == 0)
#define	se_assert(x)		(*(x) > 0 || *(x) == -1)
#define	se_shared_assert(x)	(*(x) > 0)
#define	se_excl_assert(x)	(*(x) == -1)

#define	se_shared_lock(x)	(*(x) > 0)

extern	int page_hashsz;
extern	page_t **page_hash;

extern	page_t	*pages;			/* array of all page structures */
extern	page_t	*epages;		/* end of all pages */
extern	struct	memseg *memsegs;	/* list of memory segments */
extern	kmutex_t page_llock;		/* page logical lock mutex */
extern	kmutex_t freemem_lock;		/* freemem lock */

/*
 * Variables controlling locking of physical memory.
 */
extern	u_int	pages_pp_locked;	/* physical pages actually locked */
extern	u_int	pages_pp_kernel;	/* physical page locks by kernel */
extern	u_int	pages_pp_maximum;	/* tuning: lock + claim <= max */

/*
 * Page frame operations.
 */
#if defined(__STDC__)

extern void	page_init(page_t *, u_int, u_int, struct memseg *);
extern page_t *	page_lookup(struct vnode *, u_int, se_t);
extern page_t *	page_lookup_nowait(struct vnode *, u_int, se_t);
extern page_t *	page_find(struct vnode *, u_int);
extern int	page_exists(struct vnode *, u_int);
extern page_t *	page_create(struct vnode *, u_int, u_int, u_int);
extern void	page_free(page_t *, int);
extern void	free_vp_pages(struct vnode *, u_int, u_int);
extern int	page_reclaim(page_t *);
extern void	page_destroy(page_t *, int);
extern void	page_destroy_free(page_t *);
extern int	page_rename(page_t *, struct vnode *, u_int);
extern void	page_hashin(page_t *, struct vnode *, u_int);
extern void	page_hashout(page_t *);
extern void	page_add(page_t **, page_t *);
extern void	page_sub(page_t **, page_t *);
extern void	page_sortadd(page_t **, page_t *);
extern void	page_vpadd(page_t **, page_t *);
extern void	page_vpsub(page_t **, page_t *);
extern int	page_lock(page_t *, se_t);
extern void	page_unlock(page_t *);
extern int	page_pp_lock(page_t *, int, int);
extern void	page_pp_unlock(page_t *, int, int);
extern void	page_pp_useclaim(page_t *, page_t *, int);
extern int	page_addclaim(page_t *);
extern void	page_subclaim(page_t *);
extern u_int	page_pptonum(page_t *);
extern page_t *	page_numtopp(u_int, se_t);
extern page_t *	page_numtopp_nowait(u_int, se_t);
extern page_t *	page_numtopp_nolock(u_int);
extern void	ppcopy(page_t *, page_t *);
extern void	pagezero(page_t *, u_int, u_int);
extern void	se_init(selock_t *, caddr_t, se_type_t, void *);
extern void	page_io_lock(page_t *);
extern void	page_io_unlock(page_t *);
extern int	page_io_trylock(page_t *);
extern int	page_iolock_assert(page_t *);

#else

extern void	page_init(/* pp, num, base, memseg */);
extern page_t *	page_lookup(/* vp, off, se */);
extern page_t *	page_lookup_nowait(/* vp, off, se */);
extern page_t *	page_find(/* vp, off */);
extern int	page_exists(/* vp, off */);
extern page_t * page_create(/* vp, off, bytes, flags */);
extern void	page_free(/* pp, dontneed */);
extern void	free_vp_pages(/* vp, off, len */);
extern int	page_reclaim(/* pp */);
extern void	page_destroy(/* pp, dontfree */);
extern void	page_destroy_free(/* pp */);
extern int	page_rename(/* opp, vp, off */);
extern void	page_hashin(/* pp, vp, offset */);
extern void	page_hashout(/* pp */);
extern void	page_add(/* ppp, pp */);
extern void	page_sub(/* ppp, pp */);
extern void	page_sortadd(/* ppp, pp */);
extern void	page_vpadd(/* ppp, pp */);
extern void	page_vpsub(/* ppp, pp */);
extern int	page_lock(/* pp, se */);
extern void	page_unlock(/* pp */);
extern int	page_pp_lock(/* pp, cow, kernel */);
extern void	page_pp_unlock(/* pp, cow, kernel */);
extern void	page_pp_useclaim(/* opp, npp, cow */);
extern int	page_addclaim(/* pp */);
extern void	page_subclaim(/* pp */);
extern u_int	page_pptonum(/* pp */);
extern page_t *	page_numtopp(/* pfnum, se */);
extern page_t *	page_numtopp_nowait(/* pfnum, se */);
extern void	ppcopy(/* pp, npp */);
extern void	pagezero(/* pp, off, len */);
extern void	se_init(/* lock, str, type, arg */);
extern void	page_io_lock(/* pp */);
extern void	page_io_unlock(/* pp */);
extern int	page_io_trylock(/* pp */);
extern int	page_iolock_assert(/* pp */);

#endif	/* __STDC__ */

#endif	/* _KERNEL */

/*
 * Page hash table is a power-of-two in size, externally chained
 * through the hash field.  PAGE_HASHAVELEN is the average length
 * desired for this chain, from which the size of the page_hash
 * table is derived at boot time and stored in the kernel variable
 * page_hashsz.  In the hash function it is given by PAGE_HASHSZ.
 * PAGE_HASHVPSHIFT is defined so that 1 << PAGE_HASHVPSHIFT is
 * the approximate size of a vnode struct.
 */
#define	PAGE_HASHAVELEN		4
#define	PAGE_HASHVPSHIFT	6
#define	PAGE_HASHFUNC(vp, off) \
	((((off) >> PAGESHIFT) + ((int)(vp) >> PAGE_HASHVPSHIFT)) & \
		(PAGE_HASHSZ - 1))

/*
 * The p_nrm field holds the non-cached, referenced, and modified bits
 * of the hat layer, and is protected by the hat_mutex.
 */
#define	P_MOD	0x1		/* the modified bit */
#define	P_REF	0x2		/* the referenced bit */
#define	P_NC	0x4		/* the non-cached bit */
#define	P_TNC	0x8		/* non-caching is temporary bit */

#define	PP_ISMOD(pp)		((pp)->p_nrm & P_MOD)
#define	PP_ISREF(pp)		((pp)->p_nrm & P_REF)
#define	PP_ISNC(pp)		((pp)->p_nrm & P_NC)
#define	PP_ISTNC(pp)		((pp)->p_nrm & P_TNC)

#define	PP_SETMOD(pp)		((pp)->p_nrm |= P_MOD)
#define	PP_SETREF(pp)		((pp)->p_nrm |= P_REF)
#define	PP_SETREFMOD(pp)	((pp)->p_nrm |= (P_REF|P_MOD))
#define	PP_SETNC(pp)		((pp)->p_nrm |= P_NC)
#define	PP_SETTNC(pp)		((pp)->p_nrm |= (P_NC|P_TNC))

#define	PP_CLRMOD(pp)		((pp)->p_nrm &= ~P_MOD)
#define	PP_CLRREF(pp)		((pp)->p_nrm &= ~P_REF)
#define	PP_CLRREFMOD(pp)	((pp)->p_nrm &= ~(P_REF|P_MOD))
#define	PP_CLRNC(pp)		((pp)->p_nrm &= ~P_NC)
#define	PP_CLRTNC(pp)		((pp)->p_nrm &= ~(P_NC|P_TNC))

#ifdef	__cplusplus
}
#endif

#endif	/* _VM_PAGE_H */
