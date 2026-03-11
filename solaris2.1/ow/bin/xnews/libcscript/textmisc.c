#ident "@(#)textmisc.c	24.16 92/02/14 LIBCSCRIPT SMI"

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

#include <graphics/shapes.h>
#include <cscript/cscript.h>
#include <cscript/cs_common.h>
#include <cscript/cs_font.h>
#include <cscript/cs_context.h>
#include <cscript/cs_transform.h>
#include "cv_common.h"
#include "textrend.h"

/*
 * P U B L I C    O P E R A T O R S
 */

int
cs_cashow(gcref, ax, ay, string, length)
    REF         gcref;
    register double ax,
                ay;
    register unsigned char *string;
    register int length;
{
    register GRAPHICS_CONTEXT gc;
    struct text_modifiers modifiers;
    float       device_ax,
                device_ay;

    gc = (GRAPHICS_CONTEXT) (entity_addr(gcref));

    cv_dtransform(gc_get_transform(gc), ax, ay, &device_ax, &device_ay);

    modifiers.alldelta.x = fractf(device_ax);
    modifiers.alldelta.y = fractf(device_ay);
    modifiers.c = 0;

    return cv_text_show(gc, string, length, &modifiers);
}

int
cs_cwidthshow(gcref, cx, cy, ch, string, length)
    REF         gcref;
    register float cx,
                cy;
    register int ch;
    register unsigned char *string;
    register int length;
{
    register GRAPHICS_CONTEXT gc;
    struct text_modifiers modifiers;
    float       device_cx,
                device_cy;

    gc = (GRAPHICS_CONTEXT) (entity_addr(gcref));

    cv_dtransform(gc_get_transform(gc), cx, cy, &device_cx, &device_cy);

    modifiers.alldelta.x = fracti(0);
    modifiers.alldelta.y = fracti(0);
    modifiers.cdelta.x = fractf(device_cx);
    modifiers.cdelta.y = fractf(device_cy);
    modifiers.c = ch;

    return cv_text_show(gc, string, length, &modifiers);
}

/* Varieties of "awidthshow" */

int
cs_cawidthshow(gcref, cx, cy, ch, ax, ay, string, length)
    REF         gcref;
    register float cx,
                cy;
    register int ch;
    register float ax,
                ay;
    register unsigned char *string;
    register int length;
{
    register GRAPHICS_CONTEXT gc;
    struct text_modifiers modifiers;
    float       device_x,
                device_y;

    gc = (GRAPHICS_CONTEXT) (entity_addr(gcref));

    cv_dtransform(gc_get_transform(gc), cx, cy, &device_x, &device_y);

    modifiers.cdelta.x = fractf(device_x);
    modifiers.cdelta.y = fractf(device_y);
    modifiers.c = ch;

    cv_dtransform(gc_get_transform(gc), ax, ay, &device_x, &device_y);

    modifiers.alldelta.x = fractf(device_x);
    modifiers.alldelta.y = fractf(device_y);

    return cv_text_show(gc, string, length, &modifiers);
}


int
cs_ccshow(gcref, string, length, proc)
    REF         gcref;
    register unsigned char *string;
    register int length;
    struct object proc;
{
    register GRAPHICS_CONTEXT gc;
    PSFONT      psfont;
    FONTFAMILY  family;
    REF         fref;
    FONT        f;
    CALC_INFO   ci;

    assert(length >= 0);

    gc = (GRAPHICS_CONTEXT) (entity_addr(gcref));
    psfont = (PSFONT) (entity_addr(gc->font));
    family = (FONTFAMILY) (entity_addr(psfont->family));

    fref = fontfamily_concretefont(family, psfont, gc, (COMPFONT) 0);
    f = (FONT) entity_addr(fref);

    set_calc_info(ci, psfont, psfont, -1, 0,
		  (struct text_modifiers *) NULL);

    return font_do_cshow(f, -1, string, length, (RENDERING_INFO *) &proc, ci);
}


/*
 * cs_cstringwidth() returns the non-negative width of the string or the
 * following error codes:  -1 multibyte character error
 *                         -2 non-invertible CTM
 */
