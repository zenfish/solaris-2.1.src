/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp3dLi1Msp.cc	1.36	92/10/23 SMI"
 
#include "xgli/Utils3d.h"
#include "xgli/Context3d.h"
#include "xgli/Device.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/PrimData.h"
#include "xgli/ViewCache3d.h"
#include "xgli/Transform.h"
#include "SwpCtx3dDef.h" 
#include "SwpUtils.h"



static int xgli_swp_cull_msps(XglContext3d*, XglViewGrp3dItf*, XglLevel*, Xgl_usgn32, Xgl_usgn32);

static void xgli_swp_dist_msps(XglContext3d*, XglViewGrp3dItf*, XglLevel*,Xgl_usgn32,Xgl_usgn32);

static void xgli_swp_no_light_msps(Xgl_usgn32, Xgl_usgn32, XglLevel*,
                                  XglLevel*);

static int xgli_swp_transform_triangles(XglViewGrp3dItf*, XglLevel*, XglLevel*, Xgl_usgn32, Xgl_usgn32, Xgl_usgn32&);

static int xgli_swp_transform_quads(XglViewGrp3dItf*, XglLevel*, XglLevel*, Xgl_usgn32, Xgl_usgn32, Xgl_usgn32&);


static void print_polys(XglPrimData*);


#define XGLI_BLOCK_SIZE          20
static Xgl_pt_f3d                out_pts[XGLI_BLOCK_SIZE][4];
static char*                     face_flags[XGLI_BLOCK_SIZE];
static Xgl_color                 out_facet_cols[XGLI_BLOCK_SIZE];
static Xgl_color                 out_pt_cols[XGLI_BLOCK_SIZE][4];
static Xgl_pt_f3d                clip_pts[12];
static Xgl_color                 clip_cols[12];
static Xgl_usgn32                clip_flags[12];
static Xgli_pointer              clip_cols_ptr =  {
    (void*)clip_cols, (void*)clip_cols, sizeof(Xgl_color)
};
static Xgli_pointer              clip_flags_ptr = {
    (void*)clip_flags, (void*)clip_flags, sizeof(Xgl_usgn32)
};


struct Xgli_triangle_info {
    Xgl_usgn32                 num;
    const Xgli_surf_attr_3d*   flag;
};

static Xgli_triangle_info       tinfo[XGLI_BLOCK_SIZE];


int XglSwpCtx3dDef::li1MultiSimplePolygon(XglPrimData* pd,
                                          Xgl_boolean  do_retained)
{
    Xgli_api_data*      api_data = pd->getApiData();
    Xgl_usgn32          flags = api_data->flags;
    Xgl_usgn32          i;

    pd->saveLevel();

    // See if the polygons are 3 sided or convex 4 sided
    // and there is no model clipping
    if (((flags & XGL_FACET_FLAG_SIDES_ARE_3) || 
         ((flags & XGL_FACET_FLAG_SIDES_ARE_4) &&    
         (flags & XGL_FACET_FLAG_SHAPE_CONVEX))) &&
        (ctx->getModelClipPlaneNum() == 0)) {
         handleMsps(pd, flags, do_retained);
    }
    else {
        Xgli_api_point_data* point_data = &(api_data->point_data);
        Xgl_usgn32           num_pl = point_data->num_pt_lists;
        Xgl_pt_list*         base_pl     = point_data->pt_lists;
        Xgli_api_facet_data* facet_data = &(api_data->facet_data);
        Xgl_facet_list*      base_fct_list = facet_data->facet_list;
        Xgl_facet_list       fct_list;

        //  Set the num_pt_lists to 1 since we are calling polygon()
        point_data->num_pt_lists = 1;

        fct_list.facet_type =  base_fct_list->facet_type;
        fct_list.num_facets = 1;
        facet_data->facet_list = &fct_list;
        
        switch (fct_list.facet_type) {
            case XGL_FACET_NONE:
               for (i = 0; i < num_pl; i++) {
                    point_data->pt_lists = (base_pl +i);
                    li1Polygon(pd);
                }
	        break;
            case XGL_FACET_COLOR:
                for (i = 0; i < num_pl; i++) {
                    point_data->pt_lists = (base_pl +i);
                    fct_list.facets.color_facets = base_fct_list->facets.color_facets +i;
                    li1Polygon(pd);
                }
	        break;
            case XGL_FACET_NORMAL:
                for (i = 0; i < num_pl; i++) {
                    fct_list.facets.normal_facets = base_fct_list->facets.normal_facets +i;
                    point_data->pt_lists = (base_pl +i);
                    li1Polygon(pd);
                }
	        break;
            case XGL_FACET_COLOR_NORMAL:
                for (i = 0; i < num_pl; i++) {
                    fct_list.facets.color_normal_facets = 
                               base_fct_list->facets.color_normal_facets +i;
                    point_data->pt_lists = (base_pl +i);
                    li1Polygon(pd);
               }
	        break;
// TODO: process the facet types including "Data" when defined
            case XGL_FACET_DATA:
	        break;
            case XGL_FACET_COLOR_DATA:
	        break;
            case XGL_FACET_NORMAL_DATA:
	        break;
            case XGL_FACET_COLOR_NORMAL_DATA:
	        break;
        }

        // restore api point list and facet list
        point_data->pt_lists = base_pl;
        facet_data->facet_list = base_fct_list;
    }



    pd->restoreLevel();
    return 1;
}

void XglSwpCtx3dDef::handleMsps(XglPrimData*  pd,
                                Xgl_usgn32    flags,
                                Xgl_boolean   do_retained)

