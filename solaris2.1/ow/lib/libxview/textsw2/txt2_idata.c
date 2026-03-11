#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_idata.c 1.9 91/09/13";
#endif
#endif

/*
 * (c) Copyright 1989 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * txt2_idata.c	-- globally available internal data defined here. this
 * contains stuff that is shared throughout.
 */

#include	<xview_private/txt2_impl.h>

/*
 * GC data structures that are used by all the textsw instances
 */
GC              txt2_gcb;	/* blitting (BLock Transfer) */
GC		txt2_gcx;	/* caret rendering */
GC		txt2_gci;	/* caret inversion */
GC		txt2_gcc;	/* clearing */
GC		txt2_gct;	/* text rendering */

char            txt2_scratch[MAX_SIZE];	/* scratch buffer for strcpy()	 */


/*
 * Debugging or temporary textsw2 error routine support
 */

/* these are used for stream debugging, and are changed only by debugger */
short           txt_pty_debug;	/* outputs the pty/tty stream	 */
short           txt_subaction_debug;	/* outputs the tty subcommands	 */
short           txt_paint_debug;/* outputs the lines painted	 */
short           txt_defaults_debug;	/* debug loading of the defaults */
short           txt_popup_debug;/* debug popup event stream	 */
short           txt_trace_int_checks;	/* debug the tracking of obj int */
