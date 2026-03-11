/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)ConicData3d.cc 1.6 92/10/23 SMI"   /* SOURCE   */

/*
 *  Internal 3D conic-list class definitions
 */

#include <stdio.h>
#include <stdlib.h>
#include "xgl/xgl.h"
#include "xgli/ConicData3d.h"


void XglConicList3d::print()
{
#ifdef XGL_DBG
/*
    centerPtr.print("      Center");
    if (edgeFlagPtr.getStepSize())
        edgeFlagPtr.print("      Edge Flag");
    if (radiusPtr.getStepSize())
        radiusPtr.print("      Radius");
    if (rotAnglePtr.getStepSize())
        rotAnglePtr.print("      Rot Angle");
    if (startAnglePtr.getStepSize())
        startAnglePtr.print("      Start Angle");
    if (stopAnglePtr.getStepSize())
        stopAnglePtr.print("      Stop Angle");
    if (majorAxisPtr.getStepSize())
        majorAxisPtr.print("      Major Axis");
    if (minorAxisPtr.getStepSize())
        minorAxisPtr.print("      Minor Axis");
    if (dirVector1Ptr.getStepSize())
        dirVector1Ptr.print("      Dir Vector1");
    if (dirVector2Ptr.getStepSize())
        dirVector2Ptr.print("      Dir Vector2");
    if (dirFlagPtr.getStepSize())
        dirFlagPtr.print("      Dir Flag");
    if (normFlagPtr.getStepSize()) 
        normFlagPtr.print("      Norm Flag");
    fprintf(xgli_err, "\n");
*/
#endif
}


