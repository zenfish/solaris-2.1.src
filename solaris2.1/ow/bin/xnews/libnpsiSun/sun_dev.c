#ident "@(#)sun_dev.c	24.6 90/11/12 LIBSUNEVQ SMI"
/* @(#)SunOSI.c    24.17 */

/*
 *	Sun device interface routines
 */

/*

Copyright 1985, 1986, 1987 by the Massachusetts Institute of Technology

Permission to use, copy, modify, and distribute this
software and its documentation for any purpose and without
fee is hereby granted, provided that the above copyright
notice appear in all copies and that both that copyright
notice and this permission notice appear in supporting
documentation, and that the name of M.I.T. not be used in
advertising or publicity pertaining to distribution of the
software without specific, written prior permission.
M.I.T. makes no representations about the suitability of
this software for any purpose.  It is provided "as is"
without express or implied warranty.

*/

#include <server/server.h>
#include <portable/portable.h>

#if defined(EVQ) || defined(NEWS_ONLY)

#include <sys/types.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/time.h>
#include <sys/signal.h>
#include <sys/mman.h>	/* pick up _MAP_NEW to test for 4.0 */
#include <sys/ttold.h>
#if defined(SYSVR4) && defined(sun)
#include <sys/fbio.h>
#include <sys/kbd.h>
#include <sys/kbio.h>
#else
#include <sun/fbio.h>
#include <sundev/kbd.h>
#include <sundev/kbio.h>
#endif

#ifdef SYSVR4
#include <sys/unistd.h>
#endif

/* these should be moved after all the system header files
 * There is currently a conflict with input.h declaring
 * event_action as an enumerated type, and sunwindow/win_input.h
 * defining event_action as a macro. Therefore, input.h must
 * be included first.  someday.....
 */
#include <NeWS/PostScript.h>
#include <NeWS/input.h>
#include <NeWS/environ.h>
#include "sungeneric.h"

#ifdef  OVERSCAN
#include <nucleus/overscan.h>
#endif  OVERSCAN

#include <nucleus/time.h>
/*
 * These should really live in /usr/include/evq, or something
 */
#if defined(SYSVR4) && defined(sun)
#include <sys/evq_data.h>
#include <sys/evq_ioctl.h>
#include <sys/evq_input.h>
#else
#include "evq_data.h"
#include "evq_ioctl.h"
#include "evq_input.h"
#endif

#define DEFAULTKBDDEV   "/dev/kbd"
#define DEFAULTMSDEV    "/dev/mouse"
#define DEFAULTEVQDEV	"/dev/evq"

/* KIOCLAYOUT is only defined on 4.1 systems. 
 * This allows us to build on 4.0.x
 */
#ifndef KIOCLAYOUT
#ifdef SYSV
#define KIOCLAYOUT      _IOR('k', 20, int)
#define KIOCSLED        _IOW('k', 14, char)
#define KIOCGLED        _IOW('k', 15, char)
#else
#define KIOCLAYOUT      _IOR(k, 20, int)
#define KIOCSLED        _IOW(k, 14, char)
#define KIOCGLED        _IOW(k, 15, char)
#endif
#define LED_NUM_LOCK    0x01
#define LED_COMPOSE     0x02
#define LED_SCROLL_LOCK 0x04
#define LED_CAPS_LOCK   0x08
#endif
 
extern          add_selectable_filebit();
extern char 	*getenv();
extern char 	*strncpy();
extern TimeStamp GetCurrentTime();
extern void     sun_sigio();
extern void	make_async();
extern void	cs_movecursor();
extern void 	cs_enablecursor();
extern void     set_timeout_alarm();
extern void    	osi_unlockdevice();
extern void    	osi_lockdevice();
extern void 	cs_cmap_resolve_contents();

struct timeval  tv_diff();
void 		osi_constraintocanvas();
void 		osi_setcursorposition();
void		osi_lw_setcursorposition();
#ifdef NOTYET
int      	input_for_screen();
static void     update_cursor();
#endif
static void	sun_enable_kbd_input();
static void	sun_enable_pick_input();
static int	sun_open_kbd_fd();
static void	sun_close_kbd_fd();
static void	osi_update_shapes_cmap();
#ifdef SYSVR4 
#ifdef _MAP_NEW 
void     (*sig_IO_cache) (); 
#else  _MAP_NEW
int      (*sig_IO_cache) (); 
#endif _MAP_NEW 
#else 
#ifdef _MAP_NEW
static void     (*sig_IO_cache) (); 
#else  _MAP_NEW
static int      (*sig_IO_cache) (); 
#endif _MAP_NEW
#endif /*SYSVR4*/

extern RCANVAS GlobalRoot;
SCREENINFO WorkingScreen;
extern DisplayInfo displayInfo;

