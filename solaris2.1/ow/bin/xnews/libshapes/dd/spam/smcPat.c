#ident "@(#)smcPat.c 1.3 91/07/08 LIBSHAPES_DD_SPAM SMI"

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
 * SPAM/MDI multi plane group (overlay, 8 and 24 bit) raster frame buffer.
 *
 ****/

#include "di/shapes.h"
#include "sh_PAT.h"
#include "smc_spam.h"

/****
 * digitize_pat(pat)
 * Takes the data in run-length form and converts it to bit form
 *
 ****/
void
smc_digitize_pat(pat)
    PATTERN	 pat;
{

    int 	ln;		/* Length of bit pattern */
    int		i,num_iters;
    int		new_length;	/* Length in bytes of allocated pattern */
    sl_u32	*bit_pat;
    sl_u32 	new_pat;
    sl_u32	marker;
    float 	*flsrc;
    fract 	*frsrc;
    int		on_off,ndits;
 
    /* Determine the length in bits of the pattern */
    ln = 0;
    switch (pat->PAT_TYPE) {
      case PAT_RANGE_FLOAT:
	flsrc = (float *)pat->PAT_DATA;
	while(*flsrc >= 0)
	  ln += *flsrc++ + 1;
	break;

      case PAT_RANGE_FRACT:
	frsrc = (fract *)pat->PAT_DATA;
	while(*frsrc >= 0) 
	  ln += floorfr(*frsrc++) + 1;
	break;
    }
    /* Allocate or re-allocate the bit data */
    new_length = ln/32;
    if (new_length < 1) new_length = 1;
    if (pat->pat_bit_alloc_length <= new_length) {
	if (pat->PAT_BIT_DATA)
	  pat->PAT_BIT_DATA = (Unsgn32*)prealloc(pat->PAT_BIT_DATA,
						 new_length*4);
	else
	  pat->PAT_BIT_DATA = (Unsgn32*)palloc(NULL,new_length*4);
	pat->pat_bit_alloc_length = new_length;
    }

    /* Copy the pattern */
    on_off = 1;
    new_length = 0;
    bit_pat = pat->PAT_BIT_DATA;
    *bit_pat = 0;
    marker = 1<<31;

    if (pat->PAT_TYPE == PAT_RANGE_FLOAT) {
	flsrc = (float *)pat->PAT_DATA;
	ndits = *flsrc++;
    } else {
	frsrc = (fract *)pat->PAT_DATA;
	ndits = floorfr(*frsrc++);
    }
    while(ndits >= 0){
	i = ndits + 1;
	if (on_off) {
	    while(i--) {
		*bit_pat |= marker;
		if (new_length++ >= 32) {
		    bit_pat++;
		    marker = 1<<31;
		} else
		  marker >>= 1;
	    }
	} else {
	    while(i--) {
		*bit_pat &= ~marker;
		if (new_length++ >= 32) {
		    bit_pat++;
		    marker = 1<<31;
		} else
		  marker >>= 1;
	    }
	}
	on_off = !on_off;
	if (pat->PAT_TYPE == PAT_RANGE_FLOAT)
	  ndits = *flsrc++;
	else
	  ndits = floorfr(*frsrc++);
    } ;

    /* Replicate small patterns to the optimal size */
    if (ln <= SL_LINE_OPT_PAT_SIZE) {
	num_iters = SL_LINE_OPT_PAT_SIZE/ln;
	new_pat = *pat->PAT_BIT_DATA;
	for(i=1; i<num_iters; i++)
	  new_pat |= new_pat >>  ln;
	pat->PAT_BIT_LENGTH = num_iters*ln;
	*pat->PAT_BIT_DATA = new_pat;
    }
}
