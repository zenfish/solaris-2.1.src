/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUDEBUG_H
#define _XGLI_NUDEBUG_H

#pragma ident	"@(#)NuDebug.h	1.10	92/10/23 SMI"	/* SOURCE	*/

/************************************************************************
 *
 * File: NuDebug.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Mon Mar 30 16:34:35 1992 by Srikanth Subramaniam
 * Last Modified: Mon Mar 30 16:34:35 1992 by Srikanth Subramaniam
 *
 * This class handles output of debugging information for the NURBS system.
 * This base class really does nothing but specify what should be done in a
 * derived class which will be provided by the NURBS testing environment.
 * This derived class should override all or some of the methods.
 *
 * There is only one global instance of this class, attached to NurbsGlobal.
 * The testing environment will register the derived class by saying:
 *       XglNuGlobal::set_nurbs_debug (new <derived class of XglNuDebug>)
 *
 * Otherwise, by default, XglNuGlobal will have this base class.
 *
 ************************************************************************/

#ifdef XGL_DBG_NURBS            /* This file is used only in DEBUG mode */

#include "NuGlobal.h"
class XglNuVregion;
class XglNuVertex;
class XglNuParamPatch;

// Types of "stitching" triangles sent by tessellating routine.
enum Xgl_nu_param_stitch_tp {
   PARAM_STITCH_VERTICAL,
   PARAM_STITCH_HORIZONTAL,
   PARAM_STITCH_NO
};


class XglNuDebug {

 public:

   // Constructors
   XglNuDebug ()
       : param_stitch_type (PARAM_STITCH_NO) {};
   virtual ~XglNuDebug();
   
  
   // These handle visualization of stitching triangles in the parameter
   // space display. Being "zero-width" in param space, they need to be
   // "blown up" so we can see them
   void set_param_stitch (Xgl_nu_param_stitch_tp type)
       { param_stitch_type = type; }
   Xgl_nu_param_stitch_tp inq_param_stitch()
       { return param_stitch_type; }

   // These are useful for displaying/printing compile-time info
   virtual void vregion_draw (XglNuVregion * /*vregion*/);
   virtual void vertex_draw (XglNuVertex * /*vertex*/);
   virtual void patch_bnd_draw (XglNuParamPatch * /*patch*/);
   virtual void patch_subdiv_draw (XglNuParamPatch * /*patch*/);
   virtual void patch_combine_draw (XglNuParamPatch * /*botleft*/,
				    XglNuParamPatch * /*topright*/);
   
   
 protected:

   Xgl_nu_param_stitch_tp param_stitch_type;
   
};


// Readability
#define NURBSDEBUG (XglNuGlobal::debug)


#endif XGL_DBG_NURBS

#endif /* _XGLI_NUDEBUG_H */
