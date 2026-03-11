#ident "@(#)cg6FlGlS.c	23.13 92/09/03 SHAPES/CG6 SMI"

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



#include "di/shapes.h"
#include "sh_glyph.h"
#include "sh_CTX.h"
#include "sh_RAS.h"
#include "sh_SHAPE.h"
#include "sh_CURSOR.h"
#include "sh_win_grab.h"
#include "di/fb_render.h"
#include "di/sh_SCR.h"
#include "di/cmap.h"
#include "lg_SCR.h"
#include "ras.h"
#include "rasRop.h"
#include "gly_mac.h"

typedef struct
  {
    GLYPH gr_glyph;
    Sgn32 gr_pos;
  } FAST_GLYPH_REF;

/****
 *
 * FILL_GLYPH_SHAPE
 *
 * Solid fill the specified glyph list in the specified destination raster.
 *
 ****/

FILL_GLYPH_SHAPE(dst_raster,attrs,glyph_ref,gly_count,org,dim,opt,interclip)
	RASTER		dst_raster;	/* destination raster */
	FBATTR		*attrs;		/* rendering attributes */
FAST	GLYPH_REF  	*glyph_ref;	/* glyph list */
FAST	Sgn32		gly_count;	/* number of glyph references 
	POINT_B2D	*org;		/* upper left corner of bounding box */
	POINT_B2D 	*dim;		/* pixel dimensions of bounding box */
	Sgn32		opt;		/* optimization flags */	
	SHAPE		interclip;	/* intersection of bounding box and */
					/* raster clip shape */	
  {
extern	ENTRY	*sh_testband();
FAST	Sgn32		x, y;
	POINT_B2D 	o, d;
	SHAPE		clip = &(dst_raster->ras_clip_shape);
	SHAPE		shape, iclip;
	ENTRY		*sptr, *rectangle_above_band;
	Sgn32		y_max, last_x, last_y;
	POINT_B2D 	dst_left, dst_right, ulc;
	GLYPH   	glyph, glyph2;
	Sgn32		dst_base_x = dst_raster->ras_base.x;
	Sgn32		dst_base_y = dst_raster->ras_base.y;
	Sgn32		spans[4];
	Unsgn32		ignore_clip = 0;
	Unsgn32		fbc_software;
/*
 *  if not supplied with an intersected bounding box and raster
 *  clip shape then just use raster clip shape.
 */
	iclip = interclip ? interclip : clip;
/*
 * Compute screen space coords of string bounding box and initialize
 * private glyph rendering variables.
 */
	x = Get_Raster(dst_raster, RAS_XORG);
	y = Get_Raster(dst_raster, RAS_YORG);
	Point_B2D(&o, x + floorfr(((POINT_B2D *)org)->x), 
		      y + floorfr(((POINT_B2D *)org)->y));
	Point_B2D(&d, floorfr(dim->x), floorfr(dim->y));

	Begin_Solid_Glyph_Raster (dst_raster);

	Select_Solid_Glyph_Func (dst_raster);

	if (Get_Shape(iclip, SHAPE_RECT)
	    && (o.x >= iclip->SHAPE_XMIN) && (o.x + d.x < iclip->SHAPE_XMAX)
	      && (o.y >= iclip->SHAPE_YMIN) && (o.y + d.y < iclip->SHAPE_YMAX))
		ignore_clip++;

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
	
	if (!ignore_clip)
	  {
	    rectangle_above_band = sh_testband(iclip, o.y, o.y + d.y, spans);

	    if (spans[0] >= spans[3]	/* empty span */
		|| o.x >= spans[3]		/* Entirely off to the right */
		|| o.x + d.x <= spans[0])	/* Entirely off to the left */
	    return (~NULL);
	  }
	if (ignore_clip)
	  {
#ifdef	SH_USER
	    if (opt == 
	       (GLYPH_OPT_FIXED|GLYPH_OPT_LEFT_TO_RIGHT|GLYPH_OPT_MONOTONIC))
	      {
		Sgn32 fixed_y;

		FBC_ST (fbc, fbc_AUTOINCX, 0);
		FBC_ST (fbc, fbc_AUTOINCY, 1);

		glyph = glyph_ref[0].gr_glyph;
		fixed_y = glyph_ref[0].gr_y + y - dst_base_y;

		if (attrs->rop == CTX_ROP_DRAW) 
		  {
FAST		    FAST_GLYPH_REF *glyph_ptr = (FAST_GLYPH_REF *)glyph_ref;
		    glyph_ref += ((gly_count >> 1) << 1);

		    switch (glyph->gl_LINEBYTES)
		      {
			case 4:
			while (gly_count > 1)
			  {
FAST			    Unsgn32	gw;
FAST			    Sgn32	shift, height;
FAST			    Unsgn32 *gdata, *gdata2;
FAST			    GLYPH 	gl1, gl2;
FAST			    Sgn32 	xpos, xrpos;

			    gly_count -= 2;
			    fbc->fbc_Y0 = fixed_y;
			    gl1 = glyph_ptr->gr_glyph;
			    height = gl1->gl_HEIGHT;
			    xpos = glyph_ptr->gr_pos >> 16;
			    gl2 = (glyph_ptr+1)->gr_glyph;
			    if (gl2->gl_HEIGHT > height)
				height = gl2->gl_HEIGHT;
			    shift = ((glyph_ptr+1)->gr_pos >> 16) - xpos;
			    glyph_ptr += 2;
			    xpos = xpos + x - dst_base_x;
			    fbc->fbc_X0 = xpos;
			    xrpos = xpos - 1 + shift + gl2->gl_WIDTH;
			    gdata = (Unsgn32 *)((Unsgn32)(gl1 + 1) & ~3L);
			    gdata2 = (Unsgn32 *)((Unsgn32)(gl2 + 1) & ~3L);
			    fbc->fbc_X1 = xrpos;

			    while (height >= 8)
			      {
				height -= 8;
				gw = gdata2[0] >> shift;
				gw |= gdata[0];
				*fbc_font = gw;
				gw = gdata2[1] >> shift;
				gw |= gdata[1];
				*fbc_font = gw;
				gw = gdata2[2] >> shift;
				gw |= gdata[2];
				*fbc_font = gw;
				gw = gdata2[3] >> shift;
				gw |= gdata[3];
				*fbc_font = gw;
				gw = gdata2[4] >> shift;
				gw |= gdata[4];
				*fbc_font = gw;
				gw = gdata2[5] >> shift;
				gw |= gdata[5];
				*fbc_font = gw;
				gw = gdata2[6] >> shift;
				gw |= gdata[6];
				*fbc_font = gw;
				gw = gdata2[7] >> shift;
				gw |= gdata[7];
				*fbc_font = gw;
				gdata2 += 8;
				gdata += 8;
			      }

			    switch(height)
			      {
				case 7:
				    gw = *gdata2++ >> shift;
				    gw |= *gdata++;
				    *fbc_font = gw;
				case 6:
				    gw = *gdata2++ >> shift;
				    gw |= *gdata++;
				    *fbc_font = gw;
				case 5:
				    gw = *gdata2++ >> shift;
				    gw |= *gdata++;
				    *fbc_font = gw;
				case 4:
				    gw = *gdata2++ >> shift;
				    gw |= *gdata++;
				    *fbc_font = gw;
				case 3:
				    gw = *gdata2++ >> shift;
				    gw |= *gdata++;
				    *fbc_font = gw;
				case 2:
				    gw = *gdata2++ >> shift;
				    gw |= *gdata++;
				    *fbc_font = gw;
				case 1:
				    gw = *gdata2++ >> shift;
				    gw |= *gdata++;
				    if (gw) *fbc_font = gw;
				case 0:
				break;
			      }
			  }
			break;

			case 2:
			if (SCR_fbc_version(dst_raster->ras_screen) >= 64)
			/* if (SCR_fbc_version(dst_raster->ras_screen) >= 9) */
			  {
			    /* enable font register extension */
			    fbc_software = fbc->fbc_MISC;
			    fbc_software |= (1 << 28);
			    fbc->fbc_MISC = fbc_software;

			    while (gly_count-- > 0)
			      {
FAST			        Unsgn32	gw, gw1;
FAST			        Sgn32	height;
FAST			        Unsgn32 *gdata;
FAST			        GLYPH 	gl1;
FAST			        Sgn32 	xpos, xrpos;

				fbc->fbc_Y0 = fixed_y;
				gl1 = glyph_ptr->gr_glyph;
				height = gl1->gl_HEIGHT;
				xpos = glyph_ptr->gr_pos >> 16;
				glyph_ptr++;
				xpos = xpos + x - dst_base_x;
				fbc->fbc_X0 = xpos;
				xrpos = xpos - 1 + gl1->gl_WIDTH;
				gdata = (Unsgn32 *)((Unsgn32)(gl1 + 1) & ~3L);
				fbc->fbc_X1 = xrpos;

				while (height > 4)
				  {
				    gw = gdata[0];
				    gw1 = gdata[1];
				    height -= 4;
				    fbc_font[6] = gw;
				    gdata += 2;
				    fbc_font[6] = gw1;
				  }
				if (height > 2)
				  {
				    gw = *gdata++;
				    height -= 2;
				    fbc_font[6] = gw;
				  }
				gw = *gdata;
				fbc_font[16 + height] = gw;
			      }
			  }
			else
			  {
			    while (gly_count > 1)
			      {
FAST			        Unsgn32	gw, gw1, gw2;
FAST			        Sgn32	shift, height;
FAST			        Unsgn32 *gdata, *gdata2;
FAST			        GLYPH 	gl1, gl2;
FAST			        Sgn32 	xpos, xrpos;

				gly_count -= 2;
				fbc->fbc_Y0 = fixed_y;
				gl1 = glyph_ptr->gr_glyph;
				height = gl1->gl_HEIGHT;
				xpos = glyph_ptr->gr_pos >> 16;
				gl2 = (glyph_ptr+1)->gr_glyph;
				if (gl2->gl_HEIGHT > height)
				    height = gl2->gl_HEIGHT;
				shift = ((glyph_ptr+1)->gr_pos >> 16) - xpos;
				glyph_ptr += 2;
				xpos = xpos + x - dst_base_x;
				fbc->fbc_X0 = xpos;
				xrpos = xpos - 1 + shift + gl2->gl_WIDTH;
				gdata = (Unsgn32 *)((Unsgn32)(gl1 + 1) & ~3L);
				gdata2 = (Unsgn32 *)((Unsgn32)(gl2 + 1) & ~3L);
				fbc->fbc_X1 = xrpos;

				while (height >= 8)
				  {
				    height -= 8;
				    gw1 = gdata[0];
				    gw = gw1 & 0xFFFF0000;
				    gw1 <<= 16;
				    gw2 = gdata2[0];
				    gw |= (gw2 >> shift);
				    *fbc_font = gw;
				    gw2 <<= 16;
				    gw = gw1 | (gw2 >> shift);
				    *fbc_font = gw;
				    gw1 = gdata[1];
				    gw = gw1 & 0xFFFF0000;
				    gw1 <<= 16;
				    gw2 = gdata2[1];
				    gw |= (gw2 >> shift);
				    *fbc_font = gw;
				    gw2 <<= 16;
				    gw = gw1 | (gw2 >> shift);
				    *fbc_font = gw;
				    gw1 = gdata[2];
				    gw = gw1 & 0xFFFF0000;
				    gw1 <<= 16;
				    gw2 = gdata2[2];
				    gw |= (gw2 >> shift);
				    *fbc_font = gw;
				    gw2 <<= 16;
				    gw = gw1 | (gw2 >> shift);
				    *fbc_font = gw;
				    gw1 = gdata[3];
				    gw = gw1 & 0xFFFF0000;
				    gw1 <<= 16;
				    gw2 = gdata2[3];
				    gw |= (gw2 >> shift);
				    *fbc_font = gw;
				    gw2 <<= 16;
				    gw = gw1 | (gw2 >> shift);
				    *fbc_font = gw;
				    gdata += 4;
				    gdata2 += 4;
				  }

				switch(height >> 1)
				  {
				    case 3:
					gw1 = *gdata++;
					gw = gw1 & 0xFFFF0000;
					gw1 <<= 16;
					gw2 = *gdata2++;
					gw |= (gw2 >> shift);
					*fbc_font = gw;
					gw2 <<= 16;
					gw = gw1 | (gw2 >> shift);
					*fbc_font = gw;
				    case 2:
					gw1 = *gdata++;
					gw = gw1 & 0xFFFF0000;
					gw1 <<= 16;
					gw2 = *gdata2++;
					gw |= (gw2 >> shift);
					*fbc_font = gw;
					gw2 <<= 16;
					gw = gw1 | (gw2 >> shift);
					*fbc_font = gw;
				    case 1:
					gw1 = *gdata++;
					gw = gw1 & 0xFFFF0000;
					gw1 <<= 16;
					gw2 = *gdata2++;
					gw |= (gw2 >> shift);
					*fbc_font = gw;
					gw2 <<= 16;
					gw = gw1 | (gw2 >> shift);
					*fbc_font = gw;
				    case 0:
				    break;
				  }
				if (height & 1)
				  {
					gw1 = *gdata;
					gw = gw1 & 0xFFFF0000;
					gw2 = *gdata2;
					gw |= (gw2 >> shift);
					if (gw) *fbc_font = gw;
				  }
			      }
			  }
			break;

			default:
			break;
		      }
		  } else {	/* other CTX_ROPs */
FAST		    FAST_GLYPH_REF *glyph_ptr = (FAST_GLYPH_REF *)glyph_ref;
		    glyph_ref += ((gly_count >> 1) << 1);

		    switch (glyph->gl_LINEBYTES)
		      {
			case 4:
			while (gly_count > 1)
			  {
FAST			    Unsgn32	gw;
FAST			    Sgn32	shift, height;
FAST			    Unsgn32 *gdata, *gdata2;
FAST			    GLYPH 	gl1, gl2;
FAST			    Sgn32 	xpos, xrpos;

			    gly_count -= 2;
			    fbc->fbc_Y0 = fixed_y;
			    gl1 = glyph_ptr->gr_glyph;
			    height = gl1->gl_HEIGHT;
			    xpos = glyph_ptr->gr_pos >> 16;
			    gl2 = (glyph_ptr+1)->gr_glyph;
			    if (gl2->gl_HEIGHT > height)
				height = gl2->gl_HEIGHT;
			    shift = ((glyph_ptr+1)->gr_pos >> 16) - xpos;
			    glyph_ptr += 2;
			    xpos = xpos + x - dst_base_x;
			    fbc->fbc_X0 = xpos;
			    xrpos = xpos - 1 + shift + gl2->gl_WIDTH;
			    gdata = (Unsgn32 *)((Unsgn32)(gl1 + 1) & ~3L);
			    gdata2 = (Unsgn32 *)((Unsgn32)(gl2 + 1) & ~3L);
			    fbc->fbc_X1 = xrpos;

			    while (height >= 8)
			      {
				height -= 8;
				gw = gdata2[0] >> shift;
				gw |= gdata[0];
				*fbc_font = gw;
				gw = gdata2[1] >> shift;
				gw |= gdata[1];
				*fbc_font = gw;
				gw = gdata2[2] >> shift;
				gw |= gdata[2];
				*fbc_font = gw;
				gw = gdata2[3] >> shift;
				gw |= gdata[3];
				*fbc_font = gw;
				gw = gdata2[4] >> shift;
				gw |= gdata[4];
				*fbc_font = gw;
				gw = gdata2[5] >> shift;
				gw |= gdata[5];
				*fbc_font = gw;
				gw = gdata2[6] >> shift;
				gw |= gdata[6];
				*fbc_font = gw;
				gw = gdata2[7] >> shift;
				gw |= gdata[7];
				*fbc_font = gw;
				gdata2 += 8;
				gdata += 8;
			      }

			    switch(height)
			      {
				case 7:
				    gw = *gdata2++ >> shift;
				    gw |= *gdata++;
				    *fbc_font = gw;
				case 6:
				    gw = *gdata2++ >> shift;
				    gw |= *gdata++;
				    *fbc_font = gw;
				case 5:
				    gw = *gdata2++ >> shift;
				    gw |= *gdata++;
				    *fbc_font = gw;
				case 4:
				    gw = *gdata2++ >> shift;
				    gw |= *gdata++;
				    *fbc_font = gw;
				case 3:
				    gw = *gdata2++ >> shift;
				    gw |= *gdata++;
				    *fbc_font = gw;
				case 2:
				    gw = *gdata2++ >> shift;
				    gw |= *gdata++;
				    *fbc_font = gw;
				case 1:
				    gw = *gdata2++ >> shift;
				    gw |= *gdata++;
				    *fbc_font = gw;
				case 0:
				break;
			      }
			  }
			break;

			case 2:
			if (SCR_fbc_version(dst_raster->ras_screen) >= 64)
			/* if (SCR_fbc_version(dst_raster->ras_screen) >= 9) */
			  {
			    /* enable font register extension */
			    fbc_software = fbc->fbc_MISC;
			    fbc_software |= (1 << 28);
			    fbc->fbc_MISC = fbc_software;

			    while (gly_count-- > 0)
			      {
FAST			        Unsgn32	gw, gw1;
FAST			        Sgn32	height;
FAST			        Unsgn32 *gdata;
FAST			        GLYPH 	gl1;
FAST			        Sgn32 	xpos, xrpos;

				fbc->fbc_Y0 = fixed_y;
				gl1 = glyph_ptr->gr_glyph;
				height = gl1->gl_HEIGHT;
				xpos = glyph_ptr->gr_pos >> 16;
				glyph_ptr++;
				xpos = xpos + x - dst_base_x;
				fbc->fbc_X0 = xpos;
				xrpos = xpos - 1 + gl1->gl_WIDTH;
				gdata = (Unsgn32 *)((Unsgn32)(gl1 + 1) & ~3L);
				fbc->fbc_X1 = xrpos;

				while (height > 4)
				  {
				    gw = gdata[0];
				    gw1 = gdata[1];
				    height -= 4;
				    fbc_font[6] = gw;
				    gdata += 2;
				    fbc_font[6] = gw1;
				  }
				if (height > 2)
				  {
				    gw = *gdata++;
				    height -= 2;
				    fbc_font[6] = gw;
				  }
				gw = *gdata;
				fbc_font[16 + height] = gw;
			      }
			  }
			else
			  {
			    while (gly_count > 1)
			      {
FAST			    	Unsgn32	gw, gw1, gw2;
FAST			    	Sgn32	shift, height;
FAST			    	Unsgn32 *gdata, *gdata2;
FAST			    	GLYPH 	gl1, gl2;
FAST			    	Sgn32 	xpos, xrpos;

				gly_count -= 2;
				fbc->fbc_Y0 = fixed_y;
				gl1 = glyph_ptr->gr_glyph;
				height = gl1->gl_HEIGHT;
				xpos = glyph_ptr->gr_pos >> 16;
				gl2 = (glyph_ptr+1)->gr_glyph;
				if (gl2->gl_HEIGHT > height)
				    height = gl2->gl_HEIGHT;
				shift = ((glyph_ptr+1)->gr_pos >> 16) - xpos;
				glyph_ptr += 2;
				xpos = xpos + x - dst_base_x;
				fbc->fbc_X0 = xpos;
				xrpos = xpos - 1 + shift + gl2->gl_WIDTH;
				gdata = (Unsgn32 *)((Unsgn32)(gl1 + 1) & ~3L);
				gdata2 = (Unsgn32 *)((Unsgn32)(gl2 + 1) & ~3L);
				fbc->fbc_X1 = xrpos;

				while (height >= 8)
				  {
				    height -= 8;
				    gw1 = gdata[0];
				    gw = gw1 & 0xFFFF0000;
				    gw1 <<= 16;
				    gw2 = gdata2[0];
				    gw |= (gw2 >> shift);
				    *fbc_font = gw;
				    gw2 <<= 16;
				    gw = gw1 | (gw2 >> shift);
				    *fbc_font = gw;
				    gw1 = gdata[1];
				    gw = gw1 & 0xFFFF0000;
				    gw1 <<= 16;
				    gw2 = gdata2[1];
				    gw |= (gw2 >> shift);
				    *fbc_font = gw;
				    gw2 <<= 16;
				    gw = gw1 | (gw2 >> shift);
				    *fbc_font = gw;
				    gw1 = gdata[2];
				    gw = gw1 & 0xFFFF0000;
				    gw1 <<= 16;
				    gw2 = gdata2[2];
				    gw |= (gw2 >> shift);
				    *fbc_font = gw;
				    gw2 <<= 16;
				    gw = gw1 | (gw2 >> shift);
				    *fbc_font = gw;
				    gw1 = gdata[3];
				    gw = gw1 & 0xFFFF0000;
				    gw1 <<= 16;
				    gw2 = gdata2[3];
				    gw |= (gw2 >> shift);
				    *fbc_font = gw;
				    gw2 <<= 16;
				    gw = gw1 | (gw2 >> shift);
				    *fbc_font = gw;
				    gdata += 4;
				    gdata2 += 4;
				  }

				switch(height >> 1)
				  {
				    case 3:
					gw1 = *gdata++;
					gw = gw1 & 0xFFFF0000;
					gw1 <<= 16;
					gw2 = *gdata2++;
					gw |= (gw2 >> shift);
					*fbc_font = gw;
					gw2 <<= 16;
					gw = gw1 | (gw2 >> shift);
					*fbc_font = gw;
				    case 2:
					gw1 = *gdata++;
					gw = gw1 & 0xFFFF0000;
					gw1 <<= 16;
					gw2 = *gdata2++;
					gw |= (gw2 >> shift);
					*fbc_font = gw;
					gw2 <<= 16;
					gw = gw1 | (gw2 >> shift);
					*fbc_font = gw;
				    case 1:
					gw1 = *gdata++;
					gw = gw1 & 0xFFFF0000;
					gw1 <<= 16;
					gw2 = *gdata2++;
					gw |= (gw2 >> shift);
					*fbc_font = gw;
					gw2 <<= 16;
					gw = gw1 | (gw2 >> shift);
					*fbc_font = gw;
				    case 0:
				    break;
				  }
				if (height & 1)
				  {
					gw1 = *gdata;
					gw = gw1 & 0xFFFF0000;
					gw2 = *gdata2;
					gw |= (gw2 >> shift);
					*fbc_font = gw;
				  }
			      }
			  }
			break;

			default:
			break;
		      }
		  }
	      }
#endif	/* SH_USER */

	    if (SCR_fbc_version(dst_raster->ras_screen) >= 64)
	    /* if (SCR_fbc_version(dst_raster->ras_screen) >= 9) */
	      {
		/* enable font register extension */
		fbc_software = fbc->fbc_MISC;
		fbc_software |= (1 << 28);
		fbc->fbc_MISC = fbc_software;

		while (--gly_count >= 0)
		  {
		    if (glyph = glyph_ref->gr_glyph)
		      {
			ulc.x = glyph_ref->gr_x + x;
			ulc.y = glyph_ref->gr_y + y;
			Setup_Solid_Glyph_1_8;
			Fill_TGX_Glyph_Fast;
		      }
		    glyph_ref++;
		  }
	      }
	    else
	      {
		while (--gly_count >= 0)
		  {
		    if (glyph = glyph_ref->gr_glyph)
		      {
			ulc.x = glyph_ref->gr_x + x;
			ulc.y = glyph_ref->gr_y + y;
			Setup_Solid_Glyph_1_8;
			Fill_Glyph_Fast;
		      }
		    glyph_ref++;
		  }
	      }
	    return (~NULL);
	    }

nxt_glyph:
	    while (--gly_count >= 0)
	      {
		if (glyph = glyph_ref->gr_glyph)
		  {
		    ulc.x = glyph_ref->gr_x + x;
		    ulc.y = glyph_ref->gr_y + y;
		    last_x = ulc.x + glyph->gl_WIDTH;
		    if (ulc.x < spans[1] || last_x > spans[2])
			goto one_slow; /* Outside of the "Inside" span */
		    Setup_Solid_Glyph_1_8;
		    Fill_Glyph_Fast;
		  }
		glyph_ref++;
	      }
	    return (~NULL);

one_slow:
	    if (ulc.x >= spans[3] || last_x <= spans[0])
	      {
		glyph_ref++;
		goto nxt_glyph;  /* Ignore glyph: it's entirely outside */
	      }
	    sptr = rectangle_above_band;
	    last_y = ulc.y + glyph->gl_HEIGHT;
	    Setup_Solid_Glyph_1_8;
	    while (*sptr != Y_EOL)
	      {
		dst_left.y = *(sptr++);
		if (dst_left.y < ulc.y) dst_left.y = ulc.y;
		dst_right.y = dst_left.y;
		y_max = *(sptr++);
		if (y_max >= last_y) y_max = last_y;
		if (dst_left.y >= last_y)
		  {
	    	    Setup_Clip_to_Bounding_Box;
		    glyph_ref++;
		    goto nxt_glyph;
		  }
		Setup_Y_Clip_Range;
		while (*sptr != X_EOL)
		  {
		    dst_left.x = *(sptr++);
		    dst_right.x = *(sptr++)-1;
		    if (dst_left.x < ulc.x) dst_left.x = ulc.x;
		    if (dst_right.x >= last_x) dst_right.x = last_x;
		    if ((dst_left.x < last_x) && (dst_left.x <= dst_right.x))
		      {
			Setup_X_Clip_Range;
			Setup_Clip_to_Shape;
			Fill_Glyph;
		      }
		  }
		++sptr;		/* skip X_EOL */
	      }
	    Setup_Clip_to_Bounding_Box;
	    glyph_ref++;
	    goto nxt_glyph;
	End_Solid_Glyph;
 }


