#ident "@(#)glyphfam.c	1.19 92/02/26 LIBCSCRIPT SMI"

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
 * routines to find pre-existing or create new glyphed fonts.
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <graphics/shapes.h>
#include <cscript/cs_context.h>
#include <graphics/sh_clrlst.h>
#include <graphics/sh_glyph.h>
#include <palloc/memaccount.h>
#include <math.h>
#include <Core/misc.h>		/* misc accounting types */
#include <NeWS/PostScript.h>
#include "cv_common.h"

extern Unsgn32 core_family;

extern void ValidateFont();
extern void Write_3x2_Transform();
extern void pst_compute_font_properties();
extern float hypotenuse();
/*
 * glyph_concretefont -
 * Tries to find the requested font - first in the lasthit field, then
 * in the hash table and then by computing it.
 * Returns REF that references a struct font.
 */
REF
glyph_concretefont(pf, gc, parentfont)
    PSFONT      pf;
    GRAPHICS_CONTEXT gc;
    COMPFONT    parentfont;
{
    register struct cachedfont *f;
    RMATRIX     matrix;
    float       gcmatrix[4][4];
    int         iscompfont;
    int         printermatch;
    int         wmode;
    register    float scale;
    register FONTFAMILY fam;
    extern struct fontfamily_opsvector compfont_ops;

    if (parentfont == 0) {
	if (gc == 0) {
	    assert(pf != 0);
	    if (!is_ref_zero(pf->lasthit))
		return pf->lasthit;

	    /*
	     * This sequence assumes that the missing gc has an X style
	     * identity transform
	     */
	    matrix[0][0] = pf->matrix[0][0];
	    matrix[0][1] = -pf->matrix[0][1];
	    matrix[1][0] = pf->matrix[1][0];
	    matrix[1][1] = -pf->matrix[1][1];

	    printermatch = 0;
	    wmode = 0;
	} else {
	    if (pf == 0)
		pf = (PSFONT) (entity_addr(gc->font));
	    if (pf->revision == Get_Obj(gc_get_transform(gc), OBJ_KEY)) {
		return pf->lasthit;
	    }
	    pf->revision = Get_Obj(gc_get_transform(gc), OBJ_KEY);
	    Read_Transform(gc_get_transform(gc), gcmatrix, TRANS_FLT);

	    printermatch = pf->printermatch;
	    wmode = pf->wmode;

	    /*
	     * Build local matrix simply or with lots of math to optimize
	     * some cases.
	     */
	    if (pf->simplescale) {
		matrix[0][0] = pf->matrix[0][0] * gcmatrix[0][0];
		matrix[0][1] = - pf->matrix[0][0] * gcmatrix[0][1];
		matrix[1][0] = pf->matrix[0][0] * gcmatrix[1][0];
		matrix[1][1] = - pf->matrix[0][0] * gcmatrix[1][1];
	    } else {
		matrix[0][0] = pf->matrix[0][0] * gcmatrix[0][0]
		    + pf->matrix[0][1] * gcmatrix[1][0];
		matrix[0][1] = - pf->matrix[0][0] * gcmatrix[0][1]
		    - pf->matrix[0][1] * gcmatrix[1][1];
		matrix[1][0] = pf->matrix[1][0] * gcmatrix[0][0]
		    + pf->matrix[1][1] * gcmatrix[1][0];
		matrix[1][1] = - pf->matrix[1][0] * gcmatrix[0][1]
		    - pf->matrix[1][1] * gcmatrix[1][1];
	    }
	}
    } else {
	/*
	 * We assume here that we are inside a composite font.  In that
	 * case, we can assume that pf is not NULL and that the gc's
	 * rendering matrix was already factored in when the top level
	 * font was chosen.  Thus, there are no shortcuts based on a
	 * revision level.
	 */
	if (pf->simplescale) {
	    matrix[0][0] = pf->matrix[0][0] * (parentfont->matrix)[0][0];
	    matrix[0][1] = pf->matrix[0][0] * (parentfont->matrix)[0][1];
	    matrix[1][0] = pf->matrix[0][0] * (parentfont->matrix)[1][0];
	    matrix[1][1] = pf->matrix[0][0] * (parentfont->matrix)[1][1];
	} else {
	    matrix[0][0] = pf->matrix[0][0] * (parentfont->matrix)[0][0]
		+ pf->matrix[0][1] * (parentfont->matrix)[1][0];
	    matrix[0][1] = pf->matrix[0][0] * (parentfont->matrix)[0][1]
		+ pf->matrix[0][1] * (parentfont->matrix)[1][1];
	    matrix[1][0] = pf->matrix[1][0] * (parentfont->matrix)[0][0]
		+ pf->matrix[1][1] * (parentfont->matrix)[1][0];
	    matrix[1][1] = pf->matrix[1][0] * (parentfont->matrix)[0][1]
		+ pf->matrix[1][1] * (parentfont->matrix)[1][1];
	}

	printermatch = parentfont->printermatched;
	wmode = parentfont->wmode;
    }
    matrix[2][0] = 0;
    matrix[2][1] = 0;

    fam = (FONTFAMILY) entity_addr(pf->family);
    /*
     * If we've got a lasthit font whose scale/rotation matrix does
     * *not* match the matrix we just computed, decref it because
     * we're going to build a new font.  If the matrices match, just
     * return lasthit - it's what we're after.  This prevents
     * destroying the font if only the translation value of the
     * matrix changed - just to re-create it.
     */
    if (iscompfont = (fam->m.ops == &compfont_ops)) {
	COMPFONT        fp;

	fp = (COMPFONT) entity_addr(pf->lasthit);

	if (!is_ref_zero(pf->lasthit)) {
	    if (fp->matrix[0][0] != matrix[0][0]
		    || fp->matrix[0][1] != matrix[0][1]
		    || fp->matrix[1][0] != matrix[1][0]
		    || fp->matrix[1][1] != matrix[1][1]) {
		decref(pf->lasthit);
		zero_ref(pf->lasthit);
	    } else {
		return pf->lasthit;
	    }
	}
    } else {
	FONT        fp;

	fp = (FONT) entity_addr(pf->lasthit);

	if (!is_ref_zero(pf->lasthit)) {
	    if (fp->matrix[0][0] != matrix[0][0]
		    || fp->matrix[0][1] != matrix[0][1]
		    || fp->matrix[1][0] != matrix[1][0]
		    || fp->matrix[1][1] != matrix[1][1]) {
		decref(pf->lasthit);
		zero_ref(pf->lasthit);
	    } else {
		return pf->lasthit;
	    }
	}
    }
    {
	/*
	 * Hash table lookup is done using the calculated matrix.
	 * The hash table contains a list of cachedfont structures,
	 * each of which contains a "next" pointer.  If an entry
	 * collides on lookup, it is linked to the list for that
	 * entry.  This is why once an entry in the table is found,
	 * the matrix is compared to the one calculated here.
	 */
	register    hash;

	hash = HASHFONT(matrix);
	f = fam->hash[((unsigned short)
		       ((hash >> 16) ^ hash)) % FONTHASHSIZE];
	for (; f; f = f->next)
	    if (f->hash == hash
		    && f->matrix[0][0] == matrix[0][0]
		    && f->matrix[0][1] == matrix[0][1]
		    && f->matrix[1][0] == matrix[1][0]
		    && f->matrix[1][1] == matrix[1][1]
		    && f->wmode == wmode) {

		register    newfont = 0;

		if (f->font == NULL) {
		    ValidateFont(f, (FONTFAMILY) (entity_addr(pf->family)));
		    newfont = 1;
		}
		assert(f->font);
		if (!is_ref_zero(pf->lasthit))
		    decref(pf->lasthit);
		assign_ref(pf->lasthit, (ENTITY *) f->font);
		if (newfont == 0)
		    incref(pf->lasthit);

		if ((f->printermatched ^ printermatch) & 1 != 0 &&
			fam->printermatched != 0)
		    continue;
		return pf->lasthit;
	    }
    }
    /* No such font!! */
    if (is_ref_zero(pf->lasthit)) {
	register Uns32 limit;
	register Uns32 index;

	if (iscompfont) {
	    if (matrix[0][0] == matrix[1][1]
		    && matrix[0][1] == 0 && matrix[1][0] == 0) {
		scale = fabs(matrix[0][0]);
	    } else {
		scale = 0.0;
	    }
	    limit = 0;		/* must be exact match */
	} else {
	    register float xscale;
	    xscale = hypotenuse(matrix[0][0], matrix[1][0]);
	    scale = hypotenuse(matrix[0][1], matrix[1][1]);
	    if (xscale < scale)
		scale = xscale;
	    limit = 2;
	}
	index = irint(scale);
	f = (index < FONTTABLESIZE) ? fam->table[index]
				    : fam->table[FONTTABLESIZE - 1];
	if (f && ((fam->FolioName == 0 && !iscompfont)
		  || ((unsigned)(index-(int)floor(f->matrix[0][0])) <= limit
		      && (unsigned)(index-(int)floor(f->matrix[1][1])) <= limit
		      && matrix[1][0] == 0 && matrix[0][1] == 0
		      && f->wmode == wmode))) {
	    register    newfont;

	    newfont = 0;
	    if (f->font == NULL) {
		ValidateFont(f, (FONTFAMILY) (entity_addr(pf->family)));
		newfont = 1;
	    }
	    assert(f->font);
	    assert(is_ref_zero(pf->lasthit));
	    /*
	     * Increment lasthit if we *didn't* go throught
	     * ValidateFont(). ValidateFont() creates a new font, so
	     * we transfer the reference. If we had a font, we're
	     * adding a reference.
	     */
	    assign_ref(pf->lasthit, (ENTITY *) f->font);
	    if (newfont == 0)
		incref(pf->lasthit);
	}
    } /* else if (!printermatch && !is_ref_zero(pf->lasthit))
	return pf->lasthit; */
    /*
     * Nothing is actually computed until necessary.
     * The fontfamily is called to build the requested font.
     */
    if (fam->printermatched
	    || fam->FolioName != 0
	    || is_ref_zero(pf->lasthit))
	fontfamily_buildfont(fam, pf, matrix, printermatch, wmode);

    assert(!is_ref_zero(pf->lasthit));
    return pf->lasthit;
}

