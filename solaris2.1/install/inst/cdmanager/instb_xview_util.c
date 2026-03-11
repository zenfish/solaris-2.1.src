
/*      Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
        Sun considers its source code as an unpublished, proprietary
        trade secret, and it is available only under strict license
        provisions.  This copyright notice is placed here only to protect
        Sun in the event the source is deemed a published work.  Dissassembly,
        decompilation, or other means of reducing the object code to human
        readable form is prohibited by the license agreement under which
        this code is provided to the user or company in possession of this
        copy.

        RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the 
        Government is subject to restrictions as set forth in subparagraph 
        (c)(1)(ii) of the Rights in Technical Data and Computer Software 
        clause at DFARS 52.227-7013 and in similar clauses in the FAR and 
        NASA FAR Supplement.
 */

/*
 * instb_xview.c - Notify and event callback function stubs.
 */

#include <stdio.h>
#include <sys/param.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <xview/xview.h>
#include <xview/font.h>
#include <xview/panel.h>
#include <xview/textsw.h>
#include <xview/rect.h>
#include <xview/xv_xrect.h>
#include <xview/win_input.h>
#include <xview/openmenu.h>
#include <xview/scrollbar.h>
#include "instb_defs.h"
#include "instb_types.h"
#include "instb_ui.h"
#include "instb_xview.h"
#include "instb_xview_extern.h"
#include "instb_app.h"
#include "instb_category.h"
#include "instb_extern.h"
#include "instb_info_file.h"
#include "instb_strings.h"
#include "instb_errs.h"



/*
 * turns on and off the display of the current application
 */
set_curapp_items(toggle, row, col)
int toggle;
short row;
short col;
{

	if (toggle == INSTB_INUSE) {
	/* make properties selection of current application selectable */
        	xv_set(instb_base->prop_menu_curappitem, MENU_INACTIVE,
		    FALSE, 0);
        	xv_set(instb_app_menus->prop_item, MENU_INACTIVE, FALSE, 0);

	/*
	 * Check each of the other menu items to see if they should be
	 * selectable
	 */
		if(Curapp.instlist[0].name[0] != NULL) {
			xv_set(instb_app_menus->inst_item, MENU_INACTIVE, FALSE,
			    0);
		}
		else {
			xv_set(instb_app_menus->inst_item, MENU_INACTIVE, TRUE,
			    0);
		}
		if(Curapp.textlist[0].name[0] != NULL) {
			xv_set(instb_app_menus->text_item, MENU_INACTIVE, FALSE,
			    0);
		}
		else {
			xv_set(instb_app_menus->text_item, MENU_INACTIVE, TRUE,
			    0);
		}
		if(Curapp.runlist[0].name[0] != NULL) {
			xv_set(instb_app_menus->run_item, MENU_INACTIVE, FALSE,
			    0);
		}
		else {
			xv_set(instb_app_menus->run_item, MENU_INACTIVE, TRUE,
			    0);
		}
	/*
	 * Set the color of the current application correctly
	 */
		Disp_array[(row * (Maxcolumn + 1)) + col].repaint
		    = INSTB_REPAINT;
		display_rect(row, col, display, instb_base->app_cnvs_xid);

	/* Set the new values for the Curapp popup */
		curapp_prop_show();
	}
	else {
	/* make properties selection of current application unselectable */
        	xv_set(instb_base->prop_menu_curappitem, MENU_INACTIVE,
		    TRUE, 0);
        	xv_set(instb_app_menus->prop_item, MENU_INACTIVE, TRUE, 0);

		xv_set(instb_app_menus->inst_item, MENU_INACTIVE, TRUE,
		    0);
		xv_set(instb_app_menus->text_item, MENU_INACTIVE, TRUE,
		    0);
		xv_set(instb_app_menus->run_item, MENU_INACTIVE, TRUE,
		    0);
		destroy_curapp_menus();
	/*
	 * Set the color of the current application correctly
	 */
		Disp_array[(row * (Maxcolumn + 1)) + col].repaint
		    = INSTB_REPAINT;
		display_rect(row, col, display, instb_base->app_cnvs_xid);
	}
}
/*
 * disp_cat
 *
 * Calls the window repaint procedure to display the applications from
 * the Current category
 *
 * 1. Calls disp_curcatmsg() to Update
 * the instb_base.curcat_msg field to read the correct directory.
 * 2. Asks for the applications to be displayed from origin (0,0).
 *
 *
 */
