#pragma ident	"@(#)OlgInit.c	3.13	92/06/25 lib/libXol SMI"	/* olg:OlgInit.c 1.7	*/

/*
 *	Copyright (C) 1986,1992  Sun Microsystems, Inc
 *			All rights reserved.
 *		Notice of copyright on this source code
 *		product does not indicate publication.
 *
 * RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by
 * the U.S. Government is subject to restrictions as set forth
 * in subparagraph (c)(1)(ii) of the Rights in Technical Data
 * and Computer Software Clause at DFARS 252.227-7013 (Oct. 1988)
 * and FAR 52.227-19 (c) (June 1987).
 *
 *	Sun Microsystems, Inc., 2550 Garcia Avenue,
 *	Mountain View, California 94043.
 *
 */

/*	Copyright (c) 1990 UNIX System Laboratories, Inc.	*/
/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF     	*/
/*	UNIX System Laboratories, Inc.                     	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/* Initialize device structures */


#include <stdio.h>
#include <string.h>

#include <X11/Intrinsic.h>
#include <X11/Xlib.h>

#include <Xol/Olg.h>
#include <Xol/OpenLook.h>


#define DPI(dots,mm)	(((dots)*254+5)/((mm)*10))

#define DFLT_MAP	"/usr/X/lib/Xol/scale.map"
#define DFLT_H_DPI	83
#define DFLT_V_DPI	83
#define DFLT_SCALE	12

#define SCALEMAP_MAJOR	2
#define SCALEMAP_MINOR	2

#ifdef	sun	/*OWV3*/
#define CONCAT(p, q) \
	(strcat(strcpy(XtMalloc(strlen(p) + strlen(q) + 1), (p)), (q)))
#endif	sun	/*OWV3*/

extern char *_OlGetScaleMap OL_ARGS (( Screen * ));

static _OlgDevice	*_OlgDeviceHead;

/* Busy pattern */
#define busy_width 8
#define busy_height 4

static char busy_bits[] = {
   0x11, 0x00, 0x44, 0x00,
};

/* Inactive pattern */

#define inactive_width 8
#define inactive_height 2

static unsigned char inactive_bits[] = {
   0x55, 0xaa,
};

/* Default values for arcs.  These are correct for 'h' type screens at
 * the 12 pt. scale.
 */

#ifndef	sun	/*OWV3*/

static unsigned char dfltOblongB2ULData [] = {
    7, 11,	5, 6,	4, 4,	3, 3,	2, 2,	1, 1,
    1, 1,	0, 0,	0, 0,	0, 0,	0, 0,
};

static _OlgDesc	dfltOblongB2UL = {
    12, 11, dfltOblongB2ULData,
};

static unsigned char dfltOblongB2URData [] = {
    0, 2,	3, 4,	5, 5,	6, 6,	7, 7,	8, 8,
    8, 9,	9, 9,	9, 10,	9, 10,	9, 10,
};

static _OlgDesc dfltOblongB2UR = {
    11, 11, dfltOblongB2URData,
};

static unsigned char dfltOblongB2LLData [] = {
    0, 0,	0, 0, 	0, 0, 	0, 0,	1, 1,	1, 1,
    2, 2,	3, 3,	4, 4,	5, 6,	6, 11,	8, 11,
};

static _OlgDesc dfltOblongB2LL = {
    12, 12, dfltOblongB2LLData,
};

static unsigned char dfltOblongB2LRData [] = {
    9, 10,	9, 10,	9, 10,	9, 10,	8, 10,	8, 9,
    7, 9,	6, 8,	5, 7,	3, 6,	0, 5,	0, 3,
};

static _OlgDesc dfltOblongB2LR = {
    11, 12, dfltOblongB2LRData,
};

static unsigned char dfltOblongB3ULData [] = {
    7, 11,	5, 6,	4, 4,	3, 3,	2, 2,	1, 1,
    1, 1,	0, 0,	0, 0,	0, 0,	0, 0,
};

static _OlgDesc	dfltOblongB3UL = {
    12, 11, dfltOblongB3ULData,
};

static unsigned char dfltOblongB3URData [] = {
    0, 2,	3, 4,	5, 5,	6, 6,	7, 7,	8, 8,
    8, 8,	9, 9,	9, 9,	9, 9,	9, 9,
};

static _OlgDesc dfltOblongB3UR = {
    10, 11, dfltOblongB3URData,
};

static unsigned char dfltOblongB3LLData [] = {
    0, 0,	0, 0,	0, 0,	0, 0,	1, 1,	1, 1,
    2, 2,	3, 3,	4, 4,	5, 6,	7, 11,
};

static _OlgDesc dfltOblongB3LL = {
    12, 11, dfltOblongB3LLData,
};

static unsigned char dfltOblongB3LRData [] = {
    9, 9,	9, 9,	9, 9,	9, 9,	8, 8,	8, 8,
    7, 7,	6, 6,	5, 5,	3, 4,	0, 2,
};

static _OlgDesc dfltOblongB3LR = {
    10, 11, dfltOblongB3LRData,
};

static unsigned char dfltOblongDefULData [] = {
    6, 9,	4, 5,	3, 3,	2, 2,	1, 1,	1, 1,
    0, 0,	0, 0,	0, 0,
};

static _OlgDesc dfltOblongDefUL = {
    10, 9, dfltOblongDefULData,
};

static unsigned char dfltOblongDefURData [] = {
    0, 1,	2, 3,	4, 4,	5, 5,	6, 6,	6, 6,
    7, 7,	7, 7,	7, 7,
};

static _OlgDesc dfltOblongDefUR = {
    8, 9, dfltOblongDefURData,
};

static unsigned char dfltOblongDefLLData [] = {
    0, 0,	0, 0,	0, 0,	1, 1,	1, 1,	2, 2,
    3, 3,	4, 5,	6, 9,
};

static _OlgDesc dfltOblongDefLL = {
    10, 9, dfltOblongDefLLData,
};

static unsigned char dfltOblongDefLRData [] = {
    7, 7,	7, 7,	7, 7,	6, 6,	6, 6,	5, 5,
    4, 4,	2, 3,	0, 1,
};

static _OlgDesc dfltOblongDefLR = {
    8, 9, dfltOblongDefLRData,
};

#else	sun	/*OWV3*/

static unsigned char dfltOblongB2ULData [] = {
    7, 11,	5, 6,	4, 4,	3, 3,	2, 2,	1, 1,
    1, 1,	0, 0,	0, 0,	0, 0,	0, 0,	0, 0,
};

static _OlgDesc	dfltOblongB2UL = {
    12, 12, dfltOblongB2ULData,
};

static unsigned char dfltOblongB2URData [] = {
    0, 2,	3, 4,	5, 5,	6, 6,	7, 7,	8, 8,
    8, 9,	9, 9,	9, 10,	9, 10,	9, 10,	9, 10,
};

static _OlgDesc dfltOblongB2UR = {
    11, 12, dfltOblongB2URData,
};

static unsigned char dfltOblongB2LLData [] = {
    0, 0,	0, 0, 	0, 0, 	0, 0,	1, 1,	1, 1,
    2, 2,	3, 3,	4, 4,	5, 6,	6, 11,	8, 11,
};

static _OlgDesc dfltOblongB2LL = {
    12, 12, dfltOblongB2LLData,
};

static unsigned char dfltOblongB2LRData [] = {
    9, 10,	9, 10,	9, 10,	9, 10,	8, 10,	8, 9,
    7, 9,	6, 8,	5, 7,	3, 6,	0, 5,	0, 3,
};

static _OlgDesc dfltOblongB2LR = {
    11, 12, dfltOblongB2LRData,
};

static unsigned char dfltOblongB3ULData [] = {
    7, 11,	5, 6,	4, 4,	3, 3,	2, 2,	1, 1,
    1, 1,	0, 0,	0, 0,	0, 0,	0, 0,	0, 0,
};

static _OlgDesc	dfltOblongB3UL = {
    12, 12, dfltOblongB3ULData,
};

static unsigned char dfltOblongB3URData [] = {
    0, 2,	3, 4,	5, 5,	6, 6,	7, 7,	8, 8,
    8, 8,	9, 9,	9, 9,	9, 9,	9, 9,	9, 9,
};

static _OlgDesc dfltOblongB3UR = {
    10, 12, dfltOblongB3URData,
};

static unsigned char dfltOblongB3LLData [] = {
    0, 0,	0, 0,	0, 0,	0, 0,	1, 1,	1, 1,
    2, 2,	3, 3,	4, 4,	5, 6,	7, 11,
};

static _OlgDesc dfltOblongB3LL = {
    12, 11, dfltOblongB3LLData,
};

static unsigned char dfltOblongB3LRData [] = {
    9, 9,	9, 9,	9, 9,	9, 9,	8, 8,	8, 8,
    7, 7,	6, 6,	5, 5,	3, 4,	0, 2,
};

static _OlgDesc dfltOblongB3LR = {
    10, 11, dfltOblongB3LRData,
};

static unsigned char dfltOblongDefULData [] = {
    6, 9,	4, 5,	3, 3,	2, 2,	1, 1,	1, 1,
    0, 0,	0, 0,	0, 0,	0, 0,
};

static _OlgDesc dfltOblongDefUL = {
    10, 10, dfltOblongDefULData,
};

