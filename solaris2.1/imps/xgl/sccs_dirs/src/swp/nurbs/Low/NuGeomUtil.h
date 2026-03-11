/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NUGEOMUTIL_H
#define _XGLI_NUGEOMUTIL_H

#pragma ident	"@(#)NuGeomUtil.h	1.12	92/10/23 SMI"	/* SOURCE	*/

 
/************************************************************************
 *
 * File: NuGeomUtil.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Wed Oct  3 16:06:48 1992 by Srikanth Subramaniam
 * Last Modified: Tue Mar 17 19:29:24 1992 by Srikanth Subramaniam
 *
 * Definitions and operations for geometry. This file is included by all NURBS
 * geometry files.
 *
 ************************************************************************/



// includes

#include "NuUtil.h"         // General definitions
#include "NuGeomOps.h"      // geometry operations (inline functions)
#include "NuError.h"        // Error handling


// Constants


// Type definitions

enum Xgl_nu_rat { XGL_NU_NONRATIONAL = 0, XGL_NU_RATIONAL = 1 }; 	// Rationality

enum Xgl_nu_border_tp {                               // 4 borders of a box

   XGL_NU_LEFT = 0, XGL_NU_RIGHT = 1, XGL_NU_TOP = 2, XGL_NU_BOTTOM = 3, XGL_NU_NOT_BORDER = 5
};

enum Xgl_nu_patch_tp {
   XGL_NU_EMPTY, XGL_NU_COMPLETE, XGL_NU_TRIMMED, XGL_NU_PATCH_UNKNOWN
};

enum Xgl_nu_corner_tp { XGL_NU_LEFT_BOTTOM, XGL_NU_LEFT_TOP, XGL_NU_RIGHT_BOTTOM, XGL_NU_RIGHT_TOP };


enum Xgl_nu_uv_dir { XGL_NU_U_DIR=0, XGL_NU_V_DIR=1 };                // Direction is U or V

enum Xgl_projtype { XGL_PARALLEL, XGL_PERSPECTIVE };

		     
// Edges for XglNuGenTriStrip, and QuadMesh

enum Xgl_nu_edge_flag {
   XGL_NU_EDGE_INTERNAL = 0,
   XGL_NU_EDGE_EXTERNAL_OFF,
   XGL_NU_EDGE_EXTERNAL_ON
};       

// GTS send operation types

enum Xgl_nu_gts_op {
   XGL_NU_GTS_SEND_A = 0,
   XGL_NU_GTS_SEND_B = 1,
   XGL_NU_GTS_SEND_NEW = 2           // dummy
};

// Gaching modes

enum Xgl_nu_gcache_mode {
   XGL_NU_GCACHE_DYNAMIC = 0,
   XGL_NU_GCACHE_COMBINED = 1,
   XGL_NU_GCACHE_STATIC = 2,
   XGL_NU_GCACHE_NONE = 3        // used when no gcaching is done
                                 // (i.e. xgl_nurbs_surface() is called
};

typedef struct {
    
    Xgl_pt_f3d avedir;		// direction of the average normal
    float angsin2;		// square of the sine of the maximal angle 
				// between a normal and average direction
    Xgl_pt_f3d apex_back;		// Apex of backfacing cone
    Xgl_pt_f3d apex_front;		// Apex of frontfacing cone

} Xgl_nu_normal_cone;

#endif  /* _XGLI_NUGEOMUTIL_H */
