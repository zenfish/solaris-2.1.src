/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)TransPtList.cc	1.7	92/10/23 SMI"

#include "xgli/Transform.h"
#include "xgli/SysState.h"


/****
 *
 * Transforms a list of point list, either in-place or to a different
 * point list.  If point list's data type does not match the transform's
 * data type, the transformation will take place in single-precision
 * floating-point arithmetic.  If a non-unity w component results from
 * the transformation and the destination point type has no storage for
 * the w component, the other components will be scaled by 1/w.
 *
 * This function assumes that the spatial data always has an offset of
 * 0 (zero) from the beginning of the point structure.
 *
 ****/
void XglTransform::pointList (const Xgl_pt_list*  src_pt_list, 
			      void*		  dest_pts)
{
    TRACE("XglTransform::pointList");

    if (sysState->getErrorDetection()) 
        if (!src_pt_list || !src_pt_list->pts.f3d || !dest_pts) {
	    XGLI_DI_ERROR(sysState, "di-139", XGL_TRANS, NULL, NULL);
	    return;
	}


    // Switch on point type
    //
    switch (src_pt_list->pt_type) {

	case XGL_PT_I2D:
	    pointListI2d (src_pt_list, dest_pts, sizeof(Xgl_pt_i2d));
	    break;

	case XGL_PT_COLOR_I2D:
	    pointListI2d (src_pt_list, dest_pts, sizeof(Xgl_pt_color_i2d));
	    break;

	case XGL_PT_FLAG_I2D:
	    pointListI2d (src_pt_list, dest_pts, sizeof(Xgl_pt_flag_i2d));
	    break;

	case XGL_PT_I2H:
	    pointListI2h (src_pt_list, dest_pts, sizeof(Xgl_pt_i2h));
	    break;

	case XGL_PT_F2D:
	    pointListF2d (src_pt_list, dest_pts, sizeof(Xgl_pt_f2d));
	    break;

	case XGL_PT_COLOR_F2D:
	    pointListF2d (src_pt_list, dest_pts, sizeof(Xgl_pt_color_f2d));
	    break;

	case XGL_PT_FLAG_F2D:
	    pointListF2d (src_pt_list, dest_pts, sizeof(Xgl_pt_flag_f2d));
	    break;

	case XGL_PT_F2H:
	    pointListF2h (src_pt_list, dest_pts, sizeof(Xgl_pt_f2h));
	    break;

	case XGL_PT_F3D:
	    pointListF3d (src_pt_list, dest_pts, sizeof(Xgl_pt_f3d));
	    break;

	case XGL_PT_COLOR_F3D:
	    pointListF3d (src_pt_list, dest_pts, sizeof(Xgl_pt_color_f3d));
	    break;

	case XGL_PT_NORMAL_F3D:
	    pointListF3d (src_pt_list, dest_pts, sizeof(Xgl_pt_normal_f3d));
	    break;

	case XGL_PT_COLOR_NORMAL_F3D:
	    pointListF3d (src_pt_list, dest_pts, 
			  sizeof(Xgl_pt_color_normal_f3d));
	    break;

	case XGL_PT_FLAG_F3D:
	    pointListF3d (src_pt_list, dest_pts, sizeof(Xgl_pt_flag_f3d));
	    break;

	case XGL_PT_COLOR_FLAG_F3D:
	    pointListF3d (src_pt_list, dest_pts, sizeof(Xgl_pt_color_flag_f3d));
	    break;

	case XGL_PT_NORMAL_FLAG_F3D:
	    pointListF3d (src_pt_list, dest_pts, 
			  sizeof(Xgl_pt_normal_flag_f3d));
	    break;

	case XGL_PT_COLOR_NORMAL_FLAG_F3D:
	    pointListF3d (src_pt_list, dest_pts, 
			  sizeof(Xgl_pt_color_normal_flag_f3d));
	    break;

	case XGL_PT_F3H:
	    pointListF3h (src_pt_list, dest_pts, sizeof(Xgl_pt_f3h));
	    break;

	case XGL_PT_DATA_F3D:
	    pointListF3d (src_pt_list, dest_pts, sizeof(Xgl_pt_data_f3d));
	    break;

	case XGL_PT_COLOR_DATA_F3D:
	    pointListF3d (src_pt_list, dest_pts, sizeof(Xgl_pt_color_data_f3d));
	    break;

	case XGL_PT_NORMAL_DATA_F3D:
	    pointListF3d (src_pt_list, dest_pts, 
			  sizeof(Xgl_pt_normal_data_f3d));
	    break;

	case XGL_PT_COLOR_NORMAL_DATA_F3D:
	    pointListF3d (src_pt_list, dest_pts, 
			  sizeof(Xgl_pt_color_normal_data_f3d));
	    break;

	case XGL_PT_FLAG_DATA_F3D:
	    pointListF3d (src_pt_list, dest_pts, sizeof(Xgl_pt_flag_data_f3d));
	    break;

	case XGL_PT_COLOR_FLAG_DATA_F3D:
	    pointListF3d (src_pt_list, dest_pts, 
			  sizeof(Xgl_pt_color_flag_data_f3d));
	    break;

	case XGL_PT_NORMAL_FLAG_DATA_F3D:
	    pointListF3d (src_pt_list, dest_pts, 
			  sizeof(Xgl_pt_normal_flag_data_f3d));
	    break;

	case XGL_PT_COLOR_NORMAL_FLAG_DATA_F3D:
	    pointListF3d (src_pt_list, dest_pts, 
			  sizeof(Xgl_pt_color_normal_flag_data_f3d));
	    break;

	case XGL_PT_D2D:
	    pointListD2d (src_pt_list, dest_pts, sizeof(Xgl_pt_d2d));
	    break;

	case XGL_PT_COLOR_D2D:
	    pointListD2d (src_pt_list, dest_pts, sizeof(Xgl_pt_color_d2d));
	    break;

	case XGL_PT_FLAG_D2D:
	    pointListD2d (src_pt_list, dest_pts, sizeof(Xgl_pt_flag_d2d));
	    break;

	case XGL_PT_D2H:
	    pointListD2h (src_pt_list, dest_pts, sizeof(Xgl_pt_d2h));
	    break;

	case XGL_PT_D3D:
	    pointListD3d (src_pt_list, dest_pts, sizeof(Xgl_pt_d3d));
	    break;

	case XGL_PT_COLOR_D3D:
	    pointListD3d (src_pt_list, dest_pts, sizeof(Xgl_pt_color_d3d));
	    break;

	case XGL_PT_NORMAL_D3D:
	    pointListD3d (src_pt_list, dest_pts, sizeof(Xgl_pt_normal_d3d));
	    break;

	case XGL_PT_COLOR_NORMAL_D3D:
	    pointListD3d (src_pt_list, dest_pts, 
			  sizeof(Xgl_pt_color_normal_d3d));
	    break;

	case XGL_PT_FLAG_D3D:
	    pointListD3d (src_pt_list, dest_pts, sizeof(Xgl_pt_flag_d3d));
	    break;

	case XGL_PT_COLOR_FLAG_D3D:
	    pointListD3d (src_pt_list, dest_pts, sizeof(Xgl_pt_color_flag_d3d));
	    break;

	case XGL_PT_NORMAL_FLAG_D3D:
	    pointListD3d (src_pt_list, dest_pts, 
			  sizeof(Xgl_pt_normal_flag_d3d));
	    break;

	case XGL_PT_COLOR_NORMAL_FLAG_D3D:
	    pointListD3d (src_pt_list, dest_pts, 
			  sizeof(Xgl_pt_color_normal_flag_d3d));
	    break;

	case XGL_PT_D3H:
	    pointListD3h (src_pt_list, dest_pts, sizeof(Xgl_pt_d3h));
	    break;

	case XGL_PT_DATA_D3D:
	    pointListD3d (src_pt_list, dest_pts, sizeof(Xgl_pt_data_d3d));
	    break;

	case XGL_PT_COLOR_DATA_D3D:
	    pointListD3d (src_pt_list, dest_pts, sizeof(Xgl_pt_color_data_d3d));
	    break;

	case XGL_PT_NORMAL_DATA_D3D:
	    pointListD3d (src_pt_list, dest_pts, 
			  sizeof(Xgl_pt_normal_data_d3d));
	    break;

	case XGL_PT_COLOR_NORMAL_DATA_D3D:
	    pointListD3d (src_pt_list, dest_pts, 
			  sizeof(Xgl_pt_color_normal_data_d3d));
	    break;

	case XGL_PT_FLAG_DATA_D3D:
	    pointListD3d (src_pt_list, dest_pts, sizeof(Xgl_pt_flag_data_d3d));
	    break;

	case XGL_PT_COLOR_FLAG_DATA_D3D:
	    pointListD3d (src_pt_list, dest_pts, 
			  sizeof(Xgl_pt_color_flag_data_d3d));
	    break;

	case XGL_PT_NORMAL_FLAG_DATA_D3D:
	    pointListD3d (src_pt_list, dest_pts, 
			  sizeof(Xgl_pt_normal_flag_data_d3d));
	    break;

	case XGL_PT_COLOR_NORMAL_FLAG_DATA_D3D:
	    pointListD3d (src_pt_list, dest_pts, 
			  sizeof(Xgl_pt_color_normal_flag_data_d3d));
	    break;

	default:
	    XGLI_DI_ERROR(sysState, "di-218", XGL_TRANS, NULL, NULL);
	    break;
    }
}


