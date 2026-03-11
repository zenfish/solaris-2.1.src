/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUSTICKYLINES_H
#define _XGLI_NUSTICKYLINES_H

#pragma ident	"@(#)NuStickyLines.h	1.8	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuStickyLines.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu Apr  4 11:36:19 1992 by Srikanth Subramaniam
 * Last Modified: Wed Mar 18 17:17:15 1992 by Srikanth Subramaniam
 *
 * This class generates U and V iso-lines for traversing the parameter
 * space.
 * 
 *  One of the PHIGS+ attributes for NURB surfaces is the specification of a
 * certain number of U and V isoparametric lines that have to be rendered
 * on top of the triangles. This is useful for enhancing the display of the
 * surface, or to do simple wireframe rendering when there is no hardware
 * shading. These lines may be uniformly spaced over the entire B-spline
 * surface, or may be uniformly spaced within every patch.
 * 
 * In traversal phase I, we check whether this attribute changed, and if it
 * did, then we transmit information to every patch about the sticky lines
 * that pass through it.
 * 
 * In traversal phase II, we have to take care that these lines do not
 * penetrate the triangles. While the generating the grid in parameter
 * space, we take two adjacent sticky lines (or a sticky line and a patch
 * or vregion boundary), and compute a new step size for the region between
 * the two, based on the dynamic step size computed for the patch.
 *
 * Every patch has a U and V sticky state that maintains info. Then given 
 * start and end iso-lines, and the dynamic step size, the StickyLines object
 * generates correct iso-values.
 *
 ************************************************************************/

#include "NuGeomUtil.h"
class XglFloatArr;
class XglBooleanArr;


// This represents the current Sticky state along U or V.

typedef struct {

   Xgl_boolean exists;                  // Are there sticky lines?
   
   float first;			    // First sticky line 
   float step;                      // interval between sticky lines

   float dynam_step;		    // Dynamic step size for patch
   float start, end;		    // Start and end iso-values for
				    // current set of iso-lines

   float curr, curr_step;	    // These are temporary variables
   float curr_end;		    // that help the class generate
   Xgl_boolean over;		    // the set of iso-lines for current region
   Xgl_boolean end_is_sticky;

   Xgl_boolean zero_height;             // Are the start and end iso-lines same?
   
} Xgl_nu_sticky_state;




class XglNuStickyLines {

 public:

   XglNuStickyLines ()
       { set_exists (FALSE); };
   virtual ~XglNuStickyLines ();

   // Existance of sticky lines
   
   void set_exists (Xgl_boolean flag);
   Xgl_boolean inq_exists ()
       { return u_state.exists | v_state.exists; };

   // Phase I: Look at attribute and set sticky data for a patch
   
   void set_data (float u_step, float u_first,
		  float v_step, float v_first);
   void inq_data (float& u_step, float& u_first,
		  float& v_step, float& v_first);

   
   // Phase II: Initialize the generation of a set of iso-lines for a region
   
   void init_u (float start, float end,	// Start and end iso-values of region
		float step)             // dynamic step size
       { init (u_state, start, end, step); };

   void init_v (float start, float end, float step)
       { init (v_state, start, end, step); };

   // Get the next iso-line in current region
   
   Xgl_boolean get_next_u (float& u, Xgl_boolean& is_sticky_line,
		       Xgl_boolean& is_last_one)
       { return get_next (u_state, u, is_sticky_line, is_last_one); };
   
   Xgl_boolean get_next_v (float& v, Xgl_boolean& is_sticky_line,
		       Xgl_boolean& is_last_one)
       { return get_next (v_state, v, is_sticky_line, is_last_one); };

   Xgl_boolean get_next_u (float& u)
       { Xgl_boolean dummy1, dummy2;
	 return get_next (u_state, u, dummy1, dummy2); }
   
   Xgl_boolean get_next_v (float& v)
       { Xgl_boolean dummy1, dummy2;
	 return get_next (v_state, v, dummy1, dummy2); }

   
   // Return the number of iso-lines in patch
   
   int inq_total_num_u () { return inq_total_num (u_state); };
   int inq_total_num_v () { return inq_total_num (v_state); };
   int inq_dynam_num_v () { return inq_dynam_num (v_state); };

   // Why all this? Having initialized XglNuStickyLines, just gimme the complete
   // array of V values and whether each is sticky or not.

   void get_array_u (XglFloatArr& u_array, XglBooleanArr& is_sticky_array)
       { get_array (u_state, u_array, is_sticky_array); }
   void get_array_v (XglFloatArr& v_array, XglBooleanArr& is_sticky_array)
       { get_array (v_state, v_array, is_sticky_array); }
   
 protected:

   // Protected functions
   
   void init (Xgl_nu_sticky_state&, float, float, float);
   Xgl_boolean get_next (Xgl_nu_sticky_state&, float&, Xgl_boolean&, Xgl_boolean&);
   int  inq_total_num (Xgl_nu_sticky_state&);
   int  inq_dynam_num (Xgl_nu_sticky_state&);
   void get_array (Xgl_nu_sticky_state&, XglFloatArr&, XglBooleanArr&);

   // Data
   
   Xgl_nu_sticky_state u_state;		    // U & V sticky "states"
   Xgl_nu_sticky_state v_state;
   
};



#endif  /* _XGLI_NUSTICKYLINES_H */
