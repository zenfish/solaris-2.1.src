#ident "@(#)muxio.c	24.10 90/10/05 LIBNPSISUN SMI"


/*
 * Copyright (c) 1989-1990 by Sun Microsystems, Inc.
 */

#include <server/server.h>
#include <portable/portable.h>

#include <sys/types.h>
#include <sys/time.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>

#include <NeWS/PostScript.h>
#include <NeWS/input.h>

#ifdef EVQ
#include "sungeneric.h"
#else
#include "sunosi.h"
#endif

#include <NeWS/environ.h>


extern int errno;

extern int io_ready;

extern RCANVAS GlobalRoot;
extern DisplayInfo displayInfo;

extern fract last_cached_currenttime;

/*
 * Data and macros dealing with selectable files.
 */

#define SEL_READ	0		/* indicates fd selected for read */
#define SEL_WRITE	1		/* indicates fd selected for write */
#define SEL_EXCEPT	2		/* indicates fd selected for exception */

int           selectable_files = 0;	/* Count of r/w selectables */
static int    selectable_width = 0;	/* Width of r/w selectables */
       fd_set selectable_readfd_set;	/* REMIND: static selectable_readfd_set */
static fd_set selectable_writefd_set;
       fd_set selectable_exceptfd_set;	/* REMIND: static selectable_exceptfd_set */

int maximum_fd;			/* 1 + the highest interesting fd */

extern long ScreenSaverTime;	/* screen saver stuff */
extern void SaveScreens();
extern int screenIsSaved;
extern fract time_of_last_input;

#define ScreenSaverOff() SaveScreens(SCREEN_SAVER_FORCER, 0)

extern void osi_lockdevice();


static struct timeval *
set_alarm(base, nowait)
    fract base;
    int nowait;
{
    static struct timeval next_time;
    unsigned long ms, tmp_ms;
    int foundone;
    struct corpus *ev;


    if (nowait || io_ready) {
	next_time.tv_sec = 0;
	next_time.tv_usec = 0;
	return &next_time;
    }

    /*
     * Check alarms
     */
    foundone = MinAlarmMS(&ms);
    if (foundone) {
	if (ms > base)
	    ms -= base;
	else
	    ms = 0;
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
	    if (input_queue_lock.timer > base)
		tmp_ms = input_queue_lock.timer - base;
	    else
		tmp_ms = 0;
	} else {
	    if ((unsigned long) ev->corpus.event.time > base)
		tmp_ms = (unsigned long) ev->corpus.event.time - base;
	    else
		tmp_ms = 0;
	}

	/*
	 * clobber ms only if we didn't set ms above OR we did set it
	 * and tmp_fs is smaller than ms
	 */
	if (!foundone || (tmp_ms < ms)) {
	    ms = tmp_ms;
	    foundone = TRUE;
	}
    }

    /*
     * Check ScreenSaver
     */
    if (ScreenSaverTime) {
	if (!foundone || (ScreenSaverTime < ms)) {
	    ms = ScreenSaverTime;
	    foundone = TRUE;
	}
    }

    /*
     * Now, if we found a interesting waiting period, set the timeval;
     * otherwise, just wait a very long time.
     */
    if (foundone) {
	next_time.tv_sec = ms / 1000;
	next_time.tv_usec = (ms % 1000) * 1000;
    } else {
	next_time.tv_sec = (1<<24) - 1; /* forever and a day ... */
	next_time.tv_usec = 0;
    }

    return &next_time;
}


/*
 * Add a selectable file to the mask of selectable files.
 */


void /* REMIND: static add_selectable_filebit */
add_selectable_filebit(fd, fdset)
    register int fd;
    register fd_set *fdset;
{
    if (fd >= 0 && FD_ISSET(fd, fdset) == 0) {
	++selectable_files;
	FD_SET(fd, fdset);
        if (fd >= selectable_width)
            selectable_width = fd + 1;
    }
    assert(selectable_files >= 0);
}


/*
 * Remove a selectable file from the mask of selectable files.
 */


