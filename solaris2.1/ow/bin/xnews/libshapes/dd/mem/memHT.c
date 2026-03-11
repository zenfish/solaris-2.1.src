#ident "@(#)memHT.c	1.6 91/11/14 LIBSHAPES_DD_MEM SMI"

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
 * Stuff to handle halftoning.
 *
 */

#include "di/shapes.h"
#include "sh_CTX.h"
#include "sh_RAS.h"
#include "sh_HALFTN.h"
#include "graytbl.inc"

static useclock;

static RASTER
init_grays(greylevel)
{				/* initialize the gray rasters */
    register    i;
    RASTER     *rasp = graypattern_map[greylevel];
	
    if (!rasp) return 0;
    if (*rasp == 0) {
	assert(gray_raster[0] == 0);
	for (i = 0; i < NUM_GRAY_PATTERNS; i++) {
	    COORD_2D coord;
	    RASTER raster = Create_Raster(RAS_MEMORY, NULL);

	    /* errorif(raster == NULL); */
	    Set_Raster(raster, RAS_DEPTH, 1);
	    Set_Raster(raster, RAS_DIM, Coord_2D(&coord,
		   SIZE_GRAY_PATTERNS, SIZE_GRAY_PATTERNS));

	    Write_Raster(raster, grayshade_pixels[i],
		     RAS_ALIGN_32 | RAS_OPT_SPACE);

	    gray_raster[i] = raster;
	}
	assert(gray_raster[0] != 0);
    }
    return (*rasp);
}

RASTER   
comphalftone(ctx, greylevel)
    CONTEXT ctx;

{
    register    n, brick;
    struct HALFTN_cache *this, *bestp;
    register HALFTN ht = (HALFTN) Get_Context(ctx, CTX_HALFTONE);

    if (greylevel >= 255 || greylevel <= 0)
	return 0;
    if (!ht) 
	return init_grays(greylevel);
    bestp = this = ht->htcache;
    for (n = HTCACHESIZE; --n >= 0; this++)
	if (this->grey == greylevel) {
	    this->lastused = ++useclock;
	    return (this->pattern);
	} else if (this->lastused < bestp->lastused)
	    bestp = this;
    {
	COORD_2D    dims;
	register unsigned char *threshold;
	register unsigned long *tile0, *tile;
	register    h, RAS_LINEWORDS, offset;

	/* if (bestp->pattern) Destroy_Obj( bestp->pattern); */

	if (bestp->pattern == NULL) {
	    bestp->pattern = Create_Raster(RAS_MEMORY, NULL);
	    Set_Raster(bestp->pattern, RAS_DEPTH, 1);
	    /* watch out, the COORD_2D is 16 bits, it may not hold ht->w */
	    Set_Raster(bestp->pattern, RAS_DIM, Coord_2D(&dims, ht->w, ht->w));
	}
	assert(bestp->pattern->RAS_DIM.x == ht->w); 
	assert(bestp->pattern->RAS_DIM.y == ht->w); 
	tile = (unsigned long *) bestp->pattern->RAS_DATA;
	RAS_LINEWORDS = (ht->w + 31) >> 5;
	threshold = (unsigned char *)Get_Halftone(ht, HT_THRESHOLD);
	assert(threshold);
	
	/* produce the first strip of pattern */
	for (h = ht->h; --h >= 0; ) {
	    n = ht->w;
	    tile0 = tile;
	    while (1) {
		register    bitsleft=32;
		register unsigned long word = 0;
		do {
		    if (--n < 0) {
			if (bitsleft < 32) { 
			    /* recycle the tail to the beginning */
			    if (ht->w>32) {
				*tile++ = (word << bitsleft)
					| ((*tile0)>>(32-bitsleft));
			    } else {
				*tile = (word <<= bitsleft);
				while (bitsleft>0) {
				    *tile |=  (word >>= ht->w);
				    bitsleft -= ht->w;

				}
				tile++;
			    }
			}
			goto donerow;
		    }
		    word <<= 1;
		    if ((unsigned)greylevel < (unsigned)*threshold++)
			word |= 1;	/* black the pixel */
		} while (--bitsleft > 0);
		*tile++ = word;
	    }
	donerow: ;
	    assert((int) tile == (int) bestp->pattern->RAS_DATA + 
			(ht->h - h) * bestp->pattern->RAS_LINEBYTES);
	}
	/* raplicate the pattern with offset from the first strip of pattern */
	offset = 0;
	for ( h = ht->h; h <ht->w; h++) {
	    register unsigned long word;
	    register k0, k1, ofst;
	    if ( (h % ht->h) == 0) {
		tile0 = (unsigned long *) bestp->pattern->RAS_DATA;
		offset = (offset + ht->offset) % ht->w;
	    } else tile0 += RAS_LINEWORDS;
	    n = RAS_LINEWORDS;
	    ofst = offset;
	    while (--n >= 0) {
		k0 = ofst >>5; k1 = ofst % 32; 
		*tile = (*(tile0 + k0))  << k1;
		if (k0 == (RAS_LINEWORDS -1) )
		    *tile |= (*tile0) >> ((ht->w % 32) - k1);
		else if (k1) /* warning there is a bug in right shift 32 bits */
		    *tile |= (*(tile0 + k0 + 1)) >> (32-k1);
		tile++;
		ofst = (ofst+32) % ht->w;
	    }
	}
    }
    bestp->lastused = ++useclock;
    bestp->grey = greylevel;
    return (bestp->pattern);
}


