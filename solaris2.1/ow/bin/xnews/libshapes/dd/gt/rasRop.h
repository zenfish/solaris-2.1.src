#ident "@(#)rasRop.h 1.20 92/04/15 LIBSHAPES_DD_GT SMI"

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


#ifndef _LIBSHAPES_DD_GT_RAS_ROP_H
#define _LIBSHAPES_DD_GT_RAS_ROP_H

/* Macros for copying, filling, and texturing gt rasters */

/*
 * GT_Copy_Rectangle
 *	Copies rectangle with both source and destination on the GT screen
 *	The  upper left corner of the source rectangle is (sulx,suly)
 *	(dulx, duly) and (dlrx, dlry) are the coordinates of the corners of
 *	the destination SHAPE rectangle
 *	The coordinates of the rectangle that is drawn are (dulx, duly)
 *	and (dlrx-1, dlry-1)
 */

/*
 * Hardware bug requires that block copy width be a multiple of 15 pixels
 * We work around this by setting the width to a multiple of 15 and use
 * the view clip bounds to insure that only the desired pixels are modified
 */
#define GT_COPY_HW_BUGFIX 15

#define GT_Copy_Rectangle(SULX, SULY, DULX, DULY, DLRX, DLRY) 	\
         do {                                                   \
	    Unsgn32	dir;					\
	    Unsgn32	sulx = (SULX);				\
	    Unsgn32	suly = (SULY);				\
	    Unsgn32	dulx = (DULX);				\
	    Unsgn32	duly = (DULY);				\
	    Unsgn32	dlrx = (DLRX);				\
	    Unsgn32	dlry = (DLRY);				\
	    Unsgn32	w;					\
	    Unsgn32	h;					\
	    Unsgn32	extra;					\
								\
	    w = dlrx - dulx;					\
	    h = dlry - duly;					\
	    extra = w % GT_COPY_HW_BUGFIX;			\
									\
	    if (extra) {						\
		/* make width a multiple of GT_COPY_HW_BUGFIX */	\
		extra = GT_COPY_HW_BUGFIX - extra;			\
		w += extra;						\
	    }								\
									\
	    if ((duly) > (suly)) {					\
		dir = GT_COPY_RIGHT_TO_LEFT;				\
	    } else if ((duly) < (suly)) {				\
		dir = GT_COPY_LEFT_TO_RIGHT;				\
	    } else if ((dulx) > (sulx)) {				\
		dir = GT_COPY_RIGHT_TO_LEFT;				\
	    } else {							\
		dir = GT_COPY_LEFT_TO_RIGHT;				\
	    }								\
									\
	    gt_set_view_clip_x_bounds(gtc, dulx, dlrx-1, gtsp);  	\
									\
	    gt_fe_hold(gtc);						\
	    gt_stall_rp(gtc);						\
            gt_set_copy_dir_size(gtc, w, h, dir);        		\
									\
            if( dir == GT_COPY_LEFT_TO_RIGHT ) {			\
                gt_set_copy_source(gtc,src_plane_group, sulx, suly);	\
		gt_wait_fe_hold_ack(gtc, gtsp);				\
                gt_copy_rectangle(gtc,dst_plane_group, dulx, duly); 	\
            } else {							\
                gt_set_copy_source(gtc, src_plane_group,		\
			    sulx + w - 1, suly + h - 1);		\
		gt_wait_fe_hold_ack(gtc, gtsp);				\
                gt_copy_rectangle(gtc,dst_plane_group, dlrx+extra-1,	\
			dlry-1); 					\
            }                                                           \
	    gt_unstall_rp(gtc);						\
            gt_wait_for_pixel_formatter(gtc, gtsp);			\
	    gt_fe_release(gtc, gtsp);					\
	} while (0)

/*
 * GT_Copy_Rectangle_Stereo
 * Workaround for a bug in the hardware feature which was supposed to allow
 * both stereo views to be copied at once.
 * The fix is copy the left eye, then copy the right eye, then set the
 * mode back
 */
