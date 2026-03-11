#ident "@(#)smcFlGlR.c 1.3 91/07/08 LIBSHAPES_DD_SPAM SMI"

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
 *	@@@@@  @@@  @     @@@@@  @    @   @   @   @@@   @@@
 *	@       @   @     @      @    @   @  @@      @     @
 *	@@@@    @   @     @  @@  @     @ @    @   @@@   @@@
 *	@       @   @     @   @  @      @     @      @ @
 *	@      @@@  @@@@@ @@@@@  @@@@@  @    @@@  @@@  @@@@
 *
 *	Rendering routine for 2D glyph solid fill
 *
 ****/
#include "di/shapes.h"
#include "sh_CTX.h"
#include "mem/gly_typ.h"
#include "mem/rop_all.h"

/*
 * Mem_Fill_Glyph_1_32(mgs)
 *
 *          Fill 32 bit deep destination region using 1 bit deep glyph as
 *	a clip mask.  Always fills from left to right.  This routine
 *	operates on 32 bits simultaneously and assures proper allignment
 *	for allignment sensitive machine architectures.
 *
 *	Local variable definitions:
 *		dst_int		= destination address integer sized pointer
 *		gly_int		= glyph address integer sized pointer
 *		gly_pxls	= glyph pixels (up to 32 at a time)
 *		gly_mask	= current glyph pixel extraction mask
 *		fg_clr		= forground color
 *		dst_count	= destination scanline pixel count
 *		pxl		= pixel loop counter
 */
Mem_Fill_Glyph_1_32(mgs)
/*	--needs--		*/
FAST	SH_MEM_GLY_SETUP *mgs;	/* memory glyph rendering setup structure */
{								
#ifdef	BIT_PLANE
FAST	Unsgn32	mask = mgs->plane_mask;
#else	/* BIT_PLANE */
	Unsgn32	mask;
#endif	/* BIT_PLANE */
#ifdef OWGX
FAST	Sgn32	dst_count;
FAST	Unsgn32	gly_pxls,gly_mask;
#else
FAST	Unsgn32	dst_count,gly_pxls,gly_mask;
#endif /*OWGX*/
FAST	Unsgn32	*dst_int,*gly_int;
FAST	Unsgn32	fg_clr = mgs->fgnd_color;
FAST	Sgn16	n = mgs->dst_last_y - mgs->dst_frst_y;
	Sgn32	pxl;

	while (--n >= 0)
	{
	    dst_count = mgs->dst_width;
	    dst_int = (Unsgn32 *) mgs->dst_lft_adr;
	    gly_int = (Unsgn32 *) ((Unsgn32) mgs->gly_lft_adr & ~3L);
	    gly_pxls = *gly_int++;
#ifdef	i386
	    gly_mask = mgs->gly_lft_mask
			<< (((Unsgn32) mgs->gly_lft_adr & 3L) << 3);
#else	/* i386 */
	    gly_mask = mgs->gly_lft_mask
			>> (((Unsgn32) mgs->gly_lft_adr & 3L) << 3);
#endif	/* i386 */								
	    while (dst_count > 3)
	    {							
#ifdef	i386
	        if (gly_mask < 0x10000000)
	        {							
		    for (pxl = 3; pxl >= 0; --pxl)			
		    {						
		        if (gly_pxls & gly_mask)
			    Set_Pixel(fg_clr,dst_int,mask,mgs->rop);
		        dst_int++;
		        gly_mask <<= 1;
		    }						
		    if (!gly_mask)					
		    {						
		        gly_mask = 0x01;
		        gly_pxls = *gly_int++;
		    }						
	        }							
	        else						
	        {							
		    for (pxl = 3; pxl >= 0; --pxl)			
		    {						
		        if (gly_pxls & gly_mask)
			    Set_Pixel(fg_clr,dst_int,mask,mgs->rop);
		        dst_int++;
		        if (!(gly_mask <<= 1))				
		        {						
		            gly_mask = 0x01;
		            gly_pxls = *gly_int++;
		        }						
		    }						
	        }							
#else	/* i386 */
	        if (gly_mask > 4)
	        {							
		    for (pxl = 3; pxl >= 0; --pxl)			
		    {						
		        if (gly_pxls & gly_mask)
			    Set_Pixel(fg_clr,dst_int,mask,mgs->rop);
		        dst_int++;
		        gly_mask >>= 1;
		    }						
		    if (!gly_mask)					
		    {						
		        gly_mask = (Unsgn32) 0x80000000;
		        gly_pxls = *gly_int++;
		    }						
	        }							
	        else						
	        {							
		    for (pxl = 3; pxl >= 0; --pxl)			
		    {						
		        if (gly_pxls & gly_mask)
			    Set_Pixel(fg_clr,dst_int,mask,mgs->rop);
		        dst_int++;
		        if (!(gly_mask >>= 1))				
		        {						
		            gly_mask = (Unsgn32) 0x80000000;
		            gly_pxls = *gly_int++;
		        }						
		    }						
	        }							
#endif	/* i386 */
	        dst_count -= 4;
	    }							
	    while (dst_count-- > 0)					
	    {							
	        if (gly_pxls & gly_mask)
		    Set_Pixel(fg_clr,dst_int,mask,mgs->rop);
	        dst_int++;
#ifdef	i386
	        if (!(gly_mask <<= 1))					
	        {							
	            gly_mask = 0x01;
	            gly_pxls = *gly_int++;
	        }							
#else	/* i386 */
	        if (!(gly_mask >>= 1))					
	        {							
	            gly_mask = (Unsgn32) 0x80000000;
	            gly_pxls = *gly_int++;
	        }							
#endif	/* i386 */
	    }							
	    mgs->dst_lft_adr += mgs->dst_linebytes;
	    mgs->gly_lft_adr += mgs->gly_linebytes;
	}
}

