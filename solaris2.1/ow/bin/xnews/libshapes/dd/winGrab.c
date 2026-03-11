#ident "@(#)winGrab.c	23.75 92/07/06 LIBSHAPES/DD SMI"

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
 *	@   @  @@@  @   @  @@@@@  @@@@    @@@   @@@@
 *	@   @   @   @@  @  @      @   @  @   @  @   @
 *	@ @ @   @   @ @ @  @  @@  @@@@   @@@@@  @@@@
 *	@ @ @   @   @  @@  @   @  @  @   @   @  @   @
 *	 @ @   @@@  @   @  @@@@@  @   @  @   @  @@@@
 *
 *	Shared window synchronization routines
 *
 ****/

	/* KLUDGE ALERT:  Should we be using "Get_Raster(ras,RAS_DIM)"
	 * instead of "ras->RAS_DIM"?  The way we're doing it now is
	 * more readable, but may not always be correct.   -- falk
	 */

	/* KLUDGE ALERT:  infop->w_org and infop->w_dim are hand-converted
	 * from COORD_2D to POINT_B2D when copied from the RASTER
	 * structure.  This assumes that RAS_ORG and RAS_DIM structures
	 * will always be COORD_2D.
	 */

#include <stdio.h>
#include <sys/types.h>
#include <sys/ioccom.h>
#include <sys/file.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#include <errno.h>
#include <sys/time.h>
#include <dirent.h>
#ifdef SYSV
#include <sys/fcntl.h>
#include <sys/fbio.h>
#include <unistd.h>
#else
#include <sun/fbio.h>
#endif

#include "di/shapes.h"
#include "di/sh_SCR.h"
#include "di/sh_WID.h"
#include "sh_CTX.h"
#include "sh_RAS.h"
#include "sh_SHAPE.h"
#include "sh_PATH.h"
#include "sh_TRANS.h"
#include "sh_CMAP.h"
#include "sh_scr_dev.h"
#include "sh_point.h"
#include "sh_win_grab.h"
#include "sh_CURSOR.h"

#ifdef	SH_USER
#include "dga/dga.h"
#endif	/* SH_USER */

#ifdef WINDOWGRABBER
#ifndef GRABPAGEALLOC
#ifdef SYSV
#define GRABPAGEALLOC   _IOR('F', 10, caddr_t)
#define GRABPAGEFREE    _IOW('F', 11, caddr_t)
#define GRABATTACH      _IOW('F', 12, caddr_t)
#else
#define GRABPAGEALLOC   _IOR(F, 10, caddr_t)
#define GRABPAGEFREE    _IOW(F, 11, caddr_t)
#define GRABATTACH      _IOW(F, 12, caddr_t)
#endif /* SYSV */
#endif

#ifndef GRABLOCKINFO
#ifdef SYSV
#define GRABLOCKINFO	_IOR('F', 29, caddr_t)
#else
#define GRABLOCKINFO    _IOR(F, 29, caddr_t)
#endif /* SYSV */
#endif

/* flag bits */
#define SY_NOTIMEOUT	0x1	/* This client never times out */

/* externs */
caddr_t		mmap();
char		*malloc();

extern CURSER	sh_cursor;
#define	GRABFILE	"/tmp/wg"
#define	NDIGITS		8
#define	CURGFILE	"/tmp/curg"

#ifndef	WMODIF
#define	WMODIF	(1)	/* window attributes modified */
#endif	WMODIF
#define	WEXTEND	(2)	/* extended clip list */

#define	MINSHMEMSIZE	(8*1024)
#define	MAXSHMEMSIZE	(0x00040000)
#define	MAXSHPXMEMSIZE  (0x00400000)

#define	WXMAGIC		0x47524142	/* "GRAB" */
#define	WXVERS		2		/* w_version */

#define	RTNDMAGIC	0x52544E44	/* "RTND" */
#define	RTNDVERS	0		/* retained version */

#define	PXMPMAGIC	0x50584D50	/* "PXMP" */
#define	PXMPVERS	0		/* shared pixmap version */

#define	ROUNDUP(i)	(((i)+WX_PAGESZ-1)&~(WX_PAGESZ-1))


/* DO NOT rearrange these structures... code depends
   on the link fields being first in the struct */


	/* per-window information.
	 * NOTE: new server-private data should be added here
	 * rather than to the shared-memory info page.
	 */

typedef
struct  wdev    {
	caddr_t link;   	/* next window           */
	WXINFO  *infop; 	/* DGA windows on device */
	int	su_count;	/* save-under count */
	int	su_damage;	/* need damage boolean */
	int	su_drawnon;	/* save-under count drawn on */
	RASTER	ras ;		/* raster of this window */
} WDEV;


	/* per-screen information. */

typedef
struct  wscrn   {       	/* DGA windows on screen */
	caddr_t link;   	/* next device */
	WDEV    *wdevp; 	/* list of windows */
	int     fd;     	/* device fd    */
	int     gflag;  	/* GRABATTACH OK? */
	int     lockallcnt; 	/* count of nested lockalls on this device */
	int	su_state;	/* save-under state */
	CURGINFO *cursinfo ;	/* cursor-grabber page, if any */
} WSCRN;

/* save under states */
#define	NOSTATE		0
#define	GOING_UP	1
#define	GOING_DOWN	2

/* globals */
Unsgn32		*sh_wg_dummy;
static  Unsgn32	pagesize;
static	int	wingrab_debug = 0 ;
static	int	winlock_loaded = 0 ;	/* /dev/winlock module loaded? */
	char	*winlockname = "/dev/winlock" ;
static	char	*alt_winlockname = "/dev/cgsix0" ;
static	int	shpx_client_count = 0;
	unsigned long sh_wg_shpx_client_id;
static  SHPX_CLIENT_ENTRY	shpx_client_directory[SHPX_MAX_CLIENTS];
	/* forward references */

static	void	load_winlock() ;
	u_long	winlockget() ;
	int	winlockat(), winlockdt(), winlockfree() ;
	Unsgn32	sh_wg_get_lockpages() ;

#ifdef WGAUXDEV
int     w_auxdevs_present = 0;  /* For quick check if auxdevs in use */
int     w_newwinsadded = 0;     /* For checking if new auxdevs */
#endif WGAUXDEV
	
#ifdef SH_USER

#define getscreen(ras)	0
static  WXWINLIST *grabbed_list = NULL;	/* client list of grabbed windows */
static	RASTER	alt_dev_ras = NULL; 	/* raster on alternate rache device */

static  int	gt_server_to_client[10] = 
      { 8, 9, 10, 11, 12, 13, 26, 27, 14, 15 }; /* GT plane group conversion */
#else	/* SH_USER */
	caddr_t	sh_wg_wlist = NULL;	/* list of grabbed windows */
static	int	wg_filesuffix = 0 ;	/* window grabber filename suffix */
static	int	curg_filesuffix = 0 ;	/* cursor grabber filename suffix */



	/* forward references */

static	int	curs_is_active();
static	int	get_unique_wg_filesuffix();
static	int	get_unique_curg_filesuffix();


/* code for save-under damage optimization */

static WSCRN *
getscreen_fd(fd)	/* find the wscrn structure associated with this fd */
register int	fd ;
{
register WSCRN	*sp;

    for(sp = (WSCRN *)sh_wg_wlist;sp != NULL;sp = (WSCRN *)sp->link)
	if (fd == sp->fd)
	    return(sp);
    return(NULL);
}

	/* find the wscrn structure associated with this raster */
#define	getscreen(ras)	(getscreen_fd(Get_Screen(ras->ras_screen,SCR_DEV_FD)))



static
WDEV *
getwindow(ras)		/* find the wdev structure associated with ras */
RASTER	ras;
{
    WDEV	*dp;
    WSCRN	*sp;
    WXINFO	*infop = wg_winfop(ras) ;

    sp = getscreen(ras);
    if (sp == NULL)
	return(NULL);

    for(dp = sp->wdevp;dp != NULL;dp = (WDEV *)dp->link)
	if (dp->infop == infop)
	    return(dp);
    return(NULL);
}

#ifdef	TODO
#define	getwindow(ras)	( wg_check_grab(ras) ? wg_winfop(ras)->wdev : NULL )
#endif	/* TODO */

/******************************************
 *
 * save_under_up_begin: System Shapes
 *
 *	this routine sets the screen state flag
 *	when a save-under begins to go up.
 *
 *      arguments:
 *
 *	RASTER	ras;	INPUT
 *		pointer to Shapes RASTER
 *
 *****************************************/

void
sh_wg_save_under_up_begin(ras)
RASTER  ras;
{
    WSCRN *scr = getscreen(ras);

#ifdef DEBUG
    if (scr == NULL)
	printf("save_under_up_begin can't look up screen\n");
#endif

    scr->su_state = GOING_UP;
}

/******************************************
 *
 * save_under_up_end: System Shapes
 *
 *      this routine sets the screen state flag
 *      when a save-under stops going up.
 *
 *      arguments:
 *
 *      RASTER  ras;    INPUT
 *              pointer to Shapes RASTER
 *
 *****************************************/

sh_wg_save_under_up_end(ras)
RASTER  ras;
{
    WSCRN *scr = getscreen(ras);

#ifdef DEBUG
    if (scr == NULL)
	printf("save_under_up_end can't look up screen\n");
#endif

    scr->su_state = NOSTATE;
}

/******************************************
 *
 * save_under_down_begin: System Shapes
 *
 *      this routine sets the screen state flag
 *      when a save-under starts going down.
 *
 *      arguments:
 *
 *      RASTER  ras;    INPUT
 *              pointer to Shapes RASTER
 *
 *****************************************/

void
sh_wg_save_under_down_begin(ras)
RASTER  ras;
{
    WSCRN *scr = getscreen(ras);

#ifdef DEBUG
    if (scr == NULL)
	printf("save_down_down_begin can't look up screen\n");
#endif

    scr->su_state = GOING_DOWN;
}

/******************************************
 *
 * save_under_down_end: System Shapes
 *
 *      this routine sets the screen state flag
 *      when a save-under stops going down.
 *
 *      arguments:
 *
 *      RASTER  ras;    INPUT
 *              pointer to Shapes RASTER
 *
 *****************************************/

void
sh_wg_save_under_down_end(ras)
RASTER  ras;
{
    WSCRN *scr = getscreen(ras);

#ifdef DEBUG
    if (scr == NULL)
	printf("save_under_down_end can't look up screen\n");
#endif

    scr->su_state = NOSTATE;
}

/******************************************
 *
 * save_under_need_damage: System Shapes
 *
 *      this routine returns 1 if the raster
 *	needs a damage event for the takedown
 *	of the last save_under on its screen,
 *	0 otherwise.
 *
 *
 *      arguments:
 *
 *      RASTER  ras;    INPUT
 *              pointer to Shapes RASTER
 *
 *****************************************/

int
sh_wg_save_under_need_damage(ras)
RASTER  ras;
{
    WDEV *dp = getwindow(ras);

#ifdef DEBUG
    if ((dp == NULL) && wg_check_grab(ras))
	printf("save_under_need_damage: can't look up window\n");
#endif

    if (dp)
	return(dp->su_damage);
    else return(0);
}

/******************************************
 *
 * sh_wg_addwindow: System Shapes
 *
 *      add a window to the lists which
 *      lockall/unlockall control.
 *      this is support for multiple screens.
 *
 *      arguments:
 *
 *      WXINFO  *infop;         INPUT
 *              pointer to window_info
 *      int     fd;             INPUT
 *              open device file descriptor
 *
 *      returns -1 if anything doesn't go right.
 *      returns 0 if all is well.
 *
 *****************************************/

static
WDEV *
sh_wg_addwindow(devfd,infop,wscrn)
int     devfd;
WXINFO  *infop;
WSCRN	**wscrn ;
{
    WSCRN       *sp ;
    WDEV        *dp ;


    if( (sp = getscreen_fd(devfd)) == NULL ) {
	sp = (WSCRN *)malloc(sizeof(WSCRN));
	if (sp == NULL)
	    return(NULL);
	sp->wdevp = NULL;
	sp->fd = devfd;
	sp->gflag = 0;
	sp->lockallcnt = 0;
	sp->link = sh_wg_wlist ;
	sp->su_state = NOSTATE;		/* save-under state */
	sp->cursinfo = NULL ;
	sh_wg_wlist = (caddr_t) sp;
    }

    assert( wscrn != NULL ) ;

    *wscrn = sp ;

    dp = (WDEV *)malloc(sizeof(WDEV));
    if (dp == NULL)
	return(NULL);
    dp->infop = infop;
    dp->link = (caddr_t) sp->wdevp ;
    dp->su_count = 0;		/* save-under count */
    dp->su_damage = 0;		/* need damage boolean */
    dp->su_drawnon = 0;		/* save-under count drawn on */
    infop->wdev = dp ;		/* link back */
    sp->wdevp = dp;

    return(dp);
}


/******************************************
 *
 * sh_wg_delwindow: System Shapes
 *
 *      remove a window from the lists which
 *      lockall/unlockall control.
 *      this is support for multiple screens.
 *
 *      arguments:
 *
 *      WXINFO  *infop;         INPUT
 *              pointer to window_info
 *
 *      returns -1 if anything doesn't go right.
 *      returns 0 if all is well.
 *
 *****************************************/

static
int
sh_wg_delwindow(infop)
WXINFO  *infop;
{
    WSCRN       **spp,*sp;
    WDEV        **dpp,*dp;

    if (sh_wg_wlist == NULL)
        return(-1);

    /* find the appropriate dev element */
    for(spp=(WSCRN **)&sh_wg_wlist;*spp!=NULL;spp = (WSCRN **)*spp) {
        sp = *spp;
        if (sp->fd == infop->w_sdevfd) {
	    for(dpp=(WDEV **)&sp->wdevp;*dpp!=NULL;dpp = (WDEV **)*dpp) {
                dp = *dpp;
                if (infop == dp->infop) { /* delete this WDEV */
                    *dpp = (WDEV *)*(caddr_t *)dp;
		    infop->wdev = NULL ;
                    free(dp);
		    break;
                }
            }
            if (sp->wdevp == NULL) { /* delete this WSCRN */
                *spp = (WSCRN *)*(caddr_t *)sp;
                free(sp);
            }
            return(0);
        }
    }
    return(-1);
}

/******************************************
 *
 * sh_wg_destroy: System Shapes
 *
 *	cleanup  Window Grabber:
 *		unmap lock page
 *		tell kernel to free lock page
 *		close shared memory file
 *		unmap window_info pointer
 *		unlink window info from global list
 *
 *	arguments:
 *
 *	WXINFO	*infop;		INPUT
 *		pointer to window_info
 *
 *	returns -1 if anything doesn't go right.
 *	returns 0 if all is well.
 *
 *****************************************/

/*ARGSUSED*/
static
int
sh_wg_destroy(infop)
WXINFO	*infop;
{
	int	devfd	= 	infop->w_sdevfd;
	Unsgn32	*lockp	= 	infop->w_slockp;
	Unsgn32	*unlockp = 	infop->w_sunlockp;
	Unsgn32	cookie =	infop->w_cookie ;
	int	locktype =	infop->w_locktype ;
	char	wfn[sizeof(GRABFILE)+NDIGITS+1];
	CURGINFO *curgp ;
	SHARED_RETAINED_INFO 	*rinfop;

	strcpy(wfn,GRABFILE);
	sprintf(wfn+sizeof(GRABFILE)-1,"%08x",infop->w_filesuffix);

	if (infop->w_srefcnt == 0)
	    WG_LOCK(lockp);

	infop->w_org.x = 0;
	infop->w_org.y = 0;

	infop->w_dim.x = 0;
	infop->w_dim.y = 0;

	infop->w_window_boundary.xleft =
	infop->w_window_boundary.ytop =
	infop->w_window_boundary.width =
	infop->w_window_boundary.height = 0 ;

	infop->w_flag |= WMODIF;
	infop->w_clipseq++;
	infop->w_chng_cnt++;

	rinfop = (SHARED_RETAINED_INFO *)infop->w_srtndlink;
	if (rinfop) {
	    rinfop->s_wxlink = NULL;
	    infop->w_srtndlink = NULL;
	}

	memset(&infop->w_shape,0,sizeof(struct class_SHAPE));
	infop->w_shape.shape_flags = SH_WX_EMPTY ;
	infop->w_cliparray = Y_EOL;

#ifdef WGAUXDEV
        /*
         * Zap the AuxDev stuff. Basically check if the device for this
         * window is used more than once and, if not, close the fd.
         */
        if (infop->w_auxdevfd >= 0) {
            WSCRN       **spp, *sp;
            WDEV        *dp;
            int         DevFD, FoundMultiple;

#ifdef  DBGMSG
            fprintf(stderr, "CLOSING %s\n", infop->w_auxdevname);
#endif  DBGMSG
            /*
             * See if this device type is used anyplace else. If it is,
             * set up the next occurance as the 'live' one.
             */

            DevFD = infop->w_auxdevfd;
            FoundMultiple = 0;
            for(spp = (WSCRN **)&sh_wg_wlist; *spp != NULL; spp = (WSCRN **)*spp)
              {
                  sp = *spp;

                  if (sp->fd == infop->w_sdevfd)
                    for (dp = sp->wdevp; dp != NULL; dp = (WDEV *)dp->link)
                      if (dp->infop)
                        if ((dp->infop != infop) &&
                            (dp->infop->w_auxdevfd >= 0) &&
                            (dp->infop->w_auxdevfd == DevFD))
                          {
                              FoundMultiple = 1;
                              if (infop->w_auxserveronly == 0)
                                  dp->infop->w_auxserveronly = (short)0;
                              break;
                          }
              }

            /*
             * We didn't find anyplace else this device type was used, so
             * it's safe to axe it.
             */
            if (!FoundMultiple)
              close(infop->w_auxdevfd);

            /* Just to be sure ... */
            infop->w_auxdevid = (short)0;
            infop->w_auxdevname[0] = 0;
            infop->w_auxdevname[1] = 0;
            infop->w_auxdevname[2] = 0;
            infop->w_auxdevname[3] = 0;
            infop->w_auxdevfd = -1;
        }
#endif WGAUXDEV

	if (infop->w_srefcnt == 0)
	    WG_UNLOCK(unlockp);

	/* If there is an associated cursor grabber page deal with it */
	if (curgp = infop->c_sinfo) {

	    int	    index, ref_cnt, fd;
	    char    cfn[sizeof(CURGFILE)+NDIGITS+1];
	    u_int   c_filesuffix;

	    ref_cnt = --curgp->c_ref_cnt;
	    if (ref_cnt == 0) {
		if (curs_is_active(devfd)) {
			Set_Cursor(sh_cursor, CURS_GRAB_PAGE, NULL);
				/* must use macro, don't set directly */
			}

		c_filesuffix = curgp->c_filesuffix;
		strcpy(cfn,CURGFILE);
		sprintf(cfn+sizeof(CURGFILE)-1, "%08x", c_filesuffix);

		sh_wg_release_lockpages(devfd, locktype, cookie, lockp, unlockp) ;
		release_cursinfop(curgp, curgp->c_scurgfd, cfn) ;
		infop->c_sinfo = NULL ;
	    }
	}
	else
	{
	    /* nuke private lock pages */
	    sh_wg_release_lockpages(devfd, locktype, cookie, lockp, unlockp) ;
	}

	sh_wg_delwindow(infop) ;

	release_infop(infop, 0, wfn) ;

	return(0);
}


/******************************************
 *
 * sh_wg_init_shared_retained: System Shapes
 *
 *	create/open and mmap shared retained raster info page
 *	mmap RAS_DIM sized pixel page
 *	if not RAS_CACHED, copy raster to shared pixel page, change RAS_DATA
 *	initialize info page
 *
 *	arguments:
 *
 *	RASTER	ras;		INPUT
 *		retained raster to be shared
 *	Unsgn32	xid;		INPUT
 *		X11 window id of grabbed window with this retained raster
 *
 *	returns 0 if anything doesn't go right.
 *	returns 1 if all is well.
 *
 *****************************************/

