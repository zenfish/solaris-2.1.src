#ident "@(#)fontinfo.c	24.14 92/09/01 LIBCSCRIPT SMI"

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

#include "cv_common.h"
#include <cscript/cs_psfont.h>
#include <cscript/cs_context.h>
#include "textrend.h"
#include <NeWS/PostScript.h>

#define USHRT_MAX 65535
#ifndef NEWS_ONLY

unsigned short
X11_first_char(f)
FONT        f;
{
if (f->encoding == MatrixEncoding || f->encoding == RowEncoding)
return (f->firstRow << 8) + f->firstCol;
else
return 0;
}

unsigned short
X11_last_char(f)
FONT        f;
{
if (f->encoding == MatrixEncoding || f->encoding == RowEncoding)
return (f->lastRow << 8) + f->lastCol;
else
return f->nglyphs - 1;
}

/*
* Fill in an X11 character metric object.
*/

#define set_x_char_metric(m, origin_x, origin_y, size_x, size_y, width) \
do {									\
(m)->leftSideBearing = -(origin_x);					\
(m)->rightSideBearing = (size_x) - (origin_x);			\
(m)->characterWidth = (width);					\
(m)->ascent = (origin_y);						\
(m)->descent = (size_y) - (origin_y);				\
(m)->attributes = 0;						\
} while(0)


/*
* Given a wglyph, fill in an X11 character metric object.  Do
* "the right thing" if the wglyph is empty.
*/

static int
cv_get_glyph_metrics(wg, m)
struct wglyph *wg;
XCHAR_METRIC *m;
{
assert(wg);

if (wg->glyph) {
set_x_char_metric(m, wg->origin.x, wg->origin.y,
		  Get_Glyph(wg->glyph, GLYPH_WIDTH),
		  Get_Glyph(wg->glyph, GLYPH_HEIGHT),
		  roundfr(wg->width.x));
return 1;
} else {
set_x_char_metric(m, wg->origin.x, wg->origin.y,
		  0, 0, roundfr(wg->width.x));
return 0;
}
}

/*
* REMIND: this can go away after debugging.
*
* Given a PSFONT and a realized FONT, return the number of glyph
* "slots" required for an X11 font info request.
*/

static int
X11_glyph_count(psfont, f)
PSFONT      psfont;
FONT        f;
{
#ifdef DEBUG
    if (psfont->remap) {

	/* Let's make sure all the remapped indices are valid ...  */

	if (f->encoding == RowEncoding) {
	    int         i, j;
	    unsigned short *remap;

	    for (j = 0; j < 256; j++) {
		remap = ((unsigned short **) psfont->remap)[j];
		for (i = 0; i < 256; i++) {
		    assert(remap[i] < font_get_nglyphs(f));
		}
	    }
	} else {
	    int         i;
	    unsigned short *remap;

	    remap = psfont->remap;
	    for (i = 0; i < 256; i++) {
		assert(remap[i] < font_get_nglyphs(f));
	    }
	}
    }
#endif				/* DEBUG */

return X11_nChars(psfont, f);
}

/*
* cs_getxfontinfo ()
* Takes as args a REF that references a struct psfont and a
* pointer to XFONT_INFO.
*/

