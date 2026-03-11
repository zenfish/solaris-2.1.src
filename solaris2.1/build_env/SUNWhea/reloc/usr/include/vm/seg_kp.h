/*
 * Copyright (c) 1989 by Sun Microsystems, Inc.
 */

#ifndef	_VM_SEG_KP_H
#define	_VM_SEG_KP_H

#pragma ident	"@(#)seg_kp.h	1.8	92/07/14 SMI"

/*
 * segkp (as in kernel pageable) is a segment driver that supports allocation
 * of page-aligned variable size of vm resources.
 *
 * Each vm resource represents a page-aligned range of virtual addresses.
 * The caller may specify whether the resource should include a redzone,
 * be locked down, or be zero initialized.
 */

#include <vm/seg.h>
#include <vm/page.h>

#ifdef	__cplusplus
extern "C" {
#endif

#ifdef	_KERNEL

/*
 * Private information per overall segkp segment (as opposed
 * to per resource within segment). There are as many anon slots
 * allocated as there there are pages in the segment. The page index
 * into segment has the same value as the anon slot index.
 */
struct segkp_segdata {
	kmutex_t kpsd_lock;		/* per segment lock		*/
	struct anon **kpsd_anon;	/* ptr to array of anon structs */
	struct segkp_data **kpsd_hash;	/* pointer to hash table	*/
	struct map *kpsd_kpmap; 	/* resource map for vaddr allocation */
	kcondvar_t kpsd_kpmap_cv;
	int kpsd_pperbucket;		/* pages per bucket		*/
};

/*
 * Private per-resource information.
 */
struct segkp_data {
	kmutex_t resource_lock;	/* per resource lock */
	caddr_t base;		/* starting addr of chunk */
	int len;		/* # of bytes */
	u_int flags;		/* state info */
	struct anon **anon;	/* ptr. to anon array */
	page_t **pp;		/* a ptr. to page list if KPD_NO_ANON */
	int cookie;		/* index into cache array */
	struct segkp_data *next; /* ptr to next in hash chain */
};

/*
 * Flag bits
 *
 */
#define	KPD_ZERO	0x01		/* initialize resource with 0 */
#define	KPD_LOCKED	0x02		/* resources locked */
#define	KPD_NO_ANON	0x04		/* no swap resources required */
#define	KPD_HASREDZONE	0x08		/* include a redzone */
#define	KPD_NOWAIT	0x10		/* do not wait for res. if unavail. */

extern	struct seg *segkp;

/*
 * Public routine declarations not part of the segment ops vector go here.
 */
#if defined(__STDC__)

extern	int	segkp_create(struct seg *, int);
extern	caddr_t	segkp_get(struct seg *, u_int, u_int);
extern	void	segkp_release(struct seg *, caddr_t);
extern  void *  segkp_cache_init(struct seg *, int, u_int, u_int);
extern 	caddr_t segkp_cache_get(void *);
extern 	int	segkp_free_caches();
extern 	void	segkp_destroy_cache(void *);
#else

extern	int	segkp_create(/* seg, nelem */);
extern	caddr_t	segkp_get(/* seg, size, flags */);
extern	void	segkp_release(/* seg, vaddr */);
extern  void *  segkp_fast_init(/* seg, maxsize, len, flags */);
extern 	caddr_t segkp_fast_get(/* cookie */);
extern 	int	segkp_free_pools();
extern 	void	segkp_destroy_cache(/* cookie */);
#endif	/* __STDC__ */

/*
 * We allow explicit calls to segkp_fault, even though it's part
 * of the segkp ops vector.
 */
#if defined (__STDC__)

extern faultcode_t segkp_fault(struct hat *, struct seg *, caddr_t, u_int,
		    enum fault_type, enum seg_rw);

#else

extern faultcode_t segkp_fault(/* hat, seg, vaddr, len, type, rw */);

#endif	/* __STDC__ */

#endif	/* _KERNEL */

#ifdef	__cplusplus
}
#endif

#endif	/* _VM_SEG_KP_H */