int
sh_wg_init_shared_retained(ras, xid)
RASTER	ras;
Unsgn32	xid;
{
extern	char *sh_shared_retained_path;
extern	Unsgn32 sh_shared_retained_port;
extern	void sh_wg_lockall();
extern	void sh_wg_unlockall();
	SHARED_RETAINED_INFO 	*infop;
	char			s_fn[256];
	int			s_fd;
	Unsgn32			size, linebytes;

	s_fn[0] = 0;
/*
 *	Use server command line -sharedretainedpath variable for file path if
 *	it is set, else use /tmp.  This is because these files can be very big
 *	and there usually isn't much space in /tmp.
 */
        if ((sh_shared_retained_path) && (strlen(sh_shared_retained_path) > 0))
	    strcpy(s_fn, sh_shared_retained_path);
        else strcpy(s_fn, "/tmp");
	strcat(s_fn, "/shrtndm");
	size = strlen(s_fn);
	sprintf(s_fn+size,"%01x.%08x", sh_shared_retained_port, xid);

	sh_wg_lockall(NULL);

        if ((s_fd = open(s_fn,O_CREAT | O_RDWR | O_TRUNC,0666))<0) {
	    sh_wg_unlockall(NULL);
	    return(0);
	}
	chmod(s_fn, 0666);
	
#ifdef SYSV
	pagesize = sysconf(_SC_PAGESIZE);
#else
	pagesize = getpagesize();
#endif

	if (ftruncate(s_fd, pagesize)<0) {
	    unlink(s_fn);
	    close(s_fd);
	    sh_wg_unlockall(NULL);
	    return(0);
	}

	/* map the shared_retained_info area */
        infop = (SHARED_RETAINED_INFO *)mmap(0,
			    pagesize,
			    PROT_READ|PROT_WRITE,
			    MAP_SHARED,
			    s_fd,
			    (off_t)0);

	if (infop == (SHARED_RETAINED_INFO *)-1) {
	    unlink(s_fn);
	    close(s_fd);
	    sh_wg_unlockall(NULL);
	    return(0);
	}

	/* just in case */
	infop->obsolete = 0;
	infop->s_modified = 1;

	/* map the pixel page */

	linebytes = (((int)(Get_Raster(ras, RAS_WIDTH) *
		       ras->RAS_DEPTH + 7)>>3)+3)&~3;

	size = linebytes * Get_Raster(ras, RAS_HEIGHT);

	if (ftruncate(s_fd, pagesize + size)<0) {
	    infop->obsolete = 1;
	    infop->s_modified++;
	    munmap((caddr_t)infop, pagesize);
	    unlink(s_fn);
	    close(s_fd);
	    sh_wg_unlockall(NULL);
	    return(0);
	}

 	infop->s_pixels = (Unsgn8 *)mmap(0,
			size,
			PROT_READ|PROT_WRITE,
			MAP_SHARED,
			s_fd,(off_t)pagesize);

	if (infop->s_pixels == (Unsgn8 *)-1) {
	    infop->obsolete = 1;
	    infop->s_modified++;
	    munmap((caddr_t)infop, pagesize);
	    unlink(s_fn);
	    close(s_fd);
	    sh_wg_unlockall(NULL);
	    return(0);
	}

	infop->magic = RTNDMAGIC;
	infop->version = RTNDVERS;
	infop->cached = 0;
	infop->s_cacheseq = 0;
	infop->s_wxlink = NULL;
	infop->first_mmap_offset = pagesize;
	infop->device_offset = ((Unsgn32)(&infop->dev_info)) - (Unsgn32)infop;
	infop->dev_info.gx.basex = 0;
	infop->dev_info.gx.basey = 0;
	infop->dev_info.gx.mode = 0;
	infop->width = Get_Raster(ras, RAS_WIDTH);
	infop->height = Get_Raster(ras, RAS_HEIGHT);
	infop->s_size = size;
	infop->scr_name[0] = 0;

	if (Get_Raster(ras, RAS_CACHED)) {
	    infop->cached = 1;
	    infop->s_cacheseq++;
	    infop->device = FBTYPE_SUNFAST_COLOR;
	    infop->linebytes = Get_Raster(ras, RAS_LINEBYTES);
	    infop->dev_info.gx.basex = ras->ras_base.x;
	    infop->dev_info.gx.basey = ras->ras_base.y;
	    infop->dev_info.gx.mode = ras->ras_screen->SCR_DB_RAS_COUNT;
	    strcpy(infop->scr_name, ras->ras_screen->SCR_NAME);
	} else {
	    infop->linebytes = linebytes;
	    switch (ras->RAS_DEPTH)
	      {
	       case 1:
	       Read_Raster(ras, infop->s_pixels, RAS_ALIGN_32 | RAS_DEPTH_1);
	       break;

	       case 8:
	       Read_Raster(ras, infop->s_pixels, RAS_ALIGN_32 | RAS_DEPTH_8);
	       break;

	       case 32:
	       Read_Raster(ras, infop->s_pixels, RAS_ALIGN_32 | RAS_DEPTH_32);
	       break;

	       default:
	       Error_Internal(SH_RAS_DEPTH,"Set_Raster:Illegal raster depth.");
	       return;
	      }
	    Destroy_Obj(ras->RAS_DATA);
	    ras->RAS_DATA = infop->s_pixels;
	}

	infop->s_fd = 0; /* no longer needed */

	close(s_fd);

	strcpy(infop->fn, s_fn);

	ras->ras_infop = (Unsgn32 *)infop;	
	infop->s_modified++;

	sh_wg_unlockall(NULL);

	return(1);	
}


/******************************************
 *
 * sh_wg_set_shared_retained_screen_ras: System Shapes
 *
 *	link shared retained and screen rasters
 *
 *	arguments:
 *
 *	RASTER	rras;		INPUT
 *		retained raster to be shared
 *	RASTER	sras;		INPUT
 *		screen raster to set up links with
 *
 *	returns 0 if anything doesn't go right.
 *	returns 1 if all is well.
 *
 *****************************************/

int
sh_wg_set_shared_retained_screen_ras(rras, sras)
RASTER	rras;
RASTER	sras;
{
extern	void sh_wg_lockall();
extern	void sh_wg_unlockall();
	SHARED_RETAINED_INFO 	*rinfop;
	WXINFO  *sinfop;

	sh_wg_lockall(NULL);
	if (((rinfop = (SHARED_RETAINED_INFO *)rras->ras_infop) != 
	    	(SHARED_RETAINED_INFO *)sh_wg_dummy) &&
	    ((sinfop = (WXINFO *)sras->ras_infop) != (WXINFO *)sh_wg_dummy)) {
	
	    rinfop->s_wxlink = (Unsgn8 *)sinfop;
	    sinfop->w_srtndlink = (char *)rinfop;    
	    sinfop->w_chng_cnt++;
	}
	sh_wg_unlockall(NULL);

}


/******************************************
 *
 * sh_wg_destroy_shared_retained: System Shapes
 *
 *	Unmap pixel page.
 *	Unmap shared retained info page.
 *	If RAS_DATA points to shared memory area, raster is reallocated in
 *	  system memory.
 *
 *	arguments:
 *
 *	RASTER	ras;		INPUT
 *		shared retained raster being destroyed
 *
 *****************************************/

int
sh_wg_destroy_shared_retained(ras)
RASTER	ras;
{
	SHARED_RETAINED_INFO 	*infop;
	WXINFO			*sinfop;
	Unsgn32			linebytes, size;
	Unsgn8			*new_mem;

#ifdef SYSV 
        pagesize = sysconf(_SC_PAGESIZE);
#else
	pagesize = getpagesize();
#endif

	if ((infop = (SHARED_RETAINED_INFO *)ras->ras_infop) != 
	    	(SHARED_RETAINED_INFO *)sh_wg_dummy) {
	    infop->obsolete = 1;
	    infop->s_modified++;
	    sinfop = (WXINFO *)infop->s_wxlink;
	    if (sinfop) {
		sinfop->w_chng_cnt++;
		sinfop->w_srtndlink = NULL;
		infop->s_wxlink = NULL;
	    }	
	    unlink((char *)infop->fn);
	    if (ras->RAS_DATA == infop->s_pixels)
	      {
		ras->RAS_DATA = NULL;
		linebytes = (((int)(Get_Raster(ras, RAS_WIDTH) *
			ras->RAS_DEPTH + 7)>>3)+3)&~3;
		size = linebytes * Get_Raster(ras, RAS_HEIGHT);
		if (!(new_mem = (unsigned char *)New_Obj(CLASS_RAS_DATA,size)))
		  {
		   Error_Internal(SH_RAS_CREATE,
				"Set_Raster: Cannot allocate raster.");
		  }
		else
		  {
		    Assign_Obj(&(ras->RAS_DATA), new_mem);
		    switch (ras->RAS_DEPTH)
		     {
		       case 1:
		       Write_Raster(ras, infop->s_pixels,
					RAS_ALIGN_32 | RAS_DEPTH_1);
		       break;

		       case 8:
		       Write_Raster(ras, infop->s_pixels,
					RAS_ALIGN_32 | RAS_DEPTH_8);
		       break;

		       case 32:
		       Write_Raster(ras, infop->s_pixels,
					RAS_ALIGN_32 | RAS_DEPTH_32);
		       break;

		       default:
		       Error_Internal(SH_RAS_DEPTH,
					"Set_Raster:Illegal raster depth.");
		       return;
		     }
		 }
	      }
	    munmap((caddr_t)infop->s_pixels, infop->s_size);
	    munmap((caddr_t)infop, pagesize);
	    ras->ras_infop = sh_wg_dummy;
	}	
}


/******************************************
 *
 * sh_wg_init_shared_pixmap: System Shapes
 *
 *	create/open and mmap shared pixmap file
 *	mmap shared pixmap directory for this client
 *	if not RAS_CACHED, copy raster to shared pixel page, change RAS_DATA
 *	initialize info page
 *
 *	arguments:
 *
 *	RASTER	ras;		INPUT
 *		pixmap raster to be shared
 *	Unsgn32	xid;		INPUT
 *		X11 id of drawable associated with this pixmap raster
 *	Unsgn32 sh_wg_shpx_client_id; * global variable *
 *
 *	returns 0 if anything doesn't go right.
 *	returns 1 if all is well.
 *
 *****************************************/

int
sh_wg_init_shared_pixmap(ras, xid)
RASTER	ras;
Unsgn32	xid;
{
extern	char *sh_shared_retained_path;
extern	Unsgn32 sh_shared_retained_port;
extern	void sh_wg_lockall();
extern	void sh_wg_unlockall();
	SHARED_PIXMAP_INFO 	*infop;
	SHPX_DIRECTORY		*shpx_dir;
	char			s_fn[256];
	char			d_fn[256];
	char			f_fn[256];
	int			s_fd, i, entry_found;
	Unsgn32			size, linebytes;

	/* initialize, if necessary, including removing all existing files */
	if (shpx_client_count == 0) { 
	    DIR *dirp;
	    struct dirent *dp;

	    d_fn[0] = 0;
/*
 *	Use server command line -sharedretainedpath variable for file path if
 *	it is set, else use /tmp.  This is because these files can be very big
 *	and there usually isn't much space in /tmp.
 */
	    if ((sh_shared_retained_path) &&
		(strlen(sh_shared_retained_path) > 0))
		strcpy(d_fn, sh_shared_retained_path);
	    else strcpy(d_fn, "/tmp");

	    if ((dirp = opendir(d_fn)) != NULL) {
		strcat(d_fn, "/");
		s_fn[0] = 0;
		strcat(s_fn, "shpxm");
		size = strlen(s_fn);
		sprintf(s_fn+size,"%01x", sh_shared_retained_port);
		size = strlen(s_fn);
		for (dp = readdir(dirp); dp != NULL; dp = readdir(dirp))
		    if (!strncmp(dp->d_name, s_fn, size)) {
			f_fn[0] = 0;
			strcpy(f_fn, d_fn);
			strcat(f_fn, dp->d_name);
			unlink(f_fn);
		    }
		closedir(dirp);
	    }

	    for (i = 0; i < SHPX_MAX_CLIENTS; i++) {
		shpx_client_directory[i].cid = 0;
		shpx_client_directory[i].shpx_directory = NULL;
		shpx_client_directory[i].fd = 0;
		shpx_client_directory[i].size = 0; /* unused by server */
	    }
	} else {
	    i = 0;
	    while ((i < SHPX_MAX_CLIENTS) &&
		(shpx_client_directory[i].cid != sh_wg_shpx_client_id))
		i++;
	    if ((i == SHPX_MAX_CLIENTS) &&
		(shpx_client_count == SHPX_MAX_CLIENTS))
		return(0);
        }

	s_fn[0] = 0;
/*
 *	Use server command line -sharedretainedpath variable for file path if
 *	it is set, else use /tmp.  This is because these files can be very big
 *	and there usually isn't much space in /tmp.
 */
        if ((sh_shared_retained_path) && (strlen(sh_shared_retained_path) > 0))
	    strcpy(s_fn, sh_shared_retained_path);
        else strcpy(s_fn, "/tmp");
	strcat(s_fn, "/shpxm");
	size = strlen(s_fn);
	sprintf(s_fn+size,"%01x.%08x",
	    sh_shared_retained_port, sh_wg_shpx_client_id);

	sh_wg_lockall(NULL);

#ifdef SYSV
	pagesize = sysconf(_SC_PAGESIZE);
#else
	pagesize = getpagesize();
#endif

	if ((shpx_client_count > 0) && (i < SHPX_MAX_CLIENTS)) {
	    if ((s_fd = open(s_fn,O_RDWR,0666))<0) {
		sh_wg_unlockall(NULL);
		return(0);
	    }
	    shpx_dir = shpx_client_directory[i].shpx_directory;	
	} else {
	    i = 0;
	    while ((i < SHPX_MAX_CLIENTS) &&
		(shpx_client_directory[i].cid != 0))
		i++;
 
	    if ((s_fd = open(s_fn,O_CREAT | O_RDWR | O_TRUNC,0666))<0) {
		sh_wg_unlockall(NULL);
		return(0);
	    }
	    chmod(s_fn, 0666);

	    if (ftruncate(s_fd, pagesize)<0) {
		unlink(s_fn);
		close(s_fd);
		sh_wg_unlockall(NULL);
		return(0);
	    }
	
	    /* map the shpx directory for this client and map at 4 megabytes */
	    shpx_dir =   (SHPX_DIRECTORY *)mmap(0,
				MAXSHPXMEMSIZE,
				PROT_READ|PROT_WRITE,
				MAP_SHARED,
				s_fd,
				(off_t)0);

	    if (shpx_dir == (SHPX_DIRECTORY *)-1) {
		unlink(s_fn);
		close(s_fd);
		sh_wg_unlockall(NULL);
		return(0);
	    }

	    shpx_client_count++;

	    shpx_client_directory[i].cid = sh_wg_shpx_client_id;	    
	    shpx_client_directory[i].shpx_directory = shpx_dir;
	    shpx_client_directory[i].fd = 0; /* no longer need to save it */
	
	    for (i = 0; i < SHPX_MAX_PIXMAPS; i++) {
		shpx_dir[i].shpx_entry.xid = 0;
		shpx_dir[i].shpx_entry.offset = 0;
		shpx_dir[i].shpx_entry.size = 0;
	    }
	
	    shpx_dir[0].shpx_entry_0.s_fd = 0; /* no longer need to save it */
	    shpx_dir[0].shpx_entry_0.offset = pagesize;
	    shpx_dir[0].shpx_entry_0.s_size = pagesize;
	    shpx_dir[1].shpx_entry_1.s_next_offset = pagesize;
	}

	/* determine size of the pixel page */

	linebytes = (((int)(Get_Raster(ras, RAS_WIDTH) *
		       ras->RAS_DEPTH + 7)>>3)+3)&~3;

	size = linebytes * Get_Raster(ras, RAS_HEIGHT);

	size += sizeof(struct shared_pixmap_info);

	i = 2;
	entry_found = 0;
	while ((i < SHPX_MAX_PIXMAPS) && (!entry_found)) {
	    if (shpx_dir[i].shpx_entry.xid != 0) i++;
	    else if (shpx_dir[i].shpx_entry.size > (size << 1)) i++;
	    else if ((shpx_dir[i].shpx_entry.size > 0) &&
		     (size > shpx_dir[i].shpx_entry.size)) i++;
	    else entry_found = 1;
	}     

	if (!entry_found) {
	    sh_wg_unlockall(NULL);
	    close(s_fd);
	    return(0);
	}

	if (shpx_dir[i].shpx_entry.size == 0) {
	    if (shpx_dir[1].shpx_entry_1.s_next_offset + size >
		shpx_dir[0].shpx_entry_0.s_size) {
		
/*
 * Limit file size to 4 Megs max., this allows initial mapping of 1 contiguous
 * address space where all offsets are relative to a single base virtual
 * address.
 */
		if (ROUNDUP(size+shpx_dir[0].shpx_entry_0.s_size)>MAXSHPXMEMSIZE) {
		    sh_wg_unlockall(NULL);
		    close(s_fd);
		    return(0);
	        }

		if (ftruncate(s_fd,
		    ROUNDUP(size + shpx_dir[0].shpx_entry_0.s_size)) < 0) {
		    sh_wg_unlockall(NULL);
		    close(s_fd);
		    return(0);
		}
		
		shpx_dir[i].shpx_entry.offset =
		    shpx_dir[1].shpx_entry_1.s_next_offset;
		shpx_dir[1].shpx_entry_1.s_next_offset += size;
		shpx_dir[i].shpx_entry.size = size;
		shpx_dir[i].shpx_entry.xid = xid;
		shpx_dir[0].shpx_entry_0.s_size =
		    ROUNDUP(size + shpx_dir[0].shpx_entry_0.s_size);
	    } else {
		shpx_dir[i].shpx_entry.xid = xid;
		shpx_dir[i].shpx_entry.offset =
		    shpx_dir[1].shpx_entry_1.s_next_offset;
		shpx_dir[1].shpx_entry_1.s_next_offset += size;
		shpx_dir[i].shpx_entry.size = size;
	    } 	    
	} else {
	    shpx_dir[i].shpx_entry.xid = xid;
	}

	shpx_dir[1].shpx_entry_1.s_num_shpx++;
	shpx_dir[1].shpx_entry_1.s_dir_seq++;

	infop = (SHARED_PIXMAP_INFO *)
		(((Unsgn8 *)shpx_dir) + shpx_dir[i].shpx_entry.offset);

	infop->obsolete = 0;
	infop->s_modified = 1;

 	infop->s_pixels = (Unsgn8 *)(infop + 1);

	infop->magic = PXMPMAGIC;
	infop->version = PXMPVERS;
	infop->cached = 0;
	infop->s_cacheseq = 0;
	infop->data_offset = sizeof(struct shared_pixmap_info);
	infop->device_offset = ((Unsgn32)(&infop->dev_info)) - (Unsgn32)infop;
	infop->dev_info.gx.basex = 0;
	infop->dev_info.gx.basey = 0;
	infop->dev_info.gx.mode = 0;
	infop->width = Get_Raster(ras, RAS_WIDTH);
	infop->height = Get_Raster(ras, RAS_HEIGHT);
	infop->s_size = size - sizeof(struct shared_pixmap_info);
	infop->scr_name[0] = 0;

	if (Get_Raster(ras, RAS_CACHED)) {
	    infop->cached = 1;
	    infop->s_cacheseq++;
	    infop->device = FBTYPE_SUNFAST_COLOR;
	    infop->linebytes = Get_Raster(ras, RAS_LINEBYTES);
	    infop->dev_info.gx.basex = ras->ras_base.x;
	    infop->dev_info.gx.basey = ras->ras_base.y;
	    infop->dev_info.gx.mode = ras->ras_screen->SCR_DB_RAS_COUNT;
	    strcpy(infop->scr_name, ras->ras_screen->SCR_NAME);
	} else {
	    infop->linebytes = linebytes;
	    switch (ras->RAS_DEPTH)
	      {
	       case 1:
	       Read_Raster(ras, infop->s_pixels, RAS_ALIGN_32 | RAS_DEPTH_1);
	       break;

	       case 8:
	       Read_Raster(ras, infop->s_pixels, RAS_ALIGN_32 | RAS_DEPTH_8);
	       break;

	       case 32:
	       Read_Raster(ras, infop->s_pixels, RAS_ALIGN_32 | RAS_DEPTH_32);
	       break;

	       default:
	       Error_Internal(SH_RAS_DEPTH,"Set_Raster:Illegal raster depth.");
	       return;
	      }
	    Destroy_Obj(ras->RAS_DATA);
	    ras->RAS_DATA = infop->s_pixels;
	}

	infop->s_fd = 0; /* no longer needed */
	infop->s_dir_index = i;
	infop->s_shpx_dir = shpx_dir;

	ras->ras_infop = (Unsgn32 *)infop;	
	infop->s_modified++;

	sh_wg_unlockall(NULL);

	close(s_fd);

	return(1);	
}


