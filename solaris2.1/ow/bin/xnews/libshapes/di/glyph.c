#ident "@(#)glyph.c	23.11 92/02/18 LIBSHAPES/DI SMI"  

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
 *	@@@@@  @     @   @  @@@@   @   @
 *	@      @     @   @  @   @  @   @
 *	@  @@  @      @ @   @@@@   @@@@@
 *	@   @  @       @    @      @   @
 *	@@@@@  @@@@@   @    @      @   @
 *
 *	GLYPH Object Operators
 *
 ****/
#include "di/shapes.h"
#ifdef	SH_USER
#include "sh_palloc.h"
#include "sh_memaccount.h"
#else	/* SH_USER */
#include <palloc/palloc.h>
#include <palloc/memaccount.h>
#endif	/* SH_USER */
#include "sh_RAS.h"
#include "sh_glyph.h"
#include "di/fb_render.h"
#include "di/fb_ctx.h"

#ifndef	SH_NO_GLYPHS

#ifdef NEWSPLATE
extern short IN_RECORDING_MODE;
#endif /* NEWSPLATE */

/****
 *
 * glyph_linebytes(t, w)
 * Returns the linebytes of the glyph data area based on
 * dimensions and type.
 *
 ****/
static int
glyph_linebytes(t, w)
/*    --needs--			 */
FAST	RAS_data_type t;
FAST	Unsgn16	w;
{
	assert((t&RAS_DEPTH_MASK)==RAS_DEPTH_1);/* only 1 bit glyphs */
	w = (Unsgn16)((w + 7)) >> 3;
	if (t & RAS_ALIGN_16)
	  {
	   assert(((w + 1) & ~1) == 2);	/* and 16 bit alignment is only
					 * supported for narrow characters */
	   w = (w + 1) & ~1;
	  }
#ifdef	SH_USER
	else if (!(t & RAS_ALIGN_8))
#else	/* SH_USER */
	else
#endif	/* SH_USER */
	  {
	   assert(t & RAS_ALIGN_32);
	   w = (w + 3) & ~3;
	  }
	return (w);
}

/****
 *
 * sh_Create_Glyph(t, w, h)
 * Create glyph of given dimensions
 *
 * returns:
 *   GLYPH or NULL on error
 *	GLYPH_TYPE	= t
 *	GLYPH_WIDTH	= w
 *	GLYPH_HEIGHT	= h
 *	GLYPH_DATA	= uninitialized
 *
 ****/
GLYPH
sh_Create_Glyph(t, w, h)
	RAS_data_type	t;
	Unsgn16		w, h;
{
extern	Sgn32	sh_shapes_family;
FAST GLYPH	g;
FAST Unsgn16	linebytes;

	assert(w > 0 && h > 0 && w < 32767 && h < 32767);
	linebytes = glyph_linebytes(t, w);
#ifdef NEWSPLATE
        if (IN_RECORDING_MODE) { /* set by libcscript/recording.c = temp hack */
	    /* need 4 extra bytes for the unique_id */
	    g = (GLYPH) palloc(NULL, sizeof(struct sh_glyph) 
			       + 4 + linebytes * h);
	    MA_create(sh_shapes_family, 0,
		      sizeof(struct sh_glyph) + 4 + linebytes * h);
	} else {
	g = (GLYPH) palloc(NULL, sizeof(struct sh_glyph) + linebytes * h);
	MA_create(sh_shapes_family, 0,
		  sizeof(struct sh_glyph) + linebytes * h);
        }
#else
	g = (GLYPH) palloc(NULL, sizeof(struct sh_glyph) + linebytes * h);
	MA_create(sh_shapes_family, 0,
		  sizeof(struct sh_glyph) + linebytes * h);
#endif /* NEWSPLATE */
	if (g == NULL)
	  {
	   Error_Internal(SH_GLYPH_CREATE,
		       "Create_Glyph: Cannot create glyph.");
	   return (NULL);	/* OOM OK */
	  }
	g->gl_TYPE = t;
	g->gl_WIDTH = w;
	g->gl_HEIGHT = h;
	g->gl_LINEBYTES = linebytes;
#ifdef NEWSPLATE 
        g->gl_empty = 0; /* newsplate  needs to guarantee that this is zero */
#endif /*NEWSPLATE */
	return (g);
}

/****
 *
 * sh_Destroy_Glyph(g)
 * Free the space associated with the glyph object "g".
 *
 ****/
void
sh_Destroy_Glyph(g)
/*    --needs--			 */
FAST	GLYPH	g;
{
extern	Sgn32	sh_shapes_family;
#ifdef NEWSPLATE
	MA_destroy(sh_shapes_family, 0, Get_Glyph(g, GLYPH_SIZE));
#else
	MA_destroy(sh_shapes_family, 0,
		sizeof(struct sh_glyph) + g->gl_LINEBYTES * g->gl_HEIGHT);
#endif /* NEWSPLATE */
	pfree(g);
}