static unsigned char dfltOblongDefURData [] = {
    0, 1,	2, 3,	4, 4,	5, 5,	6, 6,	6, 6,
    7, 7,	7, 7,	7, 7,	7, 7,
};

static _OlgDesc dfltOblongDefUR = {
    8, 10, dfltOblongDefURData,
};

static unsigned char dfltOblongDefLLData [] = {
    0, 0,	0, 0,	0, 0,	1, 1,	1, 1,	2, 2,
    3, 3,	4, 5,	6, 9,
};

static _OlgDesc dfltOblongDefLL = {
    10, 9, dfltOblongDefLLData,
};

static unsigned char dfltOblongDefLRData [] = {
    7, 7,	7, 7,	7, 7,	6, 6,	6, 6,	5, 5,
    4, 4,	2, 3,	0, 1,
};

static _OlgDesc dfltOblongDefLR = {
    8, 9, dfltOblongDefLRData,
};

#endif	sun	/*OWV3*/

static unsigned char dfltRect2ULData [] = {
    1, 2,	0, 0,	0, 0,
};

static _OlgDesc dfltRect2UL = {
    3, 3, dfltRect2ULData,
};

static unsigned char dfltRect2URData [] = {
    0, 0,	1, 1,	1, 2,
};

static _OlgDesc dfltRect2UR = {
    3, 3, dfltRect2URData,
};

static unsigned char dfltRect2LLData [] = {
    0, 0,	1, 2,	2, 2,
};

static _OlgDesc dfltRect2LL = {
    3, 3, dfltRect2LLData,
};

static unsigned char dfltRect2LRData [] = {
    1, 2,	0, 2,	0, 1,
};

static _OlgDesc dfltRect2LR = {
    3, 3, dfltRect2LRData,
};

static unsigned char dfltRect3ULData [] = {
    1, 1,	0, 0,
};

static _OlgDesc dfltRect3UL = {
    2, 2, dfltRect3ULData,
};

static unsigned char dfltRect3URData [] = {
    0, 0,	1, 1,
};

static _OlgDesc dfltRect3UR = {
    2, 2, dfltRect3URData,
};

static unsigned char dfltRect3LLData [] = {
    0, 0,	1, 1,
};

static _OlgDesc dfltRect3LL = {
    2, 2, dfltRect3LLData,
};

static unsigned char dfltRect3LRData [] = {
    1, 1,	0, 0,
};

static _OlgDesc dfltRect3LR = {
    2, 2, dfltRect3LRData,
};

static unsigned char dfltSliderVULData [] = {
    1, 2,	0, 0,
};

static _OlgDesc dfltSliderVUL = {
    3, 2, dfltSliderVULData,
};

static unsigned char dfltSliderVURData [] = {
    0, 0,	1, 1,
};

static _OlgDesc dfltSliderVUR = {
    2, 2, dfltSliderVURData,
};

static unsigned char dfltSliderVLLData [] = {
    0, 0,	1, 2,
};

static _OlgDesc dfltSliderVLL = {
    3, 2, dfltSliderVLLData,
};

static unsigned char dfltSliderVLRData [] = {
    1, 1,	0, 0,
};

static _OlgDesc dfltSliderVLR = {
    2, 2, dfltSliderVLRData,
};

static unsigned char dfltSliderHULData [] = {
    1, 1,	0, 0,	0, 0,
};

static _OlgDesc dfltSliderHUL = {
    2, 3, dfltSliderHULData,
};

static unsigned char dfltSliderHURData [] = {
    0, 0,	1, 1,	1, 1,
};

static _OlgDesc dfltSliderHUR = {
    2, 3, dfltSliderHURData,
};

static unsigned char dfltSliderHLLData [] = {
    0, 0,	1, 1,
};

static _OlgDesc dfltSliderHLL = {
    2, 2, dfltSliderHLLData,
};

static unsigned char dfltSliderHLRData [] = {
    1, 1,	0, 0,
};

static _OlgDesc dfltSliderHLR = {
    2, 2, dfltSliderHLRData,
};

#ifndef	sun	/*OWV3*/

static unsigned char dfltArrowUpData [] = {
    4, 5,	3, 6,	2, 7,	1, 8,	0, 9,	0, 9,
};

static _OlgDesc dfltArrowUp = {
    10, 6, dfltArrowUpData,
};

static unsigned char dfltArrowDownData [] = {
    0, 9,	0, 9,	1, 8,	2, 7,	3, 6,	4, 5,
};

static _OlgDesc dfltArrowDown = {
    10, 6, dfltArrowDownData,
};

static unsigned char dfltArrowLeftData [] = {
    4, 5,	3, 5,	2, 5,	1, 5,	0, 5,	0, 5,
    1, 5,	2, 5,	3, 5,	4, 5,
};

static _OlgDesc dfltArrowLeft = {
    6, 10, dfltArrowLeftData,
};

static unsigned char dfltArrowRightData [] = {
    0, 1,	0, 2,	0, 3,	0, 4,	0, 5,	0, 5,
    0, 4,	0, 3,	0, 2,	0, 1,
};

static _OlgDesc dfltArrowRight = {
    6, 10, dfltArrowRightData,
};

static unsigned char dfltArrowTextData [] = {
    0, 0,	0, 1,	0, 2,	0, 3,	0, 2,	0, 1,
    0, 0,
};

static _OlgDesc dfltArrowText = {
    4, 7, dfltArrowTextData,
};

#else	sun	/*OWV3*/

static unsigned char dfltArrowUpData [] = {
    5, 5,	4, 6,	3, 7,	2, 8,	1, 9,	0, 10
};

static _OlgDesc dfltArrowUp = {
    11, 6, dfltArrowUpData,
};

static unsigned char dfltArrowDownData [] = {
    0, 10,	1, 9,	2, 8,	3, 7,	4, 6,	5, 5
};

static _OlgDesc dfltArrowDown = {
    11, 6, dfltArrowDownData,
};

static unsigned char dfltArrowLeftData [] = {
    5, 5,	4, 5,	3, 5,	2, 5,	1, 5,	0, 5,
    1, 5,	2, 5,	3, 5,	4, 5,	5, 5
};

static _OlgDesc dfltArrowLeft = {
    6, 11, dfltArrowLeftData,
};

static unsigned char dfltArrowRightData [] = {
    0, 0,	0, 1,	0, 2,	0, 3,	0, 4,	0, 5,
    0, 4,	0, 3,	0, 2,	0, 1,	0, 0
};

static _OlgDesc dfltArrowRight = {
    6, 11, dfltArrowRightData,
};

static unsigned char dfltArrowTextData [] = {
    0, 0,	0, 1,	0, 2,	0, 3,	0, 4,	0, 5,
    0, 4,	0, 3,	0, 2,	0, 1,	0, 0
};

static _OlgDesc dfltArrowText = {
    6, 11, dfltArrowTextData,
};

static unsigned char dfltAbbrevB2ULData [] = {
    1, 2,       0, 0,   0, 0,
};

static _OlgDesc dfltAbbrevB2UL = {
    3, 3, dfltAbbrevB2ULData,
};

static unsigned char dfltAbbrevB2URData [] = {
    0, 0,       1, 1,   1, 2,
};

static _OlgDesc dfltAbbrevB2UR = {
    3, 3, dfltAbbrevB2URData,
};

static unsigned char dfltAbbrevB2LLData [] = {
    0, 0,       1, 2,   2, 2,
};

static _OlgDesc dfltAbbrevB2LL = {
    3, 3, dfltAbbrevB2LLData,
};

static unsigned char dfltAbbrevB2LRData [] = {
    1, 2,       0, 2,   0, 1,
};

static _OlgDesc dfltAbbrevB2LR = {
    3, 3, dfltAbbrevB2LRData,
};

static unsigned char dfltAbbrevB3ULData [] = {
    1, 1,       0, 0,
};

static _OlgDesc dfltAbbrevB3UL = {
    2, 2, dfltAbbrevB3ULData,
};

static unsigned char dfltAbbrevB3URData [] = {
    0, 0,       1, 1,
};

static _OlgDesc dfltAbbrevB3UR = {
    2, 2, dfltAbbrevB3URData,
};

static unsigned char dfltAbbrevB3LLData [] = {
    0, 0,       1, 1,
};

static _OlgDesc dfltAbbrevB3LL = {
    2, 2, dfltAbbrevB3LLData,
};

static unsigned char dfltAbbrevB3LRData [] = {
    1, 1,       0, 0,
};

static _OlgDesc dfltAbbrevB3LR = {
    2, 2, dfltAbbrevB3LRData,
};

#endif	sun	/*OWV3*/


