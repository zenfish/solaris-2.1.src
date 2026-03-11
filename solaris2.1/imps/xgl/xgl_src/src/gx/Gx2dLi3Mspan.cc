/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Gx2dLi3Mspan.cc	1.23	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/utils.h"
#include "xgli/Li3Structs2d.h"
#include "xgli/PrimData.h"
#include "DpCtxGx.h"
#include "DpCtx2dGx.h"

#include "xgli/Context2d.h"
#include "xgli/ItfMgr2d.h"
#include "xgli/Device.h"
#include "xgli/Drawable.h"
#include "xgli/Cmap.h"
#include "xgli/RasterMem.h"
#include "xgli/PixRectMemAssigned.h"
#include "DpMgrGx.h"
#include "DpCtx2dGx.h"
#include "DpDevGx.h"
#include "GxRegs.h"
#include "GxMac.h"
#include "GxUtil.h"



#ifdef	XGL_DBG
extern	void	show_stat(Xgl_usgn32) ;
#define	SHOW_STAT(s)	show_stat(s)
#define	FPRINTF		fprintf
#else
#define	SHOW_STAT(s)
inline	void	dummy_fprintf(FILE *,const char *, ...){}
#define	FPRINTF		dummy_fprintf
#endif


#define	do_draw(fbc)						\
      {								\
	register int	nrect = (int) n_cliprects ;		\
	if( nrect <= 1 )					\
	{							\
	  register Xgl_sgn32	dstat ;				\
	  if( (dstat = fbc[L_FBC_DRAWSTATUS]) < 0 ) {		\
	    while( dstat & L_FBC_FULL ) dstat = fbc[L_FBC_DRAWSTATUS] ;	\
	    if( dstat < 0 ) {					\
	      hardware->restoreGxStatus(tec_clipcheck);		\
            }							\
	  }							\
	}							\
	else							\
	{							\
	  register const Xgl_irect	*rect = cliprects ;	\
	  while(--nrect >= 0 )					\
	  {							\
	    fbc[L_FBC_CLIPMINX] = (Xgl_usgn32) rect->xmin ;	\
	    fbc[L_FBC_CLIPMAXX] = (Xgl_usgn32) rect->xmax-1 ;	\
	    fbc[L_FBC_CLIPMINY] = (Xgl_usgn32) rect->ymin ;	\
	    fbc[L_FBC_CLIPMAXY] = (Xgl_usgn32) rect->ymax-1 ;	\
								\
	    register Xgl_sgn32	dstat ;				\
	    if( (dstat = fbc[L_FBC_DRAWSTATUS]) < 0 ) {		\
	      while( dstat & L_FBC_FULL ) dstat = fbc[L_FBC_DRAWSTATUS] ; \
	      if( dstat < 0 ) {					\
	        hardware->restoreGxStatus(tec_clipcheck);	\
              }							\
	    }							\
	    if( (dstat & L_FBC_DRAW_FULL) == L_FBC_DRAW_FULL )	\
	      break ;						\
	    ++rect ;						\
	  }							\
	}							\
      }


