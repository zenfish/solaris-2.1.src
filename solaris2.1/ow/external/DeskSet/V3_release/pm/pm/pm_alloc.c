#ifndef lint
static char sccsid[] = "@(#)pm_alloc.c	1.1 11/12/90 SMI";
#endif /* lint */

/*
 *************************************************************************
 * Title:	Memory allocations stubs.
 * File:	pm_alloc.c
 * Date:	Mon Oct 29 17:52:17 1990
 * Author:	Tom Wood
 * SCCS:	@(#)pm_alloc.c	1.1 11/12/90 15:42:47
 * State:	Under development--your mileage may vary
 *
 * Copyright (c) 1990 Sun Microsystems, Inc.
 *************************************************************************
 */

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <malloc.h>
#include "common/pm.h"

#ifdef DEBUG
static int Allocated = 0;
static int Freed = 0;
static int InUse = 0;

void
pm_AllocInfo(s)
    char *s;
{
    fprintf(stderr, "%16.16s/alloc=%8d, free=%8d, in use=%8d\n",
	    s, Allocated, Freed, InUse);
    if (Allocated - Freed != InUse)
	fprintf(stderr, "WHOA!");
}

char *
pm_Malloc(n)
    unsigned n;
{
    Allocated += n;
    InUse += n;

    assert(Allocated - Freed == InUse);
    return malloc(n);
}

char *
pm_Calloc(n, s)
    unsigned n;
    unsigned s;
{
    Allocated += n * s;
    InUse += n * s;

    assert(Allocated - Freed == InUse);
    return calloc(n, s);
}

char *
pm_Realloc(p, new, old)
    char *p;
    unsigned new;
    unsigned old;
{
    /* Cheat to make statistics work ... */

    pm_Free(p, old);
    return pm_Malloc(new);
}

int
pm_Free(p, s)
    char *p;
    unsigned s;
{
    Freed += s;
    InUse -= s;
    assert(Allocated - Freed == InUse);
    assert(InUse >= 0);
    return free(p);
}

char *
pm_Strdup(p)
    char *p;
{
    int n = strlen(p) + 1;

    Allocated += n;
    InUse += n;
    assert(Allocated - Freed == InUse);
    return strdup(p);
}

int
pm_FreeStr(p)
    char * p;
{
    return pm_Free(p, strlen(p) + 1);
}

int
pm_AdjustAlloc(s)
    unsigned s;
{
    Allocated += s;
    InUse += s;
    assert(Allocated - Freed == InUse);
}

int
pm_AdjustFree(s)
    unsigned s;
{
    Freed += s;
    InUse -= s;
    assert(Allocated - Freed == InUse);
}

#endif
