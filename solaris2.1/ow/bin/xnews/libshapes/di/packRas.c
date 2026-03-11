#ident "@(#)packRas.c	23.3 91/11/14 LIBSHAPES/DI SMI"  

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
 *	@@@@   @@@   @@@  @   @  @@@@   @@@   @@@
 *	@   @ @   @ @     @  @   @   @ @   @ @
 *	@@@@  @@@@@ @     @@@    @@@@  @@@@@  @@@
 *	@     @   @ @     @  @   @  @  @   @     @
 *	@     @   @  @@@  @   @  @   @ @   @  @@@
 *
 *      Pack_Data - Copy raster data from one data area to the other according
 *		to specified padding attributes.
 *
 ****/
#include "di/shapes.h"
#include "sh_CTX.h"
#include "sh_RAS.h"

/****
 *
 * sh_Pack_Data(dst_ptr,dst_type,src_ptr,src_type,width,height,linebytes,skew)
 *
 * Copy and repack (if necessary) raster data.
 *
 * This routine returns the computed number of bytes per line in
 * the destination data region.
 *
 ****/
sh_Pack_Data(dst_ptr,dst_type,src_ptr,src_type,width,height,linebytes,skew)
FAST	Unsgn8 *dst_ptr;
	Unsgn8 dst_type;
FAST	Unsgn8 *src_ptr;
	Unsgn8 src_type;
FAST	Unsgn16  height, width, linebytes;
{
#ifdef	i386
static	Unsgn8	masktab[] = { 0XFF, 0X01, 0X03, 0X07, 0X0F, 0X1F, 0X3F, 0X7F };
#else	/* i386 */
static	Unsgn8	masktab[] = { 0XFF, 0X80, 0XC0, 0XE0, 0XF0, 0XF8, 0XFC, 0XFE };
#endif	/* i386 */
FAST	Unsgn16	src_linebytes, dst_linebytes; 
	Unsgn16	src_row_pad, dst_row_pad;
	Unsgn32	mask;
FAST	Unsgn16	i,j;

	switch ( ((dst_type & RAS_DEPTH_MASK)
	     << RAS_DEPTH_FLD_WDTH) | (src_type & RAS_DEPTH_MASK))
          {
           case (RAS_DEPTH_1 << RAS_DEPTH_FLD_WDTH) | RAS_DEPTH_1:
		if (linebytes) src_linebytes = linebytes;
		else
		{
		    src_linebytes = (Unsgn16)(width + 7)/8;
		    src_linebytes = 
			((src_type & RAS_ALIGN_8) ?  src_linebytes :
			((src_type & RAS_ALIGN_16) ? (src_linebytes + 1) & ~1 :
						    (src_linebytes + 3) & ~3));
		}
		dst_linebytes = (Unsgn16)(width + 7)/8;
		dst_linebytes = 
			((dst_type & RAS_ALIGN_8) ?  dst_linebytes :
			((dst_type & RAS_ALIGN_16) ? (dst_linebytes + 1) & ~1 :
						    (dst_linebytes + 3) & ~3));
		mask = masktab[width & 7];
		width = (Unsgn16)(width + 7)/8;
		src_row_pad = src_linebytes - width;
		dst_row_pad = dst_linebytes - width;

		/* Now, copy the data... */
		for (i = 0; i < height; i++) {
		if (skew)
		{
	    	  for (j = 0; j < width; j++) {
		    /* Copy some data */
#ifdef	i386
		    *(dst_ptr++) = (*src_ptr >> skew) |
					(*(src_ptr+1) << (8-skew));
#else	/* i386 */
		    *(dst_ptr++) = (*src_ptr << skew) |
					(*(src_ptr+1) >> (8-skew));
#endif	/* i386 */
		     src_ptr++;
	    	  } /* end of row copy */
	    	}
		 else
		 {
	    	  for (j = 0; j < width; j++) {
		    /* Copy some data */
		    *(dst_ptr++) = *(src_ptr++);
	    	  } /* end of row copy */
	    	 }
	    	  /* Now adjust pointers for row padding */
	    	  src_ptr += src_row_pad;
		  /* Clear unused pad bits & bytes */
		  *(dst_ptr-1) &= mask;
	    	  for (j = 0; j < dst_row_pad; j++) *dst_ptr++ = 0;
		}
		break;

           case (RAS_DEPTH_8 << RAS_DEPTH_FLD_WDTH) | RAS_DEPTH_8:
		if (linebytes) src_linebytes = linebytes;
		else
		{
		    src_linebytes = 
			((src_type & RAS_ALIGN_8) ?  width :
			((src_type & RAS_ALIGN_16) ? (width + 1) & ~1 :
						     (width + 3) & ~3));
		}
		dst_linebytes = 
			((dst_type & RAS_ALIGN_8) ?  width :
			((dst_type & RAS_ALIGN_16) ? (width + 1) & ~1 :
						     (width + 3) & ~3));
		src_row_pad = src_linebytes - width;
		dst_row_pad = dst_linebytes - width;

		/* Now, copy the data... */
		for (i = 0; i < height; i++) {
	    	  for (j = 0; j < width; j++) {
		    /* Copy some data */
		    *(dst_ptr++) = *(src_ptr++);
	    	  } /* end of row copy */
	    
	    	  /* Now adjust pointers for row padding */
	    	  src_ptr += src_row_pad;
	    	  for (j = 0; j < dst_row_pad; j++) *dst_ptr++ = 0;
		}
		break;

           default:
           eprintf("Pack_Data: unsupported raster depth combination\n", 0, 0);
	   return(NULL);
          }

	return(dst_linebytes);
}

