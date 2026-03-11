#ifndef lint 
static char sccsid[] = "@(#)palloc.c 23.17 91/09/21 SMI";        
#endif

/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */

/*
 * palloc.c
 *	Page localizing memory management system.
 *
 *	This file provides routines to allow memory allocation
 *	with considerations towards localizing related objects
 *	into localized pools.
 *
 *	Also included in this file are functional over-rides for
 *	all of the other memory management calls which might be
 *	used to ensure that this mechanism is the only memory
 *	allocation system being used.
 */

#include <server/server.h>
#include <portable/portable.h>
#include <Core/defs.h>
#include <palloc/palloc.h>

#define Sgn16	Signed16

#if defined(REF_TRACE) || defined(DEBUG)

#if defined(SYSV) && defined(DEBUG)
int mem_trace = 0;		/* If non-zero, do  a traceback */
int all_preallocs = 0;		/* If 1, report reallocs on old mem */
#else
extern int mem_trace;		/* If non-zero, do  a traceback */
extern int all_preallocs;	/* If 1, report reallocs on old mem */
#endif defined(SYSV) && defined(DEBUG)

static int internal_alloc;	/* Don't account for internal page allocs */
#endif

char		*sbrk();
char		*last_sbrk;
static Page	*new_pool_ptr;
static Page	*free_pool_ptr;
static Pool	*default_pom_pool;
static int	palfirstfit = 1;

Pool	unavailable_pool = { pa_allocation, 18, 0, NULL,"Unavailable memory" };
Pool	page_table_pool = { pa_allocation, 19, 0, NULL,"Palloc's page table" };
Pool	pa_free_pool = { pa_allocation, 14, 0, NULL,"Free Page Pool" };
Pool	pa_alloc_pool = { pa_allocation, 19, 0, NULL,"Allocated Page Pool" };
Pool	generic_pom_pool = { pom_allocation, 16, 0, NULL,"Generic POM Pool" };
Pool	pom_cess_pool = { pom_allocation, 19, 0, NULL, "Discarded POM Pages" };
Pool	generic_hpa_bucket[] = {
    { hpa_allocation, 25, 4, NULL,"Generic HPA Pool - size 4" },
    { hpa_allocation, 25, 8, NULL,"Generic HPA Pool - size 8" },
    { hpa_allocation, 26, 12, NULL,"Generic HPA Pool - size 12" },
    { hpa_allocation, 26, 16, NULL,"Generic HPA Pool - size 16" },
    { hpa_allocation, 26, 20, NULL,"Generic HPA Pool - size 20" },
    { hpa_allocation, 26, 24, NULL,"Generic HPA Pool - size 24" }
};
Page	*page_table = NULL;

#ifdef DEBUG
int	paldopagecheck = 0;
int	paldopoolcheck = 0;
int	palloc_verbose = 0;
#endif /* DEBUG */

char *
malloc(size)
Uns32	size;
{
    return ((char *)palloc((Pool *)NULL, size));
}

void *
valloc(size)
Uns32	size;
{
    return (page_alloc((size) ? (size + PAGE_SIZE-1)/PAGE_SIZE : 1));
}

/* ARGSUSED */
void *
memalign(align, size)
Uns32	align;
Uns32	size;
{
    assert(size != size);
}

void *
realloc(block, size)
char	*block;
Uns32	size;
{
    return (prealloc((void *)block, size));
}

void
free(block)
char	*block;
{
    pfree((void *)block);
}

void *
qalloc(size)
Uns32	size;
{
    return (palloc((Pool *)NULL, size));
}

void *
qrealloc(block, size)
void	*block;
Uns32	size;
{
    return (prealloc(block, size));
}

void
qfree(block)
void	*block;
{
    pfree(block);
}

/* ARGSUSED */
void *
snoopalloc(str, size)
char	*str;
Uns32	size;
{
    return (palloc((Pool *)NULL, size));
}

/* ARGSUSED */
void *
snoopcalloc(str, nelem, size)
char	*str;
Uns32	nelem;
Uns32	size;
{
    register void	*block;

    block = palloc((Pool *)NULL, nelem * size);
    if (block)
	bzero((char *)block, (int)(nelem * size));
    return (block);
}

/* ARGSUSED */
void *
snooprealloc(str, block, size)
char	*str;
void	*block;
Uns32	size;
{
    return (prealloc(block, size));
}

static
palloc_init()
{
    register void	*block;
    register PA_Page	*page;
    extern char		*getenv();

    if (getenv("PALLOCBESTFIT") != (char *)0)
	palfirstfit = 0;

    /*
     * Initialization of the page_table.
     * First, make sure sbrk is aligned on
     * a page boundary.  Then allocate the
     * pages for page_table in one shot.
     */
    block = (void *) sbrk(0);
    if (palloc_btop(block) != block)
	(void) sbrk((int)(PAGE_SIZE - (((Uns32)block) % PAGE_SIZE)));
    assert((NUM_VM_PAGES * sizeof(Page)) % PAGE_SIZE == 0);
    page_table = (Page *) sbrk(NUM_VM_PAGES * sizeof(Page));
    if (page_table == (Page *)-1)
	return -1;

    /*
     * Mark the pages which are outside of
     * the current allocated address space.
     */
    for (page = (PA_Page *)&page_table[NUM_VM_PAGES];
	 page-- > (PA_Page *)page_table;) {
	page->pool_descriptor = &unavailable_pool;
	page->next_page	      = page->last_page	      = dtoi(page);
	page->pages_in_set    = 1;
    }

    /*
     * Mark the pages which were
     * allocated for the page_table.
     */
    page = &btod(page_table)->pa;
    page->pool_descriptor = &page_table_pool;
    page->pages_in_set    = (NUM_VM_PAGES * sizeof(Page)) / PAGE_SIZE;
    page += page->pages_in_set - 1;
    page->pool_descriptor = &page_table_pool;
    page->pages_in_set    = (NUM_VM_PAGES * sizeof(Page)) / PAGE_SIZE;
    last_sbrk = (char *)&page_table[NUM_VM_PAGES];
    new_pool_ptr = page_table;
    free_pool_ptr = (Page *)NULL;
    /* REMIND - how about some type of hack_pad equivalent? */
    return 0;
}