#define pushpin2d_width 26
#define pushpin2d_height 48
static unsigned char pushpin2d_bits[] = {
   0x00, 0x07, 0x00, 0x00, 0xe0, 0x18, 0x00, 0x00, 0x58, 0x10, 0x00, 0x00,
   0x24, 0x20, 0x00, 0x00, 0x24, 0x20, 0x00, 0x00, 0x22, 0x20, 0x00, 0x00,
   0x62, 0x10, 0x00, 0x00, 0xc2, 0x18, 0x00, 0x00, 0xc6, 0x1f, 0x00, 0x00,
   0x04, 0x0f, 0x00, 0x00, 0x1c, 0x0e, 0x00, 0x00, 0xfe, 0x07, 0x00, 0x00,
   0xe6, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
   0x00, 0x00, 0x00, 0x00, 0x00, 0xe0, 0x00, 0x00, 0x00, 0x20, 0x81, 0x01,
   0x00, 0x20, 0x41, 0x02, 0x00, 0x20, 0x7f, 0x02, 0x00, 0x20, 0x41, 0x02,
   0xe0, 0x3f, 0x41, 0x02, 0xc0, 0x3f, 0x41, 0x02, 0x00, 0x20, 0x7f, 0x02,
   0x06, 0x20, 0xff, 0x03, 0x09, 0xe0, 0xc1, 0x03, 0x09, 0xe0, 0x81, 0x01,
   0x06, 0xe0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xe0, 0x00, 0x00,
   0x00, 0x20, 0x81, 0x01, 0x00, 0x20, 0x41, 0x02, 0x00, 0x20, 0x7f, 0x02,
   0x00, 0x20, 0x41, 0x02, 0xe0, 0x3f, 0x41, 0x02, 0xc0, 0x3f, 0x41, 0x02,
   0x00, 0x20, 0x7f, 0x02, 0x3c, 0x20, 0xff, 0x03, 0x42, 0xe0, 0xc1, 0x03,
   0x99, 0xe0, 0x81, 0x01, 0xa5, 0xe0, 0x00, 0x00, 0xa5, 0x00, 0x00, 0x00,
   0x99, 0x00, 0x00, 0x00, 0x42, 0x00, 0x00, 0x00, 0x3c, 0x00, 0x00, 0x00};

