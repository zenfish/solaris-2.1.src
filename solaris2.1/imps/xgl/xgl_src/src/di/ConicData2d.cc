/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)ConicData2d.cc 1.9     92/10/23 SMI"

/*
 *  Internal 2D conic-list class definitions
 */

#include <stdio.h>
#include <stdlib.h>
#include "xgl/xgl.h"
#include "xgli/ConicData2d.h"
#include "xgli/SysState.h"

XglConicList2d::XglConicList2d() {}

XglConicList2d::~XglConicList2d() {}

void XglConicList2d::initXglConicList2d(Xgl_usgn32 ctype, void* conics)
{
    TRACE("XglConicList2d::initXglConicList2d");

    conicType = ctype;
    if (ctype == XGLI_CONIC_CIRCLE) {
	Xgl_circle_list     *circles = (Xgl_circle_list *) conics;

	numConics = circles->num_circles;
	conicDataType = circles->type;
	bbox = circles->bbox;

	switch (conicDataType) {
	    case XGL_MULTICIRCLE_I2D:
		centerPtr.base_ptr = centerPtr.current_ptr =
		    (void *) &(circles->circles.i2d->center);
		centerPtr.step_size = sizeof (Xgl_circle_i2d);
	
		flagPtr.base_ptr = flagPtr.current_ptr =
		    (void *) &(circles->circles.i2d->center.flag);
		flagPtr.step_size = sizeof (Xgl_circle_i2d);
	
		radiusPtr.base_ptr = radiusPtr.current_ptr =
		    (void *) &(circles->circles.i2d->radius);
		radiusPtr.step_size = sizeof (Xgl_circle_i2d);
		break;
	    case XGL_MULTICIRCLE_F2D:
		centerPtr.base_ptr = centerPtr.current_ptr =
		    (void *) &(circles->circles.f2d->center);
		centerPtr.step_size = sizeof (Xgl_circle_f2d);
	
		flagPtr.base_ptr = flagPtr.current_ptr =
		    (void *) &(circles->circles.f2d->center.flag);
		flagPtr.step_size = sizeof (Xgl_circle_f2d);
	
		radiusPtr.base_ptr = radiusPtr.current_ptr =
		    (void *) &(circles->circles.f2d->radius);
		radiusPtr.step_size = sizeof (Xgl_circle_f2d);
		break;
	    case XGL_MULTICIRCLE_D2D:
		centerPtr.base_ptr = centerPtr.current_ptr =
		    (void *) &(circles->circles.d2d->center);
		centerPtr.step_size = sizeof (Xgl_circle_d2d);
	
		flagPtr.base_ptr = flagPtr.current_ptr =
		    (void *) &(circles->circles.d2d->center.flag);
		flagPtr.step_size = sizeof (Xgl_circle_d2d);
	
		radiusPtr.base_ptr = radiusPtr.current_ptr =
		    (void *) &(circles->circles.d2d->radius);
		radiusPtr.step_size = sizeof (Xgl_circle_d2d);
		break;
	    default:
		// Invalid 3D circle type
		XGLI_DI_ERROR((XglSysState *)NULL, "di-218", XGL_2D_CTX, 
				NULL, NULL);
		break;
	}
    }
    else {
	Xgl_arc_list        *arcs = (Xgl_arc_list *) conics;

	numConics = arcs->num_arcs;
	conicDataType = arcs->type;
	bbox = arcs->bbox;

	switch (conicDataType) {
	    case XGL_MULTIARC_I2D:
		centerPtr.base_ptr =
		    centerPtr.current_ptr = (void *) &(arcs->arcs.i2d->center);
		centerPtr.step_size = sizeof (Xgl_arc_i2d);

		flagPtr.base_ptr = flagPtr.current_ptr = 
		    (void *) &(arcs->arcs.i2d->center.flag);
		flagPtr.step_size = sizeof (Xgl_arc_i2d);

		radiusPtr.base_ptr =
		    radiusPtr.current_ptr = (void *) &(arcs->arcs.i2d->radius);
		radiusPtr.step_size = sizeof (Xgl_arc_i2d);

		startAnglePtr.base_ptr = startAnglePtr.current_ptr =
		    (void *) &(arcs->arcs.i2d->start_angle);
		startAnglePtr.step_size = sizeof (Xgl_arc_i2d);

		stopAnglePtr.base_ptr = stopAnglePtr.current_ptr =
		    (void *) &(arcs->arcs.i2d->stop_angle);
		stopAnglePtr.step_size = sizeof (Xgl_arc_i2d);
		break;
	    case XGL_MULTIARC_F2D:
		centerPtr.base_ptr =
		    centerPtr.current_ptr = (void *) &(arcs->arcs.f2d->center);
		centerPtr.step_size = sizeof (Xgl_arc_f2d);

		flagPtr.base_ptr = flagPtr.current_ptr = 
		    (void *) &(arcs->arcs.f2d->center.flag);
		flagPtr.step_size = sizeof (Xgl_arc_f2d);

		radiusPtr.base_ptr =
		    radiusPtr.current_ptr = (void *) &(arcs->arcs.f2d->radius);
		radiusPtr.step_size = sizeof (Xgl_arc_f2d);

		startAnglePtr.base_ptr = startAnglePtr.current_ptr =
		    (void *) &(arcs->arcs.f2d->start_angle);
		startAnglePtr.step_size = sizeof (Xgl_arc_f2d);

		stopAnglePtr.base_ptr = stopAnglePtr.current_ptr =
		    (void *) &(arcs->arcs.f2d->stop_angle);
		stopAnglePtr.step_size = sizeof (Xgl_arc_f2d);
		break;
	    case XGL_MULTIARC_D2D:
		centerPtr.base_ptr =
		    centerPtr.current_ptr = (void *) &(arcs->arcs.d2d->center);
		centerPtr.step_size = sizeof (Xgl_arc_d2d);

		flagPtr.base_ptr = flagPtr.current_ptr = 
		    (void *) &(arcs->arcs.d2d->center.flag);
		flagPtr.step_size = sizeof (Xgl_arc_d2d);

		radiusPtr.base_ptr =
		    radiusPtr.current_ptr = (void *) &(arcs->arcs.d2d->radius);
		radiusPtr.step_size = sizeof (Xgl_arc_d2d);

		startAnglePtr.base_ptr = startAnglePtr.current_ptr =
		    (void *) &(arcs->arcs.d2d->start_angle);
		startAnglePtr.step_size = sizeof (Xgl_arc_d2d);

		stopAnglePtr.base_ptr = stopAnglePtr.current_ptr =
		    (void *) &(arcs->arcs.d2d->stop_angle);
		stopAnglePtr.step_size = sizeof (Xgl_arc_d2d);
		break;
	    default:
		// Invalid 3D arc type
		XGLI_DI_ERROR((XglSysState *)NULL, "di-218", XGL_2D_CTX, 
				NULL, NULL);
		break;
	}
    }
}


