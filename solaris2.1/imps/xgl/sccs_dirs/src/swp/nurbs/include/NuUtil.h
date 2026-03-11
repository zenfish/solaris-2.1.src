/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_COMMONUTIL_H
#define _XGLI_COMMONUTIL_H

#ident	"@(#)NuUtil.h 1.1	92/08/04 SMI"	/* SOURCE	*/
//
//taken from:	"@(#)NuUtil.h	1.3	92/06/17 SMI"
//


/************************************************************************
 *
 * File: NuUtil.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Tue Sep 11 13:20:21 1992 by Greg Schechter
 * Last Modified: Thu Mar 12 20:05:57 1992 by Srikanth Subramaniam
 *
 * Common header file stuff 
 * Contains some definitions and typedefs
 *
 ************************************************************************/

// includes
#include <stdio.h>
#include <memory.h>
#ifdef XGL_DBG_NURBS
# include <stream.h>       /* include stream library in DEBUG mode only */
#endif XGL_DBG_NURBS


#define DONT_CARE 	(-1)


// Short form of (*this)
#define THIS (*this)


// A common delete macro that sets the pointer to NULL after
// being deleted
#define DELETE(ptr)	        { if (ptr) delete (ptr); ptr = NULL; }
#define DELETE_ARRAY(num,ptr)	{ if (ptr) delete [num] ptr; ptr = NULL; }


// Swap any type
#define SWAP(type,a,b)   { type c; c = a; a = b; b = c; }


// Copy an array into another
#define ARRCPY(type,n,p1,p2)    memcpy (p1, p2, (n) * sizeof (type))


#endif  /* _XGLI_COMMONUTIL_H */
