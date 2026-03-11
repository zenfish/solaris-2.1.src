/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)NuVertex.cc	1.9	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuVertex.cc
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed May 29 12:23:12 1992 by Srikanth Subramaniam
 * Last Modified: Tue Aug 18 18:15:03 1992 by Srikanth Subramaniam
 *
 * Implementation of Vertex
 *
 ************************************************************************/


// Includes
#include "NuVertex.h"
#include "NuSegTrim.h"
#include "NuMonotone.h"
#include "NuDebug.h"



// 
// Constructors
// 


XglNuVertex::XglNuVertex ()
   : seg (NULL)
{
   for ( int i=0; i < 4; i++ ) mono[i] = NULL;
}


XglNuVertex::XglNuVertex (XglNuSegTrim *seg1,
			  Xgl_boolean do_copy_seg /* = TRUE */)

   : seg (NULL)
{
   seg = (do_copy_seg) ? seg1->new_copy() : seg1;
   
   for ( int i=0; i < 4; i++ ) mono[i] = NULL;

#ifdef XGL_DBG_NURBS
   NURBSDEBUG->vertex_draw (this);
#endif XGL_DBG_NURBS

}


XglNuVertex::XglNuVertex (const Xgl_pt_f2d& pt)
   : seg (NULL)
{
   seg = new XglNuSegLin (pt);

   for (int i=0; i < 4; i++) mono[i] = NULL;
}

XglNuVertex::XglNuVertex (const XglNuVertex& other)
   : seg (NULL)
{
   seg = other.seg->new_copy();

   for (int i=0; i < 4; i++) mono[i] = NULL;
}


XglNuVertex::~XglNuVertex ()
{
   DELETE (seg);
}

XglNuVertex *
XglNuVertex::new_copy ()
{
   return new XglNuVertex (*this);
}

//
// Inquiries
//
Xgl_nu_vert_tp
XglNuVertex::inq_type ()
{
   return XGL_NU_VERT_ORDINARY;
}




//
// Set a vertex to point to a monotone. A vertex may point to upto
// four monotones
//

void
XglNuVertex::set_monotone (XglNuMonotone *monotone)
{

   for ( int i=0; i < 4; i++ )
      if ( mono[i] == NULL )
         break;

   if ( i == 4 ) {
      ERROR->error (XGL_NE_INTERNAL_ERROR, "XglNuVertex::set_monotone",
		    "All monotones set already");
      return;
   }
   else 
      mono[i] = monotone;


} // set_monotone



//
// Remove the ptr from a vertex to a monotone
//

void
XglNuVertex::unset_monotone (XglNuMonotone *monotone)
{

   for ( int i=0; i < 4; i++ )
      if ( mono[i] == monotone )
         break;

   if ( i == 4 ) {
      ERROR->error (XGL_NE_INTERNAL_ERROR, "XglNuVertex::unset_monotone",
		    "XglNuMonotone not found");
      return;
   }
   else 
      mono[i] = NULL;

} // set_monotone



//
// Functions: Inquire the monotone(s) for a vertex that belong(s) to a 
//            particular patch
//

void
XglNuVertex::inq_monotone (XglNuPatch *patch, XglNuMonotone *& monotone1 )
{
   XglNuMonotone *monotone2;

   inq_monotones (patch, monotone1, monotone2);
   if (monotone2 != NULL) {
      ERROR->error (XGL_NE_INTERNAL_ERROR, "XglNuVertex::inq_monotone",
		    "XglNuNuVertex.has >1 monotone in patch");
      return;
   }

}


void
XglNuVertex::inq_monotones (XglNuPatch *patch,
			    XglNuMonotone *& monotone1,
			    XglNuMonotone *& monotone2)
{
   XglNuMonotone *mono_patch[4];
   int j = 0;

   for ( int i=0; i < 4; i++ )
      if ( mono[i] != NULL ) 
         if ( mono[i]->inq_patch() == patch ) 
            mono_patch[j++] = mono[i];

   if ( j == 1 ) {
      monotone1 = mono_patch[0];
      monotone2 = NULL;
   }

   else if ( j == 2 ) {
      monotone1 = mono_patch[0];
      monotone2 = mono_patch[1];
   }


   else {
      ERROR->error (XGL_NE_INTERNAL_ERROR, "XglNuVertex::inq_monotones",
		    "Inappropriate # of monotones");
      return;
   }

} // inq_monotones




XglNuMonotone *
XglNuVertex::inq_other_monotone (XglNuMonotone *monotone1)
{
   XglNuMonotone *m1, *m2;

   inq_monotones (monotone1->inq_patch(), m1, m2);

   return (monotone1 == m1) ? m2 : m1;

}



//
// To compare two vertices by their U & V values.
// These routines are used to insert a vertex in a sorted list.
// The routines take void * argument, bcos the ordered list is a generic one.
// They return -1, 0, or 1 depending on whether the key is <, =, > the item.
//


// Float compare: return -1, 0, 1 for <, =, > resp.
static inline int
XGL_FLOAT_COMPARE (float key, float item)
{
   if (XGL_IS_GREATER (key, item))
      return 1;
   else if (XGL_IS_LESSER (key, item))    
      return -1;
   else
      return 0;
}


int
XglNuVertex::compare_u (void *key, void *item)
{
   Xgl_pt_f2d& key_pt  = ((XglNuVertex *) key)->inq_seg()->inq_pt();
   Xgl_pt_f2d& item_pt = ((XglNuVertex *) item)->inq_seg()->inq_pt();
   
   int compare = XGL_FLOAT_COMPARE (key_pt.x, item_pt.x);

   return compare;      
}


int
XglNuVertex::compare_v (void *key, void *item)
{

   Xgl_pt_f2d& key_pt  = ((XglNuVertex *) key)->inq_seg()->inq_pt();
   Xgl_pt_f2d& item_pt = ((XglNuVertex *) item)->inq_seg()->inq_pt();
   
   // Assuming TOP vertex comes first
   int compare = - XGL_FLOAT_COMPARE (key_pt.y, item_pt.y);

   return compare;      
}





// 
// XglNuVertCorner: constructor
// 

XglNuVertCorner::XglNuVertCorner ()
   : corner_type (XGL_NU_CORNER_OUT)
{
}

XglNuVertCorner::XglNuVertCorner (const Xgl_pt_f2d& pt,
				  Xgl_nu_vert_corner_tp corner_type1
				  /*= XGL_NU_CORNER_OUT*/)
   : XglNuVertex (pt),
     corner_type (corner_type1)
{
}


XglNuVertCorner::XglNuVertCorner (const XglNuVertCorner& other)
   : XglNuVertex (other),
     corner_type (other.corner_type)
{
}

XglNuVertCorner::~XglNuVertCorner ()
{
}

XglNuVertex *
XglNuVertCorner::new_copy ()
{
   return new XglNuVertCorner (*this);
}

Xgl_nu_vert_tp
XglNuVertCorner::inq_type ()
{
   return XGL_NU_VERT_CORNER;
}



// 
// List of vertices
// 

ITEMLIST_VIRTUAL_FUNCTIONS (XglNuVertexList, XglNuVertex);
