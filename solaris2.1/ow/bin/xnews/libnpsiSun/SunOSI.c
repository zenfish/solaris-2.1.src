#ident "@(#)SunOSI.c	24.17 90/10/20 LIBNPSISUN SMI"


/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

/*-
 *	Sun operating system interface routines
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

#if !defined(EVQ) && !defined(NEWS_ONLY)
#define SIG_ENTER()							\
{									\
    int errno_tmp = errno;

#define SIG_EXIT()							\
    errno = errno_tmp;							\
}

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
#include <sys/dir.h>
#include <values.h>
#include <ctype.h>
#include <sys/mman.h>			/* pick up _MAP_NEW to test for 4.0 */
#include <strings.h>
#include <vfork.h>
#include <sys/filio.h>

#include <sun/fbio.h>
#include <sundev/kbd.h>
#include <sundev/kbio.h>

#include <X11/dni.h>

/* these should be moved after all the system header files
 * There is currently a conflict with input.h declaring
 * event_action as an enumerated type, and sunwindow/win_input.h
 * defining event_action as a macro. Therefore, input.h must
 * be included first.  someday.....
 */
#include <NeWS/PostScript.h>
#include <NeWS/input.h>
#include <NeWS/environ.h>
#include "sunosi.h"

/* Needed to pick up the SCR_EXTERN_CURSORset macro */
#include <graphics/shapes.h>
#include <cscript/cscript.h>

/* 
**
** X11 PROTOCOL DEPENDANCY:
**
** We would like to include X.h here, but we get conflicting definitions
** if we do.  
*/
#ifdef NOTYET
/* Needed for DirectColor */
#include <X11/X.h>
#endif NOTYET
#define DirectColor		5

/*
 * KIOCLAYOUT, etc. are only defined on 4.1 systems.
 * This allows us to build on 4.0.x
 */

#ifndef KIOCLAYOUT
#define KIOCLAYOUT	_IOR(k, 20, int)
#define KIOCSLED        _IOW(k, 14, char)
#define KIOCGLED        _IOR(k, 15, char)
#define LED_NUM_LOCK	0x01
#define LED_COMPOSE	0x02
#define LED_SCROLL_LOCK	0x04
#define LED_CAPS_LOCK	0x08
#endif

#include <cscript/cs_cmapst.h>

#ifdef	OVERSCAN
#include <nucleus/overscan.h>
#endif	OVERSCAN

#define DEFAULTKBDDEV   "/dev/kbd"

extern int osi_extern_cursor_tracking();
extern void cs_cmap_resolve_contents();
extern void cv_setcanvasshape();

extern RCANVAS GlobalRoot;
extern DisplayInfo displayInfo;
int xnews_input_outstanding;

REF  ConstrainCanvas;	/* canvas to clamp cursor in */
extern fract last_cached_currenttime;

extern short eventq_last_x, eventq_last_y;

extern fd_set 	selectable_readfd_set, selectable_exceptfd_set;
extern 		add_selectable_filebit(), remove_selectable_filebit();

static fract	kbd_ioctl_time;	/* When last did KIOCTRANS */
static fract	kbd_ioctl_delay;/* Time to allow between KIOCTRANS */
static char	svleds;
static short	in_event_handling;
static int	xnews_should_move_cursor;
#ifdef i386
static int	interrupt_driven_cursor = 0;
#else
static int	interrupt_driven_cursor = 1;
#endif

static char     my_hostname[40];
static struct   hostent *hlist_pntr;

#define MAX_ENTRIES 10

static struct  hosts_entry {
  char inet_num[20];
  char name[40];
} hosts_cache[MAX_ENTRIES];
static int next = 0;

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
#define	INPBUFSIZE	256
struct xnews_wsq_node {
	struct inputevent	wsqn_event;
	SCREENINFO		wsqn_screen;
	short			wsqn_prev;	/* Not currently used */
	short			wsqn_next;	/* Not currently used */
};

struct xnews_wsq {
	struct xnews_wsq_node 	wsq_events[INPBUFSIZE];
	short			wsq_first;	/* Not currently used */
	short			wsq_last;
	int			wsq_kbdtrans;
} xnews_wsq;

int trans_debug = 0;
#define dprintf	if (trans_debug) fprintf

/*
 * Dummy definition for when not debugging.
 */
#ifndef DEBUG
#define PrintEventCode(a, b)
#endif

static short last_ptr_x, last_ptr_y;
static unsigned last_delivered_event_time;

/* REMIND - this is a hack - should have some knowlegde of how many
 * screens we may have
 * these structs will hold the SunView cmap info so that we can restore it
 * when we exit
 */
static	struct cms_map		saved_cmap[32];
static	struct colormapseg	saved_cms[32];

#ifdef _MAP_NEW
static void     (*sig_TSTP_cache) ();
static void     (*sig_CONT_cache) ();
static void     (*sig_IO_cache) ();
static void     (*sig_WINCH_cache) ();
#else  _MAP_NEW
static int      (*sig_TSTP_cache) ();
static int      (*sig_CONT_cache) ();
static int      (*sig_IO_cache) ();
static int      (*sig_WINCH_cache) ();
#endif _MAP_NEW

static void      sun_win_change();
static void      sun_pause();
static void      sun_resume();
static void      sun_sigio();
static void      sun_sigvtalrm();
static int	 there_is_neighbor();
static int	 is_a_real_exit();
static int	 input_for_screen();
static void	 update_cursor();
static int	 osi_init_color_segs();

extern void     sun_set_shared_locking_info();
static void     sun_enable_kbd_input();
static void     sun_enable_pick_input();
static void     sun_disable_pick_input();
static void     sun_enter_news_region();
static void     sun_exit_news_region();
static int	sun_open_kbd_fd();
static void	sun_close_kbd_fd();
static int	fcntl_OR_flags();
void		make_async();
static void	ReadEvents();

static short    sun_cursor_zone;	/* Zone around any SunWindow */

static enum kbd_translation {
    UNENCODED_KEYBOARD, NORMAL_KEYBOARD
};

extern void	cs_movecursor();
extern void 	cs_enablecursor();
extern void	cs_disablecursor();
extern void 	Describe_GC();
extern char	*sprintf();
extern char 	*strncpy();
extern void	osi_unlockdevice();
extern void	osi_lockdevice();

fract		currenttime();
#define	TV_TO_TIME(sec, usec) (fract) (((sec) * 1000) + ((usec) / 1000))
#define is_a_real_kbd_done(screen, se) is_a_real_exit(screen, se)

int	        news_pid;	/* process id of NeWS server */

int	        raw_keyboard;	/* is translation desired? */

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

void osi_constraintocanvas();
void osi_setcursorposition();

/*
 * This routine interferrs with load in dload.c.  Load currently blocks
 * SIGCHLD this interaction may need to be fixed someday.
 */
/* ARGSUSED */
static void
reaper(sig, code, scp)
    int             sig, code;
    struct sigcontext *scp;
{
    union wait  status;
    register    pid;

    SIG_ENTER();

    while ((pid = wait3(&status, WNOHANG, (struct rusage *)0)) > 0)
	if (verbose)
	    (void) fprintf(stderr, "Reaped %d, rv=0%o\n", pid, status.w_retcode);
    SIG_EXIT();
}

sun_add_screen(screen)
SCREENINFO screen;
{
    extern char *getenv();
    extern RASTER sun_screen_raster;
    struct screen sc;
    char       *parentname, *gfxname;
    int         windowparentfd, parentfd, gfxfd, screenfd;
    Rect        r, gfxr;
    struct screen pscreen, gfxscreen;

    int			neighbor[SCR_POSITIONS], nbrfd[SCR_POSITIONS];
    char		winname[32];
    struct screen	nbrscreen[SCR_POSITIONS];
    int			i, j;

    /* See if SunWindows running */
    if ((parentname = getenv("WINDOW_PARENT"))) {
	if ((windowparentfd = open(parentname, O_RDONLY, 0)) < 0) {
	    (void) fprintf(stderr, "Can't open parent %s\n", parentname);
	    return(0);
	}
	win_screenget(windowparentfd, &pscreen);

	win_getscreenpositions(windowparentfd, neighbor);
	for (i=0; i<SCR_POSITIONS; i++)
	    if (neighbor[i] != -1) {
		win_numbertoname(neighbor[i], winname);
		if ((nbrfd[i] = open(winname, O_RDONLY, 0)) < 0) {
	    	    (void) fprintf(stderr, "Can't open neighbor %s\n", winname);
		    if (close(windowparentfd) < 0)
		        perror("close: parentfd");
		    return(0);
		}
		win_screenget(nbrfd[i], &nbrscreen[i]);
	    } else nbrfd[i] = -1;

	if ((gfxname = getenv("WINDOW_GFX"))) {
	    if ((gfxfd = open(gfxname, O_RDONLY, 0)) < 0) {
		(void) fprintf(stderr, "Can't open parent %s\n", gfxname);
		if (close(windowparentfd) < 0)
		    perror("close: parentfd");
		for (i=0; i<SCR_POSITIONS; i++)
		    if (nbrfd[i] != -1) {
			if (close(nbrfd[i]) < 0)
			    perror("close: neighborfd");
		    }
		return(0);
	    }
	    win_screenget(gfxfd, &gfxscreen);
        }
    } else {
	/* don't know if there are neighbors */
	for (i=0; i<SCR_POSITIONS; i++)
	    neighbor[i] = -1;
    }
   
        /* See if WINDOW_PARENT is on the same screen as our fb */
	if (parentname) {

	    parentfd = windowparentfd;

	    if (strcmp(screen->fbname, pscreen.scr_fbname) != 0) {

	        /* check any other screens */
	        for (j=0; j<SCR_POSITIONS; j++)
		    if ((neighbor[j] != -1) && !strcmp(screen->fbname,
				    		 nbrscreen[j].scr_fbname)) {
			parentfd = nbrfd[j];
			break;
		    }
	        if (j == SCR_POSITIONS)
	            goto NewScreen;
	    }
	    win_getrect(parentfd, &r);

	    /* See if want partial screen capability */
	    if (screen->scrLeft != 0 || screen->scrTop != 0 ||
		screen->scrWidth > 0 || screen->scrHeight > 0) {
	        rect_construct(&r, screen->scrLeft, screen->scrTop,
				screen->scrWidth, screen->scrHeight);
	        /*
	         * See if running under overview by testing for gfx window that
	         * covers the entire screen.
	         */
	    }
	    else if (gfxname &&
		     !strcmp(screen->fbname, gfxscreen.scr_fbname)) {
	        win_getrect(gfxfd, &gfxr);
	        if (rect_equal(&r, &gfxr)) {
		    /* Make the gfx window the parent */
		    parentfd = gfxfd;
		    /* Handle stopped server */
		    sig_TSTP_cache = signal(SIGTSTP, sun_pause);
		    sig_CONT_cache = signal(SIGCONT, sun_resume);
		}
	    }
	    /* Allocate new window */
	    if ((osprivate(screen)->fd = win_getnewwindow()) < 0)
	        goto NoWin;

	    screenfd = osprivate(screen)->fd;
	    /* Set window's dimensions */
	    win_setrect(screenfd, &r);
	    /* Install window as top child of parent */
	    win_setlink(screenfd, WL_PARENT,
			win_fdtonumber(parentfd));
	    win_setlink(screenfd, WL_OLDERSIB,
			win_getlink(parentfd, WL_TOPCHILD));

	    /* save current colormap */
	    win_getcms(screenfd, &saved_cms[i], &saved_cmap[i]);

	    /* Make visible */
	    win_insert(screenfd);
	    if (screen->myNum == 0) {
	        win_setmouseposition(screenfd, r.r_width / 2, r.r_height / 2);

		/*
		 * REMINDJDN
		 * This is wrong. These coordinates should be in the global
		 * root's coordinate system.
		 */
	        cs_movecursor(r.r_width / 2, r.r_height / 2);
	    }
        }
        else {

NewScreen:
	    bzero((caddr_t) &sc, sizeof sc);
	    (void) strncpy(sc.scr_fbname, screen->fbname, SCR_NAMESIZE);
	    {
	        RASTER raster = Create_Raster (RAS_TYPE_SCREEN,
				    		screen->fbname);
	        if (raster) {
		    if (Get_Raster (raster, RAS_DEPTH) == 8
			&& !getenv("NO_TOGGLEENABLE"))
			    /*
			     * Set "only use one plane group" flag so
			     * SunView on NeWS programs don't try to
			     * use alternate plane groups that
			     * NeWS isn't managing.
			     */
		             sc.scr_flags |= SCR_8BITCOLORONLY | SCR_TOGGLEENABLE;
		    else if (Get_Raster (raster, RAS_DEPTH) > 8)
			     /*
			     ** Note: there should really be a SCR_24BITCOLORONLY
			     ** flag, but since this doesn't exist we must use
			     ** the 8-bit one.  It won't matter anyway because
			     ** SV bin compat isn't supported on the 24-bit
			     ** fbs anyway.  But we still need this to keep
			     ** the window driver from setting the enable plane
			     ** during win_screennew().
			     */
		             sc.scr_flags |= SCR_8BITCOLORONLY;
		    Destroy_Raster (raster);
	        }
	    }
            {
                /*
                 * Temporary method to get other SunWindows devices into
                 * the merge.  Another device can be substituted for the
                 * keyboard or the mouse.  If this is done, those other
                 * devices had better look like what they replace.
                 */
		char *keybd_name;
		char *mouse_name;
		if ((keybd_name = getenv("KEYBOARD")) != (char *) 0) {
		    strcpy(sc.scr_kbdname, keybd_name);
                }
		if ((mouse_name = getenv("MOUSE")) != (char *) 0) {
		    strcpy(sc.scr_msname, mouse_name);
                }
            }    
	    /* Running alone */
	    if ((osprivate(screen)->fd = win_screennew(&sc)) < 0)
	        goto NoWin;

	    screenfd = osprivate(screen)->fd;
	    osprivate(screen)->sunCreatedRoot = 1;
	    /* create monochrome colormap segment and special xnews segments */
	    if (!osi_init_color_segs(screen))
		goto NoWin;
	    /*
    	     * Steal a window for the tool slot allocator & stash its
	     * name in the environment
	     */
	    if ((osprivate(screen)->placeholder_fd = win_getnewwindow()) == -1) {
	        (void) fprintf(stderr,
			   "No window available for placing open windows\n");
	        perror("PS");
	    } else
		/* set close-on-exec flag */
		fcntl(osprivate(screen)->placeholder_fd, F_SETFD, 1);
        }

        /* Blank out cursor */
        zap_cursor(screenfd);

        add_selectable_filebit(screenfd, &selectable_readfd_set);
        if (screenfd >= maximum_fd)
	    maximum_fd = screenfd + 1;
	/*
	 * REMINDJDN
	 * Assume for now that the mouse is on screen 0 and it
	 * also has the keyboard focus.
	 */
	if (screen->myNum == 0) {
	    osprivate(screen)->sun_ms_focus = 1;
	    osprivate(screen)->sun_kbd_focus = 1;
	} else {
	    osprivate(screen)->sun_ms_focus = 0;
	    osprivate(screen)->sun_kbd_focus = 0;
	}

        {
    	    /* XXX - this should go in the expressinterest stuff */

	    /* Set kbd mask */
	    sun_enable_kbd_input();

	    /* Set pick mask */
	    sun_enable_pick_input();
        }
	make_async(screenfd);
        fcntl(screenfd, F_SETFD, 1);

        /* Set up shared memory locking mechanism */
        sun_set_shared_locking_info(screen);

    if (parentname) {
	if (close(windowparentfd) < 0) {
	    perror("close: parentfd");
	    return(0);
	}
	if ((gfxname) && (close(gfxfd) < 0)) {
	    perror("close: gfxfd");
	    return(0);
	}

        for (i=0; i<SCR_POSITIONS; i++) {
	    if (nbrfd[i] != -1)
	        if (close(nbrfd[i]) < 0) {
		    perror("close: neighborfd");
		    return(0);
	        }
	}
    }

    /*
     * When cursor enters the Sun window owned by xnews, check to see if
     * SunWindows is doing hardware cursor positioning and set on the
     * SCREEN so that the low level xnews cursor tracking code can check.
     */
    Set_Raster(screen->display, RAS_EXTERN_CURSOR,
	       osi_extern_cursor_tracking(screen));

    set_neighbors();

    return(1);

NoWin:
    (void) fprintf(stderr, "Couldn't get base SunWindow\n");
    exit(1);
    /*NOTREACHED*/
}

