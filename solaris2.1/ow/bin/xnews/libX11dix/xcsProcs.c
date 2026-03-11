#ident "@(#)xcsProcs.c	24.53 92/10/08 LIBX11DIX SMI"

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
 * xcsProcs.c - cscript equivalents of X drawing functions
 * NOTE:  all these functions assume a clean path coming in to them, and all
 * leave a clean path going out.
 */

/*
 * These two defines are here to fix the bug# 1044475. Circles with diameter 
 * above certain threshold were drawn distorted.  This was because Bresenham's
 * algorithm blew up at such high values.
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include	<stdio.h>
#include	<math.h>
#include	<X11/X.h>
#include	<X11server/X11.h>
#include	<cscript/cscript.h>
#include	<X11server/gcstruct.h>
#include	<X11server/windowstr.h>
#include	<X11server/pixmapstr.h>
#include	<cscript/servermd.h>
#include	<X11server/extnsionst.h>
#include	<X11server/xcsmacros.h>
#include	<graphics/shapes.h>
#include	<X11server/dixutil.h>

/* these two are needed for batch_fillpoly() */
#include	<X11/Xproto.h>
#include	<X11server/dixstruct.h>

#define MAXINX 1024  
#define MAXINY 1024 

static SHAPE ellipse_shape;
static RASTER scratchRast[3];	/* scratch rasters for PutImage */

unsigned char ReverseBitsInByte[256] =
{
    0x00, 0x80, 0x40, 0xc0, 0x20, 0xa0, 0x60, 0xe0, 0x10, 0x90, 0x50, 0xd0,
    0x30, 0xb0, 0x70, 0xf0, 0x08, 0x88, 0x48, 0xc8, 0x28, 0xa8, 0x68, 0xe8,
    0x18, 0x98, 0x58, 0xd8, 0x38, 0xb8, 0x78, 0xf8, 0x04, 0x84, 0x44, 0xc4,
    0x24, 0xa4, 0x64, 0xe4, 0x14, 0x94, 0x54, 0xd4, 0x34, 0xb4, 0x74, 0xf4,
    0x0c, 0x8c, 0x4c, 0xcc, 0x2c, 0xac, 0x6c, 0xec, 0x1c, 0x9c, 0x5c, 0xdc,
    0x3c, 0xbc, 0x7c, 0xfc, 0x02, 0x82, 0x42, 0xc2, 0x22, 0xa2, 0x62, 0xe2,
    0x12, 0x92, 0x52, 0xd2, 0x32, 0xb2, 0x72, 0xf2, 0x0a, 0x8a, 0x4a, 0xca,
    0x2a, 0xaa, 0x6a, 0xea, 0x1a, 0x9a, 0x5a, 0xda, 0x3a, 0xba, 0x7a, 0xfa,
    0x06, 0x86, 0x46, 0xc6, 0x26, 0xa6, 0x66, 0xe6, 0x16, 0x96, 0x56, 0xd6,
    0x36, 0xb6, 0x76, 0xf6, 0x0e, 0x8e, 0x4e, 0xce, 0x2e, 0xae, 0x6e, 0xee,
    0x1e, 0x9e, 0x5e, 0xde, 0x3e, 0xbe, 0x7e, 0xfe, 0x01, 0x81, 0x41, 0xc1,
    0x21, 0xa1, 0x61, 0xe1, 0x11, 0x91, 0x51, 0xd1, 0x31, 0xb1, 0x71, 0xf1,
    0x09, 0x89, 0x49, 0xc9, 0x29, 0xa9, 0x69, 0xe9, 0x19, 0x99, 0x59, 0xd9,
    0x39, 0xb9, 0x79, 0xf9, 0x05, 0x85, 0x45, 0xc5, 0x25, 0xa5, 0x65, 0xe5,
    0x15, 0x95, 0x55, 0xd5, 0x35, 0xb5, 0x75, 0xf5, 0x0d, 0x8d, 0x4d, 0xcd,
    0x2d, 0xad, 0x6d, 0xed, 0x1d, 0x9d, 0x5d, 0xdd, 0x3d, 0xbd, 0x7d, 0xfd,
    0x03, 0x83, 0x43, 0xc3, 0x23, 0xa3, 0x63, 0xe3, 0x13, 0x93, 0x53, 0xd3,
    0x33, 0xb3, 0x73, 0xf3, 0x0b, 0x8b, 0x4b, 0xcb, 0x2b, 0xab, 0x6b, 0xeb,
    0x1b, 0x9b, 0x5b, 0xdb, 0x3b, 0xbb, 0x7b, 0xfb, 0x07, 0x87, 0x47, 0xc7,
    0x27, 0xa7, 0x67, 0xe7, 0x17, 0x97, 0x57, 0xd7, 0x37, 0xb7, 0x77, 0xf7,
    0x0f, 0x8f, 0x4f, 0xcf, 0x2f, 0xaf, 0x6f, 0xef, 0x1f, 0x9f, 0x5f, 0xdf,
    0x3f, 0xbf, 0x7f, 0xff,
};

/* 1: rop depends on destination */
/* 0: rop independent of dest */

static char dest_rops[16] = {
    0, 1, 1, 1,
    1, 1, 1, 1,
    1, 1, 0, 1,
    0, 1, 1, 0
};

#ifndef NEWSHAPE
#define Bin_Point(op,p,X,Y)		\
	p->b.t = op | PT_BIN2D;		\
	p->b.x = fracti((int) X);	\
	(p++)->b.y = fracti((int) Y);
#else
#define Bin_Point(op,p,X,Y)		\
	p->f.t = op | PT_FLT2D;		\
	p->f.x = (int)(X);		\
	(p++)->f.y = (int)(Y);
#undef floorfr
#define floorfr(x) ((int)(x))
#endif  /* NEWSHAPE */


#define LengthRestS(stuff) \
    (((unsigned long)stuff->length << 1)  - (sizeof(*stuff) >> 1))

#define SwapRestS(stuff) \
    SwapShorts((short *)(stuff + 1), LengthRestS(stuff))


/* All the other macros are in dixutil.h to make them sharable */

/*
 * builds shared variables
 */
void
xcs_initgfx()
{
    /* initialize scratch rasters for PutImage */
    scratchRast[0] = Create_Raster(RAS_TYPE_MEMORY, RAS_PRIVATEDATA);
    Set_Raster(scratchRast[0], RAS_DEPTH, 1);

    scratchRast[1] = Create_Raster(RAS_TYPE_MEMORY, RAS_PRIVATEDATA);
    Set_Raster(scratchRast[1], RAS_DEPTH, 8);

    scratchRast[2] = Create_Raster(RAS_TYPE_MEMORY, RAS_PRIVATEDATA);
    Set_Raster(scratchRast[2], RAS_DEPTH, 32);

}

/*
 * draw points
 */
void
xcs_polypoints(drawable, gc, mode, npt, pptInit)
    REF         drawable;	/* references a canvas */
    REF         gc;		/* references an X GC */
    int         mode;		/* Origin or Previous */
    int         npt;		/* number of points */
    DDXPointPtr pptInit;
{
    FAST int    i;
    FAST DDXPointPtr ppt;
    FAST unsigned short bw = 0;
    FAST CONTEXT ctx;
    FAST GRAPHICS_CONTEXT gcont;

    xcs_setdrawable(gc, gcont, ctx, bw, drawable);
    ppt = pptInit;
    if (mode == CoordModePrevious)
	/* CoordModePrevious already has bw in it */
	for (i = 1; i < npt; i++) {
	    ppt[i].x += ppt[i - 1].x;
	    ppt[i].y += ppt[i - 1].y;
	}

    xcs_validate_and_drop(drawable, gcont);

    /* draw to the screen part */
    if (cs_get_screenpart(drawable)) {
	Set_Context(ctx, CTX_RASTER, cs_get_screenpart(drawable));
	Points_Raster(ctx, pptInit, npt, bw, bw);
    }
    /* draw to the retained part */
    if (cs_get_retainedpart(drawable)) {
	Set_Context(ctx, CTX_RASTER, cs_get_retainedpart(drawable));
	Points_Raster(ctx, pptInit, npt, bw, bw);
    }
}

#define VECTOR_ABSLINE 0
#define VECTOR_RELLINE 1
#define VECTOR_ABSSEGS 2

#define xcs_rendervectors(cvref, ctx, ptr, count, linetype, orgx, orgy)	\
    do {								\
	register RASTER screen, retained;				\
	if (cvref.type == xn_canvas_type &&				\
	    (screen = canvas_get_screenpart(rcanvas_of(cvref)))) {	\
	    Set_Context(ctx, CTX_RASTER, screen);			\
	    Display_Vectors(ctx, ptr, count, linetype, orgx, orgy);	\
	}								\
	if ((retained = canvas_get_retainedpart(ocanvas_of(cvref))) &&	\
	      canvas_get_retainedclipnotempty(ocanvas_of(cvref))) {	\
	    Set_Context(ctx, CTX_RASTER, retained);			\
	    Display_Vectors(ctx, ptr, count, linetype, orgx, orgy);	\
	}								\
    } while (0)