void XglConicList2d::print()
{
#ifdef XGL_DBG
    fprintf(xgli_err, "      Number of conics: %d\n", numConics);
    fprintf(xgli_err, "      API Primitive Type: ");
    if (conicType == XGLI_CONIC_CIRCLE) {
	fprintf(xgli_err, "circle\n");
    }
    else {
	fprintf(xgli_err, "arc\n");
    }
    fprintf(xgli_err, "      API Data Type: ");
    if (conicType == XGLI_CONIC_CIRCLE) {
	switch (conicDataType) {
	case XGL_MULTICIRCLE_I2D:
	    fprintf(xgli_err, "XGL_MULTICIRCLE_I2D\n");
	    break;
	case XGL_MULTICIRCLE_F2D:
	    fprintf(xgli_err, "XGL_MULTICIRCLE_F2D\n");
	    break;
	case XGL_MULTICIRCLE_D2D:
	    fprintf(xgli_err, "XGL_MULTICIRCLE_D2D\n");
	    break;
	default:
	    fprintf(xgli_err, "Invalid 3D type\n");
	    break;
	}
    }
    else {
	switch (conicDataType) {
	case XGL_MULTIARC_I2D:
	    fprintf(xgli_err, "XGL_MULTIARC_I2D\n");
	    break;
	case XGL_MULTIARC_F2D:
	    fprintf(xgli_err, "XGL_MULTIARC_F2D\n");
	    break;
	case XGL_MULTIARC_D2D:
	    fprintf(xgli_err, "XGL_MULTIARC_D2D\n");
	    break;
	default:
	    fprintf(xgli_err, "Invalid 3D type\n");
	    break;
	}
    }

    // TODO: finish print routine.
    // Xgli_pointer is a struct with no member functions
/***********
    centerPtr.print("      Center");
    if (flagPtr.getStepSize())
        flagPtr.print("      Flag");
    if (radiusPtr.getStepSize())
        radiusPtr.print("      Radius");
    if (startAnglePtr.getStepSize())
        startAnglePtr.print("      Start Angle");
    if (stopAnglePtr.getStepSize())
        stopAnglePtr.print("      Stop Angle");
    if (majorAxisPtr.getStepSize())
        majorAxisPtr.print("      Major Axis");
    if (minorAxisPtr.getStepSize())
        minorAxisPtr.print("      Minor Axis");
    fprintf(xgli_err, "\n");
************/
#endif
}


XglConicData2d::XglConicData2d(Xgl_usgn32 ctype, void* conics)
{
    TRACE("XglConicData2d::XglConicData2d");

    currentLevel = 0;
    levelData[0].initXglConicList2d (ctype, conics);
}

XglConicData2d::~XglConicData2d()
{
    TRACE("XglConicData2d::~XglConicData2d");
}


void XglConicData2d::print()
{
#ifdef XGL_DBG
    fprintf(xgli_err, "   Level %d\n", currentLevel);
    fprintf(xgli_err, "   -------\n");
    levelData[currentLevel].print();
#endif
}

void XglConicData2d::newLevel()
{
	XglConicList2d	*c1, *c2;

	c1 = &levelData[currentLevel];
	c2 = &levelData[++currentLevel];

    c2->setNumConics(c1->getNumConics());
}
