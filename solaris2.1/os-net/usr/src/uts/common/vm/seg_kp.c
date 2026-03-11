/*
 * Copyright (c) 1989 by Sun Microsystems, Inc.
 */

#ident	"@(#)seg_kp.c	1.21	92/09/09 SMI"

/*
 * segkp is a segment driver that adminsters the allocation and deallocation
 * of pageable variable size chunks of kernel virtual address space. Each
 * allocated resource is page-aligned.
 *
 * The user may specify whether the resource should be initialized to 0,
 * include a redzone, or locked in memory.
 *
 * Currently 2 uses are perceived: the uarea and the lwp_data. The later is a
 * structure which includes a kernel thread stack, the lwp data structure, and
 * the per thread class specific structure.
 *
 * Note: This will be replacing the seg_u driver. And until there is more
 * restructuring of the kernel the chunks will swappable but not pageable
 */

#include "sys/types.h"
#include "sys/t_lock.h"
#include "sys/thread.h"
#include "sys/param.h"
#include "sys/errno.h"
#include "sys/sysmacros.h"
#include "sys/systm.h"
#include "sys/buf.h"
#include "sys/mman.h"
#include "sys/vnode.h"
#include "sys/cmn_err.h"
#include "sys/debug.h"
#include "sys/tuneable.h"
#include "sys/inline.h"
#include "sys/kmem.h"
#include "sys/machparam.h"
#include "sys/map.h"
#include "sys/debug.h"
#include "sys/pte.h"
#include "sys/swap.h"
#include "sys/proc.h"

#include "vm/anon.h"
#include "vm/rm.h"
#include "vm/page.h"
#include "vm/seg.h"
#include "vm/as.h"
#include "vm/seg_kp.h"
#include "sys/swap.h"
#include "sys/proc.h"
#include "sys/mmu.h"
#include "sys/cred.h"
#include "vm/hat.h"

extern struct as kas;

extern kcondvar_t rm_cv;

#define	PALIGNED(x) (!((u_int)x & PAGEOFFSET))
#define	mapped_len(len, flags) (flags & KPD_HASREDZONE ? len - ptob(1) : len)
#define	KP_PROT (PROT_READ | PROT_WRITE)
/*
 * Private flags for segkp
 */
#define	KPD_WRITEDIRTY 0x20000000

#ifdef	STACK_GROWTH_DOWN

#define	KPD_REDZONE(kpd) (0)
#define	stom(v, flags)	\
	((flags & KPD_HASREDZONE) ? (v) + ptob(1) : (v))
#define	mtos(v)	\
	((flags & KPD_HASREZONE) ? (v) - ptob(1) : (v))

#else	STACK_GROWTH_DOWN

#define	KPD_REDZONE(kpd) (btop(kpd->len) - 1)
#define	stom(v)	(v)
#define	mtos(v)	(v)

#endif	STACK_GROWTH_DOWN

/*
 * Private seg op routines - note not all have been implemented
 */
#if defined(__STDC__)

static void	segkp_badop();
faultcode_t segkp_fault(struct hat *, struct seg *, caddr_t, u_int,
		enum fault_type, enum seg_rw);
static faultcode_t segkp_faulta(struct seg *, caddr_t);
static int	segkp_checkprot(struct seg *, caddr_t, u_int, u_int);
static int	segkp_kluster(struct seg *, caddr_t, int);
static void	segkp_dump(struct seg *);

#else

static void	segkp_badop();
static faultcode_t segkp_faulta(/* seg, addr */);
static int	segkp_checkprot(/* seg, addr, len, prot */);
static int	segkp_kluster(/* seg, addr, delta */);
static void	segkp_dump(/* seg */);

#endif /* __STDC__ */

/*
 * Routines internal to the implmentation
 */
#if defined(__STDC__)

static caddr_t	segkp_get_internal(struct seg *, u_int, u_int,
		    struct segkp_data **);
static void	segkp_release_internal(struct seg *, caddr_t,
		    struct segkp_data *, u_int);
static caddr_t	segkp_getvm(struct seg *, u_int, int);
static int	segkp_freevm(struct seg *, caddr_t, int);
static int	segkp_unlock(struct hat *, struct seg *, caddr_t, u_int,
		    struct segkp_data *, u_int);
static int	segkp_load(struct hat *, struct seg *, caddr_t, u_int,
		    struct segkp_data *, int);
static struct	segkp_data *find_entrybyvaddr(struct seg *, caddr_t);
static void	segkp_initalloc(struct segkp_segdata *, caddr_t, u_int, u_int);
static void	insert_kpd(struct seg *, struct segkp_data *);
static void	delete_kpd(struct seg *, struct segkp_data *);
#else

static caddr_t	segkp_get_internal(/* seg, len, flags, cookie */);
static void	segkp_release_internal(/*seg, vaddr, kpd, len*/);
static caddr_t	segkp_getvm(/* seg, size, wait_flag */);
static int	segkp_freevm(/* seg, base, len */);
static int	segkp_unlock(/* hat, seg, vaddr, len, kpd, flags */);
static int	segkp_load(/* hat, seg, vaddr, len, kpd, flags */);
static struct	segkp_data *find_entrybyvaddr(/* seg, vaddr */);
static void	segkp_initalloc(/* kpsd, base, size, nchunks */);
static void	insert_kpd(/* seg, kpd */);
static void	delete_kpd(/* seg, kpd */);
#endif /* __STDC__ */

static int segkp_debug = 0;
static int nbuckets = 100;

#define	SEGKP_BADOP(t)	(t(*)())segkp_badop

