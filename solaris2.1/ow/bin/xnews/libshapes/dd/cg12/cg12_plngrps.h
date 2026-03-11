#ident "@(#)cg12_plngrps.h	1.8 91/07/07 SHAPES/CG12 SMI"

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
  

enum {
    OVERLAY_PG,
    OVERLAY_E_PG,
    COLOR4_PG,
    COLOR8_PG,
    COLOR24_PG,
    WID_PG,
    WID2_PG,
    ZBUF_PG,
    NUM_PGS		/* number of plane groups */
    };

#define CG12_WID_8_ON		1
#define CG12_WID_24_ON		0
#define CG12_WID_A_ON		2
#define CG12_WID_B_ON		3
#define CG12_WID_ALT_ON		4
#define CG12_WID_4BIT_ON	8

/* ### delete this after the build system cg12reg.h reflects _HR */
#ifndef CG12_HR

#define	CG12_VOFF_OVERLAY_HR	0x00000000
#define	CG12_VOFF_ENABLE_HR	0x00030000
#define	CG12_VOFF_COLOR24_HR	0x00060000
#define	CG12_VOFF_COLOR8_HR	0x00660000
#define	CG12_VOFF_WID_HR	0x007e0000
#define	CG12_VOFF_ZBUF_HR	0x00960000
#define	CG12_VOFF_CTL_HR	0x00c60000
#define	CG12_VOFF_SHMEM_HR	0x00c62000
#define	CG12_FBCTL_SIZE_HR	CG12_VOFF_CTL_HR

#define	CG12_HPAGE_OVERLAY_HR	0xe00
#define	CG12_HPAGE_ENABLE_HR	0xe00
#define	CG12_HPAGE_24BIT_HR	0xa00
#define	CG12_HPAGE_8BIT_HR	0xa00
#define	CG12_HPAGE_WID_HR	0xe00
#define	CG12_HPAGE_ZBUF_HR	0x000
#endif