void
cs_getxfontinfo(psf, fontinfo)
REF         psf;
register XFONT_INFO *fontinfo;
{
REF         fref;
register FONT f;
register struct wglyph *wg;
int         i;
unsigned short index;
int         nchars;
PSFONT      psfont;
FONTFAMILY  family;
CALC_INFO   ci;
XCHAR_METRIC minMetrics;
XCHAR_METRIC maxMetrics;
struct corpus *cache_finfo;
extern void	folio_set_properties();
extern struct fontfamily_opsvector folio_ops;

	psfont = (PSFONT) entity_addr(psf);
	family = (FONTFAMILY) entity_addr(psfont->family);
	fref = fontfamily_concretefont(family, psfont,
				       (GRAPHICS_CONTEXT) NULL,
				       (COMPFONT) NULL);
	f = (FONT) (entity_addr(fref));
	set_calc_info(ci, psfont, psfont, -1, 0, (struct text_modifiers *) 0);

	assert(f != NULL);
	assert(fontinfo != NULL);
        
        if (psfont->row != USHRT_MAX) {
	cache_finfo = (struct corpus *)(refword(f) & ADDR_MASK);
	if (cache_finfo && is_string_type(cache_finfo->type)) {
		assert(cache_finfo->corpus.string.size >= sizeof *fontinfo);
		xnewscopy(fontinfo, cache_finfo->corpus.string.chars, sizeof *fontinfo);
		return;
	      }
      }
	fontinfo->defaultChar = font_get_defaultchar(f);
    fontinfo->drawDirection = font_get_left_to_right(f) ?
	DrawsLeftToRight : DrawsRightToLeft;
    fontinfo->fontAscent = font_get_Xascent(f);
    fontinfo->fontDescent = font_get_Xdescent(f);
    fontinfo->allCharsExist = 1;

    /* Count the properties */
    if (family->m.ops == &folio_ops)
	folio_set_properties(f, psfont);
    i = 0;
    if (f->properties) 
	while (f->properties[i].name != 0)
	    ++i;
    fontinfo->nFontProps = i;

    if (f->encoding == RowEncoding)
      nchars = (psfont->row == USHRT_MAX ? 0 : 256);
    else
      nchars = X11_glyph_count(psfont, f);

    fontinfo->nCharsInfo = nchars;

    if ((f->encoding == MatrixEncoding) || 
	((f->encoding == RowEncoding) && (psfont->row == USHRT_MAX)) ) {
	fontinfo->minCharOrByte2 = f->firstCol;
	fontinfo->maxCharOrByte2 = f->lastCol;
	fontinfo->minByte1 = f->firstRow;
	fontinfo->maxByte1 = f->lastRow;
    } else {
	fontinfo->minCharOrByte2 = 0;
	fontinfo->maxCharOrByte2 = nchars - 1;
	fontinfo->minByte1 = 0;
	fontinfo->maxByte1 = 0;
    }

    wg = font_get_mapped_wglyph_X_1d(f, &ci, 0, psfont->remap, 0, 0,
				     BC_WIDTH_AND_SIZE_ONLY);

    /* Find the min/max bounding box, and the min/max widths. */

    assert(wg != NULL);

    (void)cv_get_glyph_metrics(wg, &minMetrics);
    (void)cv_get_glyph_metrics(wg, &maxMetrics);

    /* Loop through all the characters . . . */

    if (nchars) {
    for (index = 0; (unsigned int)index < (unsigned int)nchars; index++) {
	XCHAR_METRIC metrics;

	wg = font_get_mapped_wglyph_X_1d(f, &ci, index, psfont->remap, 0, 0,
					 BC_WIDTH_AND_SIZE_ONLY);

	if(!cv_get_glyph_metrics(wg, &metrics) ||
	   ((metrics.leftSideBearing == 0) &&
	    (metrics.rightSideBearing == 0) &&
	    (metrics.characterWidth == 0) &&
	    (metrics.ascent == 0) &&
	    (metrics.descent == 0)))
	    continue;

	if (metrics.leftSideBearing > maxMetrics.leftSideBearing)
	    maxMetrics.leftSideBearing = metrics.leftSideBearing;
	if (metrics.leftSideBearing < minMetrics.leftSideBearing)
	    minMetrics.leftSideBearing = metrics.leftSideBearing;

	if (metrics.rightSideBearing > maxMetrics.rightSideBearing)
	    maxMetrics.rightSideBearing = metrics.rightSideBearing;
	if (metrics.rightSideBearing < minMetrics.rightSideBearing)
	    minMetrics.rightSideBearing = metrics.rightSideBearing;

	if (metrics.characterWidth > maxMetrics.characterWidth)
	    maxMetrics.characterWidth = metrics.characterWidth;
	if (metrics.characterWidth < minMetrics.characterWidth)
	    minMetrics.characterWidth = metrics.characterWidth;

	if (metrics.ascent > maxMetrics.ascent)
	    maxMetrics.ascent = metrics.ascent;
	if (metrics.ascent < minMetrics.ascent)
	    minMetrics.ascent = metrics.ascent;

	if (metrics.descent > maxMetrics.descent)
	    maxMetrics.descent = metrics.descent;
	if (metrics.descent < minMetrics.descent)
	    minMetrics.descent = metrics.descent;
    }

    /* Set the bounding boxes. */

    fontinfo->minBounds = minMetrics;
    fontinfo->maxBounds = maxMetrics;
  } else {
    int hix, lox, hiy, loy, width;

    folio_get_bbox_metrics(family, f->matrix, &lox, &loy, &hix, &hiy, &width);

    minMetrics.leftSideBearing = lox;
    minMetrics.rightSideBearing = hix;
    minMetrics.ascent = hiy;
    minMetrics.descent = -loy;
    minMetrics.characterWidth = width;
    fontinfo->maxBounds = fontinfo->minBounds = minMetrics;
    /* AVERAGE_WIDTH property was never calculated for this font */
    if (f->properties) {
      extern char *NameForAtom();
      int i=0;
      while (f->properties[i].name != 0) {
	if (f->encoding == RowEncoding && psfont->row == USHRT_MAX) {
	  char *atmname = NameForAtom(f->properties[i].name);
	  if (atmname && (strcmp(atmname,"AVERAGE_WIDTH") == 0))
	    f->properties[i].value = width;
	}
	i++;
      }
    }
  }

  if (psfont->row != USHRT_MAX) {
    cache_finfo = new_composite(cs_font_pool, (struct object *)NULL,
				string_type, sizeof *fontinfo, fontinfo, 0);
    set_instancedict(f, cache_finfo);
  }
}

