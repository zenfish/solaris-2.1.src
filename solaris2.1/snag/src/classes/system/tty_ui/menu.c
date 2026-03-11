#ident "@(#)menu.c 1.2 91/12/09 SMI"

/*
 *  Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
 */


/*
 *	File:		menu.c
 *
 *	Description:	This file contains the routines needed to display
 *			an ETI menu.
 */

#include <menu.h>
#include <malloc.h>
#include <sys/types.h>
#include <sys/param.h>
#include "tthostmgr.h"

/* Application-specific commands */
#define	QUIT	(MAX_COMMAND + 1)
#define	CR	(QUIT + 1)
#define KEY_RETURN_TO_MAIN      (CR+1)



#ifdef __STDC__
static	int	my_driver(MENU	*, int, ITEM **);
static	int	get_request(WINDOW *);
#else
static	int	my_driver();
static	int	get_request();
#endif

extern	int	LINES;
extern	int	COLS;
/*
 * The following flags are used for forcing a return to the main menu.
 * A return is only possible if the program is in a certain state;
 * hence, the possible_return flag is set by a caller. Once this is
 * set and the user types Control Q, the return_to_main flag is set
 * and the caller takes appropriate actions to re-display the main menu.
 */
extern  int     possible_return; /* Flag = TRUE, can return to main */
extern  int     return_to_main; /* Flag = TRUE, return to main menu*/




/*
 * menu_show:
 *
 *	This routine is the main driver for menu display and
 *	keyboard interaction.
 *
 *	Input:  handle of menu to display, and row position on
 *		the screen at which to display the menu.
 */

int
#ifdef __STDC__

menu_show(
	MENU	*menu,		/* menu handle */
	int	row_pos,	/* row position to display */
	int	selected_item)	/* selected item when menu is displayed */

#else

menu_show(menu, row_pos, selected_item)
	MENU	*menu;		/* menu handle */
	int	row_pos;	/* row position to display */
	int	selected_item;	/* selected item when menu is displayed */

#endif
{
	WINDOW	*w;
	ITEM	*item = NULL;
	ITEM	**items;
	int	nrows, ncols;
	int	col_pos;
	int	done = FALSE;
	int	c;
	int	offset;
	int	border_flg = 1;		/* 1=show border, 0=no border */

	/* Get smallest window size */
	scale_menu(menu, &nrows, &ncols);

	/*
	 * Clip row position to ensure that at least one
	 * menu item, plus border (if any) is displayed.
	 */
	offset = 2*border_flg + 2;
	if (row_pos >= (LINES-offset))
		row_pos = LINES - offset;

	/*
	 * Set number of menu rows to be displayed.  We assume
	 * one column per menu.
	 */
	nrows = LINES - row_pos - 2*border_flg;
	set_menu_format(menu, nrows, 1);
	if (nrows > item_count(menu))
		nrows = item_count(menu);

	/* Select correct item to be selected when menu is displayed */
	items = menu_items(menu);
	set_current_item(menu, items[selected_item]);

	/* Create the menu */
	col_pos = (COLS - ncols - 2*border_flg)/2;
	w = newwin(nrows+2*border_flg, ncols+2*border_flg,
	    row_pos, col_pos);

	set_menu_win(menu, w);
	set_menu_sub(menu, derwin(w, nrows, ncols, 1, 1));

	/* Enable arrow keys on keypad */
	keypad(w, 1);

	/* Show border if needed */
	if (border_flg)
		box(w, 0, 0);

	/* Display the menu */
	post_menu(menu);
	wrefresh(w);

	/* Event loop */
	while (! done) {
		switch (menu_driver (menu, c = get_request (w))) {

			case E_OK:
				if( item_opts(current_item(menu)) == 0)
					menu_driver (menu, c);
				break;

			case E_UNKNOWN_COMMAND:
				done = my_driver(menu, c, &item);
				break;

			default:
				beep ();	/* signal error */
				break;
		}
	}

	/* Bring down the menu and cleanup */
	unpost_menu(menu);
	werase(w);
	wrefresh(w);
	delwin(menu_sub(menu));
	delwin(w);
	return (item_index(item));
}




/*
 * my_driver:
 *
 *	Handle application-specific events.  A RETURN signifies
 *	menu item selection.
 */

static int
#ifdef __STDC__

my_driver(
	MENU	*m,		/* menu being displayed */
	int	c,		/* event character */
	ITEM	**item)		/* menu item selected */

#else

my_driver(m, c, item)
	MENU	*m;		/* menu being displayed */
	int	c;		/* event character */
	ITEM	**item;		/* menu item selected */

#endif

{
	*item = NULL;

	switch (c) {

	case QUIT:
		return (TRUE);

	case CR:
		*item = current_item(m);
		return (TRUE);

        case KEY_RETURN_TO_MAIN:
                if(possible_return == TRUE) {
                        return_to_main = TRUE;
                        return(TRUE);
                } else {
                        break;
                }

	}

	beep(); /* signal error */
	return (FALSE);
}



