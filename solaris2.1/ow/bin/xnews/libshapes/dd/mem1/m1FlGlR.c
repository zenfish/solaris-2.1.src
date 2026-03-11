#ifndef lint
static char sccsid[] = "@(#)m1FlGlR.c 23.1 90/03/22 Copyright 1988 Sun Micro";
#endif
/****
 *
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 *
 *	@@@@@  @@@  @     @@@@@  @    @   @   @   @
 *	@       @   @     @      @    @   @  @@  @@
 *	@@@@    @   @     @  @@  @     @ @    @   @
 *	@       @   @     @   @  @      @     @   @
 *	@      @@@  @@@@@ @@@@@  @@@@@  @    @@@ @@@
 *
 *	Rendering routine for 2D glyph solid fill
 *
 ****/
#include "di/shapes.h"
#include "sh_CTX.h"
#include "mem/gly_typ.h"
#include "mem/rop_all.h"

/*
 * Mem_Fill_Glyph_1_1(mgs)
 *
 *          Fill destination region using glyph as a clip mask.  Optimized for
 *	1 bit deep pixels.  Always fills from left to right.  This routine
 *	operates on 32 bits simultaneously and assures proper allignment
 *	for allignment sensitive machine architectures.
 *
 *	Local variable definitions
 *		gly_int		= current glyph address pointer (integer)
 *		dst_lft		= current destination address pointer (integer)
 *		dst_rht		= pointer to final integer on dest scanline
 *		fg_clr		= integer 0 or -1 depending on value of color
 *		gly_pxls  	= 32 pixel portion of glyph pattern
 */