{
    Xgl_usgn32               num_pt_lists ;
    XglLevel*                level0;
    XglLevel*                level1;
    Xgli_facet_list*         fl;
    Xgli_point_list*         pl;
    Xgli_point_list*         opl;
    Xgli_point_list          cpl;		// Clipped point list
    Xgli_facet_list*         ofl;
    int                     (*fcn)(XglViewGrp3dItf*, XglLevel*, XglLevel*,
                                   Xgl_usgn32, Xgl_usgn32, Xgl_usgn32&);
    Xgl_usgn32               i, j;
    Xgl_usgn32               start_msp;   // start and end index in the 
    Xgl_usgn32               end_msp;     // num_pt_lists in a block
    Xgl_usgn32               num_msps;    // Num of tris left after culling
    Xgl_usgn32               plist_left;  // Num of msps left  
    Xgl_usgn32               tinfo_index; // Index in the tinfo struct
    Xgl_usgn32               msps_left;   // Num of msps left in a block left 
                                          // to be rendered
    Xgl_usgn32               msps_inside; // Number of msps inside
    const Xgli_surf_attr_3d* front = ctx->getSurfFrontAttr3d();
    const Xgli_surf_attr_3d* back = ctx->getSurfBackAttr3d();
    Xgl_boolean              assign_face = FALSE;
    void*                    save_ptr;
    Xgli_point_list*         save_pl;
    Xgl_pt_f3d*              fct_normal_ptr = NULL;
    int                      status;
    Xgl_usgn32               process_flags ;
    Xgl_boolean              front_lighting, back_lighting;

    //
    //  Get the API data - point and facet stuff.  This call causes the 1st
    //  level to be initialized, 
    //
    level0 = pd->getCurrentLevelData();
    pl = level0->getPointLists();
    fl = level0->getFacetList();
    num_pt_lists = level0->getNumPointLists();

    //
    //  Start a new level, for the output point list
    //   Don't copy the API data.
    //
    pd->newLevel(TRUE);
    level1 = pd->getCurrentLevel();

    //
    // Set up an output buffer to hold xformed quads
    //
    opl = level1->getPointLists();
    ofl = level1->getFacetList();
    ofl->fflags = (void*)&face_flags;
    ofl->color_ptr.base_ptr = &out_facet_cols;
    ofl->color_ptr.step_size = sizeof(Xgl_color);


    level1->setFaceAttrs((void*)front);

    //  Initialize the clipped point_list.  This holds the pl for any clipped
    //  quads.
    cpl.pt_type = pl->pt_type;
    if (flags & XGL_FACET_FLAG_SIDES_ARE_3) {
        cpl.current_num_points = 3;
        fcn = xgli_swp_transform_triangles;
    }
    else {  // Sides are 4
        cpl.current_num_points = 4;
        fcn = xgli_swp_transform_quads;
    }

    //
    // Set up the output pts, colors and their sizes
    //
    plist_left = XGLI_MIN(num_pt_lists, XGLI_BLOCK_SIZE);
    for (i = 0; i < plist_left; i++) {
        (opl+i)->geom_ptr.base_ptr = (void*) out_pts[i];
        (opl+i)->geom_ptr.step_size = sizeof(Xgl_pt_f3d);
    }

    //
    // Determine if lighting/face dist etc needs to be performed
    //
    XGLI_SET_PROCESS_FLAGS(ctx, front, back, process_flags);

    front_lighting = front->illum_attrs->illumination == XGL_ILLUM_PER_FACET ||
                     front->illum_attrs->illumination == XGL_ILLUM_PER_VERTEX; 
    back_lighting = back->illum_attrs->illumination == XGL_ILLUM_PER_FACET ||  
                    back->illum_attrs->illumination == XGL_ILLUM_PER_VERTEX;   



    //
    //  See if facet normals are needed.
    //
    if ((process_flags &
		 (XGLI_PROCESS_FLAG_FACE_DIST | XGLI_PROCESS_FLAG_LIGHTING |
                  XGLI_PROCESS_FLAG_FACE_CULL))) {

        if (! (fl->facet_type & XGL_F__NOR)) {

	    if ((fct_normal_ptr = new Xgl_pt_f3d[num_pt_lists]) == NULL) {
	        //  TODO: error
	        fprintf(stderr, "XglSwpCtx3dDef::handleMsps: malloc failed\n");
	        return;
	    }
	    if (!XgliUtComputeMspFn(ctx->getSurfGeomNormal(), TRUE,
                                pd->getApiData(), fct_normal_ptr)) {
	        // TODO: error
	        fprintf(stderr, "XglSwpCtx3dDef::handleMsps: compute normals failed\n");
                XGLI_DELETE_ARRAY(fct_normal_ptr);
	        return;
            }
	    fl->normal_ptr.base_ptr = (void*) fct_normal_ptr;
	    fl->normal_ptr.step_size = sizeof(Xgl_pt_f3d);
	}
        else {
            if (ctx->getSurfNormalFlip()) {
                if((fct_normal_ptr = new Xgl_pt_f3d[num_pt_lists]) == NULL) {
	            //  TODO: error
	            fprintf(stderr, "XglSwpCtx3dDef::handleMsps: malloc failed\n");
	            return;
	        }
                if (!XgliUtComputeFnReverse(pd->getApiData(), num_pt_lists, fct_normal_ptr)) {
                    // TODO: error
	            fprintf(stderr, "XglSwpCtx3dDef::handleMsps: flip normal failed\n");
                    XGLI_DELETE_ARRAY(fct_normal_ptr);
                    return;
                }
	        fl->normal_ptr.base_ptr = (void*) fct_normal_ptr;
	        fl->normal_ptr.step_size = sizeof(Xgl_pt_f3d);
            }               
        }
    }

            

    start_msp = 0;
    plist_left = num_pt_lists;

    for(;;) {
        num_msps = XGLI_MIN(plist_left, XGLI_BLOCK_SIZE);
        plist_left -= num_msps;
        end_msp = start_msp + num_msps;
        if (process_flags & XGLI_PROCESS_FLAG_FACE_CULL) {
            num_msps = xgli_swp_cull_msps(ctx, viewGrpItf, level0,
                                              start_msp, end_msp);
                  
            level1->setFaceAttrs(ctx->getSurfFaceCull()== XGL_CULL_BACK ?
                                 (void*)front:(void*)back);
        }
        else {
            for (j = 0; j < num_msps; j++) {
                tinfo[j].num = j + start_msp;
                tinfo[j].flag = front;
            }
        }

        // If there are some non culled msps then ..
        if (num_msps) {
            tinfo_index = 0;        // Index in the tinfo struct
            msps_left = num_msps;   // Msps left to be rendered
            do {
                Xgl_usgn32 return_index;

                status = fcn(viewGrpItf, level0, level1,
                             tinfo_index, tinfo_index+msps_left, return_index);
                tinfo_index = return_index;
                msps_inside = level1->getNumPointLists();
                //
                // Reset the opl pt type and ofl facet type
                //
                opl->pt_type = pl->pt_type;
                ofl->facet_type = fl->facet_type;

                if (msps_inside) {
                    //
                    // Note that DIST flag is true only if cull flag
                    // was false.
                    // Distinguish the triangles that are inside and
                    // fill the tinfo struct
                    // 
                    if ((process_flags & XGLI_PROCESS_FLAG_FACE_DIST) ||
                        (process_flags & 
                                 XGLI_PROCESS_FLAG_FACE_DIST_FOR_LIGHTING)) {
                        xgli_swp_dist_msps(ctx, viewGrpItf, level0,
                                           msps_inside, tinfo_index);
                    }

                    // 
                    // If face distinguish is on, traverse the pt
                    // lists and send it to li2 until a face is reached 
                    // that is facing the other way.
                    //
                    if (process_flags & XGLI_PROCESS_FLAG_FACE_DIST) {
                        const Xgli_surf_attr_3d* surf;
                        Xgl_boolean        facing;
                        Xgl_usgn32         num_faces = 1;
                        Xgl_usgn32         msp_i = 1;
                        Xgl_usgn32         offset;

                        surf = tinfo[tinfo_index].flag;
                        facing = surf->front;
                        save_pl = opl;

                        offset = tinfo_index;
                        while (msp_i < msps_inside) {
                            if (facing==(tinfo[msp_i+offset].flag)->front){
                                num_faces++;
                                msp_i++;
                            }
                            else {
                                level1->setFaceAttrs((void*)surf);
                                level1->setNumPointLists(num_faces);
                                ofl->orig_num_facets = 
                                ofl->current_num_facets = num_faces;

                                if ((facing && front_lighting) || 
                                    (!facing && back_lighting) ) {
                                    lightMsps(num_faces,tinfo_index,level0,
                                              level1);
                                }
                                else {
                                   xgli_swp_no_light_msps(num_faces,tinfo_index,
                                                          level0, level1);
                                }   
                                if (ctx->getDepthCueMode() != XGL_DEPTH_CUE_OFF)
                                    handleMspsDcue(pd);
                                itfMgr->li2MultiSimplePolygon(pd, FALSE, do_retained);

                                //
                                // Reset the opl pt type and ofl facet type
                                //
                                opl->pt_type = pl->pt_type;
                                ofl->facet_type = fl->facet_type;
                                tinfo_index += num_faces;
                                num_faces = 1;
                                surf = tinfo[tinfo_index].flag;
                                facing = surf->front;
                                level1->setPointLists(opl+msp_i);       
                                msp_i++;
                            }
                        } // end while(msp_i < msps_inside)
                        //
                        // If there are faces left, call li2
                        //
                        if (num_faces) {
                            level1->setFaceAttrs((void*)surf);
                            level1->setNumPointLists(num_faces);
                            ofl->orig_num_facets = 
                            ofl->current_num_facets = num_faces;

                            if ((facing && front_lighting) || 
                                (!facing && back_lighting) ) {
                               lightMsps(num_faces,tinfo_index,level0,level1);
                            }
                            else {
                               xgli_swp_no_light_msps(num_faces, tinfo_index,
                                                      level0, level1);
                            }  
                            if (ctx->getDepthCueMode() != XGL_DEPTH_CUE_OFF) 
                               handleMspsDcue(pd);
                            itfMgr->li2MultiSimplePolygon(pd, FALSE, do_retained);
                            tinfo_index += num_faces;
                        }           
                        level1->setPointLists(save_pl);      
                    }
                    else {
                        //
                        // There is no face distinguishing: so all msps
                        // front or back facing
                        //
                        ofl->orig_num_facets = 
                        ofl->current_num_facets = msps_inside;
                        if (process_flags & XGLI_PROCESS_FLAG_LIGHTING) {
                            lightMsps(msps_inside,
                                      tinfo_index,level0, level1);
                        }
                        else {
                            xgli_swp_no_light_msps(msps_inside, tinfo_index,level0, level1);

                        }
                        tinfo_index += msps_inside;
                        if (ctx->getDepthCueMode() != XGL_DEPTH_CUE_OFF)
                           handleMspsDcue(pd);
                        itfMgr->li2MultiSimplePolygon(pd, FALSE, do_retained);
                    }
                } // if (msps_inside)                     

                // If Clipped Then emit the polygon
                if (status == XGLI_CLIPPED) {
                    const Xgli_surf_attr_3d*   surf;
                    Xgl_usgn32   tinfo_num = tinfo[tinfo_index].num;

		    surf = tinfo[tinfo_index].flag;
                    level1->setNumPointLists(1);
                    //
                    // If Face is distinguished - then assign the
                    // correct facet and point info
                    //
                    if ((process_flags & XGLI_PROCESS_FLAG_FACE_DIST) ||
                        (process_flags & 
                                 XGLI_PROCESS_FLAG_FACE_DIST_FOR_LIGHTING)) {
                        xgli_swp_dist_msps(ctx, viewGrpItf, level0,1,
                                           tinfo_index);

                    }
                    if (process_flags & XGLI_PROCESS_FLAG_FACE_DIST) {
		        surf = tinfo[tinfo_index].flag;
                    }
                    
                    //
                    // Get the colors and geometry 
                    //
		    cpl.geom_ptr = (pl + tinfo_num)->geom_ptr;
		    if (pl->pt_type & XGL__CLR)  {
                        cpl.color_ptr = (pl+tinfo_num)->color_ptr;
		        opl->color_ptr = clip_cols_ptr;
                        opl->pt_type |= XGL__CLR;
                    }
                    if (pl->pt_type & XGL__FLG) {
                        cpl.flag_ptr = (pl+tinfo_num)->flag_ptr;
                    }
                    if (pl->pt_type & XGL__DAT) {
                        cpl.data_ptr = (pl+tinfo_num)->data_ptr;
                    }

                    if (fl->facet_type & XGL_F__CLR) {
                        ofl->facet_type = Xgl_facet_type (ofl->facet_type | XGL_F__CLR);
                    }

                    level1->setFaceAttrs((void*)surf);

                    //
                    //     Set up the point lists, flag list and
                    //     facet list for the clipper
                    // 
                    opl->current_num_points = 0;
                    save_ptr = opl->geom_ptr.base_ptr;
                    opl->geom_ptr.current_ptr = opl->geom_ptr.base_ptr = (void*)clip_pts;
                    opl->flag_ptr = clip_flags_ptr;

                    // TODO: Handle Data Values

                    ofl->orig_num_facets = ofl->current_num_facets = 1;
                    if ((surf->front && front_lighting) ||
                         (!surf->front && back_lighting)) {
                        lightMsps(1, tinfo_index,level0, level1);
                  
                    }
                    else {
		        if (ofl->facet_type & XGL_F__CLR) {
                              *(Xgl_color*)ofl->color_ptr.base_ptr =
                              *(Xgl_color*)((char*) fl->color_ptr.base_ptr +
                                     tinfo_num*(fl->color_ptr.step_size));
                        }
                    }
                    clipPolygon(&cpl, opl);
 
                    // Number of msps rendered in this block is
                    // Number inside + 1 (for the clippped case)
                    // 
                    if (ctx->getDepthCueMode() != XGL_DEPTH_CUE_OFF)
                       handleMspsDcue(pd);
                    itfMgr->li2MultiSimplePolygon(pd, FALSE, do_retained);
                    opl->geom_ptr.base_ptr = opl->geom_ptr.current_ptr = save_ptr;
                    tinfo_index++;

                }
                msps_left = num_msps - tinfo_index;
                if (!msps_left)
                     status = XGLI_INSIDE;
            } while (status == XGLI_CLIPPED);
        }  // if (num_msps)
        start_msp = end_msp;
        if (!plist_left) {
             break;
        }
    } // for(;;)
    if (fct_normal_ptr) 
        XGLI_DELETE_ARRAY(fct_normal_ptr);
}






