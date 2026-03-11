#ident "@(#)osi_input.c	1.29 92/02/26 LIBSUNOSI SMI"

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
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/file.h>
#include <sys/un.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <netdb.h>
#include <sgtty.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/time.h>
#include <sys/resource.h>
#include <sys/signal.h>
#include <sys/wait.h>
#ifdef SYSV
#include <dirent.h>
#else
#include <sys/dir.h>
#endif
#include <values.h>
#include <ctype.h>
#include <sys/mman.h>			/* pick up _MAP_NEW to test for 4.0 */
#ifdef SYSV
#include <string.h>
#else
#include <strings.h>
#include <vfork.h>
#endif
#include <sys/filio.h>

#ifdef SYSV
#include <sys/fbio.h>
#include <sys/kbd.h>
#include <sys/kbio.h>
#else
#include <sun/fbio.h>
#include <sundev/kbd.h>
#include <sundev/kbio.h>
#endif

#ifdef DNETCONN
#include <X11/dni.h>
#endif

#include <npsiSun/sunosi.h>

/* REMINDRCM -- these should be defined in a .h somewhere */
#define KEYBOARD_CLICKFLAG              0x01
#define KEYBOARD_LEDSFLAG               0x02
#define KEYBOARD_ALLFLAGS               (KEYBOARD_CLICKFLAG | KEYBOARD_LEDSFLAG)

#define POINTER_ALLFLAGS                0


/* Needed to pick up the SCR_EXTERN_CURSORset macro */
#include <graphics/shapes.h>
#include <cscript/cscript.h>

#include <cscript/cs_cmapst.h>
 
#ifdef  OVERSCAN
#include <nucleus/overscan.h>
#endif  OVERSCAN

struct xnews_wsq  xnews_wsq;
int  xnews_input_outstanding;
int  raw_keyboard;	/* is translation desired? */
struct cms_map		saved_cmap[32];
struct colormapseg	saved_cms[32];
struct InputDevStruct  InputDevice[MAXINPUTDEVS];
int    InputDevCount = 0;

TimeStamp time_longTimeOut = { 100000000, 0 };

struct object	motion_keyword,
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

extern int errno;
extern int io_ready;
extern RCANVAS GlobalRoot;
extern DisplayInfo displayInfo;
short   in_event_handling;
char    svleds;


/*
 * Data and macros dealing with selectable files.
 */

#define SEL_READ	0		/* indicates fd selected for read */
#define SEL_WRITE	1		/* indicates fd selected for write */
#define SEL_EXCEPT	2		/* indicates fd selected for exception */

extern int  selectable_width;		/* Width of r/w selectables */
extern fd_set selectable_readfd_set;
extern fd_set selectable_writefd_set;
extern fd_set selectable_exceptfd_set;

extern TimeStamp ScreenSaverTime;	/* screen saver stuff */
extern void SaveScreens();
extern int screenIsSaved;
extern TimeStamp time_of_last_input;
#define ScreenSaverOff() SaveScreens(SCREEN_SAVER_FORCER, 0)

extern void osi_lockdevice();
extern int  input_for_screen();
extern void sun_close_kbd_fd();
extern char *getenv();


/*
 * The XNeWS "workstation" queue. This is the immoral equivalent
 * of the SunView workstation queue of vuid events.
 * Our workstation queue, like SunView's, is sorted by timestamp.
 *
 * REMINDJDN
 * The resorting of events from SunView is not current implemented.
 * This resorting should only be necessary if the SunView current
 * input lock gets broken for some reason. Usually, the server will
 * read only 1 event from SunView at a time and the events will be
 * properly serialized across the different window fds.
 *
 * 	vuid_mouse			vuid_keybd
 *		\			/
 *		 \		       /
 *		  \		      /
 *		SunView workstation queue
 *		  (sorted by timestamp)
 *		  /		      \
 *		 /		       \
 *		/			\
 * 	screen 0			screen 1
 *		\			/
 *		 \		       /
 *		  \		      /
 *		XNeWS workstation queue
 *		  (sorted by timestamp)
 *			   ||
 *			   ||
 *		XNeWS event distribution mechanism
 *
 */