Mem_Fill_Glyph_1_1(mgs)
/*	--needs--		*/
FAST	SH_MEM_GLY_SETUP *mgs;	/* memory glyph rendering setup structure */
{
FAST	Unsgn32	*dst_lft,*dst_rht,*gly_int;
FAST	Sgn32	gly_shft;
FAST	Unsgn32	fg_clr = mgs->fgnd_color ? ~0 : 0;
FAST	Unsgn32 	dst_mask,gly_pxls;
FAST	Unsgn32	lft_mask,rht_mask;
FAST	Sgn16	n = mgs->dst_last_y - mgs->dst_frst_y;
	Unsgn32	dst_lft_mask;
	Unsgn32	recalc_dst_masks = mgs->recalc_dst_masks;
	Unsgn32	recalc_gly_shft = mgs->recalc_gly_shft;
	Unsgn32	dst_skew, gly_skew;
	Unsgn32	pre_read;

	while (--n >= 0)
	{
	    dst_lft = (Unsgn32 *) ((Unsgn32) mgs->dst_lft_adr & ~3L);
	    dst_rht = (Unsgn32 *) ((Unsgn32) mgs->dst_rht_adr & ~3L);
	    gly_int = (Unsgn32 *) ((Unsgn32) mgs->gly_lft_adr & ~3L);

	    if (recalc_dst_masks)
	    {
		--recalc_dst_masks;
		recalc_gly_shft++;
#ifdef	i386
		dst_skew = (((Unsgn32) mgs->dst_lft_adr & 3L) << 3);
	      	dst_lft_mask = (Unsgn32) mgs->dst_lft_mask << dst_skew;
		dst_skew += mgs->dst_lft_skew;
		lft_mask = -dst_lft_mask;
		rht_mask = (Unsgn32) mgs->dst_rht_mask
			<< (((Unsgn32) mgs->dst_rht_adr & 3L) << 3);
		rht_mask |= (rht_mask - 1);
	    }		
	    if (recalc_gly_shft)
	    {
		--recalc_gly_shft;
		gly_skew = (((Unsgn32) mgs->gly_lft_adr & 3L) << 3)
				+ mgs->gly_lft_skew;
	        gly_shft = dst_skew - gly_skew;
		if (gly_shft < 0)
		{
		    gly_shft += 32;
		    pre_read = ~0;
		}
		else pre_read = 0;
	    }
#else	/* i386 */
		dst_skew = ((3 - ((Unsgn32) mgs->dst_lft_adr & 3L)) << 3);
	      	dst_lft_mask = (Unsgn32) mgs->dst_lft_mask << dst_skew;
		dst_skew += mgs->dst_lft_skew;
		lft_mask = dst_lft_mask | (dst_lft_mask - 1);
		rht_mask = -((Unsgn32) mgs->dst_rht_mask
			<< ((3 - ((Unsgn32) mgs->dst_rht_adr & 3L)) << 3));
	    }		
	    if (recalc_gly_shft)
	    {
		--recalc_gly_shft;
		gly_skew = ((3 - ((Unsgn32) mgs->gly_lft_adr & 3L)) << 3)
				+ mgs->gly_lft_skew;
	        gly_shft = dst_skew - gly_skew;
		if (gly_shft < 0)
		{
		    gly_shft += 32;
		    pre_read = 0;
		}
		else pre_read = ~0;
	    }
#endif	/* i386 */
	    if (!gly_shft) 	/* gly & dst shifts match */
	    {								
		if (dst_lft == dst_rht)
		{							
		    dst_mask = *gly_int & lft_mask & rht_mask;
		    Set_Word(fg_clr,dst_lft,dst_mask,mgs->rop);
		}							
		else							
		{							
		    dst_mask = *gly_int++ & lft_mask;
		    Set_Word(fg_clr,dst_lft,dst_mask,mgs->rop);
		    while (++dst_lft < dst_rht)
		    {							
			dst_mask = *gly_int++;
			Set_Word(fg_clr,dst_lft,dst_mask,mgs->rop);
		    }							
		    dst_mask = *gly_int & rht_mask;
		    Set_Word(fg_clr,dst_lft,dst_mask,mgs->rop);
		}							
	    }								
	    else							
	    {								
#ifdef	i386
		if (pre_read)
		{
                    dst_mask = *gly_int++ >> (32 - gly_shft);
                    gly_pxls = *gly_int++;
                    dst_mask |= (gly_pxls << gly_shft);
		}
		else
		{
                    gly_pxls = *gly_int++;
                    dst_mask = gly_pxls << gly_shft;
		}
#else	/* i386 */
		if (pre_read)
		{
		    dst_mask = *gly_int++ << gly_shft;
		    gly_pxls = *gly_int++;
		    dst_mask |= (gly_pxls >> (32 - gly_shft));
		}
		else
		{
		    gly_pxls = *gly_int++;
		    dst_mask = gly_pxls >> (32 - gly_shft);
		}
#endif	/* i386 */
		if (dst_lft == dst_rht)
		{							
		    dst_mask &= lft_mask & rht_mask;
		    Set_Word(fg_clr,dst_lft,dst_mask,mgs->rop);
		}							
		else							
		{							
		    dst_mask &= lft_mask;
		    Set_Word(fg_clr,dst_lft,dst_mask,mgs->rop);
		    while (++dst_lft < dst_rht)
		    {							
#ifdef	i386
		        dst_mask = gly_pxls >> (32 - gly_shft);
	    		gly_pxls = *gly_int++;
			dst_mask |= (gly_pxls << gly_shft);
#else	/* i386 */
		        dst_mask = gly_pxls << gly_shft;
	    		gly_pxls = *gly_int++;
			dst_mask |= (gly_pxls >> (32 - gly_shft));
#endif	/* i386 */
			Set_Word(fg_clr,dst_lft,dst_mask,mgs->rop);
		    }							
#ifdef	i386
		    dst_mask = gly_pxls >> (32 - gly_shft);
	    	    gly_pxls = *gly_int++;
		    dst_mask |= (gly_pxls << gly_shft);
#else	/* i386 */
		    dst_mask = gly_pxls << gly_shft;
	    	    gly_pxls = *gly_int++;
		    dst_mask |= (gly_pxls >> (32 - gly_shft));
#endif	/* i386 */
		    dst_mask &= rht_mask;
		    Set_Word(fg_clr,dst_lft,dst_mask,mgs->rop);
		}							
	    }								
	    mgs->gly_lft_adr += mgs->gly_linebytes;
	    mgs->dst_lft_adr += mgs->dst_linebytes;
	    mgs->dst_rht_adr += mgs->dst_linebytes;
	}
}

/*
 * Mem_Fill_Glyph_Opt32_1_1(mgs)
 *
 *          Fill destination region using glyph as a clip mask.  Optimized for
 *	1 bit deep pixels between 16 and 32 pixel wide glyphs.
 *	Always fills from left to right.  This routine
 *	operates on 16 bits simultaneously and assures proper allignment
 *	for allignment sensitive machine architectures.
 *
 *	Local variable definitions
 *		gly_int		= current glyph address pointer (integer)
 *		dst_lft		= current destination address pointer (integer)
 *		dst_rht		= final destination address pointer (integer)
 *		fg_clr		= integer 0 or -1 depending on value of color
 */
