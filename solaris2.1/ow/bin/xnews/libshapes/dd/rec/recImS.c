#ident "@(#)recImS.c	1.6 91/07/08 LIBSHAPES_DD_REC SMI"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */
  

/*
 * Shapes routines for scaling an image for NeWSplate
 */

/* if NEWSPLATE isn't defined, this library has one unused symbol in it */
#ifdef NEWSPLATE

#include <sys/types.h>
#include "shapes.h"
#include "sh_class.h"
#include "sh_fract.h"
#include <palloc/palloc.h>
#include <palloc/memaccount.h>
#include "sh_CURSOR.h"
#include "sh_SHAPE.h"
#include "sh_HALFTN.h"
#include "sh_clrlst.h"
#include "di/fb_ctx.h"
#include "di/trans.h"
#include "cscript/cs_context.h"

typedef PATH_POINT *(*PATH_FUNC)();
typedef void    (*RND_FUNC)();
#include "di/fb_render.h"

#ifdef NEWSHAPE
#include <math.h>
#undef Draw_B2D
#define Draw_B2D Draw_F2D
#undef frround
#define frround(x) rint(x)
#endif /* NEWSHAPE */

#ifdef	DEBUG
#include <stdio.h>
extern	Unsgn8	sh_dbg;
#define	FAST	
#else	/* DEBUG */
#define	FAST	register
#endif	/* DEBUG */

static char *remap = (char *)0;
static Unsgn16 remapsize = 0;

short
imageremap(rasi, raso, mapi, mapo, imagekind, transfers)
    register RASTER rasi,
                raso;
    COLORLIST  *mapi,
               *mapo;
    int         imagekind;
    TRANSFERS	transfers;
{
    extern Sgn32 sh_shapes_family;
    int         cnt;
    Unsgn32     temp;
    int         remapping = 0;

    if (rasi->RAS_DEPTH == 1 && raso->RAS_DEPTH == 1) {
	/* 1 bit images are inverted when read in */
	remapping = 1;
	if (transfers)
	    if (transfers->gray[0] > transfers->gray[255])
		remapping = (remapping ? 0 : 1);
	if (imagekind == -1)
		remapping = (remapping ? 0 :1);
    } else if (transfers) { 
	/* for recording, remapping only occurs if there is a transfer,
	 * since the image is recorded in its full 8 bits - and rendered
	 * in the player.
	 * Do I need to think about the images colormap? AR
	 * or is this NeWS but not PostScript?
	 * Some of the logic here is warped, because I may add color tables
 	 * back in.
 	 */
	if (remapsize < mapi->length) {	/* make remap table long enough */
	    if (remap) {
		MA_destroy(sh_shapes_family, 1,
			   mapi->length * sizeof(char));
		pfree(remap);
	    }
	    remapsize = mapi->length;
	    remap = (char *)
		palloc(NULL, remapsize * sizeof(char));
	    MA_create(sh_shapes_family, 1, remapsize * sizeof(char));
	}
	if (rasi->RAS_DEPTH == 8 && raso->RAS_DEPTH == 1) {
	    for (cnt = mapi->length; --cnt >= 0;) { /* took out mapi checking */
		remap[cnt] =  transfers->gray[cnt];
	    }
	    remapping = 1;
	} else if (rasi->RAS_DEPTH == 32) {
	    /*
	     * full color: remapping only gets used if theres a transfer
	     * function
	     */
	    remapping = transfers != 0;
	}
    }
    return(remapping);
}


/* depth is 8 */
remap_data(rasi, newmap)
    register RASTER rasi;
	     char *newmap;
{
	int cnt;

	for( cnt=(Get_Raster(rasi,RAS_HEIGHT)*Get_Raster(rasi,RAS_LINEBYTES));
	     --cnt >=0;) {
		rasi->RAS_DATA[cnt] = remap[rasi->RAS_DATA[cnt]];
	}
}			


static TRANSFORM transcvi, transboth, transtemp;
static CONTEXT temp_ctx;
static RASTER temp_raster;
static SHAPE temp_shape;

/* sh_rec_Image_Raster - Image_Raster() macro called by 'imagecanvas' and
 *							 bitmap font scaler.
 */