int xgli_swp_cull_msps(XglContext3d*      ctx,
                       XglViewGrp3dItf*   view_grp_itf,
                       XglLevel*          level,
                       Xgl_usgn32         start_index,
                       Xgl_usgn32         end_index)

{
    

    Xgl_pt_f3d              ev;
    Xgl_pt_f3d*             pts;

    Xgli_point_list*         pl = level->getPointLists() + start_index;
    Xgli_facet_list*         fl = level->getFacetList();
    Xgl_boolean              persp = ! (view_grp_itf->getParallelProj());
    const Xgli_surf_attr_3d* front = ctx->getSurfFrontAttr3d();
    const Xgli_surf_attr_3d* back = ctx->getSurfBackAttr3d();
    const Xgli_surf_attr_3d* facing;
    const Xgli_surf_attr_3d* keep;
    Xgl_pt_f3d*              fnorms = (Xgl_pt_f3d*) fl->normal_ptr.base_ptr;
    Xgl_usgn32               fstep = fl->normal_ptr.step_size;    
    Xgl_usgn32               n_tris = level->getNumPointLists();
    Xgl_usgn32               index;
    Xgl_usgn32               i;
    Xgl_usgn32               flag;
    const Xgl_pt_d3d&        eye = view_grp_itf->getEyeMc();

    TRACE("xgli_swp_cull_msps");

    XGLI_INCR(fnorms,Xgl_pt_f3d*,start_index*fstep);
    keep = ctx->getSurfFaceCull() == XGL_CULL_BACK ? front : back;
    index = 0;
    //
    // If the projection is parallel, then just copy out the eye into
    // fp registers, since it's already a vector.
    //
    ev.x = eye.x;
    ev.y = eye.y;
    ev.z = eye.z;
    for (i = start_index; i < end_index; i++) {
        if (persp) {
            //
            // If perspective projection, then set up pointer/offset to the
            // geometry, since we'll need points to establish the eye vectors.
            //
            pts = (Xgl_pt_f3d*) pl->geom_ptr.base_ptr;

        }
        // Start with the first triangle
        XGLI_FACE_PROCESS(fnorms, pts, flag);
        facing = flag ? front : back;

        // Increment the facet list
	XGLI_INCR(fnorms, Xgl_pt_f3d*, fstep);
        //
        // See if the triangle needs to be kept
        //
        if (facing == keep) {
            tinfo[index].num = i;
            tinfo[index].flag = keep;
            index++;
        }
        pl++;
    } // End for()
    return index;
        
}


