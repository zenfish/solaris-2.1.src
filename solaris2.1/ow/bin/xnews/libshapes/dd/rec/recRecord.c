#ident "@(#)recRecord.c	1.10 92/01/28 LIBSHAPES_DD_REC SMI"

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
 * RECRECORD.c - lowest level recording routines for NEWSPLATE
 */

/* if NEWSPLATE isn't defined, this library should be empty */
#ifdef NEWSPLATE 

#include "di/shapes.h"
#include "sh_scr_dev.h"
#include "sh_RAS.h"
#include "sh_TRANS.h"
#include "sh_CURSOR.h"
#include "sh_PATH.h"
#include "sh_PAT.h"
#include "sh_glyph.h"
#include "sh_draw.h"
#include "sh_win_grab.h"
#include "sh_HALFTN.h"
#include "di/fb_render.h"
#include "di/sh_SCR.h"
#include "di/cmap.h"
#include "di/path.h"
#include "di/fb_ctx.h"

#include <sys/types.h>
#include <NeWS/psio.h>

#include "rec_typ.h"

static OBJ_KEY Clip_Key=0;
static OBJ_KEY Half_Key=0;
static short Current_Gray=0;

/* generic gc update. called by all separate recording routine */
#define update_recording_context(outfile)                              \
   {                                                                   \
    if (FB_ctx->CTX_HALFTONE != NULL) {                                \
	if (FB_ctx->CTX_HALFTONE->halftn_key != Half_Key) {            \
	    emit_screen(outfile, FB_ctx->CTX_HALFTONE->w,              \
			FB_ctx->CTX_HALFTONE->h,                       \
			FB_ctx->CTX_HALFTONE->offset,                  \
			FB_ctx->CTX_HALFTONE->threshold);              \
	    Half_Key = FB_ctx->CTX_HALFTONE->halftn_key;               \
	}                                                              \
    }                                                                  \
    if (Current_Gray != FB_col) {                                      \
	Current_Gray = FB_col;                                         \
	emit_gray(outfile,Current_Gray);                               \
    }                                                                  \
   }


/* 
 * init_recording_context
 * called when Set_Raster sets the RAS_RECORD_FILE. it resets all
 * context information so they will have the correct initial values.
 */

init_recording_context()
{
/* this is wrong, it should be the default full raster value. */
Clip_Key= 0;
Half_Key=0;
}


void
sh_rec_fill_shape(ras,attrs,shape)
     RECRASTER ras;
     FBATTR *attrs;
     SHAPE shape;
{
    PSFILE *file;

    file = ras->ras_recfile;
    update_recording_context(file);
    emit_shape(file,shape);
}

void
sh_rec_fill_glyph(ras,attrs,ref,nref,org,dim,opt,interclip)
     RECRASTER  ras;
     FBATTR    *attrs;
FAST GLYPH_REF *ref;
FAST Sgn32      nref;
     POINT_2D  *org;
     POINT_2D  *dim;
     Sgn32      opt;
     SHAPE      interclip;
{
    PSFILE *file;

/* check for completely outside the clipping boundary here... */
    if (interclip == 0) {
/* if the ras_clip_shape is null (glyphs outside ctx clip), record */
/* the raster clip boundary instead */
	interclip = ( ras->ras_clip_shape.SHAPE_SIZE == 0 ) ?
	                      & ras->RAS_CLIP_AREA :
				& ras->ras_clip_shape;
    }
    if (nref <= 0)
      return;

    file = ras->ras_recfile;
    update_recording_context(file);
    if ((ras)->ras_clip_key != Clip_Key) {
	/* need to record the new clip shape */
	emit_clipshape(file,interclip);
	Clip_Key = ras->ras_clip_key;
    }
    while (--nref >= 0) {
	emit_glyph(file, ref);
	ref++;
    }
}


void
sh_rec_vector(ras,pt)
     RECRASTER ras;
     POINT_2D *pt;
{
    SHAPE shp;

    shp = Get_Raster(ras, ras_clip_shape);
    if (Get_Shape(shp, SHAPE_RECT)) {
    	ENTRY pts[4];
    	pts[0] = FB_pen.x;
    	pts[1] = FB_pen.y;
    	pts[2] = pt->x;
    	pts[3] = pt->y;
	if( pts[1] >= shp->SHAPE_YMIN && pts[3] >= shp->SHAPE_YMIN
		&& pts[1] <= shp->SHAPE_YMAX && pts[3] <= shp->SHAPE_YMAX
		&& pts[0] >= shp->SHAPE_XMIN && pts[2] >= shp->SHAPE_XMIN
		&& pts[0] <= shp->SHAPE_XMAX && pts[2] <= shp->SHAPE_XMAX ) {
    			PSFILE *file;
			/* NOT CLIPPED: record it as an vector */
    			file = ras->ras_recfile;
    			update_recording_context(file);
    			emit_vector(file,pts);
			return;
		}
    }
    /* otherwise convert it to a Shape and record as such*/
    (void) sh_fb_L2Ds(ras, pt);
}