void
XglDpCtx2dGx::li3MultiSpan(const Xgli_span_list_2d* spans,
			   const Xgl_color* color)
{
	TRACE("XglDpCtx2dGx::li3MultiSpan");

	XglDevice*	device = itfMgr->getDevice() ;
	XglDrawable*	drawable = device->getDrawable() ;
	XglCmap*	cmap = ((XglDpDevGx *)device->getDpDev())->cMap;
	void	(*mapper)(Xgl_cmap, Xgl_color*, Xgl_usgn32*, Xgl_boolean);
	Xgl_usgn32	fcolor ;
	Xgl_usgn32	bcolor ;
	Xgl_boolean	rop_changed = FALSE ;

	register GxAddr		fbc = hardware->getFbc() ;

	// lock drawable first, give GX time to finish anything
	// it might be doing right now.  TODO: handle window size changes

	// TODO: what if there's a *lot* of spans to draw?  There should
	// be a mechanism to batch these in 1/10 second batches.
	// XGL 2.0 does a lock/unlock around each marker, but I think
	// that is too slow.

	WIN_LOCK(drawable) ;
	if( drawable->windowIsObscured() ) {
	  WIN_UNLOCK(drawable) ;
	  return ;		// sucessful, nothing to render
	}



	// If a different DpCtx last rendered to this DpMgr, we need to
	// reload attributes.

	if (udTable.primOrUpdateTableChanged() || //prim or attrs changed
	    hardware->getLastDpCtx() != this) { //last ctx used not this one
	    updateGeneral(udTable, refDpCtx);
	    hardware->restoreGxStatus(tec_clipcheck); //paranoid...
	    hardware->setLineRop(ctx->getRop());
	    hardware->setLastDpCtx(this);
	}


	//Check render buffer state
	if(rendermode == XGL_RENDER_NONE) {
	    WIN_UNLOCK(drawable);
	    return; //don't draw anything
	}

	// handle color.  TODO: is there a way to cache this?
	mapper = cmap->getColorMapper() ;
	if( color != NULL )
	{
	  mapper(cmap, (Xgl_color *)color, &fcolor, TRUE) ;
	  hardware->setFcolor(fcolor);
	}


	if(drawable->clipChanged() || //if window changed
	   hardware->getLastDrawable() != drawable) { //or switch windows
	    updateWinPixRect(drawable); //update win Pixrect with win coords
	    hardware->setLastDrawable(drawable);
	}


	// is this something we can render as vectors?  This can be
	// done if doSpanPat is false or this is a stipple that can
	// fit in 16x16 pattern register.


	if( doSpanPat ) {
	    if( li3SpanControl2d.fill_style_info.fill_style ==
		  XGL_SURF_FILL_PATTERN )
	    {
		li3PatSpan(spans, fbc) ;
		WIN_UNLOCK(drawable) ;
		return ;
	    }

	    if( li3SpanControl2d.fill_style_info.fill_style ==
		    XGL_SURF_FILL_OPAQUE_STIPPLE )
	    {
	      const Xgl_color &bg_color = ctx->getBackgroundColor() ;

	      mapper(cmap, &(Xgl_color&)bg_color, &bcolor, TRUE) ;
	      hardware->setBcolor(bcolor);
	    }

	    if( !load_stipple(spanPatPr,fbc) )
	    {
		li3StippleSpan( spans, fcolor, bcolor, fbc) ;
		WIN_UNLOCK(drawable) ;
		return ;
	    }

	    // Yay!  We can use the pattern registers (which have already
	    // been loaded.)

	    // For opaque stipple, we need the background color.
	    // TODO: cache background color?


	    // TODO: table lookup instead

	    if( li3SpanControl2d.fill_style_info.fill_style ==
			XGL_SURF_FILL_OPAQUE_STIPPLE )
	    {
	      // Stipples are pretty complicated.  Don't try to understand
	      // this (I don't).

	      hardware->setOStippleRop(ctx->getRop());
	    }
	    else
	    {
	      hardware->setStippleRop(ctx->getRop());
	    }
	    rop_changed = TRUE ;
	}


	register int		scount = (int) spans->num_spans ;
	register Xgli_span_2d	*span = spans->spans ;

	// TODO: if span is <= 32 bits wide, use FONT operation.
	// TODO: patterned spans

	for(; --scount >= 0; ++span )
	{
	  register Xgl_usgn32 x0,x1,y ;
	  y = span->y_start ;
	  x0 = span->x_start ;
	  if( span->x_delta < 0 )
	    x1 = x0 - span->num_x + 1 ;
	  else
	    x1 = x0 + span->num_x - 1 ;

	  fbc[L_FBC_ILINEABSY] = y ;
	  fbc[L_FBC_ILINEABSX] = x0 ;
	  fbc[L_FBC_ILINEABSY] = y ;
	  fbc[L_FBC_ILINEABSX] = x1 ;

	  do_draw(fbc) ;	// TODO: exception handling
	}

	if( rop_changed ) {
	  WAIT_FOR_IDLE(fbc) ;
	  hardware->setOpaqueRop(ctx->getRop()); //TODO: what does this do?
	}

	WIN_UNLOCK(drawable) ;

	return ;
}