static struct	seg_ops segkp_ops = {
	SEGKP_BADOP(int),		/* dup */
	SEGKP_BADOP(int),		/* unmap */
	segkp_badop,			/* free */
	segkp_fault,
	SEGKP_BADOP(faultcode_t),	/* faulta */
	SEGKP_BADOP(int),		/* setprot */
	segkp_checkprot,
	segkp_kluster,
	SEGKP_BADOP(u_int),		/* swapout */
	SEGKP_BADOP(int),		/* sync */
	SEGKP_BADOP(int),		/* incore */
	SEGKP_BADOP(int),		/* lockop */
	SEGKP_BADOP(int),		/* getprot */
	SEGKP_BADOP(off_t),		/* getoffset */
	SEGKP_BADOP(int),		/* gettype */
	SEGKP_BADOP(int),		/* getvp */
	SEGKP_BADOP(int),		/* advise */
	segkp_dump,			/* dump */
};

#define	NSEGKP_FREELISTS 10 	/* the number of pools */
#define	SEGKP_MAXCACHE 15	/* max number of elements allowed in pool */

int nsegkp_freelists = NSEGKP_FREELISTS;
int segkp_maxcache = SEGKP_MAXCACHE;

/*
 * The elements on the freelist all have the same len and flags value.
 * The freelists are kept in segkp so that segkp may free up
 * locked down memory if necessary. The cookie passed to the client is
 * an index into the freelist array.
 */
struct segkp_freelist  {
	kmutex_t kpf_lock;		/* per hash lock */
	struct segkp_data *kpf_list;	/* list of kpd's */
	int kpf_max;			/* max no. of elements allowed */
	int kpf_count;			/* current no. of elments */
	int kpf_inuse;			/* list inuse */
	struct seg *kpf_seg;		/* segment */
	u_int kpf_flags;		/* seg_kp flag value */
	u_int kpf_len;			/* len of resource */
};
static struct segkp_freelist *segkp_freelist;

static void
segkp_badop()
{
	cmn_err(CE_PANIC, "segkp_badop");
	/* NOTREACHED */
}

/*
 * Allocate the segment specific private data struct and fill it in
 * with the per kp segment mutex, anon ptr. array and hash table.
 */
int
segkp_create(seg, nelem)
	register struct seg *seg;
	int nelem;
{
	struct segkp_segdata *kpsd;
	int np;

	ASSERT(seg != NULL && seg->s_as == &kas);
	ASSERT(RW_WRITE_HELD(&seg->s_as->a_lock));

	if (!PALIGNED(seg->s_size))
		cmn_err(CE_PANIC, "segkp_create: size not page aligned");

	np = btop(seg->s_size);
	if ((kpsd = (struct segkp_segdata *)
	    kmem_zalloc(sizeof (struct segkp_segdata), KM_NOSLEEP)) == 0) {
		cmn_err(CE_PANIC,
		    "segkp_create: unable to allocate segment private data");
	}

	mutex_init(&kpsd->kpsd_lock, "segkp lock", MUTEX_DEFAULT, NULL);

	if ((kpsd->kpsd_anon = (struct anon **)
	    kmem_zalloc(sizeof (struct anon *) * np, KM_NOSLEEP)) == 0) {
		cmn_err(CE_PANIC,
		    "segkp_create: unable to allocate anon array");
	}

	if ((kpsd->kpsd_hash = (struct segkp_data **)
	    kmem_zalloc(nbuckets *
	    sizeof (struct segkp_data *), KM_NOSLEEP)) == 0) {
		cmn_err(CE_PANIC,
		    "segkp_create: unable to allocate hash table");
	}
	kpsd->kpsd_pperbucket = (np + nbuckets - 1) / nbuckets;
	segkp_initalloc(kpsd, seg->s_base, seg->s_size, nelem);
	if ((segkp_freelist = (struct segkp_freelist *)kmem_zalloc(
	    nsegkp_freelists * sizeof (struct segkp_freelist),
	    KM_NOSLEEP)) == 0)
		cmn_err(CE_PANIC, "segkp_create: unable to allocate cache");
	seg->s_data = (void *)kpsd;
	seg->s_ops = &segkp_ops;
	return (0);
}


void *
segkp_cache_init(seg, maxsize, len, flags)
	struct seg * seg;
	int maxsize;
	u_int len;
	u_int flags;
{
	int i;

	if ((flags & KPD_NO_ANON) && !(flags & KPD_LOCKED))
		return ((void *)-1);

	for (i = 0; i < nsegkp_freelists; i++) {
		if (segkp_freelist[i].kpf_inuse)
			continue;
		else {
			segkp_freelist[i].kpf_inuse = 1;
			segkp_freelist[i].kpf_max = maxsize;
			segkp_freelist[i].kpf_flags = flags;
			segkp_freelist[i].kpf_seg = seg;
			segkp_freelist[i].kpf_len = len;
			return ((void *)i);
		}
	}
	return ((void *)-1);
}

/*
 * There are 2 entries into segkp_get_internal. The first includes a cookie
 * used to access a pool of cached segkp resources. The second does not
 * use the cache.
 */
caddr_t
segkp_get(seg, len, flags)
	struct seg *seg;
	u_int len;
	u_int flags;
{
	struct segkp_data *kpd = NULL;

	if (segkp_get_internal(seg, len, flags, &kpd) != NULL) {
		kpd->cookie = -1;
		return (stom(kpd->base, flags));
	}
	return (NULL);
}

int cache_on = 1;

caddr_t
segkp_cache_get(cookie)
	void *cookie;
{
	struct segkp_freelist *freelist = NULL;
	struct segkp_data *kpd = NULL;
	int index = (int)cookie;
	struct seg* seg;
	u_int len;
	u_int flags;

	if (index >= 0 && index < nsegkp_freelists) {
		freelist = &segkp_freelist[index];
		mutex_enter(&freelist->kpf_lock);
		seg = freelist->kpf_seg;
		len = freelist->kpf_len;
		flags = freelist->kpf_flags;
		if (freelist->kpf_list != NULL && cache_on) {
			kpd = freelist->kpf_list;
			freelist->kpf_list = freelist->kpf_list->next;
			kpd->next = NULL;
			freelist->kpf_count--;
			mutex_exit(&freelist->kpf_lock);
			insert_kpd(seg, kpd);
			return (stom(kpd->base, flags));
		}
		mutex_exit(&freelist->kpf_lock);
		if (segkp_get_internal(seg, len, flags, &kpd) != NULL) {
			kpd->cookie = index;
			return (stom(kpd->base, flags));
		}
	}
	return (NULL); /* invalid cookie or no memory */

}

