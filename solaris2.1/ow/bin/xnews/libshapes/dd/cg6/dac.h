#ident "@(#)dac.h	23.2 91/07/07 SHAPES/CG6 SMI"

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


#ifndef _LEGO_DAC
#define _LEGO_DAC

typedef struct dac
  {
   Unsgn32	dac_ADDR;	/* lut palette or chip register index */
   Unsgn32	dac_PALETTE;	/* lut palette <r,g,b> entry @ dac_ADDR */
   Unsgn32	dac_REGISTER;	/* access chip register */
   Unsgn32	dac_OVERLAY;	/* not yet used by lego */
  } LEGO_DAC;

typedef  LEGO_DAC  *DAC_PTR;

/*
 * Macros for accessing the different DAC registers.
 */
 
#ifdef	LEGO_SIM
#define DAC_RD(dacptr, reg)	(read_lego_dac(((Unsgn8*)&(dacptr->reg))+3))
#define DAC_ST(dacptr, reg, val) (write_lego_dac(((Unsgn8*)&(dacptr->reg))+3, val))
#else
#define DAC_RD(dacptr, reg)	*((Unsgn8 *)&(dacptr->reg))
#define DAC_ST(dacptr, reg, val) (*((Unsgn8 *)&(dacptr->reg))=(val))
#endif
#endif _LEGO_DAC

