#ident "@(#)cs_init.c	24.26 91/12/23 LIBCSCRIPT SMI"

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
 * cscript initialization and destruction processing.
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include "cv_common.h"
#include <cscript/cscript.h>
#include <graphics/di/shape.h>
#include <X11/X.h>		/* for Color defs */
#include <Core/misc.h>		/* misc accounting types */
#include <palloc/memaccount.h>
#include <nucleus/inputdist.h>
#include <nucleus/dictionary.h>
#include <nucleus/nucleus.h>

/*
 * Default(initial) sizes for the font memory cache 
 * (in units of K) and the number of entries in the 
 * associated table.
 */
#define	DEFCACHESIZE	300
#define DEFCACHEENT	20

int  noop_proc();
void cv_remove();

extern Unsgn32	core_family;
Pool	*cs_font_pool;

/*
 * fontmemsize:    Font memory cache size limit in *bytes*.
 * cachesize:      Current size of the font memory cahce in *bytes*.
 * cachetablesize: Current number of entries in the cache array.
 * cachemark:      Index value of the next open entry in the cache -
 *		   youngest entry + 1.
 * cachetable:	   Pointer to the cache array.
 */
Sgn32 fontmemsize;
Sgn32 cachesize;
Sgn32 cachetablesize;
Sgn32 cachemark;
FONT *cachetable;

/*
 * destroy_orphan_canvas_type - 
 *	clean up necessary associated information 
 *	and free the canvas struct.
 */
int
destroy_orphan_canvas_type(ref)
REF	ref;
{
    register OCANVAS ocv;

    ocv = ocanvas_of(ref);

    Destroy_Shape_Data(&ocv->outerclip);

#ifdef SHARECANVAS
    /* unmap if there is sharefile */
    if (canvas_get_shared(ocv))
	cv_sharefile_unmap(ocv);
#endif

    if (canvas_get_retainedpart(ocv))
        Destroy_Raster(canvas_get_retainedpart(ocv));

    while (ocv->graphicsDamage)
        cv_cleargraphicsdamagearea(ocv);

    /* detach colormap */
    if (ocv->colormap) { 
      REF cmapref;
      assign_ref(cmapref, ocv->colormap);
      decref(cmapref);
    }

    /*
    ** Note: the rasters for orphan canvases are never bound to
    ** CTs because they exist in memory only and do not need to
    ** be prepared.  Thus, there is no need to unbind the orphan
    ** canvas raster from its CT at this time.
    */

    pfree((char *)ocv);
    return(0);
}

/*
 * cs_clean_up_rooted_canvas 
 *	Called from nucleus xn_canvas destruction processing to clean
 *	up the cscript rooted canvas fields, which in turn include the
 *	orphan fields.  The order of cleanup and what gets cleaned up
 *	is not always intuitive but is very important.
 *
 *	The rooted fields must be processed first; they rely on the
 *	existence of some orphan fields.  For example, the outer clip
 *	shape (of the canvas) is an orphan field.  But it must
 *	exist to process some rooted fields. 
 *	Unmapping is not done here because it was done at the nucleus
 *	level.  NOTE that if this function is ever called from 
 *	anywhere else, processing like that may become necessary.
 */