void XglTransform::pointListI2d(const Xgl_pt_list*  src_pt_list,
				      void*	    dest_pts,
				const Xgl_usgn32    size)
{
    TRACE("XglTransform::pointListI2d");

    if (dimension == XGL_TRANS_2D) {
        if (dataType == XGL_DATA_INT) {
	    register  Xgl_usgn32		j;
	    register  Xgl_pt_i2d*		src_pt_i2d;
	    register  Xgl_pt_i2d*		dst_pt_i2d;
	    register  const Xgli_matrix_i3x3	*m;
	    register  Xgl_sgn32			ix, iy;

	    src_pt_i2d = src_pt_list->pts.i2d;
	    dst_pt_i2d = (Xgl_pt_i2d*) dest_pts;
	    m = (const Xgli_matrix_i3x3 *) getMatrixInt();
	    j = src_pt_list->num_pts;

	    if (memberRecord & XGL_TRANS_GROUP_IDENTITY) {
		if (dst_pt_i2d != src_pt_i2d) {
		    while (j--) {
			dst_pt_i2d->x = src_pt_i2d->x;
			dst_pt_i2d->y = src_pt_i2d->y;
			XGLI_INCR(src_pt_i2d, Xgl_pt_i2d*, size);
			XGLI_INCR(dst_pt_i2d, Xgl_pt_i2d*, size);
		    }
		}
	    }
	    else if (memberRecord & XGL_TRANS_GROUP_SCALE) {
		while (j--) {
		    dst_pt_i2d->x = src_pt_i2d->x * (*m)[0][0];
		    dst_pt_i2d->y = src_pt_i2d->y * (*m)[1][1];
		    XGLI_INCR(src_pt_i2d, Xgl_pt_i2d*, size);
		    XGLI_INCR(dst_pt_i2d, Xgl_pt_i2d*, size);
		}
	    }
	    else if (memberRecord & XGL_TRANS_GROUP_TRANSLATION) {
		while (j--) {
		    dst_pt_i2d->x = src_pt_i2d->x + (*m)[2][0];
		    dst_pt_i2d->y = src_pt_i2d->y + (*m)[2][1];
		    XGLI_INCR(src_pt_i2d, Xgl_pt_i2d*, size);
		    XGLI_INCR(dst_pt_i2d, Xgl_pt_i2d*, size);
		}
	    }
	    else if (memberRecord & XGL_TRANS_GROUP_WINDOW) {
		while (j--) {
		    dst_pt_i2d->x = src_pt_i2d->x * (*m)[0][0] + (*m)[2][0];
		    dst_pt_i2d->y = src_pt_i2d->y * (*m)[1][1] + (*m)[2][1];
		    XGLI_INCR(src_pt_i2d, Xgl_pt_i2d*, size);
		    XGLI_INCR(dst_pt_i2d, Xgl_pt_i2d*, size);
		}
	    }
	    else if (memberRecord & XGL_TRANS_GROUP_AFFINE) {
		while (j--) {
		    ix = src_pt_i2d->x;
		    iy = src_pt_i2d->y;
		    dst_pt_i2d->x = ix * (*m)[0][0] + 
				    iy * (*m)[1][0] + (*m)[2][0];
		    dst_pt_i2d->y = ix * (*m)[0][1] + 
				    iy * (*m)[1][1] + (*m)[2][1];
		    XGLI_INCR(src_pt_i2d, Xgl_pt_i2d*, size);
		    XGLI_INCR(dst_pt_i2d, Xgl_pt_i2d*, size);
		}
	    }
	    else {
		register  Xgl_sgn32  iw;
		while (j--) {
		    ix = src_pt_i2d->x;
		    iy = src_pt_i2d->y;
		    dst_pt_i2d->x = ix * (*m)[0][0] + 
				    iy * (*m)[1][0] + (*m)[2][0];
		    dst_pt_i2d->y = ix * (*m)[0][1] + 
				    iy * (*m)[1][1] + (*m)[2][1];
		    iw = ix * (*m)[0][2] + iy * (*m)[1][2] + (*m)[2][2];
		    dst_pt_i2d->x /= iw;
		    dst_pt_i2d->y /= iw;
		    XGLI_INCR(src_pt_i2d, Xgl_pt_i2d*, size);
		    XGLI_INCR(dst_pt_i2d, Xgl_pt_i2d*, size);
		}
	    }
	}
	else {
	    register  Xgl_usgn32		j;
	    register  Xgl_pt_i2d*		src_pt_i2d;
	    register  Xgl_pt_i2d*		dst_pt_i2d;
	    register  double			fx, fy;
	    register  const Xgli_matrix_d3x3	*m;

	    src_pt_i2d = src_pt_list->pts.i2d;
	    dst_pt_i2d = (Xgl_pt_i2d*) dest_pts;
	    m = (const Xgli_matrix_d3x3 *) getMatrixDouble();
	    j = src_pt_list->num_pts;

	    if (memberRecord & XGL_TRANS_GROUP_IDENTITY) {
		if (dst_pt_i2d != src_pt_i2d) {
		    while (j--) {
			dst_pt_i2d->x = src_pt_i2d->x;
			dst_pt_i2d->y = src_pt_i2d->y;
			XGLI_INCR(src_pt_i2d, Xgl_pt_i2d*, size);
			XGLI_INCR(dst_pt_i2d, Xgl_pt_i2d*, size);
		    }
		}
	    }
	    else if (memberRecord & XGL_TRANS_GROUP_SCALE) {
		while (j--) {
		    dst_pt_i2d->x = (Xgl_sgn32) 
			((double) (src_pt_i2d->x) * (*m)[0][0]);
		    dst_pt_i2d->y = (Xgl_sgn32) 
			((double) (src_pt_i2d->y) * (*m)[1][1]);
		    XGLI_INCR(src_pt_i2d, Xgl_pt_i2d*, size);
		    XGLI_INCR(dst_pt_i2d, Xgl_pt_i2d*, size);
		}
	    }
	    else if (memberRecord & XGL_TRANS_GROUP_TRANSLATION) {
		while (j--) {
		    dst_pt_i2d->x = (Xgl_sgn32)
			((double) (src_pt_i2d->x) + (*m)[2][0]);
		    dst_pt_i2d->y = (Xgl_sgn32)
			((double) (src_pt_i2d->y) + (*m)[2][1]);
		    XGLI_INCR(src_pt_i2d, Xgl_pt_i2d*, size);
		    XGLI_INCR(dst_pt_i2d, Xgl_pt_i2d*, size);
		}
	    }
	    else if (memberRecord & XGL_TRANS_GROUP_WINDOW) {
		while (j--) {
		    dst_pt_i2d->x = (Xgl_sgn32)
			((double) (src_pt_i2d->x) * (*m)[0][0] + (*m)[2][0]);
		    dst_pt_i2d->y = (Xgl_sgn32)
			((double) (src_pt_i2d->y) * (*m)[1][1] + (*m)[2][1]);
		    XGLI_INCR(src_pt_i2d, Xgl_pt_i2d*, size);
		    XGLI_INCR(dst_pt_i2d, Xgl_pt_i2d*, size);
		}
	    }
	    else if (memberRecord & XGL_TRANS_GROUP_AFFINE) {
		while (j--) {
		    fx = (double) src_pt_i2d->x;
		    fy = (double) src_pt_i2d->y;
		    dst_pt_i2d->x = (Xgl_sgn32) (fx * (*m)[0][0] + 
				     fy * (*m)[1][0] + (*m)[2][0]);
		    dst_pt_i2d->y = (Xgl_sgn32) (fx * (*m)[0][1] + 
				     fy * (*m)[1][1] + (*m)[2][1]);
		    XGLI_INCR(src_pt_i2d, Xgl_pt_i2d*, size);
		    XGLI_INCR(dst_pt_i2d, Xgl_pt_i2d*, size);
		}
	    }
	    else {
		register  double  fw;
		while (j--) {
		    fx = (double) src_pt_i2d->x;
		    fy = (double) src_pt_i2d->y;
		    dst_pt_i2d->x = (Xgl_sgn32) (fx * (*m)[0][0] + 
				     fy * (*m)[1][0] + (*m)[2][0]);
		    dst_pt_i2d->y = (Xgl_sgn32) (fx * (*m)[0][1] + 
				     fy * (*m)[1][1] + (*m)[2][1]);
		    fw = fx * (*m)[0][2] + fy * (*m)[1][2] + (*m)[2][2];
		    dst_pt_i2d->x /= fw;
		    dst_pt_i2d->y /= fw;
		    XGLI_INCR(src_pt_i2d, Xgl_pt_i2d*, size);
		    XGLI_INCR(dst_pt_i2d, Xgl_pt_i2d*, size);
		}
	    }
	}
    }
    else {
        XGLI_DI_ERROR(sysState, "di-121", XGL_TRANS, NULL, NULL);
    }
}


