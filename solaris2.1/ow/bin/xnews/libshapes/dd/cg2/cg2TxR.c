#ident "@(#)cg2TxR.c	23.5 91/11/15 LIBSHAPES_DD_CG2 SMI"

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
 * CG2 rendering routines for raster texturing.
 *
 */

#include "di/shapes.h"
#include "sh_CTX.h"
#include <sys/types.h>
#ifdef SYSV
#include <sys/memreg.h>
#include <sys/cg2reg.h>
#else
#include <pixrect/memreg.h>
#include <pixrect/cg2reg.h>
#endif
#include "ras_typ.h"
#include "ras.h"

#define	ROP_Pixel(src,dst)	(*(dst) = (src))

/*
 * Cg2_Tex_Raster_1_8(cg2rs)
 *
 *          Copy pixels from 1 bit deep texture map to 8 bit deep dest
 *	region.  Always copies from left to right.  This routine
 *	operates on 16 bits simultaneously and assures proper allignment
 *	for allignment sensitive machine architectures.
 *
 *	Local variable definitions:
 *		dst_count	= destination scanline Sgn16 count
 *		dst_lft		= current destination address pointer (Sgn16)
 *		fill_count	= texture scanline pixel count
 *		fill_short	= current texture address pointer (Sgn16)
 *		fill_lft_short	= short addr at left side of texture scanline
 *		fill_pxls	= texture pixels (up to 16 at a time)
 *		fill_mask	= current texture pixel extraction mask
 *
 */
