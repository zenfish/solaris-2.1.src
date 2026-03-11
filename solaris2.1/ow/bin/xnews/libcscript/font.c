#ident "@(#)font.c	24.16 92/03/23 LIBCSCRIPT SMI"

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
 * Font operations.
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <ctype.h>
#include <palloc/memaccount.h>
#include <Core/misc.h>			/* misc accounting types */
#include <graphics/shapes.h>
#include <NeWS/PostScript.h>
#include <cscript/cs_context.h>
#include "cv_common.h"
#include "textrend.h"
#include <string.h>

extern REF ps_findfont();
extern REF cv_readbfont();
extern void ValidateFont();

/***  P U B L I C ***/

REF         cs_findfilefont();		/* references psfont */
#ifndef NEWS_ONLY
REF         cs_findfont();		/* references psfont */
#endif
REF         cs_concretefont();
REF         cv_scalefont();		/* references psfont */
int         cv_fontprop();


/*
 * cs_findfilefont -
 * Returns REF that references a struct psfont that has an 
 * associated family.
 */
REF
cs_findfilefont(name, nml, key)
    char       *name;
    int         nml;
    struct object	*key;
{
    extern REF cv_readfamily();
    REF 	psfref;
    unsigned char       *GetFontPath();
    register char 	*s,
                  	*p;

    if (nml < 0)
	nml = strlen(name);

    /*
     * If we have a full path name, use it and send it to readfamily.
     * Otherwise, parse the fontpath and possibly prepend it to the 
     * name; append ".ff".
     */
    if (name[0] == '/') {
	char        buf[300];

	xnewscopy(buf, name, nml);
	buf[nml] = 0;
        psfref = cv_readfamily(buf, key);
    } else {
	s = (char *) GetFontPath();

	for (; *s; s = p + 1) {
	    char        buf[300];

	    p = s;
	    while (*p != ':' && *p)
		p++;
	    (void) sprintf(buf, s == p ? "%.*s%s.ff" : "%.*s/%.*s.ff", 
					p - s, s, nml, name);
            psfref = cv_readfamily(buf, key);
	    if (!is_ref_zero(psfref)) {
		/* Make sure there's a name in the family structure. */
		break;
	    }
	    if (*p == 0)
		return(NULLREF);
	}
    }
    return(psfref);
}

REF
cs_concretefont(psfref, gcref)
    REF         psfref;
    REF         gcref;
{
    PSFONT      psf = (PSFONT) (entity_addr(psfref));
    FONTFAMILY  ff = (FONTFAMILY) (entity_addr(psf->family));
    GRAPHICS_CONTEXT gc = (GRAPHICS_CONTEXT) (entity_addr(gcref));

    return fontfamily_concretefont(ff, psf, gc, (COMPFONT) 0);
}

#ifndef NEWS_ONLY
/*
 * cs_findfont -
 * Returns a REF that references a struct psfont.
 *
 * expects a real name, not a regex name
 */
REF
cs_findfont(name, length, pointsize)
    register char *name;
{
    PSFONT      psf;
    REF		psfref, psfref2;
    register    nml;
    register    scan;


     psfref = ps_findfont(name, length);
     if (!is_ref_zero(psfref)) {
	char	*n;
	int	len = 0;
	int	dashes = 0;
	/*
	 * try to parse out the pointsize, in case this is an alias
	 * for a PS font
	 */
	for (n = name; dashes < 8 && len < length; len++, n++)	{
	    if (*n == '-')
		dashes++;
	}
	if (len < length)
	    pointsize = strtol(n, (char **) 0, 10) / 10;
	goto have_font;
    }

    for (nml = length; nml > 0 && isdigit(name[nml - 1]); nml--);
    /*
     * parse out the pointsize if it isn't passed in
     */
    if (pointsize == 0)
	for (scan = nml; scan < length; scan++)
	    pointsize = pointsize * 10 + name[scan] - '0';
    length = nml;
    if (length > 1 && name[length - 1] == '-')
	length--;
    psfref = ps_findfont(name, length);
    if (is_ref_zero(psfref)
	     /* && is_ref_zero(psfref = ps_findfont("Courier", 7)) == 0 */ ) {
	return(NULLREF);
    }

have_font:
    psfref2 = cv_scalefont((PSFONT)entity_addr(psfref),
			pointsize ? (float) pointsize : 12.0);
    decref(psfref);
    psf = (PSFONT)(entity_addr(psfref2));
    psf->matrix[1][1] = -psf->matrix[1][1];
    psf->simplescale = 0;
    assert(refcount_of(psf->family) > 0);
    return psfref2;
}
#endif

