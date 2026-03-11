/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUTRIMLOOP_H
#define _XGLI_NUTRIMLOOP_H

#pragma ident	"@(#)NuTrimLoop.h	1.10	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuTrimLoop.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 29 09:34:45 1992 by Srikanth Subramaniam
 * Last Modified: Wed Feb 19 19:00:01 1992 by Srikanth Subramaniam
 *
 * XglNuTrimLoop and list of Trimloops.
 *
 * XglItemList ---> XglSortItemList ---> XglNuTrimLoop
 *
 * XglItemList ---> XglSortItemList ---> XglNuTrimLoopList
 *
 * A XglNuTrimLoopList is a sorted list of trim loops.
 *
 * A XglNuTrimLoop is a sorted list of B-spline TrimCurves given a head-to-tail
 * fashion. This list of B-splines is compiled into one contiguous array of
 * Trim segments (which may be Bezier curves or straight lines).
 *
 * This array of TrimSegments is stored as an array of pointers to
 * TrimSegments. Each ptr points to a derived instance (XglNuSegLin or
 * XglNuSegBez).
 *
 ************************************************************************/


// Includes
#include "NuTrimCurve.h"
#include "SortItemList.h"
class XglNuSegTrim;
typedef XglNuSegTrim *Xgl_nu_trim_segment_ptr;



class XglNuTrimLoop : public XglSortItemList {

   public:

      // constructors
      XglNuTrimLoop ();
      virtual ~XglNuTrimLoop ();
      virtual void delete_item (void *item);
      
      // General XglSortItemList functions
      SORTITEMLIST_MEMBER_FUNCTIONS (XglNuTrimLoop, XglNuTrimCurve);

      
      // Special functions

      // Compile the trimming loop into an array of Bezier/linear segments
      void compile ();

      void inq_segments (int& num_segments1,
			 Xgl_nu_trim_segment_ptr *& segments1)
	{ num_segments1 = num_segments; segments1 = segments; }


   protected:

      // Check whether there are any discontinuities. If so, correct
      void check_discontinuity ();

      // Generate segments
      void gen_segments (Xgl_nu_trim_segment_ptr *& curr_segment);

      // Set the correct U/V states for segments
      void process_same_states ();
      void process_degen_states ();

      // Get nearest segment that has a non-SAME U or V state
      int next_inc_dec_seg (Xgl_nu_uv_dir uv_dir, int curr_ix);
      
      int num_segments;
      Xgl_nu_trim_segment_ptr *segments;     // This is a contiguous array
					     // of trimming segments 

      
};




//
// Class: List of trimming loops
//

ITEMLIST (XglNuTrimLoopList, XglNuTrimLoop,

	  void compile ();
          );


#endif  /* _XGLI_NUTRIMLOOP_H */
