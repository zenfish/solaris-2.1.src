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

#ident	"@(#)hat.c	1.24	92/08/18 SMI"

/*
 * Generic Hardware Address Translation interface
 */

/*
 * The hat layer is responsible for all mappings in the system. It
 * uses and maintains a list of hats active within every address
 * space and a list of mappings to every page.
 *
 * An mmu driver (object manager) is responsible for the mmu dependent
 * operations that operate on the mappings within the context of a single
 * mapping device.  This file (hat.c) is responsible for multiplexing
 * a hat request across the required mmus(hats). The operataions are:
 *
 * Opeartions for startup
 *	init - initialize any needed data structures for an mmu/hat
 *
 * Operations on hat resources of an address space
 *	alloc - allocate a hat structure for managing the mappings of a hat
 *	setup - make an address space context the current active one
 *	free - free hat resources owned by an address space
 *	swapin - load up translations at swapin time
 *	swapout - unload translations not needed while swapped
 *	dup - duplicate the translations of an address space
 *
 * Operations on a named address within a segment
 * 	memload - load/lock the given page struct
 * 	devload - load/lock the given page frame number
 *	unlock - release a lock on a translation
 *	fault - validate a mapping using a cached translation
 *
 * Operations over a address range within an address space
 *	chgprot - change protections for addr and len to prot
 *	unload - unmap starting at addr for len
 *	sync - synchronize mappings for a range
 *
 * Operations on all active translations of a page
 *	pageunload - unload all translations to a page
 * 	pagesync - update the pages structs ref and mod bits, zero ref
 *			and mod bits in mmu
 *	pagecachectl - control caching of a page
 *
 * Operations that return physical page numbers
 *	getkpfnum - return page frame number for given va
 *	getpfnum - return pfn for arbitrary address in an address space
 *
 * Support operations
 *	mem - allocate/free memory for a hat, use sparingly!
 *			called without hat_mutex held
 */

/*
 * When a pagefault occurs, the particular hat resource which
 * the fault should be resolved in must be indentified uniquely.
 * A hat should be allocated and linked onto the address space
 * (via hat_alloc) if one does not exist.  Once the vm system
 * resolves the fault, it will use the hat when it calls the
 * hat layer to have any mapping changes made.
 */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/t_lock.h>
#include <sys/systm.h>
#include <sys/debug.h>
#include <sys/user.h>
#include <sys/kmem.h>
#include <sys/cpuvar.h>
#include <sys/vtrace.h>
#include <sys/var.h>
#include <sys/kma.h>
#include <sys/cmn_err.h>

#include <vm/faultcode.h>
#include <vm/as.h>
#include <vm/seg.h>
#include <vm/hat.h>
#include <vm/page.h>
#include <vm/devpage.h>

extern struct hatsw hattab[];

extern kmutex_t	hrm_mlock;		/* global statistics memory lock */

kmutex_t	hat_mutex;		/* the hat layer lock */
struct	hat	*hats;
struct	hat	*hatsNHATS;
struct	hat	*hatfree = (struct hat *)NULL;
struct	hatops	*sys_hatops = (struct hatops *)NULL;
int		nhats;
struct	as	kas;
kcondvar_t 	hat_kill_procs_cv;
int		hat_inited = 0;

/* should be in a header file */
extern int pf_is_memory(u_int pf);

/*
 * Call the init routines for every configured hat.
 */
