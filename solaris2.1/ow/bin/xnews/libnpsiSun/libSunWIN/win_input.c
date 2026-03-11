#ident "@(#)win_input.c	1.25 92/02/25 LIBSUNWIN SMI"  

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

/*
	Zap the sunwindows cursor

 */
/* The only reason for this modules existance is that some of the sunwindows
   definitions conflict with CScript definitions.  Eventually, all the
   sunwindows crocks will go away.  For now, they're necessary for running
   under overview */


#include <sys/types.h>
#include <sys/time.h>
#include <sys/ioctl.h>
#include <sys/signal.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/mman.h>			/* pick up _MAP_NEW to test for 4.0 */
#include <graphics/shapes.h>
#include <cscript/cscript.h>
#ifdef SYSV
#include <sys/kbd.h>
#include <sys/kbio.h>
#include <sys/vuid_event.h>
#else
#include <sundev/kbd.h>
#include <sundev/kbio.h>
#include <sundev/vuid_event.h>
#endif

#include <npsiSun/sunosi.h>

#define SIG_ENTER()				\
{						\
    int errno_tmp = errno;

#define SIG_EXIT()				\
    errno = errno_tmp;				\
}

#define timerequal(tv, uv) \
    ((tv)->tv_sec == (uv)->tv_sec && (tv)->tv_usec == (uv)->tv_usec)

#define	IE_SURPRESSMOVE (0x8000) /* Don't move cursor due to this event */
				 /* Use in flag field of Sunwindows
				  * input_event struct */
				 /* REMIND: Should move to npsiSun/sunevq.h */

extern DisplayInfo displayInfo;
extern struct xnews_wsq xnews_wsq;
extern int xnews_input_outstanding;
extern short last_ptr_x, last_ptr_y;
extern int outstanding_warp;
extern struct timeval last_warp_time;
extern short eventq_last_x, eventq_last_y;
extern REF  ConstrainCanvas;
extern TimeStamp lastDeliveredEventTime;
extern struct cms_map          saved_cmap[32];
extern struct colormapseg      saved_cms[32];

#ifdef _MAP_NEW
void     (*sig_TSTP_cache) ();
void     (*sig_CONT_cache) ();
void     (*sig_IO_cache) ();
void     (*sig_WINCH_cache) ();
#else  _MAP_NEW
int      (*sig_TSTP_cache) ();
int      (*sig_CONT_cache) ();
int      (*sig_IO_cache) ();
int      (*sig_WINCH_cache) ();
#endif _MAP_NEW

/* Local routines */
void sun_set_shared_locking_info();
int sv_input_for_screen();
struct inputevent *next_sv_event();
void sun_win_change();
void sun_pause();
void sun_resume();
void sv_enable_pick_input();
void sun_disable_pick_input();

/* External routines */
extern void sun_set_scene_clipping();
#ifdef SYSV
extern void sun_sigpoll();
#else
extern void sun_sigio();
#endif
extern void sun_enter_news_region();
extern int  sun_open_kbd_fd();
extern void sun_close_kbd_fd();
extern int  this_server_has_kbd_focus();
extern void sun_exit_news_region();
extern void update_cursor();

extern RCANVAS GlobalRoot;

/* HACK -- this is done to avoid calling the real thing */
#define fake_mpr_static(name, w, h, d, image) \
        struct  mpr_data CAT(name,_data) = \
            {mpr_linebytes(w,d), (short *)(image), {0, 0}, 0, 0}; \
        Pixrect name = \
            {(struct pixrectops *)0, w, h, d, (caddr_t)&CAT(name,_data)}

extern char    svleds;