disp_cat()
{

	int newwidth, newheight;
	disp_curcatmsg();
	/* Set up the display array for the current category */
	setup_disp_array();


	newwidth = (int) xv_get(instb_base->app_cnvs, XV_WIDTH);
	newheight = (int) xv_get(instb_base->app_cnvs, XV_HEIGHT);

	Height = TOP_MARGIN + Row_incr * (Endrow + 2);
	Width = LEFT_MARGIN + Column_incr * (Maxcolumn + 2);

	
	if (Height - TOP_MARGIN > newheight)
		newheight = Height;
	else
		newheight += TOP_MARGIN;

	if (Width - LEFT_MARGIN > newwidth)
		newwidth = Width;
	else
		newwidth += LEFT_MARGIN;
	xv_set(instb_base->app_cnvs,
		CANVAS_HEIGHT,	newheight, CANVAS_WIDTH, newwidth, 0);
	xv_set(instb_base->app_scroll_v, SCROLLBAR_VIEW_START, 0, NULL);
	xv_set(instb_base->app_scroll_h, SCROLLBAR_VIEW_START, 0, NULL);


	/* Now repaint the screen */
	app_repaint_hdlr(instb_base->app_cnvs, instb_base->app_cnvs_pw,
	    display, instb_base->app_cnvs_xid, NULL);
}

/*
 * undisp_cat
 *
 * Sets Curcat = INSTB_NOTINUSE;
 *
 * 1. Calls the repaint procedure to clear the current view window.
 * The repaint procedure must key on Curcat = NULL.
 * area
 */
undisp_cat()
{
	APP_INDEX i, j;
#ifdef DEBUG
	fprintf(Outfile, "Entering undisp_cat\n");
#endif DEBUG


	clear_curapp();
	Curcat = INSTB_NOTINUSE;
	/*
	 * Now clear the display array
	 *
	 */
	app_repaint_hdlr(instb_base->app_cnvs, instb_base->app_cnvs_pw,
	    display, instb_base->app_cnvs_xid, NULL);
	clear_disp_array(0, 0, Endrow, Maxcolumn);
	Endrow = INSTB_NOTINUSE;
	Endcolumn = INSTB_NOTINUSE;
			
}

/*
 * display_error
 *
 * Displays error message in frame footer
 */
display_error(string)
char *string;
{
#ifdef DEBUG
	fprintf(Outfile, "Display error called. String is %s\n", string);
#endif DEBUG
	xv_set(instb_base->base, FRAME_LEFT_FOOTER, string, 0);
}
/*
 * display_footer
 *
 * Displays Notification message in frame footer
 */
display_footer(string)
char *string;
{
#ifdef DEBUG
	fprintf(Outfile, "Display footer called. String is %s\n", string);
#endif DEBUG
	xv_set(instb_base->base, FRAME_LEFT_FOOTER, string, 0);
}

/*
 * clear_error
 *
 * Clears error message in frame footer
 */
clear_error()
{
#ifdef DEBUG
	fprintf(Outfile, "Clear error called \n");
#endif DEBUG
	xv_set(instb_base->base, FRAME_LEFT_FOOTER, INSTB_NOERROR, 0);
}
openwin_check(argc, argv)
int argc;
char **argv;
{

	int i;

/*
 * Would like to have a simple method for determining whether Openwindows
 * is running. Release 1 used the NEWSSERVER parameter. This was not a good
 * choice.
 *
 * Would prefer it if xview handled this, but unfortunately, xv_init
 * does a core dump if the machine it is executing on isn't running OW.
 * Also, simply checking the DISPLAY parameter isn't complete, since
 * the user could set DISPLAY on the command line
 * Hence, we do the following:
 *
 * 1. Check for display parameter
 * 2. Check for command line arguments
 *	flag 		-Wr
 *	long form 	-display
 *
 * These checks are satisfactory, except for the following:
 *	- What if the arguments to be tested are changed (not likely)
 *	- The situation could occur where a user rlogs in to a machine
 *	  running OW, doesn't set display, 
 *	  and attempts to execute CDmanager. OW allows this, and
 *	  the frame appears on the server's monitor.
 *	  The checks being performed would not allow this, which from a UI
 *	  standpoint is preferable.
 *	- What if the user simply runs xinit and specifies the display on that
 *	  command line. This should be allowed, but we can't check for it.
 */ 

#ifdef NO_OPENWINCHECK
	return(INSTB_OK);
#else !NO_OPENWINCHECK
/* Release 2 change - look for DISPLAY, rather than NEWSSERVER */
	if(getenv(INSTB_OPENWINCHECK) != NULL)
		return(INSTB_OK);

	/*
	 * If DISPLAY environment variable is not present,
	 * check for command line args to see if display is set there
	 */
	for (i = 1; i < argc; i++) {

		if (strcmp(argv[i], INSTB_OPENWINFLAG) == 0)
			return(INSTB_OK);

		if (strcmp(argv[i], INSTB_LONG_OPENWINFLAG) == 0)
			return(INSTB_OK);
	}
	/*
	 * If we've gotten to this point, then assume OW is not running
	 */
	return(INSTB_NOTOK);
#endif NO_OPENWINCHECK
}