#define pushpin3d_width 78
#define pushpin3d_height 48
static unsigned char pushpin3d_bits[] = {
#ifndef	sun	/*OWV3*/
   0x00, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xe0, 0x08,
   0x00, 0x00, 0x40, 0x00, 0x00, 0x70, 0x00, 0x00, 0x58, 0x00, 0x00, 0x00,
   0x40, 0x00, 0x00, 0xfa, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x80, 0x00,
   0x80, 0xfd, 0x01, 0x00, 0x24, 0x00, 0x00, 0x00, 0x80, 0x00, 0x80, 0xfd,
   0x01, 0x00, 0x22, 0x00, 0x00, 0x00, 0x80, 0x00, 0xc0, 0xfd, 0x01, 0x00,
   0x62, 0x00, 0x00, 0x00, 0x40, 0x00, 0xc0, 0xf9, 0x00, 0x00, 0x02, 0x00,
   0x00, 0x00, 0x63, 0x00, 0xc0, 0x73, 0x00, 0x00, 0x06, 0x00, 0x00, 0x00,
   0x7f, 0x00, 0x80, 0x03, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x3c, 0x00,
   0x80, 0x0f, 0x00, 0x00, 0x04, 0x00, 0x00, 0x60, 0x38, 0x00, 0x00, 0x1e,
   0x00, 0x00, 0x02, 0x00, 0x00, 0xf0, 0x1f, 0x00, 0x00, 0x00, 0x00, 0x00,
   0x00, 0x00, 0x00, 0x98, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
   0x00, 0x00, 0x00, 0x00, 0x00, 0xe0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
   0x00, 0x00, 0x00, 0x20, 0x80, 0x01, 0x00, 0x04, 0x00, 0x00, 0x0c, 0x00,
   0x00, 0x20, 0x40, 0x00, 0x00, 0x04, 0x08, 0x00, 0x0c, 0x18, 0x00, 0x20,
   0x7e, 0x00, 0x00, 0x04, 0x08, 0x00, 0x0c, 0x18, 0x00, 0x20, 0x40, 0x00,
   0x00, 0x04, 0x08, 0x00, 0xec, 0x1b, 0xe0, 0x3f, 0x40, 0x00, 0x00, 0x04,
   0x08, 0x00, 0xec, 0x1b, 0x00, 0x20, 0x00, 0x00, 0x7f, 0x04, 0x09, 0x00,
   0xec, 0x1b, 0x00, 0x20, 0x00, 0x00, 0x00, 0xfc, 0x09, 0x00, 0x0c, 0x18,
   0x00, 0x20, 0x00, 0x18, 0x00, 0xfc, 0x0f, 0x00, 0x0c, 0x00, 0x08, 0x20,
   0x00, 0x04, 0x00, 0x07, 0x6f, 0x00, 0x00, 0x00, 0x08, 0x20, 0x00, 0x04,
   0x00, 0x07, 0x66, 0x00, 0x00, 0x00, 0x06, 0x20, 0x00, 0x00, 0x00, 0x03,
   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xe0, 0x00, 0x00,
   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x20, 0x80, 0x01, 0x00, 0x04,
   0x00, 0x00, 0x0c, 0x00, 0x00, 0x20, 0x40, 0x00, 0x00, 0x04, 0x08, 0x00,
   0x0c, 0x18, 0x00, 0x20, 0x7e, 0x00, 0x00, 0x04, 0x08, 0x00, 0x0c, 0x18,
   0x00, 0x20, 0x40, 0x00, 0x00, 0x04, 0x08, 0x00, 0xec, 0x1b, 0xe0, 0x3f,
   0x40, 0x00, 0x00, 0x04, 0x08, 0x00, 0xec, 0x1b, 0x00, 0x20, 0x00, 0x00,
   0x7f, 0x04, 0x09, 0x00, 0xec, 0x1b, 0x00, 0x20, 0x00, 0x00, 0x00, 0xfc,
   0x09, 0x00, 0x0c, 0x18, 0x3c, 0x20, 0x00, 0x00, 0x00, 0xfc, 0x0f, 0x00,
   0x0c, 0x00, 0x02, 0x20, 0x00, 0x00, 0x01, 0x07, 0x0f, 0x00, 0x00, 0x00,
   0x01, 0x20, 0x00, 0x60, 0x02, 0x07, 0x06, 0x00, 0x00, 0x00, 0x21, 0x20,
   0x00, 0x10, 0x02, 0x03, 0x80, 0x01, 0x00, 0x00, 0x21, 0x00, 0x00, 0x10,
   0x02, 0x00, 0x80, 0x01, 0x00, 0x00, 0x19, 0x00, 0x00, 0x00, 0x02, 0x00,
   0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
   0x00, 0x00, 0x00, 0x00, 0x00, 0xf0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
#else	sun	/*OWV3*/
   0x00, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xe0, 0x08,
   0x00, 0x00, 0x40, 0x00, 0x00, 0x70, 0x00, 0x00, 0x58, 0x00, 0x00, 0x00,
   0x40, 0x00, 0x00, 0xfa, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x80, 0x00,
   0x80, 0xfd, 0x01, 0x00, 0x24, 0x00, 0x00, 0x00, 0x80, 0x00, 0x80, 0xfd,
   0x01, 0x00, 0x22, 0x00, 0x00, 0x00, 0x80, 0x00, 0xc0, 0xfd, 0x01, 0x00,
   0x62, 0x00, 0x00, 0x00, 0x40, 0x00, 0xc0, 0xf9, 0x00, 0x00, 0x02, 0x00,
   0x00, 0x00, 0x63, 0x00, 0xc0, 0x73, 0x00, 0x00, 0x06, 0x00, 0x00, 0x00,
   0x7f, 0x00, 0x80, 0x03, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x3c, 0x00,
   0x80, 0x0f, 0x00, 0x00, 0x04, 0x00, 0x00, 0x60, 0x38, 0x00, 0x00, 0x1e,
   0x00, 0x00, 0x02, 0x00, 0x00, 0xf0, 0x1f, 0x00, 0x00, 0x00, 0x00, 0x00,
   0x00, 0x00, 0x00, 0x98, 0x07, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
   0x00, 0x00, 0x00, 0x00, 0x00, 0xe0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
   0x00, 0x00, 0x00, 0x20, 0x80, 0x01, 0x00, 0x04, 0x00, 0x00, 0x0c, 0x00,
   0x00, 0x20, 0x40, 0x00, 0x00, 0x04, 0x08, 0x00, 0x0c, 0x18, 0x00, 0x20,
   0x7e, 0x00, 0x00, 0x04, 0x08, 0x00, 0x0c, 0x18, 0x00, 0x20, 0x40, 0x00,
   0x00, 0x04, 0x08, 0x00, 0xec, 0x1b, 0xe0, 0x3f, 0x40, 0x00, 0x00, 0x04,
   0x08, 0x00, 0xec, 0x1b, 0x00, 0x20, 0x00, 0x00, 0x7f, 0x04, 0x09, 0x00,
   0xec, 0x1b, 0x00, 0x20, 0x00, 0x00, 0x00, 0xfc, 0x09, 0x00, 0x0c, 0x18,
   0x00, 0x20, 0x00, 0x18, 0x00, 0xfc, 0x0f, 0x00, 0x0c, 0x00, 0x08, 0x20,
   0x00, 0x04, 0x00, 0x07, 0x6f, 0x00, 0x00, 0x00, 0x08, 0x20, 0x00, 0x04,
   0x00, 0x07, 0x66, 0x00, 0x00, 0x00, 0x06, 0x20, 0x00, 0x00, 0x00, 0x03,
   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xe0, 0x00, 0x00,
   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x20, 0x80, 0x01, 0x00, 0x04,
   0x00, 0x00, 0x0c, 0x00, 0x00, 0x20, 0x40, 0x00, 0x00, 0x04, 0x08, 0x00,
   0x0c, 0x18, 0x00, 0x20, 0x7e, 0x00, 0x00, 0x04, 0x08, 0x00, 0x0c, 0x18,
   0x00, 0x20, 0x40, 0x00, 0x00, 0x04, 0x08, 0x00, 0xec, 0x1b, 0xe0, 0x3f,
   0x40, 0x00, 0x00, 0x04, 0x08, 0x00, 0xec, 0x1b, 0x00, 0x20, 0x00, 0x00,
   0x7f, 0x04, 0x09, 0x00, 0xec, 0x1b, 0x00, 0x20, 0x00, 0x00, 0x00, 0xfc,
   0x09, 0x00, 0x0c, 0x18, 0x00, 0x20, 0x00, 0xf0, 0x00, 0xfc, 0x0f, 0x00,
   0x0c, 0x00, 0x00, 0x20, 0x00, 0x08, 0x01, 0x07, 0x0f, 0x00, 0x00, 0x00,
   0x00, 0x20, 0x00, 0x64, 0x02, 0x07, 0x06, 0x00, 0x00, 0x00, 0x20, 0x20,
   0x00, 0x14, 0x02, 0x03, 0x80, 0x01, 0x00, 0x00, 0x20, 0x00, 0x00, 0x14,
   0x02, 0x00, 0x80, 0x01, 0x00, 0x00, 0x18, 0x00, 0x00, 0x04, 0x02, 0x00,
   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08, 0x01, 0x00, 0x00, 0x00,
   0x00, 0x00, 0x00, 0x00, 0x00, 0xf0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
#endif	sun	/*OWV3*/

#define checks_width 28
#define checks_height 13
static unsigned char checks_bits[] = {
   0x00, 0x20, 0x00, 0x00, 0x00, 0x18, 0x80, 0x01, 0x00, 0xcc, 0xff, 0x00,
   0x00, 0xc6, 0x7f, 0x02, 0x00, 0xc3, 0x3f, 0x03, 0x8c, 0xc3, 0x1c, 0x01,
   0xde, 0x41, 0x88, 0x01, 0xff, 0x01, 0x80, 0x01, 0xfe, 0x40, 0xc0, 0x01,
   0xfc, 0xc0, 0xc0, 0x01, 0x78, 0xc0, 0xe1, 0x01, 0x70, 0xc0, 0xe3, 0x01,
   0x20, 0xc0, 0xf7, 0x01};

#ifdef	sun	/*OWV3*/

#define droptarget_width 18
#define droptarget_height 24
static unsigned char droptarget_bits[] = {
   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
   0x00, 0x00, 0x00, 0xf0, 0x3f, 0x00, 0x00, 0x00, 0x00, 0xf0, 0x3f, 0x00,
   0x00, 0x00, 0x00, 0xf0, 0x3f, 0x00, 0x00, 0x00, 0x00, 0xf0, 0x3f, 0x00,
   0x00, 0x00, 0x00, 0xf0, 0x3f, 0x00, 0x00, 0x00, 0x00, 0xf0, 0x3f, 0x00,
   0x00, 0x00, 0x00, 0xf0, 0x3f, 0x00, 0x00, 0x00, 0x00, 0xf0, 0x3f, 0x00,
   0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

/*
 * Default values for {2D, 3D} sizes.  These are correct for the 12 pt. scale.
 */

static  Dimension dfltWidthAbbrMenuB[] = {17, 16};
static  Dimension dfltHeightAbbrMenuB[] = {16, 15};

static  Dimension dfltDownMenuMWidth[] = {9, 9};
static  Dimension dfltDownMenuMHeight[] = {9, 9};

static  Dimension dfltRightMenuMWidth[] = {9, 9};
static  Dimension dfltRightMenuMHeight[] = {9, 9};

static  Dimension dfltMenuMPad[] = {8, 8};

static  Dimension dfltWidthRectBut[] = {12, 12};
static  Dimension dfltHeightRectBut[] = {8, 8};

static  Dimension dfltWidthSliderA[] = {6, 6};
static  Dimension dfltHeightSliderA[] = {11, 11};

static  Dimension dfltWidthSliderE[] = {11, 10};
static  Dimension dfltHeightSliderE[] = {16, 15};

static  Dimension dfltSliderGap[] = {3, 3};

static  Dimension dfltWidthScrollBA[] = {15, 15};
static  Dimension dfltHeightScrollBA[] = {6, 6};

static  Dimension dfltHeightScrollBE[] = {47, 47};

static  Dimension dfltHeightAbbrScrollBE[] = {32, 32};

static  Dimension dfltWidthScrollCable[] = {3, 3};

static  Dimension dfltWidthDropTarget[] = {16, 16};
static  Dimension dfltHeightDropTarget[] = {21, 21};

static  Dimension dfltStrokeDropTarget[] = {3, 3};

#endif	sun	/*OWV3*/

/* Calculate the points within the ring defining the maximum vertical and
 * horizontal extents of the interior.  This point is inset 1 point from
 * the ring.
 */

static void
interiorPosition (pDev, ul, lr, pOrigX, pOrigY, pCornerX, pCornerY)
    _OlgDevice	*pDev;
    _OlgDesc	*ul, *lr;
    char	*pOrigX, *pOrigY, *pCornerX, *pCornerY;
{
    int			yOffset;
    unsigned char	*pData;
    unsigned		edge;

    /* Find the lowest point in the top of the ring. */
    pData = ul->pData + (ul->height << 1) + 1;
    edge = ul->width - 1;
    for (yOffset = ul->height; --yOffset >= 0; )
    {
	pData -= 2;
	if (*pData == edge)
	    break;
    }
    *pOrigY = yOffset + pDev->verticalStroke + 1;
    if (*pOrigY >= (int) ul->height)
	*pOrigX = ul->pData [((ul->height - 1) << 1) + 1] +
	    pDev->horizontalStroke + 1;
    else
	*pOrigX = ul->pData [(*pOrigY << 1) + 1] + pDev->horizontalStroke + 1;

    /* Find the highest point in the bottom of the ring. */
    pData = lr->pData;
    for (yOffset = 0; yOffset < (int) lr->height; yOffset++, pData += 2)
    {
	if (*pData == 0)
	    break;
    }
    *pCornerY = yOffset - pDev->verticalStroke;
    if (*pCornerY <= 0)
	*pCornerX = lr->width - (lr->pData [0] - pDev->horizontalStroke);
    else
	*pCornerX = lr->width - (lr->pData [(*pCornerY - 1) << 1] -
				 pDev->horizontalStroke);
    *pCornerY = lr->height - *pCornerY;
}

/* Determine the normal width of a line for a particular scale */

static void
OlgGetStrokeWidth (pDev)
    register _OlgDevice	*pDev;
{
    /* The width of a stroke depends on the scale, but we are going to
     * be lazy here and use 1 pt.  This is the correct value for the
     * 12 point scale.
     */

    pDev->horizontalStroke = OlScreenPointToPixel(OL_HORIZONTAL, 1, pDev->scr);
    if (pDev->horizontalStroke < 1)
	pDev->horizontalStroke = 1;
    pDev->verticalStroke = OlScreenPointToPixel(OL_VERTICAL, 1, pDev->scr);
    if (pDev->verticalStroke < 1)
	pDev->verticalStroke = 1;
}

/* Determine the base name of the correct arc and bitmap files to use
 * for this screen and scale.  Extract the name from the scale mapping
 * file that correspondes to the best match of resolution and scale.
 */

static char *
readScaleMap (fileName, hRes, vRes, scale)
    char	*fileName;
    unsigned	hRes, vRes, scale;
{
    FILE	*mapFile;
    char	*bestMatch;
    unsigned long	error, newError;
    char	buf [81];

    if (!(mapFile = fopen (fileName, "r")))
    {
	sprintf (buf, "Could not open scale mapping file:  %s", fileName);
	OlWarning (buf);
	return (char *) 0;
    }

    /* Read the file.  Use a least squares error to determine the best match */
    bestMatch = (char *) 0;
    error = ~0;
    while (True)
    {
	int	matched;
	unsigned	hR, vR, sc;

	matched = fscanf (mapFile, "%u%u%u%80s", &hR, &vR, &sc, buf);
	if (matched == EOF)
	    break;

	if (matched != 4)
	{
	    sprintf (buf, "Scale mapping file is corrupted:  %s", fileName);
	    OlWarning (buf);
	    if (bestMatch)
		XtFree (bestMatch);
	    bestMatch = (char *) 0;
	    break;
	}

	newError = (hR - hRes) * (hR - hRes) + (vR - vRes) * (vR - vRes) +
	    (sc - scale) * (sc - scale);
	if (newError < error)
	{
	    error = newError;
	    if (bestMatch)
		XtFree (bestMatch);
	    bestMatch = (char *) XtMalloc (strlen (buf) + 1);
	    strcpy (bestMatch, buf);
	}
    }

    fclose (mapFile);

    /* Check for builtin keyword */
    if (bestMatch && strcmp (bestMatch, "builtin") == 0)
	bestMatch = (char *) 0;

    return bestMatch;
}


static void
badFile (name)
    char	*name;
{
    char	buf [80];

    sprintf (buf, "Arc description file is corrupted:  %s", name);
    OlWarning (buf);
}

static void
BadVersion (name, imajor, iminor)
    char	*name;
    int		imajor, iminor;
{
    char	buf [150];

    sprintf (buf, "Version numbers in Arc description file (%d, %d) are incompatible with current library (%d, %d):  %s",
	imajor, iminor, SCALEMAP_MAJOR, SCALEMAP_MINOR, name);
    OlWarning (buf);
}


/* Read a single description for the file.  Return True if hunky-dorey. */

static Boolean
readDesc (arcFile, name, pDesc)
    FILE	*arcFile;
    char	*name;
    _OlgDesc	*pDesc;
{
    register	i;
    unsigned	width, height;
    unsigned	start, end;
    unsigned char	*pData;

    if (fscanf (arcFile, "%u%u", &width, &height) != 2)
    {
	badFile (name);
	return False;
    }

    pDesc->width = width;
    pDesc->height = height;
    pDesc->pData = (unsigned char *) XtMalloc (height * 2);
    for (pData=pDesc->pData,i=0; i<height; i++)
    {
	int	w, h;

	if ((fscanf (arcFile, "%u%u", &start, &end) != 2) || start > end ||
	    end >= width)
	{
	    badFile (name);
	    fclose (arcFile);
	    return False;
	}

	*pData++ = start;
	*pData++ = end;
    }
    return True;
}

/* Read arc descriptions from file.  Return True if everything went OK. */

static Boolean
readArcs (pDev, fileName)
    register _OlgDevice	*pDev;
    char	*fileName;
{
    FILE	*arcFile;
    int		imajor, iminor;
    char	buf [80];

    if (!(arcFile = fopen (fileName, "r")))
    {
	sprintf (buf, "Could not open arc description file:  %s", fileName);
	OlWarning (buf);
	return False;
    }

    /* Read the version number.  This code can't cope with anything other than
     * version 2.1.
     */
    if ((fscanf (arcFile, "%u%u", &imajor, &iminor) != 2) || imajor != SCALEMAP_MAJOR ||
#ifndef	sun	/*OWV3*/
	iminor != 1)
#else	sun	/*OWV3*/
	iminor != SCALEMAP_MINOR)
#endif	sun	/*OWV3*/
    {
	BadVersion (fileName, imajor, iminor);
	fclose (arcFile);
	return False;
    }

    /* Read the various arc descriptions */
    if (!readDesc (arcFile, fileName, &pDev->oblongB2UL)) return False;
    if (!readDesc (arcFile, fileName, &pDev->oblongB2UR)) return False;
    if (!readDesc (arcFile, fileName, &pDev->oblongB2LL)) return False;
    if (!readDesc (arcFile, fileName, &pDev->oblongB2LR)) return False;
    if (!readDesc (arcFile, fileName, &pDev->oblongB3UL)) return False;
    if (!readDesc (arcFile, fileName, &pDev->oblongB3UR)) return False;
    if (!readDesc (arcFile, fileName, &pDev->oblongB3LL)) return False;
    if (!readDesc (arcFile, fileName, &pDev->oblongB3LR)) return False;
    if (!readDesc (arcFile, fileName, &pDev->oblongDefUL)) return False;
    if (!readDesc (arcFile, fileName, &pDev->oblongDefUR)) return False;
    if (!readDesc (arcFile, fileName, &pDev->oblongDefLL)) return False;
    if (!readDesc (arcFile, fileName, &pDev->oblongDefLR)) return False;

    if (!readDesc (arcFile, fileName, &pDev->rect2UL)) return False;
    if (!readDesc (arcFile, fileName, &pDev->rect2UR)) return False;
    if (!readDesc (arcFile, fileName, &pDev->rect2LL)) return False;
    if (!readDesc (arcFile, fileName, &pDev->rect2LR)) return False;
    if (!readDesc (arcFile, fileName, &pDev->rect3UL)) return False;
    if (!readDesc (arcFile, fileName, &pDev->rect3UR)) return False;
    if (!readDesc (arcFile, fileName, &pDev->rect3LL)) return False;
    if (!readDesc (arcFile, fileName, &pDev->rect3LR)) return False;

    if (!readDesc (arcFile, fileName, &pDev->sliderVUL)) return False;
    if (!readDesc (arcFile, fileName, &pDev->sliderVUR)) return False;
    if (!readDesc (arcFile, fileName, &pDev->sliderVLL)) return False;
    if (!readDesc (arcFile, fileName, &pDev->sliderVLR)) return False;
    if (!readDesc (arcFile, fileName, &pDev->sliderHUL)) return False;
    if (!readDesc (arcFile, fileName, &pDev->sliderHUR)) return False;
    if (!readDesc (arcFile, fileName, &pDev->sliderHLL)) return False;
    if (!readDesc (arcFile, fileName, &pDev->sliderHLR)) return False;

    if (!readDesc (arcFile, fileName, &pDev->arrowUp)) return False;
    if (!readDesc (arcFile, fileName, &pDev->arrowDown)) return False;
    if (!readDesc (arcFile, fileName, &pDev->arrowLeft)) return False;
    if (!readDesc (arcFile, fileName, &pDev->arrowRight)) return False;
    if (!readDesc (arcFile, fileName, &pDev->arrowText)) return False;

#ifdef	sun	/*OWV3*/
    if (!readDesc (arcFile, fileName, &pDev->abbrevB2UL)) return False;
    if (!readDesc (arcFile, fileName, &pDev->abbrevB2UR)) return False;
    if (!readDesc (arcFile, fileName, &pDev->abbrevB2LL)) return False;
    if (!readDesc (arcFile, fileName, &pDev->abbrevB2LR)) return False;
    if (!readDesc (arcFile, fileName, &pDev->abbrevB3UL)) return False;
    if (!readDesc (arcFile, fileName, &pDev->abbrevB3UR)) return False;
    if (!readDesc (arcFile, fileName, &pDev->abbrevB3LL)) return False;
    if (!readDesc (arcFile, fileName, &pDev->abbrevB3LR)) return False;
#endif	sun	/*OWV3*/

    fclose (arcFile);
    return True;
}

/* Get the name of the file where the arc descriptions or bitmaps
 * live.  Return 0 if we should use the compiled-in versions; otherwise,
 * return a pointer to the path.  The path is derived by taking the device
 * resolution and user scale and looking up the best match in the scale
 * mapping file.  The base file name associated with the best match has
 * an extension added to get the name of the file containing the description.
 * The OlScaleMap resource specifies the name of the scale mapping file.
 * If null, a default file is used.
 */

static char *
getPath (pDev, ext)
    _OlgDevice	*pDev;
    char	*ext;
{
    char	*mapName;
    Boolean	freeMapName = False;
    char	*fileName;
    unsigned	hRes, vRes;
    extern char	*getenv();

    /* Check the defaults file to see if user wants to override the path */
    if (!pDev->descPath)
    {
	hRes = DPI (WidthOfScreen (pDev->scr), WidthMMOfScreen (pDev->scr));
	vRes = DPI (HeightOfScreen (pDev->scr), HeightMMOfScreen (pDev->scr));

	mapName = _OlGetScaleMap (pDev->scr);
	if (!mapName)
	{
	    /* no path has been specified.  If the resolution of the device
	     * is the same as the compiled in defaults, use them.
	     */
	    if (hRes == DFLT_H_DPI && vRes == DFLT_V_DPI &&
		pDev->scale == DFLT_SCALE)
		return (char *) 0;

	    /* 
	     * if $OPENWINHOME is set look for scale.map file in
	     * $OPENWINHOME/lib/Xol
	     * else look in /usr/X/lib/Xol
	     */
	    if (getenv("OPENWINHOME")) {
		mapName = CONCAT(getenv("OPENWINHOME"), "/lib/Xol/scale.map");
		freeMapName = True;
	    }
	    else
	    	mapName = DFLT_MAP;
	}

	pDev->descPath = readScaleMap (mapName, hRes, vRes, pDev->scale);
	if (freeMapName) XtFree(mapName);
	if (!pDev->descPath)
	    return (char *) 0;
    }

	/* 
	 * Make a copy of the description path and append the extension.
	 * If the description path doesn't begin with a "/" prepend OPENWINHOME
	 */
	if (pDev->descPath[0] != '/' && getenv("OPENWINHOME")) {
		fileName = (char* ) XtMalloc(strlen(getenv("OPENWINHOME")) +
			strlen("/lib/Xol/") + strlen(pDev->descPath) +
			strlen(ext) + 1);
		strcpy(fileName, getenv("OPENWINHOME"));
		strcat(fileName, "/lib/Xol/");
		strcat(fileName, pDev->descPath);
		strcat(fileName, ext);
	} else {
		
		fileName = (char* ) XtMalloc(strlen(pDev->descPath) +
			strlen(ext) + 1);
		strcpy(fileName, pDev->descPath);
		strcat(fileName, ext);
	}

	return fileName;
}

/* Load the descriptions of curves used for a given screen and scale.  If
 * the resolution and scale correspondes to the compiled-in defaults, use
 * them. otherwise read the descriptions from a file.
 */

static void
OlgGetArcs (pDev)
    _OlgDevice	*pDev;
{
    char	*path;
    char	useDefaults;

    /* If we are using the defaults, and the scale and resolution happen
     * to correspond to the compiled in defaults, then simply use them.
     */
    if (!(path = getPath (pDev, ".arc")))
	useDefaults = True;
    else
    {
	/* Read the arcs from a file */
	if (readArcs (pDev, path))
	    useDefaults = False;
	else
	    useDefaults = True;		/* read failed */
	XtFree (path);
    }

    if (useDefaults)
    {
#define	ASSIGN_DFLT(mem,val)	((pDev->mem.pData ? \
				 XtFree (pDev->mem.pData), 0 : 0), \
				 pDev->mem = val)
	ASSIGN_DFLT (oblongB2UL, dfltOblongB2UL);
	ASSIGN_DFLT (oblongB2UR, dfltOblongB2UR);
	ASSIGN_DFLT (oblongB2LL, dfltOblongB2LL);
	ASSIGN_DFLT (oblongB2LR, dfltOblongB2LR);
	ASSIGN_DFLT (oblongB3UL, dfltOblongB3UL);	/* 3-D corners */
	ASSIGN_DFLT (oblongB3UR, dfltOblongB3UR);
	ASSIGN_DFLT (oblongB3LL, dfltOblongB3LL);
	ASSIGN_DFLT (oblongB3LR, dfltOblongB3LR);
	ASSIGN_DFLT (oblongDefUL, dfltOblongDefUL);	/* default ring */
	ASSIGN_DFLT (oblongDefUR, dfltOblongDefUR);	/* (2- and 3-D) */
	ASSIGN_DFLT (oblongDefLL, dfltOblongDefLL);
	ASSIGN_DFLT (oblongDefLR, dfltOblongDefLR);

	ASSIGN_DFLT (rect2UL, dfltRect2UL);	/* 2-D small radius corners */
	ASSIGN_DFLT (rect2UR, dfltRect2UR);
	ASSIGN_DFLT (rect2LL, dfltRect2LL);
	ASSIGN_DFLT (rect2LR, dfltRect2LR);
	ASSIGN_DFLT (rect3UL, dfltRect3UL);	/* 3-D small corners*/
	ASSIGN_DFLT (rect3UR, dfltRect3UR);
	ASSIGN_DFLT (rect3LL, dfltRect3LL);
	ASSIGN_DFLT (rect3LR, dfltRect3LR);

	ASSIGN_DFLT (sliderVUL, dfltSliderVUL);	/* vertical slider */
	ASSIGN_DFLT (sliderVUR, dfltSliderVUR);
	ASSIGN_DFLT (sliderVLL, dfltSliderVLL);
	ASSIGN_DFLT (sliderVLR, dfltSliderVLR);
	ASSIGN_DFLT (sliderHUL, dfltSliderHUL);	/* horizontal slider */
	ASSIGN_DFLT (sliderHUR, dfltSliderHUR);
	ASSIGN_DFLT (sliderHLL, dfltSliderHLL);
	ASSIGN_DFLT (sliderHLR, dfltSliderHLR);

	ASSIGN_DFLT (arrowUp, dfltArrowUp);	/* miscellaneous arrows */
	ASSIGN_DFLT (arrowDown, dfltArrowDown);
	ASSIGN_DFLT (arrowLeft, dfltArrowLeft);
	ASSIGN_DFLT (arrowRight, dfltArrowRight);
	ASSIGN_DFLT (arrowText, dfltArrowText);
#ifdef	sun	/*OWV3*/

	ASSIGN_DFLT (abbrevB2UL, dfltAbbrevB2UL);	/* 2-D abbrev menu button corners */
	ASSIGN_DFLT (abbrevB2UR, dfltAbbrevB2UR);
	ASSIGN_DFLT (abbrevB2LL, dfltAbbrevB2LL);
	ASSIGN_DFLT (abbrevB2LR, dfltAbbrevB2LR);
	ASSIGN_DFLT (abbrevB3UL, dfltAbbrevB3UL);	/* 3-D abbrev menu button corners*/
	ASSIGN_DFLT (abbrevB3UR, dfltAbbrevB3UR);
	ASSIGN_DFLT (abbrevB3LL, dfltAbbrevB3LL);
	ASSIGN_DFLT (abbrevB3LR, dfltAbbrevB3LR);
#endif	sun	/*OWV3*/
    }
}

