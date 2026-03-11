#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)tty2_debug.c 1.6 90/10/30";
#endif
#endif

/*
 *	(c) Copyright 1989 Sun Microsystems, Inc. Sun design patents 
 *	pending in the U.S. and foreign countries. See LEGAL NOTICE 
 *	file for terms of the license.
 */

/*
 *	tty_debug.c	-- routines that are used for debugging output
 *			   for the terminal emulator stuff.
 *
 *	Jim Becker	11/13/89	Sun Microsystems, Inc.
 */

#include <xview_private/tty2_impl.h>
#include <xview_private/tty2_actions.h>
#include <xview_private/txt2_actions.h>


/*
 *	this is used to output the functions that are performed by
 *	the ttysw code to the output area. note that this depends
 *	on the use of the txt routines that are used for output
 */

extern	void
tty_debug_output_info( ttysw )
Ttysw			*ttysw;
{
	char		*p;

	/* convert the subaction to a string */
	switch( ttysw->subaction ) {
	case none:			p = "-none-";
		break;
	case auto_right_margin:		p = "auto_right_margin";
		break;
	case char_to_insert:		p = "char_to_insert";
		break;
	case clear_screen:		p = "clear_screen";
		break;
	case clr_eol:			p = "clr_eol";
		break;
	case clr_eos:			p = "clr_eos";
		break;
	case columns:			p = "columns";
		break;
	case delete_character:		p = "delete_character";
		break;
	case delete_line:		p = "delete_line";
		break;
	case enter_bold_mode:		p = "enter_bold_mode";
		break;
	case enter_ca_mode:		p = "enter_ca_mode";
		break;
	case enter_insert_mode:		p = "enter_insert_mode";
		break;
	case enter_reverse_mode:	p = "enter_reverse_mode";
		break;
	case enter_underline_mode:	p = "enter_underline_mode";
		break;
	case exit_attr_mode:		p = "exit_attr_mode";
		break;
	case exit_ca_mode:		p = "exit_ca_mode";
		break;
	case form_feed:			p = "form_feed";
		break;
	case has_meta_key:		p = "has_meta_key";
		break;
	case insert_character:		p = "insert_character";
		break;
	case insert_line:		p = "insert_line";
		break;
	case key_address:		p = "key_address";
		break;
	case key_down:			p = "key_down";
		break;
	case key_f1:			p = "key_f1";
		break;
	case key_home	:		p = "key_home";
		break;
	case key_f2:			p = "key_f2";
		break;
	case key_f3:			p = "key_f3";
		break;
	case key_f4:			p = "key_f4";
		break;
	case key_f5:			p = "key_f5";
		break;
	case key_f6:			p = "key_f6";
		break;
	case key_f7:			p = "key_f7";
		break;
	case key_f8:			p = "key_f8";
		break;
	case key_f9:			p = "key_f9";
		break;
	case key_left:			p = "key_left";
		break;
	case key_right:			p = "key_right";
		break;
	case key_up:			p = "key_up";
		break;
	case lines:			p = "lines";
		break;
	case move_insert_mode:		p = "move_insert_mode";
		break;
	case move_standout_mode:	p = "move_standout_mode";
		break;
	case parm_dch:			p = "parm_dch";
		break;
	case parm_delete_line:		p = "parm_delete_line";
		break;
	case parm_ich:			p = "parm_ich";
		break;
	case parm_insert_line:		p = "parm_insert_line";
		break;
	case parm_up_cursor:		p = "parm_up_cursor";
		break;
	case reset_all:			p = "reset_all";
		break;
	case ring_bell:			p = "ring_bell";
		break;
	case tab_char:			p = "tab_char";
		break;
	case up_half_line:		p = "up_half_line";
		break;
	default:			p = "*undefined action*";
		break;
	}

	/* output the stuff that we have */
	txt_dprintf( "(%2d,%2d) %s\n", ttysw->action_data[0],
		   ttysw->action_data[1], p );
}
