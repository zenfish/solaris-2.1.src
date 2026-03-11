#ident "@(#)t1fam.c	1.4 92/03/24	LIBTYPE1 SMI"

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
 * Type 1 font family operations.
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>

#define TYPE1

#ifdef TYPE1

#include <sys/types.h>
#include <sys/stat.h>
#include "../libcscript/cv_common.h"
#include "../libcscript/textrend.h"
#include <cscript/cs_psfont.h>
#include <cscript/cs_context.h>
#include <math.h>
#include <string.h>

#undef abs
#undef max
#undef min

#include <folio/cdefs.h>
#include <folio/gdefs.h>
#include <folio/typesclr.h>
#include <folio.private/path.h>
#include <folio.private/arc.h>

#include "t1font.h"

#include <palloc/memaccount.h>
#include <Core/misc.h>		/* misc accouting types */

#include <NeWS/PostScript.h>

extern path_handler *type_path;
extern path_handler t1_Handler;

extern FLOAT type_pixelratio;

extern unsigned core_family;

extern unsigned char ReverseBitsInByte[];

static trans_dTrans trans;

#ifdef NEWSHAPE
#define Real float
#else
#define Real fract
#endif

t1_set_font(family)
    FONTFAMILY family;
{
    t1_SetFont(family->directory);
    return 1;
}

t1_set_matrix(matrix)
    RMATRIX matrix;
{
    trans.a = matrix[0][0];
    trans.b = matrix[0][1];
    trans.c = matrix[1][0];
    trans.d = matrix[1][1];
    trans.dx = 0.0;
    trans.dy = 0.0;
    return 1;
}

t1fontcode(index, font, name)
    unsigned short	index;
    register t1_TYPFont *font;
    struct object	*name;
{
    struct object	*enc;

    if (index < font->encoding.value.subarray.length) {
	*name = corpus_of(getref(&font->encoding))->corpus.array.objects
		[font->encoding.value.subarray.start + index];
    } else {
	*name = new_name_from_str(".notdef");
    }

    return index;
}

static void
t1_initialize_font(f, font)
    register FONT f;
    register t1_TYPFont *font;
{
    struct dpoint ll;
    struct dpoint ur;

    /* f has just been built, we're being given a
     * chance to alter it.  All we need do is set
     * the font bbox.
     */

    ll.x = font->fontbbox[0] * f->matrix[0][0]
	+ font->fontbbox[1] * f->matrix[1][0];
    ll.y = font->fontbbox[0] * f->matrix[0][1]
	+ font->fontbbox[1] * f->matrix[1][1];
    ur.x = font->fontbbox[2] * f->matrix[0][0]
	+ font->fontbbox[3] * f->matrix[1][0];
    ur.y = font->fontbbox[2] * f->matrix[0][1]
	+ font->fontbbox[3] * f->matrix[1][1];

    f->size.x = ceil(ur.x) - floor(ll.x);
    f->size.y = ceil(ur.y) - floor(ll.y);

    /*
     * REMIND: t1_initialize_font doesn't handle rotation
     * or zero matricies properly
     */

    f->origin.x = -floor(ll.x);
    f->origin.y = ceil(ur.y);

    f->ascent.x = fractf(ceil(font->fontbbox[3] * f->matrix[1][0]));
    f->ascent.y = fractf(ceil(font->fontbbox[3] * f->matrix[1][1]));
    f->descent.x = fractf(ceil(font->fontbbox[1] * f->matrix[1][0]));
    f->descent.y = fractf(ceil(font->fontbbox[1] * f->matrix[1][1]));
}

extern REF glyph_concretefont();
extern void glyph_buildfont();