/******************************************
 *
 * sh_wg_destroy_shared_pixmap: System Shapes
 *
 *	Remove pixmap from client's pixmap directory.
 *	If RAS_DATA points to shared memory area, raster is reallocated in
 *	  system memory.
 *
 *	arguments:
 *
 *	RASTER	ras;		INPUT
 *		shared retained raster being destroyed
 *
 *****************************************/

int
sh_wg_destroy_shared_pixmap(ras)
RASTER	ras;
{
extern	char *sh_shared_retained_path;
extern	Unsgn32 sh_shared_retained_port;
extern	void sh_wg_lockall();
extern	void sh_wg_unlockall();
	SHARED_PIXMAP_INFO 	*infop;
	SHPX_DIRECTORY		*shpx_dir;
	char			s_fn[256];
	int			s_fd, i;
	Unsgn32			linebytes, size;
	Unsgn8			*new_mem;

#ifdef SYSV 
        pagesize = sysconf(_SC_PAGESIZE);
#else
	pagesize = getpagesize();
#endif

	if ((infop = (SHARED_PIXMAP_INFO *)ras->ras_infop) != 
	    	(SHARED_PIXMAP_INFO *)sh_wg_dummy) {
	    infop->obsolete = 1;
	    infop->s_modified++;
	    if (ras->RAS_DATA == infop->s_pixels)
	      {
		ras->RAS_DATA = NULL;
		linebytes = (((int)(Get_Raster(ras, RAS_WIDTH) *
			ras->RAS_DEPTH + 7)>>3)+3)&~3;
		size = linebytes * Get_Raster(ras, RAS_HEIGHT);
		if (!(new_mem = (unsigned char *)New_Obj(CLASS_RAS_DATA,size)))
		  {
		   Error_Internal(SH_RAS_CREATE,
				"Set_Raster: Cannot allocate raster.");
		  }
		else
		  {
		    Assign_Obj(&(ras->RAS_DATA), new_mem);
		    switch (ras->RAS_DEPTH)
		     {
		       case 1:
		       Write_Raster(ras, infop->s_pixels,
					RAS_ALIGN_32 | RAS_DEPTH_1);
		       break;

		       case 8:
		       Write_Raster(ras, infop->s_pixels,
					RAS_ALIGN_32 | RAS_DEPTH_8);
		       break;

		       case 32:
		       Write_Raster(ras, infop->s_pixels,
					RAS_ALIGN_32 | RAS_DEPTH_32);
		       break;

		       default:
		       Error_Internal(SH_RAS_DEPTH,
					"Set_Raster:Illegal raster depth.");
		       return;
		     }
		 }
	      }
	    ras->ras_infop = sh_wg_dummy;

	    shpx_dir = infop->s_shpx_dir;
	    shpx_dir[1].shpx_entry_1.s_dir_seq++;
	    shpx_dir[1].shpx_entry_1.s_num_shpx--;
	    shpx_dir[infop->s_dir_index].shpx_entry.xid = 0;

	    if (shpx_dir[1].shpx_entry_1.s_num_shpx <= 0) {
		i = 0;
	    	while ((i < SHPX_MAX_CLIENTS) &&
		    (shpx_client_directory[i].shpx_directory != 
			shpx_dir))
			i++;

		if (i == SHPX_MAX_CLIENTS) return;

		sh_wg_lockall(NULL);

		s_fn[0] = 0;		
		if ((sh_shared_retained_path) &&
		    (strlen(sh_shared_retained_path) > 0))
		        strcpy(s_fn, sh_shared_retained_path);
		else strcpy(s_fn, "/tmp");
		strcat(s_fn, "/shpxm");
		size = strlen(s_fn);
		sprintf(s_fn+size,"%01x.%08x",
		    sh_shared_retained_port, shpx_client_directory[i].cid);

		shpx_client_directory[i].cid = 0;
		unlink(s_fn);
	        munmap((caddr_t)shpx_dir, shpx_dir[0].shpx_entry_0.s_size);
		shpx_client_count--;
		sh_wg_unlockall(NULL);
	    }
	}	
}


#endif /* NDEF SH_USER */


#ifdef SH_USER
/******************************************
 *
 * sh_wg_getwinfo:	User Shapes
 *
 *	create shared memory file for window information
 *	map to lock page
 *
 *	arguments:
 *
 *	int	devfd;	INPUT
 *		file descriptor of graphics device
 *
 *	Unsgn32	cookie;	INPUT
 *		magic cookie supplied by the server
 *
 *	returns a user virtual address for the window info structure.
 *	returns NULL if anything goes awry.
 *
 *****************************************/

WXINFO	*sh_wg_getwinfo(devfd,cookie)
int	devfd;
Unsgn32	cookie;		/* offset to lock page */
{
FAST	WXINFO	*infop;
	char	*lockp, *unlockp;
	char	wfn[sizeof(GRABFILE)+NDIGITS+1];
	int	wfd;
	int	locktype;

	strcpy(wfn,GRABFILE);
	sprintf(wfn+sizeof(GRABFILE)-1,"%08x",cookie);

        if ((wfd = open(wfn,O_RDWR,0666))<0) {
	    return((WXINFO *)NULL);
	}

	/* this is hokey... clean it up */
	/* map the wg_winfo area */
        infop = (WXINFO *)mmap(0,
			    MAXSHMEMSIZE,
			    PROT_READ|PROT_WRITE,
			    MAP_SHARED,
			    wfd,
			    (off_t)0);

	if (infop == (WXINFO *)-1) {
	    close(wfd);
	    return((WXINFO *)NULL);
	}
	
	locktype = infop->w_version >= 2 ? infop->w_locktype : WG_LOCKDEV;

	switch( locktype )
	  {
	  case WG_LOCKDEV:
	    /* map the lock page */
	    lockp = (char *)mmap(0,
			WX_PAGESZ,
			PROT_READ|PROT_WRITE,
			MAP_SHARED,
			devfd,(off_t)infop->w_cookie);

	    if (lockp == (char *)-1) {
#ifdef DEBUG
		fprintf(stderr, "wx_grab: cannot map lock page\n");
#endif
		munmap(infop, MAXSHMEMSIZE) ;
		close(wfd);
		return(NULL);
	    }

	    /* map the unlock page */
	    unlockp = (char *)mmap(0,
			WX_PAGESZ,
			PROT_READ|PROT_WRITE,
			MAP_SHARED,
			devfd,(off_t)infop->w_cookie) ;

	    if(unlockp == (char *)-1) {
#ifdef DEBUG
		fprintf(stderr, "wx_grab: cannot map unlock page\n") ;
#endif
		munmap(lockp, WX_PAGESZ) ;
		munmap(infop, MAXSHMEMSIZE) ;
		close(wfd);
		return(NULL);
	    }
	    break ;

	  case WG_WINLOCK:
	    if(winlockat(infop->w_cookie, &lockp, &unlockp) != 0 ) {
		munmap(infop, MAXSHMEMSIZE);
		close(wfd);
		return(NULL);
	    }
	    break ;
	}

	/* don't need wfd any more */
	close(wfd) ;

	/* fill out client info */
	infop->w_clockp = (Unsgn32 *)lockp;
	infop->w_cunlockp = (Unsgn32 *)unlockp;
	infop->w_cdevfd = devfd;
	infop->w_cinfofd = wfd;
	infop->w_crefcnt = 0;
        infop->w_cclipptr = (short *)((char *)infop+infop->w_clipoff);

	return(infop);
}


/******************************************
 *
 * sh_wg_init_shared_retained: User Shapes
 *
 *	open and mmap shared retained raster info page
 *	mmap RAS_DIM sized pixel page
 *	change RAS_DATA
 *
 *	arguments:
 *
 *	RASTER	ras;		INPUT
 *		retained raster to be shared
 *	Unsgn32	xid;		INPUT
 *		X11 window id of grabbed window with this retained raster
 *
 *	returns 0 if anything doesn't go right.
 *	returns 1 if all is well.
 *
 *****************************************/

int
sh_wg_init_shared_retained(ras, xid)
RASTER	ras;
Unsgn32	xid;
{
extern	char *sh_shared_retained_path;
extern	Unsgn32 sh_shared_retained_port;
extern	SCREEN	sh_rache_scr0, sh_rache_scr1;

	SHARED_RETAINED_INFO 	*infop;
	SHRX_CLIENT	 	*cinfop;
	SHARED_RETAINED_DEVICE_INFO 	*dev_infop;
	char			c_fn[256];
	int			c_fd;
	Unsgn32			size;
	SCREEN			scr;

	c_fn[0] = 0;
/*
 *	Use sh_shared_retained_path variable for file path if
 *	it is set, else use /tmp.  This is because these files can be very big
 *	and there usually isn't much space in /tmp.
 */

/*
 *	Construct shared file name and path.
 */
        if ((sh_shared_retained_path) && (strlen(sh_shared_retained_path) > 0))
	    strcpy(c_fn, sh_shared_retained_path);
        else strcpy(c_fn, "/tmp");
	strcat(c_fn, "/shrtndm");
	size = strlen(c_fn);
	sprintf(c_fn+size,"%01x.%08x", sh_shared_retained_port, xid);

        if ((c_fd = open(c_fn,O_RDWR,0666))<0) {
	    return(0);
	}

#ifdef SYSV 
        pagesize = sysconf(_SC_PAGESIZE);
#else
	pagesize = getpagesize();
#endif

	/* map the shared_retained_info area */
        infop = (SHARED_RETAINED_INFO *)mmap(0,
			    pagesize,
			    PROT_READ|PROT_WRITE,
			    MAP_SHARED,
			    c_fd,
			    (off_t)0);

	if (infop == (SHARED_RETAINED_INFO *)-1) {
	    close(c_fd);
	    return(0);
	}


	if ((infop->magic != RTNDMAGIC) || (infop->version > RTNDVERS))
	  {
	    munmap(infop, pagesize);
	    close(c_fd);
	    return(0);
	  }

/*
 * If first page is obsolete client unlinks, unmaps, and closes old file.
 * Server unlinks old file also but client unlinks it redundantly just to make
 * sure it really disappears.
 */
	if (infop->obsolete)
	  {
	    unlink(infop->fn);
	    munmap(infop, pagesize);
	    close(c_fd);
	    return(0);
	  }

	cinfop = (SHRX_CLIENT *)malloc(sizeof(SHRX_CLIENT));

	if (cinfop == NULL)
	  {
/*	    unlink(infop->fn); Direct Xlib can't do since it may share file */
	    munmap(infop, pagesize);
	    close(c_fd);
	    return(0);
	  }

	/* map the pixel page */

	cinfop->c_pixels = (Unsgn8 *)mmap(0,
			infop->s_size,
			PROT_READ|PROT_WRITE,
			MAP_SHARED,
			c_fd,(off_t)infop->first_mmap_offset);

	if (cinfop->c_pixels == (Unsgn8 *)-1) {
	    free(cinfop);
	    munmap(infop, pagesize);
	    close(c_fd);
	    return(0);
	}

	ras->RAS_DIM.x = infop->width;
	ras->RAS_DIM.y = infop->height;
	ras->ras_clip_area_set = 0;
	ras->ras_clip_key = GET_KEY();

	cinfop->c_size = infop->s_size;

	if (infop->cached) {
/*
 *	If this code can't find the the requested device information then it
 *	gives up and rejects the request.
 */
	    scr = NULL;

	    if (ras->rache_screen &&  
		(strcmp(infop->scr_name, ras->rache_screen->SCR_NAME) == 0))
		    scr = ras->rache_screen;
	    else {
		if (sh_rache_scr0 &&
		    (strcmp(infop->scr_name, sh_rache_scr0->SCR_NAME) == 0))
			scr = sh_rache_scr0;
		else if (!sh_rache_scr1) {
		    alt_dev_ras = Create_Raster(RAS_SCREEN, infop->scr_name);
		    if (alt_dev_ras)
			sh_rache_scr1 = alt_dev_ras->ras_screen; 
		} 

		if (sh_rache_scr1 &&
		    (strcmp(infop->scr_name, sh_rache_scr1->SCR_NAME) == 0))
			scr = sh_rache_scr1;
	    }

	    if (!scr) {
	        munmap(cinfop->c_pixels, cinfop->c_size);
	        munmap(infop, pagesize);
		free(cinfop);
	        close(c_fd);
	        return(0);
	    }	

/*
 * Since the shared memory raster may be removed from the offscreen cache
 * by the server at any time the client side needs to be able to deal with
 * this.  The shared memory raster will only go from uncached to cached when
 * it is first created or when the window is resized.
 */
	    dev_infop = (SHARED_RETAINED_DEVICE_INFO *)
	      	(((Unsgn8 *)infop)+infop->device_offset);
	    cinfop->c_cacheseq = infop->s_cacheseq;
	    ras->RAS_CACHED = 1;
	    ras->ras_base.x = dev_infop->gx.basex;
	    ras->ras_base.y = dev_infop->gx.basey;
	    Assign_Obj(&(ras->ras_screen), scr);
	    ras->RAS_LINEBYTES = ras->ras_screen->SCR_LINEBYTES;
	    if (!Get_Raster(ras, RAS_SHARED_RETAINED))
		Destroy_Obj(ras->RAS_DATA);
	    ras->RAS_DATA = ras->ras_screen->SCR_RAS_START;
	    Set_Obj(ras, OBJ_CLASS_TYPE, SCR_DEV_CG6);
	    ras->RAS_TYPE = RAS_SCREEN;
	    ras->ras_type_index = RAS_SCR;
	} else {
	    if (!Get_Raster(ras, RAS_SHARED_RETAINED))
		Destroy_Obj(ras->RAS_DATA);
	    switch(ras->RAS_DEPTH)
	      {
		case 1:
	        Assign_Obj(&(ras->ras_screen), sh_Scr_Virt[SCR_DEV_MEM1]);
	        Set_Obj(ras, OBJ_CLASS_TYPE, SCR_DEV_MEM1);
		break;

		case 8:
	        Assign_Obj(&(ras->ras_screen), sh_Scr_Virt[SCR_DEV_MEM8]);
	        Set_Obj(ras, OBJ_CLASS_TYPE, SCR_DEV_MEM8);
		break;

		case 32:
	        Assign_Obj(&(ras->ras_screen), sh_Scr_Virt[SCR_DEV_MEM32]);
	        Set_Obj(ras, OBJ_CLASS_TYPE, SCR_DEV_MEM32);
		break;

		default:
		Error_Internal(SH_RAS_DEPTH,
				"Set_Raster:Illegal raster depth.");
	      }
	    ras->RAS_CACHED = 0;
	    ras->RAS_TYPE = RAS_MEMORY;
	    ras->ras_type_index = RAS_MEM;
	    ras->RAS_LINEBYTES = infop->linebytes;
	    ras->RAS_DATA = cinfop->c_pixels;
	}

	cinfop->c_fd = 0;	/* don't need anymore */

	close(c_fd);

	cinfop->c_modified = infop->s_modified;
/*
 * Once the client has found a valid shared memory file it tries to make sure
 * that the file will disappear when it is no longer needed.
 */

/*	unlink(infop->fn); Direct Xlib can't do since it may share file */

	ras->ras_infop = (Unsgn32 *)infop;	

	ras->ras_cinfop = (Unsgn32 *)cinfop;

	return(1);	
}


/******************************************
 *
 * sh_wg_destroy_shared_retained: User Shapes
 *
 *	unmap pixel page
 *	unmap shared retained info page
 *
 *	arguments:
 *
 *	RASTER	ras;		INPUT
 *		shared retained raster being destroyed
 *
 *****************************************/

int
sh_wg_destroy_shared_retained(ras)
RASTER	ras;
{
	SHARED_RETAINED_INFO 	*infop;
	SHRX_CLIENT	 	*cinfop;
	Unsgn32			linebytes, size;
	Unsgn8			*new_mem;

#ifdef SYSV 
        pagesize = sysconf(_SC_PAGESIZE);
#else
	pagesize = getpagesize();
#endif

	if ((infop = (SHARED_RETAINED_INFO *)ras->ras_infop) !=
	    	     (SHARED_RETAINED_INFO *)sh_wg_dummy) {
	    cinfop = (SHRX_CLIENT *)ras->ras_cinfop;
	    if (ras->RAS_DATA == cinfop->c_pixels)
	      {
		ras->RAS_DATA = NULL;
		linebytes = (((Get_Raster(ras, RAS_WIDTH) *
			ras->RAS_DEPTH + 7)>>3)+3)&~3;
		size = linebytes * Get_Raster(ras, RAS_HEIGHT);
		if (!(new_mem = (unsigned char *)New_Obj(CLASS_RAS_DATA,size)))
		  {
		   Error_Internal(SH_RAS_CREATE,
				"Set_Raster: Cannot allocate raster.");
		  }
		else
		  {
		    Assign_Obj(&(ras->RAS_DATA), new_mem);
		    switch (ras->RAS_DEPTH)
		     {
		       case 1:
		       Write_Raster(ras, cinfop->c_pixels,
					RAS_ALIGN_32 | RAS_DEPTH_1);
		       break;

		       case 8:
		       Write_Raster(ras, cinfop->c_pixels,
					RAS_ALIGN_32 | RAS_DEPTH_8);
		       break;

		       case 32:
		       Write_Raster(ras, cinfop->c_pixels,
					RAS_ALIGN_32 | RAS_DEPTH_32);
		       break;

		       default:
		       Error_Internal(SH_RAS_DEPTH,
					"Set_Raster:Illegal raster depth.");
		       return;
		     }
		 }
	      }
	    munmap(cinfop->c_pixels, cinfop->c_size);
	    munmap(infop, pagesize);
	    ras->ras_base.x = ras->RAS_ORG.x;
	    ras->ras_base.y = ras->RAS_ORG.y;
	    ras->ras_infop = sh_wg_dummy;
	    free(cinfop);
	    ras->ras_cinfop = NULL;
	}	
}


/******************************************
 *
 * sh_wg_set_shared_retained_screen_ras: User Shapes
 *
 *    link shared retained and screen rasters
 *
 *    arguments:
 *
 *    RASTER  rras;           INPUT
 *            retained raster to be shared
 *    RASTER  sras;           INPUT
 *            screen raster to set up links with
 *
 *	dummy routine unused in User Shapes
 *
 *****************************************/

void
sh_wg_set_shared_retained_screen_ras(rras, sras)
RASTER        rras;
RASTER        sras;
{
}


/******************************************
 *
 * sh_wg_init_shared_pixmap: User Shapes
 *
 *	open and mmap shared pixmap raster file
 *	mmap RAS_DIM sized pixel page
 *	change RAS_DATA
 *
 *	arguments:
 *
 *	RASTER	ras;		INPUT
 *		pixmap raster to be shared
 *	Unsgn32	xid;		INPUT
 *		X11 window id of grabbed window with this pixmap raster
 *
 *	returns 0 if anything doesn't go right.
 *	returns 1 if all is well.
 *
 *****************************************/