/*
 * draw multiple connected lines
 */
void
xcs_polylines(drawable, gcref, mode, nlines, pLine)
    REF         drawable;	/* references a canvas */
    REF         gcref;		/* references an X GC */
    int         mode;		/* Origin or Previous */
    int         nlines;		/* number of points */
    xPoint     *pLine;
{
    FAST unsigned short bw = 0;
    FAST CONTEXT ctx;
    FAST GRAPHICS_CONTEXT gc;
    FAST int linetype = ((mode == CoordModePrevious)
			? VECTOR_RELLINE : VECTOR_ABSLINE);

    xcs_setdrawable(gcref, gc, ctx, bw, drawable);
    xcs_validate_and_drop(drawable, gc);
    xcs_rendervectors(drawable, ctx, pLine, nlines, linetype, bw, bw);
}


/*
 * draw multiple line segments (unattached)
 */
void
xcs_polysegments(drawable, gcref, nsegs, pSeg)
    REF         drawable;	/* references a canvas */
    REF         gcref;		/* references an X GC */
    int         nsegs;		/* number of segments */
    xSegment   *pSeg;
{
    FAST unsigned short bw = 0;
    FAST CONTEXT ctx;
    FAST GRAPHICS_CONTEXT gc;

    xcs_setdrawable(gcref, gc, ctx, bw, drawable);
    xcs_validate_and_drop(drawable, gc);

   /* if these are wide lines with a destination dependant ropcode,
    * then render them the slow way, (one-at-a-time).
    */
    if (Get_Context(ctx, CTX_LINE_SIZE_FRACT) > fracti(1)
	&& dest_rops[Get_Context(ctx, CTX_ROP)]) {
	register RASTER screen, retained;
	int rsegs = nsegs;
        xSegment *qSeg = pSeg;
	if (drawable.type == xn_canvas_type &&
	    (screen = canvas_get_screenpart(rcanvas_of(drawable)))) {
	    Set_Context(ctx, CTX_RASTER, screen);
	    while (--nsegs >= 0) {
		Display_Vectors(ctx, pSeg, 1, VECTOR_ABSSEGS, bw, bw);
		pSeg++;
	    }
	}
	if ((retained = canvas_get_retainedpart(ocanvas_of(drawable))) &&
	      canvas_get_retainedclipnotempty(ocanvas_of(drawable))) {
	    Set_Context(ctx, CTX_RASTER, retained);
	    while (--rsegs >= 0) {
		Display_Vectors(ctx, qSeg, 1, VECTOR_ABSSEGS, bw, bw);
		qSeg++;
	    }
	}
    } else
	xcs_rendervectors(drawable, ctx, pSeg, nsegs, VECTOR_ABSSEGS, bw, bw);
}


/*
 * draw multiple rectangles. fill flag defines if they are Filled or Drawn
 * pRect is a pointer to (short, short, u_short, u_short), ...
 */

void
xcs_polyrectangle(drawable, gc, nrects, pRect, fill)
    REF         drawable;	/* references a canvas */
    REF         gc;		/* references an X GC */
    int         nrects;		/* number of rectangles */
    xRectangle *pRect;
    Bool        fill;
{
    int i, minx, miny;
    xRectangle *qRect;
    unsigned short bw = 0;
    CONTEXT     ctx;
    RASTER      ras1, ras2;
    GRAPHICS_CONTEXT gcont;

    xcs_setdrawable(gc, gcont, ctx, bw, drawable);
    xcs_validate_and_drop(drawable, gcont);
    if (drawable.type == xn_canvas_type) {
    	ras1 = canvas_get_screenpart(rcanvas_of(drawable));
    	ras2 = canvas_get_retainedpart(ocanvas_of(drawable));
    } else {
    	ras1 = canvas_get_retainedpart(ocanvas_of(drawable));
    	ras2 = (RASTER) 0;
    }

    if (fill) {
retained_render:
	Set_Context(ctx, CTX_RASTER, ras1);
	Display_Rectangles(pRect, ctx, SHAPE_RECTLIST, nrects, bw, bw);
	if (ras2) {
	    ras1 = ras2;
	    ras2 = (RASTER) 0;
	    goto retained_render;
	}
    } else {
	PATH_POINT *pptr;
	int linesize, batchsize;
	/*
 	 * if wide and/or dashed, render one rectangle at a time
	 * for minimum memory use
	 */
	linesize = roundfr(Get_Context(ctx, CTX_LINE_SIZE_FRACT));
	if ((linesize > 1) || Get_Context(ctx, CTX_LINE_STYLE))
	    batchsize = 1;
	else
	    batchsize = nrects;
	linesize *= 2;
	    
	xcs_ensurepathspace(ctx, 5 * batchsize);
	ctx->CTX_PATH->path_flags |= PATH_HAS_CLOSE;

	while (nrects > 0) {
	    pptr = ctx->ctx_buf_top;

	    if (batchsize > nrects)
		batchsize = nrects;

	    for (i = batchsize; i > 0; i--) {
    		/* deal with 16-bit overflow */
            	minx = Get_Raster(ras1, RAS_XORG) + bw + pRect->x + linesize;
            	if ((int)(minx + pRect->width) > 32767)
                    pRect->width = 32767 - minx;
		if ((INT16)pRect->width < 0)
		    pRect->width = 32767;
                miny = Get_Raster(ras1, RAS_YORG) + bw + pRect->y + linesize;
                if ((int)(miny + pRect->height) > 32767)
                    pRect->height = 32767 - miny;
		if ((INT16)pRect->height < 0)
		    pRect->height = 32767;
		Bin_Point(PT_MOVE, pptr, pRect->x + bw, pRect->y + bw);
		Bin_Point(PT_LINEREL, pptr, pRect->width, 0);
		Bin_Point(PT_LINEREL, pptr, 0, pRect->height);
		Bin_Point(PT_LINEREL, pptr, -pRect->width, 0);
		(pptr++)->b.t = PATH_CLOSE;
		pRect++;
	    }
	    assert(pptr <= ctx->ctx_buf_end);
	    pptr->b.t = PATH_END;
	    ctx->ctx_buf_ptr = pptr;
	    xcs_renderpath(drawable, ctx, CTX_SHADE_HOLLOW);
	    nrects -= batchsize;
	}
    }
}


/*
 * note diffs from PS to X.
 *
 * X arcs use a bounding rect, instead of a radius & origin. X arcs also use a
 * angle scaled by 64
 *
 * note on translation of angles: the coord sys flip to make X map cleanly to
 * cscript is done when a window is created.  this has a side effect of
 * making angles go weird, so an arc from a1 to a2, needs to go from -a2 to
 * -a1. this mapping seems to work fine.
 *
 * the second angle is the extent of the arc, not the ending arc as is
 * PostScript.  gratuitous difference?
 */

/* REMIND
 *
 * may have problems with overlapping arcs using DST dependent rops
 * see note on xcs_polyrectangle()
 */
