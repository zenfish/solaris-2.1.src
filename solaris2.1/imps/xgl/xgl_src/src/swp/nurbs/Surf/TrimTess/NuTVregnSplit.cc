/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuTVregnSplit.cc	1.4	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuTVregnSplit.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Thu Jan  9 17:56:58 1992 by Srikanth Subramaniam
 * Last Modified: Mon May 11 21:46:22 1992 by Srikanth Subramaniam
 *
 * Splitting TVregions based on an iso-line. This is used in two contexts:
 *
 * 1. At compile-time, one or more edges of the patch are identified as
 *    degenerate edges. Then that portion of the patch is trimmed away, and
 *    is treated in a special way
 *
 * 2. At Phase I, during patch subdivision, each patch is recursively
 *    subdivided into 4. This involves splitting Vregions.
 *
 ************************************************************************/

// includes
#include "NuTVregion.h"
#include "NuTVBase.h"
#include "NuTVSideLin.h"



// 
// Find whether a V line intersects the TVregion. Return -1, 0, 1 
// depending on whether XglNuVregion is below, or intersects, or is above
// the isoline
//

int
XglNuTVregion::compare_v (float v_line)
{
   return left_side->compare_v (v_line);
}




// 
// Find whether a U line intersects the TVregion. Return -1, 0, 1 
// depending on whether the XglNuVregion is to the left, or intersects,
// or is to the right of the isoline
//

int
XglNuTVregion::compare_u (float u_line)
{

   if (right_side->compare_u(u_line) == -1)
       return -1;
   else if (left_side->compare_u (u_line) == 1)
       return 1;
   else
       return 0;
}




// 
// Split a XglNuTVregion into two based on a V line
// Simply split the left and right TVregion Sides, and form a TVregion with
// the top halves, and one with the bottom halves
//

Xgl_boolean
XglNuTVregion::split_v (float v_line,             // iso-line
			XglNuTVregion *& bot_tv,
			XglNuTVregion *& top_tv)  // sub-vregions

{

   // Split the left/right sides into two
   
   XglNuTVSide *left_bot_side, *left_top_side,
                *right_bot_side, *right_top_side;
   Xgl_pt_f2d q_pt1, q_pt2;
   
   left_side->split_v (v_line, left_bot_side, left_top_side, q_pt1);
   right_side->split_v (v_line, right_bot_side, right_top_side, q_pt2);



   // Create bottom and top TVregions           /  1  \
   // from these split sides                   /.......\
   //                                         /    2    \
   
   
   bot_tv = new_instance (left_bot_side, right_bot_side,
			  new XglNuTVBase (*bot_base),
			  new XglNuTVBase (XGL_NU_BASE_SPLIT_BORDER));
   		 
   top_tv = new_instance (left_top_side, right_top_side,
			  new XglNuTVBase (XGL_NU_BASE_SPLIT_BORDER),
			  new XglNuTVBase (*top_base));
   return TRUE;
		 
}



// 
// Split a XglNuTVregion into two sets of TVregions based on a U line. Each
// set may have one or two TVregions.
//

Xgl_boolean 
XglNuTVregion::split_u (float u_line,                // iso-line
			XglNuTVregion *& left_tv1,
			XglNuTVregion *& left_tv2,   // (upto) 4
			XglNuTVregion *& right_tv1,  //  sub-vregions 
			XglNuTVregion *& right_tv2)