int
sh_wg_init_shared_pixmap(ras, xid)
RASTER	ras;
Unsgn32	xid;
{
extern	char *sh_shared_retained_path;
extern	Unsgn32 sh_shared_retained_port;
extern	SCREEN	sh_rache_scr0, sh_rache_scr1;

	SHARED_PIXMAP_INFO 	*infop;
	SHPX_DIRECTORY		*shpx_dir;
	SHPX_CLIENT	 	*cinfop;
	SHARED_RETAINED_DEVICE_INFO 	*dev_infop;
	char			c_fn[256];
	int			c_fd, i, entry_found;
	Unsgn32			size;
	SCREEN			scr;

	if (shpx_client_count == 0) {
	    for (i = 0; i < SHPX_MAX_CLIENTS; i++) {
		shpx_client_directory[i].cid = 0;
		shpx_client_directory[i].shpx_directory = NULL;
		shpx_client_directory[i].fd = 0;
		shpx_client_directory[i].size = 0;
	    }
	} else {
	    i = 0;
	    while ((i < SHPX_MAX_CLIENTS) &&
		(shpx_client_directory[i].cid != sh_wg_shpx_client_id))
		i++;
	    if ((i == SHPX_MAX_CLIENTS) &&
		(shpx_client_count == SHPX_MAX_CLIENTS))
		return(0);
        }

	c_fn[0] = 0;
/*
 *	Use sh_shared_retained_path variable for file path if
 *	it is set, else use /tmp.  This is because these files can be very big
 *	and there usually isn't much space in /tmp.
 */

/*
 *	Construct shared file name and path.
 */
        if ((sh_shared_retained_path) && (strlen(sh_shared_retained_path) > 0))
	    strcpy(c_fn, sh_shared_retained_path);
        else strcpy(c_fn, "/tmp");
	strcat(c_fn, "/shpxm");
	size = strlen(c_fn);
	sprintf(c_fn+size,"%01x.%08x",
	    sh_shared_retained_port, sh_wg_shpx_client_id);

#ifdef SYSV 
        pagesize = sysconf(_SC_PAGESIZE);
#else
	pagesize = getpagesize();
#endif

	if ((shpx_client_count > 0) && (i < SHPX_MAX_CLIENTS)) {
	    if ((c_fd = open(c_fn,O_RDWR,0666)) < 0)
		return(0);
	    shpx_dir = shpx_client_directory[i].shpx_directory;	
	} else {
	    i = 0;
	    while ((i < SHPX_MAX_CLIENTS) &&
		(shpx_client_directory[i].cid != 0))
		i++;

	    if ((c_fd = open(c_fn,O_RDWR,0666)) < 0) {
		return(0);
	    }

	    /* map the shpx file for this client file */
	    shpx_dir =   (SHPX_DIRECTORY *)mmap(0,
				MAXSHPXMEMSIZE,
				PROT_READ | PROT_WRITE,
				MAP_SHARED,
				c_fd,
				(off_t)0);

	    if (shpx_dir == (SHPX_DIRECTORY *)-1) {
		close(c_fd);
		return(0);
	    }

	    shpx_client_count++;

	    shpx_client_directory[i].cid = sh_wg_shpx_client_id;	    
	    shpx_client_directory[i].shpx_directory = shpx_dir;
	    shpx_client_directory[i].fd = 0; /* no longer needed */
	    shpx_client_directory[i].size = shpx_dir[0].shpx_entry_0.s_size;
	}	    

	i = 2;
	entry_found = 0;
	while ((i < SHPX_MAX_PIXMAPS) && (!entry_found)) {
	    if (shpx_dir[i].shpx_entry.xid != xid) i++;
	    else entry_found = 1;
	}     

	if (!entry_found) {
	    close(c_fd);
	    return(0);
	}

	infop = (SHARED_PIXMAP_INFO *)
	    	(((Unsgn8 *)shpx_dir) + shpx_dir[i].shpx_entry.offset);

	if ((infop->magic != PXMPMAGIC) || (infop->version > PXMPVERS)) {
	    close(c_fd);
	    return(0);
	}

	if (infop->obsolete) {
	    close(c_fd);
	    return(0);
	}

	cinfop = (SHPX_CLIENT *)malloc(sizeof(SHPX_CLIENT));

	if (cinfop == NULL) {
	    close(c_fd);
	    return(0);
	}

	/* point to the pixel page */

	cinfop->c_pixels = (Unsgn8 *) (infop + 1);
	cinfop->c_dir_index = i;
	cinfop->c_dir_seq = shpx_dir[1].shpx_entry_1.s_dir_seq;
	cinfop->c_shpx_dir = shpx_dir;

	ras->RAS_DIM.x = infop->width;
	ras->RAS_DIM.y = infop->height;
	ras->ras_clip_area_set = 0;
	ras->ras_clip_key = GET_KEY();

	cinfop->c_size = infop->s_size;

	if (infop->cached) {
/*
 *	If this code can't find the the requested device information then it
 *	gives up and rejects the request.
 */
	    scr = NULL;

	    if (ras->rache_screen &&  
		(strcmp(infop->scr_name, ras->rache_screen->SCR_NAME) == 0))
		    scr = ras->rache_screen;
	    else {
		if (sh_rache_scr0 &&
		    (strcmp(infop->scr_name, sh_rache_scr0->SCR_NAME) == 0))
			scr = sh_rache_scr0;
		else if (!sh_rache_scr1)
		  {
		    alt_dev_ras = Create_Raster(RAS_SCREEN, infop->scr_name);
		    if (alt_dev_ras)
			sh_rache_scr1 = alt_dev_ras->ras_screen; 
		  } 

		if (sh_rache_scr1 &&
		    (strcmp(infop->scr_name, sh_rache_scr1->SCR_NAME) == 0))
			scr = sh_rache_scr1;
	    }

	    if (!scr) {
	        close(c_fd);
	        return(0);
	    }

/*
 * Since the shared memory raster may be removed from the offscreen cache
 * by the server at any time the client side needs to be able to deal with
 * this.  The shared memory raster will only go from uncached to cached when
 * it is first created.
 */
	    dev_infop = (SHARED_RETAINED_DEVICE_INFO *)
	      	(((Unsgn8 *)infop)+infop->device_offset);
	    cinfop->c_cacheseq = infop->s_cacheseq;
	    ras->RAS_CACHED = 1;
	    ras->ras_base.x = dev_infop->gx.basex;
	    ras->ras_base.y = dev_infop->gx.basey;
	    Assign_Obj(&(ras->ras_screen), scr);
	    ras->RAS_LINEBYTES = ras->ras_screen->SCR_LINEBYTES;
	    if (!Get_Raster(ras, RAS_SHARED_PIXMAP))
		Destroy_Obj(ras->RAS_DATA);
	    ras->RAS_DATA = ras->ras_screen->SCR_RAS_START;
	    Set_Obj(ras, OBJ_CLASS_TYPE, SCR_DEV_CG6);
	    ras->RAS_TYPE = RAS_SCREEN;
	    ras->ras_type_index = RAS_SCR;
	} else {
	    if (!Get_Raster(ras, RAS_SHARED_PIXMAP))
		Destroy_Obj(ras->RAS_DATA);
	    switch(ras->RAS_DEPTH)
	      {
		case 1:
	        Assign_Obj(&(ras->ras_screen), sh_Scr_Virt[SCR_DEV_MEM1]);
	        Set_Obj(ras, OBJ_CLASS_TYPE, SCR_DEV_MEM1);
		break;

		case 8:
	        Assign_Obj(&(ras->ras_screen), sh_Scr_Virt[SCR_DEV_MEM8]);
	        Set_Obj(ras, OBJ_CLASS_TYPE, SCR_DEV_MEM8);
		break;

		case 32:
	        Assign_Obj(&(ras->ras_screen), sh_Scr_Virt[SCR_DEV_MEM32]);
	        Set_Obj(ras, OBJ_CLASS_TYPE, SCR_DEV_MEM32);
		break;

		default:
		Error_Internal(SH_RAS_DEPTH,
				"Set_Raster:Illegal raster depth.");
	      }
	    ras->RAS_CACHED = 0;
	    ras->RAS_TYPE = RAS_MEMORY;
	    ras->ras_type_index = RAS_MEM;
	    ras->RAS_LINEBYTES = infop->linebytes;
	    ras->RAS_DATA = cinfop->c_pixels;
	}

	cinfop->c_fd = 0; /* no longer needed */
	
	close(c_fd);

	cinfop->c_modified = infop->s_modified;

	ras->ras_infop = (Unsgn32 *)infop;	

	ras->ras_cinfop = (Unsgn32 *)cinfop;

	return(1);	
}


/******************************************
 *
 * sh_wg_destroy_shared_pixmap: User Shapes
 *
 *	arguments:
 *
 *	RASTER	ras;		INPUT
 *		shared pixmap raster being destroyed
 *
 *****************************************/

int
sh_wg_destroy_shared_pixmap(ras)
RASTER	ras;
{
	SHARED_PIXMAP_INFO 	*infop;
	SHPX_CLIENT	 	*cinfop;
	int			c_fd;
	Unsgn32			linebytes, size;
	Unsgn8			*new_mem;

#ifdef SYSV 
        pagesize = sysconf(_SC_PAGESIZE);
#else
	pagesize = getpagesize();
#endif

	if ((infop = (SHARED_PIXMAP_INFO *)ras->ras_infop) !=
	    	     (SHARED_PIXMAP_INFO *)sh_wg_dummy) {
	    cinfop = (SHPX_CLIENT *)ras->ras_cinfop;
	    if (ras->RAS_DATA == cinfop->c_pixels)
	      {
		ras->RAS_DATA = NULL;
		linebytes = (((Get_Raster(ras, RAS_WIDTH) *
			ras->RAS_DEPTH + 7)>>3)+3)&~3;
		size = linebytes * Get_Raster(ras, RAS_HEIGHT);
		if (!(new_mem = (unsigned char *)New_Obj(CLASS_RAS_DATA,size)))
		  {
		   Error_Internal(SH_RAS_CREATE,
				"Set_Raster: Cannot allocate raster.");
		  }
		else
		  {
		    Assign_Obj(&(ras->RAS_DATA), new_mem);
		    switch (ras->RAS_DEPTH)
		     {
		       case 1:
		       Write_Raster(ras, cinfop->c_pixels,
					RAS_ALIGN_32 | RAS_DEPTH_1);
		       break;

		       case 8:
		       Write_Raster(ras, cinfop->c_pixels,
					RAS_ALIGN_32 | RAS_DEPTH_8);
		       break;

		       case 32:
		       Write_Raster(ras, cinfop->c_pixels,
					RAS_ALIGN_32 | RAS_DEPTH_32);
		       break;

		       default:
		       Error_Internal(SH_RAS_DEPTH,
					"Set_Raster:Illegal raster depth.");
		       return;
		     }
		 }
	      }
	    ras->ras_base.x = ras->RAS_ORG.x;
	    ras->ras_base.y = ras->RAS_ORG.y;
	    ras->ras_infop = sh_wg_dummy;
	    ras->ras_cinfop = NULL;
	    if (cinfop &&
		(cinfop->c_shpx_dir[1].shpx_entry_1.s_num_shpx <= 1)) {
		if (shpx_client_directory[cinfop->c_dir_index].cid != 0) {
		    shpx_client_directory[cinfop->c_dir_index].cid = 0;
		    if (shpx_client_count > 0)
		        shpx_client_count--;		    
		}
	    }
	    free(cinfop);
	}	
}


/******************************************
 *
 * sh_wg_destroy_shared_pixmap_client: User Shapes
 *
 *	arguments:
 *
 *	unsigned long cid;	INPUT
 *		shared pixmap client
 *
 *****************************************/

int
sh_wg_destroy_shared_pixmap_client(cid)
Unsgn32 cid;
{
	Sgn32 i;

	i = 0;
	while ((i < SHPX_MAX_CLIENTS) &&
	    (shpx_client_directory[i].cid != cid))
		i++;
	if (i == SHPX_MAX_CLIENTS)
	    return(0);
	shpx_client_directory[i].cid = 0;
	if (shpx_client_count > 0)
	    shpx_client_count--;		    
}

#endif	/* SH_USER */


#ifndef SH_USER
/***************************************************************
 *
 * sh_wg_createwinfo:	System Shapes
 *
 *	create and map to the lock pages.
 *	create a shared memory file.
 *	link new window info structure onto global list.
 *
 *	arguments:
 *
 *	int	devfd;				INPUT
 *		file descriptor of graphics device.
 *
 *	char	*devname;			INPUT
 *		file descriptor of graphics device.
 *
 *	int	new				INPUT
 *		Indicates new-protocol client.  Old-protocol clients
 *		do not understand /dev/lock and may not understand
 *		cursor-grabber.
 *
 *	int	dga_avail			INPUT
 *		One of RAS_DGA_AVAIL, RAS_DGA_CURS.  See sh_RAS.h
 *
 *	RASTER	ras				INPUT
 *		The raster.
 *
 * 	returns the user virtual address of the info page if
 *	everything is successful, NULL otherwise.
 *
 ***************************************************************/

/*ARGSUSED*/
Unsgn32
sh_wg_createwinfo(devfd, devname, new, dga_avail, ras)
int	devfd;
char	*devname;
int	new, dga_avail ;
RASTER	ras ;
{
	WXINFO	*infop,*tmp;
	CURGINFO *curgp ;
	WDEV	*wdev ;
	WSCRN	*wscrn ;
	char	fn[sizeof(GRABFILE)+NDIGITS+1],
		cfn[sizeof(CURGFILE)+NDIGITS+1];
	char	*lock, *start;
	WX_LOCKP_T	lockp, unlockp ;
	Unsgn32	cookie;
	int	infofd, curgfd;
	int	locktype ;
	int	newcur = 0;
	int	filesuffix;


	/* create the shared memory file */

	filesuffix = get_unique_wg_filesuffix();

	strcpy(fn,GRABFILE);
	sprintf(fn+sizeof(GRABFILE)-1,"%08x",filesuffix);

	if ((infofd = open(fn,O_RDWR|O_CREAT|O_TRUNC,0666))<0)
		return(NULL);

	chmod(fn, 0666);

	if (ftruncate(infofd,/* (off_t)sizeof(WXINFO)*/ MINSHMEMSIZE)<0) {
		close(infofd);
		unlink(fn);
		return(NULL);
	}

	infop = (WXINFO *)mmap(0,
			MAXSHMEMSIZE, /* sizeof(WXINFO)+MAX possible extra */
			PROT_READ|PROT_WRITE,
			MAP_SHARED, infofd, (off_t)0);

	if (infop == (WXINFO *)-1) {
		close(infofd);
		unlink(fn);
		return(NULL);
	}
	/* fill in the misc winfo stuff */
	infop->w_magic = WXMAGIC;
	infop->w_version = WXVERS;
	infop->w_flag = 0;
	memccpy(infop->w_devname, devname, '\0',
	    sizeof(infop->w_devname)) ;		/* this is dangerous */

	/* fill in server's window info stuff */
	infop->w_srefcnt = 0;
	infop->w_sinfofd = 0; /* field no longer used */
	infop->w_sdevfd = devfd;

	infop->c_filesuffix = 0; /* so the get_unique_curg_filesuffix routine
				    will not see garbage in any window's
				    c_filesuffix field */

	/* link it onto a list */
	if( (wdev = sh_wg_addwindow(devfd,infop,&wscrn)) == NULL ) {
		release_infop(infop, infofd, fn) ;
		return(NULL);
	}
	wdev->ras = ras ;


	/* Cursor grabber stuff */
	if( dga_avail == RAS_DGA_CURS ) {

	    int	i = 0;
	    RASTER  tmp_ras;
	    int c_filesuffix;

	    /* reject old-protocol requests, since we're not assured
	     * that old-protocol clients know about cursor grabber
	     */

	    if( !new ) {
		sh_wg_delwindow(infop);
		release_infop(infop, infofd, fn) ;
		return( NULL ) ;
	    }

	    if ( (curgp = wscrn->cursinfo) == NULL ) {

		/* entire screen will share one lock context */
		cookie=sh_wg_get_lockpages(new,devfd,&lockp,&unlockp,&locktype);
		if( cookie == 0 ) {
		    sh_wg_delwindow(infop);
		    release_infop(infop, infofd, fn) ;
		    return( NULL ) ;
		}

		/* create the shared memory file */
		c_filesuffix = get_unique_curg_filesuffix();
		strcpy(cfn,CURGFILE);
		sprintf(cfn+sizeof(CURGFILE)-1, "%08x", c_filesuffix);

		if ((curgfd = open(cfn,O_RDWR|O_CREAT|O_TRUNC,0666))<0) {
		    sh_wg_delwindow(infop);
		    sh_wg_release_lockpages(devfd,locktype,cookie,lockp,unlockp);
		    release_infop(infop, infofd, fn) ;
		    unlink(cfn);
		    return(NULL);
		}
		chmod(cfn, 0666);

		if (ftruncate(curgfd, MINSHMEMSIZE)<0) {
		    sh_wg_delwindow(infop);
		    sh_wg_release_lockpages(devfd,locktype,cookie,lockp,unlockp);
		    release_infop(infop, infofd, fn) ;
		    close(curgfd);
		    unlink(cfn);
		    return(NULL);
		}
		curgp = (CURGINFO *)mmap(0,
			MINSHMEMSIZE,
			PROT_READ|PROT_WRITE,
			MAP_SHARED,
			curgfd,
			(off_t)0);

		/* Note: since the file will not be changing size, and we
		 * now have the mapping, we don't need the fd any more.
		 */

		(void) close(curgfd) ;
		curgfd = -1 ;

		if (curgp == (CURGINFO *)-1) {
		    sh_wg_delwindow(infop);
		    sh_wg_release_lockpages(devfd,locktype,cookie,lockp,unlockp);
		    release_infop(infop, infofd, fn) ;
#ifdef	COMMENT
		    close(curgfd);
#endif	/* COMMENT */
		    unlink(cfn);
		    return(NULL);
		}

		wscrn->cursinfo = curgp ;

		curgp->c_cookie = cookie ;
		curgp->c_slockp = lockp ;
		curgp->c_sunlockp = unlockp ;
		curgp->c_locktype = locktype ;
		curgp->c_magic = CURG_MAGIC;
		curgp->c_filesuffix = c_filesuffix;
		curgp->c_pad = 0;
		curgp->c_scurgfd = curgfd;
		curgp->c_state_flag = CURSOR_DOWN;
		curgp->c_chng_cnt = 0;
		curgp->c_ref_cnt = 0;
		curgp->c_offset = (int) &curgp->c_saved_under - (int) curgp ;
		curgp->c_sptr = (CURG_MPR *)(((char *) curgp)+ curgp->c_offset);
		curgp->c_smemsize = MINSHMEMSIZE - curgp->c_offset -
		    sizeof(CURG_MPR);
		curgp->c_saved_under.curg_depth = 0;
		newcur = 1;
	    }
	    else
	    {
		cookie = curgp->c_cookie ;
		lockp = curgp->c_slockp ;
		unlockp = curgp->c_sunlockp ;
		locktype = curgp->c_locktype ;
	    }

	    curgp->c_ref_cnt++;

	    /* Fill winfo stuff relating to cursor grabber */
	    infop->c_filesuffix = curgp->c_filesuffix;
	    infop->c_sinfo = curgp;
	}
	else
	{
	    /* if there's no cursor grabber, then this window gets its
	     * own lock context
	     */

	    cookie=sh_wg_get_lockpages(new, devfd, &lockp, &unlockp, &locktype) ;
	    if( cookie == 0 ) {
		sh_wg_delwindow(infop);
		release_infop(infop, infofd, fn) ;
		return( NULL ) ;
	    }

	    infop->c_sinfo = curgp = NULL ;
	}

	/* fill in server's window info stuff */
	infop->w_cookie = cookie;
	infop->w_slockp = (WX_LOCKP_T)lockp;
	infop->w_sunlockp = (WX_LOCKP_T)unlockp;
	infop->w_filesuffix = filesuffix ;

	/* fill in the clip stuff
	 * Note: infop->w_clipoff should never change, even if the cliplist
	 * is extended.  Client-side code depends on it always indicating
	 * the offset to infop->w_cliparray.  The WEXTEND flag bit indicates
	 * whether the cliplist is extended.  If so, infop->w_sclipptr
	 * points to the extended cliplist and infop->w_scliplen is the
	 * number of bytes mapped at that address.  Otherwise, the cliplist
	 * is at infop->w_cliparray.
	 */

	infop->w_clipoff = (char *)&infop->w_cliparray - (char *)infop ;
	infop->w_shapeoff = (char *)&infop->w_shape - (char *)infop ;
	infop->w_clipseq = 0;
	infop->w_extnd_seq = 0;
	Static_Shape(&(infop->w_shape), SHAPE_FIXSIZE, 0);

	/* Version 2 stuff */
	infop->w_locktype = locktype ;
	infop->w_auxdevfd = -1 ;
	memset(infop->w_auxdevname, 0, 20) ;
	infop->w_auxdevid = 0 ;
	infop->w_auxserveronly = 0 ;
	infop->wx_dbuf.number_buffers = 1;
	infop->w_srtndlink = NULL;
	infop->w_chng_cnt == 0;

	close(infofd); /* fd no longer needed */

#ifdef WGAUXDEV
#ifdef  DBGMSG
	fprintf(stderr, "NEW ONE ADDED...\n");
#endif  DBGMSG
	w_newwinsadded = 1; /* Flag new window so we check for auxdevs */
#endif WGAUXDEV

	if (newcur && curs_is_active(devfd)) {
		Set_Cursor(sh_cursor, CURS_GRAB_PAGE, curgp);
			/* must use macro, don't set directly */
		}

	return((Unsgn32)infop);
}



