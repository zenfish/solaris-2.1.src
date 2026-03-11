#ident "@(#)sv_win_geometry.c	1.2 91/07/07 LIBSUNWIN SMI"  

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

#ifdef SYSV
/*
 * Win_geometry.c: Implement the geometry operation functions
 *	of the win_struct.h interface.
 */

#include <sys/types.h>
#include <sys/time.h>
#include <sys/ioctl.h>
#include <sys/rect.h>
#include <sys/cms.h>
#include <sys/win_screen.h>
#include <sys/win_input.h>
#include <sys/win_ioctl.h>
#include <sys/win_struct.h>

#define win_getrect_local(windowfd, rect) (void)win_getrect_from_source(windowfd, rect)

#define win_setrect_local(windowfd, rect) (void)win_setrect_at_source(windowfd, rect)

/*
 * Geometry operations.
 */
win_getrect_from_source(windowfd, rect)
	int	windowfd;
	struct	rect *rect;
{
	(void)werror(ioctl(windowfd, WINGETRECT, rect), WINGETRECT);
	return;
}

win_setrect_at_source(windowfd, rect)
	int	windowfd;
	struct	rect *rect;
{
        (void)werror(ioctl(windowfd, WINSETRECT, rect), WINSETRECT);
	return;
}

win_getrect(windowfd, rect)
	int	windowfd;
	struct	rect *rect;
{
	win_getrect_local(windowfd, rect);
	return;
}

win_setrect(windowfd, rect)
	int	windowfd;
	struct	rect *rect;
{
	win_setrect_local(windowfd, rect);
	return;
}

win_setsavedrect(windowfd, rect)
	int	windowfd;
	struct	rect *rect;
{
	(void)werror(ioctl(windowfd, WINSETSAVEDRECT, rect), WINSETSAVEDRECT);
	return;
}

win_getsavedrect(windowfd, rect)
	int	windowfd;
	struct	rect *rect;
{
	(void)werror(ioctl(windowfd, WINGETSAVEDRECT, rect), WINGETSAVEDRECT);
	return;
}

/*
 * Utilities
 */
win_getsize(windowfd, rect)
	int	windowfd;
	struct	rect *rect;
{
	(void)win_getrect(windowfd, rect);
	rect->r_left = 0;
	rect->r_top = 0;
	return;
}

coord
win_getheight(windowfd)
	int	windowfd;
{
	struct	rect rect;

	(void)win_getrect(windowfd, &rect);
	return(rect.r_height);
}

coord
win_getwidth(windowfd)
	int	windowfd;
{
	struct	rect rect;

	(void)win_getrect(windowfd, &rect);
	return(rect.r_width);
}

#endif /* SYSV */