Cg2_Tex_Raster_1_8(cg2rs)
/*	--needs--		*/
FAST	SH_CG2_RAS_SETUP *cg2rs; /* cg2 raster rendering setup structure */
{								
 	struct cg2fb   *cg = (struct cg2fb *) cg2rs->cg;
FAST 	struct memropc *allrop = &cg->ropcontrol[CG2_ALLROP].ropregs;
FAST	Unsgn16	*dst_lft = (Unsgn16 *) ((Unsgn32) cg2rs->dst_lft_adr & ~1L);
FAST	Unsgn16 *fill_short, *fill_lft_short;
FAST	Sgn16	fill_count, dst_count, fill_shft;
FAST	Unsgn16	fill_pxls, fill_skew, dst_pxls, dst_skew;
	Sgn16	n = cg2rs->dst_last_y - cg2rs->dst_frst_y;
	Sgn16	short_count;
	Unsgn32	dst_linebytes = cg2rs->dst_linebytes;
	Unsgn32	fill_linebytes = cg2rs->fill_linebytes;
	Sgn32	cur_fill_y = cg2rs->fill_frst_y;
	Unsgn16	lft_mask, rht_mask, dst_lft_mask, fill_mask, done;
	Unsgn32	fill_lft_skew;

	dst_skew = ((Unsgn32) cg2rs->dst_lft_adr & 1L) ? 0 : 8;
	dst_lft_mask = (Unsgn16) cg2rs->dst_lft_mask << dst_skew;
	dst_skew += cg2rs->dst_lft_skew; 
	lft_mask = ~(dst_lft_mask | (dst_lft_mask - 1));
	rht_mask = ((Unsgn32) cg2rs->dst_rht_adr & 1L) ? 0 : 8;
	rht_mask = ~(-((Sgn16) cg2rs->dst_rht_mask << rht_mask));

	allrop->mrc_mask2 = rht_mask;
	allrop->mrc_mask1 = lft_mask;

	short_count = ((Unsgn16 *) ((Unsgn32) cg2rs->dst_rht_adr & ~1L))
			- dst_lft;
	
	allrop->mrc_width = allrop->mrc_opcount = short_count;
	allrop->mrc_shift = 0x100;
	dst_linebytes -= ((short_count + 1) << 1);
	while (--n >= 0)
	{
	    fill_count = cg2rs->fill_strt_width;
	    fill_short = (Unsgn16 *) ((Unsgn32) cg2rs->fill_strt_adr & ~1L);
	    fill_lft_short = (Unsgn16 *) ((Unsgn32) cg2rs->fill_lft_adr & ~1L);
	    fill_pxls = *fill_short++;
	    fill_skew = ((Unsgn32) cg2rs->fill_strt_adr & 1L) ? 0 : 8;
	    fill_skew += cg2rs->fill_strt_skew; 
	    fill_lft_skew = ((Unsgn32) cg2rs->fill_lft_adr & 1L) ? 0 : 8;
	    fill_lft_skew += cg2rs->fill_lft_skew; 
	    dst_skew = ((Unsgn32) cg2rs->dst_lft_adr & 1L) ? 0 : 8;
	    dst_skew += cg2rs->dst_lft_skew; 
								
	    dst_pxls = 0;
	    done = 0;
	    while (!done)
	    {
	        fill_shft = dst_skew - fill_skew;
	        if (fill_shft > 0)
	        {
		    dst_pxls |= (fill_pxls << fill_shft);
		    dst_skew -= (fill_skew + 1);
		    if ((fill_count -= (fill_skew + 1)) > 0)
		    {
		        fill_pxls = *fill_short++;
		        fill_skew = 15;    
		    }
		    else
		    {
		        dst_skew = (-fill_count + fill_shft - 1);
			dst_pxls &= -(2 << dst_skew);
		    }
	        }
	        else	/* if fill_shft <= 0 */
	        {
		    fill_shft = -fill_shft;
		    fill_mask = 1 << fill_skew;
		    fill_pxls &= (fill_mask | (fill_mask - 1));
		    dst_pxls |= (fill_pxls >> fill_shft);
		    if ((fill_count -= (fill_skew + 1 - fill_shft)) >= 0)
		    {
			if (fill_shft)
			    fill_skew = fill_shft - 1;
			else
			{
			    fill_pxls = *fill_short++;
			    fill_skew = 15;    
			}
		        dst_skew = 15;
		        done = ~0;
		    }
		    else
		    {
			dst_skew = -fill_count - 1;
			dst_pxls &= -(2 << dst_skew);
		    }
		}
		if (fill_count <= 0)
		{
		    fill_short = fill_lft_short;
		    fill_count = cg2rs->fill_width;
		    fill_skew = fill_lft_skew;
		    fill_mask = 1 << fill_skew;
		    fill_pxls = *fill_short++ & (fill_mask | (fill_mask - 1));
		}
	    }			
	    allrop->mrc_source1 = dst_pxls;
	    dst_count = short_count;
	    while (dst_count-- >= 0)
	    {
	        dst_pxls = 0;
	        done = 0;
	        while (!done)
	        {
	            fill_shft = dst_skew - fill_skew;
	            if (fill_shft > 0)
	            {
		        dst_pxls |= (fill_pxls << fill_shft);
		        dst_skew -= (fill_skew + 1);
		        if ((fill_count -= (fill_skew + 1)) > 0)
		        {
		            fill_pxls = *fill_short++;
		            fill_skew = 15;    
		        }
		        else
		        {
		            dst_skew = (-fill_count + fill_shft - 1);
			    dst_pxls &= -(2 << dst_skew);
		        }
	            }
	            else	/* if fill_shft <= 0 */
	            {
		        fill_shft = -fill_shft;
		        fill_mask = 1 << fill_skew;
		        fill_pxls &= (fill_mask | (fill_mask - 1));
		        dst_pxls |= (fill_pxls >> fill_shft);
		        if ((fill_count -= (fill_skew + 1 - fill_shft)) >= 0)
		        {
			    if (fill_shft)
				fill_skew = fill_shft - 1;
			    else
			    {
			        fill_pxls = *fill_short++;
			        fill_skew = 15;    
			    }
		            dst_skew = 15;
		            done = ~0;
		        }
		        else
		        {
			    dst_skew = -fill_count - 1;
			    dst_pxls &= -(2 << dst_skew);
		        }
		    }
		    if (fill_count <= 0)
		    {
		        fill_short = fill_lft_short;
		        fill_count = cg2rs->fill_width;
		        fill_skew = fill_lft_skew;
		        fill_mask = 1 << fill_skew;
		        fill_pxls =
			    *fill_short++ & (fill_mask | (fill_mask - 1));
		    }
	        }			
	     	*dst_lft++ = dst_pxls;
	    }
	    dst_lft = (Unsgn16 *)((Unsgn32)dst_lft + dst_linebytes);
	    if (++cur_fill_y >= cg2rs->fill_height)
	    {
	        cur_fill_y = 0;
	        cg2rs->fill_lft_adr = (Unsgn8 *)((Unsgn32)cg2rs->fill_base_adr
				+ (cg2rs->fill_base_x >> 3));
	        cg2rs->fill_strt_adr = (Unsgn8 *)((Unsgn32)cg2rs->fill_base_adr
				+ (cg2rs->fill_strt_x >> 3));
	    }
	    else
	    {
	        cg2rs->fill_lft_adr = (Unsgn8 *)((Unsgn32) cg2rs->fill_lft_adr
				+ fill_linebytes);
	        cg2rs->fill_strt_adr = (Unsgn8 *)((Unsgn32)cg2rs->fill_strt_adr
				+ fill_linebytes);
	    }
	}
}

