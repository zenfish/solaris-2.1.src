/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _SWPCTX3DDEF_H
#define _SWPCTX3DDEF_H

#pragma ident	"@(#)SwpCtx3dDef.h	1.41	92/10/23 SMI"

#include "xgli/SwpCtx3d.h"
#include "xgli/PrimData.h"
#include "xgli/Li3Structs3d.h"
#include "SwpUtils.h"
#include "SwpClipUtils.h"

class XglMarker;
class XglNurbsCurveData;
class XglNurbsSurfData;
class XglPrimData3d;
class XglRaster;
class XglStrokeGroup3d;

struct Xgli_point_list;
struct Xgli_surf_face_attr;
struct Xgli_surf_face_attr_3d;
struct Xgli_surf_attr_3d;
struct Xgli_triangle_data;
struct Xgli_swp_tri_info;
struct Xgli_swp_dist_info;
struct Xgli_vector_3d;

#define XGLI_TRISTRIP_BLOCK_SIZE	20
#define QTR_CIRCLE_SIZE                  9 /* number of entries in A::qtrCircleTable */

/* Wide line control constants */
#define WIDE_JOIN_ENABLE        1       /* Enable wide line joins of p1 */
#define WIDE_CAP_ENABLE_P2      2       /* Enable wide line capping of p2 */

enum Xgli_swp_color_selector {
    SWP_CTX, SWP_FACET, SWP_1ST_VERTEX, SWP_INTERP_VERTEX 
};


class XglSwpCtx3dDef : public XglSwpCtx3d {
    friend XglSwpLibDef;
private:
    XglSwpCtx3dDef(XglContext3d*);
    ~XglSwpCtx3dDef();
  //
  // Software-pipeline Dependent LI Primitives
  //
    virtual int li1GetPixel(Xgl_pt_i2d*, Xgl_color*, Xgl_boolean*, 
                            Xgl_boolean do_retained = FALSE);
    virtual int li1NewFrame(Xgl_boolean do_retained = FALSE);
    virtual int li1Image(Xgl_pt_f3d*, Xgl_bounds_i2d*, XglRaster*,
                         Xgl_boolean do_retained = FALSE);
    virtual int li1Accumulate(Xgl_bounds_i2d*, Xgl_pt_i2d*, float, float,
                              Xgl_buffer_sel, Xgl_boolean=FALSE);
    virtual int li1AnnotationText(void*, Xgl_pt_f3d*, Xgl_pt_f3d*,
                                  Xgl_boolean = FALSE);
    virtual int li1ClearAccumulation(Xgl_color*, Xgl_boolean=FALSE);
    virtual int li1SetMultiPixel(Xgl_usgn32, Xgl_pt_i2d*, Xgl_color*,
                                 Xgl_boolean do_retained = FALSE);
    virtual int li1SetPixelRow(Xgl_usgn32, Xgl_usgn32, Xgl_usgn32, Xgl_color*,
                                 Xgl_boolean do_retained = FALSE);
    virtual int li1StrokeText(void*, Xgl_pt_f3d*, Xgl_pt_f3d*,
                              Xgl_boolean do_retained = FALSE);
    virtual int li1TriangleList(XglPrimData*,
                                Xgl_boolean do_retained = FALSE);
    virtual int li1TriangleStrip(XglPrimData*,
                                 Xgl_boolean do_retained = FALSE);
    virtual int li1QuadrilateralMesh(Xgl_usgn32, Xgl_usgn32, XglPrimData*,
                                     Xgl_boolean do_retained = FALSE);
    virtual int li1MultiPolyline(XglPrimData*,
                                 Xgl_boolean do_retained = FALSE);
    virtual int li1MultiSimplePolygon(XglPrimData*,
                                      Xgl_boolean do_retained = FALSE);
    virtual int li1MultiEllipticalArc(XglConicData3d*,
                                      Xgl_boolean do_retained = FALSE);
    virtual int li1MultiArc(XglConicData3d*,
                            Xgl_boolean do_retained = FALSE);
    virtual int li1MultiCircle(XglConicData3d*,
                               Xgl_boolean do_retained = FALSE);
    virtual int li1MultiRectangle(XglRectData3d*,
                                  Xgl_boolean do_retained = FALSE);
    virtual int li1MultiMarker(XglPrimData*,
                               Xgl_boolean do_retained = FALSE);
    virtual int li1NurbsCurve(XglNurbsCurveData*,
			      void*,
                              Xgl_boolean do_retained = FALSE);
    virtual int li1NurbsSurf(XglNurbsSurfData*,
			     void*,
                             Xgl_boolean do_retained = FALSE);
    virtual int li1Polygon(XglPrimData*,
                           Xgl_boolean do_retained = FALSE);