#define GT_Copy_Rectangle_Stereo(sULX, sULY, dULX, dULY, dLRX, dLRY) 	\
	do {								\
	     gt_set_stereo_control(gtc, HKPP_SC_STEREO | HKPP_SC_LEFT, gtsp); \
	     GT_Copy_Rectangle(sULX, sULY, dULX, dULY, dLRX, dLRY); 	\
	     gt_set_stereo_control(gtc, HKPP_SC_STEREO | HKPP_SC_RIGHT, gtsp); \
	     GT_Copy_Rectangle(sULX, sULY, dULX, dULY, dLRX, dLRY);	\
	     gt_set_stereo_control(gtc, HKPP_SC_MONO, gtsp);\
	} while(0)

/*
 * GT_Copy_Rectangle_Interchannel
 *
 * Copy from an 8 bit GT RASTER in one channel (red, green, blue, alpha)
 * to a RASTER in another channel using an intermediate scanline buffer
 */
#define GT_Copy_Rectangle_Interchannel(sulx, suly, dulx, duly, dlrx, dlry) \
         do {                                                           \
	    int		width  = (dlrx) - (dulx);			\
	    int		height = (dlry) - (duly);			\
		                                                        \
	    Unsgn8	*src_line, *dst_line, *buf_line;		\
	    int	j;							\
									\
	    src_line = src_raster->RAS_DATA + GT_Y_OFFSET_8(suly) + (sulx);\
	    dst_line = dst_raster->RAS_DATA + GT_Y_OFFSET_8(duly) + (dulx);\
	    buf_line = copy_buffer + (sulx);				\
									\
	    for (j=0; j < height; j++) {				\
		gt_set_byte_mode_chan_select(gtc, src_chan, gtsp); \
		gt_set_buffer_select(gtc, src_buf, gtsp);	\
		xnewscopy((char*)buf_line, (char*)src_line, width);	\
									\
		gt_set_byte_mode_chan_select(gtc, dst_chan, gtsp);\
		gt_set_buffer_select(gtc, dst_buf, gtsp);	\
		xnewscopy((char*)dst_line, (char*)buf_line, width);	\
									\
		src_line += src_raster->RAS_LINEBYTES;			\
		dst_line += dst_raster->RAS_LINEBYTES;			\
	    }								\
    									\
	} while (0)

/*
 * GT_Copy_Rectangle_Interbuffer
 *
 * Copy from an 32 bit GT RASTER in one buffer
 * to a RASTER in another channel using an intermediate scanline buffer
 * Note: byte pointers are used throughout
 */
#define GT_Copy_Rectangle_Interbuffer(sulx, suly, dulx, duly, dlrx, dlry) \
         do {                                                           \
	    int		width  = (dlrx) - (dulx);			\
	    int		height = (dlry) - (duly);			\
		                                                        \
	    Unsgn8	*srcl, *dstl, *bufl;				\
	    int		slb = src_raster->RAS_LINEBYTES;		\
	    int		dlb = dst_raster->RAS_LINEBYTES;		\
	    int		j;						\
									\
	    srcl = src_raster->RAS_DATA + (suly)*slb + ((sulx)<<2);	\
	    dstl = dst_raster->RAS_DATA + (duly)*dlb + ((dulx)<<2);	\
	    bufl = copy_buffer + ((sulx) << 2);				\
	    width <<= 2; /* convert from pixels to bytes */		\
									\
	    for (j=0; j < height; j++) {				\
		gt_set_buffer_select(gtc, src_buf, gtsp);	\
		xnewscopy((char*)bufl, (char*)srcl, width);		\
									\
		gt_set_buffer_select(gtc, dst_buf, gtsp);	\
		xnewscopy((char*)dstl, (char*)bufl, width);		\
									\
		srcl += slb;						\
		dstl += dlb;						\
	    }								\
    									\
	} while (0)

/*
 * Copy_Rectangle_1_to_GT
 * 	Copies data from 1 bit fill raster to GT screen using stencil
 *	mode access
 *
 *	sulx is the x coordinate of upper left corner of the source rectangle.
 *	(dulx, duly) and (dlrx, dlry) are the
 *	coordinates of the destination shape rectangle.
 */