{
   
   left_tv1 = left_tv2 = right_tv1 = right_tv2 = NULL;

   
   // Find out whether U line intersects left and right sides, and return
   // if U line does not pass thru Vregion
   
   int left_compare_u = left_side->compare_u (u_line);
   int right_compare_u = right_side->compare_u (u_line);
   Xgl_boolean left_xsects = (left_compare_u == 0);
   Xgl_boolean right_xsects = (right_compare_u == 0);
   
   
   if (left_compare_u == 1 ||               //   :   / \        / \   :
       right_compare_u == -1)               //   :  /   \      /   \  :
                                            //   : /     \    /     \ :
       return FALSE;			    // 


   // Call different methods for the depending on the case

   
   // U line does not cut either side,          /   :    \
   // but splits Vregion vertically            / l1 : r1  \
   //                                         /     :      \
   
   if (left_compare_u == -1 && right_compare_u == 1)
       return split_u_no_xsect (u_line, left_tv1, right_tv1);


   // Intersects INC left or          :/ r1\           / l1 \:
   // DEC right side only.            /.....\         /......\
   // Split into one top, and        /:      \       /       :\
   // two bottom Vregions           / :       \     /        : \
   //                              /l2:  r2    \   /     l2  :r2\

   if (left_xsects && !right_xsects &&
       left_side->inq_type() == XGL_NU_SIDE_INC) 
       return split_u_one_xsect_a (XGL_NU_LEFT, u_line,
				   left_tv1, left_tv2,
				   right_tv1, right_tv2);

   if (right_xsects && !left_xsects &&
       right_side->inq_type() == XGL_NU_SIDE_DEC)
       return split_u_one_xsect_a (XGL_NU_RIGHT, u_line,
				   left_tv1, left_tv2,
				   right_tv1, right_tv2);

   
   // Intersects DEC left or      \l1:  r1     /    \     l1  :r1/
   // INC right side only.         \ :        /      \        : /
   // Split into two top, and       \:......./        \.......:/
   // one bottom Vregions            \      /          \      / 
   //                                :\ r2 /            \ l2 /: 

   if (left_xsects && !right_xsects &&
       left_side->inq_type() == XGL_NU_SIDE_DEC) 
       return split_u_one_xsect_b (XGL_NU_LEFT, u_line,
				   left_tv1, left_tv2,
				   right_tv1, right_tv2);

   if (right_xsects && !left_xsects &&
       right_side->inq_type() == XGL_NU_SIDE_INC)
       return split_u_one_xsect_b (XGL_NU_RIGHT, u_line,
				   left_tv1, left_tv2,
				   right_tv1, right_tv2);
       

   
   // Intersects both sides.        : /  /    \  \ :
   //                               :/  /r1  l1\  \:     
   //                               /../        \..\
   //                            l1/: /r2      l2\ :\r1
   //                             /.:/            \:.\
   //                            /  /              \  \r2
   //                         l2/  /:              :\  \
   
   if (left_xsects && right_xsects) {

      Xgl_nu_border_tp which_side =
	  (left_side->inq_type() == XGL_NU_SIDE_INC) ?
	     XGL_NU_LEFT : XGL_NU_RIGHT;

      return split_u_two_xsect (which_side, u_line,
				left_tv1, left_tv2, right_tv1, right_tv2);
   }

   
   ERROR->panic (XGL_NE_PANIC_INTERNAL_ERROR, "XglNuTVregion::split_u",
		 "Should not occur");
   return TRUE;
   
} // split_u

		   



//
// Split a XglNuVregion by a U line
// Case:
// U line does not cut either side,          /   :    \
// but splits Vregion vertically            / l1 : r1  \
//                                         /     :      \
//

Xgl_boolean
XglNuTVregion::split_u_no_xsect (float u_line,
				 XglNuTVregion *& left_tv,
				 XglNuTVregion *& right_tv)
{
       
   // Create two new sides out of the left and right sides
   XglNuTVSide *new_left_side = left_side->new_copy();
   XglNuTVSide *new_right_side = right_side->new_copy();

   // Create a XglNuTVSide out of the U-line.
   
   Xgl_pt_f2d q_pt1, q_pt2;
   q_pt1.x = q_pt2.x = u_line;
   float bot_v, top_v;
   left_side->inq_v_limits (bot_v, top_v);
   q_pt1.y = bot_v;
   q_pt2.y = top_v;
   XglNuTVSide *u_line_left_side =
       new XglNuTVSideLin (q_pt1, q_pt2, XGL_NU_SIDE_DEC);
   XglNuTVSide *u_line_right_side =
       new XglNuTVSideLin (q_pt1, q_pt2, XGL_NU_SIDE_INC);

   
   // Split the top and bottom bases

   XglNuTVBase *left_top_base, *right_top_base;
   XglNuTVBase *left_bot_base, *right_bot_base;
   top_base->split (u_line, left_top_base, right_top_base);
   bot_base->split (u_line, left_bot_base, right_bot_base);

   
   // Create the left and right TVregions
   
   left_tv = new_instance (new_left_side, u_line_left_side,
			   left_bot_base, left_top_base);

   right_tv = new_instance (u_line_right_side, new_right_side,
			    right_bot_base, right_top_base);
   
   return TRUE;
   
} // split_u_no_xsect





//
// Split a XglNuVregion by a V line.
// Cases:
// Intersects INC left or          :/ r1\           / l1 \:
// DEC right side only.            /.....\         /......\
// Split into one top, and        /:      \       /       :\
// two bottom Vregions           / :       \     /        : \
//                              /l2:  r2    \   /     l2  :r2\
//