int xgli_swp_transform_triangles(XglViewGrp3dItf*  view_grp_itf,
                                XglLevel*      level0, 
                                XglLevel*      level1,
                                Xgl_usgn32     start_index,
                                Xgl_usgn32     end_index,
                                Xgl_usgn32&    return_index)
{
    Xgli_point_list*    pl0 = level0->getPointLists();
    Xgli_point_list*    pl1 = level1->getPointLists();
    Xgl_matrix_f3d*     m;
    Xgl_pt_f3d*         sp;
    Xgl_pt_f3d*         dp;
    Xgl_usgn32          step ; 
    double              x1, y1, z1, w1;		// temp points
    double              x2, y2, z2, w2;
    float               m00, m01, m02, m03;
    float               m10, m11, m12, m13;	// mc-to-cc
    float               m20, m21, m22, m23;
    float               m30, m31, m32, m33;
    float               xs, ys, zs;		// cc-to-dc
    float               xf, yf, zf;
    int                 cc1, cc2, acc, flag;
    Xgl_usgn32          i, num_list;
    Xgl_boolean         first_time = TRUE;
    Xgl_clip_planes	cplanes = view_grp_itf->getVclipActivity();
    Xgl_boolean         use_w = pl0->pt_type & XGL__HOM;


    //
    //  Load the transforms into fp registers
    //

    m = (Xgl_matrix_f3d*) view_grp_itf->getMcToCc()->getMatrix();
    XGLI_LOAD_MC_TO_CC(m);

    m = (Xgl_matrix_f3d*) view_grp_itf->getCcToDc()->getMatrix();
    XGLI_LOAD_CC_TO_DC(m);

    // Initialize the num of pt lists 
    num_list = 0;
    return_index = start_index;

    for (i = start_index; i < end_index; i++) {
        sp = (Xgl_pt_f3d*)(pl0 + tinfo[i].num)->geom_ptr.base_ptr;
        step = (pl0+tinfo[i].num)->geom_ptr.step_size;
        pl1->orig_num_points = pl1->current_num_points = 3;
        dp = (Xgl_pt_f3d*) pl1->geom_ptr.base_ptr;

        // Transform and calculate clip codes of first point
        if (use_w) {
            XGLI_TRANSFORM_MC4_TO_CC(((Xgl_pt_f3h*)sp), x1, y1, z1, w1);
            XGLI_INCR(sp, Xgl_pt_f3d*, step);
            XGLI_TRANSFORM_MC4_TO_CC(((Xgl_pt_f3h*)sp), x2, y2, z2, w2);
        } else {
            XGLI_TRANSFORM_MC3_TO_CC(sp, x1, y1, z1, w1);
            XGLI_INCR(sp, Xgl_pt_f3d*, step);
            XGLI_TRANSFORM_MC3_TO_CC(sp, x2, y2, z2, w2);
        }

        // calculate clip codes
        XGLI_CALCULATE_CLIP_CODE(cc1, x1, y1, z1, w1);
        XGLI_CALCULATE_CLIP_CODE(cc2, x2, y2, z2, w2);
        XGLI_INCR(sp, Xgl_pt_f3d*, step);


        //
        //  Check the clip-codes and see if the rest of the list is the same.
        //
        if (acc = cc1 & cc2) {
            //
            // Both points are outside
            //
            flag = XGLI_OUTSIDE;

            // Transform and calculate clip codes of third point
            if (use_w) {
                XGLI_TRANSFORM_MC4_TO_CC(((Xgl_pt_f3h*)sp), x1, y1, z1, w1);
            } else {
                XGLI_TRANSFORM_MC3_TO_CC(sp, x1, y1, z1, w1);
            }
            XGLI_CALCULATE_CLIP_CODE(cc1, x1, y1, z1, w1);
            if ((acc &= cc1) == 0) {
                flag = XGLI_CLIPPED;
                break;
            }
            return_index++;
        }
        else if (cc1 == 0 && cc2 == 0) {
	    //
	    //  Both points are inside.
	    //
            flag = XGLI_INSIDE;

            // Copy the first 2 points into the output pt lists
	    XGLI_TRANSFORM_CC_TO_DC(dp, x1, y1, z1, w1);
	    XGLI_TRANSFORM_CC_TO_DC(dp, x2, y2, z2, w2);

            // Transform and calculate clip codes of third point
            if (use_w) {
                XGLI_TRANSFORM_MC4_TO_CC(((Xgl_pt_f3h*)sp), x1, y1, z1, w1);
            } else {
                XGLI_TRANSFORM_MC3_TO_CC(sp, x1, y1, z1, w1);
            }
            XGLI_CALCULATE_CLIP_CODE(cc1, x1, y1, z1, w1);
            if (cc1) {
                flag = XGLI_CLIPPED;
                break;
            }
            // If the third pt is also inside then copy
            // to the output pt list
	    XGLI_TRANSFORM_CC_TO_DC(dp, x1, y1, z1, w1);

            //
            // Increment the point list 
            // 
            pl1++;
            num_list++;
        }
        else {
            //
            // A clip case already
            // 
            flag = XGLI_CLIPPED;
            break;
        }
    }
    //
    // Assign the num_pt_lists
    //
    level1->setNumPointLists(num_list);
    return(flag);

}

void xgli_swp_dist_msps(XglContext3d*      ctx,
                        XglViewGrp3dItf*    view_grp_itf,
                        XglLevel*           level,
                        Xgl_usgn32          num_tris,
                        Xgl_usgn32          tinfo_index)

{
    Xgli_point_list*   pl = level->getPointLists();
    Xgli_facet_list*   fl = level->getFacetList();

    Xgl_boolean              persp = ! (view_grp_itf->getParallelProj());
    Xgl_pt_f3d*              pts;
    Xgl_usgn32               flag;
    Xgl_pt_f3d*              fnorms = (Xgl_pt_f3d*) fl->normal_ptr.base_ptr;
    Xgl_usgn32               fstep = fl->normal_ptr.step_size;    
    const Xgl_pt_d3d&        eye = view_grp_itf->getEyeMc();
    Xgl_pt_f3d               ev;

    
    const Xgli_surf_attr_3d* front = ctx->getSurfFrontAttr3d();
    const Xgli_surf_attr_3d* back = ctx->getSurfBackAttr3d();
    
    TRACE("xgli_swp_dist_msps");

    //
    // If the projection is parallel, then just copy out the eye into
    // fp registers, since it's already a vector.
    //
    ev.x = eye.x;
    ev.y = eye.y;
    ev.z = eye.z;
    XGLI_INCR(fnorms,Xgl_pt_f3d*,(tinfo[tinfo_index].num)*fstep);
    while(num_tris) {
        if (persp) {
            //
            // If perspective projection, then set up pointer/offset to the
            // geometry, since we'll need points to establish the eye vectors.
            //
            pts = (Xgl_pt_f3d*) (pl+tinfo[tinfo_index].num)->geom_ptr.base_ptr;

        }
        // Start with the first triangle
        XGLI_FACE_PROCESS(fnorms, pts, flag);

        tinfo[tinfo_index].flag = flag ? front : back;

        // Increment the facet list
	XGLI_INCR(fnorms, Xgl_pt_f3d*, fstep);
        tinfo_index++;
        num_tris--;
    }
}


