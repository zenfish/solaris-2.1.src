#ident "@(#)cs_debug.c	24.9 91/07/06 LIBCSCRIPT SMI"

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

#ifdef DEBUG	/* Whole file */

/*
 * cs_debug.c
 *
 * This module defines a number of useful debugging functions.
 *
 * These functions are compiled only if DEBUG is defined.
 *
 * Print_Point:		Print out a Shapes point object.
 * Print_Color:		Print out a Shapes color object.
 *
 * Describe_Glyph:      Describe a Shapes glyph.
 *
 * Describe_Shape:	Describe a Shapes shape object.
 * Describe_Path:	Describe a Shapes path object.
 * Describe_Raster:	Describe a Shapes raster object.
 * Describe_Transform:  Describe a Shapes transform object.
 * Describe_Context:	Describe a Shapes context object.
 *
 * Describe_GC:		Describe a CScript graphics context.
 * Describe_Canvas:	Describe a CScript canvas.
 *
 * Describe_Scene:	Describes all the canvases in a scene.
 */


#include <cscript/cs_context.h>
#include <cscript/cs_canvas.h>
#include <graphics/sh_class.h>	/* Needed to access Shapes object internals. */
#include <graphics/sh_RAS.h>	/* Needed to access Shapes RASTER object. */
#include <graphics/sh_clrlst.h>
#include "cv_common.h" 
#include <malloc.h>

void
initialize_cs_debug()
{
}


void
Print_Coord (c)
  COORD_2D* c;
{
    Printf ("<COORD_2D(%d %d)>", c->x, c->y);
}

/*
 * Print_Point (p)
 *
 *   Print out a Shapes point on stdout.
 */

void
Print_Point (p)
  POINT* p;
{
    switch (Point_Type (p))
    {
	case PT_BIN2D:	Printf ("<PT_BIN2D(%f %f)>",
				floatfr (p->i.x), floatfr (p->i.y));
			break;

	case PT_FLT2D:	Printf ("<PT_FLT2D(%f %f)>", p->f.x, p->f.y);
			break;

	default:	Printf ("<Unknown point type>");
    }
}

/*
 * Print_Color (c)
 *
 *   Print a Shapes color object.
 */

void
Print_Color (c)
  COLOR* c;
{
    float x, y, z;

    switch (Get_Col_Type (c))
    {
      case COL_RGB:
	Get_Col_RGB (c, x, y, z);
	Printf ("<COL_RGB(%f, %f, %f)>", x, y, z);
	break;

      case COL_HSV:
	Get_Col_HSV (c, x, y, z);
	Printf ("<COL_HSV(%f, %f, %f)>", x, y, z);
	break;

      case COL_INDEX:
	Printf ("<COL_INDEX(%d)>", Get_Col_Index (c));
	break;

      default:
	Printf ("<Unknown color type 0x%x>", Get_Col_Type (c));
	break;
    }
}

void
Describe_Cmap(cm)
    CMAP cm;
{
    if (cm)
	Printf("<CMAP 0-%d%s @0x%X>",
	       Get_Cmap(cm, CMAP_SIZE),
	       Get_Cmap(cm, CMAP_INPUT) == COL_INDEX
	   && Get_Cmap(cm, CMAP_OUTPUT) == COL_RGB ? "" : " bogus in/out",
	   cm);
    else
	Printf("<CMAP NULL>");
}

void Describe_Colorlist(colors)
    COLORLIST *colors;
{
    int i;
    unsigned char red, green, blue;
    if (colors) {
	Printf ("length = %d\n", colors->length);
	for (i = 0; i < colors->length; i++) {
	    red = colors->color[i].red;
	    green = colors->color[i].green;
	    blue = colors->color[i].blue;
	    Printf ("%3d: %02X %02X %02X\n", i, red, green, blue);
	}
    }
    else
        Printf ("map = 0\n");
}

static GLYPH
Name_Glyph (g)
  GLYPH g;
{
    if (g != 0)
	Printf ("GLYPH 0x%x", (unsigned) g);
    else
	Printf ("nil");
    return g;
}