imagerecord(raso,rasi,matrix,shape,imagekind,remapping,remap)
     register RECRASTER raso;
     register RASTER rasi;
     float           matrix[6];
     SHAPE           shape;
     int             imagekind;
     short           remapping;
     char            *remap;
{
    PSFILE *file;

    if (Get_Shape(shape,SHAPE_EMPTY))
      return;
    file = raso->ras_recfile;
    update_recording_context(file);
    if (remapping) {
	if (Get_Raster(rasi,RAS_DEPTH) == 1) {
	    emit_transfer(file,31,0,(char *)0);   /* invert only*/
	} else {
	    emit_transfer(file,0,0,remap); /* valid transfer */
	    /* CS_GRAY is 0 */
	}
    } else 
      emit_transfer(file,30,0,(char *)0);   /* identity */

    emit_raster(file,Get_Raster(rasi,RAS_DEPTH),
		     Get_Raster(rasi,RAS_WIDTH),
		     Get_Raster(rasi,RAS_HEIGHT),
		     Get_Raster(rasi,RAS_LINEBYTES),rasi->RAS_DATA);
    if (imagekind == 0)
      emit_image(file,matrix,shape,(unsigned short)0);
    else {
      if (Current_Gray != FB_col) {
	  Current_Gray = FB_col; 
	  emit_gray(file,Current_Gray);
      }
      emit_imagemask(file,matrix,shape,(unsigned short)0);
  }
}


/* I don't think any of the following routines will ever be 
 * called as all of the texturing, patter fill etc. will be handled
 * on the player side.  What we will record is the correct context
 * information and then either Vector, Shape, Glyph, Image or Raster.
 */

void
sh_rec_TXRS(ras,attrs,shape)
     RECRASTER ras;
     FBATTR *attrs;
     SHAPE shape;
{
    PSFILE *file;

    psio_fprintf(psio_stdout,"In unexpected recording routine!\n");
}


void
sh_rec_CPRSs(ras,attrs,shape)
     RECRASTER ras;
     FBATTR *attrs;
     SHAPE shape;
{
    PSFILE *file;

    psio_fprintf(psio_stdout,"In unexpected recording routine!\n");
}

void
sh_rec_TXGL(ras,attrs,ref,nref,org,dim,opt,interclip)
     RECRASTER  ras;
     FBATTR    *attrs;
FAST GLYPH_REF *ref;
FAST Sgn32      nref;
     POINT_2D  *org;
     POINT_2D  *dim;
     Sgn32      opt;
     SHAPE      interclip;
{
    PSFILE *file;

    psio_fprintf(psio_stdout,"In unexpected recording routine!\n");
}

void
sh_rec_OSGL(ras,attrs,ref,nref,org,dim,opt,interclip)
     RECRASTER  ras;
     FBATTR    *attrs;
FAST GLYPH_REF *ref;
FAST Sgn32      nref;
     POINT_2D  *org;
     POINT_2D  *dim;
     Sgn32      opt;
     SHAPE      interclip;
{
    PSFILE *file;

    psio_fprintf(psio_stdout,"In unexpected recording routine!\n");
}

void
sh_rec_STGL(ras,attrs,ref,nref,org,dim,opt,interclip)
     RECRASTER  ras;
     FBATTR    *attrs;
FAST GLYPH_REF *ref;
FAST Sgn32      nref;
     POINT_2D  *org;
     POINT_2D  *dim;
     Sgn32      opt;
     SHAPE      interclip;
{
    PSFILE *file;

    psio_fprintf(psio_stdout,"In unexpected recording routine!\n");
}

void
sh_rec_Dash_Vect(ras,p)
     RECRASTER ras;
     POINT_2D  *p;
{
    PSFILE *file;

    psio_fprintf(psio_stdout,"In unexpected recording routine!\n");
}


#endif /* NEWSPLATE */



