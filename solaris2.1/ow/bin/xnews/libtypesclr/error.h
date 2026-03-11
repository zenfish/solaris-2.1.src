#pragma ident "@(#)error.h	1.2 92/07/16 LIBTYPESCLR SMI"

/*
 *	from
 * error.h 2.1 90/01/18
 */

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



#define	S_OFLO	    	3
#define	S_UFLO	    	4
#define	GADDX_LO   	5
#define	GADDX_HI  	6
/*#define	G_OFLO	    	7*/
#define	LADDX_LO   	8
#define	LADDX_HI  	9
#define	L_OFLO	    	10
#define	END_OF_FILE 	11
#define	INV_OPERAND 	12
#define	INV_FONT 	13
#define	NO_FONT	    	14
#define	NO_SYMBOL   	15
#define	NO_SPACE    	16

extern void 	    	    f3_Error(	/* code */ );

#define	    CHECK(code,cond)	if (cond) f3_Error(code)

#ifdef FOLIO_DEBUG
extern char *showTAGS[];
extern void  showINIT(),showBEGINEXEC(),showENDEXEC();
#define	tagGMEM(p)	((objhead *)(p))->tag = showTAGS[0];
#define	tagARRAY(p)	((objhead *)(p))->tag = showTAGS[1];
#define	tagPROC(p)	((objhead *)(p))->tag = showTAGS[2];
#define	tagBLOCK(p)	((objhead *)(p))->tag = showTAGS[3];
#define	   DCHECK(code,cond)	if (cond) f3_Error(code)
#else
#define	showINIT()
#define	showTRACE(i,a)
#define	showBEGINEXEC(s,p)
#define	showENDEXEC()
#define	tagGMEM(p)
#define	tagARRAY(p)
#define	tagPROC(p)
#define	tagBLOCK(p)
#define	   DCHECK(code,cond)
#endif

