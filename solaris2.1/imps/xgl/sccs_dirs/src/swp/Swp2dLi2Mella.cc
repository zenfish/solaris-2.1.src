/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp2dLi2Mella.cc	1.17	92/10/27 SMI"

#include <math.h>
#include "xgli/Context2d.h"
#include "xgli/ItfMgr2d.h"
#include "SwpCtx2dDef.h" 
#include "xgli/ConicData2d.h"
#include "Swp2dLRend.h"
#include "xgli/LinePattern.h"
#include "xgli/utils.h"

void polyFillArc(int, Xgli_arc*, Xgl_arc_fill_style, Xgli_span_list_2d*,
            XglItfMgr2d*, const Xgl_color*, Xgl_boolean);

void polyArc(int, Xgli_arc*, Xgl_usgn32, Xgl_line_style, Xgl_line_join,
    Xgl_line_cap, float, int, int, const float*, XglLinePattern*, 
    Xgl_arc_fill_style, XglItfMgr2d*, Xgl_boolean, Xgli_span_list_2d*, 
    const Xgl_color*, const Xgl_color*);

int XglSwpCtx2dDef::li2MultiEllipticalArc(XglConicData2d* cd,
                                          Xgl_boolean     do_retained)
{
    XglConicList2d*     conic_list;
    int                 num_arcs;      // number of circles
    int			i;
    Xgl_pt_flag_f2d*    center;
    Xgl_usgn32*         major_axis;
    Xgl_usgn32*         minor_axis;
    float*              start_angle; 
    float*              stop_angle;
    float*              rot_angle;
    Xgl_usgn32          center_step, major_axis_step, minor_axis_step,
                        start_angle_step, stop_angle_step, rot_angle_step;
    Xgl_arc_fill_style  arc_fill_style = ctx->getArcFillStyle();
    const Xgl_color&    surf_color = ctx->getSurfFrontColor();
    Xgl_surf_fill_style surf_fill_style = ctx->getSurfFrontFillStyle();
    Xgl_boolean         edge_flag = ctx->getSurfEdgeFlag();
    Xgli_span_control_2d span_control;
    const XglStrokeGroup* sgrp = ctx->getCurrentStroke();
    Xgli_arc            *arcs;
    Xgli_pointer*	ptr;


    Xgl_usgn32 level = cd->getCurrentLevel();
    conic_list = cd->getLevelData(level);
    num_arcs = (int)(conic_list->getNumConics());

    ptr = conic_list->getCenterPtr();
    center = (Xgl_pt_flag_f2d *)ptr->base_ptr;
    center_step = ptr->step_size;
 
    ptr = conic_list->getMajorAxisPtr();
    major_axis = (Xgl_usgn32 *)ptr->base_ptr;
    major_axis_step = ptr->step_size;
 
    ptr = conic_list->getMinorAxisPtr();
    minor_axis = (Xgl_usgn32 *)ptr->base_ptr;
    minor_axis_step = ptr->step_size;

    ptr = conic_list->getStartAnglePtr();
    start_angle = (float *)ptr->base_ptr;
    start_angle_step = ptr->step_size;
 
    ptr = conic_list->getStopAnglePtr();
    stop_angle = (float *)ptr->base_ptr;
    stop_angle_step = ptr->step_size;
 
    ptr = conic_list->getRotAnglePtr();
    rot_angle = (float *)ptr->base_ptr;
    rot_angle_step = ptr->step_size;

    for(i = 0; i < num_arcs; i++) {
        if (!XGLI_EQUAL_ZERO(*rot_angle, XGLI_ANGULAR_TOLERANCE) &&
	    !XGLI_EQUAL_ZERO(*rot_angle - M_PI/2.0, XGLI_ANGULAR_TOLERANCE))
                goto PITTEWAY;
	else
		XGLI_INCR(rot_angle, float*, rot_angle_step);
    }

    ptr = conic_list->getRotAnglePtr();
    rot_angle = (float *)ptr->base_ptr;

    arcs = new Xgli_arc[num_arcs];

    for(i = 0; i < num_arcs; i++){
	if (XGLI_EQUAL_ZERO(*rot_angle, XGLI_ANGULAR_TOLERANCE)) {
	    arcs[i].x = (int)(center->x - *major_axis);
	    arcs[i].y = (int)(center->y - *minor_axis);
	    arcs[i].width = (int)(2 * (*major_axis));
	    arcs[i].height = (int)(2 * (*minor_axis));
	}
	else {
	    arcs[i].x = (int)(center->x - *minor_axis);
	    arcs[i].y = (int)(center->y - *major_axis);
	    arcs[i].width = (int)(2 * (*minor_axis));
	    arcs[i].height = (int)(2 * (*major_axis));
	}
	if(XGLI_EQUAL_ZERO(*start_angle, XGLI_ANGULAR_TOLERANCE)) 
		*start_angle = 0.0;
	{
	    float  temp;

            arcs[i].angle1 = (short)(64 * 180.0 / M_PI * (*start_angle));
	    temp = *stop_angle - *start_angle;
	    if (temp < 0.0)
		temp += 2.0 * M_PI;
            arcs[i].angle2 = (short)(64 * 180.0 / M_PI * temp);
	}
        arcs[i].flag = center->flag;
        XGLI_INCR(center, Xgl_pt_flag_f2d*, center_step);
        XGLI_INCR(major_axis, Xgl_usgn32*, major_axis_step);
        XGLI_INCR(minor_axis, Xgl_usgn32*, major_axis_step);
        XGLI_INCR(start_angle, float*, start_angle_step);
        XGLI_INCR(stop_angle, float*, stop_angle_step);
    }
    if(arc_fill_style == XGL_ARC_OPEN) {
        XglLinePattern *pat = sgrp->getPattern();
        span_control.fill_style_info.fill_style = XGL_SURF_FILL_SOLID;
        itfMgr->li3SetSpanControl(span_control);
        Xgl_line_style lineStyle = sgrp->getStyle();
        polyArc(num_arcs, arcs, (int)(sgrp->getWidthScaleFactor()),
                sgrp->getStyle(), sgrp->getJoin(), sgrp->getCap(),
                sgrp->getMiterLimit(), (int)(pat->getOffset()),
                (int)(pat->getDataSize()), pat->getActualData(),
		pat, arc_fill_style, itfMgr, do_retained, &spanList, 
		&(sgrp->getColor()), &(sgrp->getAltColor()));
	delete arcs;
        return 1;
    }

    switch(surf_fill_style) {
        case XGL_SURF_FILL_HOLLOW:
            span_control.fill_style_info.fill_style = XGL_SURF_FILL_SOLID;
            itfMgr->li3SetSpanControl(span_control);
            polyArc(num_arcs, arcs, 0, XGL_LINE_SOLID, XGL_JOIN_MITER, 
		    XGL_CAP_BUTT, 0.0, 0, 0, NULL, NULL, arc_fill_style, 
		    itfMgr, do_retained, &spanList, &surf_color, NULL);
            break;
        case XGL_SURF_FILL_STIPPLE:
        case XGL_SURF_FILL_OPAQUE_STIPPLE:
        case XGL_SURF_FILL_PATTERN:
            span_control.fill_style_info.fill_raster =
                                                ctx->getSurfFrontFpat();
            span_control.fill_style_info.offset =
                                                ctx->getSurfFrontFpatPosition();        case XGL_SURF_FILL_SOLID:                
            span_control.fill_style_info.fill_style = surf_fill_style;
            itfMgr->li3SetSpanControl(span_control);
            polyFillArc(num_arcs, arcs, arc_fill_style, &spanList, itfMgr,
                        &surf_color, do_retained);
            break;
	case XGL_SURF_FILL_EMPTY:
	    break;
    }
    if(edge_flag) {
        const Xgl_color&  alt_edge_color = ctx->getEdgeAltColor();
        const Xgl_color&  edge_color = ctx->getEdgeColor();
        XglLinePattern*   pat = ctx->getEdgePattern();
        Xgl_line_style    edge_style = ctx->getEdgeStyle();
        float             edge_width = ctx->getEdgeWidthScaleFactor();
 
        span_control.fill_style_info.fill_style = XGL_SURF_FILL_SOLID;
        itfMgr->li3SetSpanControl(span_control);
        for(int i = 0; i < num_arcs; i++) {
            if(arcs[i].flag){
                polyArc(1, &(arcs[i]), edge_width, edge_style, XGL_JOIN_DEVICE,
                    XGL_CAP_BUTT, 10.0, (int)(pat->getOffset()), 
		    (int)(pat->getDataSize()), pat->getActualData(), 
		    pat, arc_fill_style, itfMgr, do_retained, &spanList, 
		    &edge_color, &alt_edge_color);
            }
        }
    }    
    delete arcs;
    return 1;

PITTEWAY:
    XglPrimData         primData;
    Xgli_point_list     prim_pl;
    Xgl_pt_list         pl;
    XglLevel*           plevel;

    ptr = conic_list->getRotAnglePtr();
    rot_angle = (float *)ptr->base_ptr;
    for(i = 0; i < num_arcs; i++) {
	{
            prim_pl.current_num_points = 0;
            pl.num_pts = 0;
            pl.pt_type = XGL_PT_FLAG_I2D;
            Xgl_usgn32 max_num_pts = (Xgl_usgn32) (5.0 * sqrt(*major_axis * 
                                *major_axis + *minor_axis * *minor_axis));
            pl.pts.flag_i2d = (Xgl_pt_flag_i2d*) 
                        new Xgl_pt_flag_i2d[max_num_pts];
            prim_pl.pt_type = XGL_PT_FLAG_I2D;
            prim_pl.geom_ptr.step_size = sizeof(Xgl_pt_flag_i2d);
            prim_pl.flag_ptr.step_size = sizeof(Xgl_pt_flag_i2d);
            prim_pl.flag_ptr.base_ptr = prim_pl.flag_ptr.current_ptr =
                                                &(pl.pts.flag_i2d[0].flag);
            prim_pl.geom_ptr.base_ptr = prim_pl.geom_ptr.current_ptr =
                                                &(pl.pts.flag_i2d[0].x);
	    primData.initL0();
            primData.newLevel(FALSE);
            plevel = primData.getCurrentLevel();
            plevel->setNumPointLists(1);
            plevel->setPointLists(&prim_pl);
            plevel->setInitialized(TRUE); 
            Xgli_facet_list* fl = plevel->getFacetList();
            fl->facet_type = XGL_FACET_NONE;
            createEllipticalArc(center, (int)*major_axis, (int)*minor_axis, 
		*rot_angle, *start_angle, *stop_angle, &prim_pl);
            if((*stop_angle - *start_angle) < M_PI * 2)
            if(arc_fill_style == XGL_ARC_SECTOR) {
                prim_pl.current_num_points += 1;
                ((Xgl_pt_flag_i2d*)prim_pl.geom_ptr.current_ptr)->x =
                                                        (int)center->x;
                ((Xgl_pt_flag_i2d*)prim_pl.geom_ptr.current_ptr)->y =
                                                        (int)center->y;
                ((Xgl_pt_flag_i2d*)prim_pl.geom_ptr.current_ptr)->flag =
                                                        center->flag;
            }
    	    if(arc_fill_style == XGL_ARC_OPEN)
        	itfMgr->li2MultiPolyline(&primData, FALSE, do_retained);
    	    else {
        	primData.setProcessFlags(XGLI_CLOSE_FLAG);
        	itfMgr->li2GeneralPolygon(&primData, FALSE, do_retained);
    	    }
	    delete pl.pts.flag_i2d;
	}
        XGLI_INCR(center, Xgl_pt_flag_f2d*, center_step);
        XGLI_INCR(major_axis, Xgl_usgn32*, major_axis_step);
        XGLI_INCR(minor_axis, Xgl_usgn32*, major_axis_step);
        XGLI_INCR(start_angle, float*, start_angle_step);
        XGLI_INCR(stop_angle, float*, stop_angle_step);
        XGLI_INCR(rot_angle, float*, rot_angle_step);
    }
    return 1;
}

