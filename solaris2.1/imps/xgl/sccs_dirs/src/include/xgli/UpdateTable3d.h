/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_UPDATETABLE3D_H
#define _XGLI_UPDATETABLE3D_H

#pragma ident	"@(#)UpdateTable3d.h	1.26	92/10/23 SMI"

#include "xgli/UpdateTable.h"
#include "xgli/UpdateTableMasks3d.h"


class XglUpdateTable3d : public XglUpdateTable {
#ifdef XGL_CORE
    friend  class XglContext3d;
    friend  class XglItfMgr3d;
    friend  class XglViewCache3d;
#endif
#ifdef XGL_INTERNAL
    friend  class XglPipeCtx3d;
#endif
public:
    // 
    // Internal Functions
    //
#ifdef XGL_INTERNAL
     //
     //   Depth Cue Group
     //
    void              clearDepthCueGroup(Xgl_usgn32 flag){dcueGroup &= ~flag;}
    Xgl_usgn32        getDepthCueGroup() {return dcueGroup;}

    //
    // SurfBack Group
    //
    void              clearSurfBackGroup(Xgl_usgn32 flag){surfBackGroup &= ~flag;}
    Xgl_usgn32        getSurfBackGroup() {return surfBackGroup;}

#endif
    virtual void     setAllGroupsAsChanged();

private:
    Xgl_usgn32     dcueGroup;
    Xgl_usgn32     dcueVerNum;
    Xgl_usgn32     surfBackGroup;
    Xgl_usgn32     surfBackVerNum;
    XglUpdateTable3d();

#ifdef XGL_CORE
    void markLineColorInterpMask(){lineGroup |= XGLI_3D_LINE_COLOR_INTERP_MASK;
                                 lineVerNum++; }

    void markDepthCueInterpMask(){dcueGroup |= XGLI_3D_DEPTH_CUE_INTERP_MASK;
                                 dcueVerNum++; }
    void markDepthCueModeMask(){dcueGroup |= XGLI_3D_DEPTH_CUE_MODE_MASK;
                                 dcueVerNum++; }
    void markDepthCueColorMask() {dcueGroup |= XGLI_3D_DEPTH_CUE_COLOR_MASK;
                                 dcueVerNum++; }
    void markDepthCueRefPlanesMask() {dcueGroup |= XGLI_3D_DEPTH_CUE_COLOR_MASK;
                                 dcueVerNum++; }
    void markDepthCueScaleFactorsMask()
                          {dcueGroup |= XGLI_3D_DEPTH_CUE_SCALE_FACTORS_MASK;
                           dcueVerNum++; }



    void markSurfFrontIlluminationMask()
                   { surfFrontGroup |= XGLI_3D_SURF_ILLUMINATION_MASK;
                            surfFrontVerNum++;}
    void markSurfFrontAmbientMask()
                   { surfFrontGroup |= XGLI_3D_SURF_AMBIENT_MASK;
                            surfFrontVerNum++;}
    void markSurfFrontDiffuseMask()
                   { surfFrontGroup |= XGLI_3D_SURF_DIFFUSE_MASK;
                            surfFrontVerNum++;}
    void markSurfFrontSpecularMask() 
                   { surfFrontGroup |= XGLI_3D_SURF_SPECULAR_MASK;
                            surfFrontVerNum++;}
    void markSurfFrontSpecularColorMask()
                   { surfFrontGroup |= XGLI_3D_SURF_SPECULAR_COLOR_MASK;
                            surfFrontVerNum++;}
    void markSurfFrontSpecularPowerMask()
                   { surfFrontGroup |= XGLI_3D_SURF_SPECULAR_POWER_MASK;
                            surfFrontVerNum++;}
    void markSurfFrontLightComponentMask()
                   { surfFrontGroup |= XGLI_3D_SURF_LIGHT_COMPONENT_MASK;
                            surfFrontVerNum++;}
    void markSurfFrontLightTypeMask()
                   { surfFrontGroup |= XGLI_3D_SURF_LIGHT_TYPE_MASK;
                            surfFrontVerNum++;}

    void markSurfFrontTranspMask()
                          { surfFrontGroup |= XGLI_3D_SURF_TRANSP_MASK;
                            surfFrontVerNum++;}
    void markSurfFrontDataMapNumMask()
                          { surfFrontGroup |= XGLI_3D_SURF_DMAP_NUM_MASK;
                            surfFrontVerNum++;}
    void markSurfFrontDataMapMask()
                          { surfFrontGroup |= XGLI_3D_SURF_DMAP_MASK;
                            surfFrontVerNum++;}
    void markSurfFrontDataMapSwitchesMask()
                       { surfFrontGroup |= XGLI_3D_SURF_DMAP_SWITCHES_MASK;
                            surfFrontVerNum++;}