void XglTransform::pointListI2h(const Xgl_pt_list*  src_pt_list,
				      void*	    dest_pts,
				const Xgl_usgn32    size)
{
    TRACE("XglTransform::pointListI2h");

    if (dimension == XGL_TRANS_2D) {
        if (dataType == XGL_DATA_INT) {
	    register  Xgl_usgn32		j;
	    register  Xgl_pt_i2h*		src_pt_i2h;
	    register  Xgl_pt_i2h*		dst_pt_i2h;
	    register  const Xgli_matrix_i3x3	*m;
	    register  Xgl_sgn32			ix, iy;

	    src_pt_i2h = src_pt_list->pts.i2h;
	    dst_pt_i2h = (Xgl_pt_i2h*) dest_pts;
	    m = (const Xgli_matrix_i3x3 *) getMatrixInt();
	    j = src_pt_list->num_pts;

	    if (memberRecord & XGL_TRANS_GROUP_IDENTITY) {
		if (dst_pt_i2h != src_pt_i2h) {
		    while (j--) {
			dst_pt_i2h->x = src_pt_i2h->x;
			dst_pt_i2h->y = src_pt_i2h->y;
			dst_pt_i2h->w = src_pt_i2h->w;
			XGLI_INCR(src_pt_i2h, Xgl_pt_i2h*, size);
			XGLI_INCR(dst_pt_i2h, Xgl_pt_i2h*, size);
		    }
		}
	    }
	    else if (memberRecord & XGL_TRANS_GROUP_SCALE) {
		while (j--) {
		    dst_pt_i2h->x = src_pt_i2h->x * (*m)[0][0];
		    dst_pt_i2h->y = src_pt_i2h->y * (*m)[1][1];
		    dst_pt_i2h->w = src_pt_i2h->w;
		    XGLI_INCR(src_pt_i2h, Xgl_pt_i2h*, size);
		    XGLI_INCR(dst_pt_i2h, Xgl_pt_i2h*, size);
		}
	    }
	    else if (memberRecord & XGL_TRANS_GROUP_TRANSLATION) {
		register  Xgl_sgn32  iw;
		while (j--) {
		    iw = src_pt_i2h->w;
		    dst_pt_i2h->x = src_pt_i2h->x + iw * (*m)[2][0];
		    dst_pt_i2h->y = src_pt_i2h->y + iw * (*m)[2][1];
		    dst_pt_i2h->w = src_pt_i2h->w;
		    XGLI_INCR(src_pt_i2h, Xgl_pt_i2h*, size);
		    XGLI_INCR(dst_pt_i2h, Xgl_pt_i2h*, size);
		}
	    }
	    else if (memberRecord & XGL_TRANS_GROUP_WINDOW) {
		register  Xgl_sgn32  iw;
		while (j--) {
		    iw = src_pt_i2h->w;
		    dst_pt_i2h->x = src_pt_i2h->x * (*m)[0][0]
					+ iw * (*m)[2][0];
		    dst_pt_i2h->y = src_pt_i2h->y * (*m)[1][1]
					+ iw * (*m)[2][1];
		    dst_pt_i2h->w = src_pt_i2h->w;
		    XGLI_INCR(src_pt_i2h, Xgl_pt_i2h*, size);
		    XGLI_INCR(dst_pt_i2h, Xgl_pt_i2h*, size);
		}
	    }
	    else if (memberRecord & XGL_TRANS_GROUP_AFFINE) {
		register  Xgl_sgn32  iw;
		while (j--) {
		    ix = src_pt_i2h->x;
		    iy = src_pt_i2h->y;
		    iw = src_pt_i2h->w;
		    dst_pt_i2h->x = ix * (*m)[0][0] + 
				    iy * (*m)[1][0] + iw * (*m)[2][0];
		    dst_pt_i2h->y = ix * (*m)[0][1] + 
				    iy * (*m)[1][1] + iw * (*m)[2][1];
		    dst_pt_i2h->w = src_pt_i2h->w;
		    XGLI_INCR(src_pt_i2h, Xgl_pt_i2h*, size);
		    XGLI_INCR(dst_pt_i2h, Xgl_pt_i2h*, size);
		}
	    }
	    else {
		register  Xgl_sgn32  iw;
		while (j--) {
		    ix = src_pt_i2h->x;
		    iy = src_pt_i2h->y;
		    iw = src_pt_i2h->w;
		    dst_pt_i2h->x = ix * (*m)[0][0] + 
				    iy * (*m)[1][0] + iw * (*m)[2][0];
		    dst_pt_i2h->y = ix * (*m)[0][1] + 
				    iy * (*m)[1][1] + iw * (*m)[2][1];
		    dst_pt_i2h->w = ix * (*m)[0][2] + 
				    iy * (*m)[1][2] + iw * (*m)[2][2];
		    XGLI_INCR(src_pt_i2h, Xgl_pt_i2h*, size);
		    XGLI_INCR(dst_pt_i2h, Xgl_pt_i2h*, size);
		}
	    }
	}
	else {
	    register  Xgl_usgn32		j;
	    register  Xgl_pt_i2h*		src_pt_i2h;
	    register  Xgl_pt_i2h*		dst_pt_i2h;
	    register  double			fx, fy;
	    register  const Xgli_matrix_d3x3	*m;

	    src_pt_i2h = src_pt_list->pts.i2h;
	    dst_pt_i2h = (Xgl_pt_i2h*) dest_pts;
	    m = (const Xgli_matrix_d3x3 *) getMatrixDouble();
	    j = src_pt_list->num_pts;

	    if (memberRecord & XGL_TRANS_GROUP_IDENTITY) {
		if (dst_pt_i2h != src_pt_i2h) {
		    while (j--) {
			dst_pt_i2h->x = src_pt_i2h->x;
			dst_pt_i2h->y = src_pt_i2h->y;
			dst_pt_i2h->w = src_pt_i2h->w;
			XGLI_INCR(src_pt_i2h, Xgl_pt_i2h*, size);
			XGLI_INCR(dst_pt_i2h, Xgl_pt_i2h*, size);
		    }
		}
	    }
	    else if (memberRecord & XGL_TRANS_GROUP_SCALE) {
		while (j--) {
		    dst_pt_i2h->x = (Xgl_sgn32) 
			((double) (src_pt_i2h->x) * (*m)[0][0]);
		    dst_pt_i2h->y = (Xgl_sgn32) 
			((double) (src_pt_i2h->y) * (*m)[1][1]);
		    dst_pt_i2h->w = src_pt_i2h->w;
		    XGLI_INCR(src_pt_i2h, Xgl_pt_i2h*, size);
		    XGLI_INCR(dst_pt_i2h, Xgl_pt_i2h*, size);
		}
	    }
	    else if (memberRecord & XGL_TRANS_GROUP_TRANSLATION) {
		register  double  fw;
		while (j--) {
		    fw = (double) src_pt_i2h->w;
		    dst_pt_i2h->x = (Xgl_sgn32)
			((double) (src_pt_i2h->x) + fw * (*m)[2][0]);
		    dst_pt_i2h->y = (Xgl_sgn32)
			((double) (src_pt_i2h->y) + fw * (*m)[2][1]);
		    dst_pt_i2h->w = (src_pt_i2h++)->w;
		    XGLI_INCR(src_pt_i2h, Xgl_pt_i2h*, size);
		    XGLI_INCR(dst_pt_i2h, Xgl_pt_i2h*, size);
		}
	    }
	    else if (memberRecord & XGL_TRANS_GROUP_WINDOW) {
		register  double  fw;
		while (j--) {
		    fw = (double) src_pt_i2h->w;
		    dst_pt_i2h->x = (Xgl_sgn32)
			((double) (src_pt_i2h->x) * (*m)[0][0] 
					+ fw * (*m)[2][0]);
		    dst_pt_i2h->y = (Xgl_sgn32)
			((double) (src_pt_i2h->y) * (*m)[1][1]
					+ fw * (*m)[2][1]);
		    dst_pt_i2h->w = src_pt_i2h->w;
		    XGLI_INCR(src_pt_i2h, Xgl_pt_i2h*, size);
		    XGLI_INCR(dst_pt_i2h, Xgl_pt_i2h*, size);
		}
	    }
	    else if (memberRecord & XGL_TRANS_GROUP_AFFINE) {
		register  double  fw;
		while (j--) {
		    fx = (double) src_pt_i2h->x;
		    fy = (double) src_pt_i2h->y;
		    fw = (double) src_pt_i2h->w;
		    dst_pt_i2h->x = (Xgl_sgn32) (fx * (*m)[0][0] + 
				    fy * (*m)[1][0] + fw * (*m)[2][0]);
		    dst_pt_i2h->y = (Xgl_sgn32) (fx * (*m)[0][1] + 
				    fy * (*m)[1][1] + fw * (*m)[2][1]);
		    dst_pt_i2h->w = src_pt_i2h->w;
		    XGLI_INCR(src_pt_i2h, Xgl_pt_i2h*, size);
		    XGLI_INCR(dst_pt_i2h, Xgl_pt_i2h*, size);
		}
	    }
	    else {
		register  double  fw;
		while (j--) {
		    fx = (double) src_pt_i2h->x;
		    fy = (double) src_pt_i2h->y;
		    fw = (double) src_pt_i2h->w;
		    dst_pt_i2h->x = (Xgl_sgn32) (fx * (*m)[0][0] + 
				    fy * (*m)[1][0] + fw * (*m)[2][0]);
		    dst_pt_i2h->y = (Xgl_sgn32) (fx * (*m)[0][1] + 
				    fy * (*m)[1][1] + fw * (*m)[2][1]);
		    dst_pt_i2h->w = (Xgl_sgn32) (fx * (*m)[0][2] + 
				    fy * (*m)[1][2] + fw * (*m)[2][2]);
		    XGLI_INCR(src_pt_i2h, Xgl_pt_i2h*, size);
		    XGLI_INCR(dst_pt_i2h, Xgl_pt_i2h*, size);
		}
	    }
	}
    }
    else {
        XGLI_DI_ERROR(sysState, "di-121", XGL_TRANS, NULL, NULL);
    }
}


