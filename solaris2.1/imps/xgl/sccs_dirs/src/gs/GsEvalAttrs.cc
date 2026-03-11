/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)GsEvalAttrs.cc	1.5	92/10/23 SMI"	/* SOURCE	*/

//
//
// Filename:	GsEvalAttrs.cc
//
// Purpose:	This is a C++ source file that contains routines used
//		to handle context updates to all attribute groups.
//
//

#include "DpCtx2dGs.h"
#include "DpCtx3dGs.h"


//
//
// XglDpCtxGs::updateChangedAttrs
//
//	This function is called to update all necessary 2D attributes
//      which may have changed.
//
void
XglDpCtx2dGs::updateChangedAttrs(
    void              (XglDpCtx2dGs::*handleFnChanges)(), 
    Xgl_usgn32        mat)
{
    TRACE("XglDpCtx2dGs::updateChangedAttrs()");

    if (gpsiDevInfo->last_xgl_ctx != ctx) {
	TRACE("\t\t- XGL context switched");
	udTable.setAllGroupsAsChanged();    // Reset all udTable attributes.
	viewGrpItf->setComposite();         // Reset all view group attributes.
        gpsiDevInfo->last_xgl_ctx = (void*)ctx;
    }

    //
    // Determine if any of the ctx attribute have changed
    // udTable.updateTableChanged() is set to TRUE, ctx attrs changed.
    // 
    if (udTable.updateTableChanged())
        (this->*(handleFnChanges))();
 
    if (udTable.primChanged()) {
        //
        // Change status of cache->use_matrix if derived data concern 
        // or view matrix have changed.
        //
        if (viewGrpItf->changedComposite(viewConcern) || 
	    (cache->use_matrix != mat))
            cache->use_matrix = mat | XGLI_GS_VIEW_CHANGED;

        if (cache->use_matrix & XGLI_GS_VIEW_CHANGED)
            updateViewAttrs();
    }
}


//
//
// XglDpCtxGs::updateChangedAttrs3d
//
//	This function is called to update all necessary 3D attributes
//      which may have changed.
//
void
XglDpCtx3dGs::updateChangedAttrs3d(
    void              (XglDpCtx3dGs::*handleFnChanges)(), 
    Xgl_usgn32        mat)
{
    TRACE("XglDpCtx3dGs::updateChangedAttrs3d()");

    if (gpsiDevInfo->last_xgl_ctx != ctx) {
	TRACE("\t\t- XGL context switched");
	udTable.setAllGroupsAsChanged();    // Reset all udTable attributes.
	viewGrpItf->setComposite();         // Reset all view group attributes.
        gpsiDevInfo->last_xgl_ctx = (void*)ctx;
    }

    //
    // Determine if any of the ctx attribute have changed
    // udTable.updateTableChanged() is set to TRUE, ctx attrs changed.
    // 
    if (udTable.updateTableChanged())
        (this->*(handleFnChanges))();
 
    if (udTable.primChanged()) {
        //
        // Change status of cache->use_matrix if derived data concern 
        // or view matrix have changed.
        //
        if (viewGrpItf->changedComposite(viewConcern) || 
	    (cache->use_matrix != mat))
            cache->use_matrix = mat | XGLI_GS_VIEW_CHANGED;

        if (cache->use_matrix & XGLI_GS_VIEW_CHANGED)
            updateViewAttrs3d();
    }
}
