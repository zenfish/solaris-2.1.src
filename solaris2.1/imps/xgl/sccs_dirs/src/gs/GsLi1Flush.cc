/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)GsLi1Flush.cc	1.6	92/10/23 SMI"	/* SOURCE	*/

//
// Filename: GsLi1Flush.cc
//

//
// Routines to perform xgl_context_post() for the GS.
//

#include "DpCtx2dGs.h"
#include "DpCtx3dGs.h"


#define XGLI_GS_GPSI_SHARED_LI1_FLUSH(gpsiDevInfo, sync)	\
    if (sync)							\
        xgli_gs_gpsi_post_buf(gpsiDevInfo, FREE_BLOCKS);



int XglDpCtx2dGs::li1Flush(Xgl_usgn32  sync) 
{
    TRACE("XglDpCtx2dGs::li1Flush()");

    // 
    // Determine if any of the ctx attribute have changed
    // udTable.updateTableChanged() is set to TRUE, ctx attrs changed.
    //
    // This could be part of above macro.
    // 
    if (udTable.updateTableChanged())
	handleGeneralAttrChanges();

    XGLI_GS_GPSI_SHARED_LI1_FLUSH(gpsiDevInfo, sync);

    return 1; // success
}


int XglDpCtx3dGs::li1Flush(Xgl_usgn32  sync) 
{
    TRACE("XglDpCtx3dGs::li1Flush()");

    // 
    // Determine if any of the ctx attribute have changed
    // udTable.updateTableChanged() is set to TRUE, ctx attrs changed.
    //
    // This could be part of above macro.
    // 
    if (udTable.updateTableChanged())
	handleGeneralAttrChanges();

    XGLI_GS_GPSI_SHARED_LI1_FLUSH(gpsiDevInfo, sync);

    return 1; // success
}
