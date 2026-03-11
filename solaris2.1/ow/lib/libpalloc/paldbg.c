#ifndef lint 
static char sccsid[] = "@(#)paldbg.c 23.4 91/08/19 SMI";        
#endif

/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */

/*
 * paldbg.c
 *	Debug routines for the page localizing memory management system.
 *
 *	This file provides routines for checking the consistency and
 *	sanity of the pools managed by the palloc() memory allocation
 *	system.
 */

#include <memory.h>		/* memset() et.al. */
#include <Core/defs.h>
#include <palloc/palloc.h>

#define NUM_HPA_BUCKETS		6
#define POOL_MARK		((Uns32) 0x80000000)
#define markpool(p)		((p)->description = (char *) \
				 (((Uns32) (p)->description) | POOL_MARK))
#define unmarkpool(p)		((p)->description = (char *) \
				 (((Uns32) (p)->description) & ~POOL_MARK))
#define poolmarked(p)		(((Uns32) (p)->description) & POOL_MARK)

char *sbrk();

#ifdef DEBUG
static char	pages[NUM_VM_PAGES];

extern int	paldopagecheck;
extern int	paldopoolcheck;

check_pages ()
{
    register Page	*page;
    register Pool	*pool;
    register Page	*brk_page = btod(sbrk(0));
    register int	pagenum, npages;

    /* Zero the pages array to indicate no assigned pages. */
    memset(pages, '\0', sizeof(pages));

    /* Account for the free pages in the PA free pool. */
    account_for_pool(&pa_free_pool);

    /* Since the pa_alloc_pool is not maintained in
     * a linked list, search for its pages in the
     * page_table and account for them individually.
     * Also, account for the pools of the non-PA pools
     * as they are encountered, marking them so that
     * each pool will only be accounted for once.
     */
    for (page = btod(page_table + NUM_VM_PAGES);
	 page < brk_page; ) {
	pool = page->pa.pool_descriptor;
	if (pool->type == pa_allocation) {
	    if (pool == &pa_alloc_pool) {
		pagenum = dtoi(page);
		for (npages = page->pa.pages_in_set; npages > 0; --npages)
		    ++pages[pagenum++];
	    }
	    page += page->pa.pages_in_set;
	} else {
	    if (!poolmarked(pool)) {
		account_for_pool(pool);
		markpool(pool);
	    }
	    ++page;
	}
    }
    for (page = btod(page_table + NUM_VM_PAGES);
	 page < brk_page; ++page)
	unmarkpool(page->pa.pool_descriptor);

    /* Check the pages array to see if all pages are
     * assigned once and only once (i.e. pages[index] == 1).
     * All pages outside the range of the "heap" pages should
     * not be assigned (i.e. pages[index] == 0).
     */
    assert(page == brk_page);
    npages = btoi(page_table + NUM_VM_PAGES);
    for (pagenum = 0; pagenum < npages; ++pagenum)
	assert(pages[pagenum] == 0);
    assert(pagenum < dtoi(brk_page));
    npages = dtoi(brk_page);
    for (; pagenum < npages; ++pagenum)
	assert(pages[pagenum] == 1);
    assert(pagenum < NUM_VM_PAGES);
    for (; pagenum < NUM_VM_PAGES; ++pagenum)
	assert(pages[pagenum] == 0);
    assert(pagenum == NUM_VM_PAGES);
}

static
account_for_pool (pool)
     register Pool	*pool;
{
    register Page	*page = pool->current_page;
    register int	pagenum, npages;
    
    /* Loop through all pages assigned to this pool and account
     * for it by incrementing its use count in the pages array.
     */
    pagenum = dtoi(page);
    while (page) {
	assert (page->pa.pool_descriptor == pool);
	if (pool->type == pa_allocation) {
	    /* Account for each page in a Page Allocator set. */
	    for (npages = page->pa.pages_in_set; npages > 0; --npages)
		++pages[pagenum++];
	} else {
	    /* Account for the single page in POM/HPA pools. */
	    ++pages[pagenum];
	}
	pagenum = page->gen.next_page;
	page = &page_table[pagenum];

	/* Exit loop when we circle around to the start again. */
	if (page == pool->current_page)
	    page = NULL;
    }
}

