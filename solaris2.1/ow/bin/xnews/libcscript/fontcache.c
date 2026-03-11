#ident "@(#)fontcache.c	24.7 91/12/23 LIBCSCRIPT SMI"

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


#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <cscript/cs_common.h>
#include <cscript/cs_psfont.h>		/* includes cs_font.h */
#include <palloc/memaccount.h>
#include <Core/misc.h>			/* misc accounting types */

/*
 * Functions to support the font memory cache.  This is *not* the PostScript
 * font cache (which is, in reality, a character cache).  This is the NeWS
 * cache of allocated fonts that are currently not in use.
 */

extern Unsgn32 core_family;

/*
 * Find a null entry in the cache table.  Set the font mark, insert the font, 
 * and recalculate the current cache size.  If the mark is at the maximum,
 * must re-order table.
 * call_destroy_proc() already destroyed the cs_font_type; here we create
 * a cachedfont type for accounting purposes.
 */
#define STASHFONT(font) {						\
    font->cached = 1;							\
    cachetable[cachemark++] = font;					\
    cachesize += font->fsize;						\
    MA_destroy(core_family, cs_font_type, font->fsize);			\
    MA_create(misc_family, cachedfont, font->fsize);			\
}

/*
 * Set font memory cache size.  
 * If the new size is smaller than the *current* size (not current 
 * limit), free some space in the cache.  User specifies size in number 
 * of K, so calculate to do internal processing.  Size value was 
 * validated in nucleus code as being a positive number or 0.
 */
void
cs_setfontmem(size)
Sgn32	size;
{
    extern Sgn32  fontmemsize,
    		  cachesize,
		  cachetablesize;
    extern FONT *cachetable;
    extern void cv_freecachespace();
    register bytesize;

    bytesize = size * 1024;

    if (bytesize == fontmemsize)
	return;

    if (bytesize < fontmemsize) {
        if (bytesize < cachesize) {
    	    cv_freecachespace(cachesize - bytesize);
	}
    	if (bytesize == 0) {
            pfree((char *)cachetable);
            MA_adjust(misc_family, font_overhead,
			(unsigned)(0-(cachetablesize*sizeof(FONT))));
    	}
    } else {
	/*
	 * We're increasing the size of the cache.  If it's
	 * currently 0, we need to allocate the table.
	 */
	if (fontmemsize == 0) {
	    cachetable = (FONT *)palloc(cs_font_pool, 
			(cachetablesize*sizeof(FONT)));
	    MA_adjust(misc_family, font_overhead,
			cachetablesize*sizeof(FONT));
	}
    }
    fontmemsize = bytesize;
}

/*
 * Return current font memory cache size.  User wants
 * size in number of K, so calculate from fontmemsize.
 */
int
cs_currentfontmem()
{
    extern Sgn32 fontmemsize;

    return(fontmemsize/1024);
}

/*
 * Remove enough fonts from the cache to free up the requested
 * amount of space.
 * To free space: free up all slots that contain fonts with non-
 * zero refcounts; then find oldest entry to literally free if 
 * still need room.
 */
void
cv_freecachespace(amount)
Sgn32	amount;
{
    extern Sgn32  cachesize,
	 	  cachetablesize,
		  cachemark;
    extern FONT *cachetable;
    extern void cv_freefont();
    register i, tab;

    /*
     * Remove all entries from the cache that are in use again - 
     * have non-zero refcount.  Reset cached bit to indicate not 
     * in the cache.  Shrink table by copying it left as we move 
     * through the table; an entry is deleted by writing over it. 
     * When we're done, reset the top entries to NULL.
     */
    tab = 0;
    {
        register FONT *start,			/* start value */
		      *dentry,			/* entry overwriting */
		      *limit;			/* end of search */
    	register found = FALSE,			/* found font in use */
		 didmove = FALSE,		/* did a move */
		 keepsize = 0;			/* keep incremental sizes */
	     
        start  = &cachetable[0];
        dentry = &cachetable[0];
        limit  = &cachetable[cachemark];
        while (start < limit) {
	    if ((*start)->refcount > 0) {	/* font's in use */
	        cachemark--;
		found = TRUE;
		keepsize += (*start)->fsize;
		(*start)->cached = 0;
		MA_destroy(misc_family, cachedfont, (*start)->fsize);
		MA_create(core_family, cs_font_type, (*start)->fsize);
	    } else {				/* font's still cached */
		if (found == TRUE) {		/* had prior find */
	            cachesize -= keepsize;
	            tab += keepsize;
	            *dentry++ = *start;		/* do move - readjust table */
		    found = FALSE;
		    keepsize = 0;
		    didmove = TRUE;
		} else {			/* no prior find */
		    /* 
		     * If a move has been done, reset *dentry to readjust
		     * table to keep it in sync.  Increment dentry:  if
		     * haven't done a move, keep dentry even with start;
		     * if a move was done, just set *dentry so need to incr.
		     */
		    if (didmove == TRUE)
		    	*dentry = *start;
		    dentry++;	
		}
	    }
	    start++;
        }
	if (found == TRUE) {		/* we ended search on a find */
	    cachesize -= keepsize;
	    tab += keepsize;
	}
    }
    /*
     * If that gave us enough space, return.  Otherwise, calculate 
     * what we still need to free and continue.
     */
    if (tab >= amount)
	return;
    else
	amount -= tab;
    /*
     * Literally free the oldest entry until we've got the space we 
     * need.  i should never hit cachetablesize since we only call 
     * this function when the amount needed is < fontmemsize.
     */
    /*
     * REMIND: the (i < cachemark) and subsequent resetting of 
     * cachesize if (i == cachemark) should be removed at some point.
     * They're here because there's an unreproducible bug where the
     * cachesize is less than the amount we think we want to free.
     */
    i = 0;
    while ((amount > 0) && (i < cachemark)) {
        cachesize -= cachetable[i]->fsize;
   	amount -= cachetable[i]->fsize;

        cv_freefont(cachetable[i]);
	cachetable[i] = NULL;
	i++;
    }
    if (i == cachemark) 
	cachesize = 0;
    /*
     * Shrink cache table by copying it from cachetable[i] to
     * cachetable[0].
     */
    SHRINKCACHETABLE(0, i)
}