#ifdef	sun	/*OWV3*/

/* Read a single description for the file.  Return True if hunky-dorey. */

static Boolean
readSizeDesc (sizeFile, name, pSize, pDev)
    FILE	*sizeFile;
    char	*name;
    Dimension	*pSize;
    _OlgDevice	*pDev;
{
    unsigned	twoD, threeD;

    if (fscanf (sizeFile, "%u%u", &twoD, &threeD) != 2)
    {
	badFile (name);
	return False;
    }

    if (OlgIs3d(pDev->scr))
	*pSize = threeD;
    else
    	*pSize = twoD;
 
    return True;
}

/* Read size descriptions from file.  Return True if everything went OK. */

static Boolean
readSizes (pDev, fileName)
    register _OlgDevice	*pDev;
    char	*fileName;
{
    FILE	*sizeFile;
    int		imajor, iminor;
    char	buf [80];

    if (!(sizeFile = fopen (fileName, "r")))
    {
	sprintf (buf, "Could not open size description file:  %s", fileName);
	OlWarning (buf);
	return False;
    }

    /* Read the version number.  This code can't cope with anything other than
     * version 2.1.
     */
    if ((fscanf (sizeFile, "%u%u", &imajor, &iminor) != 2) || imajor != SCALEMAP_MAJOR ||
	iminor != SCALEMAP_MINOR)
    {
	BadVersion (fileName, imajor, iminor);
	fclose (sizeFile);
	return False;
    }

    /* Read the various size descriptions */
    if (!readSizeDesc (sizeFile, fileName, &pDev->widthAbbrMenuB, pDev))
	 return False;
    if (!readSizeDesc (sizeFile, fileName, &pDev->heightAbbrMenuB, pDev))
	return False;

    if (!readSizeDesc (sizeFile, fileName, &pDev->downMenuMWidth, pDev))
	return False;
    if (!readSizeDesc (sizeFile, fileName, &pDev->downMenuMHeight, pDev))
	return False;

    if (!readSizeDesc (sizeFile, fileName, &pDev->rightMenuMWidth, pDev))
	return False;
    if (!readSizeDesc (sizeFile, fileName, &pDev->rightMenuMHeight, pDev))
	return False;

    if (!readSizeDesc (sizeFile, fileName, &pDev->menuMPad, pDev))
	return False;

    if (!readSizeDesc (sizeFile, fileName, &pDev->widthRectBut, pDev))
	return False;
    if (!readSizeDesc (sizeFile, fileName, &pDev->heightRectBut, pDev))
	return False;

    if (!readSizeDesc (sizeFile, fileName, &pDev->widthSliderA, pDev))
	return False;
    if (!readSizeDesc (sizeFile, fileName, &pDev->heightSliderA, pDev))
	return False;

    if (!readSizeDesc (sizeFile, fileName, &pDev->widthSliderE, pDev))
	return False;
    if (!readSizeDesc (sizeFile, fileName, &pDev->heightSliderE, pDev))
	return False;

    if (!readSizeDesc (sizeFile, fileName, &pDev->sliderGap, pDev))
	return False;

    if (!readSizeDesc (sizeFile, fileName, &pDev->widthScrollBA, pDev))
	return False;
    if (!readSizeDesc (sizeFile, fileName, &pDev->heightScrollBA, pDev))
	return False;

    if (!readSizeDesc (sizeFile, fileName, &pDev->heightScrollBE, pDev))
	return False;

    if (!readSizeDesc (sizeFile, fileName, &pDev->heightAbbrScrollBE, pDev))
	return False;
    if (!readSizeDesc (sizeFile, fileName, &pDev->widthScrollCable, pDev))
	return False;

    if (!readSizeDesc (sizeFile, fileName, &pDev->widthDropTarget, pDev))
	return False;
    if (!readSizeDesc (sizeFile, fileName, &pDev->heightDropTarget, pDev))
	return False;
    if (!readSizeDesc (sizeFile, fileName, &pDev->strokeDropTarget, pDev))
	return False;

    fclose (sizeFile);
    return True;
}

