#ident "@(#)win_cursor.c	1.11 92/03/20 LIBSUNWIN SMI"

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
#include <sys/time.h>
#include <sys/ioctl.h>
#include <sys/signal.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/mman.h>			/* pick up _MAP_NEW to test for 4.0 */
#include <graphics/shapes.h>
#include <cscript/cscript.h>
#include <nucleus/time.h>
#ifdef SYSV
#include <sys/kbd.h>
#include <sys/kbio.h>
#else
#include <sundev/kbd.h>
#include <sundev/kbio.h>
#endif

#include <npsiSun/sunosi.h>

/*-
	Zap the sunwindows cursor

 */
/* The only reason for this modules existance is that some of the sunwindows
   definitions conflict with CScript definitions.  Eventually, all the
   sunwindows crocks will go away.  For now, they're necessary for running
   under overview */

#ifndef	DONT_SHOW_CURSOR /* Stolen from sunwindow/cursor_impl.h (private) */
#define	DONT_SHOW_CURSOR	0x00000001
#define CLIENT_OWNS_IMAGE 	0x00000200 /* Hw cursor only: client will set
					    * shape and not SunWindows */
#endif	DONT_SHOW_CURSOR

#define	IE_SURPRESSMOVE (0x8000) /* Don't move cursor due to this event */
				 /* REMIND: Should move to npsiSun/sunevq.h */

/* Local routines */
int zap_cursor();
void osi_extern_cursor_tracking();
void sv_setmouseposition();
int outstanding_warp = 0;
struct timeval last_warp_time;

/* External routines */
extern void sun_set_scene_clipping();
void sun_getwinclip();

extern REF  ConstrainCanvas; /* canvas to clamp cursor in */
extern RCANVAS GlobalRoot;
extern struct object	motion_keyword,
			but1_keyword,
			but2_keyword,
			but3_keyword,
			but4_keyword,
			but5_keyword,
			raw_motion_keyword,
			raw_but1_keyword,
			raw_but2_keyword,
			raw_but3_keyword,
			up_keyword,
			down_keyword,
			sunwindowenter,
			sunwindowexit;

/* HACK -- this is done to avoid calling the real thing */
#define fake_mpr_static(name, w, h, d, image) \
        struct  mpr_data CAT(name,_data) = \
            {mpr_linebytes(w,d), (short *)(image), {0, 0}, 0, 0}; \
        Pixrect name = \
            {(struct pixrectops *)0, w, h, d, (caddr_t)&CAT(name,_data)}

static short prbuff[16];
fake_mpr_static(pr_cur_shape, 16, 16, 1, prbuff);


int
zap_cursor(vsdev)
  int vsdev;
{
    struct cursor zero;

    /* Build cursor framework */
    zero.cur_shape = &pr_cur_shape;

    /* Get current cursor */
    win_getcursor(vsdev, &zero);

    /* Set "don't show cursor" flag and owns image flag for hw cursor case */
    zero.flags = DONT_SHOW_CURSOR | CLIENT_OWNS_IMAGE;

    /* Reset cursor */
    win_setcursor(vsdev, &zero);
}


/*
 * Check if:
 *   a) real time x and y are within xnews visible area,
 *   b) passed in x and y are within xnews visible area
 *      (usually cursor hot spot on screen).
 * Return true if both are true.
 */
static int
osi_cursor_image_lock(handle, lock)
unsigned char *handle;
int lock;
{
    SCREENINFO screen;
    Win_lock_block *wl;

    return ((screen = (SCREENINFO) handle) &&
	    (wl = osprivate(screen)->sun_win_lock) &&
	    rl_includespoint(&osprivate(screen)->sun_rl_latest,
		             (coord)wl->mouse_x, (coord)wl->mouse_y));
}            

/*
 * When cursor enters the Sun window owned by xnews, check to see if
 * SunWindows is doing hardware cursor positioning and set on the
 * SCREEN so that the low level xnews cursor tracking code can check.
 *
 * This routine is called on creation and LOC_WINENTER because the
 * spare7 bit is set dynamically when a cursor is displayed and therefore
 * may not be set on creation.  We only set the RAS_EXTERN_CURSOR
 * state, not continually modify it, because we are simply trying to
 * determine if the the SunWindows desktop has the basic capability..
 */
void
osi_extern_cursor_tracking(screen)
    SCREENINFO screen;
{
	struct sunwin  *sw;
	Win_lock_block *wl;

	if (!screen)
	    return;
	sw = osprivate(screen);
	wl = sw->sun_win_lock;
	/* spare7 is hardware_cursor; set if SunWindows tracking hw cursor */
	if (wl && wl->cursor_info.spare7) {
		struct	winclip winclip_exposed;

		/* Set up sun_rl_latest */
		sun_getwinclip(sw->fd, &winclip_exposed, &sw->sun_rl_latest,
			       WINGETEXPOSEDRL);
		Set_Raster(screen->display, RAS_EXTERN_CURSOR, 1);
		/* Set call backs for EXTERN_CURSOR */
		Set_Raster(screen->display, RAS_EXTCUR_IMAGE_LOCK_HANDLE,
			   (unsigned char *)screen);
		Set_Raster(screen->display, RAS_EXTCUR_IMAGE_LOCK_FUN,
			   osi_cursor_image_lock);
	}
	return;
}

void
sv_setmouseposition(fd, x, y)
int fd, x, y;
{
    win_setmouseposition(fd, x, y);
    if (gettimeofday(&last_warp_time, 0) < 0) {
	osi_server_message(MESSAGE_WARNING, "gettimeofday: %m");
	outstanding_warp = 0;
    } else
	outstanding_warp = 1;
}