    virtual int li2MultiSimplePolygon(XglPrimData*,
                                      Xgl_boolean do_retained = FALSE);
    virtual int li2MultiPolyline(XglPrimData*,
                                 Xgl_boolean do_retained = FALSE);
    virtual int li2GeneralPolygon(XglPrimData*,
                                  Xgl_boolean do_retained = FALSE);
    virtual int li2MultiDot(XglPrimData*,
                            Xgl_boolean do_retained = FALSE);
    virtual int li2TriangleStrip(XglPrimData*,
                                 Xgl_boolean do_retained = FALSE);
    virtual int li2TriangleList(XglPrimData*,
                                Xgl_boolean do_retained = FALSE);

	// ....

  //
  // Internal Types
  //

    
    class SwpSurfAttr {
        friend XglSwpCtx3dDef;

        SwpSurfAttr(const Xgli_surf_face_attr*    face_attr,
                    const Xgli_surf_face_attr_3d* face_attr3d,
                    Xgl_boolean                   is_front);

        // Decide whether to use CTX, FACET, 1ST_VERTEX, or INTERP_VERTEX
        // color based on this object's attributes and XglLevel data
        // by setting li2UseColor.
        void li2SelectColor(XglContext3d*, XglLevel*);

        // caching these pointers so that we don't need to track front or back
        void (XglContext3d::*assignCurStrokeAsSurf)();	
        void (XglContext3d::*setSurfColor)(const Xgl_color&); 

        const Xgli_surf_face_attr*	faceAttr;
        const Xgli_surf_face_attr_3d*	faceAttr3d;
        Xgli_swp_color_selector		li2UseColor;
        Xgl_boolean                     isFront;
    };


  //
  // Internal Functions
  //

    // Scan convert the triangles with 3 points provided.
    // Vertex colors are provided if interpolation is needed.
    // We can split this routines into:
    //
    //          processTri()
    //          processIndexTri()
    //          processIndexZBufTri()
    //          processRgbTri()
    //          processRgbZBufTri()
    // 
 
    void  processTriangle(
              Xgl_pt_f3d* v3_arr[],	    // array of pointers to 3 vertices
              Xgl_color* color3_arr[],      // array of pointers to 3 vertex colors
              const Xgl_color* facet_color, // non-NULL if single color
              float            z_offset,    // z to add based on dc_offset attr
              Xgl_boolean      do_retained);

    void li2TriStarFill(XglLevel*, SwpSurfAttr*, float, Xgl_boolean);
    void li2TriRestartFill(XglLevel*, SwpSurfAttr*, float, Xgl_boolean);

    void li2TriStarFillEdge(XglPrimData*, XglLevel*, SwpSurfAttr*, float, Xgl_boolean);
    void li2TriRestartFillEdge(XglPrimData*, XglLevel*, SwpSurfAttr*, float, Xgl_boolean);

    // Scan convert a general polygon
    // Vertex colors are provided if interpolation is needed.
    // We can split this routines into:
    //
    //          renderPgon()
    //          renderIndexPgon()
    //          renderIndexZBufPgon()
    //          renderRgbPgon()
    //          renderRgbZBufPgon()
    // 
 
    int renderGeneralPolygon(
	Xgl_usgn32,			// number of boundaries
	const Xgli_point_list*,		// Point lists (with colors)
	const Xgl_color*,		// Overriding facet color
	Xgl_boolean);			// do_retained flag for itfMgr