void
xcs_polyarc(drawable, gc, narcs, parcs, fill)
    REF         drawable;	/* references a canvas */
    REF         gc;		/* references an X GC */
    int         narcs;		/* number of arcs */
    xArc       *parcs;
    Bool        fill;
{
    FAST int    i;
    CONTEXT     ctx;
    GRAPHICS_CONTEXT gcont;
    RASTER      ras1;
    RASTER      ras2;
    FAST xArc  *parc;
    fract       mat[3][2];
    struct rendering_info ri;
    FAST unsigned short bw = 0;
    Bool use_shape;
    Bool dashing;
    Bool noglyph;

    PATTERN pat = 0;
    float patoff;    

#define CIRCBATCHSIZE 512
    GLYPH_REF   glyph_refs[CIRCBATCHSIZE];


    xcs_setdrawable(gc, gcont, ctx, bw, drawable);
    xcs_validate_and_drop(drawable, gcont);

    dashing = ctx->CTX_LINE_STYLE != CTX_LINE_SOLID;

    noglyph = dashing || (Get_Context(ctx, CTX_LINE_SIZE)) > 0;

    /*
     * If the line width is zero, do this the fastest way, else slow down,
     * and pixelise correctly. Note that this is defeated by a hack
     * in DoChangeGC, that essentially bumps down 1 pixel linewidths to 0
     * pixels.
     */
    use_shape = fill || (!dashing && (Get_Context(ctx, CTX_LINE_SIZE) == 0.0));

    if (use_shape) {
	if (drawable.type == xn_canvas_type) {
	    ras1 = canvas_get_screenpart(rcanvas_of(drawable));
	    ras2 = canvas_get_retainedpart(ocanvas_of(drawable));
	} else {
	    ras1 = canvas_get_retainedpart(ocanvas_of(drawable));
	    ras2 = (RASTER) 0;
	}
    }

    ri.ri_nglyphs = 0;

    parc = parcs;
    for (i = 0; i < narcs; i++) {
	FAST fract  w,
	            h,
	            nx,
	            ny,
	            r,
	            s;
	struct fpoint d;

	if (parc->width == 0) {
	    Draw_I2D(ctx_ref(gc), PT_MOVE, parc->x+bw, parc->y+bw);
/* fails    cs_moveto(gc, (double) (parc->x + bw), (double) (parc->y + bw)); */
	    cs_lineto(gc, (double) ((int)parc->x + (int)bw),
			  (double) ((int)parc->y + (int)bw + (int)parc->height));
	    goto arc_flushdash;
	}
	else if (parc->height == 0) {
	    Draw_I2D(ctx_ref(gc), PT_MOVE, parc->x+bw, parc->y+bw);
/* fails    cs_moveto(gc, (double) (parc->x + bw), (double) (parc->y + bw)); */
	    cs_lineto(gc, (double) ((int)parc->x + (int)bw + (int)parc->width),
			  (double) ((int)parc->y + (int)bw));
	    goto arc_flushdash;
	}
	if (parc->angle2 >= (360 << 6)) {
	    if (!noglyph &&
	    	parc->height == parc->width &&
		(parc->height <= 32 || parc->height == 100)) {

		/* precomputed full circle */
		static FONT f;
		if (f == 0) {
		    static      fmissing;
		    REF         rpf;
		    extern REF  OpenFont();
		    PSFONT      pf;
		    FONTFAMILY	ff;

		    if (fmissing) {
		    	noglyph = 1;
			goto slow_circle;
		    }
		    rpf = OpenFont(7, "Circles");
		    pf = (PSFONT) entity_addr(rpf);
		    if (pf) {
			ff = (FONTFAMILY) entity_addr(pf->family);
			rpf = fontfamily_concretefont(ff, pf,
							(GRAPHICS_CONTEXT) NULL,
							(COMPFONT) NULL);
			f = (FONT) entity_addr(rpf);
		    }
		    if (f == 0) {
			fmissing = 1;
			goto slow_circle;
		    }
		}

		if (ri.ri_nglyphs == 0) {
		    ri.ri_glyph_refs = glyph_refs;
		    ri.ri_optimizations = 0;
		    ri.ri_origin.x = ri.ri_dimensions.x = parc->x + bw;
		    ri.ri_origin.y = ri.ri_dimensions.y = parc->y + bw;
		}
		else if (ri.ri_nglyphs == CIRCBATCHSIZE) {
		    xcs_rendercircs(drawable, ctx, gcont, &ri);
		    ri.ri_nglyphs = 0;
		    ri.ri_origin.x = ri.ri_dimensions.x = parc->x + bw;
		    ri.ri_origin.y = ri.ri_dimensions.y = parc->y + bw;
		}

 		{
		    FAST GLYPH_REF *gr = &glyph_refs[ri.ri_nglyphs++];
		    FAST int    t;
		    gr->gr_x = parc->x + bw;
		    if (gr->gr_x < ri.ri_origin.x)
			ri.ri_origin.x = gr->gr_x;
		    t = gr->gr_x + parc->height;
		    if (t > ri.ri_dimensions.x)
			ri.ri_dimensions.x = t;
		    gr->gr_y = parc->y + bw;
		    if (gr->gr_y < ri.ri_origin.y)
			ri.ri_origin.y = gr->gr_y;
		    t = gr->gr_y + parc->height;
		    if (t > ri.ri_dimensions.y)
			ri.ri_dimensions.y = t;
		    gr->gr_glyph = f->glyphs[parc->height | (fill << 7)].glyph;
		}
	    } else {
	slow_circle:	/* full arc, but not glyphable */
	/*
	 * Test to see if the diameter of the circle is above a certain
	 * threshold. Channel it through another pipeline. 
	 */
	    if (parc->width >= MAXINX || parc->height >= MAXINY)
		goto slowest_circle;

		if (use_shape) {
		    register int ras_x, ras_y;
 		    if ((ellipse_shape == 0) || (ellipse_shape == (SHAPE) 0xffffffff)) {
			if (!(ellipse_shape = Create_Shape(SHAPE_GENERIC, 0))) {
	   		    use_shape = FALSE;
			    goto slower_circle;
			}
		    }
		    Set_Context(ctx, CTX_RASTER, ras1);
		    ras_x = Get_Raster(ras1, RAS_XORG) + bw;
		    ras_y = Get_Raster(ras1, RAS_YORG) + bw;
		    if (fill) {
			ellipse_shape = (SHAPE)(Fellipse_Shape(ellipse_shape,
			    parc->x + ras_x, parc->y + ras_y,
			    parc->width, parc->height));
		    }
		    else {
			ellipse_shape = (SHAPE)(Ellipse_Shape(ellipse_shape,
			    parc->x + ras_x, parc->y + ras_y,
			    parc->width, parc->height));
		    }
 		    if ((ellipse_shape == 0) || (ellipse_shape == (SHAPE) 0xffffffff)) {
	   		use_shape = FALSE;
			goto slower_circle;
		    }
		    Display_Shape(ellipse_shape, ctx, SHAPE_DEVICE);
		    if (ras2) {
			Set_Context(ctx, CTX_RASTER, ras2);
			ras_x = Get_Raster(ras2, RAS_XORG) + bw;
			ras_y = Get_Raster(ras2, RAS_YORG) + bw;
			if (fill) {
			    ellipse_shape = (SHAPE)(Fellipse_Shape(ellipse_shape,
			        parc->x + ras_x, parc->y + ras_y,
			        parc->width, parc->height));
			}
			else {
			    ellipse_shape = (SHAPE)(Ellipse_Shape(ellipse_shape,
				parc->x + ras_x, parc->y + ras_y,
			        parc->width, parc->height));
			}
 		        if ((ellipse_shape == 0) || (ellipse_shape == (SHAPE) 0xffffffff)) {
	   		    use_shape = FALSE;
			    goto slower_circle;
			}
			Display_Shape(ellipse_shape, ctx, SHAPE_DEVICE);
		    }
		} 
		else {
	slower_circle: /* full arc, not even shape-able */
		    cs_full_xellipse(gc, fracti(parc->x + bw),
				 fracti(parc->y + bw), fracti(parc->width),
				 fracti(parc->height));
		    if (fill) {
			xcs_renderpath(drawable, ctx, CTX_SHADE_SOLID);
			Clear_Path(Get_Context(ctx, CTX_PATH), PATH_RESET);
		    }
		    else
			goto arc_flushdash;
		}		/* end not even shape-able */
	    } 			/* end not glyph-able */
	}			/* end full arc */
	else { 			/* less-than-full arc */

	slowest_circle: /* exists for bugid#1044475 */
	    w = fracti(parc->width);
	    h = fracti(parc->height);
	    s = frdiv(w, h);

            fract_overflows = 0;
            nx = vfrdiv((fracti(parc->x + bw) + (w >> 1)), s);
            if (fract_overflows)
            nx = fracti(parc->x + bw) + (w >> 1);
            ny = fracti(parc->y + bw) + (h >> 1);

            r = frdiv((w >> 1), s);
/*
 * This rounding of the radius is necessary to get the right control points for
 * the bezier arc, cause of bugid# 1037565. This cause the ellipse to be drawn 
 * off by one pixel .
 */ 

	    r = frfloor(r) + (fractionalpart(r) ? (fractionalpart(r) > FRHALF ) ? 
			     fracti(1) : 0 : 0 ) ;

/* Convert X11 angle (int<<6) to fract (int<<16) by
 * doing the obvious.
 *
 * The alternative fracti(angle>>6) fails because those 6
 * fractional bits go to the bit-bucket. This loss of
 * precision was the source of bug#1032888.
 */
	    if (parc->angle2 > 0)
		xcs_ellipse(gc, nx, ny, r, s,
			    ((-parc->angle2 + -parc->angle1) << 10),
			    (-parc->angle1 << 10), 1);
 	    else
		xcs_ellipse(gc, nx, ny, r, s,
			    ((-parc->angle2 + -parc->angle1) << 10),
			    (-parc->angle1 << 10), 0);
	    if (fill) {
		/* handle pieslice arc mode */
		if (((GCPtr) entity_addr(gc))->arcMode == ArcPieSlice)
		    cs_lineto(gc, (double) ((int)parc->x + (int)bw) + floatfr((w >> 1)),
				  (double) ((int)parc->y + (int)bw) + floatfr((h >> 1)));
		xcs_renderpath(drawable, ctx, CTX_SHADE_SOLID);
		Clear_Path(Get_Context(ctx, CTX_PATH), PATH_RESET);
	    }
arc_flushdash:
	    if (dashing) {
		xcs_renderpath(drawable, ctx, CTX_SHADE_HOLLOW);
		Clear_Path(Get_Context(ctx, CTX_PATH), PATH_RESET);
	    }
	}
	parc++;
    }				/* end loop thru arcs */
    if (!fill && !dashing)
	xcs_renderpath(drawable, ctx, CTX_SHADE_HOLLOW);

    /* flush any remaining circle glyphs */
    if (ri.ri_nglyphs > 0)
	xcs_rendercircs(drawable, ctx, gcont, &ri);

    return;
}
static
xcs_rendercircs(drawable, ctx, gcont, ri)
	REF drawable;
	CONTEXT ctx;
	GRAPHICS_CONTEXT gcont;
	struct rendering_info *ri;
{
	RASTER      raster;

#ifndef NEWSHAPE
	ri->ri_dimensions.x = fracti(ri->ri_dimensions.x);
	ri->ri_dimensions.y = fracti(ri->ri_dimensions.y);
	ri->ri_origin.x = fracti(ri->ri_origin.x);
	ri->ri_origin.y = fracti(ri->ri_origin.y);
#endif /* NEWSHAPE */
	ri->ri_dimensions.x -= ri->ri_origin.x;
	ri->ri_dimensions.y -= ri->ri_origin.y;
	if (drawable.type != orphan_canvas_type) {
	    cv_validate_clip(rcv_ref(drawable),
			     gcont->drawthrough, gcont->paintouter, 0);
	    if (raster = canvas_get_screenpart(rcv_ref(drawable))) {
		Set_Context(ctx, CTX_RASTER, raster);
		Poly_Glyph(ctx, ri_get_glyph_refs(ri), ri_get_nglyphs(ri),
			   ri_get_origin(ri), ri_get_dimensions(ri),
			   (int) ri_get_optimizations(ri));
	    }
	}
	if ((raster = canvas_get_retainedpart(ocanvas_of(drawable))) &&
		canvas_get_retainedclipnotempty(ocanvas_of(drawable))) {
	    Set_Context(ctx, CTX_RASTER, raster);
	    Poly_Glyph(ctx, ri_get_glyph_refs(ri),
		       ri_get_nglyphs(ri), ri_get_origin(ri),
		       ri_get_dimensions(ri),
		       (int) ri_get_optimizations(ri));
	}
}

