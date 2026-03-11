#ident "@(#)sv_win_enum_ind.c	1.2 91/07/07 LIBSUNWIN SMI"  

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
 * Win_enum_ind.c: Implement the win_enum_input_device call.
 */

#include <sys/types.h>
#include <sys/time.h>
#include <sys/file.h>
#include <sys/ioctl.h>
#include <sys/fbio.h>
#include <errno.h>
#include <stdio.h>
#include <sys/rect.h>
#include <sys/cms.h>
#include <sys/win_screen.h>
#include <sys/win_input.h>
#include <sys/win_ioctl.h>
#include <sys/win_struct.h>

int	win_enum_many = 30;	/* Max cap on number of input devices
				   to prevent run away enumeration. */

/*
 * Returns -1 if error enumerating, 0 if went smoothly and
 * 1 if func terminated enumeration.
 */
int
win_enum_input_device(windowfd, func, data)
	int windowfd;
	int (*func)();
	caddr_t data;
{
	struct	input_device in_dev;
	extern	errno;

	for (in_dev.id = 0; in_dev.id < win_enum_many; in_dev.id++) {
		/* See if id is a valid input device */
		in_dev.name[0] = '\0';
		if (ioctl(windowfd, WINGETINPUTDEV, &in_dev) == -1) {
			if (errno == ENODEV)
				return(0);
			(void)werror(-1, WINGETINPUTDEV);
			return(-1);
		}
		/* Call function.  If returns non-zero value then return 1. */
		if ((*func)(in_dev.name, data))
			return(1);
	}
	return(0);
}
#endif /* SYSV */
