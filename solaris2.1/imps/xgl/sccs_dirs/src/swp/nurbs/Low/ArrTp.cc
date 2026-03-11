/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)ArrTp.cc	1.7	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: ArrTp.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu Jan 16 10:57:17 1992 by Srikanth Subramaniam
 * Last Modified: Mon Aug 17 16:59:00 1992 by Srikanth Subramaniam
 *
 * Implementation of C array types. 
 *
 ************************************************************************/

#include "ArrTp.h"


// 
// Comparison routines for sorting by base class. Return -1, 0 or 1.
// 


int
XglIntArr::compare (const void *a, const void *b)
{
   if (*(const int *)a < *(const int *)b)
       return -1;
   else if (*(const int *)a > *(const int *)b)
       return 1;
   else
       return 0;
}


int 
XglFloatArr::compare (const void *a, const void *b)
{
   if (XGL_IS_LESSER (*(const float *)a, *(const float *)b))
       return -1;
   else if (XGL_IS_GREATER (*(const float *)a, *(const float *)b))
       return 1;
   else
       return 0;
}


//
// Sort routines themselves
//

void
XglIntArr::sort ()
{
   XglArr::sort (XglIntArr::compare);
}

void
XglFloatArr::sort ()
{
   XglArr::sort (XglFloatArr::compare);
}



//
// Virtual desctructors
//

ARRAY_VIRTUAL_FUNCTIONS (XglIntArr,int);
ARRAY_VIRTUAL_FUNCTIONS (XglFloatArr,float);
ARRAY_VIRTUAL_FUNCTIONS (XglCharArr,char);
ARRAY_VIRTUAL_FUNCTIONS (XglBooleanArr,Xgl_boolean);
ARRAY_VIRTUAL_FUNCTIONS (XglNuPtF2dArr,Xgl_pt_f2d);
ARRAY_VIRTUAL_FUNCTIONS (XglNuPtF3dArr,Xgl_pt_f3d);