extern TimeStamp *NextAlarm;

static struct timeval *
set_alarm(base, nowait)
    TimeStamp base;
    int nowait;
{
    static struct timeval next_time;
    register TimeStamp *dingding;
    TimeStamp wakeupTime, t;
    struct corpus *ev;


    if (nowait || io_ready) {
	next_time.tv_sec = next_time.tv_usec = 0;
	return &next_time;
    }

    /*
     * Check alarms
     */
    dingding = NextAlarm;
    if (dingding) {
	assert(dingding->fuzzycmp == 0);
	wakeupTime = (CompareTimeStamps(dingding, &base) == LATER) ?
	    SubTimeStamps(dingding, &base) : time_0;
	dingding = &wakeupTime;
    }

    /*
     * check event queue
     */
    ev = corpus_of(eventq);
    if (ev) {
	/*
	 * First check input queue lock.  Remember, the input queue lock
	 * will always win over an event time.  And the input queue timeout
	 * is only interesting if there is an event on the queue.
	 */
	if (input_queue_lock.count > 0) {
	    t = (CompareTimeStamps(&input_queue_lock.timer, &base) == LATER) ?
		SubTimeStamps(&input_queue_lock.timer, &base) : time_0;
	} else {
	    t = (CompareTimeStamps(&ev->corpus.event.time, &base) == LATER) ?
		SubTimeStamps(&ev->corpus.event.time, &base) : time_0;
	}

	/*
	 * Assign wakeupTime only if we didn't set wakeupTime above
	 * OR we did set it and t is smaller than wakeupTime.
	 */
	if (!dingding || CompareTimeStamps(&t, dingding) == EARLIER) {
	    wakeupTime = t;
	    dingding = &wakeupTime;
	}
    }

    /*
     * Check ScreenSaver
     */
    if (ScreenSaverTime.wsec) {
	if (!dingding ||
		   CompareTimeStamps(&ScreenSaverTime, dingding)==EARLIER) {
	    wakeupTime = ScreenSaverTime;
	    dingding = &wakeupTime;
	}
    }

    /*
     * Now, if we found a interesting waiting period, set the timeval;
     * otherwise, just wait a very long time.
     */
    next_time = (dingding) ? *((struct timeval *)dingding)
		: *((struct timeval *)&time_longTimeOut);

    assert(next_time.tv_usec >= 0);
    return &next_time;
}