void
osi_startkeyboardandmouse()
{
    int kbd_fd;
    SCREENINFO screen = displayInfo.screens[0];

    sig_IO_cache = signal(SIGIO, sun_sigio);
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
    sun_enter_news_region(screen, 0, 0, currenttime((struct timeval *) 0));

    /* Set SunView? flag to be false in devicedict */
    {
        struct object *value;
        DICT *devdict;
        struct object true;

        value = find_object_in_dictionary(new_name_from_str("devicedict"), system_dictionary);
        devdict = dict_of(*value);
	set_boolean_object(&true, TRUE);
        define_object_in_dictionary(new_name_from_str("SunView?"), true, devdict, (ENTITY *)0);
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
** Overall Sunwindow colormap segment configuration:
**
**	    Hog			   Shared
**
**   0	-------------		-----------	0
**	|	    |		|	  |
**	|	    |		|	  |
**	|	    |		|	  |
**	| Installed |		| Default |
**	|  Segment  |		| Segment |
**	|	    |		|	  |
**	|	    |		|	  |
**	|	    |		|	  |
**	|	    |		|---------|	
**	|	    |		|  mono	  |	254
**  255	-------------		-----------	255
*/

/*
** This colormap segment is used by Sunview monochrome programs.
*/
#define SUNOSI_COLORSEG_NAME_MONO	"monochrome"
#define SUNOSI_COLORSEG_LENGTH_MONO	2

/* 
** This segment is always set to the contents of the xnews default
** colormap.  It is always co-resident with the monochrome segment.
*/
#define SUNOSI_COLORSEG_NAME_DEFAULT	"xnews_default"
#define SUNOSI_COLORSEG_LENGTH_DEFAULT	254

/* 
** This segment is always set to xnews' notion of the last loaded hardware 
** colormap values.  It is a Sunwindows colormap hog and uses the entire
** hardware colormap.
*/
#define SUNOSI_COLORSEG_NAME_INSTALLED	 "xnews_installed"
#define SUNOSI_COLORSEG_LENGTH_INSTALLED 256

#define SUNOSI_COLORSEG_MAXNAMESIZE	20


/*
** Used by the colormap grabber code to get at information about
** the Sunview colormap segments.  This function basically exists
** because it is hard to share OSI specific info with the cscript
** part of the cmap grabber.
**
**
** If installed is 1, the info about the installed segment is returned;
** otherwise info about the default segment is returned.
**
** REMINDDDJ: when Sunview binary compatibility goes away, this
** function should return *dev_name = '\0', *seg_name = '\0', and *seg_size = 0.
*/

void
osi_get_seg_info (screen, installed, dev_name, seg_name, seg_size)
SCREENINFO screen;
int	installed;
char	*dev_name;
char	*seg_name;
int	*seg_size;

{

	if (installed) {
		win_fdtoname(osprivate(screen)->fd, dev_name);
		strcpy(seg_name, SUNOSI_COLORSEG_NAME_INSTALLED);
		*seg_size = SUNOSI_COLORSEG_LENGTH_INSTALLED;
	} else {
		win_fdtoname(osprivate(screen)->defseg_fd, dev_name);
		strcpy(seg_name, SUNOSI_COLORSEG_NAME_DEFAULT);
		*seg_size = SUNOSI_COLORSEG_LENGTH_DEFAULT;
	}
}

/*
** Initializes the given colormap segment to some arbitrary
** values; in this case, black and white.
*/

static void
osi_init_seg_contents (fd, name, length)
int fd;
char *name;
int length;
{
	struct cms_map 	 	cmap;
	struct colormapseg   	cms;
	register int 		i;

	(void) sprintf(cms.cms_name, name);
	cms.cms_addr  = 0;
	cms.cms_size  = length;
	cmap.cm_red   = (unsigned char *) ALLOCATE_LOCAL(cms.cms_size);
	cmap.cm_green = (unsigned char *) ALLOCATE_LOCAL(cms.cms_size);
	cmap.cm_blue  = (unsigned char *) ALLOCATE_LOCAL(cms.cms_size);
   	for (i=0; i<cms.cms_size; i+=2) {
		/* these values are arbitrary */
		cmap.cm_red[i] = cmap.cm_green[i] = cmap.cm_blue[i] = 255;	
		cmap.cm_red[i+1] = cmap.cm_green[i+1] = cmap.cm_blue[i+1] = 0;
	}
        win_setcms(fd, &cms, &cmap);

        DEALLOCATE_LOCAL(cmap.cm_red);
        DEALLOCATE_LOCAL(cmap.cm_green);
        DEALLOCATE_LOCAL(cmap.cm_blue);    
}


#define SVBINCOMPAT_SUPPORTED(screen) \
    (((VISUAL_INFO)Get_Raster((screen)->display, RAS_VISUAL_INFO))->sv_supported)

/*
** Create Sunwindows colormap segments for screens which support
** Sunview binary compatibility.
*/

static int
osi_init_color_segs (screen)
SCREENINFO screen;
{
	int			fd;

        /* 
	** if svbin compat not supported, inform the screen raster that
	** the Sunwindows driver need not be informed of colormap updates.
	*/
        if (!SVBINCOMPAT_SUPPORTED(screen)) {
    	    Set_Raster(screen->display, RAS_WIN_FD, -1);
	    return 1;
        }

	/* create placeholder window to preserve monochrome segment */
	if ((fd = osprivate(screen)->monoseg_fd = win_getnewwindow()) < 0)
		return 0;
	win_setlink(fd, WL_PARENT, win_fdtonumber(osprivate(screen)->fd));
	osi_init_seg_contents(fd, SUNOSI_COLORSEG_NAME_MONO, 
				SUNOSI_COLORSEG_LENGTH_MONO);

	/* create placeholder window to preserve default segment */
	if ((fd = osprivate(screen)->defseg_fd = win_getnewwindow()) < 0) {
		close(osprivate(screen)->monoseg_fd);
		return 0;
	}
	win_setlink(fd, WL_PARENT, win_fdtonumber(osprivate(screen)->fd));
	osi_init_seg_contents(fd, SUNOSI_COLORSEG_NAME_DEFAULT,
				SUNOSI_COLORSEG_LENGTH_DEFAULT);

	/* create installed segment */
	osi_init_seg_contents(osprivate(screen)->fd, SUNOSI_COLORSEG_NAME_INSTALLED,
				SUNOSI_COLORSEG_LENGTH_INSTALLED);

	/* 
	** Inform Shapes that colormaps are to be loaded through the 
	** Sunwindows driver, specifically into the "installed" segment.
	*/
	Set_Raster(screen->display, RAS_WIN_FD, osprivate(screen)->fd);

	return 1;
}


/*
** Modify the given colormap segment, if necessary, to work around an unpleasant 
** feature of the Sunwindows window driver.
*/

static void
osi_adjustcmapseg (cms, cmap)
struct cms_map 		*cmap;
struct colormapseg 	*cms;

{
	/* 
	** HACK ALERT 
	**
	** SunView has this wonderful 'feature' which doesn't allow the first and
	** last elements of the colormap to be the same.  this tends to make
	** problems for lots of code, so the following is a kludge to work around
	** it.  shouldn't be noticable by the human eye anyways.
	*/
	if (cmap->cm_red[0] == cmap->cm_red[cms->cms_size - 1] &&
	    cmap->cm_green[0] == cmap->cm_green[cms->cms_size - 1] &&
	    cmap->cm_blue[0] == cmap->cm_blue[cms->cms_size - 1])	{

	    /* change the blue for the least visible effect */
	    if (cmap->cm_blue[0] > 0)
		cmap->cm_blue[0]--;
	    else
		cmap->cm_blue[0] = 1;
	}
}


/*
** Load contents of the default colormap segment with given
** software colormap, resolving unallocated cells in the 
** usual way.
**
** dmap should always be the xnews default colormap.
*/

static void 
osi_loadseg_default (screen, dmap)
SCREENINFO 	screen;
COLORMAP	dmap;

{
	struct cms_map 		contents;
	struct colormapseg 	cms;
	unsigned char		*dummy;	

	/* set the colormap segment name */
	bzero((caddr_t) &cms, sizeof(cms));
	(void) sprintf(cms.cms_name, SUNOSI_COLORSEG_NAME_DEFAULT);
	cms.cms_size = SUNOSI_COLORSEG_LENGTH_DEFAULT;

	/* allocate memory to hold contents of default colormap */
	contents.cm_red   = (unsigned char *) ALLOCATE_LOCAL(cmap_size(dmap));
	contents.cm_green = (unsigned char *) ALLOCATE_LOCAL(cmap_size(dmap));
	contents.cm_blue  = (unsigned char *) ALLOCATE_LOCAL(cmap_size(dmap));
	if ((dmap->class | DynamicClass) == DirectColor) 
	    dummy  = (unsigned char *) ALLOCATE_LOCAL(3*cmap_size(dmap));
	else
	    dummy  = (unsigned char *) ALLOCATE_LOCAL(cmap_size(dmap));

	cs_cmap_resolve_contents(screen, dmap, contents.cm_red, contents.cm_green, 
			contents.cm_blue, dummy);

        /* 
	** REMINDDDJ: For now, we can ignore the case where some of the entries
	** are unallocated.  The process of loading the default colormap
	** into a Sunwindows cmap segment is an optimization anyway. 
	** It only attempts to show as many valid xnews colors as possible
	** while the cursor is in a Sunview monochrome window.   Preserving
        ** default cmap colors should be enough; preserving non-default
	** cmap colors is a nicety--it's not required.
	** 
	** It may be possible to improve this in the future by using
	** values out of the cmap->pScreen->display->RAS_CMAP, but I
	** don't think it's worth it at this time.
	*/

	/* Inform Sunwindows driver of the change to this colormap segment */
	osi_adjustcmapseg(&cms, &contents);
	win_setcms(osprivate(screen)->defseg_fd, &cms, &contents);

	DEALLOCATE_LOCAL(contents.cm_red);
	DEALLOCATE_LOCAL(contents.cm_green);
	DEALLOCATE_LOCAL(contents.cm_blue);
	DEALLOCATE_LOCAL(dummy);
}


/* 
** Note: the shapes cmap must be kept up-to-date for some devices to
** provide the correct cursor colors.
*/

static void
osi_update_shapes_cmap (scrras, cmap, size, red, green, blue)
RASTER		scrras;
COLORMAP	cmap;
int		size;
unsigned char	red[], green[], blue[];

{
	CMAP_RGB_UNPACKED_DATA	data;
        CMAP			shcmap;
	MPG			mpg = Get_Raster(scrras, RAS_MPG);
	int			old_vindex;

	old_vindex = mpg? mpg->visual_index : 0;
	if (old_vindex != cmap->pVisual->vindex)
	  Set_Raster(scrras, RAS_VISUAL_INFO, cmap->pVisual->vindex);
	
    	shcmap = Get_Raster(scrras, RAS_CMAP);
	data.red   = red;
	data.green = green;
	data.blue  = blue;
	data.index = 0;
	data.count = size;
	Write_Cmap(shcmap,&data, CMAP_UNPACKED_RGB);
        Install_Cmap(shcmap);

	if (old_vindex != cmap->pVisual->vindex)
	  Set_Raster(scrras, RAS_VISUAL_INFO, old_vindex);
}


/*
** Load new colormap values into the interface beneath server colormaps,
** namely, the Colormap Translation object and Sunwindows (if appropriate).
*/

void
osi_update_colors (cmap)
COLORMAP	cmap;

{
    SCREENINFO		pScreen = cmap->pScreen;
    unsigned char	red[MAX_CMAP_SIZE];
    unsigned char	green[MAX_CMAP_SIZE];
    unsigned char	blue[MAX_CMAP_SIZE];
    unsigned char	allocated[3*MAX_CMAP_SIZE];	

    /* 
    ** only update the default map on displays for which svbin compat
    ** is supported.  This is not supported on Multiple Hardware Colormap 
    ** displays.
    */
    if (SVBINCOMPAT_SUPPORTED(pScreen)) {
        COLORMAP 	dmap = screene_get_defaultmap(pScreen);

	if (dmap && Get_Ct(cs_cmap_ct(dmap), CT_INSTALLED) &&
	    !cs_cmap_priv(dmap)->force_load)
		osi_loadseg_default(pScreen, dmap);

    }
    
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

    /* 
    ** HACK: when using Sunview binary compatibility, there are some cases
    ** where we want to load the colormap--no ifs, ands, or buts--and we don't
    ** want Sunview to preempt us.
    */
    if (SVBINCOMPAT_SUPPORTED(pScreen) && cs_cmap_priv(cmap)->force_load) {
	int winfd_save = Get_Raster(pScreen->display, RAS_WIN_FD);

	/* turn on direct hw load */
	Set_Raster(pScreen->display, RAS_WIN_FD, -1);	

	/* load color values segment directly to hardware */
	Load_Ct(cs_cmap_ct(cmap), red, green, blue, allocated);
	Install_Ct(cs_cmap_ct(cmap));
	  
	/* turn off direct hw load */
	Set_Raster(pScreen->display, RAS_WIN_FD, winfd_save); 
    }
}


static void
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

    SIG_EXIT();
}

static void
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

static void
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

/* ARGSUSED */
static void
sun_sigio(sig, code, scp)
    int             sig, code;
    struct sigcontext *scp;
{
    extern int      io_ready;

    SIG_ENTER();

    io_ready = 1;
    if (interrupt_driven_cursor && !in_event_handling && input_for_screen()) {
        osi_lockdevice(0);
	EventsHaveSelected(1);
	osi_unlockdevice(0);
	}

    SIG_EXIT();
}

static int
fcntl_OR_flags(fd, new_flags)
    int fd;
    int new_flags;
{
    int flags;

    if (flags = fcntl(fd, F_GETFL, 0) == -1)
	return -1;
    flags |= new_flags;
    if (fcntl(fd, F_SETFL, flags) == -1)
	return -1;
    return 0;
}

void
make_async(fd)
    int             fd;
{
    if (fcntl_OR_flags(fd, FASYNC | FNDELAY))
	perror("make_async");
    /*
     * we want to ignore the errors on this fcntl.  It doesn't make sense
     * to do this to files that exist on the disk, but we do want to do it
     * devices.  And we can't tell the difference between the two...
     */
    fcntl(fd, F_SETOWN, news_pid);
}

osi_availinputbytes(fd)
    int		fd;
{
    long	bytes;

    if (ioctl(fd, FIONREAD, &bytes))
	bytes = -1;
    return bytes;
}


static void (*vt_proc)();
static caddr_t vt_data;
static struct itimerval vt_saved_timer;


/* ARGSUSED */
static void
sun_sigvtalrm(sig, code, scp)
    int sig;
    int code;
    struct sigcontext *scp;
{
    if (vt_proc != NULL) {
        (*vt_proc)(vt_data);
    }
}


void
set_virtual_timer(proc, data, sec, usec)
    void (*proc)();
    caddr_t data;
    int sec;
    int usec;
{
    struct itimerval new_t;
    register int ret;

    assert(vt_proc == NULL);
    assert(vt_data == NULL);

    vt_proc = proc;
    vt_data = data;

    (void) signal(SIGVTALRM, sun_sigvtalrm);

    new_t.it_value.tv_sec = sec;
    new_t.it_value.tv_usec = usec;
    new_t.it_interval.tv_sec = sec;
    new_t.it_interval.tv_usec = usec;
    ret = setitimer(ITIMER_VIRTUAL, &new_t, NULL);
    assert(ret == 0);
}


void
clr_virtual_timer(proc, data)
    void (*proc)();
    caddr_t data;
{
    struct itimerval new_t;
    register int ret;

    vt_proc = NULL;
    vt_data = NULL;

    (void) signal(SIGVTALRM, SIG_IGN);

    timerclear(&new_t.it_value);
    timerclear(&new_t.it_interval);
    ret = setitimer(ITIMER_VIRTUAL, &new_t, NULL);
    assert(ret == 0);
}


void
disable_virtual_timer()
{
    struct itimerval new_t;
    register int ret;

    (void) signal(SIGVTALRM, SIG_IGN);

    timerclear(&new_t.it_value);
    timerclear(&new_t.it_interval);
    ret = setitimer(ITIMER_VIRTUAL, &new_t, &vt_saved_timer);
    assert(ret == 0);
}


void
enable_virtual_timer()
{
    register int ret;

    (void) signal(SIGVTALRM, sun_sigvtalrm);

    ret = setitimer(ITIMER_VIRTUAL, &vt_saved_timer, NULL);
    assert(ret == 0);
}


static fract scene_clipping_matrix[3][2];

static void
init_scene_clipping_matrix()
{				/* {fracti(1), 0, 0, fracti(1), 0, 0} */
    register fract *ptr = &scene_clipping_matrix[0][0];

    *ptr++ = fracti(1);
    *ptr++ = 0;
    *ptr++ = 0;
    *ptr++ = fracti(1);
    *ptr++ = 0;
    *ptr = 0;
}


#define SUNWINDOWS_BUFFER_PIXEL_VALUE 0

/*
 * This is the pixel value used to paint the border around SunView windows
 * running in compatibility mode.
 */


void
sun_set_scene_clipping(sc, rl_sw_visible)
    SCREENINFO sc;
    struct rectlist *rl_sw_visible;
{
    struct rectlist rl_sw_invisible;	/* NeWS window invisible */
    struct rectlist rl_clip;	/* Root window clipping */
    struct rectlist rl_remove;
    struct rectlist rl_zone;
    static SHAPE sceneclip;
    register struct rectnode *rn;
    register struct rectnode *rn_pr;
    struct rect r;
    REF cv_under_mouse;
    RCANVAS rootcv;

    /* Initialize rectlists */
    rl_clip = rl_zone = rl_remove = rl_sw_invisible = rl_null;
    /*
     * May clobber the NeWS cursor (the lock removed the SunWindows cursor),
     * see below at cv_under_mouse.
     */
    if (sceneclip == 0)
	sceneclip = Create_Shape(SHAPE_GENERIC, 0);
    /* Set enable plane if have multiple plane groups */
    sun_init_plane_groups(sc, rl_sw_visible);
    /* If completely visible then set single rect */
    if (rl_equalrect(&(osprivate(cs_screeninfo(sc->canvases))->sun_wl_rect),
		     rl_sw_visible)) {
	r = osprivate(cs_screeninfo(sc->canvases))->sun_wl_rect;
#ifdef	OVERSCAN
	/* Already offset correctly, just give right size */
	Box_Shape(sceneclip, 0, 0, sc->scrWidth, sc->scrHeight);
#else
	Box_Shape(sceneclip, r.r_left, r.r_top, r.r_width, r.r_height);
#endif	OVERSCAN
    } else {
	static SHAPE shape;

	if (shape == 0)
	    shape = Create_Shape(SHAPE_FIXSIZE, SHAPE_RECT_SIZE);

	/* Determine invisible portion of NeWS window */
	rl_initwithrect(&(osprivate(cs_screeninfo(sc->canvases))->sun_wl_rect),
			&rl_remove);
	rl_difference(&rl_remove, rl_sw_visible, &rl_sw_invisible);
	rl_free(&rl_remove);
	/* Initialize rl_clip */
	rl_copy(rl_sw_visible, &rl_clip);
	/* Cycle through clipping list (invisible portions) */
	for (rn = rl_sw_invisible.rl_head; rn; rn = rn->rn_next) {
	    /*
	     * Expand invisible portion of NeWS window to allow for cursor
	     * buffer zone.
	     */
	    r = rn->rn_rect;
	    rect_marginadjust(&r, sun_cursor_zone);
	    /* Remove this cursor zone from root clipping */
	    rl_initwithrect(&r, &rl_remove);
	    rl_difference(&rl_clip, &rl_remove, &rl_clip);
	    rl_free(&rl_remove);
	    /* Intersect cursor zone with NeWS window visible */
	    rl_rectintersection(&r, rl_sw_visible, &rl_zone);

	    /* Clear the border zone */
	    {
	    	CONTEXT ctx = 0;
		COLOR color;
		RASTER screen = Get_Context(sc->scratchgc, CTX_RASTER);
		SHAPE screenClip = Get_Raster(screen, RAS_CLIP_AREA);
		ctx = Create_Context(CTX_GENERIC, sc->display);
		Set_Raster(screen, RAS_CLIP_AREA, (SHAPE) NULL);
		Set_Context(ctx, CTX_SHADE, CTX_SHADE_SOLID);
		Set_Context(ctx, CTX_COLOR,
		    Color_Index(&color, SUNWINDOWS_BUFFER_PIXEL_VALUE));
	    	for (rn_pr = rl_zone.rl_head; rn_pr;
			    rn_pr = rn_pr->rn_next) {
	 	    r = rn_pr->rn_rect;
		    Bound_Shape(shape, r.r_left, r.r_top,
				r.r_left + r.r_width,
				r.r_top + r.r_height);
		    Display_Shape(shape, ctx, SHAPE_DEVICE|SHAPE_NOCLIP);
 	    	}
		Destroy_Context(ctx);
		Set_Raster(screen, RAS_CLIP_AREA, screenClip);
	    }
	    rl_free(&rl_zone);
	}

	rl_free(&rl_sw_invisible);
	/* Try to reduce the number of regions */
	rl_coalesce(&rl_clip);
	/* Cycle through root canvas new clipping list and make clipshape */
	Size_Shape(sceneclip, 0);
	for (rn = rl_clip.rl_head; rn; rn = rn->rn_next) {
	    r = rn->rn_rect;

#ifdef	OVERSCAN
	    /* Offset by shifted origin */
	    Bound_Shape(shape, r.r_left - sc->scrLeft,
			r.r_top - sc->scrTop,
			r.r_left + r.r_width - sc->scrLeft,
			r.r_top + r.r_height - sc->scrTop);
#else
	    Bound_Shape(shape, r.r_left, r.r_top,
			r.r_left + r.r_width, r.r_top + r.r_height);
#endif	OVERSCAN
	    Union_Shape(sceneclip, shape, sceneclip);
	}
	Compress_Shape(sceneclip);
	rl_free(&rl_clip);
    }

    /*
     * Translate the new root canvas shape into it's parent's
     * coordinate system (in other words, the global root's
     * coordinate system).
     */
    rootcv = rcv_ref(sc->canvases);
    Translate_Shape(sceneclip, canvas_get_x(rootcv), canvas_get_y(rootcv));
    cv_setcanvasshape(rootcv, sceneclip, 0,
	    Get_Shape(sceneclip, SHAPE_XMIN),
	    Get_Shape(sceneclip, SHAPE_YMIN),
	    Get_Shape(sceneclip, SHAPE_XMAX) - Get_Shape(sceneclip, SHAPE_XMIN),
	    Get_Shape(sceneclip, SHAPE_YMAX) - Get_Shape(sceneclip, SHAPE_YMIN),
	    0, 0);


    /*
     * Claim that the cursor is down if the cursor collides with new clipped
     * part of screen.  This still leave cursor turds when the cursor is in
     * the boundary between NeWS and SunWindows. But, that the way it goes
     * with this hack.
     */
    {
	int cx, cy;
	cs_getcursorpos(&cx, &cy);
	cv_under_mouse = cs_locatecanvasinglobalroot(cx, cy);
    }
    if (!is_ref_zero(CanvasUnderMouse) && is_ref_zero(cv_under_mouse))
	cs_cursorout();
    CheckCrossings(last_event_time);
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
        fract now;

	now = currenttime((struct timeval *)0);
	if (frsub(now, kbd_ioctl_time) < kbd_ioctl_delay) {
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

/*
 * REMINDJDN
 * Why are we constantly setting and resetting our SunView
 * window input masks?
 */
static void
sun_enable_kbd_input()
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

static void
sun_enable_pick_input()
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
static void
sun_disable_pick_input()
{
    /*
     * Turns out that we should get mouse motion even when the mouse is over a
     * SunView application so that NeWS gets awaken when the clipping of the
     * root canvas changes (just restricting the clipping doesn't generate a
     * SIGWINCH) [if go back to LOC_WINEXIT & LOC_WINENTER, make sure include
     * IM_INTRANSIT].
     */
    sun_enable_pick_input();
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
    int		layout = 0;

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


/*
 * set the cursor location, but don't emit any motion events.
 */
void
osi_lw_setcursorposition(x, y)
    int     x, y;
{
    cs_movecursor((short) x, (short) y);
    CheckCrossings(last_event_time);
}


void
osi_setcursorposition(scr, x, y)
    SCREENINFO scr;
    int     x, y;
{
    REF ev;
    REF tmp_cv;
    struct corpus *b;

    if (!is_ref_zero(ConstrainCanvas)) {
	short sx, sy;
	sx = x; sy = y;
        (void)osi_constraintocanvas(ConstrainCanvas, &sx, &sy);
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
	  x = sx; y = sy;
      }
#endif	OVERSCAN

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
    b->corpus.event.time = last_event_time;
    if (b->corpus.event.time <= last_delivered_event_time)
        b->corpus.event.time = last_delivered_event_time + 1;
    last_delivered_event_time = b->corpus.event.time;
    b->corpus.event.name = motion_keyword;
    clear_object(&(b->corpus.event.action));
    b->corpus.event.motion_event = TRUE;
    enqueueEvent(ev, collapsePtrMotion);

    tmp_cv = cs_locatecanvasinglobalroot(x, y);
    scr = cs_screeninfo(tmp_cv);
    x -= canvas_get_x((RCANVAS) entity_addr(cs_sceneroot(scr)));
    y -= canvas_get_y((RCANVAS) entity_addr(cs_sceneroot(scr)));
    win_setmouseposition(osprivate(scr)->fd, x, y);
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
#ifdef	OVERSCAN
    /* Add in screen offset for non 0,0 origins */
    cv_x += cs_xpos(cs_screeninfo(cv)->canvases);
    cv_y += cs_ypos(cs_screeninfo(cv)->canvases);
#endif	OVERSCAN
    if (*x < cv_x)
        *x = cv_x;
    else if (*x >= cv_x + cs_width(cv))
        *x = cv_x + cs_width(cv) - 1;
    if (*y < cv_y)
	*y = cv_y;
    else if (*y >= cv_y + cs_height(cv))
	*y = cv_y + cs_height(cv) - 1;
}


#define READ 0
#define WRITE 1

static void
closepipes(p1, p2)
    register int *p1, *p2;
{
    close(p1[READ]);
    close(p1[WRITE]);
    close(p2[READ]);
    close(p2[WRITE]);
}

int
osi_open_pipe(name, tochild, fromchild)
    char       *name;
    PSFILE    **tochild,
              **fromchild;
{
    int		err = 0;
    int         pid;
    int         rfd[2];		/* read w/r to the child */
    int		wfd[2];		/* write w/r to the child */

    disable_virtual_timer();

    *tochild = *fromchild = 0;
    if (pipe(rfd) < 0 || pipe(wfd) < 0) {
        /* BUG: osi_open_pipe loses read pipes when error getting write pipes */
        enable_virtual_timer();
	return -1;
    }

    if ((pid = vfork()) < 0) {
	closepipes(rfd, wfd);
        enable_virtual_timer();
	return -1;		/* out of swap, proc table full */
    }

    if (pid == 0) {
        if (dup2(rfd[READ], 0) < 0 || dup2(wfd[WRITE], 1) < 0) {
	    perror("pipeopen");
	    exit(1);
	}
	closepipes(rfd, wfd);
	execl("/bin/sh", "sh", "-c", name, 0);
	err = -1;		/* couldn't exec /bin/sh */
	_exit(0252);
    }

    enable_virtual_timer();

    if (err == 0) {
	if (close(rfd[READ]) < 0 || close(wfd[WRITE]) < 0)
	    perror("pipeopen");

	make_async(wfd[READ]);
	fcntl(wfd[READ], F_SETFD, 1);
	*fromchild = psio_fdopen(wfd[READ], "r");

	make_async(rfd[WRITE]);
	fcntl(rfd[WRITE], F_SETFD, 1);
	*tochild = psio_fdopen(rfd[WRITE], "w");

	if (*fromchild == 0 || *tochild == 0) {
	    psio_close(*fromchild);
	    psio_close(*tochild);
	    closepipes(rfd, wfd);
	    err = -1;		/* no memory */
	}
    }
    return err;
}

#define PATHLIMIT       1000

int
osi_open_rasterfile(fn, mode)
    register char *fn;
    register char *mode;
{
    register int fd;
    int         pid;
    int         pipefd[2];
    extern int  errno;
    char *absfn;

    absfn = (char *)ALLOCATE_LOCAL(PATHLIMIT);
    if (absfn == NULL)
        return -2;

    abspath(fn, absfn);

    switch (*mode) {
    case 'r':
        if ((fd = open(absfn, O_RDONLY)) >= 0)
            goto done;
        break;
    case 'w':
        fd = open(absfn, O_WRONLY | O_TRUNC | O_CREAT, 0644);
        goto done;
    default:
        fd = -1;
        goto done;
    }

    if (strlen(absfn) > PATHLIMIT - 3) {
        fd = -2;
        goto done;
    }

    strcat(absfn, ".Z");
    if ((fd = open(absfn, 0)) < 0) {
        fd = -1;
        goto done;
    }

    if (pipe(pipefd) < 0 || (pid = vfork()) < 0) {
        close(fd);
        fd = -2;                /* resource exhaustion */
        goto done;
    }

    if (pid == 0) {
        signal(SIGVTALRM, SIG_IGN);
        close(pipefd[0]);
        dup2(pipefd[1], 1);
        dup2(fd, 0);
	if (fd > 1)
            close(fd);
        if (pipefd[1] > 1)
            close(pipefd[1]);
        execlp("zcat", "zcat", 0);
        write(2, "readcanvas: ", 13);
        switch (errno) {
        case ENOMEM:
            write(2, "not enough memory\n", 19);
            break;
        case ENOENT:
            write(2, "can't find zcat\n", 17);
            break;
        }
        exit(1);
    }

    close(pipefd[1]);
    close(fd);
    fd = pipefd[0];

done:
    DEALLOCATE_LOCAL(absfn);
    return fd;
}


int
osi_spawn_process(sp, len)
    register char  *sp;
{
    char            combuf[400];
    char           *args[100];
    register char  *dp;
    register char **ap;
    register        cnt;
    int             err = 0;

    if (len <= 0)    /* Don't fork null process */
      return 1;

    cs_cursorin ();
    for (dp = sp, cnt = len; --cnt >= 0; dp++)
	switch (*dp) {
	  case '!':
	  case '"':
	  case '$':
	  case '&':
	  case '(':
	  case ')':
	  case '*':
	  case ';':
	  case '<':
	  case '>':
	  case '?':
	  case '[':
	  case '\'':
	  case '\\':
	  case ']':
	  case '`':
	  case '{':
	  case '|':
	  case '}':
	  case '~':
	    cnt = -1;
	}

    ap = args;
    if (cnt == -1) {		/* no special characters, don't invoke the
				 * shell */
	dp = combuf;
	while (len > 0 && ap < &args[sizeof args / sizeof args[0] - 1]) {
	    *ap++ = dp;
	    while (dp < combuf + sizeof combuf - 1 && *sp > ' ' && --len >= 0)
		*dp++ = *sp++;
	    *dp++ = 0;
	    while (*sp <= ' ' && --len >= 0)
		sp++;
	}
    } else {
	static char    *shell;

	(void) strncpy(combuf, sp, len);
	combuf[len] = 0;
	if (shell == 0 && (shell = (char *) getenv("SHELL")) == 0)
	    shell = "/bin/sh";
	*ap++ = shell;
	*ap++ = "-c";
	*ap++ = combuf;
    }

    *ap++ = 0;

    disable_virtual_timer();

    if (vfork() == 0) {
	if (setpgrp(0, getpid()) < 0)
	    perror("setpgrp"); 
	if (close(0) < 0)
	    perror("close");
	if (open("/dev/null", O_RDWR, 0) < 0)
	    perror("open");
	if ((int) signal(SIGPIPE, SIG_DFL) < 0)
	    perror("signal: SIGPIPE");
	if ((int) signal(SIGFPE, SIG_DFL) < 0)
	    perror("signal: SIGFPE");
	execvp(args[0], args); 
	/*
	 * Beware: I'm depending on vfork semantics to propagate the error
	 * code.
	 */
	err = 1;
	_exit(0252);
    }

    enable_virtual_timer();

    return err;
}


void
open_socket(name, inf, outf)
    char       *name;
    PSFILE	**inf, **outf;
{
    register char *p = name;
    int         con = 0;
    int         lis = 0;
    register    fd = -1;

    if (*p == 'l')
	lis++, p++;
    else if (*p == 'c')
	con++, p++;
    if (*p == '/') {
	/* This is a Unix domain socket */
	struct sockaddr_un unsock;
	int         oldUmask;
	int         namelen = strlen(p);

	unsock.sun_family = AF_UNIX;
	/*
	 * Alas,  the length of the pathname for a Unix domain socket is
	 * limited by the fact that it must fit into the generic struct
	 * sockaddr........
	 */
	if (namelen >= sizeof(unsock.sun_path))
	    goto bad_socket;
	(void) strcpy(unsock.sun_path, p);
	if ((fd = socket(AF_UNIX, SOCK_STREAM, 0)) < 0) {
	    goto bad_socket;
	}
	if (con) {
	    if (connect(fd, (struct sockaddr *) & unsock, namelen + 2))
		goto bad_socket;
	    if (fcntl(fd, F_SETFL, FNDELAY) == -1)
		perror("socket fcntl");	/* XXX - this is a BUG! */
	    *inf = psio_fdopen(fd, "r");
	    *outf = psio_fdopen(fd, "w");
	}
	else {
	    /* Create a Unix domain listener */
	    register char *q = rindex(p, '/');

	    /* HACK ALERT */
	    /*
	     * the following is a hack to get around a bug in bind(2)
	     * for AF_UNIX sockets.  since bind(2) returns EADDRINUSE
	     * if the rendevous file exists, *not* if its actually
	     * in use, we try to find out here whether its really
	     * in use or not
	     */
	    if (access(p, F_OK) == 0) {
		int	err, sock;
		char	foo[1];

		sock = socket(AF_UNIX, SOCK_DGRAM, 0);
		if (errno == EMFILE) {
		  /* we ran out of fds. The listener is trying to save
		     itself. Let us help it. */
		  (void) unlink(unsock.sun_path);
		  (void) close(sock);
		} else {
		  err = sendto(sock, foo, 1, 0, &unsock, 
			       sizeof(struct sockaddr_un));
		  if (err)	{
		    switch(errno)	{
		    case	ECONNREFUSED:
		        /* Unlink any old left-over socket */
		        (void) unlink(unsock.sun_path);
			(void) close(sock);
		        break;
		    case	EPROTOTYPE:
		    default:
			(void) close(sock);
			/* fake error to look like what we want */
			errno = EADDRINUSE;
			goto bad_socket;
		    }
		  }
		}
	    }
  
  	    if (q) {
  		/* Try to make each directory along the path */
  		register char *r = index(p + 1, '/');
  
  		oldUmask = umask(0);
  		while (r && r <= q) {
  		    *q = '\0';
  		    *r = '\0';
  		    (void) mkdir(p, 0777);
  		    *r = '/';
  		    *q = '/';
  		    r = index(r + 1, '/');
  		}
  		(void) umask(oldUmask);
  	    }
  	    /* Bind the socket into the file system */
  	    if (bind(fd, (struct sockaddr *) & unsock, namelen + 2))
  		goto bad_socket;
  	    if (listen(fd, 100))
  		goto bad_socket;
  	    *inf = psio_fdopen(fd, "r");
	}

    }
	else if (*p == 'X') {	/* this is a DNI logical link */
	
		struct ses_io_type sesopts;
		register char *q = index(p, 'X');
		
		/* open logical link device */
		if ((fd = open("/dev/dni", O_RDWR)) < 0) 
			goto bad_socket;
			
		if (ioctl(fd, SES_GET_LINK, 0)) 
			goto bad_socket;

		
		/* set nonblocking here since dni ignores fcntls */
		/* set asyncronous to avoid blocking on SES_GET_AI */
		sesopts.io_flags = SES_IO_NBIO + SES_IO_ASYNCH_MODE;
		sesopts.io_io_signal = SIGIO;
		sesopts.io_int_signal = 0;
		
		if (ioctl(fd, SES_IO_TYPE, &sesopts) < 0) 
			goto bad_socket;
			
		/* register as server */
		if (ioctl(fd, SES_NAME_SERVER, q) < 0) 
			goto bad_socket;
			
        	add_selectable_filebit(fd, &selectable_exceptfd_set);
			
		*inf = psio_fdopen(fd, "r");
		psio_setdnimode(*inf);
	}

    else if (*p && (fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP)) > 0) {
	struct sockaddr_in addr;
	char       *hostname;
	long        strtol();
	int mi = 1;

	/* Must be a TCP port */
	bzero((char *) &addr, sizeof(addr));
	addr.sin_family = AF_INET;
	if ((addr.sin_port = htons((unsigned short) strtol(p, &hostname, 10))) != 0) {
	    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, (char *)0, 0) < 0)
		perror("setsockopt");

#ifdef TCPNODELAY
	      if (setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &mi, sizeof(int)))
		perror("setsockopt: NO-DELAY");
#endif
	    if (con) {
		struct hostent *hp;

		if (*hostname == '\0')
		    hostname = "localhost";
		if (!isalpha(*hostname))	/* skip separator
						 * character */
		    hostname++;
		hp = gethostbyname(hostname);
		if (hp == NULL)
		    goto bad_socket;
		bcopy((char *) hp->h_addr, (char *) &addr.sin_addr, (int) hp->h_length);
		if (addr.sin_port == 0 || connect(fd, (struct sockaddr *) &addr, sizeof addr))
		    goto bad_socket;
		*inf = psio_fdopen(fd, "r");
		*outf = psio_fdopen(fd, "w");
	    }
	    else {
		addr.sin_addr.s_addr = INADDR_ANY;
		if (bind(fd, (struct sockaddr *) &addr, sizeof addr) < 0
		    || lis && listen(fd, 100) < 0)
		    goto bad_socket;
		*inf = psio_fdopen(fd, "r");
	    }
	}
	else {
	    goto bad_socket;
	}
    }
    else {
bad_socket:
	if (fd >= 0)
	    (void) close(fd);
    }
}