Mem_Fill_Glyph_Opt32_1_1(mgs)
/*	--needs--		*/
FAST	SH_MEM_GLY_SETUP *mgs;	/* memory glyph rendering setup structure */
{
FAST	Unsgn32	*dst_lft = (Unsgn32 *) ((Unsgn32) mgs->dst_lft_adr & ~3L);
FAST	Unsgn32	*dst_rht = (Unsgn32 *) ((Unsgn32) mgs->dst_rht_adr & ~3L);
FAST	Unsgn32 	*gly_int = (Unsgn32 *) ((Unsgn32) mgs->gly_lft_adr & ~3L);
FAST	Sgn16	gly_shft;
FAST	Unsgn32 	dst_mask;
FAST	Unsgn32	lft_mask,rht_mask;
FAST	Sgn16	n = mgs->dst_last_y - mgs->dst_frst_y;
FAST	Unsgn32	dst_linebytes = mgs->dst_linebytes;
FAST	Sgn16	rev_gly_shft;
	Unsgn32	dst_lft_mask;
	Unsgn32	dst_skew, gly_skew;


#ifdef	i386
	dst_skew = ((Unsgn32) mgs->dst_lft_adr & 3L) << 3;
	dst_lft_mask = (Unsgn32) mgs->dst_lft_mask << dst_skew;
	dst_skew += mgs->dst_lft_skew;
	lft_mask = -dst_lft_mask;
	rht_mask = ((Unsgn32) mgs->dst_rht_adr & 3L) << 3;
	rht_mask = ((Sgn32) mgs->dst_rht_mask << rht_mask);
	rht_mask |= (rht_mask - 1);
	gly_skew = ((Unsgn32) mgs->gly_lft_adr & 3L) << 3;
	gly_skew += mgs->gly_lft_skew;
	gly_shft = dst_skew - gly_skew;
#else	/* i386 */
	dst_skew = ((3 - ((Unsgn32) mgs->dst_lft_adr & 3L)) << 3);
	dst_lft_mask = (Unsgn32) mgs->dst_lft_mask << dst_skew;
	dst_skew += mgs->dst_lft_skew;
	lft_mask = dst_lft_mask | (dst_lft_mask - 1);
	rht_mask = ((3 - ((Unsgn32) mgs->dst_rht_adr & 3L)) << 3);
	rht_mask = -((Sgn32) mgs->dst_rht_mask << rht_mask);
	gly_skew = ((3 - ((Unsgn32) mgs->gly_lft_adr & 3L)) << 3);
	gly_skew += mgs->gly_lft_skew;
	gly_shft = gly_skew - dst_skew;
#endif	/* i386 */


	if (mgs->fgnd_color)
	{
	if (!gly_shft) 	/* gly & dst shifts match */
	{								
	    while (--n >= 0)
	    {
		dst_mask = *gly_int++ & lft_mask & rht_mask;
	        Set_Word(-1,dst_lft,dst_mask,mgs->rop);
	        dst_lft = (Unsgn32 *)((Unsgn32) dst_lft + dst_linebytes);
	    }								
	}
	else
	{
	    if (gly_shft >= 0)
	    {
	        if (dst_lft == dst_rht)
	        {
	            while (--n >= 0)
	            {
#ifdef	i386
		        dst_mask = (*gly_int++ << gly_shft)
					& lft_mask & rht_mask;		
#else	/* i386 */
		        dst_mask = (*gly_int++ >> gly_shft)
					& lft_mask & rht_mask;		
#endif	/* i386 */
		        Set_Word(-1,dst_lft,dst_mask,mgs->rop);
	                dst_lft = (Unsgn32 *)((Unsgn32)dst_lft
				+ dst_linebytes);
		    }
	        }							
	        else							
	        {							
		    rev_gly_shft = 32 - gly_shft;
		    dst_linebytes -= 4;
	            while (--n >= 0)
	            {
#ifdef	i386
		        dst_mask = (*gly_int << gly_shft) & lft_mask;
#else	/* i386 */
		        dst_mask = (*gly_int >> gly_shft) & lft_mask;
#endif	/* i386 */
		        Set_Word(-1,dst_lft,dst_mask,mgs->rop);
		        dst_lft++;
#ifdef	i386
		        dst_mask = (*gly_int++ >> rev_gly_shft) & rht_mask;
#else	/* i386 */
		        dst_mask = (*gly_int++ << rev_gly_shft) & rht_mask;
#endif	/* i386 */
		        Set_Word(-1,dst_lft,dst_mask,mgs->rop);
	                dst_lft = (Unsgn32 *)((Unsgn32)dst_lft
					+ dst_linebytes);
		    }
	        }
	    }
	    else	/* if gly_shft < 0 */
	    {
		gly_shft = -gly_shft;
	        if (dst_lft == dst_rht)
	        {
	            while (--n >= 0)
	            {
#ifdef	i386
		        dst_mask = (*gly_int++ >> gly_shft)
					& lft_mask & rht_mask;		
#else	/* i386 */
		        dst_mask = (*gly_int++ << gly_shft)
					& lft_mask & rht_mask;		
#endif	/* i386 */
		        Set_Word(-1,dst_lft,dst_mask,mgs->rop);
	                dst_lft = (Unsgn32 *)((Unsgn32)dst_lft
				+ dst_linebytes);
		    }
	        }							
	        else							
	        {							
		    rev_gly_shft = 32 - gly_shft;
		    dst_linebytes -= 4;
	            while (--n >= 0)
	            {
#ifdef	i386
		        dst_mask = (*gly_int >> gly_shft) & lft_mask;
#else	/* i386 */
		        dst_mask = (*gly_int << gly_shft) & lft_mask;
#endif	/* i386 */
		        Set_Word(-1,dst_lft,dst_mask,mgs->rop);
		        dst_lft++;
#ifdef	i386
		        dst_mask = (*gly_int++ << rev_gly_shft) & rht_mask;
#else	/* i386 */
		        dst_mask = (*gly_int++ >> rev_gly_shft) & rht_mask;
#endif	/* i386 */
		        Set_Word(-1,dst_lft,dst_mask,mgs->rop);
	                dst_lft = (Unsgn32 *)((Unsgn32)dst_lft
					+ dst_linebytes);
		    }
	        }
	    }
	}
	}
	else
	{
	if (!gly_shft) 	/* gly & dst shifts match */
	{								
	    while (--n >= 0)
	    {
		dst_mask = *gly_int++ & lft_mask & rht_mask;
	        Set_Word(0,dst_lft,dst_mask,mgs->rop);
	        dst_lft = (Unsgn32 *)((Unsgn32) dst_lft + dst_linebytes);
	    }								
	}
	else
	{
	    if (gly_shft >= 0)
	    {
	        if (dst_lft == dst_rht)
	        {
	            while (--n >= 0)
	            {
#ifdef	i386
		        dst_mask = (*gly_int++ << gly_shft)
					& lft_mask & rht_mask;		
#else	/* i386 */
		        dst_mask = (*gly_int++ >> gly_shft)
					& lft_mask & rht_mask;		
#endif	/* i386 */
		        Set_Word(0,dst_lft,dst_mask,mgs->rop);
	                dst_lft = (Unsgn32 *)((Unsgn32)dst_lft
				+ dst_linebytes);
		    }
	        }							
	        else							
	        {							
		    rev_gly_shft = 32 - gly_shft;
		    dst_linebytes -= 4;
	            while (--n >= 0)
	            {
#ifdef	i386
		        dst_mask = (*gly_int << gly_shft) & lft_mask;
#else	/* i386 */
		        dst_mask = (*gly_int >> gly_shft) & lft_mask;
#endif	/* i386 */
		        Set_Word(0,dst_lft,dst_mask,mgs->rop);
		        dst_lft++;
#ifdef	i386
		        dst_mask = (*gly_int++ >> rev_gly_shft) & rht_mask;
#else	/* i386 */
		        dst_mask = (*gly_int++ << rev_gly_shft) & rht_mask;
#endif	/* i386 */
		        Set_Word(0,dst_lft,dst_mask,mgs->rop);
	                dst_lft = (Unsgn32 *)((Unsgn32)dst_lft
					+ dst_linebytes);
		    }
	        }
	    }
	    else	/* if gly_shft < 0 */
	    {
		gly_shft = -gly_shft;
	        if (dst_lft == dst_rht)
	        {
	            while (--n >= 0)
	            {
#ifdef	i386
		        dst_mask = (*gly_int++ >> gly_shft)
					& lft_mask & rht_mask;		
#else	/* i386 */
		        dst_mask = (*gly_int++ << gly_shft)
					& lft_mask & rht_mask;		
#endif	/* i386 */
		        Set_Word(0,dst_lft,dst_mask,mgs->rop);
	                dst_lft = (Unsgn32 *)((Unsgn32)dst_lft
				+ dst_linebytes);
		    }
	        }							
	        else							
	        {							
		    rev_gly_shft = 32 - gly_shft;
		    dst_linebytes -= 4;
	            while (--n >= 0)
	            {
#ifdef	i386
		        dst_mask = (*gly_int >> gly_shft) & lft_mask;
#else	/* i386 */
		        dst_mask = (*gly_int << gly_shft) & lft_mask;
#endif	/* i386 */
		        Set_Word(0,dst_lft,dst_mask,mgs->rop);
		        dst_lft++;
#ifdef	i386
		        dst_mask = (*gly_int++ << rev_gly_shft) & rht_mask;
#else	/* i386 */
		        dst_mask = (*gly_int++ >> rev_gly_shft) & rht_mask;
#endif	/* i386 */
		        Set_Word(0,dst_lft,dst_mask,mgs->rop);
	                dst_lft = (Unsgn32 *)((Unsgn32)dst_lft
					+ dst_linebytes);
		    }
	        }
	    }
	}
	}
}