/* Load the point sizes of various objects for a given screen and scale.  If
 * the resolution and scale correspondes to the compiled-in defaults, use
 * them. otherwise read the descriptions from a file.
 *
 * Note we do not just match based on the scale because readScaleMap() does a best fit
 * based on resolution and scale and we want to pick up the point size
 * associated with whatever files readScaleMap() picks up even thought it might 
 * not be the specified point size.
 */

static void
OlgGetSizes (pDev)
    _OlgDevice	*pDev;
{
    char	*path;
    char	useDefaults;

    /* If we are using the defaults, and the scale and resolution happen
     * to correspond to the compiled in defaults, then simply use them.
     */
    if (!(path = getPath (pDev, ".sz")))
	useDefaults = True;
    else
    {
	/* Read the sizes from a file */
	if (readSizes (pDev, path))
	    useDefaults = False;
	else
	    useDefaults = True;		/* read failed */
	XtFree (path);
    }

    if (useDefaults)
    {
#define	ASSIGN_SIZE_DFLT(mem, val)	(pDev->mem = val[OlgIs3d(pDev->scr)])

	/* abbrev menu buttons */
	ASSIGN_SIZE_DFLT (widthAbbrMenuB, dfltWidthAbbrMenuB);
	ASSIGN_SIZE_DFLT (heightAbbrMenuB, dfltHeightAbbrMenuB);

	ASSIGN_SIZE_DFLT (downMenuMWidth, dfltDownMenuMWidth);
	ASSIGN_SIZE_DFLT (downMenuMHeight, dfltDownMenuMHeight);

	ASSIGN_SIZE_DFLT (rightMenuMWidth, dfltRightMenuMWidth);
	ASSIGN_SIZE_DFLT (rightMenuMHeight, dfltRightMenuMHeight);

	ASSIGN_SIZE_DFLT (menuMPad, dfltMenuMPad);

	ASSIGN_SIZE_DFLT (widthRectBut, dfltWidthRectBut);
	ASSIGN_SIZE_DFLT (heightRectBut, dfltHeightRectBut);

	ASSIGN_SIZE_DFLT (widthSliderA, dfltWidthSliderA);
	ASSIGN_SIZE_DFLT (heightSliderA, dfltHeightSliderA);

	ASSIGN_SIZE_DFLT (widthSliderE, dfltWidthSliderE);
	ASSIGN_SIZE_DFLT (heightSliderE, dfltHeightSliderE);

	ASSIGN_SIZE_DFLT (sliderGap, dfltSliderGap);

	ASSIGN_SIZE_DFLT (widthScrollBA, dfltWidthScrollBA);
	ASSIGN_SIZE_DFLT (heightScrollBA, dfltHeightScrollBA);

	ASSIGN_SIZE_DFLT (heightScrollBE, dfltHeightScrollBE);

	ASSIGN_SIZE_DFLT (heightAbbrScrollBE, dfltHeightAbbrScrollBE);

	ASSIGN_SIZE_DFLT (widthScrollCable, dfltWidthScrollCable);

	ASSIGN_SIZE_DFLT (widthDropTarget, dfltWidthDropTarget);
	ASSIGN_SIZE_DFLT (heightDropTarget, dfltHeightDropTarget);

	ASSIGN_SIZE_DFLT (strokeDropTarget, dfltStrokeDropTarget);
    }
}

