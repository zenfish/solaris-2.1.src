#ident "@(#)sv_win_cursor.c	1.2 91/07/07 LIBSUNWIN SMI"  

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
 * Win_cursor.c: Implement the mouse cursor operation functions
 *	of the win_struct.h interface.
 */

#include <sys/types.h>
#include <sys/time.h>
#include <sys/ioctl.h>
#include <sys/pixrect.h>
#include <sys/rect.h>
#include <sys/cms.h>
#include <sys/win_screen.h>
#include <sys/win_input.h>
#include <sys/win_ioctl.h>
#include <sys/win_struct.h>
#include <sys/win_cursor.h>

/*
 * Mouse cursor operations.
 */
win_setmouseposition(windowfd, x, y)
	int	windowfd;
	short	x, y;
{
	struct	mouseposition mouseposition;

	mouseposition.msp_x = x;
	mouseposition.msp_y = y;
	(void)werror(ioctl(windowfd, WINSETMOUSE, &mouseposition), WINSETMOUSE);
	return;
}

#ifdef notdef
win_setcursor(windowfd, cursor_client)
	int	windowfd;
	Cursor	cursor_client;
{
	struct old_cursor *cursor;

	cursor = (struct old_cursor *)(LINT_CAST(cursor_client));
	(void)werror(ioctl(windowfd, WINSETCURSOR, cursor), WINSETCURSOR);
	return;
}

win_getcursor(windowfd, cursor_client)
	int	windowfd;
	Cursor cursor_client;
{
	struct old_cursor *cursor;

	cursor = (struct old_cursor *)(LINT_CAST(cursor_client));
	(void)werror(ioctl(windowfd, WINGETCURSOR, cursor), WINGETCURSOR);
	return;
}

/* These are provided to allow use of the new
 * crosshair features.  This will be changed to the above two
 * procedures when our new kernel is released.
 */
win_set_locator(windowfd, cursor)
	int	windowfd;
	struct	cursor *cursor;
{
	(void)werror(ioctl(windowfd, WINSETLOCATOR, cursor), WINSETLOCATOR);
	return;
}

win_get_locator(windowfd, cursor)
	int	windowfd;
	struct	cursor *cursor;
{
	(void)werror(ioctl(windowfd, WINGETLOCATOR, cursor), WINGETLOCATOR);
	return;
}
#else
win_setcursor(windowfd, cursor)
	int	windowfd;
	struct	cursor *cursor;
{
	(void)werror(ioctl(windowfd, WINSETLOCATOR, cursor), WINSETLOCATOR);
	return;
}

win_getcursor(windowfd, cursor)
	int	windowfd;
	struct	cursor *cursor;
{
	(void)werror(ioctl(windowfd, WINGETLOCATOR, cursor), WINGETLOCATOR);
	return;
}
#endif notdef


win_findintersect(windowfd, x, y)
	int	windowfd;
	short	x, y;
{
	struct	winintersect winintersect;

	winintersect.wi_x = x;
	winintersect.wi_y = y;
	(void)werror(ioctl(windowfd, WINFINDINTERSECT, &winintersect),
	    WINFINDINTERSECT);
	return(winintersect.wi_link);
}

#endif /* SYSV */
