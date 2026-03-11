#ident "@(#)sh_palloc.h	1.2 91/07/07 LIBSHAPES/INCLUDE SMI"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */


/*
 * SH_PALLOC.H - User Shapes palloc header
 * This header is used when compiling User Shapes to convert palloc calls to
 * malloc.
 */

#ifndef PALLOC

typedef void *Pool;

#define palloc(pool,size)		malloc(size)
#define prealloc(ptr,size)		realloc((ptr),(size))
#define pfree(ptr)			free(ptr)

#define PALLOC
#endif /* PALLOC */
