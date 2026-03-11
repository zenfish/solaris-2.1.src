/*
 * @(#)cs_common.h 24.8 91/06/25 CSCRIPT SMI
 */

/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

/*
 * cs_common.h - common public definitions used everywhere in CScript.
 */

#ifndef _cs_common_h_
#define _cs_common_h_

#include <Core/core.h>

#ifndef _SHAPES
#include <graphics/shapes.h>		/* includes fract info */
#endif

#define cfloorfr(x) lfloorfr(x)

#define	isfractable(d)	((d) >= -32768.0 && (d) <= 32767.999984741210937)
#define	usefracts(x, y)	(isfractable(x) && isfractable(y))

struct fpoint {			/* A point in subpixel coordinates */
    fract	x, y;
};

struct spoint {			/* A point, rounded to pixel coordinates */
    short	x, y;
};

struct lpoint {			/* A point, rounded to 32-bit coordinates */
    Sgn32	x, y;
};

struct rpoint {			/* A real point */
    float     x, y;
};

struct dpoint {
    double    x, y;		/* A double point */
};

struct dpoint2h {               /* arc ctl points */
    double       x;
    double       y;
    double       w;
};

typedef unsigned int FLAG;	/* A boolean value used as a bitfield */
				/* in a structure. */

/* some proc decls */
void cs_currentdashpattern();
double cs_currentdashoffset();
void cs_setdashpattern();
void cs_setdashoffset();
void cs_destroy_rooted_canvas();

/* 
 * The following are functions converted to macros. They are listed
 * here by files which the corresponding functions used to part of.
 */

	/* clip.c */

#ifndef NEWS_ONLY
extern void cs_initouterclip();
extern void cs_translateclip();
#endif

extern void cv_clip_with_rule();
#define cs_clip(gc)							\
	(cv_clip_with_rule(gc_ref(gc), CTX_FILL_NONZERO))
#define cs_eoclip(gc)							\
	(cv_clip_with_rule(gc_ref(gc), CTX_FILL_EVENODD))

extern void cv_clipcanvas_with_rule();
#define cs_clipcanvas(gc)						\
	(cv_clipcanvas_with_rule(gc_ref(gc), CTX_FILL_NONZERO))
#define cs_eoclipcanvas(gc)						\
	(cv_clipcanvas_with_rule(gc_ref(gc), CTX_FILL_EVENODD))

	/* color.c */

void cv_setrgb8color();
void cs_uninstall_cmap();
#define cs_currentfgpixel(gc)						\
	((long)gc_get_fgpixel(gc_ref(gc)))
#define cs_currentbgpixel(gc)						\
	((long)gc_get_bgpixel(gc_ref(gc)))
#define cs_setcolor(gc, color)						\
	Set_Context(ctx_ref(gc), CTX_COLOR, &color);

	/* context.c */

#ifndef NEWS_ONLY
extern void cs_paintouter();
#endif

#define cs_setlinewidth(gc, width)					\
	Set_Context(ctx_ref(gc), CTX_LINE_SIZE, width)
#define cs_currentlinewidth(gc)						\
	(Get_Context(ctx_ref(gc), CTX_LINE_SIZE))

#define cs_setlinecap(gc, cap)						\
	(Set_Context(ctx_ref(gc), CTX_LINE_CAP, (CTX_line_cap) cap))
#define cs_currentlinecap(gc)						\
	((enum cs_linecap)Get_Context(ctx_ref(gc), CTX_LINE_CAP))
#define cs_setlinejoin(gc, join)					\
	(Set_Context(ctx_ref(gc), CTX_LINE_JOIN, (CTX_line_join) join))
#define cs_currentlinejoin(gc)						\
	((enum cs_linejoin)Get_Context(ctx_ref(gc), CTX_LINE_JOIN))

#define cs_emptypath(gc)						\
	(cv_emptypath(gc_ref(gc)))
#define cv_emptypath(gc)						\
	(gc_get_pathisshape(gc)						\
	    ? Get_Shape(gc_get_pathshape(gc), SHAPE_EMPTY)		\
	    : Get_Context(gc_get_context(gc), CTX_EMPTY))

extern void cv_convert_pathshape_to_geometry();
#define cs_convert_pathshape_to_geometry(gcref)				\
	cv_convert_pathshape_to_geometry(gc_ref(gcref))

extern void cv_setpath();
#define cs_setpath(gc, shape)						\
	cv_setpath(gc_ref(gc), shape)