/*
 * Mem_Fill_Glyph_Opt32_1_32(mgs)
 *
 *          Fill 32 bit deep destination region using 1 bit deep glyph as
 *	a clip mask.  Always fills from left to right.  Optimized for glyphs
 *	between 16 and 32 pixels wide.  This routine
 *	operates on 32 bits simultaneously and assures proper allignment
 *	for allignment sensitive machine architectures.
 *
 *	Local variable definitions:
 *		dst_int		= destination address integer sized pointer
 *		gly_int		= glyph address int sized pointer
 *		gly_pxls	= glyph pixels (up to 32 at a time)
 *		gly_mask	= current glyph pixel extraction mask
 *		fg_clr		= forground color
 *		dst_count	= destination scanline pixel count
 *		pxl		= pixel loop counter
 */

Mem_Fill_Glyph_Opt32_1_32(mgs)
/*	--needs--		*/
FAST	SH_MEM_GLY_SETUP *mgs;	/* memory glyph rendering setup structure */
{								
#ifdef	BIT_PLANE
FAST	Unsgn32	mask = mgs->plane_mask;
#else	/* BIT_PLANE */
	Unsgn32	mask;
#endif	/* BIT_PLANE */
#ifdef OWGX
FAST	Sgn16	dst_count;
#else
FAST	Unsgn16	dst_count;
#endif /*OWGX*/
FAST	Unsgn32	gly_pxls,gly_mask;
FAST	Unsgn32	*dst_int;
FAST	Unsgn32	*gly_int = (Unsgn32 *) ((Unsgn32) mgs->gly_lft_adr & ~3L);
FAST	Unsgn32	fg_clr = mgs->fgnd_color;
FAST	Sgn16	n = mgs->dst_last_y - mgs->dst_frst_y;
	Unsgn32	gly_strt_mask;

#ifdef	i386
	gly_strt_mask = ((Unsgn32) mgs->gly_lft_adr & 3L) << 3;
	gly_strt_mask = mgs->gly_lft_mask << gly_strt_mask;
#else	/* i386 */
	gly_strt_mask = ((Unsgn32) mgs->gly_lft_adr & 3L) << 3;
	gly_strt_mask = mgs->gly_lft_mask >> gly_strt_mask;
#endif	/* i386 */								
	while (--n >= 0)
	{
	    dst_count = mgs->dst_width;
	    dst_int = (Unsgn32 *) mgs->dst_lft_adr;
	    gly_pxls = *gly_int++;
	    gly_mask = gly_strt_mask;
	    while (--dst_count >= 0)					
	    {							
	        if (gly_pxls & gly_mask)
		    Set_Pixel(fg_clr,dst_int,mask,mgs->rop);
	        dst_int++;
#ifdef	i386
	        gly_mask <<= 1;
#else	/* i386 */
	        gly_mask >>= 1;
#endif	/* i386 */
	    }							
	    mgs->dst_lft_adr += mgs->dst_linebytes;
	}
}

/*
 * Mem_Fill_Glyph_Opt16_1_32(mgs)
 *
 *          Fill 32 bit deep destination region using 1 bit deep glyph as
 *	a clip mask.  Always fills from left to right.  Optimized for glyphs
 *	between 8 and 16 pixels wide.  This routine
 *	operates on 32 bits simultaneously and assures proper allignment
 *	for allignment sensitive machine architectures.
 *
 *	Local variable definitions:
 *		dst_int		= destination address integer sized pointer
 *		gly_short	= glyph address short sized pointer
 *		gly_pxls	= glyph pixels (up to 16 at a time)
 *		gly_mask	= current glyph pixel extraction mask
 *		fg_clr		= forground color
 *		dst_count	= destination scanline pixel count
 *		pxl		= pixel loop counter
 */
