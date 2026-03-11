#ident "@(#)gly_mac.h 1.13 91/07/07 LIBSHAPES_DD_GT SMI"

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


#ifndef _LIBSHAPES_DD_GT_GLY_MAC_H
#define _LIBSHAPES_DD_GT_GLY_MAC_H

#ident "@(#)gly_mac.h	1.13 91/07/07 LIBSHAPES_DD_GT SMI"

/* Macros for GT Glyph rendering for Shapes library.  */

/*
 * Define gt device pointers and set up the destination raster
 */
#define Begin_Solid_Glyph_Raster(dst_ras)				\
	Begin_Filled_Glyph_Raster(dst_ras);				\
	gbbulx = (o.x - dst_base_x >= 0) ? o.x - dst_base_x : 0;	\
	gbblrx = gbbulx + d.x - 1;					\
	gbbuly = (o.y - dst_base_y >= 0) ? o.y - dst_base_y : 0;	\
	gbblry = gbbuly + d.y - 1;

#define Begin_Filled_Glyph_Raster(dst_ras)				\
    {									\
	Sgn32		gulx, guly, glrx, glry;				\
	Unsgn32		gbbulx, gbbuly, gbblrx, gbblry;			\
	Unsgn32		gshulx, gshuly, gshlrx=~0, gshlry=~0;		\
									\
	GT_Setup_Stencil_Mode(dst_ras);					\
	gt_set_stencil_transparancy_flag( gtc, 				\
					  GT_TRANSPARENT_STENCIL, 	\
					  gtsp);

#define	End_Solid_Glyph							\
	    GT_End_Stencil_Mode;					\
	    }


#define	Select_Solid_Glyph_Func(dst_ras)

#define	Setup_Solid_Glyph_1_N						\
	gulx = ulc.x - dst_base_x;					\
	guly = ulc.y - dst_base_y;					\
	glrx = gulx + glyph->gl_WIDTH - 1;				\
	glry = guly + glyph->gl_HEIGHT -1;

#define Setup_X_Clip_Range						\
	gshulx = dst_left.x - dst_base_x;				\
	gshlrx = dst_right.x - dst_base_x;

#define Setup_Y_Clip_Range						\
	gshuly = dst_left.y - dst_base_y;				\
	gshlry = y_max - 1 - dst_base_y;

#define Setup_Clip_to_Shape						\
	gt_set_view_clip_bounds(gtc,gshulx,gshuly,gshlrx,gshlry,gtsp)

#define Setup_Clip_to_Bounding_Box					\
	gt_set_view_clip_bounds(gtc,gbbulx,gbbuly,gbblrx,gbblry,gtsp)

	
#define GT_CLIP 	1
#define GT_DONT_CLIP 	0

/*
 * Fill_Glyph_Fast
 * 	Fill a glyph using fastest rendering code
 *	Used when glyph is completely inside the clip shape so no clipping
 *	checks need be done.
 */
#define	Fill_Glyph_Fast							\
	if (glyph->gl_WIDTH <= 32) {					\
	    gt_set_stencil_write_mask( gtc,				\
				       gt_stencil_mask(glyph->gl_WIDTH), \
				       gtsp);			\
	    GT_Fill_Glyph_Opt32_1_N(GT_DONT_CLIP);			\
	} else {							\
	    /* 								\
	     * set the clip bounds to the glyph bounds so that we don't	\
	     * have to do any fancy masking at the glyph's right end 	\
	     * Note: since glyph is in clip shape, the bounds are	\
	     * in range							\
	     */								\
	    gt_set_stencil_write_mask(gtc, 0xFFFFFFFF, gtsp);	\
	    gt_set_view_clip_bounds(gtc,gulx,guly,glrx,glry,gtsp); \
	    GT_Fill_Glyph_1_N(GT_DONT_CLIP);				\
	    gt_set_view_clip_bounds( gtc,				\
				     gbbulx,gbbuly,gbblrx,gbblry,gtsp);\
	}


