#ident "@(#)xi_lightpen.c	24.12 91/11/15 LIBXEXTENT SMI"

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

#ifndef SYSV

#ifdef XINPUT
#include    <sys/types.h>
#include    <sys/time.h>
#include    <sys/file.h>
#include    <sys/fcntl.h>
#include    <sys/signal.h>
#include    <sys/termios.h>
#include    <sundev/kbd.h>
#include    <syscall.h>
#include    <sundev/kbio.h>
#include    <sundev/msio.h>
#include    <sun/fbio.h>
#include    <sundev/vuid_event.h>
#include    <sundev/dbio.h>
#include    <Core/obj_types.h>

#define	 NUMTYPES 15
#define	 NEED_EVENTS
#include <X11/X.h>
#include <X11/Xproto.h>
#include <Xinput/Xr4.h>
#include <X11server/inputstr.h>
#include <X11server/extnsionst.h>
#include <X11server/extnsionst.h>
#include <X11server/windowstr.h>
#include <Xinput/XI.h>
#include <Xinput/XIkeys.h>
#include <Xinput/XIproto.h>
#include <X11server/dixstruct.h>
#include <server/osi.h>

struct fb_lightpenparam {
    int             pen_distance;	/* X+Y delta tolerance  */
    int             pen_time;	/* nbr of frames for lightpen undetect */
};

#define FB_LIGHTPENENABLE   _IOW(t,  25, int)
#define FB_SETLIGHTPENPARAM _IOW(t,  26, struct fb_lightpenparam)

static void
ledCtrlProc()
{
    ;
}

int
InitLightpen(pdev)
DevicePtr       pdev;		/* Device pointer */
{

    int             gtfd, fd, map[1], flag;
    struct fb_lightpenparam param;
    LedFeedbackPtr  ledFeed = (LedFeedbackPtr) Xalloc(sizeof(LedFeedbackClassRec));

    if ((gtfd = open("/dev/gt0", O_RDWR)) == -1) {
	/* not a gt device so lightpen not available */
	return (!Success);
    }
    flag = 1;
    if (ioctl(gtfd, FB_LIGHTPENENABLE, &flag) < 0) {
	osi_server_shutdown(SHUTDOWN_FATAL, "Enable failed for lightpen",
			    "xi_lightpen.c: InitLightpen()");
    }
    fd = open("/dev/lightpen", O_RDONLY, 0);
    if (fd < 0) {
	osi_server_shutdown(SHUTDOWN_FATAL, "Open failed for /dev/lightpen",
			    "xi_lightpen.c: InitLightpen()");
    }
    param.pen_distance = 5;
    param.pen_time = 50;
    if (ioctl(gtfd, FB_SETLIGHTPENPARAM, &param) < 0) {
	osi_server_shutdown(SHUTDOWN_FATAL, "Set parameters failed for lightpen",
			    "xi_lightpen.c: InitLightpen()");
    }
    map[0] = 1;
    InitPointerDeviceStruct(pdev, map, 1, NULL, NULL, NULL);
    InitFocusClassDeviceStruct(pdev);
    ((DeviceIntPtr) pdev)->valuator->axes->resolution = 1;
    ((DeviceIntPtr) pdev)->valuator->axes->min_value = 0;
    ((DeviceIntPtr) pdev)->valuator->axes->max_value = 1500;
    ((DeviceIntPtr) pdev)->focus->win = GlobalRoot->topchild;

    InitButtonClassDeviceStruct(pdev, 32, map);
    ledFeed->CtrlProc = ledCtrlProc;
    ledFeed->ctrl.led_values = 0;
    ((DeviceIntPtr) pdev)->leds = ledFeed;
    close(fd);
    Fork_PostScript_Process("/NeWS 3 0 findpackage beginpackage \
 (NeWS/lightpen.ps) LoadFile pop");
    return (Success);
}

#endif				/* XINPUT */
#endif /* SYSV */