static void
t1_buildchar(font, ci, charindex, dir, px, py, op)
    FONT font;
    CALC_INFO *ci;
    unsigned short charindex;
    char       *dir;
    Real        px,
                py;
    enum ff_buildchar_op op;
{
    extern int		cachelimit;
    extern Sgn32 cachetablesize,/* for FONTSIZE macro */
                cachemark,	/* for FONTSIZE macro */
                cachesize;	/* for FONTSIZE macro */
    extern FONT *cachetable;	/* for FONTSIZE macro */
    extern struct sh_glyph EmptyGlyph;
    struct wglyph *g;
    bbox_iBBox  bbox;
    pair_dXY    pair,
                disp;
    type_memory mem;
    struct lpoint size;
    struct object name;
    int voff;
    path_handler *save_type_path;
#ifdef NEWSPLATE
    extern short IN_RECORDING_MODE;
#endif /* NEWSPLATE */

    save_type_path = type_path;
    type_path = &t1_Handler;
    if (!t1_set_font(font->fam.family)) {
	/* We can't return an error from here, so ignore the details. */
	current_process->error_detail = NULL;
	type_path = save_type_path;
	return;
    }
    t1fontcode(charindex, font->fam.family->directory, &name);
    t1_SetCode(name);

    t1_set_matrix(font->matrix);
    if (!t1_InitTraversal(&trans,type_pixelratio)) {
	type_path = save_type_path;
	return;
    }
    type_GetBBox(&bbox);
    type_GetAdvance(&pair);
    type_GetDisplacement(&disp);

    g = &font->glyphs[charindex];
    if (g->width.x == 0 && g->width.y == 0) {
	g->width.x = fractf(pair.x);
	g->width.y = -fractf(pair.y);
	if (g->width.y != 0 || g->width.x < 0) {
	    font->left_to_right = 0;
	    font->monotonic = 0; /* For safety */
	}
    }

    g->origin.x = irint(-disp.x) - bbox.lox;
    g->origin.y = irint(disp.y) + bbox.hiy;

    /*
     * For the WIDTH_AND_SIZE_ONLY and PAINT ops, build a glyph.
     */