void
WaitForInput(now, nowait)
    TimeStamp now;
    int nowait;
{
    register int i, n;
    register TimeStamp *nextalarm;
    fd_set tmp_read_set;
    fd_set tmp_write_set;
    fd_set tmp_except_set;
    struct timeval *wakeup;

    wakeup = set_alarm(now, nowait);
    io_ready = FALSE;

again:

    tmp_read_set = selectable_readfd_set;
    tmp_write_set = selectable_writefd_set;
    tmp_except_set = selectable_exceptfd_set;

    nextalarm = NextAlarm;
    if (nextalarm) 
        BlockHandler(&wakeup, &tmp_read_set);
    n = select(selectable_width,
		&tmp_read_set, &tmp_write_set, &tmp_except_set,
		wakeup);

    if (n < 0)
	switch (errno) {
	case EBADF:
	    osi_server_message(MESSAGE_WARNING,"WaitForInput: select: %m");
	    for (i = 0; i < selectable_width; i++) {
		int cloexec;

		if (FD_ISSET(i, &tmp_read_set)) {
		    if (fcntl(i, F_GETFD, &cloexec) < 0) {
			osi_server_message(MESSAGE_ERROR, "WaitForInput: bad read select %d", i);
			remove_selectable_filebit(i, &selectable_readfd_set);
		    }
		}

		if (FD_ISSET(i, &tmp_write_set)) {
		    if (fcntl(i, F_GETFD, &cloexec) < 0) {
			osi_server_message(MESSAGE_ERROR, "WaitForInput: bad write select %d", i);
			remove_selectable_filebit(i, &selectable_writefd_set);
		    }
		}

		if (FD_ISSET(i, &tmp_except_set)) {
		    if (fcntl(i, F_GETFD, &cloexec) < 0) {
			osi_server_message(MESSAGE_ERROR, "WaitForInput: bad except select %d", i);
			remove_selectable_filebit(i, &selectable_exceptfd_set);
		    }
		}
	    }
	    assert( /* Programming bug! */ FALSE);
	    goto again;
	    break;
	case EINTR:
	    /* harmless, caused by SIGIO */
	    break;
	case EFAULT:
	case EINVAL:
	default:
	    osi_server_message(MESSAGE_ERROR, "programming error: select: %m");
	    osi_server_shutdown(SHUTDOWN_ABORT,
				"Unexpected error returned from select()",
				"osi_input.c:WaitForInput()");
	    break;
	}

    /*
     * Give device specific code a chance to gain exclusive access rights to
     * the display.  0 SCREENE implies lock all displays.
     */

    osi_lockdevice((SCREENINFO) 0);

    if (nextalarm)
        WakeupHandler((unsigned long) n, &tmp_read_set);

    if (wakeup->tv_usec != 0 || wakeup->tv_sec != 0)
	UpdateCurrentTime();

    if (n <= 0)
	return;

    /*
     * Process each descriptor on which there is pending IO.
     */

    for (i = 0; i < selectable_width; i++) {
	if (FD_ISSET(i, &tmp_read_set)) {
	    n -= run_io_waiter(i, SEL_READ, &tmp_read_set);
	    if (--n <= 0)
		return;
	}
    }

    for (i = 0; i < selectable_width; i++) {
	if (FD_ISSET(i, &tmp_write_set)) {
	    n -= run_io_waiter(i, SEL_WRITE, &tmp_write_set);
	    if (--n <= 0)
		return;
	}
    }

    for (i = 0; i < selectable_width; i++) {
	if (FD_ISSET(i, &tmp_except_set)) {
	    n -= run_io_waiter(i, SEL_EXCEPT, &tmp_except_set);
	    if (--n <= 0)
		return;
	}
    }
    return;
}


static int
is_fd_a_device(fd)
  int fd;
{
  static int i;

    for (i=0; i< InputDevCount; i++) {
	if (fd == InputDevice[i].fd)
	    return TRUE;
    }
    return FALSE;
}


static int
run_io_waiter(fd, sel_type, tmpset)
    register int fd;
    register int sel_type;
    register fd_set *tmpset;
{
    register int ret = 0;

    SCREENINFO screen;
    static int is_fd_a_device();

    if (is_fd_a_device(fd)) {
	EventsHaveSelected(0);
    } else {
        switch (sel_type) {
        case SEL_READ:
            remove_selectable_filebit(fd, &selectable_readfd_set);
            notify_io_waiters(fd, TRUE);
            break;
        case SEL_WRITE:
            remove_selectable_filebit(fd, &selectable_writefd_set);
            notify_io_waiters(fd, FALSE);
            break;
        case SEL_EXCEPT:
            remove_selectable_filebit(fd, &selectable_exceptfd_set);
            notify_io_waiters(fd, TRUE);
            break;
        }
    }
    return (ret);
}


restore_keyboard()
{
  int i;
  extern int nodev;
#ifdef	NEWSPLATE
  extern int recorddev;
#endif	/* NEWSPLATE */
  extern void osi_blankfb();

    /* Close down all input devices */

#ifndef	NEWSPLATE
    if (nodev)
#else
    if (nodev || recorddev)
#endif	/* NEWSPLATE */
	return;

    /* 
     * prevent any input event processing if we are killing all of the
     * input devices.
     */
    in_event_handling = 1;

    /* jw - turn on video for all displays */
    for (i = 0; i < displayInfo.numScreens; i++)
    	osi_blankfb (displayInfo.screens[i]->fbname, 0);

    for (i = 0; i < InputDevCount; i++)
	(*InputDevice[i].TerminateInputDev)();
}


