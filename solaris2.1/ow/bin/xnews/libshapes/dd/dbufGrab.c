#ident "@(#)dbufGrab.c	1.14 91/07/24 LIBSHAPES/DD SMI"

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
 *      @@@@    @@@@   @   @  @@@@@  @@@@  @@@@    @@@   @@@@
 *	@   @   @   @  @   @  @     @      @   @  @   @  @   @
 *	@   @   @@@@   @   @  @@@   @ @@@  @@@@   @@@@@  @@@@
 *	@   @   @   @  @   @  @     @   @  @  @   @   @  @   @
 *	@@@@    @@@@    @@@   @      @@@@  @   @  @   @  @@@@
 *
 *	Shared double buffer synchronization routines
 *
 *	Server side
 *
 */


#include <stdio.h>
#include <sys/types.h>
#include <sys/file.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#include <errno.h>
#ifdef SYSV
#include <sys/fbio.h>
#else
#include <sun/fbio.h>
#endif

#include "di/shapes.h"
#include "di/sh_SCR.h"
#include "di/sh_WID.h"
#include "sh_CTX.h"
#include "sh_RAS.h"
#include "sh_PATH.h"
#include "sh_TRANS.h"
#include "sh_CMAP.h"
#include "sh_scr_dev.h"
#include "sh_point.h"
#include "sh_win_grab.h"
#include "sh_mpg.h"


/* externs */
caddr_t		mmap();
char		*malloc(),*valloc();


/* globals */

 
WXINFO  *sh_dbuf_get_wxinfop(); 
 


/******************************************
 *
 * sh_grab_wids: System Shapes
 *
 *	alloc wids requested
 *
 *	arguments:
 *
 *	ras     	the raster
 *	num_wids        number requested 
 *
 *	returns 0 if anything doesn't go right.
 *	returns 1 if all is well but cscript level must prepare plane groups.
 *	returns 2 if all is well.
 *
 *****************************************/

/*ARGSUSED*/
int
sh_grab_wids(ras,num_wids)
RASTER	ras;
int	num_wids;
{
	MPG	mpg;
        int	old_wid_value;
	int	status;

        mpg = Get_Raster(ras,RAS_MPG);
        
        if ( mpg )
        {
	   old_wid_value = Get_Wid(mpg->wid, WID_VALUE);

           Set_Raster(ras,RAS_ALLOC_WIDS,num_wids);
           if ( Get_Wid(mpg->wid, WID_UNIQUE) &&
		num_wids == Get_Wid(mpg->wid,WID_NUMBER) ) 
	   {
              if (old_wid_value == Get_Wid(mpg->wid, WID_VALUE))
		 status = 2;
	      else
	         status = 1;
	   }
	   else status = 0;
        }
	else status = 0;

return(status);
}


/******************************************
 *
 * sh_ungrab_buffers: System Shapes
 *
 *	cleanup  Double buffering:
 *		set state in shared memory
 *
 *	arguments:
 *
 *	ras     the raster
 *
 *	returns 0 if anything doesn't go right.
 *	returns -1 if all is well.
 *
 *****************************************/

/*ARGSUSED*/
int
sh_ungrab_buffers(ras)
RASTER	ras;
{
	WXINFO	*infop;

	if ( ras->ras_screen->SCR_NUMBER_OF_CLIENTS == 0 )
            return(0);

  	Set_Raster(ras, RAS_DOUBLE_BUFFERED, RAS_DOUBLE_BUFFERED_OFF);
 	Set_Raster(ras, RAS_BUFFER_COUNT, 1);
	ras->ras_screen->SCR_NUMBER_OF_CLIENTS -= 1;
        infop = sh_dbuf_get_wxinfop(ras); 
	infop->wx_dbuf.number_buffers = 1;
	return(-1);
}


/***************************************************************
 *
 * sh_grab_buffers:	System Shapes
 *
 *	create and map the counter page.
 *	create a shared memory file.
 *	link new window info structure onto global list.
 *
 *	arguments:
 *
 *	int	ras;				INPUT
 *		raster.
 *
 *	char	number_buffers;				INPUT
 *		number of buffers requested
 *
 * 	returns 2 - success for mpg device
 *		1 - success for non-mpg device
 *		0  failure
 *
 ***************************************************************/