/*
 * Given a psfont, build a corresponding printer-matched font.  Use the
 * bitmap in pf->lasthit and size it according to the matrix argument.
 */
void
glyph_buildfont(pf, matrix, printermatch, wmode)
    register struct psfont *pf;
    RMATRIX     matrix;
    int         printermatch;
    int         wmode;
{
    REF         retref;
    register FONT ret,
                fam,
                lasthit;
    register    sz;
    int         genbitmaps = 1;	/* true if we will generate new glyphs */
    FONTFAMILY  family;
    extern struct fontfamily_opsvector bitmap_ops;
    extern struct fontfamily_opsvector folio_ops;

    family = (FONTFAMILY) (entity_addr(pf->family));
    if ((family->m.ops != &bitmap_ops && family->m.ops != &folio_ops) ||
	    family->printermatched == 0 ||
	    (long) family->printermatched == -1) {
	int         nglyphs;
	int	    vertical = 0;
	int         minrow = 0, mincol = 0, maxrow = 0, maxcol = 0;
	if (is_array_type(family->encoding.array.type)) {
	    nglyphs = family->encoding.array.value.subarray.length;
	    if (nglyphs >= 1) {
		struct corpus *nec;
		struct object *necp;
		DICT *dict;
		extern struct object VerticalOffset;
		extern struct object GlyphCount;
		extern struct object Metrics2;
		extern struct object CDevProc;
		extern struct object MatrixValues;

		nec = corpus_of(family->encoding.array);
		necp = nec->corpus.array.objects +
		    family->encoding.array.value.subarray.start;
		if (necp->type == dictionary_type) {
		    struct object *obj;
		    obj = FindObjectInDict(GlyphCount,
					   dict_of(getref(necp)));
		    if (obj && obj->type == integer_type) {
			nglyphs = obj->value.integer;
		    }
		    if (wmode) {
			obj = FindObjectInDict(VerticalOffset,
					       dict_of(getref(necp)));
			if (obj && obj->type == integer_type) {
			    vertical = obj->value.integer;
			}
		    }
		    obj = FindObjectInDict(MatrixValues,
					   dict_of(getref(necp)));
		    if (obj && is_array_type(obj->type)
			    && obj->value.subarray.length == 4) {
			nec = corpus_of(getref(obj));
			necp = nec->corpus.array.objects
			    + obj->value.subarray.start;
			if (necp[0].type == integer_type)
			    minrow = necp[0].value.integer;
			if (necp[1].type == integer_type)
			    maxrow = necp[1].value.integer;
			if (necp[2].type == integer_type)
			    mincol = necp[2].value.integer;
			if (necp[3].type == integer_type)
			    maxcol = necp[3].value.integer;
		    }
		}
	    }
	} else
	    nglyphs = 256;
	sz = sizeof(struct font) +
	    sizeof(struct wglyph) * (nglyphs - 1);
	retref = pnew(NO_POOL, cs_font_type, (Unsgn32) sz);
	ret = (FONT) entity_addr(retref);

	xnewscopy((char *) ret->matrix, (char *) matrix, sizeof ret->matrix);
	ret->printermatched = printermatch;
	ret->wmode = wmode;
	ret->verticaloffset = vertical;
	ret->ftype = LRbitmapFont;
	if (minrow == 0)
	    ret->encoding = AdobeEncoding;
	else
	    ret->encoding = RowEncoding;
	ret->nglyphs = nglyphs;
	ret->fsize = sz;
	ret->firstRow = minrow;
	ret->lastRow = maxrow;
	ret->firstCol = mincol;
	ret->lastCol = maxcol;
	genbitmaps = 1;
	lasthit = 0;
    } else {
	register FONT model;

	assert(family->printermatched);
	if (family->printermatched->font == NULL)
	    ValidateFont(family->printermatched, family);

	fam = family->printermatched->font;

#ifdef NEWSPLATE
/* can't share glyphs due to newsplate glyph memory cleanup */
	lasthit = 0;
	model = family->printermatched->font;
#else /* NEWSPLATE */
	if (is_ref_zero(pf->lasthit)) {
	    lasthit = 0;
	    model = family->printermatched->font;
	} else {
	    lasthit = (FONT) (entity_addr(pf->lasthit));
	    model = lasthit;
	}
#endif /* NEWSPLATE */

	/*
	 * Make sure that the new font contains only the glyphs
	 * present in printer width font.
	 */
	model->nglyphs = min(model->nglyphs, fam->nglyphs);

	sz = sizeof(struct font) + sizeof(struct wglyph) *
	    (model->nglyphs - 1);
	retref = pnew(NO_POOL, cs_font_type, (Unsgn32) sz);
	ret = (FONT) entity_addr(retref);

	xnewscopy((char *) ret, (char *) model, sz);
	/*
	 * Must re-initialize entity information, size and cached bit
	 * because we don't want the other font's information.
	 */
	init_entity(retref);
	ret->ftype = LRbitmapFont;
	ret->cached = 0;
	ret->fsize = sz;

	xnewscopy((char *) ret->matrix, (char *) matrix, sizeof ret->matrix);
	ret->printermatched = printermatch;
	ret->wmode = wmode;

	/* Arguable whether to copy properties into the new font here.
	 * Zero fields to ensure that properties don't get de-allocated twice.
	 */
	ret->propalloc = 0;
	ret->properties = 0;
	if (lasthit) {
	    static TRANSFORM scrt;
	    static POINT_B2D ascent = {PT_MOVEREL_B2D, 0, 0};
	    static POINT_B2D descent = {PT_MOVEREL_B2D, 0, 0};

	    if (scrt == 0)
		scrt = Create_Transform(TRANS_GENERIC, 0);

	    Write_3x2_Transform(scrt, lasthit->matrix);
	    ascent.x = lasthit->ascent.x;
	    ascent.y = lasthit->ascent.y;
	    descent.x = lasthit->descent.x;
	    descent.y = lasthit->descent.y;
	    InversePoint_Transform(scrt, &ascent);
	    InversePoint_Transform(scrt, &descent);
	    Write_3x2_Transform(scrt, matrix);
	    Point_Transform(scrt, &ascent);
	    Point_Transform(scrt, &descent);
	    ret->ascent.x = ascent.x;
	    ret->ascent.y = ascent.y;
	    ret->descent.x = descent.x;
	    ret->descent.y = descent.y;
	    if (matrix[1][0] == 0 && matrix[0][1] == 0
		    && matrix[0][0] > 0
		    && matrix[1][1] > 0
		    && matrix[0][0] < (lasthit->matrix[0][0] + 2)
		    && matrix[1][1] < (lasthit->matrix[1][1] + 2))
		genbitmaps = 0;
	}
	for (sz = ret->nglyphs; --sz >= 0;) {
	    register fract x,
	                y;
	    register struct wglyph *g = &fam->glyphs[sz];

	    x = ret->matrix[0][0] * g->width.x
		- ret->matrix[1][0] * g->width.y;
	    y = - ret->matrix[0][1] * g->width.x
		+ ret->matrix[1][1]  * g->width.y;
	    g = &ret->glyphs[sz];
	    g->width.x = x;
	    g->width.y = y;
	    if (!printermatch && g->width.y == 0 && g->width.x > 0)
		g->width.x = frround(x);
	    if (genbitmaps)
		g->glyph = 0;
	}
    }
    /*
     * If we're not generating bitmaps, we copied them from lasthit,
     * so set sharedglyphs true so we don't later free the glyphs.
     * Don't set lasthit's sharedglyphs flag.  It's not sharing
     * glyphs; it's the source of glyphs for other fonts.  It will
     * have a counted reference from this new font, so it won't be
     * freed until everything constructed from it has been destroyed.
     */
    if (genbitmaps == 0) {
	ret->sharedglyphs = 1;
    }
    /*
     * Set and incref srcfont - it's the font from which we just
     * computed 'ret'.  And also the font with which we may be
     * sharing glyphs...
     */
    if (lasthit) {
	assign_ref(ret->comment.srcfont, (ENTITY *) lasthit);
	incref(ret->comment.srcfont);
    } else
	zero_ref(ret->comment.srcfont);

    pst_compute_font_properties(ret);
    ret->u.ops = cv_methods_for_font(ret);
    if (lasthit && genbitmaps) {/* Guess new font bounding box */
	struct spoint ur, ll;
	struct rpoint urf, llf;
	register float frt;
	{
	    register FONT ft = lasthit;
	    ur.x = ft->size.x - ft->origin.x;
	    ur.y = ft->origin.y;
	    ll.x = -ft->origin.x;
	    ll.y = ft->origin.y - ft->size.y;
	}
	urf.x = matrix[0][0] * ur.x + matrix[1][0] * ur.y;
	urf.y = matrix[0][1] * ur.x + matrix[1][1] * ur.y;
	llf = urf;
#define DO1(P1,P2,C,I) \
	frt = matrix[0][I]*P1.x + matrix[1][I]*P2.y; \
        if (frt > urf.C) urf.C = frt; \
	if (frt < llf.C) llf.C = frt;
#define DO(P1,P2) DO1(P1,P2,x,0); DO1(P1,P2,y,1);
	DO(ll, ll);
	DO(ll, ur);
	DO(ur, ll);
	frt = lasthit->matrix[0][0];
	ret->origin.x = ceil(-llf.x/frt);
	ret->origin.y = ceil(urf.y/ frt);
	ret->size.x = ceil((urf.x - llf.x)/frt);
	ret->size.y = ceil((urf.y - llf.y)/frt);
    }
    /*
     * Decref lasthit and reset it.  Don't incref the new lasthit: we
     * just got it from pnew(), so the reference is transferred.
     */
    if (!is_ref_zero(pf->lasthit))
	decref(pf->lasthit);
    assign_ref(pf->lasthit, (ENTITY *) ret);

    ret->fam.family = family;
    /*
     * Add this new font to the family's hash table.
     */
    {
	register struct cachedfont **ht;
	register    hash;
	register struct cachedfont *retcached;

	retcached = (struct cachedfont *)
	    palloc(cs_font_pool, sizeof *retcached);
	MA_adjust(core_family, cs_fontfamily_type, sizeof *retcached);
	memset((char *) retcached, 0, sizeof *retcached);
	retcached->font = ret;
	xnewscopy((char *) retcached->matrix, (char *) ret->matrix,
	       sizeof retcached->matrix);
	retcached->printermatched = ret->printermatched;
	retcached->wmode = ret->wmode;
	hash = HASHFONT(retcached->matrix);
	ht = &family->hash[((unsigned short)
			    ((hash >> 16) ^ hash)) % FONTHASHSIZE];
	retcached->next = *ht;
	*ht = retcached;
	retcached->hash = hash;

	/* Add this new font to the simple scale table */
	if (family->FolioName && genbitmaps && !wmode
		&& ret->matrix[0][0] == ret->matrix[1][1]
		&& ret->matrix[0][1] == ret->matrix[1][0]
		&& ret->matrix[0][1] == 0
		&& ret->matrix[0][0] > 0
		&& irint(ret->matrix[0][0]) < FONTTABLESIZE)
	    for (hash = irint(ret->matrix[0][0]);
		    hash < FONTTABLESIZE &&
		    (family->table[hash] == 0
		     || family->table[hash]->matrix[0][0]
		     < retcached->matrix[0][0]);
		    hash++)
		family->table[hash] = retcached;
    }


    /* Initialize the font. */

    if (genbitmaps)
	fontfamily_initialize(family, ret, family->directory);
}