static void
add_page_to_pool(pool, page)
Pool	*pool;
Page	*page;
{
    register Uns16	pagenum = dtoi(page);
    register Page	*curpage;

    if ((curpage = pool->current_page) == (Page *)NULL) {
	page->gen.next_page = pagenum;
	page->gen.last_page = pagenum;
	pool->current_page = page;
    } else {
	assert(curpage->gen.pool_descriptor == pool);
	page->gen.next_page = curpage->gen.next_page;
	page->gen.last_page = dtoi(curpage);
	page_table[curpage->gen.next_page].gen.last_page = pagenum;
	curpage->gen.next_page = pagenum;
    }
    page->gen.pool_descriptor = pool;
}

static void
remove_page_from_pool(pool, page)
Pool	*pool;
Page	*page;
{
    register Page	*nextpage = &page_table[page->gen.next_page],
			*lastpage = &page_table[page->gen.last_page];

    if (nextpage == page) {
	assert(lastpage == page);
	pool->current_page = (Page *)NULL;
    } else {
	nextpage->gen.last_page = page->gen.last_page;
	lastpage->gen.next_page = page->gen.next_page;
	if (pool->current_page == page)
	    pool->current_page = nextpage;
    }
}

static POM_Block *
scan_pom_pool(pool, size)
Pool	*pool;
register Uns16	size;
{
    register POM_Page	*page, *curpage, *best_page = (POM_Page *)NULL;
    register Uns16	best_free = PAGE_SIZE + 1;

    if (curpage = &pool->current_page->pom) {
	page = curpage;
	do {
	    assert(page->pool_descriptor == pool);
	    if (page->current_free > size && page->total_free < best_free) {
		best_page = page;
		best_free = page->total_free;
	    }
	} while ((page = &page_table[page->next_page].pom) != curpage);
    }

    if (best_page)
	return (best_page->current_block);
    else
	return ((POM_Block *)NULL);
}

static POM_Block *
scan_pom_page(page, size)
register POM_Page	*page;
register Uns16		size;
{
    register POM_Block	*big, *block, *curblock;
    register Uns16	big_size, block_size;

    big = block = curblock = page->current_block;
    big_size = page->current_free;
    if (palfirstfit) {
	while ((block = nextblk(block, pom_next(block))) != curblock) {
	    block_size = pom_size(block);
	    if (block_size > big_size) {
		big = block;
		big_size = block_size;
		if (big_size >= size)
		    break;
	    }
	}
    } else {
	while ((block = nextblk(block, pom_next(block))) != curblock) {
	    block_size = pom_size(block);
	    if (big_size < size) {
		if (block_size <= big_size)
		    continue;
	    } else if (block_size < size || block_size >= big_size)
		continue;
	    big = block;
	    big_size = block_size;
	}
    }

    if (big != curblock) {
	assert(big_size <= (Uns16)PAGE_SIZE);
	page->current_block = big;
	page->current_free  = big_size;
    }

    if (big_size < size)
	return ((POM_Block *)NULL);
    else
	return(big);
}

Pool *
new_pool(pool_storage, size, str_desc)
Pool	*pool_storage;
Uns32	size;
char	*str_desc;
{
    register Pool	*pool;

    if (pool_storage)
	pool = pool_storage;
    else {
	if (page_table == NULL)
	    if (palloc_init() < 0)
		return ((Pool *)NULL);
	if (pool = (Pool *)free_pool_ptr)
	    free_pool_ptr = pool->current_page;
	else if (new_pool_ptr < btod(page_table))
	    pool = (Pool *) (new_pool_ptr++);
	else
	    pool = (Pool *) palloc((Pool *)NULL, sizeof(Pool));
    }

    if (pool) {
	pool->current_page = (Page *)NULL;
	name_pool(pool, -1, str_desc);
	if (size && size < PAGE_SIZE) {
	    pool->type        = hpa_allocation;
	    pool->scheme_data = palloc_roundup(size, sizeof(HPA_Block));
	} else
	    pool->type = pom_allocation;
    }

    return (pool);
}

void
discard_pool(pool)
Pool	*pool;
{
    register POM_Page	*page;
#ifdef DEBUG
    register int	transferred = 0;
#endif

    assert(pool->type == pom_allocation);
    if (pool->type == pom_allocation) {
	if ((page = &pool->current_page->pom) != (POM_Page *)NULL) {
	    if (page->total_free > (Uns32) page->current_free * 2) {

		/*
		 * We must search this page to update the
		 * current_block field with the biggest on
		 * this page before we switch pages.
		 */
		(void) scan_pom_page(page, PAGE_SIZE + 1);
	    }

	    do {
#ifdef DEBUG
		if (palloc_verbose) {
		    fprintf(stderr, "  discarding page with %d bytes on it.\n",
			    PAGE_SIZE - page->total_free);
		    ++transferred;
		}
#endif
		remove_page_from_pool(pool, page);
		add_page_to_pool(&pom_cess_pool, page);
	    } while (page = &pool->current_page->pom);

#ifdef DEBUG
	    if (palloc_verbose)
		fprintf(stderr, "%d pages discarded to cess pool.\n",
			transferred);
#endif
	}
#ifdef DEBUG
	else if (palloc_verbose)
	    fprintf(stderr, "Empty pool discarded.\n");
#endif

	if (pool == default_pom_pool)
	    default_pom_pool = (Pool *)NULL;
    }

    pool->current_page = free_pool_ptr;
    free_pool_ptr = (Page *)pool;

#ifdef DEBUG
    if (paldopagecheck)
	check_pages();
#endif
}