/*
 * This does the real work of segkp allocation.
 * Return to client base addr. len must be page-aligned. A null value is
 * returned if there are no more vm resources (e.g. pages, swap). The len
 * and base recorded in the private data structure include the redzone
 * and the redzone length (if applicable). If the user requests a redzone
 * either the first or last page is left unmapped depending whether stacks
 * grow to low or high memory.
 * Anon resources reserved but allocated a page at a time. When the
 * resource is released some anon pages may be in the middle of i/o.
 * Consquently that anon page is not freed. However it that anon page
 * lies in the range of another allocation then anon_free is called for
 * that page and anon_free may block if the page is not quiescent.
 *
 * The client may also specify a no-wait flag. If that is set then the
 * request will choose a non-blocking path when requesting resources.
 * The default is make the client wait.
 */
static caddr_t
segkp_get_internal(seg, len, flags, tkpd)
	struct seg *seg;
	u_int len;
	u_int flags;
	struct segkp_data **tkpd;
{
	struct segkp_segdata	*kpsd = (struct segkp_segdata *)seg->s_data;
	struct segkp_data	*kpd;
	caddr_t vbase = NULL;	/* always first virtual, may not be mapped */
	int np = 0;		/* number of pages in the resource */
	struct anon **anonp;	/* ptr to first anon ptr for resource */
	int i;
	caddr_t va;
	extern int segkp_debug;
	u_int pages = 0;
	int will_wait = 1;	/* assume client will want to wait for res. */

	if (!PALIGNED(len))
		cmn_err(CE_PANIC, "segkp_get: len is not page-aligned");

	if ((flags & KPD_NO_ANON) && !(flags & KPD_LOCKED))
		return (NULL);

	if (flags & KPD_NOWAIT)
		will_wait = 0;

	if ((kpd = (struct segkp_data *)kmem_zalloc(
	    sizeof (struct segkp_data),
	    will_wait ? KM_SLEEP : KM_NOSLEEP)) == 0)
		return (NULL);

	/*
	 * Fix up the len to reflect the REDZONE if applicable
	 */
	if (flags & KPD_HASREDZONE) {
		np = btop(len) + 1;
		len = len + ptob(1);
	} else
		np = btop(len);

	if ((vbase = segkp_getvm(seg, len, will_wait)) == 0) {
		kmem_free(kpd, sizeof (struct segkp_data));
		return (NULL);
	}

	/* If locking, reserve physical memory */
	if (flags & KPD_LOCKED) {
		pages = btop(mapped_len(len, flags));
		mutex_enter(&freemem_lock);
		if (availrmem - pages < tune.t_minarmem) {
			mutex_exit(&freemem_lock);
			if (segkp_debug)
				printf("segkp_get: no availrmem\n");
			segkp_freevm(seg, vbase, len);
			kmem_free(kpd, sizeof (struct segkp_data));
			return (NULL);
		}
		availrmem -= pages;
		mutex_exit(&freemem_lock);
	}

	/*
	 * Reserve sufficient swap space for this vm resource.  We'll
	 * actually allocate it in the loop below, but reserving it
	 * here allows us to back out more gracefully than if we
	 * had an allocation failure in the body of the loop.
	 *
	 * Note that we don't need swap space for the red zone page.
	 */
	if (!(flags & KPD_NO_ANON)) {
		if (anon_resv(mapped_len(len, flags)) == 0) {
			if (flags & KPD_LOCKED) {
				mutex_enter(&freemem_lock);
				availrmem += pages;
				mutex_exit(&freemem_lock);
			}
			if (segkp_debug)
				printf("segkp_get: no swap space available\n");
			segkp_freevm(seg, vbase, len);
			kmem_free(kpd, sizeof (struct segkp_data));
			return (NULL);
		}
		kpd->anon = anonp =
		    &kpsd->kpsd_anon[(vbase - seg->s_base) / ptob(1)];
		kpd->pp = NULL;
		TRACE_5 (TR_FAC_VM, TR_ANON_SEGKP, "anon segkp:%u %u %u %u %u",
		    kpd, curproc->p_pid, vbase, mapped_len(len, flags), 1);
	} else {
		kpd->anon = anonp = NULL;
		if ((kpd->pp = (page_t **)kmem_zalloc(
		    np*sizeof (page_t *),
		    will_wait ? KM_SLEEP : KM_NOSLEEP)) == NULL) {
			segkp_freevm(seg, vbase, len);
			kmem_free(kpd, sizeof (struct segkp_data));
			return (NULL);
		}
	}

