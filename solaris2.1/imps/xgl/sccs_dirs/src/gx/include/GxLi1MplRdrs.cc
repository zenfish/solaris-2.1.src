/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)GxLi1MplRdrs.cc 1.10 92/10/27 SMI"	/* SOURCE */

#ifdef THREE_D
#   ifdef HOMOGENEOUS
#	define STORE_PT(pt, base)					\
	    w=pt[3]; z=pt[2]; y=pt[1]; x=pt[0];				\
	    TEC_FLOAT(base,3)=w; TEC_FLOAT(base,2)=z;			\
	    TEC_FLOAT(base,1)=y; TEC_FLOAT(base,0)=x;
#   else
#	define STORE_PT(pt, base)					\
	    z=pt[2]; y=pt[1]; x=pt[0];					\
	    TEC_FLOAT(base,2)=z; TEC_FLOAT(base,1)=y; TEC_FLOAT(base,0)=x;
#   endif
#else
#   ifdef HOMOGENEOUS
#	define STORE_PT(pt, base)					\
	    w=pt[2]; y=pt[1]; x=pt[0];					\
	    TEC_FLOAT(base,3)=w; TEC_FLOAT(base,2)=0.0;			\
	    TEC_FLOAT(base,1)=y; TEC_FLOAT(base,0)=x;
#   else
#	define STORE_PT(pt, base)					\
	    y=pt[1]; x=pt[0];						\
	    TEC_FLOAT(base,1)=y; TEC_FLOAT(base,0)=x;
#   endif
#endif

#ifdef THREE_D
    int XglDpCtx3dGx::FUNC_NAME(Xgli_api_point_data *point)
#else
    int XglDpCtx2dGx::FUNC_NAME(Xgli_api_point_data *point)
