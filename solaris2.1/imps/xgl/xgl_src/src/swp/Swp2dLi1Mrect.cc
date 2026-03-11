/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp2dLi1Mrect.cc	1.6	92/10/23 SMI"

#include "xgli/utils.h"
#include "xgli/Context2d.h"
#include "xgli/ItfMgr2d.h"
#include "xgli/RectData2d.h"
#include "SwpCtx2dDef.h" 

// TODO: Should get rid of XglRectData2d* (too complicated)
// and use Xgl_rect_list* instead
int XglSwpCtx2dDef::li1MultiRectangle(XglRectData2d*  rect_data,
                                      Xgl_boolean     do_retained)
{
    Xgl_usgn32      i;
    Xgl_usgn32      num_rects;
    Xgl_rect_list*  rect_list = rect_data->getRectList();
    XglPrimData     pd;
    Xgl_pt_list*    pl;

    num_rects = rect_list->num_rects;
    pl = (Xgl_pt_list*) new Xgl_pt_list[num_rects];
    switch(rect_list->rect_type) {
	case XGL_MULTIRECT_I2D:
        {
            Xgl_pt_flag_i2d*     i2d;
            Xgl_pt_flag_i2d*     base_i2d;
            Xgl_rect_i2d*        rect = rect_list->rects.i2d; 
  
            i2d = (Xgl_pt_flag_i2d*) new Xgl_pt_flag_i2d[4*num_rects];
            base_i2d = i2d;
            for (i = 0; i < num_rects; i++, rect++) {
                pl[i].pt_type = XGL_PT_FLAG_I2D;
                pl[i].num_pts = 4;
                pl[i].pts.flag_i2d = i2d;

                i2d->x = rect->corner_min.x;
                i2d->y = rect->corner_min.y;
                i2d->flag = rect->corner_min.flag;
                i2d++;

                i2d->x = rect->corner_max.x;
                i2d->y = rect->corner_min.y;
                i2d->flag = rect->corner_min.flag;
                i2d++;

                i2d->x = rect->corner_max.x;
                i2d->y = rect->corner_max.y;
                i2d->flag = rect->corner_min.flag;
                i2d++;

                i2d->x = rect->corner_min.x;
                i2d->y = rect->corner_max.y;
                i2d->flag = rect->corner_min.flag;
                i2d++;
        
            }
            pd.setApiData(num_rects,  
                  XGL_FACET_FLAG_SIDES_ARE_4|XGL_FACET_FLAG_SHAPE_CONVEX,
                  NULL, NULL, pl, NULL);
            itfMgr->li1MultiSimplePolygon(&pd, FALSE, do_retained);
            XGLI_DELETE_ARRAY(base_i2d);
            break;
        }
	case XGL_MULTIRECT_F2D:
        {
            Xgl_pt_flag_f2d*     f2d;
            Xgl_pt_flag_f2d*     base_f2d;
            Xgl_rect_f2d*        rect = rect_list->rects.f2d; 
  
            f2d = (Xgl_pt_flag_f2d*) new Xgl_pt_flag_f2d[4*num_rects];
            base_f2d = f2d;
            for (i = 0; i < num_rects; i++, rect++) {
                pl[i].pt_type = XGL_PT_FLAG_F2D;
                pl[i].num_pts = 4;
                pl[i].pts.flag_f2d = f2d;

                f2d->x = rect->corner_min.x;
                f2d->y = rect->corner_min.y;
                f2d->flag = rect->corner_min.flag;
                f2d++;

                f2d->x = rect->corner_max.x;
                f2d->y = rect->corner_min.y;
                f2d->flag = rect->corner_min.flag;
                f2d++;

                f2d->x = rect->corner_max.x;
                f2d->y = rect->corner_max.y;
                f2d->flag = rect->corner_min.flag;
                f2d++;

                f2d->x = rect->corner_min.x;
                f2d->y = rect->corner_max.y;
                f2d->flag = rect->corner_min.flag;
                f2d++;
            }
            pd.setApiData(num_rects,  
                  XGL_FACET_FLAG_SIDES_ARE_4|XGL_FACET_FLAG_SHAPE_CONVEX,
                  NULL, NULL, pl, NULL);
            itfMgr->li1MultiSimplePolygon(&pd, FALSE, do_retained);
            XGLI_DELETE_ARRAY(base_f2d);
            break;
        }
    }
    XGLI_DELETE_ARRAY(pl);
    return 1;
}

