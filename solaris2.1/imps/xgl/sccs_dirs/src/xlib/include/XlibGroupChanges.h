/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_XLIBGROUPCHANGES_H
#define _XGLI_XLIBGROUPCHANGES_H

#pragma ident	"@(#)XlibGroupChanges.h	1.11	92/10/23 SMI"

#include "xgli/utils.h"
#include "DpCtxXlib.h"

//
// XlibGroupChanges.h:
//	Macros to handle attribute changes that cannot be inlined.  
//

#define HANDLE_GENERAL_GROUP(changeBits)				\
{									\
    if (changeBits = udTable.getGeneralGroup()) {			\
									\
        /* check Rop mode */						\
        if (changeBits & XGLI_ROP_MASK) {				\
            TRACE("Rop Mode Changed!");					\
            rop = baseCtx->getRop();                                    \
            XSetFunction(display, gc, getXFunction(rop));		\
        }								\
									\
        /* check plane mask */						\
        if (changeBits & XGLI_PLANE_MASK_MASK) {			\
            TRACE("Plane mask Changed!");				\
            plane_mask = baseCtx->getRealPlaneMask();                   \
            XSetPlaneMask(display, gc, plane_mask);			\
        }								\
									\
        /* handle pixel mapping changes */				\
        if (changeBits & XGLI_DEVICE_MASK) {				\
            /* we can't tell for sure if the change is for pixel */ 	\
            /* mapping, just do it anyhow */				\
            unsigned long      x_pixel;                                 \
            XglCmap*           c_map;                                   \
            c_map = device->getCmap();                                  \
            c_map->getColorMapper()(c_map, &fgColor, &x_pixel, TRUE);   \
            XSetForeground(display, gc, x_pixel);			\
            c_map->getColorMapper()(c_map, &bgColor, &x_pixel, TRUE);   \
            XSetBackground(display, gc, x_pixel);                       \
        }                                                               \
									\
									\
        /* Aknowledge those changes */					\
        udTable.clearGeneralGroup(XGLI_ROP_MASK|XGLI_PLANE_MASK_MASK|XGLI_DEVICE_MASK);	\
    }									\
}


// 
// Handle surface facing changes only
//     Background color for stipple pattern is set only once elsewhere
//     Stipple pattern set-up is also done once elsewhere
//     Edges are drawn at the end, if at all, independent of facing changes
//  
#define HANDLE_SURF_FACING_CHANGES(p_new_surf)				\
{									\
    switch (p_new_surf->faceAttr->fill_style) {				\
    case XGL_SURF_FILL_OPAQUE_STIPPLE:					\
        /* background color is independent of surf facing */		\
    case XGL_SURF_FILL_STIPPLE:						\
        /* stipple has already been set-up */				\
        SET_X_STIPPLE(p_new_surf);					\
        goto ctx_fill_color;						\
    case XGL_SURF_FILL_PATTERN:						\
        /* TODO: check if fpat has changed - check raster depth */	\
        /* setup pattern - need MemRas! */				\
        /* no break */                                                  \
    case XGL_SURF_FILL_SOLID:						\
    case XGL_SURF_FILL_HOLLOW:						\
ctx_fill_color:								\
        if (p_new_surf->useColor == XLIB_CTX) {				\
            SET_X_FOREGROUND(p_new_surf->faceAttr->color);		\
        }								\
        break;								\
    }									\
}


#endif  /* _XGLI_XLIBGROUPCHANGES_H */