void xgli_swp_no_light_msps(Xgl_usgn32    msps_inside,
                            Xgl_usgn32    tinfo_index,
                            XglLevel*     level0, 
                            XglLevel*     level1)
{
    Xgli_point_list*         pl;
    Xgli_facet_list*         fl;
    Xgli_point_list*         opl;
    Xgli_facet_list*         ofl;
    Xgl_usgn32               j;
   
    pl    = level0->getPointLists();
    fl    = level0->getFacetList();

    opl    = level1->getPointLists();
    ofl    = level1->getFacetList();
 


    Xgl_usgn32  n;
    Xgl_color*  cl_ptr = (Xgl_color*)ofl->color_ptr.base_ptr;
    Xgl_usgn32  fct_clr_size = fl->color_ptr.step_size;
    void*       fct_clr_ptr = fl->color_ptr.base_ptr;
    Xgl_usgn32  vtx_clr = pl->pt_type & XGL__CLR;
    Xgl_boolean fct_clr;
    Xgl_boolean vtx_flg = FALSE;
    Xgl_boolean vtx_data = FALSE;

    fct_clr =  (fl->facet_type & XGL_F__CLR);

    if (fct_clr) 
        ofl->facet_type = Xgl_facet_type (ofl->facet_type  | XGL_F__CLR);
    else 
        ofl->facet_type = Xgl_facet_type (ofl->facet_type & ~XGL_F__CLR);

    if (vtx_clr) {
        opl->pt_type |= XGL__CLR;
    }
    else {
        opl->pt_type &= ~XGL__CLR;
    }
    if (pl->pt_type & XGL__FLG) {
        opl->pt_type |= XGL__FLG;
        vtx_flg = TRUE;
    }
    else {
        opl->pt_type &= ~XGL__FLG;
    }
    if (pl->pt_type & XGL__DAT) {
        opl->pt_type |= XGL__DAT;
        vtx_data = TRUE;
    }
    else 
        opl->pt_type &= ~XGL__DAT;

    for (j = 0; j < msps_inside; j++) {
        n = tinfo[j+tinfo_index].num;

        if (vtx_clr)
            (opl+j)->color_ptr = (pl + n)->color_ptr;

        if (vtx_flg)
            (opl+j)->flag_ptr = (pl + n)->flag_ptr;         

        if (vtx_data)
            (opl+j)->data_ptr = (pl+n)->data_ptr;

        if (fct_clr) {
            *cl_ptr = *(Xgl_color*)XGLI_OFFSET(fct_clr_ptr, n*fct_clr_size);
            cl_ptr++;
        }       
    }
}



void XglSwpCtx3dDef::lightMsps(Xgl_usgn32          num_msps,
                               Xgl_usgn32          tinfo_index,
                               XglLevel*           level0, 
                               XglLevel*           level1)
{

    void                (*fcn)(XglContext3d*, XglViewGrp3dItf*, Xgl_color*,
                               Xgl_pt_f3d*, Xgl_pt_f3d*, 
                               const Xgli_surf_attr_3d*,
                               Xgl_boolean, Xgl_color*);

    Xgli_point_list*         ipl;
    Xgli_facet_list*         ifl;
    Xgli_point_list*         opl;
    Xgli_facet_list*         ofl;
    Xgl_facet_type           facet_type;
    Xgl_boolean              fct_clr = FALSE;
    Xgl_boolean              ctx_clr = TRUE;
    Xgl_boolean              fct_nrm = FALSE;
    Xgl_color*               clr_in_ptr;
    Xgl_color*               clr_out_ptr;
    Xgl_pt_f3d*              base_fct_nrm_ptr;
    Xgl_color*               base_fct_clr_ptr;
    Xgl_pt_f3d*              nrm_ptr;
    Xgl_pt_f3d*              geom_ptr;
    Xgl_usgn32               fct_nrm_step;
    Xgl_usgn32               fct_clr_step;
    Xgl_usgn32               i;
    Xgl_usgn32               num_pl;
    Xgli_surf_attr_3d*       surf;
    Xgli_swp_color_selector  color_used;
    Xgli_swp_color_selector  normal_used;
    Xgl_boolean              vtx_flg = FALSE;
    Xgl_boolean              vtx_data = FALSE;


  
    ipl    = level0->getPointLists();
    ifl    = level0->getFacetList();

    opl    = level1->getPointLists();
    ofl    = level1->getFacetList();
    facet_type = ifl->facet_type;

    surf = (Xgli_surf_attr_3d*) level1->getFaceAttrs();
  
    color_used = li1SelectColor(Xgl_pt_type(ipl->pt_type), ofl, surf->front);
    normal_used = li1SelectNormal(Xgl_pt_type(ipl->pt_type), surf->front);
    
    if (ipl->pt_type & XGL__FLG) {
        opl->pt_type |= XGL__FLG;
        vtx_flg =  TRUE;
    }
    else {
        opl->pt_type &= ~XGL__FLG;
    }

    if (ipl->pt_type & XGL__DAT) {
        opl->pt_type |= XGL__DAT;
        vtx_data =  TRUE;
    }
    else {
        opl->pt_type &= ~XGL__DAT;
    }

    //
    // Note: We should be using itf_mgr->getDevice()(due to backing store)
    // Since, the color type is the same for both the primary device and
    // secondary device, the ctx->getDevice() is acceptable.
    //
    if (ctx->getDevice()->getColorType() == XGL_COLOR_RGB)
	fcn = XgliUtCalcLightingRgb;
    else
	fcn = XgliUtCalcLightingIndex;


    if (facet_type & XGL_F__CLR) 
        fct_clr = TRUE;


    clr_in_ptr = &surf->surf_attrs->color;
    fct_clr_step = 0;
    if (color_used == SWP_FACET) {
        base_fct_clr_ptr = (Xgl_color*) ifl->color_ptr.base_ptr;
        fct_clr_step = ifl->color_ptr.step_size;
    }
    base_fct_nrm_ptr = (Xgl_pt_f3d*) ifl->normal_ptr.base_ptr;
    fct_nrm_step = ifl->normal_ptr.step_size;

    switch(surf->illum_attrs->illumination) {
        case XGL_ILLUM_PER_FACET:
            // color selection for facet shading can be:
            // SWP_CTX - Use the context color
            // SWP_FACET - use the facet color
            // SWP_1ST_VERTEX - use the first vertex color

            // Normal selection can be:
            // SWP_FACET - use the facet normal
            // SWP_1ST_VERTEX - use the first vertex normal

            clr_out_ptr = (Xgl_color*)ofl->color_ptr.base_ptr;
            ofl->facet_type = Xgl_facet_type (ofl->facet_type | XGL_F__CLR);
            opl->pt_type &= ~XGL__CLR;
            if (color_used == SWP_FACET) {
                base_fct_clr_ptr = (Xgl_color*) ifl->color_ptr.base_ptr;
                fct_clr_step = ifl->color_ptr.step_size;
            }            
                
            for (i = 0; i < num_msps; i++) {
                num_pl = tinfo[tinfo_index +i].num;

                // If there is flag information
                // copy the flag information to the output pt_list
                if (vtx_flg) {
                    (opl + i)->flag_ptr = (ipl+num_pl)->flag_ptr;
                }
                if (vtx_data) {
                    (opl + i)->data_ptr = (ipl+num_pl)->data_ptr;
                }

                // Select the color to be used
                if (fct_clr_step) {
                    clr_in_ptr =               
                      (Xgl_color*)((char*)base_fct_clr_ptr+num_pl*fct_clr_step);
                }                  
                else if (color_used == SWP_1ST_VERTEX) {
                    clr_in_ptr = (Xgl_color*)(ipl+num_pl)->color_ptr.base_ptr;
               }


               // Select the normal to be used
               if (normal_used == SWP_FACET) {
                   nrm_ptr=(Xgl_pt_f3d*)((char*)base_fct_nrm_ptr+
                                          num_pl*fct_nrm_step);
               }
               else { // Has to be SWP_1ST_VERTEX
                   nrm_ptr = (Xgl_pt_f3d*)(ipl+num_pl)->normal_ptr.base_ptr;
               }

                geom_ptr = (Xgl_pt_f3d*)(ipl+num_pl)->geom_ptr.base_ptr;
                clr_out_ptr->index = 1;
	        (*fcn)(ctx, viewGrpItf, clr_in_ptr, nrm_ptr,geom_ptr,surf,
                       (tinfo[tinfo_index +i].flag)->front, clr_out_ptr);
                clr_out_ptr++;
            }
        break;
        case XGL_ILLUM_PER_VERTEX:
        {
            Xgl_usgn32       j;
            Xgli_point_list* cur_pl;                
            Xgl_usgn32       num_pts;
            Xgl_usgn32       pt_step;
            Xgl_usgn32       vtx_clr_in_step;
            Xgl_usgn32       vtx_nrm_step;
            Xgl_boolean      front;
            Xgl_pt_f3d       flipped_vtx_nrm;

            opl->pt_type |= XGL__CLR;

            // Color selection for vertex shading can be:
            // SWP_CTX - Use the context color
            // SWP_FACET - use the facet color
            // SWP_INTERP_VERTEX - use the vertex color

            // Normal selection can be:
            // SWP_FACET - use the facet normal
            // SWP_INTERP_VERTEX - use the  vertex normal


            vtx_clr_in_step  = 0;
            vtx_nrm_step = 0;

            for (i = 0; i < num_msps; i++) {
               // Assign space for output colors
              (opl+i)->color_ptr.base_ptr = (void*)out_pt_cols[i];
              (opl+i)->color_ptr.step_size = sizeof(Xgl_color);

                num_pl = tinfo[tinfo_index +i].num;
                cur_pl = ipl + num_pl;
                num_pts = cur_pl->current_num_points;

                // If there is flag information
                // copy the flag information to the output pt_list
                if (vtx_flg) {
                    (opl + i)->flag_ptr = (ipl+num_pl)->flag_ptr;
                }
                if (vtx_data) {
                    (opl + i)->data_ptr = (ipl+num_pl)->data_ptr;
                }

                // Setup the geom pointer and step size
                geom_ptr = (Xgl_pt_f3d*)(cur_pl->geom_ptr.base_ptr);
                pt_step = cur_pl->geom_ptr.step_size;

                // Setup color pointer and step size
                if (color_used == SWP_INTERP_VERTEX) {
                    clr_in_ptr = (Xgl_color*)(cur_pl->color_ptr.base_ptr);
                    vtx_clr_in_step = cur_pl->color_ptr.step_size;
                }
                else if (color_used == SWP_FACET) {
                    clr_in_ptr = (Xgl_color*) XGLI_OFFSET(base_fct_clr_ptr,
                                                          num_pl*fct_clr_step);
                }


               // Setup the normal pointer and step size
               if (normal_used == SWP_INTERP_VERTEX) {
                    nrm_ptr = (Xgl_pt_f3d*)(cur_pl->normal_ptr.base_ptr);
                    vtx_nrm_step = cur_pl->normal_ptr.step_size;
                }
                else {
                    nrm_ptr = (Xgl_pt_f3d*) XGLI_OFFSET(base_fct_nrm_ptr, 
                                                        num_pl*fct_nrm_step);
                }

                clr_out_ptr = (Xgl_color*)(opl+i)->color_ptr.base_ptr;
 
                front =  (tinfo[tinfo_index +i].flag)->front;
                for (j = 0; j < num_pts; j++, clr_out_ptr++) {
                    clr_out_ptr->index = 1;
                    if (ctx->getSurfNormalFlip()) {
                        flipped_vtx_nrm.x  = - nrm_ptr->x;
                        flipped_vtx_nrm.y  = - nrm_ptr->y;
                        flipped_vtx_nrm.z  = - nrm_ptr->z;
	                (*fcn)(ctx, viewGrpItf, clr_in_ptr,&flipped_vtx_nrm,
                               geom_ptr, surf, front, clr_out_ptr);
                    }
                    else {
	                (*fcn)(ctx, viewGrpItf, clr_in_ptr, nrm_ptr, geom_ptr,
                           surf, front, clr_out_ptr);
                    }
                    XGLI_INCR(geom_ptr, Xgl_pt_f3d*,pt_step); 
                    XGLI_INCR(clr_in_ptr, Xgl_color*, vtx_clr_in_step);
                    XGLI_INCR(nrm_ptr, Xgl_pt_f3d*, vtx_nrm_step);
                }
                   
            }
        }
        break;
    }
}




