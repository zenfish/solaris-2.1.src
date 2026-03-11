/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUSTITCHARR_H
#define _XGLI_NUSTITCHARR_H

#pragma ident	"@(#)NuStitchArr.h	1.7	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuStitchArr.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Tue Jan 15 12:47:33 1992 by Srikanth Subramaniam
 * Last Modified: Fri Jan 31 16:14:20 1992 by Leon Shirman
 *
 * A stitching strip is a general mechanism to plug gaps between two
 * patches of different step sizes. It is used when an adjacency strip
 * cannot be used.  A stitching strip has a zero width in parameter space,
 * and hence consists of near degenerate triangles in modeling space
 * In Phase I we need to identify the need for a stitching strip,
 * and communicate this need with one of the two patches (by convention, we
 * assume that any patch does stitching only on its left and bottom
 * boundaries).
 *
 * The description of a stitching strip is generated in Phase I and is made
 * use of in Phase II. This description is based on intercept vertices of
 * the boundary, the vregion intercepts on both sides of the boundary, and
 * the step sizes n_a and n_b of both patches along the boundary. Based on
 * this information we generate two sequences of scalars for each adjacency
 * boundary, one for patch A and another for patch B. A sequence of scalars
 * for a patch includes the parametric values where patch boundary sample
 * points occur, in increasing order. The two sequences of scalars are then
 * merger into one sequence where duplicates are removed, accompanied with
 * a sequence of labels whose entries correspond to the scalars in the
 * first sequence. A label can be "A", "B", or "C", to
 * indicate if the scalar came from the sequence of patch A, the sequence
 * of patch B, or from both (a duplicate), respectively. This sequence of
 * scalars and labels is sufficient for the generation of the stitching strip
 * in Phase II.
 *
 * XglArr ---> XglNuStitchArr  ---> HoriStitchArray
 *
 *                         ---> VertStitchArray
 *
 * The XglNuStitchArr class is used to represent both stitching points
 * (generated at compile-time) as well as the stitching strip
 *
 * StitchArray.cc:      methods for creation of stitching strip
 * StitchArrayTess.cc:  triangulating a stitching strip
 *
 ************************************************************************/


// Includes

#include "Arr.h"
class XglNuPatch;
class XglNuOutPtRowCol;
class XglNuStickyLines;


// Stitching point type

enum Xgl_nu_stitch_pt_tp {

   XGL_NU_STITCH_Q,              // Q point (exists only on one side)
   XGL_NU_STITCH_A,              // A or B point (we know which side)
   XGL_NU_STITCH_B,
   XGL_NU_STITCH_C,              // exists on both sides
   XGL_NU_STITCH_E               // Mark for empty boundary

};


typedef struct {

   float val;
   Xgl_nu_stitch_pt_tp type;
   
} Xgl_nu_stitch_pt;



// XglArr of stitching points

class XglNuStitchArr : public XglArr {

   public:

      // Constructors
   
      XglNuStitchArr ();
      virtual ~XglNuStitchArr();
      
      void set_dim (int dim_i)
	 { XglArr::set_dim ( sizeof (Xgl_nu_stitch_pt), dim_i ); };
      

      // XglArr access
      
      Xgl_nu_stitch_pt& operator() (int i)
        { return  * (Xgl_nu_stitch_pt *) (*(XglArr *)this)(i); }
      Xgl_nu_stitch_pt& operator() ()
        { return  * (Xgl_nu_stitch_pt *) (*(XglArr *)this)(); }

      // existance
      void set_exists (Xgl_boolean exists1)
	  { exists = exists1; };
      Xgl_boolean inq_exists ()
	  { return exists; };

      // Set default stitching points (0 and 1)
      virtual void reset ();

      // Phase II: Given stitching strip points, generate triangles
      virtual void tessellate (XglNuPatch *patch);

      // XglNuPatch subdivision stuff
      void combine_pts (XglNuStitchArr *first, XglNuStitchArr *second);
      void create_subdiv (XglNuStitchArr *first, XglNuStitchArr *second);
      void create_subdiv (XglNuStitchArr *st_arr,
			  int nsteps, 
			  Xgl_boolean stitch_first);
      
    protected:

      virtual void set_param (XglNuOutPtRowCol *&) = 0;
      Xgl_boolean exists;
};





// 
// Horizontal stitching array (XGL_NU_TOP and XGL_NU_BOTTOM).
// 

class XglNuStitchHoriArr : public XglNuStitchArr {

 public:

   XglNuStitchHoriArr() {};
   virtual ~XglNuStitchHoriArr();

   
   // Phase I: Given compile-time stitching points, step size and sticky info
   // of either patch, generate stitching strip points.
   
   void create (XglNuStitchHoriArr& stitch_pts,
		XglNuStickyLines *sticky, XglNuStickyLines *neighbor_sticky,
		int nsteps, int neighbor_nsteps);

 protected:

   virtual void set_param (XglNuOutPtRowCol *&);
   
};






// 
// Vertical stitching array (XGL_NU_LEFT and XGL_NU_RIGHT)
// 

class XglNuStitchVertArr : public XglNuStitchArr {

 public:

   XglNuStitchVertArr() {};
   virtual ~XglNuStitchVertArr();

   // Phase I: Given compile-time stitching points, step size and sticky info
   // of either patch, generate stitching strip points.
   // The creation is more complicated than the horizontal case, bcos we also
   // have to consider Q-points that are generated during trimming
   // compilation (the Vregionization step)
   
   void create (XglNuStitchVertArr& stitch_pts,
		XglNuStitchVertArr& neighbor_stitch_pts,
		XglNuStickyLines *sticky, XglNuStickyLines *neighbor_sticky,
		int nsteps, int neighbor_nsteps);

   void set_has_q_pts (Xgl_boolean flag)
       { has_q_pts = flag; };

   Xgl_boolean inq_has_q_pts()
       { return has_q_pts; };
   
   void init_v (XglNuStickyLines *sticky, float step);
   Xgl_boolean get_next_v (XglNuStickyLines *sticky, float& v);

   int inq_index () { return stitch_ix; };
   
   
 protected:

   virtual void set_param (XglNuOutPtRowCol *&);

   Xgl_boolean has_q_pts;
   float step;
   int stitch_ix;
};



#endif  /* _XGLI_NUSTITCHARR_H */