#define cs_translate_shape(shape, x, y)					\
	cv_translate_shape((shape), (x), (y))
#define cv_translate_shape(shape, x, y)					\
	Translate_Shape((shape), (x), (y))

#define cs_currentpaintthrough(gc)					\
	((gc_ref(gc))->drawthrough)

#define cs_setfillrule(gc, rule)					\
	(cv_setfillrule(gc_ref(gc), (rule)))
#define cv_setfillrule(gc, rule)					\
	(Set_Context(gc_get_context(gc), CTX_AREA_STYLE, (rule)))

#define cs_currentfillrule(gc)						\
	((CTX_area_style)Get_Context(ctx_ref(gc), CTX_AREA_STYLE))
#define cs_setrasteropcode(gc, code)					\
	(Set_Context(ctx_ref(gc), CTX_ROP, (CTX_rop) code))
#define cs_currentrasteropcode(gc)					\
	((CTX_rop)Get_Context(ctx_ref(gc), CTX_ROP))

#define cs_hascurrentpoint(gcref)					\
	cv_hascurrentpoint(gc_ref(gcref))
#define cs_nocurrentpoint(gcref)					\
	cv_nocurrentpoint(gc_ref(gcref))
#define cv_hascurrentpoint(gc)						\
	(!cv_nocurrentpoint(gc))
#define cv_nocurrentpoint(gc)						\
	cv_emptypath(gc)

#define cs_setlinestyle(gc, line_style) \
	(Set_Context(ctx_ref(gc), CTX_LINE_STYLE, (CTX_line_style) line_style))
#define cs_currentlinestyle(gc)						\
	((CTX_line_style)Get_Context(ctx_ref(gc), CTX_LINE_STYLE))

extern void cv_setflat();
#define cs_setflat(gc, flatness)					\
	cv_setflat(gc_ref(gc), fractf(flatness))

#define cs_currentflat(gc)						\
	floatfr(cv_currentflat(gc_ref(gc)))

#define cs_setmiterlimit(gc, limit)					\
	Set_Context(ctx_ref(gc), CTX_MITER_LIMIT, limit)
#define cs_currentmiterlimit(gc)					\
	(Get_Context(ctx_ref(gc), CTX_MITER_LIMIT))

#define cs_setliteralpixels(gc, val)					\
	(gc_set_literalpixels(gc_ref(gc), val))

	/* copyarea.c */

extern int cv_shiftareawithrule();
#define cs_shiftarea(gc, dx, dy)					\
	(cv_shiftareawithrule(gc_ref(gc), dx, dy, CTX_FILL_NONZERO))
#define cs_eoshiftarea(gc, dx, dy)					\
	(cv_shiftareawithrule(gc_ref(gc), dx, dy, CTX_FILL_EVENODD))

	/* cs_overlay.c */

#define cs_isoverlay(cv)						\
	(canvas_get_overlay(rcv_ref(cv)))

	/* gsave.c */

#define cs_grestoreable(gc)						\
	(gc_get_gsaved(gc_ref(gc)))

	/* scene.c */

extern void cv_map();
#define cs_map(cv, savebits) {						\
	canvas_set_maprequested(rcv_ref(cv), 1);			\
	cv_map(rcv_ref(cv), savebits);					\
}
extern void cv_unmap();
#define cs_unmap(cv, savebits) {					\
	cv_unmap(rcv_ref(cv), savebits, 1, 0, 0);			\
	canvas_set_maprequested(rcv_ref(cv), 0);			\
}

#define cs_hasdamagearea(cv)						\
	((rcv_ref(cv))->damage)

#define cs_hasgraphicsdamagearea(cv)					\
	((ocv_ref(cv))->graphicsDamage)

#define cs_cleardamagearea(cv) {					\
	assert((rcv_ref(cv))->damage);					\
	Destroy_Shape((rcv_ref(cv))->damage);				\
	(rcv_ref(cv))->damage = (SHAPE) 0;				\
}

	/* sceneutils.c */

#ifndef NEWS_ONLY
extern void cs_xsetcanvas();
extern void cs_extendvisibledamage();
#endif
extern void cv_setcanvasshapewithrule();
#define cs_setcanvasshape(gc, cv, shape, delta)				\
	(cv_setcanvasshapewithrule(gc_ref(gc), rcv_ref(cv),		\
		CTX_FILL_NONZERO, shape, delta))
#define cs_eosetcanvasshape(gc, cv, shape, delta)			\
	(cv_setcanvasshapewithrule(gc_ref(gc), rcv_ref(cv),		\
		CTX_FILL_EVENODD, shape, delta))
