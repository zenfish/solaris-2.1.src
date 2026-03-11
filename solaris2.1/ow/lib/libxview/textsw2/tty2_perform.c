#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)tty2_perform.c 1.6 90/10/30";
#endif
#endif

/*
 *	(c) Copyright 1989 Sun Microsystems, Inc. Sun design patents 
 *	pending in the U.S. and foreign countries. See LEGAL NOTICE 
 *	file for terms of the license.
 */

/*
 *	tty_perform.c 	-- this is intended to be the guy that
 *			   performs the actions that are defined
 *			   by the pty subaction fields that are
 *			   composed from the raw character and 
 *			   escape sequence stream.
 *
 *	    *** this functionality is moved to txt_cmd_tty.c ***
 *
 *	Jim Becker	11/10/89	Sun Microsystems
 */

#include <xview_private/tty2_impl.h>
#include <xview_private/tty2_actions.h>
#include <xview_private/txt2_actions.h>

extern	int
tty_perform_action( ttysw )
Ttysw		*ttysw;
{
	int	      	status	= TTY_SUCCESS;

	return status;
}