void
hat_init()
{
	register struct hat *hat;
	register struct hatsw *hsw;

	ASSERT(sys_hatops == NULL);

	/*
	 * Allocate mmu independent hat data structures.
	 */
	nhats = v.v_proc + (v.v_proc/2);
	if ((hats = (struct hat*)kmem_zalloc(sizeof (struct hat) * nhats,
	    KM_NOSLEEP)) == NULL)
		panic("Cannot allocate memory for hat structs");
	hatsNHATS = hats + nhats;

	mutex_init(&hat_mutex, "hat_mutex", MUTEX_DEFAULT, NULL);
	mutex_enter(&hat_mutex);

	for (hat = hatsNHATS - 1; hat >= hats; hat--)
		hat_freehat(hat);

	for (hsw = hattab; hsw->hsw_name && hsw->hsw_ops; hsw++) {
		if (hsw->hsw_ops->h_init)
			(*hsw->hsw_ops->h_init)();
	}

	ASSERT(sys_hatops != NULL);
	mutex_exit(&hat_mutex);

	/*
	 * Initialize any global state for the statistics handling.
	 * Hrm_lock protects the globally allocted memory
	 *	hrm_memlist and hrm_hashtab.
	 */
	mutex_init(&hrm_mlock, "hrm_mlock", MUTEX_DEFAULT, NULL);

	/*
	 * We grab the first hat for the kenrel,
	 * the above initialization loop initialized sys_hatops and kctx.
	 */
	hat_alloc(&kas, sys_hatops);
}

/*
 * Allocate a hat structure.
 * Called when an address space first uses a hat.
 * Links allocated hat onto the hat list for the address space (as->a_hat)
 */
struct hat *
hat_alloc(as, hatops)
	register struct as *as;
	register struct hatops *hatops;
{
	register struct hat *hat;
	struct hat *hat_gethat();

	mutex_enter(&hat_mutex);

	if ((hat = hat_gethat(as)) == NULL)
		panic("no hats");
	if (hatops == NULL)
		hatops = sys_hatops;

	hat->hat_op = hatops;
	hat->hat_as = as;
	hat->hat_next = NULL;
	hat_add(hat, as);
	mutex_exit(&hat_mutex);

	/*
	 * We drop the hat_mutex before doing the hat alloc operation
	 * to allow an mmu to do memory allocations.  The alloc
	 * operation should acquire the hat_mutex if it needs it.
	 */
	HATOP_ALLOC(hat, as);

	return (hat);
}

/*
 * Hat_setup, makes an address space context the current active one;
 * uses the default hat, calls the setup routine for the system mmu.
 */
struct as *
hat_setup(as, allocflag)
	struct as *as;
	int allocflag;
{
	struct as *oas;

	mutex_enter(&hat_mutex);

	if (as == NULL) {		/* kernel thread, use kernel context */
		printf("hat setup no as\n");	/* XXX - shouldn't happen */
		oas = HATOP_SETUP(&kas, HAT_DONTALLOC);
	} else
		oas = HATOP_SETUP(as, allocflag);

	curthread->t_mmuctx = 0;
	mutex_exit(&hat_mutex);
	return (oas);
}

/*
 * Free all of the mapping resources.
 * If a non-zero hat is passed, free only the resources used by that hat.
 */
void
hat_free(hat, as)
	register struct hat *hat;
	register struct as *as;
{
	int callhatfreestat = 0;

	ASSERT(AS_LOCK_HELD(as, &as->a_lock));

	mutex_enter(&hat_mutex);
	if (hat == NULL) {
		/*
		 * Free everything, called from as_free().
		 */
		while ((hat = as->a_hat) != NULL) {
			HATOP_FREE(hat, as);
			hat_sub(hat, as);
			hat_freehat(hat);
		}
		if (as->a_vbits)
			callhatfreestat++;
	} else {
		HATOP_FREE(hat, as);
		/*
		 * Don't free default hat until exit, which is done above.
		 */
		if (hat != as->a_hat) {
			hat_sub(hat, as);
			hat_freehat(hat);
		}
	}
	mutex_exit(&hat_mutex);

	if (callhatfreestat)
		hat_freestat(as, NULL);
}

/*
 * Duplicate the translations of and as into another newas
 */
int
hat_dup(as, newas)
	struct as *as, *newas;
{
	register struct hat *hat;
	register int	err = 0;

	mutex_enter(&hat_mutex);
	for (hat = as->a_hat; hat != NULL; hat = hat->hat_next) {
		if (err = HATOP_DUP(hat, as, newas)) {
			break;
		}
	}
	mutex_exit(&hat_mutex);
	return (err);
}


/*
 * Set up any translation structures, for the specified address space,
 * that are needed or preferred when the process is being swapped in.
 */
void
hat_swapin(as)
	struct as *as;
{
	struct hat *hat;

