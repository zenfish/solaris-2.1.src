/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuBasisUniFd.cc	1.6	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuBasisUniFd.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Mon May 20 14:39:27 1992 by Srikanth Subramaniam
 * Last Modified: Mon Aug 17 17:34:30 1992 by Srikanth Subramaniam
 *
 * < General description goes here > 
 *
 ************************************************************************/

#include "NuBasisUniFd.h"


XglNuBasisUniFd::~XglNuBasisUniFd()
{
}


//
// Evaluate a whole array of points
//
//

void
XglNuBasisUniFd::eval_array (int nsteps, XglNuPtF3dArr& points)
{
   set_pt_dim_rat();
   
   points.set_dim (nsteps+1);

   FOR_ARRAY (points)
       first_elem().dump_3d_point (points());
       fd_march();
   END_FOR_ARRAY
}


void
XglNuBasisUniFd::eval_array (int nsteps, XglNuPtF2dArr& points)
{ 
   set_pt_dim_rat();
   
   points.set_dim (nsteps+1);

   FOR_ARRAY (points)
       first_elem().dump_2d_point (points());
       fd_march();
   END_FOR_ARRAY
}



//
// Forward march ... left, right, left, right ....
//
//
 
void
XglNuBasisUniFd::fd_march()
{
   set_pt_dim_rat();

   goto_first();

   for (register int i=0; i < order()-1; i++) {

      // THIS(i) += THIS(i+1)
      
      XglNuPoint& curr = THIS();
      THIS.goto_next();
      curr += THIS();
   }
}