Unsgn32
sh_wg_get_lockpages(new, devfd, lockp,unlockp,locktype)
	int	new, **lockp, **unlockp, *locktype ;
{
	Unsgn32	cookie ;

#ifndef	SYSV
	if( !winlock_loaded )
	  load_winlock() ;
#endif

	/* does winlock device work? */

	if( new && (cookie = winlockget(0,0)) != 0 )
	{
	  if( winlockat(cookie, lockp, unlockp) != 0 )
	    (void) winlockfree(cookie) ;
	  else
	  {
	    *locktype = WG_WINLOCK ;
	     (void) winlocktimeout(cookie, 3000, SY_NOTIMEOUT) ;
	     return cookie ;
	  }
	}


	/* no, see if device handles it. */

	if (ioctl(devfd,GRABLOCKINFO,&cookie)<0)
	    return(0);	/* This ioctl is only implemented in
				 4.1GFXRev1 and 4.0.3GFXRev2 and later
				 kernels.  Since we want to avoid bugs
				 in earlier kernels, we require the more
				 recent kernels. */

	/* get an offset */

	if (ioctl(devfd,GRABPAGEALLOC,&cookie)<0)
	    return(0);

	*lockp = (int *)mmap(0, WX_PAGESZ, PROT_READ|PROT_WRITE,
		MAP_SHARED, devfd,(off_t)cookie);

	if (*lockp == (int *)-1) {
	    ioctl(devfd,GRABPAGEFREE,&cookie);
	    return(0);
	}

	*unlockp = (int *)mmap(0, WX_PAGESZ, PROT_READ|PROT_WRITE,
		  MAP_SHARED, devfd,(off_t)cookie);

	if( *unlockp == (int *)-1) {
	    munmap((caddr_t)*lockp, WX_PAGESZ);
	    ioctl(devfd,GRABPAGEFREE,&cookie);
	    return(0);
	}
	*locktype = WG_LOCKDEV ;

	return cookie ;
}



sh_wg_release_lockpages(fd, locktype, cookie, lockp, unlockp)
	int	fd, locktype ;
	u_long	cookie ;
	int	*lockp, *unlockp ;
{
	switch( locktype )
	{
	  case WG_LOCKDEV:
	    munmap((caddr_t)lockp, WX_PAGESZ);
	    munmap((caddr_t)unlockp, WX_PAGESZ);
	    ioctl(fd,GRABPAGEFREE,&cookie);
	    break ;
	  case WG_WINLOCK:
	    (void) winlockdt(cookie, lockp, unlockp) ;
	    (void) winlockfree(cookie) ;
	    break ;
	}
}


static
release_infop(infop, infofd, fn)
	WXINFO	*infop ;
	int	infofd ;
	char	*fn ;
{
	void    sh_wg_unextend();
	if (infop->w_flag & WEXTEND)
		sh_wg_unextend(infop);
	munmap((caddr_t)infop,MAXSHMEMSIZE) ;
	if (infofd)
	    close(infofd);
	unlink(fn);
}


static
release_cursinfop(cursinfop, cursinfofd, cursfn)
	WXINFO	*cursinfop ;
	int	cursinfofd ;
	char	*cursfn ;
{
	munmap((caddr_t)cursinfop,MINSHMEMSIZE) ;
	if( cursinfofd != -1 )
	  close(cursinfofd);
	unlink(cursfn);
}

#endif /* NDEF SH_USER */


/******************************************
 *
 * sh_wg_get_grab:	System and User Shapes
 *
 *	DESCRIPTION
 *
 *	arguments:
 *
 *	RASTER	ras;	INPUT
 *		pointer to Shapes RASTER
 *
 *	returns:
 *		cookie if grabbed, 0 if not.
 *
 *****************************************/

Unsgn32
sh_wg_get_grab(ras)
RASTER	ras;
{
    WXINFO	*infop;

    if (!wg_check_grab(ras))
	return(0);

    infop = wg_winfop(ras) ;

    return(infop->w_filesuffix);
}


/******************************************
 *
 * sh_wg_init	System and User Shapes
 *
 *	initializes the sh_wg_dummy pointer
 *	to a chunk of memory
 *	also zero out cursor grabber global array.
 *
 *	arguments:
 *		none
 *
 *	returns:
 *		void
 *
 *****************************************/

#ifndef	ADD_OOM_CHECKS
void
#else
int
#endif	ADD_OOM_CHECKS
sh_wg_init()
{
    int i;
    WXINFO *infop;

    if (sh_wg_dummy == NULL)
	sh_wg_dummy = (Unsgn32 *)malloc(sizeof(WXINFO));
#ifdef	ADD_OOM_CHECKS
    if (!sh_wg_dummy) return(NULL);
#endif	ADD_OOM_CHECKS

    infop = (WXINFO *) sh_wg_dummy;
    infop->w_srefcnt = 1;  /* so lock macro does less work on non-wg rasters */
    infop->w_slockp = sh_wg_dummy; /* just in case */
    infop->w_sunlockp = sh_wg_dummy; /* just in case */

#ifndef SH_USER
    sh_wg_wlist = NULL;
    wg_filesuffix = 0 ;
    curg_filesuffix = 0 ;
    winlock_loaded = 0 ;
#endif

#ifdef	ADD_OOM_CHECKS
    return(1);
#endif	ADD_OOM_CHECKS
}


#ifdef SH_USER

/******************************************
 *
 * sh_wg_ctod:	User Shapes
 *
 *	gets the devname field from the shared memory file
 *
 *	arguments:
 *
 *	Unsgn32	cookie;	INPUT
 *		magic cookie from server
 *
 *	char	*cp;	OUTPUT
 *		place to put devname string
 *
 *	returns:
 *	pointer to devname string (cp)
 *	or NULL, if things go badly.
 *
 *****************************************/

char *
sh_wg_ctod(cookie,cp)
Unsgn32	cookie;
char	*cp;
{
	char	wfn[sizeof(GRABFILE)+NDIGITS+1];
	int	wfd;
	WXINFO	*infop;

	strcpy(wfn,GRABFILE);
	sprintf(wfn+sizeof(GRABFILE)-1,"%08x",cookie);
	if ((wfd = open(wfn,O_RDWR,0666))<0) {
	    *cp = '\0';
	    return(NULL);
	}

	infop = (WXINFO *)mmap((caddr_t)0,
			    MINSHMEMSIZE,
			    PROT_READ|PROT_WRITE,
			    MAP_SHARED,
			    wfd,
			    (off_t)0);

	if (infop == (WXINFO *)-1) {
	    close(wfd);
	    *cp = '\0';
	    return(NULL);
	}

	strcpy(cp,infop->w_devname);

	munmap(infop,MINSHMEMSIZE);
	close(wfd);
	return(cp);
}

/******************************************
 *
 * sh_wg_set_grab_usr:	User Shapes
 *
 *	set/unset grabbing for a raster.
 *
 *	arguments:
 *
 *	RASTER	ras;	INPUT
 *		pointer to raster
 *
 *	Unsgn32	cookie;	INPUT
 *		if 0, quit grabbing, if non-zero
 *		set up grabbing.
 *
 *	returns:
 *		enable grab:
 *			cookie on success
 *			0 on failure
 *		disable grab:
 *			0 on success
 *			-1 on failure
 *
 *****************************************/

int
sh_wg_set_grab_usr(ras,cookie,flag)
RASTER ras;
Unsgn32 cookie;
int	flag ;
{
    WXINFO	*infop;
    WXCLIENT 	*cinfop;
    WXWINLIST	*winp;
    Dga_window	clientp;
    Unsgn32	*lp;
    int		devfd;
    int		infofd;
    int		filesz;
    static	Unsgn32	zero = 0;
    int		locktype;
    char	*lockp, *unlockp;
    short 	*cmclip;

    if (cookie) {

	if (!wg_check_grab(ras)) {
	    devfd=(int)Get_Screen(ras->ras_screen,SCR_DEV_FD);
	    
	    infop = NULL;

	    /* First, check if already grabbed by this client */
	    for(winp = grabbed_list; winp != NULL; winp = winp->w_next) {
		if (winp->w_cookie == cookie) {
		    ++winp->w_refcnt;
		    infop = winp->w_info;
		    break;
		    }
		}

	    if (!infop) {
		clientp = dga_win_grab(devfd, cookie);

	        if (clientp) {
		    infop = (WXINFO *)clientp->w_info;

		    	/* fill out client info */
		    infop->w_clockp = (Unsgn32 *)clientp->w_lockp;
		    infop->w_cunlockp = (Unsgn32 *)clientp->w_unlockp;
		    infop->w_cdevfd = clientp->w_devfd;
		    infop->w_cinfofd = 0; /* no longer needed */
		    infop->w_crefcnt = 0;
		    infop->w_cclipptr =
			(short *)((char *)infop+infop->w_clipoff);

		}

		if (!infop) {
	            if ((infop = sh_wg_getwinfo(devfd,cookie)) == NULL)
		        return(0);	/* OOM OK */
		}

	        winp = (WXWINLIST *)malloc(sizeof(WXWINLIST));

	        if (winp == NULL)
		    return(0);

	    	/* link into grabbed list */

	        winp->w_next = grabbed_list;
	        grabbed_list = winp;

		winp->w_info = (WXINFO *)infop;
		winp->clientp = (char *)clientp;		    
		winp->w_cookie = cookie;
		winp->w_refcnt = 1;
	    }

	    infop->w_flag |= WMODIF;
	    ras->ras_infop = (Unsgn32 *)infop;

	    cinfop = (WXCLIENT *)malloc(sizeof(WXCLIENT));

	    if (cinfop == NULL)
		return(0);

	    ras->ras_cinfop = (Unsgn32 *)cinfop;

	    /* fill out client structure */
	    cinfop->w_clockp = infop->w_clockp;
	    cinfop->w_cunlockp = infop->w_cunlockp;
	    cinfop->w_cdevfd = infop->w_cdevfd;
	    cinfop->w_cinfofd = 0; /* no longer needed */
	    cinfop->w_crefcnt = 0;
	    cinfop->w_cookie = cookie;
	    cinfop->w_cclipptr = infop->w_cclipptr;
	    cinfop->w_clip_seq = 0;
	    cinfop->w_extnd_seq = 0;

	    return(cookie);
	}
	else if (((WXINFO*)(ras->ras_infop))->w_filesuffix == cookie)
	    return(cookie);
	else
	    return(0);

    } else {

	infop = wg_winfop(ras);
	cinfop = (WXCLIENT *)ras->ras_cinfop;

	if (cinfop == NULL)
	  {
	    if (munmap((caddr_t)infop,MAXSHMEMSIZE) < 0)
		return(-1);

	    ras->ras_infop = (Unsgn32 *)&zero;
	    Size_Shape( &(ras->RAS_CLIP_AREA), 0); /* OOM OK - data valid, n = 0 */
	    wg_initras(ras);

	    ras->ras_clip_key = GET_KEY();
	    ras->RAS_DIM.x = 0;
	    ras->RAS_DIM.y = 0;
	    ras->RAS_ORG.x = 0;
	    ras->RAS_ORG.y = 0;
	    return(0);
	  }
	else
	  {
	    WXWINLIST *prev_winp, *this_winp;

	    devfd = cinfop->w_cdevfd;

	   /* find window in linked list of grabbed windows */
	    prev_winp = NULL;
	    this_winp = grabbed_list;

	    while (this_winp && (this_winp->w_cookie != cinfop->w_cookie))
	      {
		prev_winp = this_winp;
		this_winp = this_winp->w_next;
	      }

	    if (this_winp)
	      {
		if (--this_winp->w_refcnt <= 0)
		  {
		    if (prev_winp)
			prev_winp->w_next = this_winp->w_next;
		    else
			grabbed_list = this_winp->w_next;

		    if (this_winp->clientp)
		      {
			dga_win_ungrab((Dga_window)this_winp->clientp, 0);
		      }
		    else
		      {
			locktype =
			infop->w_version >= 2 ? infop->w_locktype : WG_LOCKDEV;

			lockp = (char *)cinfop->w_clockp;
			unlockp = (char *)cinfop->w_cunlockp;

			switch(locktype )
			  {
			  case WG_LOCKDEV:
			    munmap(lockp, WX_PAGESZ) ;
			    munmap(unlockp, WX_PAGESZ) ;
			    break ;

			  case WG_WINLOCK:
			    (void) winlockdt(infop->w_cookie, lockp, unlockp) ;
			    break ;
			  }

			cmclip = (short *)((char *)infop+infop->w_clipoff);

			if (munmap((caddr_t)infop,MAXSHMEMSIZE) < 0)
			    return(-1);

		      }
		    free(this_winp);
		  }
	      }

	    free(cinfop);

	    ras->ras_infop = (Unsgn32 *)&zero;

	    ras->ras_cinfop = NULL;

	     /* OOM OK - data valid, n = 0 */
	    Size_Shape( &(ras->RAS_CLIP_AREA), 0);

	    wg_initras(ras);

	    ras->ras_clip_key = GET_KEY();
	    ras->RAS_DIM.x = 0;
	    ras->RAS_DIM.y = 0;
	    ras->RAS_ORG.x = 0;
	    ras->RAS_ORG.y = 0;
	    return(0);
	  }
    }
}

/******************************************
 *
 * sh_wg_get_clip:	User Shapes
 *
 *	check the window info area to see if
 *	the clip info changed... change raster
 *	if so.
 *
 *	arguments:
 *
 *	RASTER	ras;	INPUT
 *		raster in question
 *
 *	returns:
 *		nothing at the moment
 *
 *****************************************/

sh_wg_get_clip(ras)
RASTER ras;
{
    WXINFO	*infop;
    WXCLIENT	*cinfop;
    SHAPE	clip_shape = &ras->RAS_CLIP_AREA;
    SHAPE	new_shape;
    OBJID	data;
    extern	Sgn32	sh_imm_status;
    ENTRY	*sptr;
    Sgn32	nbytes;
    int		cliplen;
    short	*clipptr;
    short	*cmclip;
    MPG		mpg;
    int         infofd;
    char	wfn[sizeof(GRABFILE)+NDIGITS+1];

    
    infop = wg_winfop(ras);

    cinfop = (WXCLIENT *)ras->ras_cinfop;

    cmclip = (short *)((char *)infop+infop->w_clipoff);

    while(1)
      {
	if (infop->w_flag & WEXTEND) /* server has an extended mapping */
	  {
	    if (cinfop->w_cclipptr == cmclip) /* ...and we don't. */
	      {
		cliplen = infop->w_scliplen;
		WG_UNLOCK(cinfop->w_cunlockp);

		strcpy(wfn,GRABFILE);
		sprintf(wfn+sizeof(GRABFILE)-1,"%08x",infop->w_filesuffix);

		if ((infofd = open(wfn,O_RDWR,0666))<0)
			return(0);

		if (ftruncate(infofd,MINSHMEMSIZE+cliplen)<0) {
		    close(infofd);
		    return 0;
		}

		close(infofd);

	        clipptr = (ENTRY *)((char *)infop + MINSHMEMSIZE);

		WG_LOCK(cinfop->w_clockp);
		if ((int)clipptr != -1)
		  {
		    cinfop->w_ccliplen = cliplen;
		    cinfop->w_cclipptr = clipptr;
		  }
		continue; /* at while */
	      }
		    /* ...and we do... but the wrong size. */
	    if (cinfop->w_ccliplen != infop->w_scliplen)
	      {
		cliplen = infop->w_scliplen;
		WG_UNLOCK(cinfop->w_cunlockp);

		strcpy(wfn,GRABFILE);
		sprintf(wfn+sizeof(GRABFILE)-1,"%08x",infop->w_filesuffix);

		if ((infofd = open(wfn,O_RDWR,0666))<0)
			return(0);

		if (ftruncate(infofd,MINSHMEMSIZE+cliplen)<0) {
		    cinfop->w_cclipptr = cmclip;
		    close(infofd);
		    return 0;
		}

		close(infofd);

	        clipptr = (ENTRY *)((char *)infop + MINSHMEMSIZE);

		WG_LOCK(cinfop->w_clockp);
		if ((int)clipptr == -1)
		    cinfop->w_cclipptr = cmclip;
		else 
		  {
		    cinfop->w_ccliplen = cliplen;
		    cinfop->w_cclipptr = clipptr;
		  }
		continue; /* at while */
	      }
	  }
	else	/* server doesn't have an extended mapping */
	  { 
            if (cinfop->w_cclipptr != cmclip) /* ...and we do. */
	      {
                WG_UNLOCK(cinfop->w_cunlockp);

		strcpy(wfn,GRABFILE);
		sprintf(wfn+sizeof(GRABFILE)-1,"%08x",infop->w_filesuffix);

		if ((infofd = open(wfn,O_RDWR,0666))<0) {
		    cinfop->w_cclipptr = cmclip;
		    return(0);
		}

		if (ftruncate(infofd,MINSHMEMSIZE)<0) {
		    cinfop->w_cclipptr = cmclip;
		    close(infofd);
		    return 0;
		}

		close(infofd);

                WG_LOCK(cinfop->w_clockp);
		cinfop->w_cclipptr = cmclip;
		continue;  /* at while */
	      }
	  }
	break;
      }

    infop->w_flag &= ~WMODIF;

    cinfop->w_clip_seq = infop->w_clipseq;

    ras->ras_clip_key = GET_KEY();
    ras->ras_clip_area_set = 1;

    if (ShapeHasData(clip_shape))
      {
	Destroy_Obj(clip_shape->sh_data.obj);
        clip_shape->shape_yeol = Y_EOL;
      }
	
    new_shape = (SHAPE)(((Unsgn8 *)infop)+infop->w_shapeoff);

    if (ShapeHasData(new_shape))
      {
	  sptr = (ENTRY *)(cinfop->w_cclipptr);
	  for (nbytes = sizeof(ENTRY); *sptr != Y_EOL; sptr++)
		nbytes += sizeof(ENTRY);
	  if (!(data = (ENTRY *)
		    New_Obj(CLASS_SHAPE_DATA, nbytes)))
			return (NULL); /* OOM OK */
	  clip_shape->sh_data.obj = (OBJID) data; /* give it a data area */
	  Use_Obj(data);			/* reference it */
	  xnewscopy((char *) clip_shape->sh_data.obj,
		((Unsgn8 *)cinfop->w_cclipptr), nbytes);
      }

    clip_shape->shape_flags = new_shape->shape_flags;
    clip_shape->SHAPE_SIZE  = new_shape->SHAPE_SIZE;
    clip_shape->SHAPE_YMIN = new_shape->SHAPE_YMIN;
    clip_shape->SHAPE_YMAX = new_shape->SHAPE_YMAX;
    clip_shape->SHAPE_XMIN = new_shape->SHAPE_XMIN;
    clip_shape->SHAPE_XMAX = new_shape->SHAPE_XMAX;

    ras->RAS_DIM.x = infop->w_dim.x >> 16 ;
    ras->RAS_DIM.y = infop->w_dim.y >> 16 ;
    ras->RAS_ORG.x = infop->w_org.x >> 16 ;
    ras->RAS_ORG.y = infop->w_org.y >> 16 ;

    if (mpg = Get_Raster(ras, RAS_MPG))
      {
	WID wid = mpg->wid;
	int pg;

	if (wid)
	    wid->WID_VALUE = infop->w_wid;
	if (Get_Raster(ras, RAS_SCR_TYPE) == SCR_DEV_GT)
	  {
	    pg = (int) infop->wx_dbuf.device.hawk.gt_buf_pg[0];
	    Set_Raster(ras, RAS_PLNGRP, gt_server_to_client[pg]); 
	  }

	if ((infop->wx_dbuf.number_buffers > 1) &&
	    (Get_Raster(ras, RAS_BUFFER_COUNT) < 2))
	    Set_Raster(ras, RAS_BUFFER_COUNT, infop->wx_dbuf.number_buffers);
	else if ((Get_Raster(ras, RAS_BUFFER_COUNT) > 1) &&
		(infop->wx_dbuf.number_buffers < 2))
	    Set_Raster(ras, RAS_BUFFER_COUNT, infop->wx_dbuf.number_buffers);
      }
    else
      {
	if ((infop->wx_dbuf.number_buffers > 1) &&
	    (!Get_Raster(ras, RAS_DOUBLE_BUFFERED))) {
	        Set_Raster(ras, RAS_DOUBLE_BUFFERED, RAS_DOUBLE_BUFFERED_ON);
	        Set_Raster(ras, RAS_BUFFER, infop->wx_dbuf.write_buffer);
	} else if ((Get_Raster(ras, RAS_DOUBLE_BUFFERED)) && 	
		(infop->wx_dbuf.number_buffers < 2))
	        Set_Raster(ras, RAS_DOUBLE_BUFFERED, RAS_DOUBLE_BUFFERED_OFF);
      }

    sh_imm_status = 0;
}