	mutex_enter(&hat_mutex);
	for (hat = as->a_hat; hat != NULL; hat = hat->hat_next) {
		HATOP_SWAPIN(hat, as);
	}
	mutex_exit(&hat_mutex);
}


/*
 * Free all of the translation resources, for the specified address space,
 * that can be freed while the process is swapped out. Called from as_swapout.
 */
void
hat_swapout(as)
	struct as *as;
{
	struct hat *hat;

	mutex_enter(&hat_mutex);
	for (hat = as->a_hat; hat != NULL; hat = hat->hat_next) {
		HATOP_SWAPOUT(hat, as);
	}
	mutex_exit(&hat_mutex);
}


/*
 * Make a mapping at addr to map page pp with protection prot.
 *
 * No locking at this level.  Hat_memload and hat_devload
 * are wrappers for xxx_pteload, where xxx is instance of
 * a hat module like the sun mmu.  Xxx_pteload is called from
 * machine dependent code directly.  The locking (acquiring
 * the hat_mutex) that is done in xxx_pteload allows both the
 * hat layer and the machine dependent code to work properly.
 */
void
hat_memload(hat, as, addr, pp, prot, attr)
	register struct hat *hat;
	register struct as *as;
	register caddr_t addr;
	register struct page *pp;
	register u_int prot;
	register int attr;
{
	ASSERT((as == &kas) || AS_LOCK_HELD(as, &as->a_lock));
	ASSERT(se_assert(&pp->p_selock));
	ASSERT(hat != NULL);

	if (pp->p_free)
		cmn_err(CE_PANIC,
			"hat_memload: loading a mapping to free page %x", pp);

	mutex_enter(&hat_mutex);
	HATOP_MEMLOAD(hat, as, addr, pp, prot, attr);
	mutex_exit(&hat_mutex);
}

/*
 * Cons up a struct pte using the device's pf bits and protection
 * prot to load into the hardware for address addr; treat as minflt.
 */
void
hat_devload(hat, as, addr, dp, pf, prot, attr)
	register struct hat *hat;
	register struct as *as;
	register caddr_t addr;
	register devpage_t *dp;
	register u_int pf;
	register u_int prot;
	register int attr;
{
	int mempage = 0;

	/*
	 * XXX - ASSERT((as == &kas) || RW_READ_HELD(&as->a_lock));
	 *
	 * Some graphics drivers call this from timeout routines
	 * to load translations for an arbitrary address space and they
	 * don't have the address space locked. They can't lock it because
	 * it might disappear out from under them while they're trying to
	 * acquire the lock. They do, however, have a private lock, which
	 * protects the segment containing the addr and thus protects the
	 * address space from being destroyed. This is good enough for now.
	 * For the longer term need to have a way to acquire an address
	 * space from an arbitrary context.
	 */

	ASSERT(hat != NULL);

	/*
	 * If the request is to load a page which is really something
	 * for which we have a struct page (that is, real memory), then
	 * we must be sure we maintain cache consistency.  However, we
	 * don't want to maintain such consistency for processes just
	 * running through physical memory, so we only pass along the
	 * page struct if it's not in a transition state.  This is why
	 * we use page_numtopp_nowait instead of page_numtopp here.  This
	 * should fix some readers of /dev/mem, but also allow those
	 * using the window system lock structures to work right too.
	 * If there is no struct page, we use the passed in devpage
	 * (which could be NULL). Note: pf should contain only the
	 * physical page number at this point, no extra bits.
	 */
	if (pf_is_memory(pf)) {
		/*
		 * Acquire the "shared lock on the page
		 */
		dp = (devpage_t *)
			page_numtopp_nowait(pf, SE_SHARED);
		mempage++;
	}

	mutex_enter(&hat_mutex);
	HATOP_DEVLOAD(hat, as, addr, dp, pf, prot, attr);
	mutex_exit(&hat_mutex);

	/*
	 * Now, release lock on the page.
	 */
	if (mempage && dp)
		page_unlock((struct page *)dp);
}

/*
 * Release one hardware address translation lock on the given address.
 */