    void markSurfBackColorMask()
                           {surfBackGroup |= XGLI_SURF_COLOR_MASK;
                            surfBackVerNum++;}
    void markSurfBackFillStyleMask()
                           {surfBackGroup |= XGLI_SURF_FILL_STYLE_MASK;
                            surfBackVerNum++;}
    void markSurfBackFpatPositionMask()
                           {surfBackGroup |= XGLI_SURF_FPAT_POSITION_MASK;
                            surfBackVerNum++;}
    void markSurfBackFpatMask()
                            {surfBackGroup |= XGLI_SURF_FPAT_MASK;
                            surfBackVerNum++;}
    void markSurfBackColorSelectorMask()
                           {surfBackGroup |= XGLI_SURF_COLOR_SELECTOR_MASK;
                            surfBackVerNum++;}
    void markSurfBackIlluminationMask()
                           {surfBackGroup |= XGLI_3D_SURF_ILLUMINATION_MASK;
                            surfBackVerNum++;}
    void markSurfBackAmbientMask()
                            {surfBackGroup |= XGLI_3D_SURF_AMBIENT_MASK;
                            surfBackVerNum++;}
    void markSurfBackDiffuseMask()
                            {surfBackGroup |= XGLI_3D_SURF_DIFFUSE_MASK;
                            surfBackVerNum++;}
    void markSurfBackSpecularMask()
                           {surfBackGroup |= XGLI_3D_SURF_SPECULAR_MASK;
                            surfBackVerNum++;}
    void markSurfBackSpecularColorMask()
                     {surfBackGroup |= XGLI_3D_SURF_SPECULAR_COLOR_MASK;
                            surfBackVerNum++;}
    void markSurfBackSpecularPowerMask()
                           {surfBackGroup |= XGLI_3D_SURF_SPECULAR_POWER_MASK;
                            surfBackVerNum++;}
    void markSurfBackLightComponentMask()
                           {surfBackGroup |= XGLI_3D_SURF_LIGHT_COMPONENT_MASK;
                            surfBackVerNum++;}
    void markSurfBackLightTypeMask()
                           {surfBackGroup |= XGLI_3D_SURF_LIGHT_TYPE_MASK;
                            surfBackVerNum++;}
    void markSurfBackTranspMask()
                           {surfBackGroup |= XGLI_3D_SURF_TRANSP_MASK;
                            surfBackVerNum++;}

    void markSurfBackDataMapNumMask()
                          { surfBackGroup |= XGLI_3D_SURF_DMAP_NUM_MASK;
                            surfBackVerNum++;}
    void markSurfBackDataMapMask()
                          { surfBackGroup |= XGLI_3D_SURF_DMAP_MASK;
                            surfBackVerNum++;}
    void markSurfBackDataMapSwitchesMask()
                      { surfBackGroup |= XGLI_3D_SURF_DMAP_SWITCHES_MASK;
                            surfBackVerNum++;}


    void markLightNumMask(){ surfGeneralGroup |= XGLI_3D_LIGHT_NUM_MASK;
                            surfGeneralVerNum++;}
    void markLightsMask(){ surfGeneralGroup |= XGLI_3D_LIGHTS_MASK;
                            surfGeneralVerNum++;}
    void markSurfDcOffsetMask()
                            { surfGeneralGroup |= XGLI_3D_SURF_DC_OFFSET_MASK;
                            surfGeneralVerNum++;}
    void markSurfFaceCullMask()
                           { surfGeneralGroup |= XGLI_3D_SURF_FACE_CULL_MASK;
                            surfGeneralVerNum++;}
    void markSurfFaceDistinguishMask()
                    { surfGeneralGroup |= XGLI_3D_SURF_FACE_DISTINGUISH_MASK;
                            surfGeneralVerNum++;}
    void markSurfNormalFlipMask()
                        { surfGeneralGroup |= XGLI_3D_SURF_NORMAL_FLIP_MASK;
                            surfGeneralVerNum++;}
    void markSurfSilhouetteEdgeFlagMask()
              { surfGeneralGroup |= XGLI_3D_SURF_SILHOUETTE_EDGE_FLAG_MASK;
                            surfGeneralVerNum++;}
    void markSurfGeomNormalMask()
                   { surfGeneralGroup |= XGLI_3D_SURF_GEOM_NORMAL_MASK;
                            surfGeneralVerNum++;}
    void markLightSwitchesMask()
                    { surfGeneralGroup |= XGLI_3D_LIGHT_SWITCHES_MASK;
                            surfGeneralVerNum++;}

    void markSurfTranspMethodMask()
                     {surfGeneralGroup |= XGLI_SURF_TRANSP_METHOD_MASK;
                      surfGeneralVerNum++;}

    void markSurfTranspBlendEqMask()
                     {surfGeneralGroup |= XGLI_SURF_TRANSP_BLEND_EQ_MASK;
                      surfGeneralVerNum++;}






    void markHlhsrModeMask(){ generalGroup |= XGLI_3D_HLHSR_MODE_MASK;
                         generalVerNum++;}
    void markHlhsrDataMask(){ generalGroup |= XGLI_3D_HLHSR_DATA_MASK;
                         generalVerNum++;}
    void markZBufferCompMethodMask() 
                        { generalGroup |= XGLI_3D_Z_BUFFER_COMP_METHOD_MASK;
                          generalVerNum++;
                        }
    void markZBufferWriteMask() 
                        { generalGroup |= XGLI_3D_Z_BUFFER_WRITE_MASK;
                          generalVerNum++;
                        }
    void markJitterOffsetMask() 
                        { generalGroup |= XGLI_3D_JITTER_OFFSET_MASK;
                          generalVerNum++;
                        }

    void markBlendDrawModeMask() 
                        { generalGroup |= XGLI_3D_BLEND_DRAW_MODE_MASK;
                          generalVerNum++;
                        }

    void markBlendFreezeZBufferMask() 
                        { generalGroup |= XGLI_3D_BLEND_FREEZE_Z_BUFFER_MASK;
                          generalVerNum++;
                        }
    void markAccumOpDestMask()
                       {generalGroup |= XGLI_3D_ACCUM_OP_DEST_MASK;
                        generalVerNum++;
                       }                       

    Xgl_usgn32        getDepthCueVersion() {return dcueVerNum;}
    Xgl_usgn32        getSurfBackVersion() {return surfBackVerNum;}

    void              markDepthCueGroup(const Xgl_usgn32 dcue_flags) {
                                 dcueGroup |= dcue_flags; 
                             }
    void              markSurfBackGroup(const Xgl_usgn32 surf_flags) {
                                 surfBackGroup |= surf_flags; 
                             }
#endif


};


// 
// Internal Functions
//

#endif  /* _XGLI_UPDATETABLE3D_H */
