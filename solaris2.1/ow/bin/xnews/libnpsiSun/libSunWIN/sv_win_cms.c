#ident "@(#)sv_win_cms.c	1.2 91/07/07 LIBSUNWIN SMI"  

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
 * Pw_cms.c: Implement the colormap segment sharing aspect of
 *		the pixwin.h|cms.h|cms*.h interfaces.
 */

#include <sys/types.h>
#include <sys/time.h>
#include <sys/ioctl.h>
#include <sys/rect.h>
#include <sys/rectlist.h>
#include <sys/cms.h>
#include <sys/win_screen.h>
#include <sys/win_input.h>
#include <sys/win_ioctl.h>

/*
 * Colormap segment manager operations.
 */
win_setcms(windowfd, cms, cmap)
	int	windowfd;
	struct	colormapseg *cms;
	struct	cms_map *cmap;
{
	struct	cmschange cmschange;

	cmschange.cc_cms = *cms;
	cmschange.cc_map = *cmap;
	(void)werror(ioctl(windowfd, WINSETCMS, &cmschange), WINSETCMS);
	*cms = cmschange.cc_cms;
}

win_getcms(windowfd, cms, cmap)
	int	windowfd;
	struct	colormapseg *cms;
	struct	cms_map *cmap;
{
	struct	cmschange cmschange;

	cmschange.cc_cms = *cms;
	cmschange.cc_map = *cmap;
	(void)werror(ioctl(windowfd, WINGETCMS, &cmschange), WINGETCMS);
	*cms = cmschange.cc_cms;
}

#ifdef NOT_OW
win_clearcms(windowfd)
	int	windowfd;
{
	struct	colormapseg cms;
	struct	cms_map cmap;

	cms.cms_size = 0;
	cms.cms_addr = 0;
	cms.cms_name[0] = '\0';
	cmap.cm_red = 0;
	cmap.cm_green = 0;
	cmap.cm_blue = 0;
	(void)win_setcms(windowfd, &cms, &cmap);
}
#endif NOT_OW
#endif /* SYSV */