/*
 * Mem_Fill_Glyph_Opt16_1_1(mgs)
 *
 *          Fill destination region using glyph as a clip mask.  Optimized for
 *	1 bit deep pixels between 8 and 16 pixel wide glyphs.
 *	Always fills from left to right.  This routine
 *	operates on 16 bits simultaneously and assures proper allignment
 *	for allignment sensitive machine architectures.
 *
 *	Local variable definitions
 *		gly_short	= current glyph address pointer (short)
 *		dst_lft		= current destination address pointer (short)
 *		dst_rht		= final destination address pointer (short)
 *		fg_clr		= integer 0 or -1 depending on value of color
 */
Mem_Fill_Glyph_Opt16_1_1(mgs)
/*	--needs--		*/
FAST	SH_MEM_GLY_SETUP *mgs;	/* memory glyph rendering setup structure */
{
FAST	Unsgn16	*dst_lft = (Unsgn16 *) ((Unsgn32) mgs->dst_lft_adr & ~1L);
FAST	Unsgn16	*dst_rht = (Unsgn16 *) ((Unsgn32) mgs->dst_rht_adr & ~1L);
FAST	Unsgn16 *gly_short = (Unsgn16 *) ((Unsgn32) mgs->gly_lft_adr & ~1L);
FAST	Sgn16	gly_shft;
FAST	Unsgn16 dst_mask;
FAST	Unsgn16	lft_mask,rht_mask;
FAST	Sgn16	n = mgs->dst_last_y - mgs->dst_frst_y;
FAST	Unsgn32	dst_linebytes = mgs->dst_linebytes;
FAST	Sgn16	rev_gly_shft;
	Unsgn16	dst_lft_mask;
	Unsgn16	dst_skew, gly_skew;


#ifdef	i386
	dst_skew = ((Unsgn32) mgs->dst_lft_adr & 1L) ? 8 : 0;
	dst_lft_mask = (Unsgn16) mgs->dst_lft_mask << dst_skew;
	dst_skew += mgs->dst_lft_skew;
	lft_mask = -dst_lft_mask;
	rht_mask = ((Unsgn32) mgs->dst_rht_adr & 1L) ? 8 : 0;
	rht_mask = ((Sgn16) mgs->dst_rht_mask << rht_mask);
	rht_mask |= (rht_mask - 1);
	gly_skew = ((Unsgn32) mgs->gly_lft_adr & 1L) ? 8 : 0;
	gly_skew += mgs->gly_lft_skew;
	gly_shft = dst_skew - gly_skew;
#else	/* i386 */
	dst_skew = ((Unsgn32) mgs->dst_lft_adr & 1L) ? 0 : 8;
	dst_lft_mask = (Unsgn16) mgs->dst_lft_mask << dst_skew;
	dst_skew += mgs->dst_lft_skew;
	lft_mask = dst_lft_mask | (dst_lft_mask - 1);
	rht_mask = ((Unsgn32) mgs->dst_rht_adr & 1L) ? 0 : 8;
	rht_mask = -((Sgn16) mgs->dst_rht_mask << rht_mask);
	gly_skew = ((Unsgn32) mgs->gly_lft_adr & 1L) ? 0 : 8;
	gly_skew += mgs->gly_lft_skew;
	gly_shft = gly_skew - dst_skew;
#endif	/* i386 */

	if (mgs->fgnd_color)
	{
	if (!gly_shft) 	/* gly & dst shifts match */
	{								
	    while (--n >= 0)
	    {
		dst_mask = *gly_short++ & lft_mask & rht_mask;
	        Set_Word(-1,dst_lft,dst_mask,mgs->rop);
	        dst_lft = (Unsgn16 *)((Unsgn32) dst_lft + dst_linebytes);
	    }								
	}
	else
	{
	    if (gly_shft >= 0)
	    {
	        if (dst_lft == dst_rht)
	        {
	            while (--n >= 0)
	            {
#ifdef	i386
		        dst_mask = (*gly_short++ << gly_shft)
					& lft_mask & rht_mask;		
#else	/* i386 */
		        dst_mask = (*gly_short++ >> gly_shft)
					& lft_mask & rht_mask;		
#endif	/* i386 */
		        Set_Word(-1,dst_lft,dst_mask,mgs->rop);
	                dst_lft = (Unsgn16 *)((Unsgn32)dst_lft
				+ dst_linebytes);
		    }
	        }							
	        else							
	        {							
		    rev_gly_shft = 16 - gly_shft;
		    dst_linebytes -= 2;
	            while (--n >= 0)
	            {
#ifdef	i386
		        dst_mask = (*gly_short << gly_shft) & lft_mask;
#else	/* i386 */
		        dst_mask = (*gly_short >> gly_shft) & lft_mask;
#endif	/* i386 */
		        Set_Word(-1,dst_lft,dst_mask,mgs->rop);
		        dst_lft++;
#ifdef	i386
		        dst_mask = (*gly_short++ >> rev_gly_shft) & rht_mask;
#else	/* i386 */
		        dst_mask = (*gly_short++ << rev_gly_shft) & rht_mask;
#endif	/* i386 */
		        Set_Word(-1,dst_lft,dst_mask,mgs->rop);
	                dst_lft = (Unsgn16 *)((Unsgn32)dst_lft
					+ dst_linebytes);
		    }
	        }
	    }
	    else	/* if gly_shft < 0 */
	    {
		gly_shft = -gly_shft;
	        if (dst_lft == dst_rht)
	        {
	            while (--n >= 0)
	            {
#ifdef	i386
		        dst_mask = (*gly_short++ >> gly_shft)
					& lft_mask & rht_mask;		
#else	/* i386 */
		        dst_mask = (*gly_short++ << gly_shft)
					& lft_mask & rht_mask;		
#endif	/* i386 */
		        Set_Word(-1,dst_lft,dst_mask,mgs->rop);
	                dst_lft = (Unsgn16 *)((Unsgn32)dst_lft
				+ dst_linebytes);
		    }
	        }							
	        else							
	        {							
		    rev_gly_shft = 16 - gly_shft;
		    dst_linebytes -= 2;
	            while (--n >= 0)
	            {
#ifdef	i386
		        dst_mask = (*gly_short >> gly_shft) & lft_mask;
#else	/* i386 */
		        dst_mask = (*gly_short << gly_shft) & lft_mask;
#endif	/* i386 */
		        Set_Word(-1,dst_lft,dst_mask,mgs->rop);
		        dst_lft++;
#ifdef	i386
		        dst_mask = (*gly_short++ << rev_gly_shft) & rht_mask;
#else	/* i386 */
		        dst_mask = (*gly_short++ >> rev_gly_shft) & rht_mask;
#endif	/* i386 */
		        Set_Word(-1,dst_lft,dst_mask,mgs->rop);
	                dst_lft = (Unsgn16 *)((Unsgn32)dst_lft
					+ dst_linebytes);
		    }
	        }
	    }
	}
	}
	else
	{
	if (!gly_shft) 	/* gly & dst shifts match */
	{								
	    while (--n >= 0)
	    {
		dst_mask = *gly_short++ & lft_mask & rht_mask;
	        Set_Word(0,dst_lft,dst_mask,mgs->rop);
	        dst_lft = (Unsgn16 *)((Unsgn32) dst_lft + dst_linebytes);
	    }								
	}
	else
	{
	    if (gly_shft >= 0)
	    {
	        if (dst_lft == dst_rht)
	        {
	            while (--n >= 0)
	            {
#ifdef	i386
		        dst_mask = (*gly_short++ << gly_shft)
					& lft_mask & rht_mask;		
#else	/* i386 */
		        dst_mask = (*gly_short++ >> gly_shft)
					& lft_mask & rht_mask;		
#endif	/* i386 */
		        Set_Word(0,dst_lft,dst_mask,mgs->rop);
	                dst_lft = (Unsgn16 *)((Unsgn32)dst_lft
				+ dst_linebytes);
		    }
	        }							
	        else							
	        {							
		    rev_gly_shft = 16 - gly_shft;
		    dst_linebytes -= 2;
	            while (--n >= 0)
	            {
#ifdef	i386
		        dst_mask = (*gly_short << gly_shft) & lft_mask;
#else	/* i386 */
		        dst_mask = (*gly_short >> gly_shft) & lft_mask;
#endif	/* i386 */
		        Set_Word(0,dst_lft,dst_mask,mgs->rop);
		        dst_lft++;
#ifdef	i386
		        dst_mask = (*gly_short++ >> rev_gly_shft) & rht_mask;
#else	/* i386 */
		        dst_mask = (*gly_short++ << rev_gly_shft) & rht_mask;
#endif	/* i386 */
		        Set_Word(0,dst_lft,dst_mask,mgs->rop);
	                dst_lft = (Unsgn16 *)((Unsgn32)dst_lft
					+ dst_linebytes);
		    }
	        }
	    }
	    else	/* if gly_shft < 0 */
	    {
		gly_shft = -gly_shft;
	        if (dst_lft == dst_rht)
	        {
	            while (--n >= 0)
	            {
#ifdef	i386
		        dst_mask = (*gly_short++ >> gly_shft)
					& lft_mask & rht_mask;		
#else	/* i386 */
		        dst_mask = (*gly_short++ << gly_shft)
					& lft_mask & rht_mask;		
#endif	/* i386 */
		        Set_Word(0,dst_lft,dst_mask,mgs->rop);
	                dst_lft = (Unsgn16 *)((Unsgn32)dst_lft
				+ dst_linebytes);
		    }
	        }							
	        else							
	        {							
		    rev_gly_shft = 16 - gly_shft;
		    dst_linebytes -= 2;
	            while (--n >= 0)
	            {
#ifdef	i386
		        dst_mask = (*gly_short >> gly_shft) & lft_mask;
#else	/* i386 */
		        dst_mask = (*gly_short << gly_shft) & lft_mask;
#endif	/* i386 */
		        Set_Word(0,dst_lft,dst_mask,mgs->rop);
		        dst_lft++;
#ifdef	i386
		        dst_mask = (*gly_short++ << rev_gly_shft) & rht_mask;
#else	/* i386 */
		        dst_mask = (*gly_short++ >> rev_gly_shft) & rht_mask;
#endif	/* i386 */
		        Set_Word(0,dst_lft,dst_mask,mgs->rop);
	                dst_lft = (Unsgn16 *)((Unsgn32)dst_lft
					+ dst_linebytes);
		    }
	        }
	    }
	}
	}
}