REF	  	ConstrainCanvas;	/* canvas to clamp cursor in */

extern short 	eventq_last_x, eventq_last_y;

extern fd_set selectable_readfd_set;    /* Readable & selectable descriptors */

short    	in_event_handling;
int		xnews_input_outstanding;
int      	interrupt_driven_cursor = 1;

static CMAP	saved_cmap[32];
static short    last_ptr_x, last_ptr_y;
TimeStamp	lastDeliveredEventTime;
TimeStamp	kbd_ioctl_time;		/* When last did KIOCTRANS */
TimeStamp	kbd_ioctl_delay;	/* Time to allow between KIOCTRANS */
static char     svleds;
static int      xnews_should_move_cursor;

static enum 	kbd_translation {
    UNENCODED_KEYBOARD, NORMAL_KEYBOARD
};

Evq_shared_eventqueue *evp;		/* the shared event queue */

/* initialized in startkeyboardandmouse, used elsewhere */
static char 	*keyboard_name = "";
static char 	*mouse_name = "";
static char 	*evqdev = "";

int 		kbdev,
		msdev,
		vsdev;

int	        raw_keyboard;		/* is translation desired? */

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
		down_keyword;

int trans_debug = 0;
#define dprintf if (trans_debug) fprintf


sun_add_screen(screen)
SCREENINFO screen;
{
    struct screen     evqscreen;
    struct usrdesktop udtop;
    struct  fbtype    fbtype;
    int		      ldisc;

    if ((osprivate(screen)->fd = open(screen->fbname, O_RDWR, 0)) < 0)
	goto NoWin;
#ifndef SYSVR4
    evqscreen.scrfd = osprivate(screen)->fd;
    if (screen->scrLeft == 0 && screen->scrTop == 0 &&
        screen->scrWidth == 0 && screen->scrHeight == 0) {
 	if (ioctl(evqscreen.scrfd, FBIOGTYPE, (caddr_t)&fbtype)) {
	    perror("ioctl: FBIOGTYPE");
	    return(0);
	}	
	screen->scrWidth = fbtype.fb_width;
  	screen->scrHeight = fbtype.fb_height;
    }
#endif /*SYSVR4*/
    rect_construct(&evqscreen.scr_rect, screen->scrLeft, screen->scrTop,
		   screen->scrWidth, screen->scrHeight); 
    udtop.udt_scr = evqscreen;
    if (screen->myNum == 0)
    	cs_movecursor(screen->scrWidth/2, screen->scrHeight/2);

    /*
     * Save cmap info
     */
    saved_cmap[screen->myNum] = Get_Raster(screen->display, RAS_CMAP);

    /* If the shared event queue is already open, this is a neighbor screen,
     * so just add a new screen to the workstation.
     */
#ifndef SYSVR4
    if (vsdev != -1) {
	if (ioctl(vsdev, EVQADDSCREEN, &udtop) == -1) {
	    perror("ioctl: EVQADDSCREEN");
	    return(0);
    	}
	set_neighbors();
	return(1);
    }
#endif
    WorkingScreen = screen;

    /* Open the mouse device. */
    if (msdev <= 0) {
	char *ms = getenv("MOUSE");
	mouse_name = ms ? ms : DEFAULTMSDEV;

#ifdef SYSVR4
    	(void)strncpy(udtop.udt_scr.scr_msname, mouse_name, SCR_NAMESIZE);
	if ((msdev = open(mouse_name, O_RDONLY, 0)) < 0) {
                perror("open: msdev");
		return(0);
        }
#else
    	(void)strncpy(udtop.udt_ms.name, mouse_name, SCR_NAMESIZE);
	if ((msdev = open(udtop.udt_ms.name, O_RDONLY, 0)) < 0) {
                perror("open: msdev");
		return(0);
        }
#endif
#ifndef SYSVR4
	ldisc = MOUSELDISC;
	if (ioctl(msdev, TIOCSETD, (caddr_t)&ldisc) < 0) {
                perror("ioctl: msdev TIOCSETD");
		return(0);
        }
#endif
    }
#ifdef SYSVR4
    udtop.udt_msfd = msdev;
#else
    udtop.udt_ms.id = msdev;
#endif

    /* Open the keyboard device. */
    if (kbdev <= 0)  {
	char *kb = getenv("KEYBOARD");
	keyboard_name = kb ? kb : DEFAULTKBDDEV;
	
#ifdef SYSVR4
	(void)strncpy(udtop.udt_scr.scr_kbdname, keyboard_name, SCR_NAMESIZE);
	if ((kbdev = open(keyboard_name, O_RDONLY, 0)) < 0) {
                perror("open: kbdev");
		return(0);
        }
#else
	(void)strncpy(udtop.udt_kbd.name, keyboard_name, SCR_NAMESIZE);
	if ((kbdev = open(udtop.udt_kbd.name, O_RDONLY, 0)) < 0) {
                perror("open: kbdev");
		return(0);
        }
#endif
#ifndef SYSVR4
	ldisc = KBDLDISC; 
        if (ioctl(kbdev, TIOCSETD, (caddr_t)&ldisc) < 0) {
                perror("fcntl: kbdev TIOCSETD");
		return(0);
        }
#endif
    }
#ifdef SYSVR4
    udtop.udt_kbdfd = kbdev;
#else
    udtop.udt_kbd.id = kbdev;
#endif

    /* Open the shared event queue. */
    if (vsdev <= 0) {
	char *evq = getenv("EVQDEV");
	evqdev = evq ? evq : DEFAULTEVQDEV;

	if ((vsdev = open(evqdev, O_RDWR, 0)) < 0) {
	    perror("open: vsdev");
	    return(0);
	}
    }

    if (ioctl(vsdev, EVQSETQUEUE, &udtop) == -1) {
        perror("ioctl: EVQSETQUEUE");
	return(0);
    }

    /* Map in the shared event queue. */
#ifdef SYSVR4
    if ((evp = (Evq_shared_eventqueue *)mmap((caddr_t)0, sysconf(_SC_PAGESIZE), PROT_READ|PROT_WRITE,
#else
    if ((evp = (Evq_shared_eventqueue *)mmap((caddr_t)0, getpagesize(), PROT_READ|PROT_WRITE,
#endif
	MAP_SHARED, vsdev, (off_t)0)) == (Evq_shared_eventqueue *)-1) {
	perror("mmap: evq");
        return(0);
    }
	
    close(kbdev);
    close(msdev);
    
    add_selectable_filebit(vsdev, &selectable_readfd_set);
    if (vsdev >= maximum_fd)
        maximum_fd = vsdev + 1;

    make_async(vsdev);
    if (fcntl(vsdev, F_SETFD, 1) < 0) {
	perror("fcntl: vsdev");
        return(0);
    }

    /* Set kbd mask */
    sun_enable_kbd_input();

    /* Set pick mask */ 
    sun_enable_pick_input();

    set_neighbors();

    return(1);

NoWin:
    (void) fprintf(stderr, "Couldn't get root window\n");
    exit(1);
}

void
osi_startkeyboardandmouse()
{
    int kbd_fd;

    sig_IO_cache = signal(SIGIO, sun_sigio);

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

	value = find_object_in_dictionary(new_name_from_str("devicedict"), system_dictionary);
	devdict = dict_of(*value);
	set_boolean_object(&false, FALSE);
	define_object_in_dictionary(new_name_from_str("SunView?"), false, devdict, (ENTITY *)0);
    }
   
    return;
}

/* Prime the input pump ... */

void
osi_setinitiallocation(x, y)
    short x, y;
{
    static int calledbefore = 0;

    if (! calledbefore) {
        last_ptr_x = eventq_last_x = x;
        last_ptr_y = eventq_last_y = y;
        calledbefore = 1;
    }
}


/*
** Load new colormap values into the interface beneath server colormaps,
** namely, the Colormap Translation object and Sunwindows (if appropriate).
*/

void
osi_update_colors (cmap)
COLORMAP        cmap;

{
    SCREENINFO  	pScreen = cmap->pScreen;
    unsigned char       red[MAX_CMAP_SIZE];
    unsigned char       green[MAX_CMAP_SIZE];
    unsigned char       blue[MAX_CMAP_SIZE];
    unsigned char       allocated[3*MAX_CMAP_SIZE];


    /* extract allocated pixels from colormap */
    cs_cmap_resolve_contents(pScreen, cmap, red, green, blue, allocated);

    /*
    ** Inform Shapes of the new colormap values.  Shapes will take care
    ** of the details of how to get this values into the hardware:
    ** MHC, Colormap Grabber, indexed cursor update, Sunview Binary
    ** Compatibility, etc.
    **
    ** Shapes will load these colormap values into the hardware if
    ** the CT is currently installed.
    */
    Load_Ct(cs_cmap_ct(cmap), red, green, blue, allocated);

}


void
osi_get_seg_info (screen, installed, dev_name, seg_name, seg_size)
SCREENINFO screen;
int     installed;
char    *dev_name;
char    *seg_name;
int     *seg_size;

{
        *dev_name = '\0';
        *seg_name = '\0';
        *seg_size = 0;
}


int
osi_setkeyboardtranslation(trans)
    int trans;
{
    register enum kbd_translation arg;
    register int    kbd_fd;
    int             current, desired, ret = 1;
    int keybd;
    TimeStamp tdiff, now;

    arg = trans ? NORMAL_KEYBOARD : UNENCODED_KEYBOARD;

    if ((kbd_fd = sun_open_kbd_fd()) < 0)
        return 0;
    if (ioctl(kbd_fd, KIOCGTRANS, (caddr_t) &current) == -1) {
        perror("KIOCGTRANS");
        ret = 0;
        goto Return;
    }
    desired = (arg == NORMAL_KEYBOARD) ? TR_EVENT : TR_UNTRANS_EVENT;
    if (current == desired)
        goto Return;

    /*
     * REMIND: What follows is a hack to prevent a kernel serial line
     * driver bug, which breaks to the prom monitor or crashes the kernel
     * if doing KIOCTRANS too often, from biting.
     */
dprintf(stderr, "Really Translate %d -> %d\n", current, desired);
    while (1) {
        now = GetCurrentTime();
	tdiff = SubTimeStamps(&now, &kbd_ioctl_time);
	if (CompareTimeStamps(&tdiff, &kbd_ioctl_delay) == EARLIER) {
            struct timeval wait;

            /*
             * Lock device activity is to avoid "Window display lock
             * broken because process xxx blocked" messages.
             */
            osi_unlockdevice((SCREENE)0);
            /* Wait 1/4 second */
            wait.tv_sec = 0;
            wait.tv_usec = 250000;
            (void) select(0, (fd_set *)0, (fd_set *)0, (fd_set *)0, &wait);
            osi_lockdevice((SCREENE)0);
        } else {
            kbd_ioctl_time = now;
            break;
        }
    }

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
                    perror("XNeWS: osi_setkeyboardtranslation: KIOCGLED");
            }
            if (ioctl(kbd_fd, KIOCSLED, (caddr_t) &xnewsleds) < 0) {
                if (errno != ENOTTY)
                    perror("XNeWS: osi_setkeyboardtranslation: KIOCSLED");
            }
        } else if (desired == TR_EVENT) {
            if (ioctl(kbd_fd, KIOCSLED, (caddr_t) &svleds) < 0) {
                if (errno != ENOTTY)
                    perror("XNeWS: osi_setkeyboardtranslation: KIOCSLED");
            }
        }
    }

    /* Change the kbd translation mode */
    if (ioctl(kbd_fd, KIOCTRANS, (caddr_t) &desired) == -1) {
        perror("KIOCTRANS");
        ret = 0;
        goto Return;
    }