void
cs_clean_up_rooted_canvas(ref)
REF	ref;
{
    register RCANVAS cv;

    cv = rcanvas_of(ref);

    /* disassociate from the CT of the canvas colormap */
    if (cv->colormap) {
	CT ct = cs_cmap_ct(cv->colormap);
	if (ct && Get_Ct(ct, CT_RAS_NEEDS_BINDING))
	    (void)Unbind_Raster_Ct(ct, canvas_get_screenpart(cv));
    }

    /*
     * The rooted fields.
     */

    /* 
     * For overlay canvas:
     *  - delete from active overlay list.
     *  - free display list if any.
     *  - clear parent->hasoverlay
     */
    if (canvas_get_overlay(cv)) {
        cv_delete_overlay_from_active_list(cv);
        if (canvas_get_overlaydata(cv) != (struct overlayDL *)0 )
            cv_wipeoverlaydata(cv);
        canvas_set_hasoverlay(rcanvas_of(cv->parent), NULLREF);
        cv->mapped = 0; /* this overlay never was really "mapped " */
        decref(cv->parent);
        cv->parent = NULLREF;
    }

    if (cv->oldvalidsavebacks)
	cv_clearsavebacks(cv);

    /* If necessary, remove canvas from hierarchy. */
    if (!is_ref_zero(cv->parent)) {
        cv_remove(cv);
    }
    assert(is_ref_zero(cv->parent));
    assert(cv->mapped == 0);

    if (!is_ref_zero(cv->cursor))
        decref(cv->cursor);

    if (canvas_get_screenpart(cv)) {
	/* Ungrab window grabbed windows */
	if (Get_Raster(canvas_get_screenpart(cv), RAS_WIN_GRAB)) {
	    if (!cs_wingrab_ungrab(ref, 1)) { /* Ungrab trying new */
		/* ungrab failed, maybe old protocol? */
		cs_wingrab_ungrab(ref, 0);
	    }
	}
	if (Get_Raster(canvas_get_screenpart(cv), RAS_DOUBLE_BUFFERED))
	    Set_Raster(canvas_get_screenpart(cv), RAS_DOUBLE_BUFFERED,
		RAS_DOUBLE_BUFFERED_OFF);
        Destroy_Raster(canvas_get_screenpart(cv));
    }
    if (cv->innerclip)
        Destroy_Shape(cv->innerclip);
    if (cv->globalclip)
        Destroy_Shape(cv->globalclip);
    if (cv->damage)
        Destroy_Shape(cv->damage);
    if (cv->drawable)
        Destroy_Shape(cv->drawable);
    if (cv->xwindowstuff)
        xcs_destroy_window(cv->xwindowstuff, ref);

    /*
     * Safe to call multiple times as long as the
     * SHAPEs have been initialized (when the canvas
     * was created.
     */
    Destroy_Shape_Data(&cv->visible);
    Destroy_Shape_Data(&cv->outerclip);

    if (canvas_get_retainedpart(cv))
        Destroy_Raster(canvas_get_retainedpart(cv));

    while (cv->graphicsDamage)
        cv_cleargraphicsdamagearea((OCANVAS)cv);

    /* detach colormap */
    if (cv->colormap) { 
      REF cmapref;
      assign_ref(cmapref, cv->colormap);
      decref(cmapref);
    }
}

/*
 * cv_kill_only_context 
 *	Called from destroy_cs_gc_type() and functions in 
 *	cscript/gsave.c.  Kills just the specified cscript GC.  
 */
void
cv_kill_only_context(gc_iter)
GRAPHICS_CONTEXT gc_iter;
{
    register CONTEXT ctx = gc_get_context(gc_iter);

    /* Destroy the Shapes context. */
    assert(ctx);
    Destroy_Context(ctx);
    if (gc_get_pathisshape(gc_iter))
	Destroy_Shape(gc_get_pathshape(gc_iter));

    /* Decref all our referenced slots. */

    if (!is_ref_zero(gc_get_font(gc_iter)))
	decref(gc_get_font(gc_iter));

    if (!is_ref_zero(gc_get_canvas(gc_iter)))
	decref(gc_get_canvas(gc_iter));

    if (!is_ref_zero(gc_get_transfers(gc_iter)))
	decref(gc_get_transfers(gc_iter));

    if (!is_ref_zero(gc_get_halftone(gc_iter)))
	decref(gc_get_halftone(gc_iter));

    /* Free the GRAPHICS_CONTEXT. */
    MA_destroy(core_family, cs_gc_type, sizeof(struct graphics_context));
    pfree((char *)gc_iter);
}

/*
 * destroy_cs_gc_type 
 *	Cleans up saved GC list and finally destroys the GC.
 */
int
destroy_cs_gc_type(ref)
REF	ref;
{
    register GRAPHICS_CONTEXT gc_iter, 
			      saved,	
			      gc;

    gc = (GRAPHICS_CONTEXT)(entity_addr(ref));

    for (gc_iter = gc; gc_iter != 0; gc_iter = saved) {
        saved = gc_get_gsaved(gc_iter);
	cv_kill_only_context(gc_iter);
    }
    return(0);
}

/*
 * Initialize a psfont.
 */
int
init_psfont_type(ref)
REF	ref;
{
    register PSFONT psf;

    psf = (PSFONT)(entity_addr(ref));
    psf->access = readonly_access;

    return(0);
}

/*
 * Clean up and free a psfont.
 */
int
destroy_psfont_type(ref)
REF	ref;
{
    register PSFONT psf;

    psf = (PSFONT)(entity_addr(ref));

    if (!is_ref_zero(psf->lasthit))
        decref(psf->lasthit);
    if (!is_ref_zero(psf->family))
        decref(psf->family);

    pfree((char *)psf);
    return(0);
}

/*
 * Null the font's corresponding entry in the font memory cache.
 */