void XglTransform::pointListF2d(const Xgl_pt_list*  src_pt_list,
				      void*	    dest_pts,
				const Xgl_usgn32    size)
{
    TRACE("XglTransform::pointListF2d");

    if (dimension == XGL_TRANS_2D) {
	register  Xgl_usgn32			j;
	register  Xgl_pt_f2d*	  		src_pt_f2d;
	register  Xgl_pt_f2d*	  		dst_pt_f2d;
	register  const Xgli_matrix_f3x3	*m;
	register  float				fx, fy;

	src_pt_f2d = src_pt_list->pts.f2d;
	dst_pt_f2d = (Xgl_pt_f2d*) dest_pts;
	m = (const Xgli_matrix_f3x3 *) getMatrixFloat();
	j = src_pt_list->num_pts;

	if (memberRecord & XGL_TRANS_GROUP_IDENTITY) {
	    if (dst_pt_f2d != src_pt_f2d) {
		while (j--) {
		    dst_pt_f2d->x = src_pt_f2d->x;
		    dst_pt_f2d->y = src_pt_f2d->y;
		    XGLI_INCR(src_pt_f2d, Xgl_pt_f2d*, size);
		    XGLI_INCR(dst_pt_f2d, Xgl_pt_f2d*, size);
		}
	    }
	}
	else if (memberRecord & XGL_TRANS_GROUP_SCALE) {
	    while (j--) {
		dst_pt_f2d->x = src_pt_f2d->x * (*m)[0][0];
		dst_pt_f2d->y = src_pt_f2d->y * (*m)[1][1];
		XGLI_INCR(src_pt_f2d, Xgl_pt_f2d*, size);
		XGLI_INCR(dst_pt_f2d, Xgl_pt_f2d*, size);
	    }
	}
	else if (memberRecord & XGL_TRANS_GROUP_TRANSLATION) {
	    while (j--) {
		dst_pt_f2d->x = src_pt_f2d->x + (*m)[2][0];
		dst_pt_f2d->y = src_pt_f2d->y + (*m)[2][1];
		XGLI_INCR(src_pt_f2d, Xgl_pt_f2d*, size);
		XGLI_INCR(dst_pt_f2d, Xgl_pt_f2d*, size);
	    }
	}
	else if (memberRecord & XGL_TRANS_GROUP_WINDOW) {
	    while (j--) {
		dst_pt_f2d->x = src_pt_f2d->x * (*m)[0][0] + (*m)[2][0];
		dst_pt_f2d->y = src_pt_f2d->y * (*m)[1][1] + (*m)[2][1];
		XGLI_INCR(src_pt_f2d, Xgl_pt_f2d*, size);
		XGLI_INCR(dst_pt_f2d, Xgl_pt_f2d*, size);
	    }
	}
	else if (memberRecord & XGL_TRANS_GROUP_AFFINE) {
	    while (j--) {
		fx = src_pt_f2d->x;
		fy = src_pt_f2d->y;
		dst_pt_f2d->x = fx * (*m)[0][0] + fy * (*m)[1][0] + (*m)[2][0];
		dst_pt_f2d->y = fx * (*m)[0][1] + fy * (*m)[1][1] + (*m)[2][1];
		XGLI_INCR(src_pt_f2d, Xgl_pt_f2d*, size);
		XGLI_INCR(dst_pt_f2d, Xgl_pt_f2d*, size);
	    }
	}
	else {
	    register  float  fw;
	    while (j--) {
		fx = src_pt_f2d->x;
		fy = src_pt_f2d->y;
		dst_pt_f2d->x = fx * (*m)[0][0] + fy * (*m)[1][0] + (*m)[2][0];
		dst_pt_f2d->y = fx * (*m)[0][1] + fy * (*m)[1][1] + (*m)[2][1];
		fw = fx * (*m)[0][2] + fy * (*m)[1][2] + (*m)[2][2];
		dst_pt_f2d->x /= fw;
		dst_pt_f2d->y /= fw;
		XGLI_INCR(src_pt_f2d, Xgl_pt_f2d*, size);
		XGLI_INCR(dst_pt_f2d, Xgl_pt_f2d*, size);
	    }
	}
    }
    else {
        XGLI_DI_ERROR(sysState, "di-121", XGL_TRANS, NULL, NULL);
    }
}