/*
 * get_request:
 *
 *	Virtual key mapping to define application commands
 */

static	int

#ifdef __STDC__

get_request(
	WINDOW	*w)	/* window in which the event occurred */

#else

get_request (w)
	WINDOW	*w;	/* window in which the event occurred */

#endif
{
	int	c;

	c = wgetch (w); /* read a character */

	switch (c) {
		case 0x0D:	/* CR */	return  CR;

		case 0x0e:	/* ^N */	return  REQ_NEXT_ITEM;
		case 0x10:	/* ^P */	return  REQ_PREV_ITEM;
		case KEY_HOME:			return  REQ_FIRST_ITEM;
		case KEY_LL:			return  REQ_LAST_ITEM;

		case KEY_LEFT:			return  REQ_LEFT_ITEM;
		case KEY_RIGHT:			return  REQ_RIGHT_ITEM;
		case KEY_UP:			return  REQ_UP_ITEM;
		case KEY_DOWN:			return  REQ_DOWN_ITEM;

		case 0x15:	/* ^U */	return  REQ_SCR_ULINE;
		case 0x04:	/* ^D */	return  REQ_SCR_DLINE;
		case 0x06:	/* ^F */	return  REQ_SCR_DPAGE;
		case 0x02:	/* ^B */	return  REQ_SCR_UPAGE;

		case 0x18:	/* ^X */	return  REQ_CLEAR_PATTERN;
		case 0x08:	/* ^H */	return  REQ_BACK_PATTERN;
		case 0x01:	/* ^A */	return  REQ_NEXT_MATCH;
		case 0x1a:	/* ^Z */	return  REQ_PREV_MATCH;

		case 0x14:	/* ^T */	return  REQ_TOGGLE_ITEM;

                /*
                 * Control Q causes a return to the main menu.
                 */
                case 0x11:      /* ^Q */        return  KEY_RETURN_TO_MAIN;

	}
	return (c);
}



/*
 * do_menu:
 *
 *	Generic utility for creating/displaying/destroying a fixed-sized menu
 *	that uses menu items either statically defined in msg_master or
 *	passed in via strings.  It also displays the associated prompt and 
 *	interaction text associated with the menu
 *
 *	Returns, index of selected entry.
 */

int
#ifdef __STDC__

do_menu(
	Hostid_msg	msgid,		/* msg id of instruction message */
	Menu_desc	desc[],		/* menu item descriptions */
	int		menu_size,	/* number of menu items */
	Hostid_msg	interaction,	/* msg id of interaction message */
	int		select_item,	/* item in the menu to select */
	Info_header	info_strings)	/* additional header informational strings */

#else

do_menu(msgid, desc, menu_size, interaction, select_item, info_strings)
	Hostid_msg	msgid;		/* msg id of instruction message */
	Menu_desc	desc[];		/* menu item descriptions */
	int		menu_size;	/* number of menu items */
	Hostid_msg	interaction;	/* msg id of interaction message */
	int		select_item;	/* item in the menu to select */
	Info_header	info_strings;	/* additional header informational strings */
#endif

{
	ITEM	**i, **items;
	MENU	*m;
	int	j,n;
	int	numlines;
	int	ret;

	/* Make sure libcurses has been initialized */
	(void) start_curses();

	/* Print instructions for the attribute being solicitted */
	j = (COLS - strlen(SMSG(msgid))) / 2;
	(void) print_message(SMSG(msgid), 0, &n, j);
	numlines = n + 1;

	/* Print any additional informational header strings */
	for(j=0; j< info_strings.numstr; j++) {
		/* Print canned string if it exists */
		if( info_strings.substrings[j].msgid != INVALID_MSGID) {
			(void) print_message(SMSG
				(info_strings.substrings[j].msgid), numlines,
				&n, 0);
		} else {	 /* Otherwise, print string passed in */
			(void) print_message(info_strings.substrings[j].token, 
				numlines, &n, 0);
		}
		numlines = numlines + n;
	}
	
	/* Create menu items */
	i = items = (ITEM **)malloc((menu_size+1) * sizeof (ITEM *));
	for (n=0; n < menu_size; n++, *i++) {
		/* if the msgid exists, use the 'canned' string, 
		 * otherwise, use the string passed in */
		if( desc[n].msgid != INVALID_MSGID) {
			*i = new_item(SMSG(desc[n].msgid), "");
			if( desc[n].msgid == TAG(BLANK_LINE))
				item_opts_off(*i,O_SELECTABLE);
		} else 	 /* Otherwise, used string passed in */
			*i = new_item((desc[n].token), "");
  	}
	*i = NULL;

	/* Print instructions for menu interaction */
	(void) print_message(SMSG(interaction), numlines+n+10, &n, 0);

	/* Create menu */
	m = (MENU *) new_menu(i=items);

	/* Display menu, selected item is returned. */
	ret = menu_show(m, numlines+2, select_item);

	free_menu(m);
	while (*i)
		free_item(*i++);

	clear();
	refresh();

	return (ret);
}

