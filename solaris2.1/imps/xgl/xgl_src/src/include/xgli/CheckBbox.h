/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_CHECKBBOX_H
#define _XGLI_CHECKBBOX_H

#pragma ident  "@(#)CheckBbox.h 1.6 92/10/23     SMI"

#include "xgli/Context3d.h"
#include "xgli/Context2d.h"

Xgl_geom_status XgliUt3dCheckBbox(XglContext3d*, Xgl_primitive_type, Xgl_bbox*);
Xgl_geom_status XgliUt2dCheckBbox(XglContext2d*, Xgl_primitive_type, Xgl_bbox*);

#endif  /* _XGLI_CHECKBBOX_H */