Xgl_boolean
XglNuTVregion::split_u_one_xsect_a (Xgl_nu_border_tp side,       // LEFT/RIGHT
				    float u_line,
				    XglNuTVregion *& left_tv1,
				    XglNuTVregion *& left_tv2,
				    XglNuTVregion *& right_tv1,
				    XglNuTVregion *& right_tv2)
{

   // Split the intersecting side by the U line, and split the opposite
   // side by casting a V intercept

   XglNuTVSide *left_top_side, *left_bot_side,
                *right_top_side, *right_bot_side;
   Xgl_pt_f2d q_pt1, q_pt2;
   Xgl_pt_f2d dummy_pt;

   XglNuTVregion **top_tv;
   
   if (side == XGL_NU_LEFT) {
      left_side->split_u (u_line, left_bot_side, left_top_side,
			  q_pt2);
      right_side->split_v (q_pt2.y, right_bot_side, right_top_side,
			   dummy_pt);
      top_tv = &right_tv1;
   }
   else {
      right_side->split_u (u_line, right_bot_side, right_top_side,
			   q_pt2);
      left_side->split_v (q_pt2.y, left_bot_side, left_top_side,
			  dummy_pt);

      top_tv = &left_tv1;
   }      

      
   // Create the top XglNuVregion (in fig, XglNuVregion r1 or l1)
   
   *top_tv = new_instance (left_top_side, right_top_side,
			   new XglNuTVBase (XGL_NU_BASE_SPLIT_BORDER),
			   new XglNuTVBase (*top_base));
   
      
   // For Vregions l2 & r2 (see fig),
   // Create TVregionSides out of the U-line.
   
   float top_v, bot_v;
   left_side->inq_v_limits (bot_v, top_v);
   q_pt1.x = u_line;
   q_pt1.y = bot_v;
   XglNuTVSide *u_line_left_side =
       new XglNuTVSideLin (q_pt1, q_pt2, XGL_NU_SIDE_DEC);
   XglNuTVSide *u_line_right_side =
       new XglNuTVSideLin (q_pt1, q_pt2, XGL_NU_SIDE_INC);
   

   // Split the bottom base

   XglNuTVBase *left_bot_base, *right_bot_base;
   bot_base->split (u_line, left_bot_base, right_bot_base);

   
   // Create Vregions l2 and r2
   
   left_tv2 = new_instance (left_bot_side, u_line_left_side,
			    left_bot_base,
			    new XglNuTVBase (XGL_NU_BASE_SPLIT_BORDER));

   right_tv2 = new_instance (u_line_right_side, right_bot_side,
			     right_bot_base,
			     new XglNuTVBase (XGL_NU_BASE_SPLIT_BORDER));


   return TRUE;
   
} // split_u_one_xsect_a






//
// Split a XglNuVregion by a U line
// Case:
// Intersects DEC left or      \l1:  r1     /    \     l1  :r1/
// INC right side only.         \ :        /      \        : /
// Split into two top, and       \:......./        \.......:/
// one bottom Vregions            \      /          \      / 
//                                :\ r2 /            \ l2 /: 
//

Xgl_boolean
XglNuTVregion::split_u_one_xsect_b (Xgl_nu_border_tp which_side,  // LEFT/RIGHT
				    float u_line,
				    XglNuTVregion *& left_tv1,
				    XglNuTVregion *& left_tv2,
				    XglNuTVregion *& right_tv1,
				    XglNuTVregion *& right_tv2)
{


   // Split the intersecting side by the U line, and split the opposite
   // side by casting a V intercept

   XglNuTVSide *left_top_side, *left_bot_side,
                *right_top_side, *right_bot_side;
   Xgl_pt_f2d q_pt1, q_pt2;
   Xgl_pt_f2d dummy_pt;

   XglNuTVregion **bot_tv;
   
   if (which_side == XGL_NU_LEFT) {
      left_side->split_u (u_line, left_bot_side, left_top_side,
			  q_pt1);
      right_side->split_v (q_pt1.y, right_bot_side, right_top_side,
			   dummy_pt);
      bot_tv = &right_tv2;
   }
   else { // if (which_side == XGL_NU_RIGHT) 
      right_side->split_u (u_line, right_bot_side, right_top_side,
			   q_pt1);
      left_side->split_v (q_pt1.y, left_bot_side, left_top_side,
			  dummy_pt);

      bot_tv = &left_tv2;
   }      

      
   // Create the bottom XglNuVregion (in fig, XglNuVregion l2 or r2)
   
   *bot_tv = new_instance (left_bot_side, right_bot_side,
			   new XglNuTVBase (*bot_base),
			   new XglNuTVBase (XGL_NU_BASE_SPLIT_BORDER));
   
      
   // For Vregions l1 & r1 (see fig),
   // Create TVregionSides out of the U-line.

   float bot_v, top_v;
   left_side->inq_v_limits (bot_v, top_v);
   q_pt2.x = u_line;
   q_pt2.y = top_v;
   XglNuTVSide *u_line_left_side =
       new XglNuTVSideLin (q_pt1, q_pt2, XGL_NU_SIDE_DEC);
   XglNuTVSide *u_line_right_side =
       new XglNuTVSideLin (q_pt1, q_pt2, XGL_NU_SIDE_INC);


   // Split the top base

   XglNuTVBase *top_left_base, *top_right_base;
   top_base->split (u_line, top_left_base, top_right_base);

   
   // Create top Vregions l1 and r1
   
   left_tv1 = new_instance (left_top_side, u_line_left_side,
			    new XglNuTVBase (XGL_NU_BASE_SPLIT_BORDER),
			    top_left_base);

   right_tv1 = new_instance (u_line_right_side, right_top_side,
			     new XglNuTVBase (XGL_NU_BASE_SPLIT_BORDER),
			     top_right_base);

   
   return TRUE;
   
} // split_u_one_xsect_b






