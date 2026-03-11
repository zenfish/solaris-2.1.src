#ident "@(#)evq_input.c	1.19 91/07/07 LIBSUNEVQ SMI"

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

#ifdef SYSV
#include <sys/kbd.h>
#include <sys/kbio.h>
#include <sys/vuid_event.h>

#include <sys/evq_input.h>
#include <sys/evq_data.h>
#include <sys/evq_ioctl.h>
#include <npsiSun/time.h>
#else
#include <sundev/kbd.h>
#include <sundev/kbio.h>
#include <sundev/vuid_event.h>

#include <npsiSun/evq_input.h>
#include <npsiSun/evq_data.h>
#include <npsiSun/evq_ioctl.h>
#endif /* SYSV */

#include <npsiSun/sunevq.h>
#include <npsiSun/sungeneric.h>

#define SIG_ENTER()				\
{						\
    int errno_tmp = errno;

#define SIG_EXIT()				\
    errno = errno_tmp;				\
}

extern DisplayInfo displayInfo;
extern struct xnews_wsq xnews_wsq;
extern int xnews_input_outstanding;
extern short last_ptr_x, last_ptr_y;
extern short eventq_last_x, eventq_last_y;
extern REF  ConstrainCanvas;
extern TimeStamp lastDeliveredEventTime;
extern Evq_shared_eventqueue *evp;		/* the shared event queue */

#ifdef SYSV
#ifdef _MAP_NEW
void     (*sig_IO_cache) ();
#else  _MAP_NEW
int      (*sig_IO_cache) ();
#endif _MAP_NEW
#else
#ifdef _MAP_NEW
static void (*sig_IO_cache) ();
#else _MAP_NEW
static int (*sig_IO_cache) ();
#endif _MAP_NEW
#endif /*SYSV*/

extern SCREENINFO WorkingScreen;
extern REF ConstrainCanvas;

extern RCANVAS GlobalRoot;

/* External routines */
#ifdef SYSV
extern void sun_sigpoll();
#else
extern void sun_sigio();
#endif
extern int  sun_open_kbd_fd();
extern void sun_close_kbd_fd();
extern int  this_server_has_kbd_focus();
extern void evq_update_cursor();

extern RCANVAS GlobalRoot;

extern char    svleds;

int
evq_input_for_screen()
{
 return (evp->head != evp->tail);
}

void
evq_startkeyboardandmouse()
{
    int kbd_fd;

#ifdef SYSV
    struct sigaction act;

    sigemptyset(&act.sa_mask);
    sigaddset(&act.sa_mask, SIGPOLL);
    act.sa_handler=sun_sigpoll;
    if (sigaction(SIGPOLL, &act, 0) < 0) {
        fprintf(stderr,"Couldn't install SIGPOLL handler\n");
        exit(1);
    }
#else /* SYSV */
    sig_IO_cache = signal(SIGIO, sun_sigio);
#endif /* SYSV */

    /* Do fullblown mouse/cursor tracking.  */
    cs_enablecursor();
    CheckCrossings(GetCurrentTime());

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

    /* Set SunView? flag to be false in devicedict */
    {
        struct object *value;
	DICT *devdict;
	struct object false;
	extern struct object devicedict_obj;

	value = &devicedict_obj;
	devdict = dict_of(*value);
	set_boolean_object(&false, FALSE);
	define_object_in_dictionary(new_name_from_str("SunView?"), false, devdict, (ENTITY *)0);
    }
   
    if (!osi_setkeyboardtranslation(UNENCODED_KEYBOARD))
	perror("osi_setkeyboardtranslation: evq_startkeyboardandmouse");

    return;
}


void
evq_enable_kbd_input()
{
    struct inputmask im;

    if (vsdev < 0)
	return;

    evq_input_imnull(&im);
    im.im_flags = IM_ASCII | IM_META;
    im.im_flags |= IM_NEGASCII | IM_NEGMETA;
    if (ioctl(vsdev, EVQSETKBDMASK, &im) == -1) {
        perror("ioctl: EVQSETKBDMASK");
    }
}