/****
 *
 * sh_Get_Glyph_SIZE(g)
 *
 * returns:
 *   byte size of glyph
 *
 ****/
int
sh_Get_Glyph_SIZE(g)
/*    --needs--			 */
FAST	GLYPH	g;
{
	assert(g->gl_LINEBYTES == glyph_linebytes(g->gl_TYPE, g->gl_WIDTH));
#ifdef NEWSPLATE
	/* 4 extra bytes for the unique_id */
	if (IN_RECORDING_MODE) /* turned on by recording.c = temp hack */
	  if (g->gl_empty) {
	      return sizeof(struct sh_glyph) + 4;
	  } else {
	      return sizeof(struct sh_glyph) + 4 + 
		                             g->gl_LINEBYTES * g->gl_HEIGHT;
	  }	      
	else	
#endif /* NEWSPLATE */
	  return sizeof(struct sh_glyph) + g->gl_LINEBYTES * g->gl_HEIGHT;
}

/****
 *
 * Set_Glyph(g, attr, val)
 * Set glyph attribute.
 *	GLYPH_DATA	Set from user data area
 *	GLYPH_RASTER	Set from memory raster
 *
 ****/
void
sh_Set_Glyph(g, attr, data)
/*    --needs--			 */
FAST	GLYPH	g;
	GLYPH_attr attr;
FAST	RASTER	data;
{
/*    --calls--			 */
extern	void	sh_Pack_Data();	/* copy raster data */

/*    --uses--			 */
	RAS_data_type type;
FAST	unsigned char *src_ptr;
	Unsgn8	skew = 0;

	switch (attr)
	  {
	   case GLYPH_DATA:
	   sh_Pack_Data(g + 1, g->gl_TYPE, data, g->gl_TYPE,
			g->gl_WIDTH, g->gl_HEIGHT, 0, 0);
	   break;

	   case GLYPH_RASTER:
	   src_ptr = (unsigned char *)
		((Unsgn32) data->RAS_DATA) +
			((Get_Raster(data, RAS_YORG) - data->ras_base.y)
			    * data->RAS_LINEBYTES);
	   type = g->gl_TYPE & ~RAS_DEPTH_MASK;
	   switch(data->RAS_DEPTH)
	     {
	      case 1:
	      type |= RAS_DEPTH_1;
	      src_ptr = (unsigned char *)
		((Unsgn32) src_ptr + ((Get_Raster(data, RAS_XORG) -
			data->ras_base.x) >> 3));
	      skew = (Get_Raster(data, RAS_XORG) - data->ras_base.x) & 0x7;
	      break;

	      case 8:
	      type |= RAS_DEPTH_8;
	      src_ptr = (unsigned char *)
		((Unsgn32) src_ptr + Get_Raster(data, RAS_XORG) -
				     data->ras_base.x);
	      break;

	      case 32:
	      type |= RAS_DEPTH_32;
	      src_ptr = (unsigned char *)
 		((Unsgn32) src_ptr + ((Get_Raster(data, RAS_XORG) -
				       data->ras_base.x) << 2));
	      break;

	      default:
	      break;
	     }
	   sh_Pack_Data(g + 1, g->gl_TYPE, src_ptr,
			type, g->gl_WIDTH, g->gl_HEIGHT,
			data->RAS_LINEBYTES, skew);
	   break;

	   default:
	   Error_Internal(SH_GLYPH_ATTR, "Set_Glyph: Illegal glyph attribute.");
	  }
}

#ifndef SH_USER
#ifndef LITTLEENDIAN

/*
 * sh_Optimize_Glyph(glyph, left_columns_removed, top_lines_removed)
 *      Given a glyph, if possible, create a new glyph which uses memory
 *      more efficiently. The original glyph is not modified.
 *      
 * Optimizations performed:
 *      1. Columns on the left of the glyph which are contain only zeros are
 *         ommitted. The number of columns removed is returned in
 *         the argument left_columns_removed
 *      2. For narrow glyphs < 32 bits, if the glyph contains enough blank
 *         columns at the right edge of the glyph, the new glyph may have
 *	   different padding. That is, gl_LINEBYTES might be reduced from
 *	   4 to 2.
 *      3. Blank scanlines at the top of the glyph are removed. The number
 *         of lines removed is returned in the argument top_lines_removed.
 *      4. Blank scanlines at the bottom of the glyph are removed.
 */
 