union genericaddr {
    struct sockaddr	generic;
    struct sockaddr_in	internet;
    struct sockaddr_un	nuxi;
};

int
accept_connect(ps, fname)
PSFILE *ps;
char *fname;
{
    union genericaddr addr;
    int         namelen = sizeof addr;
    int         fd;
    int		s = ps->file;

    if (psio_dnimode(ps)) {			/* is this a DNI connection */
       struct ses_io_type sesopts;
       static SessionData sd= {0, {0, ""}};	/* client acceptance data unnecessary */
       char *dniname = index(fname, 'X');
       
       if (ioctl(s, SES_ACCEPT, &sd) < 0) {
           return(-1);
       }
	/* remove select bit from exception mask */
	remove_selectable_filebit(s, &selectable_exceptfd_set);
       
       /* increase maximum_fd so we'll be sure to check all the rd/wt masks */
       if (s >= maximum_fd)
	   maximum_fd = s + 1;
	   
	/* unlike sockets, dni consumes the fd on which it was listening */
	/* in order to accept new logical link requests using the same name */
	/* we must re-open the logical link device and re-supply the */
	/* appropriate access control information */
	   
	/* open logical link device */
	if ((fd = open("/dev/dni", O_RDWR)) < 0) 
		return(-1);
			
	if (ioctl(fd, SES_GET_LINK, 0)) 
		return(-1);
			
	/* set nonblocking here since dni ignores fcntls */
	sesopts.io_flags = SES_IO_NBIO + SES_IO_ASYNCH_MODE;
	sesopts.io_io_signal = SIGIO;
	sesopts.io_int_signal = 0;
		
	if (ioctl(fd, SES_IO_TYPE, &sesopts) < 0) 
		return(-1);
		
	/* register as server */
	if (ioctl(fd, SES_NAME_SERVER, dniname) < 0) 
		return(-1);
	
	/* increase maximum_fd so we'll be sure to check the except mask */
	if (fd >= maximum_fd)
	   maximum_fd = fd + 1;
	
	/* time to change select exception mask to reflect new link */
	add_selectable_filebit(fd, &selectable_exceptfd_set);
	
	/* save fd for next accept */
	ps->file = fd;
	
	/* change mapping to reflect new fd and old execution environment */
	/* process_io_waiters[fd] = process_io_waiters[s]; */
	/* process_io_waiters[s] = (char *) 0; */
	
	return(s);
    }
    else {
       bzero((char *) &addr, sizeof addr);
       fd = accept(s, (struct sockaddr *)&addr, &namelen);
       if (fd < 0) {
	   perror("X11/NeWS:");
	   return(-1);
       } else switch (addr.generic.sa_family) {
	   case AF_UNSPEC:
	   case AF_UNIX:
	   if (verbose)
	       (void) fprintf(stderr,
		   "accept(%d, 0x%x, %d) => fd %d len %d [%d,%s]\n",
		   s, &addr, sizeof addr, fd, namelen, addr.nuxi.sun_family,
		   addr.nuxi.sun_path);
	   break;
	   case AF_INET:
	   break;
	   default:
	   (void) fprintf(stderr,
		   "Bad address family %d\n", addr.generic.sa_family);
	   break;
       }
       if (fd >= maximum_fd)
	   maximum_fd = fd + 1;
       
       if (fcntl(fd, F_SETFD, 1) < 0)
	   perror("fcntl: accept_connect setfd");
       make_async(fd);
       return(fd);
    }
}



