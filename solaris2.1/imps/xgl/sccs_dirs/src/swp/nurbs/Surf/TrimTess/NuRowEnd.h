/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUROWEND_H
#define _XGLI_NUROWEND_H

#pragma ident	"@(#)NuRowEnd.h	1.6	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuRowEnd.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu May 23 14:00:18 1992 by Srikanth Subramaniam
 * Last Modified: Tue Jan  7 09:41:17 1992 by Srikanth Subramaniam
 *
 * Intersection point of a Vregionrow with a trim side. This info is
 * shared across strips
 *
 * All members are global
 *
 ************************************************************************/

#include "NuOutPoint.h"
class XglNuSegLin;

class XglNuRowEnd {

 public:

   XglNuRowEnd()
       : do_eval (TRUE), is_border (FALSE), seg (NULL), cell (-1) {};
       
   Xgl_boolean do_eval;         // Should OutPoint be computed?
   Xgl_boolean is_border;       // Is it a patch boundary?
                                // If so, rest of fields are not relevant

   XglNuSegLin *seg;            // Trim segment that intersects row
   int cell;                    // Row cell containing intersection

   XglNuOutPoint pt;            // The intersection point
   
};


#endif  /* _XGLI_NUROWEND_H */
