/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_THRESHOLDS_H
#define _XGLI_THRESHOLDS_H

#ident	"@(#)NuThresholds.h 1.1	92/08/04 SMI"	/* SOURCE	*/
//
//taken from:	"@(#)NuThresholds.h	1.2	92/06/12 SMI"
//


/************************************************************************
 *
 * File: NuThresholds.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Mon Jan  6 14:59:55 1992 by Leon Shirman
 * Last Modified: Mon Jan 20 18:19:37 1992 by Srikanth Subramaniam
 *
 * Various constants used in the code
 *
 ************************************************************************/

// Surface Max orders
const int XGL_NU_MAX_SURF_RAT_ORD = 10;      // Max order of a rational
const int XGL_NU_MAX_SURF_RAT_DYN_ORD = 6;   // Max order of a rational
                                             // for non-const approx criteria
const int XGL_NU_MAX_SURF_POLY_ORD = 25;     // Max order of a non-rational
const int XGL_NU_MAX_SURF_POLY_DYN_ORD = 10; // Max order of a non-rational
                                             // for non-const approx criteria

// Curve Max orders
const int XGL_NU_MAX_CURV_RAT_ORD = 25;      // Max order of a rational
const int XGL_NU_MAX_CURV_RAT_DYN_ORD = 8;   // Max order of a rational
                                             // for non-const approx criteria
const int XGL_NU_MAX_CURV_POLY_ORD = 25;     // Max order of a non-rational
const int XGL_NU_MAX_CURV_POLY_DYN_ORD = 15; // Max order of a non-rational
                                             // for non-const approx criteria

// Trimcurve Max orders
const int XGL_NU_MAX_TRIMCURVE_RAT_ORD = 15; // Max order of a rational
const int XGL_NU_MAX_TRIMCURVE_RAT_DYN_ORD = 6; // Max order of a rational
                                             // for non-const approx criteria
const int XGL_NU_MAX_TRIMCURVE_POLY_ORD = 15;// Max order of a non-rational
const int XGL_NU_MAX_TRIMCURVE_POLY_DYN_ORD = 10; // Max order of a non-rational
                                             // for non-const approx criteria

// Max orders for both curves and surfaces
const int XGL_NU_MAX_CONV_ORD = 9;           // Max order for basis conversion
const int XGL_NU_MAX_BINOM_ORD = 22;         // Max order for binom coeffs
const int XGL_NU_MAX_HORNER_ORD = 8;         // Max order for Horner evaluation
const int XGL_NU_MAX_FD_ORD = 5;             // Max order for FD evaluation
const int XGL_NU_MAX_NORMAL_CONE_ORD = 8;    // Max order for normal cone comp.
const int XGL_NU_MAX_DERIV_ELEV_ORD = 6;     // Max order for degree-elevating
                                             // non-rational derivatives

const int XGL_NU_DEF_NUM_STEPS = 10;         // Default step size

// Max # steps 
const int XGL_NU_MAX_EVAL_NUM = 50;


#endif  /* _XGLI_THRESHOLDS_H */