int
osi_setkeyboardtranslation(trans)
    int trans;
{
    register enum kbd_translation arg;
    register int    kbd_fd;
    int             current, desired, ret = 1;
    int	keybd;

    arg = trans ? NORMAL_KEYBOARD : UNENCODED_KEYBOARD;

    if ((kbd_fd = sun_open_kbd_fd()) < 0)
	return 0;
    if (ioctl(kbd_fd, KIOCGTRANS, (caddr_t) &current) == -1) {
   	osi_server_message(MESSAGE_ERROR,"osi_setkeyboardtranslation(): ioctl(KIOCGTRANS): %m");
	ret = 0;
	goto Return;
    }
    desired = (arg == NORMAL_KEYBOARD) ? TR_EVENT : TR_UNTRANS_EVENT;
    osi_set_raw_keyboard(desired == TR_UNTRANS_EVENT);
    if (current == desired)
	goto Return;

    if ((keybd = findfirstenvironment(keyboard_type)) >= 0) {
	char xnewsleds;

        xnewsleds = 0x0f & currentenvironment[keybd].env.keybd.leds;

	/*
	 * If we are going from SunView keyboard translation
	 * to xnews then save the SunView keyboard LEDS.
	 * Restore the xnews LED state from the keyboard environment
 	 * object.
	 *
	 * If we are going the other direction then just restore
	 * the SunView LED state.
	 *
	 * Don't get upset if the ioctl() calls return ENOTTY.
	 * It just means that we're being naughty and trying to
	 * do a SunOS 4.1 ioctl() on 4.0.
	 */
	if (desired == TR_UNTRANS_EVENT) {
	    if (ioctl(kbd_fd, KIOCGLED, (caddr_t) &svleds) < 0) {
	        if (errno != ENOTTY)
		    osi_server_message(MESSAGE_ERROR,"osi_setkeyboardtranslation(): ioctl(KIOCGLED): %m");
	    }
            if (ioctl(kbd_fd, KIOCSLED, (caddr_t) &xnewsleds) < 0) {
                if (errno != ENOTTY)
		    osi_server_message(MESSAGE_ERROR,"osi_setkeyboardtranslation(): ioctl(KIOCSLED): %m");
            }
	} else if (desired == TR_EVENT) {
            if (ioctl(kbd_fd, KIOCSLED, (caddr_t) &svleds) < 0) {
                if (errno != ENOTTY)
		    osi_server_message(MESSAGE_ERROR,"osi_setkeyboardtranslation(): ioctl(KIOCSLED): %m");
            }
	}
    }

    /* Change the kbd translation mode */
    if (ioctl(kbd_fd, KIOCTRANS, (caddr_t) &desired) == -1) {
        osi_server_message(MESSAGE_ERROR,"osi_setkeyboardtranslation(): ioctl(KIOCTRANS): %m");
	ret = 0;
	goto Return;
    }

Return:
    (*enable_kbd_input)();
    sun_close_kbd_fd(kbd_fd);
    return ret;
}


osi_set_raw_keyboard(val)
int val;
{
    raw_keyboard = val;

    if (raw_keyboard) {
        xnews_wsq.wsq_kbdtrans = 0;
    } else {
        xnews_wsq.wsq_kbdtrans = 1;
    }
}


int
osi_getkeyboardtranslation()
{
    register int kbd_fd;
    int         result = 0;

#ifdef KIOCGTRANS
    if ((kbd_fd = sun_open_kbd_fd()) < 0) {
	return -1;
    }
    if (ioctl(kbd_fd, KIOCGTRANS, (caddr_t) &result)) {
        sun_close_kbd_fd(kbd_fd);
        return -1;
    }
    switch (result) {
      case TR_NONE:
      case TR_UNTRANS_EVENT:
	result = FALSE;
	break;
      case TR_ASCII:
      case TR_EVENT:
	result = TRUE;
	break;
    }
#else
    result = FALSE;
#endif
    sun_close_kbd_fd(kbd_fd);
    return result;
}