void *
page_alloc(npages)
register Uns32	npages;
{
    register PA_Page	*page;
    register void	*block;

    if (page_table == NULL)
	if (palloc_init() < 0)
	    return ((void *)NULL);

    if ((page = &pa_free_pool.current_page->pa) != NULL) {
	register PA_Page	*p = NULL;

	/*
	 * Find the "best-fit" set of pages to reduce the
	 * fragmentation of the larger sets of pages.
	 */
	do {
	    assert(page->pool_descriptor == &pa_free_pool);
	    if (page->pages_in_set >= npages &&
		    (p == NULL || page->pages_in_set < p->pages_in_set)) {
		if ((p = page)->pages_in_set == npages)
		    break;
	    }
	} while ((page = &page_table[page->next_page].pa)
			     != &pa_free_pool.current_page->pa);
	page = p;
    }

    if (page == NULL) {
	/* Check to see if we will go over max NUM_VM_PAGES */
	if (((npages * PAGE_SIZE) > MAX_VM_ADDRESS) ||
	    (last_sbrk + npages * PAGE_SIZE > (char *)MAX_VM_ADDRESS))
	    return ((void *)NULL);
	/* Grab a new page using sbrk(). */
	block = (void *) sbrk((int)(npages * PAGE_SIZE));
	if (block == (void *)-1)
	    return ((void *)NULL);
	assert(last_sbrk == ((char *)block));
	last_sbrk = ((char *)block) + (npages * PAGE_SIZE);
	page  = &btod(block)->pa;
    } else {
	assert(page->pool_descriptor == &pa_free_pool);
	if ((page->pages_in_set -= npages) > 0) {	
	    /*
	     * We can leave the old page_set in
	     * the page chain with it's new size.
	     * Quickly lop off pages from end of
	     * this set of pages.
	     */
	    page[page->pages_in_set - 1].pages_in_set    = page->pages_in_set;
	    page[page->pages_in_set - 1].pool_descriptor = &pa_free_pool;
	    page = &page[page->pages_in_set];
	} else {
	    /*
	     * We are using all of the current page set
	     * so we must delete it from the chain.
	     */
	    remove_page_from_pool(&pa_free_pool, page);
	}
	block = dtop(page);
    }
    page->pool_descriptor            = &pa_alloc_pool;
    page->pages_in_set               = npages;
    page[npages - 1].pool_descriptor = &pa_alloc_pool;
    page[npages - 1].pages_in_set    = npages;
#ifdef DEBUG
    if (paldopagecheck)
	check_pages();
#endif
#if defined(REF_TRACE) || defined(DEBUG)
    if (mem_trace && internal_alloc == 0)
        pstack_trace(block, PAGE_SIZE * npages);
#endif
    return (block);
}

void *
page_realloc(page, npages)
register PA_Page	*page;
register Uns32		npages;
{
    register PA_Page	*nextpage;
    register void	*block;

    assert(page->pool_descriptor == &pa_alloc_pool);
    assert(npages < NUM_VM_PAGES);
    if (page->pages_in_set < npages) {
	/*
	 * We need more room in our page
	 * set.  First check if the next
	 * set of pages can give us enough
	 * space.
	 */
	nextpage = &page[page->pages_in_set];
	if (nextpage->pool_descriptor == &pa_free_pool &&
		page->pages_in_set + nextpage->pages_in_set >= npages) {
	    /*
	     * Coalescing with the following
	     * page set will give us the
	     * space we need, so do it.
	     */
	    page->pages_in_set += nextpage->pages_in_set;
	    remove_page_from_pool(&pa_free_pool, nextpage);
	    nextpage = &page[page->pages_in_set - 1];
	    nextpage->pool_descriptor = &pa_alloc_pool;
	    nextpage->pages_in_set    = page->pages_in_set;
	}
    }

    if (page->pages_in_set >= npages) {
	/*
	 * The current block is bigger than it needs to be
	 * so we can reduce it (only if we can make another
	 * free block out of the remaining space).
	 */
	if (page->pages_in_set > npages) {
	    nextpage = &page[npages];
	    nextpage->pool_descriptor    = &pa_alloc_pool;
	    nextpage->pages_in_set       = page->pages_in_set - npages;
	    nextpage[-1].pool_descriptor = &pa_alloc_pool;
	    nextpage[-1].pages_in_set    = npages;
	    page->pages_in_set           = npages;
	    page_free(nextpage);
	}
	block = dtop(page);
    } else {
	/*
	 * We couldn't get enough space for the new
	 * size where the block is currently, so
	 * we must start over (alloc, copy, free).
	 */
	if ((block = page_alloc(npages)) == (void *)NULL)
	    return ((void *)NULL);
	bcopy((char *)dtop(page),
	      (char *)block,
	      (int)page->pages_in_set * PAGE_SIZE);
	page_free(page);
    }
#ifdef DEBUG
    if (paldopagecheck)
	check_pages();
#endif
#if defined(REF_TRACE) || defined(DEBUG)
    if (mem_trace && internal_alloc == 0)
        pstack_trace(block, PAGE_SIZE * npages);
#endif
    return (block);
}