Return:
    sun_enable_kbd_input();
    sun_close_kbd_fd(kbd_fd);
    return ret;
}


void
osi_set_raw_keyboard(val)
int val;
{
#ifdef notdef
    raw_keyboard = val;

    if (raw_keyboard) {
        xnews_wsq.wsq_kbdtrans = 0;
    } else {
        xnews_wsq.wsq_kbdtrans = 1;
    }
#endif notdef
}


static void
sun_enable_kbd_input()
{
    struct inputmask im;

    input_imnull(&im);
    im.im_flags |= IM_NEGASCII | IM_NEGMETA;
    if (ioctl(vsdev, EVQSETKBDMASK, &im) == -1) {
        perror("ioctl: EVQSETKBDMASK");
    }
}

static void
sun_enable_pick_input()
{
    struct inputmask im;

    input_imnull(&im);
    evq_setinputcodebit(&im, LOC_MOVE);
    evq_setinputcodebit(&im, MS_LEFT);
    evq_setinputcodebit(&im, MS_MIDDLE);
    evq_setinputcodebit(&im, MS_RIGHT);
#ifndef SYSVR4
    evq_setinputcodebit(&im, LOC_WINEXIT);
    evq_setinputcodebit(&im, LOC_WINENTER);
#endif
    im.im_flags = IM_NEGEVENT | IM_INTRANSIT;
    if (ioctl(vsdev, EVQSETPICKMASK, &im) == -1) {
        perror("ioctl: EVQSETPICKMASK");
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
    register int kbd_fd;
    int         result;
    int         layout = 0;

#ifdef KIOCTYPE
    if ((kbd_fd = sun_open_kbd_fd()) < 0) {
        return -1;
    }
    if (ioctl(kbd_fd, KIOCTYPE, (caddr_t) &result)) {
        sun_close_kbd_fd(kbd_fd);
        return -1;
    }

    sun_close_kbd_fd(kbd_fd);
#else
    result = 0;
#endif

    return result;
}


int
osi_setmousetranslation(ceiling, factor)
    register int ceiling;
    register int factor;
{
    Ev_scale_list scaling;
    register int rc;

    memset(&scaling, 0, sizeof(Ev_scale_list));
    scaling.scales[0].ceiling = ceiling;
    scaling.scales[0].factor = 1;
    scaling.scales[1].ceiling = WS_SCALE_MAX_CEILING;
    scaling.scales[1].factor = factor;
    if (rc = ioctl(vsdev, EVQSETSCALING, &scaling))
        perror("set mouse parameters");
    return rc;
}

/*
 * set the cursor location, but don't emit any motion events.
 */
void
osi_lw_setcursorposition(x, y)
    int     x, y;               /* integer framebuffer coordinates */
{
    cs_movecursor((short) x, (short) y);
    CheckCrossings(lastEventTime);
}


void
osi_setcursorposition(scr, x, y)
    SCREENINFO scr;
    int     x, y;		/* integer framebuffer coordinates */
{
    REF ev;
    REF tmp_cv;
    struct corpus *b;
    struct mouseposition mp;
    TimeStamp t;

    if (!is_ref_zero(ConstrainCanvas)) {
        short sx, sy;
        sx = x; sy = y;
        (void)osi_constraintocanvas(ConstrainCanvas, &sx, &sy);
        x = sx; y = sy;
    }

#ifdef  OVERSCAN
    /* If in overscan mode, constrain cursor to shrunk view area */
    if (oscan_size)
      {
          extern RCANVAS        GlobalRoot;
          short sx, sy;

          sx = x; sy = y;
          (void)osi_constraintocanvas(GlobalRoot->topchild, &sx, &sy);
          x = sx; y = sy;
      }
#endif  OVERSCAN

    /*
    eventq_last_x = x - last_ptr_x + eventq_last_x;
    eventq_last_y = y - last_ptr_y + eventq_last_y;
    */

    last_ptr_x = x + last_ptr_x - eventq_last_x;
    last_ptr_y = y + last_ptr_y - eventq_last_y;

    eventq_last_x = x;
    eventq_last_y = y;

    cs_movecursor((short) x, (short) y);

    ev = pnew(NO_POOL, event_type, 0);
    b = corpus_of(ev);
    b->corpus.event.loc_x = x;
    b->corpus.event.loc_y = y;
    b->corpus.event.locationnotset = FALSE;
    t = lastEventTime;
    if (CompareTimeStamps(&t, &lastDeliveredEventTime) != LATER)
        t = AddTimeStamps(&lastDeliveredEventTime, &time_1msec);
    lastDeliveredEventTime = b->corpus.event.time;
    b->corpus.event.name = motion_keyword;
    clear_object(&(b->corpus.event.action));
    b->corpus.event.motion_event = TRUE;
    enqueueEvent(ev, collapsePtrMotion);

    tmp_cv = cs_locatecanvasinglobalroot(x, y);
    scr = cs_screeninfo(tmp_cv);
    x -= canvas_get_x((RCANVAS) entity_addr(cs_sceneroot(scr)));
    y -= canvas_get_y((RCANVAS) entity_addr(cs_sceneroot(scr)));
    mp.msp_x = x;
    mp.msp_y = y;
    (void)ioctl(vsdev, EVQSETMOUSE, &mp); 
    if (scr != WorkingScreen)
        WorkingScreen = scr;
}

void
osi_constraintocanvas(cv, x, y)
REF cv;
short *x, *y;
{
    int cv_x, cv_y;

    /* XXX this is here until cscript can provide this
     * functionality
     *
     * this works for rectangular canvases
     * for nonrectangular canvases, the bounding box of
     * the canvas is used
     */
    cs_abscanvaslocation(cv, &cv_x, &cv_y);
#ifdef  OVERSCAN
    /* Add in screen offset for non 0,0 origins */
    cv_x += cs_xpos(cs_screeninfo(cv)->canvases);
    cv_y += cs_ypos(cs_screeninfo(cv)->canvases);
#endif  OVERSCAN
    if (*x < cv_x)
        *x = cv_x;
    else if (*x >= cv_x + cs_width(cv))
        *x = cv_x + cs_width(cv) - 1;
    if (*y < cv_y)
	*y = cv_y;
    else if (*y >= cv_y + cs_height(cv))
	*y = cv_y + cs_height(cv) - 1;
}

/* 
 * Some event has happened
 */
EventsHaveSelected(in_interrupt)
int in_interrupt;
{
#define INPBUFSIZE      256
    struct inputevent events[INPBUFSIZE]; 
    register struct inputevent *eventp;
    register struct inputevent *ie;
    register struct inputevent *limit;
    register int n, num_e;


    assert(in_interrupt == 1|| in_interrupt == 0);
    in_event_handling = 1;

    if (!GlobalRoot) {
        in_event_handling = 0;
        return;
    }

    num_e = 0;
    eventp = events;
    n = evp->head;
    while (n != evp->tail && num_e < INPBUFSIZE) {
        ie = &evp->events[n];
        eventp->ie_code = ie->ie_code;
        eventp->ie_flags = ie->ie_flags;
        eventp->ie_shiftmask = ie->ie_shiftmask;
        eventp->ie_locx = ie->ie_locx;
        eventp->ie_locy = ie->ie_locy;
        eventp->ie_time = ie->ie_time;
        eventp++;
        num_e++;
        if (n == evp->size - 1)
       	    n = evp->head = 0;
        else
            n = ++evp->head;
    }
    /*
     * sync up the server clock with the system clock
     * This is needed because we will be reading events from
     * the kernel and interpreting their timestamps.  Our time-line
     * must be in sync with the kernel
     */
    GetCurrentTime();
    for (eventp = events,limit = events + num_e - 1;
            eventp <= limit; eventp++) {
        if (!(eventp < limit &&
              eventp[0].ie_code == LOC_MOVE &&
              eventp[1].ie_code == LOC_MOVE)) {
            ProcessInputEvent(eventp, 1);
        }
    }
    xnews_input_outstanding = 0;
    in_event_handling = 0;
}

/*
 * if the "normal" argument is 1, then ProcessInputEvent is passed
 * freshly read events.  If it is 0, then ProcessInputEvent is passed the
 * events stored away during interrupt-driven event processing.
 * the major difference is how LOC_MOVE and LOC_WINEXIT are
 * to be handled
 */
static
ProcessInputEvent(se, normal)
    struct inputevent *se;
    int		normal;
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
    TimeStamp t;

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
#ifndef SYSVR4
    case LOC_WINENTER:
        /*
         * if eventq_last_* != last_ptr_* then there is a delta event in the q
         */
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
/* REMINDRAJGL
        CheckCrossings(currenttime(&se->ie_time));
*/
        CheckCrossings(GetCurrentTime());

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
#endif /*SYSVR4*/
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
        if (sx != se_x || sy != se_y)
    	    mp.msp_x = sx - cs_xrelpos(cs_sceneroot(WorkingScreen));
    	    mp.msp_y = sy - cs_yrelpos(cs_sceneroot(WorkingScreen));
    	    (void)ioctl(vsdev, EVQSETMOUSE, &mp); 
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
        if (sx != se_x || sy != se_y)
	    mp.msp_x = sx - cs_xrelpos(cs_sceneroot(WorkingScreen));
            mp.msp_y = sy - cs_yrelpos(cs_sceneroot(WorkingScreen));
            (void)ioctl(vsdev, EVQSETMOUSE, &mp);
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
    
    t = *((TimeStamp *)&se->ie_time);
    t.fsec /= USEC_PER_FSEC;
    if (CompareTimeStamps(&t, &lastDeliveredEventTime) != LATER)
        t = AddTimeStamps(&lastDeliveredEventTime, &time_1msec);
    lastDeliveredEventTime = b->corpus.event.time = t;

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

/*
 * ring the bell on the keyboard - volume ignored for now
 */
/*ARGSUSED*/
void
ringBell(keybd, volume)
      int keybd;
      int volume;
{
    struct timeval timev;
    int kbdfd, cmd;

    /* timervalue is in ms -- as a fract, 1 == 65.536 seconds  */
    if (currentenvironment[keybd].type != keyboard_type)
      timev.tv_usec = DEFAULT_BELL_DURATION * 1000;
    else 
      timev.tv_usec = currentenvironment[keybd].env.keybd.bell_duration * 1000;
    timev.tv_sec = 0;

    /* Open keyboard */
    if ((kbdfd = open(keyboard_name, O_RDWR, 0)) < 0)
    	return;
    /* Start bell */
    cmd = KBD_CMD_BELL;
    (void) ioctl(kbdfd, KIOCCMD, &cmd);
    /* Wait */
    (void)blocking_wait(timev);
    /* Stop bell */
    cmd = KBD_CMD_NOBELL;
    (void) ioctl(kbdfd, KIOCCMD, &cmd);
    /* Close keyboard */
    close(kbdfd);

    return;
}

blocking_wait(wait_tv)
        struct timeval wait_tv;
{
        struct timeval start_tv, now_tv, waited_tv;
        int bits;
 
        /* Get starting time */
        (void)gettimeofday(&start_tv, (struct timezone *)0);
        /* Wait */
        while (timerisset(&wait_tv)) {
                /* Wait for awhile in select */
                bits = 0;
                (void) select(0, (fd_set *)&bits, (fd_set *)&bits, (fd_set *)&bits, &wait_tv);
                /* Get current time */
                (void)gettimeofday(&now_tv, (struct timezone *)0);
                /* Compute how long waited */
                waited_tv = tv_diff(now_tv, start_tv);
                /* Subtract time waited from time left to wait */
                wait_tv = tv_diff(wait_tv, waited_tv);
        }
}

struct timeval
tv_diff(atv, btv)
        struct  timeval atv, btv;
{
        if ((atv.tv_usec < btv.tv_usec) && atv.tv_sec) {
                atv.tv_usec += 1000000;
                atv.tv_sec--;
        }
        if (atv.tv_usec > btv.tv_usec)
                atv.tv_usec -= btv.tv_usec;
        else
                atv.tv_usec = 0;
        if (atv.tv_sec > btv.tv_sec)
                atv.tv_sec -= btv.tv_sec;
        else {
                if  (atv.tv_sec < btv.tv_sec)
                        atv.tv_usec = 0;
                atv.tv_sec = 0;
        }
        /* Prevent getting polling constant for a result/
        if (ndet_tv_equal(atv, NOTIFY_POLLING_ITIMER.it_value))
                timerclear(&atv);
        */
        return(atv);
}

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

/*
 * set the keyboard or pointer config
 */
void
osi_devicecontrol(dev)
      int dev;
{
    if (currentenvironment[dev].type == keyboard_type) {
        int kbd = sun_open_kbd_fd();
        int click;
        char leds;

        /*
         * we can't do much here as the Sun keyboard has very few features
         */

        if (currentenvironment[dev].env.keybd.click)
            click = KBD_CMD_CLICK;
        else
            click = KBD_CMD_NOCLICK;

        if (ioctl(kbd, KIOCCMD, (caddr_t) &click) < 0)
            perror("xnews: ioctl: KIOCCMD");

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
                    perror("xnews: ioctl: KIOCSLED");
            }
        }

        sun_close_kbd_fd(kbd);
    } else if (currentenvironment[dev].type == pointer_type) {
	/* BUG FIXED: osi_devicecontrol called osi_setmousetranslation with bogus args */
        osi_setmousetranslation(
            floorfr(currentenvironment[dev].env.ptr.threshold),
                currentenvironment[dev].env.ptr.accelNum
                    / currentenvironment[dev].env.ptr.accelDenum);
    }
}

