#ident "@(#)hwc.h	23.3 91/07/07 SHAPES/CG6 SMI"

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


#ifndef _LEGO_HWC
#define _LEGO_HWC

/*
 * Transform Engine and Cursor Hardware Config (THC) defs and decls.
 */

typedef struct FHC
  {
   Sgn32 	fhc_CONFIG;	/* fhc register */
   Unsgn32	fhc_pad0[1023];

/* architecture/host-cpu specific hwd config register */
   Unsgn32	thc_CONFIG;
   Unsgn32 	thc_pad1[511];

/* Hardware Configuration Registers */
   Unsgn32 	thc_HS;		/* Horizontal Sync Start/End Register */
   Unsgn32 	thc_HSDVB;	/* horizontal Sync dur Vert Blank */
   Unsgn32 	thc_HD;		/* Horizontal Display Start/End Reg */
   Unsgn32 	thc_VS;		/* Vertical Sync Start/End Reg */
   Unsgn32 	thc_VD;		/* Vertical Display Start/End Reg */
   Unsgn32 	thc_REFRESH; 	/* Refresh Register */
   Unsgn32 	thc_MISC;	/* Misc. Register */
   Unsgn32 	thc_pad2[56];
   Unsgn32 	thc_ADDRESS;	/* Cursor address reg */

/* Cursor Data Registers (Plane A) */
   Unsgn32 	thc_CURSORA[32];/* thc_cursorA[0] is Top line,
				   thc_cursorA[31] is Bottom Line */
   Unsgn32 	thc_CURSORB[32];/* thc_cursorB[0] is Top line,
				   thc_cursorB[31] is Bottom Line */
  } LEGO_FHC;

typedef	LEGO_FHC	*FHC_PTR;


typedef struct THC
  {
   Sgn32 	fhc_CONFIG;	/* fhc register */
   Unsgn32	fhc_pad0[1023];

/* architecture/host-cpu specific hwd config register */
   Unsgn32	thc_CONFIG;
   Unsgn32 	thc_pad1[511];

/* Hardware Configuration Registers */
   Unsgn32 	thc_HS;		/* Horizontal Sync Start/End Register */
   Unsgn32 	thc_HSDVB;	/* horizontal Sync dur Vert Blank */
   Unsgn32 	thc_HD;		/* Horizontal Display Start/End Reg */
   Unsgn32 	thc_VS;		/* Vertical Sync Start/End Reg */
   Unsgn32 	thc_VD;		/* Vertical Display Start/End Reg */
   Unsgn32 	thc_REFRESH; 	/* Refresh Register */
   Unsgn32 	thc_MISC;	/* Misc. Register */
   Unsgn32 	thc_pad2[56];
   Unsgn32 	thc_ADDRESS;	/* Cursor address reg */

/* Cursor Data Registers (Plane A) */
   Unsgn32 	thc_CURSORA[32];/* thc_cursorA[0] is Top line,
				   thc_cursorA[31] is Bottom Line */
   Unsgn32 	thc_CURSORB[32];/* thc_cursorB[0] is Top line,
				   thc_cursorB[31] is Bottom Line */
  } LEGO_THC;

typedef LEGO_THC  	*THC_PTR;

/*
 * Macros for accessing the different FHC and THC registers.
 * For writing or reading any registers, we must go through the
 * software simulator 's function to update or obtain the value.
 */
 
#define THC_RD(thcptr, reg)	 (((THC_PTR)thcptr)->reg)
#define THC_ST(thcptr, reg, val) (((THC_PTR)thcptr)->reg = val)
#define THC_SET(thcptr, reg, val) (((THC_PTR)thcptr)->reg |= val)
#define THC_CLR(thcptr, reg, val) (((THC_PTR)thcptr)->reg &= ~((Unsgn32) (val)))

#define FHC_RD(fhcptr, reg)	 (((FHC_PTR) fhcptr)->reg)
#define FHC_ST(fhcptr, reg, val) ((((FHC_PTR) fhcptr)->reg) = val)
#define FHC_SET(fhcptr, reg, val) (((FHC_PTR)fhcptr)->reg |= val)
#define FHC_CLR(fhcptr, reg, val) (((FHC_PTR)fhcptr)->reg &= ~((Unsgn32) (val)))

#endif _LEGO_HWC