/******************************************
 *
 * sh_wg_get_bwclip:	User Shapes
 *
 *	check the window info area to see if
 *	the clip info changed... change raster
 *	if so.
 *
 *	arguments:
 *
 *	RASTER	ras;	INPUT
 *		raster in question
 *	int	bw;	INPUT
 *		border width to be applied to clip result
 *
 *	returns:
 *		nothing at the moment
 *
 *****************************************/

sh_wg_get_bwclip(ras, bw)
RASTER ras;
int	bw;
{
extern	SHAPE	sh_shape_temp;

    sh_wg_get_clip(ras);
    if (bw > 0)
      {     
	Box_Shape(sh_shape_temp, (Get_Raster(ras, RAS_XORG) + bw),
				 (Get_Raster(ras, RAS_YORG) + bw),
				 (Get_Raster(ras, RAS_WIDTH) - (bw << 1)),
				 (Get_Raster(ras, RAS_HEIGHT) - (bw << 1)));
 	Intersect_Shape( &(ras->RAS_CLIP_AREA), sh_shape_temp, 
				&(ras->RAS_CLIP_AREA));
      }
}

/******************************************
 *
 * sh_wg_get_shared_retained:	User Shapes
 *
 *	Check the shared retained info area to see if
 *	the info changed... reinit raster
 *	if so.
 *
 *	arguments:
 *
 *	RASTER	sras;	INPUT
 *		client screen raster associated with window
 *	RASTER	rras;	INPUT
 *		client retained raster associated with window
 *	Unsgn32	xid;	INPUT
 *		X11 window id of grabbed window
 *	Unsgn32	wmodif;	INPUT
 *		Window parameters modified flag
 *
 *	returns:
 *		0 for failure, non 0 otherwise
 *
 *****************************************/

int
sh_wg_get_shared_retained(sras, rras, xid, wmodif)
RASTER sras;
RASTER rras;
Unsgn32 xid;
Unsgn32 wmodif;
{
extern 	SCREEN	sh_rache_scr0, sh_rache_scr1;
extern	SCREEN	sh_Scr_Virt[];		/* virtual screen table */

	SHARED_RETAINED_INFO  *infop;
	SHRX_CLIENT  	      *cinfop;
	SHARED_RETAINED_DEVICE_INFO 	*dev_infop;
	SCREEN		scr;
	int		wait_count;

	if (!wg_check_grab(rras))
	    return(0);

	infop = (SHARED_RETAINED_INFO *)rras->ras_infop;

	cinfop = (SHRX_CLIENT *)rras->ras_cinfop;

	if (cinfop->c_modified == infop->s_modified)
	    return(1);

/*
 * If the shared retained file has gone obsolete since the last time we locked
 * then we must destroy our current reference to the shared retained raster
 * file and reestablish a connection with a new file of the same name.  We
 * unlock the grabbed window to allow the server to have time to prepare
 * everything it might need to do when creating and initializing a new shared
 * retained raster file.  This usually occurs primarily when the grabbed
 * window gets resized.  Note that the following wait counts might need
 * lengthening to prevent failure on busy systems.  Note that it is possible
 * for the file to become obsolete and never be recreated by the server.  The
 * client code must be prepared to deal with this case.
 */
	if (infop->obsolete)
	  {
	    sh_wg_destroy_shared_retained(rras);
	    wait_count = 20;
	    while(--wait_count >= 0)
	      {
		wg_unlock(sras);
		dx_sleep(500000);
		wg_lock(sras);
/*
 * Attempt to reestablish a connection with the shared retained raster file.
 */
		if (sh_wg_init_shared_retained(rras, xid))
		  wait_count = 0;
	      }	    	
/*
 * If the file never goes valid then give up.
 */
	    if (!wg_check_grab(rras))
	        return(0);
	  }

	infop = (SHARED_RETAINED_INFO *)rras->ras_infop;

	cinfop = (SHRX_CLIENT *)rras->ras_cinfop;


/*
 * The raster may have been placed in the offscreen cache if the window was
 * resized or it may have been removed if it was there before so the client
 * must deal with these potential changes.
 */
	if (infop->cached) {
	    if ((!rras->RAS_CACHED) ||
		(cinfop->c_cacheseq != infop->s_cacheseq)) {

		scr = NULL;

		if (rras->rache_screen &&  
		   (strcmp(infop->scr_name,rras->rache_screen->SCR_NAME) == 0))
			scr = rras->rache_screen;
		else {
		    if (sh_rache_scr0 &&
			(strcmp(infop->scr_name,sh_rache_scr0->SCR_NAME) == 0))
			    scr = sh_rache_scr0;
		    else if (!sh_rache_scr1)
		      {
			alt_dev_ras =
			    Create_Raster(RAS_SCREEN,infop->scr_name);
			if (alt_dev_ras)
			    sh_rache_scr1 = alt_dev_ras->ras_screen; 
		      } 

		    if (sh_rache_scr1 &&
			(strcmp(infop->scr_name,sh_rache_scr1->SCR_NAME) == 0))
			    scr = sh_rache_scr1;
		}

		if (!scr) {
		    munmap(cinfop->c_pixels, cinfop->c_size);
		    munmap(infop, pagesize);
		    free(cinfop);
		    return(0);
		}	

	        dev_infop = (SHARED_RETAINED_DEVICE_INFO *)
	      	    (((Unsgn8 *)infop)+infop->device_offset);
		cinfop->c_cacheseq = infop->s_cacheseq;
		rras->RAS_CACHED = 1;
	    	rras->ras_base.x = dev_infop->gx.basex;
	    	rras->ras_base.y = dev_infop->gx.basey;
		Assign_Obj(&(rras->ras_screen), scr);
		rras->RAS_LINEBYTES = rras->ras_screen->SCR_LINEBYTES;
		if (!Get_Raster(rras, RAS_SHARED_RETAINED))
		    Destroy_Obj(rras->RAS_DATA);
		rras->RAS_DATA = rras->ras_screen->SCR_RAS_START;
		Set_Obj(rras, OBJ_CLASS_TYPE, SCR_DEV_CG6);
		rras->RAS_TYPE = RAS_SCREEN;
		rras->ras_type_index = RAS_SCR;
	    }
	} else if (rras->RAS_CACHED) {
	    switch (rras->RAS_DEPTH)
	      {
	        case 1:
	        Assign_Obj(&(rras->ras_screen), sh_Scr_Virt[SCR_DEV_MEM1]);
	        Set_Obj(rras, OBJ_CLASS_TYPE, SCR_DEV_MEM1);
	        break;

	        case 8:
	        Assign_Obj(&(rras->ras_screen), sh_Scr_Virt[SCR_DEV_MEM8]);
	        Set_Obj(rras, OBJ_CLASS_TYPE, SCR_DEV_MEM8);
	        break;

	        case 32:
	        Assign_Obj(&(rras->ras_screen), sh_Scr_Virt[SCR_DEV_MEM32]);
	        Set_Obj(rras, OBJ_CLASS_TYPE, SCR_DEV_MEM32);
	        break;

	      }
	    rras->RAS_CACHED = 0;
	    rras->RAS_TYPE = RAS_MEMORY;
	    rras->ras_type_index = RAS_MEM;
	    rras->ras_base.x = rras->RAS_ORG.x;
	    rras->ras_base.y = rras->RAS_ORG.y;
	    if (!Get_Raster(rras, RAS_SHARED_RETAINED))
		Destroy_Obj(rras->RAS_DATA);
	    rras->RAS_LINEBYTES = infop->linebytes;
	    rras->RAS_DATA = cinfop->c_pixels;
	}
/*
 * Currently the full clip rectangle is always used when rendering into the
 * shared retained raster on the client side.  If an inverted clip of the
 * grabbed window's clip is used instead, here is where it should be
 * calculated and set.
 */

	cinfop->c_modified = infop->s_modified;
	return(1);    
}


/******************************************
 *
 * sh_wg_get_shared_pixmap:	User Shapes
 *
 *	Check the shared pixmap info area to see if
 *	the info changed... reinit data
 *	if so.
 *
 *	arguments:
 *
 *	RASTER	sras;	INPUT
 *		client screen raster associated with window
 *	RASTER	pras;	INPUT
 *		client pixmap raster associated with window
 *	Unsgn32	xid;	INPUT
 *		X11 id of pixmap drawable
 *
 *	returns:
 *		0 for failure, non 0 otherwise
 *
 *****************************************/

int
sh_wg_get_shared_pixmap(sras, pras, xid)
RASTER sras;
RASTER pras;
Unsgn32 xid;
{
extern 	SCREEN	sh_rache_scr0, sh_rache_scr1;
extern	SCREEN	sh_Scr_Virt[];		/* virtual screen table */

	SHARED_PIXMAP_INFO  	*infop;
	SHPX_DIRECTORY		*shpx_dir;
	SHPX_CLIENT  	      	*cinfop;
	SHARED_RETAINED_DEVICE_INFO 	*dev_infop;
	SCREEN		scr;
	int		i, entry_found;
	int		wait_count;

	if (!wg_check_grab(pras))
	    return(0);

	infop = (SHARED_PIXMAP_INFO *)pras->ras_infop;

	cinfop = (SHPX_CLIENT *)pras->ras_cinfop;

	shpx_dir = cinfop->c_shpx_dir;

	/* check if pixmap has been removed from directory */
	if (xid != shpx_dir[cinfop->c_dir_index].shpx_entry.xid)
	    return(0);

	if (cinfop->c_modified == infop->s_modified)
	    return(1);

	if (infop->obsolete)
	    return(0);


/*
 * The raster may have been removed from offscreen memory if it was there
 * before so the client must deal with these potential changes.
 */
	if (infop->cached) {
	    if ((!pras->RAS_CACHED) ||
		(cinfop->c_cacheseq != infop->s_cacheseq)) {

		scr = NULL;

		if (pras->rache_screen &&  
		   (strcmp(infop->scr_name,pras->rache_screen->SCR_NAME) == 0))
			scr = pras->rache_screen;
		else {
		    if (sh_rache_scr0 &&
			(strcmp(infop->scr_name,sh_rache_scr0->SCR_NAME) == 0))
			    scr = sh_rache_scr0;
		    else if (!sh_rache_scr1)
		      {
			alt_dev_ras =
			    Create_Raster(RAS_SCREEN, infop->scr_name);
			if (alt_dev_ras)
			    sh_rache_scr1 = alt_dev_ras->ras_screen; 
		      } 

		    if (sh_rache_scr1 &&
			(strcmp(infop->scr_name,sh_rache_scr1->SCR_NAME) == 0))
			    scr = sh_rache_scr1;
		}

		if (!scr)
		    return(0);

	        dev_infop = (SHARED_RETAINED_DEVICE_INFO *)
	      	    (((Unsgn8 *)infop)+infop->device_offset);
		cinfop->c_cacheseq = infop->s_cacheseq;
		pras->RAS_CACHED = 1;
	    	pras->ras_base.x = dev_infop->gx.basex;
	    	pras->ras_base.y = dev_infop->gx.basey;
		Assign_Obj(&(pras->ras_screen), scr);
		pras->RAS_LINEBYTES = pras->ras_screen->SCR_LINEBYTES;
		if (!Get_Raster(pras, RAS_SHARED_PIXMAP))
		    Destroy_Obj(pras->RAS_DATA);
		pras->RAS_DATA = pras->ras_screen->SCR_RAS_START;
		Set_Obj(pras, OBJ_CLASS_TYPE, SCR_DEV_CG6);
		pras->RAS_TYPE = RAS_SCREEN;
		pras->ras_type_index = RAS_SCR;
	    }
	} else if (pras->RAS_CACHED) {
	    switch (pras->RAS_DEPTH)
	      {
	        case 1:
	        Assign_Obj(&(pras->ras_screen), sh_Scr_Virt[SCR_DEV_MEM1]);
	        Set_Obj(pras, OBJ_CLASS_TYPE, SCR_DEV_MEM1);
	        break;

	        case 8:
	        Assign_Obj(&(pras->ras_screen), sh_Scr_Virt[SCR_DEV_MEM8]);
	        Set_Obj(pras, OBJ_CLASS_TYPE, SCR_DEV_MEM8);
	        break;

	        case 32:
	        Assign_Obj(&(pras->ras_screen), sh_Scr_Virt[SCR_DEV_MEM32]);
	        Set_Obj(pras, OBJ_CLASS_TYPE, SCR_DEV_MEM32);
	        break;

	      }
	    pras->RAS_CACHED = 0;
	    pras->RAS_TYPE = RAS_MEMORY;
	    pras->ras_type_index = RAS_MEM;
	    pras->ras_base.x = pras->RAS_ORG.x;
	    pras->ras_base.y = pras->RAS_ORG.y;
	    if (!Get_Raster(pras, RAS_SHARED_PIXMAP))
		Destroy_Obj(pras->RAS_DATA);
	    pras->RAS_LINEBYTES = infop->linebytes;
	    pras->RAS_DATA = cinfop->c_pixels;
	}

	cinfop->c_modified = infop->s_modified;
	return(1);    
}


#else /* SH_USER */

/******************************************
 *
 * sh_wg_set_grab:	System Shapes
 *
 *	create or destroy window grabber for this RASTER
 *
 *	arguments:
 *
 *	RASTER	ras;	INPUT
 *		RASTER to be grabbed/ungrabbed.
 *
 *	int	val;	INPUT
 *		to grab or ungrab
 *
 *	int	flag;	INPUT
 *		0 = old-protocol client
 *		1 = new-protocol client
 *		2 = unconditional shutdown.
 *		TODO: For v4, change this to the client protocol version range.
 *
 *	returns:
 *		enable grab:
 *			infop cookie on success
 *			0 on failure
 *		disable grab:
 *			1 on success
 *			0 on failure
 *
 * Note: a window cannot be grabbed by more than one old-protocol
 * client or by a mixture of old-protocol and new-protocol clients.
 * In other words, an old-protocol client must have exclusive use of
 * the grab info page.  Finally, if old-style locking is in effect,
 * no matter what the reason, we cannot allow multiple grabs.
 *
 *****************************************/

int
sh_wg_set_grab_sys(ras,enable,flag)
RASTER	ras;
int	enable;
int	flag ;
{
    char	*devname;
    int		devfd;
    Unsgn32	*lockp;
    WXINFO	*infop;
    void	sh_wg_set_clip();
    int		rval ;
    int		dga_avail ;

    if (enable) {	/* enable grab */

	/* is it already grabbed?  */
	if (wg_check_grab(ras)) {
	    if( flag == 0 )
		return 0 ;
	    infop = wg_winfop(ras);
	    if( infop->w_oldproto )
		return 0 ;
	}
	else
	{
	    if ((devname=(char *)Get_Screen(ras->ras_screen,SCR_NAME))==NULL)
	      return(0);

	    if( (dga_avail = Get_Raster(ras, RAS_DGA_AVAILABLE)) ==
		RAS_DGA_NONE )
	      return(0) ;

	    devfd=(int)Get_Screen(ras->ras_screen,SCR_DEV_FD);

	    infop = (WXINFO *)sh_wg_createwinfo(devfd, devname,
				flag, dga_avail, ras);
	    if (infop == NULL)
		return(0);

	    ras->ras_infop = (Unsgn32 *)infop;
	    sh_wg_set_clip(ras);
	}
	++infop->w_clientcnt ;
	infop->w_oldproto = flag == 0 ;

	return(infop->w_filesuffix);

    } else {	/* disable grab */
	if (!wg_check_grab(ras))
	    return(0);

        if (Get_Raster(ras, RAS_SHARED))
	    return(1);

	rval = 1 ;

	infop = wg_winfop(ras);

	--infop->w_clientcnt ;

	if( flag == 2  ||  infop->w_clientcnt <= 0 )
	{
	  if (Get_Raster(ras, RAS_DOUBLE_BUFFERED))
	      Set_Raster(ras, RAS_DOUBLE_BUFFERED, RAS_DOUBLE_BUFFERED_OFF);

	  if (sh_wg_destroy(infop) < 0)
	      rval = 0 ;

	  wg_initras(ras);
	}
	return(rval);
    }
}

/******************************************
 *
 * sh_wg_set_clip:	System Shapes
 *
 *	DESCRIPTION
 *
 *	arguments:
 *
 *	RASTER	ras;	INPUT
 *		the raster which we set the new
 *		clipping information for.
 *
 *****************************************/

void
sh_wg_set_clip(ras)
RASTER ras;
{
    WXINFO	*infop;
    WDEV	*dp;
    WSCRN	*sp;
    int		clip_change;
    int		set_clip(/*infop,ras*/);	/* fwd ref */

    if (!wg_check_grab(ras)) {	/* not grabbed */
	return;
    }

    sp = getscreen(ras);

#ifdef DEBUG
    if (sp == NULL)
	printf("sh_wg_set_clip: can't look up screen\n");
#endif

    dp = getwindow(ras);

#ifdef DEBUG
    if (dp == NULL)
	printf("sh_wg_set_clip: can't look up window\n");
#endif

    infop = wg_winfop(ras) ;
    wg_lock(ras);			/* lock down */
    if ((infop->w_flag & WMODIF) == 0)
	dp->su_drawnon = dp->su_count;
    if (sp->su_state == GOING_UP)
	dp->su_count++;
    clip_change = set_clip(infop,ras);
    if (sp->su_state == GOING_DOWN) {
	if (dp->su_count > 0) {
	    if (dp->su_drawnon == dp->su_count) {
		dp->su_drawnon--;
		dp->su_damage = clip_change;
	    } else
		dp->su_damage = 0;
	    dp->su_count--;
	} else
	    dp->su_damage = clip_change;
    }
    wg_unlock(ras);			/* unlock */
}

