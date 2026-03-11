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

#ifndef	_VM_ANON_H
#define	_VM_ANON_H

#pragma ident	"@(#)anon.h	1.37	92/07/14 SMI"
/*	From: SVr4.0 "kernel:vm/anon.h	1.8"			*/

#include <sys/cred.h>
#include <vm/seg.h>
#include <vm/page.h>

#ifdef	__cplusplus
extern "C" {
#endif

/*
 * VM - Anonymous pages.
 */

/*
 *	Each anonymous page, either in memory or in swap, has an anon structure.
 * The structure (slot) provides a level of indirection between anonymous pages
 * and their backing store.
 *
 *	(an_vp, an_off) names the backing store for the slot (and its
 * associated page). This name can change while the slot is in use.
 *
 *	an_refcnt holds a reference count which is the number of separate
 * copies that will need to be created in case of copy-on-write. A refcnt > 0
 * protects the existence of the slot. The refcnt is initialized to 1 when the
 * anon slot is created in anon_alloc(). If a client obtains an anon slot and
 * allows multiple threads to share it, then it is the client's responsibility
 * to insure that it does not allow one thread to try to reference the slot at
 * the same time as another is trying to decrement the last count and destroy
 * the anon slot. E.g., the seg_vn segment type protects against this with
 * higher level locks.
 *
 *	an_hash is a hash list of anon slots. The list is hashed by (vp, off)
 * and provides a method of going from a swap slot (vp, off) to its associated
 * anon slot. An anon slot is added to the hash lists when it is created or
 * renamed. It is removed from the hash lists when it is destroyed or renamed.
 *
 *	an_lock is a mutex protecting the anon slot and its fields, except for
 * an_hash and an_page which are protected by the global anon_lock.
 *
 *	By virtue of its (an_vp, an_off) an anon slot references two other
 * associated objects, namely a page and a swap slot.
 *
 *	The anon slot can be renamed during its lifetime; this means that the
 * backing store associated with the slot is changed. To effect this change
 * new backing store is allocated, the old backing store is freed, and both
 * the name stored in the anon slot (an_vp, an_off), the name as represented
 * by a location in the hash lists, and the name of the associated page
 * (if there is one) are changed to the new backing store. This sequence of
 * operations must be done atomically, so that the anon slot, as approached
 * from any direction (the page layer, the anon layer or the swap layer)
 * always presents a consistent view of its name and the name of its
 * associated page.
 *
 *	To rename an anon slot you must acquire the slot lock, the necesary
 * page locks and the anon_lock (to remove/add the slot from/to the hash lists).
 *
 *	To destroy an anon slot you must have the slot lock, an_refcnt == 0,
 * and the anon_lock (to remove the anon slot from the hash lists).
 *
 *	When using an anon slot you often need to make sure the name of the
 * slot doesn't change under you. To do this you must acquire one of the three
 * locks given above. Coming from the anon layer you simply acquire the anon
 * slot lock. If you then wish to access the associated page, the typical
 * method is to acquire the p_selock on the page and then release the an_lock.
 * Coming from the swap layer you acquire the anon_lock first. If you want to
 * do anything with the slot besides an_page and an_hash operations, you then
 * need to acquire the slot lock;  however, this violates the lock ordering
 * above. For an example of how to approach the anon slot from this direction,
 * see swap_rename().
 */

struct anon {
	struct vnode *an_vp;	/* Vnode of slot */
	u_int an_off;		/* offset in vnode */
	int an_refcnt;		/* # of people sharing slot */
	struct anon *an_hash;	/* Hash list of anon slots for swap_anon */
	kmutex_t an_lock;	/* Anon slot lock */
	kcondvar_t an_cv;	/* cv_wait here for this structure */
};

/*
 * an_lock protects:
 *	an_vp
 *	an_off
 *	an_refcnt
 * and the existence of the slot.
 *
 * The order of lock acquisition is:
 *	an_lock -> p_selock -> anon_lock
 *
 * an_lock is manipulated via the macros below. This is required because
 * callers who try to acquire anon_lock -> an_lock (i.e. the "backwards"
 * direction) must give up the anon_lock and cv_wait if their attempt to
 * acquire an_lock fails. They then have to be awoken when an_lock becomes
 * available again, which means having a custom routine to release an_lock
 * that both releases the lock and wakes up any cv_wait'ers. The
 * mutex_tryenter-cv_wait sequence and the cv_broadcast-mutex_exit
 * must be atomic, so they are protected by the anon_lock.
 */
#ifdef _KERNEL
#define	anlock_init(ap)	\
	mutex_init(&(ap)->an_lock, "anon slot lock", MUTEX_DEFAULT, DEFAULT_WT)
#define	anlock_enter(ap)	mutex_enter(&(ap)->an_lock)
#define	anlock_tryenter(ap)	mutex_tryenter(&ap->an_lock)
#define	anlock_exit(ap)				\
		{				\
		mutex_enter(&anon_lock);	\
		cv_broadcast(&(ap)->an_cv);	\
		mutex_exit(&(ap)->an_lock);	\
		mutex_exit(&anon_lock);		\
		}
#define	anlock_destroy(ap)	mutex_destroy(&(ap)->an_lock)
#define	anlock_held(ap)		MUTEX_HELD(&(ap)->an_lock)

/*
 * The anon_lock protects:
 *		swapinfo list
 *		individual swapinfo structures
 *		anoninfo counters
 *		anon hash lists
 *		an_hash in all anon slots
 *		an_page in all anon slots
 *
 * Among other places, it must be acquired when destroying or changing the
 * name of an anon slot.  Because it controls so much of the anon and swap
 * layers, the rule is not to hold it a long time (e.g., across i/o, sleeps).
 */
extern kmutex_t anon_lock;

/*
 * Global hash table to provide a function from  (vp, off) -> ap
 */
/* XXX should be a function of desired amount of anonymous memory. */
#define	ANON_HASH_SIZE	512
extern struct anon *anon_hash[];
#define	ANON_HASH(VP, OFF)	\
	((((uint)(VP) >> 7)  ^ ((OFF) >> PAGESHIFT)) & (ANON_HASH_SIZE - 1))
#endif _KERNEL

/*
 * Anonymous backing store accounting structure.
 * ani_max = total reservable slots on physical (disk-backed) swap
 * ani_resv = total slots reserved for use by clients
 * 	if ani_resv > ani_max then we have reserved space for memory backed
 * swap by taking allocatable memory from the system pool (i.e. from availrmem)
 * ani_free = # unallocated physical slots + # of reserved unallocated memory
 * slots
 * 	(ani_max - ani_free <= ani_resv)
 * Total slots currently available for reservation =
 *	MAX(ani_max - ani_resv, 0) + (availrmem - swapfs_minfree)
 */
struct anoninfo {
	u_int	ani_max;
	u_int	ani_free;
	u_int	ani_resv;
};

/*
 * The anon_map structure is used by various clients of the anon layer to
 * manage anonymous memory.   When anonymous memory is shared,
 * then the different clients sharing it will point to the
 * same anon_map structure.  Also, if a segment is unmapped
 * in the middle where an anon_map structure exists, the
 * newly created segment will also share the anon_map structure,
 * although the two segments will use different ranges of the
 * anon array.  When mappings are private (or shared with
 * a reference count of 1), an unmap operation will free up
 * a range of anon slots in the array given by the anon_map
 * structure.  Because of fragmentation due to this unmapping,
 * we have to store the size of the anon array in the anon_map
 * structure so that we can free everything when the referernce
 * count goes to zero.
 */
struct anon_map {
	kmutex_t serial_lock;	/* serialize anon allocation operations */
	kmutex_t lock;		/* protect anon_map and anon ptr array */
	u_int	refcnt;		/* reference count on this structure */
	u_int	size;		/* size in bytes mapped by the anon array */
	struct	anon **anon;	/* pointer to an array of anon * pointers */
	u_int	swresv;		/* swap space reserved for this anon_map */
};

/*
 * Lock (mutex) to protect the anonmap freelist.
 */
#ifdef _KERNEL
extern	kmutex_t anon_kmemlock;

extern	struct anoninfo anoninfo;

#if	defined(__STDC__)	/* prototypes not for use by adbgen */

extern struct	anon *anon_alloc();
extern void	anon_dup(struct anon **, struct anon **, u_int);
extern void	anon_free(struct anon **, u_int);
extern int	anon_getpage(struct anon **, u_int *, page_t **, u_int,
		    struct seg *, caddr_t, enum seg_rw, struct cred *);
extern page_t	*anon_private(struct anon **, struct seg *, caddr_t,
		    page_t *, u_int, struct cred *);
extern page_t	*anon_zero(struct seg *, caddr_t, struct anon **,
		    struct cred *);
extern int	anon_resvmem(u_int, u_int);
extern void	anon_unresv(u_int);
struct anon_map	*anonmap_alloc(u_int, u_int);
void		anonmap_free(struct anon_map *);

#endif	/* __STDC__ */

/*
 * anon_resv checks to see if there is enough swap space to fulfill a
 * request and if so, reserves the appropriate anonymous memory resources.
 * anon_checkspace just checks to see if there is space to fulfill the request,
 * without taking any resources.  Both return 1 if successful and 0 if not.
 */
#define	anon_resv(pages)	anon_resvmem((pages), 1)
#define	anon_checkspace(pages)	anon_resvmem((pages), 0)

/*
 * Flags to anon_private
 */
#define	STEAL_PAGE	0x1	/* page can be stolen */
#define	LOCK_PAGE	0x2	/* page must be ``logically'' locked */

extern int anon_debug;
#ifdef ANON_DEBUG
#define	A_ANON	0x01
#define	A_RESV	0x02
#define	A_MRESV	0x04
#define	ANON_PRINT(f, s, x1, x2, x3, x4, x5) \
		if (anon_debug & f) \
			printf(s, x1, x2, x3, x4, x5);
#else ANON_DEBUG
#define	ANON_PRINT
#endif ANON_DEBUG
#endif	/* _KERNEL */

#ifdef	__cplusplus
}
#endif

#endif	/* _VM_ANON_H */