void
evq_enable_pick_input()
{
    struct inputmask im;

    if (vsdev < 0)
	return;

    evq_input_imnull(&im);
    evq_setinputcodebit(&im, LOC_MOVE);
    evq_setinputcodebit(&im, MS_LEFT);
    evq_setinputcodebit(&im, MS_MIDDLE);
    evq_setinputcodebit(&im, MS_RIGHT);
#ifndef SYSV
    evq_setinputcodebit(&im, LOC_WINEXIT);
    evq_setinputcodebit(&im, LOC_WINENTER);
#endif
    im.im_flags = IM_NEGEVENT | IM_INTRANSIT;
    if (ioctl(vsdev, EVQSETPICKMASK, &im) == -1) {
        perror("ioctl: EVQSETPICKMASK");
    }
}

int
evq_setmousetranslation(ceiling, factor)
    register int ceiling;
    register int factor;
{
    Ev_scale_list scaling;
    register int rc;
    
    if (vsdev < 0)
	return -1;

    memset(&scaling, 0, sizeof(Ev_scale_list));
    scaling.scales[0].ceiling = ceiling;
    scaling.scales[0].factor = 1;
    scaling.scales[1].ceiling = WS_SCALE_MAX_CEILING;
    scaling.scales[1].factor = factor;
    if (rc = ioctl(vsdev, EVQSETSCALING, &scaling))
        perror("set mouse parameters");
    return rc;
}

/*ARGSUSED*/
void
evq_ReadEvents(devid, in_interrupt)
char devid;
int  in_interrupt;	/* Not used */
{
    SCREENINFO screen = WorkingScreen;
    struct inputevent *ip;
    int n, num_e;
    int i, j, k, last=0;

#ifdef DEBUG
    TraceEvent(PrintEventCodeIsOn, printf("evq_ReadEvents\n"));
#endif DEBUG

    num_e = xnews_wsq.wsq_last;
    n = evp->head;
    while (n != evp->tail && num_e < INPBUFSIZE) {
        ip = &evp->events[n];
#ifdef DEBUG
	TraceEvent (PrintEventCodeIsOn, PrintEventCode(ip, 1));
#endif DEBUG
        if (n == evp->size - 1)
       	    n = evp->head = 0;
        else
            n = ++evp->head;

	/* Attempt to sanity check events */
	if (ip->ie_code <= ASCII_FIRST ||
	    ip->ie_code > VLOC_LAST ||
	    ip->ie_flags < 0 ||
	    ip->ie_shiftmask < 0 ||
	    ip->ie_time.tv_sec <= 0 ||
	    ip->ie_time.tv_usec < 0 ||
	    ip->ie_time.tv_usec > 1000000 ) {
#ifdef DEBUG
	    printf ("evq_ReadEvents: warning, caught a bad event.\n");
#endif DEBUG
	    continue;
	}

        num_e++;

	/*
	 * Sort the event into our xnews workstation input queue.
	 * For optimization, we'll assume that the events coming
	 * in from a single stream are sorted.
	 */
	
	for (j = last; j < xnews_wsq.wsq_last; j++) {
	  
	  if (timercmp (&ip->ie_time,
			&xnews_wsq.wsq_events[j].wsqn_event.ie_time, <)) {
	    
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
    }

    if (xnews_wsq.wsq_last)
	xnews_input_outstanding = 1;
}

int
evq_ProcessEvent(se, screen, devid)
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
    struct mouseposition mp;
    int se_x, se_y;
    REF child;
    int id;
    TimeStamp servertime;

#ifdef DEBUG
    TraceEvent (PrintEventCodeIsOn, PrintEventCode(se, 0));
#endif DEBUG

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
#ifndef SYSV
    case LOC_WINENTER:
        /*
         * if eventq_last_* != last_ptr_* then there is a delta event in the q
         */
    	if (vsdev < 0)
	    return;

	if (ioctl(vsdev, EVQGETSCREEN, &id) == -1) {
            perror("ioctl: EVQGETSCREEN");
            return;
        }
  	for(child = cs_topchild(GlobalRoot->opaqueparent); !is_ref_zero(child);
                 child = cs_prev(child)) {
	    if (osprivate(cs_screeninfo(child))->fd == id)
	    	WorkingScreen = cs_screeninfo(child);
	}
        se_x = se->ie_locx +
            canvas_get_x((RCANVAS) entity_addr(cs_sceneroot(WorkingScreen)));
        se_y = se->ie_locy +
            canvas_get_y((RCANVAS) entity_addr(cs_sceneroot(WorkingScreen)));
        eventq_last_x = se_x - last_ptr_x + eventq_last_x;
        eventq_last_y = se_y - last_ptr_y + eventq_last_y;
        last_ptr_x = se_x;
        last_ptr_y = se_y;

        cs_movecursor(last_ptr_x, last_ptr_y);

        CheckCrossings(SunOSTimeToServerTime(&se->ie_time));

        /*
         * generate a motion event to simulate warping
         */
        se_x = 0;
        se_y = 0;
        class = motion;
        name = motion_keyword;
        goto make_event;
    case LOC_WINEXIT:
        goto done;
#endif /*SYSV*/
    }

    se_x = se->ie_locx +
                    canvas_get_x((RCANVAS) entity_addr(cs_sceneroot(WorkingScreen)));
    se_y = se->ie_locy +
                    canvas_get_y((RCANVAS) entity_addr(cs_sceneroot(WorkingScreen)));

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
         * If the mouse got constrained then tell the evq
         * driver about it.
         */
        if (sx != se_x || sy != se_y) {
    	    mp.msp_x = sx - cs_xrelpos(cs_sceneroot(WorkingScreen));
    	    mp.msp_y = sy - cs_yrelpos(cs_sceneroot(WorkingScreen));
            if (ioctl(vsdev, EVQSETMOUSE, &mp) == -1)
		perror("ioctl: EVQSETMOUSE");
	}
        se_x = sx; se_y = sy;
    }
