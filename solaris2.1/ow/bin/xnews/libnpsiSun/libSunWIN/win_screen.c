#ident "@(#)win_screen.c	1.19 92/03/25 LIBSUNWIN SMI"  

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


#include <errno.h>
#include <sys/types.h>
#include <sys/file.h>
#include <sys/time.h>
#include <sys/ioctl.h>
#include <sys/signal.h>
#include <sys/wait.h>
#include <values.h>
#include <ctype.h>
#include <sys/mman.h>			/* pick up _MAP_NEW to test for 4.0 */
#include <cscript/cscript.h>
#include <cscript/cs_screene.h>
#include <graphics/di/mpg.h>		/* MPG_PREP_ALL */

/* XXX this is the best way I know to do this, right now
needs to be fixed correctly after beta*/
#define PATH_FUNC void *
#define RND_FUNC void *
#include <graphics/sh_RAS.h>
#include <sh_SCR.h>
#include <graphics/sh_scr_dev.h>
/* end XXX */

#if defined(SYSV) && defined(sun)
#include <sys/fbio.h>
#include <sys/kbd.h>
#include <sys/kbio.h>

#include <fcntl.h>
#include <sys/filio.h>
#include <termio.h>
#include <sys/ttold.h>
#include <unistd.h>
#else
#include <sun/fbio.h>
#include <sundev/kbd.h>
#include <sundev/kbio.h>
#endif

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

#include <npsiSun/sunosi.h>

#define	SCR_DEFAULTROOTDEV	"/dev/win0"

#ifndef	SHOW_HORIZ_HAIR	/* Stolen from sunwindow/cursor_impl.h (private) */
#define SHOW_HORIZ_HAIR         0x00000004
#define SHOW_VERT_HAIR          0x00000008

#define show_horiz_hair(cursor)         ((cursor)->flags & SHOW_HORIZ_HAIR)
#define show_vert_hair(cursor)          ((cursor)->flags & SHOW_VERT_HAIR)
#endif	SHOW_HORIZ_HAIR

#define SUNWINDOWS_BUFFER_PIXEL_VALUE 0
#define	SVENV_TTYPARMSLEN	120

#define	release_lock(which_lock)	\
	{ \
    		(which_lock)->count = 0; \
    		(which_lock)->pid = 0; \
    		(which_lock)->lock = 0; \
	}

/* return TRUE if lock already taken */
#ifdef SYSV
#define acquire_lock(which_lock)        TRUE
#else
#define	acquire_lock(which_lock)		\
    ((pw_test_set(&(which_lock)->lock)) ? \
	TRUE : ((which_lock)->id++, (which_lock)->count = 1, \
		(which_lock)->pid = news_pid, FALSE))
#endif /* SYSV */

extern int     news_pid;
int	pixwindebug;
extern fd_set   selectable_readfd_set, selectable_exceptfd_set;
extern short	sun_cursor_zone;	/* Zone around any SunWindow */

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
int  sv_setscreenposition();
void osi_lockdevice();
void osi_unlockdevice();
static void osi_singlelockdevice();
static void osi_singleunlockdevice();
static void sun_heavy_lockdevice();
void sun_getwinclip();
int  sun_init_plane_groups();
static void sun_colormap_grabber_sync();


/* External routines */
extern void sun_pause();
extern void sun_resume();
extern void sv_enable_kbd_input();
extern void sv_enable_pick_input();
extern void sun_set_scene_clipping();
extern int  sv_init_color_segs();
extern void sv_setinitiallocation();


int
sv_setscreenposition(neighbor, bourghs)
  int  neighbor[SCR_POSITIONS];
  struct pos_struct  bourghs;
{
  int  j;

	for (j = 0; j < SCR_POSITIONS; j++)
	    if (neighbor[j] != -1)
		neighbor[j] = win_fdtonumber(neighbor[j]);
	(void)win_setscreenpositions(bourghs.fd, neighbor);
}