/* Update Sizes
 *
 * This routine is called when the visuals mode is initialized or changed
 * between 2D and 3D.  It goes throught the list of pDev structures and 
 * updates the size variables.
 */

_OlgUpdateSizes ()
{
	register _OlgDevice	*pDev;		/* ptr to device structure */

	for (pDev=_OlgDeviceHead; pDev; pDev=pDev->next)
		OlgGetSizes (pDev);
}
#endif	sun	/*OWV3*/

/* Get Device Data
 *
 * Create a Device structure (if one for the requested resolution and scale
 * does not already exist) and initialize it.  The arc descriptions are
 * initialized immediately; bitmap initialization is deferred until needed.
 * Use compiled in versions where reasonable, otherwise, try to read the
 * arc descriptions from a file.  If the read fails, use the compiled-in
 * defaults.
 */

_OlgDevice *
_OlgGetDeviceData (w, scale)
    Widget	w;
    int		scale;
{
    register Screen	*scr = XtScreenOfObject(w);
    register _OlgDevice	*pDev;		/* ptr to device structure */
    XGCValues	GCvalues;		/* initial gc values */
    XColor	grayColor;		/* medium gray */
    Colormap	cmap;			/* Object's colormap */
    Pixmap	pixmap;			/* Used in GC creation */
    char	tmp;			/* garbage value */

    cmap = OlColormapOfObject(w);

    /* Check if the structure we need has already been allocated. */
    /* The pDev structures are now cached on screen, scale and colormap */
    /* This implicitly caches on resolution and depth too - */
    /*    same screen implies same resolution */
    /*    same colormap (per screen) implies same depth */
    for (pDev=_OlgDeviceHead; pDev; pDev=pDev->next)
    {
	if (pDev->scr == scr && pDev->scale == scale && pDev->cmap == cmap)
	{
	    pDev->refCnt++;
	    return pDev;
	}
    }

    /* Allocate new structure and put it at the head of the list. */
    pDev = (_OlgDevice *) XtCalloc (1, sizeof (_OlgDevice));
    pDev->next = _OlgDeviceHead;
    _OlgDeviceHead = pDev;
    pDev->refCnt = 1;

    /* Initialize all non-pixmap fields (well, OK, initialize
     * the stipples, too)
     */
    pDev->scr = scr;
    pDev->scale = scale;
    pDev->cmap = cmap;
    pDev->depth = OlDepthOfObject(w);
    pDev->threed = OlgIs3d(XtScreenOfObject(w));

    OlgGetStrokeWidth (pDev);

    pDev->busyStipple = XCreateBitmapFromData (DisplayOfScreen (scr),
	       RootWindowOfScreen (scr), busy_bits, busy_width, busy_height);

    pDev->inactiveStipple = XCreateBitmapFromData (DisplayOfScreen (scr),
	       RootWindowOfScreen (scr), (char *) inactive_bits,
	       inactive_width, inactive_height);

    if (!pDev->busyStipple || !pDev->inactiveStipple)
    {
	OlError ("_OlgGetDeviceData:  Can't create stipple bitmaps");
    }

    grayColor.red = grayColor.green = grayColor.blue = 32768;
    grayColor.flags = DoRed | DoGreen | DoBlue;
    if (!XAllocColor (DisplayOfScreen (scr), OlColormapOfObject(w),
		      &grayColor))
    {
	OlError ("Can't allocate gray pixel");
    }

    /* We need a Drawable for the calls to XCreateGC().
     * However, the widget is *probably* not yet realized, so we cannot
     * use XtWindow(w).
     * The drawable passed to XCreateGC() is only used to indicate depth, so
     * we create and use a tiny pixmap with the same depth as w.
     * Note the drawable to XCreatePixmap is the RootWindowOfScreen, as
     * this drawable is only used to indicate screen !!
     */
    pixmap = XCreatePixmap(DisplayOfScreen(scr), RootWindowOfScreen(scr),
			   1, 1, OlDepthOfObject(w));

    GCvalues.foreground = OlWhitePixel (w);
    pDev->whiteGC = XCreateGC (DisplayOfScreen (scr), pixmap,
			       GCForeground, &GCvalues);

    GCvalues.stipple = pDev->inactiveStipple;
    GCvalues.fill_style = FillStippled;
    pDev->lightGrayGC = XCreateGC (DisplayOfScreen (scr), pixmap,
				   GCForeground|GCStipple|GCFillStyle,
				   &GCvalues);

    GCvalues.foreground = OlBlackPixel (w);
    pDev->dimGrayGC = XCreateGC (DisplayOfScreen (scr),
				 pixmap,
				 GCForeground|GCStipple|GCFillStyle,
				 &GCvalues);

    GCvalues.stipple = pDev->busyStipple;
    pDev->busyGC = XCreateGC (DisplayOfScreen (scr), pixmap,
			      GCForeground|GCStipple|GCFillStyle, &GCvalues);

    pDev->blackGC = XCreateGC (DisplayOfScreen (scr), pixmap,
			       GCForeground, &GCvalues);

    GCvalues.foreground = grayColor.pixel;
    pDev->grayGC = XCreateGC (DisplayOfScreen (scr), pixmap,
			      GCForeground, &GCvalues);

    pDev->scratchGC = XCreateGC (DisplayOfScreen (scr), pixmap,
				 0, &GCvalues);

    XFreePixmap(DisplayOfScreen(scr), pixmap);

    if (!pDev->whiteGC || !pDev->lightGrayGC || !pDev->dimGrayGC ||
	!pDev->busyGC || !pDev->blackGC || !pDev->grayGC || !pDev->scratchGC)
    {
	OlError ("_OlgGetDeviceData:  Can't create GCs");
    }

    OlgGetArcs (pDev);

#ifdef	sun	/*OWV3*/
    OlgGetSizes (pDev);
#endif	sun	/*OWV3*/

    interiorPosition (pDev, &pDev->oblongDefUL, &pDev->oblongDefLR,
		      &tmp, &pDev->lblOrigY, &tmp, &pDev->lblCornerY);

    interiorPosition (pDev, &pDev->rect3UL, &pDev->rect3LR,
		      &pDev->rect3OrigX, &pDev->rect3OrigY,
		      &pDev->rect3CornerX, &pDev->rect3CornerY);

    interiorPosition (pDev, &pDev->rect2UL, &pDev->rect2LR,
		      &pDev->rect2OrigX, &pDev->rect2OrigY,
		      &pDev->rect2CornerX, &pDev->rect2CornerY);

    return pDev;
}