// 
// Split a XglNuVregion by a U iso-line
// Case:
// Intersects both sides.        : /  /    \  \ :
//                               :/  /r1  l1\  \:     
// Split twice                   /../        \..\
//                            l2/: /r2      l2\ :\r2
//                             /.:/            \:.\
//                            /  /              \  \r1
//                         l1/  /:              :\  \
//

Xgl_boolean
XglNuTVregion::split_u_two_xsect (Xgl_nu_border_tp which_side, // LEFT/RIGHT
			     float u_line,
			     XglNuTVregion *& left_tv1,
			     XglNuTVregion *& left_tv2,
			     XglNuTVregion *& right_tv1,
			     XglNuTVregion *& right_tv2)
{

   // Split both sides, cutting up either side into 3 pieces.
   
   XglNuTVSide *left_top_side, *left_mid_side, *left_bot_side,
                *left_temp_side;
   XglNuTVSide *right_top_side, *right_mid_side, *right_bot_side,
                *right_temp_side;
   Xgl_pt_f2d q_pt1, q_pt2;
   Xgl_pt_f2d dummy_pt;
   
   XglNuTVregion **top_tv, **bot_tv;
  
   if (which_side == XGL_NU_LEFT) {
      left_side->split_u (u_line, left_temp_side, left_top_side,
			  q_pt2);
      right_side->split_v (q_pt2.y, right_temp_side, right_top_side,
			   dummy_pt);
      right_temp_side->split_u (u_line, right_bot_side, right_mid_side,
				q_pt1);
      left_temp_side->split_v (q_pt1.y, left_bot_side, left_mid_side,
			       dummy_pt);

      top_tv = &right_tv1;
      bot_tv = &left_tv1;
   }
   
   else { // if (which_side == XGL_NU_RIGHT)
      right_side->split_u (u_line, right_temp_side, right_top_side,
			   q_pt2);
      left_side->split_v (q_pt2.y, left_temp_side, left_top_side,
			  dummy_pt);
      left_temp_side->split_u (u_line, left_bot_side, left_mid_side,
			       q_pt1);
      right_temp_side->split_v (q_pt1.y, right_bot_side, right_mid_side,
				dummy_pt);

      top_tv = &left_tv1;
      bot_tv = &right_tv1;
   }

   
   // Create Vregions

   // Create the new top and bottom Vregions (l1 and r1)

   *top_tv = new_instance (left_top_side, right_top_side,
			   new XglNuTVBase (XGL_NU_BASE_SPLIT_BORDER),
			   new XglNuTVBase (*top_base));

   *bot_tv = new_instance (left_bot_side, right_bot_side,
			   new XglNuTVBase (*bot_base),
			   new XglNuTVBase (XGL_NU_BASE_SPLIT_BORDER));

   
   // Create the new middle Vregions (l2 and r2)
   
   // Create TVregionSides out of the vertical line joining the xsect pts
   XglNuTVSide *u_line_left_side =
       new XglNuTVSideLin (q_pt1, q_pt2, XGL_NU_SIDE_DEC);
   XglNuTVSide *u_line_right_side =
       new XglNuTVSideLin (q_pt1, q_pt2, XGL_NU_SIDE_INC);

   left_tv2 = new_instance (left_mid_side, u_line_left_side,
			    new XglNuTVBase (XGL_NU_BASE_SPLIT_BORDER),
			    new XglNuTVBase (XGL_NU_BASE_SPLIT_BORDER));

   right_tv2 = new_instance (u_line_right_side, right_mid_side,
			    new XglNuTVBase (XGL_NU_BASE_SPLIT_BORDER),
			    new XglNuTVBase (XGL_NU_BASE_SPLIT_BORDER));


   return TRUE;
   
} // split_u_two_xsect







