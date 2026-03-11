#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)tty2_sys.h 1.7 90/11/27";
#endif
#endif

/*
 *	(c) Copyright 1989 Sun Microsystems, Inc. Sun design patents 
 *	pending in the U.S. and foreign countries. See LEGAL NOTICE 
 *	file for terms of the license.
 */

/*
 *	system include files that are needed by the tty package 
 */

#ifndef xview_ttysw_sys_DEFINED
#define xview_ttysw_sys_DEFINED

#include <sys/types.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/ioctl.h>
#include <sys/resource.h>
#include <sys/stream.h>
#include <sys/errno.h>
#include <sys/wait.h>
#include <signal.h>
#include <pwd.h>
#include <stdio.h>

#include <X11/X.h>
#include <X11/Xlib.h>

#endif xview_ttysw_sys_DEFINED
