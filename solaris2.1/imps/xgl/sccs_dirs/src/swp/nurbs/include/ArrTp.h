/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_ARRAYTYPES_H
#define _XGLI_ARRAYTYPES_H

#ident	"@(#)ArrTp.h 1.1	92/08/04 SMI"	/* SOURCE	*/
//
//taken from:	#ident	"@(#)ArrTp.h	1.1	92/05/12 SMI"
//

 
/************************************************************************
 *
 * File: ArrTp.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed Oct  3 16:09:14 1992 by Srikanth Subramaniam
 * Last Modified: Thu Jan 16 11:23:08 1992 by Srikanth Subramaniam
 *
 *
 * Classes: Arrays of common C types. Each of these classes are derived
 *          classes of the generic XglArr class.
 *          Definition of these derived classes helps to avoid type
 *          casting and specifying the size of the element explicitly
 *
 ***********************************************************************/



// Includes

#include "Arr.h"
#include "NuSmallXgl.h"


// These classes provide static comparison methods which return -1, 0, 1
// These methods are used to sort the elements of the array

// Integer array class
ARRAY (XglIntArr, int,

       static compare (const void *, const void *);
       virtual void sort ()
          { XglArr::sort (XglIntArr::compare); }
       
       );

       
// Float array class
ARRAY (XglFloatArr, float,

       static compare (const void *, const void *);
       virtual void sort ()
          { XglArr::sort (XglFloatArr::compare); };
       );

       
// Character array
ARRAY (XglCharArr, char,);

// Boolean array
ARRAY (XglBooleanArr, Xgl_boolean,);


// Array of Xgl 2D float points
ARRAY (XglNuPtF2dArr, Xgl_pt_f2d,); 


// Array of Xgl 3D float points
ARRAY (XglNuPtF3dArr, Xgl_pt_f3d,);


#endif  /* _XGLI_ARRAYTYPES_H */
