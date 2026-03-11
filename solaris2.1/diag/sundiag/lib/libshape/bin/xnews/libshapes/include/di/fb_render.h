#ident "@(#)fb_render.h	23.15 91/07/07 LIBSHAPES/INCLUDE/DI SMI"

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
 * FB_RENDER.H - Global rendering context
 */

#ifndef _SH_FB_RENDER

#include "sh_SHAPE.h"	/* needed by sh_ET.h, sh_CTX.h */
#include "sh_CTX.h"
#include "sh_CMAP.h"
#include "di/shape.h"	/* needed by sh_ET.h (for ENTRY) */
#include "di/sh_ET.h"

#include <stdio.h>
#include <fcntl.h>

extern	Sgn32	sh_imm_status;
extern	Sgn32	*sh_imm_tec;
extern	Sgn32	*sh_imm_mem;
extern	CONTEXT	sh_imm_ctx;
extern	RASTER	sh_imm_ras;

typedef struct
  {
/*
 * Polygon edge table
 * Since immediate mode is simulated thru paths,
 * two context will never have two polygons "open" simultaneously and
 * only one global edge table is needed. It is only used when rendering
 * a filled region from a path. It grows but never shrinks and is never
 * garbage collected. 
 */
   Static_Obj(et, struct class_ET);	/* polygon edge table */

/*
 * Miscellaneous rendering info
 */
   CONTEXT	ctx;		/* last context rendered */
   Unsgn8	curve_form, curve_order;/* curve form and order */
   POINT_BI2D	org;		/* raster origin */
   Sgn32	xoff, yoff;	/* raster offset */
   POINT_2H	pen;		/* pen position (screen coords) */
   POINT_2H	hol_move;	/* last move encountered */
   Unsgn8	hol_close;	/* hollow closure status */
   Unsgn8	pipe_disp;	/* path pipeline dispatch bits */
   Unsgn8	pipe_type;	/* path pipeline type bits */


/*
 * Render dispatch vectors
 */
   RND_FUNC	rnd_line;	/* RenderLine */
   RND_FUNC	rnd_curve;	/* RenderCurve */
   RND_FUNC	rnd_pgon;	/* RenderPgon */
   RND_FUNC	rnd_shape;	/* RenderShape */
   RND_FUNC	rnd_copy;	/* RenderCopy */
   RND_FUNC	rnd_glyph;	/* RenderGlyph */
   PATH_FUNC	curve_pipe;	/* curve parsing pipeline */
  } FBREND;

/*
 * Rendering information
 */
typedef struct
  {
   Unsgn32	col;		/* foreground color (device dependent) */
   Unsgn32	bcol;		/* background color (device dependent) */
   CTX_rop	rop;		/* raster op */
   Unsgn32	disp;		/* raster specific context dispatch value */ 
   Unsgn32	plane_enable;	/* raster specific plane enable mask */ 
   Unsgn32	area_style;	/* requested area style */
   Unsgn32	fill_style;	/* requested fill style */
   RASTER	fill_raster;	/* requested fill raster */
   POINT_BI2D	fill_origin;	/* requested fill origin */
   Unsgn32      dash_idx;
   Unsgn32      dash_offset;
   fract        *dash_pat;
   Unsgn8	aa;		/* Anti Aliased flag */
  } FBATTR;


/*
 * sh_fb_gc
 * Global framebuffer rendering context.
 */
extern	FBREND	sh_fb_gc;

/*
 * sh_fb_attrs
 * Global framebuffer attribute cache
 */
extern	FBATTR	sh_fb_attrs;

/****
 *
 * Access macros
 *
 ****/