/* Set up shared memory locking mechanism */
void
sun_set_shared_locking_info(screen)
	SCREENINFO screen;
{
	int	windowfd;
	extern Win_lock_block 	*pw_get_lock_block();
	register struct sunwin 	*sw = osprivate(screen);
	Win_lock_block		*wl;

	/* set up the shared memory info */
	windowfd = sw->fd;
	wl = pw_get_lock_block(windowfd);

	if(wl == -1) {	/* mmap failed - no shared buffer available */
		osi_server_shutdown(SHUTDOWN_FATAL,
		  "xnews internal error - no shared memory locking",
		  "win_input.c:sun_set_shared_locking_info()");
	}

	sw->sun_win_lock = wl;
	sw->sun_winnum = win_fdtonumber(windowfd);

	/* Remember rectangle of vsdev */
	win_getrect(windowfd, &(sw->sun_wl_rect));

	/* Set up shared memory event queue */
	ioctl(windowfd, WINSHAREQUEUE, 0);
	wl->shared_eventq.events =
		(struct inputevent *)((caddr_t) wl + sizeof(*wl));

	return;
}


int
sv_input_for_screen(screen)
    SCREENINFO screen;
{
	register Win_shared_eventqueue  *evq;
	register struct sunwin          *sw;

	sw = osprivate(screen);
	evq = &(sw->sun_win_lock->shared_eventq);

	return (evq->head != evq->tail);
}

struct inputevent *
next_sv_event(screen)
    SCREENINFO screen;
{
	struct sunwin                   *sw;
	Win_shared_eventqueue           *evq;
	struct inputevent               *ev;

	sw = osprivate(screen);
	evq = &(sw->sun_win_lock->shared_eventq);

	if (evq->tail != evq->head) {
	    ev = evq->events + evq->head;
	    if (evq->head == evq->size - 1)
		evq->head = 0;
	    else
		evq->head++;
	    return ev;
	}
	return 0;
}


void
sv_startkeyboardandmouse()
{
    int kbd_fd;
    SCREENINFO screen = displayInfo.screens[0];

#ifdef SYSV
    struct sigaction act;

    sigemptyset(&act.sa_mask);
    sigaddset(&act.sa_mask, SIGPOLL);
    act.sa_handler=sun_sigpoll;
    act.sa_flags = SA_RESTART;	/* auto restart system calls */
    if (sigaction(SIGPOLL, &act, 0) < 0) {
        fprintf(stderr,"Couldn't install SIGPOLL handler\n");
        exit(1);
    }
#else /* SYSV */
    sig_IO_cache = signal(SIGIO, sun_sigio);
#endif /* SYSV */
    sig_WINCH_cache = signal(SIGWINCH, sun_win_change);

    /*
     * Grab the initial contents of the LEDS. Assume that
     * they are the correct SunView mode LEDS.
     */
    if ((kbd_fd = sun_open_kbd_fd()) >= 0) {
	if (ioctl(kbd_fd, KIOCGLED, (caddr_t) &svleds) < 0)
	    if (errno != ENOTTY)
		perror("XNeWS: startkeyboardandmouse: KIOCGLED");
	sun_close_kbd_fd(kbd_fd);
    }
    sun_enter_news_region(screen, 0, 0, GetCurrentTime());

    /* Set SunView? flag to be false in devicedict */
    {
        struct object *value;
        DICT *devdict;
        struct object true;
	extern struct object devicedict_obj;

        value = &devicedict_obj;
        devdict = dict_of(*value);
	set_boolean_object(&true, TRUE);
        define_object_in_dictionary(new_name_from_str("SunView?"), true, devdict, (ENTITY *)0);
    }
	    
    if (!osi_setkeyboardtranslation(UNENCODED_KEYBOARD))
	perror("osi_setkeyboardtranslation: sv_startkeyboardandmouse");

    return;
}


void
sun_win_change(sig, code, scp)
    int         sig,
                code;
    struct sigcontext *scp;
{
    int fd;
    int i;
    SCREENINFO *screens;

    SIG_ENTER();