#define NULLENTRY(font) {						\
    register k;								\
									\
    for (k = 0; (k < cachemark) && (cachetable[k] != font); k++);	\
    if (k != cachemark) {						\
	cachesize -= font->fsize;					\
	SHRINKCACHETABLE(k, k+1);					\
    }									\
}

/*
 * Destroy a fontfamily.  All fonts referencing this family should have a 
 * zero refcount.  Assert that that's so and free them.
 */
int
destroy_cs_fontfamily_type(ref)
REF	ref;
{
    extern Sgn32 cachesize;
    register FONTFAMILY family;
    extern FONTFAMILY folio_lastfamily;
    register struct cachedfont *cfont;
    register FONT		f;
    register i, iscompfamily;
    unsigned adjustment = 0;
    extern struct fontfamily_opsvector userdefined_ops;
    extern struct fontfamily_opsvector compfont_ops;
    extern struct fontfamily_opsvector t1_ops;

    family = (FONTFAMILY)(entity_addr(ref));

    if (folio_lastfamily == family)
	folio_lastfamily = (FONTFAMILY) NULL;

    if (family->m.ops == &userdefined_ops && family->directory) {
	REF tmpref;
	assign_ref(tmpref, (ENTITY *) family->directory);
	decref(tmpref);
				/* decref dict */
    }
    if (family->m.ops == &t1_ops) {
	t1destroyfont(family->directory);
    }
    if (iscompfamily = (family->m.ops == &compfont_ops)) {
	COMPFONTFAMILY	compfamily = (COMPFONTFAMILY) family;

	adjustment += (unsigned)(sizeof(struct compfontfamily)
				 - sizeof(struct fontfamily));
	for (i = compfamily->numfonts; --i >= 0; ) {
	    REF	psfontref;
	    assign_ref(psfontref, compfamily->fdepvector[i]);
	    decref(psfontref);
	}
	pfree(compfamily->fdepvector);
	adjustment += (unsigned) (compfamily->numfonts * sizeof(PSFONT));

	if (compfamily->fmaptype == 6) {
	    decref(*(REF *)&compfamily->enc.subsvector);
	}
    }
    adjustment += (strlen(family->FamilyName) + 1);
	
    /*
     * If we have a printermatched font, free it.
     *
     * NOTE: the printermatched font is special: it's created
     * with a refcount of 1 (when family info is read into the
     * system), but it's not refcounted.  So it still has a 
     * refcount of 1.  So DON'T assert that its refcount is 0. 
     * Since it wasn't refcounted, its count never went to 0, 
     * so it's not a cached font - do accounting on cs_font_type.  
     * Yes, this is a little odd...
     *
     * NOTE: If the address is really a -1 flag, don't try to 
     * de-reference it.  The address is used as a flag for 
     * Folio fonts that are scalable but have no printermatched 
     * font.  There's lots of old code from bitmap-only days that 
     * tests for printermatched when it really wants to know if 
     * the font is scalable...
     * REMIND - this should be cleaned up...
     * 
     * NOTE: don't subtract the Shapes glyph sizes from the font
     * size as they're freed.  Do one adjust at the end for the
     * full size of the font.
     */
    cfont = family->printermatched;
    if (cfont != (struct cachedfont *)0xffffffff) {
        if ((cfont != NULL) && (cfont->font != NULL)) {
	    f = cfont->font;
	    NULLENTRY(f)

	    if (cfont->name == NULL) {		/* constructed font */
	        pfree((char *)cfont);
	        MA_adjust(core_family, cs_fontfamily_type, 
			(unsigned)(0-sizeof(struct cachedfont)));
            } else {				/* read from file */
		cfont->font = NULL;
	    }

	    MA_destroy(core_family, cs_font_type, f->fsize);
	    pfree((char *)f);
        }
    }

    /*
     * The hash table contains all the fonts.  The simple scale
     * table *may* point to some of the fonts that are in the
     * hash table.  So scan the simple scale table and null any 
     * table entries.  Walking the hash table will take care of 
     * everything.
     */
    for (i = 0; i < FONTTABLESIZE; i++) {
	if (family->table[i] != NULL)
	    family->table[i] = NULL;
    }
    /*
     * If a table entry is non-null and has a font, null the
     * associated cache entry; free the font, and associated 
     * cachedfont if necessary.
     *
     * Test refcount to do proper accounting - it's possible
     * for a cached font to hold a reference to another font
     * in the family (if they shared glyphs) that isn't
     * cached.
     */
#ifdef DEBUG
if (family->m.ops != &compfont_ops) {
    for (i = 0; i < FONTHASHSIZE; i++) {
    cfont = family->hash[i];
    while ((cfont != NULL) && (cfont->font != NULL)) {
	f = cfont->font; 
	if (f->refcount > 0) {
	    register j, count;

	    count = 0;
	    for (j = 0; j < FONTHASHSIZE; j++) {
		struct cachedfont *cfont2;

    		cfont2 = family->hash[j];
    		while ((cfont2 != NULL) && (cfont2->font != NULL)) {
		    FONT f2;

		    f2 = cfont2->font; 
		    if ( (!is_ref_zero(f2->comment.srcfont)) &&
			(f == (FONT)entity_addr(f2->comment.srcfont)) ) {
			count++;
		    }
		    cfont2 = cfont2->next;
		}
	    }
	    assert(count == f->refcount);
	}
    	cfont = cfont->next;
    }
    }
}
#endif	/* DEBUG */
    for (i = 0; i < FONTHASHSIZE; i++) {
        cfont = family->hash[i];
	while ((cfont != NULL) && (cfont->font != NULL)) {
	    struct corpus *cache_finfo;

	    f = cfont->font; 
	    NULLENTRY(cfont->font)

	    cache_finfo = (struct corpus *)(refword(f) & ADDR_MASK);
	    if (cache_finfo) {
		REF finfo_ref;
		assign_ref(finfo_ref, (ENTITY *)cache_finfo);
		decref(finfo_ref);
	    }

	    if (cfont->name) {			/* font read from file */
		cfont->font = NULL;
		cfont = cfont->next;
		if (f->refcount == 0) {
		    MA_destroy(misc_family, cachedfont, f->fsize);
		} else {
		    MA_destroy(core_family, cs_font_type, f->fsize);
		}
		pfree((char *)f);
	    } else {				/* constructed font */
		struct cachedfont *freecf;
		register fontsize;

		freecf = cfont;
		cfont = cfont->next;
		family->hash[i] = cfont;

		if (!iscompfamily && f->sharedglyphs == 0) {
		    register j;
		    register nglyphs;		/* free glyphs separately */
		    nglyphs = f->nglyphs;
                    for (j = 0; j < nglyphs; j++) {
                        struct wglyph *g;
                        extern struct sh_glyph EmptyGlyph;

                        g = &f->glyphs[j];
                        if ((g->glyph != NULL) && (g->glyph != &EmptyGlyph)) {
			    /* Must do create here because Shapes will do
			     * destroy call - glyphs get accounted twice;
			     * if don't negate that, font and unaccounted
			     * categories are invalid. */
			    MA_create(sh_shapes_family, 0, 
					Get_Glyph(g->glyph, GLYPH_SIZE));
                            Destroy_Glyph(g->glyph);
			}
                    }
		    fontsize = f->fsize;
		} else {
		    register j;
		    register COMPFONT cf = (COMPFONT) f;
		    register nbasefonts = cf->nfonts;
		    for (j = 0; j < nbasefonts; j++) {
			if (cf->fontarray[j]) {
			    REF	fref;
			    assign_ref(fref, cf->fontarray[j]);
			    decref(fref);
		}
		    }
		    fontsize = cf->fsize;
		}
		if (f->refcount == 0) {
		    MA_destroy(misc_family, cachedfont, fontsize);
		} else {
		    MA_destroy(core_family, cs_font_type, fontsize);
		}

		pfree((char *)f);
		pfree((char *)freecf);
		MA_adjust(core_family, cs_fontfamily_type, 
				(unsigned)(0-sizeof(struct cachedfont)));
	    }
	}
    }
    decref(*(REF *)&family->encoding.array);
    /*
     * The destroy accounting call is done in call_destroy_proc()
     * for sizeof(struct fontfamily).  The adjustment variable
     * accumulated the extra bytes which were accounted to the
     * cs_fontfamily_type, which we now unaccount.
     */
    MA_adjust(core_family, cs_fontfamily_type, (unsigned) (0-adjustment));
	      
    pfree((char *)family);
    return(0);
}