/*ARGSUSED*/
int
sh_grab_buffers(ras,num_buffers)
RASTER	ras;
int	num_buffers;
{
	WXINFO			*infop;
	int			status;
	MPG			mpg;
	int			devfd,
				device_type,
				count;

	mpg = Get_Raster(ras,RAS_MPG);

	device_type=(int)Get_Screen(ras->ras_screen,SCR_PHYS_DEV);

        if ( mpg ) /* Mpg device */
        {
/*	   Get double buffer info structure.
*/
           infop = sh_dbuf_get_wxinfop(ras); 
	   devfd      =(int)Get_Screen(ras->ras_screen,SCR_DEV_FD);

      	   if ( ras->ras_screen->SCR_NUMBER_OF_CLIENTS == 0 && 
		device_type == SCR_DEV_CG12 )
	       infop->wx_dbuf.wx_vrtctroff = 0x04020c; /* magic number */


/*  	   Set up raster for double buffering */

    	   Set_Raster(ras,RAS_BUFFER_COUNT,num_buffers);

	   count = Get_Raster(ras,RAS_BUFFER_COUNT);

	   if (count != num_buffers)
	      return(0);


/*	   Bump number of db clients for this raster.  */

	   ras->ras_screen->SCR_NUMBER_OF_CLIENTS += 1;


/*  	   Set number of buffers requested in shared memory */
  
	   infop->wx_dbuf.number_buffers = num_buffers;


	   if (device_type == SCR_DEV_CG12) {
	       infop->wx_dbuf.device.egret.wid = Get_Wid(mpg->wid,WID_VALUE);
	       infop->wx_dbuf.WID = Get_Wid(mpg->wid,WID_VALUE);
	   }

	   status = 2;
	}
	else /* do non mpg device */
	{
	   if ((device_type == SCR_DEV_CG6) && (num_buffers == 2))
	   {
	      if (Get_Screen(ras->ras_screen, SCR_HAS_HDB))
	      {       
	         ras->ras_screen->SCR_NUMBER_OF_CLIENTS += 1;
    	         Set_Raster(ras,RAS_BUFFER_COUNT,num_buffers);
		 Set_Raster(ras,RAS_DOUBLE_BUFFERED, RAS_DOUBLE_BUFFERED_ON);
                 infop = sh_dbuf_get_wxinfop(ras); 
	         infop->wx_dbuf.number_buffers = num_buffers;
		 status = 1;
	      }
	      else
	          status = 0;	/* fail for now */
	   } else
		 status = 0; /* fail for now */
	}

    return(status); 
}

/******************************************
 *
 * sh_grab_fcs: System Shapes
 *
 *      alloc  a fast clear plane set
 *
 *      arguments:
 *
 *      ras             the raster
 *      num_fcs     number requested
 *
 *      returns 0 if anything doesn't go right.
 *      returns 1 if all is well
 *
 *****************************************/
 
/*ARGSUSED*/
int
sh_grab_fcs(ras,num_fcs)
RASTER  ras;
int     num_fcs;
{
           Set_Raster(ras,RAS_ALLOC_FCS,num_fcs);
 
           return(num_fcs == Get_Raster(ras,RAS_ALLOC_FCS));
}
 
/******************************************
 *
 * sh_grab_zbuf: System Shapes
 *
 *      alloc a Z buffer
 *
 *      arguments:
 *
 *      ras             the raster
 *      zbuf_type       zbuftype
 *
 *      returns 0 if anything doesn't go right.
 *      returns 1 if all is well
 *
 *****************************************/
 
/*ARGSUSED*/
int
sh_grab_zbuf(ras,ntype_zbuf)
RASTER  ras;
int     ntype_zbuf;
{
        Set_Raster(ras,RAS_Z_BUFFER,ntype_zbuf);

        return(ntype_zbuf == Get_Raster(ras,RAS_Z_BUFFER));
}
 
/******************************************
 *
 * sh_grab_stereo : System Shapes
 *
 *      alloc stereo channel 
 *
 *      arguments:
 *
 *      ras             the raster
 *      st_mode		new mode ( 0 for mono, 1 for stereo )
 *
 *      returns 0 if anything doesn't go right.
 *      returns 1 if all is well
 *
 *****************************************/
 
/*ARGSUSED*/
int
sh_grab_stereo(ras,st_mode)
RASTER  ras;
int     st_mode;
{
        Set_Raster(ras,RAS_STEREO,st_mode);

        return(st_mode == Get_Raster(ras,RAS_STEREO));
}
 


/******************************************
 *
 * sh_dbuf_get_grab:	System Shapes	
 *
 *	DESCRIPTION
 *
 *	arguments:
 *
 *	RASTER	ras;	INPUT
 *		pointer to Shapes RASTER
 *		
 *	returns:
 *		Pointer to DBINFO structure if grabbed, 0 if not.
 *
 *****************************************/

DBINFO *
sh_dbuf_get_grab(ras)
RASTER	ras;
{
    WXINFO	*infop;
    DBINFO	*dbuf_info;

    infop = wg_winfop(ras);

    dbuf_info = &(infop->wx_dbuf);
    return(dbuf_info);
}

/******************************************
 *
 * sh_dbuf_get_wxinfop:	System Shapes	
 *
 *	DESCRIPTION
 *
 *	arguments:
 *
 *	RASTER	ras;	INPUT
 *		pointer to Shapes RASTER
 *		
 *	returns:
 *		Pointer to WXINFO structure if grabbed, 0 if not.
 *
 *****************************************/

WXINFO *
sh_dbuf_get_wxinfop(ras)
RASTER	ras;
{
    WXINFO	*infop;

    infop = wg_winfop(ras);

    return(infop);
}