void
hat_unlock(hat, as, addr)
	struct hat *hat;
	struct as *as;
	caddr_t addr;
{
	ASSERT(as == &kas || AS_LOCK_HELD(as, &as->a_lock));
	ASSERT(hat != NULL);

	mutex_enter(&hat_mutex);
	HATOP_UNLOCK(hat, as, addr);
	mutex_exit(&hat_mutex);
}

/*
 * Validate a mapping using a cached translation.
 */
faultcode_t
hat_fault(hat, addr)
	register struct hat *hat;
	caddr_t addr;
{
	register struct as *as;
	faultcode_t retval = 0;

	/*
	 * If the fault is in the kernel's part of the as,
	 * always take the long path.
	 */
	if ((u_int)addr >= KERNELBASE)
		return (FC_NOMAP);

	mutex_enter(&hat_mutex);

	/* if no hat is passed in the system mmu is the default */
	if (hat == NULL) {
		as = (ttoproc(curthread))->p_as;
		hat = as->a_hat;
	}

	retval = HATOP_FAULT(hat, addr);
	if (retval == 0) {
		klwp_t *lwp = ttolwp(curthread);
		if (lwp != NULL)
			lwp->lwp_ru.minflt++;
		CPU_STAT_ADDQ(CPU, cpu_vminfo.hat_fault, 1);
	}

	mutex_exit(&hat_mutex);

	return (retval);
}

/*
 * Change the protections in the virtual address range
 * given to the specified virtual protection.  If
 * vprot == ~PROT_WRITE, then all the write permission
 * is taken away for the current translations, else if
 * vprot == ~PROT_USER, then all the user permissions
 * are taken away for the current translations, otherwise
 * vprot gives the new virtual protections to load up.
 *
 * addr and len must be MMU_PAGESIZE aligned.
 */
void
hat_chgprot(as, addr, len, vprot)
	struct as *as;
	caddr_t addr;
	u_int len;
	u_int vprot;
{
	struct hat *hat;

	ASSERT(AS_READ_HELD(as, &as->a_lock));

	mutex_enter(&hat_mutex);
	for (hat = as->a_hat; hat != NULL; hat = hat->hat_next) {
		HATOP_CHGPROT(hat, as, addr, len, vprot);
	}
	mutex_exit(&hat_mutex);
}


/*
 * Unload all the mappings in the range [addr..addr+len).
 */
void
hat_unload(as, addr, len)
	register struct as *as;
	register caddr_t addr;
	register u_int len;
{
	register struct hat *hat;

	/*
	 * Would like to assert the following but we have segments
	 * drivers that take faults in adress space A and remove
	 * mappings in address space B.  Address space B may
	 * have no lock at that point so the segments doing this
	 * sort of operation must protect themselves by a having a
	 * lock that must be held for the duration of segment
	 * operation. This keeps the segment and the as from
	 * disappearing by an unmap or free; see a similar comment
	 * devload.
	 *
	 * ASSERT(as == &kas || AS_LOCK_HELD(as, &as->a_lock));
	 */

	mutex_enter(&hat_mutex);

	for (hat = as->a_hat; hat != NULL; hat = hat->hat_next) {
		HATOP_UNLOAD(hat, as, addr, len);
	}

	mutex_exit(&hat_mutex);
}

/*
 * Synchronize all the mappings in the range [addr..addr+len).
 */
void
hat_sync(as, addr, len, flags)
	register struct as *as;
	register caddr_t addr;
	register u_int len;
	register u_int flags;
{
	register struct hat *hat;

	ASSERT(as == &kas || AS_LOCK_HELD(as, &as->a_lock));

	mutex_enter(&hat_mutex);

	for (hat = as->a_hat; hat != NULL; hat = hat->hat_next) {
		HATOP_SYNC(hat, as, addr, len, flags);
	}

	mutex_exit(&hat_mutex);
}

/*
 * Remove all mappings to page 'pp'.
 */
void
hat_pageunload(pp)
	register struct page *pp;
{
	register struct hat *hat;
	register struct hment *hme;

	ASSERT(se_assert(&pp->p_selock));

	mutex_enter(&hat_mutex);
	while ((hme = pp->p_mapping) != NULL) {
		hat = &hats[hme->hme_hat];
		HATOP_PAGEUNLOAD(hat, pp, hme);
	}
	ASSERT(pp->p_mapping == NULL);
	mutex_exit(&hat_mutex);
}