void
osi_lockdevice(screene)
    SCREENE screene;
{
}

void
osi_unlockdevice(screene)
    SCREENE screene;
{
}

/* OSI specific clean executed just before NeWS exits */
restore_keyboard()
{
    register    i;
    RASTER	raster;

    if (!WorkingScreen)
        return;
    if (!displayInfo.numScreens)
        return;
    if (!osi_setkeyboardtranslation(NORMAL_KEYBOARD))
	perror("osi_setkeyboardtranslation: restore_keyboard");

    raw_keyboard = 0;

    for (i=0; i< displayInfo.numScreens;i++) {
        SCREENINFO screen = displayInfo.screens[i];
        raster = screen->display;

	/* clear the screen to zero */
        Set_Context(screen->scratchgc, CTX_RASTER, raster);
        Clear_Context(screen->scratchgc);

        Set_Raster(raster, RAS_CMAP, saved_cmap[i]);

    }
    if (ioctl(vsdev, EVQDESTROY, 0) == -1) {
	perror("ioctl: EVQDESTROY");
    }	
    close(vsdev);
}

/*
 * osi_isscreen(), osi_iskbd(), osi_ismouse()
 *
 * Decide whether the char string is the name of the mouse, keyboard,
 * or framebuffer device
 */
int
osi_isscreen(fn)
        char *fn;
{
	register int fd;
	char name[SCR_NAMESIZE+1];
	struct fbtype fbt;
        register char *sp, *dp, *ep;

	for (sp=fn, dp=name, ep=name+SCR_NAMESIZE; *sp && dp<ep; ) {
	    if (*sp == ' ' || *sp == '\t')
		break;
	    *dp++ = *sp++;
	}
	*dp = '\0';

	if (!strcmp(name, "nullframebuffer"))
	    return 1;
#ifdef NEWSPLATE
	if (!strcmp(name, "recordframebuffer"))
	    return 1;
#endif NEWSPLATE

	if ((fd = open(name, O_RDONLY, 0)) >= 0) {
	    /* only framebuffers respond to this ioctl */
	    if (ioctl(fd, FBIOGTYPE, &fbt) >= 0) {
		(void) close(fd);
		return 1;
	    }
	    (void) close(fd);
	}

        return 0;
}

