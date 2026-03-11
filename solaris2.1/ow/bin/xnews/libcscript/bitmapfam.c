#ident "@(#)bitmapfam.c	24.12 91/07/06 LIBCSCRIPT SMI"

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
 * bitmap font family operations.
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <sys/types.h>
#include <string.h>

#include <graphics/shapes.h>
#include <graphics/sh_clrlst.h>
#include <cscript/cs_context.h>
#include <cscript/cs_psfont.h>
#include "cv_common.h"

#include <palloc/memaccount.h>
#include <Core/misc.h>		/* misc accounting families */
extern unsigned core_family;

static RASTER scratchraster;

static void
bitmap_initialize_font()
{
}

extern REF glyph_concretefont();
extern void glyph_buildfont();

static void
bitmap_buildchar(font, ci, charindex, dir, px, py, op)
    register FONT font;
    CALC_INFO *ci;
    Unsgn16    charindex;
    char       *dir;
#ifdef NEWSHAPE
    float      px;
    float      py;
#endif
{
    register FONT basefont;
    extern struct sh_glyph EmptyGlyph;

    assert(font);
    basefont = (FONT) entity_addr(font->comment.srcfont);
    if (!basefont) {
	register struct wglyph *g;
	g = &font->glyphs[charindex];
	g->glyph = &EmptyGlyph;
	return;
    }

    {
	extern struct spoint rotated_upper_left;
	extern TRANSFORM cv_ScratchFloatTransform1,
	            cv_ScratchFloatTransform2;
	extern TRANSFORM transcvi;
	register struct wglyph *g;
	RASTER      newr, raso;
	COORD_2D coord;
	static COLORLIST monomap = {2, 255, 255, 255, 0, 0, 0};

	g = &font->glyphs[charindex];
	g->glyph = basefont->glyphs[charindex].glyph;
	if (g->glyph == NULL) {
	    g->glyph = &EmptyGlyph;
	    return;
	}
	(void) Write_3x2_Transform(cv_ScratchFloatTransform1, font->matrix);
	{
	    register float *m;
	    m = (float *) cv_ScratchFloatTransform1->trans_data;
	    m[1] = -m[1];	/* matrix3x2[0][1] == matrix4x4[0][1] */
	    m[5] = -m[5];	/* matrix3x2[1][1] == matrix4x4[1][1] */
	    m[13] = -m[13];	/* matrix3x2[2][1] == matrix4x4[3][1] */
	}
	(void) Write_3x2_Transform(cv_ScratchFloatTransform2, basefont->matrix);
	{
	    register float *m;
	    m = (float *) cv_ScratchFloatTransform2->trans_data;
	    m[1] = -m[1];
	    m[5] = -m[5];
	    m[13] = -m[13];
	}
	if (g->glyph->gl_WIDTH > 0 && g->glyph->gl_HEIGHT > 0) {
	    Set_Raster(scratchraster, RAS_DIM, Coord_2D(&coord,
			g->glyph->gl_WIDTH, g->glyph->gl_HEIGHT));
	} else {
	    Set_Raster(scratchraster, RAS_DIM, Coord_2D(&coord, 0, 0));
	    scratchraster->RAS_LINEBYTES = 0;
	}
	if (g->glyph->gl_TYPE & RAS_ALIGN_16)
	    scratchraster->RAS_LINEBYTES =
		(((Unsgn32) g->glyph->gl_WIDTH + 15) >> 4) << 1;
	Set_Raster(scratchraster, RAS_DATA, g->glyph + 1);
	if( raso = Create_Raster(RAS_TYPE_MEMORY, 0))
	   {
	     Set_Raster(raso, RAS_DEPTH, 1);
	     Set_Raster(raso, RAS_DIM, Coord_2D(&coord, 0, 0));
	   }
	newr = Image_Raster(raso, scratchraster,
			    (CONTEXT) 0, 1,
			    cv_ScratchFloatTransform1,
			    cv_ScratchFloatTransform2,
			    &monomap, &monomap, 0, 0, (RASTER)0,
			    0,0,0,0);
	if (newr) {
	    Pool       *outer_pool;	/* make sure glyph's in font pool */
	    extern FONT *cachetable;	/* 4 externs for FONTSIZE macro */
	    extern Sgn32 cachemark,
	                cachesize,
	                cachetablesize;
	    POINT_F2D point;

	    outer_pool = pset_default_pool(cs_font_pool);
	    g->glyph = Create_Glyph(RAS_OPT_SPEED | RAS_ALIGN_32,
				    newr->RAS_DIM.x, newr->RAS_DIM.y);
	    MA_destroy(sh_shapes_family, 0, Get_Glyph(g->glyph, GLYPH_SIZE));
	    (void) pset_default_pool(outer_pool);

	    Set_Glyph(g->glyph, GLYPH_RASTER, newr);
	    Destroy_Raster(newr);
	    point.t = PT_MOVE_F2D;
	    point.x = g->origin.x,
	    point.y = g->origin.y;
	    Point_Transform(transcvi, &point);
	    g->origin.x = point.x;
	    g->origin.y = point.y;
	    /* 
	     * Add the size of the new glyph to the size of the font 
	     * and do appropriate accounting.  All done in the macro.
	     */
	    FONTSIZE(font, Get_Glyph(g->glyph, GLYPH_SIZE));
	}
    }
}

static void
bitmap_charpath()
{
}

static void
bitmap_bbox()
{
}

struct fontfamily_opsvector bitmap_ops = {
    bitmap_initialize_font,
    glyph_concretefont,
    glyph_buildfont,
    bitmap_buildchar,
    bitmap_charpath,
    bitmap_bbox
};

initialize_bitmapfam()
{
    scratchraster = Create_Raster(RAS_MEMORY, RAS_PRIVATEDATA);
    Set_Raster(scratchraster, RAS_DEPTH, 1);
}

