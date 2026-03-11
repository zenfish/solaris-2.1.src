/*
 * @(#)sunosi.h 24.2 90/09/20
 *
 */

#ifndef _sunosi_h
#define _sunosi_h

/*
 * Using a non-modified version of struct pixrect so match
 * the structure used by the kernel.  The NeWS version of
 * struct pixrect has an extra int in it.
 */
#include <pixrect/pixrect.h>
#include <pixrect/pr_util.h>
#include <pixrect/memvar.h>
#include <pixrect/pr_planegroups.h>
#include <sunwindow/rect.h>
#include <sunwindow/rectlist.h>
#include <sunwindow/win_screen.h>
#include <sunwindow/win_struct.h>
#include <sunwindow/cms.h>
#include <sunwindow/win_input.h>
#include <sunwindow/win_ioctl.h>
#include <sunwindow/win_cursor.h>
#include <sunwindow/win_lock.h>


struct sunwin {
    int		fd;
    int		placeholder_fd;
    int		sunCreatedRoot;
    int		sun_winnum;
    int		sun_clipid;
    int		sun_lockcount;
    int		sun_heavy_unlock;
    int         sun_ms_focus;
    int         sun_kbd_focus;
    Rect	sun_wl_rect;
    Rectlist	sun_rl_latest;
    Win_lock_block	*sun_win_lock;

    /* Dummy windows to preserve xnews-created colormap segments */
    int		monoseg_fd;			
    int		defseg_fd;
#ifndef OWGX
    int		cmap_load_direct;
#endif /*OWGX*/
};

#define osprivate(scr)	((struct sunwin *)((scr)->ospriv))
#endif /* _sunosi_h */

