#ident "@(#)misc.c	24.7 91/10/04 LIBCSCRIPT SMI"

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
 * misc CScript routines
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include	<X11/X.h>

#include	<cscript/cscript.h>
#include	"cv_common.h"
#include 	<graphics/sh_GLOBAL.h>	

/*
 * returns the closest possible match the server can give for cursors,
 * tiles & stipples
 */
void
cs_query_best_size(class, width, height, scrrast)
    int         class;
    unsigned short	*width;
    unsigned short	*height;
    RASTER 	scrrast;
{
    /*
     * Milind 10/30/90
     * We truly need a device database to send this correctly,
     * but for now assume that visualinfo is the device database.
     * (Right now there's just blind harcoding in the
     * visualinfo, based on RAS_DEPTH)
     * Note that what shapes calls the "vi->xxx_best_size" is
     * the hardware size for that device, and does not exactly
     * correspond to what the protocol means by best size.
    */
    VISUAL_INFO vi;
    unsigned short w, h;

    vi = (VISUAL_INFO)Get_Raster(scrrast, RAS_VISUAL_INFO);
    switch (class) {
      case CursorShape:
	/* Return what we get, as we support all cursor sizes */
	return;
      case TileShape:
	w = (unsigned short)vi->tile_best_size.width;
	h = (unsigned short)vi->tile_best_size.height;
	break;
      case StippleShape:
	w = (unsigned short)vi->stipple_best_size.width;
	h = (unsigned short)vi->stipple_best_size.height;
	break;
    }
    /* Bump up to the nearest multiple of the hardware hint that's
       at least as large as what the client wants */
    if (!w || !h)
	return;
    *width = w * ((*width/w)+(*width%w?1:0));
    *height = h * ((*height/h)+(*height%h?1:0));
}