/*
 * Cg2_Tex_Raster_Opt_1_8(cg2rs)
 *
 *          Copy pixels from 1 bit deep texture map to 8 bit deep dest
 *	region.  Optimized for texture raster widths of integer multiples of
 *	16 greater than 1.  Always copies from left to right.  This routine
 *	operates on 16 bits simultaneously and assures proper allignment
 *	for allignment sensitive machine architectures.
 *
 *	Local variable definitions:
 *		dst_lft		= current destination address pointer (Sgn16)
 *		fill_short	= current texture address pointer (Sgn16)
 *		fill_shft	= shift between texture word and dest. word
 *		fill_lft_short	= short addr at left side of texture scanline
 *
 */
Cg2_Tex_Raster_Opt_1_8(cg2rs)
/*	--needs--		*/
FAST	SH_CG2_RAS_SETUP *cg2rs; /* cg2 raster rendering setup structure */
{								
 	struct cg2fb   *cg = (struct cg2fb *) cg2rs->cg;
 	struct memropc *allrop = &cg->ropcontrol[CG2_ALLROP].ropregs;
FAST	Unsgn16	*dst_lft = (Unsgn16 *) ((Unsgn32) cg2rs->dst_lft_adr & ~1L);
FAST	Unsgn16 *fill_short = (Unsgn16 *) ((Unsgn32) cg2rs->fill_strt_adr & ~1L);
FAST	Unsgn16	*fill_lft_short =(Unsgn16 *)((Unsgn32)cg2rs->fill_lft_adr & ~1L);
FAST	Unsgn16	*fill_rht_short =(Unsgn16 *)((Unsgn32)cg2rs->fill_rht_adr & ~1L);
FAST	Unsgn16	*fill_save = fill_short;
FAST	Sgn16	fill_shft;
FAST	Sgn16	dst_count, short_count;
FAST	Sgn16	n = cg2rs->dst_last_y - cg2rs->dst_frst_y;
FAST	Unsgn32	dst_linebytes = cg2rs->dst_linebytes;
FAST	Unsgn32	fill_linebytes = cg2rs->fill_linebytes;
	Sgn32	cur_fill_y = cg2rs->fill_frst_y;
	Unsgn16	lft_mask,rht_mask;
	Unsgn16	dst_skew, fill_skew;
	Unsgn16	dst_lft_mask;

	dst_skew = ((Unsgn32) cg2rs->dst_lft_adr & 1L) ? 0 : 8;
	dst_lft_mask = (Unsgn16) cg2rs->dst_lft_mask << dst_skew;
	dst_skew += cg2rs->dst_lft_skew; 
	lft_mask = ~(dst_lft_mask | (dst_lft_mask - 1));
	rht_mask = ((Unsgn32) cg2rs->dst_rht_adr & 1L) ? 0 : 8;
	rht_mask = ~(-((Sgn16) cg2rs->dst_rht_mask << rht_mask));
	fill_skew = ((Unsgn32) cg2rs->fill_strt_adr & 1L) ? 0 : 8;
 	fill_skew += cg2rs->fill_strt_skew; 

	allrop->mrc_mask2 = rht_mask;
	allrop->mrc_mask1 = lft_mask;

	cg2rs->fill_lft_adr = (Unsgn8 *) (((Unsgn32) cg2rs->fill_base_adr
				+ (cg2rs->fill_base_x >> 3)) & ~1L);
	cg2rs->fill_strt_adr = (Unsgn8 *) (((Unsgn32) cg2rs->fill_base_adr
				+ (cg2rs->fill_strt_x >> 3)) & ~1L);
	cg2rs->fill_rht_adr = (Unsgn8 *) (((Unsgn32) cg2rs->fill_base_adr
		    + ((cg2rs->fill_base_x + cg2rs->fill_width) >> 3)) & ~1L);

	fill_shft = fill_skew - dst_skew;

	short_count = ((Unsgn16 *) ((Unsgn32) cg2rs->dst_rht_adr & ~1L))
			- dst_lft;
	
	allrop->mrc_width = allrop->mrc_opcount = short_count;
	dst_linebytes -= ((short_count + 1) << 1);

	if (fill_shft <= 0)
	{
	    if (fill_shft) fill_shft += 16;
	    allrop->mrc_shift = 0x100 + fill_shft;
	    while (--n >= 0)
	    {
	        allrop->mrc_source1 = *fill_short++;
		dst_count = short_count;
		while (dst_count-- >= 0)
		{
	            if (fill_short >= fill_rht_short)
			fill_short = fill_lft_short;
	     	    *dst_lft++ = *fill_short++;
		}
	        dst_lft = (Unsgn16 *)((Unsgn32)dst_lft + dst_linebytes);
	        if (++cur_fill_y >= cg2rs->fill_height)
	        {
	            cur_fill_y = 0;
		    fill_short = fill_save = (Unsgn16 *) cg2rs->fill_strt_adr;
		    fill_lft_short = (Unsgn16 *) cg2rs->fill_lft_adr;
		    fill_rht_short = (Unsgn16 *) cg2rs->fill_rht_adr;
	        }
	        else
	        {
 		    fill_short = fill_save = (Unsgn16 *) ((Unsgn32) fill_save
				    + fill_linebytes);
		    fill_lft_short = (Unsgn16 *) ((Unsgn32)fill_lft_short
				    + fill_linebytes);
		    fill_rht_short = (Unsgn16 *) ((Unsgn32)fill_rht_short
				    + fill_linebytes);
		}
	    }
	}
	else 
	{
	    allrop->mrc_shift = 0x100 + fill_shft;
	    while (--n >= 0)
	    {
		dst_count = short_count;
		while (dst_count-- >= 0)
		{
	            if (fill_short >= fill_rht_short)
			fill_short = fill_lft_short;
	     	    *dst_lft++ = *fill_short++;
		}
	        dst_lft = (Unsgn16 *)((Unsgn32)dst_lft + dst_linebytes);
		if (++cur_fill_y >= cg2rs->fill_height)
		{
		    cur_fill_y = 0;
		    fill_short = fill_save = (Unsgn16 *) cg2rs->fill_strt_adr;
		    fill_lft_short = (Unsgn16 *) cg2rs->fill_lft_adr;
		    fill_rht_short = (Unsgn16 *) cg2rs->fill_rht_adr;
		}
		else
		{
	 	    fill_short = fill_save = (Unsgn16 *) ((Unsgn32) fill_save
					+ fill_linebytes);
		    fill_lft_short = (Unsgn16 *) ((Unsgn32)fill_lft_short
					+ fill_linebytes);
		    fill_rht_short = (Unsgn16 *) ((Unsgn32)fill_rht_short
					+ fill_linebytes);
	        }
	    }
	}
}

