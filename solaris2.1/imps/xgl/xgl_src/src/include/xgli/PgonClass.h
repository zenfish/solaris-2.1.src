/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_PGONCLASS_H
#define _XGLI_PGONCLASS_H

#pragma ident	"@(#)PgonClass.h	1.8	92/10/23 SMI"	/*2.0:di/pgon_class.h*/

class PrimData;

#define XGL_PGON_DEGENERATE          (Xgli_polygon_class)0x1
#define XGL_PGON_SIDES_ARE_3         (Xgli_polygon_class)0x2
#define XGL_PGON_SIDES_ARE_4         (Xgli_polygon_class)0x4
#define XGL_PGON_SIDES_UNSPECIFIED   (Xgli_polygon_class)0x8
#define XGL_PGON_TRISTAR             (Xgli_polygon_class)0x10
#define XGL_PGON_CONV_ONEBOUND       (Xgli_polygon_class)0x20
#define XGL_PGON_COMPLEX             (Xgli_polygon_class)0x40
#define XGL_PGON_NSI                 (Xgli_polygon_class)0x80  // not used
#define XGL_PGON_CHEVRON             (Xgli_polygon_class)0x100 // not used
#define XGL_PGON_BOW_TIE             (Xgli_polygon_class)0x200 // not used
#define XGL_PGON_MONOTON             (Xgli_polygon_class)0x400 // not used

typedef Xgl_usgn32 Xgli_polygon_class;

extern Xgli_polygon_class XgliUtClassifyPgon(Xgli_api_point_data*, Xgl_pt_f3d*);
extern int XgliUtClassifyMsp(Xgli_api_point_data*, Xgl_pt_f3d*, Xgli_polygon_class*);

#endif  /* _XGLI_PGONCLASS_H */