void XglTransform::pointListF2h(const Xgl_pt_list*  src_pt_list,
				      void*	    dest_pts,
				const Xgl_usgn32    size)
{
    TRACE("XglTransform::pointListF2h");

    if (dimension == XGL_TRANS_2D) {
	register  Xgl_usgn32			j;
	register  Xgl_pt_f2h*			src_pt_f2h;
	register  Xgl_pt_f2h*			dst_pt_f2h;
	register  const Xgli_matrix_f3x3	*m;
	register  float				fx, fy;

	src_pt_f2h = src_pt_list->pts.f2h;
	dst_pt_f2h = (Xgl_pt_f2h*) dest_pts;
	m = (const Xgli_matrix_f3x3 *) getMatrixFloat();
	j = src_pt_list->num_pts;

	if (memberRecord & XGL_TRANS_GROUP_IDENTITY) {
	    if (dst_pt_f2h != src_pt_f2h) {
		while (j--) {
		    dst_pt_f2h->x = src_pt_f2h->x;
		    dst_pt_f2h->y = src_pt_f2h->y;
		    dst_pt_f2h->w = src_pt_f2h->w;
		    XGLI_INCR(src_pt_f2h, Xgl_pt_f2h*, size);
		    XGLI_INCR(dst_pt_f2h, Xgl_pt_f2h*, size);
		}
	    }
	}
	else if (memberRecord & XGL_TRANS_GROUP_SCALE) {
	    while (j--) {
		dst_pt_f2h->x = src_pt_f2h->x * (*m)[0][0];
		dst_pt_f2h->y = src_pt_f2h->y * (*m)[1][1];
		dst_pt_f2h->w = src_pt_f2h->w;
		XGLI_INCR(src_pt_f2h, Xgl_pt_f2h*, size);
		XGLI_INCR(dst_pt_f2h, Xgl_pt_f2h*, size);
	    }
	}
	else if (memberRecord & XGL_TRANS_GROUP_TRANSLATION) {
	    register  float  fw;
	    while (j--) {
		fw = src_pt_f2h->w;
		dst_pt_f2h->x = src_pt_f2h->x + fw * (*m)[2][0];
		dst_pt_f2h->y = src_pt_f2h->y + fw * (*m)[2][1];
		dst_pt_f2h->w = src_pt_f2h->w;
		XGLI_INCR(src_pt_f2h, Xgl_pt_f2h*, size);
		XGLI_INCR(dst_pt_f2h, Xgl_pt_f2h*, size);
	    }
	}
	else if (memberRecord & XGL_TRANS_GROUP_WINDOW) {
	    register  float  fw;
	    while (j--) {
		fw = src_pt_f2h->w;
		dst_pt_f2h->x = src_pt_f2h->x * (*m)[0][0] + fw * (*m)[2][0];
		dst_pt_f2h->y = src_pt_f2h->y * (*m)[1][1] + fw * (*m)[2][1];
		dst_pt_f2h->w = src_pt_f2h->w;
		XGLI_INCR(src_pt_f2h, Xgl_pt_f2h*, size);
		XGLI_INCR(dst_pt_f2h, Xgl_pt_f2h*, size);
	    }
	}
	else if (memberRecord & XGL_TRANS_GROUP_AFFINE) {
	    register  float  fw;
	    while (j--) {
		fx = src_pt_f2h->x;
		fy = src_pt_f2h->y;
		fw = src_pt_f2h->w;
		dst_pt_f2h->x = fx * (*m)[0][0] + 
				fy * (*m)[1][0] + fw * (*m)[2][0];
		dst_pt_f2h->y = fx * (*m)[0][1] + 
				fy * (*m)[1][1] + fw * (*m)[2][1];
		dst_pt_f2h->w = src_pt_f2h->w;
		XGLI_INCR(src_pt_f2h, Xgl_pt_f2h*, size);
		XGLI_INCR(dst_pt_f2h, Xgl_pt_f2h*, size);
	    }
	}
	else {
	    register  float  fw;
	    while (j--) {
		fx = src_pt_f2h->x;
		fy = src_pt_f2h->y;
		fw = src_pt_f2h->w;
		dst_pt_f2h->x = fx * (*m)[0][0] + 
				fy * (*m)[1][0] + fw * (*m)[2][0];
		dst_pt_f2h->y = fx * (*m)[0][1] + 
				fy * (*m)[1][1] + fw * (*m)[2][1];
		dst_pt_f2h->w = fx * (*m)[0][2] + 
				fy * (*m)[1][2] + fw * (*m)[2][2];
		XGLI_INCR(src_pt_f2h, Xgl_pt_f2h*, size);
		XGLI_INCR(dst_pt_f2h, Xgl_pt_f2h*, size);
	    }
	}
    }
    else {
        XGLI_DI_ERROR(sysState, "di-121", XGL_TRANS, NULL, NULL);
    }
}


void XglTransform::pointListF3d(const Xgl_pt_list*  src_pt_list,
				      void*	    dest_pts,
				const Xgl_usgn32    size)
{
    TRACE("XglTransform::pointListF3d");

    if (dimension == XGL_TRANS_3D) {
	register  Xgl_usgn32			j;
	register  Xgl_pt_f3d*			src_pt_f3d;
	register  Xgl_pt_f3d*			dst_pt_f3d;
	register  const Xgli_matrix_f4x4	*m;
	register  float				fx, fy, fz;

	src_pt_f3d = src_pt_list->pts.f3d;
	dst_pt_f3d = (Xgl_pt_f3d*) dest_pts;
	m = (const Xgli_matrix_f4x4 *) getMatrixFloat();
	j = src_pt_list->num_pts;

	if (memberRecord & XGL_TRANS_GROUP_IDENTITY) {
	    if (dst_pt_f3d != src_pt_f3d) {
		while (j--) {
		    dst_pt_f3d->x = src_pt_f3d->x;
		    dst_pt_f3d->y = src_pt_f3d->y;
		    dst_pt_f3d->z = src_pt_f3d->z;
		    XGLI_INCR(src_pt_f3d, Xgl_pt_f3d*, size);
		    XGLI_INCR(dst_pt_f3d, Xgl_pt_f3d*, size);
		}
	    }
	}
	else if (memberRecord & XGL_TRANS_GROUP_SCALE) {
	    while (j--) {
		dst_pt_f3d->x = src_pt_f3d->x * (*m)[0][0];
		dst_pt_f3d->y = src_pt_f3d->y * (*m)[1][1];
		dst_pt_f3d->z = src_pt_f3d->z * (*m)[2][2];
		XGLI_INCR(src_pt_f3d, Xgl_pt_f3d*, size);
		XGLI_INCR(dst_pt_f3d, Xgl_pt_f3d*, size);
	    }
	}
	else if (memberRecord & XGL_TRANS_GROUP_TRANSLATION) {
	    while (j--) {
		dst_pt_f3d->x = src_pt_f3d->x + (*m)[3][0];
		dst_pt_f3d->y = src_pt_f3d->y + (*m)[3][1];
		dst_pt_f3d->z = src_pt_f3d->z + (*m)[3][2];
		XGLI_INCR(src_pt_f3d, Xgl_pt_f3d*, size);
		XGLI_INCR(dst_pt_f3d, Xgl_pt_f3d*, size);
	    }
	}
	else if (memberRecord & XGL_TRANS_GROUP_WINDOW) {
	    while (j--) {
		dst_pt_f3d->x = src_pt_f3d->x * (*m)[0][0] + (*m)[3][0];
		dst_pt_f3d->y = src_pt_f3d->y * (*m)[1][1] + (*m)[3][1];
		dst_pt_f3d->z = src_pt_f3d->z * (*m)[2][2] + (*m)[3][2];
		XGLI_INCR(src_pt_f3d, Xgl_pt_f3d*, size);
		XGLI_INCR(dst_pt_f3d, Xgl_pt_f3d*, size);
	    }
	}
	else if (memberRecord & XGL_TRANS_GROUP_AFFINE) {
	    while (j--) {
		fx = src_pt_f3d->x;
		fy = src_pt_f3d->y;
		fz = src_pt_f3d->z;
		dst_pt_f3d->x = fx * (*m)[0][0] + fy * (*m)[1][0] + 
				fz * (*m)[2][0] + (*m)[3][0];
		dst_pt_f3d->y = fx * (*m)[0][1] + fy * (*m)[1][1] + 
				fz * (*m)[2][1] + (*m)[3][1];
		dst_pt_f3d->z = fx * (*m)[0][2] + fy * (*m)[1][2] +
				fz * (*m)[2][2] + (*m)[3][2];
		XGLI_INCR(src_pt_f3d, Xgl_pt_f3d*, size);
		XGLI_INCR(dst_pt_f3d, Xgl_pt_f3d*, size);
	    }
	}
	else {
	    register  float  fw;
	    while (j--) {
		fx = src_pt_f3d->x;
		fy = src_pt_f3d->y;
		fz = src_pt_f3d->z;
		dst_pt_f3d->x = fx * (*m)[0][0] + fy * (*m)[1][0] + 
				fz * (*m)[2][0] + (*m)[3][0];
		dst_pt_f3d->y = fx * (*m)[0][1] + fy * (*m)[1][1] + 
				fz * (*m)[2][1] + (*m)[3][1];
		dst_pt_f3d->z = fx * (*m)[0][2] + fy * (*m)[1][2] +
				fz * (*m)[2][2] + (*m)[3][2];
		fw = fx * (*m)[0][3] + fy * (*m)[1][3] + 
		     fz * (*m)[2][3] + (*m)[3][3];
		dst_pt_f3d->x /= fw;
		dst_pt_f3d->y /= fw;
		dst_pt_f3d->z /= fw;
		XGLI_INCR(src_pt_f3d, Xgl_pt_f3d*, size);
		XGLI_INCR(dst_pt_f3d, Xgl_pt_f3d*, size);
	    }
	}
    }
    else {
        XGLI_DI_ERROR(sysState, "di-121", XGL_TRANS, NULL, NULL);
    }
}


