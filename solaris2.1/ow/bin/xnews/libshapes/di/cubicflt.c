#ident "@(#)cubicflt.c	23.5 91/07/07 LIBSHAPES/DI SMI"  

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */


/****
 *
 *	 @@@   @   @  @@@@  @   @  @@@@@
 *	@      @   @  @   @ @   @  @
 *	@      @   @  @@@@  @   @  @@@@
 *	@      @   @  @  @   @ @   @
 *	 @@@   @@@@@  @   @   @    @@@@@
 *
 *	Curve rendering
 *
 ****/
#include "di/shapes.h"
#include "sh_PATH.h"
#include "di/fb_render.h"

/****
 *
 * An order 4 (cubic) curve can be represented as:
 *
 *	f(t) = T B C
 *
 * where T is the curve parameter (1 t t^2 t^3),
 * B is the curve basis matrix (4 x 4)
 * C is the set of 4 control points.
 *
 * (1 t t^2 t^3) | B11 B12 B13 B14 | | C1x C1y C1z C1w | = x(t) y(t) z(t) w(t)
 *		 | B21 B22 B23 B24 | | C2x C2y C2z C2w |
 *		 | B31 B32 B33 B34 | | C3x C3y C3z C3w |
 *		 | B41 B42 B43 B44 | | C4x C4y C4z C4w |
 *
 * Typically, B and C are chosen so that t varies from 0 to 1 along the curve.
 * A straightforward way of rendering the curve described by f(t) is to
 * step t by some small fixed increment i and plot the resulting x and y values.
 * To render the curve as N line segments, we choose i = 1/N as the increment.
 * This method is slow because it requires many computations for each step. 
 *
 * Forward differencing is a technique which reduces the number of computations
 * needed at each step by using information already computed in the previous
 * step. (This method is described in detail in Foley and VanDam). Suppose
 * we already know f(t) and would like to find f(t + i). The new function
 * f(t + i) can be expressed as a sum of the old f(t) and a new function
 * D1(t) (called the "forward difference" of f).
 *
 *	f(t + i) = f(t) + D1(t) =
 *		(1 (t + i) (t + i)^2 (t + i)^3) B C = T Mi B C
 *
 *	D1(t) = f(t + i) - f(t) = T Mi B C - T B C = T (Mi - I) B C
 *	      = T D1 B C
 *
 *	I = identity matrix
 *	Mi = | 1 i  i^2  i^3 | Md = | 0 i  i^2  i^3 | = Mi - I
 *	     | 0 1 2i   3i^2 |      | 0 0 2i   3i^2 |
 *	     | 0 0  1   3i   |	    | 0 0  0   3i   |
 *	     | 0 0  0    1   |	    | 0 0  0    0   |
 *
 * It turns out that D1(t) is of degree 2 (while f(t) is of degree 3).
 * We can go on to get D2(t) (forward difference of D1, of degree 1)
 * and D3(t) (forward difference of D2, degree 0) which is a constant.
 *
 *	D2(t) = D1(t + i) - D1(t) = T Mi Md B C - T B C = T (Mi - I) Md B C
 *	      = T Md Md B C
 *	D3    = D2(t + i) - D2(t) = T Md Md Md B C
 *	      = 6i^3
 *
 * If we have the values of f(t), D1(t), D2(t) and D3, we can find the
 * corresponding values at (t + i):
 *
 *	f(t + i)  = f(t) + D1(t)	F(t + i) = |1 1 0 0| F(t)
 *	D1(t + i) = D1(t) + D2(t)		   |0 1 1 0|
 *	D2(t + i) = D2(t) + D3			   |0 0 1 1|
 *						   |0 0 0 1| <--- Mfd
 *
 * Since t varies from 0 to 1, to render a curve as N segments, i must be
 * 1/N. Instead of evaluating x(t), y(t), etc. by substituting the current
 * value of t, we maintain the values of x(t), D1x(t), ... y(t), D1y(t)
 * and use the equations above to get the next x(t), y(t).
 *
 * To get started, we have to find the function and its forward differences
 * at t = 0. They can be obtained given the control points,
 * the basis matrix and the increment i.
 *
 *	f(t)  = T B C	for t = 0, T = (1 0 0 0)
 *
 *	f(0)  = (1 0 0 0) B C           = (1  0    0   0 ) B C
 *	D1(0) = (1 0 0 0) Md B C        = (0  i  i^2  i^3) B C
 *	D2(0) = (1 0 0 0) Md Md B C     = (0  0 2i^2 6i^3) B C
 *	D3(0) = (1 0 0 0) Md Md Md B C  = (0  0   0  6i^3) B C
 *
 * | f(0)| = |1 0     0                0                   | |1 0 0 0| B C
 * |D1(0)|   |0 i (1/2i^2 - 1/2i) (1/6i^3 - 1/2i^2 + 1/3i) | |0 1 1 1|
 * |D2(0)|   |0 0     i^2         (   i^3 -    i^2       ) | |0 0 2 6|
 * |D3(0)|   |0 0     0               i^3                  | |0 0 0 6|
 *
 *  C'     =  Mt(i) F B C
 *
 * If i = 1, Mt(i = 1) is the identity matrix. The first iteration, (t + 1),
 * brings t from 0 to 1, which is at the other end of the curve.
 * If i = 1/2, t is evalutated at 0, 1/2 and 1, breaking the curve into 2
 * segments. Mt(1/2) can be applied several times to recursively subdivide
 * the curve. Applying the inverse of Mt(1/2), which is Mt(2),
 * reverses the subdivision, making the iterations farther apart.
 *
 * Mt(1/2) = | 1  0    0    0   | Mt(2) = Mt(1/2)inv = | 1 0 0 0 |
 * 	     | 0 1/2 -1/8  1/16 |		       | 0 2 1 0 |
 * 	     | 0  0   1/4 -1/8  |		       | 0 0 4 4 |
 *	     | 0  0    0   1/8  |		       | 0 0 0 8 |
 *
 * The increment i can be doubled or halfed at any step in the rendering
 * by multiplying the current values by Mt(2) or Mt(1/2) respectively.
 * To see why this works, consider what happens when the increment changes.
 * Let F(t) and F'(t) represent the forward differences for f(t) with
 * t incrementing by i and i/2 respectively:
 *
 *	Fn  = Mfd Fn-1		F0  = Mt(i) F B C
 *	F'n = Mfd F'n-1		F'0 = Mt(1/2) Mt(i) F B C
 *	Fn = Mfd ... Mfd F0	    = Mt(1/2) F0
 *	F'n = Mfd ... Mfd Mt(1/2) F0
 *
 * To get the new F values for i/2, we have to find F'n in terms of Fn
 * (the F values for i).
 *
 *	Fn/F0 = Mfd ... Mfd
 *	F'n/F0 = Mfd ... Mfd Mt(1/2)
 *	F'n = Mt(1/2) Fn
 *
 * Thus, we can multiply the current coefficients by a matrix to change the
 * amount by which t is incremented. This technique is called
 * "adaptive forward differencing". It works for any change in increment,
 * not just powers of 2. It so happens the Mt(1/2) and Mt(2) are very
 * easy to compute and apply.
 *
 * One can compare the current values of x(t), y(t) with their previous
 * values to determine how far apart points along the curve actually are.
 * If they are too close, the increment can be doubled by multiplying
 * the current values by Mt(2). If they are too far apart,
 * the increment can be halfed using Mt(1/2).
 *
 *
 *****/

#define MAX_DIST 10	/* Maximum vector length */
#define MIN_DIST  4	/* Mimimum vector length */

static	int	sh_curve_dbg;

static float Bezier[4][4] = {                /* Bezier basis */
        1.0, 0.0, 0.0, 0.0,
        -3.0, 3.0, 0.0, 0.0,
        3.0, -6.0, 3.0, 0.0,
        -1.0, 3.0, -3.0, 1.0, };

static float Bspline[4][4] = {               /* Bspline basis */
        1./6, 4./6, 1./6, 0,
        -3./6, 0, 3./6, 0,
        3./6., -6/6, 3./6, 0,
        -1./6, 3./6, -3./6, 1./6, };


