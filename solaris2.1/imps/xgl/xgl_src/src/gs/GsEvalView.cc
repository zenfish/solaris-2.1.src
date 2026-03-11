/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)GsEvalView.cc	1.19	92/10/23 SMI"	/* SOURCE	*/

//
// Filename:	GsEvalView3d.cc
//
// Purpose:	This is a C++ source file that contains routines used
//		to handle context updates to the View attribute group.
//
#include "xgli/Drawable.h"
#include "xgli/Transform.h"
#include "xgli/Light.h"
#include "xgli/Context3d.h"
#include "DpCtx2dGs.h"
#include "DpCtx3dGs.h"
#include "GsMac.h"


//
// TRUE if changing to MC_TO_CC coordinates.
//
#define XGLI_GS_MC_TO_CC_VIEW_CHANGED_COORD(cache)			      \
    (cache->use_matrix == (XGLI_GS_USE_VIEW_MC_TO_CC | XGLI_GS_VIEW_CHANGED))


//
// TRUE if derived data has changed for MC_TO_CC.
//
#define XGLI_GS_MC_TO_CC_VIEW_CHANGED_DATA_2D(cache, viewGrpItf, concernBits) \
    (viewGrpItf->changedMcToCc() && (concernBits & XGLI_VIEW_A_MC_TO_CC) &&   \
     (cache->use_matrix & XGLI_GS_USE_VIEW_MC_TO_CC))

#define XGLI_GS_MC_TO_CC_VIEW_CHANGED_DATA_3D(cache, viewGrpItf) 	      \
    (viewGrpItf->changedMcToCc() && 					      \
     (cache->use_matrix & XGLI_GS_USE_VIEW_MC_TO_CC))



//
// TRUE if changing to DC_TO_CC coordinates.
//
#define XGLI_GS_DC_TO_CC_VIEW_CHANGED_COORD(cache)			      \
    (cache->use_matrix == (XGLI_GS_USE_VIEW_DC_TO_CC | XGLI_GS_VIEW_CHANGED))


//
// TRUE if derived data has changed for DC_TO_CC.
//
#define XGLI_GS_DC_TO_CC_VIEW_CHANGED_DATA_2D(cache, viewGrpItf, concernBits) \
    (viewGrpItf->changedDcToCc() && (concernBits & XGLI_VIEW_A_DC_TO_CC) &&   \
     (cache->use_matrix & XGLI_GS_USE_VIEW_DC_TO_CC))

#define XGLI_GS_DC_TO_CC_VIEW_CHANGED_DATA_3D(cache, viewGrpItf) 	      \
    (viewGrpItf->changedDcToCc() && 					      \
     (cache->use_matrix & XGLI_GS_USE_VIEW_DC_TO_CC))



void
updateViewMatrix3d(
    Gpsi_dev_info*     gpsiDevInfo,
    Xgli_matrix_f4x4*  mat)
{
    // 
    // Convert the current XGL mc-to-cc transform for GS.
    // Since XGL's transform maps Z to -1..1 and the GS is clipping 
    // all Z's less than 0, concatenate it with a normalizing 
    // transform:
    // 
    // [ MC to CC transform ] . [ 1.0 0.0 0.0 0.0 ] = [ Send result   ]
    // [                    ]   [ 0.0 1.0 0.0 0.0 ]   [ matrix to GS. ]
    // [                    ]   [ 0.0 0.0 0.5 0.0 ]   [               ]
    // [                    ]   [ 0.0 0.0 0.5 1.0 ]   [               ]
    // 
    // This would make Z = -1 map to Z = 0 and leave Z = 1 alone.
    // 

    (*mat)[0][2] = (*mat)[0][2] * 0.5 + (*mat)[0][3] * 0.5;
    (*mat)[1][2] = (*mat)[1][2] * 0.5 + (*mat)[1][3] * 0.5;
    (*mat)[2][2] = (*mat)[2][2] * 0.5 + (*mat)[2][3] * 0.5;
    (*mat)[3][2] = (*mat)[3][2] * 0.5 + (*mat)[3][3] * 0.5;

    //
    // Write the transform matrix to the GS.
    //
    XGLI_GS_GPSI_PUT_MAT_3D(gpsiDevInfo, 0, (*mat));
}