static void
osi_singlelockdevice(screen)
    SCREENINFO screen;
{
	register Win_lock_block 	*wl;
	register struct sunwin 		*sw;

	if (!screen)
		return;
	/*
	 * Hack to avoid locking if no other SunWindows have been
	 * run on this screen, yet.  If no one has bumped the display
	 * lock count then there are no other windows visible yet.
	 * There is a race condition such that by the time the display
	 * lock count has been bummped, NeWS and SunWindows may have
	 * collided in their access of the screen.  We will have to
	 * see how bad this is in practice.
	 */
	sw = osprivate(screen);
	wl = sw->sun_win_lock;
	if (wl && wl->display.id == 0)
		return;

	/* Bump lock count if already locked */
	if (sw->sun_lockcount) {
		sw->sun_lockcount++;
		return;
	}
	sw->sun_lockcount = 1;

	/*
	 * Don't do shared locking if no lock block or can't get shared
	 * memory mutual exclusion lock.
	 */
	if (!wl || acquire_lock(&wl->mutex))
		goto Syscall_lock;

	/* See if can do light-weight lock */
	if (wl->waiting ||
		/* Another process waiting for the lock so let kernel
		 * handle queuing of requests */
	    ((win_lock_display_locked(wl) && wl->display.pid != news_pid)) ||
		/* The display is already locked */
	    win_lock_grabio_locked(wl) || win_lock_data_locked(wl) ||
		/* Grabio & data locks take precedence over display lock */
	    (sw->sun_clipid != wl->clip_ids[sw->sun_winnum]) ||
		/* Clip data out-of-date */
	    wl->go_to_kernel ||
		/* General kernel hook to by-pass shared locking */
	    show_horiz_hair(&wl->cursor_info.cursor) || 
	    show_vert_hair(&wl->cursor_info.cursor))
		/* We don't handle cross hairs */
		goto Unwind;

	/* Acquire display lock */
	if (win_lock_display_locked(wl)) {
		/* Already locked, so bump the count */
		wl->display.count++;
	} else if (acquire_lock(&wl->display))
		/* Locked already (somehow) */
		goto Unwind;
	if (pixwindebug)
		osi_unlockdevice(screen);
	release_lock(&wl->mutex);
	return;
Unwind:
	release_lock(&wl->mutex);
Syscall_lock:
	sun_heavy_lockdevice(screen);
	return;
}



void
sv_lockdevice(screen)
    SCREENINFO screen;
{
	int i;
	SCREENINFO *screens;

	if (screen)
	    osi_singlelockdevice(screen);
	else {
	    screens = displayInfo.screens;
	    for (i = 0; i < displayInfo.numScreens; i++) {
		osi_singlelockdevice(screens[i]);
	    }
	}
	return;
}


static	void
sun_heavy_lockdevice(screen)
    SCREENINFO screen;
{
	struct	winlock winlock;
	register struct sunwin 		*sw;
	int fd;

	/*
	 * check to see if the sunwindow device has been created
	 */
	sw = osprivate(screen);
	fd = sw->fd;
	if (fd < 0)
	    return;

	/*
	 * When a SunWindows window is doing a grabio, but not
	 * collecting mouse motion events (like the prompt package),
	 * the mouse motion is being redirected from the the grabbing
	 * window to it's parent (this is a bug in SunWindows).
	 * The parent is often the NeWS window.
	 * NeWS then reads an event, thus acquiring the event lock.
	 * Unfortunately, NeWS gets stuck in the ioctl below because
	 * the process blocks while waiting for grabio to finish.
	 * This causes the event lock to not be released and the
	 * world to hang for the duration of the event lock timeout
	 * (2 seconds usually or 10 seconds for pre 3.3 users using
	 * click-to-type).  So, we explicitly release the event lock
	 * when we are able to detect a grabio.
	 */
	if (sw->sun_win_lock &&
	    (sw->sun_win_lock->grabio.pid != news_pid))
		win_release_event_lock(fd);

	winlock.wl_rect = sw->sun_wl_rect;
	/*
	 * Set lockcount before actually get lock so that reset knows that
	 * it should unlock if called during the time that this ioctl is
	 * happening.  This is a race condition.
	 * Extra unlocks are fairly harmless (unless you block).
	 */
	werror(ioctl(fd, WINLOCKSCREEN,
		(caddr_t) &winlock), WINLOCKSCREEN);
	if (pixwindebug)
	    werror(ioctl(fd, WINUNLOCKSCREEN,
		   (caddr_t) 0), WINUNLOCKSCREEN);
	/* Get new version of the clipping if out of date */
	if (sw->sun_clipid != winlock.wl_clipid) {
	    struct	rectlist rl_exposed, rl_damaged;
	    struct	winclip winclip_exposed, winclip_damaged;

	    /*
	     * Copy exposed and damaged clip lists from kernel.
	     * rls should be coalesced and sorted uniformly by now.
	     */
	    rl_exposed = rl_damaged = rl_null;
	    sun_getwinclip(fd, &winclip_exposed, &rl_exposed, WINGETEXPOSEDRL);
	    sun_getwinclip(fd, &winclip_damaged, &rl_damaged, WINGETDAMAGEDRL);
	    /* Set root canvas's shape to the exposed area */
	    sun_set_scene_clipping(screen, &rl_exposed);
	    /* sync with colormap grabber clients */
	    sun_colormap_grabber_sync(screen);
	    /* Update clip id and remember what shape set it to */
	    sw->sun_clipid = winclip_exposed.wc_clipid;
	    rl_copy(&rl_exposed, &(sw->sun_rl_latest));
	    /* Clean up */
	    rl_free(&rl_exposed);
	    rl_free(&rl_damaged);
	}
	/* Remember to use a heavy unlock later */
	sw->sun_heavy_unlock = 1;
	return;
}


