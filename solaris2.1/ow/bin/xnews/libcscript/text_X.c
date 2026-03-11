#ident "@(#)text_X.c	24.11 92/09/01 LIBCSCRIPT SMI"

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
 * implementation of X font methods
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <graphics/shapes.h>
#include "cv_common.h"
#include <cscript/cs_psfont.h>	/* includes cs_font.h */
#include <cscript/cs_context.h>
#include <palloc/qalloc.h>

#include "textrend.h"

#define USHRT_MAX 65535

#ifdef NEWSHAPE
#define Real float
#undef fracti
#define fracti(x) ((float)(x))
#undef floorfr
#define floorfr(x) (x)
#else 
#define Real fract
#endif

#ifndef NEWS_ONLY

#define SizeX(wg)		(Get_Glyph((wg)->glyph, GLYPH_WIDTH))
#define SizeY(wg)		(Get_Glyph((wg)->glyph, GLYPH_HEIGHT))
#define LeftBearing(wg)		(- (wg)->origin.x)
#define RightBearing(wg)	(SizeX(wg) - (wg)->origin.x)
#define Ascent(wg)		((wg)->origin.y)
#define Descent(wg)		(SizeY(wg) - (wg)->origin.y)

struct wglyph *
font_get_indexed_wglyph_X(f, ci, index, x, y, op)
    FONT f;
    CALC_INFO   *ci;
    unsigned short index;
    Real x, y;
    enum ff_buildchar_op op;
{
    if (index >= f->nglyphs)
	return &cv_EmptyWGlyph;
    else {
	register struct wglyph * wg = &f->glyphs[index];
	if (wg->glyph == 0) {
	    register void (*bc) ();
	    extern int		cachelimit;
	    int			oldcachelimit = cachelimit;

	    cachelimit = 0x7fffffff;
	    bc = ((FONTFAMILY) f->fam.family)->m.ops->buildchar;
	    if (bc != 0)
		(*bc) (f, ci, index,
		       ((FONTFAMILY) f->fam.family)->directory, x, y, op);
	    cachelimit = oldcachelimit;
	}
	return wg;
    }
}	

struct wglyph *
font_get_mapped_wglyph_X_1d(f, ci, index, remap, x, y, op)
    FONT f;
    CALC_INFO   *ci;
    unsigned short index;
    unsigned short *remap;
    Real x, y;
    enum ff_buildchar_op op;
{
    assert(f->encoding != MatrixEncoding || remap == 0);

    if ((f->encoding == RowEncoding) && (ci->curfont->row == USHRT_MAX)) {
	if (remap) {
	    unsigned char ch1, ch2;
	    register unsigned short numCols = f->lastCol - f->firstCol + 1;

	    ch1 = index / numCols + f->firstRow;
	    ch2 = index % numCols + f->firstCol;
	    index = ((unsigned short **)remap)[ch1][ch2];
	} else
	    index++;
    } else if (remap) {
	assert(index <= 255);
	index = remap[index];
    }

    return font_get_indexed_wglyph_X(f, ci, index, x, y, op);
}

struct wglyph *
font_get_mapped_wglyph_X_2d(f, ci, ch1, ch2, remap, x, y, op)
    register FONT f;
    register CALC_INFO *ci;
    register unsigned char ch1, ch2;
    unsigned short *remap;
    Real x, y;
    enum ff_buildchar_op op;
{
    register unsigned short index;

    if (f->encoding == MatrixEncoding) {
	register unsigned short row = ch1 - f->firstRow;
	register unsigned short col = ch2 - f->firstCol;
	register unsigned short numRows = f->lastRow - f->firstRow + 1;
	register unsigned short numCols = f->lastCol - f->firstCol + 1;

	if ((row < numRows) && (col < numCols)) {
	    index = row * numCols + col;
	} else
	    return &cv_EmptyWGlyph; /* REMIND: default char? */
    } else if ((f->encoding == RowEncoding)&&(ci->curfont->row == USHRT_MAX)) {
	if (remap) {
	    index = ((unsigned short **)remap)[ch1][ch2];
	} else {
	    register unsigned short row = ch1 - f->firstRow;
	    register unsigned short col = ch2 - f->firstCol;
	    register unsigned short numRows = f->lastRow - f->firstRow + 1;
	    register unsigned short numCols = f->lastCol - f->firstCol + 1;

	    if ((row < numRows) && (col < numCols)) {
		index = row * numCols + col + 1;
	    } else
		return &cv_EmptyWGlyph; /* REMIND: default char? */
	}
    } else {
	index = (ch1 << 8) + ch2;

	if (remap) {
	    if (ch1)
		return &cv_EmptyWGlyph; /* REMIND: default char? */
	    else
		index = remap[index];
	}
    }

    return font_get_indexed_wglyph_X(f, ci, index, x, y, op);
}