	/*
	 * Allocate page and anon resources for the virtual address range
	 * except the redzone
	 */
	for (i = 0, va = vbase; i < np; i++, va += ptob(1)) {
		page_t			*pl[2];
		struct vnode		*vp;
		u_int			off;
		int err;
		page_t			*pp = NULL;

		/*
		 * If this page is the red zone page, we don't need swap
		 * space for it.  Note that we skip over the code that
		 * establishes MMU mappings, so that the page remains
		 * invalid.
		 */
		if ((flags & KPD_HASREDZONE) && KPD_REDZONE(kpd) == i) {
			if (flags & KPD_NO_ANON)
				kpd->pp[i] = NULL;
			continue;
		}

		/*
		 * It was previously in use. Do a free to insure that it
		 * is okay to use.
		 */
		if (anonp != NULL) {
			if (anonp[i] != NULL) {
				anon_free(&anonp[i], ptob(1));
				anon_unresv(ptob(1));
				TRACE_5 (TR_FAC_VM,
				    TR_ANON_SEGKP, "anon segkp:%u %u %u %u %u",
				    kpd, curproc->p_pid, va, ptob(1), 0);
			}

			if ((anonp[i] = anon_alloc()) == NULL)
				cmn_err(CE_PANIC,
				    "segkp_get: swap allocation failure");

			/*
			 * Determine the "vp" and "off" of the anon slot.
			 */
			anlock_enter(anonp[i]);
			swap_xlate(anonp[i], &vp, &off);
			/*
			 * Create a page with the specified identity.  The
			 * page is returned with the "shared" lock held.
			 */
			err = VOP_GETPAGE(vp, (offset_t)off, PAGESIZE,
			    (u_int *)NULL, pl, PAGESIZE, seg, va, S_CREATE,
			    kcred);
			anlock_exit(anonp[i]);
			if (err) {
				/*
				 * XXX - This should not fail.
				 */
				cmn_err(CE_PANIC, "segkp_get: no pages");
			}
			pp = pl[0];
		} else {
			extern struct vnode kvp;

			if (page_exists(&kvp, (u_int)va))
				cmn_err(CE_PANIC, "segkp_get: page exists");

			if ((pp = page_create(&kvp, (u_int)va, PAGESIZE,
			    will_wait ? PG_WAIT : PG_EXCL)) == NULL) {
				/*
				 * Legitimize resource; then destroy it.
				 * Easier than trying to unwind here.
				 */
				kpd->flags = flags;
				kpd->base = vbase;
				kpd->len = len;
				segkp_release_internal(seg, vbase, kpd,
				    va - vbase);
				return (NULL);
			} else
				page_io_unlock(pp);
		}

		/*
		 * Mark the page for long term keep by setting
		 * `p_lckcnt' field in the page structure.
		 */
		if (flags & KPD_LOCKED) {
			if (!page_pp_lock(pp, 0, 1))
				cmn_err(CE_PANIC,
				    "segkp_get: attempt to lock page failed");
		}

		/*
		 * Load and lock an MMU translation for the page.
		 */
		hat_memload(seg->s_as->a_hat, seg->s_as, va, pp, KP_PROT,
			flags & KPD_LOCKED ? HAT_LOCK : HAT_LOAD);

		if (flags & KPD_NO_ANON)
			kpd->pp[i] = pp;

		/*
		 * Now, release lock on the page.
		 */
		page_unlock(pp);
	}

	if (flags & KPD_ZERO) {
		if (find_entrybyvaddr(seg, stom(vbase, flags))) {
			debug_enter((char *)NULL);
		}
		bzero(stom(vbase, flags), mapped_len(len, flags));
	}

	kpd->flags = flags;
	kpd->base = vbase;
	kpd->len = len;
	insert_kpd(seg, kpd);
	*tkpd = kpd;
	return (stom(kpd->base, flags));
}

/*
 * Presently not called by anyone
 */
int segkp_free_count;
int segkp_nfree = 0;
int segkp_free_fctr = 3;
int
segkp_free_caches()
{
	int i;
	struct segkp_freelist *fp;
	struct segkp_data *kpd;

	segkp_free_count++;
	for (i = 0; i < nsegkp_freelists; i++) {
		fp = &segkp_freelist[i];
		mutex_enter(&fp->kpf_lock);
		if (!fp->kpf_inuse || fp->kpf_count == 0) {
			mutex_exit(&fp->kpf_lock);
			continue;
		}
		segkp_nfree = (fp->kpf_count / segkp_free_fctr) > 0 ?
		    fp->kpf_count/segkp_free_fctr :
		    fp->kpf_count % segkp_free_fctr;

		for (; fp->kpf_count > 0 && segkp_nfree > 0;
		    fp->kpf_count--, segkp_nfree--) {
			kpd = fp->kpf_list;
			fp->kpf_list = fp->kpf_list->next;
			segkp_release_internal(fp->kpf_seg,
			    stom(kpd->base, kpd->flags), kpd, kpd->len);
		}
		mutex_exit(&fp->kpf_lock);
	}
}

void
segkp_destroy_cache(cookie)
	void *cookie;
{
	int index = (int)cookie;
	struct segkp_freelist *fp;
	struct segkp_data *kpd;

	fp = &segkp_freelist[index];
	mutex_enter(&fp->kpf_lock);
	for (; fp->kpf_count > 0; fp->kpf_count--) {
		kpd = fp->kpf_list;
		fp->kpf_list = fp->kpf_list->next;
		segkp_release_internal(fp->kpf_seg,
		    stom(kpd->base, kpd->flags), kpd, kpd->len);
	}
	fp->kpf_inuse = 0;
	mutex_exit(&fp->kpf_lock);
}

/*
 * Release the resource to cache if the pool(designate by the cookie)
 * has less than the maximum allowable. If inserted in cache,
 * delete_kpd insures element is taken off of active list.
 */
void
segkp_release(seg, vaddr)
	struct seg *seg;
	caddr_t vaddr;
{
	struct segkp_freelist *freelist;
	struct segkp_data *kpd = NULL;
	int index;

	if ((kpd = find_entrybyvaddr(seg, vaddr)) == NULL)
		cmn_err(CE_PANIC, "segkp_release: null kpd");

	if (kpd->cookie != -1) {
		freelist = &segkp_freelist[kpd->cookie];
		mutex_enter(&freelist->kpf_lock);
		if (freelist->kpf_count < freelist->kpf_max) {
			delete_kpd(seg, kpd);
			kpd->next = freelist->kpf_list;
			freelist->kpf_list = kpd;
			freelist->kpf_count++;
			mutex_exit(&freelist->kpf_lock);
			return;
		} else {
			mutex_exit(&freelist->kpf_lock);
			kpd->cookie = -1;
		}
	}
	segkp_release_internal(seg, vaddr, kpd, kpd->len);
}