void
page_free(page)
register PA_Page	*page;
{
    register PA_Page	*nextpage;
    register Uns32	npages;

#if defined(REF_TRACE) || defined(DEBUG)
    if (mem_trace)
        pstack_trace(page, 0xffffffff);
#endif
    /*
     * Determine how many pages are being freed.
     */
    if (page->pool_descriptor->type == pa_allocation)
	npages = page->pages_in_set;
    else
 	npages = 1;

    /*
     * Try to coalesce this set of pages with the
     * previous set of pages in memory (if they are free).
     */
    nextpage = page - 1;
    if (nextpage->pool_descriptor == &pa_free_pool) {
	/*
	 * Coalesce with the preceding
	 * page set.
	 */
	nextpage = &page[-(nextpage->pages_in_set)];
	assert((Page *)nextpage > page_table);
	npages += nextpage->pages_in_set;
	assert(npages < NUM_VM_PAGES);
	remove_page_from_pool(&pa_free_pool, nextpage);
	page = nextpage;
    }

    /*
     * Try to coalesce this set of pages with the
     * next set of pages in memory (if they are free).
     */
    nextpage = &page[npages];
    assert(((Page *)nextpage) <= &page_table[NUM_VM_PAGES]);
    if (((Page *)nextpage) < &page_table[NUM_VM_PAGES]
	&& nextpage->pool_descriptor == &pa_free_pool) {
	/*
	 * Coalesce with the following
	 * page set.
	 */
	npages += nextpage->pages_in_set;
	assert(npages < NUM_VM_PAGES);
	remove_page_from_pool(&pa_free_pool, nextpage);
	nextpage += nextpage->pages_in_set;
    }

    /* Lastly, place the new set of pages
     * in the free page pool or return them
     * to the system.
     */
    assert(nextpage == &page[npages]);
    if (nextpage->pool_descriptor == &unavailable_pool && npages > 1) {
	assert(nextpage == &btod(last_sbrk)->pa);
	brk(last_sbrk = (char *) dtop(page + 1));
	assert(last_sbrk == sbrk(0));

	/*
	 * Mark the pages which are outside of
	 * the current allocated address space.
	 */
	while (--nextpage > page) {
	    nextpage->pool_descriptor = &unavailable_pool;
	    nextpage->next_page	      = nextpage->last_page   = dtoi(page);
	    nextpage->pages_in_set    = 1;
	}
	npages = 1;
	assert((nextpage + 1) == &btod(last_sbrk)->pa);
    } else
	--nextpage;
    assert(nextpage == &page[npages - 1]);
    page->pool_descriptor = &pa_free_pool;
    page->pages_in_set    = npages;
    page->tail_wastage    = 0;
    nextpage->pool_descriptor = &pa_free_pool;
    nextpage->pages_in_set    = npages;
    add_page_to_pool(&pa_free_pool, page);
#ifdef DEBUG
    if (paldopagecheck)
	check_pages();
#endif
}