void
sun_getwinclip(windowfd, winclip, rl, ioctl_number)
	int	windowfd;
	struct	winclip *winclip;
	struct	rectlist *rl;
{
	static	char *rlbuf;	/* Buffer used when copying rl from kernel */
	static	rlbufbytes;	/* Size of rlbuf */
#define	MAXRLBUFBYTES	(100*(sizeof(struct rectnode))+sizeof(struct rectlist))
#define	RLBUFBYTESINC	(10*(sizeof(struct rectnode)))
	int	err;
	extern	char *calloc();

	/* Copy clipping data from kernel */
Again:
	winclip->wc_blockbytes = rlbufbytes;
	winclip->wc_block = rlbuf;
	err = ioctl(windowfd, ioctl_number, (caddr_t) winclip);
	if (err) {
		extern	errno;

#ifdef SYSV
		if (errno == ENOMSG) {
#else
		if (errno == EFBIG) {
#endif SYSV
			if (rlbuf)
				free(rlbuf);
			rlbufbytes += RLBUFBYTESINC;
			rlbuf = calloc(1, (unsigned) rlbufbytes);
			if (rlbufbytes > MAXRLBUFBYTES)
				werror(err, ioctl_number);
			errno = 0;
			goto Again;
		}
		werror(err, ioctl_number);
	} else
		rl_copy((struct rectlist *)(winclip->wc_block), rl);
	/*
	 * Zero rlbuf.  Note: Remove this when fix kernel copyoutrl
	 * bug that doesn't copy out an empty rl right.
	 */
	bzero(rlbuf, rlbufbytes);
}


static void
osi_singleunlockdevice(screen)
    SCREENINFO screen;
{
	register Win_lock_block 	*wl;
	register struct sunwin 		*sw;

	if (!screen)
		return;

	sw = osprivate(screen);
        wl = sw->sun_win_lock;

	if (sw->sun_lockcount == 0) {
		/*
		 * osi_lockdevice has a hack to avoid locking if no
		 * other SunWindows have been run on this screen, yet.
		 * Here we try to detect the race condition alluded to
		 * in the comments in osi_lockdevice and do something
		 * about it.
		 */
		if (wl && wl->display.id != 0) {
			/* Could redisplay the entire screen */
		}
		goto Return;
	}
	if (pixwindebug || sw->sun_lockcount > 1)
		goto Done;
	/*
	 * Don't do shared locking if no lock block or can't get shared
	 * memory mutual exclusion lock.
	 */
	if (!wl || acquire_lock(&wl->mutex))
		goto Syscall_unlock;

	/* See if can do light-weight unlock */
	if (sw->sun_heavy_unlock ||
		/* We did a heavy lock right before this */
	    wl->waiting ||
		/* Another process waiting for the lock so let kernel
		 * handle queuing of requests */
	    !win_lock_display_locked(wl) || (wl->display.pid != news_pid) ||
		/* The display is already unlocked */
	    win_lock_grabio_locked(wl) || win_lock_data_locked(wl) ||
		/* Grabio & data locks take precedence over display lock */
	    wl->go_to_kernel ||
		/* General kernel hook to by-pass shared locking */
	    show_horiz_hair(&wl->cursor_info.cursor) || 
	    show_vert_hair(&wl->cursor_info.cursor) ||
		/* We don't handle cross hairs */
	    wl->status.new_cursor)
		/* New cursor to be drawn */
		goto Unwind;

	wl->display.count--;

	if (wl->display.count <= 0)
	    /* Release the lock */
	    release_lock(&wl->display);

	/* Release the mutex lock */
	release_lock(&wl->mutex);
	goto Done;
Unwind:
	release_lock(&wl->mutex);
Syscall_unlock:
	if (sw->fd >= 0) {
	    werror(ioctl(sw->fd, WINUNLOCKSCREEN,
		(caddr_t) 0), WINUNLOCKSCREEN);
	}
Done:
	sw->sun_lockcount--;
Return:
	sw->sun_heavy_unlock = 0;
	return;
}


void
sv_unlockdevice(screen)
    SCREENINFO screen;
{
	int i;
	SCREENINFO *screens;

	if (screen)
	    osi_singleunlockdevice(screen);
	else {
	    screens = displayInfo.screens;
	    for(i = 0; i < displayInfo.numScreens; i++) {
		osi_singleunlockdevice(screens[i]);
	    }
	}
	return;
}


int
sun_init_plane_groups(sc, rl)
	SCREENINFO sc;
	register struct rectlist *rl;
{
	register struct	rectnode *rn_pr;
	struct win_plane_groups_available win_pg_avail;
	register RASTER raster;

	/* Get this screen's choice of plane groups from kernel */
	if (ioctl(osprivate(sc)->fd,
	          WINGETAVAILPLANEGROUPS, &win_pg_avail) == -1)
		return;

	raster = sc->display;
	if (win_pg_avail.plane_groups_available[PIXPG_OVERLAY_ENABLE]) {
		int plane_group;
		COLOR black, white;
		RASTER  ras_ove = Create_Raster (RAS_TYPE_SCREEN, 
				"/dev/cgfour0_ove");
		CONTEXT ctx_ove = Create_Context (CTX_GENERIC, ras_ove);
		struct rect r;
		int depth = Get_Raster (raster, RAS_DEPTH);

		Color_RGB (&black, 0, 0, 0);
		Color_RGB (&white, 1, 1, 1);
		Set_Context (ctx_ove, CTX_SHADE, CTX_SHADE_SOLID);
		if (depth == 8) {
		    Set_Context (ctx_ove, CTX_COLOR, &black);
		    plane_group = PIXPG_8BIT_COLOR;
		} else {
		    Set_Context (ctx_ove, CTX_COLOR, &white);
		    plane_group = PIXPG_OVERLAY;
		}
		for (rn_pr = rl->rl_head; rn_pr; rn_pr = rn_pr->rn_next) {
		    r = rn_pr->rn_rect;
		    Draw_I2D (ctx_ove, PT_MOVE, r.r_left, r.r_top -1);
		    Draw_I2D (ctx_ove, PT_LINEREL, r.r_width, 0);
		    Draw_I2D (ctx_ove, PT_LINEREL, 0, r.r_height + 1);
		    Draw_I2D (ctx_ove, PT_LINEREL, -r.r_width, 0);
		    Close (ctx_ove); 
		    Display_Context(ctx_ove, CTX_RENDER_FLUSH);
		}

		Destroy_Context (ctx_ove);
		Destroy_Raster (ras_ove);
		if (ioctl(osprivate(sc)->fd,
			  WINSETPLANEGROUP, &plane_group) == -1)
		    perror("WINSETPLANEGROUP");
	}
}


int
sv_add_screen(screen, devid)
SCREENINFO screen;
int devid;
{
    extern char *getenv();
    extern RASTER sun_screen_raster;
    struct screen sc;
    char       *parentname, *gfxname;
    int         windowparentfd, parentfd, gfxfd;
    Rect        r, gfxr;
    struct screen pscreen, gfxscreen;

    int			neighbor[SCR_POSITIONS], nbrfd[SCR_POSITIONS];
    char		winname[32];
    struct screen	nbrscreen[SCR_POSITIONS];
    int			i, j;
#ifdef SYSV
    int                 ioctl_data;
#endif SYSV

    /* See if SunWindows running */

    errno = 0;
    if ((windowparentfd = open(SCR_DEFAULTROOTDEV, O_RDWR|WIN_EXCLOPEN, 0)) < 0) {
	if (errno != EACCES) {
	    (void) perror("sv_add_screen: open failed for SCR_DEFAULTROOTDEV");
	    return(0);
	}
	parentname = SCR_DEFAULTROOTDEV;
    } else {
	close(windowparentfd);
	parentname = NULL;
    }
       
    if (parentname) {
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

	    InputDevice[devid].fd = osprivate(screen)->fd;
	    /* Set window's dimensions */
	    win_setrect(InputDevice[devid].fd, &r);
	    /* Install window as top child of parent */
	    win_setlink(InputDevice[devid].fd, WL_PARENT,
			win_fdtonumber(parentfd));
	    win_setlink(InputDevice[devid].fd, WL_OLDERSIB,
			win_getlink(parentfd, WL_TOPCHILD));

	    /* Make visible */
	    win_insert(InputDevice[devid].fd);
	    if (screen->myNum == 0) {
	        win_setmouseposition(InputDevice[devid].fd, r.r_width / 2, r.r_height / 2);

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
			&& !getenv("NO_TOGGLEENABLE")
			&& screen->display->ras_screen->SCR_PHYS_DEV 
				== SCR_DEV_CG4)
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

	    InputDevice[devid].fd = osprivate(screen)->fd;
	    osprivate(screen)->sunCreatedRoot = 1;
	    /* create monochrome colormap segment and special xnews segments */
	    if (!sv_init_color_segs(screen))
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
	    /* Initialize r for cursor positioning below */
	    win_getrect(osprivate(screen)->fd, &r);
	    {
		/* let kernel "desktop" know that we are MPG savvy */
		int                 pg;

		werror(ioctl(osprivate(screen)->fd, WINGETPLANEGROUP, &pg));
		werror(ioctl(osprivate(screen)->fd, WINSETPLANEGROUP, &pg));
	    }
        }

        /* Blank out cursor */
        zap_cursor(InputDevice[devid].fd);

        add_selectable_filebit(InputDevice[devid].fd, &selectable_readfd_set);
        if (InputDevice[devid].fd >= maximum_fd)
	    maximum_fd = InputDevice[devid].fd + 1;
	/*
	 * REMINDJDN
	 * Relying on fact that if screenfd SunWindows number is 0
	 * that there is a very strong likelihood that we are the
	 * first window system being started on the screen.  Start
	 * the cursor slightly off center (SunWindows positions it
	 * in the dead center) to get an event flowing to prime
	 * everything else.
	 */
	if ((screen->myNum == 0) &&
	    (win_fdtonumber(InputDevice[devid].fd) == 0)) {
	    osprivate(screen)->sun_ms_focus = 1;
	    osprivate(screen)->sun_kbd_focus = 1;
	    sv_setinitiallocation(screen, (int)r.r_width/2-1,
				   (int)r.r_height/2-1);
	} else {
	    osprivate(screen)->sun_ms_focus = 0;
	    osprivate(screen)->sun_kbd_focus = 0;
	}

        {
    	    /* XXX - this should go in the expressinterest stuff */

	    /* Set kbd mask */
	    sv_enable_kbd_input();

	    /* Set pick mask */
	    sv_enable_pick_input();
        }
#ifdef SYSV
        ioctl_data = 1;
        ioctl(InputDevice[devid].fd, FIONBIO, &ioctl_data);
        ioctl_data = 1;
        ioctl(InputDevice[devid].fd, FIOASYNC, &ioctl_data);
#else
	make_async(InputDevice[devid].fd);
#endif
        fcntl(InputDevice[devid].fd, F_SETFD, 1);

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

    /* See if Sun windows is doing hardware cursor positioning */
    osi_extern_cursor_tracking(screen);

    set_neighbors();

    return(1);

NoWin:
    (void) fprintf(stderr, "Couldn't get base SunWindow\n");
    exit(1);
    /*NOTREACHED*/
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
*/

void
sv_get_seg_info (screen, installed, dev_name, seg_name, seg_size)
SCREENINFO screen;
int	installed;
char	*dev_name;
char	*seg_name;
int	*seg_size;

{
        assert(CAN_USE_SUNWINDOW_DRIVER(screen));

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

/*
** Create Sunwindows colormap segments for screens which support
** Sunview binary compatibility.
*/

static int
sv_init_color_segs (screen)
SCREENINFO screen;
{
	int			fd;

	assert(CAN_USE_SUNWINDOW_DRIVER(screen));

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
	** SunView has this wonderful 'feature' which doesn't allow the
	** first and last elements of the colormap to be the same.  this
	** tends to make problems for lots of code, so the following is a
	** kludge to work around it.  shouldn't be noticable by the human
	** eye anyways.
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
        int 			size = cmap_size(dmap);

	/* set the colormap segment name */
	memset((caddr_t) &cms, 0, sizeof(cms));
	(void) sprintf(cms.cms_name, SUNOSI_COLORSEG_NAME_DEFAULT);
	cms.cms_size = SUNOSI_COLORSEG_LENGTH_DEFAULT;

	/* allocate memory to hold contents of default colormap */
	contents.cm_red   = (unsigned char *) ALLOCATE_LOCAL(size);
	contents.cm_green = (unsigned char *) ALLOCATE_LOCAL(size);
	contents.cm_blue  = (unsigned char *) ALLOCATE_LOCAL(size);
	memset((caddr_t) contents.cm_red,   0, size);
	memset((caddr_t) contents.cm_green, 0, size);
	memset((caddr_t) contents.cm_blue,  0, size);
	if ((dmap->class | DynamicClass) == DirectColor) 
	    dummy  = (unsigned char *) ALLOCATE_LOCAL(3 * size);
	else
	    dummy  = (unsigned char *) ALLOCATE_LOCAL(size);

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
** Load new colormap values into the interface beneath server colormaps,
** namely, the Colormap Translation object and Sunwindows (if appropriate).
*/

void
sv_update_colors (cmap)
COLORMAP	cmap;

{
    SCREENINFO		pScreen = cmap->pScreen;
    unsigned char	red[MAX_CMAP_SIZE];
    unsigned char	green[MAX_CMAP_SIZE];
    unsigned char	blue[MAX_CMAP_SIZE];
    unsigned char	allocated[3*MAX_CMAP_SIZE];	
    COLORMAP 		dmap = screene_get_defaultmap(pScreen);

    assert(CAN_USE_SUNWINDOW_DRIVER(pScreen));

    /* 
    ** update the default map to reflect the first 254 entries
    ** of the installed xnews map (this reduces colormap flashing).
    */
    if (dmap && Get_Ct(cs_cmap_ct(dmap), CT_INSTALLED) &&
	!Get_Ct(cs_cmap_ct(dmap), CT_FORCE_LOAD))
	    osi_loadseg_default(pScreen, dmap);

    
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
    /* Set enable plane if cg4 */
    if (sc->display->ras_screen->SCR_PHYS_DEV == SCR_DEV_CG4)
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
		rootcv = rcv_ref(sc->canvases);
		Set_Raster(screen, RAS_VISUAL_INDEX, rootcv->pVisual->vindex);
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
		    mpg_prepare_planegroups(rootcv, shape, MPG_PREP_ALL);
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
    CheckCrossings(lastEventTime);
}


/*
 * Acquire ownership of the /dev/win? devices. This is
 * a security hack for SunOS 4.1. This code is borrowed
 * from SunView.
 */
void
sv_acquire()
{
#ifndef SYSV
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
#endif /* SYSV */
}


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

        /*

	   REMIND - The following fflush is a strangeness needed for 
	   Solaris 2.0.  If the server is started in the background,
	   the following open() on /dev/tty will block waiting for a
           Carrige Return on stdin.  The fflush seems to prevent this.

	*/

        fflush(stdin);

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
sv_svenv_get (screen, str, length)
SCREENINFO	screen;
char		**str;
int		*length;

{
	char	parname[WIN_NAMESIZE];
	char	phname[WIN_NAMESIZE];
	char	*ttyparms, *s;	

        if (!CAN_RUN_SUNVIEW_APPS(screen)) {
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
sv_svenv_setserver (envdata)
char	*envdata;

{
	char *s = envdata;

	we_setparentwindow(s);
	s += strlen(s)+1;
        (void) setenv(SVENV_WE_PLACEHOLDER, s);
	s += strlen(s)+1;
   	(void) setenv(SVENV_WE_TTYPARMS, s);
}


static void
sun_colormap_grabber_sync(screen)
SCREENINFO screen;
{

	int		i, ncmaps;
	COLORMAP	*pcmap;
	COLORMAP	*cmaps =
	    (COLORMAP *) ALLOCATE_LOCAL(screen->maxInstalledCmaps *
    					sizeof(COLORMAP));
    
	/* note: can't really do anything in the failure case */
	if (cs_cmap_find_installed(screen, &ncmaps, cmaps)) {
	    assert(ncmaps <= screen->maxInstalledCmaps);
	    for (i = 0, pcmap = cmaps; i < ncmaps; i++, pcmap++) {

		/* 
		 * buy back colors of installed grabbed colormaps
		 * and update the cm_load_method of any such maps
		 */
		if (cs_cmap_is_grabbed(*pcmap)) {
		    colormap_grab_locksync(*pcmap);
		    osi_update_colors(*pcmap);
		    colormap_grab_unlock(*pcmap);
		}
	    }
	}
        DEALLOCATE_LOCAL(cmaps);
} 
