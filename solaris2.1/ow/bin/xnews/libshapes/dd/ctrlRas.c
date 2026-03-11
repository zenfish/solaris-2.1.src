#ident "@(#)ctrlRas.c	1.6 91/11/15 LIBSHAPES/DD SMI"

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
 * This is the "hook file" for control raster.  This file will be
 * re-written as a full blown "raster" file later.  For now, it works for
 * CG8 and CG9.
 *
 * Control raster does not have direct graphical effects.  It control
 * the graphical effects of other rasters.  The simplest kind is the "enable"
 * plane of CG4, CG8 or CG9.   More complicated examples are the WID planes
 * of Egret and Hawk.  Stay tuned ..
 */
 
#include "di/shapes.h"
#include "sh_scr_dev.h"
#include "sh_RAS.h"
#include "di/sh_SCR.h"
#ifdef SYSV
#include <sys/unistd.h>
#endif

/* Round value up to specified granularity -- gran must be a power of two */
#define roundup(val, gran)      ((val) + (gran) - 1 & ~((gran) - 1))


/*
 * map include the enable plane
 * paint it with 1 to show overlay plane
 * leave it to sh_init_bw2() for the rest
 */

SCREEN
sh_init_enable(scr, mapofs)
    FAST SCREEN     scr;	       /* INP SCREEN object to initialize */
    Unsgn32         mapofs;	       /* INP memory map offset */
{
    int             pagesize,
                    bytes;
    unsigned int   *en_fb,	       /* compiler will "registerize" this */
                   *keep;
    extern unsigned char *sh_fb_mmap();/* memory map framebuffer */

#ifdef SYSV
    pagesize = sysconf(_SC_PAGESIZE);
#else
    pagesize = getpagesize();
#endif
    bytes = roundup(scr->SCR_LINEBYTES * scr->SCR_HEIGHT, pagesize);
    keep = en_fb = (unsigned int *) sh_fb_mmap(bytes,
					       scr->SCR_DEV_FD, bytes);
#ifdef	ADD_OOM_CHECKS
    if (!keep) return(NULL);
#endif	ADD_OOM_CHECKS
    /* paint it with 1's to show up the overlay */
    if (en_fb) {
	bytes >>= 2;
	while (bytes--)
	    *en_fb++ = 0xffffffff;
	munmap(keep, bytes);	       /* don't need it no more */
    }

    return scr;

}