void XglTransform::pointListF3h(const Xgl_pt_list*  src_pt_list,
				      void*	    dest_pts,
				const Xgl_usgn32    size)
{
    TRACE("XglTransform::pointListF3h");

    if (dimension == XGL_TRANS_3D) {
	register  Xgl_usgn32			j;
	register  Xgl_pt_f3h*			src_pt_f3h;
	register  Xgl_pt_f3h*			dst_pt_f3h;
	register  const Xgli_matrix_f4x4	*m;
	register  float				fx, fy, fz;

	src_pt_f3h = src_pt_list->pts.f3h;
	dst_pt_f3h = (Xgl_pt_f3h*) dest_pts;
	m = (const Xgli_matrix_f4x4 *) getMatrixFloat();
	j = src_pt_list->num_pts;

	if (memberRecord & XGL_TRANS_GROUP_IDENTITY) {
	    if (dst_pt_f3h != src_pt_f3h) {
		while (j--) {
		    dst_pt_f3h->x = src_pt_f3h->x;
		    dst_pt_f3h->y = src_pt_f3h->y;
		    dst_pt_f3h->z = src_pt_f3h->z;
		    dst_pt_f3h->w = src_pt_f3h->w;
		    XGLI_INCR(src_pt_f3h, Xgl_pt_f3h*, size);
		    XGLI_INCR(dst_pt_f3h, Xgl_pt_f3h*, size);
		}
	    }
	}
	else if (memberRecord & XGL_TRANS_GROUP_SCALE) {
	    while (j--) {
		dst_pt_f3h->x = src_pt_f3h->x * (*m)[0][0];
		dst_pt_f3h->y = src_pt_f3h->y * (*m)[1][1];
		dst_pt_f3h->z = src_pt_f3h->z * (*m)[2][2];
		dst_pt_f3h->w = src_pt_f3h->w;
		XGLI_INCR(src_pt_f3h, Xgl_pt_f3h*, size);
		XGLI_INCR(dst_pt_f3h, Xgl_pt_f3h*, size);
	    }
	}
	else if (memberRecord & XGL_TRANS_GROUP_TRANSLATION) {
	    register  float  fw;
	    while (j--) {
		fw = src_pt_f3h->w;
		dst_pt_f3h->x = src_pt_f3h->x + fw * (*m)[3][0];
		dst_pt_f3h->y = src_pt_f3h->y + fw * (*m)[3][1];
		dst_pt_f3h->z = src_pt_f3h->z + fw * (*m)[3][2];
		dst_pt_f3h->w = src_pt_f3h->w;
		XGLI_INCR(src_pt_f3h, Xgl_pt_f3h*, size);
		XGLI_INCR(dst_pt_f3h, Xgl_pt_f3h*, size);
	    }
	}
	else if (memberRecord & XGL_TRANS_GROUP_WINDOW) {
	    register  float  fw;
	    while (j--) {
		fw = src_pt_f3h->w;
		dst_pt_f3h->x = src_pt_f3h->x * (*m)[0][0] + fw * (*m)[3][0];
		dst_pt_f3h->y = src_pt_f3h->y * (*m)[1][1] + fw * (*m)[3][1];
		dst_pt_f3h->z = src_pt_f3h->z * (*m)[2][2] + fw * (*m)[3][2];
		dst_pt_f3h->w = (src_pt_f3h++)->w;
		XGLI_INCR(src_pt_f3h, Xgl_pt_f3h*, size);
		XGLI_INCR(dst_pt_f3h, Xgl_pt_f3h*, size);
	    }
	}
	else if (memberRecord & XGL_TRANS_GROUP_AFFINE) {
	    register  float  fw;
	    while (j--) {
		fx = src_pt_f3h->x;
		fy = src_pt_f3h->y;
		fz = src_pt_f3h->z;
		fw = src_pt_f3h->w;
		dst_pt_f3h->x = fx * (*m)[0][0] + fy * (*m)[1][0] + 
				fz * (*m)[2][0] + fw * (*m)[3][0];
		dst_pt_f3h->y = fx * (*m)[0][1] + fy * (*m)[1][1] + 
				fz * (*m)[2][1] + fw * (*m)[3][1];
		dst_pt_f3h->z = fx * (*m)[0][2] + fy * (*m)[1][2] + 
				fz * (*m)[2][2] + fw * (*m)[3][2];
		dst_pt_f3h->w = src_pt_f3h->w;
		XGLI_INCR(src_pt_f3h, Xgl_pt_f3h*, size);
		XGLI_INCR(dst_pt_f3h, Xgl_pt_f3h*, size);
	    }
	}
	else {
	    register  float  fw;
	    while (j--) {
		fx = src_pt_f3h->x;
		fy = src_pt_f3h->y;
		fz = src_pt_f3h->z;
		fw = src_pt_f3h->w;
		dst_pt_f3h->x = fx * (*m)[0][0] + fy * (*m)[1][0] + 
				fz * (*m)[2][0] + fw * (*m)[3][0];
		dst_pt_f3h->y = fx * (*m)[0][1] + fy * (*m)[1][1] + 
				fz * (*m)[2][1] + fw * (*m)[3][1];
		dst_pt_f3h->z = fx * (*m)[0][2] + fy * (*m)[1][2] + 
				fz * (*m)[2][2] + fw * (*m)[3][2];
		dst_pt_f3h->w = fx * (*m)[0][3] + fy * (*m)[1][3] +
				fz * (*m)[2][3] + fw * (*m)[3][3];
		XGLI_INCR(src_pt_f3h, Xgl_pt_f3h*, size);
		XGLI_INCR(dst_pt_f3h, Xgl_pt_f3h*, size);
	    }
	}
    }
    else {
        XGLI_DI_ERROR(sysState, "di-121", XGL_TRANS, NULL, NULL);
    }
}


void XglTransform::pointListD2d(const Xgl_pt_list*  src_pt_list,
				      void*	    dest_pts,
				const Xgl_usgn32    size)
{
    TRACE("XglTransform::pointListD2d");

    if (dimension == XGL_TRANS_2D) {
	register  Xgl_usgn32			j;
	register  Xgl_pt_d2d*	  		src_pt_d2d;
	register  Xgl_pt_d2d*	  		dst_pt_d2d;
	register  const Xgli_matrix_d3x3	*m;
	register  double			fx, fy;

	src_pt_d2d = src_pt_list->pts.d2d;
	dst_pt_d2d = (Xgl_pt_d2d*) dest_pts;
	m = (const Xgli_matrix_d3x3 *) getMatrixDouble();
	j = src_pt_list->num_pts;

	if (memberRecord & XGL_TRANS_GROUP_IDENTITY) {
	    if (dst_pt_d2d != src_pt_d2d) {
		while (j--) {
		    dst_pt_d2d->x = src_pt_d2d->x;
		    dst_pt_d2d->y = src_pt_d2d->y;
		    XGLI_INCR(src_pt_d2d, Xgl_pt_d2d*, size);
		    XGLI_INCR(dst_pt_d2d, Xgl_pt_d2d*, size);
		}
	    }
	}
	else if (memberRecord & XGL_TRANS_GROUP_SCALE) {
	    while (j--) {
		dst_pt_d2d->x = src_pt_d2d->x * (*m)[0][0];
		dst_pt_d2d->y = src_pt_d2d->y * (*m)[1][1];
		XGLI_INCR(src_pt_d2d, Xgl_pt_d2d*, size);
		XGLI_INCR(dst_pt_d2d, Xgl_pt_d2d*, size);
	    }
	}
	else if (memberRecord & XGL_TRANS_GROUP_TRANSLATION) {
	    while (j--) {
		dst_pt_d2d->x = src_pt_d2d->x + (*m)[2][0];
		dst_pt_d2d->y = src_pt_d2d->y + (*m)[2][1];
		XGLI_INCR(src_pt_d2d, Xgl_pt_d2d*, size);
		XGLI_INCR(dst_pt_d2d, Xgl_pt_d2d*, size);
	    }
	}
	else if (memberRecord & XGL_TRANS_GROUP_WINDOW) {
	    while (j--) {
		dst_pt_d2d->x = src_pt_d2d->x * (*m)[0][0] + (*m)[2][0];
		dst_pt_d2d->y = src_pt_d2d->y * (*m)[1][1] + (*m)[2][1];
		XGLI_INCR(src_pt_d2d, Xgl_pt_d2d*, size);
		XGLI_INCR(dst_pt_d2d, Xgl_pt_d2d*, size);
	    }
	}
	else if (memberRecord & XGL_TRANS_GROUP_AFFINE) {
	    while (j--) {
		fx = src_pt_d2d->x;
		fy = src_pt_d2d->y;
		dst_pt_d2d->x = fx * (*m)[0][0] + fy * (*m)[1][0] + (*m)[2][0];
		dst_pt_d2d->y = fx * (*m)[0][1] + fy * (*m)[1][1] + (*m)[2][1];
		XGLI_INCR(src_pt_d2d, Xgl_pt_d2d*, size);
		XGLI_INCR(dst_pt_d2d, Xgl_pt_d2d*, size);
	    }
	}
	else {
	    register  double  fw;
	    while (j--) {
		fx = src_pt_d2d->x;
		fy = src_pt_d2d->y;
		dst_pt_d2d->x = fx * (*m)[0][0] + fy * (*m)[1][0] + (*m)[2][0];
		dst_pt_d2d->y = fx * (*m)[0][1] + fy * (*m)[1][1] + (*m)[2][1];
		fw = fx * (*m)[0][2] + fy * (*m)[1][2] + (*m)[2][2];
		dst_pt_d2d->x /= fw;
		dst_pt_d2d->y /= fw;
		XGLI_INCR(src_pt_d2d, Xgl_pt_d2d*, size);
		XGLI_INCR(dst_pt_d2d, Xgl_pt_d2d*, size);
	    }
	}
    }
    else {
        XGLI_DI_ERROR(sysState, "di-121", XGL_TRANS, NULL, NULL);
    }
}