/*
 * synchronize software page struct with hardware,
 * zeros the reference and modified bits
 */
void
hat_pagesync(pp, clearflag)
	register struct page *pp;
	u_int clearflag;
{
	register struct hat *hat;
	register struct hment *hme;

	/* ASSERT(se_assert(&pp->p_selock)); */

	mutex_enter(&hat_mutex);
	for (hme = pp->p_mapping; hme; hme = hme->hme_next) {
		hat = &hats[hme->hme_hat];
		HATOP_PAGESYNC(hat, pp, hme, clearflag);
	}
	mutex_exit(&hat_mutex);
}

/*
 * Make all mappings to page 'pp' non-cached,
 * This is permanent as long as the page identity remains the same.
 */
void
hat_pagecachectl(pp, flag)
	struct page *pp;
	u_int flag;
{
	register struct hat *hat;
	register struct hment *hme;

	ASSERT(se_assert(&pp->p_selock));

	mutex_enter(&hat_mutex);

	if (flag & HAT_TMPNC)
		PP_SETTNC(pp);
	else
		PP_SETNC(pp);

	for (hme = pp->p_mapping; hme; hme = hme->hme_next) {
		hat = &hats[hme->hme_hat];
		HATOP_PAGECACHECTL(hat, pp, hme, flag);
	}
	mutex_exit(&hat_mutex);
}


/*
 * Get the page frame number for a particular kernel virtual address.
 */
u_int
hat_getkpfnum(addr)
	register caddr_t addr;
{
	u_int pfnum;

	/* system hat is always first on hat list for an address space */
	register struct hat *hat = kas.a_hat;

	mutex_enter(&hat_mutex);
	pfnum = HATOP_GETKPFNUM(hat, addr);
	mutex_exit(&hat_mutex);
	return (pfnum);
}

/*
 * Get the page frame number for a particular user virtual address.
 * Walk the hat list for the address space and call the getpfnum
 * op for each one; the first one to return a non-zero value is used
 * since they should all point to the same page.
 */
u_int
hat_getpfnum(as, addr)
	register struct as *as;
	register caddr_t addr;
{
	register struct hat *hat;
	u_int pf;

	mutex_enter(&hat_mutex);

	for (hat = as->a_hat; hat != NULL; hat = hat->hat_next) {
		pf = HATOP_GETPFNUM(hat, as, addr);
		if (pf != NULL) {
			mutex_exit(&hat_mutex);
			return (pf);
		}
	}

	mutex_exit(&hat_mutex);
	return (NULL);
}

/*
 * Return the number of mappings to a particular page.
 * This number is an approximation of the number of
 * number of people sharing the page.
 */
hat_pageshare(pp)
	struct page *pp;
{
	register struct hment *hme;
	register int i = 0;

	mutex_enter(&hat_mutex);
	for (hme = pp->p_mapping; hme; hme = hme->hme_next)
		i++;
	mutex_exit(&hat_mutex);
	return (i);
}

/*
 * It would be nice if other parity recovery schemes used this mechanism.
 */

#define	ASCHUNK	64

static void
hat_kill_procs_wakeup(hat_kill_procs_cvp)
	kcondvar_t *hat_kill_procs_cvp;
{
	mutex_enter(&hat_mutex);
	cv_broadcast(hat_kill_procs_cvp);
	mutex_exit(&hat_mutex);
}

/*
 * Kill process(es) that use the given page. (Used for parity recovery)
 * If we encounter the kernel's address space, give up (return -1).
 * Otherwise, we return 0.
 */