#define	Copy_Rectangle_1_to_GT(sulx, dulx, duly, dlrx, dlry)		\
{									\
FAST	Unsgn32	*nxt_src_data;						\
FAST	Unsgn32	*nxt_dst_data;						\
FAST	Sgn32	odd_cnt, dcnt;						\
	Sgn32	height = ((dlry) - (duly));				\
	Sgn32	width  = ((dlrx) - (dulx));				\
	Unsgn32	slb =  (Unsgn32)(sh_src_ras->RAS_LINEBYTES);		\
	Sgn32	cnt;							\
	Sgn32	dst_first_x = dulx;					\
									\
	/*								\
	 * set clip window to shape element used to avoid masking at	\
	 * the right edge of the shape					\
	 * -1s convert from shape to dest rectangle coordinates		\
	 */								\
	gt_set_view_clip_bounds(gtc, dulx, duly, dlrx-1, dlry-1, gtsp);\
									\
	if ((odd_cnt=((((Unsgn32)sh_src_data)&3)<<3) + ((sulx)&31)) > 0){\
	    sh_src_data = (Unsgn32 *) ((Unsgn32)sh_src_data & ~3L);	\
	    sh_dst_data -= odd_cnt;					\
	    dst_first_x -= odd_cnt;					\
	}								\
									\
	cnt = odd_cnt + width;						\
									\
	while (height-- > 0) {						\
	    nxt_src_data = (Unsgn32 *) ((Unsgn32)sh_src_data + slb);	\
	    nxt_dst_data = sh_dst_data + dlw;				\
	    dcnt = cnt;							\
									\
	    if (dst_first_x < 0) {					\
		/*							\
		 * first word is partially outside the frame buffer	\
		 * shift the source data over and write to first word	\
		 * on this scanline					\
		 * Don't need to set the stencil mask register because	\
		 * the stencil mode is transparant and unused bits	\
		 * in the source are 0 after shifting			\
		 */							\
		Unsgn32	stencil = *sh_src_data++;			\
		Unsgn32  *pD = sh_dst_data + (-dst_first_x);		\
									\
		assert(odd_cnt < 32);					\
		assert(dst_first_x > -32);				\
		GT_FB_ST_32(pD, stencil << odd_cnt);			\
		sh_dst_data += 32;					\
		dcnt -= 32;						\
	    }								\
									\
	    while (dcnt >= 128) {					\
		GT_FB_ST_32_INCREMENT(sh_dst_data, *sh_src_data++, 32);	\
		GT_FB_ST_32_INCREMENT(sh_dst_data, *sh_src_data++, 32);	\
		GT_FB_ST_32_INCREMENT(sh_dst_data, *sh_src_data++, 32);	\
		GT_FB_ST_32_INCREMENT(sh_dst_data, *sh_src_data++, 32);	\
	        dcnt -= 128;						\
	    }								\
									\
	    while (dcnt > 0) {						\
		GT_FB_ST_32_INCREMENT(sh_dst_data, *sh_src_data++, 32);	\
	        dcnt -= 32;						\
	    }								\
									\
	    sh_src_data = nxt_src_data;					\
	    sh_dst_data = nxt_dst_data;					\
	}								\
}


/*
 * GT_Tex_Raster_Opt_1_N
 *
 *      Copy pixels from 32 pixel wide 1 bit deep texture map to
 *	frame buffer.
 *	
 *
 */

#define GT_Tex_Raster_Opt_1_N						\
{									\
FAST	Sgn32	dcnt, n, rdl, rfl;					\
FAST	Unsgn32	fpxls;							\
FAST	Unsgn32	*fi = (Unsgn32 *) ((Unsgn32) fill_lft_adr & ~3L);	\
	Unsgn32	*fti = (Unsgn32 *) ((Unsgn32) fill_base_y_adr & ~3L);	\
	Unsgn32  *dst_adr, *dest_left_adr;				\
	Sgn32	cnt = (dst_right.x - dst_left.x) >> 5;			\
	Unsgn32	rclp = dst_left.x + 31;					\
									\
	gt_set_view_clip_x_bounds(gtc, dst_left.x, dst_right.x, gtsp);\
	if (rclp > dst_right.x) rclp = dst_right.x;			\
 									\
	rdl = y_max - dst_left.y;					\
	rfl = fh - fill.y;						\
									\
	dest_left_adr = gt_fb + GT_Y_OFFSET_32(dst_left.y)+dst_left.x;	\
	while (rdl) {							\
	    n = (rdl < rfl) ? rdl : rfl;				\
	    rdl -= n;							\
	    while (--n >= 0) {						\
		fpxls = *fi;						\
		if (fill.x > 0)	{					\
			fpxls <<= fill.x;				\
			fpxls |= (*fi >> (fw - fill.x));		\
		}							\
		dst_adr = dest_left_adr;				\
		dest_left_adr += dlw;					\
		dcnt = cnt;						\
		while (dcnt >= 4) {					\
		    GT_FB_ST_32_INCREMENT(dst_adr, fpxls, 32);		\
		    GT_FB_ST_32_INCREMENT(dst_adr, fpxls, 32);		\
		    GT_FB_ST_32_INCREMENT(dst_adr, fpxls, 32);		\
		    GT_FB_ST_32_INCREMENT(dst_adr, fpxls, 32);		\
		    dcnt -= 4;						\
		}							\
		while (dcnt-- >= 0) {					\
		    GT_FB_ST_32_INCREMENT(dst_adr, fpxls, 32);		\
		}							\
		fi = (Unsgn32 *) ((Unsgn32) fi + flb);			\
	    }								\
	    fi = fti;							\
	    rfl = fh;							\
	}								\
}

