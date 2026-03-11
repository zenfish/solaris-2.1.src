#ident "@(#)dbuffergrab.c	1.10 91/07/06 LIBCSCRIPT SMI"  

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
 
extern int sh_grab_wids();
extern int sh_ungrab_buffers();
extern int sh_grab_buffers();
extern int sh_grab_zbuf();
extern int sh_grab_stereo();
extern int sh_grab_fcs();

Unsgn32
cs_grab_buffers(win,num_buffers)
    REF         win;
    int		num_buffers;
{
	RASTER                  ras;
        RCANVAS                 cv;
	int			status;

        cv     = rcanvas_of(win);
        ras    = canvas_get_screenpart(cv);
	
	status = sh_grab_buffers(ras,num_buffers);
	
	if ( status == 2 ) /* Success and mpg device */
	{
              mpg_prepare_canvas(cv);
	}

/*	status = 2 mpg and success, = 1 non-mpg and success, 0 failure */

return(status);
}

Unsgn32
cs_grab_wids(win,num_wids)
    REF         win;
    int		num_wids;
{
	RCANVAS cv;
	RASTER  ras;
	int	 status;
	
        cv     = rcanvas_of(win);
        ras    = canvas_get_screenpart(cv);

	status = sh_grab_wids(ras,num_wids);

        if ( status == 1 ) /* New wid allocated */
	{ 
	    mpg_prepare_canvas(cv);
	}

/*	status = 2 old wid and success, = 1 new wid and success, 0 failure */

return(status);
}

int
cs_ungrab_buffers(win)
    REF         win;
{
/*
 * make shapes calls to ungrab the token and return 0 if ok.
 * return non 0 if this client never had a token.
 */
	RASTER r;
	RCANVAS     cv;
	int oldgrab, newgrab;

	cv = rcanvas_of(win);
	r = canvas_get_screenpart(cv);
	return(sh_ungrab_buffers(r));
}

Unsgn32
cs_grab_fcs(win,num_fcs)
    REF         win;
    int         num_fcs;
{
        RCANVAS cv;
        RASTER  ras;
        
        cv     = rcanvas_of(win);
        ras    = canvas_get_screenpart(cv);
 
        return(sh_grab_fcs(ras,num_fcs));
}
 
Unsgn32
cs_grab_zbuf(win,nzbuf_type)
    REF         win;
    int         nzbuf_type;
{
        RCANVAS cv;
        RASTER  ras;
        int      status;
        
        cv     = rcanvas_of(win);
        ras    = canvas_get_screenpart(cv);
 
        return(sh_grab_zbuf(ras,nzbuf_type));
}
 
Unsgn32
cs_grab_stereo(win,st_mode)
    REF         win;
    int         st_mode;
{
        RCANVAS cv;
        RASTER  ras;
        int      status;
        
        cv     = rcanvas_of(win);
        ras    = canvas_get_screenpart(cv);
 
        return(sh_grab_stereo(ras,st_mode));
}
 