RASTER
sh_rec_Image_Raster(raso, rasi, ctx, odepth, gctransform, cvtransform,
		   mapi, mapo, imagekind, transfers, fillRaster,
		   red_inverse, green_inverse, blue_inverse, gray_inverse)
    RASTER      rasi;
    RASTER      raso;
    register CONTEXT ctx;
    TRANSFORM   gctransform,
                cvtransform;
    COLORLIST  *mapi,
               *mapo;
    int         imagekind;
    fract	transfers[];
    int		fillRaster;
    Unsgn32     *red_inverse,
                *green_inverse,
                *blue_inverse,
                *gray_inverse;
{
    short       remapping = 0;
    PATH        path;
    POINT_2D    p1,
                p2,
                p3,
                p4;

   COORD_2D	cp;

    Lock_Cursor;
    if (transcvi == 0) {
	transcvi = Create_Transform(TRANS_FLT | TRANS_2D, 0);
	transboth = Create_Transform(TRANS_FLT | TRANS_2D, 0);
	transtemp = Create_Transform(TRANS_FLT | TRANS_2D, 0);
	temp_raster = Create_Raster(RAS_TYPE_MEMORY, 0);
	/* The raster must have some dimensions and depth */
	Set_Raster(temp_raster, RAS_DIM, Coord_2D(&cp, 1, 1));
	Set_Raster(temp_raster, RAS_DEPTH, 1);
	temp_ctx = Create_Context(CTX_GENERIC, temp_raster);
	temp_shape = Create_Shape(SHAPE_GENERIC, 0);
	assert(transcvi && transboth && transtemp
		&& temp_raster && temp_ctx && temp_shape);
    }
    if (gctransform == 0) {
	Unlock_Cursor;
        return 0;
    }
    Invert_Transform(transtemp, gctransform);
    Mul_Transform(transboth, transtemp, cvtransform);	/* output->input */

    Invert_Transform(transtemp, cvtransform);
    Mul_Transform(transcvi, transtemp, gctransform);	/* input->output */


    /*
     * Take the points that are the corners of rasi, and transform them into
     * raso coordinates.  Get the path and translate it by raso's origin, and
     * intersect that with raso's clip path. The resulting shape comprises the
     * bits that will be hit.
     */

    /* Set up a temporary context and path. */

    Set_Context(temp_ctx, CTX_VIEW_TRANSFORM, transcvi);

    Clear_Path(Get_Context(temp_ctx, CTX_PATH), PATH_RESET);
    path = Get_Context(temp_ctx, CTX_PATH);

    /* Transform the points and get the path */

    Point_I2D(&p1, 0, 0);
    Point_I2D(&p2, rasi->RAS_DIM.x, 0);
    Point_I2D(&p3, rasi->RAS_DIM.x, rasi->RAS_DIM.y);
    Point_I2D(&p4, 0, rasi->RAS_DIM.y);
    Point_Transform(transcvi, &p1);
    Point_Transform(transcvi, &p2);
    Point_Transform(transcvi, &p3);
    Point_Transform(transcvi, &p4);
    Identity_Transform(transtemp);
    Draw_B2D(temp_ctx, PT_MOVE, frround(p1.x), frround(p1.y));
    Draw_B2D(temp_ctx, PT_LINE, frround(p2.x), frround(p2.y));
    Draw_B2D(temp_ctx, PT_LINE, frround(p3.x), frround(p3.y));
    Draw_B2D(temp_ctx, PT_LINE, frround(p4.x), frround(p4.y));
    Close(temp_ctx);
    Path_Shape(temp_shape, path, temp_ctx->CTX_AREA_STYLE);
    Clear_Path(path, PATH_RESET);
    if (Get_Shape(temp_shape, SHAPE_EMPTY)) {
	    Unlock_Cursor;
	    return 0;
    }
    if ( (raso->RAS_TYPE == RAS_RECORD) && (raso->RAS_DEPTH == 1))
     {
     register float matrix[6];
     static MTX_FLT *data;

	if (!Clip_Raster(raso,ctx ? ctx: temp_ctx)) {
		Unlock_Cursor;
		return 0;
	}
	Translate_Shape(temp_shape,
		Get_Raster(raso, RAS_XORG), Get_Raster(raso, RAS_YORG));
	Intersect_Shape(temp_shape, &(raso->ras_clip_shape), temp_shape);
	/* use transform for device->image... seems backward, but isn't */
	data = (MTX_FLT *) Get_Transform (transboth, trans_data);
	matrix[0]= (*data)[0][0];
	matrix[1]= (*data)[0][1];
	matrix[2]= (*data)[1][0];
	matrix[3]= (*data)[1][1];	
	matrix[4]= (*data)[3][0];	
	matrix[5]= (*data)[3][1];	
	remapping = imageremap(rasi,raso,mapi,mapo,imagekind,transfers);
	if (rasi->RAS_DEPTH == 8) {
	/* Do the transfer whether or not the image is rotated 4/16/91 */
	/* do the transfer here if unrotated 8 bit image - to use      */
	/* optimized code in the player.                               */
        /*		&& ( (matrix[1] == 0) && (matrix[2] == 0))) {  */
		if ( remapping ) {
	 	    remap_data(rasi,remap);
		    remapping = 0;
		}	
	}
	/* need the ctx colors set for imagemask */
        FB_col = Get_Col_Index(&(ctx->CTX_COLOR));
        FB_ctx = ctx;
	imagerecord(raso,rasi,matrix,temp_shape,imagekind,remapping,remap);
    }
    Unlock_Cursor;
    return raso;
}

#endif /* NEWSPLATE */