void *
palloc(pool, size)
register Pool	*pool;
Uns32		size;
{
    void	*retptr = NULL;

#if defined(REF_TRACE) || defined(DEBUG)
    int rndup;
    int user_request_size = size;
    internal_alloc = 1;
#endif

    if (size > PAGE_SIZE - POM_OVERHEAD)
	pool = &pa_alloc_pool;
    else {
	if (size == 0)
	    ++size;
	if (pool == NULL && (pool = default_pom_pool) == NULL) {
	    if ((pool = bucket_slot(size)) == 0)
		pool = &generic_pom_pool;
	}
    }

    switch (pool->type) {
	case hpa_allocation: {
	    register HPA_Page	*page;
	    register HPA_Block	*block = NULL;

	    assert(size <= pool->scheme_data);
	    page = &pool->current_page->hpa;
	    assert(page == NULL || page->pool_descriptor == pool);

	    if (page != NULL) {
		if ((block = page->current_block) == NULL) {
		    register HPA_Page	*p;

		    /* Find the next page to allocate from. */
		    for (p = &page_table[page->next_page].hpa;
			 p != &pool->current_page->hpa;
			 p = &page_table[p->next_page].hpa) {
			/*
			 * REMIND - Should we search for page
			 * with most free blocks, or stop at
			 * first page with any free blocks?
			 */
			assert(p->pool_descriptor == pool);
			if (p->num_free_blocks > page->num_free_blocks)
			    page = p;
		    }
		    pool->current_page = (Page *)page;
		    block = page->current_block;
		}
	    }

	    if (block == NULL) {
		register unsigned	i;
		register unsigned	pagenum;

		/*
		 * There are no more pages in this pool with free blocks!
		 * Let's assign a new page to the pool.
		 */
		size = pool->scheme_data;
		if ((block = (HPA_Block *) new_page()) == (HPA_Block *)NULL)
		    return ((void *)NULL);
		pagenum = btoi(block);
		page = &page_table[pagenum].hpa;
		add_page_to_pool(pool, page);
		pool->current_page = &page_table[page->next_page];

		/*
		 * Now let's split the page into a free list.
		 */
		{
		    register HPA_Block	*pagestart;
		    
		    pagestart = block;
		    i = page->num_free_blocks = PAGE_SIZE / size;
		    while (--i > 0)
			block = (hpa_link(block)
				 = (HPA_Block *) nextblk(block, size));
		    assert(&btod(nextblk(block, size-1))->hpa == page);
		    hpa_link(block) = NULL;
		    block = pagestart;
		}
	    }

	    page->current_block = hpa_link(block);
	    --page->num_free_blocks;
	    assert((page->current_block == NULL
		    && page->num_free_blocks == 0)
		   || samepage(page->current_block, block));
	    retptr = (void *)block;
	    break;
	}

	case pom_allocation: {
	    register POM_Page	*page;
	    register POM_Block	*block = NULL;

	    size = round_pom_size(size);
	    assert(size <= PAGE_SIZE);
	    page = &pool->current_page->pom;
	    assert(page == NULL || page->pool_descriptor == pool);

	    if (page != NULL) {
		assert(page->current_free <= (Uns16)PAGE_SIZE);
	      if (palfirstfit) {
		if (page->current_free < size) {
		    if (page->total_free > (Uns32) page->current_free * 2) {
			/*
			 * We must search this page for a big enough
			 * free block, or to update the current_block
			 * field with the biggest on this page before
			 * we switch pages.
			 */
			block = scan_pom_page(page, size);
		    }

		    if (page->current_free < size) {
			/*
			 * We still haven't found a block big enough!
			 * Start scanning pages.
			 */
			if (block = scan_pom_pool(pool, size)) {
			    page = &btod(block)->pom;
			} else {
			    if (block = scan_pom_pool(&pom_cess_pool, size)) {
				page = &btod(block)->pom;
				remove_page_from_pool(&pom_cess_pool, page);
				add_page_to_pool(pool, page);
			    }
			}
			pool->current_page = (Page *)page;
		    }
		} else
		    block = page->current_block;
	      } else {
		if (page->total_free > (Uns32) page->current_free * 2)
		    (void) scan_pom_page(page, PAGE_SIZE + 1);

		if (block = scan_pom_pool(pool, size)) {
		    page = &btod(block)->pom;
		} else {
		    if (block = scan_pom_pool(&pom_cess_pool, size)) {
			page = &btod(block)->pom;
			remove_page_from_pool(&pom_cess_pool, page);
			add_page_to_pool(pool, page);
		    }
		}
		if ((pool->current_page = (Page *)page)
			&& page->current_free >= size)
		    block = scan_pom_page(page, size);
	      }
	    }

	    if (block == NULL) {
		register Uns16	pagenum;
		
		/*
		 * There is no free block on any of the pool's
		 * pages big enough to satisfy the request.
		 * Let's assign a new page to the pool.
		 */
		if ((block = (POM_Block *) new_page()) == (POM_Block *)NULL)
		    return ((void *)NULL);
		pagenum = btoi(block);
		page = &page_table[pagenum].pom;
		add_page_to_pool(pool, page);
		pool->current_page = (Page *)page;

		/*
		 * Now let's form the page into one big free block.
		 */
		page->current_block = block;
		page->current_free = page->total_free =
				     pom_size(block)  = PAGE_SIZE;
		set_prev(block, 0);
		markfree(block);
		pom_next(block) = 0;
		pom_last(block) = 0;
	    }

	    if (pom_size(block) > size + sizeof(POM_Block)) {
		register Uns16		new_block_size;
		register POM_Block	*neighbor;

		/*
		 * Now we must disect block to get
		 * a chunk of the right size.
		 */
#ifdef QUICKCHOP
		/*
		 * REMIND - hacking off the *end* of
		 * a block decreases probability of
		 * being able to do a trivial realloc
		 * but simplifies the code.
		 */
		assert(block == page->current_block);
		page->current_free = new_block_size
				   = (pom_size(block) -= size);
		assert(page->current_free <= (Uns16)PAGE_SIZE);
		block = nextblk(block, new_block_size);
		pom_size(block) = size;
		set_prev(block, new_block_size);
		neighbor = nextblk(block, size);
		if (samepage(block, neighbor))
		    set_prev(neighbor, size);
#else /* QUICKCHOP */
		assert(block == page->current_block);
		page->current_free = new_block_size
				   = (pom_size(block) - size);
		assert(page->current_free <= (Uns16)PAGE_SIZE);
		page->current_block = neighbor = nextblk(block, size);
		pom_size(block) = size;
		pom_size(neighbor) = new_block_size;
		set_prev(neighbor, size);
		markfree(neighbor);
		if (pom_next(block)) {
		    pom_last(nextblk(block, pom_next(block))) += size;
		    pom_next(nextblk(block, pom_last(block))) += size;
		    pom_next(neighbor) = pom_next(block) - size;
		    pom_last(neighbor) = pom_last(block) - size;
		} else {
		    pom_next(neighbor) = 0;
		    pom_last(neighbor) = 0;
		}
		neighbor = nextblk(neighbor, new_block_size);
		if (samepage(block, neighbor))
		    set_prev(neighbor, new_block_size);
#endif /* QUICKCHOP */
	    } else {
		register Sgn16	next = pom_next(block);
		register Sgn16	last = pom_last(block);

		/*
		 * Remove the allocated block
		 * from the free list chain.
		 */
		if (next != 0) {
		    pom_next(nextblk(block, last)) += next;
		    pom_last(nextblk(block, next)) += last;
		    if (block == page->current_block)
			page->current_free = pom_size(
				page->current_block = nextblk(block, next));
		    assert(page->current_free <= (Uns16)PAGE_SIZE);
		} else {
		    page->current_block = NULL;
		    page->current_free  = 0;
		}
	    }
	    assert(pom_size(block) >= size);
	    markalloc(block);
	    page->total_free -= pom_size(block);
#ifdef DEBUG
	    rndup = size - 4 - user_request_size;
	    assert(rndup <= 4);
	    if (rndup == 4)
		pom_rndup(block) = 3;
	    else
		pom_rndup(block) = rndup;
#endif
	    retptr = pom_data(block);
	    break;
	}

	case pa_allocation: {
	    register PA_Page	*page;
            Uns32 pagenum = (size + PAGE_SIZE-1) / PAGE_SIZE;
            
            if (pagenum)
                retptr = page_alloc(pagenum);

	    if (retptr == (void *)NULL)
		return ((void *)NULL);
	    page = &btod(retptr)->pa;
	    page->tail_wastage = page->pages_in_set * PAGE_SIZE - size;
	    break;
	}

	default:
	    (void) fprintf(stderr, "Unknown pool handed to palloc.\n");
	    break;
    }
#ifdef DEBUG
    if (paldopoolcheck)
	check_pool(pool);
#endif
#if defined(REF_TRACE) || defined(DEBUG)
    if (mem_trace != 0)
        pstack_trace(retptr, user_request_size);
    internal_alloc = 0;
#endif
    return (retptr);
}