check_pool(pool)
     register Pool	*pool;
{
    register Page	*page = pool->current_page;

    /* The pa_alloc_pool should be the only pool of
     * type pa_allocation that comes here.  It is
     * checked for consistency in the check_pages()
     * function, so just ignore it here.
     */
    if (pool == &pa_alloc_pool) {
	assert (page == NULL);
	return;
    }

    /* Loop through the pages in the pool and check
     * each for consistency based on the type of pool.
     */
    while (page) {
	assert(page->pa.pool_descriptor == pool);
	switch (pool->type) {
	case hpa_allocation: {
	    register HPA_Block	*block;
	    register int	i;

	    /* HPA pages should contain exactly as
	     * many free blocks in its linked list
	     * as is indicated in the page descriptor.
	     */
	    block = page->hpa.current_block;
	    for (i = page->hpa.num_free_blocks; --i >= 0; ) {
		assert(btod(block) == page);
		block = hpa_link(block);
	    }
	    assert (block == NULL);
	    break;
	}

	case pom_allocation: {
	    register unsigned	tot_free = 0;
	    register POM_Block	*block;
	    register POM_Block	*nextblock;

	    /* Each block on a POM page has a pair
	     * of sizes which must be consistent
	     * between it and its neighbors as well
	     * as there being no adjacent free blocks
	     * (they should have been coalesced by now).
	     */
	    block = (POM_Block *) dtop(page);
	    assert(get_prev(block) == 0);
	    nextblock = nextblk(block, pom_size(block));
	    while (btod(nextblock) == page) {
		assert(pom_size(block) >= sizeof(POM_Block));
		assert(pom_size(block) <= (Uns16) PAGE_SIZE);
		assert((pom_size(block) & 3) == 0);
		if (isfree(block))
		    tot_free += pom_size(block);
		assert(nextblock > block);
		assert(get_prev(nextblock) == pom_size(block));
		assert(!isfree(block) || !isfree(nextblock));
		block = nextblock;
		nextblock = nextblk(block, pom_size(block));
	    }
	    assert(nextblk(dtop(page), PAGE_SIZE) == nextblock);
	    assert(pom_size(block) >= sizeof(POM_Block));
	    assert(pom_size(block) <= (Uns16) PAGE_SIZE);
	    assert((pom_size(block) & 3) == 0);
	    if (isfree(block))
		tot_free += pom_size(block);
	    assert(tot_free == page->pom.total_free);

	    /* The free list of a POM page should
	     * contain exactly as many free bytes
	     * as indicated in the page descriptor.
	     * Each block on the free list also
	     * contains pointers to other blocks
	     * on the free list which must be consistent.
	     */
	    block = page->pom.current_block;
	    tot_free = 0;
	    assert((page->pom.total_free == 0 && block == NULL) ||
		   (page->pom.current_free == pom_size(block)));
	    while (tot_free < page->pom.total_free) {
		register POM_Block	*nextblock;

		assert(btod(block) == page);
		assert(page == pool->current_page ||
		       pom_size(block) <= page->pom.current_free);
		tot_free += pom_size(block);
		nextblock = nextblk(block, pom_next(block));
		assert(nextblk(nextblock, pom_last(nextblock)) == block);
		assert(nextblock != block ||
		       pom_size(block) == page->pom.total_free);
		block = nextblock;
	    }
	    assert(tot_free == page->pom.total_free);
	    assert(block == page->pom.current_block);
	    break;
	}

	default:
	    assert(pool->type == hpa_allocation ||
		   pool->type == pom_allocation);
	}

	/* Exit loop when we circle around to the start again. */
	if ((page = &page_table[page->hpa.next_page]) == pool->current_page)
	    page = NULL;
    }
}
#endif /* DEBUG */

static char *in_core;
char PoolFormat[] =
    "\"%.*s\" contains:\n";
char HPAPoolFormat[] =
    "\"%.*s\" contains (in blocks of %4d bytes):\n";
char PageSummary[] =
    "    %d pages, %d/%d allocated/total bytes, %d%% full.\n";
char BarSummary[] =
    "  %3d/%3d %.*s\n";
char HPAFormat[] =
    "  a page at %08X with %d/%d allocated/total blocks %3d%% full.\n";
char POMFormat[] =
    "  a page at %08X with %4d bytes (%4d biggest free), %3d%% full.\n";

char *
dobar(buffer, prefix, pc_core, ch_core, pc_alloc, ch_alloc)
char	*buffer;
char	prefix;
int	pc_core, pc_alloc;
char	ch_core, ch_alloc;
{
    register char	*p = buffer;
    register int	len = 0;

    *p++ = prefix;
    *p++ = ' ';
    *p++ = '|';
    pc_alloc -= pc_core;
    while (--pc_core >= 0) {
	*p++ = ch_core;
	--pc_core;
	++len;
    }
    while (--pc_alloc >= 0) {
	*p++ = ch_alloc;
	--pc_alloc;
	++len;
    }
    while (++len <= 50) {
	*p++ = ' ';
    }
    *p++ = '|';
    *p++ = '\n';
    *p-- = '\0';
    return(p);
}

void
dobarsummary(buffer, pc_core, pc_alloc, pages_core, pages, pool)
char	*buffer;
int	pc_core, pc_alloc, pages_core, pages;
Pool	*pool;
{
    register char	*p;

    p = dobar(buffer, ' ', pc_core, 'P', pc_alloc, 'p');
    (void) sprintf(p, BarSummary, pages_core, pages,
				  pool->desclen, pool->description);
}