/*
 * Destroy a cscript font.
 * It is put in the font memory cache, if we've got one.
 * If there is no cache, the font is freed.
 */
int
destroy_cs_font_type(ref)
REF	ref;
{
    register FONT font;
    register FONTFAMILY	fam;
    struct corpus *cache_finfo;

    font = (FONT)entity_addr(ref);
    if (font->ftype == CompositeFont) {
	cv_freefont(font);
    } else {
	cache_finfo = (struct corpus *)(refword(font) & ADDR_MASK);
	if (cache_finfo) {
	  REF finfo_ref;
	  assign_ref(finfo_ref, (ENTITY *)cache_finfo);
	  incref(finfo_ref);
	}
    	cv_cachefont(font);
    }

    return(0);
}

int
destroy_cs_transfers_type(ref)
REF	ref;
{
    TRANSFERS   t = (TRANSFERS) entity_addr(ref);
    decref(getref(&t->functions[0]));
    decref(getref(&t->functions[1]));
    decref(getref(&t->functions[2]));
    decref(getref(&t->functions[3]));
    pfree((char *) t);
    return (0);
}

int
destroy_cs_halftone_type(ref)
REF	ref;
{
    extern void setscreen_free_environment();
    HALFTONE    ht = (HALFTONE) entity_addr(ref);
    if (!is_ref_zero(*(REF *)&ht->SpotFunction)) 
	decref(*(REF *)&ht->SpotFunction);   
    if (ht->env)
	setscreen_free_environment(ht->env);
    Destroy_Halftone(ht->sht);
    pfree((char *) ht);
    return (0);
}


