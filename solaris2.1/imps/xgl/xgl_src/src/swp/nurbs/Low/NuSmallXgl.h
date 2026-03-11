/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGL_XGL_H

#ifndef _XGLI_NUSMALLXGL_H
#define _XGLI_NUSMALLXGL_H

#pragma ident	"@(#)NuSmallXgl.h	1.12	92/10/23 SMI"	/* SOURCE	*/

 
/************************************************************************
 *
 * File: NuSmallXgl.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Tue Oct 16 10:21:00 1992 by Srikanth Subramaniam
 * Last Modified: Thu Sep 12 09:51:04 1992 by Srikanth Subramaniam
 *
 *
 * This file contains XGL definitions that are required by NURBS geometry
 * routines. THis is to avoid processing unneccessary XGL definitions
 *
 ************************************************************************/



typedef unsigned long   Xgl_usgn32;     /* 32-bit unsigned integer */
typedef float Xgl_matrix_f3d[4][4];

typedef int 		Xgl_boolean;    /* FALSE or TRUE */

#ifndef		FALSE
#define		FALSE		0
#endif

#ifndef		TRUE
#define		TRUE		1
#endif


/* 
 * Geometrical data structures
 */

/* Point structures */

/* Floating point */

typedef struct {
    float	x;
    float	y;
} Xgl_pt_f2d;


typedef struct {
    float      x;
    float      y;
    float      z;
} Xgl_pt_f3d;

typedef struct {
    float      x;
    float      y;
    float      z;
    float      w;
} Xgl_pt_f3h;


typedef struct {
    float	xmin;
    float	xmax;
    float	ymin;
    float	ymax;
} Xgl_bounds_f2d;


typedef struct {
    float	xmin;
    float	xmax;
    float	ymin;
    float	ymax;
    float	zmin;
    float	zmax;
} Xgl_bounds_f3d;



/* A plane defined by point in plane and normal vector of plane */
typedef struct {
    Xgl_pt_f3d	pt;		/* a point on the plane in MC */
    Xgl_pt_f3d	normal;		/* normal vector components */
} Xgl_plane;


typedef struct {
    float	r, g, b;
} Xgl_color_rgb;



/* Surface cull modes for polygonal facets */
typedef enum {
    XGL_CULL_OFF,
    XGL_CULL_FRONT,
    XGL_CULL_BACK
} Xgl_surf_cull_mode;


/* Curve approximation methods */
typedef enum {
    XGL_CURVE_UNUSED,	/* was XGL_CURVE_CONST_PARAM_SUBDIV */
    XGL_CURVE_CONST_PARAM_SUBDIV_BETWEEN_KNOTS,
    XGL_CURVE_METRIC_WC,
    XGL_CURVE_METRIC_VDC,
    XGL_CURVE_METRIC_DC,
    XGL_CURVE_CHORDAL_DEVIATION_WC,
    XGL_CURVE_CHORDAL_DEVIATION_VDC,
    XGL_CURVE_CHORDAL_DEVIATION_DC,
    XGL_CURVE_RELATIVE_WC,
    XGL_CURVE_RELATIVE_VDC,
    XGL_CURVE_RELATIVE_DC
} Xgl_curve_approx;


/* Trim curve approximation methods */
typedef enum {
   XGL_TRIM_CURVE_CONST_PARAM_SUBDIV_BETWEEN_KNOTS,  /* static tessellation */
   XGL_TRIM_CURVE_VIEW_DEPENDENT		     /* dynamic tessellation */
} Xgl_trim_curve_approx;


/* NURBS surface types */
typedef enum {
        XGL_SURF_NURBS,
        XGL_SURF_PLANAR,
        XGL_SURF_CYLINDRICAL,
        XGL_SURF_CONICAL,
        XGL_SURF_SPHERICAL
} Xgl_nurbs_surf_type;


/* Isoparametric curve distribution */
typedef enum {
    XGL_ISO_CURVE_BETWEEN_KNOTS,	/* u & v iso-curves spaced between 
					 * knots.
					 */
    XGL_ISO_CURVE_BETWEEN_LIMITS	/* u & v iso-curves spaced between 
					 * limits.
					 */
} Xgl_iso_curve_placement;


/* Modes for storing NURBS geometry in Gcaches */
typedef enum {
    XGL_GCACHE_NURBS_DYNAMIC,
    XGL_GCACHE_NURBS_COMBINED,
    XGL_GCACHE_NURBS_STATIC
} Xgl_gcache_nurbs_mode;



#define XGLI_PROCESS_FLAG_FACE_DIST	0x100
#define XGLI_PROCESS_FLAG_FRONT_FACING	0x01
#define XGLI_PROCESS_FLAG_BACK_FACING	0x02
#define XGLI_PROCESS_FLAG_BOTH_FACING	0x03

#define XGLI_PROCESS_FLAG_VIEW_CLIP	0x04
#define XGLI_PROCESS_FLAG_MODEL_CLIP	0x08
#define XGLI_PROCESS_FLAG_FACE_CULL	0x10
#define XGLI_PROCESS_FLAG_TRANSFORM	0x20
#define XGLI_PROCESS_FLAG_LIGHTING	0x40
#define XGLI_PROCESS_FLAG_SIL_EDGE	0x80

#define XGLI_PROCESS_FLAG_ALL	        0xff


#endif  /* _XGLI_NUSMALLXGL_H */

#endif  /* _XGL_XGL_H */










