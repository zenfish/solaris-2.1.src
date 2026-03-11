/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUGAREYSTACK_H
#define _XGLI_NUGAREYSTACK_H

#pragma ident	"@(#)NuGareyStack.h	1.8	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuGareyStack.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Fri Feb  8 10:21:42 1992 by Srikanth Subramaniam
 * Last Modified: Wed Mar 18 19:13:51 1992 by Srikanth Subramaniam
 *
 * Stack of points maintained by XglNuGarey triangulation (for complex doubly
 * trimmed cells).
 *
 * XglArr ---> XglNuGareyStack
 *
 ************************************************************************/

// includes
#include "Arr.h"
#include "NuOutPoint.h"


// Information that is maintained in stack

// Does Garey point lie on top row, bottom row, or is within a cell ?
enum Xgl_nu_garey_pt_tp { XGL_NU_GAREY_TOP,
			  XGL_NU_GAREY_BOTTOM,
			  XGL_NU_GAREY_INTERNAL };

typedef struct {

   Xgl_nu_garey_pt_tp type;
   
   XglNuOutPoint pt;               // Point
   Xgl_nu_border_tp side;          // Does pt come from LEFT or RIGHT side?
   Xgl_nu_edge_flag edge_flag;     // Edge flag of edge joining previous point
			           // on same side, and this point

   Xgl_nu_edge_flag row_edge_flag; // Edge flag for row (if any) it lies on 
   
} Xgl_nu_garey_pt;



const int XGL_NU_GAREY_STACK_SIZE = 20;

       
class XglNuGareyStack : public XglArr {
   
 public:
   
   // Constructors
   XglNuGareyStack (); 
   virtual ~XglNuGareyStack();
   
   void set_dim (int dim_i)
       { XglArr::set_dim (sizeof (Xgl_nu_garey_pt), dim_i );}
   
   
   // General array member functions
   ARRAY_MEMBER_FUNCTIONS (XglNuGareyStack, Xgl_nu_garey_pt)
       
       
   // Special member functions
       
   // Push a point on stack
   void push (Xgl_nu_garey_pt& garey_point);
   
   // Find whether three points form a convex angle
   static Xgl_boolean convex_angle (Xgl_nu_garey_pt&,
				    Xgl_nu_garey_pt&,
				    Xgl_nu_garey_pt&);
   
};



#endif  /* _XGLI_NUGAREYSTACK_H */
