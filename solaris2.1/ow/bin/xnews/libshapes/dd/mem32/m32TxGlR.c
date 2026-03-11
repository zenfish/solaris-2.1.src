#ident "@(#)m32TxGlR.c	23.2 91/07/08 LIBSHAPES_DD_MEM32 SMI"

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
 *	@@@@@ @@@@@ @   @ @@@@@  @    @   @   @  @   @  @@@   @@@
 *	  @   @      @ @  @      @    @   @  @@   @ @      @     @
 *	  @   @@@@    @   @  @@  @     @ @    @    @    @@@   @@@
 *	  @   @      @ @  @   @  @      @     @   @ @      @ @
 *        @   @@@@@ @   @ @@@@@  @@@@@  @    @@@ @   @  @@@  @@@@
 *
 *	Rendering routines for 2D raster glyph texturing.
 *
 ****/
#include "di/shapes.h"
#include "sh_CTX.h"
#include "mem/gly_typ.h"
#include "mem/rop_all.h"


/*
 * Mem_Tex_Glyph_1_32_32(mgs)
 *
 *          Copy pixels from 32 bit deep texture map region to 32 bit deep
 *	destination region through a 1 bit deep glyph mask which acts as an
 *	additional clip mask.  Always copies from left to right.  This routine
 *	operates on 32 bits simultaneously and assures proper
 *	allignment for allignment sensitive machine architectures.
 *
 */
Mem_Tex_Glyph_1_32_32(mgs)
/*	--needs--		*/
FAST	SH_MEM_GLY_SETUP *mgs;	/* memory glyph rendering setup structure */
{								
#ifdef	BIT_PLANE
FAST	Unsgn32	mask = mgs->plane_mask;
#else	/* BIT_PLANE */
	Unsgn32	mask;
#endif	/* BIT_PLANE */
FAST	Unsgn32	*fill_adr,*dst_lft_adr,*dst_rht_adr;
FAST	Unsgn32	*gly_int;
FAST	Unsgn32	gly_pxls,gly_mask,fill_count;
	Sgn32	cur_fill_y = mgs->fill_frst_y;
FAST	Sgn16	n = mgs->dst_last_y - mgs->dst_frst_y;

	while (--n >= 0)
	{
	    fill_adr = (Unsgn32 *) mgs->fill_strt_adr;
	    fill_count = mgs->fill_strt_width;
	    dst_lft_adr = (Unsgn32 *) mgs->dst_lft_adr;
	    dst_rht_adr = (Unsgn32 *) mgs->dst_rht_adr;
	    gly_int = (Unsgn32 *) ((Unsgn32) mgs->gly_lft_adr & ~3L);
	    gly_pxls = *gly_int++;
#ifdef	i386
	    gly_mask = mgs->gly_lft_mask
			<< (((Unsgn32) mgs->gly_lft_adr & 3L) << 3);
#else	/* i386 */
	    gly_mask = mgs->gly_lft_mask
			>> (((Unsgn32) mgs->gly_lft_adr & 3L) << 3);
#endif	/* i386 */								
	    while (dst_lft_adr <= dst_rht_adr)				
	    {							
	        while ((dst_lft_adr <= dst_rht_adr) && (fill_count > 0))
	        {							
	    	    if (gly_pxls & gly_mask)
			Set_Pixel(*fill_adr,dst_lft_adr,mask,mgs->rop);
	    	    fill_adr++;
	    	    dst_lft_adr++;
#ifdef	i386
	    	    if (!(gly_mask <<= 1))				
	    	    {						
		        gly_mask = 0x01;
		        gly_pxls = *gly_int++;
	   	    }						
#else	/* i386 */
	    	    if (!(gly_mask >>= 1))				
	    	    {						
		        gly_mask = 0x80000000;
		        gly_pxls = *gly_int++;
	   	    }						
#endif	/* i386 */
		    --fill_count;
	        }							
	        if (fill_count <= 0)					
	        {							
		    fill_count = mgs->fill_width;
		    fill_adr = (Unsgn32 *) mgs->fill_lft_adr;
	        }							
	    }							
	    if (++cur_fill_y >= mgs->fill_height)
	    {
	        cur_fill_y = 0;
	        mgs->fill_lft_adr = mgs->fill_base_adr;
	        mgs->fill_strt_adr = (Unsgn8 *) ((Unsgn32) mgs->fill_lft_adr
					+ (mgs->fill_strt_x << 2));
	    }
	    else
	    {
	        mgs->fill_strt_adr += mgs->fill_linebytes;
	        mgs->fill_lft_adr += mgs->fill_linebytes;
	    }
	    mgs->gly_lft_adr += mgs->gly_linebytes;
	    mgs->dst_lft_adr += mgs->dst_linebytes;
	    mgs->dst_rht_adr += mgs->dst_linebytes;
	}  	
}
