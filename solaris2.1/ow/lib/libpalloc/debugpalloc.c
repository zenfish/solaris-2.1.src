#ifndef lint 
static char sccsid[] = "@(#)debugpalloc.c 23.3 90/08/30 SMI";        
#endif

/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */

/*
 * debugpalloc.c
 *	Stubs for the page localizing memory management system.
 *
 *	This file provides routines to allow over-riding the
 *	page localizing memory management system with calls to
 *	malloc.  This allows the use of the debugmalloc.o
 *	routines for debugging and the mallometer for monitoring.
 */

#include <malloc.h>
#include <palloc/palloc.h>
#include <palloc/memaccount.h>

#ifndef NULL
#define NULL 0
#endif

/* LINTLIBRARY */

Pool generic_hpa_bucket[1];

/* ARGSUSED */
void *
palloc(pool, size)
Pool	*pool;
Uns32	size;
{
    return ((void *) malloc(size));
}

void *
prealloc(oldptr, newsize)
void	*oldptr;
Uns32	newsize;
{
    if (!oldptr)
	return ((void *) malloc(newsize));
    else
	return ((void *) realloc((char *)oldptr, newsize));
}

void
pfree(oldptr)
void	*oldptr;
{
    free((char *)oldptr);
}

void *
qalloc(size)
Uns32	size;
{
    return ((void *) malloc(size));
}

void *
qrealloc(oldptr, newsize)
void	*oldptr;
Uns32	newsize;
{
    if (!oldptr)
	return ((void *) malloc(newsize));
    else
	return ((void *) realloc((char *)oldptr, newsize));
}

void
qfree(oldptr)
void	*oldptr;
{
    free((char *)oldptr);
}

/* ARGSUSED */
void *
snoopalloc(str, size)
char	*str;
Uns32	size;
{
    return ((void *) malloc(size));
}

/* ARGSUSED */
void *
snoopcalloc(str, nelem, size)
char	*str;
Uns32	nelem;
Uns32	size;
{
    register void	*block;

    block = (void *) malloc(nelem * size);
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
    if (!block)
	return ((void *) malloc(size));
    else
	return ((void *) realloc((char *)block, size));
}

void
palloc_status(VMbreak, assigned, used)
Uns32	*VMbreak;
Uns32	*assigned;
Uns32	*used;
{
    struct mallinfo		info;

    info = mallinfo();
    *VMbreak = (Uns32)info.arena;
    *used = (Uns32)info.usmblks + (Uns32)info.uordblks;
    *assigned = *used + (Uns32)info.fsmblks + (Uns32)info.fordblks;
}

dump_pages(fd, type)
int	fd;
int	type;
{
	write (fd, "Program was linked with malloc\n", 31);
}

Pool *
pset_default_pool(pool)
Pool	*pool;
{
    return ((Pool *)NULL);
}

Family		family_list[MAXFAMILIES];
unsigned	num_families = 0;

Pool *
new_pool(pool_storage, size, str_desc)
Pool	*pool_storage;
Uns32	size;
char	*str_desc;
{
    return (pool_storage);
}

void
name_pool(pool, len, str)
Pool	*pool;
char	*str;
{
}

void
discard_pool(pool)
Pool* pool;
{
}