int
osi_iskbd(fn)
        char *fn;
{
        if (!strncmp(fn, "/dev/kbd", 8))
                return(1);

        return(0);
}

int
osi_ismouse(fn)
        char *fn;
{
        if (!strncmp(fn, "/dev/mouse", 10))
                return(1);

	return(0);
}

osi_initscreen(scr)
SCREENINFO scr;
{
    scr->ospriv = (char *) palloc((Pool *)NULL, sizeof(struct sunwin));
    memset(scr->ospriv, 0, sizeof(struct sunwin));
    osprivate(scr)->fd = -1;
}

static int
sun_open_kbd_fd()
{
    char *kb;
    int kbd_fd;

    if (!*keyboard_name) {
	kb = getenv("KEYBOARD");
	keyboard_name = kb ? kb : DEFAULTKBDDEV;
    }

    if ((kbd_fd = open(keyboard_name, O_RDWR, 0)) == -1)
	perror("open: kbd");
    return(kbd_fd);
}

static void
sun_close_kbd_fd(fd)
    int fd;
{
    close(fd);
}

void
osi_disable_interrupt_cursor()
{
    interrupt_driven_cursor = 0;
}

void
osi_enable_interrupt_cursor()
{
/*
 * Make sure interrupt cursor mode cannot be turned
 * on for 386i because there is bug that haven't fixed
 * for it yet that makes it crash.
 */
#ifndef i386
    interrupt_driven_cursor = 1;
#endif
}