/*
 * Free the entire resource. segkp_unlock gets called with the start of the
 * mapped portion of the resource. The length is the size of the mapped
 * portion
 */
static void
segkp_release_internal(seg, vaddr, kpd, len)
	struct seg *seg;
	caddr_t vaddr;
	struct segkp_data	*kpd;
	u_int len;
{
	struct segkp_segdata	*kpsd = (struct segkp_segdata *)seg->s_data;
	caddr_t			va;
	int			i;
	int			redzone;
	int			np;
	page_t			*pp;
	struct vnode 		*vp;
	u_int			off;

	if (kpd == (struct segkp_data *)NULL)
		if ((kpd = find_entrybyvaddr(seg, vaddr)) == NULL)
			cmn_err(CE_PANIC, "segkp_release: null kpd");

	np = btop(len);

	/* Remove from active hash list */
	if (kpd->cookie == -1)
		delete_kpd(seg, kpd);

	/*
	 * Precompute redzone page index.
	 */
	redzone = -1;
	if (kpd->flags & KPD_HASREDZONE)
		redzone = KPD_REDZONE(kpd);

	/*
	 * Free up those anon resouces that are quiescent.
	 * segkp_get will finish up job if necessary
	 */
	for (va = kpd->base, i = 0; i < np; i++, va += ptob(1)) {
		if (i == redzone)
			continue;
		if (kpd->flags & KPD_LOCKED)
			hat_unlock(seg->s_as->a_hat, seg->s_as, va);
		/*
		 * Unload the translations.
		 */
		hat_unload(seg->s_as, va, PAGESIZE);

		if (kpd->anon) {
			/*
			 * Free up anon resouces and destroy the
			 * associated pages. We can block trying to
			 * destroy pages in anon_decref() since the
			 * stack resources (segkp) of a thread are always
			 * released by some other thread (i.e., a thread
			 * never releases it's own stack resource).
			 *
			 * Note - The pages are not written back to disk
			 * before being destroyed.
			 * Release the lock if there is one. Have to get the
			 * page to do this, unfortunately.
			 */
			if (kpd->flags & KPD_LOCKED) {
				anlock_enter(kpd->anon[i]);
				swap_xlate(kpd->anon[i], &vp, &off);
				pp = page_lookup(vp, off, SE_SHARED);
				if (pp == NULL) {
					cmn_err(CE_PANIC,
					    "segkp_release: no page to unlock");
				}
				page_pp_unlock(pp, 0, 1);
				page_unlock(pp);
				anlock_exit(kpd->anon[i]);
			}
			anon_free(&kpd->anon[i], ptob(1));
			anon_unresv(ptob(1));
			TRACE_5 (TR_FAC_VM,
			    TR_ANON_SEGKP, "anon segkp:%u %u %u %u %u",
			    kpd, curproc->p_pid, va, ptob(1), 0);
		} else {
			extern struct vnode kvp;

			pp = page_lookup(&kvp, (u_int)va, SE_EXCL);
			if (kpd->flags & KPD_LOCKED) {
				if (pp == NULL) {
					cmn_err(CE_PANIC,
					    "segkp_release: no page to unlock");
				}
				page_pp_unlock(pp, 0, 1);
			}
			if (pp != NULL)
				page_destroy(pp, 0);
		}
	}

	/* If locked, release physical memory reservation */
	if (kpd->flags & KPD_LOCKED) {
		mutex_enter(&freemem_lock);
		availrmem += btop(mapped_len(kpd->len, kpd->flags));
		mutex_exit(&freemem_lock);
	}

	if (kpd->flags & KPD_NO_ANON)
		kmem_free((caddr_t)kpd->pp, np * sizeof (page_t *));
	segkp_freevm(seg, kpd->base, kpd->len);
	kmem_free(kpd, sizeof (struct segkp_data));
}

/*
 * Handle a fault on an address corresponding to one of the
 * resources in the segkp segment.
 */
faultcode_t
segkp_fault(hat, seg, vaddr, len, type, rw)
	struct hat	*hat;
	struct seg	*seg;
	caddr_t		vaddr;
	u_int		len;
	enum fault_type	type;
	enum seg_rw rw;
{
	struct segkp_segdata	*kpsd = (struct segkp_segdata *)seg->s_data;
	struct segkp_data	*kpd = NULL;
	int			err;
	int			range;

	ASSERT(seg->s_as == &kas && RW_READ_HELD(&seg->s_as->a_lock));

	/*
	 * Sanity checks.
	 */
	if (type == F_PROT)
		cmn_err(CE_PANIC, "segkp_fault: unexpected F_PROT fault");

	if ((kpd = find_entrybyvaddr(seg, vaddr)) == NULL)
		cmn_err(CE_PANIC, "segkp_fault: null kpd");

	mutex_enter(&kpd->resource_lock);

	if (segkp_debug)
		printf("segkp_fault: kpd %x vaddr %x type %x rw %x\n",
		    kpd, vaddr, type, rw);

	if (type == F_SOFTLOCK) {

		/*
		 * The F_SOFTLOCK case has more stringent
		 * range requirements: the given range must exactly coincide
		 * with the resource's mapped portion. Note reference to
		 * redzone is handled since vaddr would not equal base
		 */
		if (vaddr != stom(kpd->base, kpd->flags) ||
		    len != mapped_len(kpd->len, kpd->flags)) {
			mutex_exit(&kpd->resource_lock);
			return (FC_MAKE_ERR(EFAULT));
		}

		if (kpd->flags & KPD_LOCKED) {
			cmn_err(CE_PANIC,
			    "segkp_fault: locking locked resource");
		}

		if ((err = segkp_load(hat, seg, vaddr, len, kpd, KPD_LOCKED))) {
			mutex_exit(&kpd->resource_lock);
			return (FC_MAKE_ERR(err));
		}
		kpd->flags |= KPD_LOCKED;
		mutex_exit(&kpd->resource_lock);
		return (0);
	}