hat_kill_procs(pp, addr)
	page_t	*pp;
	caddr_t	addr;
{
	register struct hment *hme;
	register struct hat *hat;
	struct	as	*as;
	struct	proc	*p;
	struct	as	*as_array[ASCHUNK];
	int	loop	= 0;
	int	opid	= -1;
	int	i;

again:
	mutex_enter(&hat_mutex);
	if (pp->p_mapping) {
		bzero((caddr_t)&as_array[0], ASCHUNK * sizeof (int));
		for (i = 0; i < ASCHUNK; i++) {
			hme = pp->p_mapping;
			hat = &hats[hme->hme_hat];
			as = hat->hat_as;

			/*
			 * If the address space is the kernel's, then fail.
			 * The only thing to do with corrupted kernel memory
			 * is die.  The caller is expected to panic if this
			 * is true.
			 */
			if (as == &kas) {
				mutex_exit(&hat_mutex);
				printf("parity error: ");
				printf("kernel address space\n");
				return (-1);
			}
			as_array[i] = as;

			if (hme->hme_next)
				hme = hme->hme_next;
			else
				break;
		}
	}
	mutex_exit(&hat_mutex);

	for (i = 0; i < ASCHUNK; i++) {

		as = as_array[i];
		if (as == NULL)
			break;

		/*
		 * Note that more than one process can share the
		 * same address space, if vfork() was used to create it.
		 * This means that we have to look through the entire
		 * process table and not stop at the first match.
		 */
		mutex_enter(&pidlock);
		for (p = practive; p; p = p->p_next) {
			k_siginfo_t siginfo;

			if (p->p_as == as) {
				/* limit messages about same process */
				if (opid != p->p_pid) {
					printf("parity error: killing pid %d\n",
					    p->p_pid);
					opid =  p->p_pid;
					uprintf("pid %d killed: parity error\n",
					    p->p_pid);
				}

				bzero((caddr_t)&siginfo, sizeof (siginfo));
				siginfo.si_addr = addr;
				siginfo.si_signo = SIGBUS;
				/*
				 * the following code should probably be
				 * something from siginfo.h
				 */
				siginfo.si_code = FC_HWERR;

				mutex_enter(&p->p_lock);
				sigaddq(p, NULL, &siginfo, KM_NOSLEEP);
				mutex_exit(&p->p_lock);
			}
		}
		mutex_exit(&pidlock);
	}

	/*
	 * Wait for previously signaled processes to die off,
	 * thus removing their mappings from the mapping list.
	 */
	timeout(hat_kill_procs_wakeup, (caddr_t)&hat_kill_procs_cv, HZ);

	mutex_enter(&hat_mutex);
	cv_wait(&hat_kill_procs_cv, &hat_mutex);
	mutex_exit(&hat_mutex);

	/*
	 * More than ASCHUNK mappings on the list for the page,
	 * loop to kill off the rest of them.  This will terminate
	 * with failure if there are more than ASCHUNK*20 mappings
	 * or a process will not die.
	 */
	if (pp->p_mapping) {
		loop++;
		if (loop > 20)
			return (-1);
		goto again;
	}

	return (0);
}

/*
 * Add a hat to the address space hat list
 * The main mmu hat is always allocated at the time the address space
 * is created. It is always the first hat on the list.  All others
 * are added after it.
 */
void
hat_add(hat, as)
	struct hat *hat;
	struct as *as;
{
	struct hat *nhat;

	ASSERT(MUTEX_HELD(&hat_mutex));

	if (as->a_hat == NULL)
		as->a_hat = hat;
	else {
		nhat = as->a_hat->hat_next;
		hat->hat_next = nhat;
		as->a_hat->hat_next = hat;
	}
}

void
hat_sub(hat, as)
	struct hat *hat;
	struct as *as;
{
	ASSERT(MUTEX_HELD(&hat_mutex));

	if (as->a_hat == hat) {
		as->a_hat = as->a_hat->hat_next;
	} else {
		struct hat *prv, *cur;
		for (prv = as->a_hat, cur = as->a_hat->hat_next;
		    cur != NULL;
		    cur = cur->hat_next) {
			if (cur == hat) {
				prv->hat_next = cur->hat_next;
				return;
			} else
				prv = cur;
		}
		panic("no hat to remove");
	}
}


/*
 * generic routines for manipulating the mapping list of a page.
 */

/*
 * Enter a hme on the mapping list for page pp
 */
