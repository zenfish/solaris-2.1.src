/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)Pex3dLi1Mpl.cc 1.6     92/10/23 SMI"


#include "xgli/utils.h"
#include "DpCtx3dPex.h" 
#include "xgli/PipeCtx3d.h"
#include "xgli/Context3d.h"
#include "xgli/PrimData.h"
#include "xgli/StrokeGroup3d.h"
#include "PexDbg.h"
//
// Device-pipelines Dependent LI1 Primitives -
//     Default functions in XglDpCtx3d
//     No need to overwrite if not implementing the primitives
//

int XglDpCtx3dPex::li1MultiPolyline(XglPrimData* pd)
{
	static char buffer[10000];
	static PEXColor pexcolor;

    PEX_TRACE("XglDpCtx3dPex::li1MultiPolyline");

    //
    // get handle for API info
    //
    Xgli_api_data*       api_data = pd->getApiData();
    Xgli_api_point_data* pt_data  = &api_data->point_data;
    //
    //  Check for homogeneous points - goto s/w
    //  TODO: can PEX handle homogeneous points?
    //
    if (pt_data->pt_type & XGL__HOM)
        return 0;

    const XglStrokeGroup3d* cur_stroke = ctx->getCurrentStroke();

    // Check if I can render with the current attrs
    // e.g. If dp can handle only line style solid then
    // return 0 (dp cannot do it)
    if (cur_stroke->getStyle() != XGL_LINE_SOLID) {
        return 0;
    }
    //  Handle the ctx changes pertinent to Mpline
    handleMplineChanges(cur_stroke);

    Xgl_usgn32		 num_pt_lists = pt_data->num_pt_lists;
    Xgl_pt_list*	 cur_pt_list  = pt_data->pt_lists;
    // TODO: error checking - verify API data? (or does DI do this?)
    // TODO: create a buffer like the phigs store that's dynamic for
    //	copying vertex data into. Check w/performance group to see if there's
    //  a good way to do this and init it with some decent size like 10K or so.

    switch (pt_data->pt_type) {  // TODO: assume all pt_types are the same?
				 // TODO: ignore normals, do flag & data
	case XGL_PT_F3D:
// TODO: move this to a function like xgli_pex_mpline_vanilla or something
            beginRendering();
pexcolor.indexed.index = 2;
PEXSetLineColor(display, renderer, PEXOCRender, PEXColorTypeIndexed, &pexcolor);
	    while (num_pt_lists--) { 
	    	PEXPolyline(display, renderer, PEXOCRenderSingle, 
		    (unsigned int) cur_pt_list->num_pts,
		    (PEXCoord *)cur_pt_list->pts.f3d);
		cur_pt_list++;
	    } 
	    PEX_FLUSH(display);
	    break;
	case XGL_PT_COLOR_F3D:
// TODO: check XGL_3D_CTX_LINE_COLOR_INTERP v. PEXSetPolylineInterpMethod
	    PEXListOfVertex 	vertex_list;
	    beginRendering();  // TODO: check color type, assume rgb for now
	    while (num_pt_lists--) { // TODO: preformatted OC
	  	vertex_list.count = cur_pt_list->num_pts;
		// PEXVertexRGB happens to be the same format 
		// as Xgl_pt_color_f3d
		vertex_list.vertices.rgb = 
		    (PEXVertexRGB *) cur_pt_list->pts.color_f3d;
	        PEXPolylineSetWithData(display, renderer, PEXOCRenderSingle,
		    (unsigned int) PEXGAColor, PEXColorTypeRGB, 1, &vertex_list);
		cur_pt_list++;
	    }
	    break;
	default:
	    PEX_TRACE("XglDpCtx3dPex::li1MultiPolyline - unimplemented pt type!");
	    return 0;
    }

    // Okay, let's try to print out the pointers/offsets that have
    // been passed to us.
    PEX_TRACE("li1MultiPolyline::primData");

    return 1;   // Was successful
}


void XglDpCtx3dPex::handleMplineChanges(const XglStrokeGroup3d* cur_stroke)
{
    PEX_TRACE("XglDpCtx3dPex::handleMplineChanges");

    Xgl_usgn32 change_bits;
    Xgl_color  color;
    float      width;

    // If there have been changes in the update table
    // then check individual groups 
    if (udTable.updateTableChanged()) {
        // If there are changes to the line group that I care about
        // Since I can render only line style SOLID, I don't care if
        // line pattern changed (line alt color mask could also be used)
        if ((change_bits = udTable.getLineGroup()) & ~XGLI_LINE_PATTERN_MASK) {
            if (change_bits & XGLI_LINE_WIDTH_SCALE_FACTOR_MASK) {
                width = cur_stroke->getWidthScaleFactor();
                PEX_TRACE("    Handled line width changed");
            }
            // check if line color has changed
            if (change_bits & XGLI_LINE_COLOR_MASK) {
                color = cur_stroke->getColor();
                PEX_TRACE("    Handled line color changed");
            }
            // Clear the lineGroup of the line color and line width changes
            // since I have already taken care of the changes
            udTable.clearLineGroup(XGLI_LINE_WIDTH_SCALE_FACTOR_MASK|XGLI_LINE_COLOR_MASK);
        }
    }
    // TODO: check for transform changes here
}