int
osi_keyboardtype()
{
    int kbd_fd;
    int kbd_type;

#ifdef KIOCTYPE
    if ((kbd_fd = sun_open_kbd_fd()) < 0)
	return -1;

    if (ioctl(kbd_fd, KIOCTYPE, (caddr_t) &kbd_type) < 0) {
	osi_server_message(MESSAGE_WARNING,
			   "keyboardtype: ioctl KIOCTYPE failed\n");
        kbd_type = -1;
    }

    sun_close_kbd_fd(kbd_fd);
#else
    kbd_type = 0;
#endif

    return(kbd_type);
}

int
osi_keyboardlayout()
{
    int kbd_fd;
    int kbd_type;
    int	kbd_layout;
    int retries;

#ifdef KIOCLAYOUT
    if ((kbd_fd = sun_open_kbd_fd()) < 0)
	return -1;

    /* 
     * if keyboard type < 4, return layout = 0 (United States)
     * since KIOCLAYOUT not supported on types < 4.
     */
    if (ioctl(kbd_fd, KIOCTYPE, (caddr_t) &kbd_type) < 0) {
	osi_server_message(MESSAGE_WARNING,
			   "keyboardlayout: ioctl KIOCTYPE failed\n");
	kbd_layout = -1;
    } else if (kbd_type < 4) {
	kbd_layout = 0; 
    } else if (ioctl(kbd_fd, KIOCLAYOUT, (caddr_t) &kbd_layout) < 0) {
	/*
	 * KIOCLAYOUT fails intermittently -- work around
	 */
	for (retries=0; retries < 3; retries++) {
	    sleep(1);
	    if (ioctl(kbd_fd, KIOCLAYOUT, (caddr_t) &kbd_layout) >= 0)
		break;
	}
	if (retries >= 3) {
	    osi_server_message(MESSAGE_WARNING,
			   "keyboardlayout: ioctl KIOCLAYOUT failed\n");
	   kbd_layout = -1;
	}
    }

    sun_close_kbd_fd(kbd_fd);

#else
    kbd_layout = 0;
#endif

    return(kbd_layout);
}


#ifdef DEBUG

int PrintEventCodeIsOn = 0;

/*
 * Multi-level debugging output for input events:
 *
 * PrintEventCodeIsOn ==
 *	0x01 -> Event 
 *	0x02 -> location
 *	0x04 -> Time
 *	0x08 -> Interrupt
 */
PrintEventCodeFunc(se, normal)
struct inputevent *se;
int normal;
{
    if (!PrintEventCodeIsOn)
	return;
	
    if (PrintEventCodeIsOn & 0x08)
	Printf("Interrupt=%d, ", normal);

    if (PrintEventCodeIsOn & 0x04)
	Printf("Time=(%d,%d), ", se->ie_time.tv_sec, se->ie_time.tv_usec);

    if (PrintEventCodeIsOn & 0x02)
	Printf("Loc=(%d,%d), ", se->ie_locx, se->ie_locy);

    if (PrintEventCodeIsOn & 0x01) {
	Printf("Event=");
	switch (se->ie_code) {
	    case LOC_MOVE:
		Printf("LOC_MOVE");
		break;
	    case MS_LEFT:
		Printf("MS_LEFT (%s)", (se->ie_flags & IE_NEGEVENT) ?
				"up" : "down");
		break;
	    case MS_MIDDLE:
		Printf("MS_MIDDLE (%s)", (se->ie_flags & IE_NEGEVENT) ?
				"up" : "down");
		break;
	    case MS_RIGHT:
		Printf("MS_RIGHT (%s)", (se->ie_flags & IE_NEGEVENT) ?
				"up" : "down");
		break;
	    default:
		if (se->ie_code <= META_LAST)
		    Printf("KEY = %d (%s)", se->ie_code,
		      (se->ie_flags & IE_NEGEVENT) ? "up" : "down");
		else
		    Printf("DEFAULT");
		break;
	    case LOC_WINENTER:
		Printf("LOC_WINENTER");
		break;
	    case LOC_WINEXIT:
		Printf("LOC_WINEXIT");
		break;
	    case KBD_REQUEST:
		Printf("KBD_REQUEST");
		break;
	    case KBD_USE:
		Printf("KBD_USE");
		break;
	    case KBD_DONE:
		Printf("KBD_DONE");
		break;
	    case 0:
		Printf("NULL");
		break;
	}
    }
    Printf("\n");
}
#endif DEBUG