int xgli_swp_transform_quads(XglViewGrp3dItf*  view_grp_itf,
                                XglLevel*      level0, 
                                XglLevel*      level1,
                                Xgl_usgn32     start_index,
                                Xgl_usgn32     end_index,
                                Xgl_usgn32&    return_index)
{
    Xgli_point_list*    pl0 = level0->getPointLists();
    Xgli_point_list*    pl1 = level1->getPointLists();
    Xgl_matrix_f3d*     m;
    Xgl_pt_f3d*         sp;
    Xgl_pt_f3d*         dp;
    Xgl_usgn32          step ; 
    double              x1, y1, z1, w1;		// temp points
    double              x2, y2, z2, w2;
    float               m00, m01, m02, m03;
    float               m10, m11, m12, m13;	// mc-to-cc
    float               m20, m21, m22, m23;
    float               m30, m31, m32, m33;
    float               xs, ys, zs;		// cc-to-dc
    float               xf, yf, zf;
    int                 cc1, cc2, acc, flag;
    Xgl_usgn32          i, num_list;
    Xgl_clip_planes	cplanes = view_grp_itf->getVclipActivity();
    Xgl_boolean         use_w = pl0->pt_type & XGL__HOM;



    //
    //  Load the transforms into fp registers
    //

    m = (Xgl_matrix_f3d*) view_grp_itf->getMcToCc()->getMatrix();
    XGLI_LOAD_MC_TO_CC(m);

    m = (Xgl_matrix_f3d*) view_grp_itf->getCcToDc()->getMatrix();
    XGLI_LOAD_CC_TO_DC(m);

    // Initialize the num of pt lists 
    num_list = 0;
    return_index = start_index;

    for (i = start_index; i < end_index; i++) {
        sp = (Xgl_pt_f3d*)(pl0 + tinfo[i].num)->geom_ptr.base_ptr;
        step = (pl0+tinfo[i].num)->geom_ptr.step_size;
        pl1->orig_num_points = pl1->current_num_points = 4;
        dp = (Xgl_pt_f3d*) pl1->geom_ptr.base_ptr;

        // Transform and calculate clip codes of first and second pt point
        if (use_w) {
            XGLI_TRANSFORM_MC4_TO_CC(((Xgl_pt_f3h*)sp), x1, y1, z1, w1);
            XGLI_INCR(sp, Xgl_pt_f3d*, step);
            XGLI_TRANSFORM_MC4_TO_CC(((Xgl_pt_f3h*)sp), x2, y2, z2, w2);
        } else {
            XGLI_TRANSFORM_MC3_TO_CC(sp,  x1, y1, z1, w1);
            XGLI_INCR(sp, Xgl_pt_f3d*, step);
            XGLI_TRANSFORM_MC3_TO_CC(sp, x2, y2, z2, w2);
        }
        XGLI_INCR(sp, Xgl_pt_f3d*, step);


        // Transform and calculate clip codes of first and second point
        XGLI_CALCULATE_CLIP_CODE(cc1, x1, y1, z1, w1);
        XGLI_CALCULATE_CLIP_CODE(cc2, x2, y2, z2, w2);


        //
        //  Check the clip-codes and see if the rest of the list is the same.
        //
        if (acc = cc1 & cc2) {
            //
            // Both points are outside
            //
            flag = XGLI_OUTSIDE;

            // Transform and calculate clip codes of third point
            if (use_w) {
                XGLI_TRANSFORM_MC4_TO_CC(((Xgl_pt_f3h*)sp), x1, y1, z1, w1);
            }
            else {
                XGLI_TRANSFORM_MC3_TO_CC(sp, x1, y1, z1, w1);
            }
            XGLI_CALCULATE_CLIP_CODE(cc1, x1, y1, z1, w1);
            if ((acc &= cc1) == 0) {
                flag = XGLI_CLIPPED;
                break;
            }
            XGLI_INCR(sp, Xgl_pt_f3d*, step);

            // Transform and calculate clip codes of fourth point
            if (use_w) {
                XGLI_TRANSFORM_MC4_TO_CC(((Xgl_pt_f3h*)sp), x1, y1, z1, w1);
            }
            else {
                XGLI_TRANSFORM_MC3_TO_CC(sp, x1, y1, z1, w1);
            }
            XGLI_CALCULATE_CLIP_CODE(cc1, x1, y1, z1, w1);
            if ((acc &= cc1) == 0) {
                flag = XGLI_CLIPPED;
                break;
            }
            return_index++;
        }
        else if (cc1 == 0 && cc2 == 0) {
	    //
	    //  Both points are inside.
	    //
            flag = XGLI_INSIDE;

            // Copy the first two points into output pt list
            XGLI_TRANSFORM_CC_TO_DC(dp, x1, y1, z1, w1);
            XGLI_TRANSFORM_CC_TO_DC(dp, x2, y2, z2, w2);

            // Transform and calculate clip codes of third point
            if (use_w) {
                XGLI_TRANSFORM_MC4_TO_CC(((Xgl_pt_f3h*)sp), x1, y1, z1, w1);
            }
            else {
                XGLI_TRANSFORM_MC3_TO_CC(sp, x1, y1, z1, w1);
            }
            XGLI_CALCULATE_CLIP_CODE(cc1, x1, y1, z1, w1);
            if (cc1) {
                flag = XGLI_CLIPPED;
                break;
            }
            XGLI_TRANSFORM_CC_TO_DC(dp, x1, y1, z1, w1);
            XGLI_INCR(sp, Xgl_pt_f3d*, step);

            // Transform and calculate clip codes of fourth point
            if (use_w) {
                XGLI_TRANSFORM_MC4_TO_CC(((Xgl_pt_f3h*)sp), x1, y1, z1, w1);
            }
            else {
                XGLI_TRANSFORM_MC3_TO_CC(sp, x1, y1, z1, w1);
            }
            XGLI_CALCULATE_CLIP_CODE(cc1, x1, y1, z1, w1);
            if (cc1) {
                flag = XGLI_CLIPPED;
                break;
            }
            XGLI_TRANSFORM_CC_TO_DC(dp, x1, y1, z1, w1);
            //
            // Increment the point list 
            // 
            pl1++;
            num_list++;
        }
        else {
            //
            // A clip case already
            // 
            flag = XGLI_CLIPPED;
            break;
        }
    }
    //
    // Assign the num_pt_lists
    //
    level1->setNumPointLists(num_list);
    return(flag);

}