/*
 * fill N sided poylgon as described by set of lines
 *
 * ignore 'shape' for now - exists as a server optimizer for handling
 * intersecting, concave & convex cases.  we'll likely never use this
 */
/*
 * this version should only be used by extensions
 */
/* ARGSUSED */
void
xcs_polyfill(drawable, gc, shape, mode, count, ppt)
    REF         drawable;	/* references a canvas */
    REF         gc;		/* references an X GC */
    int         shape,
                mode;
    int         count;		/* number of points */
    DDXPointPtr ppt;
{
    FAST int    i;
    FAST unsigned short bw = 0;
    FAST GRAPHICS_CONTEXT gcont;
    FAST CONTEXT ctx;

    xcs_setdrawable(gc, gcont, ctx, bw, drawable);

    xcs_validate_and_drop(drawable, gcont);

    /* 1 moveto + (count - 1) lineto/rlineto's */
    xcs_ensurepathspace(ctx, count);

    xcs_moveto(ctx, ppt->x + bw, ppt->y + bw);
    ppt++;
    if (mode == CoordModePrevious) {
	for (i = count; --i > 0; ppt++) {
	    /* CoordModePrevious already has bw in it */
	    xcs_rlineto(ctx, ppt->x, ppt->y);
	}
    } else {
	for (i = count; --i > 0; ppt++) {
	    xcs_lineto(ctx, ppt->x + bw, ppt->y + bw);
	}
    }

    xcs_renderpath(drawable, ctx, CTX_SHADE_SOLID);
    return;
}

/*
 * handle filled polygons the fast way.
 * since X doesn't alow them to be batched in the protocol, we fake
 * it here by doing a look-ahead into the input stream.
 *
 * a bit sleazy, but *very* effective
 */

batch_fillpoly(client)
    ClientPtr   client;
{
    REF         drawable;
    REF         gc;
    FAST unsigned short bw = 0;
    GRAPHICS_CONTEXT gcont;
    CONTEXT     ctx;
    int         count;		/* number of points */
    DDXPointPtr ppt;
    int         i;
    int         err = Success;
    int         swapped = client->swapped;
    int         requests_handled = 0;
    xFillPolyReq *r;
    REQUEST(xFillPolyReq);

    if (swapped) {
	char        n;
	swaps(&stuff->length, n);
	swapl(&stuff->drawable, n);
	swapl(&stuff->gc, n);
	SwapRestS(stuff);
    }
    REQUEST_AT_LEAST_SIZE(xFillPolyReq);
    if ((stuff->shape != Complex) && (stuff->shape != Nonconvex) &&
	    (stuff->shape != Convex)) {
	client->errorValue = stuff->shape;
	return BadValue;
    }
    if ((stuff->coordMode != CoordModeOrigin) &&
	    (stuff->coordMode != CoordModePrevious)) {
	client->errorValue = stuff->coordMode;
	return BadValue;
    }
    VALIDATE_DRAWABLE_AND_GC(stuff->drawable, drawable, gc, client);

    count = ((stuff->length << 2) - sizeof(xFillPolyReq)) >> 2;
    ppt = (DDXPointPtr) & stuff[1];

    xcs_setdrawable(gc, gcont, ctx, bw, drawable);

    xcs_validate_and_drop(drawable, gcont);

    /* 1 moveto + (count - 1) lineto/rlineto's */
    xcs_ensurepathspace(ctx, count + 1);

    xcs_moveto(ctx, ppt->x + bw, ppt->y + bw);
    ppt++;
    if (stuff->coordMode == CoordModePrevious) {
	for (i = count; --i > 0; ppt++) {
	    /* CoordModePrevious already has bw in it */
	    xcs_rlineto(ctx, ppt->x, ppt->y);
	}
    } else {
	for (i = count; --i > 0; ppt++) {
	    xcs_lineto(ctx, ppt->x + bw, ppt->y + bw);
	}
    }
    Close(ctx);



    /*
     * See if the next request is of the same type
     */
    FinishThisRequest(client);
    while ((r = (xFillPolyReq *) PendingRequest(client, X_FillPoly))
		&& (r->drawable == stuff->drawable)
		&& (r->gc == stuff->gc)) {

        extern int max_requests;     /* from Xinterp.c */

        /*
         * We don't want one client that spews forth massive numbers
         * of consecutive FillPolygon requests to lock up the server.
         * Give other clients a chance to execute.
         */
        requests_handled++;
        if (requests_handled > max_requests) {
	    if (scheduler_wants_control()) {
		goto exit;
	    } else {
		requests_handled = 0;
	    }
	}

	/*
	 * Tell the look-ahead code that we are really going to try
	 * and handle this request
	 */
	CommitThisRequest(client, r);

	stuff = r;
        client->sequence++;

	if (swapped) {
	    char        n;
	    swaps(&stuff->length, n);
	    swapl(&stuff->drawable, n);
	    swapl(&stuff->gc, n);
	    SwapRestS(stuff);
	}
	REQUEST_AT_LEAST_SIZE(xFillPolyReq);
	if ((stuff->shape != Complex) && (stuff->shape != Nonconvex) &&
		(stuff->shape != Convex)) {
	    client->errorValue = stuff->shape;
	    err = BadValue;
	}
	if ((stuff->coordMode != CoordModeOrigin) &&
		(stuff->coordMode != CoordModePrevious)) {
	    client->errorValue = stuff->coordMode;
	    err = BadValue;
	}
	if (err != Success)
	    goto exit;

	count = ((stuff->length << 2) - sizeof(xFillPolyReq)) >> 2;
	ppt = (DDXPointPtr) & stuff[1];

	Draw_I2D(ctx, PT_MOVE, ppt->x + bw, ppt->y + bw);
	ppt++;
	if (stuff->coordMode == CoordModePrevious) {
	    for (i = count; --i > 0; ppt++) {
		/* CoordModePrevious already has bw in it */
		Draw_I2D(ctx, PT_LINEREL, ppt->x, ppt->y);
	    }
	} else {
	    for (i = count; --i > 0; ppt++) {
		Draw_I2D(ctx, PT_LINE, ppt->x + bw, ppt->y + bw);
	    }
	}
	Close(ctx);

	FinishThisRequest(client);
    }
exit:
    xcs_renderpath(drawable, ctx, CTX_SHADE_SOLID);
    return err;
}

/*
 * PolyText
 */