/*
 * See if there is any device input pending on any of the screens
 */
int
input_for_screen()
{
    int i, j;
    SCREENINFO *screens;

    screens = displayInfo.screens;
    for (i = 0; i < displayInfo.numScreens; i++) {
	for (j = 0; j < InputDevCount; j++)
	    if ((*InputDevice[j].InputPending)(screens[i]))
	    	return TRUE;
    }
    return FALSE;
}


int
this_server_has_kbd_focus()
{
    int i;
    SCREENINFO *screens;

    screens = displayInfo.screens;
    for (i = 0; i < displayInfo.numScreens; i++) {
	if (osprivate(screens[i])->sun_kbd_focus)
	    return TRUE;
    }
    return FALSE;
}


EventsHaveSelected(in_interrupt)
int in_interrupt;
{
    register struct xnews_wsq_node *ep;
    static int start_pt;
    int buffer_full;
    int i,j, last;

    assert(in_interrupt == 1|| in_interrupt == 0);
    in_event_handling = 1;
    buffer_full = xnews_wsq.wsq_last == INPBUFSIZE;

    if (!GlobalRoot || (in_interrupt && buffer_full)) {
	in_event_handling = 0;
	return;
    }

    /*
     * If we are in interrupt mode then we already know that
     * input_for_screen() returned true in the SIGIO handler.
     */
    if (!buffer_full && (in_interrupt || input_for_screen())) {
	for (j=0; j<InputDevCount; j++)
	    (*InputDevice[j].ReadInputDev)(j, in_interrupt);
    }
  
    if (!in_interrupt && xnews_wsq.wsq_last > 0) {
	/*
	 * Walk through our xnews workstation input queue and
	 * process the events.
	 */
	last = xnews_wsq.wsq_last;
	for (i=0; i < last; i++) {
	    ep = &xnews_wsq.wsq_events[i];

	    /* call the ProcessInput routine for each device event */
	    (*InputDevice[ep->devid].ProcessInput)
	      (&ep->wsqn_event, ep->wsqn_screen, ep->devid);
	}

	/*
	 * Reset the input queue to empty.
	 */
	xnews_wsq.wsq_last = 0;

	xnews_input_outstanding = 0;

	/*
	 * Check the screen blanker
	 */
	if (screenIsSaved == SCREEN_SAVER_ON) {
	    ScreenSaverOff();
	}
	time_of_last_input = currentTime;
    }

    in_event_handling = 0;
}



/*
 * set the device config
 */