//
// XglDpCtx3d::updateViewAttrs3d
//
//	This function is called whenever the changedComposite function
//	indicates that a derived data attribute in which we are
//	interested has changed.
//
// NOTE: the changedComposite function *must* have been called prior to
// calling this function.  Also, the concern bits passed to this
// function must be the same (or a subset) of the bits passed to
// changedComposite.
//

//
// Notes on detecting changes:
//
//     If the concern object was changed dynamically after construction, 
//     this next test would have to detect the change (where
//     XGLI_VIEW_A_MC_TO_CC is the dynamically changed attribute):
//         if (viewGrpItf->changedMcToCc() && 
//             (concern.a & XGLI_VIEW_A_MC_TO_CC)) {
//         }
//     Otherwise, if no changes to the concern object after construction use: 
//     if (viewGrpItf->changedMcToCc()) {
//     }
//

void
XglDpCtx3dGs::updateViewAttrs3d(void)
{
    TRACE("XglDpCtx3dGs::updateViewAttrs3d()");

    Xgli_matrix_f4x4 *mat;
    int update_view_matrix = FALSE;

    if (XGLI_GS_MC_TO_CC_VIEW_CHANGED_COORD(cache) ||
        XGLI_GS_MC_TO_CC_VIEW_CHANGED_DATA_3D(cache, viewGrpItf)) {

        TRACE("\t\t- MC_TO_CC view matrix changed.");
	cache->use_matrix = XGLI_GS_USE_VIEW_MC_TO_CC;
	mat = (Xgli_matrix_f4x4*)viewGrpItf->getMcToCc()->getMatrix();
        update_view_matrix = TRUE;

    //
    // Update DC_TO_CC if changed.
    //
    } else if (XGLI_GS_DC_TO_CC_VIEW_CHANGED_COORD(cache) ||
               XGLI_GS_DC_TO_CC_VIEW_CHANGED_DATA_3D(cache, viewGrpItf)) {

        TRACE("\t\t- DC_TO_CC view matrix changed.");
	cache->use_matrix = XGLI_GS_USE_VIEW_DC_TO_CC;
	mat = (Xgli_matrix_f4x4*)viewGrpItf->getDcToCc()->getMatrix();
        update_view_matrix = TRUE;
    }

    if (update_view_matrix) {
        updateViewMatrix3d(gpsiDevInfo, mat);
	gpsiDevInfo->flags |= THREE_D_CTX;
    }


    if (viewGrpItf->changedCcToDc()) {
        TRACE("\t\t- Viewport changed.");

        //
        // Update the viewport.
        //
	mat = (Xgli_matrix_f4x4*)viewGrpItf->getCcToDc()->getMatrix();

        // 
        // Modify Z so that Z = 0 -> -1, and z = 1 is left alone.  
        // X, Y, and W should also be preserved.
        // 
        //    [ 1.0 0.0 0.0 0.0 ] . [ CC to DC transform ] = [ Send scales ]
        //    [ 0.0 1.0 0.0 0.0 ]   [                    ]   [ and offsets ]
        //    [ 0.0 0.0 2.0 0.0 ]   [                    ]   [ to GS.      ]
        //    [ 0.0 0.0 -1. 1.0 ]   [                    ]   [             ]
        // 

        (*mat)[3][2] = (*mat)[3][2] - (*mat)[2][2];
        (*mat)[2][2] *= 2.0;

        //
        //  cc-to-dc is sparse - we only have to look at scale and offset.
        //
        XglDrawable *drawable = gpsiDevInfo->drawable;

        gpsiDevInfo->xscale  = (*mat)[0][0];
        gpsiDevInfo->yscale  = (*mat)[1][1];
        gpsiDevInfo->zscale  = (*mat)[2][2];
        gpsiDevInfo->xoffset = (*mat)[3][0] + drawable->getWindowX();
        gpsiDevInfo->yoffset = (*mat)[3][1] + drawable->getWindowY();
        gpsiDevInfo->zoffset = (*mat)[3][2];
        gpsiDevInfo->flags |= INIT_VIEWPORT;
    }

    if (viewGrpItf->changedEyeMc()) {
        TRACE("\t\t- Eye changed.");

	const Xgl_pt_d3d& eye_double = viewGrpItf->getEyeMc();
	Xgl_pt_f3d eye;

	//
	// Convert to float
	//
	eye.x = eye_double.x;
	eye.y = eye_double.y;
	eye.z = eye_double.z;

        XGLI_GS_GPSI_MAKE_ROOM(gpsiDevInfo, sizeof(Shmem_t) + 3*sizeof(float));
 
        if (viewGrpItf->getParallelProj()) {
 
            Xgl_pt_f3d   vec;
 
            vec.x = -eye.x;
            vec.y = -eye.y;
            vec.z = -eye.z;
 
            *gpsiDevInfo->current_ptr++ = GP2_SET_EYE | GP2_EYE_DIRECTIONAL;
            XGLI_GS_GPSI_PUT_3F(gpsiDevInfo->current_ptr, (&vec));
        } else {
            *gpsiDevInfo->current_ptr++ = GP2_SET_EYE | GP2_EYE_POSITIONAL;
            XGLI_GS_GPSI_PUT_3F(gpsiDevInfo->current_ptr, (&eye.x));
        }
    }      

    if (viewGrpItf->changedLightsMc())
	updateLightAttrs3d();

} // End of updateViewAttrs3d