/*
 * Cg2_Tex_Raster_8_8(cg2rs)
 *
 *          Copy pixels from 8 bit deep texture map region to 8 bit deep
 *	destination region.  Always copies from left to right.  This routine
 *	operates on multiple bytes simultaneously and assures proper
 *	allignment for allignment sensitive machine architectures.
 *
 *	Local variable definitions:
 *		dst_count	= destination scanline pixel count
 *		fill_count	= texture scanline pixel count
 *		dst_lft_adr	= dest left address character sized pointer
 *		dst_rht_adr	= dest right address character sized pointer
 *		fill_adr	= texture address character sized pointer
 */
Cg2_Tex_Raster_8_8(cg2rs)
/*	--needs--		*/
FAST	SH_CG2_RAS_SETUP *cg2rs;  /* cg2 raster rendering setup structure */
{								
FAST	Sgn32	fill_count;
FAST	Unsgn8	*dst_lft_adr,*dst_rht_adr,*dst_last_short,*fill_adr;
FAST	Sgn16	n = cg2rs->dst_last_y - cg2rs->dst_frst_y;
FAST	Sgn32	cur_fill_y = cg2rs->fill_frst_y;

	while (--n >= 0)
	{
	    fill_count = cg2rs->fill_strt_width;
	    fill_adr = (Unsgn8 *) cg2rs->fill_strt_adr;
	    dst_lft_adr = (Unsgn8 *) cg2rs->dst_lft_adr;
	    dst_rht_adr = (Unsgn8 *) cg2rs->dst_rht_adr;
								
	    while (dst_lft_adr <= dst_rht_adr)				
	    {							
	        if (fill_count <= 0)					
	        {							
		    fill_count = cg2rs->fill_width;
		    fill_adr = (Unsgn8 *) cg2rs->fill_lft_adr;
	        }							
	        if (((Unsgn32) dst_lft_adr & 1L)&&(dst_lft_adr <= dst_rht_adr))
	        {							
		    ROP_Pixel(((*fill_adr << 8) | *fill_adr),cg2rs->prime);
		    ++fill_adr;
		    --fill_count;
		    ROP_Pixel((Unsgn8)fill_count,dst_lft_adr++);
	        }							
	        if (fill_count <= 0)					
	        {							
		    fill_count = cg2rs->fill_width;
		    fill_adr = (Unsgn8 *) cg2rs->fill_lft_adr;
	        }							
	        if (!((Unsgn32) fill_adr & 1L))				
	        {							
		    dst_last_short = (Unsgn8 *)(((Unsgn32)dst_rht_adr&~1L)- 2);
		    if ((dst_lft_adr < dst_last_short) && (fill_count > 1))
		    {						
		        ROP_Pixel((*(Unsgn16 *)fill_adr),cg2rs->prime);
		        fill_adr = (Unsgn8 *) ((Unsgn32) fill_adr + 2);
		        fill_count -= 2;
		        while ((dst_lft_adr < dst_last_short)
			    && (fill_count > 1))
		        {						
			    ROP_Pixel((*(Unsgn16 *)fill_adr),		
						((Unsgn16 *)dst_lft_adr));
			    fill_adr = (Unsgn8 *) ((Unsgn32) fill_adr + 2);
			    dst_lft_adr = (Unsgn8 *)((Unsgn32)dst_lft_adr + 2);
			    fill_count -= 2;
		        }						
		        ROP_Pixel((Unsgn16)fill_count,(Unsgn16 *)dst_lft_adr);
		        dst_lft_adr = (Unsgn8 *) ((Unsgn32) dst_lft_adr + 2);
		    }						
	        }							
	        if ((dst_lft_adr <= dst_rht_adr) && (fill_count > 0))
	        {							
		    ROP_Pixel(((*fill_adr << 8) | *fill_adr),cg2rs->prime);
		    ++fill_adr;
		    --fill_count;
		    if ((Unsgn32)dst_lft_adr + 1 >= (Unsgn32)dst_rht_adr)	
		        *dst_lft_adr++ = (Unsgn8)fill_count;
		    else						
		    {						
		        while ((dst_lft_adr < dst_rht_adr)&&(fill_count > 0))
		        {						
			    ROP_Pixel(*fill_adr++,dst_lft_adr++);
			    --fill_count;
		        }						
		        ROP_Pixel((Unsgn8)fill_count,dst_lft_adr++);
		    }						
	        }							
	    }							
	    if (++cur_fill_y >= cg2rs->fill_height)
	    {
	        cur_fill_y = 0;
	        cg2rs->fill_lft_adr = cg2rs->fill_base_adr;
	        cg2rs->fill_strt_adr = (Unsgn8 *)((Unsgn32)cg2rs->fill_lft_adr
					+ cg2rs->fill_strt_x);
	    }
	    else
	    {
	        cg2rs->fill_strt_adr += cg2rs->fill_linebytes;
	        cg2rs->fill_lft_adr += cg2rs->fill_linebytes;
	    }
	    cg2rs->dst_lft_adr += cg2rs->dst_linebytes;
	    cg2rs->dst_rht_adr += cg2rs->dst_linebytes;
	}  	
}

