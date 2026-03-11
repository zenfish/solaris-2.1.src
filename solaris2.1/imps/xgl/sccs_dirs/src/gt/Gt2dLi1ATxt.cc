

// Copyright (c) 1992 by Sun Microsystems, Inc.

#pragma ident "@(#)Gt2dLi1ATxt.cc 1.5 92/10/23"

#include <xgli/PrimData.h>
#include <xgli/StrokeGroup.h>
#include <xgli/Context2d.h>

#include "DpMgrGt.h"
#include "DpDevGt.h"
#include "DpCtx2dGt.h" 
#include "DpCtxShareGt.h" 
#include "GtUtils.h" 
#include "GtCode.h" 

//
// Device-pipelines Dependent LI1 Primitives -
//     Default functions in XglDpCtx2d
//

int XglDpCtx2dGt::li1AnnotationText(void*, Xgl_pt_f2d*, Xgl_pt_f2d*)
{
    INTRACE("XglDpCtx2dGt::li1AnnotationText");

	Xgl_usgn32 chBits;
	XglContext2d *ctx2d = (XglContext2d *)(XglDpCtxShareGt::ctx);
    const XglStrokeGroup *curStroke = ctx2d->getCurrentStroke();

	chBits = udTable.getAnnotTextGroup();
    handleChanges (AtextGroup, chBits,
        curStroke, &XglDpCtxShareGt::handleATextChanges);
    udTable.clearAnnotTextGroup (chBits);

	chBits = udTable.getGeneralGroup();
    handleChanges (GeneralGroup, chBits,
        curStroke, &XglDpCtxShareGt::handleGeneralChanges);
    udTable.clearGeneralGroup (chBits);

    handleViewChanges ();

// TODO:

    OUTRACE("XglDpCtx3dGt::li1AnnotationText Done");
    return TRUE;
}

