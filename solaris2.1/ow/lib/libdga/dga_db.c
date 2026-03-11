#ident  "@(#)dga_db.c 1.4 91/07/07 LIBDGA SMI" 
 
/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */ 
 
/* 
 * dga_db.c - the client side code for DGA double buffering
 */


#include <stdio.h>
#include <sys/mman.h>
#include <signal.h>
#include <sys/ioctl.h>
#include <errno.h>

#ifdef SVR4
#include <sys/fbio.h>
#else
#include <sun/fbio.h>
#endif

#ifndef FBIOVRTOFFSET
#ifdef SVR4
#define FBIOVRTOFFSET	(FIOC | 38)
#else
#define FBIOVRTOFFSET   _IOR(F, 38, int)
#endif
#endif

#ifdef SVR4
#include <netdb.h>
#include <sys/stat.h>
#include <unistd.h>
#else
#include <sys/param.h>
#endif

#include "win_grab.h" 

#define	DGA_WIN_LOCK_NOMODIF(win)			\
    do {						\
    if ((((Dga_window)(win))->w_lockcnt)++ == 0) {	\
	DGA_LOCK(win);					\
	}						\
    } while (0)

#define DGA_WIN_UNLOCK_NOMODIF(win)		\
    do {					\
    if (--(((Dga_window)(win))->w_lockcnt) == 0) \
	DGA_UNLOCK(win);			\
    } while (0)


int 
dga_db_access(wg_clientp)
     Dga_window wg_clientp ;
{
     WXINFO	*infop = wx_infop(wg_clientp) ;
     u_int	*cpage;
     u_int	*dga_vrt_access();

    if (wg_clientp->db_enabled)
	return 0;
    if (infop->wx_dbuf.number_buffers < 2)
	return 1;
    cpage = dga_vrt_access(wg_clientp->w_devfd);
    if (cpage)
    {
	wg_clientp->db_enabled = 1;
	wg_clientp->db_vrtcntrp = cpage;
	wg_clientp->db_lastvrtcntr = *cpage;
	wg_clientp->db_swapint = 1;
	if ((infop->wx_dbuf.display_buffer < 0) ||
	  (infop->wx_dbuf.display_buffer > (infop->wx_dbuf.number_buffers - 1)))
		infop->wx_dbuf.display_buffer = 0;
	if ((infop->wx_dbuf.read_buffer < 0) ||
	    (infop->wx_dbuf.read_buffer > (infop->wx_dbuf.number_buffers - 1)))
		infop->wx_dbuf.read_buffer = 1;
	if ((infop->wx_dbuf.write_buffer < 0) ||
	    (infop->wx_dbuf.write_buffer > (infop->wx_dbuf.number_buffers - 1)))
		infop->wx_dbuf.write_buffer = 1;
	return(0);
    }
    else
	return(1);
}

void
dga_db_release(wg_clientp)
     Dga_window wg_clientp ;
{
     void	dga_vrt_release();

     dga_vrt_release(wg_clientp->db_vrtcntrp);
     wg_clientp->db_enabled = 0;
 
/*   This seems bogus.
     Turn it off for egret, make a switch here ???
 
     data = 4;
     ioctl(wg_clientp->w_devfd,FBIOVERTICAL,&data);
*/
}


void
dga_db_write(wg_clientp,buffer,writefunc,data)
     Dga_window wg_clientp ;
     int buffer;
     int (*writefunc)();
     caddr_t data;
{
     DGA_WIN_LOCK_NOMODIF(wg_clientp);
     if (writefunc)
	(*writefunc) (data,wg_clientp,buffer);
     wx_infop(wg_clientp)->wx_dbuf.write_buffer = buffer; 
     DGA_WIN_UNLOCK_NOMODIF(wg_clientp);
}

void
dga_db_read(wg_clientp,buffer,readfunc,data)
     Dga_window wg_clientp ;
     int buffer;
     int (*readfunc)();
     caddr_t data;
{
     DGA_WIN_LOCK_NOMODIF(wg_clientp);
     wx_infop(wg_clientp)->wx_dbuf.read_buffer = buffer; 
     if (readfunc)
	(*readfunc) (data,wg_clientp,buffer);
     DGA_WIN_UNLOCK_NOMODIF(wg_clientp);
}