#define	FB_et		(&(sh_fb_gc.et))
#define	FB_nedges	(sh_fb_gc.et.ET_NEDGES)
#define	FB_ctx		(sh_fb_gc.ctx)
#define	FB_curve_form	(sh_fb_gc.curve_form)
#define	FB_curve_order	(sh_fb_gc.curve_order)
#define	FB_curve_pipe	(sh_fb_gc.curve_pipe)
#define	FB_hol_close	(sh_fb_gc.hol_close)
#define	FB_hol_move	(sh_fb_gc.hol_move)
#define	FB_pat_ofs	(sh_fb_gc.pat_ofs)
#define	FB_pipe_disp	(sh_fb_gc.pipe_disp)
#define	FB_pipe_type	(sh_fb_gc.pipe_type)
#define	FB_clip_xminf	(sh_fb_gc.clip_xmin.f)
#define	FB_clip_yminf	(sh_fb_gc.clip_ymin.f)
#define	FB_clip_zminf	(sh_fb_gc.clip_zmin.f)
#define	FB_clip_xmaxf	(sh_fb_gc.clip_xmax.f)
#define	FB_clip_zmaxf	(sh_fb_gc.clip_zmax.f)
#define	FB_clip_ymaxf	(sh_fb_gc.clip_ymax.f)
#define	FB_clip_xminb	(sh_fb_gc.clip_xmin.b)
#define	FB_clip_yminb	(sh_fb_gc.clip_ymin.b)
#define	FB_clip_zminb	(sh_fb_gc.clip_zmin.b)
#define	FB_clip_xmaxb	(sh_fb_gc.clip_xmax.b)
#define	FB_clip_ymaxb	(sh_fb_gc.clip_ymax.b)
#define	FB_clip_zmaxb	(sh_fb_gc.clip_zmax.b)
#define FB_clip_planes	(sh_fb_gc.clip_planes)
#define	FB_org		(sh_fb_gc.org)
#define	FB_xorg		(sh_fb_gc.org.x)
#define	FB_yorg		(sh_fb_gc.org.y)
#define	FB_xoff		(sh_fb_gc.xoff)
#define	FB_yoff		(sh_fb_gc.yoff)
#define	FB_pen		(sh_fb_gc.pen)
#define	FB_rnd_line	(sh_fb_gc.rnd_line)
#define	FB_rnd_curve	(sh_fb_gc.rnd_curve)
#define	FB_rnd_pgon	(sh_fb_gc.rnd_pgon)
#define	FB_rnd_shape	(sh_fb_gc.rnd_shape)
#define	FB_rnd_copy	(sh_fb_gc.rnd_copy)
#define	FB_rnd_glyph	(sh_fb_gc.rnd_glyph)

#define	FB_col		(sh_fb_attrs.col)
#define	FB_bcol		(sh_fb_attrs.bcol)
#define	FB_rop		(sh_fb_attrs.rop)
#define	FB_plane_enable	(sh_fb_attrs.plane_enable)
#define	FB_disp		(sh_fb_attrs.disp)
#define	FB_area_style	(sh_fb_attrs.area_style)
#define	FB_fill_style	(sh_fb_attrs.fill_style)
#define	FB_fill_raster	(sh_fb_attrs.fill_raster)
#define	FB_fill_origin	(sh_fb_attrs.fill_origin)
#define FB_dash_idx     (sh_fb_attrs.dash_idx)
#define FB_dash_offset  (sh_fb_attrs.dash_offset)
#define FB_dash_pat     (sh_fb_attrs.dash_pat)
#define FB_aa     	(sh_fb_attrs.aa)

#define       FB_attrs        (&(sh_fb_attrs))

/*
 * Rendering Functions
 * These functions render 2D primitives from a PATH
 * based on a variety of rendering attributes associated with
 * the raster and the context. The exact function dispatch table
 * is determined when a request is made to render a path, raster or glyph
 * on a specific context.
 *
 * RenderShape(ras, shape)	fill shape with color or texture
 * RenderLine(ras, p)		render vector
 * RenderCurve(ras, et)		render curve
 * RenderPgon(ras, et)		render polygon (area pipeline only)
 * RenderCopy(ras,sh,d,src,p) 	render raster copy
 * RenderGlyph(ras,gr,n,o,d,opt,clip) render glyph list
 */
#define	RND_Shape	0
#define	RND_Line	1
#define	RND_Curve	2
#define	RND_Pgon	3
#define	RND_Curve_Pipe	4
#define	RND_OPERS	5

#define	RND_Copy	4
#define	RND_Glyph	5


#ifndef	SH_MONITOR

#define	RenderShape(ras,a,sh) (*FB_rnd_shape)(ras,a,sh)
#define	RenderLine(ras,p) (*FB_rnd_line)(ras,p)
#define	RenderCurve(ras, et) (*FB_rnd_curve)(ras, et)
#define	RenderPgon(ras,et) (*FB_rnd_pgon)(ras,et)
#define	RenderCopy(dst,a,sh,src,p) (*FB_rnd_copy)(dst,a,sh,src,p)
#define	RenderGlyph(ras,a,gr,n,o,d,opt,clip) \
	    (*FB_rnd_glyph)(ras,a,gr,n,o,d,opt,clip)