#ifdef SH_USER

sh_cg6_poly_glyph(ctx,str_ptr, glyphs, ulx, uly, w, h, gly_count, xdim, widths)
	CONTEXT ctx;
	unsigned char *str_ptr;
	GLYPH *glyphs;
	Sgn32 ulx, uly, w, h, gly_count, xdim, *widths;
{
extern	ENTRY	*sh_testband();
	RASTER ras = Get_Context(ctx, CTX_RASTER);
	SHAPE  iclip = &(ras->ras_clip_shape);
	POINT_B2D 	o, d;
FAST 	Sgn32 		x, y;
	ENTRY		*sptr, *rectangle_above_band;
	Sgn32		dst_base_x = ras->ras_base.x;
	Sgn32		dst_base_y = ras->ras_base.y;
	Sgn32		spans[4];
	Unsgn32		ignore_clip = 0;
	Unsgn32		fbc_software;

	if (!Clip_Raster(ras, ctx))
  	   return(0);

	x = ulx + ras->RAS_ORG.x;
	y = uly + ras->RAS_ORG.y;

	Point_B2D(&o, x, y);
	Point_B2D(&d, xdim + 1, h + 1);
	
	if (Get_Shape(iclip, SHAPE_RECT)
	    && (o.x >= iclip->SHAPE_XMIN) && (o.x + d.x < iclip->SHAPE_XMAX)
	      && (o.y >= iclip->SHAPE_YMIN) && (o.y + d.y < iclip->SHAPE_YMAX))
		ignore_clip++;
	else return(0);

	{
FAST 	FBC_PTR	fbc = SCR_FBC(ras->ras_screen);
FAST	Unsgn32	*fbc_font = (Unsgn32 *) &fbc->fbc_FONT;
	GLYPH glyph;
	Sgn32 fcol = APPLY_CMAP_8(ras->RAS_CMAP, &(ctx->CTX_COLOR));
	extern Unsgn32 sh_fbc_18_stipple_rop[];
        FBC_WAIT_WHILE_BUSY (fbc);
	FBC_DEFAULT_CLIP(fbc, ras);
        FBC_ST_PLANE_MASK(fbc, (Unsgn32) ctx->CTX_PLANE_ENABLE);
	FBC_ST_FCOLOR(fbc, fcol);
	FBC_ST (fbc, fbc_MISC, FBC_MISC_COLOR1);
	FBC_ST_ROP (fbc, sh_fbc_18_stipple_rop [
            (Unsgn32) ctx->CTX_ROP] | FBC_ROP_REG_OVERLAP);
        FBC_SELECT_BUFFER(fbc, ras);
	    
	x -= dst_base_x;
	y -= dst_base_y;

	glyph = glyphs[str_ptr[0]];
	if (SCR_fbc_version(ras->ras_screen) >= 64)
/*	if (SCR_fbc_version(ras->ras_screen) >= 9) */
	  {
	    /* enable font register extension */
	    fbc_software = fbc->fbc_MISC;
	    fbc_software |= (1 << 28);
	    fbc->fbc_MISC = fbc_software;

	    switch (glyph->gl_LINEBYTES)
	      {
		case 4:
		{
		FBC_ST (fbc, fbc_AUTOINCX, 0);
	        FBC_ST (fbc, fbc_AUTOINCY, 1);
		while (gly_count > 1)
		  {
FAST	        	Unsgn32	gw;
FAST			Sgn32   shift, height;
FAST			Unsgn32 *gdata, *gdata2;
FAST			GLYPH 	gl;

		    gly_count -= 2;
		    fbc->fbc_Y0 = y;
		    gl = glyphs[str_ptr[0]];
		    shift = gl->gl_WIDTH;
		    height = h;
		    gdata = (Unsgn32 *)((Unsgn32)(gl + 1) & ~3L);
		    gl = glyphs[str_ptr[1]];
		    str_ptr += 2;
		    fbc->fbc_X0 = x;
		    x += (shift + gl->gl_WIDTH);
		    gdata2 = (Unsgn32 *)((Unsgn32)(gl + 1) & ~3L);
		    fbc->fbc_X1 = x - 1;

		    while (height >= 8)
		      {
			height -= 8;
			gw = gdata2[0] >> shift;
			gw |= gdata[0];
			*fbc_font = gw;
			gw = gdata2[1] >> shift;
			gw |= gdata[1];
			*fbc_font = gw;
			gw = gdata2[2] >> shift;
			gw |= gdata[2];
			*fbc_font = gw;
			gw = gdata2[3] >> shift;
			gw |= gdata[3];
			*fbc_font = gw;
			gw = gdata2[4] >> shift;
			gw |= gdata[4];
			*fbc_font = gw;
			gw = gdata2[5] >> shift;
			gw |= gdata[5];
			*fbc_font = gw;
			gw = gdata2[6] >> shift;
			gw |= gdata[6];
			*fbc_font = gw;
			gw = gdata2[7] >> shift;
			gw |= gdata[7];
			*fbc_font = gw;
			gdata2 += 8;
			gdata += 8;
		      }

		    switch(height)
		      {
			case 7:
			    gw = *gdata2++ >> shift;
			    gw |= *gdata++;
			    *fbc_font = gw;
			case 6:
			    gw = *gdata2++ >> shift;
			    gw |= *gdata++;
			    *fbc_font = gw;
			case 5:
			    gw = *gdata2++ >> shift;
			    gw |= *gdata++;
			    *fbc_font = gw;
			case 4:
			    gw = *gdata2++ >> shift;
			    gw |= *gdata++;
			    *fbc_font = gw;
			case 3:
			    gw = *gdata2++ >> shift;
			    gw |= *gdata++;
			    *fbc_font = gw;
			case 2:
			    gw = *gdata2++ >> shift;
			    gw |= *gdata++;
			    *fbc_font = gw;
			case 1:
			    gw = *gdata2++ >> shift;
			    gw |= *gdata++;
			    if (gw) *fbc_font = gw;
			case 0:


			break;
		      }
		  }
		}
		break;

		case 2:
		if (!widths)
		  {
FAST		    Sgn32   shift = w;
FAST		    Sgn32   height;
FAST		    Unsgn32 gw, gw1, gw2, gw3;
FAST		    Unsgn32 *gdata, *gdata2;
FAST		    GLYPH   gl;

		    FBC_ST (fbc, fbc_AUTOINCX, (shift << 17));
		    FBC_ST (fbc, fbc_AUTOINCY, ((h << 16) | 1));
		    fbc->fbc_X0 = x;
		    fbc->fbc_Y0 = y;
		    fbc->fbc_X1 = x + (shift << 1) - 1;

		    if (shift <= 8)
		      {
			while (gly_count > 1)
			  {
			    gl = glyphs[str_ptr[0]];
			    gly_count -= 2;
			    gdata = (Unsgn32 *)((Unsgn32)(gl + 1) & ~3L);
			    height = h;
			    gl = glyphs[str_ptr[1]];
			    str_ptr += 2;
			    gdata2 = (Unsgn32 *)((Unsgn32)(gl + 1) & ~3L);
			    while (height > 4)
			      {
				gw = gdata[0];
				gw1 = gdata2[0];
				height -= 4;
				gw2 = gdata[1];
				gw3 = gdata2[1];
				gw |= (gw1 >> shift);
				fbc_font[6] = gw;
				gdata += 2;
				gw2 |= (gw3 >> shift);
				fbc_font[6] = gw2;
				gdata2 += 2;
			      }
			    if (height > 2)
			      {
				gw1 = *gdata2++;
				gw = *gdata++;
				height -= 2;
				gw2 = (gw1 >> shift);
				gw |= gw2;
				fbc_font[6] = gw;
			      }
			    gw1 = *gdata2;
			    gw = *gdata;
			    gw2 = (gw1 >> shift);
			    gw |= gw2;
			    fbc_font[16 + height] = gw;
			  }
		      }

		    FBC_ST (fbc, fbc_AUTOINCX, (w << 16));

		    while (gly_count-- > 0)
		      {
			gl = glyphs[*(str_ptr++)];
			gdata = (Unsgn32 *)((Unsgn32)(gl + 1) & ~3L);
			height = h;
			while (height > 4)
			  {
			    gw = gdata[0];
			    gw1 = gdata[1];
			    height -= 4;
			    fbc_font[6] = gw;
			    gdata += 2;
			    fbc_font[6] = gw1;
			  }
			if (height > 2)
			  {
			    gw = *gdata++;
			    height -= 2;
			    fbc_font[6] = gw;
			  }
			gw = *gdata;
			fbc_font[16 + height] = gw;
		      }
		  }
		else
		  {
FAST		    Sgn32   shift = w;
FAST		    Sgn32   height, width;
FAST		    Unsgn32 gw, gw1, gw2, gw3;
FAST		    Unsgn32 *gdata, *gdata2;
FAST		    GLYPH   gl;

		    FBC_ST (fbc, fbc_AUTOINCY, ((h << 16) | 1));
		    fbc->fbc_X0 = x;
		    fbc->fbc_Y0 = y;
		    fbc->fbc_X1 = x + (shift << 1) - 1;

		    if (shift <= 8)
		      {
			while (gly_count > 1)
			  {
			    shift = *widths++;
			    gl = glyphs[str_ptr[0]];
			    width = shift + *widths++;
			    gly_count -= 2;
			    FBC_ST (fbc, fbc_AUTOINCX, (width << 16));
			    gdata = (Unsgn32 *)((Unsgn32)(gl + 1) & ~3L);
			    height = h;
			    gl = glyphs[str_ptr[1]];
			    str_ptr += 2;
			    gdata2 = (Unsgn32 *)((Unsgn32)(gl + 1) & ~3L);
			    while (height > 4)
			      {
				gw = gdata[0];
				gw1 = gdata2[0];
				height -= 4;
				gw2 = gdata[1];
				gw3 = gdata2[1];
				gw |= (gw1 >> shift);
				fbc_font[6] = gw;
				gdata += 2;
				gw2 |= (gw3 >> shift);
				fbc_font[6] = gw2;
				gdata2 += 2;
			      }
			    if (height > 2)
			      {
				gw1 = *gdata2++;
				gw = *gdata++;
				height -= 2;
				gw2 = (gw1 >> shift);
				gw |= gw2;
				fbc_font[6] = gw;
			      }
			    gw1 = *gdata2;
			    gw = *gdata;
			    gw2 = (gw1 >> shift);
			    gw |= gw2;
			    fbc_font[16 + height] = gw;
			  }
		      }

		    while (gly_count-- > 0)
		      {
			width = *widths++;
			gl = glyphs[*(str_ptr++)];
		        FBC_ST (fbc, fbc_AUTOINCX, (width << 16));
			gdata = (Unsgn32 *)((Unsgn32)(gl + 1) & ~3L);
			height = h;
			while (height > 4)
			  {
			    gw = gdata[0];
			    gw1 = gdata[1];
			    height -= 4;
			    fbc_font[6] = gw;
			    gdata += 2;
			    fbc_font[6] = gw1;
			  }
			if (height > 2)
			  {
			    gw = *gdata++;
			    height -= 2;
			    fbc_font[6] = gw;
			  }
			gw = *gdata;
			fbc_font[16 + height] = gw;
		      }
		  }
		break;

		default:
		return(0);
		break;
	      }
	  }
	else	/* older GX (not TGX) */
	  {
	    FBC_ST (fbc, fbc_AUTOINCX, 0);
	    FBC_ST (fbc, fbc_AUTOINCY, 1);
	    switch (glyph->gl_LINEBYTES)
	      {
		case 4:
		{
		while (gly_count > 1)
		  {
FAST	        	Unsgn32	gw;
FAST			Sgn32   shift, height;
FAST			Unsgn32 *gdata, *gdata2;
FAST			GLYPH 	gl;

		    gly_count -= 2;
		    fbc->fbc_Y0 = y;
		    gl = glyphs[str_ptr[0]];
		    shift = gl->gl_WIDTH;
		    height = h;
		    gdata = (Unsgn32 *)((Unsgn32)(gl + 1) & ~3L);
		    gl = glyphs[str_ptr[1]];
		    str_ptr += 2;
		    fbc->fbc_X0 = x;
		    x += (shift + gl->gl_WIDTH);
		    gdata2 = (Unsgn32 *)((Unsgn32)(gl + 1) & ~3L);
		    fbc->fbc_X1 = x - 1;

		    while (height >= 8)
		      {
			height -= 8;
			gw = gdata2[0] >> shift;
			gw |= gdata[0];
			*fbc_font = gw;
			gw = gdata2[1] >> shift;
			gw |= gdata[1];
			*fbc_font = gw;
			gw = gdata2[2] >> shift;
			gw |= gdata[2];
			*fbc_font = gw;
			gw = gdata2[3] >> shift;
			gw |= gdata[3];
			*fbc_font = gw;
			gw = gdata2[4] >> shift;
			gw |= gdata[4];
			*fbc_font = gw;
			gw = gdata2[5] >> shift;
			gw |= gdata[5];
			*fbc_font = gw;
			gw = gdata2[6] >> shift;
			gw |= gdata[6];
			*fbc_font = gw;
			gw = gdata2[7] >> shift;
			gw |= gdata[7];
			*fbc_font = gw;
			gdata2 += 8;
			gdata += 8;
		      }

		    switch(height)
		      {
			case 7:
			    gw = *gdata2++ >> shift;
			    gw |= *gdata++;
			    *fbc_font = gw;
			case 6:
			    gw = *gdata2++ >> shift;
			    gw |= *gdata++;
			    *fbc_font = gw;
			case 5:
			    gw = *gdata2++ >> shift;
			    gw |= *gdata++;
			    *fbc_font = gw;
			case 4:
			    gw = *gdata2++ >> shift;
			    gw |= *gdata++;
			    *fbc_font = gw;
			case 3:
			    gw = *gdata2++ >> shift;
			    gw |= *gdata++;
			    *fbc_font = gw;
			case 2:
			    gw = *gdata2++ >> shift;
			    gw |= *gdata++;
			    *fbc_font = gw;
			case 1:
			    gw = *gdata2++ >> shift;
			    gw |= *gdata++;
			    if (gw) *fbc_font = gw;
			case 0:


			break;
		      }
		  }
		}
		break;


		case 2:
		if (!widths)
		  {
		    if (w > 10)
		      {
FAST		    	Sgn32 shift = w;
			while (gly_count > 1)
			  {
FAST	            		Unsgn32	gw, gw1, gw2;
FAST		    		Sgn32   height;
FAST		    		Unsgn32 *gdata, *gdata2;
FAST		    		GLYPH 	gl;

			    gly_count -= 2;
			    fbc->fbc_Y0 = y;
			    gl = glyphs[str_ptr[0]];
			    height = h;
			    gdata = (Unsgn32 *)((Unsgn32)(gl + 1) & ~3L);
			    gl = glyphs[str_ptr[1]];
			    str_ptr += 2;
			    fbc->fbc_X0 = x;
			    x += (shift << 1);
			    gdata2 = (Unsgn32 *)((Unsgn32)(gl + 1) & ~3L);
			    fbc->fbc_X1 = x - 1;

			    while (height >= 8)
			      {
				height -= 8;
				gw1 = gdata[0];
				gw = gw1 & 0xFFFF0000;
				gw1 <<= 16;
				gw2 = gdata2[0];
				gw |= (gw2 >> shift);
				*fbc_font = gw;
				gw2 <<= 16;
				gw = gw1 | (gw2 >> shift);
				*fbc_font = gw;
				gw1 = gdata[1];
				gw = gw1 & 0xFFFF0000;
				gw1 <<= 16;
				gw2 = gdata2[1];
				gw |= (gw2 >> shift);
				*fbc_font = gw;
				gw2 <<= 16;
				gw = gw1 | (gw2 >> shift);
				*fbc_font = gw;
				gw1 = gdata[2];
				gw = gw1 & 0xFFFF0000;
				gw1 <<= 16;
				gw2 = gdata2[2];
				gw |= (gw2 >> shift);
				*fbc_font = gw;
				gw2 <<= 16;
				gw = gw1 | (gw2 >> shift);
				*fbc_font = gw;
				gw1 = gdata[3];
				gw = gw1 & 0xFFFF0000;
				gw1 <<= 16;
				gw2 = gdata2[3];
				gw |= (gw2 >> shift);
				*fbc_font = gw;
				gw2 <<= 16;
				gw = gw1 | (gw2 >> shift);
				*fbc_font = gw;
				gdata += 4;
				gdata2 += 4;
			      }

			    switch(height >> 1)
			      {
				case 3:
				    gw1 = *gdata++;
				    gw = gw1 & 0xFFFF0000;
				    gw1 <<= 16;
				    gw2 = *gdata2++;
				    gw |= (gw2 >> shift);
				    *fbc_font = gw;
				    gw2 <<= 16;
				    gw = gw1 | (gw2 >> shift);
				    *fbc_font = gw;
				case 2:
				    gw1 = *gdata++;
				    gw = gw1 & 0xFFFF0000;
				    gw1 <<= 16;
				    gw2 = *gdata2++;
				    gw |= (gw2 >> shift);
				    *fbc_font = gw;
				    gw2 <<= 16;
				    gw = gw1 | (gw2 >> shift);
				    *fbc_font = gw;
				case 1:
				    gw1 = *gdata++;
				    gw = gw1 & 0xFFFF0000;
				    gw1 <<= 16;
				    gw2 = *gdata2++;
				    gw |= (gw2 >> shift);
				    *fbc_font = gw;
				    gw2 <<= 16;
				    gw = gw1 | (gw2 >> shift);
				    *fbc_font = gw;
				case 0:
				break;
			      }
			    if (height & 1)
			      {
				    gw1 = *gdata;
				    gw = gw1 & 0xFFFF0000;
				    gw2 = *gdata2;
				    gw |= (gw2 >> shift);
				    if (gw) *fbc_font = gw;
			      }
			  }
		      }
		    else
		      {
FAST		    	Sgn32 shift = w;
FAST		    	Sgn32 shift2 = shift << 1;
			while (gly_count > 2)
			  {
FAST	            		Unsgn32	gw, gw1, gw2;
FAST		    		Sgn32	height;
FAST		    		Unsgn32 *gdata, *gdata2, *gdata3;
FAST		    		GLYPH 	gl;

			    gly_count -= 3;
			    gl = glyphs[str_ptr[0]];
			    fbc->fbc_Y0 = y;
			    height = h;
			    gdata = (Unsgn32 *)((Unsgn32)(gl + 1) & ~3L);
			    gl = glyphs[str_ptr[1]];
			    fbc->fbc_X0 = x;
			    gdata2 = (Unsgn32 *)((Unsgn32)(gl + 1) & ~3L);
			    gl = glyphs[str_ptr[2]];
			    str_ptr += 3;
			    x += (shift2 + shift);
			    gdata3 = (Unsgn32 *)((Unsgn32)(gl + 1) & ~3L);
			    fbc->fbc_X1 = x - 1;

			    while (height >= 8)
			      {
				gw1 = gdata[0];
				height -= 8;
				gw2 = gdata2[0];
				gw = gw1 & 0xFFFF0000;
				gw1 <<= 16;
				gw |= ((gw2 & 0xFFFF0000) >> shift);
				gw2 <<= 16;
				gw1 |= (gw2 >> shift);
				gw2 = gdata3[0];
				gw |= (gw2 >> shift2);
				*fbc_font = gw;
				gw2 <<= 16;
				gw1 |= (gw2 >> shift2);
				gw = gdata[1];
				*fbc_font = gw1;
				gw2 = gdata2[1];
				gw1 = gw & 0xFFFF0000;
				gw <<= 16;
				gw1 |= ((gw2 & 0xFFFF0000) >> shift);
				gw2 <<= 16;
				gw |= (gw2 >> shift);
				gw2 = gdata3[1];
				gw1 |= (gw2 >> shift2);
				*fbc_font = gw1;
				gw2 <<= 16;
				gw |= (gw2 >> shift2);
				gw1 = gdata[2];
				*fbc_font = gw;
				gw2 = gdata2[2];
				gw = gw1 & 0xFFFF0000;
				gw1 <<= 16;
				gw |= ((gw2 & 0xFFFF0000) >> shift);
				gw2 <<= 16;
				gw1 |= (gw2 >> shift);
				gw2 = gdata3[2];
				gw |= (gw2 >> shift2);
				*fbc_font = gw;
				gw2 <<= 16;
				gw1 |= (gw2 >> shift2);
				gw = gdata[3];
				*fbc_font = gw1;
				gw2 = gdata2[3];
				gw1 = gw & 0xFFFF0000;
				gw <<= 16;
				gw1 |= ((gw2 & 0xFFFF0000) >> shift);
				gw2 <<= 16;
				gw |= (gw2 >> shift);
				gw2 = gdata3[3];
				gdata += 4;
				gw1 |= (gw2 >> shift2);
				*fbc_font = gw1;
				gdata2 += 4;
				gw2 <<= 16;
				gdata3 += 4;
				gw |= (gw2 >> shift2);
				*fbc_font = gw;
			      }

			    switch(height >> 1)
			      {
				case 3:
				    gw1 = *gdata++;
				    gw2 = *gdata2++;
				    gw = gw1 & 0xFFFF0000;
				    gw1 <<= 16;
				    gw |= ((gw2 & 0xFFFF0000) >> shift);
				    gw2 <<= 16;
				    gw1 |= (gw2 >> shift);
				    gw2 = *gdata3++;
				    gw |= (gw2 >> shift2);
				    *fbc_font = gw;
				    gw2 <<= 16;
				    gw1 |= (gw2 >> shift2);
				    *fbc_font = gw1;
				case 2:
				    gw1 = *gdata++;
				    gw2 = *gdata2++;
				    gw = gw1 & 0xFFFF0000;
				    gw1 <<= 16;
				    gw |= ((gw2 & 0xFFFF0000) >> shift);
				    gw2 <<= 16;
				    gw1 |= (gw2 >> shift);
				    gw2 = *gdata3++;
				    gw |= (gw2 >> shift2);
				    *fbc_font = gw;
				    gw2 <<= 16;
				    gw1 |= (gw2 >> shift2);
				    *fbc_font = gw1;
				case 1:
				    gw1 = *gdata++;
				    gw2 = *gdata2++;
				    gw = gw1 & 0xFFFF0000;
				    gw1 <<= 16;
				    gw |= ((gw2 & 0xFFFF0000) >> shift);
				    gw2 <<= 16;
				    gw1 |= (gw2 >> shift);
				    gw2 = *gdata3++;
				    gw |= (gw2 >> shift2);
				    *fbc_font = gw;
				    gw2 <<= 16;
				    gw1 |= (gw2 >> shift2);
				    *fbc_font = gw1;
				case 0:
				break;
			      }
			    if (height & 1)
			      {
				gw1 = *gdata;
				gw2 = *gdata2;
				gw = gw1 & 0xFFFF0000;
				gw1 = *gdata3;
				gw2 &= 0xFFFF0000;
				gw |= (gw2 >> shift);
				gw |= (gw1 >> shift2);
				if (gw) *fbc_font = gw;
			      }
			  }
		      }
		  }
		else
		  {
		    if (w > 10)
		      {
			while (gly_count > 1)
			  {
FAST	            		Unsgn32	gw, gw1, gw2;
FAST		    		Sgn32   shift, height;
FAST		    		Unsgn32 *gdata, *gdata2;
FAST		    		GLYPH 	gl;

			    gly_count -= 2;
			    fbc->fbc_Y0 = y;
			    gl = glyphs[str_ptr[0]];
			    shift = *widths++;
			    height = h;
			    gdata = (Unsgn32 *)((Unsgn32)(gl + 1) & ~3L);
			    gl = glyphs[str_ptr[1]];
			    str_ptr += 2;
			    fbc->fbc_X0 = x;
			    x += (shift + *widths++);
			    gdata2 = (Unsgn32 *)((Unsgn32)(gl + 1) & ~3L);
			    fbc->fbc_X1 = x - 1;

			    while (height >= 8)
			      {
				height -= 8;
				gw1 = gdata[0];
				gw = gw1 & 0xFFFF0000;
				gw1 <<= 16;
				gw2 = gdata2[0];
				gw |= (gw2 >> shift);
				*fbc_font = gw;
				gw2 <<= 16;
				gw = gw1 | (gw2 >> shift);
				*fbc_font = gw;
				gw1 = gdata[1];
				gw = gw1 & 0xFFFF0000;
				gw1 <<= 16;
				gw2 = gdata2[1];
				gw |= (gw2 >> shift);
				*fbc_font = gw;
				gw2 <<= 16;
				gw = gw1 | (gw2 >> shift);
				*fbc_font = gw;
				gw1 = gdata[2];
				gw = gw1 & 0xFFFF0000;
				gw1 <<= 16;
				gw2 = gdata2[2];
				gw |= (gw2 >> shift);
				*fbc_font = gw;
				gw2 <<= 16;
				gw = gw1 | (gw2 >> shift);
				*fbc_font = gw;
				gw1 = gdata[3];
				gw = gw1 & 0xFFFF0000;
				gw1 <<= 16;
				gw2 = gdata2[3];
				gw |= (gw2 >> shift);
				*fbc_font = gw;
				gw2 <<= 16;
				gw = gw1 | (gw2 >> shift);
				*fbc_font = gw;
				gdata += 4;
				gdata2 += 4;
			      }

			    switch(height >> 1)
			      {
				case 3:
				    gw1 = *gdata++;
				    gw = gw1 & 0xFFFF0000;
				    gw1 <<= 16;
				    gw2 = *gdata2++;
				    gw |= (gw2 >> shift);
				    *fbc_font = gw;
				    gw2 <<= 16;
				    gw = gw1 | (gw2 >> shift);
				    *fbc_font = gw;
				case 2:
				    gw1 = *gdata++;
				    gw = gw1 & 0xFFFF0000;
				    gw1 <<= 16;
				    gw2 = *gdata2++;
				    gw |= (gw2 >> shift);
				    *fbc_font = gw;
				    gw2 <<= 16;
				    gw = gw1 | (gw2 >> shift);
				    *fbc_font = gw;
				case 1:
				    gw1 = *gdata++;
				    gw = gw1 & 0xFFFF0000;
				    gw1 <<= 16;
				    gw2 = *gdata2++;
				    gw |= (gw2 >> shift);
				    *fbc_font = gw;
				    gw2 <<= 16;
				    gw = gw1 | (gw2 >> shift);
				    *fbc_font = gw;
				case 0:
				break;
			      }
			    if (height & 1)
			      {
				    gw1 = *gdata;
				    gw = gw1 & 0xFFFF0000;
				    gw2 = *gdata2;
				    gw |= (gw2 >> shift);
				    if (gw) *fbc_font = gw;
			      }
			  }
		      }
		    else
		      {
			while (gly_count > 2)
			  {
FAST	            	    Unsgn32	gw, gw1, gw2;
FAST		    	    Sgn32	shift, shift2, height;
FAST		    	    Unsgn32 	*gdata, *gdata2, *gdata3;
FAST		    	    GLYPH 	gl;

			    gly_count -= 3;
			    gl = glyphs[str_ptr[0]];
			    fbc->fbc_Y0 = y;
			    height = h;
			    gdata = (Unsgn32 *)((Unsgn32)(gl + 1) & ~3L);
			    gl = glyphs[str_ptr[1]];
			    fbc->fbc_X0 = x;
			    gdata2 = (Unsgn32 *)((Unsgn32)(gl + 1) & ~3L);
			    gl = glyphs[str_ptr[2]];
			    str_ptr += 3;
			    shift = *widths++;
			    shift2 = shift + *widths++;
			    x += (shift2 + *widths++);
			    gdata3 = (Unsgn32 *)((Unsgn32)(gl + 1) & ~3L);
			    fbc->fbc_X1 = x - 1;

			    while (height >= 8)
			      {
				gw1 = gdata[0];
				height -= 8;
				gw2 = gdata2[0];
				gw = gw1 & 0xFFFF0000;
				gw1 <<= 16;
				gw |= ((gw2 & 0xFFFF0000) >> shift);
				gw2 <<= 16;
				gw1 |= (gw2 >> shift);
				gw2 = gdata3[0];
				gw |= (gw2 >> shift2);
				*fbc_font = gw;
				gw2 <<= 16;
				gw1 |= (gw2 >> shift2);
				gw = gdata[1];
				*fbc_font = gw1;
				gw2 = gdata2[1];
				gw1 = gw & 0xFFFF0000;
				gw <<= 16;
				gw1 |= ((gw2 & 0xFFFF0000) >> shift);
				gw2 <<= 16;
				gw |= (gw2 >> shift);
				gw2 = gdata3[1];
				gw1 |= (gw2 >> shift2);
				*fbc_font = gw1;
				gw2 <<= 16;
				gw |= (gw2 >> shift2);
				gw1 = gdata[2];
				*fbc_font = gw;
				gw2 = gdata2[2];
				gw = gw1 & 0xFFFF0000;
				gw1 <<= 16;
				gw |= ((gw2 & 0xFFFF0000) >> shift);
				gw2 <<= 16;
				gw1 |= (gw2 >> shift);
				gw2 = gdata3[2];
				gw |= (gw2 >> shift2);
				*fbc_font = gw;
				gw2 <<= 16;
				gw1 |= (gw2 >> shift2);
				gw = gdata[3];
				*fbc_font = gw1;
				gw2 = gdata2[3];
				gw1 = gw & 0xFFFF0000;
				gw <<= 16;
				gw1 |= ((gw2 & 0xFFFF0000) >> shift);
				gw2 <<= 16;
				gw |= (gw2 >> shift);
				gw2 = gdata3[3];
				gdata += 4;
				gw1 |= (gw2 >> shift2);
				*fbc_font = gw1;
				gdata2 += 4;
				gw2 <<= 16;
				gdata3 += 4;
				gw |= (gw2 >> shift2);
				*fbc_font = gw;
			      }

			    switch(height >> 1)
			      {
				case 3:
				    gw1 = *gdata++;
				    gw2 = *gdata2++;
				    gw = gw1 & 0xFFFF0000;
				    gw1 <<= 16;
				    gw |= ((gw2 & 0xFFFF0000) >> shift);
				    gw2 <<= 16;
				    gw1 |= (gw2 >> shift);
				    gw2 = *gdata3++;
				    gw |= (gw2 >> shift2);
				    *fbc_font = gw;
				    gw2 <<= 16;
				    gw1 |= (gw2 >> shift2);
				    *fbc_font = gw1;
				case 2:
				    gw1 = *gdata++;
				    gw2 = *gdata2++;
				    gw = gw1 & 0xFFFF0000;
				    gw1 <<= 16;
				    gw |= ((gw2 & 0xFFFF0000) >> shift);
				    gw2 <<= 16;
				    gw1 |= (gw2 >> shift);
				    gw2 = *gdata3++;
				    gw |= (gw2 >> shift2);
				    *fbc_font = gw;
				    gw2 <<= 16;
				    gw1 |= (gw2 >> shift2);
				    *fbc_font = gw1;
				case 1:
				    gw1 = *gdata++;
				    gw2 = *gdata2++;
				    gw = gw1 & 0xFFFF0000;
				    gw1 <<= 16;
				    gw |= ((gw2 & 0xFFFF0000) >> shift);
				    gw2 <<= 16;
				    gw1 |= (gw2 >> shift);
				    gw2 = *gdata3++;
				    gw |= (gw2 >> shift2);
				    *fbc_font = gw;
				    gw2 <<= 16;
				    gw1 |= (gw2 >> shift2);
				    *fbc_font = gw1;
				case 0:
				break;
			      }
			    if (height & 1)
			      {
				gw1 = *gdata;
				gw2 = *gdata2;
				gw = gw1 & 0xFFFF0000;
				gw1 = *gdata3;
				gw2 &= 0xFFFF0000;
				gw |= (gw2 >> shift);
				gw |= (gw1 >> shift2);
				if (gw) *fbc_font = gw;
			      }
			  }
		      }
		  }
		break;

		default:
		return(0);
		break;
	      }
	    while (gly_count-- > 0) 
	      {
FAST	        Unsgn32	gw, gw2;
FAST		Sgn32   height;
FAST		Unsgn32 *gdata;
FAST		GLYPH 	gl;

		    fbc->fbc_Y0 = y;
		    gl = glyphs[str_ptr[0]];
		    str_ptr++;
		    height = h;
		    fbc->fbc_X0 = x;
		    if (widths)
			x += *widths++;
		    else
			x += w;
		    fbc->fbc_X1 = x - 1;
		    gdata = (Unsgn32 *)((Unsgn32)(gl + 1) & ~3L);

		    switch (gl->gl_LINEBYTES)
		      {
			case 4:
			while (height >= 8)
			  {
			    gw = gdata[0];
			    height -= 8;
			    gw2 = gdata[1];
			    *fbc_font = gw;
			    gw = gdata[2];
			    *fbc_font = gw2;
			    gw2 = gdata[3];
			    *fbc_font = gw;
			    gw = gdata[4];
			    *fbc_font = gw2;
			    gw2 = gdata[5];
			    *fbc_font = gw;
			    gw = gdata[6];
			    *fbc_font = gw2;
			    gw2 = gdata[7];
			    *fbc_font = gw;
			    gdata += 8;
			    *fbc_font = gw2;
			  }

			while (height-- > 0)
			  {
			    gw = gdata[0];
			    *fbc_font = gw;
			  }		

			break;

			case 2:
			while (height >= 8)
			  {
			    height -= 8;
			    gw = gdata[0];
			    *fbc_font = gw;
			    gw2 = gw << 16;
			    gw = gdata[1];
			    *fbc_font = gw2;
			    gw2 = gw << 16;
			    *fbc_font = gw;
			    gw = gdata[2];
			    *fbc_font = gw2;
			    gw2 = gw << 16;
			    *fbc_font = gw;
			    gw = gdata[3];
			    *fbc_font = gw2;
			    gw2 = gw << 16;
			    *fbc_font = gw;
			    gdata += 4;
			    *fbc_font = gw2;
			  }

			while (height > 1)
			  {
			    gw = *gdata++;
			    height -= 2;
			    *fbc_font = gw;
			    gw2 = gw << 16;
			    *fbc_font = gw2;
			  }		

			if (height > 0)
			  {
			    gw = *gdata++;
			    if (gw) *fbc_font = gw;
			  }
			break;

		      default:
			break;
		      }
	      }
	  }
	}

	return(1);

}


#endif /* SH_USER */