/*
 * cs_getxfontprops -
 * Takes as args a REF that references a struct psfont and a pointer
 * to XFONT_PROP.
 * This copies the the properties into the fontprops structure which
 * is found at the end of the font info request.
 */

void
cs_getxfontprops(psf, fontprops)
    REF         psf;
    XFONT_PROP *fontprops;
{
    REF         fref;
    register FONT f;
    PSFONT	psfont;
    FONTFAMILY  family;
    int         i;

    psfont = (PSFONT) (entity_addr(psf)),
    family = (FONTFAMILY) entity_addr(psfont->family);
    fref = fontfamily_concretefont(family, psfont,
				   (GRAPHICS_CONTEXT) NULL,
				   (COMPFONT) NULL);
    f = (FONT) (entity_addr(fref));

    assert(f != NULL);
    assert(fontprops != NULL);

    /*
     * REMIND - If the Xfont info request ever becomes ordered this should
     * change.
     */

    if (f->properties == 0)
	return;

    i = 0;
    while (f->properties[i].name != 0) {
	fontprops[i] = f->properties[i];
	++i;
    }
}

/*
 * cs_getxcharinfo -
 * Takes as args a REF that references a struct psfont and a pointer to
 * XCHAR_METRIC.
 */

void
cs_getxcharinfo(psf, charinfo)
    REF         psf;
    register XCHAR_METRIC *charinfo;
{
    REF         fref;
    register FONT f;
    PSFONT      psfont;
    FONTFAMILY  family;
    CALC_INFO   ci;
    register int i,
                nchars;
    unsigned short index;

    psfont = (PSFONT) entity_addr(psf);
    family = (FONTFAMILY) entity_addr(psfont->family);
    fref = fontfamily_concretefont(family, psfont,
				   (GRAPHICS_CONTEXT) NULL,
				   (COMPFONT) NULL);
    f = (FONT) (entity_addr(fref));
    set_calc_info(ci, psfont, psfont, -1, 0, (struct text_modifiers *) 0);

    assert(f != NULL);

    if (f->encoding == RowEncoding)
      nchars = (psfont->row == USHRT_MAX ? 0 : 256);
    else
      nchars = X11_glyph_count(psfont, f);

    for (index = 0; (unsigned int)index < (unsigned int)nchars; index++) {
	register struct wglyph *wg;
	GLYPH       glyph;

	wg = font_get_mapped_wglyph_X_1d(f, &ci, index, psfont->remap, 0, 0,
					 BC_WIDTH_AND_SIZE_ONLY);
	assert(wg != NULL);

	(void)cv_get_glyph_metrics(wg, charinfo);
	charinfo++;
    }
}
#endif				/* NEWS_ONLY */