/*
 * REMIND: The server still doesn't handle time overflow.  If the time of
 * day overflows a 32-bit frace (about 49 days), the server gets unstable.
 */
fract
currenttime(tv)
    struct timeval *tv;
{
    fract           ret;
    struct timeval  now;
    long            sec, usec;
    int             gettime;
    static struct timeval  last_timeval_delta;

    /*
     * are we getting the time or just converting it?
     */
    gettime = (tv == (struct timeval *) 0);

    if (gettime) {
	tv = &now;
	if (gettimeofday(tv, (struct timezone *) 0) < 0)
	    perror("gettimeofday");
    }

    /* calculate the fract time given the timeval */
    sec = tv->tv_sec - startup_time.tv_sec;
    usec = tv->tv_usec - startup_time.tv_usec;
    if (usec < 0) {
	usec += 1000000;
	sec -= 1;
    }
    ret = TV_TO_TIME(sec, usec);

    /*
     * don't perform time adjustments when converting time.  This
     * could lead to race conditions.
     */
    if (gettime) {
	/*
	 * if this is true, then the time of day just took a
	 * leap into the past.  Change our base timestamp
	 * in this case, and recalculate the currenttime.
	 */
	if (ret < last_cached_currenttime) {
	    startup_time.tv_sec = tv->tv_sec  - last_timeval_delta.tv_sec;
	    startup_time.tv_usec = tv->tv_usec - last_timeval_delta.tv_usec;
	    ret = last_cached_currenttime;
	}
	last_timeval_delta.tv_sec = sec;
	last_timeval_delta.tv_usec = usec;
	last_cached_currenttime = ret;
    }

