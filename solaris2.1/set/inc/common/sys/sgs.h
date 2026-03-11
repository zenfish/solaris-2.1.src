/*	Copyright (c) 1988 AT&T	*/
/*	Copyright (c) 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/* @(#)sgs.h	1.18 (Sun) 21 Jul 1992 */

#define SGS ""

#define PLU_PKG "C Development Set "
#define CPL_PKG "C Development Set "
#define SGU_PKG "C Development Set "
#define ACU_PKG "Enhanced Programming Utilities "
#define ESG_PKG "Enhanced Programming Utilities "
#define CPPT_PKG "Enhanced Programming Utilities "
#define COMPVERS "SPARCompilers 2.0.1"

#ifdef __STDC__
#define PLU_REL "(CDS) " COMPVERS " " "11 Jan 1993"
#define CPL_REL "(CDS) " COMPVERS " " "11 Jan 1993"
#define SGU_REL "(CDS) " COMPVERS  " " "11 Jan 1993"
#define ACU_REL "(EPU) " COMPVERS " " "11 Jan 1993"
#define ESG_REL "(EPU) " COMPVERS " " "11 Jan 1993"
#define CPPT_REL "(EPU)  " COMPVERS " " "11 Jan 1993"
#else
#define PLU_REL "(CDS) SPARCompilers 11 Jan 1993"
#define CPL_REL "(CDS) SPARCompilers 11 Jan 1993"
#define SGU_REL "(CDS) SPARCompilers 11 Jan 1993"
#define ACU_REL "(EPU) SPARCompilers 11 Jan 1993"
#define ESG_REL "(EPU) SPARCompilers 11 Jan 1993"
#define CPPT_REL "(EPU) SPARCompilers 11 Jan 1993"
#endif