/*
 * If there's no struct font associated with the cachedfont structure, try
 * to read one.  If we get one, initialize the data structure.  Otherwise, 
 * use the fallback font that's kept around for this purpose.
 * cv_readbfont() returns a REF because it allocates space for the font
 * being read.  The REF isn't used here.  The caller of ValidateFont()
 * will transfer the reference.
 */
/* ARGSUSED */
void
ValidateFont(f, fam)
register struct cachedfont *f;
register FONTFAMILY 	fam;
{
    static FONT fallback;	/* font to use if we can't read this one */
    REF 	retref;
    char        fname[400];

    if (f->font)
	return;
    if (f->name == 0) {		/* Whoops! */
	assert(f->name != 0);
	f->font = fallback; 	/* for when we're not debugging */
	return;
    }
    (void)sprintf(fname, "%s/%s", fam->directory, f->name);
    retref= cv_readbfont(fname, 0);
    assert(!is_ref_zero(retref));
    f->font = (FONT)(entity_addr(retref));
    if (f->font == NULL)		/* Lets try to be graceful */
	f->font = fallback;
    else {
	if (fallback == NULL) {
	    fallback = f->font;
	}
	f->font->fam.family = fam;
	/*
	 * Make sure that Row Encoded fonts have been specified correctly.
	 */
	if (is_array_type(fam->encoding.array.type)) {
	    if (fam->encoding.array.value.subarray.length >= 1) {
		struct corpus *nec;
		struct object *necp;
		struct object *obj;
		extern struct object MatrixValues;

		nec = corpus_of(fam->encoding.array);
		necp = nec->corpus.array.objects +
		    fam->encoding.array.value.subarray.start;
		if (necp->type == dictionary_type) {
		    obj = FindObjectInDict(MatrixValues,
					   dict_of(getref(necp)));
		    if (obj && is_array_type(obj->type)
			    && obj->value.subarray.length == 4) {
			nec = corpus_of(getref(obj));
			necp = nec->corpus.array.objects
			    + obj->value.subarray.start;
			if (necp[0].type == integer_type
				&& necp[1].type == integer_type
				&& necp[2].type == integer_type
				&& necp[3].type == integer_type) {
			    f->font->firstRow = necp[0].value.integer;
			    f->font->lastRow = necp[1].value.integer;
			    f->font->firstCol = necp[2].value.integer;
			    f->font->lastCol = necp[3].value.integer;
			    f->font->encoding = RowEncoding;
			}
		    }
		}
	    }
	}
	f->font->u.ops = cv_methods_for_font(f->font);
    }
}

/*
 * cv_scalefont -
 * Returns a REF that references a struct psfont
 */
REF
cv_scalefont(psfont, scale)
    PSFONT      psfont;
    float	scale;
{
    REF    newpsf;
    register PSFONT nfont;

    if (psfont == 0)
	return(NULLREF);

    newpsf = pnew(NO_POOL, psfont_type, 0);
    nfont = (PSFONT)(entity_addr(newpsf));

    nfont->family = psfont->family;
    incref(psfont->family);
    nfont->revision = -1;
    nfont->row = psfont->row;
    nfont->offset = psfont->offset;
    nfont->remap = psfont->remap;
    nfont->printermatch = psfont->printermatch;
    nfont->wmode = psfont->wmode;
    nfont->matrix[0][0] = psfont->matrix[0][0] * scale;
    if (nfont->simplescale = psfont->simplescale) {
	nfont->matrix[1][1] = nfont->matrix[0][0];
	nfont->matrix[0][1] = 0;
	nfont->matrix[1][0] = 0;
	nfont->matrix[2][0] = 0;
	nfont->matrix[2][1] = 0;
    } else {
	nfont->matrix[0][1] = psfont->matrix[0][1] * scale;
	nfont->matrix[1][0] = psfont->matrix[1][0] * scale;
	nfont->matrix[1][1] = psfont->matrix[1][1] * scale;
	nfont->matrix[2][0] = psfont->matrix[2][0] * scale;
	nfont->matrix[2][1] = psfont->matrix[2][1] * scale;
    }
    return newpsf;
}