	if (type == F_INVAL) {

		range = kpd->len;
		if (kpd->flags & KPD_HASREDZONE)
			range -= ptob(1);
		/*
		 * XXX - Shouldn't we check if "len" is valid?
		 */
		if ((vaddr - kpd->base) > range)
			cmn_err(CE_PANIC, "segkp_fault: accessing redzone");

		err = segkp_load(hat, seg, vaddr, len, kpd, kpd->flags);
		mutex_exit(&kpd->resource_lock);
		return (err ? FC_MAKE_ERR(err) : 0);
	}

	if (type == F_SOFTUNLOCK) {
		if (!(kpd->flags & KPD_LOCKED)) {
			cmn_err(CE_PANIC,
			    "segkp_fault: unlocking unlocked resource");
		}
		if (kpd->flags & KPD_NO_ANON) {
			cmn_err(CE_PANIC,
			    "segkp_fault: unlocking no-anon resource");
		}

		if (vaddr < kpd->base || len < 0 || len > kpd->len)
			cmn_err(CE_PANIC, "segkp_fault: bad range");

		if (vaddr != stom(kpd->base, kpd->flags))
			cmn_err(CE_PANIC,
			    "segkp_fault: unlocking partial range");

		err = segkp_unlock(hat, seg, vaddr, len, kpd,
		    (rw == S_WRITE ? kpd->flags | KPD_WRITEDIRTY : kpd->flags));
		kpd->flags &= ~KPD_LOCKED;
		mutex_exit(&kpd->resource_lock);
		return (err ? FC_MAKE_ERR(err) : 0);
	}
	mutex_exit(&kpd->resource_lock);
	cmn_err(CE_PANIC, "segkp_fault: bogus fault type: %d\n", type);
	/*NOTREACHED*/
}

/*
 * Check that the given protections suffice over the range specified by
 * vaddr and len.  For this segment type, the only issue is whether or
 * not the range lies completely within the mapped part of an allocated
 * resource.
 */
/* ARGSUSED */
static int
segkp_checkprot(seg, vaddr, len, prot)
	struct seg	*seg;
	caddr_t		vaddr;
	u_int		len;
	u_int		prot;
{
	struct segkp_segdata *kpsd = (struct segkp_segdata *)seg->s_data;
	struct segkp_data *kpd = NULL;
	caddr_t mbase;
	int mlen;

	if ((kpd = find_entrybyvaddr(seg, vaddr)) == NULL)
		return (EACCES);

	mutex_enter(&kpd->resource_lock);
	mbase = stom(kpd->base, kpd->flags);
	mlen = mapped_len(kpd->len, kpd->flags);
	if (len > mlen || vaddr < mbase ||
	    ((vaddr + len) > (mbase + mlen))) {
		mutex_exit(&kpd->resource_lock);
		return (EACCES);
	}
	mutex_exit(&kpd->resource_lock);
	return (0);
}


/*
 * Check to see if it makes sense to do kluster/read ahead to
 * addr + delta relative to the mapping at addr.  We assume here
 * that delta is a signed PAGESIZE'd multiple (which can be negative).
 *
 * For seg_u we always "approve" of this action from our standpoint.
 */
/* ARGSUSED */
static int
segkp_kluster(seg, addr, delta)
	struct seg	*seg;
	caddr_t		addr;
	int		delta;
{
	return (0);
}

/*
 * Load and possibly lock intra-slot resources in the range given by
 * vaddr and len.
 */
static
segkp_load(hat, seg, vaddr, len, kpd, flags)
	struct hat *hat;
	struct seg *seg;
	caddr_t vaddr;
	u_int len;
	struct segkp_data *kpd;
	int flags;
{
	caddr_t va;
	caddr_t vlim;
	register u_int i;
	struct segkp_segdata *kpsd = (struct segkp_segdata *)seg->s_data;
	u_int lock;

	ASSERT(MUTEX_HELD(&kpd->resource_lock));

	len = roundup(len, ptob(1));

	/* If locking, reserve physical memory */
	if (flags & KPD_LOCKED) {
		mutex_enter(&freemem_lock);
		if (availrmem - btop(len) < tune.t_minarmem) {
			mutex_exit(&freemem_lock);
			return (ENOMEM);
		}
		availrmem -= btop(len);
		mutex_exit(&freemem_lock);
	}

	/*
	 * Loop through the pages in the given range.
	 */
	va = (caddr_t)((u_int)vaddr & PAGEMASK);
	vaddr = va;
	vlim = va + len;
	lock = flags & KPD_LOCKED;
	i = (va - kpd->base) / ptob(1);
	for (; va < vlim; va += ptob(1), i++) {
		page_t		*pl[2];	/* second element NULL terminator */
		struct vnode    *vp;
		u_int		off;
		register int    err;

		/*
		 * Summon the page.  If it's not resident, arrange
		 * for synchronous i/o to pull it in.
		 */
		anlock_enter(kpd->anon[i]);
		swap_xlate(kpd->anon[i], &vp, &off);

		/*
		 * The returned page list will have exactly one entry,
		 * which is returned to us already kept.
		 */
		err = VOP_GETPAGE(vp, (offset_t)off, ptob(1), (u_int *)NULL,
		    pl, ptob(1), seg, va, S_READ, kcred);
		anlock_exit(kpd->anon[i]);

		if (err) {
			/*
			 * Back out of what we've done so far.
			 */
			(void) segkp_unlock(hat, seg, vaddr,
			    (u_int)(va - vaddr), kpd, flags);
			return (err);
		}

		/*
		 * If we're locking down resources, we need to increment
		 * the page's long term keep count.  In any event, we
		 * need to release the "shared" lock on the page.
		 *
		 * XXX: When page_pp_lock returns a success/failure
		 *	indication, we'll probably want to panic if
		 *	it fails.
		 */
		if (lock) {
			if (!page_pp_lock(pl[0], 0, 1))
				cmn_err(CE_PANIC,
				    "segkp_load: attempt to lock page failed");
		}

		/*
		 * Load an MMU translation for the page.
		 */
		hat_memload(hat, seg->s_as, va, pl[0], KP_PROT,
		    lock ? HAT_LOCK : HAT_LOAD);

		/*
		 * Now, release "shared" lock on the page.
		 */
		page_unlock(pl[0]);
	}
	return (0);
}

