#ident "@(#)anal_pt.h	23.2 91/07/07 SHAPES/CG6 SMI"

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


typedef union
   {
	struct {Unsgn8 dd, count; Unsgn16 t; int x, y, z; } b;
	struct {Unsgn8 dd, count; Unsgn16 t; float x, y, z; } f;
   } LEGO_POINT;

#define FBC_OP_MASK 0770
#define FBC_COUNT_MASK 0777
#define FBC_COUNT_MAX 255
#define	FBC_COUNT_SHIFT 8

#define LSEQ		0
#define	MB2D		010
#define	MF2D		020
#define	MF3D		030
#define	MB3D		040

#define	LB2D		0
#define	LB3D		01
#define	LF2D		02
#define	LF3D		03
#define	LRB2D		04
#define	LRB3D		05
#define	LRF2D		06
#define	LRF3D		07

#define SINGLE		0100
#define TRI		0200
#define QUAD		0300

#define	NO_ANAL		(-1)


#define WHOLE_OP(A, B, C) ( A + B + C)

#define	VEC_OP(A, B)  (A + B)
#define AREA_OP(A, B, C)  (A+B+C)

/* #define AREA_OP(A, B, x) ( ((A | B) << FBC_COUNT_SHIFT )  | x) */