Mem_Fill_Glyph_Opt16_1_32(mgs)
/*	--needs--		*/
FAST	SH_MEM_GLY_SETUP *mgs;	/* memory glyph rendering setup structure */
{								
#ifdef	BIT_PLANE
FAST	Unsgn32	mask = mgs->plane_mask;
#else	/* BIT_PLANE */
	Unsgn32	mask;
#endif	/* BIT_PLANE */
#ifdef OWGX
FAST	Sgn16	dst_count;
FAST	Unsgn16	gly_pxls,gly_mask;
#else
FAST	Unsgn16	dst_count,gly_pxls,gly_mask;
#endif /*OWGX*/
FAST	Unsgn32	*dst_int;
FAST	Unsgn16	*gly_short = (Unsgn16 *) ((Unsgn32) mgs->gly_lft_adr & ~1L);
FAST	Unsgn32	fg_clr = mgs->fgnd_color;
FAST	Sgn16	n = mgs->dst_last_y - mgs->dst_frst_y;
	Unsgn16	gly_strt_mask;

#ifdef	i386
	gly_strt_mask = ((Unsgn32) mgs->gly_lft_adr & 1L) ? 8 : 0;
	gly_strt_mask = mgs->gly_lft_mask << gly_strt_mask;
#else	/* i386 */
	gly_strt_mask = ((Unsgn32) mgs->gly_lft_adr & 1L) ? 8 : 0;
	gly_strt_mask = (mgs->gly_lft_mask >> 16) >> gly_strt_mask;
#endif	/* i386 */								
	while (--n >= 0)
	{
	    dst_count = mgs->dst_width;
	    dst_int = (Unsgn32 *) mgs->dst_lft_adr;
	    gly_pxls = *gly_short++;
	    gly_mask = gly_strt_mask;
	    while (--dst_count >= 0)					
	    {							
	        if (gly_pxls & gly_mask)
		    Set_Pixel(fg_clr,dst_int,mask,mgs->rop);
	        dst_int++;
#ifdef	i386
	        gly_mask <<= 1;
#else	/* i386 */
	        gly_mask >>= 1;
#endif	/* i386 */
	    }							
	    mgs->dst_lft_adr += mgs->dst_linebytes;
	}
}

/*
 * Mem_Fill_Glyph_Opt8_1_32(mgs)
 *
 *          Fill 32 bit deep destination region using 1 bit deep glyph as
 *	a clip mask.  Always fills from left to right.  Optimized for glyphs
 *	up to 8 pixels wide.  This routine
 *	operates on 32 bits simultaneously and assures proper allignment
 *	for allignment sensitive machine architectures.
 *
 *	Local variable definitions:
 *		dst_int		= destination address integer sized pointer
 *		gly_char	= glyph address char sized pointer
 *		gly_pxls	= glyph pixels (up to 8 at a time)
 *		gly_mask	= current glyph pixel extraction mask
 *		fg_clr		= forground color
 *		dst_count	= destination scanline pixel count
 *		pxl		= pixel loop counter
 */
Mem_Fill_Glyph_Opt8_1_32(mgs)
/*	--needs--		*/
FAST	SH_MEM_GLY_SETUP *mgs;	/* memory glyph rendering setup structure */
{								
#ifdef	BIT_PLANE
FAST	Unsgn32	mask = mgs->plane_mask;
#else	/* BIT_PLANE */
	Unsgn32	mask;
#endif	/* BIT_PLANE */
#ifdef OWGX
FAST	Sgn16	dst_count;
#else
FAST	Unsgn16	dst_count;
#endif /*OWGX*/
FAST	Unsgn8	gly_pxls,gly_mask;
FAST	Unsgn32	*dst_int;
FAST	Unsgn8	*gly_char = (Unsgn8 *) mgs->gly_lft_adr;
FAST	Unsgn32	fg_clr = mgs->fgnd_color;
FAST	Sgn16	n = mgs->dst_last_y - mgs->dst_frst_y;
	Unsgn8	gly_strt_mask = mgs->gly_lft_mask >> 24;

	while (--n >= 0)
	{
	    dst_count = mgs->dst_width;
	    dst_int = (Unsgn32 *) mgs->dst_lft_adr;
	    gly_mask = gly_strt_mask;
	    gly_pxls = *gly_char++;
	    while (--dst_count >= 0)					
	    {							
	        if (gly_pxls & gly_mask)
		    Set_Pixel(fg_clr,dst_int,mask,mgs->rop);
	        dst_int++;
#ifdef	i386
	        gly_mask <<= 1;
#else	/* i386 */
	        gly_mask >>= 1;
#endif	/* i386 */
	    }							
	    mgs->dst_lft_adr += mgs->dst_linebytes;
	}
}