void /* REMIND: static remove_selectable_filebit */
remove_selectable_filebit(fd, fdset)
    register int fd;
    register fd_set *fdset;
{
    if (fd >= 0 && fd < selectable_width && FD_ISSET(fd, fdset) != 0) {
	--selectable_files;
	FD_CLR(fd, fdset);
    }
    assert(selectable_files >= 0);
}


void
WaitForInput(now, nowait)
    fract now;
    int nowait;
{
    register int i, n;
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

    BlockHandler(&wakeup, &tmp_read_set);
    n = select(selectable_width,
		&tmp_read_set, &tmp_write_set, &tmp_except_set,
		wakeup);

    if (n < 0)
	switch (errno) {
	case EBADF:
	    perror("xnews: select");
	    for (i = 0; i < selectable_width; i++) {
		int cloexec;

		if (FD_ISSET(i, &tmp_read_set)) {
		    if (fcntl(i, F_GETFD, &cloexec) < 0) {
			fprintf(stderr, "WaitForInput: bad read select %d\n", i);
			remove_selectable_filebit(i, &selectable_readfd_set);
		    }
		}

		if (FD_ISSET(i, &tmp_write_set)) {
		    if (fcntl(i, F_GETFD, &cloexec) < 0) {
			fprintf(stderr, "WaitForInput: bad write select %d\n", i);
			remove_selectable_filebit(i, &selectable_writefd_set);
		    }
		}

		if (FD_ISSET(i, &tmp_except_set)) {
		    if (fcntl(i, F_GETFD, &cloexec) < 0) {
			fprintf(stderr, "WaitForInput: bad except select %d\n", i);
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
	    perror("xnews: select");
	    fprintf(stderr, "WaitForInput: programming error\n");
	    assert( /* Programming bug! */ FALSE);
	    shutdownserver(1);
	    break;
	}

    /*
     * Give device specific code a chance to gain exclusive access rights to
     * the display.  0 SCREENE implies lock all displays.
     */

    osi_lockdevice((SCREENINFO) 0);

    WakeupHandler((unsigned long) n, tmp_read_set);

    if (wakeup->tv_usec != 0 || wakeup->tv_sec != 0)
	(void) currenttime((struct timeval *) 0);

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


/*
 * High-level interface to add/remove a selectable fd flag.
 */


void
add_selectable_inputfile(fd)
    register int fd;
{
    add_selectable_filebit(fd, &selectable_readfd_set);
}


void
remove_selectable_inputfile(fd)
    register int fd;
{
    remove_selectable_filebit(fd, &selectable_readfd_set);
}


void
add_selectable_outputfile(fd)
    register int fd;
{
    add_selectable_filebit(fd, &selectable_writefd_set);
}


void
remove_selectable_outputfile(fd)
    register int fd;
{
    remove_selectable_filebit(fd, &selectable_writefd_set);
}


void
add_selectable_exceptfile(fd)
    register int fd;
{
    add_selectable_filebit(fd, &selectable_exceptfd_set);
}


void
remove_selectable_exceptfile(fd)
    register int fd;
{
    remove_selectable_filebit(fd, &selectable_exceptfd_set);
}


static int
run_io_waiter(fd, sel_type, tmpset)
    register int fd;
    register int sel_type;
    register fd_set *tmpset;
{
    register int ret = 0;

    SCREENINFO screen;
    extern int is_fd_a_screen();

    if (is_fd_a_screen(fd)) {
	/*
	 * may also need to check other devices (keyboard, mouse, ???)
	 *
	 * Use last_cached_currenttime to save calling currenttime just for
	 * ScreenSaver.  Granularity doesn't have to be that accurate.
	 */

	time_of_last_input = last_cached_currenttime;
	if (!screenIsSaved) {
	    ScreenSaverOff();
	}

#ifndef EVQ
	EventsHaveSelected(0);
#else
    }
    if (fd == vsdev) {
	EventsHaveSelected(0);
#endif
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


static int
is_fd_a_screen(fd)
    int fd;
{
    REF cv;
    for (cv = GlobalRoot->topchild; !is_ref_zero(cv); cv = cs_prev(cv)) {
	if (fd == (osprivate(cs_screeninfo(cv)))->fd)
	    return TRUE;
    }
    return FALSE;
}