    // inline set span control for surface primitives
    void  setSurfSpanControl(Xgli_span_control_3d&, SwpSurfAttr* pSurf);

    // inline set vector control within MultiPolyline - use stroke
    void  setVectorControl(Xgli_vector_control_3d&);

    // inline set dot control for MultiDot
    void setDotControl();

    void  cvtLi2Tri2Lines(
              XglPrimData*, 		// pd to be converted
              Xgli_swp_color_selector* li2_use_color=NULL); 
              // convert trilist data to mpline data
              // If for edge only, li2_use_color == NULL and edge color will 
              // be copied as color to save swapping of pointers.
              // Call pd->setPointLists(NULL) and pd->decLevel() to remove the
              // added level when done

    //
    //  LI-1 transform, clip, and lighting routines
    //
    void	handleMsps(XglPrimData*, Xgl_usgn32, Xgl_boolean);
    void	handleAnnotCircle(XglConicData3d*, Xgl_boolean);
    void	handleAnnotArc(XglConicData3d*, Xgl_boolean);
    void	handleAnnotEllArc(XglConicData3d*, Xgl_boolean);
    void	handleAnnotRect(XglRectData3d*, Xgl_boolean);
    int		transformMarker3d(Xgli_point_list*, Xgli_point_list*);
    int		transformPgon3d(Xgli_point_list*, Xgli_point_list*);
    int		transformPline3d(Xgli_point_list*, Xgli_point_list*);
    int		transformTstrip3d(Xgli_point_list*, Xgli_point_list*);
    int		transformTstar3d(Xgli_point_list*, 
				 Xgli_point_list*,
				 Xgli_point_list*);
    void	lightTstrip(const Xgli_surf_attr_3d*,
				  Xgl_boolean,
				  Xgli_point_list*,
				  Xgli_facet_list*,
				  Xgli_point_list*, Xgli_facet_list*);
    void	lightTstar(const Xgli_surf_attr_3d*,
				  Xgl_boolean,
				  Xgli_point_list*,
				  Xgli_point_list*,
				  Xgli_facet_list*,
				  Xgli_point_list*, Xgli_facet_list*);
    void	lightPgon(const Xgli_surf_attr_3d*,
				Xgl_boolean,
				Xgli_point_list*,
				Xgli_facet_list*,
				Xgli_point_list*, Xgli_facet_list*);
    Xgl_usgn32  faceCullTstrip(Xgli_swp_tri_info*, Xgli_swp_tri_info*);
    Xgl_usgn32  faceCullTstar(XglContext3d*, XglViewGrp3dItf*,
			      Xgli_swp_tri_info*, Xgli_swp_tri_info*);
    Xgl_usgn32  faceDistTstrip(Xgl_usgn32, Xgli_swp_dist_info*,
                                Xgli_point_list*, Xgli_facet_list*);
    Xgl_usgn32  faceDistTstar(Xgl_usgn32, XglContext3d*, XglViewGrp3dItf*,
			      Xgli_swp_dist_info*, Xgli_point_list*,
			      Xgli_facet_list*);

    void        clipPolygon(Xgli_point_list*, Xgli_point_list*,
                        Xgl_boolean   xform_flag = TRUE,
			Xgl_boolean   clip_neg_w = FALSE);
    void        clipTstar(Xgli_point_list*, Xgli_point_list*, Xgli_point_list*,
                        Xgl_boolean   xform_flag = TRUE,
			Xgl_boolean   clip_neg_w = FALSE);
    void	clipPline(Xgli_point_list*, Xgli_point_list*,
			Xgl_boolean   clip_neg_w = FALSE);

    void	renderMarkerPline(XglMarker*, XglPrimData*, Xgl_boolean);
    int		renderTriangleStrip(XglPrimData*, Xgl_boolean);
    int		renderTriangleStar(XglPrimData*, Xgli_point_list*, Xgl_boolean);
    int		renderIndepTriangles(XglPrimData*, Xgl_boolean);
    int		renderPerVertexTriangles(XglPrimData*, Xgl_boolean);

