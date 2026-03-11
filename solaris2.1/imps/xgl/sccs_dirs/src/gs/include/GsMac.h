/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_GSMAC_H
#define _XGLI_GSMAC_H

#pragma ident	"@(#)GsMac.h	1.15	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/Cmap.h"


// This can be improved but, it's not used often.
#ifdef XGL_DBG
#define XGLI_GS_TRACE(a, b) if (!getenv("XGL_TRACE_OFF"))   \
                                 (void)fprintf(stderr, a, b)
#else
#define XGLI_GS_TRACE(a, b)
#endif

#define XGLI_GS_MAX(a, b)        ( ((a) > (b)) ? (a) : (b) )
#define XGLI_GS_MIN(a, b)        ( ((a) < (b)) ? (a) : (b) )

#ifdef _SOLARIS1
#define XGLI_GS_FREE(type, ptr)  ( free((char *)(ptr)), (ptr) = (type *)NULL )
#else
#define XGLI_GS_FREE(type, ptr)  ( free((type *)(ptr)), (ptr) = (type *)NULL )
#endif


//
// XGLI_GS_GPSI_MAKE_ROOM
//
// Takes a pointer to the current Gpsi_dev_info and the number of bytes of
// the command to be posted and checks to see if the current buffer has enough
// room for that command.  If the buffer does not have enough room, the current
// buffer is posted and a new one allocated.
//
#define XGLI_GS_GPSI_MAKE_ROOM(dp_, nbytes_)                               \
  if (dp_->bytes_left < nbytes_)                                           \
      xgli_gs_gpsi_post_buf (dp_, FREE_BLOCKS);                            \
    dp_->bytes_left -= nbytes_


//
// XGLI_GS_GPSI_PUT_MAT_3D
//
// Download a 3d matrix into the current gp buffer.  The matrix is represented
// by the raw 4*4 array (type Xgl_matrix_f3d).
//
#define XGLI_GS_GPSI_PUT_MAT_3D(dp, num, m)		\
{							\
	register int i, j;				\
							\
	XGLI_GS_GPSI_MAKE_ROOM(dp, sizeof(Xgl_matrix_f3d)+sizeof(Shmem_t)); \
	*(dp->current_ptr)++ = GP1_SET_MAT_3D | num;	\
	for (i = 0; i < 4; i++)				\
	    for (j = 0; j < 4; j++)			\
		GP1_PUT_F((dp)->current_ptr, m[i][j]);	\
}


/*
 * XGLI_GS_GPSI_PUT_MAT_2D
 *
 * Analogous to put_3d above, this macro downloads a 2d Xgl_matrix_f2d.
 */

#define XGLI_GS_GPSI_PUT_MAT_2D(dp, num, m)		\
{							\
	register int i, j;				\
							\
	XGLI_GS_GPSI_MAKE_ROOM(dp, sizeof(Xgl_matrix_f2d)+sizeof(Shmem_t)); \
	*(dp->current_ptr)++ = GP1_SET_MAT_2D | num;	\
	for (i = 0; i < 3; i++)				\
	    for (j = 0; j < 2; j++)			\
		GP1_PUT_F((dp)->current_ptr, m[i][j]);	\
}


//
// XGLI_GS_GPSI_PUT_3F
//
// Put three floats into the shared memory buffer.  This is to expedite
// writing 3d points, normals, and colors.
// Caveat emptor: the bytes_left counter is neither checked, nor updated
// by this macro.
//
#define XGLI_GS_GPSI_PUT_3F(p, fp)     	      \
{					      \
    *(p)   = *(((const short *) fp));         \
    *(p+1) = *(((const short *) fp)+1);       \
    *(p+2) = *(((const short *) fp)+2);       \
    *(p+3) = *(((const short *) fp)+3);       \
    *(p+4) = *(((const short *) fp)+4);       \
    *(p+5) = *(((const short *) fp)+5);       \
    p += 6;				      \
}


//
// XGLI_GS_GPSI_PUT_2F
//
// Put two floats into the shared memory buffer.  This is to expedite
// writing 2d points, normals, and colors.
// Caveat emptor: the bytes_left counter is neither checked, nor updated
// by this macro.
//

#define XGLI_GS_GPSI_PUT_2F(p, fp)      \
{					\
    *(p)   = *(((short *) fp));         \
    *(p+1) = *(((short *) fp)+1);       \
    *(p+2) = *(((short *) fp)+2);       \
    *(p+3) = *(((short *) fp)+3);       \
    p += 4;				\
}