    /*
     * Make sure to push down non-blocking file state
     * into kernel file table. When a SunView window makes
     * a transition from open to closed (iconized) some
     * SunView code somewhere (see bkm) resets the file
     * descriptor to be blocking. This code is paranoia to
     * make sure that we stay non-blocking. We do this
     * here because the nasty SunView code gets executed right
     * before we get the SIGWINCH.
     *
     * The fact that this hack with GETFL->SETFL works should
     * be considered an obnoxious kernel bug. We should probably
     * not rely on this bahavior and instead explicitly set the
     * state to non-blocking.
     */
    screens = displayInfo.screens;
    for (i=0; i<displayInfo.numScreens; i++) {
	fd = osprivate(screens[i])->fd;
        fcntl(fd, F_SETFL, fcntl(fd, F_GETFL, 0));
    }

    /* Just used to kick sched out of select(2) */
    if (sig_WINCH_cache != SIG_DFL && sig_WINCH_cache != SIG_IGN)
	(void) sig_WINCH_cache(sig, code, scp);

#ifdef SYSV
    sig_WINCH_cache = signal(SIGWINCH, sun_win_change);
#endif
    SIG_EXIT();
}

void
sun_pause(sig, code, scp)
    int         sig,
                code;
    struct sigcontext *scp;
{
    int i;
    SCREENINFO *screens;

    SIG_ENTER();

    screens = displayInfo.screens;
    for (i=0; i<displayInfo.numScreens; i++) {
        win_remove(osprivate(screens[i])->fd);
    }

    if (sig_TSTP_cache != SIG_DFL && sig_TSTP_cache != SIG_IGN)
	(void) sig_TSTP_cache(sig, code, scp);
    else
	if (kill(getpid(), SIGSTOP) < 0)
	    perror("kill: SIGSTOP");

    SIG_EXIT();
}

void
sun_resume(sig, code, scp)
    int         sig,
                code;
    struct sigcontext *scp;
{
    int i;
    SCREENINFO *screens;

    SIG_ENTER();

    screens = displayInfo.screens;
    for (i=0; i<displayInfo.numScreens; i++) {
        win_insert(osprivate(screens[i])->fd);
    }

    if (sig_CONT_cache != SIG_DFL && sig_CONT_cache != SIG_IGN)
	(void) sig_CONT_cache(sig, code, scp);

    SIG_EXIT();
}


/*
 * REMINDJDN
 * Why are we constantly setting and resetting our SunView
 * window input masks?
 */
void
sv_enable_kbd_input()
{
    struct inputmask im;
    int i;
    SCREENINFO *screens;

    input_imnull(&im);
    win_setinputcodebit(&im, KBD_REQUEST);
    win_setinputcodebit(&im, KBD_USE);
    win_setinputcodebit(&im, KBD_DONE);
    im.im_flags = IM_ASCII | IM_META;

    /*
     * REMINDJDN
     * Always ask for up transitions on keys so if
     * we accidentally read an encoded event we
     * will see the up transition and not invoke
     * the repeat key mechanism. A lot of the SunView
     * keyboard gunk in this file is obsolete and never used.
     */
    im.im_flags |= IM_NEGASCII | IM_NEGMETA;
    screens = displayInfo.screens;
    for(i = 0; i < displayInfo.numScreens; i++) {
	win_set_kbd_mask(osprivate(screens[i])->fd, &im, NULL,
		     WIN_NULLLINK);
    }
}


void
sv_enable_pick_input()
{
    struct inputmask im;
    int i;
    SCREENINFO *screens;

    input_imnull(&im);
    win_setinputcodebit(&im, LOC_MOVE);
    win_setinputcodebit(&im, MS_LEFT);
    win_setinputcodebit(&im, MS_MIDDLE);
    win_setinputcodebit(&im, MS_RIGHT);
    /* Include LOC_WINENTER & LOC_WINEXIT for cursor maintainence */
    win_setinputcodebit(&im, LOC_WINEXIT);
    win_setinputcodebit(&im, LOC_WINENTER);
    im.im_flags = IM_NEGEVENT | IM_INTRANSIT;
    screens = displayInfo.screens;
    for(i = 0; i < displayInfo.numScreens; i++) {
	win_set_pick_mask(osprivate(screens[i])->fd, &im, NULL,
		     WIN_NULLLINK);
    }
}

