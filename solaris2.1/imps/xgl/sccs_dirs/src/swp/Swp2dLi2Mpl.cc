/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp2dLi2Mpl.cc	1.19	92/10/23 SMI"

#include "xgli/utils.h"
#include "xgli/Context2d.h"
#include "xgli/ItfMgr2d.h"
#include "xgli/LinePattern.h"
#include "SwpCtx2dDef.h" 
#include "Swp2dLRend.h"

extern void XgliWideLine(Xgli_lspan_group*, Xgli_point_list*, Xgl_usgn32,
	 Xgl_usgn32, Xgl_line_cap, Xgl_line_join, float, Xgl_boolean, 
	 Xgl_boolean, Xgl_usgn32, Xgl_usgn32);
extern void XgliWideDash(Xgli_lspan_group*, Xgli_point_list*, Xgl_usgn32,
	 const float*, int, Xgl_usgn32, Xgl_usgn32, Xgl_usgn32, Xgl_line_cap, 
	 Xgl_line_join, float, Xgli_lspan_group*, Xgl_lpat_style, Xgl_usgn32, 
	 Xgl_boolean, Xgl_boolean, Xgl_usgn32, Xgl_usgn32);
extern void XgliSortSpans(Xgli_lspan_group*, Xgli_span_list_2d*);
extern void XgliCombineSpans(Xgli_lspan_group*, Xgli_span_list_2d*);