void
cv_xtextextents(f, str, size, ci, ti)
    register FONT f;
    register unsigned char *str;
    register int size;
    register CALC_INFO *ci;
    register TEXTEXTENT_INFO *ti;
{
    register unsigned short *remap = ci->curfont->remap;
    register unsigned ch1, ch2;

    struct wglyph *wg;

    assert(size >= 0);

    ti->drawDirection = font_get_left_to_right(f) ?
	DrawsLeftToRight : DrawsRightToLeft;

    ti->fontAscent = font_get_Xascent(f);
    ti->fontDescent = font_get_Xdescent(f);

    /* Prime with first character. */

    if (--size >= 0) {
	ch1 = *str++;
	ch2 = *str++;

	wg = font_get_mapped_wglyph_X_2d(f, ci, ch1, ch2, remap, 0, 0,
					 BC_WIDTH_AND_SIZE_ONLY);

	ti->overallWidth = roundfr(wg->width.x);

	if (wg->glyph) {
	    ti->overallAscent = Ascent(wg);
	    ti->overallDescent = Descent(wg);
	    ti->overallLeft = LeftBearing(wg);
	    ti->overallRight = RightBearing(wg);
	} else {
	    ti->overallAscent = 0;
	    ti->overallDescent = 0;
	    ti->overallLeft = 0;
	    ti->overallRight = 0;
	}
    }
    while (--size >= 0) {
	ch1 = *str++;
	ch2 = *str++;
	wg = font_get_mapped_wglyph_X_2d(f, ci, ch1, ch2, remap, 0, 0,
					 BC_WIDTH_AND_SIZE_ONLY);

	if (wg->glyph) {
	    int         ascent = Ascent(wg);
	    int         descent = Descent(wg);
	    int         left = ti->overallWidth + LeftBearing(wg);
	    int         right = ti->overallWidth + RightBearing(wg);

	    ti->overallAscent = max(ascent, ti->overallAscent);
	    ti->overallDescent = max(descent, ti->overallDescent);
	    ti->overallLeft = min(left, ti->overallLeft);
	    ti->overallRight = max(right, ti->overallRight);
	}
	ti->overallWidth += roundfr(wg->width.x);
    }
}

