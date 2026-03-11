#ident "@(#)smc_plngrps.h 1.8 91/07/08 LIBSHAPES_DD_SPAM SMI"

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


/* The planegroup numbers are deliberately set to be the same as the mid xlut
   values for X, B, G, R.
   Additional planegroups come after. */

enum {
    PG_X=0,		/* Entire X Channel */
    PG_B,		/* Blue Channel */
    PG_G,		/* Green Channel */
    PG_R,		/* Red Channel */
    PG_BGR,		/* 24 Bit RGB color */
    PG_OVERLAY,		/* Some lower bits in X Channel  */
    PG_OVERLAY_PREP,	/* Remaining bits in X Channel  */
    PG_XBGR,		/* All 32 bits  */
    };

#define NUM_PGS		8	   /* number of plane groups */

#define PG_DEFAULT 	PG_R
#define PG_NON_DGA_8	PG_R
#define PG_DGA_8_0	PG_G
#define PG_DGA_8_1	PG_B