void *
prealloc(userptr, request_size)
void	*userptr;
Uns32	request_size;
{
    register Page	*page = btod(userptr);
    Pool		*pool = page->pa.pool_descriptor;
#if defined(REF_TRACE) || defined(DEBUG)
    int was_reported = 0;       /* Allocation trace back recorded via palloc? */
    int no_preallocs = 0;	/* Turn of mem tracing temporarily */
    int user_request_size = request_size;
    int rndup;

    internal_alloc = 1;	  		/* Don't record page allocs */
#endif

    if (!userptr) {
#if defined(REF_TRACE) || defined(DEBUG)
        internal_alloc = 0;
#endif
	return (palloc((Pool *)NULL, request_size));
    }

#if defined(REF_TRACE) || defined(DEBUG)
    if (mem_trace && all_preallocs == 0 && isaccounted(userptr) == 0) {
        mem_trace = 0;		/* Don't trace reallocs of old mem */
        no_preallocs = 1;
    }
#endif

    if (request_size == 0)
	++request_size;

    switch (pool->type) {
	case hpa_allocation: {
	    /*
	     * Only allow reallocs on generic hpa pools.
	     * The other hpa pools are supposed to be
	     * allocations based on type.  They shouldn't
	     * be re-sized.
	     */
	    /* REMIND - make this #ifdef DEBUG ? */
	    if (pool != bucket_slot((Sgn32) pool->scheme_data)) {
		assert(pool->type != hpa_allocation);
#if defined(REF_TRACE) || defined(DEBUG)
		if(mem_trace != 0)
		    pstack_trace(0, user_request_size);
		internal_alloc = 0;
#endif
		return NULL;
	    }

	    /*
	     * Let's ignore resizing smaller for efficiency.
	     * If the block fits in the bucket it is in, then
	     * let it go (the generic hpa buckets should be
	     * fairly small anyway).  If it's bigger, move it
	     * to a pom block where resizeable blocks belong.
	     */
	    if (request_size > pool->scheme_data) {
		register void	*newptr;

		newptr = palloc(&generic_pom_pool, request_size);
		if (newptr == (void *)NULL) {
#if defined(REF_TRACE) || defined(DEBUG)
		    internal_alloc = 0;
#endif
		    return ((void *)NULL);
		}
#if defined(REF_TRACE) || defined(DEBUG)
		++was_reported;
#endif
		bcopy((char *)userptr, (char *)newptr,
		      (int)pool->scheme_data);
		pfree(userptr);
		userptr = newptr;
	    }
	    break;
	}

	case pom_allocation: {
	    register POM_Block	*fromblock;
	    register POM_Block	*nextblock;
	    register Uns32	block_size;
	    register Uns32	new_size;

	    new_size = round_pom_size(request_size);
	    fromblock = pom_block(userptr);
	    assert(!isfree(fromblock));
	    block_size = pom_size(fromblock);

	    if (block_size < new_size) {
		/*
		 * We need more room in our block.
		 * First check if the next block
		 * can give us enough space.
		 */
		nextblock = nextblk(fromblock, block_size);
		if (samepage(nextblock, fromblock) && isfree(nextblock) &&
			block_size + pom_size(nextblock) >= new_size) {
		    register Sgn16	next = pom_next(nextblock);
		    register Sgn16	last = pom_last(nextblock);

		    /*
		     * Coalescing with the following
		     * block will give us the space
		     * we need, so do it.
		     */
		    pom_size(fromblock) = block_size += pom_size(nextblock);
		    page->pom.total_free -= pom_size(nextblock);
		    if (next != 0) {
			/*
			 * We need to remove the block from
			 * the free list of this page.
			 */
			pom_next(nextblk(nextblock, last)) += next;
			pom_last(nextblk(nextblock, next)) += last;
			if (nextblock == page->pom.current_block) {
			    /*
			     * Update the current_block
			     * pointers in the page descriptor.
			     */
			    page->pom.current_free =
				    pom_size(page->pom.current_block =
						nextblk(nextblock, next));
			    assert(page->pom.current_free <= (Uns16)PAGE_SIZE);
			}
			if (pool->current_page != page) {
			    register POM_Block	*blk;
			    POM_Block		*big;
			    register Uns16	big_size;

			    /*
			     * If this isn't the current page for this
			     * pool, then we must ensure that the
			     * current_block pointer points at the biggest
			     * block on this page.  We must rescan the
			     * page to be sure.
			     */
			    big = blk = page->pom.current_block;
			    big_size  = page->pom.current_free;
			    while ((blk = nextblk(blk, pom_next(blk)))
				    != page->pom.current_block) {
				if (pom_size(blk) > big_size) {
				    big = blk;
				    big_size = pom_size(blk);
				}
			    }
			    page->pom.current_block = big;
			    page->pom.current_free  = big_size;
			    assert(page->pom.current_free <= (Uns16)PAGE_SIZE);
			}
		    } else {
			/*
			 * This was the last free block
			 * on this page.  Zero the free list.
			 */
			page->pom.current_block = NULL;
			page->pom.current_free  = 0;
		    }
		    nextblock = nextblk(fromblock, block_size);
		    if (samepage(nextblock, fromblock))
			set_prev(nextblock, block_size);
		}
	    }

	    if (block_size >= new_size) {
		/*
		 * The current block is bigger than it needs to be
		 * so we can reduce it (only if we can make another
		 * free block out of the remaining space).
		 */
		if (block_size >= new_size + sizeof(POM_Block)) {
		    nextblock = nextblk(fromblock, new_size);
		    pom_size(fromblock) = new_size;
		    pom_size(nextblock) = block_size - new_size;
		    set_prev(nextblock, new_size);
		    markalloc(nextblock);
		    pfree(pom_data(nextblock));
		}
#ifdef DEBUG
	        rndup = new_size - 4 - request_size;
	        assert(rndup <= 4);
	        if (rndup == 4)
		    pom_rndup(fromblock) = 3;
	        else
		    pom_rndup(fromblock) = rndup;
#endif
		assert(userptr == pom_data(fromblock));
	    } else {
		register void	*newblock;

		/*
		 * We couldn't get enough space for the new
		 * size where the block is currently, so
		 * we must start over (alloc, copy, free).
		 */
		newblock = palloc(pool, request_size);
		if (newblock == (void *)NULL) {
#if defined(REF_TRACE) || defined(DEBUG)
		    internal_alloc = 0;
#endif
		    return ((void *)NULL);
		}
#if defined(REF_TRACE) || defined(DEBUG)
		++was_reported;
#endif
		bcopy((char *)userptr, (char *)newblock,
		      (int)(block_size - POM_OVERHEAD));
		pfree(userptr);
		userptr = newblock;
	    }
	    break;
	}

	case pa_allocation:
	    userptr = page_realloc((PA_Page *)page,
				   (request_size + PAGE_SIZE-1) / PAGE_SIZE);
	    page = btod(userptr);
	    page->pa.tail_wastage = page->pa.pages_in_set * PAGE_SIZE
				    - request_size;
	    break;

	default:
	    (void) fprintf(stderr, "Unknown pool for prealloc ptr.\n");
	    break;
    }
#ifdef DEBUG
    if (paldopoolcheck)
	check_pool(pool);
#endif
#if defined(REF_TRACE) || defined(DEBUG)
    if (was_reported == 0 && mem_trace != 0) {
        pstack_trace(userptr, user_request_size);
    }
    if (no_preallocs)
        mem_trace = 1;		/* Turn on if temporarily off */
    internal_alloc = 0;
#endif
    return (userptr);
}