void XglConicList3d::initXglConicList3d(Xgl_usgn32 ctype, void* conics)
{
    conicType = ctype;
    if (ctype == XGLI_CONIC_CIRCLE) {
	Xgl_circle_list* circles = (Xgl_circle_list *)conics;

	numConics = circles->num_circles;
	conicDataType = circles->type;
        bbox = circles->bbox;

        if (conicDataType == XGL_MULTICIRCLE_F3D) {
       	    centerPtr.base_ptr = centerPtr.current_ptr =
    		(void *)&(circles->circles.f3d->center);
    	    centerPtr.step_size = sizeof(Xgl_circle_f3d);

    	    edgeFlagPtr.base_ptr = edgeFlagPtr.current_ptr =
    		(void *)&(circles->circles.f3d->center.flag);
    	    edgeFlagPtr.step_size = sizeof(Xgl_circle_f3d);

    	    radiusPtr.base_ptr = radiusPtr.current_ptr =
    		(void *)&(circles->circles.f3d->radius);
    	    radiusPtr.step_size = sizeof(Xgl_circle_f3d);

            dirVector1Ptr.base_ptr = dirVector1Ptr.current_ptr =
                (void *)&(circles->circles.f3d->dir[0]);
            dirVector1Ptr.step_size = sizeof(Xgl_circle_f3d); 

            dirVector2Ptr.base_ptr = dirVector2Ptr.current_ptr =
                (void *)&(circles->circles.f3d->dir[1]); 
            dirVector2Ptr.step_size = sizeof(Xgl_circle_f3d); 

            normVectorPtr.base_ptr = normVectorPtr.current_ptr =
                (void *)&(circles->circles.f3d->dir[2]); 
            normVectorPtr.step_size = sizeof(Xgl_circle_f3d); 

            dirFlagPtr.base_ptr = dirFlagPtr.current_ptr =
                (void *)&(circles->circles.f3d->dir_normalized);    
            dirFlagPtr.step_size = sizeof(Xgl_circle_f3d);

            normFlagPtr.base_ptr = normFlagPtr.current_ptr =
                (void *)&(circles->circles.f3d->dir_normal);
            normFlagPtr.step_size = sizeof(Xgl_circle_f3d);
        }
        else if (conicDataType == XGL_MULTICIRCLE_AF3D) {
            centerPtr.base_ptr = centerPtr.current_ptr =
                (void *)&(circles->circles.af3d->center);
            centerPtr.step_size = sizeof(Xgl_circle_af3d);
 
            edgeFlagPtr.base_ptr = edgeFlagPtr.current_ptr =
                (void *)&(circles->circles.af3d->center.flag);
            edgeFlagPtr.step_size = sizeof(Xgl_circle_af3d);
 
            radiusPtr.base_ptr = radiusPtr.current_ptr =
                (void *)&(circles->circles.af3d->radius);
            radiusPtr.step_size = sizeof(Xgl_circle_af3d);
        }
        else if (conicDataType == XGL_MULTICIRCLE_D3D) {
            centerPtr.base_ptr = centerPtr.current_ptr =
                (void *)&(circles->circles.d3d->center);
            centerPtr.step_size = sizeof(Xgl_circle_d3d);
 
            edgeFlagPtr.base_ptr = edgeFlagPtr.current_ptr =
                (void *)&(circles->circles.d3d->center.flag);
            edgeFlagPtr.step_size = sizeof(Xgl_circle_d3d);

            radiusPtr.base_ptr = radiusPtr.current_ptr =
                (void *)&(circles->circles.d3d->radius);
            radiusPtr.step_size = sizeof(Xgl_circle_d3d);

            dirVector1Ptr.base_ptr = dirVector1Ptr.current_ptr =
                (void *)&(circles->circles.d3d->dir[0]);
            dirVector1Ptr.step_size = sizeof(Xgl_circle_d3d);

            dirVector2Ptr.base_ptr = dirVector2Ptr.current_ptr =
                (void *)&(circles->circles.d3d->dir[1]);
            dirVector2Ptr.step_size = sizeof(Xgl_circle_d3d);

            normVectorPtr.base_ptr = normVectorPtr.current_ptr =
                (void *)&(circles->circles.d3d->dir[2]);
            normVectorPtr.step_size = sizeof(Xgl_circle_d3d);

            dirFlagPtr.base_ptr = dirFlagPtr.current_ptr =
                (void *)&(circles->circles.d3d->dir_normalized);
            dirFlagPtr.step_size = sizeof(Xgl_circle_d3d);

            normFlagPtr.base_ptr = normFlagPtr.current_ptr =
                (void *)&(circles->circles.d3d->dir_normal);
            normFlagPtr.step_size = sizeof(Xgl_circle_d3d);
        }
        else {  // Data type is XGL_MULTICIRCLE_AD3D
            centerPtr.base_ptr = centerPtr.current_ptr =
                (void *)&(circles->circles.ad3d->center);
            centerPtr.step_size = sizeof(Xgl_circle_ad3d);

            edgeFlagPtr.base_ptr = edgeFlagPtr.current_ptr =
                (void *)&(circles->circles.ad3d->center.flag);
            edgeFlagPtr.step_size = sizeof(Xgl_circle_ad3d);

            radiusPtr.base_ptr = radiusPtr.current_ptr =
                (void *)&(circles->circles.ad3d->radius);
            radiusPtr.step_size = sizeof(Xgl_circle_ad3d);
        }
    }
    else if (ctype == XGLI_CONIC_ARC) {
	Xgl_arc_list* arcs = (Xgl_arc_list *)conics;

	numConics = arcs->num_arcs;
	conicDataType = arcs->type;
        bbox = arcs->bbox;

        if (conicDataType == XGL_MULTIARC_F3D) {
            centerPtr.base_ptr = centerPtr.current_ptr =
                (void *)&(arcs->arcs.f3d->center);
            centerPtr.step_size = sizeof(Xgl_arc_f3d);

            edgeFlagPtr.base_ptr = edgeFlagPtr.current_ptr =
                (void *)&(arcs->arcs.f3d->center.flag);
            edgeFlagPtr.step_size = sizeof(Xgl_arc_f3d);

            radiusPtr.base_ptr = radiusPtr.current_ptr =
                (void *)&(arcs->arcs.f3d->radius);
            radiusPtr.step_size = sizeof(Xgl_arc_f3d);

            startAnglePtr.base_ptr = startAnglePtr.current_ptr =
                (void *)&(arcs->arcs.f3d->start_angle);
            startAnglePtr.step_size = sizeof(Xgl_arc_f3d);

            stopAnglePtr.base_ptr = stopAnglePtr.current_ptr =
                (void *)&(arcs->arcs.f3d->stop_angle); 
            stopAnglePtr.step_size = sizeof(Xgl_arc_f3d);

            dirVector1Ptr.base_ptr = dirVector1Ptr.current_ptr =
                (void *)&(arcs->arcs.f3d->dir[0]);
            dirVector1Ptr.step_size = sizeof(Xgl_arc_f3d);

            dirVector2Ptr.base_ptr = dirVector2Ptr.current_ptr =
                (void *)&(arcs->arcs.f3d->dir[1]);
            dirVector2Ptr.step_size = sizeof(Xgl_arc_f3d);

            normVectorPtr.base_ptr = normVectorPtr.current_ptr =
                (void *)&(arcs->arcs.f3d->dir[2]);
            normVectorPtr.step_size = sizeof(Xgl_arc_f3d);

            dirFlagPtr.base_ptr = dirFlagPtr.current_ptr =
                (void *)&(arcs->arcs.f3d->dir_normalized);
            dirFlagPtr.step_size = sizeof(Xgl_arc_f3d);

            normFlagPtr.base_ptr = normFlagPtr.current_ptr =
                (void *)&(arcs->arcs.f3d->dir_normal);
            normFlagPtr.step_size = sizeof(Xgl_arc_f3d);
        }
        else if (conicDataType == XGL_MULTIARC_AF3D) {
            centerPtr.base_ptr = centerPtr.current_ptr =
                (void *)&(arcs->arcs.af3d->center);
            centerPtr.step_size = sizeof(Xgl_arc_af3d);

            edgeFlagPtr.base_ptr = edgeFlagPtr.current_ptr =
                (void *)&(arcs->arcs.af3d->center.flag);
            edgeFlagPtr.step_size = sizeof(Xgl_arc_af3d);

            radiusPtr.base_ptr = radiusPtr.current_ptr =
                (void *)&(arcs->arcs.af3d->radius);
            radiusPtr.step_size = sizeof(Xgl_arc_af3d);

            startAnglePtr.base_ptr = startAnglePtr.current_ptr =
                (void *)&(arcs->arcs.af3d->start_angle);
            startAnglePtr.step_size = sizeof(Xgl_arc_af3d);

            stopAnglePtr.base_ptr = stopAnglePtr.current_ptr =
                (void *)&(arcs->arcs.af3d->stop_angle);
            stopAnglePtr.step_size = sizeof(Xgl_arc_af3d);
        }
        else if (conicDataType == XGL_MULTIARC_D3D) {
            centerPtr.base_ptr = centerPtr.current_ptr =
                (void *)&(arcs->arcs.d3d->center);
            centerPtr.step_size = sizeof(Xgl_arc_d3d);
 
            edgeFlagPtr.base_ptr = edgeFlagPtr.current_ptr =
                (void *)&(arcs->arcs.d3d->center.flag);
            edgeFlagPtr.step_size = sizeof(Xgl_arc_d3d);
 
            radiusPtr.base_ptr = radiusPtr.current_ptr =
                (void *)&(arcs->arcs.d3d->radius);
            radiusPtr.step_size = sizeof(Xgl_arc_d3d);
 
            startAnglePtr.base_ptr = startAnglePtr.current_ptr =
                (void *)&(arcs->arcs.d3d->start_angle);
            startAnglePtr.step_size = sizeof(Xgl_arc_d3d);
 
            stopAnglePtr.base_ptr = stopAnglePtr.current_ptr =
                (void *)&(arcs->arcs.d3d->stop_angle);
            stopAnglePtr.step_size = sizeof(Xgl_arc_d3d);
 
            dirVector1Ptr.base_ptr = dirVector1Ptr.current_ptr =
                (void *)&(arcs->arcs.d3d->dir[0]);
            dirVector1Ptr.step_size = sizeof(Xgl_arc_d3d);
 
            dirVector2Ptr.base_ptr = dirVector2Ptr.current_ptr =
                (void *)&(arcs->arcs.d3d->dir[1]);
            dirVector2Ptr.step_size = sizeof(Xgl_arc_d3d);
 
            normVectorPtr.base_ptr = normVectorPtr.current_ptr =
                (void *)&(arcs->arcs.d3d->dir[2]);
            normVectorPtr.step_size = sizeof(Xgl_arc_d3d);
 
            dirFlagPtr.base_ptr = dirFlagPtr.current_ptr =
                (void *)&(arcs->arcs.d3d->dir_normalized);
            dirFlagPtr.step_size = sizeof(Xgl_arc_d3d);

            normFlagPtr.base_ptr = normFlagPtr.current_ptr =
                (void *)&(arcs->arcs.d3d->dir_normal);
            normFlagPtr.step_size = sizeof(Xgl_arc_d3d);
        }
        else {  // Data type is XGL_MULTIARC_AD3D
            centerPtr.base_ptr = centerPtr.current_ptr =
                (void *)&(arcs->arcs.ad3d->center);
            centerPtr.step_size = sizeof(Xgl_arc_ad3d);

            edgeFlagPtr.base_ptr = edgeFlagPtr.current_ptr =
                (void *)&(arcs->arcs.ad3d->center.flag);
            edgeFlagPtr.step_size = sizeof(Xgl_arc_ad3d);

            radiusPtr.base_ptr = radiusPtr.current_ptr =
                (void *)&(arcs->arcs.ad3d->radius);
            radiusPtr.step_size = sizeof(Xgl_arc_ad3d);

            startAnglePtr.base_ptr = startAnglePtr.current_ptr =
                (void *)&(arcs->arcs.ad3d->start_angle);
            startAnglePtr.step_size = sizeof(Xgl_arc_ad3d);

            stopAnglePtr.base_ptr = stopAnglePtr.current_ptr =
                (void *)&(arcs->arcs.ad3d->stop_angle);
            stopAnglePtr.step_size = sizeof(Xgl_arc_ad3d);
        }
    }
    else {  // Conic type is XGLI_CONIC_ELLIPTICAL_ARC
        Xgl_ell_list* ells = (Xgl_ell_list *)conics;

        numConics = ells->num_ells;
        conicDataType = ells->type;
        bbox = ells->bbox;

        if (conicDataType == XGL_MULTIELLARC_F3D) {
            centerPtr.base_ptr = centerPtr.current_ptr =
                (void *)&(ells->ells.f3d->center);
            centerPtr.step_size = sizeof(Xgl_ell_f3d);

            edgeFlagPtr.base_ptr = edgeFlagPtr.current_ptr =
                (void *)&(ells->ells.f3d->center.flag);
            edgeFlagPtr.step_size = sizeof(Xgl_ell_f3d);

            rotAnglePtr.base_ptr = rotAnglePtr.current_ptr =
                (void *)&(ells->ells.f3d->rot_angle);
            rotAnglePtr.step_size = sizeof(Xgl_ell_f3d);

            startAnglePtr.base_ptr = startAnglePtr.current_ptr =
                (void *)&(ells->ells.f3d->start_angle);
            startAnglePtr.step_size = sizeof(Xgl_ell_f3d);
 
            stopAnglePtr.base_ptr = stopAnglePtr.current_ptr =
                (void *)&(ells->ells.f3d->stop_angle);
            stopAnglePtr.step_size = sizeof(Xgl_ell_f3d);

            majorAxisPtr.base_ptr = majorAxisPtr.current_ptr =
                (void *)&(ells->ells.f3d->major_axis);
            majorAxisPtr.step_size = sizeof(Xgl_ell_f3d);

            minorAxisPtr.base_ptr = minorAxisPtr.current_ptr = 
                (void *)&(ells->ells.f3d->minor_axis); 
            minorAxisPtr.step_size = sizeof(Xgl_ell_f3d);
 
            dirVector1Ptr.base_ptr = dirVector1Ptr.current_ptr =
                (void *)&(ells->ells.f3d->dir[0]);
            dirVector1Ptr.step_size = sizeof(Xgl_ell_f3d);
 
            dirVector2Ptr.base_ptr = dirVector2Ptr.current_ptr =
                (void *)&(ells->ells.f3d->dir[1]);
            dirVector2Ptr.step_size = sizeof(Xgl_ell_f3d);
 
            normVectorPtr.base_ptr = normVectorPtr.current_ptr =
                (void *)&(ells->ells.f3d->dir[2]);
            normVectorPtr.step_size = sizeof(Xgl_ell_f3d);
 
            dirFlagPtr.base_ptr = dirFlagPtr.current_ptr =
                (void *)&(ells->ells.f3d->dir_normalized);
            dirFlagPtr.step_size = sizeof(Xgl_ell_f3d);

            normFlagPtr.base_ptr = normFlagPtr.current_ptr =
                (void *)&(ells->ells.f3d->dir_normal);
            normFlagPtr.step_size = sizeof(Xgl_ell_f3d);
        }
        else if (conicDataType == XGL_MULTIELLARC_AF3D) {
            centerPtr.base_ptr = centerPtr.current_ptr =
                (void *)&(ells->ells.af3d->center);
            centerPtr.step_size = sizeof(Xgl_ell_af3d);

            edgeFlagPtr.base_ptr = edgeFlagPtr.current_ptr =
                (void *)&(ells->ells.af3d->center.flag);
            edgeFlagPtr.step_size = sizeof(Xgl_ell_af3d);

            rotAnglePtr.base_ptr = rotAnglePtr.current_ptr =
                (void *)&(ells->ells.af3d->rot_angle);
            rotAnglePtr.step_size = sizeof(Xgl_ell_af3d);

            startAnglePtr.base_ptr = startAnglePtr.current_ptr =
                (void *)&(ells->ells.af3d->start_angle);
            startAnglePtr.step_size = sizeof(Xgl_ell_af3d);

            stopAnglePtr.base_ptr = stopAnglePtr.current_ptr =
                (void *)&(ells->ells.af3d->stop_angle);
            stopAnglePtr.step_size = sizeof(Xgl_ell_af3d);

            majorAxisPtr.base_ptr = majorAxisPtr.current_ptr =
                (void *)&(ells->ells.af3d->major_axis);
            majorAxisPtr.step_size = sizeof(Xgl_ell_af3d);

            minorAxisPtr.base_ptr = minorAxisPtr.current_ptr =
                (void *)&(ells->ells.af3d->minor_axis);
            minorAxisPtr.step_size = sizeof(Xgl_ell_af3d);
        }
        else if (conicDataType == XGL_MULTIELLARC_D3D) {
            centerPtr.base_ptr = centerPtr.current_ptr =
                (void *)&(ells->ells.d3d->center);
            centerPtr.step_size = sizeof(Xgl_ell_d3d);

            edgeFlagPtr.base_ptr = edgeFlagPtr.current_ptr =
                (void *)&(ells->ells.d3d->center.flag);
            edgeFlagPtr.step_size = sizeof(Xgl_ell_d3d);
 
            rotAnglePtr.base_ptr = rotAnglePtr.current_ptr =
                (void *)&(ells->ells.d3d->rot_angle);
            rotAnglePtr.step_size = sizeof(Xgl_ell_d3d);
 
            startAnglePtr.base_ptr = startAnglePtr.current_ptr =
                (void *)&(ells->ells.d3d->start_angle);
            startAnglePtr.step_size = sizeof(Xgl_ell_d3d);
 
            stopAnglePtr.base_ptr = stopAnglePtr.current_ptr =
                (void *)&(ells->ells.d3d->stop_angle);
            stopAnglePtr.step_size = sizeof(Xgl_ell_d3d);
 
            majorAxisPtr.base_ptr = majorAxisPtr.current_ptr =
                (void *)&(ells->ells.d3d->major_axis);
            majorAxisPtr.step_size = sizeof(Xgl_ell_d3d);
 
            minorAxisPtr.base_ptr = minorAxisPtr.current_ptr =
                (void *)&(ells->ells.d3d->minor_axis);
            minorAxisPtr.step_size = sizeof(Xgl_ell_d3d);
 
            dirVector1Ptr.base_ptr = dirVector1Ptr.current_ptr =
                (void *)&(ells->ells.d3d->dir[0]);
            dirVector1Ptr.step_size = sizeof(Xgl_ell_d3d);
 
            dirVector2Ptr.base_ptr = dirVector2Ptr.current_ptr =
                (void *)&(ells->ells.d3d->dir[1]);
            dirVector2Ptr.step_size = sizeof(Xgl_ell_d3d);

            normVectorPtr.base_ptr = normVectorPtr.current_ptr =
                (void *)&(ells->ells.d3d->dir[2]);
            normVectorPtr.step_size = sizeof(Xgl_ell_d3d);

            dirFlagPtr.base_ptr = dirFlagPtr.current_ptr =
                (void *)&(ells->ells.d3d->dir_normalized);
            dirFlagPtr.step_size = sizeof(Xgl_ell_d3d);

            normFlagPtr.base_ptr = normFlagPtr.current_ptr =
                (void *)&(ells->ells.d3d->dir_normal);
            normFlagPtr.step_size = sizeof(Xgl_ell_d3d);
        }
        else {  // Conic data type is XGL_MULTIELLARC_AD3D
            centerPtr.base_ptr = centerPtr.current_ptr =
                (void *)&(ells->ells.ad3d->center);
            centerPtr.step_size = sizeof(Xgl_ell_ad3d);
 
            edgeFlagPtr.base_ptr = edgeFlagPtr.current_ptr =
                (void *)&(ells->ells.ad3d->center.flag);
            edgeFlagPtr.step_size = sizeof(Xgl_ell_ad3d);
 
            rotAnglePtr.base_ptr = rotAnglePtr.current_ptr =
                (void *)&(ells->ells.ad3d->rot_angle);
            rotAnglePtr.step_size = sizeof(Xgl_ell_ad3d);
 
            startAnglePtr.base_ptr = startAnglePtr.current_ptr =
                (void *)&(ells->ells.ad3d->start_angle);
            startAnglePtr.step_size = sizeof(Xgl_ell_ad3d);
 
            stopAnglePtr.base_ptr = stopAnglePtr.current_ptr =
                (void *)&(ells->ells.ad3d->stop_angle);
            stopAnglePtr.step_size = sizeof(Xgl_ell_ad3d);
 
            majorAxisPtr.base_ptr = majorAxisPtr.current_ptr =
                (void *)&(ells->ells.ad3d->major_axis);
            majorAxisPtr.step_size = sizeof(Xgl_ell_ad3d);
 
            minorAxisPtr.base_ptr = minorAxisPtr.current_ptr =
                (void *)&(ells->ells.ad3d->minor_axis);
            minorAxisPtr.step_size = sizeof(Xgl_ell_ad3d);
        }
    }
}

XglConicData3d::XglConicData3d(Xgl_usgn32 ctype, void* conics, XglPrimData* pd)
{
	currentLevel = 0;
	levelData[0].initXglConicList3d(ctype, conics);
        primData = pd;
}

void XglConicData3d::print()
{
#ifdef XGL_DBG
    fprintf(xgli_err, "   Level %d\n", currentLevel);
    fprintf(xgli_err, "   -------\n");
    levelData[currentLevel].print();
#endif
}

void XglConicData3d::newLevel()
{
    XglConicList3d	*c1, *c2;

    c1 = &levelData[currentLevel];
    c2 = &levelData[++currentLevel];

    c2->setNumConics(c1->getNumConics());
}
