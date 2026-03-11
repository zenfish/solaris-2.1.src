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

#ifndef	_VM_HAT_H
#define	_VM_HAT_H

#pragma ident	"@(#)hat.h	1.31	92/08/18 SMI"
/*	From:	SVr4.0	"kernel:vm/hat.h	1.9"		*/

#include <sys/types.h>
#include <sys/t_lock.h>
#include <sys/vtrace.h>
#include <vm/faultcode.h>
#include <vm/page.h>
#include <vm/devpage.h>

#ifdef	__cplusplus
extern "C" {
#endif

/*
 * VM - Hardware Address Translation management.
 *
 * This file describes the machine independent interfaces to
 * the hardware address translation management routines.  Other
 * machine specific interfaces and structures are defined
 * in <vm/hat_xxx.h>.  The hat layer manages the address
 * translation hardware as a cache driven by calls from the
 * higher levels of the VM system.
 */


#ifdef _KERNEL

extern	int nhats;
extern	struct hat *hats;
extern	struct hat *hatsNHATS;

/*
 * The hat layer lock.
 */
extern	kmutex_t hat_mutex;

#endif	/* _KERNEL */

#define	HAT_PRIVSIZ 4		/* number of words of private data storage */

struct hat {
	struct	hatops	*hat_op;	/* public ops for this hat */
	struct	hat	*hat_next;	/* for address space list */
	struct	as	*hat_as;	/* as this hat provides mapping for */
	u_int	hat_data[HAT_PRIVSIZ];	/* private data optimization */
};

/*
 * The hat operations
 */
struct hatops {
	void		(*h_init)();
	void		(*h_alloc)();

	struct as *	(*h_setup)();
	void		(*h_free)();
	int		(*h_dup)();
	void		(*h_swapin)();
	void		(*h_swapout)();

	void		(*h_memload)();
	void		(*h_devload)();
	void		(*h_unlock)();
	faultcode_t	(*h_fault)();

	void		(*h_chgprot)();
	void		(*h_unload)();
	void		(*h_sync)();

	void		(*h_pageunload)();
	void		(*h_pagesync)();
	void		(*h_pagecachectl)();

	u_int		(*h_getkpfnum)();
	u_int		(*h_getpfnum)();

	void		(*h_map)();
	int		(*h_probe)();
};

/*
 * The entries of the table of hat types.
 */
struct hatsw {
	char		*hsw_name;	/* type name string */
	struct hatops	*hsw_ops;	/* hat operations vector */
};

/*
 * The hment entry, hat mapping entry.
 * The mmu independent translation on the mapping list for a page
 */
struct hment {
	struct	page *hme_page;		/* what page this maps */
	struct	hment *hme_next;	/* next hment */
	u_int	hme_hat : 16;		/* index into hats */
	u_int	hme_impl : 8;		/* implementation hint */
	u_int	hme_notused : 2;	/* extra bits */
	u_int	hme_prot : 2;		/* protection */
	u_int	hme_noconsist : 1;	/* mapping can't be kept consistent */
	u_int	hme_ncpref: 1;		/* consistency resolution preference */
	u_int	hme_nosync : 1;		/* ghost unload flag */
	u_int	hme_valid : 1;		/* hme loaded flag */

};

#ifdef	_KERNEL

/*
 * One time hat initialization
 */
void	hat_init();

#if defined(__STDC__)
/*
 * Operations on hat resources for an address space:
 *	- initialize any needed hat structures for the address space
 *	- make an address space context the current active one
 *	- free all hat resources now owned by this address space
 *	- initialize any needed hat structures when the process is
 *	  swapped in.
 *	- free all hat resources that are not needed while the process
 *	  is swapped out.
 *	- dup any hat resources that can be created when duplicating
 *	  another process' address space.
 *
 * N.B. - The hat structure is guaranteed to be zeroed when created.
 * The hat layer can choose to define hat_alloc as a macro to avoid
 * a subroutine call if this is sufficient initialization.
 */
struct hat *	hat_alloc(struct as *, struct hatops *);
struct as *	hat_setup(struct as *, int);
void		hat_free(struct hat *, struct as *);
void		hat_swapin(struct as *);
void		hat_swapout(struct as *);
int		hat_dup(struct as *, struct as *);

/*
 * Operations on a named address within a segment:
 *
 * hat_memload(hat, as, addr, pp, prot, flags)
 *	load/lock the given page struct
 *
 * hat_devload(hat, as, addr, dp, pf, prot, flags)
 *	load/lock the given page frame number (dp is the devpage)
 *
 * hat_unlock(hat, as, addr)
 *	unlock the given address
 *
 * hat_fault(hat, addr)
 *	try to resolve a fault at addr using software cached translations
 *
 * hat_probe(hat, as, addr)
 *	*advisory* call (the wrong value may be returned) to test
 *	if the translation for addr is loaded in the underlying MMU
 *
 * (Perhaps we need an interface to load several pages at once?)
 */
void	hat_memload(struct hat *, struct as *, caddr_t, struct page *,
			u_int, int);
void	hat_devload(struct hat *, struct as *, caddr_t, devpage_t *,
			u_int, u_int, int);
void	hat_unlock(struct hat *, struct as *, caddr_t);
faultcode_t	hat_fault(struct hat *, caddr_t);
int	hat_probe(struct hat *, struct as *, caddr_t);

/*
 * Operations over an address range:
 *
 * hat_chgprot(as, addr, len, vprot)
 *	change protections
 *
 * hat_unload(as, addr, len)
 *	unload mapping
 *
 * hat_sync(as, addr, len, flags)
 *	synchronize mapping with software data structures
 */
void	hat_chgprot(struct as *, caddr_t, u_int, u_int);
void	hat_unload(struct as *, caddr_t, u_int);
void	hat_sync(struct as *, caddr_t, u_int, u_int);

/*
 * Operations that work on all active translation for a given page:
 *
 * hat_pageunload(pp)
 *	unload all translations to page
 *
 * hat_pagesync(pp, flag)
 *	get hw stats from hardware into page struct and reset hw stats
 *
 * hat_pagecachectl(pp, flag)
 *	make the given page cached on uncached
 */
void	hat_pageunload(struct page *);
void	hat_pagesync(struct page *, u_int);
void	hat_pagecachectl(struct page *, u_int);

/*
 * Operations that return physical page numbers (ie - used by mapin):
 *	- return the pfn for kernel virtual address
 *	- return the pfn for arbitrary virtual address
 */
u_int	hat_getkpfnum(caddr_t);
u_int	hat_getpfnum(struct as *, caddr_t);

/*
 * Utility routines for manipulating the hat list of an address space
 * and the mapping list for a page
 */
struct hat	*hat_gethat();
void		hat_freehat(struct hat *);

void		hat_add(struct hat *, struct as *);
void		hat_sub(struct hat *, struct as *);

void 		hme_add(struct hment *, struct page *);
void 		hme_sub(struct hment *, struct page *);

#else

void		hat_alloc(/* as, hatops */);
struct as *	hat_setup(/* as, allocflag */);
void		hat_free(/* hat, as */);
void		hat_swapin(/* as */);
void		hat_swapout(/* hat, as */);
int		hat_dup(/* as, newas */);

void		hat_memload(/* hat, addr, pp, prot, flags */);
void		hat_devload(/* hat, addr, dp, pf, prot, flags */);
void		hat_unlock(/* hat, addr */);
faultcode_t	hat_fault(/* hat, addr */);

int		hat_probe(/* hat, as, addr */);

void		hat_pageunload(/* pp */);
void		hat_pagesync(/* pp, flags */);
void		hat_pagecachectl(/* pp, flag */);

u_int		hat_getkpfnum(/* addr */);
u_int		hat_getpfnum(/* as, addr */);

struct hat	*hat_gethat();
void		hat_freehat(/* hat */);
void		hat_add(/* hat, as */);
void		hat_rm(/* hat, as */);
void 		hme_add(/* hment, pp */);
void 		hme_sub(/* hment, pp */);

#endif /* __STDC__ */

/*
 * Random stuff that is not currently included in the sun implementation
 * Mostly additions from ATT&T.
 */
#ifdef	notdef
/*
 * Operation to allocate/reserve mapping structures
 *	- allocate/reserve mapping structures for a segment.
 */
u_int	hat_map(/* seg, vp, vp_base, prot, flags */);

/* an equivalent of hat_setup */
void	hat_asload(/* vaddr */);

/* a very mmu dependent optimization added by ATT for their 3bs */
int	hat_exec(/* oas, ostka, stksz, nas, nstka, flag */);
#else
#define	hat_map(seg, vp, vp_base, prot, flags) 0
#define	hat_asload()
#define	hat_exec(oas, ostka, stksz, nas, nstka, flag) 0
#endif

/*
 * Macros to set the "p_mod" and "p_ref" fields in the page structure.
 * These fields are protected by the hat layer lock (hat_mutex).
 * These exist as macros so that tracing code has the opportunity
 * to note the new values.
 */

#define	hat_setmod(xpp) { \
	TRACE_3 (TR_FAC_VM, TR_HAT_SETMOD, \
		"hat_setmod:pp %x vp %x offset %x", \
		xpp, xpp->p_vnode, xpp->p_offset); \
	mutex_enter(&hat_mutex); \
	PP_SETMOD(xpp); \
	mutex_exit(&hat_mutex); \
} \