/* Called when exit NeWS window */
void
sun_disable_pick_input()
{
    /*
     * Turns out that we should get mouse motion even when the mouse is over a
     * SunView application so that NeWS gets awaken when the clipping of the
     * root canvas changes (just restricting the clipping doesn't generate a
     * SIGWINCH) [if go back to LOC_WINEXIT & LOC_WINENTER, make sure include
     * IM_INTRANSIT].
     */
    sv_enable_pick_input();
}


int
sv_setmousetranslation(ceiling, factor)
    register int ceiling;
    register int factor;
{
    Ws_scale_list scaling;
    register int rc;
    SCREENINFO screen;

    if (displayInfo.numScreens > 0)
	screen = displayInfo.screens[0];
    else
	return -1;

    scaling.scales[0].ceiling = ceiling;
    scaling.scales[0].factor = 1;
    scaling.scales[1].ceiling = WS_SCALE_MAX_CEILING;
    scaling.scales[1].factor = factor;

    rc = win_set_scaling(osprivate(screen)->fd, &scaling);

    if (rc < 0)
        perror("xnews: win_set_scaling");

    return rc;
}


/* add devid & insert event in sorted time order */
void
sv_ReadEvents(devid, in_interrupt)
  char devid;
  int in_interrupt;
{
    struct inputevent *ip;
    register int n, j, k, last;
    SCREENINFO screen;
    int screenfd;
    int again = 1;
    int check_kbdtrans = 0;
    int kbdtrans_wanted;
    int i, insert_event;
    int readmax;
    struct inputevent *next_sv_event();
    int gotone = 0;

#ifdef DEBUG
    TraceEvent(PrintEventCodeIsOn, printf("sv_ReadEvents\n"));
#endif DEBUG

    /*
     * Try to read events from each screen fd.
     */
    while (again) {
	again = 0;
	for (i=0; i<displayInfo.numScreens; i++) {
#ifdef DEBUG
	    static struct timeval lasttimeval;
	    static short lasttimevalcode;
#endif DEBUG

	    last = 0;
	    screen = displayInfo.screens[i];
	    screenfd = osprivate(screen)->fd;

	    readmax = (INPBUFSIZE - xnews_wsq.wsq_last);
	    while ((readmax--) && (ip = next_sv_event(screen))) {
#ifdef DEBUG
		TraceEvent (PrintEventCodeIsOn, PrintEventCode(ip, 1));
		lasttimeval = ip->ie_time;
		lasttimevalcode = ip->ie_code;
#endif DEBUG
		gotone = 1;	/* we got an event */

		/* Attempt to sanity check events */
		if (ip->ie_code <= ASCII_FIRST ||
		    ip->ie_code > VLOC_LAST ||
		    ip->ie_flags < 0 ||
		    ip->ie_shiftmask < 0 ||
		    ip->ie_time.tv_sec <= 0 ||
		    ip->ie_time.tv_usec < 0 ||
		    ip->ie_time.tv_usec > 1000000 ) {
#ifdef DEBUG
		    printf ("sv_ReadEvents: warning, caught a bad event.\n");
#endif DEBUG
		    continue;
		}

		/*
		 * Preprocess events
		 */
		switch (ip->ie_code) {
		case LOC_MOVE:
		    /*
		     * Throw away mouse events if we don't have the mouse.
		     * If a SunView app is covering our root window and
		     * doesn't ask for these events then they fall down to us.
		     */
		    if (osprivate(screen)->sun_ms_focus == 0)
			continue;
		    /*
		     * After a warp, throw away any mouse motion events that
		     * have a timestamp earlier or equal to the warp time.
		     */
		    if (outstanding_warp) {
			if (ip->ie_time.tv_sec < last_warp_time.tv_sec)
			    continue;
			if (ip->ie_time.tv_sec == last_warp_time.tv_sec
			    && ip->ie_time.tv_usec <= last_warp_time.tv_usec)
			    continue;
			outstanding_warp = 0;
		    }
		    /*
		     * Quickly redraw the cursor while we are in the SIGIO.
		     */
		    update_cursor(screen, ip, in_interrupt);
		    again = 1;
		    break;

		case MS_LEFT:
		case MS_MIDDLE:
		case MS_RIGHT:
		    if (osprivate(screen)->sun_ms_focus == 0)
			continue;
		    break;

		default:
		    /*
		     * Throw away keyboard events if we don't have the keyboard
		     * focus. If a SunView app is covering our root window and
		     * doesn't ask for these events then they fall down to us.
		     */
		    if (ip->ie_code <= META_LAST &&
			osprivate(screen)->sun_kbd_focus == 0)
			continue;
		    break;


		/*
		 * Handle transitions to and from SunView and between
		 * screens.
		 */

		case LOC_WINEXIT:
		    TraceEvent (PrintEventCodeIsOn &&
					!osprivate(screen)->sun_ms_focus,
			printf("sv_ReadEvents: LOC_WINEXIT sun_ms_focus\n"));

		    if (ip->ie_locx < 0)
			ip->ie_locx = 0;
		    else if (ip->ie_locx >= screen->scrLeft + screen->scrWidth)
			ip->ie_locx = (screen->scrLeft + screen->scrWidth) - 1;
		    if (ip->ie_locy < 0)
			ip->ie_locy = 0;
		    else if (ip->ie_locy >= screen->scrTop + screen->scrHeight)
			ip->ie_locy = (screen->scrTop + screen->scrHeight) - 1;

		    osprivate(screen)->sun_ms_focus = 0;
		    again = 1;
		    break;

		case LOC_WINENTER:
		    TraceEvent (PrintEventCodeIsOn
				&& osprivate(screen)->sun_ms_focus != 0,
			printf("sv_ReadEvents: LOC_WINENTER sun_ms_focus\n"));
		    osprivate(screen)->sun_ms_focus = 1;
		    win_release_event_lock(screenfd);   /* look for KBD_DONE */
		    gotone = 0;	      /* no need to release event lock again */
		    again = 1;
		    break;

		case KBD_REQUEST:
		    again = 1;
		    break;

		case KBD_DONE:
		    TraceEvent(PrintEventCodeIsOn
					&& !osprivate(screen)->sun_kbd_focus,
			printf("sv_ReadEvents: KBD_DONE sun_kbd_focus\n"));

		    if (ip->ie_locx < 0)
			ip->ie_locx = 0;
		    else if (ip->ie_locx >= screen->scrLeft + screen->scrWidth)
			ip->ie_locx = (screen->scrLeft + screen->scrWidth) - 1;
		    if (ip->ie_locy < 0)
			ip->ie_locy = 0;
		    else if (ip->ie_locy >= screen->scrTop + screen->scrHeight)
			ip->ie_locy = (screen->scrTop + screen->scrHeight) - 1;

		    check_kbdtrans = 1;
		    osprivate(screen)->sun_kbd_focus = 0;
		    again = 1;
		    break;

		case KBD_USE:
		    TraceEvent (PrintEventCodeIsOn
				&& osprivate(screen)->sun_kbd_focus != 0,
			printf("sv_ReadEvents: KBD_USE sun_kbd_focus\n"));
		    check_kbdtrans = 1;
		    osprivate(screen)->sun_kbd_focus = 1;
		    again = 1;
		    break;
		}

		/*
		 * Sort the event into our xnews workstation input queue.
		 * For optimization, we'll assume that the events coming
		 * in from a single stream are sorted.
		 */
		for (j = last; j < xnews_wsq.wsq_last; j++) {
		    
		    insert_event = 0;
		    if (timercmp (&ip->ie_time,
		      &xnews_wsq.wsq_events[j].wsqn_event.ie_time, <)) {
			insert_event = 1;
		    }

		    /*
		     * Because of a bug in sunwindows, transition
		     * events can come in with the same timestamp.
		     * We must ensure that these events are processed
		     * in the following order:
		     *		LOC_WINEXIT
		     *		LOC_WINENTER
		     *		KBD_DONE
		     *		KBD_USE
		     */
		    if (timerequal (&ip->ie_time,
		      &xnews_wsq.wsq_events[j].wsqn_event.ie_time)) {
			switch (ip->ie_code) {
			    case LOC_WINEXIT:	/* always first */
				insert_event = 1;
				break;
			    case LOC_WINENTER:	/* preceed KBD_DONE & KBD_USE */
			    	if (xnews_wsq.wsq_events[j].wsqn_event.ie_code
			    	    == KBD_DONE || 
				    xnews_wsq.wsq_events[j].wsqn_event.ie_code
				    == KBD_USE)
				    insert_event = 1;
			        break;
			     case KBD_DONE:	/* preceed KBD_USE */
			    	if (xnews_wsq.wsq_events[j].wsqn_event.ie_code
			    	    == KBD_USE)
				    insert_event = 1;
				break;
			     case KBD_USE:
			     default:
				break;
			}
		    } /* if */

		    if (insert_event) {
			/* move everything from j to wsq_last back 1 */
			for (k = xnews_wsq.wsq_last; k > j; k--)
			    xnews_wsq.wsq_events[k] = xnews_wsq.wsq_events[k-1];

			/* insert our new event into position j */
			xnews_wsq.wsq_events[j].wsqn_event = *ip;
			xnews_wsq.wsq_events[j].devid = devid;
			xnews_wsq.wsq_events[j].wsqn_screen=screen;
			xnews_wsq.wsq_last++;
			last = j+1;
			break;
		    } /* if */
		} /* for */

		if (j == xnews_wsq.wsq_last) {
		    /* then we still haven't inserted the new event */
		    xnews_wsq.wsq_events[j].wsqn_event = *ip;
		    xnews_wsq.wsq_events[j].devid = devid;
		    xnews_wsq.wsq_events[j].wsqn_screen=screen;
		    xnews_wsq.wsq_last++;
		    last++;
		}

	    } /* for each event */
	} /* for each screen */
    } /* while (again) */

    if (gotone)
	win_release_event_lock(screenfd);

    if (check_kbdtrans) {
    	kbdtrans_wanted = !this_server_has_kbd_focus();
	TraceEvent (PrintEventCodeIsOn,
	    printf("Translation switched %s\n", kbdtrans_wanted ? "ON":"OFF"));
	if (kbdtrans_wanted) {
	    if (!osi_setkeyboardtranslation(NORMAL_KEYBOARD))
		perror("osi_setkeyboardtranslation: sv_ReadEvents");
	} else {
	    if (!osi_setkeyboardtranslation(UNENCODED_KEYBOARD))
		perror("osi_setkeyboardtranslation: sv_ReadEvents");
	}
	xnews_wsq.wsq_kbdtrans = kbdtrans_wanted;
    }

    if (xnews_wsq.wsq_last)
	xnews_input_outstanding = 1;
}