void
XglDpCtx2dGs::updateViewAttrs()
{
    TRACE("XglDpCtx2dGs::updateViewAttrs()");

    Xgli_matrix_f3x3* mat;
    int update_view_matrix = FALSE;

    if (XGLI_GS_MC_TO_CC_VIEW_CHANGED_COORD(cache) || 
	XGLI_GS_MC_TO_CC_VIEW_CHANGED_DATA_2D(cache, viewGrpItf, 
					      viewConcernBits)) {

        TRACE("\t\t- MC_TO_CC view matrix changed.");
	cache->use_matrix = XGLI_GS_USE_VIEW_MC_TO_CC;
	mat = (Xgli_matrix_f3x3*)viewGrpItf->getMcToCc()->getMatrix();
        update_view_matrix = TRUE;

    //
    // Update DC_TO_CC if changed.
    //
    } else if(XGLI_GS_DC_TO_CC_VIEW_CHANGED_COORD(cache) ||
	      XGLI_GS_DC_TO_CC_VIEW_CHANGED_DATA_2D(cache, viewGrpItf, 
						    viewConcernBits)) {

        TRACE("\t\t- DC_TO_CC view matrix changed.");
	cache->use_matrix = XGLI_GS_USE_VIEW_DC_TO_CC;
	mat = (Xgli_matrix_f3x3*)viewGrpItf->getDcToCc()->getMatrix();
        update_view_matrix = TRUE;
    }

    //
    // Write the transform matrix to the GS.
    //
    if (update_view_matrix) {
        XGLI_GS_GPSI_PUT_MAT_2D(gpsiDevInfo, 0, (*mat));
	gpsiDevInfo->flags &= ~THREE_D_CTX; // 2D context
    }


    if (viewGrpItf->changedCcToDc() && 
	(viewConcernBits & XGLI_VIEW_A_CC_TO_DC)) {
        TRACE("\t\t- Viewport changed.");

        //
        // Update the viewport.
        //
	mat = (Xgli_matrix_f3x3*)viewGrpItf->getCcToDc()->getMatrix();

        //
        //  cc-to-dc is sparse - we only have to look at scale and offset.
        //
        XglDrawable *drawable = gpsiDevInfo->drawable;

        gpsiDevInfo->xscale  = (*mat)[0][0];
        gpsiDevInfo->yscale  = (*mat)[1][1];
        gpsiDevInfo->xoffset = (*mat)[2][0] + drawable->getWindowX();
        gpsiDevInfo->yoffset = (*mat)[2][1] + drawable->getWindowY();
        gpsiDevInfo->flags |= INIT_VIEWPORT;
    }
} // End of updateViewAttrs