void
dga_db_display(wg_clientp,buffer,visfunc,data)
     Dga_window wg_clientp ;
     int buffer;
     int (*visfunc)();
     caddr_t data;
{
        if (!dga_db_interval_check(wg_clientp))
	   dga_db_interval_wait(wg_clientp);
        if (visfunc) 
	   (*visfunc)(data, wg_clientp, buffer);
	wg_clientp->db_lastvrtcntr = *(wg_clientp->db_vrtcntrp);
	wx_infop(wg_clientp)->wx_dbuf.display_buffer = buffer;
}

void
dga_db_interval(wg_clientp,interval)
     Dga_window wg_clientp ;
     int interval;		/* number of milliseconds */
{
   /* TODO: this assumes the frame raster is 66 hz.  we should get the
    * frame rate from the device driver
    */

    if (interval < 0)
	interval = 0;
    if (interval > 60000)
	interval = 60000;
    wg_clientp->db_swapint = 66 * (interval / 1000);
    if (wg_clientp->db_swapint == 0)
        wg_clientp->db_swapint = 1;
}


void
dga_db_interval_wait(wg_clientp)
     Dga_window wg_clientp ;
{
    register u_int *counter = wg_clientp->db_vrtcntrp;

    /* Do a block if necessary */

    while (((u_int) (*counter - wg_clientp->db_lastvrtcntr))
          < wg_clientp->db_swapint)
    {
	if ( ioctl(wg_clientp->w_devfd,FBIOVERTICAL,0)<0 )
	   return;
    }
    return;
}

int
dga_db_interval_check(wg_clientp)
     Dga_window wg_clientp ;
{
     register u_int *counter = wg_clientp->db_vrtcntrp;

     if (((u_int) (*counter - wg_clientp->db_lastvrtcntr))
          < wg_clientp->db_swapint)
        return(0);
     else
   	return(1);
}

int
dga_db_write_inquire(wg_clientp)
     Dga_window wg_clientp ;
{
     return(wx_infop(wg_clientp)->wx_dbuf.write_buffer);
}

int
dga_db_read_inquire(wg_clientp)
     Dga_window wg_clientp ;
{
     return(wx_infop(wg_clientp)->wx_dbuf.read_buffer);
}

int
dga_db_display_inquire(wg_clientp)
     Dga_window wg_clientp ;
{
     return(wx_infop(wg_clientp)->wx_dbuf.display_buffer);
}

int
dga_db_display_complete(wg_clientp, flag)
    Dga_window wg_clientp ;
    int flag;
{
    if (wg_clientp->db_lastvrtcntr != *(wg_clientp->db_vrtcntrp))
	return 1;
    if (flag == 0)
	return 0;
    if (ioctl(wg_clientp->w_devfd,FBIOVERTICAL,0) < 0)
	return 0;
    return 1;
}

static u_int
*dga_vrt_access(devfd)
   int devfd;
{
        u_int *cpage;
        u_int dev_offset;
	u_int pagesize;

        dev_offset = 0;
        if (ioctl(devfd, FBIOVRTOFFSET, &dev_offset) < 0)
           return (NULL);

#ifdef SVR4
	pagesize = sysconf(_SC_PAGESIZE);
#else
	pagesize = getpagesize();
#endif

	/*
	 * the driver provides the dev_offset into the mmaped page
	 * where the vertical retrace counter word is.
	 * We will mmap a shared memory page that is on a
	 * page boundary then modify the pointer to the
	 * vertical retrace counter to reflect the exact
	 * location where the counter word exists
	 */

	cpage = (u_int *) mmap((char *)0,
				pagesize,
				PROT_READ | PROT_WRITE,
				MAP_SHARED | _MAP_NEW,
				devfd,
				(off_t) (dev_offset & ~(pagesize - 1)));

	/* if the mmap failed then return NULL otherwide return
	 * the computed address of the vertical retract counter
	 * by adding the beginning of the mmaped page to the
	 * dev_offset into the page returned by the device driver
	 */

	if (cpage == (u_int *) -1)
		return NULL;

        return ((u_int *) ((int) cpage | (dev_offset & (pagesize - 1))));
}

static void
dga_vrt_release(counter)
u_int *counter;
{
	char *counter_page;
	int pagesize;

#ifdef SVR4
	pagesize = sysconf(_SC_PAGESIZE);
#else
	pagesize = getpagesize();
#endif

	/* Unmap the page for this client.
	 * remove the offset computation and munmap the
	 * vertical retrace counter page.  we remove the
	 * offset by simply setting the lower bits of 
	 * the address to 0
	 */

	counter_page = (char *) (((int) counter) & (~(pagesize - 1)));
        munmap(counter_page, pagesize) ;
	return;
}
