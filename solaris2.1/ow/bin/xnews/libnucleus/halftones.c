#ident "@(#)halftones.c	24.5 90/12/21 LIBNUCLEUS SMI"


/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

/*-
 * halftones.c - Stuff to handle halftoning.
 */

#include <server/server.h>
#include <portable/portable.h>

#include <NeWS/PostScript.h>
#include <NeWS/input.h>


extern void cv_init_grays();

static      useclock;


RASTER     *
comphalftone(greylevel)
{
    register    n;
    struct cs_htcache *this,
               *bestp;
    register HALFTONE ht;

    ht = (HALFTONE) entity_addr(((GRAPHICS_CONTEXT) entity_addr(current_process->gontext))->halftone);
    if (greylevel >= 255 || greylevel <= 0)
	return 0;
    if (ht == 0 || !is_string_type(ht->threshold.type)) {
	extern RASTER *graypattern_map[256];
	RASTER     *rasp = graypattern_map[greylevel];
	if (rasp && *rasp == 0)
	    cv_init_grays();
	return rasp;
    }
    bestp = this = ht->htcache;
    for (n = HTCACHESIZE; --n >= 0; this++)
	if (this->grey == greylevel) {
	    this->lastused = ++useclock;
	    return &this->pattern;
	} else if (this->lastused < bestp->lastused)
	    bestp = this;
    if (bestp->pattern == 0) {
	COORD_2D    dims;
	bestp->pattern = Create_Raster(RAS_MEMORY, NULL);
	Set_Raster(bestp->pattern, RAS_DEPTH, 1);
	Set_Raster(bestp->pattern, RAS_DIM, Coord_2D(&dims, ht->w, ht->h));
    } {
	register unsigned char *mtx = corpus_of(ht->threshold)->corpus.string.chars
	+ ht->threshold.value.substring.start;
	register long *tile = (long *) bestp->pattern->RAS_DATA;
	register    bitsleft;
	register    h = ht->h;
	assert(bestp->pattern->RAS_LINEBYTES == (((ht->w + 31) >> 5) << 2));
	assert(mtx);
	assert(ht->w * ht->h == ht->threshold.value.substring.length);
	while (--h >= 0) {
	    n = ht->w;
	    while (1) {
		register long word = 0;
		for (bitsleft = 32; --bitsleft >= 0;) {
		    if (--n < 0) {
			if (bitsleft < 31)
			    *tile++ = word << (bitsleft + 1);
			goto donerow;
		    }
		    word <<= 1;
		    if (*mtx++ <= greylevel)
			word |= 1;
		}
		*tile++ = word;
		assert((int) tile <= (int) bestp->pattern->RAS_DATA + (ht->h - h) * bestp->pattern->RAS_LINEBYTES);
	    }
    donerow:;
	    assert((int) tile == (int) bestp->pattern->RAS_DATA + (ht->h - h) * bestp->pattern->RAS_LINEBYTES);
	}
    }
    bestp->lastused = ++useclock;
    bestp->grey = greylevel;
    return &bestp->pattern;
}





unsigned char *
get_halftone(htw, hth)
    int        *htw,
               *hth;
{
    register HALFTONE ht;
    ht = (HALFTONE) entity_addr(((GRAPHICS_CONTEXT) entity_addr(current_process->gontext))->halftone);
    if (ht == 0 || !is_string_type(ht->threshold.type))
	return 0;
    *htw = ht->w;
    *hth = ht->h;
    return (corpus_of(ht->threshold)->corpus.string.chars
	    + ht->threshold.value.substring.start);
}

initialize_halftones()
{

}
