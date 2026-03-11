#ident "@(#)cg2TxGlR.c	23.5 91/11/15 LIBSHAPES_DD_CG2 SMI"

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
 * CG2 rendering routines for glyph texturing.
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
#include "ras.h"
#include "gly_typ.h"

#define	ROP_Pixel(src,dst)	(*(dst) = (src))

/*
 * Mem_Tex_Glyph_1_8_8(cg2gs)
 *
 *          Copy pixels from 8 bit deep texture map region to 8 bit deep
 *	destination region through a 1 bit deep glyph mask which acts as an
 *	additional clip mask.  Always copies from left to right.  This routine
 *	operates on multiple bytes simultaneously and assures proper
 *	allignment for allignment sensitive machine architectures.
 *
 */
Cg2_Tex_Glyph_1_8_8(cg2gs)
/*	--needs--		*/
	SH_CG2_GLY_SETUP *cg2gs;   /* cg2 glyph rendering setup structure */
{								
FAST	Unsgn8	*fill_adr,*dst_lft_adr,*dst_rht_adr;
FAST	Unsgn32	*gly_int;
FAST	Unsgn32	gly_pxls,gly_mask;
FAST	Sgn32	fill_count;
	Sgn32	cur_y;
	Sgn32	cur_fill_y = cg2gs->fill_frst_y;

	for (cur_y = cg2gs->dst_frst_y; cur_y < cg2gs->dst_last_y; cur_y++)
	{
	    fill_adr = (Unsgn8 *) cg2gs->fill_strt_adr;
	    dst_lft_adr = (Unsgn8 *) cg2gs->dst_lft_adr;
	    dst_rht_adr = (Unsgn8 *) cg2gs->dst_rht_adr;
	    fill_count = cg2gs->fill_strt_width;
	    gly_int = (Unsgn32 *) ((Unsgn32) cg2gs->gly_lft_adr & ~3L);
	    gly_pxls = *gly_int++;
	    gly_mask = cg2gs->gly_lft_mask
			>> (((Unsgn32) cg2gs->gly_lft_adr & 3L) << 3);
								
	    while (dst_lft_adr <= dst_rht_adr)				
	    {							
	        if (fill_count <= 0)					
	        {							
		    fill_count = cg2gs->fill_width;
		    fill_adr = (Unsgn8 *) cg2gs->fill_lft_adr;
	        }							
	        while ((dst_lft_adr <= dst_rht_adr) && (fill_count > 0))
	        {							
		    if (gly_pxls & gly_mask)
		    {						
		        ROP_Pixel(((*fill_adr << 8) | *fill_adr),cg2gs->prime);
		        ROP_Pixel((Unsgn8)fill_count,dst_lft_adr);
		    }						
		    ++fill_adr;
		    ++dst_lft_adr;
	            if (!(gly_mask >>= 1))				
	            {						
		        gly_mask = 0x80000000;
		        gly_pxls = *gly_int++;
	            }						
		    --fill_count;
	        }							
	    }							
	    if (++cur_fill_y >= cg2gs->fill_height)
	    {
	        cur_fill_y = 0;
	        cg2gs->fill_lft_adr = cg2gs->fill_base_adr;
	        cg2gs->fill_strt_adr = (Unsgn8 *)((Unsgn32) cg2gs->fill_lft_adr
					+ cg2gs->fill_strt_x);
	    }
	    else
	    {
	        cg2gs->fill_strt_adr += cg2gs->fill_linebytes;
	        cg2gs->fill_lft_adr += cg2gs->fill_linebytes;
	    }
	    cg2gs->gly_lft_adr += cg2gs->gly_linebytes;
	    cg2gs->dst_lft_adr += cg2gs->dst_linebytes;
	    cg2gs->dst_rht_adr += cg2gs->dst_linebytes;
	}
}
