#ident "@(#)sharefile.c	24.6 92/07/20 LIBCSCRIPT SMI"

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


#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <sys/types.h>
#include <cscript/cscript.h>
#include "cv_common.h"

#ifdef SHARECANVAS
extern char *mmap_sharedfile();

/*
 * cs_sharefile_map()
 * given the absolute filename, an orphan canvas cv, if remap is
 * set, then the RAS_DATA in cv's retainedpart is mmaped to
 * filename.  If not remap, then a new raster is created with the
 * mmaped buffer, and the old raster will be destroyed
 */
int
cv_sharefile_map(absfn, cv, remap)
    char        *absfn;
    OCANVAS     cv;
    int		remap;
{
    register RASTER     ras;
    COORD_2D		dim;
    char		*buf;
    register int	memlen;

    if (remap) {
	ras = canvas_get_retainedpart(cv);
    } else {
        ras = (RASTER) Create_Raster(RAS_MEMORY, RAS_PRIVATEDATA);
	Set_Raster(ras, RAS_DIM, Coord_2D(&dim,
		   canvas_get_width(cv), canvas_get_height(cv)));
        Set_Raster(ras, RAS_DEPTH, canvas_get_depth(cv));
    }
    memlen = Get_Raster(ras, RAS_LINEBYTES) * (canvas_get_height(cv));
    if ((buf = mmap_sharedfile(absfn, memlen)) == (char *)-1) {
	if (!remap)
	    Destroy_Raster(ras);
	return(-1);
    }
    Set_Raster(ras, RAS_DATA, buf);
    if (!remap) {
    	Destroy_Raster(canvas_get_retainedpart(cv));
    	canvas_set_retainedpart(cv, ras);
    	canvas_set_shared(cv, 1);
    }
    return(0);
}

/*
 * cs_sharefile_unmap()
 * The mmaped pointer in raster is munmapped, raster is not destroyed.
 * 0 returned if success.
 */

int
cv_sharefile_unmap(cv)
    OCANVAS     cv;
{
    RASTER              ras;
    unsigned char 	*buf;
    register int        memlen;

    assert(canvas_get_shared(cv));
    assert(canvas_get_retainedpart(cv));
    ras = canvas_get_retainedpart(cv);
    memlen = Get_Raster(ras, RAS_LINEBYTES) * (canvas_get_height(cv));
    buf = Get_Raster(ras, RAS_DATA);
    if (unmap_sharedfile((char *) buf, memlen) < 0)
	return(-1);
    return(0);
}

/*
 * cs_sharefile_restore()
 * Destroys cv's raster and replace with a normal raster - Shapes
 * allocated memory.
 */

void
cv_sharefile_restore(cv)
    OCANVAS	cv;
{
    RASTER	ras;
    COORD_2D	dim;

    assert(canvas_get_shared(cv));
    assert(canvas_get_retainedpart(cv));
    Destroy_Raster(canvas_get_retainedpart(cv));
    ras = Create_Raster(RAS_MEMORY, 0);
    Set_Raster(ras, RAS_DEPTH, canvas_get_depth(cv));
    if (cv->screeninfo && cv->screeninfo->display)
        Set_Raster(ras, RAS_CACHE_SCR_RAS, cv->screeninfo->display);
    Set_Raster(ras, RAS_DIM, Coord_2D(&dim,
		canvas_get_width(cv), canvas_get_height(cv)));
    canvas_set_retainedpart(cv, ras);
    canvas_set_shared(cv, 0);
}

/*
 * cs_rowbytes_info() - returns number of bytes per scanline 
 * for the given canvas, cv.
 */

int
cv_rowbytes_info(cv)
    OCANVAS 	cv;
{
    RASTER 	ras;

    if (!(ras = canvas_get_retainedpart(cv)))
	return(0);

    return(Get_Raster(ras, RAS_LINEBYTES));
}
#endif