int
destroy_cursor_type(ref)
REF ref;
{
    register CURSOR cursor = (CURSOR) entity_addr(ref);

    if (! is_ref_zero(cursor->image.font)) {
	decref(cursor->image.font);
	decref(cursor->image.psfont);
    } else {
	assert(cursor->image.glyph != 0);
	Destroy_Glyph(cursor->image.glyph);
    }

    /* There is a tricky case here where the two glyphs may be the */
    /* same.  Make sure to free the glyph once in this situation.  */

    if (! is_ref_zero(cursor->mask.font)) {
	decref(cursor->mask.font);
	decref(cursor->mask.psfont);
    } else {
	assert(cursor->mask.glyph != 0);
	if (cursor->mask.glyph != cursor->image.glyph)
	    Destroy_Glyph(cursor->mask.glyph);
    }

    Destroy_Cursor(cursor->cursor);
    pfree(cursor);
    return(0);
}	

/*
 * Cscript layer initialization.
 * Initialization processing in the server is very order dependent.
 *
 * DON'T DO ANYTHING IN THIS ROUTINE UNTIL THE TYPES ARE INITIALIZED.
 */
initialize_0_cscript()
{
    register_type(cursor_type, "cursor", sizeof(struct cs_cursor),
	    NO_POOL, noop_proc, destroy_cursor_type, noop_proc);

    cs_font_pool = new_pool((Pool *)NULL, 0, "font");
    register_type(cs_fontfamily_type, "font family", sizeof(struct fontfamily),
	cs_font_pool, noop_proc, destroy_cs_fontfamily_type, noop_proc);
    register_type(cs_font_type, "font", sizeof(struct font),
	cs_font_pool, noop_proc, destroy_cs_font_type, noop_proc);
    register_type(psfont_type, "PS font", sizeof(struct psfont),
	    NO_POOL, init_psfont_type, destroy_psfont_type, noop_proc);

    register_type(cs_gc_type, "gc", sizeof(struct graphics_context),
	    NO_POOL, noop_proc, destroy_cs_gc_type, noop_proc);
    register_type(cs_transfers_type, "transfer", sizeof(struct cs_transfers),
	    NO_POOL, noop_proc, destroy_cs_transfers_type, noop_proc);
    register_type(cs_halftone_type, "halftone", sizeof(struct cs_halftone),
	    NO_POOL, noop_proc, destroy_cs_halftone_type, noop_proc);
    register_type(orphan_canvas_type, "orphan canvas", sizeof(struct orphan_canvas),
	    NO_POOL, noop_proc, destroy_orphan_canvas_type, noop_proc);
    register_type(cs_color_cube_type, "color cube", sizeof(Color_cube),
	    NO_POOL, noop_proc, cs_colcube_destroy, noop_proc);

   /*
    * Build and initialize font memory cache.
    */
    fontmemsize = DEFCACHESIZE * 1024;	/* default limit size of cache */
    cachesize = 0;			/* initialize current size */
    cachetablesize = DEFCACHEENT;	/* default # of entries in cache */

    cachetable = (FONT *)palloc(cs_font_pool, (cachetablesize*sizeof(FONT)));
    MA_adjust(misc_family, font_overhead, cachetablesize*sizeof(FONT));
    if (cachetable == NULL) {
	psio_fprintf(psio_stderr, 
	    "WARNING: Can't allocate memory for font memory cache table: fonts will not be cached.\n");
	fontmemsize = 0;
    } else {
	memset((char *)cachetable, 0, (cachetablesize*sizeof(FONT)));
    }
}