/*
 * GT_Tex_Raster_Narrow_1_N
 *
 *      Copy pixels from 1 bit deep texture map to frame buffer
 *	This routine has two conditions:
 *	    1. the width of the fill raster, fw, is less than 32 pixels
 *	    2. the width of the current destination clip rectangle
 *	       dst_right.x-dst_left.x is less than or equal to fw
 *	These conditions insure that all of the destination pixels can
 *	be rendered with one column of 32 bit stencil accesses
 *	These conditions are met when rendering to the cursor
 *	planes through the window plane group
 */

#define GT_Tex_Raster_Narrow_1_N 					\
{									\
FAST	Sgn32	n, rdl, rfl;						\
FAST	Unsgn32	fpxls;							\
FAST	Unsgn32	*fi = (Unsgn32 *) ((Unsgn32) fill_lft_adr & ~3L);	\
	Unsgn32	*fti = (Unsgn32 *) ((Unsgn32) fill_base_y_adr & ~3L);	\
	Unsgn32 *dst_adr; 						\
	Unsgn32	rclp = dst_left.x + 31;					\
									\
	gt_set_view_clip_x_bounds(gtc, dst_left.x, dst_right.x, gtsp);\
	if (rclp > dst_right.x) rclp = dst_right.x;			\
 									\
	rdl = y_max - dst_left.y;					\
	rfl = fh - fill.y;						\
									\
	dst_adr = gt_fb + GT_Y_OFFSET_32(dst_left.y) + dst_left.x;	\
	if (fill.x == 0) {						\
	    /* no wrapping of fill raster is required */		\
	    while (rdl) {						\
		n = (rdl < rfl) ? rdl : rfl;				\
		rdl -= n;						\
		while (n >= 4) {					\
		    GT_FB_ST_32_INCREMENT(dst_adr, *fi, dlw);		\
		    fi = (Unsgn32 *) ((Unsgn32) fi + flb);		\
		    GT_FB_ST_32_INCREMENT(dst_adr, *fi, dlw);		\
		    fi = (Unsgn32 *) ((Unsgn32) fi + flb);		\
		    GT_FB_ST_32_INCREMENT(dst_adr, *fi, dlw);		\
		    fi = (Unsgn32 *) ((Unsgn32) fi + flb);		\
		    GT_FB_ST_32_INCREMENT(dst_adr, *fi, dlw);		\
		    fi = (Unsgn32 *) ((Unsgn32) fi + flb);		\
		    n -= 4;						\
	        }							\
		while (--n >= 0) {					\
		    GT_FB_ST_32_INCREMENT(dst_adr, *fi, dlw);		\
		    fi = (Unsgn32 *) ((Unsgn32) fi + flb);		\
	        }							\
		fi = fti;						\
		rfl = fh;						\
	    }								\
	} else {							\
	    /* need to wrap the fill raster some */			\
	    while (rdl) {						\
		n = (rdl < rfl) ? rdl : rfl;				\
		rdl -= n;						\
		while (--n >= 0) {					\
		    fpxls = *fi;					\
		    if (fill.x > 0) {					\
			fpxls <<= fill.x;				\
			fpxls |= (*fi >> (fw - fill.x));		\
		    }							\
		    GT_FB_ST_32_INCREMENT(dst_adr, fpxls, dlw);		\
		    fi = (Unsgn32 *) ((Unsgn32) fi + flb);		\
		}							\
		fi = fti;						\
		rfl = fh;						\
	    }								\
	}								\
}
 