#define	hat_setref(xpp) { \
	TRACE_3 (TR_FAC_VM, TR_HAT_SETREF, \
		"hat_setref:pp %x vp %x offset %x", \
		xpp, xpp->p_vnode, xpp->p_offset); \
	mutex_enter(&hat_mutex); \
	PP_SETREF(xpp); \
	mutex_exit(&hat_mutex); \
} \

#define	hat_setrefmod(xpp, ref) { \
	TRACE_3 (TR_FAC_VM, TR_HAT_SETREFMOD, \
		"hat_setrefmod:pp %x vp %x offset %x", \
		xpp, xpp->p_vnode, xpp->p_offset); \
	mutex_enter(&hat_mutex); \
	PP_SETREFMOD(xpp); \
	mutex_exit(&hat_mutex); \
} \

#define	hat_clrmod(xpp) { \
	TRACE_3 (TR_FAC_VM, TR_HAT_CLRMOD, \
		"hat_clrmod:pp %x vp %x offset %x", \
		xpp, xpp->p_vnode, xpp->p_offset); \
	mutex_enter(&hat_mutex); \
	PP_CLRMOD(xpp); \
	mutex_exit(&hat_mutex); \
} \

#define	hat_clrref(xpp) { \
	TRACE_3 (TR_FAC_VM, TR_HAT_CLRREF, \
		"hat_clrref:pp %x vp %x offset %x", \
		xpp, xpp->p_vnode, xpp->p_offset); \
	mutex_enter(&hat_mutex); \
	PP_CLRREF(xpp); \
	mutex_exit(&hat_mutex); \
} \

