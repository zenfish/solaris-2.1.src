#ident "@(#)smc_fb_render.h 1.3 91/07/08 LIBSHAPES_DD_SPAM SMI"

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


/*
 *-----------------------------------------------------------------------
 * Spam specific rendering globals that are passed between pipeline levels
 *
 *-----------------------------------------------------------------------
 */

#ifndef _SMC_FB_RENDER

#include "smc_spam.h"

typedef struct {
    sl_lpat	lpat;		/* Pattern cache for line patterns */
} SMC_FBATTR;

#define SMC_FB_lpat	sh_smc_fb_attrs.lpat

extern SMC_FBATTR sh_smc_fb_attrs;

#define _SMC_FB_RENDER
#endif /*_SMC_FB_RENDER*/
