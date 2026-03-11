
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)Gx2dLi1Mm.cc 1.30 92/10/28 SMI"

#include "xgli/utils.h"
#include "xgli/Context2d.h"
#include "xgli/ItfMgr2d.h"
#include "xgli/Device.h"
#include "xgli/PipeCtx2d.h"
#include "xgli/Marker.h"
#include "xgli/ViewCache2d.h"
#include "DpCtx2dGx.h"


#define	CLIP_THRESH_P	20	// test bounding box if there's more than
				// this many points in list.  TODO: tune these.
#define	CLIP_THRESH	10	// Same, for non-point markers




#ifdef	XGL_DBG
extern	void	show_stat(Xgl_usgn32) ;
#define	SHOW_STAT(s)	show_stat(s)
#define	FPRINTF		fprintf
#else
#define	SHOW_STAT(s)
inline	void	dummy_fprintf(FILE *,const char *, ...){}
#define	FPRINTF		dummy_fprintf
#endif


	// inline function to draw a primitive in all rects in
	// rectlist.  If the rectlist only has one rectangle, it
	// is assumed that it has already been loaded.

	// *sigh*.  Wanted to do these as inline, but the compiler
	// just makes it into a regular routine.

#define	do_draw(fbc)					\
      {								\
	register int	nrect = n_cliprects ;			\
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

#define	do_draw_line(fbc)				\
      {								\
	register int	nrect = (int) n_cliprects ;		\
	if( nrect <= 1 )					\
	{							\
	  register Xgl_sgn32	dstat ;				\
	  if( (dstat = fbc[L_FBC_DRAWSTATUS]) < 0 ) {		\
	    while( dstat & L_FBC_FULL ) dstat = fbc[L_FBC_DRAWSTATUS] ;	\
	    if( dstat < 0 ) {					\
                hardware->restoreGxStatus(tec_clipcheck);	\
		ctx->getItfMgr()->li1MultiPolyline(&pdata, TRUE, FALSE); \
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


//
// Device-pipelines Dependent LI Primitives -
//     Default functions in XglDpCtx2d
//     No need to overwrite if not implementing the primitives
//

int XglDpCtx2dGx::li1MultiMarker(XglPrimData* pd)
{
	XglDevice*		device = itfMgr->getDevice() ;
	XglDrawable*		drawable = device->getDrawable() ;
	XglDpDevGx*		dpDev = (XglDpDevGx *)device->getDpDev() ;

	register GxAddr		fbc = hardware->getFbc() ;

	Xgli_api_data* apiData = pd->getApiData(); //pointer to api data

	TRACE("XglDpCtx2dGx::li1MultiMarker");

	if( udTable.primOrUpdateTableChanged() ||
	   hardware->getLastDpCtx() != this ||
	   apiData->point_data.pt_type != prevPtType)
	{
	  /* first, update general attributes */
	  updateGeneral(udTable, refDpCtx);
	  updatePickGroup(udTable, lineIndex, surfIndex, markIndex);
	  updateXform(pd->getApiData()->point_data.pt_type);
	  hardware->setLineRop(ctx->getRop());

	  /* second, update marker-specific attributes */
	  updateMark(udTable,markIndex) ;
	  prevPtType = apiData->point_data.pt_type;
	  hardware->setLastDpCtx(this);
	}


	// check accelerability

	if( !canRenderMarker )
	  return 0 ;

	//Check render buffer state
	if(rendermode == XGL_RENDER_NONE)
	    if(markIndex.fld.pick)
	        return 0; //more work to do, swp needs to pick
	    else
		return 1; //finished with this primitive

	// lock drawable.

	// TODO: what if there's a *lot* of points to draw?  There should
	// be a mechanism to batch these in 1/10 second batches.
	// XGL 2.0 does a lock/unlock around each marker, but I think
	// that is too slow.

	WIN_LOCK(drawable) ;
	if( drawable->windowIsObscured() ) {
	  WIN_UNLOCK(drawable) ;
	  TRACE(" window is obscured, don't draw anything");
	  return 1 ;		// sucessful, nothing to render
	}

	// TODO: put this in XglDpCtxGx
	if(drawable->clipChanged() || hardware->getLastDrawable() != drawable)
	{
	    updateWinPixRect(drawable);
	    hardware->setLastDrawable(drawable);
	}



	// If a different DpCtx last rendered to this DpMgr, we need to
	// reload all marker attributes.

	hardware->setFcolor(mcolor);



	// TODO: how do we handle partially clipped markers?
	// monkey with test window to eliminate exceptions?

	register GxAddr	tec = hardware->getTec() ;


	int retval ;

	//No model clipping in 2d

	retval = li1MmVanilla(&pd->getApiData()->point_data);

	WIN_UNLOCK(drawable) ;
	return retval ;
}


int
XglDpCtx2dGx::li1MmVanilla(Xgli_api_point_data *points)
{
	// SPECIAL CASE: If type is xgl_marker_dot; just blast out dots.

	// TODO: bmac found a way to do this with FONT register that
	// was much faster because you don't need to read draw status back.
	// Look into this.



	XglCmap*		cmap = dpDev->cMap;
	Xgl_pt_list*		pl = points->pt_lists ;
	XglMarker*		marker = ctx->getMarker() ;
	register GxAddr		fbc = hardware->getFbc() ;
	register GxAddr		tec = hardware->getTec() ;
//	const Xgl_irect_list&	cliplist =
//		      itfMgr->getDevice()->getDrawable()->getMergeClipList() ;

	XGLI_ASSERT(points->num_pt_lists == 1) ;

	// TODO: is it guaranteed that the data type is the same for all
	// points lists?

	if( marker == (XglMarker *)xgl_marker_dot )
	{
	  int	npts = (int) pl->num_pts ;

	  if( npts <= CLIP_THRESH_P  ||  pl->bbox == NULL ||
	      !bbox_is_clipped(pl->bbox) )
	  {
	    Xgl_usgn32 step = points->pt_size ;

	    // optimize simple 2-d points cases
	    if( points->pt_type == XGL_PT_F2D )
	    {
		Xgl_pt_f2d	*sp ;
		sp = (Xgl_pt_f2d*) ((char *)pl->pts.f2d + points->geom_offset) ;
		while(--npts >= 0)
		{
		  TEC_FLOAT(tec, L_TEC_FPOINTABSY) = sp->y ;
		  TEC_FLOAT(tec, L_TEC_FPOINTABSX) = sp->x ;

		  do_draw(fbc) ;

		  XGLI_INCR(sp,Xgl_pt_f2d *,step);
		}
	    }
	    else if( points->pt_type == XGL_PT_I2D )
	    {
		Xgl_pt_i2d	*sp ;
		sp = (Xgl_pt_i2d*) ((char *)pl->pts.i2d + points->geom_offset) ;
		while(--npts >= 0)
		{
		  TEC_INT(tec, L_TEC_IPOINTABSY) = sp->y ;
		  TEC_INT(tec, L_TEC_IPOINTABSX) = sp->x ;

		  do_draw(fbc) ;

		  XGLI_INCR(sp,Xgl_pt_i2d *,step);
		}
	    }
	    // TODO: double float?
	    else
	    {
		unsigned char	*sp ;
		unsigned char	*vert ;
		Xgl_color	*vcolor ;
		Xgl_pt_type	pt_type = pl->pt_type ;
		int		pt_data_type = (int)pt_type & 0xc ;

		sp = (unsigned char *)pl->pts.f2d ;
		vert = sp + points->geom_offset ;
		if( pt_type & XGL__CLR ) {
		  vcolor = (Xgl_color *)(sp + points->color_offset) ;
		}

		while(--npts >= 0)
		{
		  switch( pt_data_type ) {
		    case XGL_INT:
		      if( (int)pt_type & XGL__HOM )
			TEC_INT(tec,L_TEC_IPOINTABSW) = ((Xgl_pt_i2h *)vert)->w;
		      TEC_INT(tec,L_TEC_IPOINTABSY) = ((Xgl_pt_i2d *)vert)->y;
		      TEC_INT(tec,L_TEC_IPOINTABSX) = ((Xgl_pt_i2d *)vert)->x;
		    case XGL_FLT:
		      if( (int)pt_type & XGL__HOM )
			TEC_FLOAT(tec,L_TEC_FPOINTABSW) =
				((Xgl_pt_f2h *)vert)->w;
		      TEC_FLOAT(tec,L_TEC_FPOINTABSY) = ((Xgl_pt_f2d *)vert)->y;
		      TEC_FLOAT(tec,L_TEC_FPOINTABSX) = ((Xgl_pt_f2d *)vert)->x;
		    // TODO: double?
		  }

		  if( pt_type & XGL__CLR )	// per-vertex color
		  {
		    // TODO: colortypes other than index.

		    Xgl_usgn32 icolor;
		    cmap->getColorMapper()(cmap,vcolor,&icolor,TRUE);
		    hardware->setFcolor(icolor);
		    XGLI_INCR(vcolor,Xgl_color *,step);
		  }

		  do_draw(fbc) ;

		  XGLI_INCR(vert,unsigned char *,step);
		}
	    }
	  }
	}


	// Regular case.
	else
	{
	  int	npts = (int) pl->num_pts ;

	  if( npts <= CLIP_THRESH  ||  pl->bbox == NULL ||
	      !bbox_is_clipped(pl->bbox) )
	  {
	    Xgl_usgn32		step = points->pt_size ;
	    Xgl_pt_type		pt_type = pl->pt_type ;
	    int			pt_data_type = (int)pt_type & 0xc ;
	    unsigned char	*sp ;
	    unsigned char	*vert ;
	    Xgl_color		*vcolor ;

	    //added by bohica
	    //Software override stuff
	    XglPrimData pdata;

	    //slow, I know, but I don't have time to figure out a fast way
	    Xgl_pt_color_f2d cline_seg[2];
	    Xgl_pt_f2d       line_seg[2];

	    Xgl_pt_list ptlist;
	    ptlist.bbox = NULL;
	    ptlist.num_pts = 2;
	    ptlist.num_data_values = 0; //don't support data-mapping

	    pdata.setApiData(1, NULL, NULL, NULL, &ptlist, NULL);

	    sp = (unsigned char *)pl->pts.f2d  ;
	    vert = sp + points->geom_offset ;
	    if( pt_type & XGL__CLR ) {
	      vcolor = (Xgl_color *)(sp + points->color_offset) ;
	      ptlist.pt_type = XGL_PT_COLOR_F2D;
	      ptlist.pts.color_f2d = cline_seg;
	    } else {
	      ptlist.pt_type = XGL_PT_F2D;
	      ptlist.pts.f2d = line_seg;
	    }


	    Xgl_usgn32 tec_save = tec[L_TEC_CLIPCHECK];
	    Xgl_usgn32 clip_enable = tec_save |
		 L_TEC_CLIP_XMIN | L_TEC_CLIP_XMAX |
		 L_TEC_CLIP_YMIN | L_TEC_CLIP_YMAX ;

	    while(--npts >= 0)
	    {
	      //temporarily enable the TEC x and y clip planes:
	      tec[L_TEC_CLIPCHECK] = clip_enable;

	      switch( pt_data_type ) {
		case XGL_INT:
		  if( (int)pt_type & XGL__HOM )
		    TEC_INT(tec,L_TEC_IPOINTABSW) = ((Xgl_pt_i2h *)vert)->w;
		  TEC_INT(tec, L_TEC_IPOINTABSY) = ((Xgl_pt_i2d *)vert)->y ;
		  TEC_INT(tec, L_TEC_IPOINTABSX) = ((Xgl_pt_i2d *)vert)->x ;
		  if(pt_type & XGL__CLR) { //get first point of segment
		      cline_seg[0].x = (float)((Xgl_pt_i2d *)vert)->x; 
		      cline_seg[0].y = (float)((Xgl_pt_i2d *)vert)->y;
		  } else {
		      line_seg[0].x = (float)((Xgl_pt_i2d *)vert)->x;
		      line_seg[0].y = (float)((Xgl_pt_i2d *)vert)->y;
		  }
		  break;
		case XGL_FLT:
		  if( (int)pt_type & XGL__HOM )
		    TEC_FLOAT(tec, L_TEC_FPOINTABSW) = ((Xgl_pt_f2h *)vert)->w;
		  TEC_FLOAT(tec, L_TEC_FPOINTABSY) = ((Xgl_pt_f2d *)vert)->y ;
		  TEC_FLOAT(tec, L_TEC_FPOINTABSX) = ((Xgl_pt_f2d *)vert)->x ;
		  if(pt_type & XGL__CLR) { //get first point of segment
		      cline_seg[0].x = ((Xgl_pt_f2d *)vert)->x; 
		      cline_seg[0].y = ((Xgl_pt_f2d *)vert)->y;
		  } else {
		      line_seg[0].x = ((Xgl_pt_f2d *)vert)->x; 
		      line_seg[0].y = ((Xgl_pt_f2d *)vert)->y;
		  }
		  break;
		// TODO: double?
	      }

	      if( pt_type & XGL__CLR )
	      {
		// TODO: colortypes other than index.
		Xgl_usgn32 icolor;
		cmap->getColorMapper()(cmap,vcolor,&icolor,TRUE);
		hardware->setFcolor(icolor);
		cline_seg[0].color = cline_seg[1].color = *vcolor;
		XGLI_INCR(vcolor,Xgl_color *,step);
	      } else {
	      }

	      if( (tec[L_TEC_CLIPCHECK] & L_TEC_CLIP_ALL) == 0 ){

		//restore the clipcheck reg for normal rendering
		tec[L_TEC_CLIPCHECK] = tec_save;

		for(int i=0; i<cachedMarker.num_pt_lists; ++i)
		{
		  register Xgl_pt_i2d *iptr = cachedMarker.pt_lists[i].pts.i2d;
		  TEC_INT(fbc, L_FBC_ILINERELY) = iptr->y ;
		  TEC_INT(fbc, L_FBC_ILINERELX) = iptr->x ;
		  if(pt_type & XGL__CLR) {
		      cline_seg[1].x = (float)iptr->x + cline_seg[0].x;
		      cline_seg[1].y = (float)iptr->y + cline_seg[0].y;
		  } else {
		      line_seg[1].x = (float)iptr->x + line_seg[0].x;
		      line_seg[1].y = (float)iptr->y + line_seg[0].y;
		  }
		  ++iptr ;
		  for(register int j = (int)cachedMarker.pt_lists[i].num_pts-1;
		      --j >= 0;)
		  {
		    TEC_INT(fbc, L_FBC_ILINERELY) = iptr->y ;
		    TEC_INT(fbc, L_FBC_ILINERELX) = iptr->x ;
		    do_draw_line(fbc) ;
		  if(pt_type & XGL__CLR) {
			cline_seg[0].x = cline_seg[1].x; //TODO make fast
			cline_seg[0].y = cline_seg[1].y;
			++iptr ;
			cline_seg[1].x = (float)(iptr->x) + cline_seg[0].x;
			cline_seg[1].y = (float)(iptr->y) + cline_seg[0].y;
		    } else {
			line_seg[0].x = line_seg[1].x; //TODO make fast
			line_seg[0].y = line_seg[1].y;
			++iptr ;
			line_seg[1].x = (float)(iptr->x) + line_seg[0].x;
			line_seg[1].y = (float)(iptr->y) + line_seg[0].y;
		    }
		  }
		}
	      }
	      XGLI_INCR(vert,unsigned char *,step);
	    }

	    //make sure tec is back to normal
	    tec[L_TEC_CLIPCHECK] = tec_save;

	    if( pt_type & XGL__CLR )		// reset marker color
	      hardware->setFcolor(mcolor);
	  }
	}

	return 1;   // Was successful
}
