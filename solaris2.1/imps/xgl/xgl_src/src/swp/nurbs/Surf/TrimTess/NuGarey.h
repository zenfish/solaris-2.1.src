/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUGAREY_H
#define _XGLI_NUGAREY_H

#pragma ident	"@(#)NuGarey.h	1.6	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuGarey.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Fri Feb  8 09:59:18 1992 by Srikanth Subramaniam
 * Last Modified: Thu Dec 19 11:17:18 1992 by Srikanth Subramaniam
 *
 * XglNuGarey class handles special-case stack-based triangulation of complex
 * doubly trimmed cells. This O(n) algorithm is due to XglNuGarey et al.
 *
 * When the U extents of the left and right trim sides overlap, we have to
 * use this algorithm.
 *
 *
 ************************************************************************/

// includes

#include "NuGareyStack.h"
class XglNuPatch;
class XglNuOutPoint;


class XglNuGarey {

 public:

   // Constructors
   XglNuGarey ();
   virtual ~XglNuGarey ();

   void set_patch (XglNuPatch *patch1)
       { patch = patch1; };

   // Start the triangulation
   void start ();

   // Send a point
   void send (Xgl_nu_garey_pt& garey_pt);

 protected:

   // Send a point that is adjacent to bottom of current stack
   void send_adj_bottom (Xgl_nu_garey_pt&);

   // Send a point that is adjacent to top of current stack
   void send_adj_top (Xgl_nu_garey_pt&);

   
   XglNuPatch *patch;                     // XglNuPatch for which all this is being done
   XglNuGareyStack stack;                 // Stack of points not yet sent for
                                     // triangulation
   
};



#endif  /* _XGLI_NUGAREY_H */