int
sv_ProcessEvent(se, screen, devid)
    struct inputevent *se;
    SCREENINFO screen;
    char devid;
{
    REF ev;
    register struct corpus *b;
    register int    code;
    register enum {
	unknown, keystroke, motion
    }		    class;
    struct object   name;
    int se_x, se_y;
    TimeStamp servertime;

    PrintEventCode(se, 0);
    switch (se->ie_code) {
    case LOC_MOVE:
	class = motion;
	name = motion_keyword;
	break;
    case MS_LEFT:
	name = but1_keyword;
	class = keystroke;
	break;
    case MS_MIDDLE:
	name = but2_keyword;
	class = keystroke;
	break;
    case MS_RIGHT:
	name = but3_keyword;
	class = keystroke;
	break;
    default:
	if ((code = se->ie_code) > META_LAST)
	    class = unknown;
	else {
	    class = keystroke;
	    if (raw_keyboard)
		code += DEVIDKBD;
	}
	set_integer_object(&name, code);
	break;
/*  Following SunWindows events mean the cursor (or focus) entered
 *  or left NeWS (in SunView1 compatibility mode).  This requires
 *  adjusting keyboard translation, cursor-tracking, input timeouts,
 *  and (eventually) maintaining keyboard state across the transition.
 *  None of these events is interesting to a NeWS client.
 */
    case LOC_WINENTER:
 	/* See if Sun windows is doing hardware cursor positioning */
 	osi_extern_cursor_tracking(screen);
 	se_x = se->ie_locx +
	    canvas_get_x((RCANVAS) entity_addr(cs_sceneroot(screen)));
	se_y = se->ie_locy +
	    canvas_get_y((RCANVAS) entity_addr(cs_sceneroot(screen)));
	/*
	 * Update cursor position before call sun_enter_news_region so
	 * that when cursor is enabled it is in the right position.
	 */
	update_cursor(screen, se, 0);
	sun_enter_news_region(screen, se_x,
			se_y, SunOSTimeToServerTime(&se->ie_time));

	/*
	 * Generate a motion event to simulate warping in case SunWindow
	 * just vanished and didn't generate a LOC_MOVE event.
	 */
	class = motion;
	name = motion_keyword;
	break;
    case LOC_WINEXIT:
 	se_x = se->ie_locx +
	    canvas_get_x((RCANVAS) entity_addr(cs_sceneroot(screen)));
	se_y = se->ie_locy +
	    canvas_get_y((RCANVAS) entity_addr(cs_sceneroot(screen)));
        sun_exit_news_region(se_x, se_y, SunOSTimeToServerTime(&se->ie_time));
	goto done;
    case KBD_REQUEST:	/* ignore; a KBD_USE will follow immediately */
	goto done;
    case KBD_USE:
	goto done;
    case KBD_DONE:
        goto done;
    }

    se_x = se->ie_locx +
                    canvas_get_x((RCANVAS) entity_addr(cs_sceneroot(screen)));
    se_y = se->ie_locy +
                    canvas_get_y((RCANVAS) entity_addr(cs_sceneroot(screen)));
    /*
     * we need to change *all* events if we're contrained, not just motion
     */

    if (!is_ref_zero(ConstrainCanvas)) {
        /* XXX maybe later, should investigate whether we
         * need to warp the coordinates in motion events
         * which are already queued
         */
	short sx, sy;
	sx = se_x; sy = se_y;
        (void)osi_constraintocanvas(ConstrainCanvas, &sx, &sy);

	/*
	 * If the mouse got constrained then tell the SunView
	 * driver about it.
	 */
	if (sx != se_x || sy != se_y) {
	    win_setmouseposition(osprivate(screen)->fd,
		sx - cs_xrelpos(cs_sceneroot(screen)),
		sy - cs_yrelpos(cs_sceneroot(screen)));
	    se_x = sx; se_y = sy;
	}
    }
#ifdef	OVERSCAN
    /* If in overscan mode, constrain cursor to shrunk view area */
    if (oscan_size) {
	extern RCANVAS 	GlobalRoot;
	short sx, sy;

	sx = se_x; sy = se_y;
	(void)osi_constraintocanvas(GlobalRoot->topchild, &sx, &sy);

	/*
	 * If the mouse got constrained then tell the SunView
	 * driver about it.
	 */
	if (sx != se_x || sy != se_y) {
	    win_setmouseposition(osprivate(screen)->fd,
		sx - cs_xrelpos(cs_sceneroot(screen)),
		sy - cs_yrelpos(cs_sceneroot(screen)));
	    se_x = sx; se_y = sy;
	}
    }
#endif	OVERSCAN

    if (class == motion && last_ptr_x == se_x && last_ptr_y == se_y)
	goto done;

    se_x -= last_ptr_x;
    se_y -= last_ptr_y;
    last_ptr_x += se_x;
    last_ptr_y += se_y;
    if (class == motion)
	update_cursor(screen, se, 0);

make_event:
    ev = pnew(NO_POOL, event_type, 0);
    b = corpus_of(ev);
    b->corpus.event.delta_x = se_x;
    b->corpus.event.delta_y = se_y;
    b->corpus.event.locationnotset = TRUE;

    /*
     * we need strictly increasing time stamps.  We have millisecond
     * resolution, so this shouldn't bite us unless we have *very*
     * fast event generation
     */

    servertime = SunOSTimeToServerTime(&se->ie_time);
    if (CompareTimeStamps(&servertime, &lastDeliveredEventTime) != LATER)
	servertime = AddTimeStamps(&lastDeliveredEventTime, &time_1msec);
    lastDeliveredEventTime = b->corpus.event.time = servertime;

    b->corpus.event.name = name;
    b->corpus.event.deviceid = devid;
    switch (class) {
      case keystroke:
	b->corpus.event.cancelmotionhint = TRUE;
	b->corpus.event.action =
		   (se->ie_flags & IE_NEGEVENT) ? up_keyword : down_keyword;
	if (b->corpus.event.name.type == integer_type)
	    b->corpus.event.keyboard_event = TRUE;
	else
	    b->corpus.event.mouse_event = TRUE;
	break;
      case motion:
	clear_object(&(b->corpus.event.action));
	b->corpus.event.motion_event = TRUE;
	if (collapsePtrMotion)
	    add_event_to_queue(ev, collapsePtrMotion);
	else
	    enqueueEvent(ev, collapsePtrMotion);
	goto done;
      default:
	clear_object(&(b->corpus.event.action));
	break;
    }
    enqueueEvent(ev, FALSE);
done:
    return;
}