void
XglDpCtx2dGx::li3SetSpanControl(const Xgli_span_control_2d& sc)
{
	XglDevice*	device = itfMgr->getDevice() ;
	XglPixRectMem*	pr ;

	TRACE("XglDpCtx2dGx::li3SetSpanControl");
	li3SpanControl2d = sc;

	switch( sc.fill_style_info.fill_style ) {
	  case XGL_SURF_FILL_SOLID:
	  case XGL_SURF_FILL_HOLLOW:
	  case XGL_SURF_FILL_EMPTY: doSpanPat = FALSE; break ;

	  case XGL_SURF_FILL_OPAQUE_STIPPLE:
	  case XGL_SURF_FILL_STIPPLE:
	  case XGL_SURF_FILL_PATTERN:
	    doSpanPat = TRUE ;
	    if( sc.fill_style_info.fill_raster == NULL  ||
		(pr = sc.fill_style_info.fill_raster->getImageBufferPixRect())
						== NULL )
	    {
	      doSpanPat = FALSE;
	      break ;
	    }

	    // double-check depth
	    if( sc.fill_style_info.fill_style == XGL_SURF_FILL_PATTERN ) {
		if( device->getRealColorType() == XGL_COLOR_RGB  &&
		      pr->getDepth() != 32  ||
		    device->getRealColorType() == XGL_COLOR_INDEX &&
		      pr->getDepth() != 8 )
		  doSpanPat = FALSE;
	    }
	    else {
		if( pr->getDepth() != 1 )
		  doSpanPat = FALSE;
	    }

	    if( doSpanPat ) {
	      // copy pr into spanPatPr
	      spanPatPr.reassign(pr->getMemoryAddress(0,0),
				pr->getWidth(),
				pr->getHeight(),
				pr->getDepth(),
				pr->getLineBytes());
	      spanPatPr.setWrapOriginX(sc.fill_style_info.offset.x);
	      spanPatPr.setWrapOriginY(sc.fill_style_info.offset.y);
	    }
	    break ;
	}
}

const Xgli_span_control_2d&
XglDpCtx2dGx::li3GetSpanControl() const
{
    TRACE("XglDpCtx2dGx::li3GetSpanControl");
    return li3SpanControl2d;
}



// Here if can't draw span as a vector because it's a patterned span.
// Attribute and offset registers have already been set.

void
XglDpCtx2dGx::li3PatSpan(const Xgli_span_list_2d* span_list,
			GxAddr fbc)
{
	TRACE("XglDpCtx2dGx::li3PatSpan");

	int			s ;	/* current span counter */
	Xgli_span_2d*		span ;	/* current span */
	register Xgl_usgn32	x,y;
	register Xgl_sgn32	dx;
	register Xgl_sgn32	num_x;
	Xgl_usgn32		pat_pixel;


	// TODO: do this with font registers

	// Note: assuming there's no such thing as 24-bit gx
	XGLI_ASSERT(itfMgr->getDevice()->getRealColorType() != XGL_COLOR_RGB) ;

	span = span_list->spans;
	for (s = (int) span_list->num_spans; --s >= 0; span++) {
	    num_x = span->num_x;
	    y = span->y_start;
	    x = span->x_start;
	    dx = span->x_delta;

	    while( --num_x >= 0 ) {
		pat_pixel = spanPatPr.getWrappedValue(x,y) ;

		TEC_INT(fbc, L_FBC_IPOINTABSY) = y ;
		TEC_INT(fbc, L_FBC_IPOINTABSX) = x ;
		hardware->setFcolor(pat_pixel);

		do_draw(fbc) ;
		x += dx ;
	    }
	}
}

void
XglDpCtx2dGx::li3StippleSpan(const Xgli_span_list_2d* span_list,
			Xgl_usgn32 fcolor, Xgl_usgn32 bcolor,
			GxAddr fbc)
{
	TRACE("XglDpCtx2dGx::li3StippleSpan");

	int			s ;	/* current span counter */
	Xgli_span_2d*		span ;	/* current span */
	register Xgl_usgn32	x,y;
	register Xgl_sgn32	dx;
	register Xgl_sgn32	num_x;
	Xgl_usgn32		pat_pixel;
	int			opaque ;

	opaque = li3SpanControl2d.fill_style_info.fill_style ==
		    XGL_SURF_FILL_OPAQUE_STIPPLE ;

	// TODO: do this with font registers

	// Note: assuming there's no such thing as 24-bit gx
	XGLI_ASSERT(itfMgr->getDevice()->getRealColorType() != XGL_COLOR_RGB) ;

	span = span_list->spans;
	for (s = (int) span_list->num_spans; --s >= 0; span++) {
	    num_x = span->num_x;
	    y = span->y_start;
	    x = span->x_start;
	    dx = span->x_delta;

	    while( --num_x >= 0 ) {
		pat_pixel = spanPatPr.getWrappedValue(x,y) ;

		TEC_INT(fbc, L_FBC_IPOINTABSY) = y ;
		TEC_INT(fbc, L_FBC_IPOINTABSX) = x ;
		if( pat_pixel || opaque) {
		  hardware->setFcolor(pat_pixel ? fcolor : bcolor);
		  do_draw(fbc) ;
		}
		x += dx ;
	    }
	}
}