void
sun_enter_news_region(screen, x, y, time)
    SCREENINFO screen;
    short x, y;
    TimeStamp time;
{
    REF ev;
    struct corpus *b;

        /* Do fullblown mouse/cursor tracking. */
        sv_enable_pick_input();

	ev = pnew(NO_POOL, event_type, 0);
	b = corpus_of(ev);
	b->corpus.event.name = sunwindowexit;
	b->corpus.event.loc_x = x;
	b->corpus.event.loc_y = y;
	b->corpus.event.locationnotset = FALSE;
	b->corpus.event.time = time;
	enqueueEvent(ev, FALSE);
	cs_enablecursor();
	CheckCrossings(time);

        /* 
        ** When we are coming back in from Sunview, we must make sure that
        ** we update the state of all hardware colormaps to reflect what
        ** xnews thinks it should be.
        **
        ** To this end, we run through all the colormaps which are installed
        ** and update their colors.  This should cause colors to be reinstalled
        ** into the hardware colormap, cause us to sync with the colormap grabber,
        ** sync with the cursor color, etc.
        */
        { int	i, ncmaps;
          COLORMAP	*pcmap;
          COLORMAP	*cmaps = (COLORMAP *) ALLOCATE_LOCAL(screen->maxInstalledCmaps *
    					 sizeof(COLORMAP));
    
          /* note: can't really do anything in the failure case */
          if (cs_cmap_find_installed(screen, &ncmaps, cmaps)) {
              assert(ncmaps <= screen->maxInstalledCmaps);
              for (i = 0, pcmap = cmaps; i < ncmaps; i++, pcmap++) {

                  /* 
		  ** buy back any grabbing client changes which may
		  ** have been made while we were gone.
		  */
                  colormap_grab_locksync(*pcmap);

		  /* make sure latest server color values are in the hardware */
                  osi_update_colors(*pcmap);

		  colormap_grab_unlock(*pcmap);
	      }
          }

          DEALLOCATE_LOCAL(cmaps);
        } 

    return;
}


void
sun_exit_news_region(x, y, time)
    short x, y;
    TimeStamp time;
{
    REF ev;
    struct corpus *b;

    sun_disable_pick_input();
    cs_disablecursor();

    ev = pnew(NO_POOL, event_type, 0);
    b = corpus_of(ev);
    b->corpus.event.name = sunwindowenter;
    b->corpus.event.loc_x = x;
    b->corpus.event.loc_y = y;
    b->corpus.event.locationnotset = FALSE;
    b->corpus.event.time = time;
    enqueueEvent(ev, FALSE);
}


void
update_cursor(screen, eventp, in_interrupt)
SCREENINFO screen;
struct inputevent	*eventp;
int in_interrupt;
{
    int		x = eventp->ie_locx,
    		y = eventp->ie_locy;
    static	lastTimeCorrection = 0;
    static	struct timeval last_cursor_update_time;
			/* Maintain time of latest cursor update */
    extern	doTimeCorrection;
    /*
     * GetCurrentTime() increments doTimeCorrection each time 
     * the system time gets set back. If this has happened update
     * latest cursor update time to the current event's time
     */
    if ((doTimeCorrection) && (lastTimeCorrection < doTimeCorrection)) {
	/* update lastTimeCorrection only if doTimeCorrection has been bumped */
	lastTimeCorrection = doTimeCorrection;
	/* time has gone backward so refresh cache */
	last_cursor_update_time = eventp->ie_time;
    }

    /*
     * See if already adjusted cursor based on this event or
     * if this event is old relative to the last time adjusted cursor.
     */
    if ((eventp->ie_flags & IE_SURPRESSMOVE) ||
	(timercmp(&eventp->ie_time, &last_cursor_update_time, <)))
	return;

    x += canvas_get_x((RCANVAS) entity_addr(cs_sceneroot(screen)));
    y += canvas_get_y((RCANVAS) entity_addr(cs_sceneroot(screen)));

    if (!is_ref_zero(ConstrainCanvas)) {
        /* XXX maybe later, should investigate whether we
         * need to warp the coordinates in motion events
         * which are already queued
         */
	short sx, sy;
	sx = x; sy = y;
        (void)osi_constraintocanvas(ConstrainCanvas, &sx, &sy);
	/*
	 * If the mouse got constrained then tell the SunView
	 * driver about it.
	 */
	if (sx != x || sy != y)
	    win_setmouseposition(osprivate(screen)->fd,
		sx - cs_xrelpos(cs_sceneroot(screen)),
		sy - cs_yrelpos(cs_sceneroot(screen)));
	x = sx; y = sy;
    }
#ifdef	OVERSCAN
    /* If in overscan mode, constrain cursor to shrunk view area */
    if (oscan_size)
      {
	extern RCANVAS 	GlobalRoot;
	short sx, sy;

	sx = x; sy = y;
	(void)osi_constraintocanvas(GlobalRoot->topchild, &sx, &sy);
	/*
	 * If the mouse got constrained then tell the SunView
	 * driver about it.
	 */
	if (sx != x || sy != y)
	    win_setmouseposition(osprivate(screen)->fd,
		sx - cs_xrelpos(cs_sceneroot(screen)),
		sy - cs_yrelpos(cs_sceneroot(screen)));
	  x = sx; y = sy;
      }
#endif	OVERSCAN

    if (in_interrupt) {
	/* Actually move the cursor, if possible at this time */
	if (cs_movecursor_in_interrupt(x,y) == 0) {
	    eventp->ie_flags |= IE_SURPRESSMOVE;
	    last_cursor_update_time = eventp->ie_time;
	}
    } else {
	/* move the cursor since we are out of the interrupt */
	cs_movecursor(x, y);
	eventp->ie_flags |= IE_SURPRESSMOVE;
	last_cursor_update_time = eventp->ie_time;
    }
}