    return (ret);
}



#ifdef DEBUG
static int PrintEventCodeIsOn = 0;

PrintEventCode(se, normal)
struct inputevent *se;
int normal;
{
	if (!PrintEventCodeIsOn)
	    return;
	
	(void) printf("in_interupt = %d, Time = (%d, %d), Event = ",
		normal, se->ie_time.tv_sec, se->ie_time.tv_usec);
	switch (se->ie_code) {
		case LOC_MOVE:
			(void) printf("LOC_MOVE (%d, %d)\n", se->ie_locx, se->ie_locy);
			break;
		case MS_LEFT:
			(void) printf("MS_LEFT (%s)\n", (se->ie_flags & IE_NEGEVENT) ?
				"up" : "down");
			break;
		case MS_MIDDLE:
			(void) printf("MS_MIDDLE (%s)\n", (se->ie_flags & IE_NEGEVENT) ?
				"up" : "down");
			break;
		case MS_RIGHT:
			(void) printf("MS_RIGHT (%s)\n", (se->ie_flags & IE_NEGEVENT) ?
				"up" : "down");
			break;
		default:
			if (se->ie_code <= META_LAST)
				(void) printf("KEY = %d (%s)\n", se->ie_code,
					(se->ie_flags & IE_NEGEVENT) ? "up" : "down");
			else
				(void) printf("default\n");
			break;
		case LOC_WINENTER:
			(void) printf("LOC_WINENTER\n");
			break;
		case LOC_WINEXIT:
			(void) printf("LOC_WINEXIT\n");
			break;
		case KBD_REQUEST:
			(void) printf("KBD_REQUEST\n");
			break;
		case KBD_USE:
			(void) printf("KBD_USE\n");
			break;
		case KBD_DONE:
			(void) printf("KBD_DONE\n");
			break;
		case 0:
			(void) printf("NULL\n");
			break;
	}

}
#endif