void
Describe_Glyph (g, detail)
  GLYPH g;
  int detail;
{
    Printf ("#<");
    if (Name_Glyph (g)) {
	RAS_data_type type = Get_Glyph (g, GLYPH_TYPE);
	int width = Get_Glyph (g, GLYPH_WIDTH);
	int height = Get_Glyph (g, GLYPH_HEIGHT);

	Printf (", %dw x %dh", width, height);

	if (type & RAS_ALIGN_8)
	    Printf (", align=8");
	if (type & RAS_ALIGN_16)
	    Printf (", align=16");
	if (type & RAS_ALIGN_32)
	    Printf (", align=32");

	if (type & RAS_OPT_SPEED)
	    Printf (", opt=speed");
	if (type & RAS_OPT_SPACE)
	    Printf (", opt=space");

	if (type & RAS_DEPTH_1)
	    Printf (", depth=1");
	if (type & RAS_DEPTH_8)
	    Printf (", depth=8");

	Printf (", size=%d, data=0x%x ", Get_Glyph (g, GLYPH_SIZE),
		Get_Glyph (g, GLYPH_DATA));

	if (detail > 0) {
	    unsigned short* bits = (unsigned short*) Get_Glyph (g, GLYPH_DATA);
	    int rows = height;
	    putchar ('\n');
	    while (--rows >= 0) {
		int col;
		int lcol = 0;

		for (col = 0; col < width; col++)
		    if (bits[col >> 4] & ((1 << 15) >> (col & 15))) {
			while (lcol < col)
			    putchar(' '), lcol++;
			putchar('*');
			lcol++;
		    }
		bits += (width + 15) >> 4;
		putchar('\n');
	    }
	}
    }

    Printf (">\n");
}


void
Describe_GlyphRef(ref)
    GLYPH_REF * ref;
{
    Printf ("x=%4d, y=%4d, ", ref->gr_x, ref->gr_y);
    Describe_Glyph(ref->gr_glyph, 0);
}

void
Describe_GlyphRefs(refs, n)
    GLYPH_REF * refs;
    int n;
{
    int min_x, max_x;
    int min_y, max_y;

    if (--n >= 0) {
	min_x = refs->gr_x;
	min_y = refs->gr_y;
	max_x = refs->gr_x + Get_Glyph(refs->gr_glyph, GLYPH_WIDTH) - 1;
	max_y = refs->gr_y + Get_Glyph(refs->gr_glyph, GLYPH_HEIGHT) - 1;
	Describe_GlyphRef(refs);
	refs++;
    }

    while (--n >= 0) {
	if (refs->gr_x < min_x) min_x = refs->gr_x;
	if (refs->gr_y < min_y) min_y = refs->gr_y;
	if ((refs->gr_x + Get_Glyph(refs->gr_glyph, GLYPH_WIDTH) - 1) > max_x)
	    max_x = refs->gr_x + Get_Glyph(refs->gr_glyph, GLYPH_WIDTH) - 1;
	if ((refs->gr_y + Get_Glyph(refs->gr_glyph, GLYPH_HEIGHT) - 1) > max_y)
	    max_y = refs->gr_y + Get_Glyph(refs->gr_glyph, GLYPH_HEIGHT) - 1;
	Describe_GlyphRef(refs);
	refs++;
    }

    Printf("\nmin_x = %4d, min_y = %4d, max_x = %4d, max_y = %4d\n",
	   min_x, min_y, max_x, max_y);
}

static void
Print_Use (object)
  OBJID object;
{
    int refs = Get_Obj (object, OBJ_USE);

    /* Shapes reference counting is a bit different that ours ... */

    if (refs == 0)
	Printf ("permanent");
    else
	Printf ("%d ref%s", refs - 1, (refs - 1) == 1 ? "" : "s");
}


static SHAPE
Name_Shape (shape)
  SHAPE shape;
{
    if (shape != 0)
	Printf ("SHAPE 0x%x", (unsigned) shape);
    else
	Printf ("nil");
    return shape;
}

static PATH
Name_Path (path)
  PATH path;
{
    if (path != 0)
	Printf ("PATH 0x%x", (unsigned) path);
    else
	Printf ("nil");
    return path;
}

static RENDERING_INFO *
Name_Rendering_Info(ri)
  RENDERING_INFO *ri;
{
    if (ri != 0)
	Printf ("RENDERING_INFO 0x%x", (unsigned) ri);
    else
	Printf ("nil");
    return ri;
}

/*
 * Describe_Shape (shape)
 *
 *   Print a description of a Shapes shape on stdout.
 */