static
int
set_clip(infop,ras)
WXINFO	*infop;
RASTER	ras;
{
	FAST SHAPE shape = &(infop->w_shape);
	ENTRY	*sptr;
	int	nbytes;
	int	filesz;
	int	diff;
	int     sh_wg_extend();
	void    sh_wg_unextend();

	if (ras->ras_clip_area_set == 0) {
/*
 * ras->RAS_CLIP_AREA is not valid.
 * Set window origin & dimensions from raster.
 * Set clip shape to be single rectangle same as window org and dim.
 */
	    diff =  (shape->shape_flags != SH_RECT_FLAG)  ||
		    (shape->SHAPE_YMIN != Get_Raster(ras, RAS_YORG))  ||
		    (shape->SHAPE_XMIN != Get_Raster(ras, RAS_XORG))  ||
		    (shape->SHAPE_YMAX != Get_Raster(ras, RAS_YORG) +
					  Get_Raster(ras, RAS_HEIGHT))  ||
		    (shape->SHAPE_XMAX != Get_Raster(ras, RAS_XORG) +
					  Get_Raster(ras, RAS_WIDTH))  ||
		    (infop->w_org.x != ras->RAS_ORG.x << 16)  ||
		    (infop->w_org.y != ras->RAS_ORG.y << 16)  ||
		    (infop->w_dim.x != ras->RAS_DIM.x << 16)  ||
		    (infop->w_dim.y != ras->RAS_DIM.y << 16);
	    if (!diff)
		return(0);

	    shape->shape_flags = SH_RECT_FLAG;
	    /* mark window shape rect */
	    shape->SHAPE_SIZE = SHAPE_RECT_SIZE;
	    shape->SHAPE_YMIN = Get_Raster(ras, RAS_YORG);
	    shape->SHAPE_XMIN = Get_Raster(ras, RAS_XORG);
	    shape->SHAPE_YMAX = Get_Raster(ras, RAS_YORG) +
				Get_Raster(ras, RAS_HEIGHT);
	    shape->SHAPE_XMAX = Get_Raster(ras, RAS_XORG) +
				Get_Raster(ras, RAS_WIDTH);
	    shape->shape_xeol = X_EOL;
	    shape->shape_yeol = Y_EOL;
	    infop->w_org.t = PT_BIN2D ;
	    infop->w_org.x = ras->RAS_ORG.x << 16 ;	/* set org & dim */
	    infop->w_org.y = ras->RAS_ORG.y << 16 ;
	    infop->w_dim.t = PT_BIN2D ;
	    infop->w_dim.x = ras->RAS_DIM.x << 16 ;
	    infop->w_dim.y = ras->RAS_DIM.y << 16 ;
	    infop->w_window_boundary.xleft = ras->RAS_ORG.x ;
	    infop->w_window_boundary.ytop = ras->RAS_ORG.y ;
	    infop->w_window_boundary.width = ras->RAS_DIM.x ;
	    infop->w_window_boundary.height = ras->RAS_DIM.y ;
	    infop->w_flag |= WMODIF;
	    infop->w_clipseq++;
	    infop->w_chng_cnt++;
	    infop->w_cliparray = Y_EOL;
	    if (infop->w_flag & WEXTEND)
		sh_wg_unextend(infop);
#ifdef	DEBUG
if( wingrab_debug )
fprintf(stderr, "wingrab: new cliplist: (%d,%d)(%d,%d)\n",
shape->SHAPE_XMIN,shape->SHAPE_YMIN,
shape->SHAPE_XMAX,shape->SHAPE_YMAX) ;
#endif	DEBUG
	    return(1);
	} else {
/*
 * ras->RAS_CLIP_AREA is valid.
 */
	    if (Get_Shape(&(ras->RAS_CLIP_AREA), SHAPE_EMPTY)) {
/*
 * Clip shape is empty.
 * Set window origin & dimensions to zero.
 * Mark window shape as empty.
 */
		    diff = (shape->shape_flags != SH_WX_EMPTY)  ||
		    	(infop->w_org.x != ras->RAS_ORG.x << 16)  ||
		    	(infop->w_org.y != ras->RAS_ORG.y << 16)  ||
		    	(infop->w_dim.x != ras->RAS_DIM.x << 16)  ||
		    	(infop->w_dim.y != ras->RAS_DIM.y << 16);
		    if (!diff)
			return(0);

		    infop->w_org.t = PT_BIN2D ;
		    infop->w_org.x = ras->RAS_ORG.x << 16 ; /* set org & dim */
		    infop->w_org.y = ras->RAS_ORG.y << 16 ;
		    infop->w_dim.t = PT_BIN2D ;
		    infop->w_dim.x = ras->RAS_DIM.x << 16 ;
		    infop->w_dim.y = ras->RAS_DIM.y << 16 ;
		    infop->w_window_boundary.xleft = ras->RAS_ORG.x ;
		    infop->w_window_boundary.ytop = ras->RAS_ORG.y ;
		    infop->w_window_boundary.width = ras->RAS_DIM.x ;
		    infop->w_window_boundary.height = ras->RAS_DIM.y ;
		    infop->w_flag |= WMODIF;
		    memset(shape, 0, sizeof(struct class_SHAPE));
		    shape->shape_flags = SH_WX_EMPTY ;
		    shape->shape_xeol = X_EOL;	/* mark window shape empty */
		    shape->shape_yeol = Y_EOL;
		    infop->w_clipseq++;
		    infop->w_chng_cnt++;
		    infop->w_cliparray = Y_EOL;
		    if (infop->w_flag & WEXTEND)
			sh_wg_unextend(infop);
#ifdef	DEBUG
if( wingrab_debug )
fprintf(stderr, "wingrab: new cliplist: EMPTY\n") ;
#endif	DEBUG
		    return(1);
		} else
		if (Get_Shape(&(ras->RAS_CLIP_AREA), SHAPE_RECT)) {
/*
 * Clip shape is single rectangle.
 * Set window origin & dimensions from raster.
 * Set clip shape from ras->RAS_CLIP_AREA.
 */
		    diff = (shape->shape_flags != SH_RECT_FLAG)  ||
		      (shape->SHAPE_YMIN != (&ras->RAS_CLIP_AREA)->SHAPE_YMIN)||
		      (shape->SHAPE_XMIN != (&ras->RAS_CLIP_AREA)->SHAPE_XMIN)||
		      (shape->SHAPE_YMAX != (&ras->RAS_CLIP_AREA)->SHAPE_YMAX)||
		      (shape->SHAPE_XMAX != (&ras->RAS_CLIP_AREA)->SHAPE_XMAX)||
		      (infop->w_org.x != ras->RAS_ORG.x << 16)  ||
		      (infop->w_org.y != ras->RAS_ORG.y << 16)  ||
		      (infop->w_dim.x != ras->RAS_DIM.x << 16)  ||
		      (infop->w_dim.y != ras->RAS_DIM.y << 16);
		    if (!diff)
			return(0);

		    shape->shape_flags = SH_RECT_FLAG ;
		    /* mark window shape rect */
		    shape->SHAPE_SIZE = SHAPE_RECT_SIZE;
		    shape->SHAPE_YMIN = (&ras->RAS_CLIP_AREA)->SHAPE_YMIN;
		    shape->SHAPE_XMIN = (&ras->RAS_CLIP_AREA)->SHAPE_XMIN;
		    shape->SHAPE_YMAX = (&ras->RAS_CLIP_AREA)->SHAPE_YMAX;
		    shape->SHAPE_XMAX = (&ras->RAS_CLIP_AREA)->SHAPE_XMAX;
		    shape->shape_xeol = X_EOL;
		    shape->shape_yeol = Y_EOL;
		    infop->w_org.t = PT_BIN2D ;
		    infop->w_org.x = ras->RAS_ORG.x << 16 ; /* set org & dim */
		    infop->w_org.y = ras->RAS_ORG.y << 16 ;
		    infop->w_dim.t = PT_BIN2D ;
		    infop->w_dim.x = ras->RAS_DIM.x << 16 ;
		    infop->w_dim.y = ras->RAS_DIM.y << 16 ;
		    infop->w_window_boundary.xleft = ras->RAS_ORG.x ;
		    infop->w_window_boundary.ytop = ras->RAS_ORG.y ;
		    infop->w_window_boundary.width = ras->RAS_DIM.x ;
		    infop->w_window_boundary.height = ras->RAS_DIM.y ;
		    infop->w_flag |= WMODIF;
		    infop->w_clipseq++;
		    infop->w_chng_cnt++;
		    infop->w_cliparray = Y_EOL;
		    if (infop->w_flag & WEXTEND)
			sh_wg_unextend(infop);
#ifdef	DEBUG
if( wingrab_debug )
fprintf(stderr, "wingrab: new cliplist: (%d,%d)(%d,%d)\n",
shape->SHAPE_XMIN,shape->SHAPE_YMIN,
shape->SHAPE_XMAX,shape->SHAPE_YMAX) ;
#endif	DEBUG
		    return(1);
		} else {
/*
 * Clip shape is complex.
 * Set window origin & dimensions from raster.
 * Set clip shape from ras->RAS_CLIP_AREA.
 * The raster's clip shape data area must
 * be copied into the infop's clip array.
 */
		    sptr = Get_Shape(&(ras->RAS_CLIP_AREA),shape_start);
		    for (nbytes = sizeof(ENTRY); *sptr != Y_EOL; sptr++)
			nbytes += sizeof(ENTRY);

		    if ((shape->shape_flags != SH_WX_EMPTY) &&
			(shape->shape_flags != SH_RECT_FLAG)) {
			diff =	(infop->w_org.x != ras->RAS_ORG.x << 16) ||
				(infop->w_org.y != ras->RAS_ORG.y << 16) ||
				(infop->w_dim.x != ras->RAS_DIM.x << 16) ||
				(infop->w_dim.y != ras->RAS_DIM.y << 16) ||
				(infop->w_scliplen != nbytes);
			if (!diff) {
			    sptr = Get_Shape(&(ras->RAS_CLIP_AREA),shape_start);
			    if (infop->w_flag & WEXTEND)
				diff |= memcmp(infop->w_sclipptr,sptr,nbytes);
			    else
				diff |= memcmp(&infop->w_cliparray,sptr,nbytes);
			}
			if (!diff)
			    return(0);
		    }
		    infop->w_clipseq++;
		    infop->w_chng_cnt++;
		    infop->w_org.t = PT_BIN2D ;
		    infop->w_org.x = ras->RAS_ORG.x << 16 ;
		    infop->w_org.y = ras->RAS_ORG.y << 16 ;
		    infop->w_dim.t = PT_BIN2D ;
		    infop->w_dim.x = ras->RAS_DIM.x << 16 ;
		    infop->w_dim.y = ras->RAS_DIM.y << 16 ;
		    infop->w_window_boundary.xleft = ras->RAS_ORG.x ;
		    infop->w_window_boundary.ytop = ras->RAS_ORG.y ;
		    infop->w_window_boundary.width = ras->RAS_DIM.x ;
		    infop->w_window_boundary.height = ras->RAS_DIM.y ;
		    infop->w_flag |= WMODIF;
		    xnewscopy(&infop->w_shape, &(ras->RAS_CLIP_AREA),
				    sizeof(struct class_SHAPE));
		    sptr = Get_Shape( &(ras->RAS_CLIP_AREA), shape_start);
		    if (nbytes <= WXCLIPSIZE(infop)) {
			if (infop->w_flag & WEXTEND)
			    sh_wg_unextend(infop);
			xnewscopy(&infop->w_cliparray,sptr,nbytes);
			infop->w_shape.shape_obj = &infop->w_cliparray;
			infop->w_scliplen = nbytes ;
		    } else {
			if (sh_wg_extend(infop,sptr,nbytes)) {
			    xnewscopy(infop->w_sclipptr,sptr,nbytes);
			    infop->w_shape.shape_obj = infop->w_sclipptr;
			} else {
			    /* extend failed, use empty shape */
		    	    infop->w_org.t = PT_BIN2D ;
		    	    infop->w_org.x = ras->RAS_ORG.x << 16 ;
		    	    infop->w_org.y = ras->RAS_ORG.y << 16 ;
		    	    infop->w_dim.t = PT_BIN2D ;
		    	    infop->w_dim.x = ras->RAS_DIM.x << 16 ;
		    	    infop->w_dim.y = ras->RAS_DIM.y << 16 ;
			    infop->w_window_boundary.xleft = ras->RAS_ORG.x ;
			    infop->w_window_boundary.ytop = ras->RAS_ORG.y ;
			    infop->w_window_boundary.width = ras->RAS_DIM.x ;
			    infop->w_window_boundary.height = ras->RAS_DIM.y ;
			    infop->w_flag |= WMODIF;
			    memset(shape, 0, sizeof(struct class_SHAPE));
			    shape->shape_flags = SH_WX_EMPTY ;
			    shape->shape_xeol = X_EOL;
			    shape->shape_yeol = Y_EOL;
			    infop->w_clipseq++;
			    infop->w_chng_cnt++;
			    infop->w_cliparray = Y_EOL;
			}
		    }
#ifdef	DEBUG
if( wingrab_debug )
{
  int count = 4 ;
  short *ptr = &infop->w_cliparray ;
  int xmin,xmax,ymin,ymax ;
  fprintf(stderr, "wingrab: new cliplist:") ;
  while( (ymin=*ptr++) != Y_EOL ) {
    ymax = *ptr++ ;
    while( (xmin=*ptr++) != X_EOL ) {
      xmax = *ptr++ ;
      fprintf(stderr, " (%d,%d)(%d,%d)", xmin,ymin,xmax,ymax) ;
      if( --count <= 0 ) {
	putc('\n',stderr) ;
	count = 4 ;
      }
    }
  }
  putc('\n',stderr) ;
}
#endif	DEBUG
		    return(1);
		}
	    }
}

/*****************************************
 *
 *      sh_wg_extend:   System Shapes
 *
 *      allocate an extended clip list
 *
 *      arguments:
 *              infop - pointer to WXINFO area
 *              clipptr - pointer to ENTRYs
 *              nclip - number of clip bytes
 *
 *      returns: 1 for success, 0 for failure
 *
 *****************************************/

static
int
sh_wg_extend(infop,clipptr,nclip)
WXINFO  *infop;
ENTRY   *clipptr;
int     nclip;
{
    int     infofd;
    char	wfn[sizeof(GRABFILE)+NDIGITS+1];

    if (infop->w_flag & WEXTEND) {
	if (nclip <= infop->w_scliplen)
	    return 1;
	else {
	    infop->w_flag &= ~WEXTEND;
	}
    }

    strcpy(wfn,GRABFILE);
    sprintf(wfn+sizeof(GRABFILE)-1,"%08x",infop->w_filesuffix);

    if ((infofd = open(wfn,O_RDWR,0666))<0)
	    return(0);

    if (ftruncate(infofd,MINSHMEMSIZE+nclip)<0) {
	close(infofd);
	return 0;
    }

    infop->w_sclipptr = (ENTRY *)((char *)infop + MINSHMEMSIZE);

    infop->w_scliplen = nclip;
    infop->w_flag |= WEXTEND;

    close(infofd);

    return 1;
}

/*****************************************
 *
 *      sh_wg_unextend:   System Shapes
 *
 *      deallocate an extended clip list
 *
 *      arguments:
 *              infop - pointer to WXINFO area
 *
 *      returns: nada
 *
 *****************************************/

static
void
sh_wg_unextend(infop)
WXINFO  *infop;
{
    int     infofd;
    char	wfn[sizeof(GRABFILE)+NDIGITS+1];

    strcpy(wfn,GRABFILE);
    sprintf(wfn+sizeof(GRABFILE)-1,"%08x",infop->w_filesuffix);

    if ((infofd = open(wfn,O_RDWR,0666))<0)

    if (ftruncate(infofd,MINSHMEMSIZE)<0) {
	close(infofd);
    }

    infop->w_sclipptr = (short *)((char *)infop+infop->w_clipoff);

    infop->w_flag &= ~WEXTEND;

    close(infofd);

}
#endif  /* SH_USER */

/******************************************
 *
 * sh_wg_lockall:	System Shapes
 *
 *	lock down all grabbed windows on one device or all devices
 *
 *	arguments:
 *
 *	RASTER	ras;	INPUT
 *		raster from which we figure the device whose
 *		grabbed windows should be locked down
 *		ras == 0 means all grabbed windows on all devices
 *
 *	returns:
 *		void
 *
 *	TODO: calling Set_Raster() for every grabbed raster is
 *	inefficient, see if we can optimize this in v4.
 *
 *****************************************/

void
sh_wg_lockall(ras)
RASTER	ras;
{
#ifndef SH_USER
    int		fd;
    WSCRN	*sp;
    WDEV	*dp;

    fd = (ras != NULL ) ? Get_Screen(ras->ras_screen,SCR_DEV_FD) : -1 ;
    for(sp=(WSCRN *)sh_wg_wlist; sp!=NULL; sp=(WSCRN *)sp->link)
	if ( fd < 0  ||  fd == sp->fd) {
	    if (sp->lockallcnt++ == 0)
		for(dp=sp->wdevp; dp!=NULL; dp=(WDEV *)dp->link) {
		    if (dp->infop->w_srefcnt++ == 0)
			WG_LOCK(dp->infop->w_slockp);
		    Set_Raster(dp->ras, RAS_SERVER_ONLY, 1);
		}
	    if( fd >= 0 )
		return ;
	}
#endif
}


/* sh_curg_lockall
 * Special version of sh_wg_lockall to be called from cursor grabber code.
 * Just like sh_wg_lockall, except does not set RAS_SERVER_ONLY attribute.
 * This is a performance hack for SDOS card support in V3.  This needs to
 * be done in a better way for Vnext.
 */
void
sh_curg_lockall(ras)
RASTER	ras;
{
#ifndef SH_USER
    int		fd;
    WSCRN	*sp;
    WDEV	*dp;

    fd = (ras != NULL ) ? Get_Screen(ras->ras_screen,SCR_DEV_FD) : -1 ;
    for(sp=(WSCRN *)sh_wg_wlist; sp!=NULL; sp=(WSCRN *)sp->link)
	if ( fd < 0  ||  fd == sp->fd) {
	    if (sp->lockallcnt++ == 0)
		for(dp=sp->wdevp; dp!=NULL; dp=(WDEV *)dp->link) {
		    if (dp->infop->w_srefcnt++ == 0)
			WG_LOCK(dp->infop->w_slockp);
		}
	    if( fd >= 0 )
		return ;
	}
#endif
}

/******************************************
 *
 * sh_wg_unlockall:	System Shapes
 *
 *	unlock all grabbed windows on one device or all devices
 *
 *	arguments:
 *
 *	RASTER	ras;	INPUT
 *		raster from which we figure the device whose
 *		grabbed windows should be unlocked
 *		ras == 0 means all grabbed windows on all devices
 *
 *	returns:
 *		void
 *
 *****************************************/

void
sh_wg_unlockall(ras)
RASTER	ras;
{
#ifndef SH_USER
    int		fd;
    WSCRN	*sp;
    WDEV	*dp;

    fd = (ras != NULL ) ? Get_Screen(ras->ras_screen,SCR_DEV_FD) : -1 ;
    for(sp=(WSCRN *)sh_wg_wlist; sp!=NULL; sp=(WSCRN *)sp->link)
	if ( fd < 0  ||  fd == sp->fd) {
	    if (--sp->lockallcnt <= 0) {
		for(dp=sp->wdevp; dp!=NULL; dp=(WDEV *)dp->link) {
		    if (--dp->infop->w_srefcnt <= 0) {
			WG_UNLOCK(dp->infop->w_sunlockp);
			dp->infop->w_srefcnt = 0;
		    }
		    Set_Raster(dp->ras, RAS_SERVER_ONLY, 0);
		}
		sp->lockallcnt = 0;
	    }
	    if( fd >= 0 )
		return ;
	}
#endif
}


