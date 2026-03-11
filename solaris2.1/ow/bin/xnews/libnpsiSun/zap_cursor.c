#ifndef lint
static char sccsid[] = "@(#) zap_cursor.c 24.3 90/10/04";
#endif
/*
 * Copyright (c) 1987 by Sun Microsystems, Inc. 
 */

/*-
	Zap the sunwindows cursor

 */
/* The only reason for this modules existance is that some of the sunwindows
   definitions conflict with CScript definitions.  Eventually, all the
   sunwindows crocks will go away.  For now, they're necessary for running
   under overview */

#include <server/server.h>
#include <portable/portable.h>

#if !defined(EVQ) && !defined(NEWS_ONLY)

#include <errno.h>
#include <sys/types.h>
#include <sys/time.h>
#include <sys/ioctl.h>
#include <graphics/shapes.h>
#include <cscript/cscript.h>

#include "sunosi.h"

#ifndef	SHOW_HORIZ_HAIR	/* Stolen from sunwindow/cursor_impl.h (private) */
#define	DONT_SHOW_CURSOR	0x00000001
#define SHOW_HORIZ_HAIR         0x00000004
#define SHOW_VERT_HAIR          0x00000008
#define CLIENT_OWNS_IMAGE 	0x00000200 /* Hw cursor only: client will set
					    * shape and not SunWindows */

#define show_horiz_hair(cursor)         ((cursor)->flags & SHOW_HORIZ_HAIR)
#define show_vert_hair(cursor)          ((cursor)->flags & SHOW_VERT_HAIR)
#endif	SHOW_HORIZ_HAIR

static	void sun_getwinclip();
static	void sun_heavy_lockdevice();
void	osi_unlockdevice();
void	osi_lockdevice();
extern void sun_set_scene_clipping();
extern RCANVAS GlobalRoot;
extern	int	news_pid;

int	pixwindebug;

#define	release_lock(which_lock)	\
	{ \
    		(which_lock)->count = 0; \
    		(which_lock)->pid = 0; \
    		(which_lock)->lock = 0; \
	}

/* return TRUE if lock already taken */
#define	acquire_lock(which_lock)		\
    ((pw_test_set(&(which_lock)->lock)) ? \
	TRUE : ((which_lock)->id++, (which_lock)->count = 1, \
		(which_lock)->pid = news_pid, FALSE))


/* HACK -- this is done to avoid calling the real thing */
#define fake_mpr_static(name, w, h, d, image) \
        struct  mpr_data CAT(name,_data) = \
            {mpr_linebytes(w,d), (short *)(image), {0, 0}, 0, 0}; \
        Pixrect name = \
            {(struct pixrectops *)0, w, h, d, (caddr_t)&CAT(name,_data)}

static short prbuff[16];
fake_mpr_static(pr_cur_shape, 16, 16, 1, prbuff);

zap_cursor(vsdev)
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

int
osi_extern_cursor_tracking(screen)
    SCREENINFO screen;
{
	register Win_lock_block 	*wl;

	if (!screen)
		return 0;
	wl = osprivate(screen)->sun_win_lock;
	/* spare7 is hardware_cursor; set if SunWindows tracking hw cursor */
	if (wl && wl->cursor_info.spare7)
		return 1;
	return 0;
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
osi_lockdevice(screen)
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
	    /* Update clip id and remember what shape set it to */
	    sw->sun_clipid = winclip_exposed.wc_clipid;
	    rl_copy(&rl_exposed, &(sw->sun_rl_latest));/* REMIND: Being used? */
	    /* Clean up */
	    rl_free(&rl_exposed);
	    rl_free(&rl_damaged);
	}
	/* Remember to use a heavy unlock later */
	sw->sun_heavy_unlock = 1;
	return;
}

static	void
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

		if (errno == EFBIG) {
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
osi_unlockdevice(screen)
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


/* Set up shared memory locking mechanism */
extern	void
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


/*
 * The following has been taken out in order to permit
 * linking with X.
 */
#ifdef STANDALONE_NEWS

/*
 * The following have been included to avoid dragging in
 * large portions of the SunWindow library.
 */
win_getrect(windowfd, rect)
        int     windowfd;
        struct  rect *rect;
{        (void)werror(ioctl(windowfd, WINGETRECT, rect), WINGETRECT);
        return;
}

win_setrect(windowfd, rect)
        int     windowfd;
        struct  rect *rect;
{
        (void)werror(ioctl(windowfd, WINSETRECT, rect), WINSETRECT);
        return;
}

#include <pixrect/pr_planegroups.h>
#include <pixrect/cg4var.h>
pw_full_putattributes(pr, planes)
        struct pixrect *pr;
        int *planes;
{
#ifndef  planes_fully_implemented
#ifdef	RELEASE_3_2_AND_AFTER
        pr_set_planes(pr, pr_get_plane_group(pr), *planes);
#endif	RELEASE_3_2_AND_AFTER
#else
	pr_putattributes(pr, planes);
#endif
}

#endif STANDALONE_NEWS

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

#endif