#else	/* SH_MONITOR */

#define	RenderShape(ras,a,sh) 						\
  {									\
extern Unsgn8 sh_monitor;						\
extern FILE *sh_monitor_file;						\
    if (sh_monitor)							\
      {									\
	fprintf(sh_monitor_file,					\
	    "\nRenderShape r=%X pd=%2d rd=%X c=%X cd=%X s=%X ",ras,	\
	    ras->RAS_DEPTH,ras->RAS_DATA,ras->ras_screen->SCR_CMAP,	\
	    ras->ras_screen->SCR_CMAP->cmap_data,sh);			\
	if ((a)->fill_style)						\
	fprintf(sh_monitor_file,					\
	    "\n        fr=%X frd=%X ",(a)->fill_raster,			\
	    (a)->fill_raster->RAS_DATA);				\
      }									\
    (*FB_rnd_shape)(ras,a,sh);						\
  }

#define	RenderLine(ras,p)						\
  {									\
extern Unsgn8 sh_monitor;						\
extern FILE *sh_monitor_file;						\
    if (sh_monitor)							\
      {									\
	fprintf(sh_monitor_file,					\
	    "\nRenderLine r=%X pd=%2d rd=%X c=%X cd=%X s=%X ",ras,	\
	    ras->RAS_DEPTH,ras->RAS_DATA,ras->ras_screen->SCR_CMAP,	\
	    ras->ras_screen->SCR_CMAP->cmap_data,ras->ras_clip_shape);	\
      }									\
    (*FB_rnd_line)(ras,p);						\
  }

#define	RenderCurve(ras, et)						\
  {									\
extern Unsgn8 sh_monitor;						\
extern FILE *sh_monitor_file;						\
    if (sh_monitor)							\
      {									\
	fprintf(sh_monitor_file,					\
	    "\nRenderCurve r=%X pd=%2d c=%X eta=%X ",ras,ras->RAS_DEPTH,\
	    ras->ras_ctx,et);						\
      }									\
    (*FB_rnd_curve)(ras, et);						\
  }

#define	RenderPgon(ras,et)						\
  {									\
extern Unsgn8 sh_monitor;						\
extern FILE *sh_monitor_file;						\
    if (sh_monitor)							\
      {									\
	fprintf(sh_monitor_file,					\
	    "\nRenderPgon r=%X pd=%2d c=%X eta=%X ",ras,ras->RAS_DEPTH,	\
	    ras->ras_ctx,et);						\
      }									\
    (*FB_rnd_pgon)(ras,et);						\
  }

#define	RenderCopy(dst,a,sh,src,p)					\
  {									\
extern Unsgn8 sh_monitor;						\
extern FILE *sh_monitor_file;						\
    if (sh_monitor)							\
      {									\
	fprintf(sh_monitor_file,					\
	"\nRenderCopy dr=%X pd=%2d drd=%X c=%X cd=%X sr=%X srd=%X s=%X ",\
	    dst,dst->RAS_DEPTH,dst->RAS_DATA,dst->ras_screen->SCR_CMAP,	\
	    dst->ras_screen->SCR_CMAP->cmap_data,src,src->RAS_DATA,sh);	\
      }									\
    (*FB_rnd_copy)(dst,a,sh,src,p);					\
  }

#define	RenderGlyph(ras,a,gr,n,o,d,opt,clip)				\
  {									\
extern Unsgn8 sh_monitor;						\
extern FILE *sh_monitor_file;						\
    if (sh_monitor)							\
      {									\
	fprintf(sh_monitor_file,					\
	    "\nRenderGlyph r=%X pd=%2d rd=%X c=%X cd=%X gr=%X s=%X ",ras,\
	    ras->RAS_DEPTH,ras->RAS_DATA,ras->ras_screen->SCR_CMAP,	\
	    ras->ras_screen->SCR_CMAP->cmap_data,gr,ras->ras_clip_shape);\
	if ((a)->fill_style)						\
	fprintf(sh_monitor_file,					\
	    "\n        fr=%X frd=%X ",(a)->fill_raster,			\
	    (a)->fill_raster->RAS_DATA);				\
      }									\
    (*FB_rnd_glyph)(ras,a,gr,n,o,d,opt,clip);				\
  }


#endif	/* SH_MONITOR */

#define	_SH_FB_RENDER
#endif	/* _SH_FB_RENDER */
