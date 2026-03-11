/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DPCTXGS_H
#define _XGLI_DPCTXGS_H

#pragma ident	"@(#)DpCtxGs.h	1.16	92/10/23 SMI"	/* SOURCE	*/

//
// Gs Filename:    DpCtxGs.h
//
// Purpose:     This C++ header file contains the class description
//              for XglDpCtxGs.  This class is used as a base class
//		for the XglDpCtx2dGs and XglDpCtx3dGs classes.  All
//		data structures and routines common to 2d and 3d DpCtx's
//		are in this class.
//

#include "xgli/Context.h"
#include "xgli/RasterWin.h"

#ifdef _SOLARIS1
#include <pixrect/gp1cmds.h>
#else
#include <sys/gp1cmds.h>
#endif

#include "GsBuff.h"
#include "GsInfo.h"

class XglDpDevGs;
class XglDrawable;
class XglRefDpCtx;
class XglSysState;


class XglDpCtxGs {

    friend XglDpDevGs;

protected:
    //
    // Constructor -- only accessed by XglDpCtxGs[2|3]d constructor
    //
    XglDpCtxGs(XglContext*, XglRasterWin*, Cg12_info*, Gpsi_dev_info*, 
	       Gpsi_ctx_cache*);

    //
    // Destructor
    //
    virtual ~XglDpCtxGs();

protected:
    //
    //    Raster Operations          Used by 2d or 3d contexts.
    //
    // ********** LI1 ********** //
    //
    int sharedLi1GetPixel(Xgl_pt_i2d*, Xgl_color*, Xgl_boolean*);
    int sharedLi1SetPixel(Xgl_pt_i2d*, Xgl_color*);
    int sharedLi1CopyBuffer(Xgl_bounds_i2d*, Xgl_pt_i2d*);
    int sharedLi1Flush(Xgl_usgn32);


    //
    // Utilities used by primatives
    //
    // Update specific attribute changes.
    //
    void updateMarkerAttrs(Xgl_usgn32, XglUpdateTable&);
    void updateStrokeAttrs(Xgl_usgn32, const XglStrokeGroup*, XglUpdateTable&);
    void updateSurfFaceAttrs(Xgl_usgn32, XglUpdateTable&,
                             const Xgli_surf_face_attr*);
    void updateSurfGeneralAttrs(Xgl_usgn32, XglUpdateTable&);
    void updateRasterAttrs(Xgl_usgn32, XglUpdateTable&);
    void updateGeneralAttrs(Xgl_usgn32, XglUpdateTable&);
    void updateEdgeAttrs(Xgl_usgn32, XglUpdateTable&);

    //
    // Shared data used by 2d or 3d sub-classes
    //
    Gpsi_dev_info*      gpsiDevInfo;
    Gpsi_ctx_cache*     cache;
    Cg12_info*	        fbInfo;
    XglRasterWin*       ras;
    XglSysState*        sysSt; // Pointer to system state (for error handling)

private:
    //
    // Private data not used by 2d or 3d sub-classes
    //
    XglContext*		gs_ctx;		// XglContext object (2d or 3d)
};


//
// Info in this structure gets filled as needed before calling a polygon 
// renderer. Filling this structure reduces function call arguments, 
// hopefully increasing function call performance.
//
struct Xgli_gs_pgon_info {
    //
    // 2D and 3D
    //
    Gpsi_dev_info*       gpsiDevInfo;    // Ptr to gpsi raster info
    Gpsi_ctx_cache*      cache;          // Ptr to cached info
    XglContext*          ctx;            // Current context is use 2D or 3D
    Shmem_t              gp_cmd;         // Gpsi polygon command

    Xgli_api_point_data* point_data;     // Ptr to point data
    Xgl_usgn32           num_pt_lists;   // Number of polygons in list
    Xgl_pt_list*         pl;             // Ptr to point list
    Xgl_usgn32           pt_size;        // Step size for geometry

    //
    // 3D only
    //
    Xgl_usgn32           use_flags;      // Facet flag info
    Xgl_facet_list*      fl;             // Ptr to facet list
    Xgl_usgn32           facet_size;     // Step size for facet info
    Xgl_pt_f3d*          facet_norm;     // Ptr to facet normal
};

#endif  /* _XGLI_DPCTXGS_H */