/*
 * Fill_Glyph
 *	Fill a glyph that must be clipped to the current clip rectangle
 *	Assumes that the view clip bounds has been set to the intersection
 *	of the glyph and the current clip rectangle (See Setup_Clip_to_Shape)
 */
#define	Fill_Glyph							\
	if (glyph->gl_WIDTH <= 32) {					\
	    gt_set_stencil_write_mask( gtc,				\
				       gt_stencil_mask(glyph->gl_WIDTH), \
				       gtsp);			\
	    GT_Fill_Glyph_Opt32_1_N(GT_CLIP);				\
	} else {							\
	    gt_set_stencil_write_mask(gtc, 0xFFFFFFFF, gtsp);	\
	    GT_Fill_Glyph_1_N(GT_CLIP);				\
	}

/*
 * GT_Fill_Glyph_1_N
 *	Fill glyphs width glyph wider than 32
 *	Actually, this macro will work for all glyphs that satisfy
 *	    (glyph->gl_LINEBYTES % 4) == 0
 * 	Assumes caller has set clip window to glyph/clip extent,
 *	and that all bits in the stencil mask register are on
 *	If the CLIPPING flag is set, accesses outside the frame buffer with
 *	x < 0 or y < 0 are protected against, and the clip shape lower
 *	y boundary is used to guard against accesses past the bottom of 
 *	the frame buffer.
 *	If (CLIPPING) assumes that gshulx, gshuly, etc. are valid
 */

#define GT_Fill_Glyph_1_N(CLIPPING)					\
  {									\
FAST	Unsgn32	*gaddr = (Unsgn32 *) ((Unsgn32) (glyph + 1) & ~3L);	\
FAST	Unsgn32	*nxt_gaddr;						\
FAST	Unsgn32	*dst_addr;						\
FAST	Unsgn32	*nxt_dst_addr;						\
FAST	Sgn32	dest_left_x = gulx;					\
FAST	Sgn32	dest_first_x;						\
FAST	Sgn32	glb = glyph->gl_LINEBYTES;				\
FAST	Sgn32	w;							\
FAST	Sgn32	height = glyph->gl_HEIGHT;				\
FAST	Sgn32	width = glyph->gl_WIDTH;				\
   									\
	assert((glb % 4) == 0);						\
   									\
	if (!CLIPPING) {						\
	    dst_addr = gt_fb + GT_Y_OFFSET_32(guly);			\
	} else {							\
	    if (glry > gshlry)						\
		height -= glry - gshlry;				\
	    								\
	    if (guly >= 0) {						\
		dst_addr = gt_fb + GT_Y_OFFSET_32(guly);		\
	    } else {							\
		/* top of glyph is outside screen, clip it */		\
		height += guly;						\
		gaddr = (Unsgn32 *) ((Unsgn32)gaddr + (-guly * glb));	\
		dst_addr = gt_fb;					\
	    }								\
	    /* clip to right edge of rectangle */			\
	    if (glrx > gshlrx)						\
		width -= glrx - gshlrx;					\
	}								\
									\
	while (height-- > 0) {						\
	    nxt_gaddr = (Unsgn32 *) ((Unsgn32)gaddr + glb);		\
	    nxt_dst_addr = dst_addr + dlw;				\
	    if ((w = ((Unsgn32)gaddr & 3)) > 0) {			\
		gaddr = (Unsgn32 *) ((Unsgn32)gaddr & ~3L);		\
		w <<= 3;						\
		dest_first_x = dest_left_x - w;				\
		w += width;						\
	    } else {							\
		dest_first_x = dest_left_x;				\
		w = width;						\
	    }								\
	    if ((CLIPPING) && (dest_first_x < 0)) {			\
		/* glyph is at left edge of frame buffer - clip */	\
		Sgn32	nskip = -dest_first_x >> 5;			\
		Unsgn32 src;						\
									\
		if (nskip > 0) {					\
		    gaddr += nskip;					\
		    dest_first_x += nskip << 5;				\
		    w -= nskip << 5;					\
		}							\
		src = *gaddr++ << -dest_first_x;			\
                /*                                                      \
                 * don't need to touch stencil mask because             \
                 * glyphs are rendered with GT_TRANSPARANT_STENCIL     \
		 * and bits shifted in from right are zeros		\
                 */                                                     \
		GT_FB_ST_32(dst_addr, src);				\
		dest_first_x += 32;					\
		w -= 32;						\
	    }								\
	    dst_addr += dest_first_x;					\
									\
	    while (w > 0) {						\
		GT_FB_ST_32_INCREMENT(dst_addr, *gaddr++, 32);		\
		w -= 32;						\
	    } 								\
	    gaddr = nxt_gaddr;						\
	    dst_addr = nxt_dst_addr;					\
	}								\
  }