/*
 * Mem_Fill_Glyph_Opt8_1_1(mgs)
 *
 *          Fill destination region using glyph as a clip mask.  Optimized for
 *	1 bit deep pixels, up to 8 pixel wide glyphs.
 *	Always fills from left to right.
 *
 *	Local variable definitions
 *		gly_char	= current glyph address pointer (char)
 *		dst_lft		= current destination address pointer (char)
 *		dst_rht		= final destination address pointer (char)
 *		fg_clr		= integer 0 or -1 depending on value of color
 */
Mem_Fill_Glyph_Opt8_1_1(mgs)
/*	--needs--		*/
FAST	SH_MEM_GLY_SETUP *mgs;	/* memory glyph rendering setup structure */
{
FAST	Unsgn8	*dst_lft = (Unsgn8 *) mgs->dst_lft_adr;
FAST	Unsgn8	*dst_rht = (Unsgn8 *) mgs->dst_rht_adr;
FAST	Unsgn8 *gly_char = (Unsgn8 *) mgs->gly_lft_adr;
FAST	Sgn16	gly_shft;
FAST	Unsgn8 	dst_mask;
FAST	Unsgn8	lft_mask,rht_mask;
FAST	Sgn16	n = mgs->dst_last_y - mgs->dst_frst_y;
FAST	Unsgn32	dst_linebytes = mgs->dst_linebytes;
FAST	Sgn16	rev_gly_shft;

#ifdef	i386
	lft_mask = -mgs->dst_lft_mask;
	rht_mask = mgs->dst_rht_mask | (mgs->dst_rht_mask - 1);
	gly_shft = mgs->dst_lft_skew - mgs->gly_lft_skew;
#else	/* i386 */
	lft_mask = mgs->dst_lft_mask | (mgs->dst_lft_mask - 1);
	rht_mask = -mgs->dst_rht_mask;
	gly_shft = mgs->gly_lft_skew - mgs->dst_lft_skew;
#endif	/* i386 */

	if (mgs->fgnd_color)
	{
	if (!gly_shft) 	/* gly & dst shifts match */
	{								
	    while (--n >= 0)
	    {
		dst_mask = *gly_char++ & lft_mask & rht_mask;
	        Set_Word(-1,dst_lft,dst_mask,mgs->rop);
	        dst_lft = (Unsgn8 *)((Unsgn32) dst_lft + dst_linebytes);
	    }								
	}
	else
	{
	    if (gly_shft >= 0)
	    {
	        if (dst_lft == dst_rht)
	        {
	            while (--n >= 0)
	            {
#ifdef	i386
		        dst_mask = (*gly_char++ << gly_shft)
					& lft_mask & rht_mask;		
#else	/* i386 */
		        dst_mask = (*gly_char++ >> gly_shft)
					& lft_mask & rht_mask;		
#endif	/* i386 */
		        Set_Word(-1,dst_lft,dst_mask,mgs->rop);
	                dst_lft = (Unsgn8 *)((Unsgn32)dst_lft
				+ dst_linebytes);
		    }
	        }							
	        else							
	        {							
		    rev_gly_shft = 8 - gly_shft;
		    --dst_linebytes;
	            while (--n >= 0)
	            {
#ifdef	i386
		        dst_mask = (*gly_char << gly_shft) & lft_mask;
#else	/* i386 */
		        dst_mask = (*gly_char >> gly_shft) & lft_mask;
#endif	/* i386 */
		        Set_Word(-1,dst_lft,dst_mask,mgs->rop);
		        dst_lft++;
#ifdef	i386
		        dst_mask = (*gly_char++ >> rev_gly_shft) & rht_mask;
#else	/* i386 */
		        dst_mask = (*gly_char++ << rev_gly_shft) & rht_mask;
#endif	/* i386 */
		        Set_Word(-1,dst_lft,dst_mask,mgs->rop);
	                dst_lft = (Unsgn8 *)((Unsgn32)dst_lft
					+ dst_linebytes);
		    }
	        }
	    }
	    else	/* if gly_shft < 0 */
	    {
		gly_shft = -gly_shft;
	        if (dst_lft == dst_rht)
	        {
	            while (--n >= 0)
	            {
#ifdef	i386
		        dst_mask = (*gly_char++ >> gly_shft)
					& lft_mask & rht_mask;		
#else	/* i386 */
		        dst_mask = (*gly_char++ << gly_shft)
					& lft_mask & rht_mask;		
#endif	/* i386 */
		        Set_Word(-1,dst_lft,dst_mask,mgs->rop);
	                dst_lft = (Unsgn8 *)((Unsgn32)dst_lft
				+ dst_linebytes);
		    }
	        }							
	        else							
	        {							
		    rev_gly_shft = 8 - gly_shft;
		    --dst_linebytes;
	            while (--n >= 0)
	            {
#ifdef	i386
		        dst_mask = (*gly_char >> gly_shft) & lft_mask;
#else	/* i386 */
		        dst_mask = (*gly_char << gly_shft) & lft_mask;
#endif	/* i386 */
		        Set_Word(-1,dst_lft,dst_mask,mgs->rop);
		        dst_lft++;
#ifdef	i386
		        dst_mask = (*gly_char++ << rev_gly_shft) & rht_mask;
#else	/* i386 */
		        dst_mask = (*gly_char++ >> rev_gly_shft) & rht_mask;
#endif	/* i386 */
		        Set_Word(-1,dst_lft,dst_mask,mgs->rop);
	                dst_lft = (Unsgn8 *)((Unsgn32)dst_lft
					+ dst_linebytes);
		    }
	        }
	    }
	}
	}
	else
	{
	if (!gly_shft) 	/* gly & dst shifts match */
	{								
	    while (--n >= 0)
	    {
		dst_mask = *gly_char++ & lft_mask & rht_mask;
	        Set_Word(0,dst_lft,dst_mask,mgs->rop);
	        dst_lft = (Unsgn8 *)((Unsgn32) dst_lft + dst_linebytes);
	    }								
	}
	else
	{
	    if (gly_shft >= 0)
	    {
	        if (dst_lft == dst_rht)
	        {
	            while (--n >= 0)
	            {
#ifdef	i386
		        dst_mask = (*gly_char++ << gly_shft)
					& lft_mask & rht_mask;		
#else	/* i386 */
		        dst_mask = (*gly_char++ >> gly_shft)
					& lft_mask & rht_mask;		
#endif	/* i386 */
		        Set_Word(0,dst_lft,dst_mask,mgs->rop);
	                dst_lft = (Unsgn8 *)((Unsgn32)dst_lft
				+ dst_linebytes);
		    }
	        }							
	        else							
	        {							
		    rev_gly_shft = 8 - gly_shft;
		    --dst_linebytes;
	            while (--n >= 0)
	            {
#ifdef	i386
		        dst_mask = (*gly_char << gly_shft) & lft_mask;
#else	/* i386 */
		        dst_mask = (*gly_char >> gly_shft) & lft_mask;
#endif	/* i386 */
		        Set_Word(0,dst_lft,dst_mask,mgs->rop);
		        dst_lft++;
#ifdef	i386
		        dst_mask = (*gly_char++ >> rev_gly_shft) & rht_mask;
#else	/* i386 */
		        dst_mask = (*gly_char++ << rev_gly_shft) & rht_mask;
#endif	/* i386 */
		        Set_Word(0,dst_lft,dst_mask,mgs->rop);
	                dst_lft = (Unsgn8 *)((Unsgn32)dst_lft
					+ dst_linebytes);
		    }
	        }
	    }
	    else	/* if gly_shft < 0 */
	    {
		gly_shft = -gly_shft;
	        if (dst_lft == dst_rht)
	        {
	            while (--n >= 0)
	            {
#ifdef	i386
		        dst_mask = (*gly_char++ >> gly_shft)
					& lft_mask & rht_mask;		
#else	/* i386 */
		        dst_mask = (*gly_char++ << gly_shft)
					& lft_mask & rht_mask;		
#endif	/* i386 */
		        Set_Word(0,dst_lft,dst_mask,mgs->rop);
	                dst_lft = (Unsgn8 *)((Unsgn32)dst_lft
				+ dst_linebytes);
		    }
	        }							
	        else							
	        {							
		    rev_gly_shft = 8 - gly_shft;
		    --dst_linebytes;
	            while (--n >= 0)
	            {
#ifdef	i386
		        dst_mask = (*gly_char >> gly_shft) & lft_mask;
#else	/* i386 */
		        dst_mask = (*gly_char << gly_shft) & lft_mask;
#endif	/* i386 */
		        Set_Word(0,dst_lft,dst_mask,mgs->rop);
		        dst_lft++;
#ifdef	i386
		        dst_mask = (*gly_char++ << rev_gly_shft) & rht_mask;
#else	/* i386 */
		        dst_mask = (*gly_char++ >> rev_gly_shft) & rht_mask;
#endif	/* i386 */
		        Set_Word(0,dst_lft,dst_mask,mgs->rop);
	                dst_lft = (Unsgn8 *)((Unsgn32)dst_lft
					+ dst_linebytes);
		    }
	        }
	    }
	}
	}
}
