/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_SUBPATCH_H
#define _XGLI_SUBPATCH_H

#ident	"@(#)NuSubPatch.h 1.1	92/08/04 SMI"	/* SOURCE	*/
//
//taken from:	"@(#)NuSubPatch.h	1.2	92/05/12 SMI"
//

/************************************************************************
 *
 * File: NuSubPatch.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Tue Jun 25 16:46:34 1992 by Leon Shirman
 * Last Modified: Fri Jan 31 16:24:32 1992 by Leon Shirman
 *
 * This class performs patch subdivision.
 *
 * A patch is subdivided when the step size is too large, or the patch is
 * ill-parametrized. The subdivision is continued in a recursive manner
 * until the patch is small enough to be handled by Phase II.
 *
 ***********************************************************************/


// includes
#include "NuPatch.h"


class XglNuSubPatch {

    public:

      // constructors
      XglNuSubPatch (XglNuPatch *parent1, Xgl_boolean top_level1);
      ~XglNuSubPatch ();
	
      // Like delete, but don't deallocate
      void reset ();

      // Set the 4 subpatches
      void set_subpatches (XglNuPatch *orig, int level);

      // Create a list of subdivided patches
      void subdivide (XglNuPatch *orig, int level);	

      // Tessellate each patch in the list
      void tessellate ();

      // Is there further subdivision?
      Xgl_boolean is_subdiv ()              { return is_subdiv_flag; }
      void set_is_subdiv (Xgl_boolean flag) { is_subdiv_flag = flag; }

      // Is this patch top level?
      Xgl_boolean is_toplevel () { return top_level; };

    protected:

      XglNuPatch *parent;

      XglNuPatch *botleft;
      XglNuPatch *topleft;
      XglNuPatch *topright;
      XglNuPatch *botright;

      // Has this patch been subdivided?
      Xgl_boolean is_subdiv_flag;

      // Is the parent original top-level patch?
      Xgl_boolean top_level;
	  

};

#endif  /* _XGLI_SUBPATCH_H */