/*
 * At the very least unload the mmu-translations and unlock the range if locked
 * Can be called with the following flag value KPD_WRITEDIRTY which specifies
 * any dirty pages should be written to disk.
 */
static int
segkp_unlock(hat, seg, vaddr, len, kpd, flags)
	struct hat *hat;
	struct seg *seg;
	caddr_t vaddr;
	u_int len;
	struct segkp_data *kpd;
	u_int flags;
{
	struct segkp_segdata *kpsd = (struct segkp_segdata *)seg->s_data;
	register caddr_t va;
	caddr_t vlim;
	register u_int i;
	register struct page *pp;
	struct vnode *vp;
	u_int off;

	ASSERT(MUTEX_HELD(&kpd->resource_lock));

	/*
	 * Loop through the pages in the given range. It is assumed
	 * segkp_unlock is called with page aligned base
	 */
	va = vaddr;
	vlim = va + len;
	i = (u_int)(va - kpd->base) / ptob(1);
	for (; va < vlim; va += ptob(1), i++) {

		if (flags & KPD_LOCKED)
			hat_unlock(hat, seg->s_as, va);

		/*
		 * Unload it.
		 */
		hat_unload(seg->s_as, va, ptob(1));

		/*
		 * Find the page associated with this part of the
		 * slot, tracking it down through its associated swap
		 * space.
		 */
		anlock_enter(kpd->anon[i]);
		swap_xlate(kpd->anon[i], &vp, &off);

		if ((pp = page_lookup(vp, off, SE_SHARED)) == NULL) {
			if (flags & KPD_LOCKED)
				cmn_err(CE_PANIC,
				    "segkp_softunlock: missing page");
		}
		anlock_exit(kpd->anon[i]);

		/*
		 * Nothing to do if the slot is not locked and the
		 * page doesn't exist.
		 */
		if (!(flags & KPD_LOCKED) && pp == NULL)
			continue;

		/*
		 * Release our long-term claim on the page, if
		 * the "segkp" slot was locked.
		 */
		if (flags & KPD_LOCKED)
			page_pp_unlock(pp, 0, 1);

		/*
		 * If the page doesn't have any translations, is
		 * dirty and not being shared, then push it out
		 * asynchronously and avoid waiting for the
		 * pageout daemon to do it for us.
		 *
		 * XXX - Do we really need to get the "exclusive"
		 * lock via an upgrade?
		 */
		if ((flags & KPD_WRITEDIRTY) && pp->p_mapping == NULL &&
		    PP_ISMOD(pp) && page_tryupgrade(pp)) {
			/*
			 * Hold the vnode before releasing the page lock to
			 * prevent it from being freed and re-used by some
			 * other thread.
			 */
			VN_HOLD(vp);
			page_unlock(pp);

			/*
			 * Want most powerful credentials we can get so
			 * use kcred.
			 */
			(void) VOP_PUTPAGE(vp, (offset_t)off, ptob(1),
			    B_ASYNC | B_FREE, kcred);
			VN_RELE(vp);
		} else {
			page_unlock(pp);
		}
	}

	/* If unlocking, release physical memory */
	if (flags & KPD_LOCKED) {
		mutex_enter(&freemem_lock);
		availrmem += btopr(len);
		mutex_exit(&freemem_lock);
	}
	return (0);
}

/*
 * Internal routines for resource map based allocator
 */
static void
segkp_initalloc(kpsd, base, size, nchunks)
	struct segkp_segdata *kpsd;
	caddr_t base;
	u_int size;
	u_int nchunks;
{

	if ((kpsd->kpsd_kpmap = (struct map *)
	    kmem_zalloc(nchunks * sizeof (struct map), KM_NOSLEEP)) == NULL)
		cmn_err(CE_PANIC, "segkp: unable to create kpmap");
	mapinit(kpsd->kpsd_kpmap, size, base, "kpmap", nchunks);
}

/*
 * Assign a range of virtual addresses represent a chunk of size bytes.
 */
static caddr_t
segkp_getvm(seg, size, wait)
	struct seg *seg;
	u_int size;
	int wait;
{
	struct segkp_segdata *kpsd = (struct segkp_segdata *)seg->s_data;

	if (wait)
		return ((caddr_t)rmalloc_wait(kpsd->kpsd_kpmap, (size_t) size));
	else
		return ((caddr_t)rmalloc(kpsd->kpsd_kpmap, (size_t) size));
}


/*
 * Free a range of virtual addresses represent a chunk of len bytes. The whole
 * range will be released
 */
static int
segkp_freevm(seg, base, len)
	struct seg *seg;
	caddr_t base;
	int len;
{
	struct segkp_segdata *kpsd = (struct segkp_segdata *)seg->s_data;

	rmfree(kpsd->kpsd_kpmap, len, (u_long)base);
}

/*
 * A simple div - calculates which chain or bucket
 */
static int
calc_kpd(vaddr, base, pperbucket)
	caddr_t vaddr;
	caddr_t base;
	int pperbucket;
{
	return ((int)((vaddr - base) / ptob(1)) / pperbucket);
}

/*
 * Insert the kpd on the hash chain so that the bases are in ascending order.
 * This is useful when searching for a kpd which may span several buckets.
 */
