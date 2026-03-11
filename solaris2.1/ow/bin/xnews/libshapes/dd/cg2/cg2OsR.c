#ident "@(#)cg2OsR.c	23.3 91/07/07 LIBSHAPES_DD_CG2 SMI"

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
 * CG2 rendering routines for opaque stippling.
 *
 */

#include "di/shapes.h"
#include "sh_CTX.h"
#include "ras_typ.h"

#define	ROP_Pixel(src,dst)	(*(dst) = (src))

/*
 * Cg2_OStpl_Raster_8_8(cg2rs)
 *
 *          Opaque stipples pixels into an 8 bit deep destination region
 *	using a stipple map derived from anding an 8 bit deep fill raster
 *	with a 1 bit plane mask.  This routine thus provides copy plane
 *	functionality.  Always travels from left to right.  This routine
 *	operates on 32 bits simultaneously and assures proper allignment
 *	for allignment sensitive machine architectures.  This routine must
 *	always be compiled with the BIT_PLANE compiler flag enabled.
 *
 *	Local variable definitions:
 *		dst_count	= destination scanline pixel count
 *		fill_count	= stipple scanline pixel count
 *		fill_char	= stipple pixel address character sized pointer
 *		fill_plane_mask = plane enable mask of fill raster
 *		dst_char	= destination address character sized pointer
 *
 */
Cg2_OStpl_Raster_8_8(cg2rs)
/*	--needs--		*/
FAST	SH_CG2_RAS_SETUP *cg2rs; /* cg2 raster rendering setup structure */
{								
FAST	Sgn32	fill_count,dst_count;
FAST	Unsgn8	*dst_char,*fill_char;
FAST	Unsgn16	dst_pxls;
FAST	Unsgn8	fg_clr = cg2rs->fgnd_color;
FAST	Unsgn8	bk_clr = cg2rs->bknd_color;
FAST	Unsgn8	fill_plane_mask = cg2rs->fill_plane_mask;
	Sgn32	pxl;
	Sgn16	n = cg2rs->dst_last_y - cg2rs->dst_frst_y;
	Sgn32	cur_fill_y = cg2rs->fill_frst_y;

	while (--n >= 0)
	{
	    dst_count = cg2rs->dst_width;
	    fill_count = cg2rs->fill_strt_width;
	    fill_char = (Unsgn8 *) cg2rs->fill_strt_adr;
	    dst_char = (Unsgn8 *) cg2rs->dst_lft_adr;
								
	    if (((Unsgn32) dst_char & 1L) && (dst_count > 0))
	    {							
		if (*fill_char++ & fill_plane_mask)
		    ROP_Pixel((Unsgn16)((fg_clr << 8) | fg_clr),cg2rs->prime);
	        else						
		    ROP_Pixel((Unsgn16)((bk_clr << 8) | bk_clr),cg2rs->prime);
	        --dst_count;
	        ROP_Pixel((Unsgn8)fill_count,dst_char++);
	    }							
	    if (--fill_count <= 0)					
	    {							
		fill_count = cg2rs->fill_width;
		fill_char = cg2rs->fill_lft_adr;
	    }							
	    if (dst_count > 1)						
	    {							
	        dst_pxls = (*fill_char++ & fill_plane_mask) ? fg_clr : bk_clr;
	        if (--fill_count <= 0)					
	        {							
		    fill_count = cg2rs->fill_width;
		    fill_char = cg2rs->fill_lft_adr;
	        }							
	        dst_pxls <<= 8;
	        dst_pxls |= (*fill_char++ & fill_plane_mask) ? fg_clr : bk_clr;
	        ROP_Pixel(dst_pxls,cg2rs->prime);
	        if (--fill_count <= 0)					
	        {							
		    fill_count = cg2rs->fill_width;
		    fill_char = cg2rs->fill_lft_adr;
	        }							
	        dst_count -= 2;
	        while (dst_count > 7)
	        {							
	            if (fill_count <= 0)
	            {							
		        fill_count = cg2rs->fill_width;
		        fill_char = cg2rs->fill_lft_adr;
	            }							
	            if (fill_count > 7)
	            {							
		        for (pxl = 3; pxl >= 0; --pxl)			
		        {						
	        	    dst_pxls = (*fill_char++ & fill_plane_mask)
					 ? fg_clr : bk_clr;
	        	    dst_pxls <<= 8;
	        	    dst_pxls |= (*fill_char++ & fill_plane_mask)
					 ? fg_clr : bk_clr;
		    	    ROP_Pixel(dst_pxls,(Unsgn16 *)dst_char);
			    dst_char = (Unsgn8 *) ((Unsgn32) dst_char + 2);
		        }						
		        fill_count -= 8;
	            }							
	            else						
	            {							
		        for (pxl = 3; pxl >= 0; --pxl)			
		        {						
	        	    dst_pxls = (*fill_char++ & fill_plane_mask)
					 ? fg_clr : bk_clr;
		            if (--fill_count <= 0)
		            {						
		    	        fill_count = cg2rs->fill_width;
		    	        fill_char = cg2rs->fill_lft_adr;
		            }						
	        	    dst_pxls <<= 8;
	        	    dst_pxls |= (*fill_char++ & fill_plane_mask)
					 ? fg_clr : bk_clr;
		    	    ROP_Pixel(dst_pxls,(Unsgn16 *)dst_char);
			    dst_char = (Unsgn8 *) ((Unsgn32) dst_char + 2);
		            if (--fill_count <= 0)
		            {						
		    	        fill_count = cg2rs->fill_width;
		    	        fill_char = cg2rs->fill_lft_adr;
		            }						
		        }						
	            }							
	            dst_count -= 8;
	        }							
		ROP_Pixel(dst_pxls,(Unsgn16 *)dst_char);
		dst_char = (Unsgn8 *) ((Unsgn32) dst_char + 2);
	        if (--dst_count >= 0)
	        {							
		    if (*fill_char++ & fill_plane_mask)
		     ROP_Pixel((Unsgn16)((fg_clr << 8) | fg_clr),cg2rs->prime);
	            else						
		     ROP_Pixel((Unsgn16)((bk_clr << 8) | bk_clr),cg2rs->prime);
	        }							
	        while (--dst_count >= 0)
	        {							
	    	    if (--fill_count <= 0)
	    	    {						
		        fill_count = cg2rs->fill_width;
		        fill_char = cg2rs->fill_lft_adr;
		    }
		    if (*fill_char++ & fill_plane_mask)
			 ROP_Pixel(fg_clr,dst_char++);
		    else ROP_Pixel(bk_clr,dst_char++);
	        }							
	        ROP_Pixel(bk_clr,dst_char);
	    }							
	    if (++cur_fill_y >= cg2rs->fill_height)
	    {
	        cur_fill_y = 0;
	        cg2rs->fill_lft_adr = cg2rs->fill_base_adr;
	        cg2rs->fill_strt_adr = (Unsgn8 *) ((Unsgn32) cg2rs->fill_lft_adr
					+ cg2rs->fill_strt_x);
	    }
	    else
	    {
	        cg2rs->fill_strt_adr += cg2rs->fill_linebytes;
	        cg2rs->fill_lft_adr += cg2rs->fill_linebytes;
	    }
	    cg2rs->dst_lft_adr += cg2rs->dst_linebytes;
	}  	
}