/* Determine if the SunWindows environment is in cursor follows mouse mode */
static
sun_kbd_follows_ms(screen)
    SCREENINFO screen;
{
    Firm_event fe;
    int shifts;

    win_get_focus_event(osprivate(screen)->fd, &fe, &shifts);
    return (fe.id == LOC_WINENTER);
}



/* OSI specific clean executed just before NeWS exits */
sv_restore_kbd()
{
    register    i;
    RASTER	raster;

    if (!displayInfo.numScreens)
	return;

    if (this_server_has_kbd_focus())
	if (!osi_setkeyboardtranslation(NORMAL_KEYBOARD))
	    perror("osi_setkeyboardtranslation: restore_keyboard");

    raw_keyboard = 0;

    for (i=0; i< displayInfo.numScreens;i++) {
	SCREENINFO screen = displayInfo.screens[i];
        raster = screen->display;
	
	/* 
	 * should be true, since we don't support coming up from
	 * under sv anymore
	 */
	assert (osprivate(screen)->sunCreatedRoot);

	/* 	 
	 * directly pound the hardware because we're about to
	 * destroy the screen
  	 */
	(void) Init_Device_Raster(raster, FALSE);
	    
	if (win_getlink(osprivate(screen)->fd, WL_TOPCHILD) != WIN_NULLLINK) {
	    /*
	     * Destroy screen sends SIGTERMs to all existing windows and wouldn''t
	     * let any windows install themselves in the window tree. Calling
	     * process of win_screendestroy is spared SIGTERM.
	     */
	    (void) win_screendestroy(osprivate(screen)->fd);
	}
    }
    /*
     * set the console to the correct device, then
     * send it the magic reset esc codes from console(4s)
     */
    osi_normalize_console();
}


void
sv_setinitiallocation(screen, x, y)
    SCREENINFO screen;
    int x, y;	/* In sv device coordinate system */
{
    static int calledbefore = 0;

    if (! calledbefore) {
	win_setmouseposition(osprivate(screen)->fd, x, y);
	calledbefore = 1;
    }
}