    if (op != BC_WIDTH_ONLY) {
	size.x = bbox.hix - bbox.lox;
	size.y = bbox.hiy - bbox.loy;

	if ((size.x * size.y) / 8 <= cachelimit) {
	    Pool	*outer_pool;	/* make sure glyph in font pool */
	    Uns32	glyphsize;
	    GLYPH	newglyph;
	    int diff, left, top;

	    mem.origin.x = bbox.lox;
	    mem.origin.y = bbox.loy;
	    mem.height = size.y;
	    mem.width = (size.x + 31) & ~31;

	    outer_pool = pset_default_pool(cs_font_pool);
/* if NEWSPLATE, Create_Glyph will add 4 extra bytes to glyph */
/* data area for a unique id */
	    g->glyph = Create_Glyph(RAS_OPT_SPEED | RAS_ALIGN_32,
				    size.x,
				    size.y);
	    (void)pset_default_pool(outer_pool);

#ifdef NEWSPLATE
	    if (IN_RECORDING_MODE) { /* temporary hack */
		uint32      *id_p;

		id_p = (uint32 *) (g->glyph + 1);
		*id_p = (uint32) (&font->glyphs[charindex]);
		mem.bitmap = (uint32 *) (id_p + 1);
	    } else
#endif /* NEWSPLATE */
		mem.bitmap = (uint32 *) (g->glyph + 1);

	    memset((char *) mem.bitmap, 0, (mem.width >> 3) * mem.height);
	    type_MakeBitmap(&mem, FALSE);
#ifdef LITTLEENDIAN
	    {
#define R	ReverseBitsInByte
		unsigned long *p   = (unsigned long *) mem.bitmap;
		int	           cnt = mem.height * (mem.width >> 5);
		while (--cnt >= 0) {
		    unsigned long w = *p;
		    *p = (R[w >> 24])
			| (R[(w >> 16) & 0xFF] << 8)
			| (R[(w >> 8) & 0xFF] << 16)
			| (R[w & 0xFF] << 24);
		    p++;
		}
	    }
#endif

	    outer_pool = pset_default_pool(cs_font_pool);
	    newglyph = (GLYPH)sh_Optimize_Glyph(g->glyph, &left, &top);
	    (void)pset_default_pool(outer_pool);
	    if (newglyph) {
		Destroy_Glyph(g->glyph);
		g->glyph = newglyph;
		g->origin.x -= left;
		g->origin.y -= top;
		size.x = Get_Glyph(newglyph, GLYPH_WIDTH);
		size.y = Get_Glyph(newglyph, GLYPH_HEIGHT);
	    }

	    /*
	     * Add the size of the new glyph to the size of the font
	     * and do appropriate accounting.  All done in the macro.
	     */
	    glyphsize = Get_Glyph(g->glyph, GLYPH_SIZE);
	    MA_destroy(sh_shapes_family, 0, glyphsize);
	    FONTSIZE(font, glyphsize);

	    /* Just in case, adjust the font size and origin if needed. */

	    if ((diff = g->origin.y - font->origin.y) > 0) {
		font->origin.y += diff;
		font->size.y += diff;
	    }
	    if ((diff = (size.y - g->origin.y)
		 - (font->size.y - font->origin.y)) > 0)
		font->size.y += diff;

	    if ((diff = g->origin.x - font->origin.x) > 0) {
		font->origin.x += diff;
		font->size.x += diff;
	    }
	    if ((diff = (size.x - g->origin.x)
		 - (font->size.x - font->origin.x)) > 0)
		font->size.x += diff;

	} else { /* the glyph is too big to cache */

	    this_glyph_size = size;

	    if (op == BC_PAINT) {
		GRAPHICS_CONTEXT gc;
		REF         gcref;
		CONTEXT     ctx;
		void (*chpath) ();

		gc = (GRAPHICS_CONTEXT)(entity_addr(current_process->gontext));
		gcref = cs_create_copy_of_context(gc);
		gc = (GRAPHICS_CONTEXT)(entity_addr(gcref));
		cv_newpath(gc);
		ctx = gc_get_context(gc);
#ifndef NEWSHAPE
		Draw_F2D(ctx, PT_MOVE, floatfr(px), floatfr(py));
#else
		Draw_F2D(ctx, PT_MOVE, px, py);
#endif
		ctx->CTX_PATH->path_mark =
		    ctx->CTX_PATH->path_cur =
			ctx->CTX_PATH->path_penofs =
			    ctx->ctx_buf_ptr - ctx->ctx_buf_top;
		ctx->ctx_buf_ptr->b.t = PATH_END;
		chpath = font->fam.family->m.ops->charpath;
		if (chpath != 0)
		    (*chpath) (gc, font, ci, charindex);
		renderPath(gc, CTX_SHADE_SOLID, CTX_FILL_NONZERO);
		cv_kill_only_context(gc);
	    }
	}
    }
    type_path = save_type_path;
    return;
}



