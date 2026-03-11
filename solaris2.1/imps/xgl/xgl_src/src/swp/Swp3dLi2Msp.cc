/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp3dLi2Msp.cc	1.9	92/10/23 SMI"
 
#include "xgli/utils.h"
#include "xgli/Context3d.h"
#include "xgli/ItfMgr3d.h"
#include "SwpCtx3dDef.h" 

int XglSwpCtx3dDef::li2MultiSimplePolygon(XglPrimData* pd,
                                          Xgl_boolean  do_retained)
{
	XglLevel*          level = pd->getCurrentLevelData();
        Xgl_usgn32         num_pl = level->getNumPointLists();
        Xgl_usgn32         i;
        Xgli_point_list*   base_opl = level->getPointLists();
        Xgli_point_list*   tmp_opl = base_opl;
        Xgli_facet_list    base_fl = *(level->getFacetList());
        Xgli_facet_list    tmp_fl;
        Xgl_usgn32         nrm_step_size = base_fl.normal_ptr.step_size;
        Xgl_usgn32         clr_step_size = base_fl.color_ptr.step_size;

       
        tmp_fl.facet_type = base_fl.facet_type;
        tmp_fl.orig_num_facets = tmp_fl.current_num_facets = 1;
        tmp_fl.normal_ptr.base_ptr = tmp_fl.normal_ptr.current_ptr = NULL;
        tmp_fl.color_ptr.base_ptr =tmp_fl.color_ptr.current_ptr = NULL;
        tmp_fl.fflags = NULL;
        level->setNumPointLists(1);
        tmp_fl.normal_ptr.step_size = nrm_step_size;
        tmp_fl.color_ptr.step_size = clr_step_size;
        for (i = 0; i < num_pl; i++, tmp_opl++) {
            tmp_opl->pt_type = base_opl->pt_type;
            level->setPointLists(tmp_opl);
            if (tmp_fl.facet_type & XGL_F__NOR) {
                tmp_fl.normal_ptr.base_ptr =
                tmp_fl.normal_ptr.current_ptr = 
                  (char*)(base_fl.normal_ptr.base_ptr) + (nrm_step_size * i);
            }
            if (tmp_fl.facet_type & XGL_F__CLR) {
                tmp_fl.color_ptr.base_ptr = 
                tmp_fl.color_ptr.current_ptr =       
                  (char*)(base_fl.color_ptr.base_ptr) + (clr_step_size * i);
            }
            level->setFacetList(&tmp_fl);
            li2GeneralPolygon(pd, do_retained);        
        }
        level->setNumPointLists(num_pl);
        level->setPointLists(base_opl);
        level->setFacetList(&base_fl);
        return 1;
}