dump_pages(fd, type)
int	fd, type;
{
    register Page	*page;
    register Pool	*pool;
    int			pages = 0, pages_in_core = 0;
    int			allocated = 0, alloc_in_core = 0;
    int			percent_allocated, percent_in_core;
    register Page	*brk_page = btod(sbrk(0));
    char		buffer[400];
    char		in_core_space[NUM_VM_PAGES];
    extern char		*last_sbrk;
    
#ifdef DEBUG
    if (paldopagecheck)
	check_pages();
#endif /* DEBUG */

    /* Get the "in core" status of the pages. */
    in_core = in_core_space;
    memset(in_core_space, '\0', sizeof(in_core_space));
    mincore(page_table + NUM_VM_PAGES,
	    last_sbrk - ((char *)(page_table + NUM_VM_PAGES)),
	    in_core_space + btoi(page_table + NUM_VM_PAGES));

    /* Dump the pages assigned to the free page pool. */
    dump_pool(fd, &pa_free_pool, type);

    /* Dump the pages assigned to the non-empty pools. */
    for (page = btod(page_table + NUM_VM_PAGES);
	 page < brk_page; ) {
	pool = page->pa.pool_descriptor;
	if (pool->type == pa_allocation)
	    page += page->pa.pages_in_set;
	else {
	    if (!poolmarked(pool)) {
		dump_pool(fd, pool, type);
		markpool(pool);
	    }
	    ++page;
	}
    }
    for (page = btod(page_table + NUM_VM_PAGES);
	 page < brk_page; ++page)
	unmarkpool(page->pa.pool_descriptor);

    /* Dump the pages assigned to the pa_alloc_pool
     * by scanning the page_table for them.
     */
    if (type == NUMBERS || type == BARGRAPH || type == PICTURE) {
	(void) sprintf (buffer, PoolFormat,
			pa_alloc_pool.desclen, pa_alloc_pool.description);
	(void) write (fd, buffer, strlen(buffer));
    }
    for (page = btod(page_table + NUM_VM_PAGES);
	 page < brk_page; ) {
	if (page->pa.pool_descriptor->type == pa_allocation) {
	    if (page->pa.pool_descriptor == &pa_alloc_pool) {
		pages_in_core += dump_one_page(fd, &pa_alloc_pool,
					       (Page *)page, type,
					       &allocated, &alloc_in_core);
		pages += page->pa.pages_in_set;
	    }
	    page += page->pa.pages_in_set;
	} else
	    page += 1;
    }
    percent_allocated = (pages ? (allocated * 100 / (pages * PAGE_SIZE)) : 0);
    if (type == NUMBERS)
	(void) sprintf (buffer, PageSummary,
			pages, allocated, pages * PAGE_SIZE,
			percent_allocated);
    else {
	percent_in_core = (pages ? (alloc_in_core * 100 / (pages * PAGE_SIZE))
			         : 0);
	dobarsummary(buffer, percent_in_core, percent_allocated,
			     pages_in_core, pages, &pa_alloc_pool);
    }
    (void) write (fd, buffer, strlen(buffer));
}

dump_pool(fd, pool, type)
    int			fd;
    register Pool	*pool;
{
    register Page	*page = pool->current_page;
    char		buffer[400];
    int			pages = 0, pages_in_core = 0;
    int			allocated = 0, alloc_in_core = 0;
    int			percent_allocated, percent_in_core;

    /* Print the one line header for the entire pool. */
    if (type == NUMBERS || type == BARGRAPH || type == PICTURE) {
	(void) sprintf (buffer,
			(pool->type == hpa_allocation)
				    ? HPAPoolFormat : PoolFormat,
			pool->desclen, pool->description, pool->scheme_data);
	(void) write (fd, buffer, strlen(buffer));
    }

#ifdef DEBUG
    if (paldopoolcheck && pool->type != pa_allocation)
	check_pool(pool);
#endif /* DEBUG */

    /* Loop through each page in the pool and
     * describe its free block contents.
     */
    while (page) {
	pages_in_core += dump_one_page(fd, pool, page,
				       type, &allocated, &alloc_in_core);
	if (pool->type == pa_allocation) {
	    pages += page->pa.pages_in_set;
	} else {
	    ++pages;
	}
	page = &page_table[page->gen.next_page];
	if (page == pool->current_page)
	    page = NULL;
    }
    percent_allocated = (pages ? (allocated * 100 / (pages * PAGE_SIZE)) : 0);
    if (type == NUMBERS)
	(void) sprintf (buffer, PageSummary,
			pages, allocated, pages * PAGE_SIZE,
			percent_allocated);
    else {
	percent_in_core = (pages ? (alloc_in_core * 100 / (pages * PAGE_SIZE))
			         : 0);
	dobarsummary(buffer, percent_in_core, percent_allocated,
			     pages_in_core, pages, pool);
    }
    (void) write (fd, buffer, strlen(buffer));
}

