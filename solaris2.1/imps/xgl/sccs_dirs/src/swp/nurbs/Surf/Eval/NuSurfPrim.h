/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUSURFPRIM_H
#define _XGLI_NUSURFPRIM_H

#pragma ident	"@(#)NuSurfPrim.h	1.10	92/10/23 SMI"	/* SOURCE	*/


/************************************************************************
 *
 * File: NuSurfPrim.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Mon Jan 13 12:54:23 1992 by Leon Shirman
 * Last Modified: Mon Feb 24 17:09:22 1992 by Srikanth Subramaniam
 *
 * Various special primitive types:
 * flat, spherical, cylindrical, and conical surfaces.
 * Normal computations are optimized for these surfaces.
 *
 ************************************************************************/

#include "NuGeomUtil.h"
#include "NuSmallXgl.h"

class XglNuOutPoint;

class XglNuSurfPrim {

 public:

   // Ctrs
   XglNuSurfPrim ();
   XglNuSurfPrim (Xgl_nurbs_surf_type type,
		  Xgl_boolean owned_by_patch_flag = FALSE);

   virtual XglNuSurfPrim *new_copy();

   
   Xgl_boolean use_optim ();       // If M is non-isotropic, the optimizations
                                   // can only be used for flat patches

   virtual void compute_lc_info ();
   virtual void set_normal (XglNuOutPoint& /*outp*/);

   virtual Xgl_boolean is_valid ();
   virtual void inq_data (Xgl_nurbs_surf_type& tp, float& /*scalar*/,
			  Xgl_pt_f3d *& /*pt*/, Xgl_pt_f3d *& /*dir*/,
			  Xgl_boolean& /*norm_in*/);

   // Inquire
			  
   Xgl_nurbs_surf_type inq_type ()  { return type; }
   Xgl_boolean         is_flat ()   { return (type == XGL_SURF_PLANAR); }

   Xgl_boolean is_owned_by_patch () { return owned_by_patch_flag; }

   
 protected:

   Xgl_nurbs_surf_type type;
   
   Xgl_boolean owned_by_patch_flag;  // XglNuCtrlPatch owns this instance,
                                     // and deallocates storage
                                     // (this happens is flatness is detected)
};



class XglNuSurfFlat : public XglNuSurfPrim {

 public:

   XglNuSurfFlat (Xgl_boolean owned_by_patch_flag = FALSE);
   XglNuSurfFlat (Xgl_pt_f3d normal1);

   virtual XglNuSurfPrim *new_copy();
   
   virtual void compute_lc_info ();
   virtual Xgl_boolean is_valid ();
   virtual void set_normal (XglNuOutPoint& outp);
   virtual void inq_data (Xgl_nurbs_surf_type&, float&,
			  Xgl_pt_f3d *&, Xgl_pt_f3d *&, Xgl_boolean&);
   
   void get_mc_normal (Xgl_pt_f3d& norm) { norm = normal; };
   void set_mc_normal (Xgl_pt_f3d& norm) { normal = norm; };

 protected:

   Xgl_pt_f3d normal;                   // normal direction
   Xgl_pt_f3d lc_normal;                // LC normal

};




class XglNuSurfSphere : public XglNuSurfPrim {

 public:

   XglNuSurfSphere (Xgl_pt_f3d center1, float radius1,
		    Xgl_boolean norm_in1 = FALSE);

   virtual XglNuSurfPrim *new_copy();

   virtual void compute_lc_info ();
   virtual void set_normal (XglNuOutPoint& outp);
   virtual Xgl_boolean is_valid ();
   virtual void inq_data (Xgl_nurbs_surf_type&, float&,
			  Xgl_pt_f3d *&, Xgl_pt_f3d *&, Xgl_boolean&);
   
   
 protected:

   Xgl_pt_f3d center;                   // center of the sphere
   float radius;                     // its radius
   Xgl_boolean norm_in;                  // do normals point in?

   Xgl_pt_f3d lc_center;                // Center in LC

};




class XglNuSurfCyl : public XglNuSurfPrim {

 public:

   XglNuSurfCyl (Xgl_pt_f3d axis_pt1, Xgl_pt_f3d axis1, float radius1,
	    Xgl_boolean norm_in1 = FALSE);

   virtual XglNuSurfPrim *new_copy();
   
   virtual void compute_lc_info ();
   virtual void set_normal (XglNuOutPoint& outp);
   virtual Xgl_boolean is_valid ();
   virtual void inq_data (Xgl_nurbs_surf_type&, float&,
			  Xgl_pt_f3d *&, Xgl_pt_f3d *&, Xgl_boolean&);
   
   
 protected:

   Xgl_pt_f3d axis_pt;                  // point on the cylinder axis
   Xgl_pt_f3d axis;                    // Axis direction
   float radius;                     // cylinder radius
   Xgl_boolean norm_in;                  // do normals point in?

   Xgl_pt_f3d lc_axis_pt;                // XglNuPoint on axis in LC
   Xgl_pt_f3d lc_axis;                  // Axis in LC

};




class XglNuSurfCone : public XglNuSurfPrim {

 public:

   XglNuSurfCone (Xgl_pt_f3d apex1, Xgl_pt_f3d axis1, float angle1,
		  Xgl_boolean norm_in1 = TRUE);

   virtual XglNuSurfPrim *new_copy();
   
   virtual void compute_lc_info ();
   virtual void set_normal (XglNuOutPoint& outp);
   virtual Xgl_boolean is_valid ();
   virtual void inq_data (Xgl_nurbs_surf_type&, float&,
			  Xgl_pt_f3d *&, Xgl_pt_f3d *&, Xgl_boolean&);
   
   
 protected:

   Xgl_pt_f3d apex;                     // Cone apex
   Xgl_pt_f3d axis;                    // Axis direction
   float angle;                      // semiangle
   Xgl_boolean norm_in;                  // do normals point in?

   Xgl_pt_f3d lc_apex;                  // Apex in LC
   Xgl_pt_f3d lc_axis;                 // Axis in LC

};



#endif  /* _XGLI_NUSURFPRIM_H */