void
Describe_Shape (shape)
  SHAPE shape;
{
    int status;

    Printf ("#<");
    if (Name_Shape (shape)) {
	Printf (", ");
	Print_Use ((OBJID) shape);
	Printf (", ");
	
	if (Get_Shape(shape, SHAPE_EMPTY))
	    Printf ("is empty, ");
	if (Get_Shape(shape, SHAPE_RECT))
	    Printf ("is rectangular, ");
	Printf ("\n");
	Print_Shape (shape);
    }
    Printf (">\n");
}


/*
 * Describe_Path (path)
 *
 *   Print a description of a Shapes path on stdout.
 */

void
Describe_Path (path)
  PATH path;
{
    Printf ("#<");
    if (Name_Path (path)) {
	Printf (", ");
	Print_Use ((OBJID) path);
	Printf (", ");
	if (Get_Path(path, PATH_EMPTY))
	    Printf ("is empty, ");
	Printf ("\n");
	Print_Path (path);
    }
    Printf (">\n");
}

static RASTER
Name_Raster (r)
  RASTER r;
{
    if (r != 0)
	Printf ("RASTER 0x%x", (unsigned) r);
    else
	Printf ("nil");
    return r;
}

void
Print_RasterContents (r)
  RASTER r;
{
    int depth = Get_Raster (r, RAS_DEPTH);
    COORD_2D *dim = Get_Raster (r, RAS_DIM);
    int width = floorfr (dim->x);
    int height = floorfr (dim->y);
    unsigned short* bits, *st_bits;
    unsigned char* bytes, *st_bytes;
    int rows;

    switch (depth)
    {
      case 1:
	bits = st_bits = 
	    (unsigned short*) malloc((unsigned)(height * ((width + 15) >> 4) * sizeof (unsigned short)));
	errorif (bits == NULL);
	rows = height;
	Read_Raster (r, bits, RAS_ALIGN_16 | RAS_DEPTH_1);
	putchar ('\n');
	while (--rows >= 0) {
	    int col;
	    int lcol = 0;

	    for (col = 0; col < width; col++)
		if (bits[col >> 4] & ((1 << 15) >> (col & 15))) {
		    while (lcol < col)
			putchar(' '), lcol++;
		    putchar('*');
		    lcol++;
		}
	    bits += (width + 15) >> 4;
	    putchar('\n');
	}
	free ((char *)st_bits);
	break;

      case 8:
	bytes = st_bytes = (unsigned char*) malloc ((unsigned)(height * width));
	errorif (bytes == NULL);	
	Read_Raster (r, bytes, RAS_ALIGN_8 | RAS_DEPTH_8);
	putchar ('\n');
	rows = height;
	while (--rows >= 0) {
	    int col;
	    for (col = 0; col < width; col++)
		Printf ("%2X ", *bytes++);
	    putchar ('\n');
	}
	free ((char *)st_bytes);
	break;

      default:
	Printf ("Print_RasterContents: can't print depth %d rasters.\n");
    }
}

/*
 * Describe_Raster (r, detail)
 *
 *   Print a description of a Shapes raster on stdout.
 */

void
Describe_Raster (r, detail)
  RASTER r;
  int detail;
{
    RASTER (*type)() = Get_Raster (r, RAS_TYPE);
    Printf ("#<");
    if (Name_Raster (r)) {
	Printf (", ");

	Print_Use ((OBJID) r);
	Printf (", ");

	if (type == RAS_MEMORY)
	    Printf ("memory");
	else if (type == RAS_SCREEN)
	    Printf ("screen");
	else if (type == RAS_CHILD)
	    Printf ("child");
	else
	    Printf ("unknown-type");

	Printf (", origin = ");
	Print_Coord (Get_Raster (r, RAS_ORG));
	Printf (",\n  dimensions = ");
	Print_Coord (Get_Raster (r, RAS_DIM));
	Printf (", depth = %d", Get_Raster (r, RAS_DEPTH));

	Printf (">\n  clip shape = #<");
	(void) Name_Shape (Get_Raster (r, RAS_CLIP_AREA));
	Printf (",\n  plane mask = 0x%X\n", Get_Raster(r, RAS_PLANE_ENABLE));
	if (detail > 0)
	    Print_Raster (r);
	if (detail > 1)
	    Print_RasterContents (r);
    }
    Printf (">\n");
}