/*
 * GT_Tex_Raster_1_N
 *
 *      Copy pixels from 1 bit deep texture map to 8 bit deep destination
 *	region. This version puts no special requirements on the width
 *	of the fill raster.
 *	Always copies top to bottom, left to right.  This routine
 *	operates on 32 bits simultaneously.
 *
 */
#define GT_Tex_Raster_1_N 						\
{									\
FAST	Unsgn32	*fi = (Unsgn32 *) ((Unsgn32) fill_strt_adr & ~3L);	\
	Unsgn32	*fti = (Unsgn32 *) (((Unsgn32) fill_base_y_adr 		\
					+ (fill_strt.x >> 3)) & ~3L);	\
	Unsgn32	*fill_lft_int = (Unsgn32 *)				\
					((Unsgn32) fill_lft_adr & ~3L);	\
	Unsgn32	*fill_strt_int;						\
	Unsgn32	*dest_left_adr = gt_fb + GT_Y_OFFSET_32(dst_left.y);	\
FAST	Unsgn32	*di;							\
FAST	Sgn32	fill_cnt = fw - (fill.x & ~31);				\
FAST	Sgn32	n ; 	/* y loop counters: num lines */		\
FAST    Sgn32	rdl;	/* dest lines to do */				\
FAST	Sgn32	rfl;	/* fill lines left */				\
FAST	Sgn32	lpxl, npxl, rclp;					\
	Unsgn32	fill_lft_skew;						\
	Sgn32	lclp;							\
	Unsgn32	write_mask;						\
									\
	fill_lft_skew = fill_base_x & 0x1F;				\
	fill_strt_int = fi;						\
	/* align destination with fill raster */			\
	lpxl = dst_left.x - (fill_strt.x & 0x1F);			\
	lclp = dst_left.x;						\
	gt_set_view_clip_x_bounds(gtc, lclp, dst_right.x, gtsp); \
									\
	while (lpxl <= dst_right.x) {					\
	    if (fill_cnt >= 32) {					\
	        rclp = lpxl + 31;					\
		write_mask = 0xFFFFFFFF;				\
            } else {							\
                rclp = lpxl + fill_cnt - 1;				\
		assert(fill_cnt > 0);					\
		write_mask = gt_stencil_mask(fill_cnt);			\
            }								\
	    if (rclp > dst_right.x) rclp = dst_right.x;			\
	    if (rclp >= lclp) {						\
		rdl =  y_max - dst_left.y; 				\
		rfl = fh - fill.y;					\
		if (lpxl >= 0) {					\
		    di = dest_left_adr + lpxl;				\
		    gt_set_stencil_write_mask(gtc, write_mask, gtsp);\
									\
		    while (rdl) {					\
			n = (rdl < rfl) ? rdl : rfl;			\
			rdl -= n;					\
			while (--n >= 0) {				\
			    GT_FB_ST_32_INCREMENT(di, *fi, dlw);	\
			    fi = (Unsgn32 *) ((Unsgn32) fi + flb);	\
			}						\
			fi = fti;	/* wrap in y */			\
			rfl = fh;					\
		    }							\
		} else {						\
		    /*							\
		     * part of destination column is outside of		\
		     * the frame buffer, must do it the hard way	\
		     * Read source, shift, and mask			\
		     */							\
		    int		nbits = -lpxl;				\
									\
		    assert(nbits < 32);					\
									\
		    di = dest_left_adr;					\
		    gt_set_stencil_write_mask( gtc, 			\
					       write_mask<<nbits, 	\
					       gtsp);		\
									\
		    while (rdl) {					\
			n = (rdl < rfl) ? rdl : rfl;			\
			rdl -= n;					\
			while (--n >= 0) {				\
			    GT_FB_ST_32_INCREMENT(di, *fi<<nbits, dlw);	\
			    fi = (Unsgn32 *) ((Unsgn32) fi + flb);	\
			}						\
			fi = fti;	/* wrap in y */			\
			rfl = fh;					\
		    }							\
		}							\
	    }								\
	    if (fill_cnt < 32) npxl = lpxl + fill_cnt;			\
	    else npxl = lpxl + 32;					\
	    fill_cnt -= (npxl - lpxl);					\
	    lpxl = npxl;						\
	    if (fill_cnt > 0) {						\
		fti++;							\
		fi = ++fill_strt_int;					\
	    } else {							\
		fti = (Unsgn32 *) (Unsgn32)fill_base_y_adr;		\
		fill_strt_int = fill_lft_int;				\
		fi = fill_strt_int;					\
		fill_cnt = fw;						\
		if (fill_lft_skew) {					\
		    lclp = lpxl;					\
		    gt_set_view_clip_x_bounds( gtc,			\
					       lclp, dst_right.x, 	\
					       gtsp);		\
		    lpxl -= fill_lft_skew;				\
		}							\
	    }								\
	}								\
}

