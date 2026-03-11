/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_CONICDATA2D_H
#define _XGLI_CONICDATA2D_H

#pragma ident	"@(#)ConicData2d.h	1.14	92/10/23 SMI"    /* SOURCE   */

#include <math.h>
#include "xgli/DbgObject.h"
#include "PrimData.h"

#undef XGLI_MAX_LEVELS
#define XGLI_MAX_LEVELS         5

const	double		XGLI_ANGULAR_TOLERANCE = (M_PI / (180.0 * 64.0));

enum Xgli_conic_type {
    XGLI_CONIC_CIRCLE,
    XGLI_CONIC_ARC
};

enum Xgli_conic_shape {
    XGLI_CONIC_SHAPE_CIRCLE,
    XGLI_CONIC_SHAPE_ALIGNED_ELLIPSE,
    XGLI_CONIC_SHAPE_ROTATED_ELLIPSE
};

struct Xgli_ellipse {
    Xgli_conic_shape	shape;		// Conic shape
    float		lambda0;	// Larger eigenvalue
    float		lambda1;	// Smaller eigenvalue
    float		major;		// Major axis
    float		minor;		// Minor axis
    float		rot_angle;	// Rotation angle
    Xgl_matrix_f2d	unitary;	// Unitary matrix
    Xgl_bounds_f2d	bounds;		// Bounding box of conic
    float		xmax_slope;	// Slope from center to maximum x
    float		ymax_slope_inv;	// 1/Slope from center to maximum y
    Xgl_boolean		odd_reflections;// Odd number of reflections
};

struct Xgli_ell_data {
    Xgl_pt_flag_f2d	center;
    Xgl_usgn32		major;
    Xgl_usgn32		minor;
    float		rot_angle;
};

struct Xgli_ell_arc_data {
    Xgl_pt_flag_f2d	center;
    Xgl_usgn32		major;
    Xgl_usgn32		minor;
    float		rot_angle;
    float		start_angle;
    float		stop_angle;
    Xgl_pt_f2d		start_point;
    Xgl_pt_f2d		stop_point;
};


class	XglConicData2d;
class	XglContext2d;

 
class XglConicList2d : public XglDbgObject {
    friend	XglConicData2d;

  public:
    void		initXglConicList2d(Xgl_usgn32, void*);
    Xgl_usgn32		getNumConics() {return numConics;}
    void		setNumConics(Xgl_usgn32 var) {numConics = var;}
    Xgl_usgn32		getConicType() {return conicType;}
    void		setConicType(Xgl_usgn32 var) {conicType = var;}
    Xgl_usgn32		getConicDataType() {return conicDataType;}
    void		setConicDataType(Xgl_usgn32 var) {conicDataType = var;}
    Xgl_bbox*		getBbox() {return bbox;}
    void		setBbox(Xgl_bbox* var) {bbox = var;}
    Xgli_pointer*	getCenterPtr() {return &centerPtr;}
    Xgli_pointer*	getFlagPtr() {return &flagPtr;}
    Xgli_pointer*	getRadiusPtr() {return &radiusPtr;}
    Xgli_pointer*	getMajorAxisPtr() {return &majorAxisPtr;}
    Xgli_pointer*	getMinorAxisPtr() {return &minorAxisPtr;}
    Xgli_pointer*	getRotAnglePtr() {return &rotAnglePtr;}
    Xgli_pointer*	getStartAnglePtr() {return &startAnglePtr;}
    Xgli_pointer*	getStopAnglePtr() {return &stopAnglePtr;}
    Xgli_pointer*	getStartPointPtr() {return &startPointPtr;}
    Xgli_pointer*	getStopPointPtr() {return &stopPointPtr;}

    void		print();

  private:
    XglConicList2d();
    virtual ~XglConicList2d();

    Xgl_usgn32		numConics;		// Number of conics in the list
    Xgl_usgn32		conicType;		// API primitive type
    Xgl_usgn32		conicDataType;		// API data type
    Xgl_bbox            *bbox;			// API bounding box
    Xgli_pointer	centerPtr;		// API circular center point
    Xgli_pointer	flagPtr;		// API edge flag
    Xgli_pointer	radiusPtr;		// API radius
    Xgli_pointer	majorAxisPtr;		// elliptical major axis
    Xgli_pointer	minorAxisPtr;		// elliptical minor axis
    Xgli_pointer	rotAnglePtr;		// elliptical rotation angle
    Xgli_pointer	startAnglePtr;		// start angle
    Xgli_pointer	stopAnglePtr;		// stop angle
    Xgli_pointer	startPointPtr;		// start point
    Xgli_pointer	stopPointPtr;		// stop point
};


class XglConicData2d : public XglDbgObject  {
    friend	XglContext2d;

  public:
    void                newLevel();
    Xgl_usgn32          getCurrentLevel() {return(currentLevel);}
    XglConicList2d*     getLevelData(Xgl_usgn32  level) {
                            return(&levelData[level]);
                        }
    XglConicList2d*     getCurrentLevelData() {
                            return(&levelData[currentLevel]);
                        }

    void                print();
  private:
    XglConicData2d(Xgl_usgn32 ctype, void* conics);
    virtual ~XglConicData2d();

    Xgl_usgn32          currentLevel;
    XglConicList2d      levelData[XGLI_MAX_LEVELS];
};

#endif  /* _XGLI_CONICDATA2D_H */