#define	hat_clrrefmod(xpp) { \
	TRACE_3 (TR_FAC_VM, TR_HAT_CLRREFMOD, \
		"hat_clrrefmod:pp %x vp %x offset %x", \
		xpp, xpp->p_vnode, xpp->p_offset); \
	mutex_enter(&hat_mutex); \
	PP_CLRREFMOD(xpp); \
	mutex_exit(&hat_mutex); \
} \

/*
 * Flags to pass to hat routines.
 *
 * Certain flags only apply to some interfaces:
 *
 * 	HAT_LOAD	Default flags to load a translation to the page.
 * 	HAT_LOCK	Lock down mapping resources; hat_map(), hat_memload(),
 *			and hat_devload().
 *	HAT_NOSYNCLOAD	Don't sync ref and mod bits to the page structure
 *			when translation is unloaded or sync'ed.
 *	HAT_ADVLOAD	Advisory load - Load translation if and only if
 *			sufficient MMU resources exist (i.e., do not steal).
 * 	HAT_UNLOCK	Unlock mapping resources; hat_memload(), hat_devload(),
 *			and hat_unload().
 * 	HAT_FREEPP	Free pp if unloading last mapping; hat_unload().
 * 	HAT_RELEPP	PAGE_RELE() pp after mapping is unloaded; hat_unload().
 * 	HAT_PRELOAD	Pre-load pages for new segment; hat_map().
 */
#define	HAT_LOAD	0x00
#define	HAT_LOCK	0x01
#define	HAT_UNLOCK	0x02

#define	HAT_NOSYNCLOAD	0x04
#define	HAT_ADVLOAD	0x08
#define	HAT_PRELOAD	0x10

#define	HAT_FREEPP	0x20
#define	HAT_RELEPP	0x40

/* flag for hat_setup */
#define	HAT_DONTALLOC	0
#define	HAT_ALLOC	1

/* flags for hat_pagesync, hat_getstat */
#define	HAT_DONTZERO	0x0
#define	HAT_ZERORM	0x1

/* flags for hat_pagecachectl */
#define	HAT_CACHE	0x0
#define	HAT_UNCACHE	0x1
#define	HAT_TMPNC	0x2

/*
 * Macros for the hat operations
 */
#define	HATOP_ALLOC(hat, as) \
		(*(hat)->hat_op->h_alloc)(hat, as)

#define	HATOP_SETUP(as, flag) \
		(*(as)->a_hat->hat_op->h_setup)(as, flag)

#define	HATOP_FREE(hat, as) \
		(*(hat)->hat_op->h_free)(hat, as)

#define	HATOP_DUP(hat, as, newas) \
		(*(hat)->hat_op->h_dup)(hat, as, newas)

#define	HATOP_SWAPIN(hat, as) \
		(*(hat)->hat_op->h_swapin)(hat, as)

#define	HATOP_SWAPOUT(hat, as) \
		(*(hat)->hat_op->h_swapout)(hat, as)