void
osi_beep()
{
    int env;

    env = findfirstenvironment(keyboard_type);
    ringBell(env, (env < 0)     ? DEFAULT_BELL
                                : currentenvironment[env].env.keybd.bell);
    return;
}


input_imnull(im)
        struct  inputmask *im;
{
        int     i;

        im->im_flags = 0;
        im->im_shifts = 0;
        for (i=0;i<IM_CODEARRAYSIZE;i++)
                im->im_inputcode[i] = 0;
        for (i=0;i<IM_SHIFTARRAYSIZE;i++)
                im->im_shiftcodes[i] = 0;
}

initialize_sundev()
{
    kbdev = -1;
    msdev = -1;
    vsdev = -1;
    raw_keyboard = 0;
    {
        unsigned long fsec;
        char *ds;
        ds = getenv("KIOCTRANS_DELAY");
        if (ds)
            fsec = atol(ds);
        else
	   fsec = 750;
        kbd_ioctl_delay = NormalizeTimeStamp(0, fsec);
    }
    kbd_ioctl_time = GetCurrentTime();
    motion_keyword = new_name_from_str("MouseDragged");
    but1_keyword =   new_name_from_str("LeftMouseButton");
    but2_keyword =   new_name_from_str("MiddleMouseButton");
    but3_keyword =   new_name_from_str("RightMouseButton");
    but4_keyword =   new_name_from_str("4thMouseButton");
    but5_keyword =   new_name_from_str("5thMouseButton");
    raw_motion_keyword = new_name_from_str("RawMouseDragged");
    raw_but1_keyword =   new_name_from_str("RawLeftMouseButton");
    raw_but2_keyword =   new_name_from_str("RawMiddleMouseButton");
    raw_but3_keyword =   new_name_from_str("RawRightMouseButton");
    up_keyword = 	 new_name_from_str("UpTransition");
    down_keyword = 	 new_name_from_str("DownTransition");
}