void
Display_Memory_Raster(raster, ctx, x, y)
    RASTER raster;
    CONTEXT ctx;
    int x, y;
{
    POINT p;
    Set_Context (ctx, CTX_RASTER_PEN, Point_I2D(&p, x, y));
    Display_Raster (raster, ctx, 0);
}

static TRANSFORM
Name_Transform (t)
  TRANSFORM t;
{
    if (t != 0)
	Printf ("TRANSFORM 0x%x", (unsigned) t);
    else
	Printf ("nil");
    return t;
}

/*
 * Describe_Transform (transform)
 *
 *   Print a description of a Shapes transform object on stdout.
 */

void
Describe_Transform(t)
  TRANSFORM t;
{
    Printf("#<");
    if (Name_Transform(t)) {
	unsigned char flags = Get_Transform(t, TRANS_TYPE);

	Printf(", ");
	Print_Use((OBJID) t);

	Printf(", 2D");
	if (flags & TRANS_FLT) Printf(", float");
	if (flags & TRANS_BIN) Printf(", fract");
	if (flags & TRANS_SCALE) Printf(", scaled");
	if (flags & TRANS_ROTATE) Printf(", rotated");
	if (flags & TRANS_TRANSLATE) Printf(", translated");
	if (flags & TRANS_IDENTITY) Printf(", identity");

	Printf("\n");
	Print_Transform(t);
    }
    Printf(">\n");
}

static CONTEXT
Name_Context (ctx)
  CONTEXT ctx;
{
    if (ctx != 0)
	Printf ("CONTEXT 0x%x", (unsigned) ctx);
    else
	Printf ("nil");
    return ctx;
}

/*
 * Describe_Context (gc)
 *
 *   Print a description of a Shapes context on stdout.
 */

void
Describe_Context (ctx)
  CONTEXT ctx;
{
    Printf ("#<");
    if (Name_Context (ctx)) {
	Printf (", ");
	Print_Use ((OBJID) ctx);

	Printf (", raster = #<RASTER 0x%x>",
		(unsigned) Get_Context (ctx, CTX_RASTER));

	Printf (",\n  path = #<");
	(void) Name_Path (Get_Context (ctx, CTX_PATH));
	Printf (">");

	Printf (",\n  clip area = #<");
	(void) Name_Shape (Get_Context (ctx, CTX_CLIP_AREA));
	Printf (">");

	Printf (",\n  color = ");
	Print_Color ((COLOR*) Get_Context (ctx, CTX_COLOR));

	Printf (",\n  back color = ");
	Print_Color ((COLOR*) Get_Context (ctx, CTX_BACK_COLOR));

	Printf (",\n  linesize = %f", (float) Get_Context (ctx, CTX_LINE_SIZE));

	Printf (",\n  transform = #<");
	(void) Name_Transform (Get_Context (ctx, CTX_VIEW_TRANSFORM));
	Printf (">\n");

	Print_Context (ctx);
    }
    Printf (">\n");
}



static GRAPHICS_CONTEXT 
Name_GC (gc)
  GRAPHICS_CONTEXT gc;
{
    if (gc != 0)
	Printf ("GRAPHICS_CONTEXT 0x%x", (unsigned) gc);
    else
	Printf ("nil");
    return gc;
}

/*
 * Describe_GC (gc)
 *
 *   Print a description of a CScript graphics context on stdout.
 */

void
Describe_GC (gc)
  GRAPHICS_CONTEXT gc;
{
    Printf ("#<");
    if (Name_GC (gc)) {
	Printf (", canvas = 0x%x", gc_get_canvas (gc));
	if (gc_get_paintouter (gc))
	    Printf (", paintouter");
	if (gc_get_drawthrough (gc))
	    Printf (", drawthrough");
	Printf (", gsaved = 0x%x\n", gc_get_gsaved (gc));
	if (gc_get_pathisshape(gc)) {
	    Printf ("  path is a shape ");
	    Name_Shape(gc_get_pathshape(gc));
	}
	Printf ("  shapes context = ");
	Describe_Context (gc_get_context (gc));
    }
    Printf (">\n");
}

static RCANVAS
Name_Canvas (cv)
  RCANVAS cv;
{
    if (cv != 0)
	Printf ("RCANVAS 0x%x", (unsigned) cv);
    else
	Printf ("nil");
    return cv;
}

