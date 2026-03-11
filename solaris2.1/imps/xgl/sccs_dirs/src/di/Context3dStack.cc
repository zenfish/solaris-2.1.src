/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Context3dStack.cc	1.21	92/10/23 SMI"	/* SOURCE	*/

/*************************************************************
  Xgl 3D stack operations.

    In Xgl, each context holds his own state stack. This means each
    context can allocate memory to save (push) or restore (pop)
    information to or from the stack.  The attributes saved to the
    stack are of variable length...  This means that the stack is a
    collection of linked memory pieces, each piece of memory holds its
    saved state.

  The stack is created as follows:

    In case of a list, we first work in memory local to the function to
    create a list of (attribute_name, attribute_value) elements. Since
    the attribute value can be of any size, we use a cast of the same
    type. In fact we create a variable list.

    At the end of the while loop, we can allocate just the amount of
    memory to be used by this element of stack.

    We then copy the contents of the local stack to the allocated
    memory...

    In case of ALL, we directly push all the relevant data into the
    stack.

  Stack format:

        pointer to the previous element of the stack
        attribute name
        attribute value (or set of data)
          ........
        attribute value (or set of data)
        0

    If the attribute is a transform, we push some data, in place of
    the handle.

    For all other objects, we push the handle.

    If the attribute is an array (light switches, clipping planes, ...)
    we push the array

  IMPORTANT NOTE about object management and push/pop of objects:

    As objects are pushed for a context (e.g. push-all, or
    push(marker)) the pushed object needs to be marked USED  by the
    context, so that if the application tries to destroy the pushed
    object after setting the context attribute to another object, the
    pushed object is actually not destroyed.

    When popping from a context, all the objects replaced by popped
    objects must be marked UNUSED for the particular context. As the
    popped objects have already been marked USED by the context, they
    do not need to be marked again. THIS DOES NOT APPLY FOR OBJECTS FOR
    WHICH THE CONTENT IS XGLI_PUSHED INSTEAD OF THE HANDLE (transforms).

*************************************************************/

#ifdef _SOLARIS1

#include <malloc.h>    // for malloc
#include <memory.h>    // for memcpy

#else

#include <stdlib.h>    // for malloc
#include <string.h>    // for memcpy

#endif

#include "xgli/Context3d.h"
#include "xgli/LinePattern.h"
#include "xgli/Marker.h"
#include "xgli/RasterMem.h"
#include "xgli/Sfont.h"
#include "xgli/SysState.h"
#include "xgli/Transform.h"

#define NUM_TRA                   3

#define FIRST_ATTR(stack)         ((char*)(stack) + sizeof (char*))

#define XGLI_PUSH(mem, type, data) {      \
    *(type*)(mem) = (data);               \
    (mem) = (char*)(mem) + sizeof (type); \
}

#define XGLI_POP(mem, type, data)  {      \
    (data) = *(type*)(mem);               \
    (mem) = (char*)(mem) + sizeof (type); \
}

#define TRANS_PUSH_SIZE_3D        (sizeof(Xgl_trans_dimension) +       \
                                   sizeof(Xgl_trans_group)     +       \
                                   sizeof(dble_matrix_3d)      +       \
                                   sizeof(Xgl_data_type)               )

// This is a local type to be able to copy the structure in 1 statement
struct dble_matrix_3d {
    Xgl_matrix_d3d mat;
};

#define XGLI_TRANSFORM_PUSH(mem, trans) {                                \
        Xgl_trans_dimension trans_dimension = trans->getDimension();     \
        XGLI_PUSH(mem, Xgl_trans_dimension, trans_dimension);            \
                                                                         \
        Xgl_trans_group     trans_group = trans->getMemberRecord();      \
        XGLI_PUSH(mem, Xgl_trans_group, trans_group);                    \
                                                                         \
        Xgl_data_type       data_type = trans->getDataType();            \
                                                                         \
        Xgl_matrix_d3d mat;                                              \
        trans->setDataType(XGL_DATA_DBL);                                \
        trans->read((void*)mat[0]);                                      \
        XGLI_PUSH(mem, dble_matrix_3d, *(const dble_matrix_3d*)mat);     \
        trans->setDataType(data_type);                                   \
                                                                         \
        XGLI_PUSH(mem, Xgl_data_type, data_type);                        \
}

#define XGLI_TRANSFORM_POP(mem, trans) {                                 \
        Xgl_trans_dimension  trans_dimension;                            \
        XGLI_POP(mem, Xgl_trans_dimension, trans_dimension);             \
        trans->setDimension(trans_dimension);                            \
                                                                         \
        Xgl_trans_group     trans_group;                                 \
        XGLI_POP(mem, Xgl_trans_group, trans_group);                     \
        trans->setDataType(XGL_DATA_DBL);                                \
        trans->writeSpecific((void*)mem, trans_group);                   \
        mem += sizeof(Xgl_matrix_d3d);                                   \
                                                                         \
        Xgl_data_type     data_type;                                     \
        XGLI_POP(mem, Xgl_data_type, data_type);                         \
        trans->setDataType(data_type);                                   \
}