GLYPH
sh_Optimize_Glyph(GLYPH glyph, int *left_columns_removed, int *top_lines_removed)
{
	int	left;
	int	right;
	int	top;
	int	bottom;
	int	y, x;
	int	height = glyph->gl_HEIGHT;
	int	width = glyph->gl_WIDTH;
	int	glb = glyph->gl_LINEBYTES;
	int	new_width, new_height, align;
	GLYPH	new_glyph;
	Unsgn8	*pstart = (Unsgn8 *) (glyph + 1);
	Unsgn8	*p;
	Unsgn32	leftbits, rightbits;
	int	ileft, iright;

	/* find number of blank lines at top */
        for (y = 0, p = pstart; y < height; y++) {
            for (x = 0; x < glb; x++) {
                if (*p++)
                    break;
            }
            if (x < glb)
                break;
        }
	top = y;

	if (top == height) {
	    /* glyph data is empty */
	    left = width;
	    right = 0;
	    bottom = 0;
	} else {
	    /* find the number of blank lines at bottom */
	    bottom = 0;
	    p = pstart + (height*glb); /* one byte past the end */
	    while (1) {
		/* there is a non-zero byte in glyph so this loop terminates*/
		for (x=glb-1; x >= 0; x--) {
		    if (*--p)
			break;
		}
		if (x >= 0)
		    break;
		bottom++;
	    }

	    pstart += top * glb;	/* skip the blank lines */

	    /* find the leftmost non-zero byte in the glyph */
	    leftbits = 0;
	    ileft = -1;
	    do {
		ileft++;
		for (y = height - top - bottom, p = pstart; --y >= 0; p += glb) {
		    leftbits |= p[ileft];
		}
	    } while (leftbits == 0);

	    /* find the rightmost non-zero byte in the glyph */
	    rightbits = 0;
	    iright = glb;
	    do {
		iright--;
		for (y = height - top - bottom, p = pstart; --y >= 0; p += glb) {
		    rightbits |= p[iright];
		}
	    } while (rightbits == 0);

	    /* count the zero bits at left */
	    for (left = ileft<<3; (leftbits & 0x80) == 0; leftbits<<= 1)
		left++;
	    
	    /* find first non-zero bits at right edge */
	    for (x = ((iright+1)<<3) - 1; (rightbits & 1)== 0; rightbits>>= 1)
		x--;

	    assert(x < width); /* bits at width and beyond better be zero */

	    right = width - x - 1;
	}

	/* set the return values */
	*top_lines_removed = top;
	*left_columns_removed = left;

	if ((left == 0) && (right == 0) && (top == 0) && (bottom==0))
	    return NULL;	/* can't optimize it */

	assert((left >=0) && (right >=0) && (top >= 0) && (bottom >=0));

	new_width  = width - left - right;
	new_height = height - top - bottom;

	if ((new_width == 0) || (new_height == 0)) {
	    /* allocate the smallest possible glyph */
	    new_glyph = Create_Glyph(RAS_OPT_SPEED|RAS_DEPTH_1|RAS_ALIGN_16,
			    1, 1);
	    if (new_glyph)
		*(Unsgn16*)(new_glyph+1) = 0;	/* set data to 0 */
	    return new_glyph;
	}

	/* try and compact narrow characters into linebytes == 2 */
	if (new_width <= 16)
	    align = RAS_ALIGN_16;
	else
	    align = RAS_ALIGN_32;

	new_glyph = Create_Glyph(RAS_OPT_SPEED | RAS_DEPTH_1 | align,
			    new_width, new_height);
	if (new_glyph != NULL) {
	    Unsgn8 *dleft = (Unsgn8 *)(new_glyph+1);
	    Unsgn8 *sleft = (Unsgn8 *)(glyph+1);
	    Unsgn8 *d;
	    Unsgn8 *s;
	    int	h = new_glyph->gl_HEIGHT;
	    int	dglb = new_glyph->gl_LINEBYTES;
	    int	sglb = glyph->gl_LINEBYTES;
	    int	i;
	    Unsgn8 b1, b2;
	    int	shift1, shift2;
	    int	same_length;

	    sleft += top * sglb;

	    shift1 = left & 0x7;
	    shift2 = 8 - shift1;
	    sleft += (left >> 3);
	    same_length = (dglb == (sglb - (left>>3))) ? 1 :0;
	    do {
		i = dglb;
		d = dleft;
		s = sleft;

		b1 = *s++ << shift1;
		while (--i > 0) {
		    b2 = *s++;
		    *d++ = b1 | (b2 >> shift2);
		    b1 = b2 << shift1;
		}
		if (same_length)
		    *d = b1;
		else
		    *d = b1 | (*s >> shift2);

		sleft += sglb;
		dleft += dglb;
	    } while (--h > 0);
	}

	return new_glyph;
} 

#else /* LITTLEENDIAN */

GLYPH
sh_Optimize_Glyph(GLYPH glyph, int *left_columns_removed, int *top_lines_removed)
{
#error    This function hasn't been be ported to LITTLEENDIAN
	return NULL;
}
#endif /* SH_USER */

#endif /* LITTLEENDIAN */
#endif	/* SH_NO_GLYPHS */
