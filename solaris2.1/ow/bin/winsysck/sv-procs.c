#ident "@(#)sv-procs.c	1.6 91/03/14 winsysck SMI"

/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#include <config/generic.h>
#include <portable/portable.h>

#include <stdlib.h>
#include <stdio.h>
#include <sys/ioccom.h>
#include <fcntl.h>
#ifdef SYSV
#include <sys/window_hs.h>
#include <sys/win_ioctl.h>
#else
#include <sunwindow/window_hs.h>
#include <sunwindow/win_ioctl.h>
#endif /* SYSV */

/*
 * If the WINDOW_PARENT environment variable isn't present,
 *	or if you can't open $WINDOW_PARENT,
 *	or if you can't get $WINDOW_PARENT's size (ie, it isn't a window),
 *	or if $WINDOW_PARENT's height is 0 (ie, it isn't in use),
 * then you can't connect to SunView.
 *
 * Do the ioctl here to avoid libsunwindows's error messages,
 * which are extraneous in this context.
 */

int
ConnectToSunView () {
    char *rootname;
    int rootfd;
    struct rect rootrect;

    if ((rootname=getenv("WINDOW_PARENT")) == NULL) return(0);
    if ((rootfd=open(rootname,O_RDONLY)) == -1) return(0);
    if (ioctl(rootfd, WINGETRECT, &rootrect) != 0) return(0);
    return(rootrect.r_height > 0);
}

int
DisconnectFromSunView () {
    return(1);
}