static void
Name_Overlaydata(cv)
    RCANVAS cv;
{
    struct overlayDL *pDL;

    Printf("> overlaydata = ");
    if (canvas_get_overlaydata(cv) == 0)
	Printf("#<nil>\n");
    else {
	pDL = canvas_get_overlaydata(cv);
	while (pDL) {
	    Printf("\t#<");
	    if (pDL->type == DLPATH)
		(void) Name_Path(pDL->pr.path);
	    else
		(void) Name_Rendering_Info(pDL->pr.text);
	    Printf(">\n");
	    pDL = pDL->next;
	}
    }
}


/*
 * Describe_Canvas (cv)
 *
 *   Print a description of a CScript canvas on stdout.
 */

void
Describe_Canvas (cv)
  RCANVAS cv;
{
    RMATRIX *cv_trans;
    int r, c;

    Printf ("#<");
    if (Name_Canvas (cv)) {
	Printf (", %dw x %dh x %dd", canvas_get_width(cv),
		canvas_get_height(cv), canvas_get_depth(cv));
	    if (canvas_get_mapped(cv))
		Printf (", mapped");
	    if (canvas_get_transparent (cv))
		Printf (", transparent");
	    if (canvas_get_retained (cv))
		Printf (", retained");
	    if (canvas_get_overlay (cv))
		Printf (", overlay");

	Printf (",\n");

	Printf ("  position = (%d, %d), screenpos = (%d, %d), refcount = %d,\n",
		canvas_get_x (cv), canvas_get_y (cv),
		canvas_get_screenposx (cv), canvas_get_screenposy (cv),
		cv->refcount);

	Printf ("  parent = #<");
	(void) Name_Canvas (rcanvas_of(canvas_get_parent(cv)));
	Printf (">, topchild = #<");
	(void) Name_Canvas (rcanvas_of(canvas_get_topchild(cv)));
	Printf (">,\n");
	Printf ("  next = #<");
	(void) Name_Canvas (rcanvas_of(canvas_get_nextcanvas(cv)));
	Printf (">, prev = #<");
	(void) Name_Canvas (rcanvas_of(canvas_get_prevcanvas(cv)));
	Printf (">,\n");

	Printf ("  screen part = #<");
	(void) Name_Raster (canvas_get_screenpart(cv));
	Printf (">,  retained part = #<");
	(void) Name_Raster (canvas_get_retainedpart(cv));
	Printf (">,\n");

	Printf ("  default transform = [");

	cv_trans = (RMATRIX *) canvas_get_transform(cv);
	for (r = 0; r <= 2; r++)
	    for (c = 0; c <= 1; c++)
		Printf(" %g", (*cv_trans)[r][c]);

	Printf ("]\n");

	(void) Name_Overlaydata(cv);
    }
    Printf (">\n");
}

static
void describe_canvas (cv, indent)
  RCANVAS cv;
  int indent;
{
    while (indent-- > 0)
	Printf ("  ");

    (void) Name_Canvas (cv);

    Printf (", %dw x %dh x %dd", canvas_get_width(cv),
	    canvas_get_height(cv), canvas_get_depth(cv));

        if (canvas_get_maprequested(cv))
	    Printf (", maprequested");
	if (canvas_get_mapped(cv))
	    Printf (", mapped");
	if (canvas_get_transparent(cv))
	    Printf (", transparent");
	else
	    Printf (", opaque");
	if (canvas_get_retained(cv))
	    Printf (", retained");

    Printf (", %d ref%s\n", cv->refcount, cv->refcount == 1 ? "" : "s");
}


void
Describe_Canvas_Family (canvas, indent)
  RCANVAS canvas;
  int indent;
{
    RCANVAS child;

    if (canvas) {
	describe_canvas (canvas, indent);

	for (child = rcanvas_of(canvas_get_topchild(canvas));
	     child != NULL; child = rcanvas_of(canvas_get_prevcanvas(child)))
	    Describe_Canvas_Family (child, indent + 1);
    }
}

void
Describe_GlobalRoot ()
{
    extern RCANVAS GlobalRoot;
    RCANVAS child;

    for (child = rcanvas_of(canvas_get_topchild(GlobalRoot));
	child != NULL; child = rcanvas_of(canvas_get_prevcanvas(child)))
	    Describe_Canvas_Family (child, 0);
}
#endif /* DEBUG */