/*
 * Put a font in the font memory cache table.  
 *
 * Free the font if we have no cache.
 * Else: 
 *      NOOP if font is already cached; 
 *      if there's room in the cache, grow the table if it's full;
 *      if there's no room in the cache or font is bigger than the
 *		cache, make room;
 *      cache the font;
 */
void
cv_cachefont(font)
struct font *font;
{

    extern Sgn32  fontmemsize,
		  cachesize,
    		  cachetablesize,
		  cachemark;
    extern FONT *cachetable;
    extern void cv_freefont();
    register fontsize;

    /*
     * If we have no cache, free the font, and leave.
     */
    if (fontmemsize == 0) {
	cv_freefont(font);
	return;
    }
    /*
     * If font is already in table, leave.
     */
    if (font->cached)
	return;

    /*
     * See if there's room for the new font.
     */
    fontsize = font->fsize;

    assert(cachesize <= fontmemsize);

    if ((cachesize + fontsize) <= fontmemsize) {
    	/* 
     	 * If there's no free slot, grow the table by 50% more entries.
     	 */
	if (cachemark == cachetablesize) {
	    FONT *cachetmp;
	    register newsize,
		     growent;

	    growent = cachetablesize/2;
	    newsize = cachetablesize + growent;
	    cachetmp = (FONT *)prealloc((char *)cachetable, 
					(newsize * sizeof(FONT)));
	    MA_adjust(misc_family, font_overhead, 
					(growent * sizeof(FONT)));
	    /* 
	     * If we can't alloc space for a larger table, keep what 
	     * we've got - free enough space to fit the new font, add
	     * the new font, and leave.
 	     * If we have a new table: initialize it, fill it, and add 
	     * the new font.
	     */
	    if (cachetable == NULL) {
		cv_freecachespace(fontsize);
		STASHFONT(font)
		return;
	    }
	    /*
	     * Only zero the new memory - prealloc copied the old info
	     * into the beginning of the new table.
	     */
	    memset(((char *)cachetmp + (cachetablesize * sizeof(FONT))), 0, 
			(growent * sizeof(FONT)));
	    /* 
	     * Reset the table and size information.
	     */
	    cachetable = cachetmp;
	    cachetablesize = newsize;
	}
    } else {					/* no room */
	/* 
	 * If the font is bigger than or equal to the whole cache, grow
	 * the cache.  If the font's that big, someone went to some 
 	 * trouble to get it, so we won't nuke it on him/her.
	 * If we're just short space, free up the difference.
	 */
	if (fontsize >= fontmemsize) {
	    if (cachemark == cachetablesize) {
		/*
		 * 100 bytes is smaller than any font, so removing one 
		 * entry will suffice, and free up an entry.
		 * This is easier than growing the table by 1 entry.
	 	 */ 
		cv_freecachespace(100);
	    }
	    fontmemsize += fontsize;
	} else {
	    cv_freecachespace((cachesize + fontsize) - fontmemsize);
	}
    } 
    STASHFONT(font)		/* cache the font */
}

/*
 * Actually destroy a font.
 */
void
cv_freefont(font)
struct font *font;
{
    FONTFAMILY family;
    struct cachedfont *cfont,
		      *anchor;
    register 	i, 
		hash, calchash,
		filefont, iscached, fontsize;
	struct corpus *cache_finfo;	
    extern struct fontfamily_opsvector compfont_ops;

	cache_finfo = (struct corpus *)(refword(font) & ADDR_MASK);
	if (cache_finfo) {
		REF finfo_ref;
		assign_ref(finfo_ref, (ENTITY *)cache_finfo);
		decref(finfo_ref);
	}