/*
 * GT_Fill_Glyph_Opt32_1_N
 *
 * Fill glyphs between 1 and 32 pixels wide.
 *
 * The boolean CLIPPING is intended to be a compile time switch.
 * If true, range checking is applied to insure that all writes are inside 
 * the frame buffer. If CLIPPING is false we assume that the glyph
 * is completely on the screen and no checks are done
 * Notes:
 *      glyphs that extend past the right edge of the frame buffer will
 *      result in stencil mode writes to pixels past the right edge.
 *      These writes will be clipped by the view clip bounds
 */

#define GT_Fill_Glyph_Opt32_1_N(CLIPPING)				\
  {									\
FAST	Unsgn32	*gaddr = (Unsgn32 *) ((Unsgn32) (glyph + 1) & ~3L);	\
FAST	Unsgn32	gw;							\
FAST	Sgn32	height = glyph->gl_HEIGHT;				\
FAST	Unsgn32	*daddr;							\
	Unsgn32 glb = glyph->gl_LINEBYTES;				\
									\
	if (!CLIPPING ) {						\
	    daddr = gt_fb + GT_Y_OFFSET_32(guly) + gulx;		\
	} else {							\
	    /*								\
	     * Since we are clipping this glyph we will check 		\
	     * boundaries before calculating destination addresses	\
	     */								\
	    int	dst_y_offset;						\
									\
	    /*								\
	     * clip to bottom of shape to protect against the bottom 	\
	     * of the screen						\
	     */								\
	    if (glry > gshlry)						\
		height -= glry - gshlry;				\
									\
	    if (guly >= 0) {						\
		dst_y_offset = GT_Y_OFFSET_32(guly);			\
	    } else {							\
		/*							\
		 * Top of the glyph is outside the screen		\
		 * Advance through the glyph until we are inside the 	\
		 * frame buffer with word aligned pointers or we run	\
		 * of glyph data					\
		 */							\
		height += guly; /* remember guly < 0 */			\
		dst_y_offset = 0;					\
		if (height > 0) { 					\
		    gaddr = (Unsgn32 *)((Unsgn32)gaddr + (-guly*glb));	\
									\
		    /* glyph pointer is updated, now check alignment */	\
		    if ((Unsgn32)gaddr & 3) {				\
			/*						\
			 * pointer was not aligned, write the unclipped \
			 * data in this glyph word and adjust the	\
			 * pointers and counters			\
			 */						\
			switch (glb) {					\
			case 4:			/* can't happen */	\
			    assert(((Unsgn32)gaddr & 3) == 0);		\
			    gaddr = (Unsgn32 *) ((Unsgn32)gaddr & ~3);	\
			    break; 					\
			case 2:						\
			    gaddr = (Unsgn32 *) ((Unsgn32)gaddr & ~3);	\
			    gw = *gaddr++ << 16;			\
			    if (gulx < 0) {				\
				gw <<= -gulx;				\
				GT_FB_ST_32(gt_fb, gw);		\
			    } else {					\
				daddr = gt_fb + gulx;			\
				GT_FB_ST_32(daddr, gw);		\
			    }						\
			    dst_y_offset = dlw;				\
			    height--;					\
			    break;					\
			case 1:						\
			{						\
			    int	 	todo = 4 - ((Unsgn32)gaddr & 3);\
			    Unsgn8	*p;				\
			    int		nshift;				\
									\
			    p = (Unsgn8 *) gaddr;			\
			    gaddr = (Unsgn32 *) ((Unsgn32)gaddr & ~3);	\
			    gaddr++;					\
									\
			    if (todo > height)				\
				todo = height; 				\
									\
			    if (gulx < 0) {				\
				nshift = -gulx; 			\
				assert(nshift < 8);			\
				daddr = gt_fb;				\
			    } else {					\
				nshift = 0;				\
				daddr = gt_fb + gulx;			\
			    }						\
			    height -= todo;				\
			    dst_y_offset = (todo*dlw);			\
									\
			    do {					\
				GT_FB_ST_8_INCREMENT(daddr,		\
					          *p++ << nshift, dlw);	\
			    } while (--todo > 0);			\
			    break;					\
		        }						\
			default:					\
			    break;	/* This should never happen */	\
			}						\
		    }							\
		}							\
	    }								\
	    if (gulx >= 0)						\
		daddr = gt_fb + dst_y_offset + gulx;			\
	    else							\
		daddr = gt_fb + dst_y_offset;				\
	}								\
									\
	if (!(CLIPPING) || (gulx >=0)) {				\
	    switch (glb) {						\
	    case 4:							\
		while (height >= 8) {					\
		    GT_FB_ST_32_INCREMENT(daddr, *gaddr++, dlw);	\
		    GT_FB_ST_32_INCREMENT(daddr, *gaddr++, dlw);	\
		    GT_FB_ST_32_INCREMENT(daddr, *gaddr++, dlw);	\
		    GT_FB_ST_32_INCREMENT(daddr, *gaddr++, dlw);	\
		    GT_FB_ST_32_INCREMENT(daddr, *gaddr++, dlw);	\
		    GT_FB_ST_32_INCREMENT(daddr, *gaddr++, dlw);	\
		    GT_FB_ST_32_INCREMENT(daddr, *gaddr++, dlw);	\
		    GT_FB_ST_32_INCREMENT(daddr, *gaddr++, dlw);	\
		    height -= 8;					\
		}							\
		switch(height) {					\
		case 7:							\
		    GT_FB_ST_32_INCREMENT(daddr, *gaddr++, dlw);	\
		case 6:							\
		    GT_FB_ST_32_INCREMENT(daddr, *gaddr++, dlw);	\
		case 5:							\
		    GT_FB_ST_32_INCREMENT(daddr, *gaddr++, dlw);	\
		case 4:							\
		    GT_FB_ST_32_INCREMENT(daddr, *gaddr++, dlw);	\
		case 3:							\
		    GT_FB_ST_32_INCREMENT(daddr, *gaddr++, dlw);	\
		case 2:							\
		    GT_FB_ST_32_INCREMENT(daddr, *gaddr++, dlw);	\
		case 1:							\
		    GT_FB_ST_32_INCREMENT(daddr, *gaddr++, dlw);	\
		case 0:							\
		    break;						\
		}							\
		break;							\
									\
	    case 2: 							\
		while (height >= 8) {					\
		    gw = *gaddr++;					\
		    GT_FB_ST_16_INCREMENT(daddr, gw>>16, dlw);		\
		    GT_FB_ST_16_INCREMENT(daddr, gw, dlw);		\
		    gw = *gaddr++;					\
		    GT_FB_ST_16_INCREMENT(daddr, gw>>16, dlw);		\
		    GT_FB_ST_16_INCREMENT(daddr, gw, dlw);		\
		    gw = *gaddr++;					\
		    GT_FB_ST_16_INCREMENT(daddr, gw>>16, dlw);		\
		    GT_FB_ST_16_INCREMENT(daddr, gw, dlw);		\
		    gw = *gaddr++;					\
		    GT_FB_ST_16_INCREMENT(daddr, gw>>16, dlw);		\
		    GT_FB_ST_16_INCREMENT(daddr, gw, dlw);		\
		    height -= 8;					\
		}							\
		switch(height >> 1) {					\
		case 3:							\
		    gw = *gaddr++;					\
		    GT_FB_ST_16_INCREMENT(daddr, gw>>16, dlw);		\
		    GT_FB_ST_16_INCREMENT(daddr, gw, dlw);		\
		case 2:							\
		    gw = *gaddr++;					\
		    GT_FB_ST_16_INCREMENT(daddr, gw>>16, dlw);		\
		    GT_FB_ST_16_INCREMENT(daddr, gw, dlw);		\
		case 1:							\
		    gw = *gaddr++;					\
		    GT_FB_ST_16_INCREMENT(daddr, gw>>16, dlw);		\
		    GT_FB_ST_16_INCREMENT(daddr, gw, dlw);		\
		case 0:							\
		    break;						\
		}							\
		if (height & 1) /* was an odd # of lines remaining */	\
		    GT_FB_ST_16_INCREMENT(daddr, *gaddr>>16, dlw);	\
		break;							\
									\
	    case 1: 							\
		while (height >= 4) {					\
		    gw = *gaddr++;					\
		    GT_FB_ST_8_INCREMENT(daddr, gw>>24, dlw);		\
		    GT_FB_ST_8_INCREMENT(daddr, gw>>16, dlw);		\
		    GT_FB_ST_8_INCREMENT(daddr, gw>>8, dlw);		\
		    GT_FB_ST_8_INCREMENT(daddr, gw, dlw);		\
		    height -= 4;					\
		}							\
									\
		if (height) {						\
		    gw = *gaddr++;					\
		    GT_FB_ST_8_INCREMENT(daddr, gw>>24, dlw);		\
		    if (--height) {					\
			GT_FB_ST_8_INCREMENT(daddr, gw>>16, dlw);	\
			if (--height)					\
			    GT_FB_ST_8_INCREMENT(daddr, gw>>8, dlw);	\
		    } 							\
		} 							\
		break;							\
									\
	    default:							\
		break;							\
	    }	/* switch (glb) */					\
									\
	} else { 			/* CLIPPING && gulx < 0 */	\
	    int ns = -gulx; /* number of bits to shift the glyph data */\
									\
	    switch (glb) {						\
	    case 4:							\
		assert(ns < 32);					\
		while (height-- > 0)					\
		    GT_FB_ST_32_INCREMENT(daddr, *gaddr++<<ns, dlw);	\
		break;							\
	    case 2:							\
		assert(ns < 16);					\
		while (height >= 2) {					\
		    gw = *gaddr++ << ns;				\
		    GT_FB_ST_16_INCREMENT(daddr, gw>>16, dlw);		\
		    GT_FB_ST_16_INCREMENT(daddr, gw, dlw);		\
		    height -= 2;					\
		}							\
		if (height) {						\
		    gw = *gaddr >> (16 - ns);				\
		    GT_FB_ST_16_INCREMENT(daddr, gw, dlw);		\
		}							\
		break;							\
	    case 1:							\
		assert(ns < 8);						\
		while (height >= 4) {					\
		    gw = *gaddr++ << ns;				\
		    GT_FB_ST_8_INCREMENT(daddr, gw>>24, dlw);		\
		    GT_FB_ST_8_INCREMENT(daddr, gw>>16, dlw);		\
		    GT_FB_ST_8_INCREMENT(daddr, gw>>8, dlw);		\
		    GT_FB_ST_8_INCREMENT(daddr, gw, dlw);		\
		    height -= 4;					\
		}							\
									\
		if (height) {						\
		    gw = *gaddr++ << ns;				\
		    GT_FB_ST_8_INCREMENT(daddr, gw>>24, dlw);		\
		    if (--height) {					\
			GT_FB_ST_8_INCREMENT(daddr, gw>>16, dlw);	\
			if (--height)					\
			    GT_FB_ST_8_INCREMENT(daddr, gw>>8, dlw);	\
		    } 							\
		} 							\
		break;							\
	    default:							\
		break;							\
	    }								\
	}								\
  }	/* GT_Fill_Glyph_Opt32_1_N */

#endif	/* _LIBSHAPES_DD_GT_GLY_MAC_H */