void XglContext3d::pop(void)
{
    char*              stack_pointer;
    char*              pop_pointer;
    Xgl_attribute      loc_att;


    // Note: pop XGL_CTX_DC_VIEWPORT only if XGL_CTX_VDC_MAP
    //       is off, AFTER potentially popping XGL_CTX_VDC_MAP
    Xgl_boolean        dc_viewport_was_popped = FALSE;
    Xgl_bounds_d3d     dc_viewport;


    // There must be a non-empty stack
    if ( (stack_pointer = stackPointer) == NULL) {
        XGLI_DI_ERROR(sysState, "di-172", XGL_3D_CTX, NULL, NULL);
        return;
    }

    
    // Scan the attribute list, switch upon the attribute type,
    // and set the value in the context.
    // Note: unlike 2.0, we systematically pop a list based
    //       stack and don't differentiate between list and ALL

    pop_pointer = FIRST_ATTR(stackPointer);

    while ( (loc_att = *(Xgl_attribute*)pop_pointer) != 0) {
            pop_pointer += sizeof (Xgl_attribute);
            switch (loc_att) {
            case XGL_CTX_LOCAL_MODEL_TRANS:
                XGLI_TRANSFORM_POP(pop_pointer, localModelTrans);
                break;
            case XGL_CTX_GLOBAL_MODEL_TRANS:
                XGLI_TRANSFORM_POP(pop_pointer, globalModelTrans);
                break;
            case XGL_CTX_VIEW_TRANS:
                XGLI_TRANSFORM_POP(pop_pointer, viewTrans);
                break;
            case XGL_CTX_VIEW_CLIP_BOUNDS:
            {
                Xgl_bounds_d3d    var;
                XGLI_POP(pop_pointer, Xgl_bounds_d3d, var);
                setViewClipBounds(var);
                break;
            }
            case XGL_CTX_VDC_WINDOW:
            {
                Xgl_bounds_d3d    var;
                XGLI_POP(pop_pointer, Xgl_bounds_d3d, var);
                setVdcWindow(var);
                break;
            }
            case XGL_CTX_DC_VIEWPORT:
            {
                XGLI_POP(pop_pointer, Xgl_bounds_d3d, dc_viewport);
                dc_viewport_was_popped = TRUE;
                break;
            }
            case XGL_CTX_CLIP_PLANES:
            {
                Xgl_clip_planes    var;
                XGLI_POP(pop_pointer, Xgl_clip_planes, var);
                setClipPlanes(var);
                break;
            }
            case XGL_CTX_VDC_MAP:
            {
                Xgl_vdc_map    var;
                XGLI_POP(pop_pointer, Xgl_vdc_map, var);
                setVdcMap(var);
                break;
            }
            case XGL_3D_CTX_MODEL_CLIP_PLANE_NUM:
            {
                Xgl_usgn32    var;
                XGLI_POP(pop_pointer, Xgl_usgn32, var);
                setModelClipPlaneNum(var);
                break;
            }
            case XGL_3D_CTX_MODEL_CLIP_PLANES:
            {
                Xgl_plane*         local_model_clip_planes;

                // Note: modelClipPlaneNum MUST be BEFORE in the list
                //       in order to be popped FIRST

                if (modelClipPlaneNum != 0)
                    local_model_clip_planes = new Xgl_plane[modelClipPlaneNum];
                else
                    local_model_clip_planes = NULL;

                Xgl_usgn32   i_plane = modelClipPlaneNum;
                Xgl_plane*   local_plane = local_model_clip_planes;

                while (i_plane-- > 0) {
                    XGLI_POP(pop_pointer, Xgl_plane, *local_plane);
                    local_plane++;
                }

                setModelClipPlanes(local_model_clip_planes);
                delete local_model_clip_planes;

                break;
            }
            case XGL_3D_CTX_VIEW_CLIP_PLUS_W_ONLY:
            {
                Xgl_boolean    var;
                XGLI_POP(pop_pointer, Xgl_boolean, var);
                setViewClipPlusWOnly(var);
                break;
            }

    // Graphics context attributes -- depth cueing
            case XGL_3D_CTX_DEPTH_CUE_INTERP:
            {
                Xgl_boolean    var;
                XGLI_POP(pop_pointer, Xgl_boolean, var);
                setDepthCueInterp(var);
                break;
            }
            case XGL_3D_CTX_DEPTH_CUE_MODE:
            {
                Xgl_depth_cue_mode    var;
                XGLI_POP(pop_pointer, Xgl_depth_cue_mode, var);
                setDepthCueMode(var);
                break;
            }
            case XGL_3D_CTX_DEPTH_CUE_COLOR:
            {
                Xgl_color    var;
                XGLI_POP(pop_pointer, Xgl_color, var);
                setDepthCueColor(var);
                break;
            }
            case XGL_3D_CTX_DEPTH_CUE_REF_PLANES:
            {
                double    var[2];
                XGLI_POP(pop_pointer, double, var[0]);
                XGLI_POP(pop_pointer, double, var[1]);
                setDepthCueRefPlanes(var);
                break;
            }
            case XGL_3D_CTX_DEPTH_CUE_SCALE_FACTORS:
            {
                float    var[2];
                XGLI_POP(pop_pointer, float, var[0]);
                XGLI_POP(pop_pointer, float, var[1]);
                setDepthCueScaleFactors(var);
                break;
            }

    // Graphics context attributes -- general rendering
            case XGL_CTX_THRESHOLD:
            {
                Xgl_threshold    var;
                XGLI_POP(pop_pointer, Xgl_threshold, var);
                setThreshold(var);
                break;
            }
            case XGL_CTX_PLANE_MASK:
            {
                Xgl_usgn32    var;
                XGLI_POP(pop_pointer, Xgl_usgn32, var);
                setPlaneMask(var);
                break;
            }
            case XGL_CTX_ROP:
            {
                Xgl_rop_mode    var;
                XGLI_POP(pop_pointer, Xgl_rop_mode, var);
                setRop(var);
                break;
            }
            case XGL_CTX_BACKGROUND_COLOR:
            {
                Xgl_color    var;
                XGLI_POP(pop_pointer, Xgl_color, var);
                setBackgroundColor(var);
                break;
            }
            case XGL_CTX_RASTER_FILL_STYLE:
            {
                Xgl_raster_fill_style    var;
                XGLI_POP(pop_pointer, Xgl_raster_fill_style, var);
                setRasterFillStyle(var);
                break;
            }
            case XGL_CTX_RASTER_STIPPLE_COLOR:
            {
                Xgl_color    var;
                XGLI_POP(pop_pointer, Xgl_color, var);
                setRasterStippleColor(var);
                break;
            }
            case XGL_CTX_RASTER_FPAT_POSITION:
            {
                Xgl_pt_i2d    var;
                XGLI_POP(pop_pointer, Xgl_pt_i2d, var);
                setRasterFpatPosition(var);
                break;
            }
            case XGL_CTX_RASTER_FPAT:
            {
                XglRasterMem*    var;
                XGLI_POP(pop_pointer, XglRasterMem*, var);
                setRasterFpat(var);
                // Note: this is an object handle so we 
                // deregister the stack ... AFTER we set
                if(var) var->removeUser(this);
                break;
            }
            case XGL_CTX_NEW_FRAME_ACTION:
            {
                Xgl_ctx_new_frame_action    var;
                XGLI_POP(pop_pointer, Xgl_ctx_new_frame_action, var);
                setNewFrameAction(var);
                break;
            }
            case XGL_3D_CTX_HLHSR_MODE:
            {
                Xgl_hlhsr_mode    var;
                XGLI_POP(pop_pointer, Xgl_hlhsr_mode, var);
                setHlhsrMode(var);
                break;
            }
            case XGL_3D_CTX_HLHSR_DATA:
            {
                Xgl_hlhsr_data    var;
                XGLI_POP(pop_pointer, Xgl_hlhsr_data, var);
                setHlhsrData(var);
                break;
            }
            case XGL_3D_CTX_Z_BUFFER_COMP_METHOD:
            {
                Xgl_z_comp_method    var;
                XGLI_POP(pop_pointer, Xgl_z_comp_method, var);
                setZBufferCompMethod(var);
                break;
            }
            case XGL_3D_CTX_Z_BUFFER_WRITE_MASK:
            {
                Xgl_usgn32    var;
                XGLI_POP(pop_pointer, Xgl_usgn32, var);
                setZBufferWriteMask(var);
                break;
            }
            case XGL_3D_CTX_BLEND_FREEZE_Z_BUFFER:
            {
                Xgl_boolean    var;
                XGLI_POP(pop_pointer, Xgl_boolean, var);
                setBlendFreezeZBuffer(var);
                break;
            }
            case XGL_3D_CTX_BLEND_DRAW_MODE:
            {
                Xgl_blend_draw_mode    var;
                XGLI_POP(pop_pointer, Xgl_blend_draw_mode, var);
                setBlendDrawMode(var);
                break;
            }
            case XGL_3D_CTX_JITTER_OFFSET:
            {
                Xgl_pt_d2d    var;
                XGLI_POP(pop_pointer, Xgl_pt_d2d, var);
                setJitterOffset(var);
                break;
            }

    // Graphics context attributes -- line rendering
            case XGL_CTX_LINE_AA_BLEND_EQ:
            {
                Xgl_blend_eq    var;
                XGLI_POP(pop_pointer, Xgl_blend_eq, var);
                setLineAaBlendEq(var);
                break;
            }
            case XGL_CTX_LINE_AA_FILTER_WIDTH:
            {
                Xgl_usgn32    var;
                XGLI_POP(pop_pointer, Xgl_usgn32, var);
                setLineAaFilterWidth(var);
                break;
            }
            // TODO: Currently XGL_CTX_LINE_AA_FILTER_SHAPE is RO
            //case XGL_CTX_LINE_AA_FILTER_SHAPE:
            //{
            //    Xgl_filter_shape    var;
            //    XGLI_POP(pop_pointer, Xgl_filter_shape, var);
            //    setLineAaFilterShape(var);
            //    break;
            //}
            case XGL_CTX_LINE_COLOR:
            {
                Xgl_color    var;
                XGLI_POP(pop_pointer, Xgl_color, var);
                setLineColor(var);
                break;
            }
            case XGL_CTX_LINE_CAP:
            {
                Xgl_line_cap    var;
                XGLI_POP(pop_pointer, Xgl_line_cap, var);
                setLineCap(var);
                break;
            }
            case XGL_CTX_LINE_JOIN:
            {
                Xgl_line_join    var;
                XGLI_POP(pop_pointer, Xgl_line_join, var);
                setLineJoin(var);
                break;
            }
            case XGL_CTX_LINE_MITER_LIMIT:
            {
                float    var;
                XGLI_POP(pop_pointer, float, var);
                setLineMiterLimit(var);
                break;
            }
            case XGL_CTX_LINE_STYLE:
            {
                Xgl_line_style    var;
                XGLI_POP(pop_pointer, Xgl_line_style, var);
                setLineStyle(var);
                break;
            }
            case XGL_CTX_LINE_PATTERN:
            {
                XglLinePattern*    var;
                XGLI_POP(pop_pointer, XglLinePattern*, var);
                setLinePattern(var);
                // Note: this is an object handle so we 
                // deregister the stack ... AFTER we set
                if(var) var->removeUser(this);
                break;
            }
            case XGL_CTX_LINE_ALT_COLOR:
            {
                Xgl_color    var;
                XGLI_POP(pop_pointer, Xgl_color, var);
                setLineAltColor(var);
                break;
            }
            case XGL_CTX_LINE_WIDTH_SCALE_FACTOR:
            {
                float    var;
                XGLI_POP(pop_pointer, float, var);
                setLineWidthScaleFactor(var);
                break;
            }
            case XGL_CTX_LINE_COLOR_SELECTOR:
            {
                Xgl_line_color_sel    var;
                XGLI_POP(pop_pointer, Xgl_line_color_sel, var);
                setLineColorSelector(var);
                break;
            }

    // Graphics context attributes -- line rendering (3D)
            case XGL_3D_CTX_LINE_COLOR_INTERP:
            {
                Xgl_boolean    var;
                XGLI_POP(pop_pointer, Xgl_boolean, var);
                setLineColorInterp(var);
                break;
            }

    // Graphics context attributes -- curve and surface maximum tesselation
            case XGL_CTX_MIN_TESSELLATION:
            {
                Xgl_usgn32    var;
                XGLI_POP(pop_pointer, Xgl_usgn32, var);
                setMinTessellation(var);
                break;
            }
            case XGL_CTX_MAX_TESSELLATION:
            {
                Xgl_usgn32    var;
                XGLI_POP(pop_pointer, Xgl_usgn32, var);
                setMaxTessellation(var);
                break;
            }

    // Graphics context attributes -- curve rendering
            case XGL_CTX_NURBS_CURVE_APPROX:
            {
                Xgl_curve_approx    var;
                XGLI_POP(pop_pointer, Xgl_curve_approx, var);
                setNurbsCurveApprox(var);
                break;
            }
            case XGL_CTX_NURBS_CURVE_APPROX_VAL:
            {
                float    var;
                XGLI_POP(pop_pointer, float, var);
                setNurbsCurveApproxValue(var);
                break;
            }

    // Graphics context attributes -- surface rendering
            // TODO: XGL_CTX_SURF_AA_BLEND_EQ
            //case XGL_CTX_SURF_AA_BLEND_EQ:
            //{
            //    Xgl_blend_eq    var;
            //    XGLI_POP(pop_pointer, Xgl_blend_eq, var);
            //    SETFUNC(var);
            //    break;
            //}
            // TODO: XGL_CTX_SURF_AA_FILTER_WIDTH
            //case XGL_CTX_SURF_AA_FILTER_WIDTH:
            //{
            //    Xgl_usgn32    var;
            //    XGLI_POP(pop_pointer, Xgl_usgn32, var);
            //    SETFUNC(var);
            //    break;
            //}
            // TODO: Currently XGL_CTX_SURF_AA_FILTER_SHAPE is RO
            //case XGL_CTX_SURF_AA_FILTER_SHAPE:
            //{
            //    TYPE    var;
            //    XGLI_POP(pop_pointer, TYPE, var);
            //    SETFUNC(var);
            //    break;
            //}
            case XGL_CTX_SURF_FRONT_COLOR:
            {
                Xgl_color    var;
                XGLI_POP(pop_pointer, Xgl_color, var);
                setSurfFrontColor(var);
                break;
            }
            case XGL_CTX_SURF_FRONT_FILL_STYLE:
            {
                Xgl_surf_fill_style    var;
                XGLI_POP(pop_pointer, Xgl_surf_fill_style, var);
                setSurfFrontFillStyle(var);
                break;
            }
            case XGL_CTX_SURF_INTERIOR_RULE:
            {
                Xgl_interior_rule    var;
                XGLI_POP(pop_pointer, Xgl_interior_rule, var);
                setSurfInteriorRule(var);
                break;
            }
            case XGL_CTX_SURF_FRONT_FPAT_POSITION:
            {
                Xgl_pt_i2d    var;
                XGLI_POP(pop_pointer, Xgl_pt_i2d, var);
                setSurfFrontFpatPosition(var);
                break;
            }
            case XGL_CTX_SURF_FRONT_FPAT:
            {
                XglRasterMem*    var;
                XGLI_POP(pop_pointer, XglRasterMem*, var);
                setSurfFrontFpat(var);
                // Note: this is an object handle so we 
                // deregister the stack ... AFTER we set
                if(var) var->removeUser(this);
                break;
            }
            case XGL_CTX_SURF_FRONT_COLOR_SELECTOR:
            {
                Xgl_surf_color_sel    var;
                XGLI_POP(pop_pointer, Xgl_surf_color_sel, var);
                setSurfFrontColorSelector(var);
                break;
            }
            case XGL_CTX_SURF_EDGE_FLAG:
            {
                Xgl_boolean    var;
                XGLI_POP(pop_pointer, Xgl_boolean, var);
                setSurfEdgeFlag(var);
                break;
            }
            case XGL_CTX_EDGE_AA_BLEND_EQ:
            {
                Xgl_blend_eq    var;
                XGLI_POP(pop_pointer, Xgl_blend_eq, var);
                setEdgeAaBlendEq(var);
                break;
            }
            case XGL_CTX_EDGE_AA_FILTER_WIDTH:
            {
                Xgl_usgn32    var;
                XGLI_POP(pop_pointer, Xgl_usgn32, var);
                setEdgeAaFilterWidth(var);
                break;
            }
            // TODO: Currently XGL_CTX_EDGE_AA_FILTER_SHAPE is RO
            //case XGL_CTX_EDGE_AA_FILTER_SHAPE:
            //{
            //    TYPE    var;
            //    XGLI_POP(pop_pointer, TYPE, var);
            //    SETFUNC(var);
            //    break;
            //}
            case XGL_CTX_EDGE_COLOR:
            {
                Xgl_color    var;
                XGLI_POP(pop_pointer, Xgl_color, var);
                setEdgeColor(var);
                break;
            }
            case XGL_CTX_EDGE_CAP:
            {
                Xgl_line_cap    var;
                XGLI_POP(pop_pointer, Xgl_line_cap, var);
                setEdgeCap(var);
                break;
            }
            case XGL_CTX_EDGE_JOIN:
            {
                Xgl_line_join    var;
                XGLI_POP(pop_pointer, Xgl_line_join, var);
                setEdgeJoin(var);
                break;
            }
            case XGL_CTX_EDGE_MITER_LIMIT:
            {
                float    var;
                XGLI_POP(pop_pointer, float, var);
                setEdgeMiterLimit(var);
                break;
            }
            case XGL_CTX_EDGE_STYLE:
            {
                Xgl_line_style    var;
                XGLI_POP(pop_pointer, Xgl_line_style, var);
                setEdgeStyle(var);
                break;
            }
            case XGL_CTX_EDGE_PATTERN:
            {
                XglLinePattern*    var;
                XGLI_POP(pop_pointer, XglLinePattern*, var);
                setEdgePattern(var);
                // Note: this is an object handle so we 
                // deregister the stack ... AFTER we set
                if(var) var->removeUser(this);
                break;
            }
            case XGL_CTX_EDGE_ALT_COLOR:
            {
                Xgl_color    var;
                XGLI_POP(pop_pointer, Xgl_color, var);
                setEdgeAltColor(var);
                break;
            }
            case XGL_CTX_EDGE_WIDTH_SCALE_FACTOR:
            {
                float    var;
                XGLI_POP(pop_pointer, float, var);
                setEdgeWidthScaleFactor(var);
                break;
            }
            case XGL_CTX_ARC_FILL_STYLE:
            {
                Xgl_arc_fill_style    var;
                XGLI_POP(pop_pointer, Xgl_arc_fill_style, var);
                setArcFillStyle(var);
                break;
            }

    // Graphics context attributes -- surface rendering (3D)
            case XGL_3D_CTX_SURF_DC_OFFSET:
            {
                Xgl_boolean    var;
                XGLI_POP(pop_pointer, Xgl_boolean, var);
                setSurfDcOffset(var);
                break;
            }
            case XGL_3D_CTX_SURF_FACE_CULL:
            {
                Xgl_surf_cull_mode    var;
                XGLI_POP(pop_pointer, Xgl_surf_cull_mode, var);
                setSurfFaceCull(var);
                break;
            }
            case XGL_3D_CTX_SURF_FACE_DISTINGUISH:
            {
                Xgl_boolean    var;
                XGLI_POP(pop_pointer, Xgl_boolean, var);
                setSurfFaceDistinguish(var);
                break;
            }
            case XGL_3D_CTX_SURF_NORMAL_FLIP:
            {
                Xgl_boolean    var;
                XGLI_POP(pop_pointer, Xgl_boolean, var);
                setSurfNormalFlip(var);
                break;
            }
            case XGL_3D_CTX_SURF_SILHOUETTE_EDGE_FLAG:
            {
                Xgl_boolean    var;
                XGLI_POP(pop_pointer, Xgl_boolean, var);
                setSurfSilhouetteEdgeFlag(var);
                break;
            }
            case XGL_3D_CTX_SURF_BACK_COLOR:
            {
                Xgl_color    var;
                XGLI_POP(pop_pointer, Xgl_color, var);
                setSurfBackColor(var);
                break;
            }
            case XGL_3D_CTX_SURF_BACK_FILL_STYLE:
            {
                Xgl_surf_fill_style    var;
                XGLI_POP(pop_pointer, Xgl_surf_fill_style, var);
                setSurfBackFillStyle(var);
                break;
            }
            case XGL_3D_CTX_SURF_BACK_FPAT_POSITION:
            {
                Xgl_pt_i2d    var;
                XGLI_POP(pop_pointer, Xgl_pt_i2d, var);
                setSurfBackFpatPosition(var);
                break;
            }
            case XGL_3D_CTX_SURF_BACK_FPAT:
            {
                XglRasterMem*    var;
                XGLI_POP(pop_pointer, XglRasterMem*, var);
                setSurfBackFpat(var);
                // Note: this is an object handle so we 
                // deregister the stack ... AFTER we set
                if(var) var->removeUser(this);
                break;
            }
            case XGL_3D_CTX_SURF_BACK_COLOR_SELECTOR:
            {
                Xgl_surf_color_sel    var;
                XGLI_POP(pop_pointer, Xgl_surf_color_sel, var);
                setSurfBackColorSelector(var);
                break;
            }
            case XGL_3D_CTX_SURF_FRONT_TRANSP:
            {
                float    var;
                XGLI_POP(pop_pointer, float, var);
                setSurfFrontTransp(var);
                break;
            }
            case XGL_3D_CTX_SURF_BACK_TRANSP:
            {
                float    var;
                XGLI_POP(pop_pointer, float, var);
                setSurfBackTransp(var);
                break;
            }
            case XGL_3D_CTX_SURF_FRONT_ILLUMINATION:
            {
                Xgl_surf_illumination    var;
                XGLI_POP(pop_pointer, Xgl_surf_illumination, var);
                setSurfFrontIllumination(var);
                break;
            }
            case XGL_3D_CTX_SURF_BACK_ILLUMINATION:
            {
                Xgl_surf_illumination    var;
                XGLI_POP(pop_pointer, Xgl_surf_illumination, var);
                setSurfBackIllumination(var);
                break;
            }
            case XGL_3D_CTX_SURF_FRONT_AMBIENT:
            {
                float    var;
                XGLI_POP(pop_pointer, float, var);
                setSurfFrontAmbient(var);
                break;
            }
            case XGL_3D_CTX_SURF_BACK_AMBIENT:
            {
                float    var;
                XGLI_POP(pop_pointer, float, var);
                setSurfBackAmbient(var);
                break;
            }
            case XGL_3D_CTX_SURF_FRONT_DIFFUSE:
            {
                float    var;
                XGLI_POP(pop_pointer, float, var);
                setSurfFrontDiffuse(var);
                break;
            }
            case XGL_3D_CTX_SURF_BACK_DIFFUSE:
            {
                float    var;
                XGLI_POP(pop_pointer, float, var);
                setSurfBackDiffuse(var);
                break;
            }
            case XGL_3D_CTX_SURF_FRONT_SPECULAR:
            {
                float    var;
                XGLI_POP(pop_pointer, float, var);
                setSurfFrontSpecular(var);
                break;
            }
            case XGL_3D_CTX_SURF_BACK_SPECULAR:
            {
                float    var;
                XGLI_POP(pop_pointer, float, var);
                setSurfBackSpecular(var);
                break;
            }
            case XGL_3D_CTX_SURF_FRONT_SPECULAR_COLOR:
            {
                Xgl_color    var;
                XGLI_POP(pop_pointer, Xgl_color, var);
                setSurfFrontSpecularColor(var);
                break;
            }
            case XGL_3D_CTX_SURF_BACK_SPECULAR_COLOR:
            {
                Xgl_color    var;
                XGLI_POP(pop_pointer, Xgl_color, var);
                setSurfBackSpecularColor(var);
                break;
            }
            case XGL_3D_CTX_SURF_FRONT_SPECULAR_POWER:
            {
                float    var;
                XGLI_POP(pop_pointer, float, var);
                setSurfFrontSpecularPower(var);
                break;
            }
            case XGL_3D_CTX_SURF_BACK_SPECULAR_POWER:
            {
                float    var;
                XGLI_POP(pop_pointer, float, var);
                setSurfBackSpecularPower(var);
                break;
            }
            case XGL_3D_CTX_SURF_FRONT_LIGHT_COMPONENT:
            {
                Xgl_light_enable_component    var;
                XGLI_POP(pop_pointer, Xgl_light_enable_component, var);
                setSurfFrontLightComponent(var);
                break;
            }
            case XGL_3D_CTX_SURF_BACK_LIGHT_COMPONENT:
            {
                Xgl_light_enable_component    var;
                XGLI_POP(pop_pointer, Xgl_light_enable_component, var);
                setSurfBackLightComponent(var);
                break;
            }
            case XGL_3D_CTX_SURF_FRONT_LIGHT_TYPE:
            {
                Xgl_light_enable_type    var;
                XGLI_POP(pop_pointer, Xgl_light_enable_type, var);
                setSurfFrontLightType(var);
                break;
            }
            case XGL_3D_CTX_SURF_BACK_LIGHT_TYPE:
            {
                Xgl_light_enable_type    var;
                XGLI_POP(pop_pointer, Xgl_light_enable_type, var);
                setSurfBackLightType(var);
                break;
            }
            case XGL_3D_CTX_SURF_GEOM_NORMAL:
            {
                Xgl_geom_normal    var;
                XGLI_POP(pop_pointer, Xgl_geom_normal, var);
                setSurfGeomNormal(var);
                break;
            }
            case XGL_3D_CTX_SURF_TRANSP_BLEND_EQ:
            {
                Xgl_blend_eq    var;
                XGLI_POP(pop_pointer, Xgl_blend_eq, var);
                setSurfTranspBlendEq(var);
                break;
            }
            case XGL_3D_CTX_SURF_TRANSP_METHOD:
            {
                Xgl_transp_method    var;
                XGLI_POP(pop_pointer, Xgl_transp_method, var);
                setSurfTranspMethod(var);
                break;
            }
            case XGL_3D_CTX_LIGHT_SWITCHES:
                // Note: lightNum is NOT pushable
            {
                Xgl_boolean*    local_light_switches;

                if (lightNum != 0)
                    local_light_switches = new Xgl_boolean[lightNum];
                else
                    local_light_switches = NULL;

                Xgl_usgn32      i_light = lightNum;
                Xgl_boolean*    local_switch = local_light_switches;

                while (i_light-- > 0) {
                    XGLI_POP(pop_pointer, Xgl_boolean, *local_switch);
                    local_switch++;
                }

                setLightSwitches(local_light_switches);
                delete local_light_switches;
                break;
            }

    // Graphics context attributes -- curved surface rendering
            case XGL_CTX_NURBS_SURF_APPROX:
            {
                Xgl_surf_approx    var;
                XGLI_POP(pop_pointer, Xgl_surf_approx, var);
                setNurbsSurfApprox(var);
                break;
            }
            case XGL_CTX_NURBS_SURF_APPROX_VAL_U:
            {
                float    var;
                XGLI_POP(pop_pointer, float, var);
                setNurbsSurfApproxValueU(var);
                break;
            }
            case XGL_CTX_NURBS_SURF_APPROX_VAL_V:
            {
                float    var;
                XGLI_POP(pop_pointer, float, var);
                setNurbsSurfApproxValueV(var);
                break;
            }
            case XGL_CTX_NURBS_SURF_PARAM_STYLE:
            {
                Xgl_nurbs_surf_param_style    var;
                XGLI_POP(pop_pointer, Xgl_nurbs_surf_param_style, var);
                setNurbsSurfParamStyle(var);
                break;
            }
            case XGL_CTX_NURBS_SURF_ISO_CURVE_PLACEMENT:
            {
                Xgl_iso_curve_placement    var;
                XGLI_POP(pop_pointer, Xgl_iso_curve_placement, var);
                setNurbsSurfIsoCurvePlacement(var);
                break;
            }
            case XGL_CTX_NURBS_SURF_ISO_CURVE_U_NUM:
            {
                Xgl_usgn32    var;
                XGLI_POP(pop_pointer, Xgl_usgn32, var);
                setNurbsSurfIsoCurveUNum(var);
                break;
            }
            case XGL_CTX_NURBS_SURF_ISO_CURVE_V_NUM:
            {
                Xgl_usgn32    var;
                XGLI_POP(pop_pointer, Xgl_usgn32, var);
                setNurbsSurfIsoCurveVNum(var);
                break;
            }
            // TODO: XGL_CTX_NURBS_SURF_LEVEL_PLANE_NUM
            //case XGL_CTX_NURBS_SURF_LEVEL_PLANE_NUM:
            //{
            //    Xgl_usgn32    var;
            //    XGLI_POP(pop_pointer, Xgl_usgn32, var);
            //    setNurbsSurfLevelPlaneNum(var);
            //    break;
            //}
            // TODO: XGL_CTX_NURBS_SURF_LEVEL_PLANES
            //case XGL_CTX_NURBS_SURF_LEVEL_PLANES:
            //{
            //    Xgl_level_planes    var;
            //    XGLI_POP(pop_pointer, Xgl_level_planes, var);
            //    SETFUNC(var);
            //    break;
            //}

    // Graphics context attributes -- marker rendering
            case XGL_CTX_MARKER:
            {
                XglMarker*    var;
                XGLI_POP(pop_pointer, XglMarker*, var);
                setMarker(var);
                // Note: this is an object handle so we 
                // deregister the stack ... AFTER we set
                if(var) var->removeUser(this);
                break;
            }
            case XGL_CTX_MARKER_AA_BLEND_EQ:
            {
                Xgl_blend_eq    var;
                XGLI_POP(pop_pointer, Xgl_blend_eq, var);
                setMarkerAaBlendEq(var);
                break;
            }
            case XGL_CTX_MARKER_AA_FILTER_WIDTH:
            {
                Xgl_usgn32    var;
                XGLI_POP(pop_pointer, Xgl_usgn32, var);
                setMarkerAaFilterWidth(var);
                break;
            }
            // TODO: Currently XGL_CTX_MARKER_AA_FILTER_SHAPE is RO
            //case XGL_CTX_MARKER_AA_FILTER_SHAPE:
            //{
            //    TYPE    var;
            //    XGLI_POP(pop_pointer, TYPE, var);
            //    SETFUNC(var);
            //    break;
            //}
            case XGL_CTX_MARKER_COLOR:
            {
                Xgl_color    var;
                XGLI_POP(pop_pointer, Xgl_color, var);
                setMarkerColor(var);
                break;
            }
            case XGL_CTX_MARKER_SCALE_FACTOR:
            {
                float    var;
                XGLI_POP(pop_pointer, float, var);
                setMarkerScaleFactor(var);
                break;
            }
            case XGL_CTX_MARKER_COLOR_SELECTOR:
            {
                Xgl_marker_color_sel    var;
                XGLI_POP(pop_pointer, Xgl_marker_color_sel, var);
                setMarkerColorSelector(var);
                break;
            }
    // Graphics context attributes -- stroke text
            case XGL_CTX_SFONT_0:
            {
                XglSfont*    var;
                XGLI_POP(pop_pointer, XglSfont*, var);
                setSfont0(var);
                // Note: this is an object handle so we 
                // deregister the stack ... AFTER we set
                if(var) var->removeUser(this);
                break;
            }
            case XGL_CTX_SFONT_1:
            {
                XglSfont*    var;
                XGLI_POP(pop_pointer, XglSfont*, var);
                setSfont1(var);
                // Note: this is an object handle so we 
                // deregister the stack ... AFTER we set
                if(var) var->removeUser(this);
                break;
            }
            case XGL_CTX_SFONT_2:
            {
                XglSfont*    var;
                XGLI_POP(pop_pointer, XglSfont*, var);
                setSfont2(var);
                // Note: this is an object handle so we 
                // deregister the stack ... AFTER we set
                if(var) var->removeUser(this);
                break;
            }
            case XGL_CTX_SFONT_3:
            {
                XglSfont*    var;
                XGLI_POP(pop_pointer, XglSfont*, var);
                setSfont3(var);
                // Note: this is an object handle so we 
                // deregister the stack ... AFTER we set
                if(var) var->removeUser(this);
                break;
            }
            case XGL_CTX_STEXT_AA_BLEND_EQ:
            {
                Xgl_blend_eq    var;
                XGLI_POP(pop_pointer, Xgl_blend_eq, var);
                setStextAaBlendEq(var);
                break;
            }
            case XGL_CTX_STEXT_AA_FILTER_WIDTH:
            {
                Xgl_usgn32    var;
                XGLI_POP(pop_pointer, Xgl_usgn32, var);
                setStextAaFilterWidth(var);
                break;
            }
            // TODO: Currently XGL_CTX_STEXT_AA_FILTER_SHAPE is RO
            //case XGL_CTX_STEXT_AA_FILTER_SHAPE:
            //{
            //    TYPE    var;
            //    XGLI_POP(pop_pointer, TYPE, var);
            //    SETFUNC(var);
            //    break;
            //}
            case XGL_CTX_STEXT_CHAR_ENCODING:
            {
                Xgl_char_encoding    var;
                XGLI_POP(pop_pointer, Xgl_char_encoding, var);
                setStextCharEncoding(var);
                break;
            }
            case XGL_CTX_STEXT_CHAR_HEIGHT:
            {
                float    var;
                XGLI_POP(pop_pointer, float, var);
                setStextCharHeight(var);
                break;
            }
            case XGL_CTX_STEXT_CHAR_SPACING:
            {
                float    var;
                XGLI_POP(pop_pointer, float, var);
                setStextCharSpacing(var);
                break;
            }
            case XGL_CTX_STEXT_CHAR_EXPANSION_FACTOR:
            {
                float    var;
                XGLI_POP(pop_pointer, float, var);
                setStextCharExpansionFactor(var);
                break;
            }
            case XGL_CTX_STEXT_PATH:
            {
                Xgl_stext_path    var;
                XGLI_POP(pop_pointer, Xgl_stext_path, var);
                setStextPath(var);
                break;
            }
            case XGL_CTX_STEXT_CHAR_UP_VECTOR:
            {
                Xgl_pt_f2d    var;
                XGLI_POP(pop_pointer, Xgl_pt_f2d, var);
                setStextCharUpVector(var);
                break;
            }
            case XGL_CTX_STEXT_CHAR_SLANT_ANGLE:
            {
                float    var;
                XGLI_POP(pop_pointer, float, var);
                setStextCharSlantAngle(var);
                break;
            }
            case XGL_CTX_STEXT_ALIGN_HORIZ:
            {
                Xgl_stext_align_horiz    var;
                XGLI_POP(pop_pointer, Xgl_stext_align_horiz, var);
                setStextAlignHoriz(var);
                break;
            }
            case XGL_CTX_STEXT_ALIGN_VERT:
            {
                Xgl_stext_align_vert    var;
                XGLI_POP(pop_pointer, Xgl_stext_align_vert, var);
                setStextAlignVert(var);
                break;
            }
            case XGL_CTX_STEXT_PRECISION:
            {
                Xgl_stext_precision    var;
                XGLI_POP(pop_pointer, Xgl_stext_precision, var);
                setStextPrecision(var);
                break;
            }
            case XGL_CTX_STEXT_COLOR:
            {
                Xgl_color    var;
                XGLI_POP(pop_pointer, Xgl_color, var);
                setStextColor(var);
                break;
            }

    // Graphics context attributes -- annotation text
            case XGL_CTX_ATEXT_CHAR_HEIGHT:
            {
                float    var;
                XGLI_POP(pop_pointer, float, var);
                setAtextCharHeight(var);
                break;
            }
            case XGL_CTX_ATEXT_CHAR_UP_VECTOR:
            {
                Xgl_pt_f2d    var;
                XGLI_POP(pop_pointer, Xgl_pt_f2d, var);
                setAtextCharUpVector(var);
                break;
            }
            case XGL_CTX_ATEXT_CHAR_SLANT_ANGLE:
            {
                float    var;
                XGLI_POP(pop_pointer, float, var);
                setAtextCharSlantAngle(var);
                break;
            }
            case XGL_CTX_ATEXT_STYLE:
            {
                Xgl_atext_style    var;
                XGLI_POP(pop_pointer, Xgl_atext_style, var);
                setAtextStyle(var);
                break;
            }
            case XGL_CTX_ATEXT_PATH:
            {
                Xgl_stext_path    var;
                XGLI_POP(pop_pointer, Xgl_stext_path, var);
                setAtextPath(var);
                break;
            }
            case XGL_CTX_ATEXT_ALIGN_HORIZ:
            {
                Xgl_stext_align_horiz    var;
                XGLI_POP(pop_pointer, Xgl_stext_align_horiz, var);
                setAtextAlignHoriz(var);
                break;
            }
            case XGL_CTX_ATEXT_ALIGN_VERT:
            {
                Xgl_stext_align_vert    var;
                XGLI_POP(pop_pointer, Xgl_stext_align_vert, var);
                setAtextAlignVert(var);
                break;
            }

    // Graphics context attributes -- picking
            case XGL_CTX_PICK_ID_1:
            {
                Xgl_usgn32    var;
                XGLI_POP(pop_pointer, Xgl_usgn32, var);
                setPickId1(var);
                break;
            }
            case XGL_CTX_PICK_ID_2:
            {
                Xgl_usgn32    var;
                XGLI_POP(pop_pointer, Xgl_usgn32, var);
                setPickId2(var);
                break;
            }
    // Non-pushable Graphics attributes
            default:
                break;
            }

    }

    if (dc_viewport_was_popped && vdcMap == XGL_VDC_MAP_OFF) {
            setDcViewport(dc_viewport);
    }

    // Update the stack pointer itself and free the popped layer

    stackPointer = *(char**)stack_pointer;
    free(stack_pointer);
}

