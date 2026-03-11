/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuTrimPcPatch.cc	1.7	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTrimPcPatch.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Tue May 28 17:09:00 1992 by Srikanth Subramaniam
 * Last Modified: Tue May 12 13:53:06 1992 by Srikanth Subramaniam
 *
 * Implementation of TrimPiecePatch
 *
 ************************************************************************/


// includes
#include "NuTrimPcPatch.h"
#include "NuBorderGrid.h"
#include "NuTrimLoop.h"



// 
// Constructors
// 

XglNuTrimPcPatch::XglNuTrimPcPatch ()
   : trim_loops (NULL), border_grid (NULL)
{
}
   

XglNuTrimPcPatch::XglNuTrimPcPatch (XglNuTrimLoopList *trim_loops1)
   : border_grid (NULL), 
     trim_loops (trim_loops1)
{
}

XglNuTrimPcPatch::~XglNuTrimPcPatch ()
{
   DELETE (border_grid);
}



#ifdef XGL_DBG_NURBS

void
XglNuTrimPcPatch::sof_write (ofstream& outf)
{
   if (trim_loops == NULL) return;
   
   // Write out trimming information if required
   outf << "  {attributes" << endl;

   FOR_ITEMLIST ((*trim_loops)) {
      
      outf << "    {trimloop" << endl;
      
      XglNuTrimLoop *tl = (*trim_loops)();
      FOR_ITEMLIST ((*tl)) 
	  (*tl)()->sof_write (outf);
      END_FOR_ITEMLIST
      outf << "    }" << endl;
      
   } END_FOR_ITEMLIST
   
   outf << "  }" << endl;
   
}

#endif XGL_DBG_NURBS

