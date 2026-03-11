
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DpDevMemRas.cc	1.14	92/10/23 SMI"

#include "xgli/DpDevMemRas.h"
#include "xgli/RasterMem.h"
#include "xgli/PixRectMem.h"


// Empty funciton: force virtual destruction and prevent static definition
XglDpDevMemRas::~XglDpDevMemRas() {}




//
// Default Device-dependent Operations
//    - overridable by device-pipelines
//    - defaults to no operation

void XglDpDevMemRas::setCmap(XglCmap*)
{
    // TODO: do we need to keep the index_to_hw[] = identity
    //       that we had in XGL 2.0 ???
        /*
         * the application is changing color maps for some reason
         * thus we must reset the index_to_hw array for the new
         * color map.
         */
//        initialize_index_to_hw(ras_inst);
//        ras_inst->state.cmap_offset = 0;
//        if (cmap_inst->x_cmap == NULL)
//            cmap_inst->offset = 0;
}


void XglDpDevMemRas::setImageBufferAddr(Xgl_usgn32*)
{
}

void XglDpDevMemRas::setZBufferAddr(Xgl_usgn32*)
{
}

void XglDpDevMemRas::setLineBytes(Xgl_usgn32)
{
}

XglPixRectMem*
XglDpDevMemRas::getImageBufferPixRect()
{
    return NULL;
}

XglPixRectMem*
XglDpDevMemRas::getZBufferPixRect() 
{
    return NULL;
}

XglPixRectMem*
XglDpDevMemRas::getAccumBufferPixRect()
{
    return NULL;
}


Xgl_accum_depth XglDpDevMemRas::getAccumBufferDepth()
{
    return XGL_ACCUM_DEPTH_2X;
}
