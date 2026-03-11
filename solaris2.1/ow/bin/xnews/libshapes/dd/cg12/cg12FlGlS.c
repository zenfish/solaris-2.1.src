#ident "@(#)cg12FlGlS.c	1.12 91/11/15 SHAPES/CG12 SMI"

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
  


/****
 *
 *	@@@@@  @@@  @     @@@@@  @    @   @   @@@   @   @
 *	@       @   @     @      @    @   @  @      @   @
 *	@@@@    @   @     @  @@  @     @ @    @@@   @@@@@
 *	@       @   @     @   @  @      @        @  @   @
 *	@      @@@  @@@@@ @@@@@  @@@@@  @     @@@   @   @
 *
 *	Rendering routine for 2D glyph solid fill shape
 *
 ****/

#ifndef SH_NO_CG12
#ifdef	EGRET_GLYPH_ACCELERATION

#include "di/shapes.h"
#include "sh_glyph.h"
#include "sh_RAS.h"
#include "di/fb_render.h"
#include "mem/gly_typ.h"
#include "mem/gly_mac.h"

#ifdef SYSV
#include <pixrect/cg12reg.h>
#else
#include <sbusdev/cg12reg.h>
#endif /* SYSV */

extern char *malloc();

typedef struct {
		int x;
		int y;
		}XYPNT;

#define LEFT_HALF 0
#define RIGHT_HALF 1
#define MAX_HEIGHT 16
#define MAX_WIDTH 16

extern u_int *cg12_memadr();
/****
 *
 * FILL_GLYPH_SHAPE
 *
 * Solid fill the specified glyph list in the specified destination raster.
 *
 ****/
sh_cg12_fillglyph(dst_raster,attrs,glyph_ref,gly_count,org,dim,opt,interclip)
/*    --needs--			 */
	RASTER		dst_raster;	/* destination raster */
	FBATTR		*attrs;         /* rendering attributes */ 