void XglTransform::pointListD2h(const Xgl_pt_list*  src_pt_list,
				      void*	    dest_pts,
				const Xgl_usgn32    size)
{
    TRACE("XglTransform::pointListD2h");

    if (dimension == XGL_TRANS_2D) {
	register  Xgl_usgn32			j;
	register  Xgl_pt_d2h*			src_pt_d2h;
	register  Xgl_pt_d2h*			dst_pt_d2h;
	register  const Xgli_matrix_d3x3	*m;
	register  double			fx, fy;

	src_pt_d2h = src_pt_list->pts.d2h;
	dst_pt_d2h = (Xgl_pt_d2h*) dest_pts;
	m = (const Xgli_matrix_d3x3 *) getMatrixDouble();
	j = src_pt_list->num_pts;

	if (memberRecord & XGL_TRANS_GROUP_IDENTITY) {
	    if (dst_pt_d2h != src_pt_d2h) {
		while (j--) {
		    dst_pt_d2h->x = src_pt_d2h->x;
		    dst_pt_d2h->y = src_pt_d2h->y;
		    dst_pt_d2h->w = src_pt_d2h->w;
		    XGLI_INCR(src_pt_d2h, Xgl_pt_d2h*, size);
		    XGLI_INCR(dst_pt_d2h, Xgl_pt_d2h*, size);
		}
	    }
	}
	else if (memberRecord & XGL_TRANS_GROUP_SCALE) {
	    while (j--) {
		dst_pt_d2h->x = src_pt_d2h->x * (*m)[0][0];
		dst_pt_d2h->y = src_pt_d2h->y * (*m)[1][1];
		dst_pt_d2h->w = src_pt_d2h->w;
		XGLI_INCR(src_pt_d2h, Xgl_pt_d2h*, size);
		XGLI_INCR(dst_pt_d2h, Xgl_pt_d2h*, size);
	    }
	}
	else if (memberRecord & XGL_TRANS_GROUP_TRANSLATION) {
	    register  double  fw;
	    while (j--) {
		fw = src_pt_d2h->w;
		dst_pt_d2h->x = src_pt_d2h->x + fw * (*m)[2][0];
		dst_pt_d2h->y = src_pt_d2h->y + fw * (*m)[2][1];
		dst_pt_d2h->w = src_pt_d2h->w;
		XGLI_INCR(src_pt_d2h, Xgl_pt_d2h*, size);
		XGLI_INCR(dst_pt_d2h, Xgl_pt_d2h*, size);
	    }
	}
	else if (memberRecord & XGL_TRANS_GROUP_WINDOW) {
	    register  double  fw;
	    while (j--) {
		fw = src_pt_d2h->w;
		dst_pt_d2h->x = src_pt_d2h->x * (*m)[0][0] + fw * (*m)[2][0];
		dst_pt_d2h->y = src_pt_d2h->y * (*m)[1][1] + fw * (*m)[2][1];
		dst_pt_d2h->w = src_pt_d2h->w;
		XGLI_INCR(src_pt_d2h, Xgl_pt_d2h*, size);
		XGLI_INCR(dst_pt_d2h, Xgl_pt_d2h*, size);
	    }
	}
	else if (memberRecord & XGL_TRANS_GROUP_AFFINE) {
	    register  double  fw;
	    while (j--) {
		fx = src_pt_d2h->x;
		fy = src_pt_d2h->y;
		fw = src_pt_d2h->w;
		dst_pt_d2h->x = fx * (*m)[0][0] + 
				fy * (*m)[1][0] + fw * (*m)[2][0];
		dst_pt_d2h->y = fx * (*m)[0][1] + 
				fy * (*m)[1][1] + fw * (*m)[2][1];
		dst_pt_d2h->w = src_pt_d2h->w;
		XGLI_INCR(src_pt_d2h, Xgl_pt_d2h*, size);
		XGLI_INCR(dst_pt_d2h, Xgl_pt_d2h*, size);
	    }
	}
	else {
	    register  double  fw;
	    while (j--) {
		fx = src_pt_d2h->x;
		fy = src_pt_d2h->y;
		fw = src_pt_d2h->w;
		dst_pt_d2h->x = fx * (*m)[0][0] + 
				fy * (*m)[1][0] + fw * (*m)[2][0];
		dst_pt_d2h->y = fx * (*m)[0][1] + 
				fy * (*m)[1][1] + fw * (*m)[2][1];
		dst_pt_d2h->w = fx * (*m)[0][2] + 
				fy * (*m)[1][2] + fw * (*m)[2][2];
		XGLI_INCR(src_pt_d2h, Xgl_pt_d2h*, size);
		XGLI_INCR(dst_pt_d2h, Xgl_pt_d2h*, size);
	    }
	}
    }
    else {
        XGLI_DI_ERROR(sysState, "di-121", XGL_TRANS, NULL, NULL);
    }
}


