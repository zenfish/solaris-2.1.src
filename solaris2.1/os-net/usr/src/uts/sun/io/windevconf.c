
#ident	"@(#)windevconf.c	1.6	92/07/14 SMI"
/* From: SunOS4.1.2 "@(#)windevconf.c 1.4 89/07/24 SMI"; */

/* jw - I don't think these are needed anymore 
#include "win.h"
#include "dtop.h"
 */

#include <sys/wintree.h>

#ifdef BUILD_STATIC
Desktop desktops[NDTOP];
#else
Desktop *desktops;
#endif
int ndesktops = NDTOP;

#ifdef BUILD_STATIC
Workstation workstations[NDTOP];
#else
Workstation *workstations;
#endif
int nworkstations = NDTOP;

#ifdef BUILD_STATIC
struct	window *winbufs[NWIN];
#else
struct  window **winbufs;
#endif
int win_nwindows = NWIN;