static void
insert_kpd(seg, kpd)
	struct seg *seg;
	struct segkp_data *kpd;
{
	struct segkp_segdata *kpsd = (struct segkp_segdata *)seg->s_data;
	struct segkp_data *head, *prev;
	int index;


	mutex_enter(&kpsd->kpsd_lock);
	index = calc_kpd(kpd->base, seg->s_base, kpsd->kpsd_pperbucket);
	if ((prev = head = kpsd->kpsd_hash[index]) == NULL) {
		kpsd->kpsd_hash[index] = kpd;
		kpd->next = NULL;
	} else {
		while (head != NULL && kpd->base > head->base) {
			prev = head;
			head = head->next;
		}

		/*
		 * At the beginning of the chain
		 */
		if (head == kpsd->kpsd_hash[index]) {
			kpd->next = head;
			kpsd->kpsd_hash[index] = kpd;
		} else {
			kpd->next = head;
			prev->next = kpd;
		}
	}
	mutex_exit(&kpsd->kpsd_lock);
}

/*
 * Remove kpd from active list
 */
static void
delete_kpd(seg, kpd)
	struct seg *seg;
	struct segkp_data *kpd;
{
	struct segkp_segdata *kpsd = (struct segkp_segdata *)seg->s_data;
	struct segkp_data *head, *prev;
	int index;

	mutex_enter(&kpsd->kpsd_lock);
	index = calc_kpd(kpd->base, seg->s_base, kpsd->kpsd_pperbucket);
	while (index >= 0) {
		prev = head = kpsd->kpsd_hash[index];

		while (head != NULL && kpd->base > head->base) {
			prev = head;
			head = head->next;
		};
		if (kpd == head) {
			if (prev == head)
				kpsd->kpsd_hash[index] = kpd->next;
			else
				prev->next = kpd->next;
			head->next = NULL;
			mutex_exit(&kpsd->kpsd_lock);
			return;
		}
		index--;
	}
	mutex_exit(&kpsd->kpsd_lock);
	cmn_err(CE_PANIC, "delete_kpd: unable to find element to delete");
}

/*
 * Find the kpd associated with a vaddr. The virtual range may span one or
 * more hash bucket values. In this case, the index is reduced; the chain
 * of the index is searched only if vaddr is greated than the addr of the
 * first element.
 */
static
struct segkp_data *
find_entrybyvaddr(seg, vaddr)
	struct seg *seg;
	caddr_t vaddr;
{
	struct segkp_segdata *kpsd = (struct segkp_segdata *)seg->s_data;
	int index;
	struct segkp_data *head;

	if (seg == NULL)
		return (NULL);

	mutex_enter(&kpsd->kpsd_lock);
	index = calc_kpd(vaddr, seg->s_base, kpsd->kpsd_pperbucket);
	while (index >= 0) {
		head = kpsd->kpsd_hash[index];
		while (head != NULL && vaddr >= head->base) {
			if (vaddr < (head->base + head->len)) {
				mutex_exit(&kpsd->kpsd_lock);
				return (head);
			}
			head = head->next;
		}
		index--;
	}
	mutex_exit(&kpsd->kpsd_lock);

#ifdef SEGKP_DEBUG
	if (index < 0) {
		debug_enter((char *)NULL);
		return (NULL);
	}
#endif /* SEGKP_DEBUG */
	return (NULL);
}

/*
 * returns size of swappable area.
 */
swapsize(v)
	char *v;
{
	struct segkp_data *kpd;

	kpd = find_entrybyvaddr(segkp, v);
	return (mapped_len(kpd->len, kpd->flags));
}

static void
segkp_dump(seg)
	struct seg *seg;
{
	int i;
	struct segkp_segdata *kpsd = (struct segkp_segdata *)seg->s_data;
	struct segkp_data *kpd;
	u_int pfn;
	int p;
	caddr_t addr;
	caddr_t eaddr;

	for (i = 0; i < nbuckets; i++) {
		if ((kpd = kpsd->kpsd_hash[i]) == NULL)
			continue;
		while (kpd != NULL && kpd->base != NULL) {
			for (p = 0, addr = kpd->base, eaddr = addr + kpd->len;
			    addr < eaddr; addr += ptob(1), p++) {
				pfn = hat_getkpfnum(addr);
				if (pfn != (u_int)-1)
					dump_addpage(pfn);
			}
			kpd = kpd->next;
		}
	}
}

#ifdef SEGKP_DEBUG
/*
 * Only useful if get_pmg is not statically declared.
 */
hat_kpdcheck(seg, vaddr)
	struct seg *seg;
	caddr_t vaddr;
{
	struct pmgrp *pmg;
	int pmgaddr;
	int pmgkeepcnt = 0;
	int addr;
	int i;
	extern struct pmgrp *hat_getpmg();

	pmg = hat_getpmg(seg, vaddr);
	addr = (int)vaddr & PMGRPMASK;

	for (i = 0; i < 16; i++, addr += 2*PAGESIZE) {
		if (find_entrybyvaddr(seg, addr) != NULL)
			pmgkeepcnt++;
	}
	if (pmgkeepcnt != --pmg->pmg_keepcnt)
		x(pmg, pmgkeepcnt, pmg->pmg_keepcnt);
}

static void
dumptable(seg)
	struct seg *seg;
{
	struct segkp_data *t;
	struct segkp_segdata *kpsd = (struct segkp_segdata *)seg->s_data;
	int i;

	printf("dumptable: kpsd %x\n", kpsd);
	for (i = 0; i < nbuckets; i++) {
		if ((t = kpsd->kpsd_hash[i]) == NULL)
			continue;
		while (t != NULL) {
			printf("\t elem. %x base %x size %d\n",
			    t, t->base, t->len);
			t = t->next;
		}
	}
}
#endif /* SEGKP_DEBUG */
