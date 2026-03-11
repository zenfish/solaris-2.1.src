/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)DpCtxPex.cc 1.6     92/10/23 SMI"

#include "xgli/RasterWin.h"
#include "xgli/Cmap.h"
#include "xgli/CmapDrawable.h"
#include "DpDevPex.h"
#include "DpCtxPex.h"
#include "xgli/Context.h"
#include "xgli/Context3d.h"
#include "PexDbg.h"

        static PEXViewEntry view_entry = {0,0,
                                {{0.0,0.0,0.0},{1.0,1.0,1.0}},
                                {{1.0,0.0,0.0,0.0},
                                 {0.0,1.0,0.0,0.0},
                                 {0.0,0.0,1.0,0.0},
                                 {0.0,0.0,0.0,1.0}},
                                {{0.00333,0.0,0.0,0.0},
                                 //{0.0,-0.00333,0.0,1.0},
                                 {0.0,0.00333,0.0,0.0},
                                 {0.0,0.0,1.0,0.0},
                                 {0.0,0.0,0.0,1.0}}};


XglDpCtxPex::XglDpCtxPex(XglContext* ctx, XglRasterWin* dev) 
{
    PEX_TRACE("XglDpCtxPex::XglDpCtxPex");

    Xgl_X_window win_desc;

    dev->getDescriptor(&win_desc);     

    // since we use them so often we may as well cache it
    display = (Display*)win_desc.X_display;     // pointer to X display
    window  = win_desc.X_window;                // X window or drawable from
    screen  = win_desc.X_screen;                // X screen number TODO: Do we need this?
    visual  = dev->getCmap()->getCmapDrawable()->getXVisual();  // X window visual

    pDrawBuf    = &(((XglDpDevPex*)dev->getDpDev())->drawBuf);
    pDisplayBuf = &(((XglDpDevPex*)dev->getDpDev())->displayBuf);
    baseCtx     = ctx;                  // cached Context, can be 2D or 3D
    device      = dev;                  // TODO: Do we need to cache this?

// create PC shadow??
    initPEXResources();
    rdrState	= PEXIdle;


}


XglDpCtxPex::~XglDpCtxPex()
{
    PEX_TRACE("XglDpCtxPex::~XglDpCtxPex");
    // TODO: free some PEX resources?
}

XglDpCtxPex::initPEXResources()
{

    PEXRendererAttributes	rdr_attr;
    unsigned long               rdr_attr_mask;
    PEXPCAttributes		pc_attr;
    unsigned long		pc_attr_mask[3];

    PEX_TRACE("XglDpCtxPex::InitPEXResources");
	// TODO: init this info from the raster itself
        rdr_attr.view_table = PEXCreateLookupTable(display, window, PEXLUTView);
        pc_attr.view_index = 1;
        pc_attr_mask[0] = 0x0;
        pc_attr_mask[1] = (1L<<(PEXPCViewIndex-32));
        pc_attr_mask[2] = 0x0;
    rdr_attr.pipeline_context = 
	PEXCreatePipelineContext(display, pc_attr_mask, &pc_attr);

    // TODO: probably should only have 1 PC, (per visual maybe) which 
    //	     corresponds to XGL default context...
    // TODO: check for error here; free PC in destructor
    // TODO: find XGL ctx defaults and shove into PC here
    // TODO: this belongs in DpDevPex, also deal with resizes

    rdr_attr_mask = PEXRAPipelineContext | PEXRAViewTable;
    renderer = PEXCreateRenderer(display, window, rdr_attr_mask, &rdr_attr);

PEXSetTableEntries(display, rdr_attr.view_table, 1, 1, PEXLUTView, &view_entry);


    return 1; 		// for now, deal with errors later
}


// this routine checks the renderer state and makes sure it's active 
// for rendering
int
XglDpCtxPex::beginRendering()
{
    PEX_TRACE("XglDpCtxPex::beginRendering");
    if (rdrState != PEXRendering) {
	PEXBeginRendering(display, window, renderer);
	rdrState = PEXRendering;
    } 		// TODO: think about saving picking state, if any

    return 1; 		// TODO: deal with errors later
}