#define	HATOP_MEMLOAD(hat, as, addr, pp, prot, flags) \
		(*(hat)->hat_op->h_memload)(hat, as, addr, pp, prot, flags)

#define	HATOP_DEVLOAD(hat, as, addr, dp, pf, prot, flags) \
		(*(hat)->hat_op->h_devload)(hat, as, addr, dp, pf, prot, flags)

#define	HATOP_UNLOCK(hat, as, addr) \
		(*(hat)->hat_op->h_unlock)(hat, as, addr)

#define	HATOP_FAULT(hat, addr) \
		(*(hat)->hat_op->h_fault)(hat, addr)

#define	HATOP_CHGPROT(hat, as, addr, len, vprot) \
		(*(hat)->hat_op->h_chgprot)(as, addr, len, vprot)

#define	HATOP_UNLOAD(hat, as, addr, len) \
		(*(hat)->hat_op->h_unload)(as, addr, len)

#define	HATOP_SYNC(hat, as, addr, len, flags) \
		(*(hat)->hat_op->h_sync)(as, addr, len, flags)

#define	HATOP_PAGEUNLOAD(hat, pp, hme) \
		(*(hat)->hat_op->h_pageunload)(pp, hme)

#define	HATOP_PAGESYNC(hat, pp, hme, flag) \
		(*(hat)->hat_op->h_pagesync)(pp, hme, flag)

#define	HATOP_PAGECACHECTL(hat, pp, hme, flag) \
		(*(hat)->hat_op->h_pagecachectl)(pp, hme, flag)

#define	HATOP_GETKPFNUM(hat, addr) \
		(*(hat)->hat_op->h_getkpfnum)(addr)

#define	HATOP_GETPFNUM(hat, as, addr) \
		(*(hat)->hat_op->h_getpfnum)(as, addr)

#define	HATOP_MAP(hat, as, addr) \
		(*(hat)->hat_op->h_map)(hat, as, addr)

#define	HATOP_PROBE(hat, as, addr) \
		(*(hat)->hat_op->h_probe)(hat, as, addr)

#endif /* _KERNEL */

/*
 * Other routines, for statistics
 */

#if defined(__STDC__)
int	hat_startstat(struct as *);
void	hat_getstat(struct as *, caddr_t, u_int, u_int, caddr_t, int);
void	hat_getstatby(struct as *, caddr_t, u_int, u_int, char *, int);
void	hat_freestat(struct as *, int);
void	hrm_getblk(int);
#else
int	hat_startstat(/* as */);
int	hat_getstat(/* as, addr, len, id, datap, flag */);
int	hat_getstatby(/* as, addr, len, id, datap, flag */);
void	hat_freestat(/* as, id */);
void	hrm_getblk(/* chunk */);
#endif /* __STDC__ */

/*
 * The size of the bit array for ref and mod bit storage must be a power of 2.
 * 2 bits are collected for each page.  Below the power used is 4,
 * which is 16 8-bit characters = 128 bits, ref and mod bit information
 * for 64 pages.
 */
#define	HRM_SHIFT		4
#define	HRM_BYTES		(1 << HRM_SHIFT)
#define	HRM_PAGES		((HRM_BYTES * NBBY) / 2)
#define	HRM_PGPERBYTE		(NBBY/2)
#define	HRM_PGBYTEMASK		(HRM_PGPERBYTE-1)

#define	HRM_PGOFFMASK		((HRM_PGPERBYTE-1) << MMU_PAGESHIFT)
#define	HRM_BASEOFFSET		(((MMU_PAGESIZE * HRM_PAGES) - 1))
#define	HRM_BASEMASK		(~(HRM_BASEOFFSET))

#define	HRM_BASESHIFT		(MMU_PAGESHIFT + (HRM_SHIFT + 2))
#define	HRM_PAGEMASK		(MMU_PAGEMASK ^ HRM_BASEMASK)

#define	HRM_HASHSIZE		0x200
#define	HRM_HASHMASK		(HRM_HASHSIZE - 1)

#define	HRM_BLIST_INCR		0x200

/*
 * The structure for maintaining referenced and modified information
 */
struct hrmstat {
	struct as	*hrm_as;	/* stat block belongs to this as */
	u_int		hrm_base;	/* base of block */
	u_short		hrm_id;		/* opaque identifier, one of a_vbits */
	struct hrmstat	*hrm_anext;	/* as statistics block list */
	struct hrmstat	*hrm_hnext;	/* list for hashed blocks */
	u_char		hrm_bits[HRM_BYTES]; /* the ref and mod bits */
};

/*
 * For global monitoring of the reference and modified bits
 * of all address spaces we reserve one id bit.
 */
#define	HRM_SWSMONID	1

#ifdef	__cplusplus
}
#endif

#endif	/* _VM_HAT_H */