/*
 * See if there is any input pending on any of the screens
 */
static int
input_for_screen()
{
    int i;
    SCREENINFO *screens;

    screens = displayInfo.screens;
    for (i = 0; i < displayInfo.numScreens; i++) {
	if (sv_input_for_screen(screens[i]))
	    return TRUE;
    }
    return FALSE;
}

static int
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


static void
ReadEvents()
{

    struct inputevent *ip, *limit;
    register int n, num_e;
    SCREENINFO screen;
    int screenfd;
    int again = 1;
    int check_kbdtrans, kbdtrans_wanted;
    int i;
    int readmax;
    struct inputevent *next_sv_event();

#ifdef DEBUG
    if (PrintEventCodeIsOn)
    printf("ReadEvents\n");
#endif

    /*
     * Try to read events from each screen fd.
     */
    while (again) {
	again = 0;
	for (i=0; i<displayInfo.numScreens; i++) {
#ifdef DEBUG
	    static struct timeval lasttimeval;
	    static short lasttimevalcode;
#endif

	    screen = displayInfo.screens[i];
	    screenfd = osprivate(screen)->fd;

	    readmax = (INPBUFSIZE - xnews_wsq.wsq_last);
	    while ((readmax--) && (ip = next_sv_event(screen))) {
#ifdef DEBUG
		if (PrintEventCodeIsOn
			&& timercmp(&lasttimeval, &ip->ie_time, >))
		    printf("XNeWS: ReadEvents: timestamp ordering between %d and %d\n",
			lasttimevalcode, ip->ie_code);
		lasttimeval = ip->ie_time;
		lasttimevalcode = ip->ie_code;
		PrintEventCode(ip, 1);
#endif

		/*
		 * Weed out events that we don't really want to see.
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
		     * Quickly redraw the cursor while we are in the SIGIO.
		     */
		    update_cursor(screen, ip);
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
#ifdef DEBUG
		    if (PrintEventCodeIsOn && !osprivate(screen)->sun_ms_focus)
			printf("XNeWS: ReadEvents: LOC_WINEXIT sun_ms_focus\n");
#endif

		    /*
		     * SunView will happily generate bogus x and y coordinates
		     * for LOC_WINEXIT and KBD_DONE events. We need to do
		     * what it should have done already -- constrain the
		     * coordinates to the size of the screen.
		     *
		     * REMINDJDN
		     * This doesn't work quite right for OVERSCAN but then
		     * neither does osi_constraintocanvas(). This code assumes
		     * the right and bottom edges of the X11 "screen" are flush
		     * against the SunView root window.
		     */
		    assert(is_a_real_exit(screen, ip));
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
#ifdef DEBUG
		    if (PrintEventCodeIsOn
				&& osprivate(screen)->sun_ms_focus != 0)
			printf("XNeWS: ReadEvents: LOC_WINENTER sun_ms_focus\n");
#endif
		    osprivate(screen)->sun_ms_focus = 1;
		    again = 1;
		    break;

		case KBD_REQUEST:
		    again = 1;
		    break;

		case KBD_DONE:
#ifdef DEBUG
		    if (PrintEventCodeIsOn && !osprivate(screen)->sun_kbd_focus)
			printf("XNeWS: ReadEvents: KBD_DONE sun_kbd_focus\n");
#endif

		    /*
		     * SunView will happily generate bogus x and y coordinates
		     * for LOC_WINEXIT and KBD_DONE events. We need to do
		     * what it should have done already -- constrain the
		     * coordinates to the size of the screen.
		     *
		     * REMINDJDN
		     * This doesn't work quite right for OVERSCAN but then
		     * neither does osi_constraintocanvas().
		     */
		    assert(is_a_real_exit(screen, ip));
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
#ifdef DEBUG
		    if (PrintEventCodeIsOn
				&& osprivate(screen)->sun_kbd_focus != 0)
			printf("XNeWS: ReadEvents: KBD_USE sun_kbd_focus\n");
#endif
		    check_kbdtrans = 1;
		    osprivate(screen)->sun_kbd_focus = 1;
		    again = 1;
		    break;
		}

		/*
		 * Sort the event into our xnews workstation input queue.
		 *
		 * REMINDJDN
		 * For now just cheat and append it to the array.
		 */
		xnews_wsq.wsq_events[xnews_wsq.wsq_last].wsqn_event = *ip;
		xnews_wsq.wsq_events[xnews_wsq.wsq_last++].wsqn_screen = screen;
	    } /* for each event */
	} /* for each screen */
		win_release_event_lock(screenfd);
    } /* while (again) */

    if (check_kbdtrans) {
	kbdtrans_wanted = !this_server_has_kbd_focus();
#ifdef DEBUG
	if (PrintEventCodeIsOn)
	    printf("Translation switched %s\n", kbdtrans_wanted ? "ON" : "OFF");
#endif
	if (kbdtrans_wanted) {
	    if (!osi_setkeyboardtranslation(NORMAL_KEYBOARD))
		perror("osi_setkeyboardtranslation: ReadEvents");
	} else {
	    if (!osi_setkeyboardtranslation(UNENCODED_KEYBOARD))
		perror("osi_setkeyboardtranslation: ReadEvents");
	}
	xnews_wsq.wsq_kbdtrans = kbdtrans_wanted;
    }

    if (xnews_wsq.wsq_last)
	xnews_input_outstanding = 1;
}

EventsHaveSelected(in_interrupt)
int in_interrupt;
{

    register struct xnews_wsq_node *ep;
    static int start_pt;
    int buffer_full;
    int i, last;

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
    if (!buffer_full && (in_interrupt || input_for_screen()))
	ReadEvents();

    if (!in_interrupt && xnews_wsq.wsq_last > 0) {
	/*
	 * Walk through our xnews workstation input queue and
	 * process the events.
	 */
	last = xnews_wsq.wsq_last;
	for (i=0; i < last; i++) {
	    ep = &xnews_wsq.wsq_events[i];
	    ProcessInputEvent(&ep->wsqn_event, ep->wsqn_screen);
	}

	/*
	 * Reset the input queue to empty.
	 */
	xnews_wsq.wsq_last = 0;

	xnews_input_outstanding = 0;
    }

    in_event_handling = 0;
}


static void
sun_enter_news_region(screen, x, y, time)
    SCREENINFO screen;
    short x, y;
    fract time;
{
    REF ev;
    struct corpus *b;

        /* Do fullblown mouse/cursor tracking. */
        sun_enable_pick_input();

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
              for (i = 0, pcmap = cmaps; i < ncmaps; i++, pcmap++)
                  osi_update_colors(*pcmap);
          }

          DEALLOCATE_LOCAL(cmaps);
        } 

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

    return;
}

static void
sun_exit_news_region(x, y, time)
    short x, y;
    fract time;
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

