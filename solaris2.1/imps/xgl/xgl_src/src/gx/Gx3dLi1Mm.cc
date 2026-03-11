
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)Gx3dLi1Mm.cc 1.55 92/10/28 SMI"

#include "xgli/utils.h"
#include "xgli/Context3d.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/PipeCtx3d.h"
#include "xgli/Device.h"
#include "xgli/Marker.h"
#include "xgli/ViewCache3d.h"
#include "xgli/Utils3d.h"
#include "DpCtx3dGx.h"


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

#define	do_draw(fbc)						\
      {								\
	register int	nrect = (int) n_cliprects ;		\
	if( nrect <= 1 )					\
	{							\
	  register Xgl_sgn32	dstat ;				\
	  if( (dstat = fbc[L_FBC_DRAWSTATUS]) < 0 ) {		\
	    while( dstat & L_FBC_FULL ) dstat = fbc[L_FBC_DRAWSTATUS] ;	\
	    if(dstat < 0) {					\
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
	      if(dstat < 0) {					\
		  hardware->restoreGxStatus(tec_clipcheck);	\
	      }							\
	    }							\
	    if( (dstat & L_FBC_DRAW_FULL) == L_FBC_DRAW_FULL )	\
	      break ;						\
	    ++rect ;						\
	  }							\
	}							\
    }