/* sh_curg_unlockall
 * Special version of sh_wg_unlockall to be called from cursor grabber code.
 * Just like sh_wg_unlockall, except does not set RAS_SERVER_ONLY attribute.
 * This is a performance hack for SDOS card support in V3.  This needs to
 * be done in a better way for Vnext.
 */
void
sh_curg_unlockall(ras)
RASTER	ras;
{
#ifndef SH_USER
    int		fd;
    WSCRN	*sp;
    WDEV	*dp;

    fd = (ras != NULL ) ? Get_Screen(ras->ras_screen,SCR_DEV_FD) : -1 ;
    for(sp=(WSCRN *)sh_wg_wlist; sp!=NULL; sp=(WSCRN *)sp->link)
	if ( fd < 0  ||  fd == sp->fd) {
	    if (--sp->lockallcnt <= 0) {
		for(dp=sp->wdevp; dp!=NULL; dp=(WDEV *)dp->link) {
		    if (--dp->infop->w_srefcnt <= 0) {
			WG_UNLOCK(dp->infop->w_sunlockp);
			dp->infop->w_srefcnt = 0;
		    }
		}
		sp->lockallcnt = 0;
	    }
	    if( fd >= 0 )
		return ;
	}
#endif
}


static int
curs_is_active(devfd)
int	devfd;
{
#ifndef SH_USER
	if (sh_cursor &&
	    sh_cursor->CURS_RASTER &&
	    sh_cursor->CURS_RASTER->ras_screen &&
	    (Get_Screen(sh_cursor->CURS_RASTER->ras_screen, SCR_DEV_FD)
	    == devfd)) {
		return 1;
		}
#endif
	return 0;
}


CURGINFO *
sh_curg_screen_search(screen)
SCREEN	screen ;
{
#ifndef	SH_USER
    WSCRN	*sp;

    for(sp = (WSCRN *)sh_wg_wlist;sp != NULL;sp = (WSCRN *)sp->link)
	if( Get_Screen(screen,SCR_DEV_FD) == sp->fd )
	    return sp->cursinfo ;
#endif
    return(NULL);
}


void
sh_curg_bump_w_chng_cnt(curgp)
CURGINFO *curgp;
{				/* bump the change count for every grabbed
				 * window associated with this cursor
				 */
#ifndef	SH_USER
register WSCRN	*sp;
register WDEV	*dp;

    for(sp = (WSCRN *)sh_wg_wlist;sp != NULL;sp = (WSCRN *)sp->link) {
	if (curgp == sp->cursinfo) {
	     for(dp = sp->wdevp;dp != NULL;dp = (WDEV *)dp->link) {
		dp->infop->w_chng_cnt++;
		}
	    return;
	    }
	}
#endif
}


#ifndef	SH_USER
static int
get_unique_wg_filesuffix()
{
extern		int	connection_number;
		int	filesuffix;
		int	match;
register	WSCRN	*sp;
register	WDEV	*dp;

	do {
		filesuffix = (++wg_filesuffix) & 0x00FFFFFF;
		if (filesuffix == 0)
			++filesuffix, ++wg_filesuffix;
		filesuffix = (connection_number << 24) | filesuffix;
		match = 0;
		for(sp=(WSCRN *)sh_wg_wlist;sp != NULL;sp=(WSCRN *)sp->link) {
			for(dp = sp->wdevp;dp != NULL;dp = (WDEV *)dp->link) {
				if (dp->infop->w_filesuffix == filesuffix) {
					match++;
					break;
					}
				}
			if (match)
				break;
			}
	} while (match);
	return(filesuffix);
}


static int
get_unique_curg_filesuffix()
{
extern		int	connection_number;
		int	filesuffix;
		int	match;
register	WSCRN	*sp;
register	WDEV	*dp;

	do {
		filesuffix = (++curg_filesuffix) & 0x00FFFFFF;
		if (filesuffix == 0)
			++filesuffix, ++curg_filesuffix;
		filesuffix = (connection_number << 24) | filesuffix;
		match = 0;
		for(sp=(WSCRN *)sh_wg_wlist;sp != NULL;sp=(WSCRN *)sp->link) {
			for(dp = sp->wdevp;dp != NULL;dp = (WDEV *)dp->link) {
				if (dp->infop->c_filesuffix == filesuffix) {
					match++;
					break;
					}
				}
			if (match)
				break;
			}
	} while (match);
	return(filesuffix);
}

#endif


#ifdef WGAUXDEV
/******************************************
 *
 * AuxDev stuff - for working with non-drawing asynch cards.
 *      (Only works with curs grab on for DGA supt.)
 *
 * How it works: Whenever a lock/unlock is done, a call to
 *      Set_Raster(ras, RAS_SERVER_ONLY, 1/0) is also called.
 *      This tracks down the screen's raster and sends starts
 *      or stops to the hardware as required. What this new
 *      functionality does is to add a field to the WXINFO
 *      struct which indicates some auxiliary device hanging
 *      off the window. So, what the RAS_SERVER_ONLY call
 *      now also does is check all the grabbed windows for
 *      such devices and start/stop any it finds. The decision
 *      to do this is based on checking w_auxdevs_present (which
 *      tells if an appropriate grabbed window already exists)
 *      and w_newwinsadded (which tells if a new grabbed window
 *      has been added recently - maybe with an auxdev).
 *
 ******************************************/

/********
 *
 * grab_auxdev() - will pass down the flag from RAS_SERVER_ONLY
 *      and do what needs be done to the appropriate device.
 *      This is mainly a convenince function since the same
 *      basic code would otherwise need to be replicated
 *      for every device which supports asynch devices.
 *
 ********/

int
grab_auxdev(grab, infop)
    int         grab;   /* To grab or not to grab ... */
    WXINFO      *infop; /* The WinGrab info */
{
    int fd, rdata;
    int     megahack;	/* TODO: The prototype driver is causing problems.
			   !!!! Get RID of this once it's fixed. */

#ifdef  DBGMSG
    fprintf(stderr, "NAME = %s  ID = %d  FD = %d\n",
            infop->w_auxdevname, infop->w_auxdevid, infop->w_auxdevfd);
#endif  DBGMSG
    fd = infop->w_auxdevfd;
    megahack = infop->w_flag;

    switch(infop->w_auxdevid)
      {
	  /*
	   * The SDOS card.
	   */
        case SDOS_AUXID:
	  if (grab)
	    {
		infop->w_auxserveronly++;
		if (infop->w_auxserveronly == 1)
		  if (ioctl(fd, FB_GRABHW, &rdata) == -1)
		    {
			fprintf(stderr, "SDOS: FB_GRABHW failed\n");
			infop->w_flag = megahack;
			return(0);
		    }
	    }
          else
            {
                infop->w_auxserveronly--;
                if (infop->w_auxserveronly == 0)
                  if (ioctl(fd, FB_UNGRABHW) == -1)
                    {
                        fprintf(stderr, "SDOS: FB_UNGRABHW failed\n");
			infop->w_flag = megahack;
                        return(0);
                    }
            }
          if (infop->w_auxserveronly < 0)
            {
                fprintf(stderr, "SDOS: unmatched RAS_SERVER_ONLY call\n");
		infop->w_flag = megahack;
                infop->w_auxserveronly = 0;
                return(0);
            }
	  infop->w_flag = megahack;
          return(1);
	default:                /* This better never happen */
          fprintf(stderr, "GRAB_AUXDEV: internal error\n");
          return(0);
      }
}

/********
 *
 * handle_auxdevs() - Called if global flags indicate something
 *      need be done with AuxDevs. First checks for any new grabbed
 *      windows and, if there are any, sees if they have auxdevs
 *      attached. If they do, it will either reopen any existing fd's
 *      or create new ones. Once this is done, it will ripple
 *      through the list of grabbed windows and calls grab_auxdev
 *      for each.
 *
 * NOTE: This does allow the possibility that a given auxdev may
 *      get multiple starts and stops if it has multiple sesions
 *      open. It would be possible to add a flag indicating if a
 *      given auxdev instance is a primary invocation and only
 *      call grab_auxdev for that one. This would need to be
 *      updated when a grabbed window was closed.
 *
 ********/

int
handle_auxdevs(ras, val)

    RASTER      ras;
    int         val;
{
    WSCRN       *sp;
    WDEV        *dp;
    int fd;

    sp = getscreen(ras);

    /*
     * First, check if a new window has been added since the last
     * time through. If so, we need to find it (them), and set
     * it (them) up.
     */

    if (w_newwinsadded)
      {
	  w_newwinsadded = 0;
          for (dp = sp->wdevp; dp != NULL; dp = (WDEV *)dp->link)
            if (dp->infop)
              if (dp->infop->w_auxdevname[0] != '\0'  &&
		  dp->infop->w_auxdevfd < 0 )

                /*
                 * Found a new one to set up (name != "", fd == -1)
                 *
		 * First, lets see if there's an existing fd for this
		 * dev. If we find one, we'll reopen the existing fd. If
		 * we don't find one, then we'll open the device normally.
                 */

                {
                    WDEV        *tdp;

                    for (tdp = sp->wdevp; tdp != NULL; tdp = (WDEV *)tdp->link)
		      if( dp->infop != tdp->infop  &&
			  !strncmp(tdp->infop->w_auxdevname,
				dp->infop->w_auxdevname, 20) )
                        {
                            if (tdp->infop->w_auxdevfd >= 0)
                              /*
			       * Found a prior reference. So, set the fd
			       * to the existing one and mark this
			       * WXINFO's auxserveronly as being a
			       * non-primary reference by setting in a -1.
                               */
                              {
#ifdef  DBGMSG
                                  fprintf(stderr, "REOPEN %s\n",
					dp->infop->w_auxdevname);
#endif  DBGMSG
                                  dp->infop->w_auxdevfd =
					tdp->infop->w_auxdevfd;
                                  dp->infop->w_auxserveronly = (short)-1;
                                  dp->infop->w_auxdevid =
                                        tdp->infop->w_auxdevid;
                              }
                            break;
                        }

                    /*
                     * Now check if the fd got set to something
		     * already open. If not, we need to open a new one.
                     */
                    if (dp->infop->w_auxdevfd < 0)
                      {
#ifdef	DBGMSG
                          fprintf(stderr, "OPEN %s\n", dp->infop->w_auxdevname);
#endif	DBGMSG
                          if ((dp->infop->w_auxdevfd =
				open(dp->infop->w_auxdevname, O_RDWR)) < 0)
                            {
                                fprintf(stderr,
				  "HANDLE_AUXDEVS: Unable to open device %s\n",
				  dp->infop->w_auxdevname);
				break;
                            }
                          /*
			   * Since this is the first use of the auxdevname,
			   * we'll set auxserveronly to 0 to indicate that.
                           */
			  else
			    dp->infop->w_auxserveronly = (short)0;
                      }

                    /*
                     * Set up the auxdevid for easier switching in
		     * the Set_Raster
                     */
                    if (!strncmp(dp->infop->w_auxdevname,
				SDOS_NAME_ROOT, SDOS_NAME_ROOT_LEN))
                      dp->infop->w_auxdevid = (short)SDOS_AUXID;
                    else
                      {
                          /* This should never happen */
                          fprintf(stderr,
				"HANDLE_AUXDEVS: Illegal device name\n");
                          dp->infop->w_auxdevid = 0;
			  break;
                      }
                }
      }

    /*
     * OK. Now all the grabbed windows with AuxDevs are set up. And we
     * wouldn't be here in the first place if w_auxdevs_present wasn't
     * set in one way or another. So, now we rip through the screen's
     * list of grabbed windows and GRABHW each accordingly. We also
     * pre-set w_auxdevs_present to 0 and set it again when a valid
     * window with an auxdev is found. This protects us when windows
     * go away.
     */
    w_auxdevs_present = 0;
    for (dp = sp->wdevp; dp != NULL; dp = (WDEV *)dp->link)
      if (dp->infop)
        if (dp->infop->w_auxdevfd >= 0 && dp->infop->w_auxserveronly != -1)
          {
              w_auxdevs_present += 1;
              grab_auxdev(val, dp->infop);
          }

    return(1);
}

#endif /* WGAUXDEV */





/* /dev/lock management code.  This is a temporary hack so we can
 * develop the new /dev/lock interface.  Hopefully, this will become
 * part of the C library someday.
 *
 */

	/* structure for allocating lock contexts.  The identification
	 * should be provided as the offset for mmap(2).  The offset is
	 * the byte-offset relative to the start of the page returned
	 * by mmap(2).
	 */

struct	winlockalloc {
	u_long	sy_key ;	/* user-provided key, if any */
	u_long	sy_ident ;	/* system-provided identification */
	} ;

struct	winlocktimeout {
	u_long	sy_ident ;
	u_int	sy_timeout ;
	int	sy_flags ;
	} ;

#ifndef WINLOCKALLOC
#ifdef	SYSV
#define WIOC    ('L'<<8)
#define WINLOCKALLOC            (WIOC|0)
#define WINLOCKFREE             (WIOC|1)
#define WINLOCKSETTIMEOUT       (WIOC|2)
#define WINLOCKGETTIMEOUT       (WIOC|3)
#define WINLOCKDUMP             (WIOC|4)
#else	/* SYSV */
#define	WINLOCKALLOC	_IOWR(L, 0, struct winlockalloc)
#define	WINLOCKFREE	_IOW(L, 1, u_long)
#define	WINLOCKSETTIMEOUT	_IOW(L, 2, struct winlocktimeout)
#define	WINLOCKGETTIMEOUT	_IOWR(L, 3, struct winlocktimeout)
#define	WINLOCKDUMP	_IO(L, 4)
#endif	/* SYSV */
#endif	/* WINLOCKALLOC */


static	int	lock_fd = -1 ;
static	u_long	pagemask ;
static	u_long	pageoffset ;

#ifndef	SYSV
static	int
verify_winlock()
{
	int	fd ;
	struct winlockalloc alloc ;
	int	rval = 1 ;

	if( (fd = open(winlockname,O_RDWR,0666)) < 0 )
	  return 0 ;

	alloc.sy_key = 0 ;
	if( ioctl(fd, WINLOCKALLOC, &alloc) < 0 )
	    rval = 0 ;

	if( ioctl(fd, WINLOCKFREE, &alloc.sy_ident) < 0 )
	    rval = 0 ;

	close(fd) ;
	return rval ;
}

static void
load_winlock()
{
	struct itimerval new_t, save_t;
	int	status ;
	int	i ;

	winlock_loaded = 1 ;	/* win or lose, we only try once */

	/* First see if we can open /dev/winlock *and* that it responds
	 * to the correct ioctls.
	 */
	if(!verify_winlock()) {
	  i = system("/usr/etc/modstat | /usr/bin/egrep -s winlock") ;
	  if( i != 0 ) {
#ifdef DEBUG
	    printf ("loading winlock module...\n");
#endif DEBUG
	    /* clear virtual timer so system call will not be interupted */

	    timerclear(&new_t.it_value);
	    timerclear(&new_t.it_interval);
	    setitimer(ITIMER_VIRTUAL, &new_t, &save_t);

	    if(!system(
		"loadmodule winlock-`/bin/arch -k`.o winlockload >/dev/null")) {
	      /* check one last time! ... just to be sure */
	      status = system ("/usr/etc/modstat | /usr/bin/egrep -s winlock");
	      if (status != 0) {
		  fprintf (stderr, "Unable to load winlock module.\n");
		  fprintf (stderr, "Check your installation.\n");
	      }
	    }

	    /* restore virtual timer to previous state */

	    setitimer(ITIMER_VIRTUAL, &save_t, NULL);
	  }
	  else {
	    fprintf (stderr, "Unable to open winlock module.\n");
	    fprintf (stderr, "Check your installation.\n");
	  }
	}
}
#endif	SYSV



	/* return non-zero if fail */

static int
init()
{
	if( lock_fd == -1 ) {
	  if( (lock_fd = open(winlockname, O_RDWR, 0)) == -1 &&
	      (lock_fd = open(alt_winlockname, O_RDWR, 0)) == -1 )

	    return 1 ;
#ifdef SYSV 
          pagesize = sysconf(_SC_PAGESIZE);
#else
	  pagesize = getpagesize() ;
#endif
	  pageoffset = pagesize - 1 ;
	  pagemask = ~pageoffset ;
	}

	return 0 ;
}



u_long
winlockget(key, flag)
	key_t	key ;
	int	flag ;
{
	u_long	cookie ;
	struct winlockalloc	alloc ;

	if( lock_fd == -1  &&  init() )
	    return 0 ;

	alloc.sy_key = key ;
	if( ioctl(lock_fd, WINLOCKALLOC, &alloc) == 0 )
	    return alloc.sy_ident ;

	return 0 ;
}


int
winlockat(cookie, lockp, unlockp)
	u_long	cookie ;
	int	**lockp, **unlockp ;
{
	int	ofs ;
	caddr_t	ptr ;

	if( lock_fd == -1  &&  init() )
	{
	  errno = EINVAL ;
	  return -1 ;
	}

	ofs = cookie & pageoffset ;
	cookie &= pagemask ;

	ptr = mmap(0, pagesize, PROT_READ|PROT_WRITE,
		MAP_SHARED, lock_fd, (off_t)cookie) ;
	if( (int)ptr == -1 )
	{
	  errno = ENOSPC ;
	  return -1 ;
	}
	*lockp = (int *) (ptr+ofs) ;

	ptr = mmap(0, pagesize, PROT_READ|PROT_WRITE,
		MAP_SHARED, lock_fd, (off_t)cookie) ;
	if( (int)ptr == -1 )
	{
	  (void) munmap((caddr_t)*lockp, pagesize) ;
	  errno = ENOSPC ;
	  return -1 ;
	}
	*unlockp = (int *) (ptr+ofs) ;

	return 0 ;
}



int
winlockdt(cookie, lockp, unlockp)
	u_long	cookie ;
	int	*lockp, *unlockp ;
{
	caddr_t	ptr ;

	if( lock_fd == -1  &&  init() )
	{
	  errno = EINVAL ;
	  return -1 ;
	}

	ptr = (caddr_t) ((int)lockp & pagemask) ;
	if( munmap(ptr, pagesize) )
	    perror("winlockdt: munmap");

	ptr = (caddr_t) ((int)unlockp & pagemask) ;
	if( munmap(ptr, pagesize) )
	    perror("winlockdt: munmap");

	return 0 ;
}


int
winlockfree(cookie)
	u_long	cookie ;
{
	if( lock_fd == -1  &&  init() )
	{
	  errno = EINVAL ;
	  return -1 ;
	}

	if( ioctl(lock_fd, WINLOCKFREE, &cookie) < 0  &&
	    ioctl(lock_fd, GRABPAGEFREE, &cookie) < 0 )
	  return -1 ;

	return 0 ;
}


int
winlocktimeout(cookie, time, flags)
	u_long	cookie ;
	int	time ;
	int	flags ;
{
	struct winlocktimeout	timeout ;

	if( lock_fd == -1  &&  init() )
	{
	  errno = EINVAL ;
	  return -1 ;
	}

	timeout.sy_ident = cookie ;
	timeout.sy_timeout = time ;
	timeout.sy_flags = flags ;
	return ioctl(lock_fd, WINLOCKSETTIMEOUT, &timeout) ;
}


int
winlockdump()
{
	if( lock_fd == -1  &&  init() )
	{
	  errno = EINVAL ;
	  return -1 ;
	}

	return ioctl(lock_fd, WINLOCKDUMP, 0) ;
}

#endif WINDOWGRABBER