static void
t1_charpath(gc, f, ci, charindex)
    GRAPHICS_CONTEXT	gc;
    FONT	f;
    CALC_INFO *ci;
    unsigned short charindex;
{
    CONTEXT     ctx = gc_get_context(gc);
    POINT_F2D base, origin, pen;
    int		degree = 0;
    pair_dXY    advance;
    pair_dXY    displacement;
    bbox_iBBox  bbox;
    struct object name;
    int voff;
    path_handler *save_type_path;

    save_type_path = type_path;
    type_path = &t1_Handler;
    origin = *(POINT_F2D *) Get_Context(ctx, CTX_PATH_RASTER_PEN);
#ifndef NEWSHAPE
    if (Point_Type(&origin) == PT_BIN2D) {
	float x, y;
	x = floatfr(((POINT_B2D *)&origin)->x);
	y = floatfr(((POINT_B2D *)&origin)->y);
	Point_F2D(&origin, x, y);
    }
#endif /* NEWSHAPE */

    if (!t1_set_font(f->fam.family)) {
	/* We can't return an error from here, so ignore the details. */
	current_process->error_detail = NULL;
	type_path = save_type_path;
	return;
    }
    t1fontcode(charindex, f->fam.family->directory, &name);
    t1_SetCode(name);
    Update_Path(ctx->CTX_PATH, ctx);
    t1_set_matrix(f->matrix);
    if (!t1_InitTraversal(&trans,type_pixelratio)) {
	type_path = save_type_path;
	return;
    }
    type_GetAdvance(&advance);
    type_GetDisplacement(&displacement);
    base = origin;
    base.x += displacement.x;
    base.y -= displacement.y;
    Point_F2D(&pen, -1.0E20, -1.0E20);
    while ((*type_path->NextSubpath) ()) {
	arc_frSegment frarc;

	while ((*type_path->NextArc) (&frarc)) {
	    float	ax, ay, bx, by, cx, cy, dx, dy;
	    float	shift = (1 << type_path->LShift) / 65536.0;

	    switch (frarc.type) {
	    case arc_BEZIERTYPE:
		dx =  frarc.d.x * shift + base.x;
		dy = -frarc.d.y * shift + base.y;
		/* NO BREAK */
	    case arc_CONICTYPE:
		cx =  frarc.c.x * shift + base.x;
		cy = -frarc.c.y * shift + base.y;
		/* NO BREAK */
	    case arc_LINETYPE:
		bx =  frarc.b.x * shift + base.x;
		by = -frarc.b.y * shift + base.y;
		ax =  frarc.a.x * shift + base.x;
		ay = -frarc.a.y * shift + base.y;
		break;
	    }

	    if (ax != pen.x || ay != pen.y) {
		Draw_F2D(ctx, PT_MOVE, ax, ay);
	    }

	    switch (frarc.type) {
	    case arc_LINETYPE:
		Draw_F2D(ctx, PT_LINE, bx, by);
		Point_F2D(&pen, bx, by);
		break;
	    case arc_CONICTYPE:
		if (degree != 3) {
		    degree = 3;
		    Curve(ctx, PATH_CURVE_BEZIER, 3);
		}
		Draw_F2H(ctx, PT_CURVE, bx, by, floatfr(frarc.sh));
		Draw_F2H(ctx, PT_CURVE, cx, cy, 1.0);
		Point_F2D(&pen, cx, cy);
		break;
	    case arc_BEZIERTYPE:
		if (degree != 4) {
		    degree = 4;
		    Curve(ctx, PATH_CURVE_BEZIER, 4);
		}
		Draw_F2D(ctx, PT_CURVE, bx, by);
		Draw_F2D(ctx, PT_CURVE, cx, cy);
		Draw_F2D(ctx, PT_CURVE, dx, dy);
		Point_F2D(&pen, dx, dy);
		break;
	    default:
		assert(0);
	    }
	}
	CloseSubpath(ctx);
    }
    origin.x += advance.x;
    origin.y -= advance.y;
    Draw_F2D(ctx, PT_MOVE, origin.x, origin.y);
    ctx->CTX_PATH->path_mark =
    ctx->CTX_PATH->path_cur =
    ctx->CTX_PATH->path_penofs =
	ctx->ctx_buf_ptr - ctx->ctx_buf_top;
    ctx->ctx_buf_ptr->b.t = PATH_END;
    type_path = save_type_path;
    return;
}

static void
oops()
{
    assert(1);
}

struct fontfamily_opsvector t1_ops = {
    t1_initialize_font,
    glyph_concretefont,
    glyph_buildfont,
    t1_buildchar,
    t1_charpath,
    oops
};

#else				/* ! TYPE1 */

#include <Core/defs.h>

static void
oops()
{
    assert(1);
}

typedef void (*void_fun)();
struct fontfamily_opsvector {
	void_fun	fun1;
	void_fun	fun2;
	void_fun	fun3;
	void_fun	fun4;
	void_fun	fun5;
	void_fun	fun6;
};

cs_t1_get_bbox()
{
    assert(1);
}

struct fontfamily_opsvector t1_ops = {
    oops, oops, oops, oops, oops, oops
};

#endif				/* TYPE1 */