    int		pickMarker(Xgli_point_list*);
    int		pickPolyline(Xgli_point_list*, Xgl_boolean);
    int		pickPolygon(const Xgli_surf_attr_3d*,
				  Xgl_usgn32, Xgli_point_list*);
    int		pickTristrip(const Xgli_surf_attr_3d*, Xgli_point_list*);



    // Li1 color selection
    Xgli_swp_color_selector li1SelectColor(Xgl_pt_type, Xgli_facet_list*, Xgl_boolean);
    Xgli_swp_color_selector li1SelectNormal(Xgl_pt_type, Xgl_boolean);


    // Msps lighting routine
    void lightMsps(Xgl_usgn32, Xgl_usgn32, XglLevel*, XglLevel*);
    void handleMspsDcue(XglPrimData* pd);

    // routines for LI2 wide lines
    void             capJoinRound(const Xgl_pt_f3d*, float, float, float, Xgl_boolean);
    void             capSquare(const Xgl_pt_color_flag_f3d&,
                               const Xgl_pt_color_flag_f3d&,
                               float, float, Xgl_boolean);
    void             joinBevelMiter(const Xgl_pt_f3d*,
			            float, float, Xgl_boolean, Xgl_boolean);
    void             drawWideSegment(Xgli_point_list&, Xgl_boolean);
    float            drawWidePattern(const Xgli_vector_3d&,
                                     Xgl_boolean,
                                     const Xgl_color*,
                                     const Xgl_color*,
                                     Xgl_usgn32*,
                                     float*,
                                     float, float, Xgl_boolean);
    void             wideSolidVector(const Xgli_vector_3d&,
                                     Xgl_usgn32,   // cap and join control
                                     Xgl_boolean,  // interpolate if TRUE
                                     Xgl_boolean);
    Xgl_usgn32       widePatternVector(const Xgli_vector_3d&,
                                     Xgl_usgn32,   // cap and join control
                                     Xgl_boolean,  // interpolate if TRUE
                                     const Xgl_color*,
                                     const Xgl_color*,
                                     Xgl_usgn32*,
                                     float*,
                                     Xgl_boolean);

    // create and destroy a li2TriPtList
    Xgli_point_list* createLi2TriPtList();
    void             destroyLi2TriPtList(Xgli_point_list*&);


  //
  // Internal Data
  //

    SwpSurfAttr               backSurf;
    SwpSurfAttr               frontSurf;
                                        
    // set-up once and reuse
    Xgli_point_list*          li2TriPtList;
    Xgl_usgn32                li2TriPtListLevel;  // only preserve level 1
    Xgl_boolean               li2TriPtListUsed;

    static Xgli_span_3d       span[SWP_MAX_SPAN];  // reuse for span list call
    static Xgli_span_list_3d  spanList;		   // reuse for span list call

    Xgli_swp_tri_info*        cached_ti;
    Xgl_usgn32                allocated_ti;

    Xgli_3d_clip_ctx          clip_ctx;

    //
    // Cache constants and buffers for processing wide lines
    //

    // static data used for round cap/join
    static float              qtrCircleTable[QTR_CIRCLE_SIZE];

    XglPrimData               wPd;      // cache for wide lines
    XglLevel*                 wLevel;   // the only level in wPd
    Xgl_pt_color_flag_f3d     wPtIn1[4];// original wide line vertices
    Xgl_pt_color_flag_f3d     wPtIn2[QTR_CIRCLE_SIZE+1]; // vertices of caps/joints or pat segments
    Xgl_pt_color_flag_f3d     wPtOut[3*(QTR_CIRCLE_SIZE+1)]; // 3 * max number of vertices in wPtIn's
    Xgli_point_list           wPlIn1;   // Point list used for initial wide line
    Xgli_point_list           wPlIn2;   // Point list used for caps/pat segments
    Xgli_point_list           wPlOut;   // Point list used after clipping
};


#include "SwpCtx3dDefInline.h"


#endif  /* _SWPCTX3DDEF_H */