void
pfree(freeptr)
void	*freeptr;
{
    register Uns16	pagenum = btoi(freeptr);
    register Page	*page = &page_table[pagenum];
    Pool		*pool = page->pa.pool_descriptor;

#if defined(REF_TRACE) || defined(DEBUG)
    if (mem_trace != 0)
	pstack_trace(freeptr, 0xffffffff); /* All bits on is a flag */
#endif
    switch (pool->type) {
	case hpa_allocation:
	    if (++page->hpa.num_free_blocks
			== ((Uns32)PAGE_SIZE / (pool->scheme_data))) {

		/*
		 * Untangle the page from the
		 * pool's list of pages.
		 */
		remove_page_from_pool(pool, page);
		page_free((PA_Page *)page);
	    } else {
#ifdef DEBUG
		memset(freeptr, 0x55555555, pool->scheme_data);
#endif
		hpa_link((HPA_Block *)freeptr) = page->hpa.current_block;
		page->hpa.current_block = (HPA_Block *)freeptr;
	    }
	    break;

	case pom_allocation: {
	    register POM_Block	*block;
	    register Uns16	block_size;

	    block = pom_block(freeptr);
	    assert(!isfree(block));
	    block_size = pom_size(block);
#ifdef DEBUG
	    memset(freeptr, 0x55555555, block_size - POM_OVERHEAD);
#endif

	    if ((page->pom.total_free += block_size) == PAGE_SIZE) {
#ifdef DEBUG
		if (palloc_verbose && pool == &pom_cess_pool)
		    fprintf(stderr, "Freeing a page from cess pool.\n");
#endif
		/*
		 * Untangle the page from the
		 * pool's list of pages.
		 */
		remove_page_from_pool(pool, page);
		page_free((PA_Page *)page);
	    } else {
		register POM_Block	*neighbor;

		neighbor = prevblk(block, get_prev(block));
		if (isfree(neighbor)) {
		    /*
		     * Coalesce the block with
		     * its previous neighbor.
		     */
		    block_size += pom_size(neighbor);
		    block = neighbor;
		}

		neighbor = nextblk(block, block_size);
		if (samepage(neighbor, block)) {
		    if (isfree(neighbor)) {
			register Sgn16	next = pom_next(neighbor);
			register Sgn16	last = pom_last(neighbor);

			/*
			 * Remove the forward neighbor
			 * from the free list chain.
			 */
			if (next != 0) {
			    /*
			     * Neighbor is not the only free
			     * block on the chain, rearrange
			     * the links of its neighbors.
			     */
			    pom_next(nextblk(neighbor, last)) += next;
			    pom_last(nextblk(neighbor, next)) += last;
			    if (neighbor == page->pom.current_block)
				page->pom.current_free = pom_size(
					    page->pom.current_block =
						    nextblk(neighbor, next));
			    assert(page->pom.current_free <= (Uns16)PAGE_SIZE);
			} else {
			    assert(!isfree(block));
			    page->pom.current_block = NULL;
			    page->pom.current_free  = 0;
			}

			/*
			 * Coalesce the block with
			 * its forward neighbor.
			 */
			block_size += pom_size(neighbor);
			neighbor = nextblk(block, block_size);
			if (samepage(neighbor, block))
			    set_prev(neighbor, block_size);
		    } else
			set_prev(neighbor, block_size);
		}

		/*
		 * At this point, the block has been completely
		 * coalesced with its adjacent blocks in memory
		 * and block points at the new block to be inserted
		 * into the chain of free blocks.  If the block
		 * is free, then it was coalesced with a previous
		 * neighbor and is already in the chain.
		 */
		if (!isfree(block)) {
		    register POM_Block	*cur = page->pom.current_block;

		    markfree(block);
		    if (cur == NULL) {
			pom_next(block) = 0;
			pom_last(block) = 0;
			page->pom.current_block = block;
			page->pom.current_free  = block_size;
			assert(page->pom.current_free <= (Uns16)PAGE_SIZE);
		    } else {
			neighbor = nextblk(cur, pom_last(cur));
			pom_last(cur) =
			    0 - (pom_next(block) =
				     (char *)cur - (char *)block);
			pom_next(neighbor) =
			    0 - (pom_last(block) =
				     (char *)neighbor - (char *)block);
		    }
		}

		/*
		 * Make sure that the current_block and
		 * current_free pointers are up to date
		 * (pointing at the biggest free block on
		 * the page).
		 */
		if (page->pom.current_free < block_size) {
		    page->pom.current_block = block;
		    page->pom.current_free = block_size;
		    assert(page->pom.current_free <= (Uns16)PAGE_SIZE);
		}
		pom_size(block) = block_size;
	    }
	    break;
	}

	case pa_allocation:
	    assert (pool == &pa_alloc_pool);
#ifdef DEBUG
	    memset(freeptr, 0x55555555, page->pa.pages_in_set * PAGE_SIZE);
#endif
	    page_free((PA_Page *)page);
	    break;

	default:
	    (void) fprintf(stderr, "Unknown pool for pfree ptr.\n");
	    break;
    }
#ifdef DEBUG
    if (paldopoolcheck)
	check_pool(pool);
#endif
}

