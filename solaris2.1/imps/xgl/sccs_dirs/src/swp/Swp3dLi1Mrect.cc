/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)Swp3dLi1Mrect.cc 1.12 92/10/23 SMI"   /* SOURCE   */

#include <math.h>
#include <malloc.h>
#include "xgli/utils.h"
#include "xgli/SysState.h"
#include "xgli/Context3d.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/PrimData.h"
#include "xgli/RectData3d.h"
#include "xgli/Transform.h"
#include "xgli/CheckBbox.h"
#include "SwpCtx3dDef.h"

#define EPSILON 1e-4
#define iflags  orig_num_points         // unused field in prim-data.
#define COLORS_ALLOCATED 0x01

//
//  Forward declarations
//
extern Xgl_sgn32 XgliUtModelClipMarker(
    XglContext3d*,
    XglViewGrp3dItf*,
    Xgli_api_data*,
    Xgli_api_data*);

extern void xgli_swp_depth_cue_ann_pgon(
    XglContext3d*,
    XglItfMgr3d*,
    XglViewGrp3dItf*,
    const Xgli_surf_attr_3d*,
    Xgl_usgn32,
    Xgli_point_list*,
    Xgli_facet_list*,
    Xgli_point_list*,
    Xgli_facet_list*);


int XglSwpCtx3dDef::li1MultiRectangle(XglRectData3d* rect_data,
                                      Xgl_boolean    do_retained)
{
register Xgl_sgn32		j;
register XglRectList3d          *rect_list;
XglSysState                     *sysState;
Xgl_sgn32			num_rects;
Xgl_facet_list			facet_list;
Xgl_pt_list			*rects, *rect_pline;
Xgl_normal_facet		*facets, *facet;

  TRACE("XglSwpCtx3dDef::li1MultiRectangle");

  rect_list = rect_data->getCurrentLevelData();
  if (rect_list->getNumRects() <= 0)
      return 0;

  //
  // Check for annotation case
  //
  if (rect_list->rectDataType == XGL_MULTIRECT_AF3D ||
      rect_list->rectDataType == XGL_MULTIRECT_AD3D) {
    handleAnnotRect(rect_data, do_retained);
    return 0;
  }

  sysState = ((XglObject*) ctx)->getSysState();

  num_rects = rect_list->getNumRects();
  if (rect_list->rectDataType == XGL_MULTIRECT_F3D) {
    register Xgl_pt_flag_f3d        *m, *mlines;

    //
    // We'll need *some* memory!
    //
    if (!(mlines = (Xgl_pt_flag_f3d *)malloc((unsigned int)(num_rects * 4 * sizeof(Xgl_pt_flag_f3d))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      return 0;   
    }
    if (!(facets = (Xgl_normal_facet *)malloc((unsigned int)(num_rects * sizeof(Xgl_normal_facet))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      XGLI_FREE(mlines);
      return 0;   
    }
    if (!(rects = (Xgl_pt_list *)malloc((unsigned int)(num_rects * sizeof(Xgl_pt_list))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      XGLI_FREE(mlines);
      XGLI_FREE(facets);
      return 0;   
    }

    facet_list.facet_type = XGL_FACET_NORMAL;
    facet_list.num_facets = num_rects;
    facet_list.facets.normal_facets = facets;

    //
    // Now, for each rectangle of the multirectangle primitive,
    // Project the unit rectangle onto the plane in MC.
    //
    rect_pline = rects;
    facet      = facets;
    m          = mlines;
    j          = 0;

    rect_list->cornerMinPtr.current_ptr = rect_list->cornerMinPtr.base_ptr;
    rect_list->cornerMaxPtr.current_ptr = rect_list->cornerMaxPtr.base_ptr;
    rect_list->edgeFlagPtr.current_ptr = rect_list->edgeFlagPtr.base_ptr;
    rect_list->dirVector1Ptr.current_ptr = rect_list->dirVector1Ptr.base_ptr;
    rect_list->dirVector2Ptr.current_ptr = rect_list->dirVector2Ptr.base_ptr;
    rect_list->normVectorPtr.current_ptr = rect_list->normVectorPtr.base_ptr;
    rect_list->dirFlagPtr.current_ptr = rect_list->dirFlagPtr.base_ptr;
    rect_list->normFlagPtr.current_ptr = rect_list->normFlagPtr.base_ptr;

    while (num_rects--) {
      Xgl_pt_f3d                *dir;
      Xgl_pt_flag_f3d           corner_min;
      Xgl_pt_f2d                corner_max;
      Xgl_usgn32		flag;
      float			ux, uy, uz, vx, vy, vz;

      rect_pline->pt_type = XGL_PT_FLAG_F3D;
      rect_pline->bbox    = (Xgl_bbox *)0;
      rect_pline->num_pts = 4;
      rect_pline->pts.flag_f3d = &m[j];

      dir = (Xgl_pt_f3d *) (rect_list->dirVector1Ptr.current_ptr);
      ux = dir->x; uy = dir->y; uz = dir->z;

      dir = (Xgl_pt_f3d *) (rect_list->dirVector2Ptr.current_ptr);
      vx = dir->x; vy = dir->y; vz = dir->z;

      if (!*((Xgl_boolean *) (rect_list->dirFlagPtr.current_ptr))) {
        register float		norm;

        if ((norm = sqrt(ux * ux + uy * uy + uz * uz)) < EPSILON)
          XGLI_DI_ERROR(sysState, "di-170", XGL_3D_CTX, "dir[0]", NULL);
        ux /= norm; uy /= norm; uz /= norm;
        if ((norm = sqrt(vx * vx + vy * vy + vz * vz)) < EPSILON)
          XGLI_DI_ERROR(sysState, "di-170", XGL_3D_CTX, "dir[1]", NULL);
        vx /= norm; vy /= norm; vz /= norm;
      }
      if (!*((Xgl_boolean *) (rect_list->normFlagPtr.current_ptr))) {
        facet->normal.x = uy * vz - uz * vy;
        facet->normal.y = ux * vz - uz * vx;
        facet->normal.z = ux * vy - uy * vx;
      } else {
        dir = (Xgl_pt_f3d *) (rect_list->normVectorPtr.current_ptr);
        facet->normal.x = dir->x;
        facet->normal.y = dir->y;
        facet->normal.z = dir->z;
      }
      corner_min = *((Xgl_pt_flag_f3d *) (rect_list->cornerMinPtr.current_ptr));
      corner_max = *((Xgl_pt_f2d *) (rect_list->cornerMaxPtr.current_ptr));
      flag = *((Xgl_usgn32 *) (rect_list->edgeFlagPtr.current_ptr));

      m[j].x = corner_min.x;
      m[j].y = corner_min.y;
      m[j].z = corner_min.z;
      m[j].flag = flag;

      j += 1;
      m[j].x = corner_min.x + ux * corner_max.x;
      m[j].y = corner_min.y + uy * corner_max.x;
      m[j].z = corner_min.z + uz * corner_max.x;
      m[j].flag = flag;

      j += 1;
      m[j].x = m[j - 1].x + vx * corner_max.y;
      m[j].y = m[j - 1].y + vy * corner_max.y;
      m[j].z = m[j - 1].z + vz * corner_max.y;
      m[j].flag = flag;

      j += 1;
      m[j].x = corner_min.x + vx * corner_max.y;
      m[j].y = corner_min.y + vy * corner_max.y;
      m[j].z = corner_min.z + vz * corner_max.y;
      m[j].flag = flag;

      j += 1;
      facet++;
      rect_pline++;
      XGLI_INCR(rect_list->cornerMinPtr.current_ptr, void*,
                rect_list->cornerMinPtr.step_size);
      XGLI_INCR(rect_list->cornerMaxPtr.current_ptr, void*,
                rect_list->cornerMaxPtr.step_size);
      XGLI_INCR(rect_list->edgeFlagPtr.current_ptr, void*,
                rect_list->edgeFlagPtr.step_size);
      XGLI_INCR(rect_list->dirVector1Ptr.current_ptr, void*,
                rect_list->dirVector1Ptr.step_size);
      XGLI_INCR(rect_list->dirVector2Ptr.current_ptr, void*,
                rect_list->dirVector2Ptr.step_size);
      XGLI_INCR(rect_list->normVectorPtr.current_ptr, void*,
                rect_list->normVectorPtr.step_size);
      XGLI_INCR(rect_list->dirFlagPtr.current_ptr, void*,
                rect_list->dirFlagPtr.step_size);
      XGLI_INCR(rect_list->normFlagPtr.current_ptr, void*,
                rect_list->normFlagPtr.step_size);
    }

    rect_data->primData->setApiData(rect_list->getNumRects(),
      XGL_FACET_FLAG_SHAPE_CONVEX | XGL_FACET_FLAG_SIDES_ARE_4, NULL,
      rect_list->bbox, rects, &facet_list);
    itfMgr->li1MultiSimplePolygon(rect_data->primData, FALSE, do_retained);

    XGLI_FREE(mlines);
    XGLI_FREE(facets);
    XGLI_FREE(rects);
  }
  else { // XGL_MULTIRECT_D3D
    register Xgl_pt_flag_f3d        *m, *mlines;

    //
    // We'll need *some* memory!
    //
    if (!(mlines = (Xgl_pt_flag_f3d *)malloc((unsigned int)(num_rects * 4 * sizeof(Xgl_pt_flag_f3d))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      return 0;
    }
    if (!(facets = (Xgl_normal_facet *)malloc((unsigned int)(num_rects * sizeof(Xgl_normal_facet))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      XGLI_FREE(mlines);
      return 0;
    }
    if (!(rects = (Xgl_pt_list *)malloc((unsigned int)(num_rects * sizeof(Xgl_pt_list))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      XGLI_FREE(mlines);
      XGLI_FREE(facets);
      return 0;
    }

    facet_list.facet_type = XGL_FACET_NORMAL;
    facet_list.num_facets = num_rects;
    facet_list.facets.normal_facets = facets;

    //
    // Now, for each rectangle of the multirectangle primitive,
    // Project the unit rectangle onto the plane in MC.
    //
    rect_pline = rects;
    facet      = facets;
    m          = mlines;
    j          = 0;

    rect_list->cornerMinPtr.current_ptr = rect_list->cornerMinPtr.base_ptr;
    rect_list->cornerMaxPtr.current_ptr = rect_list->cornerMaxPtr.base_ptr;
    rect_list->edgeFlagPtr.current_ptr = rect_list->edgeFlagPtr.base_ptr;
    rect_list->dirVector1Ptr.current_ptr = rect_list->dirVector1Ptr.base_ptr;
    rect_list->dirVector2Ptr.current_ptr = rect_list->dirVector2Ptr.base_ptr;
    rect_list->normVectorPtr.current_ptr = rect_list->normVectorPtr.base_ptr;
    rect_list->dirFlagPtr.current_ptr = rect_list->dirFlagPtr.base_ptr;
    rect_list->normFlagPtr.current_ptr = rect_list->normFlagPtr.base_ptr;

    while (num_rects--) {
      Xgl_pt_d3d                *dir;
      Xgl_pt_flag_d3d           corner_min;
      Xgl_pt_d2d                corner_max;
      Xgl_usgn32                flag;
      float                     ux, uy, uz, vx, vy, vz;

      rect_pline->pt_type = XGL_PT_FLAG_F3D;
      rect_pline->bbox    = (Xgl_bbox *)0;
      rect_pline->num_pts = 4;
      rect_pline->pts.flag_f3d = &m[j];

      dir = (Xgl_pt_d3d *) (rect_list->dirVector1Ptr.current_ptr);
      ux = dir->x; uy = dir->y; uz = dir->z;

      dir = (Xgl_pt_d3d *) (rect_list->dirVector2Ptr.current_ptr);
      vx = dir->x; vy = dir->y; vz = dir->z;

      if (!*((Xgl_boolean *) (rect_list->dirFlagPtr.current_ptr))) {
        register float          norm;

        if ((norm = sqrt(ux * ux + uy * uy + uz * uz)) < EPSILON)
          XGLI_DI_ERROR(sysState, "di-170", XGL_3D_CTX, "dir[0]", NULL);
        ux /= norm; uy /= norm; uz /= norm;
        if ((norm = sqrt(vx * vx + vy * vy + vz * vz)) < EPSILON)
          XGLI_DI_ERROR(sysState, "di-170", XGL_3D_CTX, "dir[1]", NULL);
        vx /= norm; vy /= norm; vz /= norm;
      }
      if (!*((Xgl_boolean *) (rect_list->normFlagPtr.current_ptr))) {
        facet->normal.x = uy * vz - uz * vy;
        facet->normal.y = ux * vz - uz * vx;
        facet->normal.z = ux * vy - uy * vx;
      } else {
        dir = (Xgl_pt_d3d *) (rect_list->normVectorPtr.current_ptr);
        facet->normal.x = dir->x;
        facet->normal.y = dir->y;
        facet->normal.z = dir->z;
      }
      corner_min = *((Xgl_pt_flag_d3d *) (rect_list->cornerMinPtr.current_ptr));   
      corner_max = *((Xgl_pt_d2d *) (rect_list->cornerMaxPtr.current_ptr));
      flag = *((Xgl_usgn32 *) (rect_list->edgeFlagPtr.current_ptr));

      m[j].x = corner_min.x;
      m[j].y = corner_min.y;
      m[j].z = corner_min.z;
      m[j].flag = flag;

      j += 1;
      m[j].x = corner_min.x + ux * corner_max.x;
      m[j].y = corner_min.y + uy * corner_max.x;
      m[j].z = corner_min.z + uz * corner_max.x;
      m[j].flag = flag;

      j += 1;
      m[j].x = m[j - 1].x + vx * corner_max.y;
      m[j].y = m[j - 1].y + vy * corner_max.y;
      m[j].z = m[j - 1].z + vz * corner_max.y;
      m[j].flag = flag;

      j += 1;
      m[j].x = corner_min.x + vx * corner_max.y;
      m[j].y = corner_min.y + vy * corner_max.y;
      m[j].z = corner_min.z + vz * corner_max.y;
      m[j].flag = flag;

      j += 1;
      facet++;
      rect_pline++;
      XGLI_INCR(rect_list->cornerMinPtr.current_ptr, void*,
                rect_list->cornerMinPtr.step_size);
      XGLI_INCR(rect_list->cornerMaxPtr.current_ptr, void*,
                rect_list->cornerMaxPtr.step_size);
      XGLI_INCR(rect_list->edgeFlagPtr.current_ptr, void*,
                rect_list->edgeFlagPtr.step_size);
      XGLI_INCR(rect_list->dirVector1Ptr.current_ptr, void*,
                rect_list->dirVector1Ptr.step_size);
      XGLI_INCR(rect_list->dirVector2Ptr.current_ptr, void*,
                rect_list->dirVector2Ptr.step_size);
      XGLI_INCR(rect_list->normVectorPtr.current_ptr, void*,
                rect_list->normVectorPtr.step_size);
      XGLI_INCR(rect_list->dirFlagPtr.current_ptr, void*,
                rect_list->dirFlagPtr.step_size);
      XGLI_INCR(rect_list->normFlagPtr.current_ptr, void*,
                rect_list->normFlagPtr.step_size);
    }

    rect_data->primData->setApiData(rect_list->getNumRects(),
      XGL_FACET_FLAG_SHAPE_CONVEX | XGL_FACET_FLAG_SIDES_ARE_4, NULL,
      rect_list->bbox, rects, &facet_list);
    itfMgr->li1MultiSimplePolygon(rect_data->primData, FALSE, do_retained);

    XGLI_FREE(mlines);
    XGLI_FREE(facets);
    XGLI_FREE(rects);
  }
  return 0;
}


void XglSwpCtx3dDef::handleAnnotRect(XglRectData3d*  rect_data,
                                     Xgl_boolean      do_retained)
{
const Xgli_surf_attr_3d         *front_attrs;
XglRectList3d                   *rect_list;
XglPrimData                     *pd;
XglSysState                     *sysState;
Xgl_pt_list                     corner_min_list, temp_pt_list;
Xgli_api_data                   *api_data, temp_api_data1, temp_api_data2;
XglLevel                        *level0, *level1, *level2, *level3;
Xgli_point_list                 *pl, *pl2, *pl3, *pl3_base;
Xgli_facet_list                 *fl3;
Xgl_matrix_f3d                  *matrix, *matrix2;
Xgl_boolean                     picking_done;
Xgl_usgn32                      step, n_pts, n_lists, status, *flagp;
Xgl_sgn32                       i, j, num_rects;
float                           *w;
void                            *temp_ptr;

  TRACE("XglSwpCtx3dDef::handleAnnotRect");

  rect_list = rect_data->getCurrentLevelData();
  pd = rect_data->primData;

  //
  // Check if there is a bounding box provided for the entire
  // multirect data.  If yes, calculate the geometry status.
  //
  if (!rect_list->bbox)
    status = 0;
  else if (rect_list->bbox->bbox_type == XGL_BBOX_STATUS)
    status = ((Xgl_bbox_status*) rect_list->bbox)->box.status;
  else
    status = XgliUt3dCheckBbox(ctx, XGL_PRIM_MULTIRECTANGLE, rect_list->bbox);

  if ((status & XGL_GEOM_STATUS_MODEL_REJECT) ||
      (status & XGL_GEOM_STATUS_VIEW_REJECT)) return;

  if (status & XGL_GEOM_STATUS_VIEW_SMALL)
    num_rects = 1;
  else
    num_rects = rect_list->getNumRects();

  sysState = ((XglObject*) ctx)->getSysState();

  if (rect_list->rectDataType == XGL_MULTIRECT_AF3D) {
    Xgl_pt_flag_f3d temp_pt, *sp;
    Xgl_pt_f3d      *dp;
    Xgl_pt_f2d      *corner_max_list;

    //
    // Malloc an array of points and copy the list of rectangle reference
    // pts. from rect_list to this array.
    //
    corner_min_list.pt_type = XGL_PT_FLAG_F3D;
    corner_min_list.bbox    = rect_list->bbox;
    corner_min_list.num_pts = num_rects;
    if (!(corner_min_list.pts.flag_f3d = (Xgl_pt_flag_f3d *)malloc((unsigned int)(num_rects * sizeof(Xgl_pt_flag_f3d))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      return;
    }

    rect_list->cornerMinPtr.current_ptr = rect_list->cornerMinPtr.base_ptr;
    step = rect_list->cornerMinPtr.step_size;
    for (i = 0; i < num_rects; i++) {
      corner_min_list.pts.flag_f3d[i] = *((Xgl_pt_flag_f3d *)
                                      (rect_list->cornerMinPtr.current_ptr));
      XGLI_INCR(rect_list->cornerMinPtr.current_ptr, void*, step);
    }

    pd->setApiData(1, XGL_FACET_NONE, NULL, corner_min_list.bbox, &corner_min_list,
                   (Xgl_facet_list*) NULL);
    api_data = pd->getApiData();

    //
    // malloc an array of points to store the lists of corner_max pts.
    //
    if (!(corner_max_list = (Xgl_pt_f2d *)malloc((unsigned int)
                                          (num_rects * sizeof(Xgl_pt_f2d))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      XGLI_FREE(corner_min_list.pts.flag_f3d);
      return;
    }

    rect_list->cornerMaxPtr.current_ptr = rect_list->cornerMaxPtr.base_ptr;
    if (ctx->getModelClipPlaneNum() &&
        !(status & XGL_GEOM_STATUS_MODEL_ACCEPT)) {
      // 
      // set up a tempory Xgli_api_data structure to be used in calling
      // XgliUtModelClipMarker().
      //
      temp_pt_list.pt_type = XGL_PT_FLAG_F3D;
      temp_pt_list.pts.flag_f3d = &temp_pt;
      temp_pt_list.bbox = NULL;
      temp_pt_list.num_pts = 1;
  
      temp_api_data1.point_data = api_data->point_data;
      temp_api_data1.point_data.pt_lists = &temp_pt_list;
  
      for (i = 0, j = 0; i < num_rects; i++) {
        //
        // Model clip the reference pts. of the multi-rects one by one.
        //
        temp_pt = corner_min_list.pts.flag_f3d[i];
        if (XgliUtModelClipMarker(ctx, viewGrpItf, &temp_api_data1,
                                  &temp_api_data2)) {
          if (temp_api_data2.point_data.pt_lists->num_pts) {
            //
            // If this rect corner_min pt. isn't clipped, then retain it in
            // corner_min_list and do any necessary shifting of the pt. in
            // the corner_min_list array if needed.
            //
            if (i != j) corner_min_list.pts.flag_f3d[j] = temp_pt;

            //
            // Save the corresponding corner_max pt.
            //
            corner_max_list[j++] = *((Xgl_pt_f2d *)
                                     (rect_list->cornerMaxPtr.current_ptr));
          }
        } else {
          //
          // If an error ocurred in XgliUtModelClipMarker(), then free
          // all the malloc'ed memory and return.
          //
          if (temp_api_data2.point_data.pt_lists)
            XGLI_FREE(temp_api_data2.point_data.pt_lists);
          XGLI_FREE(corner_min_list.pts.flag_f3d);
          XGLI_FREE(corner_max_list);
          return;
        }
        XGLI_INCR(rect_list->cornerMaxPtr.current_ptr, void*, step);
      }
      //
      // record the number of corner_min pts. of the multi-rects that are
      // within the model clip volume.
      //
      corner_min_list.num_pts = j;

      if (temp_api_data2.point_data.pt_lists)
        XGLI_FREE(temp_api_data2.point_data.pt_lists);

      if (!corner_min_list.num_pts) {
        //
        // All rects' corner_min points are clipped, so free all the malloc'ed
        // memory and return.
        //
        XGLI_FREE(corner_min_list.pts.flag_f3d);
        XGLI_FREE(corner_max_list);
        return;
      }
    } else {
      //
      // Model clipping aren`t enabled, so copy all the corner_max pts.
      // from rect_list to the corner_max_list array.
      //
      for (i = 0; i < num_rects; i++) {
        corner_max_list[i] = *((Xgl_pt_f2d *)
                               (rect_list->cornerMaxPtr.current_ptr));
        XGLI_INCR(rect_list->cornerMaxPtr.current_ptr, void*, step);
      }
    }

    //
    // Create another PrimData level to store the list of
    // transformed corner_min pts. of the multi-rects.
    //
    level0 = pd->getCurrentLevelData();
    pd->newLevel(TRUE);
    level1 = pd->getCurrentLevelData();
    pl = level1->getPointLists();

    matrix = (Xgl_matrix_f3d *) viewGrpItf->getMcToDc()->getMatrix();
    sp = (Xgl_pt_flag_f3d*) pl->geom_ptr.base_ptr;
    step = pl->geom_ptr.step_size;
    n_pts = pl->current_num_points;

    //
    // Malloc an array of floats to save the w components of the
    // transformed corner_min pts.
    //
    if (!(w = (float *)malloc((unsigned int)(n_pts * sizeof(float))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      XGLI_FREE(corner_min_list.pts.flag_f3d);
      XGLI_FREE(corner_max_list);
      return;
    }

    //
    // Transform the corner_min pts. of the multi-rects from MC to DC.
    //
    for (i = 0; i < n_pts; i++) {
      temp_pt = *sp;
      sp->x = temp_pt.x * (*matrix)[0][0] +
              temp_pt.y * (*matrix)[1][0] +
              temp_pt.z * (*matrix)[2][0] + (*matrix)[3][0];

      sp->y = temp_pt.x * (*matrix)[0][1] +
              temp_pt.y * (*matrix)[1][1] +
              temp_pt.z * (*matrix)[2][1] + (*matrix)[3][1];

      sp->z = temp_pt.x * (*matrix)[0][2] +
              temp_pt.y * (*matrix)[1][2] +
              temp_pt.z * (*matrix)[2][2] + (*matrix)[3][2];
 
      w[i]  = temp_pt.x * (*matrix)[0][3] + 
              temp_pt.y * (*matrix)[1][3] + 
              temp_pt.z * (*matrix)[2][3] + (*matrix)[3][3];
      XGLI_INCR(sp, Xgl_pt_flag_f3d*, step);
    }

    matrix = (Xgl_matrix_f3d *) viewGrpItf->getVdcToDc()->getMatrix();
    matrix2 = (Xgl_matrix_f3d *) viewGrpItf->getDcToMc()->getMatrix();

    //
    // Malloc an array of pts. to store the rectangle to be drawn.
    //
    if (!(temp_ptr = (void *)malloc((unsigned int)
                                    (4 * sizeof(Xgl_pt_f3d))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      XGLI_FREE(corner_min_list.pts.flag_f3d);
      XGLI_FREE(corner_max_list);
      XGLI_FREE(w);
      return;
    }

    sp = (Xgl_pt_flag_f3d*) pl->geom_ptr.base_ptr;
    front_attrs = ctx->getSurfFrontAttr3d();

    //
    // From each of the corner_min pts. of the multi-rects and the
    // corresponding corner_max pt., build a rectangle in DC.
    // Then transform, clip, and draw the rectangle.
    //
    for (i = 0, picking_done = 0; i < n_pts && !picking_done; i++) {
      // 
      // Create a new level to store the rectangle to be built.
      //
      pd->saveLevel();
      pd->newLevel(TRUE);
      level2 = pd->getCurrentLevelData();
      pl2 = level2->getPointLists();
      pl2->pt_type = XGL_PT_F3D;
      pl2->current_num_points = 4;
      pl2->geom_ptr.step_size = sizeof(Xgl_pt_f3d);
      pl2->geom_ptr.base_ptr = temp_ptr;


      //
      // Calculate each pt. of the rectangle,
      // and transform it from DC to MC,
      // and store it in level 2 of the PrimData.
      //

      dp = (Xgl_pt_f3d*) pl2->geom_ptr.base_ptr;

      temp_pt.x = sp->x;
      temp_pt.y = sp->y;

      dp->x = temp_pt.x * (*matrix2)[0][0] +
              temp_pt.y * (*matrix2)[1][0] +
              sp->z     * (*matrix2)[2][0] +
              w[i]      * (*matrix2)[3][0];
 
      dp->y = temp_pt.x * (*matrix2)[0][1] +
              temp_pt.y * (*matrix2)[1][1] +
              sp->z     * (*matrix2)[2][1] +
              w[i]      * (*matrix2)[3][1];
   
      dp->z = temp_pt.x * (*matrix2)[0][2] +
              temp_pt.y * (*matrix2)[1][2] +
              sp->z     * (*matrix2)[2][2] +
              w[i]      * (*matrix2)[3][2];
      dp++;

      temp_pt.x = sp->x + corner_max_list[i].x * w[i] * (*matrix)[0][0];
      temp_pt.y = sp->y;

      dp->x = temp_pt.x * (*matrix2)[0][0] +
              temp_pt.y * (*matrix2)[1][0] +
              sp->z     * (*matrix2)[2][0] +
              w[i]      * (*matrix2)[3][0];
 
      dp->y = temp_pt.x * (*matrix2)[0][1] +
              temp_pt.y * (*matrix2)[1][1] +
              sp->z     * (*matrix2)[2][1] +
              w[i]      * (*matrix2)[3][1];
   
      dp->z = temp_pt.x * (*matrix2)[0][2] +
              temp_pt.y * (*matrix2)[1][2] +
              sp->z     * (*matrix2)[2][2] +
              w[i]      * (*matrix2)[3][2];
      dp++;

      temp_pt.x = sp->x + corner_max_list[i].x * w[i] * (*matrix)[0][0];
      temp_pt.y = sp->y + corner_max_list[i].y * w[i] * (*matrix)[1][1];

      dp->x = temp_pt.x * (*matrix2)[0][0] +
              temp_pt.y * (*matrix2)[1][0] +
              sp->z     * (*matrix2)[2][0] +
              w[i]      * (*matrix2)[3][0];

      dp->y = temp_pt.x * (*matrix2)[0][1] +
              temp_pt.y * (*matrix2)[1][1] +
              sp->z     * (*matrix2)[2][1] +
              w[i]      * (*matrix2)[3][1];
  
      dp->z = temp_pt.x * (*matrix2)[0][2] +
              temp_pt.y * (*matrix2)[1][2] +
              sp->z     * (*matrix2)[2][2] +
              w[i]      * (*matrix2)[3][2];
      dp++;

      temp_pt.x = sp->x; 
      temp_pt.y = sp->y + corner_max_list[i].y * w[i] * (*matrix)[1][1];
 
      dp->x = temp_pt.x * (*matrix2)[0][0] + 
              temp_pt.y * (*matrix2)[1][0] + 
              sp->z     * (*matrix2)[2][0] +
              w[i]      * (*matrix2)[3][0];
 
      dp->y = temp_pt.x * (*matrix2)[0][1] + 
              temp_pt.y * (*matrix2)[1][1] + 
              sp->z     * (*matrix2)[2][1] + 
              w[i]      * (*matrix2)[3][1]; 
   
      dp->z = temp_pt.x * (*matrix2)[0][2] + 
              temp_pt.y * (*matrix2)[1][2] + 
              sp->z     * (*matrix2)[2][2] + 
              w[i]      * (*matrix2)[3][2]; 
      dp++;

      pd->newLevel(TRUE);
      level3 = pd->getCurrentLevelData();
      pl3 = pl3_base = level3->getPointLists();
      fl3 = level3->getFacetList();

      //
      //  Transform the rect and check the clip status.
      //
      pl3->geom_ptr.step_size = sizeof(Xgl_pt_f3d);
      pl3->geom_ptr.base_ptr = (void*) malloc(
        (unsigned int) (3 * pl2->current_num_points * sizeof(Xgl_pt_f3d)));

      pl3->flag_ptr.step_size = sizeof(Xgl_usgn32);
      pl3->flag_ptr.base_ptr = (void*) malloc(
        (unsigned int) (3 * pl2->current_num_points * sizeof(Xgl_usgn32)));
      pl3->iflags = pl2->iflags = 0;

      //
      //  fill in the flag list.
      //
      flagp = (Xgl_usgn32*) pl3->flag_ptr.base_ptr;
      pl3->pt_type |= XGL__FLG;
      for (j = 0; j < pl2->current_num_points; j++)
        *flagp++ = sp->flag;

      status = transformPgon3d(pl2, pl3);
      if (status != XGLI_OUTSIDE) {
        if (status == XGLI_CLIPPED) clipPolygon(pl2, pl3);
        if (pl3->current_num_points) pl3++;
      }

      //
      //  Draw the rectangle.
      //
      n_lists = (Xgl_usgn32) (pl3 - pl3_base);
      if (n_lists) {
        level3->setNumPointLists(n_lists);
        level3->setFaceAttrs((void*)front_attrs);

        if (ctx->getDepthCueMode() != XGL_DEPTH_CUE_OFF) {
          xgli_swp_depth_cue_ann_pgon(ctx, itfMgr, viewGrpItf, front_attrs,
                                      n_lists, pl3_base, fl3, pl3_base, fl3);
        }

        if (ctx->getPickEnable()) {
          if (pickPolygon(front_attrs, n_lists, pl3_base)) picking_done = 1;
        }
        else
          itfMgr->li2GeneralPolygon(pd, FALSE, do_retained);
      }

      //
      //  Free the malloc'ed point lists in Level 3.
      //  If the last point-list was outside, then we malloc'ed an
      //  extra list.
      //
      if (status == XGLI_OUTSIDE) n_lists++;
      pl3 = pl3_base;

      for (j = 0; j < n_lists; j++) {
        XGLI_FREE(pl3->geom_ptr.base_ptr);
        XGLI_FREE(pl3->flag_ptr.base_ptr);
        if (pl3->iflags & COLORS_ALLOCATED)
          XGLI_FREE(pl3->color_ptr.base_ptr);
        pl3++;
      }

      pd->restoreLevel();
      sp++;
    }

    //
    // All the rectangles have been drawn.  So free all the malloc'ed memory
    // and return.
    //
    XGLI_FREE(corner_min_list.pts.flag_f3d);
    XGLI_FREE(corner_max_list);
    XGLI_FREE(w);
    XGLI_FREE(temp_ptr);
  }
  else { // XGL_MULTIRECT_AD3D
    Xgl_pt_flag_d3d *pt_flag_d3d;
    Xgl_pt_flag_f3d temp_pt, *sp;
    Xgl_pt_f3d      *dp;
    Xgl_pt_f2d      *corner_max_list;
    Xgl_pt_d2d      *pt_d2d;

    //
    // Malloc an array of points and copy the list of rectangle reference
    // pts. from rect_list to this array.
    //
    corner_min_list.pt_type = XGL_PT_FLAG_F3D;
    corner_min_list.bbox    = rect_list->bbox;
    corner_min_list.num_pts = num_rects;
    if (!(corner_min_list.pts.flag_f3d = (Xgl_pt_flag_f3d *)malloc((unsigned int)(num_rects * sizeof(Xgl_pt_flag_f3d))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      return;
    }

    rect_list->cornerMinPtr.current_ptr = rect_list->cornerMinPtr.base_ptr;
    step = rect_list->cornerMinPtr.step_size;
    for (i = 0; i < num_rects; i++) {
      pt_flag_d3d = (Xgl_pt_flag_d3d *) (rect_list->cornerMinPtr.current_ptr);
      corner_min_list.pts.flag_f3d[i].x = pt_flag_d3d->x;
      corner_min_list.pts.flag_f3d[i].y = pt_flag_d3d->y;
      corner_min_list.pts.flag_f3d[i].z = pt_flag_d3d->z;
      corner_min_list.pts.flag_f3d[i].flag = pt_flag_d3d->flag;

      XGLI_INCR(rect_list->cornerMinPtr.current_ptr, void*, step);
    }

    pd->setApiData(1, XGL_FACET_NONE, NULL, corner_min_list.bbox, &corner_min_list,
                   (Xgl_facet_list*) NULL);
    api_data = pd->getApiData();

    //
    // malloc an array of points to store the lists of corner_max pts.
    //
    if (!(corner_max_list = (Xgl_pt_f2d *)malloc((unsigned int)
                                          (num_rects * sizeof(Xgl_pt_f2d))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      XGLI_FREE(corner_min_list.pts.flag_f3d);
      return;
    }

    rect_list->cornerMaxPtr.current_ptr = rect_list->cornerMaxPtr.base_ptr;
    if (ctx->getModelClipPlaneNum() &&
        !(status & XGL_GEOM_STATUS_MODEL_ACCEPT)) {
      // 
      // set up a tempory Xgli_api_data structure to be used in calling
      // XgliUtModelClipMarker().
      //
      temp_pt_list.pt_type = XGL_PT_FLAG_F3D;
      temp_pt_list.pts.flag_f3d = &temp_pt;
      temp_pt_list.bbox = NULL;
      temp_pt_list.num_pts = 1;

      temp_api_data1.point_data = api_data->point_data;
      temp_api_data1.point_data.pt_lists = &temp_pt_list;

      for (i = 0, j = 0; i < num_rects; i++) {
        //
        // Model clip the reference pts. of the multi-rects one by one.
        //
        temp_pt = corner_min_list.pts.flag_f3d[i];
        if (XgliUtModelClipMarker(ctx, viewGrpItf, &temp_api_data1,
                                  &temp_api_data2)) {
          if (temp_api_data2.point_data.pt_lists->num_pts) {
            //
            // If this rect corner_min pt. isn't clipped, then retain it in
            // corner_min_list and do any necessary shifting of the pt. in
            // the corner_min_list array if needed.
            //
            if (i != j) corner_min_list.pts.flag_f3d[j] = temp_pt;

            //
            // Save the corresponding corner_max pt.
            //
            pt_d2d = (Xgl_pt_d2d *) (rect_list->cornerMaxPtr.current_ptr);
            corner_max_list[j].x = pt_d2d->x;
            corner_max_list[j++].y = pt_d2d->y;
          }
        } else {
          //
          // If an error ocurred in XgliUtModelClipMarker(), then free
          // all the malloc'ed memory and return.
          //
          if (temp_api_data2.point_data.pt_lists)
            XGLI_FREE(temp_api_data2.point_data.pt_lists);
          XGLI_FREE(corner_min_list.pts.flag_f3d);
          XGLI_FREE(corner_max_list);
          return;
        }
        XGLI_INCR(rect_list->cornerMaxPtr.current_ptr, void*, step);
      }
      //
      // record the number of corner_min pts. of the multi-rects that are
      // within the model clip volume.
      //
      corner_min_list.num_pts = j;

      if (temp_api_data2.point_data.pt_lists)
        XGLI_FREE(temp_api_data2.point_data.pt_lists);

      if (!corner_min_list.num_pts) {
        //
        // All rects' corner_min points are clipped, so free all the malloc'ed
        // memory and return.
        //
        XGLI_FREE(corner_min_list.pts.flag_f3d);
        XGLI_FREE(corner_max_list);
        return;
      }
    } else {
      //
      // Model clipping aren`t enabled, so copy all the corner_max pts.
      // from rect_list to the corner_max_list array.
      //
      for (i = 0; i < num_rects; i++) {
        pt_d2d = (Xgl_pt_d2d *) (rect_list->cornerMaxPtr.current_ptr);
        corner_max_list[i].x = pt_d2d->x;
        corner_max_list[i].y = pt_d2d->y;
        XGLI_INCR(rect_list->cornerMaxPtr.current_ptr, void*, step);
      }
    }  

    //
    // Create another PrimData level to store the list of
    // transformed corner_min pts. of the multi-rects.
    //
    level0 = pd->getCurrentLevelData();
    pd->newLevel(TRUE);
    level1 = pd->getCurrentLevelData();
    pl = level1->getPointLists();

    matrix = (Xgl_matrix_f3d *) viewGrpItf->getMcToDc()->getMatrix();
    sp = (Xgl_pt_flag_f3d*) pl->geom_ptr.base_ptr;
    step = pl->geom_ptr.step_size;
    n_pts = pl->current_num_points;

    //
    // Malloc an array of floats to save the w components of the
    // transformed corner_min pts.
    //
    if (!(w = (float *)malloc((unsigned int)(n_pts * sizeof(float))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      XGLI_FREE(corner_min_list.pts.flag_f3d);
      XGLI_FREE(corner_max_list);
      return;
    }

    //
    // Transform the corner_min pts. of the multi-rects from MC to DC.
    //
    for (i = 0; i < n_pts; i++) {
      temp_pt = *sp;
      sp->x = temp_pt.x * (*matrix)[0][0] +
              temp_pt.y * (*matrix)[1][0] +
              temp_pt.z * (*matrix)[2][0] + (*matrix)[3][0];

      sp->y = temp_pt.x * (*matrix)[0][1] +
              temp_pt.y * (*matrix)[1][1] +
              temp_pt.z * (*matrix)[2][1] + (*matrix)[3][1];

      sp->z = temp_pt.x * (*matrix)[0][2] +
              temp_pt.y * (*matrix)[1][2] +
              temp_pt.z * (*matrix)[2][2] + (*matrix)[3][2];

      w[i]  = temp_pt.x * (*matrix)[0][3] +
              temp_pt.y * (*matrix)[1][3] +
              temp_pt.z * (*matrix)[2][3] + (*matrix)[3][3];
      XGLI_INCR(sp, Xgl_pt_flag_f3d*, step);
    }

    matrix = (Xgl_matrix_f3d *) viewGrpItf->getVdcToDc()->getMatrix();
    matrix2 = (Xgl_matrix_f3d *) viewGrpItf->getDcToMc()->getMatrix();

    //
    // Malloc an array of pts. to store the rectangle to be drawn.
    //
    if (!(temp_ptr = (void *)malloc((unsigned int)
                                    (4 * sizeof(Xgl_pt_f3d))))) {
      XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
      XGLI_FREE(corner_min_list.pts.flag_f3d);
      XGLI_FREE(corner_max_list);
      XGLI_FREE(w);
      return;
    }

    sp = (Xgl_pt_flag_f3d*) pl->geom_ptr.base_ptr;
    front_attrs = ctx->getSurfFrontAttr3d();

    //
    // From each of the corner_min pts. of the multi-rects and the
    // corresponding corner_max pt., build a rectangle in DC.
    // Then transform, clip, and draw the rectangle.
    //
    for (i = 0, picking_done = 0; i < n_pts && !picking_done; i++) {
      // 
      // Create a new level to store the rectangle to be built.
      //
      pd->saveLevel();
      pd->newLevel(TRUE);
      level2 = pd->getCurrentLevelData();
      pl2 = level2->getPointLists();
      pl2->pt_type = XGL_PT_F3D;
      pl2->current_num_points = 4;
      pl2->geom_ptr.step_size = sizeof(Xgl_pt_f3d);
      pl2->geom_ptr.base_ptr = temp_ptr;


      // 
      // Calculate each pt. of the rectangle,
      // and transform it from DC to MC,
      // and store it in level 2 of the PrimData.
      //

      dp = (Xgl_pt_f3d*) pl2->geom_ptr.base_ptr;

      temp_pt.x = sp->x;
      temp_pt.y = sp->y;

      dp->x = temp_pt.x * (*matrix2)[0][0] +
              temp_pt.y * (*matrix2)[1][0] +
              sp->z     * (*matrix2)[2][0] +
              w[i]      * (*matrix2)[3][0];

      dp->y = temp_pt.x * (*matrix2)[0][1] +
              temp_pt.y * (*matrix2)[1][1] +
              sp->z     * (*matrix2)[2][1] +
              w[i]      * (*matrix2)[3][1];

      dp->z = temp_pt.x * (*matrix2)[0][2] +
              temp_pt.y * (*matrix2)[1][2] +
              sp->z     * (*matrix2)[2][2] +
              w[i]      * (*matrix2)[3][2];
      dp++;

      temp_pt.x = sp->x + corner_max_list[i].x * w[i] * (*matrix)[0][0];
      temp_pt.y = sp->y;

      dp->x = temp_pt.x * (*matrix2)[0][0] +
              temp_pt.y * (*matrix2)[1][0] +
              sp->z     * (*matrix2)[2][0] +
              w[i]      * (*matrix2)[3][0];

      dp->y = temp_pt.x * (*matrix2)[0][1] +
              temp_pt.y * (*matrix2)[1][1] +
              sp->z     * (*matrix2)[2][1] +
              w[i]      * (*matrix2)[3][1];

      dp->z = temp_pt.x * (*matrix2)[0][2] +
              temp_pt.y * (*matrix2)[1][2] +
              sp->z     * (*matrix2)[2][2] +
              w[i]      * (*matrix2)[3][2];
      dp++;

      temp_pt.x = sp->x + corner_max_list[i].x * w[i] * (*matrix)[0][0];
      temp_pt.y = sp->y + corner_max_list[i].y * w[i] * (*matrix)[1][1];

      dp->x = temp_pt.x * (*matrix2)[0][0] +
              temp_pt.y * (*matrix2)[1][0] +
              sp->z     * (*matrix2)[2][0] +
              w[i]      * (*matrix2)[3][0];

      dp->y = temp_pt.x * (*matrix2)[0][1] +
              temp_pt.y * (*matrix2)[1][1] +
              sp->z     * (*matrix2)[2][1] +
              w[i]      * (*matrix2)[3][1];

      dp->z = temp_pt.x * (*matrix2)[0][2] +
              temp_pt.y * (*matrix2)[1][2] +
              sp->z     * (*matrix2)[2][2] +
              w[i]      * (*matrix2)[3][2];
      dp++;

      temp_pt.x = sp->x;
      temp_pt.y = sp->y + corner_max_list[i].y * w[i] * (*matrix)[1][1];

      dp->x = temp_pt.x * (*matrix2)[0][0] +
              temp_pt.y * (*matrix2)[1][0] +
              sp->z     * (*matrix2)[2][0] +
              w[i]      * (*matrix2)[3][0];

      dp->y = temp_pt.x * (*matrix2)[0][1] +
              temp_pt.y * (*matrix2)[1][1] +
              sp->z     * (*matrix2)[2][1] +
              w[i]      * (*matrix2)[3][1];

      dp->z = temp_pt.x * (*matrix2)[0][2] +
              temp_pt.y * (*matrix2)[1][2] +
              sp->z     * (*matrix2)[2][2] +
              w[i]      * (*matrix2)[3][2];
      dp++;

      pd->newLevel(TRUE);
      level3 = pd->getCurrentLevelData();
      pl3 = pl3_base = level3->getPointLists();
      fl3 = level3->getFacetList();

      //
      //  Transform the rect and check the clip status.
      //
      pl3->geom_ptr.step_size = sizeof(Xgl_pt_f3d);
      pl3->geom_ptr.base_ptr = (void*) malloc(
        (unsigned int) (3 * pl2->current_num_points * sizeof(Xgl_pt_f3d)));

      pl3->flag_ptr.step_size = sizeof(Xgl_usgn32);
      pl3->flag_ptr.base_ptr = (void*) malloc(
        (unsigned int) (3 * pl2->current_num_points * sizeof(Xgl_usgn32)));
      pl3->iflags = pl2->iflags = 0;

      //
      //  fill in the flag list.
      //
      flagp = (Xgl_usgn32*) pl3->flag_ptr.base_ptr;
      pl3->pt_type |= XGL__FLG;
      for (j = 0; j < pl2->current_num_points; j++)
        *flagp++ = sp->flag;

      status = transformPgon3d(pl2, pl3);
      if (status != XGLI_OUTSIDE) {
        if (status == XGLI_CLIPPED) clipPolygon(pl2, pl3);
        if (pl3->current_num_points) pl3++;
      }

      //
      //  Draw the rectangle.
      //
      n_lists = (Xgl_usgn32) (pl3 - pl3_base);
      if (n_lists) {
        level3->setNumPointLists(n_lists);
        level3->setFaceAttrs((void*)front_attrs);

        if (ctx->getDepthCueMode() != XGL_DEPTH_CUE_OFF) {
          xgli_swp_depth_cue_ann_pgon(ctx, itfMgr, viewGrpItf, front_attrs,
                                      n_lists, pl3_base, fl3, pl3_base, fl3);
        }

        if (ctx->getPickEnable()) {
          if (pickPolygon(front_attrs, n_lists, pl3_base)) picking_done = 1;
        }
        else
          itfMgr->li2GeneralPolygon(pd, FALSE, do_retained);
      }

      //
      //  Free the malloc'ed point lists in Level 3.
      //  If the last point-list was outside, then we malloc'ed an
      //  extra list.
      //
      if (status == XGLI_OUTSIDE) n_lists++;
      pl3 = pl3_base;

      for (j = 0; j < n_lists; j++) {
        XGLI_FREE(pl3->geom_ptr.base_ptr);
        XGLI_FREE(pl3->flag_ptr.base_ptr);
        if (pl3->iflags & COLORS_ALLOCATED)
          XGLI_FREE(pl3->color_ptr.base_ptr);
        pl3++;
      }

      pd->restoreLevel();
      sp++;
    }

    //
    // All the rectangles have been drawn.  So free all the malloc'ed memory
    // and return.
    //
    XGLI_FREE(corner_min_list.pts.flag_f3d);
    XGLI_FREE(corner_max_list);
    XGLI_FREE(w);
    XGLI_FREE(temp_ptr);
  }
}