#ifdef NOTYET
int
input_for_screen()
{
    int         nbytes;

    if (ioctl(vsdev, FIONREAD, &nbytes) == -1)
	perror("ioctl: FIONREAD");
    if (nbytes) {
        return 1;
    } else {
        return 0;
    }
}

static void
update_cursor(eventp)
struct inputevent       *eventp;
{
    int         x = eventp->ie_locx,
                y = eventp->ie_locy;

    x += canvas_get_x((RCANVAS) entity_addr(cs_sceneroot(WorkingScreen)));
    y += canvas_get_y((RCANVAS) entity_addr(cs_sceneroot(WorkingScreen)));

    if (!is_ref_zero(ConstrainCanvas)) {
        /* XXX maybe later, should investigate whether we
         * need to warp the coordinates in motion events
         * which are already queued
         */
	short sx, sy;
        sx = x; sy = y;
        (void)osi_constraintocanvas(ConstrainCanvas, &x, &y);
	x = sx; y = sy;
    }
#ifdef  OVERSCAN
    /* If in overscan mode, constrain cursor to shrunk view area */
    if (oscan_size)
      {
          extern RCANVAS        GlobalRoot;
          short sx, sy;

          sx = x; sy = y;
          (void)osi_constraintocanvas(GlobalRoot->topchild, &sx, &sy);
          x = sx; y = sy;
      }
#endif  OVERSCAN

    /*
     * if our request to move cursor is not done, then we should update
     * the cursor again after we get out of the interrupt routine.
     */
    if (cs_movecursor_in_interrupt(x,y) == -1) {
        xnews_should_move_cursor = 1;
    } else {
        xnews_should_move_cursor = 0;
    }
}
#endif

#endif /* EVQ|NEWS_ONLY */