void
palloc_status(VMbreak, assigned, used)
Uns32	*VMbreak;
Uns32	*assigned;
Uns32	*used;
{
    register unsigned	sum_assigned = 0, sum_used = 0;
    register Pool	*pool;
    register Page	*page;
#ifdef DEBUG
    unsigned int	roundups = 0;
    unsigned int	unacct = 0;
    POM_Block		*block, *curblock;
#endif

    for (page = btod(&page_table[NUM_VM_PAGES]);
	 page < btod(last_sbrk);) {
	pool = page->gen.pool_descriptor;
	switch (pool->type) {
	case hpa_allocation:
	    sum_assigned += PAGE_SIZE;
	    sum_used     += (((Uns32)PAGE_SIZE / pool->scheme_data)
			    - page->hpa.num_free_blocks) * pool->scheme_data;
	    ++page;
	    break;
	case pom_allocation:
	    sum_assigned += PAGE_SIZE;
	    sum_used     += PAGE_SIZE - page->pom.total_free;
#ifdef DEBUG
            block = (POM_Block *) dtop(page);
            while (btod(block) == page) {
                if (!isfree(block)) {
                    roundups = roundups + pom_rndup(block);
		    unacct += 4;
                }
                block = nextblk(block, pom_size(block));
            }
#endif
	    ++page;
	    break;
	case pa_allocation:
	    if (pool != &pa_free_pool) {
		sum_assigned += page->pa.pages_in_set * PAGE_SIZE;
		sum_used     += page->pa.pages_in_set * PAGE_SIZE
				- page->pa.tail_wastage;
	    }
	    page += page->pa.pages_in_set;
	    break;
	}
    }

    *VMbreak = (Uns32)(last_sbrk - (char *)page_table);
    *assigned = sum_assigned;
#ifdef DEBUG
    *used     = sum_used - unacct - roundups;
#else
    *used     = sum_used;
#endif
}

Pool *
pset_default_pool(pool)
Pool	*pool;
{
    register Pool	*opool;

    if (pool != NULL && pool->type != pom_allocation)
	pool = NULL;
    opool = default_pom_pool;
    default_pom_pool = pool;
    return (opool);
}

void
name_pool(pool, len, str)
Pool	*pool;
char	*str;
{
    if (len < 0)
	len = strlen(str);
    pool->description = str;
    pool->desclen     = len;
}

/*
 * Loop through the pages of a pool,
 * executing func(block, PAGE_SIZE, prot) for each.
 */
static int
dopages(pool, prot, func)
Pool	*pool;
int	 prot;
int	(*func) ();
{
    register Page	*page = pool->current_page;
    register int	pagenum, npages;
    register void	*block;
    
    /*
     * Loop through all pages assigned to this pool and call func on each one.
     */
    if (page == NULL)
	return 0;
    pagenum = dtoi(page);
    do {
	assert (page->pa.pool_descriptor == pool);
	switch (pool->type) {
	case pa_allocation:
	    /* Account for each page in a Page Allocator set. */
	    for (npages = page->pa.pages_in_set; npages > 0; --npages) {
		block = dtop(&page_table[pagenum]);
		if (func(block, PAGE_SIZE, prot))
		    return -1;
		pagenum++;
	    }
	    break;
	case pom_allocation:
	case hpa_allocation:
	    /* Account for the single page in POM/HPA pools. */
	    block = dtop(page);
	    if (mprotect(block, PAGE_SIZE, prot))
		return -1;
	    break;
	default:
	    /* what kind of pool type is this? */
	    assert(0);
	    break;
	}
	pagenum = page->gen.next_page;
	page = &page_table[pagenum];
    } while (page != pool->current_page);
    return 0;
}

static int
protectfunc (pageaddr, flags)
    void	*pageaddr;
    int		 flags;
{
    return (mprotect(pageaddr, PAGE_SIZE, flags));
}

static int
syncfunc (pageaddr, flags)
    void	*pageaddr;
    int		 flags;
{
    return (msync(pageaddr, PAGE_SIZE, flags));
}

/*
 * Memory protect the pages of a pool.
 * See man page for mmap for values of prot.
 */
int
pprotect(pool, prot)
Pool	*pool;
int	 prot;
{
    return dopages(pool, prot, protectfunc);
}

/*
 * Sync the pages of a pool to permanent storage.
 * See man page for msync for values of flags.
 */
int
psync(pool, flags)
Pool	*pool;
int	 flags;
{
    return dopages(pool, flags, syncfunc);
}


#if defined(SYSV) && defined(DEBUG)

int 
isaccounted(addr)
  unsigned long addr;
{
    return (-1);
}


int 
pstack_trace(addr, size)
  unsigned long addr, size;
{
}

#endif defined(SYSV) && defined(DEBUG)
