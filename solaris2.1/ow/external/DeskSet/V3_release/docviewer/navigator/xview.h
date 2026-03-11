#ifndef	_XVIEW_H
#define	_XVIEW_H

#ident "@(#)xview.h	1.34 91/06/06 Copyright 1990 Sun Microsystems, Inc."

// EP- to get to compile under SVR4 #include <strings.h>	
#include <sys/time.h>
#include <xview/xview.h>
#include <xview/panel.h>
#include <xview/canvas.h>
#include <xview/svrimage.h>
#include <xview/icon.h>
#include <xview/defaults.h>
#include "spothelp.h"


#define	DEFAULT_DOUBLE_CLICK	4  // default double-click timeout (X 1/10 sec)


BOOL	IsDoubleClick(struct timeval &, struct timeval &);

#endif	_XVIEW_H
