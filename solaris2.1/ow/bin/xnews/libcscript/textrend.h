#ident "@(#)textrend.h	24.12 92/02/14 LIBCSCRIPT SMI"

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


extern struct sh_glyph EmptyGlyph;
extern struct wglyph cv_EmptyWGlyph;

extern struct wglyph *font_get_mapped_wglyph_X_2d();
extern struct wglyph *font_get_mapped_wglyph_X_1d();
extern struct wglyph *font_get_indexed_wglyph_X();

/*
 * font_get_mapped_wglyph()
 *
 * "returns" in 'wg' a wglyph.
 *
 *  Looks up the character 'ch' in the font 'font'.  If 'remap' is
 *  non-nil, then use it as a remap table.
 *
 *  If there is no available glyph in the font, then the font's
 *  buildchar procedure is called with 'x', 'y', and 'op' as
 *  arguments.
 */

#define font_get_mapped_wglyph(wg, font, ci, ch, remap, off, x, y, op) {\
    if (remap) {							\
        assert((ch) < 256);						\
	ch = remap[ch]; 						\
    }									\
    ch += off;								\
    if (ch >= font->nglyphs)						\
	ch = font->defaultchar;						\
    if (ch >= font->nglyphs) 						\
	wg = &cv_EmptyWGlyph; 						\
    else { 								\
	wg = &font->glyphs[ch]; 					\
	if (wg->glyph == 0) { 						\
	    register void (*bc) (); 					\
	    bc = font->fam.family->m.ops->buildchar; 			\
	    if (bc != 0) 						\
		(*bc) (font, ci, ch, font->fam.family->directory, 	\
		       x, y, op); 					\
	} 								\
    } 									\
}

/*
 * update_bbox()
 *
 *   Updates the fence posts 'minval' and 'maxval' by examining
 *  'testval'.
 */

#define update_bbox(minval,maxval,testval)			\
    do {							\
        register int tv = testval;				\
	if (tv < *(minval))					\
	    *(minval) = tv;					\
	if (tv > *(maxval))					\
	    *(maxval) = tv;					\
    } while (0)


/*
 * compfont_declare_child_vars
 *
 * declarations used in compfont_get_child_font().
 *
 */

#define compfont_declare_child_vars					\
    COMPFONTFAMILY ff = f->fam.compfamily;				\
    int nfonts = f->nfonts;						\
    int nenc = ff->encoding.array.value.subarray.length;		\
    struct object *enc_array =						\
	corpus_of(ff->encoding.array)->corpus.array.objects		\
	    + ff->encoding.array.value.subarray.start;			\
    PSFONT *fdep_array = ff->fdepvector;


/*
 * compfont_get_child_font()
 *
 * "returns" in 'cf' a child font, in 'pf' child psfont.
 *
 */

#define compfont_get_child_font(cf, pf, f, font_num, remap, transpt) {	\
    int font_index;							\
    									\
    if (font_num >= nenc) {	       					\
	/* Font number in string out of range of encoding. */		\
	return -1;							\
    }									\
    font_index = enc_array[font_num].value.integer;			\
    if (font_index >= nfonts) {						\
	/* Encoded font number out of range of fdepvector. */		\
	return -1;							\
    }									\
    *pf = fdep_array[font_index];					\
    if ((*cf = f->fontarray[font_index]) == NULL) {			\
	REF         fref;						\
	FONTFAMILY  pff = (FONTFAMILY) entity_addr((*pf)->family);	\
									\
	fref = fontfamily_concretefont(pff,*pf,(GRAPHICS_CONTEXT)0,f);	\
	*cf = (FONT) entity_addr(fref);					\
	f->fontarray[font_index] = *cf;					\
	/*								\
	 * We have transferred the REF from the psfont->lasthit		\
	 * to our own array, so we must zero out the lasthit		\
	 * field in the psfont to avoid ref counting problems.		\
	 */								\
	zero_ref((*pf)->lasthit);					\
    }  									\
    if (!(*pf)->simplescale) {						\
	(transpt)->x = (*pf)->matrix[2][0] * f->matrix[0][0]		\
	    + (*pf)->matrix[2][1] * f->matrix[1][0];			\
	(transpt)->y = (*pf)->matrix[2][0] * f->matrix[0][1]		\
	    + (*pf)->matrix[2][1] * f->matrix[1][1];			\
    }									\
}

#define add_charpath_to_gcpath(gc, font, ci, ch, remap, off) {		\
    register void (*chpath) ();						\
    if (remap) {							\
        assert((ch) < 256);						\
	ch = remap[ch]; 						\
    }									\
    ch += off;								\
    chpath = font->fam.family->m.ops->charpath;				\
    if (chpath != 0)							\
	(*chpath) (gc, font, ci, ch);					\
}
