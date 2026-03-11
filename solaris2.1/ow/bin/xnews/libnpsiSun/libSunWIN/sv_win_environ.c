#ident "@(#)sv_win_environ.c	1.2 91/07/07 LIBSUNWIN SMI"  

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
 * Implement the win_environ.h & win_sig.h interfaces.
 * (see win_ttyenv.c for other functions)
 */

#include <sys/rect.h>
#include <sys/win_environ.h>
#include <sys/win_struct.h>
extern char *sprintf();

/*
 * Public routines
 */
we_setparentwindow(windevname)
	char	*windevname;
{
	(void)setenv(WE_PARENT, windevname);
}

int
we_getparentwindow(windevname)
	char	*windevname;
{
	return(_we_setstrfromenvironment(WE_PARENT, windevname));
}

we_setinitdata(initialrect, initialsavedrect, iconic)
	struct	rect *initialrect, *initialsavedrect;
	int	iconic;
{
	char rectstr[60];

	rectstr[0] = '\0';
	(void)sprintf(rectstr, "%04d,%04d,%04d,%04d,%04d,%04d,%04d,%04d,%04ld",
		initialrect->r_left, initialrect->r_top,
		initialrect->r_width, initialrect->r_height,
		initialsavedrect->r_left, initialsavedrect->r_top,
		initialsavedrect->r_width, initialsavedrect->r_height,
		iconic);
	(void)setenv(WE_INITIALDATA, rectstr);
}

int
we_getinitdata(initialrect, initialsavedrect, iconic)
	struct	rect *initialrect, *initialsavedrect;
	int	*iconic;
{
	char rectstr[60];

	if (_we_setstrfromenvironment(WE_INITIALDATA, rectstr))
		return(-1);
	else {
		if (sscanf(rectstr, "%hd,%hd,%hd,%hd,%hd,%hd,%hd,%hd,%hd",
		    &initialrect->r_left, &initialrect->r_top,
		    &initialrect->r_width, &initialrect->r_height,
		    &initialsavedrect->r_left, &initialsavedrect->r_top,
		    &initialsavedrect->r_width, &initialsavedrect->r_height,
		    iconic)!=9)
			return(-1);
		return(0);
	}
}

#endif /* SYSV */
