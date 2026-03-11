/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_BSEARCH_H
#define _XGLI_BSEARCH_H

#ident	"@(#)NuBsearch.h 1.1	92/08/04 SMI"	/* SOURCE	*/
//
//taken from:	"@(#)NuBsearch.h	1.1	92/05/12 SMI"
//

/************************************************************************
 *
 * File: NuBsearch.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Sun May 10 16:37:37 1992 by Srikanth Subramaniam
 * Last Modified: Sun May 10 16:37:37 1992 by Srikanth Subramaniam
 *
 * Function to perform binary search for finding an interval. It
 * has the same interface as the C library function, but instead of returning
 * NULL if the key is not found, it returns a ptr to the nearest lower entry
 * in the table, or NULL if key is lower than lowest entry.
 *
 ************************************************************************/

#include <stdio.h>


typedef int (*Xgl_nu_bsearch_compare)(void *, void *);

extern
void *XgliNuBsearchRange (void *key, 
                     void *base,
		     unsigned nel,
		     int size,
		     Xgl_nu_bsearch_compare compare
                     );


#endif  /* _XGLI_BSEARCH_H */