#endif
{

    // try to print out some kind of message to let the human figure out
    // what function we're in (the FUNC_NAME isn't expanded within the
    // string literal).

#   ifdef THREE_D
	TRACE("XglDpCtx3dGx::FUNC_NAME()");
	TRACE("THREE_D");
#   else
	TRACE("XglDpCtx2dGx::FUNC_NAME()");
	TRACE("not THREE_D");
#   endif
#   ifdef FBC_RENDERER
	TRACE("FBC_RENDERER");
#   else
	TRACE("not FBC_RENDERER");
#   endif
#   ifdef FBC_FLOAT
	TRACE("FBC_FLOAT");
#   else
	TRACE("not FBC_FLOAT");
#   endif
#   ifdef VERTEX_RENDERER
	TRACE("VERTEX_RENDERER");
#   else
	TRACE("not VERTEX_RENDERER");
#   endif
#   ifdef PATTERN_RENDERER
	TRACE("PATTERN_RENDERER");
#   else
	TRACE("not PATTERN_RENDERER");
#   endif
#   ifdef USE_CLIPPING
	TRACE("USE_CLIPPING");
#   else
	TRACE("not USE_CLIPPING");
#   endif

    Xgl_sgn32           num_pt_lists=point->num_pt_lists;
    Xgl_pt_list         *pl=point->pt_lists;
    Xgl_sgn32           pt_size = point->pt_size;
    Xgl_boolean         close_flag=point->close_flag;
    Xgl_sgn32           geom_offset=point->geom_offset;
    Xgl_sgn32           num_pts;
    float               *p;
    float               x, y;
#   ifdef THREE_D
	float		z;
#   endif
#   ifdef HOMOGENEOUS
	float		w;
#   endif
    int                 drawstat;
    int override_setup = 0;	//setup only for 1st override
    register GxAddr tec = getTecRenderAddress();
    register GxAddr fbc = hardware->getFbc();

//#   ifdef USE_CLIPPING
//	// re-connect to DGA
//	const Xgl_irect_list	&cliplist =
//		itfMgr->getDevice()->getDrawable()->getMergeClipList();
//	const Xgl_irect		*rect = cliplist.rects;
//	Xgl_usgn32		nrect = cliplist.num_irects;
//#   endif
#   ifdef VERTEX_RENDERER
	XglCmap             *cmap = dpDev->cMap; //get colormap
	Xgl_sgn32           type_clr = point->pt_type & XGL__CLR;
	Xgl_sgn32           type_flg = point->pt_type & XGL__FLG;
	char                *base_addr;
	Xgl_color           *vcolor;
	Xgl_usgn32          *vflag;
	Xgl_sgn32           color_offset=point->color_offset;
	Xgl_sgn32           flag_offset=point->flag_offset;
	Xgl_usgn32          icolor; //indexed color
#   endif
#   ifdef PATTERN_RENDERER
	if(linePatLength < 0) //TODO should this be done by dispatcher?
	    return 0; //can't be accelerated by Gx

	//line pattern offset. TODO is this rounded properly?
	Xgl_sgn32 poffset = (Xgl_sgn32)(linePattern->getActualOffset() + .5);

	if(lineIndex.fld.style == XGL_LINE_ALT_PATTERNED) { //alt patterned
	    hardware->setBcolor(acolor);
	    hardware->setRawRop((Xgl_usgn32)(L_FBC_ROP_PAT_REG | L_FBC_ROP_OPAQUE_STIPPLE));
	} else { //patterned
	    hardware->setBcolor(0); // zero alt color
	    hardware->setRawRop((Xgl_usgn32)(L_FBC_ROP_PAT_REG | L_FBC_ROP_TRANSPARENT));
	}
#   endif

#   ifdef VERTEX_RENDERER
	if(!type_clr)
	    hardware->setFcolor(lcolor); //no vertex color available
#   else
	hardware->setFcolor(lcolor);
#   endif

    do {
	if ((num_pts = pl->num_pts - 2) < 0) { pl++; continue; }

#	ifdef VERTEX_RENDERER
	    base_addr = (char*)pl->pts.f3d;
	    p         = (float*)     (base_addr + geom_offset);
	    vcolor    = (Xgl_color*) (base_addr + color_offset);
	    vflag     = (Xgl_usgn32*)(base_addr + flag_offset);
#	else
	    p = (float*)((char*) pl->pts.f3d + geom_offset);
#	endif
	pl++;

	// load in coords for first point
#	ifdef VERTEX_RENDERER
	    if (close_flag && (!type_flg || 
			       ((*vflag & XGL_DRAW_EDGE) &&
			       !(*vflag & XGL_EDGE_IS_INTERNAL)))) {
#	else
	    if (close_flag) {
#	endif
		float *last = (float *)XGLI_OFFSET(p, pt_size * (num_pts + 1));
#		ifdef FBC_RENDERER
#		    ifdef FBC_FLOAT
			fbc[L_FBC_ILINEABSY] = Xgl_usgn32(last[1] + .5);
			fbc[L_FBC_ILINEABSX] = Xgl_usgn32(last[0] + .5);
#		    else
			STORE_PT(last, fbc+L_FBC_ILINEABSX);
#		    endif
#		else
		    STORE_PT(last, tec);
#		endif
#		ifdef VERTEX_RENDERER
		//must use V0; this undoes increment in render loop
		XGLI_INCR(vcolor, Xgl_color*, -pt_size);
		XGLI_INCR(vflag, Xgl_usgn32*, -pt_size);
#		endif
		num_pts++;
	    } else {
#		ifdef FBC_RENDERER
#		    ifdef FBC_FLOAT
			fbc[L_FBC_ILINEABSY] = Xgl_usgn32(p[1] + .5);
			fbc[L_FBC_ILINEABSX] = Xgl_usgn32(p[0] + .5);
#		    else
			STORE_PT(p, fbc+L_FBC_ILINEABSX);
#		    endif
#		else
		    STORE_PT(p, tec);
#		endif
		XGLI_INCR(p, float*, pt_size);
		// don't need to increment vcolor or vflag because
		// it's done at the beginning of the inner loop
	    }

	//draw the line segments
	do {
	    do {
		// load in coords for next point
#		ifdef FBC_RENDERER
#		    ifdef FBC_FLOAT
			fbc[L_FBC_ILINEABSY] = Xgl_usgn32(p[1] + .5);
			fbc[L_FBC_ILINEABSX] = Xgl_usgn32(p[0] + .5);
#		    else
			STORE_PT(p, fbc+L_FBC_ILINEABSX);
#		    endif
#		else
		    STORE_PT(p, tec);
#		endif
		XGLI_INCR(p, float*, pt_size);
#		ifdef VERTEX_RENDERER
		    XGLI_INCR(vcolor, Xgl_color*, pt_size);
		    XGLI_INCR(vflag, Xgl_usgn32*, pt_size);
#		endif
		num_pts--;

#		ifdef CLIPMASK
		    if ((fbc[L_FBC_CLIPCHECK] & clipmask) == clipmask) {
			continue;
		    }
#		endif

#		ifdef VERTEX_RENDERER
		    if(type_flg && 
		       (!(*vflag & XGL_DRAW_EDGE) || 
			(*vflag & XGL_EDGE_IS_INTERNAL)))
			continue; //edge flag exists, but not set; don't draw

		    //do vertex color here
		    if(type_clr) {
			cmap->getColorMapper()(cmap, vcolor, &icolor, TRUE);
			hardware->setFcolor(icolor);
		    }
#		endif

#		ifdef PATTERN_RENDERER
		    //setup pattern register to draw patterned line
		    setLinePattern(poffset);
#		endif

#		ifdef USE_CLIPPING
		    Xgl_sgn32		nr=n_cliprects-1;
		    const Xgl_irect*	r=cliprects;

		    if (nr >= 0) {
			do {
			    fbc[L_FBC_CLIPMINX] = (Xgl_usgn32) r->xmin;
			    fbc[L_FBC_CLIPMAXX] = (Xgl_usgn32) r->xmax - 1;
			    fbc[L_FBC_CLIPMINY] = (Xgl_usgn32) r->ymin;
			    fbc[L_FBC_CLIPMAXY] = (Xgl_usgn32) r->ymax - 1;
			    drawstat = (int)fbc[L_FBC_DRAWSTATUS];

			    while (drawstat & L_FBC_FULL)
				drawstat = (int)fbc[L_FBC_DRAWSTATUS];
			    r++;
			    nr--;
			} while ((nr | drawstat) >= 0);
		    } else
			drawstat = 0;
#		else
		    drawstat = (int)fbc[L_FBC_DRAWSTATUS];
#		endif
	    } while ((drawstat | num_pts) >= 0);

	    while (drawstat & L_FBC_FULL)
		drawstat = (int)fbc[L_FBC_DRAWSTATUS];

	    if (drawstat < 0) {
		linePtList.pt_type = point->pt_type;
		XGLI_DECR(p, float*, pt_size);	//cause we already incremented
					//to the next point, so back up
		linePtList.pts.f3d = (Xgl_pt_f3d*)XGLI_OFFSET(p, -pt_size);

		int successfully_rendered=0;
#		ifndef USE_CLIPPING

		    // try to clip in sw and then render in hw
		    // right now, only handles one pre-loaded clip rectangle

		    hardware->restoreGxStatus(tec_clipcheck);
#		    ifdef THREE_D
#		        ifdef FBC_RENDERER
			    successfully_rendered =
				lineClip2d(cliprects, drawstat);
#		        else
			    successfully_rendered =
				lineClip3d((Xgl_pt_f3h*)linePtList.pts.f3d,
					   (int)pt_size,
					   linePtList.pt_type & XGL__HOM,
					   cliprects,
					   drawstat);
#		        endif
#		    else
			successfully_rendered = lineClip2d(cliprects, drawstat);
#		    endif
#		endif

		hardware->restoreGxStatus(tec_clipcheck);

		if (!successfully_rendered) {
		    TRACE("Unable to render through hardware");
		    if(!override_setup){
			override_setup = 1;
			linePtList.pt_type = point->pt_type;
			linePdata.setApiData(1,NULL,NULL,NULL,&linePtList,
					     NULL);
		    }
		    itfMgr->li1MultiPolyline(&linePdata, TRUE, FALSE);
		    // TODO: is this 3d only???
		    hardware->restoreGxStatus(tec_clipcheck);
		    //TODO: do we really need to do this a 2nd time?  Depends
		    //  on whether we are sure the lower level won't
		    //  leave hanging exceptions.
		}

		if(num_pts >= 0){
		    //reload last point thru FBC or TEC, depending on which we
		    //  are using.  Needed only for chained objects (polylines
		    //  and tri-strips).  But not needed if num_pts<0 
		    //  (end of current chain)
#		    ifdef FBC_RENDERER
#			ifdef FBC_FLOAT
			    fbc[L_FBC_ILINEABSY] = Xgl_usgn32(p[1] + .5);
			    fbc[L_FBC_ILINEABSX] = Xgl_usgn32(p[0] + .5);
#			else
			    STORE_PT(p, fbc+L_FBC_ILINEABSX);
#			endif
#		    else
			STORE_PT(p, tec);
#		    endif
		    XGLI_INCR(p, float*, pt_size);  //undo the XGLI_DECR above
		}
	    }

	} while (num_pts >= 0);
    } while (--num_pt_lists > 0);

    return 1; //successful completion
}