int
cs_cstringwidth(gcref, string, length, x, y)
    REF         gcref;
    register char *string;
    register int length;
    register float *x;
    register float *y;
{
    struct rendering_info	ri;
    register GRAPHICS_CONTEXT gc = (GRAPHICS_CONTEXT) (entity_addr(gcref));
    TRANSFORM   ctm;
    PSFONT      psfont = (PSFONT) (entity_addr(gc->font));
    FONTFAMILY  family = (FONTFAMILY) (entity_addr(psfont->family));
    FONT        f;
    REF		tmp;
    int		ret;
    CALC_INFO	ci;

    Point_2D(ri_get_finalpos(&ri), 0, 0);

    ctm = gc_get_transform(gc);

    tmp = fontfamily_concretefont(family, psfont, gc, (COMPFONT) 0);
    f = (FONT)
	(entity_addr(tmp));

    set_calc_info(ci, psfont, psfont, -1, 0, (struct text_modifiers *)0);
    
    /* font_calc_stringwidth() calls font-specific functions which return
     * an error code of -1.
     */
    ret = font_calc_stringwidth(f, -1, string, length, &ri, &ci);

    if (ret >= 0) {
	static POINT_F2D p = { PT_MOVEREL_F2D, 0.0, 0.0 };
#ifndef NEWSHAPE
	p.x = floatfr(ri_get_finalpos(&ri)->x);
	p.y = floatfr(ri_get_finalpos(&ri)->y);
#else
	p.x = ri_get_finalpos(&ri)->x;
	p.y = ri_get_finalpos(&ri)->y;
#endif 
        if ( !InversePoint_Transform(ctm, &p) ) /* Check for invertibility */
	        return(-2);
	*x = p.x;
	*y = p.y;      
    }
    return ret;
}

#ifndef NEWS_ONLY
#ifndef cs_ctextextent
void
cs_ctextextent(psfontref, string, length, te)
    REF         psfontref;
    register unsigned char *string;
    register int length;
    register TEXTEXTENT_INFO *te;
{
    register PSFONT      psfont = (PSFONT) entity_addr(psfontref);
    register FONTFAMILY  family = (FONTFAMILY) (entity_addr(psfont->family));
    register FONT f;
    CALC_INFO   ci;
    REF tmp;
    void        cv_xtextextents();


    tmp = fontfamily_concretefont(family, psfont,
				  (GRAPHICS_CONTEXT) NULL,
				  (COMPFONT) NULL);
    f = (FONT) entity_addr(tmp);
    set_calc_info(ci, psfont, psfont, -1, 0, (struct text_modifiers *)0);
    cv_xtextextents(f, string, length, &ci, te);
}
#endif
#endif


int
cv_text_stringbbox(gc, string, length, user_min, user_max)
    GRAPHICS_CONTEXT gc;
    unsigned char *string;
    int         length;
    POINT_2D    *user_min;
    POINT_2D    *user_max;
{
    struct rendering_info	ri;
    REF		tmp;
    int		ret = 0;

    if (length != 0) {
	PSFONT      psfont;
	FONTFAMILY  family;
	FONT        f;
	CALC_INFO   ci;
	POINT_F2D   transpt;

	ri_set_nglyphs(&ri, 0);

	tmp = gc_get_font(gc);
	psfont = (PSFONT) entity_addr(tmp);
	family = (FONTFAMILY) (entity_addr(psfont->family));
	tmp = fontfamily_concretefont(family, psfont, gc, (COMPFONT) 0);
	f = (FONT) entity_addr(tmp);
	if (psfont->simplescale) {
	    Point_2D(ri_get_finalpos(&ri), 0, 0);
	} else {
	    transpt.t = PT_MOVEREL_F2D;
	    transpt.x = psfont->matrix[2][0];
	    transpt.y = psfont->matrix[2][1];
	    Point_Transform(gc_get_transform(gc), &transpt);
	    Point_2D(ri_get_finalpos(&ri),
		     fractf(transpt.x),
		     fractf(transpt.y));
	}

	set_calc_info(ci, psfont, psfont, -1, 0, (struct text_modifiers *)0);

	ret = font_calc_bbox(f, -1, string, length, &ri, &ci);

	if (ret >= 0) {
	    if (ri_get_nglyphs(&ri)) {
		ri_get_dimensions(&ri)->x += ri_get_origin(&ri)->x;
		ri_get_dimensions(&ri)->y += ri_get_origin(&ri)->y;
		cv_bbitransform(gc, ri_get_origin(&ri), ri_get_dimensions(&ri),
				user_min, user_max, BB_IDTRANSFORM);
	    } else {
		Point_2D(user_min, 0, 0);
		*user_max = *user_min;
	    }
	}
    } else {
	Point_2D(user_min, 0, 0);
	*user_max = *user_min;
    }
    return ret;
}

int
cs_charpath(gcref, string, length, bool)
    REF         gcref;
    register unsigned char *string;
    register int length;
    register int bool;
{
    register GRAPHICS_CONTEXT gc;
    struct text_modifiers modifiers;

    gc = (GRAPHICS_CONTEXT) (entity_addr(gcref));

    modifiers.c = bool;

    return cv_charpath(gc, string, length, &modifiers);
}