void XglTransform::pointListD3d(const Xgl_pt_list*  src_pt_list,
				      void*	    dest_pts,
				const Xgl_usgn32    size)
{
    TRACE("XglTransform::pointListD3d");

    if (dimension == XGL_TRANS_3D) {
	register  Xgl_usgn32			j;
	register  Xgl_pt_d3d*			src_pt_d3d;
	register  Xgl_pt_d3d*			dst_pt_d3d;
	register  const Xgli_matrix_d4x4	*m;
	register  double			fx, fy, fz;

	src_pt_d3d = src_pt_list->pts.d3d;
	dst_pt_d3d = (Xgl_pt_d3d*) dest_pts;
	m = (const Xgli_matrix_d4x4 *) getMatrixDouble();
	j = src_pt_list->num_pts;

	if (memberRecord & XGL_TRANS_GROUP_IDENTITY) {
	    if (dst_pt_d3d != src_pt_d3d) {
		while (j--) {
		    dst_pt_d3d->x = src_pt_d3d->x;
		    dst_pt_d3d->y = src_pt_d3d->y;
		    dst_pt_d3d->z = src_pt_d3d->z;
		    XGLI_INCR(src_pt_d3d, Xgl_pt_d3d*, size);
		    XGLI_INCR(dst_pt_d3d, Xgl_pt_d3d*, size);
		}
	    }
	}
	else if (memberRecord & XGL_TRANS_GROUP_SCALE) {
	    while (j--) {
		dst_pt_d3d->x = src_pt_d3d->x * (*m)[0][0];
		dst_pt_d3d->y = src_pt_d3d->y * (*m)[1][1];
		dst_pt_d3d->z = src_pt_d3d->z * (*m)[2][2];
		XGLI_INCR(src_pt_d3d, Xgl_pt_d3d*, size);
		XGLI_INCR(dst_pt_d3d, Xgl_pt_d3d*, size);
	    }
	}
	else if (memberRecord & XGL_TRANS_GROUP_TRANSLATION) {
	    while (j--) {
		dst_pt_d3d->x = src_pt_d3d->x + (*m)[3][0];
		dst_pt_d3d->y = src_pt_d3d->y + (*m)[3][1];
		dst_pt_d3d->z = src_pt_d3d->z + (*m)[3][2];
		XGLI_INCR(src_pt_d3d, Xgl_pt_d3d*, size);
		XGLI_INCR(dst_pt_d3d, Xgl_pt_d3d*, size);
	    }
	}
	else if (memberRecord & XGL_TRANS_GROUP_WINDOW) {
	    while (j--) {
		dst_pt_d3d->x = src_pt_d3d->x * (*m)[0][0] + (*m)[3][0];
		dst_pt_d3d->y = src_pt_d3d->y * (*m)[1][1] + (*m)[3][1];
		dst_pt_d3d->z = src_pt_d3d->z * (*m)[2][2] + (*m)[3][2];
		XGLI_INCR(src_pt_d3d, Xgl_pt_d3d*, size);
		XGLI_INCR(dst_pt_d3d, Xgl_pt_d3d*, size);
	    }
	}
	else if (memberRecord & XGL_TRANS_GROUP_AFFINE) {
	    while (j--) {
		fx = src_pt_d3d->x;
		fy = src_pt_d3d->y;
		fz = src_pt_d3d->z;
		dst_pt_d3d->x = fx * (*m)[0][0] + fy * (*m)[1][0] + 
				fz * (*m)[2][0] + (*m)[3][0];
		dst_pt_d3d->y = fx * (*m)[0][1] + fy * (*m)[1][1] + 
				fz * (*m)[2][1] + (*m)[3][1];
		dst_pt_d3d->z = fx * (*m)[0][2] + fy * (*m)[1][2] +
				fz * (*m)[2][2] + (*m)[3][2];
		XGLI_INCR(src_pt_d3d, Xgl_pt_d3d*, size);
		XGLI_INCR(dst_pt_d3d, Xgl_pt_d3d*, size);
	    }
	}
	else {
	    register  double  fw;
	    while (j--) {
		fx = src_pt_d3d->x;
		fy = src_pt_d3d->y;
		fz = src_pt_d3d->z;
		dst_pt_d3d->x = fx * (*m)[0][0] + fy * (*m)[1][0] + 
				fz * (*m)[2][0] + (*m)[3][0];
		dst_pt_d3d->y = fx * (*m)[0][1] + fy * (*m)[1][1] + 
				fz * (*m)[2][1] + (*m)[3][1];
		dst_pt_d3d->z = fx * (*m)[0][2] + fy * (*m)[1][2] +
				fz * (*m)[2][2] + (*m)[3][2];
		fw = fx * (*m)[0][3] + fy * (*m)[1][3] + 
		     fz * (*m)[2][3] + (*m)[3][3];
		dst_pt_d3d->x /= fw;
		dst_pt_d3d->y /= fw;
		dst_pt_d3d->z /= fw;
		XGLI_INCR(src_pt_d3d, Xgl_pt_d3d*, size);
		XGLI_INCR(dst_pt_d3d, Xgl_pt_d3d*, size);
	    }
	}
    }
    else {
        XGLI_DI_ERROR(sysState, "di-121", XGL_TRANS, NULL, NULL);
    }
}


void XglTransform::pointListD3h(const Xgl_pt_list*  src_pt_list,
				      void*	    dest_pts,
				const Xgl_usgn32    size)
{
    TRACE("XglTransform::pointListD3h");

    if (dimension == XGL_TRANS_3D) {
	register  Xgl_usgn32			j;
	register  Xgl_pt_d3h*			src_pt_d3h;
	register  Xgl_pt_d3h*			dst_pt_d3h;
	register  const Xgli_matrix_d4x4	*m;
	register  double			fx, fy, fz;

	src_pt_d3h = src_pt_list->pts.d3h;
	dst_pt_d3h = (Xgl_pt_d3h*) dest_pts;
	m = (const Xgli_matrix_d4x4 *) getMatrixDouble();
	j = src_pt_list->num_pts;

	if (memberRecord & XGL_TRANS_GROUP_IDENTITY) {
	    if (dst_pt_d3h != src_pt_d3h) {
		while (j--) {
		    dst_pt_d3h->x = src_pt_d3h->x;
		    dst_pt_d3h->y = src_pt_d3h->y;
		    dst_pt_d3h->z = src_pt_d3h->z;
		    dst_pt_d3h->w = src_pt_d3h->w;
		    XGLI_INCR(src_pt_d3h, Xgl_pt_d3h*, size);
		    XGLI_INCR(dst_pt_d3h, Xgl_pt_d3h*, size);
		}
	    }
	}
	else if (memberRecord & XGL_TRANS_GROUP_SCALE) {
	    while (j--) {
		dst_pt_d3h->x = src_pt_d3h->x * (*m)[0][0];
		dst_pt_d3h->y = src_pt_d3h->y * (*m)[1][1];
		dst_pt_d3h->z = src_pt_d3h->z * (*m)[2][2];
		dst_pt_d3h->w = src_pt_d3h->w;
		XGLI_INCR(src_pt_d3h, Xgl_pt_d3h*, size);
		XGLI_INCR(dst_pt_d3h, Xgl_pt_d3h*, size);
	    }
	}
	else if (memberRecord & XGL_TRANS_GROUP_TRANSLATION) {
	    register  double  fw;
	    while (j--) {
		fw = src_pt_d3h->w;
		dst_pt_d3h->x = src_pt_d3h->x + fw * (*m)[3][0];
		dst_pt_d3h->y = src_pt_d3h->y + fw * (*m)[3][1];
		dst_pt_d3h->z = src_pt_d3h->z + fw * (*m)[3][2];
		dst_pt_d3h->w = src_pt_d3h->w;
		XGLI_INCR(src_pt_d3h, Xgl_pt_d3h*, size);
		XGLI_INCR(dst_pt_d3h, Xgl_pt_d3h*, size);
	    }
	}
	else if (memberRecord & XGL_TRANS_GROUP_WINDOW) {
	    register  double  fw;
	    while (j--) {
		fw = src_pt_d3h->w;
		dst_pt_d3h->x = src_pt_d3h->x * (*m)[0][0] + fw * (*m)[3][0];
		dst_pt_d3h->y = src_pt_d3h->y * (*m)[1][1] + fw * (*m)[3][1];
		dst_pt_d3h->z = src_pt_d3h->z * (*m)[2][2] + fw * (*m)[3][2];
		dst_pt_d3h->w = (src_pt_d3h++)->w;
		XGLI_INCR(src_pt_d3h, Xgl_pt_d3h*, size);
		XGLI_INCR(dst_pt_d3h, Xgl_pt_d3h*, size);
	    }
	}
	else if (memberRecord & XGL_TRANS_GROUP_AFFINE) {
	    register  double  fw;
	    while (j--) {
		fx = src_pt_d3h->x;
		fy = src_pt_d3h->y;
		fz = src_pt_d3h->z;
		fw = src_pt_d3h->w;
		dst_pt_d3h->x = fx * (*m)[0][0] + fy * (*m)[1][0] + 
				fz * (*m)[2][0] + fw * (*m)[3][0];
		dst_pt_d3h->y = fx * (*m)[0][1] + fy * (*m)[1][1] + 
				fz * (*m)[2][1] + fw * (*m)[3][1];
		dst_pt_d3h->z = fx * (*m)[0][2] + fy * (*m)[1][2] + 
				fz * (*m)[2][2] + fw * (*m)[3][2];
		dst_pt_d3h->w = src_pt_d3h->w;
		XGLI_INCR(src_pt_d3h, Xgl_pt_d3h*, size);
		XGLI_INCR(dst_pt_d3h, Xgl_pt_d3h*, size);
	    }
	}
	else {
	    register  double  fw;
	    while (j--) {
		fx = src_pt_d3h->x;
		fy = src_pt_d3h->y;
		fz = src_pt_d3h->z;
		fw = src_pt_d3h->w;
		dst_pt_d3h->x = fx * (*m)[0][0] + fy * (*m)[1][0] + 
				fz * (*m)[2][0] + fw * (*m)[3][0];
		dst_pt_d3h->y = fx * (*m)[0][1] + fy * (*m)[1][1] + 
				fz * (*m)[2][1] + fw * (*m)[3][1];
		dst_pt_d3h->z = fx * (*m)[0][2] + fy * (*m)[1][2] + 
				fz * (*m)[2][2] + fw * (*m)[3][2];
		dst_pt_d3h->w = fx * (*m)[0][3] + fy * (*m)[1][3] +
				fz * (*m)[2][3] + fw * (*m)[3][3];
		XGLI_INCR(src_pt_d3h, Xgl_pt_d3h*, size);
		XGLI_INCR(dst_pt_d3h, Xgl_pt_d3h*, size);
	    }
	}
    }
    else {
        XGLI_DI_ERROR(sysState, "di-121", XGL_TRANS, NULL, NULL);
    }
}