    if (font->ftype == CompositeFont) {
	register COMPFONT cf = (COMPFONT) font;
	family = (FONTFAMILY) cf->fam.compfamily;
	iscached = 0;
	fontsize = cf->fsize;
	hash = HASHFONT(cf->matrix);
    } else {
	family = font->fam.family;
	iscached = font->cached;
	fontsize = font->fsize;
	hash = HASHFONT(font->matrix);
    }
    filefont = 0;

    /*
     * The printermatched entry is a special font: it's not
     * refcounted.  It's only freed when a family is destroyed 
     * (the free is done explicitly in that code).  Therefore, 
     * we'll never free the printermatched font here.  So assert 
     * that it isn't the font we're looking for.
     */
    if (family->printermatched != (struct cachedfont *)0 && 
	    family->printermatched != (struct cachedfont *)0xffffffff) {
        assert(font != family->printermatched->font);
    }
   
    /*
     * Any entries in the simple scale table are also in the hash
     * table.  So if there's a match here, just null the table
     * entry.  The lookup in the hash table will take care of things.
     */
    for (i = 0; i < FONTTABLESIZE; i++) {
        cfont = family->table[i];
	if ((cfont) && (cfont->font == font))
	    if (cfont->name == NULL)
	        family->table[i] = NULL;
    }
    /*
     * Find entry in hash table.  We're guaranteed one entry in this
     * table, so if we find it and free it, break out of the loop.
     */
    calchash = ((unsigned short)((hash >> 16) ^ hash)) % FONTHASHSIZE;
    anchor = cfont = family->hash[calchash];
    while (cfont != NULL) { 
	if (cfont->font == font) {
	    if (cfont->name) {			/* font read from a file */
	        cfont->font = NULL;
		filefont = 1;
		break;
	    } else {				/* user-defined */
		register struct cachedfont *freecf;
	
		freecf = cfont;
		if (cfont == family->hash[calchash]) {	    /* head of list */
		    family->hash[calchash] = cfont->next;	/* reset */
		    anchor = cfont->next;
		} else {
		    anchor->next = cfont->next;
	 	}
		MA_adjust(core_family, cs_fontfamily_type,
			(unsigned)(0-sizeof(struct cachedfont)));
		pfree((char *)freecf);
		break;
	    }
	} else {
	    anchor = cfont;
	    cfont = cfont->next;
	}
    }
    /*
     * If the font was constructed (not read from a file) and the 
     * glyphs aren't shared with another font, free the Shapes glyphs.
     * (Don't subtract these sizes from the font size as they're freed.
     * Do one adjust at the end for the full size of the font.)  Decref
     * the reference to the font used to create us - if the count is 1, 
     * free it - we're the only reference.  Decref'ing it will cycle
     * back through the cache code with bad results.  Free the font.
     *
     * If the font was read from a file, just free it - that takes care 
     * of everything.  
     */
    if (filefont == 0) {
        if (font->propalloc)
	    pfree((char *)font->properties);
	if (family->m.ops != &compfont_ops) {
	    if (font->sharedglyphs == 0) {
		int	nglyphs;

		nglyphs = font->nglyphs;
		for (i = 0; i < nglyphs; i++) {
		    extern struct sh_glyph EmptyGlyph;
		    register struct wglyph *g;

		    g = &font->glyphs[i];
		    if ((g->glyph != NULL) && (g->glyph != &EmptyGlyph)) {
			/* glyphs get accounted twice - in Shapes and as
			 * part of font - must negate or accounting wrong. */
			MA_create(sh_shapes_family, 0, 
				  Get_Glyph(g->glyph, GLYPH_SIZE));
			Destroy_Glyph(g->glyph);
		    }
		}
	    } 
	    if (!is_ref_zero(font->comment.srcfont)) {
		if (refcount_of(font->comment.srcfont) == 1) {
		    register FONT f;
		    f = (FONT)entity_addr(font->comment.srcfont);
		    font->comment.srcfont = NULLREF;
		    cv_freefont(f);
		} else {
		    decref(font->comment.srcfont);
		}
	    }
	} else {
	    register COMPFONT cf = (COMPFONT) font;
	    register nbasefonts = cf->nfonts;
	    for (i = 0; i < nbasefonts; i++) {
		if (cf->fontarray[i]) {
		    REF	fref;
		    assign_ref(fref, cf->fontarray[i]);
		    decref(fref);
		}
	    }
	}
    }
    /*
     * Account the destroy based on whether the font is cached -
     * if it's not, we came here straight from cv_cachefont() 
     * without having cached the font (and therefore creating 
     * the cachedfont object).  But no destroy was done in 
     * call_destroy_proc().
     */
    if (iscached) {
        MA_destroy(misc_family, cachedfont, fontsize);
    } else {
	if (fontsize < sizeof(struct font)) {
	    /*
	     * pnew does this same processing, so we may be
	     * freeing more bytes than the font thought it was big.
	     */
	    fontsize = sizeof(struct font);
	}
        MA_destroy(core_family, cs_font_type, fontsize);
    }

    pfree((char *)font);
}