int
cv_xrendering_info(f, str, size, cp, ci, ri, charbytes)
    FONT        f;
    unsigned char *str;
    int         size;		/* in items */
    POINT_2D    *cp;
    CALC_INFO  *ci;
    RENDERING_INFO *ri;
    int         charbytes;
{
    unsigned short *remap = ci->curfont->remap;
    int         x;
    int         y;
    int         glyphCount;
    GLYPH_REF  *ri_gr;
    POINT_2D  *p;
    register GLYPH glyph;
    register int xpos;
    register int ypos;

    assert(f != 0);
    assert(size >= 0);

    ri_gr = ri_get_glyph_refs(ri);
    assert(ri_gr != NULL);

    x = floorfr(cp->x);
    y = floorfr(cp->y);

    glyphCount = 0;
    if (charbytes == 1) {
	if ((f->encoding == MatrixEncoding || f->encoding == RowEncoding) &&
	    (ci->curfont->row != USHRT_MAX) ) {
	    while (--size >= 0) {
		register struct wglyph *wg;
		register unsigned short ch = *str++;

		wg = font_get_mapped_wglyph_X_2d(f, ci, 0, ch, remap,
						 fracti(x), fracti(y), BC_PAINT);

		xpos = x - wg->origin.x;
		ypos = y - wg->origin.y;

		glyph = wg->glyph;

		/* Fill in the next glyph ref, if there is anything to render. */

		if (glyph != NULL && Get_Glyph(glyph, GLYPH_HEIGHT) > 0) {
		    ri_gr->gr_glyph = glyph;
		    ri_gr->gr_x = xpos;
		    ri_gr->gr_y = ypos;

		    /* Advance to next glyph ref, and note we've added one. */

		    ri_gr++;
		    glyphCount++;
		}
		x += roundfr(wg->width.x);
		y += roundfr(wg->width.y);
	    }
	} else {
	    while (--size >= 0) {
		register struct wglyph *wg;
		register unsigned short ch = *str++;

		font_get_mapped_wglyph(wg, f, ci, ch, remap, 0,
				       fracti(x), fracti(y), BC_PAINT);

		xpos = x - wg->origin.x;
		ypos = y - wg->origin.y;

		glyph = wg->glyph;

		/* Fill in the next glyph ref, if there is anything to render. */

		if (glyph != NULL && Get_Glyph(glyph, GLYPH_HEIGHT) > 0) {
		    ri_gr->gr_glyph = glyph;
		    ri_gr->gr_x = xpos;
		    ri_gr->gr_y = ypos;

		    /* Advance to next glyph ref, and note we've added one. */

		    ri_gr++;
		    glyphCount++;
		}
		x += roundfr(wg->width.x);
		y += roundfr(wg->width.y);
	    }
	}
    } else {
	assert(charbytes == 2);
	while (--size >= 0) {
	    register struct wglyph *wg;
	    register unsigned char ch1;
	    register unsigned char ch2;

	    ch1 = *str++;
	    ch2 = *str++;

	    wg = font_get_mapped_wglyph_X_2d(f, ci, ch1, ch2, remap,
					     fracti(x), fracti(y), BC_PAINT);

	    xpos = x - wg->origin.x;
	    ypos = y - wg->origin.y;

	    glyph = wg->glyph;

	    /* Fill in the next glyph ref, if there is anything to render. */

	    if (glyph != NULL && Get_Glyph(glyph, GLYPH_HEIGHT) > 0) {
		ri_gr->gr_glyph = glyph;
		ri_gr->gr_x = xpos;
		ri_gr->gr_y = ypos;

		/* Advance to next glyph ref, and note we've added one. */

		ri_gr++;
		glyphCount++;
	    }
	    x += roundfr(wg->width.x);
	    y += roundfr(wg->width.y);
	}
    }

    p = ri_get_finalpos(ri);
    Point_I2D(p, x, y);

    ri_set_nglyphs(ri, glyphCount);

    if (glyphCount == 0)
	return 0;

    if (f->left_to_right && f->monotonic) {
	p = ri_get_origin(ri);
	Point_I2D(p, floorfr(cp->x) - f->origin.x,
		  floorfr(cp->y) - f->origin.y);

	p = ri_get_dimensions(ri);
	assert(ri->ri_finalpos.y == cp->y);
	Point_I2D(p, x + f->size.x + 1 - floorfr(cp->x) + f->origin.x,
		  f->size.y + 1);

	ri_set_optimizations(ri, (GLYPH_opt) 0);

#ifdef DEBUG
	/* Confirm that the bounding box will work. */

	{
	    int         minX;
	    int         minY;
	    int         maxX;
	    int         maxY;

	    ri_gr = ri_get_glyph_refs(ri);

	    minX = ri_gr->gr_x;
	    minY = ri_gr->gr_y;
	    maxX = minX + Get_Glyph(ri_gr->gr_glyph, GLYPH_WIDTH);
	    maxY = minY + Get_Glyph(ri_gr->gr_glyph, GLYPH_HEIGHT);

	    glyphCount--;
	    ri_gr++;

	    while (--glyphCount >= 0) {
		update_bbox(&minX, &maxX, ri_gr->gr_x);
		update_bbox(&minY, &maxY, ri_gr->gr_y);
		update_bbox(&minX, &maxX, ri_gr->gr_x +
			    (int) Get_Glyph(ri_gr->gr_glyph, GLYPH_WIDTH));
		update_bbox(&minY, &maxY, ri_gr->gr_y +
			    (int) Get_Glyph(ri_gr->gr_glyph, GLYPH_HEIGHT));
		ri_gr++;
	    }

	    assert(floorfr(ri->ri_origin.x) <= minX);
	    assert(floorfr(ri->ri_origin.y) <= minY);
	    assert(floorfr(ri->ri_dimensions.x) >= (maxX - minX));
	    assert(floorfr(ri->ri_dimensions.y) >= (maxY - minY));
	}
#endif /* DEBUG */

    } else {
	/* Otherwise, we need to walk through the glyphs again. */

	int         minX;
	int         minY;
	int         maxX;
	int         maxY;

	ri_gr = ri_get_glyph_refs(ri);

	minX = ri_gr->gr_x;
	minY = ri_gr->gr_y;
	maxX = minX + Get_Glyph(ri_gr->gr_glyph, GLYPH_WIDTH);
	maxY = minY + Get_Glyph(ri_gr->gr_glyph, GLYPH_HEIGHT);

	glyphCount--;
	ri_gr++;

	while (--glyphCount >= 0) {
	    update_bbox(&minX, &maxX, ri_gr->gr_x);
	    update_bbox(&minY, &maxY, ri_gr->gr_y);
	    update_bbox(&minX, &maxX, ri_gr->gr_x +
			(int) Get_Glyph(ri_gr->gr_glyph, GLYPH_WIDTH));
	    update_bbox(&minY, &maxY, ri_gr->gr_y +
			(int) Get_Glyph(ri_gr->gr_glyph, GLYPH_HEIGHT));
	    ri_gr++;
	}

	p = ri_get_origin(ri);
	Point_I2D(p, minX, minY);

	p = ri_get_dimensions(ri);
	Point_I2D(p, maxX - minX, maxY - minY);

	ri_set_optimizations(ri, (GLYPH_opt) 0);
    }

    return ri_get_nglyphs(ri);
}
#endif	/* !NEWS_ONLY */