static
ProcessInputEvent(se, screen)
    struct inputevent *se;
    SCREENINFO screen;
{
    REF ev;
    register struct corpus *b;
    register int    code;
    register enum {
	unknown, keystroke, motion
    }		    class;
    struct object   name;
    int se_x, se_y;

    switch (se->ie_code) {
    case LOC_MOVE:
	PrintEventCode(se, 0);
	class = motion;
	name = motion_keyword;
	break;
    case MS_LEFT:
	PrintEventCode(se, 0);
	name = but1_keyword;
	class = keystroke;
	break;
    case MS_MIDDLE:
	PrintEventCode(se, 0);
	name = but2_keyword;
	class = keystroke;
	break;
    case MS_RIGHT:
	PrintEventCode(se, 0);
	name = but3_keyword;
	class = keystroke;
	break;
    default:
	PrintEventCode(se, 0);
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
	/*
	 * if eventq_last_* != last_ptr_* then there is a delta event in the q
	 *
	 * REMINDJDN
	 * This code is garbage. We should remove it and just fall down
	 * to the same code that's used for LOC_MOVE's. As it is we are
	 * failing to constrain the LOC_WINENTER motion event to a
	 * grab confineto window. I wanted to change this during the
	 * pre-fcs code freeze was the change was declined.
	 */
	PrintEventCode(se, 0);
 	se_x = se->ie_locx +
	    canvas_get_x((RCANVAS) entity_addr(cs_sceneroot(screen)));
	se_y = se->ie_locy +
	    canvas_get_y((RCANVAS) entity_addr(cs_sceneroot(screen)));
	eventq_last_x = se_x - last_ptr_x + eventq_last_x;
	eventq_last_y = se_y - last_ptr_y + eventq_last_y;
	last_ptr_x = se_x;
	last_ptr_y = se_y;

	cs_movecursor(last_ptr_x, last_ptr_y);

	sun_enter_news_region(screen, se_x, se_y, currenttime(&se->ie_time));

	/*
	 * generate a motion event to simulate warping
	 */
	se_x = 0;
	se_y = 0;
	class = motion;
	name = motion_keyword;
	goto make_event;
    case LOC_WINEXIT:
	PrintEventCode(se, 0);
 	se_x = se->ie_locx +
	    canvas_get_x((RCANVAS) entity_addr(cs_sceneroot(screen)));
	se_y = se->ie_locy +
	    canvas_get_y((RCANVAS) entity_addr(cs_sceneroot(screen)));
        sun_exit_news_region(se_x, se_y, currenttime(&se->ie_time));
	goto done;
    case KBD_REQUEST:	/* ignore; a KBD_USE will follow immediately */
	PrintEventCode(se, 0);
	goto done;
    case KBD_USE:
	PrintEventCode(se, 0);
	goto done;
    case KBD_DONE:
	PrintEventCode(se, 0);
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
	if (sx != se_x || sy != se_y)
	    win_setmouseposition(osprivate(screen)->fd,
		sx - cs_xrelpos(cs_sceneroot(screen)),
		sy - cs_yrelpos(cs_sceneroot(screen)));
	se_x = sx; se_y = sy;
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
	if (sx != se_x || sy != se_y)
	    win_setmouseposition(osprivate(screen)->fd,
		sx - cs_xrelpos(cs_sceneroot(screen)),
		sy - cs_yrelpos(cs_sceneroot(screen)));
	  se_x = sx; se_y = sy;
      }
#endif	OVERSCAN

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
    b->corpus.event.time = currenttime(&(se->ie_time));
    if (b->corpus.event.time <= last_delivered_event_time)
        b->corpus.event.time = last_delivered_event_time + 1;
    last_delivered_event_time = b->corpus.event.time;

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
    SCREENINFO screen;

    screen = displayInfo.screens[0];

    /* timervalue is in ms -- as a fract, 1 == 65.536 seconds  */
    if (currentenvironment[keybd].type != keyboard_type)
      timev.tv_usec = DEFAULT_BELL_DURATION * 1000;
    else 
      timev.tv_usec = currentenvironment[keybd].env.keybd.bell_duration * 1000;
    timev.tv_sec = 0;

    win_bell(osprivate(screen)->fd, timev, 0);
    return;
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


char *
osi_getenv(name)
    register char *name;
{
    char        *result;

    result = getenv(name);

    return result;
}

int
osi_putenv(name, value)
    register char *name;
    register char *value;
{
    register char *buf;

    buf = (char *) palloc(server_pool, (strlen(name) + strlen(value) + 2));
    if (buf == NULL)
        return 1;

    (void) sprintf(buf, "%s=%s", name, value);

    if (putenv(buf) != 0) {
        pfree(buf);
        return 1;
    }

    return 0;
}


#ifndef X_UNIX_PATH
#define X_UNIX_PATH "/tmp/.X11-unix/X"
#endif /* X_UNIX_PATH */


char *
osi_getsocketlocaladdress(psfile, fname, buf)
    PSFILE *psfile;
    char *fname;
    char *buf;
{
    register int fd;
    union genericaddr addr;
    int namelen;

    if (psfile == 0)
        return NULL;

    fd = psio_fileno(psfile);

    bzero((char *) &addr, sizeof addr);

    namelen = sizeof addr;

    if (getsockname(fd, (struct sockaddr *) &addr, &namelen) < 0)
        return NULL;

#ifdef  notdef
    /*
     * XXX in SunOS4.0 and previous,  there are bugs in getsockname().
     * When Bug ID 1010414 is fixed,  enable this code.  Until then this
     * doesn't really work on Unix domain sockets.
     */
    switch (addr.generic.sa_family) {
    case AF_INET:
        if (hlist_pntr) {
            (void) sprintf(buf, "%u.%u;%s",
                    *(int *) hlist_pntr->h_addr,
                    addr.sin_port,
                    hlist_pntr->h_name);
        } else {
            (void) sprintf(buf, "%u.%u;localhost",
                  addr.internet.sin_addr.s_addr, addr.internet.sin_port);
        }
        return buf;

    case AF_UNSPEC:
    case AF_UNIX:
        return addr.nuxi.sun_path;

    default:
        return NULL;
    }
#else
    if (addr.generic.sa_family == 0 || addr.generic.sa_family == AF_UNIX) {
        /*
         * This is horrible.  We cannot get the path from the socket,  so
         * the best we can do is to return what we think the answer should
         * be to support X11.  We assume DISPLAY is "unix:0".
	 */
        int i;
        int n;

        n = strlen(fname) - 8;

        if (n < 0)
            n = 0;

        for (i=0; i<=n; i++) {
            buf[i] = fname[i+8];
        }

        return buf;
    } else {
        if (hlist_pntr) {
            (void) sprintf(buf, "%u.%u;%s",
                    ntohl(*(unsigned long *)hlist_pntr->h_addr),
                    ntohs(addr.internet.sin_port),
                    hlist_pntr->h_name);
        } else {
            (void) sprintf(buf, "%u.%u;localhost",
                    ntohl(addr.internet.sin_addr.s_addr),
                    ntohs(addr.internet.sin_port));
        }

        return buf;
    }
#endif
}


char *
osi_getsocketpeername(ps_file)
    PSFILE *ps_file;
{
    register int fd;

    if (ps_file == 0)
        return NULL;

    fd = psio_fileno(ps_file);

    if (psio_dnimode(ps_file)) {
        OpenBlock opblk;

        /* shouldn't block.  asyncronous i/o was set for this reason */

        if (ioctl(fd, SES_GET_AI, &opblk) < 0)
            return NULL;

        return opblk.op_node_name;
    } else {
        union genericaddr addr;
        int namelen;
        register struct hostent *h;
        char inetaddr[30];

        namelen = sizeof addr;

        bzero((char *) &addr, sizeof addr);

        if (getpeername(fd, (struct sockaddr *) &addr, &namelen) < 0)
            return NULL;

#ifdef  notdef
        /*
         * XXX in SunOS4.0 and previous,  there are bugs in getpeername().
         * When Bug ID 1010414 is fixed,  enable this code.  Until then this
         * doesn't really work on Unix domain sockets.
         */
        switch (addr.generic.sa_family) {
        case AF_INET:
            h = gethostbyaddr(&addr.internet.sin_addr,
                sizeof addr.internet.sin_addr,
                addr.internet.sin_family);

            if (h == NULL)
                return NULL;

            return h->h_name;

        case AF_UNSPEC:
        case AF_UNIX:
	    /*
             * The next line might give more useful semantics!
             * return addr.nuxi.sun_path;
             */
            return my_hostname;

        default:
            return NULL;
        }
#else
        if (addr.generic.sa_family == 0
                || addr.generic.sa_family == AF_UNIX) {
            /*
             * This is horrible.  We cannot get the path from the socket,  so
             * the best we can do is to return what we think the answer
             * should be to support X11.  We assume that this primitive is
             * used only to support authentication......
             */
            return my_hostname;
        } else {
            int i;
            char *h_name = 0;

            strcpy(inetaddr, inet_ntoa(addr.internet.sin_addr));
            for (i = 0; (i < next && i < MAX_ENTRIES); i++) {
                if (strcmp(hosts_cache[i].inet_num, inetaddr) == 0) {
                    h_name = hosts_cache[i].name;
                    break;
                }
            }
            if (!h_name) {
                if ((h = gethostbyaddr((char *) &addr.internet.sin_addr,
                                       sizeof addr.internet.sin_addr,
                                       addr.internet.sin_family)) == 0)
                    return NULL;

                strcpy(hosts_cache[next].inet_num, inetaddr);
                strcpy(hosts_cache[next].name, h->h_name);

                if (next < (MAX_ENTRIES - 1)) {
                    next++;
                } else {
                    for (i = 0; i < next; i++) {
                        bcopy((char *) &(hosts_cache[i + 1]),
                              (char *) &(hosts_cache[i]),
                              sizeof(struct hosts_entry));
                    }
                }

                h_name = h->h_name;
            }

            return h_name;
        }
#endif
    }
}


char *
osi_getlocalhostname(index)
    int index;
{
    if (index == 0) {
        return hlist_pntr->h_name;
    } else if (index > 0) {
        return hlist_pntr->h_aliases[index-1];
    } else {
        return NULL;
    }
}


#ifdef notdef
extern char **environ;

static
/*
 * Enumerate all the directories in the font path and push the names of all
 * font family files onto the PostScript stack.  Font family files are
 * identified by their extension: .ffam, .ffa or .ff
 */
enumeratefontdicts(ee)
    register struct execution_environment *ee;
{
    extern char *cs_fontpath();
    register char *p,
               *s,
               *d;
    for (s = cs_fontpath(); *s; s = p + 1) {
	char        buf[300];
	DIR        *dir;
	register struct direct *ent;
	d = buf;
	p = s;
	while (*p != ':' && *p)
	    *d++ = *p++;
	if (d == buf)
	    *d++ = '.';
	*d++ = 0;
	if (dir = opendir(buf)) {
	    while (ent = readdir(dir)) {
		register    n = ent->d_namlen;
		char        fullname[300];
		register char *ffs;
		d = &ent->d_name[n];
		while (--n >= 0 && *--d != '.');
		if (n < 0 || ent->d_namlen - n < 3 || ent->d_namlen - n > 5)
		    continue;
		for (ffs = ".ffam"; n < ent->d_namlen; n++)
		    if (*d++ != *ffs++)
			break;
		if (n != ent->d_namlen)
		    continue;
		if (ee->optop >= ee->overflow && grow_stack(ee, 1) < 0) {
		    ee->error_code = stackoverflow_error_code;
		    closedir(dir);
		    return;
		}
		(void) sprintf(fullname, "%s/%.*s", buf, ent->d_namlen, ent->d_name);
		new_composite(current_pool, ee->optop++,
			      string_type, strlen(fullname), fullname, nulldict);
	    }
	    closedir(dir);
	}
	if (*p == 0)
	    return;
    }
}
#endif


/*
 * mmap_sharedfile - mmap the given absolute filename for memlen number
 * of bytes rounded to page boundary.  File will be mapped R/W.
 * Caller should check for validity of returned pointer.
 */

char *
mmap_sharedfile(absfn, memlen)
    char *absfn;
    int memlen;
{    
    struct stat statbuf;
    char *buf;
    register int wtemp, fd; 
    register int pagesize;
    static char ar[] = {0x0};
 
    pagesize = getpagesize();
    memlen = pagesize * ((memlen + pagesize - 1) / pagesize);
 
    if ((fd = open(absfn, O_RDWR, 0666)) < 0)
        return((char *)-1);
    /* check out the filesize, extend if needed */
    if (stat(absfn, &statbuf))
        return((char *)-1);
    if (statbuf.st_size < memlen) {
        wtemp = lseek(fd, (off_t)(memlen-1), L_SET);
        if (wtemp == -1) {
            close(fd);
            return((char *)-1);
        }
        if (write(fd, ar, 1) != 1) {
            close(fd);
            return((char *)-1);
        }
    }
 
    /* Map the file pages */
    buf = (char *)mmap((caddr_t)0, memlen, PROT_READ|PROT_WRITE,
            MAP_SHARED, fd, (off_t)0);
    close(fd);
    return(buf);
}


/*
 * unmap_sharedfile - munmap the given pointer for memlen number of
 * bytes rounded to page boundary.  Caller should check for return
 * value.
 */

int
unmap_sharedfile(buf, memlen)
    caddr_t buf;
    int memlen;
{
    register int pagesize;

    pagesize = getpagesize();
    memlen = pagesize * ((memlen + pagesize - 1) / pagesize);
 
    if (msync(buf, memlen, MS_INVALIDATE) < 0)
        return(-1);
    if (munmap(buf, memlen) < 0)
        return(-1);

    return(0);
}

/* OSI specific clean executed just before NeWS exits */
restore_keyboard()
{
    register    i;
    RASTER	raster;

    if (!displayInfo.numScreens)
	return;
    if (this_server_has_kbd_focus()
		&& !osi_setkeyboardtranslation(NORMAL_KEYBOARD))
	perror("osi_setkeyboardtranslation: restore_keyboard");

    raw_keyboard = 0;

    for (i=0; i< displayInfo.numScreens;i++) {
	SCREENINFO screen = displayInfo.screens[i];
        raster = screen->display;
	
	/* clear the screen to zero */
	Set_Context(screen->scratchgc, CTX_RASTER, raster);
	Clear_Context(screen->scratchgc);
	
	/* restore screen's colormap to pre-xnews values */
	if (osprivate(screen)->sunCreatedRoot) {
		/* 
		** directly pound the hardware - no need to inform window driver
		** because we're about to destroy the screen.
		*/
		Set_Raster(raster, RAS_WIN_FD, -1);

		/* FIXME: KLUDGE: this doesn't work yet */
#ifdef NOTYET
		osi_update_shapes_cmap (raster, shapes_cmap[screen->myNum], 
			saved_cms[i].cms_size, saved_cmap[i].cm_red, 
			saved_cmap[i].cm_green, saved_cmap[i].cm_blue);
#endif NOTYET
	} else
		/* 
		** still running a Sunview desktop--still cooperate with 
		** window driver 
		*/
		win_setcms(osprivate(screen)->fd, &saved_cms[i], &saved_cmap[i]);

	if (osprivate(screen)->sunCreatedRoot &&
	    win_getlink(osprivate(screen)->fd, WL_TOPCHILD)
	    != WIN_NULLLINK) {
	/*
	 * Destroy screen sends SIGTERMs to all existing windows and wouldn''t
	 * let any windows install themselves in the window tree. Calling
	 * process of win_screendestroy is spared SIGTERM.
	 */
	    (void) win_screendestroy(osprivate(screen)->fd);
	}
    }
}

#ifndef DEBUG
/* ARGSUSED */
static void
CatastrophicSignalHandler(sig, code, scp)
	int sig;
	int code;
	struct sigcontext *scp;
{
    /*
     * REMIND: string in this function really should be in read-only text.
     */
    char *errmsg1 = "\nXNeWS:  internal error detected (";
    char *errmsg2 = ").\n\tReport this problem to a knowledgeable person.\n";

    restore_keyboard();

    write(2, errmsg1, strlen(errmsg1));
    switch (sig) {
    case SIGBUS: write(2, "SIGBUS", 6); break;
    case SIGSEGV: write(2, "SIGSEGV", 7); break;
    }
    write(2, errmsg2, strlen(errmsg2));

    abort();
    exit(1);
}

#endif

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
#endif /* NEWSPLATE */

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
    scr->ospriv = (char *) palloc(server_pool, sizeof(struct sunwin));
    bzero(scr->ospriv, sizeof(struct sunwin));
    osprivate(scr)->fd = -1;
}