#define cs_make_saveback(cv)						\
	(canvas_set_saveback(rcv_ref(cv), 1))
#define cs_make_nonsaveback(cv)						\
	(canvas_set_saveback(rcv_ref(cv), 0))

#define cs_destroypath(path)						\
	(Destroy_Path(path))
#define cs_destroyshape(shape)						\
	(Destroy_Shape(shape))

#define cs_currentcanvas(gc)						\
	(gc_get_canvas(gc_ref(gc)))
#define cs_setcurrentcanvas(gc, cv)					\
	(gc_set_canvas(gc_ref(gc), (cv)))

/*
 * REMINDJDN
 * These names have become misleading. These should really be
 * called something like cs_globalroottocanvas() and
 * cs_canvastoglobalroot().
 */
#define cs_screentocanvas(cv, X, Y, dx, dy) {				\
	*(dx) = (X) - canvas_get_screenposx(rcv_ref(cv))		\
	- canvas_get_x(rcv_ref(cs_screeninfo(cv)->canvases));		\
	*(dy) = (Y) - canvas_get_screenposy(rcv_ref(cv))		\
	- canvas_get_y(rcv_ref(cs_screeninfo(cv)->canvases));		\
}
#define cs_canvastoscreen(cv, X, Y, dx, dy) {				\
	*(dx) = (X) + canvas_get_screenposx(rcv_ref(cv))		\
	+ canvas_get_x(rcv_ref(cs_screeninfo(cv)->canvases));		\
	*(dy) = (Y) + canvas_get_screenposy(rcv_ref(cv))		\
	+ canvas_get_y(rcv_ref(cs_screeninfo(cv)->canvases));		\
}

#define cv_isglobalroot(cv)						\
	(cv == GlobalRoot)
#define cv_isroot(cv)							\
	(((cv)->type == xn_canvas_type) && ((cv)->screeninfo)		\
	&& (ocv_ref((cv)->screeninfo->canvases) == (OCANVAS) (cv)))

	/* sharefile.c */

#ifdef SHARECANVAS
extern int cv_sharefile_map();
#define cs_sharefile_map(fn,cv,mapflag)					\
	(cv_sharefile_map(fn, ocv_ref(cv), mapflag))
extern int cv_sharefile_unmap();
#define cs_sharefile_unmap(cv)						\
	(cv_sharefile_unmap(ocv_ref(cv)))
extern void cv_sharefile_restore();
#define cs_sharefile_restore(cv)					\
	(cv_sharefile_restore(ocv_ref(cv)))
extern int cv_rowbytes_info();
#define cs_rowbytes_info(cv)						\
	(cv_rowbytes_info(ocv_ref(cv)))
#endif

	/* texture.c */

extern void cs_setfillcanvas();

#ifndef NEWSHAPE
#define cs_setfillorigin(gc, x, y) {					\
	POINT p;							\
	Set_Context(ctx_ref(gc), CTX_FILL_ORG, Point_I2D(&p, x, y));	\
}
#else
#define cs_setfillorigin(gc, x, y) {					\
	POINT p;							\
	Set_Context(ctx_ref(gc), CTX_FILL_ORG, Point_B2D(&p, x, y));	\
}
#endif NEWSHAPE
#define cs_setfillstyle(gc, style)					\
	(Set_Context(ctx_ref(gc), CTX_FILL_STYLE, style))
#define cs_currentfillstyle(gc)						\
	((CTX_fill_style) Get_Context(ctx_ref(gc), CTX_FILL_STYLE))

/* stuff moved here from libNeWS */

extern POINT *gc_get_currentpoint();
extern REF cs_theemptycanvas();
extern REF cs_create_copy_of_context();
extern REF cs_create_overlay();
/* extern SCREENINFO cs_get_screen_from_myNum(); */
extern struct packedcolor cs_currentbackcolor();
extern struct packedcolor cs_currentcolor();
extern struct lpoint this_glyph_size;
extern void cs_Noop();
extern void cs_canvasbbox();
extern int cs_charpath();
extern void cs_folio_get_bbox();
extern void cs_init_overlays();
extern void cs_movecanvas();
extern void cs_placecanvas();
extern void cs_setfontmem();
extern void cs_strokepath();
extern void cv_insert();
extern void cv_set_pos();

#define CLOCK_WISE		0
#define COUNTER_CLOCK		1

#endif /* _cs_common_h_ */