void print_polys(XglPrimData* pd)
{
    XglLevel*         level =pd->getCurrentLevelData();
    Xgli_point_list* opl = level->getPointLists();
    Xgl_usgn32       j;
    Xgli_pointer*    tp;
    Xgl_usgn32       num_tris = level->getNumPointLists();
    Xgl_boolean      face_dist = TRUE;
    Xgl_usgn32       num_pts, i;

    if (level->getFaceAttrs()) {
         const Xgli_surf_attr_3d* surf = (const Xgli_surf_attr_3d*)level->getFaceAttrs();
        if (surf->front) 
            fprintf(stderr, "The poly is front facing\n");
            
        else 
            fprintf(stderr, "The poly is back facing\n");
    }

    for (j = 0; j < num_tris; j++, opl++) {

        num_pts = opl->current_num_points;
fprintf(stderr, "Num_pts = %d\n", num_pts);    
        tp = &(opl->geom_ptr);

        for (i = 0; i < num_pts; i++) {

            fprintf(stderr, "Pt %d = \n", i);
            fprintf(stderr, "x= %f y = %f z = %f\n", 
            ((Xgl_pt_f3d*) ((char*)tp->base_ptr + i *(tp->step_size)))->x, 
            ((Xgl_pt_f3d*)((char*)tp->base_ptr + i *(tp->step_size)))->y, 
            ((Xgl_pt_f3d*)((char*)tp->base_ptr + i *(tp->step_size)))->z);
       }

    }
}