int
xcs_text(drawable, gc, x, y, n, chars, charbytes)
    REF         drawable;	/* references a canvas */
    REF         gc;		/* references an X GC */
    int         x,
                y,
                n;
    unsigned char *chars;
    int         charbytes;
{
    FAST unsigned short bw = 0;
    GRAPHICS_CONTEXT gcont;
    CONTEXT     ctx;
    POINT_2D   pt;

    xcs_setdrawable(gc, gcont, ctx, bw, drawable);

    Point_I2D(&pt, x + bw, y + bw);
    cv_text_xshow(gcont, chars, n, &pt, charbytes);

    return floorfr(pt.x) - bw;
}

/*
 * ImageText
 */
void
xcs_imagetext(drawable, gc, x, y, n, chars, charbytes)
    REF         drawable;	/* references a canvas */
    REF         gc;		/* references an X GC */
    int         x,
                y,
                n;
    unsigned char *chars;
    int         charbytes;
{
    FAST unsigned short bw = 0;
    GRAPHICS_CONTEXT gcont;
    CONTEXT     ctx;
    POINT_2D   pt;

    xcs_setdrawable(gc, gcont, ctx, bw, drawable);

    Point_I2D(&pt, x + bw, y + bw);
    cv_text_ximageshow(gcont, chars, n, &pt, charbytes);
}

int oktocachedamage = 0;
int firsttimethrudamage = 0;
/*
 * repairs backgrounds and borders of a window
 */