/*
 * cs_makefont -
 * Takes as args: REF that references a struct psfont, and a fract matrix.
 * Returns REF that references a struct psfont.
 */
REF
cs_makefont(psfontref, matrix)
    REF psfontref;
    RMATRIX    matrix;
{
    REF    psfref;
    register PSFONT nfont;
    register PSFONT psfont;

    psfref = pnew(NO_POOL, psfont_type, 0);
    nfont = (PSFONT)(entity_addr(psfref));
    psfont = (PSFONT)(entity_addr(psfontref));

    nfont->family = psfont->family;
    incref(nfont->family);
    nfont->revision = -1;
    nfont->row = psfont->row;
    nfont->offset = psfont->offset;
    nfont->remap = psfont->remap;
    nfont->printermatch = psfont->printermatch;
    nfont->wmode = psfont->wmode;
    nfont->matrix[0][0] = psfont->matrix[0][0] * matrix[0][0]
	+ psfont->matrix[0][1] * matrix[1][0];
    nfont->matrix[0][1] = psfont->matrix[0][0] * matrix[0][1]
	+ psfont->matrix[0][1] * matrix[1][1];
    nfont->matrix[1][0] = psfont->matrix[1][0] * matrix[0][0]
	+ psfont->matrix[1][1] * matrix[1][0];
    nfont->matrix[1][1] = psfont->matrix[1][0] * matrix[0][1]
	+ psfont->matrix[1][1] * matrix[1][1];
    nfont->matrix[2][0] = psfont->matrix[2][0] * matrix[0][0]
	+ psfont->matrix[2][1] * matrix[1][0] + matrix[2][0];
    nfont->matrix[2][1] = psfont->matrix[2][0] * matrix[0][1]
	+ psfont->matrix[2][1] * matrix[1][1] + matrix[2][1];
    nfont->simplescale =
	nfont->matrix[1][0] == 0
	&& nfont->matrix[0][1] == 0
	&& nfont->matrix[2][0] == 0
	&& nfont->matrix[2][1] == 0
	&& nfont->matrix[0][0] == nfont->matrix[1][1];
    return psfref;
}


/*
 * cv_fontprop(f,ascent,descnet)
 *    calculate the font's ascent/descent/height
 */

int
cv_fontprop(f, asc, des)
    COMPFONT    f;
    POINT       *asc;
    POINT       *des;
{

    /* f is a basefont.*/
    if (f->ftype != CompositeFont) {
	asc->b.x = ((FONT)f)->ascent.x;
	asc->b.y = ((FONT)f)->ascent.y;
	des->b.x = ((FONT)f)->descent.x;
	des->b.y = ((FONT)f)->descent.y;
	return 1;
    }

    /*
     * If f is a composite font, and this calculation is not done
     * yet, look into all descendent font
     */

    if (f->ascent.x == 0 && f->ascent.y == 0 &&
	    f->descent.x == 0 && f->descent.y == 0) {
	int         i;
	compfont_declare_child_vars;

	for (i = 0; i < nenc; i++) {
	    FONT        cf;
	    PSFONT      pf;
	    POINT_F2D	transpt;

	    compfont_get_child_font(&cf, &pf, f, i, 0, &transpt);
	    assert(cf != NULL);

	    if (cv_fontprop(cf,asc,des) < 0)
		return -1;

	    if (!pf->simplescale) {
		fract val;

		val = fractf(transpt.x);
		asc->b.x += val;
		des->b.x += val;

		val = fractf(transpt.y);
		asc->b.y += val;
		des->b.y += val;
	    }

	    if (f->matrix[1][0] < 0) {
		f->ascent.x = min(asc->b.x, f->ascent.x);
		f->descent.x = max(des->b.x, f->descent.x);
	    } else {
		f->ascent.x = max(asc->b.x, f->ascent.x);
		f->descent.x = min(des->b.x, f->descent.x);
	    }
	    if (f->matrix[1][1] < 0) {
		f->ascent.y = min(asc->b.y, f->ascent.y);
		f->descent.y = max(des->b.y, f->descent.y);
	    } else {
		f->ascent.y = max(asc->b.y, f->ascent.y);
		f->descent.y = min(des->b.y, f->descent.y);
	    }
	}
    }
    asc->b.x = f->ascent.x;
    asc->b.y = f->ascent.y;
    des->b.x = f->descent.x;
    des->b.y = f->descent.y;
    return 1;
}
