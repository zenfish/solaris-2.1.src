/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUVERTEXTREME_H
#define _XGLI_NUVERTEXTREME_H

#pragma ident	"@(#)NuVertExtreme.h	1.11	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuVertExtreme.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed Feb  5 15:46:05 1992 by Srikanth Subramaniam
 * Last Modified: Fri Feb  7 09:51:04 1992 by Srikanth Subramaniam
 *
 * XglNuVertex ---> XglNuVertExtreme
 *
 * Extreme vertex: The vertex is an extremum in U and/or V. It is
 * classified as one of six types defined in the Fournier paper. This
 * classification is used in the Vregionization of a patch.
 *
 ************************************************************************/


// includes
#include "NuVertex.h"
#include "NuSegTrim.h"


// Types of extreme vertices

enum Xgl_nu_extreme_tp {
                              // Geometry:
   
   XGL_NU_VERT_ONE_A = 0,     // <#
   XGL_NU_VERT_ONE_B = 1,     // #>

   XGL_NU_VERT_TWO_A = 2,     // ####
                              // #/\#
   
   XGL_NU_VERT_TWO_B = 3,     //  /\
                              // /##\
				   
   XGL_NU_VERT_THREE_A = 4,   // \##/
                              //  \/
   
   XGL_NU_VERT_THREE_B = 5,   // #\/#
                              // #### 
   
   XGL_NU_EXTREME_UNKNOWN = 6
       
};



class XglNuVertExtreme : public XglNuVertex {

   public:

      // Constructors

      XglNuVertExtreme ();

      // Given previous segment, and current segment. Find extreme type.
      XglNuVertExtreme (XglNuSegTrim *old_seg,
			  XglNuSegTrim *curr_seg,
			  Xgl_boolean do_copy_seg = TRUE);

      // Given current segment and extreme type.
      XglNuVertExtreme (XglNuSegTrim *curr_seg,
			  Xgl_nu_extreme_tp extreme_type,
			  Xgl_boolean do_copy_seg = TRUE);

      // Given a border and segment that intersects it
      XglNuVertExtreme (Xgl_nu_border_tp border,
			  XglNuSegTrim *seg1, XglNuSegTrim *seg2,
			  Xgl_boolean seg_is_going_out = TRUE);

      XglNuVertExtreme (const XglNuVertExtreme& other);
      
      virtual ~XglNuVertExtreme ();
 
      virtual XglNuVertex *new_copy();

      Xgl_nu_extreme_tp inq_extreme_type ()
	  { return extreme_type; };

      virtual Xgl_nu_vert_tp inq_type();

      
      // Comparison routines for inserting in sorted lists
      // Return -1, 0, 1 depending on whether key is < or = or >  the item
      // Same as in XglNuVertex. But if vertices are coincident, do special
      // comparison based on extreme info.
      static int compare_u (void *key, void *item);
      static int compare_v (void *key, void *item);

      
    protected:

      void compute_extreme_type (Xgl_nu_trim_state, Xgl_nu_trim_state, float,
				 Xgl_nu_trim_state, Xgl_nu_trim_state, float,
				 XglNuSegTrim *, XglNuSegTrim *);

      void get_left_slope (Xgl_nu_trim_state& u_state, float& slope);

      
      Xgl_nu_extreme_tp extreme_type;   // 1A, 1B, etc

      float slope_in;                   // Incoming/out-going slopes
      float slope_out;

      Xgl_boolean lies_on_border;       // Lies on LEFT/RIGHT patch border?
};   


#endif  /* _XGLI_NUVERTEXTREME_H */