void
xcs_paint(drawable, cv, damage, trustme)
    REF         drawable;
    XNCANVAS	cv;
    SHAPE       damage;
    int		trustme;
{
    REF		par;
    static CONTEXT ctx;
    static RASTER tempRaster;
    unsigned short pbw, bw;
    XNCANVAS	parcv;
    static int  oldbgstate;
    static REF	oldfillcanvas;
    static long oldbackpixel;
    int		dx = 0, dy = 0, bgstate;

    /*
     * punch out instantly for canvases with neither border nor background
     * (such as the X root, currently)
     */
    bw = cv->xwindowstuff->borderWidth;
    bgstate = cv->bgState;

#ifdef SHAPEEXT
    if (bw == 0 && !(cv_optional(cv) && cv_clipshape(cv)) && bgstate == None)
#else
    if (bw == 0 && bgstate == None)
#endif
	return;

    if (ctx == 0) {
	COORD_2D coord;
        tempRaster = Create_Raster(RAS_MEMORY, 0);
	Set_Raster(tempRaster, RAS_DIM, Coord_2D(&coord, 1, 1));
        Set_Raster(tempRaster, RAS_DEPTH, 1);
        ctx = Create_Context(CTX_GENERIC, tempRaster);
    }

    par = drawable;
    parcv = cv;
    pbw = bw;
    if (bgstate == ParentRelative) {
	while (bgstate == ParentRelative) {
	    dx -= cs_xrelpos(par);
	    dy -= cs_yrelpos(par);
	    par = cs_parent(par);
	    bgstate = xcs_backgroundstate(par);
	}
	parcv = ((XNCANVAS) entity_addr(par));
	pbw = parcv->xwindowstuff->borderWidth;
    }

#ifdef SHAPEEXT
    if ((cv_optional(cv) && cv_clipshape(cv)) || cv->innerclip) {
#else
    if (cv->innerclip) {
#endif
	static Static_Obj(outdamage, static struct class_SHAPE);
	static int init;

	if (init == 0) {
	    Static_Shape(&outdamage, SHAPE_GENERIC, 0);
	    init = 1;
	}
	firsttimethrudamage = 1;
	/* get the damage to the border */
	(void)cs_outerpart(damage, drawable, &outdamage);
	if (!Get_Shape(&outdamage, SHAPE_EMPTY)) {
	    canvas_set_validclips(cv, 0);
	    cv_validate_clip(cv, 0, 1, 0);
	    if (cv->borderIsPixel) {	/* use the border pixel */
		COLOR color;
		Set_Context(ctx, CTX_FILL_STYLE, CTX_FILL_SOLID);
		Set_Context(ctx, CTX_COLOR,
		    Color_Index(&color, cv->border.pixel));
	    } else {			/* fill with the border pixmap */
	        POINT p;
		RASTER fillraster = is_ref_zero(cv->border.pixmap) ? 0
		    : canvas_get_retainedpart(ocanvas_of(cv->border.pixmap));
	        Set_Context(ctx, CTX_FILL_ORG, Point_I2D (&p, dx + pbw, dy + pbw));
		Set_Context(ctx, CTX_FILL_STYLE, CTX_FILL_TEXTURED);
		Set_Context(ctx, CTX_FILL_RASTER, fillraster);
	    }
	    Set_Context(ctx, CTX_SHADE, CTX_SHADE_SOLID);
	    Set_Context(ctx, CTX_RASTER, canvas_get_screenpart(cv));
	    Display_Shape(&outdamage, ctx, 0);
	    if (canvas_get_retainedpart(cv) &&
		canvas_get_retainedclipnotempty(cv)) {
		Set_Context(ctx, CTX_RASTER, canvas_get_retainedpart(cv));
		Display_Shape(&outdamage, ctx, 0);
	    }
	    canvas_set_validclips(cv, 0);
	}
    }

    if (bgstate != None) { /* draw background */
        int cacheit;
        cacheit = trustme && !cv->retained && oktocachedamage &&
            !firsttimethrudamage && bgstate == oldbgstate;
        firsttimethrudamage = 0;
        oldbgstate = bgstate;
	/* conditionally simplify damage */
	if (((int)Get_Shape(damage, SHAPE_SIZE) / 12) > MAX_RECTS_TO_SEND
	    && !trustme)
	    BBox_Shape(damage);
	/* use the texture if it's there */
	if (bgstate == BackgroundPixmap) {
	    REF fillcanvas;
	    POINT p;
	    fillcanvas = parcv->background.pixmap;
	    Set_Context(ctx, CTX_FILL_ORG, Point_I2D (&p, dx + pbw, dy + pbw));
	    if (!cacheit || !equal_ref(fillcanvas, oldfillcanvas)) {
		RASTER fillraster = is_ref_zero(fillcanvas)
			? 0 : canvas_get_retainedpart(ocanvas_of(fillcanvas));
	        oldfillcanvas = fillcanvas;
	        cacheit = 0;
	        Set_Context(ctx, CTX_FILL_STYLE, CTX_FILL_TEXTURED);
		Set_Context(ctx, CTX_FILL_RASTER, fillraster);
	    }
	} else {		/* fill with color */
	    COLOR color;
	    long backpixel;
	    backpixel = parcv->background.pixel;
	    if (!cacheit || backpixel != oldbackpixel) {
	        oldbackpixel = backpixel;
	        cacheit = 0;
	        Set_Context(ctx, CTX_FILL_STYLE, CTX_FILL_SOLID);
	        Set_Context(ctx, CTX_COLOR, Color_Index(&color, backpixel));
	    }
	}
	if (!cacheit)
	    Set_Context(ctx, CTX_SHADE, CTX_SHADE_SOLID);
        if (!trustme || cv->retained) {
	    cv_validate_clip(cv, 0, 0, 0);
	    Set_Context(ctx, CTX_RASTER, canvas_get_screenpart(cv));
	    Display_Shape(damage, ctx, 0);
	    if (canvas_get_retainedpart(cv) &&
	        canvas_get_retainedclipnotempty(cv)) {
	        Set_Context(ctx, CTX_RASTER, canvas_get_retainedpart(cv));
		Display_Shape(damage, ctx, 0);
	    }
	} else {
	    static Static_Obj(render, static struct class_SHAPE);
	    static int init;
	    int flag = SHAPE_DEVICE | SHAPE_NOCLIP;
	    /* FIXME: Currently mpg causes this stuff to get translated again */
	    /* if SHAPE_REPEAT flag is left on. Find out why. */

	    Set_Context(ctx, CTX_RASTER, canvas_get_screenpart(cv));
	    if (init == 0) {
		Static_Shape(&render, SHAPE_GENERIC, 0);
		init = 1;
	    }
	    Copy_Shape(damage, &render, 0, 0);
	    if (cv->innerclip) {
	        Translate_Shape(&render, canvas_get_x(cv), canvas_get_y(cv));
	        Intersect_Shape(&render, cv->innerclip, &render);
	        Translate_Shape(&render, -canvas_get_x(cv), -canvas_get_y(cv));
	    }
	    Translate_Shape(&render,
		canvas_get_screenposx(cv), canvas_get_screenposy(cv));
	    Display_Shape(&render, ctx, flag);
	}
    }
    Set_Context(ctx, CTX_RASTER, tempRaster);
}

/*
 * clears a window to its background and optionally sends damage for that
 * area
 */
void
xcs_clear(drawable, x, y, w, h, flag)
    REF         drawable;
    short x, y;
    unsigned short w, h;
    Bool        flag;
{
    static CONTEXT ctx;
    static RASTER tempRaster;
    static Static_Obj(shape, static struct class_SHAPE);
    static Static_Obj(visible, static struct class_SHAPE);
    int bw;
    COLOR       color;
    POINT	p;
    XNCANVAS    cv = ((XNCANVAS) entity_addr(drawable));
    int x1, y1, x2, y2; 

    bw = (int) cv->xwindowstuff->borderWidth;
    if (ctx == 0) {
        COORD_2D coord;
        tempRaster = Create_Raster(RAS_MEMORY, 0);
        Set_Raster(tempRaster, RAS_DIM, Coord_2D(&coord, 1, 1));
        Set_Raster(tempRaster, RAS_DEPTH, 1);
        ctx = Create_Context(CTX_GENERIC, tempRaster);
        Static_Shape(&shape, SHAPE_FIXSIZE, SHAPE_RECT_SIZE);
        Static_Shape(&visible, SHAPE_GENERIC, 0);
    }  
    assert(shape.SHAPE_SIZE == SHAPE_RECT_SIZE);

    if (!x  && !y && !w && !h && flag)
        Bound_Shape(&shape, x, y, canvas_get_width(cv), canvas_get_height(cv));
    else { /* compute everything using ints to avoid overflow */
        x1 = x + bw;
        y1 = y + bw;
        if (w)
    	    x2 = x1 + (int) w;
        else
    	    x2 = x1 + (int) canvas_get_width(cv) - 2*bw - (int) x;
        if (h)
    	    y2 = y1 + (int) h;
        else
	    y2 = y1 + (int) canvas_get_height(cv) - 2*bw - (int) y;

        /* 
         * Clip-by-hand to the window bounds. This ensures that the result will
         * not overflow the SHAPE header. (That beast holds Sgn16, remember ?)
         */

        if (x1 < bw)
    	    x1 = bw;
        if (x2 > ((int) canvas_get_width(cv) - bw))
	    x2 = (int) canvas_get_width(cv) - bw;
        if (y1 < bw)
	    y1 = bw;
        if (y2 > ((int) canvas_get_height(cv) - bw))
	    y2 = (int) canvas_get_height(cv) - bw;

        if (x2 <= x1 || y2 <= y1) 
    	    return;
       
        Bound_Shape(&shape, (short)x1, (short)y1, (short)x2, (short)y2);
    }

    if (cv->mapped)
	cv_overlaysdown();

    if (flag) { /* send exposure events */
        if (!cv->retained && cv->mapped) {
            (void)cv_figure_visible_part(cv, 1, 0, &visible);
            Translate_Shape(&shape, canvas_get_x(cv), canvas_get_y(cv));
            mpg_prep_all(cv, &shape, 1);
            cv_add_damage(cv, &shape, 1, 0);
        } else if (cv->retained) {
            Translate_Shape(&shape, canvas_get_x(cv), canvas_get_y(cv));
            mpg_prep_all(cv, &shape, 1);
            cv_add_damage(cv, &shape, 0, 0);
        }
    } else if (cv->retained || cv->mapped) {
        /* don't send event just paint background */
	REF fillcanvas;
	XNCANVAS parcv;
	RASTER fillraster;
	/* if we're to use the parent's background, chase back to find it */
	parcv = cv;
	while (parcv->bgState == ParentRelative)
	    parcv = xncv_ref(canvas_get_parent(parcv));
	switch (parcv->bgState) {
	case None:
	    break;
	case BackgroundPixel:
	    Set_Context(ctx, CTX_FILL_STYLE, CTX_FILL_SOLID);
	    Set_Context(ctx, CTX_COLOR,
			Color_Index(&color, parcv->background.pixel));
	    goto rendershape;
	case BackgroundPixmap:
	    fillcanvas = parcv->background.pixmap;
	    Set_Context(ctx, CTX_FILL_STYLE, CTX_FILL_TEXTURED);
	    fillraster = (is_ref_zero(fillcanvas)?0:
		canvas_get_retainedpart(ocanvas_of(fillcanvas)));
	    Set_Context(ctx, CTX_FILL_RASTER, fillraster);
	    Set_Context(ctx, CTX_FILL_ORG, Point_I2D(&p, bw, bw));
rendershape:
	    cv_validate_clip(cv, 0, 0, 0);
	    Set_Context(ctx, CTX_SHADE, CTX_SHADE_SOLID);
	    Set_Context(ctx, CTX_RASTER, canvas_get_screenpart(cv));
	    Display_Shape(&shape, ctx, 0);
	    if (canvas_get_retainedpart(cv) &&
		canvas_get_retainedclipnotempty(cv)) {
		Set_Context(ctx, CTX_RASTER, canvas_get_retainedpart(cv));
		Display_Shape(&shape, ctx, 0);
	    }
	    Set_Context(ctx, CTX_RASTER, tempRaster);
	    break;
	}
    }
}


/*
 * this takes a list of rectangles and returns a newly created SHAPE object.
 */
SHAPE
xcs_rectstoshape(rects, num, hint)
    FAST xRectangle *rects;
    int         num;
    int         hint;
{
    FAST SHAPE  shape;
    int xplusW, yplusH;
    switch (num) {
    case 0:
	shape = Create_Shape(SHAPE_FIXSIZE, NULL);
	break;
    case 1:
	/* create an empty shape if the W or H is <= 0 */
	if ( (rects->width <= 0) || (rects->height <= 0))
	{
	   shape = Create_Shape(SHAPE_FIXSIZE, NULL);
	   break;
	}
	shape = Create_Shape(SHAPE_FIXSIZE, SHAPE_RECT_SIZE);
#ifndef NEWSHAPE
	Bound_Shape(shape, rects->x, rects->y,
	    (xplusW = rects->x + rects->width) > 30000 ? 30000 : xplusW,
	    (yplusH = rects->y + rects->height) > 30000 ? 30000 : yplusH);
#else
	Bound_Shape(shape, rects->x, rects->y,
	    rects->x + rects->width, rects->y + rects->height);
#endif /* NEWSHAPE */
	break;
    default:
	shape = Write_Shape(rects, num, hint);
	break;
    }
    return shape;
}

void
xcs_putimage(cv, gc, depth, x, y, w, h, leftPad, format, pImage)
    REF cv;			/* references a canvas */
    REF gc;			/* references an X GC */
    int depth, x, y, w, h, leftPad;
    unsigned int format;
    unsigned char *pImage;
{
    RASTER renderraster;
    POINT_2D point;
    COORD_2D coord;
    CONTEXT cont = cs_current_context(gc);
    RCANVAS rcv = rcv_ref(cv);
    CTX_fill_style oldfill;
    unsigned short bw = 0;
    int wPlusleftPad;
    static Static_Obj(putimage_shape, static struct class_SHAPE);
    static int init;

    if (init == 0) {
        Static_Shape(&putimage_shape, SHAPE_FIXSIZE, SHAPE_RECT_SIZE);
	init = 1;
    }

    if ((!w) || (!h)) { /* Nothing to do */
	return;
    }

    wPlusleftPad = w + leftPad;

    if (format == XYPixmap && depth != 1)  { /* Convert to ZPixmap */
	int bytesPerPixel, scanlinePadBytes;
	int wTotal;
	unsigned char *pTrans, *obp;
	unsigned char bitMask;
	int srcFactor0, srcFactor1, srcFactor2, ht, p, d, nShift;
	int size;

	/*****
	int bitsPerPixel, scanlinePad;
	int i = 0;
	DISPLAYINFO displayinfo;
	displayinfo = cs_displayinfo();
	*****/

	wTotal = PixmapBytePad(wPlusleftPad, 1);

	/* Find out about the PixmapFormat */

	/******** The Long Way to do this ....
	while (displayinfo->formats[i].depth != depth 
	       && i < displayinfo->numPixmapFormats)
	    i++;
	bitsPerPixel = displayinfo->formats[i].bitsPerPixel;
	scanlinePad = displayinfo->formats[i].scanlinePad;
	bytesPerPixel = bitsPerPixel / 8;
	scanlinePad /= 8; /- Now measured in bytes -/
	scanlinePadBytes = ((w+leftPad)%(scanlinePad)?
			    (scanlinePad)-((w+leftPad)%(scanlinePad)):0);

	************/

	/* 
	 * The Short Way to do it .... assumes cv bitsPerPixel is the
	 * same as the Image format. This validation is done at the
	 * procPutImage level.
	 * REMINDMMP: This has got to be done from the PaddingInfo, not
	 * as is. Get bytesPerPixel from the PaddingInfo.
	*/

	bytesPerPixel = cs_depth(cv) / 8;
	scanlinePadBytes = PixmapBytePad(wPlusleftPad,depth) 
			   - (wPlusleftPad * bytesPerPixel);

	/* 
	 * If bitsPerPixel is 4, it complicates matters, 
	 * so it's assumed that none of our fbs will pick
	 * this value. We leave it unimplemented.
	*/

	assert(cs_depth(cv) % 8 == 0);

	obp = pTrans = (unsigned char *) palloc(current_pool, 
			    (size=PixmapBytePad(wPlusleftPad,depth)*h));
	memset(pTrans, 0, size);

	/* Start mangling the bits */
	/* REMINDMMP --- The PutImage Protocol definition does not
	 mention anything about planes not specified in the PlaneMask. 
	 This routine assumes that those planes arrive, zeroed out.
	 Get a clarification on this */

	srcFactor0 = wTotal * h;
        for (ht = 0; ht < h; ht++, obp+= scanlinePadBytes) {
	    srcFactor1 = ht * wTotal;
	    for (p = 0; p < (wPlusleftPad); p++, obp += bytesPerPixel) {
	        bitMask = 1 << (nShift = (7-(p%8)));
	        srcFactor2 = srcFactor1 + p / 8;
		for (d = depth-1; d >= 0; d--) {
		    *(obp+bytesPerPixel-1-(d>>3)) |= 
		    ((int)(pImage[srcFactor0*(depth-1-d)+srcFactor2]&bitMask)
						    >>nShift) << d%8;
		}
	    }
	}

	/* Pretend this is the Image we got */
	pImage = pTrans;
    }


    /* CS setup */

    /* make sure the clip is correct if this is a rooted canvas */
    if (cv.type == xn_canvas_type) {
	cv_validate_clip(rcv, cs_currentpaintthrough(gc), 0, 0);

	/*
	 * pull cursor & overlay if we're writing to mapped screen area
	 */
	if (cs_ismapped(cv)) {
	    cs_overlaysdown();
	}
    }

    /* end CS setup */

    /*
     * REMINDMMP --- here's some hardcoding, since SHAPES supports memory rasters
     * of supported raster depths only. So each time we add a new visual depth,
     * this will have to be verified for correctness.
    */
    assert((depth == 1) || (depth == 4) || (depth == 8) || (depth == 24));

    renderraster = ((depth == 1) ? scratchRast[0]: 
				   ((depth == 4) ? scratchRast[1]:
				   		   ((depth == 8) ? scratchRast[1]:
				   				   scratchRast[2])));

    /* set the raster size */
    Set_Raster(renderraster, RAS_DIM, Coord_2D(&coord, wPlusleftPad, h));

    /* tell the raster where the bits are */
    Set_Raster(renderraster, RAS_DATA, pImage);

    /*
     * 1 to 1 is special case where we need to set the fill style to
     * OpaqueStipple in order to get the proper pixel mapping
     */
    if ((format == XYBitmap) && cs_depth(cv) == 1) {
	oldfill = cs_currentfillstyle(gc);
	cs_setfillstyle(gc, CTX_FILL_OPAQUE_STIPPLED);
    }
    /*
     * make a clip shape the size of the image.  this intersected with the
     * innerclip will give us the proper part of the image to actually rop in.
     * note that its inset by the leftPad in case the user wants to ignore a
     * part of the data.
     */
    /*
     * position the dest correctly (taking leftPad & dest window border into
     * acct)
     */
    /*
     * drawable windows have to have their innerclip and GC clip's taken into
     * account.  the area to draw in must be clipped by the innerclip, and the
     * GC clip must be translated correctly.
     */
    if (xcs_type(cv) == DRAWABLE_WINDOW) {
	GCPtr       gctmp = (GCPtr) entity_addr(gc);

	bw = xcs_borderwidth(cv);
	/* translate in the GC clip */
	if (bw != gctmp->lastBorderWidth) {
	    cs_translateclip(gc,
			     (int) (bw - gctmp->lastBorderWidth),
			     (int) (bw - gctmp->lastBorderWidth));
	    gctmp->lastBorderWidth = bw;
	}
    }
    /*
     * all args have to be incremented by the border width because the
     * innerclip will be offset that amount
     */

    Bound_Shape(&putimage_shape, leftPad + bw, bw,
    	leftPad + bw + w, bw + h);
    Set_Context(cont, CTX_RASTER_PEN,
		Point_I2D(&point, (x - leftPad + bw), (y + bw)));

    /* clip out the crap that would overflow the border */
    if (bw) {
	Translate_Shape(&putimage_shape,
			canvas_get_x(rcv), canvas_get_y(rcv));
	Intersect_Shape(&putimage_shape, canvas_get_innerclip(rcv),
			&putimage_shape);
	Translate_Shape(&putimage_shape,
			-canvas_get_x(rcv), -canvas_get_y(rcv));
	/* get the shape in the same coord space as everything else */
	Translate_Shape(&putimage_shape, -bw, -bw);
    }
    /* do screen part */
    if (cs_get_screenpart(cv)) {
	Set_Context(cont, CTX_RASTER, cs_get_screenpart(cv));
	Display_Raster(renderraster, cont, &putimage_shape);
    }
    /* do retained part */
    if (cs_get_retainedpart(cv)) {
	Set_Context(cont, CTX_RASTER, cs_get_retainedpart(cv));
	Display_Raster(renderraster, cont, &putimage_shape);
    }
    /* restore fill style */
    if ((format == XYBitmap) && cs_depth(cv) == 1) {
	cs_setfillstyle(gc, oldfill);
    }
    if (format == XYPixmap && depth != 1) { /* clean up */
	pfree(pImage);
    }
}

void
xcs_getXYimage(cv, sx, sy, w, h, planeMask, pdstLine)
    REF cv;			/* references a canvas */
    int sx, sy, w, h;
    unsigned long planeMask;
    pointer pdstLine;
{
    REF Fakecv;
    REF pGC;
    GRAPHICS_CONTEXT gcont;
    CONTEXT ctx;
    unsigned char *pData;
    long size;

	int bytesPerPixel, scanlinePadBytes;
	int wTotal;
	unsigned char *ibp, *obp;
	unsigned char bitMask;
	int x, y, d, nShift;
	unsigned long plane;
	int depth;
	int ibpOffset;

        Fakecv = cs_create_orphan_canvas(cs_depth(cv), cs_visual_depth(cv),
				         w, h, cs_screeninfo(cv));
        pGC = GetScratchGC(cs_visual_depth(Fakecv), cs_screeninfo(Fakecv));
        /*
         * cs_xcopyarea does not handle the case where the
         * src drawable is retained *and* is obscured by an inferior, *and*
         * subwindowMode is IncludeInferiors. In this case, the
         * correct behavior would be to get the bits from the screen
         * for the part of the image that's obscured by the inferior,
         * and get the part of the image that's obscured by a noninferior
         * from the backing-store. Since this is not implemented, the
         * following if statement will effectively cause GetImage to  
         * ClipByChildren in case the drawable is a window with BackingStore
         * turned on.
        */
        if (!canvas_get_retainedpart(ocanvas_of(cv)))
            cs_paintthrough(pGC);	/* Have to be able to get inferiors */
        cs_paintouter(pGC);		/* Get borders */
        xcs_setdrawableonly(pGC, gcont, ctx, cv);
        if (xcs_type(cv) == DRAWABLE_WINDOW)
	    cv_validate_clip(rcanvas_of(cv), gcont->drawthrough, 
			     gcont->paintouter, 0);
    
        (void) cs_xcopyarea(pGC, Fakecv, 0, 0, sx, sy,
	    (int) (sx + w), (int) (sy + h), 0);
    
        /* Note that this only works for some Depths & scanlinePads */
        /* This will work for all Sun fbs known by 09/18/90. Future 
           fbs may have to REVISIT this code */
    
        /* REMINDMMP Does cs_read_from_canvas return 0s for masked out 
         planes ? it had better, we assume it does ! */
         /* Portability alert --- The depth below defaults to 8 for anything
          unknown !!!! Careful, now. Also, The scanlinePad is always 
          assumed to be RAS_ALIGN_32, whereas it should get the visual's
          scanlinePad, and set it accordingly ! */

	if (cs_depth(Fakecv) == 1) {
            cs_read_from_canvas(Fakecv, (RAS_DEPTH_1 | RAS_ALIGN_32), 
				pdstLine, planeMask);
            decref(Fakecv);
            FreeScratchGC(pGC);
	    return;
	}
	size = PixmapBytePad(w, cs_visual_depth(cv)) * h;
	pData = (unsigned char *) palloc(X_tmp_pool, size);;
        cs_read_from_canvas(Fakecv,
	    ((cs_depth(Fakecv) == 32) ? RAS_DEPTH_32 : RAS_DEPTH_8) 
	     | RAS_ALIGN_32, pData, planeMask);

	/* Now, bit mangle, translating stuff from pData into pdstLine */
	depth = cs_visual_depth(cv);
	plane = ((Mask)1) << (depth - 1);
	obp = (unsigned char *)pdstLine;
	wTotal = PixmapBytePad(w, 1);
	bytesPerPixel = cs_depth(cv) /8;
	scanlinePadBytes = PixmapBytePad(w, depth) - (w * bytesPerPixel);
	for (d = depth-1; plane; d--, plane >>= 1) {
	    if (planeMask & plane) {
		bitMask = 1 << (nShift = d%8);
		ibp = (unsigned char *)pData;
		ibpOffset = bytesPerPixel - 1 - (d>>3);
		for (y = 0; y < h; y++) {
		    for (x = 0; x < w; x++, ibp += bytesPerPixel) {
		        *(obp+(x>>3)) |= ((int)(*(ibp+ibpOffset)&bitMask)
			 >>nShift)<<(7-x%8);
		    }
		    obp += wTotal;
		    ibp += scanlinePadBytes;
		}
	    }
	}
    
        decref(Fakecv);
        FreeScratchGC(pGC);
	pfree(pData);

}

#include <X11/Xproto.h>		/* for request opcodes */

/*
 * (No)GraphicsExposure events are actually created in Xevent.c
 */
void
xcs_copyarea(src, dst, gc, srcx, srcy, w, h, dstx, dsty)
    REF         src,
                dst;		/* reference canvases */
    REF         gc;		/* references an X GC */
    int         srcx,
                srcy,
                w,
                h,
                dstx,
                dsty;
{
    FAST int    rc,
                i;
    extern void enqueue_gfxexpose(),
                enqueue_gfxNoexpose();
    extern SHAPE cs_getgraphicsdamagearea();
    FAST unsigned short bw = 0;
    FAST unsigned short dstbw = 0;
    XNCANVAS    dstcv = ((XNCANVAS) entity_addr(dst));
    int x1, y1, x2, y2; 

    /* 
     * Clip the copyarea requested rectangle against the window
     * bounds of the destination, to avoid signed 16 overflows
     * later on in the request.
    */

    if (xcs_type(dst) == DRAWABLE_WINDOW)
        dstbw = xcs_borderwidth(dst);
    x1 = dstx;
    y1 = dsty;
    x2 = x1 + w;
    y2 = y1 + h;

    if (x1 < 0)
	x1 = 0;
    if (y1 < 0)
	y1 = 0;
    if (x2 > (int)canvas_get_width(dstcv) - (int)(2 * dstbw))
	x2 = (int)canvas_get_width(dstcv) - (int)(2 * dstbw);
    if (y2 > (int)canvas_get_height(dstcv) - (int)(2 * dstbw))
	y2 = (int)canvas_get_height(dstcv) - (int)(2 * dstbw);

    w = x2 - x1;
    h = y2 - y1;

    if (w < 0)
	w = 0;
    if (h < 0)
	h = 0;

    srcx += (x1 - dstx);
    srcy += (y1 - dsty);
    dstx = x1;
    dsty = y1;

    xcs_setcanvas(gc, src);
    srcx += bw;
    srcy += bw;

    if (equal_ref(src, dst)) {
	dstx += bw;
	dsty += bw;
	/* performance booster, if copying is in the same canvas */
	if (w && h)
	    rc = cs_xshiftarea(gc, dstx - srcx, dsty - srcy,
			   srcx, srcy, srcx + w, srcy + h);
	else
	    rc = 0;
    } else {
	dstx += dstbw;
	dsty += dstbw;
	/* copyarea returns whether damage occured */
	if (w && h)
	    rc = cs_xcopyarea(gc, dst, dstx, dsty,
			  srcx, srcy, srcx + w, srcy + h, 0);
	else
	    rc = 0;
    }

    /* if we care about gfx exposures, put an event out */
    if (((GCPtr) entity_addr(gc))->graphicsExposures) {
	if (rc) {
	    /* create & enqueue a gfxExpose event */
	    enqueue_gfxexpose(dst, X_CopyArea, rc);
	} else {
	    /* create & enqueue a NogfxExpose event */
	    enqueue_gfxNoexpose(dst, X_CopyArea);
	}
    } else			/* clear out the damage if we don't want it */
	for (i = 0; i < rc; i++)
	    cs_cleargraphicsdamagearea(dst);
    return;
}

void
xcs_copyplane(src, dst, gc, srcx, srcy, w, h, dstx, dsty, plane)
    REF         src,
                dst;		/* reference canvases */
    REF         gc;		/* references an X GC */
    int         srcx,
                srcy,
                w,
                h,
                dstx,
                dsty,
                plane;
{
    FAST int    rc,
                i;
    extern void enqueue_gfxexpose(),
                enqueue_gfxNoexpose();
    CTX_fill_style oldfill;
    FAST unsigned short bw = 0;
    FAST unsigned short destbw = 0;


    /*
     * special case copying to myself with intersecting planes so we don't
     * mess up the bits. Shapes doesn't deal well with copyplane when the dst
     * is the src and the plane is being copied onto itself. if its one bit
     * deep, we'll just do a copyarea anyways
     */
    if (equal_ref(src, dst) && (cs_depth(dst) > 1) && (plane)) {
	REF         temp;
	int keep_rop;
	unsigned long keep_mask;

	/* make an intermediate canvas */
	temp = cs_create_orphan_canvas(cs_depth(dst), cs_visual_depth(dst),
				       cs_width(dst), cs_height(dst), 
				       cs_screeninfo(dst));

	/*
	 * copy the bits into the intermediate, in order to get proper
	 * expansions
	 */
	xcs_setcanvas(gc, src);

	srcx += bw;
	srcy += bw;

	keep_mask = cs_currentplanemask(gc);
	keep_rop = cs_currentrasteropcode(gc);

	if (w && h) {
	    cs_setplanemask(gc, 0xffffffff);
	    cs_setrasteropcode(gc, CTX_ROP_DRAW);
	    cs_xcopyarea(gc, temp, dstx, dsty, srcx, srcy,
		     srcx + w, srcy + h, 0);
		    }
	 cs_setrasteropcode(gc, keep_rop);
	 cs_setplanemask(gc, keep_mask);

	/* now copy the result back to where it really wanted to go */
	xcs_setcanvas(gc, temp);
	/* the temp can't have a border anyways, so no worries */
	if (w && h)
	    rc = cs_xcopyarea(gc, dst, dstx, dsty, dstx, dsty, dstx + w, dsty + h, plane);
	else
	    rc = 0;

	decref(temp);
    } else {
	xcs_setcanvas(gc, src);
	srcx += bw;
	srcy += bw;
	if (xcs_type(dst) == DRAWABLE_WINDOW)
	    destbw = xcs_borderwidth(dst);
	dstx += destbw;
	dsty += destbw;

	/*
	 * 1 to 1 is special case where we need to set the fill style to
	 * OpaqueStipple in order to get the proper pixel mapping
	 */
	/* barf!  there *has* to be a better way to deal with this.. */
	/*
	 * but if we try this on a color screen doing mono rops, we get shit,
	 * so we have to be sure its a real mono screen...
	 */
	if ((cs_screeninfo(dst)->rootDepth) == 1 && cs_depth(dst) == 1 &&
		cs_depth(src) == 1) {
	    oldfill = cs_currentfillstyle(gc);
	    cs_setfillstyle(gc, CTX_FILL_OPAQUE_STIPPLED);
	}
	/*
	 * special case 1 -> N bit copies, so Shapes does less work down below
	 */
	if (cs_depth(src) == 1)
	    if (w && h)
	        rc = cs_xcopyarea(gc, dst, dstx, dsty,
			      srcx, srcy, srcx + w, srcy + h, 0);
	    else
		rc = 0;
	else /* N -> N copies done here  >mag< */
	    if (w && h) {
	          rc = cs_xcopyarea(gc, dst, dstx, dsty,
			      srcx, srcy, srcx + w, srcy + h, plane);
            } 
	    else /* problem with width or height */
		rc = 0;
	/* restore fill style */
	if (cs_screeninfo(dst)->rootDepth == 1 && cs_depth(dst) == 1 &&
		cs_depth(src) == 1) {
	    cs_setfillstyle(gc, oldfill);
	}
    }

    /* if we care about gfx exposures, put an event out */
    if (((GCPtr) entity_addr(gc))->graphicsExposures) {
	if (rc) {
	    /* create & enqueue a gfxExpose event */
	    enqueue_gfxexpose(dst, X_CopyPlane, rc);
	} else {
	    /* create & enqueue a NogfxExpose event */
	    enqueue_gfxNoexpose(dst, X_CopyPlane);
	}
    } else			/* clear out the damage if we don't want it */
	for (i = 0; i < rc; i++)
	    cs_cleargraphicsdamagearea(dst);

}