FAST	GLYPH_REF  	*glyph_ref;	/* glyph list */
FAST	Sgn32		gly_count;	/* number of glyph references */
	POINT_B2D	*org;		/* upper left corner of bounding box */
	POINT_B2D 	*dim;		/* pixel dimensions of bounding box */
	Sgn32		opt;		/* optimization flags */	
	SHAPE		interclip;	/* intersection of bounding box and */
					/* raster clip shape */
{
/*    --uses--			 */
extern	ENTRY	*sh_testband();
FAST	Sgn32		x,y;
	POINT_B2D 	o, d;
	SHAPE		clip = &(dst_raster->ras_clip_shape);
	SHAPE		shape, iclip;
	ENTRY		*sptr, *rectangle_above_band;
	ENTRY		y_max, last_x, last_y;
	POINT_B2D 	dst_left, dst_right, ulc, gly;
FAST	GLYPH   	glyph;
FAST    GLYPH_REF       *glyph_ptr;
	Sgn32		dst_base_x = dst_raster->ras_base.x;
	Sgn32		dst_base_y = dst_raster->ras_base.y;
	Sgn32		spans[4];
	XYPNT		scr,dst,bnd;

FAST int j,k,height,width, side,word_count;
FAST int n,max_width,max_height;
static u_short left[16],right[16];
FAST Unsgn16 *gdata,*bitmap;
static u_int *off_screen;

	 if(!(opt & GLYPH_OPT_FIXED))
	 {
            sh_mem_FLGLs___(dst_raster,attrs,glyph_ref,gly_count,org,dim,opt,interclip);
	    return(~NULL);
	}

	glyph_ptr= glyph_ref;
	glyph= glyph_ptr->gr_glyph;
	
	if(glyph->gl_WIDTH>16 || glyph->gl_HEIGHT>16 || gly_count <= 2)
	{
            sh_mem_FLGLs___(dst_raster,attrs,glyph_ref,gly_count,org,dim,opt,interclip);
	    return(~NULL);
	}
	max_width=0;
	max_height=0;
	for(k=0;k<gly_count;k++)
	{
	    glyph = glyph_ref[k].gr_glyph;
	    if ((int) glyph->gl_WIDTH > max_width)
		max_width=glyph->gl_WIDTH;
	    if ((int) glyph->gl_HEIGHT > max_height)
		max_height=glyph->gl_HEIGHT;
	 }
	 max_height+= 1;
	 max_width+= 1;
/*
 *  if not supplied with an intersected bounding box and raster
 *  clip shape then just use raster clip shape.
 */

	iclip = interclip ? interclip : clip;

	/* absolute glyph positioning used when stippling or opaque stippling*/
	if (opt & GLYPH_OPT_ABSOLUTE)
	  {
	    x = 0;
	    y = 0;
	  }
	else
	  {
	    x = Get_Raster(dst_raster, RAS_XORG);
	    y = Get_Raster(dst_raster, RAS_YORG);
	  }
	Point_B2D(&o, x + lfloorfr(((POINT_B2D *)org)->x),
		      y + lfloorfr(((POINT_B2D *)org)->y));
	Point_B2D(&d, lfloorfr(dim->x), lfloorfr(dim->y));



    /*- Textband decomposes a shape into a band that contains
     *  five rectangels: One completely inside, two completely outside,
     *  and two that are unknown.  Characters are clipped to these
     *  rectangles in the inner rendering loop.
     *
     *  top    ----------+------------+----------+------------+----------
     *          Outside  |  Touching  |  Inside  |  Touching  |  Outside
     *  bottom ----------+------------+----------+------------+----------
     *                   ^spans[0]    ^spans[1]  ^spans[2]    ^spans[3]
     */

	rectangle_above_band = sh_testband(iclip, o.y, o.y + d.y, spans); 

	if (spans[0] >= spans[3]	/* empty span */
	    || o.x >= spans[3]		/* Entirely off to the right */
	    || o.x + d.x <= spans[0])	/* Entirely off to the left */
	return(~NULL);

	gp3_load_context(attrs);
	cg12_save_regs();
        cg12_nibble_mask();
	side=LEFT_HALF;
	word_count= (gly_count/2);
	if(word_count*2 < gly_count)word_count++;
/*
 * download bitmaps to off screen memory.
 */
	for(k=0;k<gly_count;k++)
	{
	    off_screen= cg12_memadr()+(k/2);
	    if (glyph = glyph_ref[k].gr_glyph)
	    {
		gdata=  (Unsgn16 *) ((Unsgn32)(glyph + 1) & ~3L);
	        height= glyph->gl_HEIGHT;
		bitmap= gdata;
		for(j=0;j<height;j++)
		{
		    if(side==LEFT_HALF)
			reverse_word(bitmap++,&left[j]);
		    else
			reverse_word(bitmap++,&right[j]);
		}
	        if(side==LEFT_HALF)
		   side=RIGHT_HALF;
	        else 
	        {
		   for(j=0;j<max_height;j++)
		   {
		       *off_screen = (left[j]<<16) | right[j];
		       off_screen += word_count;
		       left[j]= right[j]=0;
		   }
		   side=LEFT_HALF;
	        }
	    }
	}
	if(side==RIGHT_HALF)
	   for(j=0;j<max_height;j++)
	   {
	       *off_screen = (left[j]<<16) ;
	       off_screen += word_count;
	       left[j]= right[j]=0;
	   }
/*
 *	Now set coordinates and batch the glyph offsets to gpsi.
 */
	scr.x=x;
	scr.y=y;
	dst.x = lfloorfr(((POINT_B2D *)org)->x);
	dst.y = lfloorfr(((POINT_B2D *)org)->y);
	bnd.x = dst.x +lfloorfr(((POINT_B2D *)dim)->x);
	bnd.y = dst.y +lfloorfr(((POINT_B2D *)dim)->y);
	gp3_batch_glyph(&scr,&dst,&bnd,max_height,max_width,gly_count);
	return(~NULL);
}

#endif					/* EGRET_GLYPH_ACCELERATION */
#endif					/* SH_NO_CG12 */