void XglContext3d::push(Xgl_attribute att_lst[])
{
    char*             local_memory;
    int               size;
    char*             l_mem;
    char*             stack_next;
    Xgl_attribute*    p_att = att_lst;

/*
   Local memory where we save the attributes as we go
   Note: we might avoid this malloc by guessing the upper bound
   (and take a bug when we are wrong) like 2.0 was doing
   An other solution is to keep around the memory and free/realloc
   only when we need more memory (ala gplist in 2.0)
*/

    local_memory = (char*) malloc( (unsigned int)(
        sizeof (XglContext3d) +
        sizeof (Xgl_boolean)    * lightNum +
        sizeof (Xgl_plane)      * modelClipPlaneNum +
        sizeof (float)          * 4 +            // depth-cueing
        sizeof (Xgl_attribute)  * (XGL_CTX_ATTR_GFX_MAX - XGL_CTX_ATTR_GFX) +
        TRANS_PUSH_SIZE_3D      * NUM_TRA ));

    if (local_memory == NULL) {
        XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
        return;
    }
 
    //
    // Push a list
    //
    if (p_att) {

        // Go thru the variable argument list
        l_mem = local_memory;
        while (*p_att) {
            // Save the attribute itself
            XGLI_PUSH(l_mem, Xgl_attribute, *p_att);

            // Switch upon the attribute parameter, and store the value.
            switch (*p_att) {
            case XGL_CTX_LOCAL_MODEL_TRANS:
                XGLI_TRANSFORM_PUSH(l_mem, localModelTrans);
                break;
            case XGL_CTX_GLOBAL_MODEL_TRANS:
                XGLI_TRANSFORM_PUSH(l_mem, globalModelTrans);
                break;
            case XGL_CTX_VIEW_TRANS:
                XGLI_TRANSFORM_PUSH(l_mem, viewTrans);
                break;
            case XGL_CTX_VIEW_CLIP_BOUNDS:
                XGLI_PUSH(l_mem, Xgl_bounds_d3d, viewClipBounds);
                break;
            case XGL_CTX_VDC_WINDOW:
                XGLI_PUSH(l_mem, Xgl_bounds_d3d, vdcWindow);
                break;
            case XGL_CTX_DC_VIEWPORT:
                XGLI_PUSH(l_mem, Xgl_bounds_d3d, dcViewport);
                break;
            case XGL_CTX_CLIP_PLANES:
                XGLI_PUSH(l_mem, Xgl_clip_planes, clipPlanes);
                break;
            case XGL_CTX_VDC_MAP:
                XGLI_PUSH(l_mem, Xgl_vdc_map, vdcMap);
                break;
            case XGL_3D_CTX_MODEL_CLIP_PLANE_NUM:
                XGLI_PUSH(l_mem, Xgl_usgn32, modelClipPlaneNum);
                break;
            case XGL_3D_CTX_MODEL_CLIP_PLANES:
            {
                Xgl_usgn32   i_plane = modelClipPlaneNum;
                Xgl_plane*   local_plane = modelClipPlanes;

                while (i_plane-- > 0) {
                    XGLI_PUSH(l_mem, Xgl_plane, *local_plane);
                    local_plane++;
                }
                break;
            }
            case XGL_3D_CTX_VIEW_CLIP_PLUS_W_ONLY:
                XGLI_PUSH(l_mem, Xgl_boolean, viewClipPlusWOnly);
                break;

    // Graphics context attributes -- depth cueing
            case XGL_3D_CTX_DEPTH_CUE_INTERP:
                XGLI_PUSH(l_mem, Xgl_boolean, depthCueInterp);
                break;
            case XGL_3D_CTX_DEPTH_CUE_MODE:
                XGLI_PUSH(l_mem, Xgl_depth_cue_mode, depthCueMode);
                break;
            case XGL_3D_CTX_DEPTH_CUE_COLOR:
                XGLI_PUSH(l_mem, Xgl_color, depthCueColor);
                break;
            case XGL_3D_CTX_DEPTH_CUE_REF_PLANES:
                XGLI_PUSH(l_mem, double, depthCueRefPlanes[0]);
                XGLI_PUSH(l_mem, double, depthCueRefPlanes[1]);
                break;
            case XGL_3D_CTX_DEPTH_CUE_SCALE_FACTORS:
                XGLI_PUSH(l_mem, float, depthCueScaleFactors[0]);
                XGLI_PUSH(l_mem, float, depthCueScaleFactors[1]);
                break;

    // Graphics context attributes -- general rendering
            case XGL_CTX_THRESHOLD:
                XGLI_PUSH(l_mem, Xgl_threshold, threshold);
                break;
            case XGL_CTX_PLANE_MASK:
                XGLI_PUSH(l_mem, Xgl_usgn32, planeMask);
                break;
            case XGL_CTX_ROP:
                XGLI_PUSH(l_mem, Xgl_rop_mode, rop);
                break;
            case XGL_CTX_BACKGROUND_COLOR:
                XGLI_PUSH(l_mem, Xgl_color, backgroundColor);
                break;
            case XGL_CTX_RASTER_FILL_STYLE:
                XGLI_PUSH(l_mem, Xgl_raster_fill_style, rasterFillStyle);
                break;
            case XGL_CTX_RASTER_STIPPLE_COLOR:
                XGLI_PUSH(l_mem, Xgl_color, rasterStippleColor);
                break;
            case XGL_CTX_RASTER_FPAT_POSITION:
                XGLI_PUSH(l_mem, Xgl_pt_i2d, rasterFpatPosition);
                break;
            case XGL_CTX_RASTER_FPAT:
                // Note: this is an object handle, so we must register
                XGLI_PUSH(l_mem, XglRasterMem*, rasterFpat);
                if (rasterFpat) rasterFpat->addUser(this, FALSE);
                break;
            case XGL_CTX_NEW_FRAME_ACTION:
                XGLI_PUSH(l_mem, Xgl_ctx_new_frame_action, newFrameAction);
                break;
            case XGL_3D_CTX_HLHSR_MODE:
                XGLI_PUSH(l_mem, Xgl_hlhsr_mode, hlhsrMode);
                break;
            case XGL_3D_CTX_HLHSR_DATA:
                XGLI_PUSH(l_mem, Xgl_hlhsr_data, hlhsrData);
                break;
            case XGL_3D_CTX_Z_BUFFER_COMP_METHOD:
                XGLI_PUSH(l_mem, Xgl_z_comp_method, zBufferCompMethod);
                break;
            case XGL_3D_CTX_Z_BUFFER_WRITE_MASK:
                XGLI_PUSH(l_mem, Xgl_usgn32, zBufferWriteMask);
                break;
            case XGL_3D_CTX_BLEND_FREEZE_Z_BUFFER:
                XGLI_PUSH(l_mem, Xgl_boolean, blendFreezeZBuffer);
                break;
            case XGL_3D_CTX_BLEND_DRAW_MODE:
                XGLI_PUSH(l_mem, Xgl_blend_draw_mode, blendDrawMode);
                break;
            case XGL_3D_CTX_JITTER_OFFSET:
                XGLI_PUSH(l_mem, Xgl_pt_d2d, jitterOffset);
                break;

    // Graphics context attributes -- line rendering
            case XGL_CTX_LINE_AA_BLEND_EQ:
                XGLI_PUSH(l_mem, Xgl_blend_eq, lineAaBlendEq);
                break;
            case XGL_CTX_LINE_AA_FILTER_WIDTH:
                XGLI_PUSH(l_mem, Xgl_usgn32, lineAaFilterWidth);
                break;
            //case XGL_CTX_LINE_AA_FILTER_SHAPE:
            //    XGLI_PUSH(l_mem, Xgl_filter_shape, lineAaFilterShape);
            //    break;
            case XGL_CTX_LINE_COLOR:
                XGLI_PUSH(l_mem, Xgl_color, lineColor);
                break;
            case XGL_CTX_LINE_CAP:
                XGLI_PUSH(l_mem, Xgl_line_cap, lineCap);
                break;
            case XGL_CTX_LINE_JOIN:
                XGLI_PUSH(l_mem, Xgl_line_join, lineJoin);
                break;
            case XGL_CTX_LINE_MITER_LIMIT:
                XGLI_PUSH(l_mem, float, lineMiterLimit);
                break;
            case XGL_CTX_LINE_STYLE:
                XGLI_PUSH(l_mem, Xgl_line_style, lineStyle);
                break;
            case XGL_CTX_LINE_PATTERN:
                // Note: this is an object handle, so we must register
                XGLI_PUSH(l_mem, XglLinePattern*, linePattern);
                if (linePattern) linePattern->addUser(this, FALSE);
                break;
            case XGL_CTX_LINE_ALT_COLOR:
                XGLI_PUSH(l_mem, Xgl_color, lineAltColor);
                break;
            case XGL_CTX_LINE_WIDTH_SCALE_FACTOR:
                XGLI_PUSH(l_mem, float, lineWidthScaleFactor);
                break;
            case XGL_CTX_LINE_COLOR_SELECTOR:
                XGLI_PUSH(l_mem, Xgl_line_color_sel, lineColorSelector);
                break;

    // Graphics context attributes -- line rendering (3D)
            case XGL_3D_CTX_LINE_COLOR_INTERP:
                XGLI_PUSH(l_mem, Xgl_boolean, lineColorInterp);
                break;

    // Graphics context attributes -- curve and surface maximum tesselation
            case XGL_CTX_MIN_TESSELLATION:
                XGLI_PUSH(l_mem, Xgl_usgn32, minTessellation);
                break;
            case XGL_CTX_MAX_TESSELLATION:
                XGLI_PUSH(l_mem, Xgl_usgn32, maxTessellation);
                break;

    // Graphics context attributes -- curve rendering
            case XGL_CTX_NURBS_CURVE_APPROX:
                XGLI_PUSH(l_mem, Xgl_curve_approx, nurbsCurveApprox);
                break;
            case XGL_CTX_NURBS_CURVE_APPROX_VAL:
                XGLI_PUSH(l_mem, float, nurbsCurveApproxValue);
                break;

    // Graphics context attributes -- surface rendering
            //case XGL_CTX_SURF_AA_BLEND_EQ:
            // TODO: XGL_CTX_SURF_AA_BLEND_EQ
            //      XGLI_PUSH(l_mem, Xgl_blend_eq, ???);
            //    break;
            //case XGL_CTX_SURF_AA_FILTER_WIDTH:
            // TODO: XGL_CTX_SURF_AA_FILTER_WIDTH
            //    XGLI_PUSH(l_mem, Xgl_usgn32, ???);
            //    break;
            //case XGL_CTX_SURF_AA_FILTER_SHAPE:
            //    XGLI_PUSH(l_mem, Xgl_filter_shape, ???);
            //    break;
            case XGL_CTX_SURF_FRONT_COLOR:
                XGLI_PUSH(l_mem, Xgl_color, surfFrontFaceAttr.color);
                break;
            case XGL_CTX_SURF_FRONT_FILL_STYLE:
                XGLI_PUSH(l_mem, Xgl_surf_fill_style,
                         surfFrontFaceAttr.fill_style);
                break;
            case XGL_CTX_SURF_INTERIOR_RULE:
                XGLI_PUSH(l_mem, Xgl_interior_rule, surfInteriorRule);
                break;
            case XGL_CTX_SURF_FRONT_FPAT_POSITION:
                XGLI_PUSH(l_mem, Xgl_pt_i2d, surfFrontFaceAttr.fpat_position);
                break;
            case XGL_CTX_SURF_FRONT_FPAT:
                // Note: this is an object handle, so we must register
                XGLI_PUSH(l_mem, XglRasterMem*, surfFrontFaceAttr.fpat);
                if (surfFrontFaceAttr.fpat)
                    surfFrontFaceAttr.fpat->addUser(this, FALSE);
                break;
            case XGL_CTX_SURF_FRONT_COLOR_SELECTOR:
                XGLI_PUSH(l_mem, Xgl_surf_color_sel,
                         surfFrontFaceAttr.color_selector);
                break;
            case XGL_CTX_SURF_EDGE_FLAG:
                XGLI_PUSH(l_mem, Xgl_boolean, surfEdgeFlag);
                break;
            case XGL_CTX_EDGE_AA_BLEND_EQ:
                XGLI_PUSH(l_mem, Xgl_blend_eq, edgeAaBlendEq);
                break;
            case XGL_CTX_EDGE_AA_FILTER_WIDTH:
                XGLI_PUSH(l_mem, Xgl_usgn32, edgeAaFilterWidth);
                break;
            //case XGL_CTX_EDGE_AA_FILTER_SHAPE:
            //    XGLI_PUSH(l_mem, Xgl_filter_shape, edgeAaFilterShape);
            //    break;
            case XGL_CTX_EDGE_COLOR:
                XGLI_PUSH(l_mem, Xgl_color, edgeColor);
                break;
            case XGL_CTX_EDGE_CAP:
                XGLI_PUSH(l_mem, Xgl_line_cap, edgeCap);
                break;
            case XGL_CTX_EDGE_JOIN:
                XGLI_PUSH(l_mem, Xgl_line_join, edgeJoin);
                break;
            case XGL_CTX_EDGE_MITER_LIMIT:
                XGLI_PUSH(l_mem, float, edgeMiterLimit);
                break;
            case XGL_CTX_EDGE_STYLE:
                XGLI_PUSH(l_mem, Xgl_line_style, edgeStyle);
                break;
            case XGL_CTX_EDGE_PATTERN:
                // Note: this is an object handle, so we must register
                XGLI_PUSH(l_mem, XglLinePattern*, edgePattern);
                if (edgePattern) edgePattern->addUser(this, FALSE);
                break;
            case XGL_CTX_EDGE_ALT_COLOR:
                XGLI_PUSH(l_mem, Xgl_color, edgeAltColor);
                break;
            case XGL_CTX_EDGE_WIDTH_SCALE_FACTOR:
                XGLI_PUSH(l_mem, float, edgeWidthScaleFactor);
                break;
            case XGL_CTX_ARC_FILL_STYLE:
                XGLI_PUSH(l_mem, Xgl_arc_fill_style, arcFillStyle);
                break;

    // Graphics context attributes -- surface rendering (3D)
            case XGL_3D_CTX_SURF_DC_OFFSET:
                XGLI_PUSH(l_mem, Xgl_boolean, surfDcOffset);
                break;
            case XGL_3D_CTX_SURF_FACE_CULL:
                XGLI_PUSH(l_mem, Xgl_surf_cull_mode, surfFaceCull);
                break;
            case XGL_3D_CTX_SURF_FACE_DISTINGUISH:
                XGLI_PUSH(l_mem, Xgl_boolean, surfFaceDistinguish);
                break;
            case XGL_3D_CTX_SURF_NORMAL_FLIP:
                XGLI_PUSH(l_mem, Xgl_boolean, surfNormalFlip);
                break;
            case XGL_3D_CTX_SURF_SILHOUETTE_EDGE_FLAG:
                XGLI_PUSH(l_mem, Xgl_boolean, surfSilhouetteEdgeFlag);
                break;
            case XGL_3D_CTX_SURF_BACK_COLOR:
                XGLI_PUSH(l_mem, Xgl_color, surfBackFaceAttr.color);
                break;
            case XGL_3D_CTX_SURF_BACK_FILL_STYLE:
                XGLI_PUSH(l_mem, Xgl_surf_fill_style,
                         surfBackFaceAttr.fill_style);
                break;
            case XGL_3D_CTX_SURF_BACK_FPAT_POSITION:
                XGLI_PUSH(l_mem, Xgl_pt_i2d, surfBackFaceAttr.fpat_position);
                break;
            case XGL_3D_CTX_SURF_BACK_FPAT:
                // Note: this is an object handle, so we must register
                XGLI_PUSH(l_mem, XglRasterMem*, surfBackFaceAttr.fpat);
                if (surfBackFaceAttr.fpat)
                    surfBackFaceAttr.fpat->addUser(this, FALSE);
                break;
            case XGL_3D_CTX_SURF_BACK_COLOR_SELECTOR:
                XGLI_PUSH(l_mem, Xgl_surf_color_sel,
                         surfBackFaceAttr.color_selector);
                break;
            case XGL_3D_CTX_SURF_FRONT_TRANSP:
                XGLI_PUSH(l_mem, float, surfFrontFaceAttr3d.transp);
                break;
            case XGL_3D_CTX_SURF_BACK_TRANSP:
                XGLI_PUSH(l_mem, float, surfBackFaceAttr3d.transp);
                break;
            case XGL_3D_CTX_SURF_FRONT_ILLUMINATION:
                XGLI_PUSH(l_mem, Xgl_surf_illumination,
                         surfFrontFaceAttr3d.illumination);
                break;
            case XGL_3D_CTX_SURF_BACK_ILLUMINATION:
                XGLI_PUSH(l_mem, Xgl_surf_illumination,
                         surfBackFaceAttr3d.illumination);
                break;
            case XGL_3D_CTX_SURF_FRONT_AMBIENT:
                XGLI_PUSH(l_mem, float, surfFrontFaceAttr3d.ambient);
                break;
            case XGL_3D_CTX_SURF_BACK_AMBIENT:
                XGLI_PUSH(l_mem, float, surfBackFaceAttr3d.ambient);
                break;
            case XGL_3D_CTX_SURF_FRONT_DIFFUSE:
                XGLI_PUSH(l_mem, float, surfFrontFaceAttr3d.diffuse);
                break;
            case XGL_3D_CTX_SURF_BACK_DIFFUSE:
                XGLI_PUSH(l_mem, float, surfBackFaceAttr3d.diffuse);
                break;
            case XGL_3D_CTX_SURF_FRONT_SPECULAR:
                XGLI_PUSH(l_mem, float, surfFrontFaceAttr3d.specular);
                break;
            case XGL_3D_CTX_SURF_BACK_SPECULAR:
                XGLI_PUSH(l_mem, float, surfBackFaceAttr3d.specular);
                break;
            case XGL_3D_CTX_SURF_FRONT_SPECULAR_COLOR:
                XGLI_PUSH(l_mem, Xgl_color, surfFrontFaceAttr3d.specular_color);
                break;
            case XGL_3D_CTX_SURF_BACK_SPECULAR_COLOR:
                XGLI_PUSH(l_mem, Xgl_color, surfBackFaceAttr3d.specular_color);
                break;
            case XGL_3D_CTX_SURF_FRONT_SPECULAR_POWER:
                XGLI_PUSH(l_mem, float, surfFrontFaceAttr3d.specular_power);
                break;
            case XGL_3D_CTX_SURF_BACK_SPECULAR_POWER:
                XGLI_PUSH(l_mem, float, surfBackFaceAttr3d.specular_power);
                break;
            case XGL_3D_CTX_SURF_FRONT_LIGHT_COMPONENT:
                XGLI_PUSH(l_mem, Xgl_light_enable_component,
                         surfFrontFaceAttr3d.light_component);
                break;
            case XGL_3D_CTX_SURF_BACK_LIGHT_COMPONENT:
                XGLI_PUSH(l_mem, Xgl_light_enable_component,
                         surfBackFaceAttr3d.light_component);
                break;
            case XGL_3D_CTX_SURF_FRONT_LIGHT_TYPE:
                XGLI_PUSH(l_mem, Xgl_light_enable_type,
                         surfFrontFaceAttr3d.light_type);
                break;
            case XGL_3D_CTX_SURF_BACK_LIGHT_TYPE:
                XGLI_PUSH(l_mem, Xgl_light_enable_type,
                         surfBackFaceAttr3d.light_type);
                break;
            case XGL_3D_CTX_SURF_GEOM_NORMAL:
                XGLI_PUSH(l_mem, Xgl_geom_normal, surfGeomNormal);
                break;
            case XGL_3D_CTX_SURF_TRANSP_BLEND_EQ:
                XGLI_PUSH(l_mem, Xgl_blend_eq, surfTranspBlendEq);
                break;
            case XGL_3D_CTX_SURF_TRANSP_METHOD:
                XGLI_PUSH(l_mem, Xgl_transp_method, surfTranspMethod);
                break;
            case XGL_3D_CTX_LIGHT_SWITCHES:
            {
                Xgl_usgn32     i_light = lightNum;
                Xgl_boolean*   local_switch = lightSwitches;

                while (i_light-- > 0) {
                    XGLI_PUSH(l_mem, Xgl_boolean, *local_switch);
                    local_switch++;
                }
                break;
            }

    // Graphics context attributes -- curved surface rendering
            case XGL_CTX_NURBS_SURF_APPROX:
                XGLI_PUSH(l_mem, Xgl_surf_approx, nurbsSurfApprox);
                break;
            case XGL_CTX_NURBS_SURF_APPROX_VAL_U:
                XGLI_PUSH(l_mem, float, nurbsSurfApproxValueU);
                break;
            case XGL_CTX_NURBS_SURF_APPROX_VAL_V:
                XGLI_PUSH(l_mem, float, nurbsSurfApproxValueV);
                break;
            case XGL_CTX_NURBS_SURF_PARAM_STYLE:
                XGLI_PUSH(l_mem, Xgl_nurbs_surf_param_style,
                         nurbsSurfParamStyle);
                break;
            case XGL_CTX_NURBS_SURF_ISO_CURVE_PLACEMENT:
                XGLI_PUSH(l_mem, Xgl_iso_curve_placement,
                         nurbsIsoCurvePlacement);
                break;
            case XGL_CTX_NURBS_SURF_ISO_CURVE_U_NUM:
                XGLI_PUSH(l_mem, Xgl_usgn32, nurbsSurfIsoCurveUNum);
                break;
            case XGL_CTX_NURBS_SURF_ISO_CURVE_V_NUM:
                XGLI_PUSH(l_mem, Xgl_usgn32, nurbsSurfIsoCurveVNum);
                break;
            //case XGL_CTX_NURBS_SURF_LEVEL_PLANE_NUM:
            //    XGLI_PUSH(l_mem, Xgl_usgn32, nurbsSurfLevelPlaneNum);
            //    break;
            //case XGL_CTX_NURBS_SURF_LEVEL_PLANES:
            //    XGLI_PUSH(l_mem, Xgl_level_planes, nurbsSurfLevelPlanes);
            //    break;

    // Graphics context attributes -- marker rendering
            case XGL_CTX_MARKER:
                // Note: this is an object handle, so we must register
                XGLI_PUSH(l_mem, XglMarker*, marker);
                if (marker) marker->addUser(this, FALSE);
                break;
            case XGL_CTX_MARKER_AA_BLEND_EQ:
                XGLI_PUSH(l_mem, Xgl_blend_eq, markerAaBlendEq);
                break;
            case XGL_CTX_MARKER_AA_FILTER_WIDTH:
                XGLI_PUSH(l_mem, Xgl_usgn32, markerAaFilterWidth);
                break;
            //case XGL_CTX_MARKER_AA_FILTER_SHAPE:
            //    XGLI_PUSH(l_mem, Xgl_filter_shape, markerAaFilterShape);
            //    break;
            case XGL_CTX_MARKER_COLOR:
                XGLI_PUSH(l_mem, Xgl_color, markerColor);
                break;
            case XGL_CTX_MARKER_SCALE_FACTOR:
                XGLI_PUSH(l_mem, float, markerWidthScaleFactor);
                break;
            case XGL_CTX_MARKER_COLOR_SELECTOR:
                XGLI_PUSH(l_mem, Xgl_marker_color_sel, markerColorSelector);
                break;

    // Graphics context attributes -- stroke text
            case XGL_CTX_SFONT_0:
                // Note: this is an object handle, so we must register
                XGLI_PUSH(l_mem, XglSfont*, sfont0);
                if (sfont0) sfont0->addUser(this, FALSE);
                break;
            case XGL_CTX_SFONT_1:
                // Note: this is an object handle, so we must register
                XGLI_PUSH(l_mem, XglSfont*, sfont1);
                if (sfont1) sfont1->addUser(this, FALSE);
                break;
            case XGL_CTX_SFONT_2:
                // Note: this is an object handle, so we must register
                XGLI_PUSH(l_mem, XglSfont*, sfont2);
                if (sfont2) sfont2->addUser(this, FALSE);
                break;
            case XGL_CTX_SFONT_3:
                // Note: this is an object handle, so we must register
                XGLI_PUSH(l_mem, XglSfont*, sfont3);
                if (sfont3) sfont3->addUser(this, FALSE);
                break;
            case XGL_CTX_STEXT_AA_BLEND_EQ:
                XGLI_PUSH(l_mem, Xgl_blend_eq, stextAaBlendEq);
                break;
            case XGL_CTX_STEXT_AA_FILTER_WIDTH:
                XGLI_PUSH(l_mem, Xgl_usgn32, stextAaFilterWidth);
                break;
            //case XGL_CTX_STEXT_AA_FILTER_SHAPE:
            //    XGLI_PUSH(l_mem, Xgl_filter_shape, stextAaFilterShape);
            //    break;
            case XGL_CTX_STEXT_CHAR_ENCODING:
                XGLI_PUSH(l_mem, Xgl_char_encoding, stextCharEncoding);
                break;
            case XGL_CTX_STEXT_CHAR_HEIGHT:
                XGLI_PUSH(l_mem, float, stextCharHeight);
                break;
            case XGL_CTX_STEXT_CHAR_SPACING:
                XGLI_PUSH(l_mem, float, stextCharSpacing);
                break;
            case XGL_CTX_STEXT_CHAR_EXPANSION_FACTOR:
                XGLI_PUSH(l_mem, float, stextCharExpansionFactor);
                break;
            case XGL_CTX_STEXT_PATH:
                XGLI_PUSH(l_mem, Xgl_stext_path, stextPath);
                break;
            case XGL_CTX_STEXT_CHAR_UP_VECTOR:
                XGLI_PUSH(l_mem, Xgl_pt_f2d, stextCharUpVector);
                break;
            case XGL_CTX_STEXT_CHAR_SLANT_ANGLE:
                XGLI_PUSH(l_mem, float, stextCharSlantAngle);
                break;
            case XGL_CTX_STEXT_ALIGN_HORIZ:
                XGLI_PUSH(l_mem, Xgl_stext_align_horiz, stextAlignHoriz);
                break;
            case XGL_CTX_STEXT_ALIGN_VERT:
                XGLI_PUSH(l_mem, Xgl_stext_align_vert, stextAlignVert);
                break;
            case XGL_CTX_STEXT_PRECISION:
                XGLI_PUSH(l_mem, Xgl_stext_precision, stextPrecision);
                break;
            case XGL_CTX_STEXT_COLOR:
                XGLI_PUSH(l_mem, Xgl_color, stextColor);
                break;

    // Graphics context attributes -- annotation text
            case XGL_CTX_ATEXT_CHAR_HEIGHT:
                XGLI_PUSH(l_mem, float, atextCharHeight);
                break;
            case XGL_CTX_ATEXT_CHAR_UP_VECTOR:
                XGLI_PUSH(l_mem, Xgl_pt_f2d, atextCharUpVector);
                break;
            case XGL_CTX_ATEXT_CHAR_SLANT_ANGLE:
                XGLI_PUSH(l_mem, float, atextCharSlantAngle);
                break;
            case XGL_CTX_ATEXT_STYLE:
                XGLI_PUSH(l_mem, Xgl_atext_style, atextStyle);
                break;
            case XGL_CTX_ATEXT_PATH:
                XGLI_PUSH(l_mem, Xgl_stext_path, atextPath);
                break;
            case XGL_CTX_ATEXT_ALIGN_HORIZ:
                XGLI_PUSH(l_mem, Xgl_stext_align_horiz, atextAlignHoriz);
                break;
            case XGL_CTX_ATEXT_ALIGN_VERT:
                XGLI_PUSH(l_mem, Xgl_stext_align_vert, atextAlignVert);
                break;

    // Graphics context attributes -- picking
            case XGL_CTX_PICK_ID_1:
                XGLI_PUSH(l_mem, Xgl_usgn32, pickId1);
                break;
            case XGL_CTX_PICK_ID_2:
                XGLI_PUSH(l_mem, Xgl_usgn32, pickId2);
                break;

    // Non-pushable Graphics attributes
            default:
                break;
            }
            p_att++;
        }

        // End of list
        XGLI_PUSH(l_mem, Xgl_attribute, XGL_UNUSED);

	// Now allocate memory, copy the contents of local memory, and
	// set pointers to build a stack.
        size = l_mem - local_memory;
        stack_next = (char*) malloc (sizeof (char*) + size);
        if (stack_next) {
            // point to the previous stack pointer
            *(char **) stack_next = stackPointer;
            // this is the new top of the stack
            stackPointer = stack_next;
            // stack the pushed data
            memcpy(FIRST_ATTR(stack_next), local_memory, size);
        }
        else {
	    XGLI_DI_ERROR(sysState, "di-1", XGL_3D_CTX, NULL, NULL);
        }

        // Free the temporary memory
        free(local_memory);
    }
    //
    // Push all
    //
    else {
        // point to the previous stack pointer
        *(char **) local_memory = stackPointer;
        // this is the new top of the stack
        stackPointer = local_memory;

        // stack all the pushable data
        l_mem = FIRST_ATTR(local_memory);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_LOCAL_MODEL_TRANS);
        XGLI_TRANSFORM_PUSH(l_mem, localModelTrans);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_GLOBAL_MODEL_TRANS);
        XGLI_TRANSFORM_PUSH(l_mem, globalModelTrans);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_VIEW_TRANS);
        XGLI_TRANSFORM_PUSH(l_mem, viewTrans);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_VIEW_CLIP_BOUNDS);
        XGLI_PUSH(l_mem, Xgl_bounds_d3d, viewClipBounds);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_VDC_WINDOW);
        XGLI_PUSH(l_mem, Xgl_bounds_d3d, vdcWindow);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_DC_VIEWPORT);
        XGLI_PUSH(l_mem, Xgl_bounds_d3d, dcViewport);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_CLIP_PLANES);
        XGLI_PUSH(l_mem, Xgl_clip_planes, clipPlanes);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_VDC_MAP);
        XGLI_PUSH(l_mem, Xgl_vdc_map, vdcMap);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_MODEL_CLIP_PLANE_NUM);
        XGLI_PUSH(l_mem, Xgl_usgn32, modelClipPlaneNum);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_MODEL_CLIP_PLANES);
        {
            Xgl_usgn32   i_plane = modelClipPlaneNum;
            Xgl_plane*   local_plane = modelClipPlanes;

            while (i_plane-- > 0) {
                XGLI_PUSH(l_mem, Xgl_plane, *local_plane);
                local_plane++;
            }
        }

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_VIEW_CLIP_PLUS_W_ONLY);
        XGLI_PUSH(l_mem, Xgl_boolean, viewClipPlusWOnly);


    // Graphics context attributes -- depth cueing
        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_DEPTH_CUE_INTERP);
        XGLI_PUSH(l_mem, Xgl_boolean, depthCueInterp);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_DEPTH_CUE_MODE);
        XGLI_PUSH(l_mem, Xgl_depth_cue_mode, depthCueMode);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_DEPTH_CUE_COLOR);
        XGLI_PUSH(l_mem, Xgl_color, depthCueColor);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_DEPTH_CUE_REF_PLANES);
        XGLI_PUSH(l_mem, double, depthCueRefPlanes[0]);
        XGLI_PUSH(l_mem, double, depthCueRefPlanes[1]);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_DEPTH_CUE_SCALE_FACTORS);
        XGLI_PUSH(l_mem, float, depthCueScaleFactors[0]);
        XGLI_PUSH(l_mem, float, depthCueScaleFactors[1]);


    // Graphics context attributes -- general rendering
        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_THRESHOLD);
        XGLI_PUSH(l_mem, Xgl_threshold, threshold);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_PLANE_MASK);
        XGLI_PUSH(l_mem, Xgl_usgn32, planeMask);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_ROP);
        XGLI_PUSH(l_mem, Xgl_rop_mode, rop);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_BACKGROUND_COLOR);
        XGLI_PUSH(l_mem, Xgl_color, backgroundColor);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_RASTER_FILL_STYLE);
        XGLI_PUSH(l_mem, Xgl_raster_fill_style, rasterFillStyle);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_RASTER_STIPPLE_COLOR);
        XGLI_PUSH(l_mem, Xgl_color, rasterStippleColor);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_RASTER_FPAT_POSITION);
        XGLI_PUSH(l_mem, Xgl_pt_i2d, rasterFpatPosition);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_RASTER_FPAT);
        // Note: this is an object handle, so we must register
        XGLI_PUSH(l_mem, XglRasterMem*, rasterFpat);
        if (rasterFpat) rasterFpat->addUser(this, FALSE);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_NEW_FRAME_ACTION);
        XGLI_PUSH(l_mem, Xgl_ctx_new_frame_action, newFrameAction);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_HLHSR_MODE);
        XGLI_PUSH(l_mem, Xgl_hlhsr_mode, hlhsrMode);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_HLHSR_DATA);
        XGLI_PUSH(l_mem, Xgl_hlhsr_data, hlhsrData);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_Z_BUFFER_COMP_METHOD);
        XGLI_PUSH(l_mem, Xgl_z_comp_method, zBufferCompMethod);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_Z_BUFFER_WRITE_MASK);
        XGLI_PUSH(l_mem, Xgl_usgn32, zBufferWriteMask);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_BLEND_FREEZE_Z_BUFFER);
        XGLI_PUSH(l_mem, Xgl_boolean, blendFreezeZBuffer);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_BLEND_DRAW_MODE);
        XGLI_PUSH(l_mem, Xgl_blend_draw_mode, blendDrawMode);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_JITTER_OFFSET);
        XGLI_PUSH(l_mem, Xgl_pt_d2d, jitterOffset);


    // Graphics context attributes -- line rendering
        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_LINE_AA_BLEND_EQ);
        XGLI_PUSH(l_mem, Xgl_blend_eq, lineAaBlendEq);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_LINE_AA_FILTER_WIDTH);
        XGLI_PUSH(l_mem, Xgl_usgn32, lineAaFilterWidth);

        //XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_LINE_AA_FILTER_SHAPE);
        //XGLI_PUSH(l_mem, Xgl_filter_shape, lineAaFilterShape);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_LINE_COLOR);
        XGLI_PUSH(l_mem, Xgl_color, lineColor);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_LINE_CAP);
        XGLI_PUSH(l_mem, Xgl_line_cap, lineCap);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_LINE_JOIN);
        XGLI_PUSH(l_mem, Xgl_line_join, lineJoin);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_LINE_MITER_LIMIT);
        XGLI_PUSH(l_mem, float, lineMiterLimit);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_LINE_STYLE);
        XGLI_PUSH(l_mem, Xgl_line_style, lineStyle);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_LINE_PATTERN);
        // Note: this is an object handle, so we must register
        XGLI_PUSH(l_mem, XglLinePattern*, linePattern);
        if (linePattern) linePattern->addUser(this, FALSE);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_LINE_ALT_COLOR);
        XGLI_PUSH(l_mem, Xgl_color, lineAltColor);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_LINE_WIDTH_SCALE_FACTOR);
        XGLI_PUSH(l_mem, float, lineWidthScaleFactor);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_LINE_COLOR_SELECTOR);
        XGLI_PUSH(l_mem, Xgl_line_color_sel, lineColorSelector);


    // Graphics context attributes -- line rendering (3D)
        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_LINE_COLOR_INTERP);
        XGLI_PUSH(l_mem, Xgl_boolean, lineColorInterp);


    // Graphics context attributes -- curve and surface maximum tesselation
        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_MIN_TESSELLATION);
        XGLI_PUSH(l_mem, Xgl_usgn32, minTessellation);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_MAX_TESSELLATION);
        XGLI_PUSH(l_mem, Xgl_usgn32, maxTessellation);


    // Graphics context attributes -- curve rendering
        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_NURBS_CURVE_APPROX);
        XGLI_PUSH(l_mem, Xgl_curve_approx, nurbsCurveApprox);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_NURBS_CURVE_APPROX_VAL);
        XGLI_PUSH(l_mem, float, nurbsCurveApproxValue);


    // Graphics context attributes -- surface rendering
        //XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_SURF_AA_BLEND_EQ);
        // TODO: XGL_CTX_SURF_AA_BLEND_EQ
        //XGLI_PUSH(l_mem, Xgl_blend_eq, surfAaBlendEq);

        //XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_SURF_AA_FILTER_WIDTH);
        // TODO: XGL_CTX_SURF_AA_FILTER_WIDTH
        //XGLI_PUSH(l_mem, Xgl_usgn32, surfAaFilterWidth);

        //XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_SURF_AA_FILTER_SHAPE);
        //XGLI_PUSH(l_mem, Xgl_filter_shape, surfAaFilterShape);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_SURF_FRONT_COLOR);
        XGLI_PUSH(l_mem, Xgl_color, surfFrontFaceAttr.color);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_SURF_FRONT_FILL_STYLE);
        XGLI_PUSH(l_mem, Xgl_surf_fill_style, surfFrontFaceAttr.fill_style);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_SURF_INTERIOR_RULE);
        XGLI_PUSH(l_mem, Xgl_interior_rule, surfInteriorRule);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_SURF_FRONT_FPAT_POSITION);
        XGLI_PUSH(l_mem, Xgl_pt_i2d, surfFrontFaceAttr.fpat_position);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_SURF_FRONT_FPAT);
        // Note: this is an object handle, so we must register
        XGLI_PUSH(l_mem, XglRasterMem*, surfFrontFaceAttr.fpat);
        if (surfFrontFaceAttr.fpat)
            surfFrontFaceAttr.fpat->addUser(this, FALSE);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_SURF_FRONT_COLOR_SELECTOR);
        XGLI_PUSH(l_mem, Xgl_surf_color_sel, surfFrontFaceAttr.color_selector);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_SURF_EDGE_FLAG);
        XGLI_PUSH(l_mem, Xgl_boolean, surfEdgeFlag);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_EDGE_AA_BLEND_EQ);
        XGLI_PUSH(l_mem, Xgl_blend_eq, edgeAaBlendEq);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_EDGE_AA_FILTER_WIDTH);
        XGLI_PUSH(l_mem, Xgl_usgn32, edgeAaFilterWidth);

        //XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_EDGE_AA_FILTER_SHAPE);
        //XGLI_PUSH(l_mem, Xgl_filter_shape, edgeAaFilterShape);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_EDGE_COLOR);
        XGLI_PUSH(l_mem, Xgl_color, edgeColor);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_EDGE_CAP);
        XGLI_PUSH(l_mem, Xgl_line_cap, edgeCap);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_EDGE_JOIN);
        XGLI_PUSH(l_mem, Xgl_line_join, edgeJoin);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_EDGE_MITER_LIMIT);
        XGLI_PUSH(l_mem, float, edgeMiterLimit);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_EDGE_STYLE);
        XGLI_PUSH(l_mem, Xgl_line_style, edgeStyle);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_EDGE_PATTERN);
        // Note: this is an object handle, so we must register
        XGLI_PUSH(l_mem, XglLinePattern*, edgePattern);
        if (edgePattern) edgePattern->addUser(this, FALSE);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_EDGE_ALT_COLOR);
        XGLI_PUSH(l_mem, Xgl_color, edgeAltColor);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_EDGE_WIDTH_SCALE_FACTOR);
        XGLI_PUSH(l_mem, float, edgeWidthScaleFactor);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_ARC_FILL_STYLE);
        XGLI_PUSH(l_mem, Xgl_arc_fill_style, arcFillStyle);


    // Graphics context attributes -- surface rendering (3D)
        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_SURF_DC_OFFSET);
        XGLI_PUSH(l_mem, Xgl_boolean, surfDcOffset);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_SURF_FACE_CULL);
        XGLI_PUSH(l_mem, Xgl_surf_cull_mode, surfFaceCull);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_SURF_FACE_DISTINGUISH);
        XGLI_PUSH(l_mem, Xgl_boolean, surfFaceDistinguish);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_SURF_NORMAL_FLIP);
        XGLI_PUSH(l_mem, Xgl_boolean, surfNormalFlip);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_SURF_SILHOUETTE_EDGE_FLAG);
        XGLI_PUSH(l_mem, Xgl_boolean, surfSilhouetteEdgeFlag);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_SURF_BACK_COLOR);
        XGLI_PUSH(l_mem, Xgl_color, surfBackFaceAttr.color);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_SURF_BACK_FILL_STYLE);
        XGLI_PUSH(l_mem, Xgl_surf_fill_style,
                         surfBackFaceAttr.fill_style);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_SURF_BACK_FPAT_POSITION);
        XGLI_PUSH(l_mem, Xgl_pt_i2d, surfBackFaceAttr.fpat_position);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_SURF_BACK_FPAT);
        // Note: this is an object handle, so we must register
        XGLI_PUSH(l_mem, XglRasterMem*, surfBackFaceAttr.fpat);
        if (surfBackFaceAttr.fpat)
            surfBackFaceAttr.fpat->addUser(this, FALSE);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_SURF_BACK_COLOR_SELECTOR);
        XGLI_PUSH(l_mem, Xgl_surf_color_sel, surfBackFaceAttr.color_selector);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_SURF_FRONT_TRANSP);
        XGLI_PUSH(l_mem, float, surfFrontFaceAttr3d.transp);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_SURF_BACK_TRANSP);
        XGLI_PUSH(l_mem, float, surfBackFaceAttr3d.transp);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_SURF_FRONT_ILLUMINATION);
        XGLI_PUSH(l_mem, Xgl_surf_illumination,surfFrontFaceAttr3d.illumination);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_SURF_BACK_ILLUMINATION);
        XGLI_PUSH(l_mem, Xgl_surf_illumination, surfBackFaceAttr3d.illumination);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_SURF_FRONT_AMBIENT);
        XGLI_PUSH(l_mem, float, surfFrontFaceAttr3d.ambient);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_SURF_BACK_AMBIENT);
        XGLI_PUSH(l_mem, float, surfBackFaceAttr3d.ambient);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_SURF_FRONT_DIFFUSE);
        XGLI_PUSH(l_mem, float, surfFrontFaceAttr3d.diffuse);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_SURF_BACK_DIFFUSE);
        XGLI_PUSH(l_mem, float, surfBackFaceAttr3d.diffuse);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_SURF_FRONT_SPECULAR);
        XGLI_PUSH(l_mem, float, surfFrontFaceAttr3d.specular);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_SURF_BACK_SPECULAR);
        XGLI_PUSH(l_mem, float, surfBackFaceAttr3d.specular);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_SURF_FRONT_SPECULAR_COLOR);
        XGLI_PUSH(l_mem, Xgl_color, surfFrontFaceAttr3d.specular_color);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_SURF_BACK_SPECULAR_COLOR);
        XGLI_PUSH(l_mem, Xgl_color, surfBackFaceAttr3d.specular_color);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_SURF_FRONT_SPECULAR_POWER);
        XGLI_PUSH(l_mem, float, surfFrontFaceAttr3d.specular_power);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_SURF_BACK_SPECULAR_POWER);
        XGLI_PUSH(l_mem, float, surfBackFaceAttr3d.specular_power);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_SURF_FRONT_LIGHT_COMPONENT);
        XGLI_PUSH(l_mem, Xgl_light_enable_component,
                         surfFrontFaceAttr3d.light_component);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_SURF_BACK_LIGHT_COMPONENT);
        XGLI_PUSH(l_mem, Xgl_light_enable_component,
                         surfBackFaceAttr3d.light_component);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_SURF_FRONT_LIGHT_TYPE);
        XGLI_PUSH(l_mem, Xgl_light_enable_type, surfFrontFaceAttr3d.light_type);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_SURF_BACK_LIGHT_TYPE);
        XGLI_PUSH(l_mem, Xgl_light_enable_type, surfBackFaceAttr3d.light_type);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_SURF_GEOM_NORMAL);
        XGLI_PUSH(l_mem, Xgl_geom_normal, surfGeomNormal);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_SURF_TRANSP_BLEND_EQ);
        XGLI_PUSH(l_mem, Xgl_blend_eq, surfTranspBlendEq);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_SURF_TRANSP_METHOD);
        XGLI_PUSH(l_mem, Xgl_transp_method, surfTranspMethod);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_3D_CTX_LIGHT_SWITCHES);
        {
            Xgl_usgn32           i_light = lightNum;
            Xgl_boolean         *local_switch = lightSwitches;

            while (i_light-- > 0) {
                XGLI_PUSH (l_mem, Xgl_boolean, *local_switch);
                local_switch++;
            }
        }


    // Graphics context attributes -- curved surface rendering
        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_NURBS_SURF_APPROX);
        XGLI_PUSH(l_mem, Xgl_surf_approx, nurbsSurfApprox);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_NURBS_SURF_APPROX_VAL_U);
        XGLI_PUSH(l_mem, float, nurbsSurfApproxValueU);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_NURBS_SURF_APPROX_VAL_V);
        XGLI_PUSH(l_mem, float, nurbsSurfApproxValueV);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_NURBS_SURF_PARAM_STYLE);
        XGLI_PUSH(l_mem, Xgl_nurbs_surf_param_style, nurbsSurfParamStyle);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_NURBS_SURF_ISO_CURVE_PLACEMENT);
        XGLI_PUSH(l_mem, Xgl_iso_curve_placement, nurbsIsoCurvePlacement);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_NURBS_SURF_ISO_CURVE_U_NUM);
        XGLI_PUSH(l_mem, Xgl_usgn32, nurbsSurfIsoCurveUNum);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_NURBS_SURF_ISO_CURVE_V_NUM);
        XGLI_PUSH(l_mem, Xgl_usgn32, nurbsSurfIsoCurveVNum);

        //XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_NURBS_SURF_LEVEL_PLANE_NUM);
        //XGLI_PUSH(l_mem, Xgl_usgn32, nurbsSurfLevelPlaneNum);

        //XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_NURBS_SURF_LEVEL_PLANES);
        //XGLI_PUSH(l_mem, Xgl_level_planes, nurbsSurfLevelPlanes);


    // Graphics context attributes -- marker rendering
        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_MARKER);
        // Note: this is an object handle, so we must register
        XGLI_PUSH(l_mem, XglMarker*, marker);
        if (marker) marker->addUser(this, FALSE);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_MARKER_AA_BLEND_EQ);
        XGLI_PUSH(l_mem, Xgl_blend_eq, markerAaBlendEq);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_MARKER_AA_FILTER_WIDTH);
        XGLI_PUSH(l_mem, Xgl_usgn32, markerAaFilterWidth);

        //XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_MARKER_AA_FILTER_SHAPE);
        //XGLI_PUSH(l_mem, Xgl_filter_shape, markerAaFilterShape);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_MARKER_COLOR);
        XGLI_PUSH(l_mem, Xgl_color, markerColor);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_MARKER_SCALE_FACTOR);
        XGLI_PUSH(l_mem, float, markerWidthScaleFactor);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_MARKER_COLOR_SELECTOR);
        XGLI_PUSH(l_mem, Xgl_marker_color_sel, markerColorSelector);


    // Graphics context attributes -- stroke text
        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_SFONT_0);
        // Note: this is an object handle, so we must register
        XGLI_PUSH(l_mem, XglSfont*, sfont0);
        if (sfont0) sfont0->addUser(this, FALSE);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_SFONT_1);
        // Note: this is an object handle, so we must register
        XGLI_PUSH(l_mem, XglSfont*, sfont1);
        if (sfont1) sfont1->addUser(this, FALSE);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_SFONT_2);
        // Note: this is an object handle, so we must register
        XGLI_PUSH(l_mem, XglSfont*, sfont2);
        if (sfont2) sfont2->addUser(this, FALSE);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_SFONT_3);
        // Note: this is an object handle, so we must register
        XGLI_PUSH(l_mem, XglSfont*, sfont3);
        if (sfont3) sfont3->addUser(this, FALSE);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_STEXT_AA_BLEND_EQ);
        XGLI_PUSH(l_mem, Xgl_blend_eq, stextAaBlendEq);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_STEXT_AA_FILTER_WIDTH);
        XGLI_PUSH(l_mem, Xgl_usgn32, stextAaFilterWidth);

        //XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_STEXT_AA_FILTER_SHAPE);
        //XGLI_PUSH(l_mem, Xgl_filter_shape, stextAaFilterShape);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_STEXT_CHAR_ENCODING);
        XGLI_PUSH(l_mem, Xgl_char_encoding, stextCharEncoding);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_STEXT_CHAR_HEIGHT);
        XGLI_PUSH(l_mem, float, stextCharHeight);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_STEXT_CHAR_SPACING);
        XGLI_PUSH(l_mem, float, stextCharSpacing);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_STEXT_CHAR_EXPANSION_FACTOR);
        XGLI_PUSH(l_mem, float, stextCharExpansionFactor);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_STEXT_PATH);
        XGLI_PUSH(l_mem, Xgl_stext_path, stextPath);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_STEXT_CHAR_UP_VECTOR);
        XGLI_PUSH(l_mem, Xgl_pt_f2d, stextCharUpVector);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_STEXT_CHAR_SLANT_ANGLE);
        XGLI_PUSH(l_mem, float, stextCharSlantAngle);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_STEXT_ALIGN_HORIZ);
        XGLI_PUSH(l_mem, Xgl_stext_align_horiz, stextAlignHoriz);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_STEXT_ALIGN_VERT);
        XGLI_PUSH(l_mem, Xgl_stext_align_vert, stextAlignVert);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_STEXT_PRECISION);
        XGLI_PUSH(l_mem, Xgl_stext_precision, stextPrecision);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_STEXT_COLOR);
        XGLI_PUSH(l_mem, Xgl_color, stextColor);


    // Graphics context attributes -- annotation text
        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_ATEXT_CHAR_HEIGHT);
        XGLI_PUSH(l_mem, float, atextCharHeight);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_ATEXT_CHAR_UP_VECTOR);
        XGLI_PUSH(l_mem, Xgl_pt_f2d, atextCharUpVector);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_ATEXT_CHAR_SLANT_ANGLE);
        XGLI_PUSH(l_mem, float, atextCharSlantAngle);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_ATEXT_STYLE);
        XGLI_PUSH(l_mem, Xgl_atext_style, atextStyle);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_ATEXT_PATH);
        XGLI_PUSH(l_mem, Xgl_stext_path, atextPath);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_ATEXT_ALIGN_HORIZ);
        XGLI_PUSH(l_mem, Xgl_stext_align_horiz, atextAlignHoriz);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_ATEXT_ALIGN_VERT);
        XGLI_PUSH(l_mem, Xgl_stext_align_vert, atextAlignVert);


    // Graphics context attributes -- picking
        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_PICK_ID_1);
        XGLI_PUSH(l_mem, Xgl_usgn32, pickId1);

        XGLI_PUSH(l_mem, Xgl_attribute, XGL_CTX_PICK_ID_2);
        XGLI_PUSH(l_mem, Xgl_usgn32, pickId2);

    // End of list
        XGLI_PUSH(l_mem, Xgl_attribute, XGL_UNUSED);

    }
}


