#ident "@(#)cmpt_fprop.c	24.3 91/07/06 LIBCSCRIPT SMI"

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

/*
 *	Compute the properties of a font.
 */

#include "cv_common.h"
#include <cscript/cs_font.h>

void
pst_compute_font_properties(f)
    register FONT f;
{
    register    i;
    int		maxglyph;
    short       llx, lly, urx, ury;
    short       minoy = 9999, minox = 9999;
    struct fpoint lastwidth;

    if (f->ftype == PrinterWidthFont)
	return;
    f->left_to_right = 1;
    f->monotonic = 1;
    f->narrow = 1;
    llx = 0;
    lly = 0;
    urx = 0;
    ury = 0;
    lastwidth.x = 0;
    lastwidth.y = 0;
    f->fixed_width = 1;
    maxglyph = f->nglyphs;
/*- if (f->encoding != JISC6226Encoding && maxglyph > 256)
	maxglyph = 256; -*/
    for (i = 0; i < maxglyph; i++) {
	register struct wglyph *wp = &f->glyphs[i];
	register GLYPH p = wp->glyph;
	if (lastwidth.x == 0 && lastwidth.y == 0)
	    lastwidth = wp->width;
	else {
	    if (lastwidth.x != wp->width.x || lastwidth.y != wp->width.y)
		f->fixed_width = 0;
	    if ((lastwidth.x ^ wp->width.x) < 0
		|| (lastwidth.y ^ wp->width.y) < 0)
		f->monotonic = 0;
	}
	if (wp->width.y != 0 || wp->width.x < 0)
	    f->left_to_right = 0;

	if (p == 0)
	    continue;
	if (wp->origin.x > llx)
	    llx = wp->origin.x;
	if (wp->origin.y > ury)
	    ury = wp->origin.y;
	if (wp->origin.y < minoy)
	    minoy = wp->origin.y;
	if (wp->origin.x < minox)
	    minox = wp->origin.x;
	if (lly < (short) p->gl_HEIGHT - wp->origin.y)
	    lly = p->gl_HEIGHT - wp->origin.y;
	if (urx < (short) p->gl_WIDTH - wp->origin.x)
	    urx = p->gl_WIDTH - wp->origin.x;
    }
    f->origin.x = llx;
    f->origin.y = ury;
    f->size.x = llx + urx;
    f->size.y = lly + ury;
    return;
}
