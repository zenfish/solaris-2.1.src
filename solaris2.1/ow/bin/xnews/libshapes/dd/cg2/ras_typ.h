#ident "@(#)ras_typ.h	23.3 91/07/07 LIBSHAPES_DD_CG2 SMI"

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
 * This file contains definitions for all data structures specific
 * to cg2 raster rendering for the Shapes library.
 *
 */

typedef	struct {
    Unsgn32	dst_linebytes;		/* destination raster scanline bytes */
    Unsgn32	recalc_dst_masks;	/* dest masks need recalc flag */
    Unsgn32	fill_linebytes; 	/* fill raster scanline byte count */
    Unsgn8	*dst_y_adr;		/* address of destination scanline */
    Unsgn8	*dst_lft_adr;		/* address of left destination pixel */
    Unsgn8	*dst_rht_adr;		/* address of right destination pxl */
    Unsgn8	*fill_base_y_adr;	/* addr of fill raster base scanline */
    Unsgn8	*fill_strt_y_adr;	/* addr of fill raster strt scanline */
    Unsgn8	*fill_base_adr;		/* address of fill raster base pxl */
    Unsgn8	*fill_lft_adr;		/* address of fill raster left pixel */
    Unsgn8	*fill_strt_adr;		/* address of fill raster start pxl */
    Unsgn8	*fill_rht_adr;		/* address of fill raster right pxl */
    Unsgn32	dst_lft_mask;		/* bit mask of left destination pxl */
    Unsgn32	dst_lft_skew;		/* bit skew of left destination pxl */
    Unsgn32	dst_rht_mask;		/* bit mask of right destination pxl */
    Unsgn32	dst_rht_skew;		/* bit skew of right destination pxl */
    Unsgn32	fill_base_mask;		/* bit mask of fill raster base pxl */
    Unsgn32	fill_lft_skew;		/* bit skew of fill raster left pxl */
    Unsgn32	fill_lft_mask;		/* bit mask of fill raster left pxl */
    Unsgn32	fill_strt_skew;		/* bit skew of fill raster start pxl */
    Unsgn32	fill_strt_mask;		/* bit mask of fill raster start pxl */
    Unsgn32	dst_width;		/* destination raster pixel width */
    Unsgn32	dst_frst_y;		/* destination raster starting y */
    Unsgn32	dst_last_y;		/* destination raster final y */
    Unsgn32	fill_prev_y;		/* fill raster previous starting y */
    Unsgn32	fill_frst_y;		/* fill raster starting y */
    Unsgn32	fill_base_x;		/* fill raster base x */
    Unsgn32	fill_strt_x;		/* fill raster starting x */
    Sgn32	y_direction;		/* 1=Top to Bottom,-1=Bottom to Top */
    Sgn32	x_direction;		/* 1=Left to Right,-1=Right to Left */
    Unsgn32	fill_width;		/* fill raster usable pixel width */
    Unsgn32	fill_height;		/* fill raster usable pixel height */
    Unsgn32	fill_strt_width;	/* fill raster starting pixel width */
    Unsgn32	fgnd_color;		/* destination raster forgrnd color */
    Unsgn32	bknd_color;		/* destination raster backgrnd color */
    Unsgn32	fill_plane_mask;	/* fill raster plane mask */
    Unsgn16	*prime;			/* cg2 prime register */
    Unsgn8	*cg;			/* pointer to base of cg2 */
} SH_CG2_RAS_SETUP;