void XglContext3d::setModelTransStackSize(Xgl_usgn32 var)
{
    if (modelTransStackSize != var) {
        XGLI_DELETE_ARRAY(modelTransStack);
        modelTransStackSize  = var;
        modelTransStackIndex = 0;
        modelTransStack = new char[modelTransStackSize * TRANS_PUSH_SIZE_3D];
    }
}


void XglContext3d::updateModelTrans(Xgl_model_trans_request request)
{
    if (request & XGL_MTR_POP) {
        if (request & XGL_MTR_GLOBAL_TRANS) {
            if (modelTransStackIndex >= TRANS_PUSH_SIZE_3D) {
                modelTransStackIndex -= TRANS_PUSH_SIZE_3D;
                char*  st_ptr = modelTransStack + modelTransStackIndex;
                XGLI_TRANSFORM_POP(st_ptr, globalModelTrans);
            }
            else {
                // TODO: error processing was
                // xgli_error_report(XGL_ERR_NUM(110), XGL_3D_CTX, 0);
                return;
            }
        }
        if (request & XGL_MTR_LOCAL_TRANS) {
            if (modelTransStackIndex >= TRANS_PUSH_SIZE_3D) {
                modelTransStackIndex -= TRANS_PUSH_SIZE_3D;
                char*  st_ptr = modelTransStack + modelTransStackIndex;
                XGLI_TRANSFORM_POP(st_ptr, localModelTrans);
            }
            else {
                // TODO: error processing was
                // xgli_error_report(XGL_ERR_NUM(110), XGL_3D_CTX, 0);
                return;
            }
        }
    }

    if (request & XGL_MTR_PUSH) {
        if (request & XGL_MTR_LOCAL_TRANS) {
            if ( (modelTransStackIndex + TRANS_PUSH_SIZE_3D) <= 
                 (modelTransStackSize  * TRANS_PUSH_SIZE_3D) ) {
                char*  st_ptr = modelTransStack + modelTransStackIndex;
                XGLI_TRANSFORM_PUSH(st_ptr, localModelTrans);
                modelTransStackIndex += TRANS_PUSH_SIZE_3D;
            }
            else {
                // TODO: error processing was
                // xgli_error_report(XGL_ERR_NUM(109), XGL_3D_CTX, 0);
                return;
            }
        }
        if (request & XGL_MTR_GLOBAL_TRANS) {
            if ( (modelTransStackIndex + TRANS_PUSH_SIZE_3D) <= 
                 (modelTransStackSize  * TRANS_PUSH_SIZE_3D) ) {
                char*  st_ptr = modelTransStack + modelTransStackIndex;
                XGLI_TRANSFORM_PUSH(st_ptr, globalModelTrans);
                modelTransStackIndex += TRANS_PUSH_SIZE_3D;
            }
            else {
                // TODO: error processing was
                // xgli_error_report(XGL_ERR_NUM(109), XGL_3D_CTX, 0);
                return;
            }
        }
    }

    if (request & XGL_MTR_NEW_LEVEL) {
        Xgl_data_type      data_type =  globalModelTrans->getDataType();

        globalModelTrans->copy(getModelTrans());
        globalModelTrans->setDataType(data_type);
        localModelTrans->identity();
    }
}