#ifdef  OVERSCAN
    /* If in overscan mode, constrain cursor to shrunk view area */
    if (oscan_size) {
	extern RCANVAS GlobalRoot;
	short sx, sy;

	sx = se_x; sy = se_y;
	(void)osi_constraintocanvas(GlobalRoot->topchild, &sx, &sy);

	/*
         * If the mouse got constrained then tell the evq
         * driver about it.
         */
        if (sx != se_x || sy != se_y) {
	    mp.msp_x = sx - cs_xrelpos(cs_sceneroot(WorkingScreen));
            mp.msp_y = sy - cs_yrelpos(cs_sceneroot(WorkingScreen));
    	    if (vsdev < 0)
	    	return;
            if (ioctl(vsdev, EVQSETMOUSE, &mp) == -1)
		perror("ioctl: EVQSETMOUSE");
	}
	se_x = sx; se_y = sy;
    }
#endif  OVERSCAN

    if (class == motion
        && last_ptr_x == se_x && last_ptr_y == se_y)
        goto done;

    se_x -= last_ptr_x;
    se_y -= last_ptr_y;
    last_ptr_x += se_x;
    last_ptr_y += se_y;
    cs_movecursor(last_ptr_x, last_ptr_y);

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
	break;
    default:
	clear_object(&(b->corpus.event.action));
	break;
    }
    enqueueEvent(ev, FALSE);
done:
    return;
}


evq_restore_kbd()
{
    register    i;

    if (!WorkingScreen)
        return;
    if (!displayInfo.numScreens)
        return;
    if (!osi_setkeyboardtranslation(NORMAL_KEYBOARD))
	perror("osi_setkeyboardtranslation: restore_keyboard");

    raw_keyboard = 0;

    for (i=0; i< displayInfo.numScreens;i++) {
        SCREENINFO screen = displayInfo.screens[i];
	(void) Init_Device_Raster(screen->display, 0);
    }
    if (vsdev < 0)
	return;
    if (ioctl(vsdev, EVQDESTROY, 0) == -1) {
	perror("ioctl: EVQDESTROY");
    }	
    close(vsdev);
    vsdev = -1;
    osi_normalize_console();
}

evq_input_imnull(im)
	struct	inputmask *im;
{
	int	i;

	im->im_flags = 0;
	im->im_shifts = 0;
	for (i=0;i<IM_CODEARRAYSIZE;i++)
		im->im_inputcode[i] = 0;
	for (i=0;i<IM_SHIFTARRAYSIZE;i++)
		im->im_shiftcodes[i] = 0;
}