dump_one_page(fd, pool, page, type, allocated, alloc_in_core)
    int			fd;
    register Pool	*pool;
    register Page	*page;
    int			type, *allocated, *alloc_in_core;
{
    char	buffer [100];
    int		allocbytes, pages_in_core = 0;
    char	*p;

    /* Describe the contents of the page
     * differently depending on its type.
     */
    buffer[0] = '\0';
    if (pool->type == pa_allocation) {
	register	npages = page->pa.pages_in_set;
	register	wastage = page->pa.tail_wastage;
	allocbytes = npages * PAGE_SIZE - wastage;
	*allocated += allocbytes;
	if (type == NUMBERS)
	    (void) sprintf (buffer,
			    "  a set of %3d pages (%d bytes) at %08X.\n",
			    page->pa.pages_in_set, allocbytes, dtop(page));
	else {
	    p = buffer;
	    *p++ = ' ';
	    *p++ = ' ';
	    while (--npages >= 0) {
		if (in_core[dtoi(page)] & 1) {
		    *p++ = '*';
		    pages_in_core++;
		    *alloc_in_core += PAGE_SIZE;
		    if (npages == 0)		/* last page (partially full) */
			*alloc_in_core -= wastage;
		} else
		    *p++ = '+';
		page++;
	    }
	    if (type == BARGRAPH || type == PICTURE) {
		*p++ = '\n';
		*p++ = '\0';
	    } else
		buffer[0] = '\0';
	}
    } else if (pool->type == hpa_allocation) {
	int	total_blocks = (Uns32) PAGE_SIZE / pool->scheme_data;
	int	alloc_blocks = total_blocks - page->hpa.num_free_blocks;

	allocbytes = alloc_blocks * pool->scheme_data;
	*allocated += allocbytes;
	if (in_core[dtoi(page)] & 1) {
	    *alloc_in_core += allocbytes;
	    pages_in_core++;
	}
	if (type == NUMBERS)
	    (void) sprintf (buffer, HPAFormat,
			    dtop(page), alloc_blocks, total_blocks,
			    (allocbytes * 100) / PAGE_SIZE);
	else if (type == BARGRAPH)
	    (void) dobar(buffer, 
			 (in_core[dtoi(page)] & 1) ? '>' : ' ',
			 (allocbytes * 100) / PAGE_SIZE, 'x', 0, '?');
	else if (type == PICTURE) {
	    register HPA_Block	*block;
	    register char	*pageloc = (char *) dtop(page);
	    register int	begin, end;
	    (void) dobar(buffer, (in_core[dtoi(page)] & 1) ? '>' : ' ',
				 50, 'x', 0, '?');
	    for (block = page->hpa.current_block; block;
						  block = hpa_link(block)) {
		begin = (((char *)block) - pageloc)
		    * 50 / PAGE_SIZE;
		end = (((char *)block) + pool->scheme_data - 1 - pageloc)
		    * 50 / PAGE_SIZE;
		while (begin <= end) {
		    buffer[begin + 3] = ' ';
		    begin++;
		}
	    }
	}
    } else {
	allocbytes = PAGE_SIZE - page->pom.total_free;
	*allocated += allocbytes;
	if (in_core[dtoi(page)] & 1) {
	    *alloc_in_core += allocbytes;
	    pages_in_core++;
	}
	if (type == NUMBERS)
	    (void) sprintf (buffer, POMFormat,
			    dtop(page), allocbytes, page->pom.current_free,
			    (allocbytes * 100) / PAGE_SIZE);
	else if (type == BARGRAPH)
	    (void) dobar (buffer,
			  (in_core[dtoi(page)] & 1) ? '>' : ' ',
			  (allocbytes * 100) / PAGE_SIZE, 'x', 0, '?');
	else if (type == PICTURE) {
	    register POM_Block	*block;
	    register char	*pageloc = (char *) dtop(page);
	    register int	begin, end;
	    (void) dobar(buffer, (in_core[dtoi(page)] & 1) ? '>' : ' ',
				 0, '?', 0, '?');
	    for (block = (POM_Block *) dtop(page); btod(block) == page;
				 block = nextblk(block, pom_size(block))) {
		if (isfree(block))
		    continue;
		begin = (((char *)block) - pageloc)
		    * 50 / PAGE_SIZE;
		end = (((char *)block) + pom_size(block) - 1 - pageloc)
		    * 50 / PAGE_SIZE;
		while (begin <= end) {
		    buffer[begin + 3] = 'x';
		    begin++;
		}
	    }
	}
    }

    write (fd, buffer, strlen(buffer));

    return (pages_in_core);
}
