/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_NURBSERRORMSGS_H
#define _XGLI_NURBSERRORMSGS_H

#ident	"@(#)NuErrorMsgs.h 1.1	92/08/04 SMI"	/* SOURCE	*/
//
//taken from:	"@(#)NuErrorMsgs.h	1.5	92/07/15 SMI"
//


/************************************************************************
 *
 * File: NuErrorMsgs.h
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 *
 * Created:       Fri Sep 13 13:13:16 1992 by Srikanth Subramaniam
 * Last Modified: Sat Jan 18 12:29:27 PST 1992 by Leon Shirman
 *
 * This file contains sample message strings to be printed out when there is
 * a NURBS error, recovery or panic. The base XglNuError class does not use 
 * these, but expects its sub-classes to use similar messages, which are
 * accessed using the enumerated types defined in NuErrorEnum.h
 *
 * NURBS external error messages are of three types:
 *
 * 1. error   - system prints error message
 * 2. warning - system prints warning messages and recovers from error
 * 3. panic   - system has to make a quick exit
 *
 *
 ************************************************************************/


// Error message strings

static const char *XGL_NU_ERROR_MSGS [] = {

"NURBS: Internal error",

"NURBS surface: specified order is less than 1",
"NURBS surface: not enough control points for the specified order",
"NURBS surface: the specified order is inconsistent with number of knots and control points",
"NURBS surface: the knot sequence is not non-decreasing",
"Nurbs surface: weight of a rational control point is less than or equal to zero",

"NURBS curve: specified order is less than 1",
"NURBS curve: not enough control points for the specified order",
"NURBS curve: the specified order is inconsistent with number of knots and control points",
"NURBS curve: the knot sequence is not non-decreasing",
"NURBS curve: curve parameter range is inconsistent with its knots",
"NURBS curve: weight of a rational control point is less than or equal to zero",

"NURBS curve: order for rationals not supported",
"NURBS curve: order for non-rationals not supported",
"NURBS surface: order for rationals not supported",
"NURBS surface: order for non-rationals not supported",

"NURBS surface: flat surface normal is zero",
"NURBS surface: spherical surface radius is not positive",
"NURBS surface: cylindrical surface axis is zero or radius is not positive",
"NURBS surface: conical surface axis is zero or angle not less than PI/2",

"NURBS curve: order too high for dynamic approximation criteria",
"NURBS surface: order too high for dynamic approximation criteria",

"NURBS surface: a trimming curve order is less than 2",
"NURBS surface: a trimming curve does not contain enough control points for its specified order",
"NURBS surface: a trimming curve's order is inconsistent with its number of knots and control points",
"NURBS surface: a trimming curve's knot sequence is not non-decreasing",
"NURBS surface: a trimming curve's parameter range is inconsistent with its knots",
"Nurbs surface: weight of a trimming curve's rational control point is less than or equal to zero",

"NURBS surface: order for rational trimcurves not supported",
"NURBS surface: order for non-rational trimcurves not supported",

"NURBS surface: a trimming curve point is out of the range [0,1]",
"NURBS surface: a trimming loop is not continuous",
"NURBS surface: a trimming loop is degenerate",
"NURBS surface: a trimming curve intersects itself or another trim curve"
"NURBS surface: trimming data is invalid",

"NURBS surface: order of trimming curve too high for dynamic approximation criteria",

" "
};



// Warning messages issued when system has recovered from error

static char *XGL_NU_RECOVER_MSGS [] = {

"NURBS curve: using constant approximation criteria",
"NURBs surface: using constant approximation criteria",
"NURBs surface: for trim curve, using constant approximation criteria",


"NURBS surface: Ignoring special surface information",

"Wrap-around infinity may occur",
"NURBS surface: clamping trim curve point to range [0,1]",
"NURBS surface: ignoring trimming loop",
"NURBS surface: ignoring trimming for Bezier patch",
"NURBS surface: ignoring trimming for B-spline",
"NURBS surface: adjusting a trimming curve to make a trimming loop continuous",

" "
};


// Panic messages: get out ASAP!

static char *XGL_NU_PANIC_MSGS [] = {

   "Dynamic allocation/deallocation failed",
   "Internal error. Bug in the code!",

   "Dummy"

};

       
#endif  /* _XGLI_NURBSERRORMSGS_H */