void
osi_devicecontrol(dev, mask)
    int dev;
    int mask;
{
    int kbd;
    int click;
    int factor;
    char leds;

    if (currentenvironment[dev].type == keyboard_type) {

        int kbd = sun_open_kbd_fd();

        /*
         * we can't do much here as the Sun keyboard has very few features
         */

	if (mask & KEYBOARD_CLICKFLAG) {
            if (currentenvironment[dev].env.keybd.click)
                click = KBD_CMD_CLICK;
            else
                click = KBD_CMD_NOCLICK;

            if (ioctl(kbd, KIOCCMD, (caddr_t) &click) < 0)
		osi_server_message(MESSAGE_ERROR,"ioctl(KIOCCMD): %m");
	}

	if (mask & KEYBOARD_LEDSFLAG) {
            /*
             * 4.1 kernel supports only 4 leds so mask out any others for now
             */

            leds = currentenvironment[dev].env.keybd.leds & 0x0f;

            if (ioctl(kbd, KIOCSLED, (caddr_t) &leds) < 0) {
                if (errno != EINTR) { /* don't care if EINTR */
                    /*
                     * Don't complain if this is a 4.0 kernel
                     */
                    if (errno != ENOTTY)
			osi_server_message(MESSAGE_ERROR,"ioctl(KIOCSLED): %m");
                }
            }
        }

        sun_close_kbd_fd(kbd);
    } else if (currentenvironment[dev].type == pointer_type) {

	/* the sunwindows driver (evq as well) only supports 
	 * integer factors. so coerce factor to 1 if we end 
	 * up with a factor < 1. otherwise we will have 
	 * no mouse motion at all
	 */
        factor = currentenvironment[dev].env.ptr.accelNum
		    / currentenvironment[dev].env.ptr.accelDenom;
	if (factor < 1)
	    factor = 1;
        osi_setmousetranslation(currentenvironment[dev].env.ptr.threshold, factor);
    }
}



/* jw - Someday , we'll split all of the devices into their own input
 *	streams, unlike the unbrella style of sunwindowdev & evq.
 *	At this time, we'll keep the fd for the core keyboard and ms.
 *	We can then remove and don't call or stub sun_close_kbd_fd().
 *	Change sun_open_kbd_fd() to something like:
 *
 *	if(device[DEVKBD]->fd > 0) {
 *	    kb = getenv("KEYBOARD");
 *	    device[DEVKBD]->devname = kb ? kb : DEFAULTKBDDEV;
 *	    if ((device[DEVKBD]->fd = open(keyboard_name, O_RDWR, 0)) == -1)
 *		osi_server_message(MESSAGE_ERROR, "open: kbd");
 *	}
 *	return (device[DEVKBD]->fd);
 */

/*
 * get the LED mask given the LED name
 */
int
osi_getledmask(ledname)
    char *ledname;
{
    if (strcmp(ledname, "Caps_Lock") == 0)
        return(LED_CAPS_LOCK);
    else if (strcmp(ledname, "Multi_key") == 0)
        return(LED_COMPOSE);
    else if (strcmp(ledname, "Num_Lock") == 0)
        return(LED_NUM_LOCK);
    else if (strcmp(ledname, "Scroll_Lock") == 0)
        return(LED_SCROLL_LOCK);
    else
        return(0);
}
 

int
sun_open_kbd_fd()
{
    int kbd_fd;
    char *kb;
    char *keyboard_name;

    kb = getenv("KEYBOARD");
    keyboard_name = kb ? kb : DEFAULTKBDDEV;
    if ((kbd_fd = open(keyboard_name, O_RDWR, 0)) == -1)
	osi_server_message(MESSAGE_ERROR, "open: kbd");
    return(kbd_fd);
}


void
sun_close_kbd_fd(fd)
    int fd;
{
    close(fd);
}


/*
 * jw - remove this routine and it's reference in sched.c when we
 * obsolete SV binary compatibility.
 */
int
osi_statcoredevices(time, now)
TimeStamp *time, *now;
{
  struct stat statbuf;
  SCREENINFO *screens;
  int i;

    /* if server has mouse focus, don't bother checking core devices */
    screens = displayInfo.screens;
    for (i = 0; i < displayInfo.numScreens; i++) {
	if (osprivate(screens[i])->sun_ms_focus)
	    return (1);
    }

    if (stat("/dev/mouse", &statbuf) == 0)
	if ((statbuf.st_atime + time->wsec) > now->wsec) {
	    return (0);
	}
    if (stat("/dev/kbd", &statbuf) == 0)
	if ((statbuf.st_atime + time->wsec) > now->wsec) {
	    return (0);
	}

    return (1);
}


int
osi_setmousetranslation(ceiling, factor)
  register int ceiling;
  register int factor;
{
    return ((*setmstranslation)(ceiling, factor));
}


void
osi_startkeyboardandmouse()
{
    (*startkbdandms)();
}