static void
_FreeDeviceData	OLARGLIST (( pDev, must_destroy ))
	OLARG( register _OlgDevice **,	pDev)
	OLGRA( Boolean, 		must_destroy)
{
	register _OlgDevice	*dev = *pDev;

#define	FREEGC(dev, gc)	XFreeGC(DisplayOfScreen((dev)->scr), (dev)->gc)

	 if (--(dev->refCnt) == 0 || must_destroy) {
		FREEGC(dev, whiteGC);
		FREEGC(dev, blackGC);
		FREEGC(dev, grayGC);
		FREEGC(dev, busyGC);
		FREEGC(dev, lightGrayGC);
		FREEGC(dev, dimGrayGC);
		FREEGC(dev, scratchGC);
#undef	FREEGC

		XFreePixmap(DisplayOfScreen(dev->scr),
			    dev->busyStipple);
		XFreePixmap(DisplayOfScreen(dev->scr),
			    dev->inactiveStipple);

		if (dev->pushpin2D != (Pixmap)NULL) {
			XFreePixmap(DisplayOfScreen(dev->scr),
				    dev->pushpin2D);
		}
		if (dev->pushpin3D != (Pixmap)NULL) {
			XFreePixmap(DisplayOfScreen(dev->scr),
				    dev->pushpin3D);
		}
		if (dev->checks != (Pixmap)NULL) {
			XFreePixmap(DisplayOfScreen(dev->scr),
				    dev->checks);
		}
		if (dev->dropTarget != (Pixmap)NULL) {
			XFreePixmap(DisplayOfScreen(dev->scr),
				    dev->dropTarget);
		}

		if (dev->descPath != (char *)NULL)
			XtFree(dev->descPath);

#define	FreeIfAppropriate(field, dflt)					  \
		if (dev->field.pData != (unsigned char *)NULL &&  \
		    dev->field.pData != dflt.pData)		  \
			XtFree((char *)dev->field.pData)

		FreeIfAppropriate (oblongB2UL, dfltOblongB2UL);
		FreeIfAppropriate (oblongB2UR, dfltOblongB2UR);
		FreeIfAppropriate (oblongB2LL, dfltOblongB2LL);
		FreeIfAppropriate (oblongB2LR, dfltOblongB2LR);
		FreeIfAppropriate (oblongB3UL, dfltOblongB3UL);	
		FreeIfAppropriate (oblongB3UR, dfltOblongB3UR);
		FreeIfAppropriate (oblongB3LL, dfltOblongB3LL);
		FreeIfAppropriate (oblongB3LR, dfltOblongB3LR);
		FreeIfAppropriate (oblongDefUL, dfltOblongDefUL);	
		FreeIfAppropriate (oblongDefUR, dfltOblongDefUR);	
		FreeIfAppropriate (oblongDefLL, dfltOblongDefLL);
		FreeIfAppropriate (oblongDefLR, dfltOblongDefLR);

		FreeIfAppropriate (rect2UL, dfltRect2UL);	
		FreeIfAppropriate (rect2UR, dfltRect2UR);
		FreeIfAppropriate (rect2LL, dfltRect2LL);
		FreeIfAppropriate (rect2LR, dfltRect2LR);
		FreeIfAppropriate (rect3UL, dfltRect3UL);	
		FreeIfAppropriate (rect3UR, dfltRect3UR);
		FreeIfAppropriate (rect3LL, dfltRect3LL);
		FreeIfAppropriate (rect3LR, dfltRect3LR);

		FreeIfAppropriate (sliderVUL, dfltSliderVUL);	
		FreeIfAppropriate (sliderVUR, dfltSliderVUR);
		FreeIfAppropriate (sliderVLL, dfltSliderVLL);
		FreeIfAppropriate (sliderVLR, dfltSliderVLR);
		FreeIfAppropriate (sliderHUL, dfltSliderHUL);	
		FreeIfAppropriate (sliderHUR, dfltSliderHUR);
		FreeIfAppropriate (sliderHLL, dfltSliderHLL);
		FreeIfAppropriate (sliderHLR, dfltSliderHLR);

		FreeIfAppropriate (arrowUp, dfltArrowUp);	
		FreeIfAppropriate (arrowDown, dfltArrowDown);
		FreeIfAppropriate (arrowLeft, dfltArrowLeft);
		FreeIfAppropriate (arrowRight, dfltArrowRight);
		FreeIfAppropriate (arrowText, dfltArrowText);
#ifdef	sun	

		FreeIfAppropriate (abbrevB2UL, dfltAbbrevB2UL);	
		FreeIfAppropriate (abbrevB2UR, dfltAbbrevB2UR);
		FreeIfAppropriate (abbrevB2LL, dfltAbbrevB2LL);
		FreeIfAppropriate (abbrevB2LR, dfltAbbrevB2LR);
		FreeIfAppropriate (abbrevB3UL, dfltAbbrevB3UL);	
		FreeIfAppropriate (abbrevB3UR, dfltAbbrevB3UR);
		FreeIfAppropriate (abbrevB3LL, dfltAbbrevB3LL);
		FreeIfAppropriate (abbrevB3LR, dfltAbbrevB3LR);
#endif	sun	
#undef	FreeIfAppropriate

		*pDev = dev->next;	/* unchain */

		XtFree((char *)dev);
	}
}

void
_OlgFreeDeviceData OLARGLIST(( screen ))
	OLGRA(Screen *,	screen)
{
	register _OlgDevice	**pDev;	/* ptr to device structure */

	for (pDev = &_OlgDeviceHead; *pDev;) {
		if ((*pDev)->scr == screen)
			_FreeDeviceData(pDev, True);
		else
			 pDev = &((*pDev)->next);
	}
}

void
_OlgFreeDeviceDataRef OLARGLIST(( dev ))
	OLGRA(_OlgDevice *,	dev)
{
	register _OlgDevice	**pDev;	/* ptr to device structure */
	for (pDev = &_OlgDeviceHead; *pDev;) {
		if (*pDev == dev) {
			_FreeDeviceData(pDev, False);
			break;
		} else
			 pDev = &((*pDev)->next);
	}
}

/* Get bitmaps
 *
 * Get bitmaps for things that are not drawn using line segments, like
 * the pushpins.  The bitmap read is one of the following:
 *
 *	OLG_PUSHPIN_2D
 *	OLG_PUSHPIN_3D
 *	OLG_CHECKS
 *	OLG_DROPTARGET
 *
 * For a given type, all the variants of that type are stored in different
 * areas of the same bitmap.  For example, PUSHPIN_3D is a 3x3 matrix of
 * images stored in one bitmap.  The top row contains the pushed-in version
 * of the pin; the middle row contains the pulled-out version; and the bottom
 * row contains the default version.  For the three rows, the left image is
 * the light hightlights, the middle is the dark areas, and the right is the
 * interior.  The PUSHPIN_2D pushpin bitmap contains the 3 different pins:
 * in, out, and default.  The CHECKS bitmap contains a mask and the check.
 * Within a bitmap, each subimage is the same size.
 *
 * As with the arc descriptions, use compiled-in defaults where reasonable,
 * and read the bitmaps.
 */

void
_OlgGetBitmaps (scr, pInfo, bitmapType)
    Screen	*scr;
    OlgAttrs	*pInfo;
    unsigned	bitmapType;
{
    register _OlgDevice	*pDev = pInfo->pDev;
    char	*path;
    char	*extension;
    Pixmap	*pBitmap;
    char	useDefaults;
    Dimension	*pWidth, *pHeight;
    unsigned	bmapWidth, bmapHeight;
    unsigned char	*defaultData;
    Dimension	ignoreWidth, ignoreHeight;

    switch (bitmapType) {
    case OLG_PUSHPIN_2D:
	if (pDev->pushpin2D)
	    return;	/* we already loaded it */
	extension = ".p2";
	pBitmap = &pDev->pushpin2D;
	pWidth = &pDev->widthPushpin2D;
	pHeight = &pDev->heightPushpin2D;
	*pWidth = pushpin2d_width;
	*pHeight = pushpin2d_height;
	defaultData = pushpin2d_bits;
	break;

    case OLG_PUSHPIN_3D:
	if (pDev->pushpin3D)
	    return;	/* we already loaded it */
	extension = ".p3";
	pBitmap = &pDev->pushpin3D;
	pWidth = &pDev->widthPushpin3D;
	pHeight = &pDev->heightPushpin3D;
	*pWidth = pushpin3d_width;
	*pHeight = pushpin3d_height;
	defaultData = pushpin3d_bits;
	break;

    case OLG_CHECKS:
	if (pDev->checks)
	    return;	/* we already loaded it */
	extension = ".ck";
	pBitmap = &pDev->checks;
	pWidth = &pDev->widthChecks;
	pHeight = &pDev->heightChecks;
	*pWidth = checks_width;
	*pHeight = checks_height;
	defaultData = checks_bits;
	break;

    /*
     * The Drop Target is a special case cause
     * the default height and width of the Drop
     * Target is not necessary the height and
     * width of the bitmap.
     */
    case OLG_DROPTARGET:
	if (pDev->dropTarget)
	    return;	/* we already loaded it */
	extension = ".ds";
	pBitmap = &pDev->dropTarget;
	pWidth = &ignoreWidth;
	pHeight = &ignoreHeight;
	*pWidth = droptarget_width;
	*pHeight = droptarget_height;
	defaultData = droptarget_bits;
	break;

    default:
	OlError ("_OlgGetBitmaps:  invalid bitmap type.");
    }

    /* If we are using the defaults, and the scale and resolution happen
     * to correspond to the compiled in defaults, then simply use them.
     */
    if (!(path = getPath (pDev, extension)))
	useDefaults = True;
    else
    {
	/* Read the bitmap from a file.  First construct the complete name. */
	int	fake;

	if (XReadBitmapFile (DisplayOfScreen (scr), RootWindowOfScreen (scr),
			     path, &bmapWidth, &bmapHeight, pBitmap,
			     &fake, &fake) == BitmapSuccess)
	{
	    *pWidth = bmapWidth;
	    *pHeight = bmapHeight;
	    useDefaults = False;
	}
	else
	    useDefaults = True;		/* read failed */
	XtFree (path);
    }

    if (useDefaults)
	*pBitmap = XCreateBitmapFromData (DisplayOfScreen (scr),
					  RootWindowOfScreen (scr),
					  (char *) defaultData,
					  *pWidth, *pHeight);
}