/*
 * GT_Stencil_Fill_Rectangle
 *	fills a rectangle on the GT using stencil mode writes
 *
 *	Limitation: Corners of rectangle must be inside the frame buffer
 *	    All current consumers of Fill_Rectangle meet this
 *	    requirement: FILL_SHAPE, sh_gt_DC_Vectors, and shape_raster
 *
 *	Assumes stencil write mask is ~0 and stencil transparency flag is
 *	set to transparent The last word on each scanline is masked using
 *	src data + transparancy instead of stencil mask
 */

#define GT_Stencil_Fill_Rectangle(x, y, width, height) 			\
{									\
	Unsgn32	*dst_left;						\
	Unsgn32	*dst_adr;						\
	int	nwords;							\
	Unsgn32	last_word_mask;						\
	int	h = height;						\
									\
	nwords = ((width) + 31) >> 5;					\
									\
	dst_left = gt_fb + GT_Y_OFFSET_32(y) + (x);			\
	last_word_mask = gt_stencil_mask((width) & 31);			\
									\
	while (h-- > 0) {						\
		dst_adr = dst_left;					\
		dst_left += GT_STENCIL_LINEWORDS;			\
									\
		while (nwords > 8) {					\
		    GT_FB_ST_32_INCREMENT(dst_adr, ~0, 32);		\
		    GT_FB_ST_32_INCREMENT(dst_adr, ~0, 32);		\
		    GT_FB_ST_32_INCREMENT(dst_adr, ~0, 32);		\
		    GT_FB_ST_32_INCREMENT(dst_adr, ~0, 32);		\
		    GT_FB_ST_32_INCREMENT(dst_adr, ~0, 32);		\
		    GT_FB_ST_32_INCREMENT(dst_adr, ~0, 32);		\
		    GT_FB_ST_32_INCREMENT(dst_adr, ~0, 32);		\
		    GT_FB_ST_32_INCREMENT(dst_adr, ~0, 32);		\
		    nwords -= 8;					\
		}							\
		switch (nwords) {					\
		case	8:						\
			GT_FB_ST_32_INCREMENT(dst_adr, ~0, 32);		\
		case	7:						\
			GT_FB_ST_32_INCREMENT(dst_adr, ~0, 32);		\
		case	6:						\
			GT_FB_ST_32_INCREMENT(dst_adr, ~0, 32);		\
		case	5:						\
			GT_FB_ST_32_INCREMENT(dst_adr, ~0, 32);		\
		case	4:						\
			GT_FB_ST_32_INCREMENT(dst_adr, ~0, 32);		\
		case	3:						\
			GT_FB_ST_32_INCREMENT(dst_adr, ~0, 32);		\
		case	2:						\
			GT_FB_ST_32_INCREMENT(dst_adr, ~0, 32);		\
		case	1:						\
			GT_FB_ST_32(dst_adr, last_word_mask);		\
		}							\
	}								\
}

#define gt_clip(_first, _size, _min, _max)				\
	    do {							\
		if ((_first) > (_max)) {				\
		    (_size) = 0;					\
		} else {						\
		    if ((_first) < (_min)) {				\
			(_size) -= (_min) - (_first);			\
			(_first) = (_min);				\
		    } 							\
		    if (((_first) + (_size) - 1) > (_max)) {		\
			(_size) -= ((_first) + (_size) - 1) - (_max);	\
		    }							\
		}							\
	    } while (0)

#endif /* _LIBSHAPES_DD_GT_RAS_ROP_H */