int XglSwpCtx2dDef::li2MultiPolyline(XglPrimData* pd,
                                     Xgl_boolean  do_retained)
{
    TRACE("XglSwpCtx2dDef::li2MultiPolyline");

    XglLevel* level = pd->getCurrentLevelData();

    Xgli_point_list*     pl = level->getPointLists();
    Xgl_boolean		 closed = (Xgl_boolean)(pd->getProcessFlags() & XGLI_CLOSE_FLAG);
    Xgl_usgn32		 pttype = pl->pt_type;
    Xgl_usgn32           npl = level->getNumPointLists();
    Xgl_usgn32           npts;
    Xgl_usgn32           step = pl->geom_ptr.step_size;
    Xgl_pt_i2d*          p;
    const XglStrokeGroup* sgrp = ctx->getCurrentStroke();
    Xgl_color 	 	 acolor = sgrp->getAltColor();
    Xgli_vector_2d	 vector;
    Xgli_vector_control_2d      vcontrol;
    Xgl_usgn32		 lwidth, offset, lastnpix;

    if(npl == 0)
	return(1);

    if((lwidth = (Xgl_usgn32)(sgrp->getWidthScaleFactor())) < 2) {
	if((vcontrol.line_style_info.line_style = 
				sgrp->getStyle()) == XGL_LINE_SOLID){
	    itfMgr->li3SetVectorControl(vcontrol);
	    if(sgrp->getColorSelector() == XGL_LINE_COLOR_CONTEXT ||
	       !(pttype & XGL__CLR)) { // use context line color
    	        Xgl_color  lcolor = sgrp->getColor();

		if(pttype & XGL__FLG) { // vertex flag present
		    Xgl_usgn32 *f, fstep;
		    Xgl_usgn32 flagmask = sgrp->getFlagMask();
		    Xgl_usgn32 expflag = sgrp->getExpectedFlagValue();

                    for (; npl--; pl++) {
                        npts = pl->current_num_points;
			if(npts < 2) continue;
                        p = (Xgl_pt_i2d*) pl->geom_ptr.base_ptr;
                        f = (Xgl_usgn32*) pl->flag_ptr.base_ptr;
		        fstep = pl->flag_ptr.step_size;
			// backward looking
                        XGLI_INCR(f, Xgl_usgn32*, fstep); 
	    		vector.draw_last_pixel = FALSE;
			
                        while (--npts) {
			    if((*f & flagmask) == expflag) {
			        if(npts == 1 && !closed)
	    			    vector.draw_last_pixel = TRUE;
		                vector.p1 = p;
                                XGLI_INCR(p, Xgl_pt_i2d*, step); 
                                XGLI_INCR(f, Xgl_usgn32*, fstep); 
		                vector.p2 = p;
		                itfMgr->li3Vector(&vector, &lcolor, do_retained);
			    }
			    else{
                                XGLI_INCR(p, Xgl_pt_i2d*, step); 
                                XGLI_INCR(f, Xgl_usgn32*, fstep); 
			    }
                        }
			if(closed)
                            if((*(f = (Xgl_usgn32*) pl->flag_ptr.base_ptr) & 
				 flagmask) == expflag) {
                                vector.p1 = p;
                                vector.p2 = (Xgl_pt_i2d*)pl->geom_ptr.base_ptr;
                                itfMgr->li3Vector(&vector, &lcolor, do_retained);
                            }
	            }
		}
		else { // context color, no vertex flag
                    for (; npl--; pl++) { 
                        npts = pl->current_num_points;
			if(npts < 2) continue;
                        p = (Xgl_pt_i2d*) pl->geom_ptr.base_ptr;
	    		vector.draw_last_pixel = FALSE;
                        while (--npts) {  
			    if(npts == 1 && !closed)
	    			vector.draw_last_pixel = TRUE;
                            vector.p1 = p;
                            XGLI_INCR(p, Xgl_pt_i2d*, step);
                            vector.p2 = p;
                            itfMgr->li3Vector(&vector, &lcolor, do_retained);
                        }
                        if(closed) {
                           vector.p1 = p;    
                           vector.p2 = (Xgl_pt_i2d*)pl->geom_ptr.base_ptr;
                           itfMgr->li3Vector(&vector, &lcolor, do_retained);
                        }   
                    }    
		}
	    }
	    else { // vertex color present, no vertex flag. 
                for (; npl--; pl++) {
                    npts = pl->current_num_points;
		    if(npts < 2) continue;
                    p = (Xgl_pt_i2d*) pl->geom_ptr.base_ptr;
		    Xgl_color* lcolor = (Xgl_color*) pl->color_ptr.base_ptr;
		    Xgl_usgn32 cstep = pl->color_ptr.step_size;
	    	    vector.draw_last_pixel = FALSE;
                    while (--npts) {
			if(npts == 1 && !closed)
	    		    vector.draw_last_pixel = TRUE;
                        vector.p1 = p;
                        XGLI_INCR(p, Xgl_pt_i2d*, step);
                        XGLI_INCR(lcolor, Xgl_color*, cstep);
                        vector.p2 = p;
                        itfMgr->li3Vector(&vector, lcolor, do_retained);
                    } // while npts
                    if(closed) {
                        vector.p1 = p;    
                        vector.p2 = (Xgl_pt_i2d*)pl->geom_ptr.base_ptr;
			lcolor = (Xgl_color*) pl->color_ptr.base_ptr;
                        itfMgr->li3Vector(&vector, lcolor, do_retained);
                    }   
	        } // for npl
	    }
	}
	else{ // patterned line
	    XglLinePattern *pat; 
	    vcontrol.line_style_info.pattern = pat = sgrp->getPattern();
	    const float* pattern = pat->getActualData();
	    Xgl_lpat_style dstyle = pat->getStyle();
	    Xgl_lpat_bal_dash bdash = pat->getBalancedDash();
	    int dashlen = (int)pat->getLength();
	    int doffset = (int)pat->getOffset();
	    Xgl_usgn32 patsize = pat->getActualDataSize();

	    vcontrol.line_style_info.alt_color = &acolor;
	    itfMgr->li3SetVectorControl(vcontrol);

            if(sgrp->getColorSelector() == XGL_LINE_COLOR_CONTEXT ||
               !(pttype & XGL__CLR)) { // use context line color
                Xgl_color  lcolor = sgrp->getColor();

                if(pttype & XGL__FLG) { // vertex flag present
                    Xgl_usgn32 *f, fstep;
		    Xgl_usgn32 flagmask = sgrp->getFlagMask();
		    Xgl_usgn32 expflag = sgrp->getExpectedFlagValue();

            	    for (; npl--; pl++) {
                	npts = pl->current_num_points;
		        if(npts < 2) continue;
			if(dstyle == XGL_LPAT_FIXED_OFFSET)
			    vector.pat_offset = doffset;
			else
			    // TODO: line pattern balancing
			    vector.pat_offset = 0;
	        	    // vector.pat_offset = pl->ptn_first;

			vector.draw_last_pixel = FALSE;
                	p = (Xgl_pt_i2d*) pl->geom_ptr.base_ptr;
			f = (Xgl_usgn32*) pl->flag_ptr.base_ptr;
                        fstep = pl->flag_ptr.step_size;
                        XGLI_INCR(f, Xgl_usgn32*, fstep);

                	while (--npts) {
			    if((*f & flagmask) == expflag) {
		    	        vector.p1 = p;
                                XGLI_INCR(p, Xgl_pt_i2d*, step);
                                XGLI_INCR(f, Xgl_usgn32*, fstep);
		                vector.p2 = p;
		                if(npts == 1 && !closed)
		                    vector.draw_last_pixel = TRUE;

		                lastnpix = itfMgr->li3Vector(&vector, &lcolor, 
						do_retained);
    				if(dstyle == XGL_LPAT_FIXED_OFFSET || npts > 2 
				   || closed)
				    XGLI_CALC_PAT_OFFSET(dstyle, bdash, 
				     pattern, lastnpix, dashlen, vector)
    				else 
				  // Last segment(maybe clipped) when npts = 2
					// TODO: line pattern balancing
				 	vector.pat_offset = 0;
				        //vector.pat_offset = pl->ptn_last;
                            }
			    else {
                                XGLI_INCR(p, Xgl_pt_i2d*, step);
                                XGLI_INCR(f, Xgl_usgn32*, fstep);
				vector.pat_offset = 0;
			    }
			}
			if(closed)
                            if((*(Xgl_usgn32*) pl->flag_ptr.base_ptr & flagmask)
				 == expflag) {
                                vector.p1 = p;
                                vector.p2 = (Xgl_pt_i2d*)pl->geom_ptr.base_ptr;
                                itfMgr->li3Vector(&vector, &lcolor, do_retained);
                            }
                    }
	        }
		else {
            	    for (; npl--; pl++) {
                	npts = pl->current_num_points;
		        if(npts < 2) continue;
			if(dstyle == XGL_LPAT_FIXED_OFFSET)
			    vector.pat_offset = doffset;
			else
			    // TODO: line pattern balancing
			    vector.pat_offset = 0;
	        	    // vector.pat_offset = pl->ptn_first;

                	p = (Xgl_pt_i2d*) pl->geom_ptr.base_ptr;
			vector.draw_last_pixel = FALSE;

                	while (--npts) {
		    	    vector.p1 = p;
                            XGLI_INCR(p, Xgl_pt_i2d*, step);
		            vector.p2 = p;
		            if(npts == 1 && !closed)
		                vector.draw_last_pixel = TRUE;

		            lastnpix = itfMgr->li3Vector(&vector, &lcolor, 
								do_retained);
    			    if(dstyle == XGL_LPAT_FIXED_OFFSET || npts > 2 || 
				closed)
				XGLI_CALC_PAT_OFFSET(dstyle, bdash, 
				    pattern, lastnpix, dashlen, vector)
    			    else 
				// Last segment(maybe clipped) when npts = 2
				    // TODO: line pattern balancing
				    vector.pat_offset = 0;
				    //vector.pat_offset = pl->ptn_last;
                        }
			if(closed) {
                            vector.p1 = p;
                            vector.p2 = (Xgl_pt_i2d*)pl->geom_ptr.base_ptr;
                            itfMgr->li3Vector(&vector, &lcolor, do_retained);
                        }
		    }
		}
	    }
	    else {
                for (; npl--; pl++) {
                    npts = pl->current_num_points;
		    if(npts < 2) continue;
		    if(dstyle == XGL_LPAT_FIXED_OFFSET)
			vector.pat_offset = doffset;
		    else
			// TODO: line pattern balancing
			vector.pat_offset = 0;
	            	// vector.pat_offset = pl->ptn_first;
                    p = (Xgl_pt_i2d*) pl->geom_ptr.base_ptr;
                    Xgl_color* lcolor = (Xgl_color*) pl->color_ptr.base_ptr;
                    Xgl_usgn32 cstep = pl->color_ptr.step_size;
		    vector.draw_last_pixel = FALSE;

                    while (--npts) {
		        vector.p1 = p;
                        XGLI_INCR(p, Xgl_pt_i2d*, step);
			XGLI_INCR(lcolor, Xgl_color*, cstep);
		        vector.p2 = p;
		        if(npts == 1 && !closed)
		                vector.draw_last_pixel = TRUE;

		        lastnpix = itfMgr->li3Vector(&vector, lcolor, 
								do_retained);
    			if(dstyle == XGL_LPAT_FIXED_OFFSET || npts > 1 ||
			   closed)
			    XGLI_CALC_PAT_OFFSET(dstyle, bdash, 
				    pattern, lastnpix, dashlen, vector)
    			else 
			    // Last segment(maybe clipped) when npts = 2
				// TODO: line pattern balancing
				vector.pat_offset = 0;
			        //vector.pat_offset = pl->ptn_last;
                    }
		    if(closed) {
                        vector.p1 = p;
                        vector.p2 = (Xgl_pt_i2d*)pl->geom_ptr.base_ptr;
                        lcolor = (Xgl_color*) pl->color_ptr.base_ptr;
                        itfMgr->li3Vector(&vector, lcolor, do_retained);
                    }
		}
	    }
	}
    }    
    else {
	Xgli_lspan_group	spangrp;
	Xgli_span_list_2d 	spanlist;
        Xgli_lspan_group   altspangrp;
        Xgli_span_list_2d   altspanlist;
	Xgli_span_control_2d   span_control;
        Xgl_color  lcolor = sgrp->getColor();
	Xgl_boolean use_ctx_color = FALSE;
	Xgl_boolean drawn = FALSE;

	span_control.fill_style_info.fill_style = XGL_SURF_FILL_SOLID;

	itfMgr->li3SetSpanControl(span_control);
	if(sgrp->getStyle() == XGL_LINE_SOLID){
	    spangrp.span_groups = (Xgli_span_list_group*)
						new Xgli_span_list_group[npl];
	    spangrp.num_groups = npl;
	    spangrp.ymin = 10000;
	    spangrp.ymax = 0;
	    spanlist.spans = NULL;
	    spanlist.num_spans = 0;

	    if(sgrp->getColorSelector() == XGL_LINE_COLOR_CONTEXT ||
	       !(pttype & XGL__CLR))  // use context line color
		use_ctx_color = TRUE;

            for(int i = 0; i < npl; i++, pl++) {
                npts = pl->current_num_points;
		if(npts > 1) {
		    drawn = TRUE;
		    if(closed) npts++;
		    spangrp.span_groups[i].num_lists = npts - 1;
		    spangrp.span_groups[i].span_lists = spangrp.curr_spanlist =
			(Xgli_span_list_2d*) new Xgli_span_list_2d[npts-1];
		    XgliWideLine(&spangrp, pl, step, lwidth, sgrp->getCap(), 
			sgrp->getJoin(), sgrp->getMiterLimit(), closed, 
			use_ctx_color, sgrp->getFlagMask(), 
			sgrp->getExpectedFlagValue());
		}
		else {
		    spangrp.span_groups[i].num_lists = 0;
		    spangrp.span_groups[i].span_lists = NULL;
		}
	    }
	}
	else if(sgrp->getStyle() == XGL_LINE_PATTERNED) {
	    XglLinePattern *pat = sgrp->getPattern();
	    const float* pat_info = pat->getActualData();
	    Xgl_usgn32 patsize = pat->getActualDataSize();
	    Xgl_lpat_style dstyle = pat->getStyle(); 
	    int doffset = (int)pat->getOffset();

  	    if(dstyle == XGL_LPAT_FIXED_OFFSET)
		offset = doffset;
	    else
		// TODO: line pattern balancing
		vector.pat_offset = 0;
	        // offset = pl->ptn_first;
	    for(int i = 0; offset > (Xgl_usgn32)(pat_info[i]); i++)
		offset -= pat_info[i];
	    spangrp.span_groups = (Xgli_span_list_group*)
                                                new Xgli_span_list_group[npl];
            spangrp.num_groups = npl;
            spangrp.ymin = 10000;
            spangrp.ymax = 0;
	    spanlist.spans = NULL;
	    spanlist.num_spans = 0;

	    if(sgrp->getColorSelector() == XGL_LINE_COLOR_CONTEXT ||
	       !(pttype & XGL__CLR))  // use context line color
		use_ctx_color = TRUE;

            for(int j = 0; j < npl; j++, pl++) {
		// TODO: line pattern balancing
		pl->ptn_last = 0;
                npts = pl->current_num_points;
		if(npts > 1) {
		    drawn = TRUE;
		    if(closed) npts++;
		    spangrp.span_groups[j].num_lists = npts - 1;
                    spangrp.span_groups[j].span_lists = spangrp.curr_spanlist =
                        (Xgli_span_list_2d*) new Xgli_span_list_2d[npts-1];
                    XgliWideDash(&spangrp, pl, step, pat_info, (int)patsize, 
			(Xgl_usgn32)i, offset, lwidth, sgrp->getCap(), 
			sgrp->getJoin(), sgrp->getMiterLimit(),
			NULL, dstyle, pl->ptn_last, closed, 
			use_ctx_color, sgrp->getFlagMask(), 
			sgrp->getExpectedFlagValue());
		}
		else {
		    spangrp.span_groups[j].num_lists = 0;
		    spangrp.span_groups[j].span_lists = NULL;
		}
	    }
	}
	else {
            XglLinePattern *pat = sgrp->getPattern();
            const float* pat_info = pat->getActualData();
            Xgl_usgn32 patsize = pat->getActualDataSize();
	    Xgl_lpat_style dstyle = pat->getStyle(); 
	    int doffset = (int)pat->getOffset();

  	    if(dstyle == XGL_LPAT_FIXED_OFFSET)
		offset = doffset;
	    else
		// TODO: line pattern balancing
		vector.pat_offset = 0;
                // offset = pl->ptn_first;
            for(int i = 0; offset > (Xgl_usgn32)(pat_info[i]); i++)
               offset -= pat_info[i];
            spangrp.span_groups = (Xgli_span_list_group*)
                                         new Xgli_span_list_group[npl];
            spangrp.num_groups = npl;
            spangrp.ymin = 10000;
            spangrp.ymax = 0;
            spanlist.spans = NULL;
            spanlist.num_spans = 0;
            altspangrp.span_groups = (Xgli_span_list_group*)
                                         new Xgli_span_list_group[npl];
            altspangrp.num_groups = npl;
            altspangrp.ymin = 10000;
            altspangrp.ymax = 0;
            altspanlist.spans = NULL;
            altspanlist.num_spans = 0;

	    if(sgrp->getColorSelector() == XGL_LINE_COLOR_CONTEXT ||
	       !(pttype & XGL__CLR))  // use context line color
		use_ctx_color = TRUE;

            for(int j = 0; j < npl; j++, pl++) {
		// TODO: line pattern balancing
		pl->ptn_last = 0;
                npts = pl->current_num_points;
		if(npts > 1) {
		    drawn = TRUE;
		    if(closed) npts++;
		    spangrp.span_groups[j].num_lists = npts - 1;
                    spangrp.span_groups[j].span_lists = spangrp.curr_spanlist =
                        (Xgli_span_list_2d*) new Xgli_span_list_2d[npts-1];
		    altspangrp.span_groups[j].num_lists = npts - 1;
                    altspangrp.span_groups[j].span_lists = 
			altspangrp.curr_spanlist =
                        (Xgli_span_list_2d*) new Xgli_span_list_2d[npts-1];
                    XgliWideDash(&spangrp, pl, step, pat_info, (int)patsize,
                        (Xgl_usgn32)i, offset, lwidth, sgrp->getCap(),
                        sgrp->getJoin(), sgrp->getMiterLimit(),
                        &altspangrp, pat->getStyle(), pl->ptn_last, closed, 
			use_ctx_color, sgrp->getFlagMask(), 
			sgrp->getExpectedFlagValue());
		}
		else {
		    spangrp.span_groups[j].num_lists = 0;
		    spangrp.span_groups[j].span_lists = NULL;
		    altspangrp.span_groups[j].num_lists = 0;
		    altspangrp.span_groups[j].span_lists = NULL;
		}
            }
	}
	if(!drawn){
	    if(sgrp->getStyle() == XGL_LINE_ALT_PATTERNED) {
		delete spangrp.span_groups;
		delete altspangrp.span_groups;
		delete spanlist.spans;
		delete altspanlist.spans;
	    }
	    else{
		delete spangrp.span_groups;
		delete spanlist.spans;
	    }
	}
	else {
            switch(ctx->getRop()) {
	    case XGL_ROP_CLEAR:
	    case XGL_ROP_AND:
            case XGL_ROP_COPY:
            case XGL_ROP_AND_INVERTED:
            case XGL_ROP_NOOP:
            case XGL_ROP_OR:
            case XGL_ROP_COPY_INVERTED:
            case XGL_ROP_OR_INVERTED:
            case XGL_ROP_SET:
		if(sgrp->getStyle() == XGL_LINE_ALT_PATTERNED) {
                    XgliCombineSpans(&spangrp, &spanlist);
                    XgliCombineSpans(&altspangrp, &altspanlist);
		    if(use_ctx_color){
                        itfMgr->li3MultiSpan(&altspanlist, &acolor, 
								do_retained);
                        itfMgr->li3MultiSpan(&spanlist, &lcolor, do_retained);
		    }
		    else {
                        itfMgr->li3MultiSpan(&altspanlist, &acolor, 
								do_retained);
                        itfMgr->li3MultiSpan(&spanlist, NULL, do_retained);
		    }
                    delete spanlist.spans;
                    delete altspanlist.spans;
		}
		else {
                    XgliCombineSpans(&spangrp, &spanlist);
		    if(use_ctx_color)
                        itfMgr->li3MultiSpan(&spanlist, &lcolor, do_retained);
		    else
                        itfMgr->li3MultiSpan(&spanlist, NULL, do_retained);
                    delete spanlist.spans;
		}
		break;
            case XGL_ROP_AND_REVERSE:
            case XGL_ROP_XOR:
            case XGL_ROP_NOR:
            case XGL_ROP_EQUIV:
            case XGL_ROP_INVERT:
            case XGL_ROP_OR_REVERSE:
            case XGL_ROP_NAND:
		if(sgrp->getStyle() == XGL_LINE_ALT_PATTERNED){
                    XgliSortSpans(&altspangrp, &altspanlist);
                    XgliSortSpans(&spangrp, &spanlist);
		    if(use_ctx_color) {
                        itfMgr->li3MultiSpan(&altspanlist, &acolor, 
								do_retained);
                        itfMgr->li3MultiSpan(&spanlist, &lcolor, do_retained);
		    }
		    else {
                        itfMgr->li3MultiSpan(&altspanlist, &acolor, 
								do_retained);
                        itfMgr->li3MultiSpan(&spanlist, NULL, do_retained);
		    }
                    delete spanlist.spans;
                    delete altspanlist.spans;
		}
		else {
                    XgliSortSpans(&spangrp, &spanlist);  
		    if(use_ctx_color)
                        itfMgr->li3MultiSpan(&spanlist, &lcolor, do_retained);
		    else
                        itfMgr->li3MultiSpan(&spanlist, NULL, do_retained);
                    delete spanlist.spans;
		}
		break;
           }
	}
    }

    return 1;
}