void
hme_add(hme, pp)
	register struct hment *hme;
	register struct page *pp;
{
	ASSERT(MUTEX_HELD(&hat_mutex));

	/* XXX - put noconsist mappings at the beginning of the list */

	hme->hme_page = pp;
	if (pp->p_mapping) {
		hme->hme_next = pp->p_mapping;
		pp->p_mapping = hme;
	} else  {
		hme->hme_next = NULL;
		pp->p_mapping = hme;
	}

#ifdef TRACE
	{
		struct as *as;
		struct hment *tme;
		register struct hat *hat;
		int depth = 0;
		int nc_bit = 0;

		for (tme = pp->p_mapping; tme != (struct hment *)NULL;
			tme = tme->hme_next) {
			depth += 1;
		}
		if (depth > 1) {
			nc_bit = PP_ISNC(pp);
			hat = &hats[hme->hme_hat];
			as = hat->hat_as;
			TRACE_5 (TR_FAC_VM, TR_HME_ADD,
				"hme_add:pp %x vp %x depth %d as %x nc_bit %x",
				pp, pp->p_vnode, depth, as, nc_bit);
		}
	}
#endif /* TRACE */
}

/*
 * remove a hme from the mapping list for page pp
 */
void
hme_sub(hme, pp)
	register struct hment *hme;
	register struct page *pp;
{
	register struct hment *tme;
	register struct hment **phme;
	int found = 0;

	ASSERT(MUTEX_HELD(&hat_mutex));
	ASSERT(hme->hme_page == pp);

	if (pp->p_mapping == NULL)
		panic("hme_remove - no mappings");

	tme = pp->p_mapping;
	phme = &pp->p_mapping;
	do {
		if (tme == hme) {
			*phme = tme->hme_next;
			found = 1;
			break;
		} else
			phme = &tme->hme_next;
	} while ((tme = tme->hme_next) != NULL);

	if (!found)
		panic ("hme_remove - hme not on list");

	/*
	 * zero out the entry
	 */
	hme->hme_next = NULL;
	hme->hme_hat = NULL;
	hme->hme_page = (struct page *)NULL;

#ifdef TRACE
	{
		struct as *as;
		struct hat *hat;
		int depth = 0;
		int nc_bit = 0;

		for (tme = pp->p_mapping; tme != (struct hment *)NULL;
		    tme = tme->hme_next) {
			depth += 1;
		}
		if (depth > 1) {
			nc_bit = PP_ISNC(pp);
			hat = &hats[hme->hme_hat];
			as = hat->hat_as;
			TRACE_5 (TR_FAC_VM, TR_HME_SUB,
				"hme_sub:pp %x vp %x depth %d as %x nc_bit %x",
				pp, pp->p_vnode, depth, as, nc_bit);
		}
	}
#endif /* TRACE */
}

/*
 * Get a hat structure from the freelist
 */
struct hat *
hat_gethat()
{
	struct hat *hat;

	ASSERT(MUTEX_HELD(&hat_mutex));

	if ((hat = hatfree) == NULL)	/* "shouldn't happen" */
		panic ("out of hats\n");

	hatfree = hat->hat_next;
	hat->hat_next = NULL;

	return (hat);
}

void
hat_freehat(hat)
	register struct hat *hat;
{
	int i;

	ASSERT(MUTEX_HELD(&hat_mutex));
	hat->hat_op = (struct hatops *)NULL;
	hat->hat_as = (struct as *)NULL;

	for (i = 0; i < HAT_PRIVSIZ; i++)
		hat->hat_data[i] = 0;

	hat->hat_next = hatfree;
	hatfree = hat;
}

/*
 * hat_probe returns 1 if the translation for the address 'addr' is
 * loaded, zero otherwise.
 *
 * hat_probe should be used only for advisorary purposes because it may
 * occasionally return the wrong value. The implementation must guarantee that
 * returning the wrong value is a very rare event. hat_probe is used
 * to implement optimizations in the segment drivers.
 *
 * hat_probe doesn't acquire hat_mutex.
 */
int
hat_probe(hat, as, addr)
	struct hat	*hat;
	struct as	*as;
	caddr_t		addr;
{
	return (HATOP_PROBE(hat, as, addr));
}
