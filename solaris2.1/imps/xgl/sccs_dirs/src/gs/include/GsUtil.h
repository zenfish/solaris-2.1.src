/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_GSUTIL_H
#define _XGLI_GSUTIL_H

#pragma ident	"@(#)GsUtil.h	1.15	92/10/23 SMI"	/* SOURCE	*/

#include <malloc.h>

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
    *(p)   = *(((const short *) fp));         \
    *(p+1) = *(((const short *) fp)+1);       \
    *(p+2) = *(((const short *) fp)+2);       \
    *(p+3) = *(((const short *) fp)+3);       \
    *(p+4) = *(((const short *) fp)+4);       \
    *(p+5) = *(((const short *) fp)+5);       \
    p += 6;


//
// XGLI_GS_GPSI_PUT_2F
//
// Put two floats into the shared memory buffer.  This is to expedite
// writing 2d points, normals, and colors.
// Caveat emptor: the bytes_left counter is neither checked, nor updated
// by this macro.
//

#define XGLI_GS_GPSI_PUT_2F(p, fp)      \
    *(p)   = *(((short *) fp));         \
    *(p+1) = *(((short *) fp)+1);       \
    *(p+2) = *(((short *) fp)+2);       \
    *(p+3) = *(((short *) fp)+3);       \
    p += 4;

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
#define XGLI_GS_GPSI_PUT_COLOR_RGB(dp, c) {                         \
    XGLI_GS_GPSI_MAKE_ROOM(dp, 14);                                 \
    *(dp->current_ptr)++ = GP2_SET_RGB_COLOR | GP2_RGB_COLOR_TRIPLE;\
    XGLI_GS_GPSI_PUT_3F((dp->current_ptr), ((const float *) (c)));  \
}


//
// XGLI_GS_GPSI_PUT_COLOR_INDEX
//
// Write an index color into the shared memory buffer
//
#define XGLI_GS_GPSI_PUT_COLOR_INDEX(dp, pix) {                     \
    XGLI_GS_GPSI_MAKE_ROOM(dp, 6);                                  \
    *(dp->current_ptr)++ = GP2_SET_RGB_COLOR | GP2_RGB_COLOR_PACK;  \
    GP1_PUT_I((dp->current_ptr), pix);		                    \
}


//
// XGLI_GS_GPSI_PUT_COLOR
//
// Write (index or rgb) color into the shared memory buffer.
//   Notes:
//     - Not sure why ctx->getDevice()->getPixelMapping() doesn't work
//       without (XglRasterWin*) cast?
//     - Claude is working on eliminating the warning from the 
//       (Xgl_color*) cast.
//
#define XGLI_GS_GPSI_PUT_COLOR(ctx, gpsi_dev, color) {                \
    if (gpsiDevInfo->is24bit) {                                       \
        XGLI_GS_GPSI_PUT_COLOR_RGB(gpsiDevInfo, &(color.rgb))         \
    } else {                                                          \
        Xgl_usgn32  index, color24;                                   \
								      \
        if (gpsiDevInfo->ras_colormap_type == XGL_COLOR_INDEX) {      \
            index = ((XglRasterWin*)(ctx->getDevice()))               \
				    ->getPixelMapping()[color.index]; \
        } else {						      \
            XglCmap*    cmap = ctx->getDevice()->getCmap();	      \
								      \
            cmap->getColorMapper()(cmap, (Xgl_color*)&color, &index); \
            index = ((XglRasterWin*)(ctx->getDevice())) 	      \
				    ->getPixelMapping()[index];       \
        }							      \
								      \
        color24 = index | (index << 8) | (index << 16);               \
        XGLI_GS_GPSI_PUT_COLOR_INDEX(gpsiDevInfo, color24)            \
    }                                                                 \
}

#endif  /* _XGLI_GSUTIL_H */