#define	do_draw_line(fbc)					\
      {								\
	register int	nrect = (int) n_cliprects ;		\
	if( nrect <= 1 )					\
	{							\
	  register Xgl_sgn32	dstat ;				\
	  if( (dstat = fbc[L_FBC_DRAWSTATUS]) < 0 ) {		\
	    while( dstat & L_FBC_FULL ) dstat = fbc[L_FBC_DRAWSTATUS] ;	\
	    if(dstat < 0) {					\
                hardware->restoreGxStatus(tec_clipcheck);	\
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
	      if(dstat < 0) {					\
                hardware->restoreGxStatus(tec_clipcheck);	\
		ctx->getItfMgr()->li1MultiPolyline(&pdata, TRUE, FALSE); \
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
//     Default functions in XglDpCtx3d
//     No need to overwrite if not implementing the primitives
//

int XglDpCtx3dGx::li1MultiMarker(XglPrimData* pd)
{
	XglDevice*		device = itfMgr->getDevice() ;
	XglDrawable*		drawable = device->getDrawable() ;
	XglDpDevGx*		dpDev = (XglDpDevGx *)device->getDpDev() ;

	Xgli_api_data* apiData = pd->getApiData(); //pointer to api data

	register GxAddr		fbc = hardware->getFbc() ;

	TRACE("XglDpCtx3dGx::li1MultiMarker");

	// reject if not rendering, depth cueing is on or HLHSR is on
	// TODO: can these change without changing updateTableChanged()?
	// If so, how do other primitives find out too?

	if( udTable.primOrUpdateTableChanged() ||
	   hardware->getLastDpCtx() != this ||
	   apiData->point_data.pt_type != prevPtType)
	{
	  /* first, update general attributes */
	  updateGeneral(udTable, refDpCtx);
	  updateDepthCue();
	  updateHlhsr();
	  updatePickGroup(udTable, lineIndex, surfIndex, markIndex);
	  updateXform(apiData->point_data.pt_type);
	  hardware->setLineRop(ctx->getRop());  

	  /* second, update marker-specific attributes */
	  updateMark(udTable,markIndex) ;
	  prevPtType = apiData->point_data.pt_type;
	  hardware->setLastDpCtx(this);
	}

	if( !canRenderMarker )
	  return 0 ;

	// no rendering if rendermode is NONE
	if(rendermode == XGL_RENDER_NONE)
	    if(markIndex.fld.pick)
	        return 0; //more work to do, swp needs to pick
	    else
		return 1 ; //finished with this primitive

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
	    //TODO:set flag here, update in li3 if flag set or new win
	    updateWinPixRect(drawable);
	    hardware->setLastDrawable(drawable);
	}



	// If a different DpCtx last rendered to this DpMgr, we need to
	// reload all marker attributes.

	hardware->setFcolor(mcolor) ;


	// TODO: how do we handle partially clipped markers?
	// monkey with test window to eliminate exceptions?

	register GxAddr	tec = hardware->getTec() ;


	int retval ;

	if(ctx->getModelClipPlaneNum()) {
	    Xgli_api_data newApiData; //struct with new api data
	    Xgl_usgn32 nLists = XgliUtModelClipMarker(ctx, viewGrpItf,
					      pd->getApiData(), &newApiData);

	    if(!nLists) { //everything clipped out, you're done
		WIN_UNLOCK(drawable) ;
		return 1;
	    }

	    //Call the choosen renderer
	    retval = li1MmVanilla(&newApiData.point_data);

	    //free new model clipped data

	    Xgl_pt_list* ptLists = newApiData.point_data.pt_lists;

	    for(int i = 0; i < nLists; i++, ptLists++) 
		free((char*) ptLists->pts.f3d);

	    free((char*)newApiData.point_data.pt_lists);

	} else {

	    retval = li1MmVanilla(&pd->getApiData()->point_data);
	}

	WIN_UNLOCK(drawable) ;
	return retval ;
}



int
XglDpCtx3dGx::li1MmVanilla(Xgli_api_point_data *points)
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

	    // optimize simple 3-d points case
	    if( points->pt_type == XGL_PT_F3D )
	    {
		Xgl_pt_f3d	*sp ;
		sp = (Xgl_pt_f3d*) ((char *)pl->pts.f3d + points->geom_offset) ;
		while(--npts >= 0)
		{
		  TEC_FLOAT(tec, L_TEC_FPOINTABSZ) = sp->z ;
		  TEC_FLOAT(tec, L_TEC_FPOINTABSY) = sp->y ;
		  TEC_FLOAT(tec, L_TEC_FPOINTABSX) = sp->x ;

		  do_draw(fbc) ;

		  XGLI_INCR(sp,Xgl_pt_f3d *,step);
		}
	    }
	    else
	    {
		unsigned char	*sp ;
		Xgl_pt_f3d	*vert ;
		Xgl_color	*vcolor ;
		Xgl_pt_type	pt_type = pl->pt_type ;

		sp = (unsigned char *)pl->pts.f3d ;
		vert = (Xgl_pt_f3d *)(sp + points->geom_offset) ;
		if( pt_type & XGL__CLR ) {
		  vcolor = (Xgl_color *)(sp + points->color_offset) ;
		}

		while(--npts >= 0)
		{
		  if( (int)pt_type & XGL__HOM )
		    TEC_FLOAT(tec,L_TEC_FPOINTABSW) = ((Xgl_pt_f3h *)vert)->w;
		  TEC_FLOAT(tec, L_TEC_FPOINTABSZ) = vert->z ;
		  TEC_FLOAT(tec, L_TEC_FPOINTABSY) = vert->y ;
		  TEC_FLOAT(tec, L_TEC_FPOINTABSX) = vert->x ;

		  if( pt_type & XGL__CLR )
		  {
		    // TODO: colortypes other than index.

		    Xgl_usgn32 icolor;
		    cmap->getColorMapper()(cmap,vcolor,&icolor,TRUE);
		    hardware->setFcolor(icolor);
		    XGLI_INCR(vcolor,Xgl_color *,step);
		  }

		  do_draw(fbc) ;

		  XGLI_INCR(vert,Xgl_pt_f3d *,step);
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
	    unsigned char	*sp ;
	    Xgl_pt_f3d		*vert ;
	    Xgl_color		*vcolor ;

	    //added by bohica
	    //Software override stuff
	    XglPrimData pdata;

	    //slow, I know, but I don't have time to figure out a fast way
	    Xgl_pt_color_f3d cline_seg[2];
	    Xgl_pt_f3d       line_seg[2];

	    Xgl_pt_list ptlist;
	    ptlist.bbox = NULL;
	    ptlist.num_pts = 2;
	    ptlist.num_data_values = 0; //don't support data-mapping

	    pdata.setApiData(1, NULL, NULL, NULL, &ptlist, NULL);

	    sp = (unsigned char *)pl->pts.f3d  ;
	    vert = (Xgl_pt_f3d *)(sp + points->geom_offset) ;
	    if( pt_type & XGL__CLR ) {
	      ptlist.pt_type = XGL_PT_COLOR_F3D;
	      ptlist.pts.color_f3d = cline_seg;
	      vcolor = (Xgl_color *)(sp + points->color_offset) ;
	    } else {
  	      ptlist.pt_type = XGL_PT_F3D;
	      ptlist.pts.f3d = line_seg;
	    }

	    Xgl_usgn32 tec_save = tec[L_TEC_CLIPCHECK];
	    Xgl_usgn32 clip_enable = tec_save |
		 L_TEC_CLIP_XMIN | L_TEC_CLIP_XMAX |
		 L_TEC_CLIP_YMIN | L_TEC_CLIP_YMAX ;

	    while(--npts >= 0)
	    {
	      //temporarily enable the TEC x and y clip planes:
	      tec[L_TEC_CLIPCHECK] = clip_enable;
		
	      if( (int)pt_type & XGL__HOM )
		TEC_FLOAT(tec,L_TEC_FPOINTABSW) = ((Xgl_pt_f3h *)vert)->w;
	      TEC_FLOAT(tec, L_TEC_FPOINTABSZ) = ((Xgl_pt_f3d *)vert)->z ;
	      TEC_FLOAT(tec, L_TEC_FPOINTABSY) = ((Xgl_pt_f3d *)vert)->y ;
	      TEC_FLOAT(tec, L_TEC_FPOINTABSX) = ((Xgl_pt_f3d *)vert)->x ;

	      if( pt_type & XGL__CLR )
	      {
		Xgl_usgn32 icolor;
		cmap->getColorMapper()(cmap,vcolor,&icolor,TRUE);
		hardware->setFcolor(icolor) ;
		cline_seg[0].x = vert->x; //get first point of segment
		cline_seg[0].y = vert->y;
		cline_seg[0].z = vert->z;
		cline_seg[1].z = vert->z;
		cline_seg[0].color = cline_seg[1].color = *vcolor;
		XGLI_INCR(vcolor,Xgl_color *,step);
	      } else {
		line_seg[0].x = vert->x; //get first point of segment
	        line_seg[0].y = vert->y;
	        line_seg[0].z = vert->z;
	        line_seg[1].z = vert->z;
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
		    do_draw_line( fbc) ;
		    if(pt_type & XGL__CLR) {
			cline_seg[0].x = cline_seg[1].x; //TODO make fast
			cline_seg[0].y = cline_seg[1].y;
			++iptr ;
			cline_seg[1].x = (float)iptr->x + cline_seg[0].x;
			cline_seg[1].y = (float)iptr->y + cline_seg[0].y;
		    } else {
			line_seg[0].x = line_seg[1].x; //TODO make fast
			line_seg[0].y = line_seg[1].y;
			++iptr ;
			line_seg[1].x = (float)iptr->x + line_seg[0].x;
			line_seg[1].y = (float)iptr->y + line_seg[0].y;
		    }
		  }
		}
	      }
	      XGLI_INCR(vert,Xgl_pt_f3d *,step);
	    }

	    //make sure tec is back to normal
	    tec[L_TEC_CLIPCHECK] = tec_save;

	    if( pt_type & XGL__CLR )		// reset marker color
	      hardware->setFcolor(markerColor);
	  }
	}

	return 1;   // Was successful
}