//
// XGLI_GS_GPSI_PUT_2D_PT
//
// Put two floats or two integers into the shared memory buffer 
// depending on the pt_type.
//

// TODO should we define flt_pt outside of macro for performance?
#define XGLI_GS_GPSI_PUT_2D_PT(pt_type, p, pt)		\
    if (pt_type & XGL_FLT) {				\
        XGLI_GS_GPSI_PUT_2F(p, pt);			\
    } else {						\
        float flt_pt;					\
							\
        flt_pt = (float)(((Xgl_pt_i2d*) pt)->x);	\
        GP1_PUT_F(p, flt_pt);				\
        flt_pt = (float)(((Xgl_pt_i2d*) pt)->y);	\
        GP1_PUT_F(p, flt_pt);				\
    }

//
// XGLI_GS_GPSI_PUT_COLOR_RGB
//
// Write an RGB color triple into the shared memory buffer.
//
#define XGLI_GS_GPSI_PUT_COLOR_RGB(dp, c)                           \
{							  	    \
    XGLI_GS_GPSI_MAKE_ROOM(dp, 14);                                 \
    *(dp->current_ptr)++ = GP2_SET_RGB_COLOR | GP2_RGB_COLOR_TRIPLE;\
    XGLI_GS_GPSI_PUT_3F((dp->current_ptr), ((const float *) (c)));  \
}


//
// XGLI_GS_GPSI_PUT_COLOR_INDEX
//
// Write an index color into the shared memory buffer
//
#define XGLI_GS_GPSI_PUT_COLOR_INDEX(dp, pix)                       \
{							  	    \
    XGLI_GS_GPSI_MAKE_ROOM(dp, 6);                                  \
    *(dp->current_ptr)++ = GP2_SET_RGB_COLOR | GP2_RGB_COLOR_PACK;  \
    GP1_PUT_I((dp->current_ptr), pix);		                    \
}


//
// XGLI_GS_GPSI_PUT_COLOR
//
// Write (index or rgb) color into the shared memory buffer.
// This macro handles: 24bit/Index, 24bit/RGB, 8bit/Index, 8bit/RGB
//
#define XGLI_GS_GPSI_PUT_COLOR(gpsi_dev, color)  		          \
{									  \
    if (gpsiDevInfo->is24bit) {                                           \
        if (gpsiDevInfo->ras_colormap_type == XGL_COLOR_INDEX) {          \
	    Xgl_color c; 					          \
								          \
            c.rgb.r = gpsi_dev->cmap->getColorTable()[color.index].rgb.r; \
            c.rgb.g = gpsi_dev->cmap->getColorTable()[color.index].rgb.g; \
            c.rgb.b = gpsi_dev->cmap->getColorTable()[color.index].rgb.b; \
            XGLI_GS_GPSI_PUT_COLOR_RGB(gpsiDevInfo, &(c.rgb))             \
								          \
        } else {                                                          \
            XGLI_GS_GPSI_PUT_COLOR_RGB(gpsiDevInfo, &(color.rgb))         \
        }							          \
								          \
    } else {                                                              \
            Xgl_usgn32 index;					          \
								          \
            gpsi_dev->cmap->getColorMapper()			          \
		    (gpsi_dev->cmap, (Xgl_color*)&color, &index, TRUE);   \
								          \
            index = index | (index << 8) | (index << 16);	          \
            XGLI_GS_GPSI_PUT_COLOR_INDEX(gpsiDevInfo, index)              \
            gpsiDevInfo->current_hw_color.index = color.index;            \
    }                                                                     \
}


//
// Used for 3D polygons to determine if lighting is used.
//
#define XGLI_GS_DO_LIGHTING(surf) 				     \
	((surf)->illum_attrs->illumination == XGL_ILLUM_PER_FACET || \
	 (surf)->illum_attrs->illumination == XGL_ILLUM_PER_VERTEX)


//
// Used for polylines to determine if edges are used.
//
#define XGLI_GS_DO_EDGES(cache) 				  	\
    (cache->poly_flags & XGLI_CLOSE_FLAG)


//
// LI3 window covered or closed; don't do anything or
// possibly handle window change.
//
#define XGLI_GS_LI3_HANDLE_WIN(dr, dpDev, return_val)   \
    if (dr->windowIsObscured())                 	\
        return return_val                              	\
                                                	\
    if (dr->clipChanged())                      	\
        dpDev->reactToWindowChange();


#endif  /* _XGLI_GSMAC_H */
