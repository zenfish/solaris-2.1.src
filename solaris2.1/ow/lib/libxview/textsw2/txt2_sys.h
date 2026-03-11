#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_sys.h 1.7 90/11/27";
#endif
#endif

/*
 *	(c) Copyright 1989 Sun Microsystems, Inc. Sun design patents 
 *	pending in the U.S. and foreign countries. See LEGAL NOTICE 
 *	file for terms of the license.
 */

/*
 *	this is the accumulation of the system includes
 *	that are needed for the text package to function
 */

#ifndef xview_text_sys_DEFINED
#define xview_text_sys_DEFINED

#include <ctype.h>
#include <sys/types.h>
/*#include <sys/wait.h> */
#include <pixrect/pixrect.h>

#include <X11/Xlib.h>

/*#include <xview_private/ntfy.h>*/
#include <xview/rect.h>
#include <xview/rectlist.h>
#include <xview/scrollbar.h>
#include <xview/seln.h>

#include <xview/window.h>
#include <xview/openwin.h>
#include <xview/frame.h>
#include <xview/pkg.h>
#include <xview/win_input.h>

#endif xview_text_sys_DEFINED