static int
sun_open_kbd_fd()
{
    int kbd_fd;
    char *kb;
    char *keyboard_name;

    kb = getenv("KEYBOARD");
    keyboard_name = kb ? kb : DEFAULTKBDDEV;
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


/* ARGSUSED */
static void
SIGTERMHandler(sig, code, scp)
	int sig;
	int code;
	struct sigcontext *scp;
{
    restore_keyboard();
    exit(0);
}

/* ARGSUSED */
static void
SIGHUPHandler(sig, code, scp)
	int sig;
	int code;
	struct sigcontext *scp;
{
#ifdef DEBUG
	write(2, "XNeWS: SIGHUP signal received\n", 30);
#endif
/*
 * REMIND - xdm(1) requires that upon receipt of this signal the server
 * reset itself, by killing all clients and freeing all client allocated
 * server side objects.
 * This needs to be done before xdm will be truely useful.
 */
}

/*
 * this is used by xdm(1) to know that the server is ready for clients
 * to connect.  There is a systemdict operator called 'signalready' which
 * is used to call this.
 */
void
osi_signal_ready_for_connections()
{
    /*
     * If SIGUSR1 was set to SIG_IGN when the server started,
     * assume that either, the parent process is ignoring SIGUSR1
     * or the parent process is expecting a SIGUSR1 when the server
     * is ready to accept connections.
     * In the first case, the signal will be harmless,
     * in the second case, the signal will be quite useful. (xdm)
     */
    int ParentProcess = getppid();
    void (*oldsig)() = signal(SIGUSR1, SIG_IGN);

    if (oldsig == SIG_IGN)
	if (ParentProcess > 0)
	    kill(ParentProcess, SIGUSR1);
}


/*
 * Acquire ownership of the /dev/win? devices. This is
 * a security hack for SunOS 4.1. This code is borrowed
 * from SunView.
 */
sv_acquire()
{
	union wait status;
#define SV_ACQUIRE	"/usr/bin/sunview1/sv_acquire"

	/*
	 * If it's not there then this must not be
	 * an OS release that needs it (4.1 SunOS).
	 * Anyway, it's gonna fail so just skip trying to start it.
	 */
	if (access(SV_ACQUIRE, X_OK) == -1)
		return;
        switch (vfork()) {
            case -1:            /* ERROR */
                (void)fprintf(stderr, "XNeWS: sv_acquire: Fork failed.\n");
                _exit(1);

            case 0:             /* CHILD */
                (void)execl(SV_ACQUIRE, "sv_acquire", "0", "256", "240", 0);
                /* should not return */
                (void)fprintf(stderr, "XNeWS: exec for sv_acquire failed\n");
                _exit(1);

            default:            /* PARENT */
                /* do nothing */
                break;
        }
        (void)wait(&status);    /* child dies after changing 16 */
 
        if (status.w_retcode != 0) {
            (void)fprintf(stderr, "XNeWS: failed to set ownership of win devices\n");
            exit(1);
        }
}

initialize_sunOSI()
{
    news_pid = getpid();
    raw_keyboard = 0;
    {
	long delay;
	char *ds;
	ds = getenv("KIOCTRANS_DELAY");
	if (ds)
	    delay = atol(ds) * 1000;
	else
	    delay = 750000;
        kbd_ioctl_delay = TV_TO_TIME(0,delay);
    }
    kbd_ioctl_time = currenttime((struct timeval *)0);
    init_scene_clipping_matrix();
    sun_cursor_zone = 11;	/* 16 is safest, but 11 is pragmatic.  The 11
				 * comes from 16 (max cursor height) minus 5
				 * (tool border width) */
    sv_acquire();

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
    up_keyword =         new_name_from_str("UpTransition");
    down_keyword =       new_name_from_str("DownTransition");
    sunwindowenter =     new_name_from_str("SunWindowEnter");
    sunwindowexit =      new_name_from_str("SunWindowExit");

    if ((int) signal(SIGCHLD, reaper) < 0)
	perror("signal: SIGCHLD");
    if ((int) signal(SIGPIPE, SIG_IGN) < 0)
	perror("signal: SIGPIPE");
    if ((int) signal(SIGFPE, SIG_IGN) < 0)
	perror("signal: SIGFPE");

#ifndef DEBUG
    if ((int) signal(SIGBUS, CatastrophicSignalHandler) < 0)
	perror("signal: SIGBUS");
    if ((int) signal(SIGSEGV, CatastrophicSignalHandler) < 0)
	perror("signal: SIGSEGV");
#endif

    if ((int) signal(SIGTERM, SIGTERMHandler) < 0)
	perror("signal: SIGTERM");

    if ((int) signal(SIGHUP, SIGHUPHandler) < 0)
	perror("signal: SIGHUP");

    if (gethostname(my_hostname, sizeof my_hostname) < 0)
	perror("gethostname");
    my_hostname[sizeof my_hostname - 1] = 0;
    
    /* fill hosts <-> inet addr cache */
    {
      struct sockaddr_in addr;
      
      hlist_pntr = gethostbyname("localhost");
      if (hlist_pntr != NULL) {
        bcopy((char *) hlist_pntr->h_addr, (char *)&addr.sin_addr,
	    (int)hlist_pntr->h_length);
        strcpy(hosts_cache[next].inet_num,inet_ntoa(addr.sin_addr));
        strcpy(hosts_cache[next++].name, hlist_pntr->h_name);
      }

      hlist_pntr = gethostbyname(my_hostname);
      if (hlist_pntr != NULL) {
	bcopy((char *) hlist_pntr->h_addr, (char *)&addr.sin_addr,
	    (int)hlist_pntr->h_length);
	strcpy(hosts_cache[next].inet_num,inet_ntoa(addr.sin_addr));
	strcpy(hosts_cache[next++].name, hlist_pntr->h_name);
      }
    }
}

/*
 * This routine is only necessary because of a bug in sunwindows
 * where occassionally sunwindows will report a LOC_WINEXIT from
 * the screen when the pointer is jammed against the right or the
 * bottom edge of the screen.  
 * 
 * LOC_WINEXIT should only be reported if the pointer is at(or beyone) the 
 * edge of the screen and if there is an adjacent screen to that side
 * of the screen.  Furthermore, LOC_WINEXIT should be reported if there
 * is a SunView tool w/in the same screen, and the pointer moves into
 * the SunView tool.  
 * 
 * This routine tries to simulate these effects.
 */
static int
is_a_real_exit(screen, e)
SCREENINFO screen;
struct inputevent	*e;
{
    int		real_exit = 0;
    
    if (e->ie_locx >= screen->width) {
	if (there_is_neighbor(screen, SCR_EAST)) {
	    real_exit = 1;
	} else {
	    real_exit = 0;
	}
    } else if (e->ie_locy >= screen->height) {
	if (there_is_neighbor(screen, SCR_SOUTH)) {
	    real_exit = 1;
	} else {
	    real_exit = 0;
	}
    } else {
        /*
	 * LOC_WINEXIT is reported when the pointer is w/in the current
	 * screen(there is a SunView program on this screen), or if the
	 * pointer is to the WEST or to the NORTH of the screen.  In
	 * all these cases, LOC_WINEXIT should be allowed
	 */
	real_exit = 1;
    }
    return real_exit;
}



/*
 * return 1 if there is an adjacent screen to the "direction" of the
 * current screen. 0 otherwise.
 */
static int
there_is_neighbor(screen, direction)
SCREENINFO screen;
int	 direction;
{
    int	 neighbors[SCR_POSITIONS];

    win_getscreenpositions((osprivate(screen))->fd, neighbors);
    if (neighbors[direction] != WIN_NULLLINK) {
	return 1;
    } else {
	return 0;
    }
}

static void
update_cursor(screen, eventp)
SCREENINFO screen;
struct inputevent	*eventp;
{
    int		x = eventp->ie_locx,
    		y = eventp->ie_locy;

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
	  x = sx; y = sy;
      }
#endif	OVERSCAN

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



/*
** source for svenv_ttysw_getparms is ttysw_saveparms and we_setptyparms 
** from the suntool library: 
** "@(#)ttysw_stty.c 10.5 86/09/03 Copyr 1983 Sun Micro";
*/

#define	SVENV_TTYPARMSLEN	120

/*
** Determine information about ttyfd tty settings and put
** info in output string.
*/

static void
svenv_ttysw_getparms (ttyfd, str)
int         ttyfd;
char	    *str;

{
    int         ldisc,
                localmodes;
    struct sgttyb mode;
    struct tchars tchars;
    struct ltchars ltchars;
    
    /*
     * Get line discipline.
     */
    (void) ioctl(ttyfd, TIOCGETD, (caddr_t) &ldisc);
    /*
     * Get tty parameters
     */
    (void) ioctl(ttyfd, TIOCGETP, (caddr_t) &mode);
    /*
     * Get local modes
     */
    (void) ioctl(ttyfd, TIOCLGET, (caddr_t) &localmodes);
    /*
     * Get terminal characters
     */
    (void) ioctl(ttyfd, TIOCGETC, (caddr_t) &tchars);
    /*
     * Get local special characters
     */
    (void) ioctl(ttyfd, TIOCGLTC, (caddr_t) &ltchars);
    /*
     * Write environment variable
     */
    /*
     * %c cannot be used to write the character valued fields because they
     * often have a value of \0.
     */
    (void) sprintf(str, "%D,%D,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",
		   ldisc, localmodes, mode.sg_ispeed, mode.sg_ospeed, 
		   mode.sg_erase, mode.sg_kill, mode.sg_flags,
		   tchars.t_intrc, tchars.t_quitc, tchars.t_startc,
		   tchars.t_stopc, tchars.t_eofc, tchars.t_brkc,
		   ltchars.t_suspc, ltchars.t_dsuspc, ltchars.t_rprntc,
		   ltchars.t_flushc, ltchars.t_werasc, ltchars.t_lnextc);
}

	
/* 
** Return tty parameters for all terminal emulators that will start.
**
** Note: this is the same for every Sunview client, so we
** only do this once.
*/

static char *
svenv_tty_get_parms ()

{
	static char	ttyparms[SVENV_TTYPARMSLEN];
	static int	got_parms = 0;
        int         	tty_fd;

	/* do only once */
	if (got_parms)
		return ttyparms;
	got_parms = 1;

	if ((tty_fd = open("/dev/tty", O_RDWR, 0)) < 0)
	    (void) svenv_ttysw_getparms(2, ttyparms);	/* Try stderr */
	else {
	    (void) svenv_ttysw_getparms(tty_fd, ttyparms);
	    (void) close(tty_fd);
	}

	return ttyparms;
}


/*
** Return OSI-specific information for the Sunview environment property.
** For servers which support Sunview binary compatibility, this information
** is the following null-terminated strings contatenated together:
** 
** 	name of root window
** 	name of Sunview window manager placeholder window
** 	Tty parameters
**
** For servers which do not support Sunview binary compatibility, NULL
** should be returned.
**
** The string returned should be freed with free().
**
** 1 is returned on success, 0 on failure.
*/

int
osi_svenv_get (screen, str, length)
SCREENINFO	screen;
char		**str;
int		*length;

{
	char	parname[WIN_NAMESIZE];
	char	phname[WIN_NAMESIZE];
	char	*ttyparms, *s;	

        if (!SVBINCOMPAT_SUPPORTED(screen)) {
    	    *str = NULL;
            return 1;
        }

	win_fdtoname(osprivate(screen)->fd, parname);
	win_fdtoname(osprivate(screen)->placeholder_fd, phname);
	ttyparms = svenv_tty_get_parms();

	/* alloc enough for strings and intervening nulls */
	*length = strlen(parname) + strlen(phname) + strlen(ttyparms) + 3;
	if (!(*str = (char *) malloc(*length)))
		return 0;

	/* concatenate strings */
	s = *str;
	(void)strcpy(s, parname);
	s += strlen(parname)+1;
	(void)strcpy(s, phname);
	s += strlen(phname)+1;
	(void)strcpy(s, ttyparms);

	return 1;
}


/*
** Set environment of xnews server so programs run with 'runprogram'
** will work (at least on some screen--the last configured).
**
** The string passed to this routine must be the same one which was
** returned by osi_svenv_get().
*/

#define	SVENV_WE_PLACEHOLDER	"WMGR_ENV_PLACEHOLDER"
#define	SVENV_WE_TTYPARMS	"WINDOW_TTYPARMS"

void
osi_svenv_setserver (envdata)
char	*envdata;

{
	char *s = envdata;

	we_setparentwindow(s);
	s += strlen(s)+1;
        (void) setenv(SVENV_WE_PLACEHOLDER, s);
	s += strlen(s)+1;
   	(void) setenv(SVENV_WE_TTYPARMS, s);
}

#endif