void XglSwpCtx3dDef::handleMspsDcue(XglPrimData*     pd)
{
    XglLevel*                level = pd->getCurrentLevelData();
    Xgl_usgn32               num_pl = level->getNumPointLists();
    Xgl_usgn32               i;
    Xgli_point_list*         base_opl = level->getPointLists();
    Xgli_facet_list*         ofl = level->getFacetList();
    Xgl_facet_type           facet_type = ofl->facet_type;
    Xgl_pt_type              pt_type = Xgl_pt_type(base_opl->pt_type);
    Xgl_color*               clr_in_ptr;
    Xgl_pt_f3d*              geom_ptr;
    void                     (*fcn)(XglContext3d*, XglViewGrp3dItf*, Xgl_color*,
                               float, Xgl_color*);
    Xgl_usgn32               pt_size;
    Xgl_usgn32               num_pts;
    Xgl_usgn32               clr_in_step;
    Xgli_surf_attr_3d*       surf;
    Xgli_swp_color_selector  color_used;

    surf = (Xgli_surf_attr_3d*) level->getFaceAttrs();
    if (surf->illum_attrs->illumination == XGL_ILLUM_PER_VERTEX) 
        color_used = SWP_INTERP_VERTEX;
    else if (surf->illum_attrs->illumination == XGL_ILLUM_PER_FACET)
        color_used = SWP_FACET;
    else { // No illumination        
        color_used = li1SelectColor(pt_type, ofl,surf->front);
    }

    //
    // Note: We should be using itf_mgr->getDevice()(due to backing store)
    // Since, the color type is the same for both the primary device and
    // secondary device, the ctx->getDevice() is acceptable.
    //
    if (ctx->getDevice()->getColorType() == XGL_COLOR_RGB)
	fcn = XgliUtCalcDcueRgb;
    else
	fcn = XgliUtCalcDcueIndex;

    // 
    // If depth cue interpolation is TRUE, then the interpolation is done
    // at each vertex. If the interpolation is False, then the if vertex color
    // is present, interp is done at the vertex, if facet or context color
    // is present, interp is done per facet (using first facet color if present.
    // 
    if (ctx->getDepthCueInterp()) {
        
        // If vertex color is present
        if (color_used == SWP_INTERP_VERTEX) {
            Xgli_point_list* opl = base_opl;
            for (i = 0; i < num_pl; i++, opl++) {
                Xgl_usgn32 j;

                Xgl_color  dcue_color;
                geom_ptr = (Xgl_pt_f3d*)opl->geom_ptr.base_ptr;
                pt_size = opl->geom_ptr.step_size;
                num_pts = opl->current_num_points;
                clr_in_ptr = (Xgl_color*)opl->color_ptr.base_ptr;
                clr_in_step = opl->color_ptr.step_size;
                for (j = 0; j < num_pts; j++) {
                    (*fcn)(ctx, viewGrpItf, clr_in_ptr, geom_ptr->z, &dcue_color);
                    *clr_in_ptr = dcue_color;
                    XGLI_INCR(geom_ptr, Xgl_pt_f3d*, pt_size);
                    XGLI_INCR(clr_in_ptr, Xgl_color*, clr_in_step);
               }
           }            
        }
        else if (color_used == SWP_FACET) {
            Xgli_point_list* opl = base_opl;
            Xgl_color*       clr_out_ptr;
            Xgl_usgn32       clr_out_step;

            base_opl->pt_type |= XGL__CLR;
            ofl->facet_type = Xgl_facet_type (ofl->facet_type & ~XGL_F__CLR);
            clr_in_ptr = (Xgl_color*)ofl->color_ptr.base_ptr;
            clr_in_step = ofl->color_ptr.step_size;
            for (i = 0; i < num_pl; i++, opl++) {
                Xgl_usgn32 j;

               // Assign space for output colors
                opl->color_ptr.base_ptr = (void*)out_pt_cols[i];
                opl->color_ptr.step_size = sizeof(Xgl_color);

                geom_ptr = (Xgl_pt_f3d*)opl->geom_ptr.base_ptr;
                pt_size = opl->geom_ptr.step_size;
                num_pts = opl->current_num_points;
                clr_out_ptr = (Xgl_color*)opl->color_ptr.base_ptr;
                clr_out_step = opl->color_ptr.step_size;
                for (j = 0; j < num_pts; j++) {
                    (*fcn)(ctx, viewGrpItf, clr_in_ptr, geom_ptr->z, clr_out_ptr);
                    XGLI_INCR(geom_ptr, Xgl_pt_f3d*, pt_size);
                    XGLI_INCR(clr_out_ptr, Xgl_color*, clr_out_step);
               }
               XGLI_INCR(clr_in_ptr, Xgl_color*, clr_in_step);
           }   
       }
       else if (color_used == SWP_1ST_VERTEX) {
            Xgli_point_list* opl = base_opl;
            Xgl_color*       clr_out_ptr;
            Xgl_usgn32       clr_out_step;
            Xgl_color        fct_clr;

            base_opl->pt_type |= XGL__CLR;
            ofl->facet_type = Xgl_facet_type (ofl->facet_type & ~XGL_F__CLR);
            for (i = 0; i < num_pl; i++, opl++) {
                Xgl_usgn32 j;

                fct_clr = *(Xgl_color*)opl->color_ptr.base_ptr;
               // Assign space for output colors
                opl->color_ptr.base_ptr = (void*)out_pt_cols[i];
                opl->color_ptr.step_size = sizeof(Xgl_color);

                geom_ptr = (Xgl_pt_f3d*)opl->geom_ptr.base_ptr;
                pt_size = opl->geom_ptr.step_size;
                num_pts = opl->current_num_points;
                clr_out_ptr = (Xgl_color*)opl->color_ptr.base_ptr;
                clr_out_step = opl->color_ptr.step_size;
                for (j = 0; j < num_pts; j++) {
                    (*fcn)(ctx, viewGrpItf, &fct_clr, geom_ptr->z, clr_out_ptr);
                    XGLI_INCR(geom_ptr, Xgl_pt_f3d*, pt_size);
                    XGLI_INCR(clr_out_ptr, Xgl_color*, clr_out_step);
               }
           }        
       }
       else {
            Xgli_point_list* opl = base_opl;
            Xgl_color*       clr_out_ptr;
            Xgl_usgn32       clr_out_step;

            clr_in_ptr = &surf->surf_attrs->color;
            base_opl->pt_type |= XGL__CLR;
            for (i = 0; i < num_pl; i++, opl++) {
                Xgl_usgn32 j;

               // Assign space for output colors
                opl->color_ptr.base_ptr = (void*)out_pt_cols[i];
                opl->color_ptr.step_size = sizeof(Xgl_color);

                geom_ptr = (Xgl_pt_f3d*)opl->geom_ptr.base_ptr;
                pt_size = opl->geom_ptr.step_size;
                num_pts = opl->current_num_points;
                clr_out_ptr = (Xgl_color*)opl->color_ptr.base_ptr;
                clr_out_step = opl->color_ptr.step_size;
                for (j = 0; j < num_pts; j++) {
                    (*fcn)(ctx, viewGrpItf, clr_in_ptr, geom_ptr->z, clr_out_ptr);
                    XGLI_INCR(geom_ptr, Xgl_pt_f3d*, pt_size);
                    XGLI_INCR(clr_out_ptr, Xgl_color*, clr_out_step);
               }
           }   
        }         
    }
    else { // There is no interpolation
        // If vertex color is present
        if (color_used == SWP_INTERP_VERTEX) {
            Xgli_point_list* opl = base_opl;
            for (i = 0; i < num_pl; i++, opl++) {
                Xgl_usgn32 j;
                Xgl_color  dcue_color;
                geom_ptr = (Xgl_pt_f3d*)opl->geom_ptr.base_ptr;
                pt_size = opl->geom_ptr.step_size;
                num_pts = opl->current_num_points;
                clr_in_ptr = (Xgl_color*)opl->color_ptr.base_ptr;
                clr_in_step = opl->color_ptr.step_size;
                for (j = 0; j < num_pts; j++) {
                    (*fcn)(ctx, viewGrpItf, clr_in_ptr, geom_ptr->z, &dcue_color);
                    *clr_in_ptr = dcue_color;
                    XGLI_INCR(geom_ptr, Xgl_pt_f3d*, pt_size);
                    XGLI_INCR(clr_in_ptr, Xgl_color*, clr_in_step);
               }
           }            
        }
        // If facet color is present
        else if (color_used == SWP_FACET) {
            float      z;
            Xgl_color  dcue_color;
            Xgli_point_list* opl = base_opl;

            clr_in_ptr = (Xgl_color*)ofl->color_ptr.base_ptr;
            clr_in_step = ofl->color_ptr.step_size;
            for (i = 0; i < num_pl; i++, opl++) {
                z = ((Xgl_pt_f3d*)opl->geom_ptr.base_ptr)->z;
                (*fcn)(ctx, viewGrpItf, clr_in_ptr, z, &dcue_color);
                *clr_in_ptr = dcue_color;
                XGLI_INCR(clr_in_ptr, Xgl_color*, clr_in_step);
           }            
        }
        else if (color_used == SWP_1ST_VERTEX) {
            float      z;
            Xgli_point_list* opl = base_opl;
            Xgl_color* clr_out_ptr;
            Xgl_usgn32 clr_out_step;

            clr_out_ptr = (Xgl_color*)ofl->color_ptr.base_ptr;
            clr_out_step = ofl->color_ptr.step_size;
            for (i = 0; i < num_pl; i++, opl++) {
                clr_in_ptr = (Xgl_color*)opl->color_ptr.base_ptr;
                z = ((Xgl_pt_f3d*)opl->geom_ptr.base_ptr)->z;
                (*fcn)(ctx, viewGrpItf, clr_in_ptr, z, clr_out_ptr);
                XGLI_INCR(clr_out_ptr, Xgl_color*, clr_out_step);
           }            
        }

        // use context color
        else {
            float      z;
            Xgl_color* clr_out_ptr;
            Xgl_usgn32 clr_out_step;
            Xgli_point_list* opl = base_opl;

            clr_in_ptr = &surf->surf_attrs->color;
            ofl->facet_type = Xgl_facet_type(ofl->facet_type | XGL_F__CLR);
            clr_out_ptr = (Xgl_color*)ofl->color_ptr.base_ptr;
            clr_out_step = ofl->color_ptr.step_size;

            for (i = 0; i < num_pl; i++, opl++) {
                z = ((Xgl_pt_f3d*)opl->geom_ptr.base_ptr)->z;
                (*fcn)(ctx, viewGrpItf, clr_in_ptr, z, clr_out_ptr);
                XGLI_INCR(clr_out_ptr, Xgl_color*, clr_out_step);
           }            
        }
    }
}


