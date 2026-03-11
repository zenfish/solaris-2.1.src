#if !defined(lint) && defined(sccs)
static char sccsid[] = "@(#)vacation_ifc.c 2.16 91/08/29 Copyr 1990 Sun Micro";
#endif

/*	Copyright (c) 1987, 1988, Sun Microsystems, Inc.  All Rights Reserved.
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
	NASA FAR Supplement. */

/*
 * Mailtool - building menus for the cmdpanel
 */

#include <stdio.h>
#include <errno.h>
#include <signal.h>
#include <ctype.h>
#include <string.h>
#include <xview/window_hs.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/file.h>
#ifdef SVR4 
#include <unistd.h> 
#include <sys/kbd.h> 
#include <sys/kbio.h>
#else 
#include <sundev/kbd.h>
#endif SVR
#include <xview/panel.h>
#include <xview/text.h>
#include <xview/font.h>
#include <xview/xview.h>

#include "ds_popup.h"
#include "glob.h"
#include "tool.h"
#include "mle.h"
#include "instrument.h"

#define FORWARDFILE	".forward"
#define BACKUPSUFFIX	"..BACKUP"

static Menu     mt_vacation_menu;	
extern char	*sys_errlist[];

static Frame		vacation_frame;
static Frame		vacation_panel;
static Textsw		vacation_textsw;
static Panel_item	vacation_button;
static void		vacation_not_start();

mt_update_vacation_data(panel_item, event)

Panel_item	panel_item;
Event		*event;

{
	char		forwardfile[256];
	char		messagefile[256];
	FILE		*fwdfile;
	Rect		*win_rect;
	Rect		*item_rect;
	int		answer;

	fwdfile = NULL;
	answer = FALSE;

	sprintf(forwardfile, "%s/%s", getenv("HOME"), FORWARDFILE);

	if (access(forwardfile, F_OK) == 0 && !mt_vacation_running()) {

                /* STRING_EXTRACTION -
                 *
                 * This confirmation window is brought up when the user
                 * tries to update the vacation status when the user is
                 * already using a .forward file.
                 */
		answer = mt_vs_confirm(vacation_frame, FALSE,
			gettext("Start Vacation"), gettext("Cancel"),
			gettext(
"You are already using the forwarding facility for\n\
something other then Vacation.  While Vacation is\n\
running this other forwarding activity will be\n\
suspended. Is it still OK to start Vacation?"));

		if (!answer)
			return;

		if (mt_backup_forwardfile(forwardfile) < 0)
			return;
	}

	sprintf(messagefile, "%s/.vacation.msg", getenv("HOME"));

	if ((int) xv_get(vacation_textsw, TEXTSW_MODIFIED) &&
	    (textsw_store_file(vacation_textsw, messagefile, 0, 0) != 0)) {

		vacation_not_start (vacation_frame, messagefile, errno);

		/* restore the original .forward file */
		if (answer)
			mt_recover_forwardfile(forwardfile);
		return;
	}

	/* since textsw always saves the original file (either from
	 * textsw_store_file or save from textsw menu), remove it
	 */
	strcat(messagefile, "%");
	(void) unlink(messagefile);

	if ((fwdfile = fopen(forwardfile, "w")) == NULL) {
		vacation_not_start (vacation_frame, forwardfile, errno);

		/* restore the original .forward file */
		if (answer)
			mt_recover_forwardfile(forwardfile);
		return;
	}
	fchmod(fileno(fwdfile), 0644);

#ifdef SVR4
	fprintf(fwdfile, "\\%s, \"|/usr/bin/vacation %s\"\n",
		mt_value("USER"), mt_value("USER"));
#else
	fprintf(fwdfile, "\\%s, \"|/usr/ucb/vacation %s\"\n",
		mt_value("USER"), mt_value("USER"));
#endif SVR4
	fclose(fwdfile);

#ifdef SVR4
	system("/usr/bin/vacation -I");
#else
	system("/usr/ucb/vacation -I");
#endif SVR4

        /* STRING_EXTRACTION -
         *
         * "Change" is the action button at the bottom of the panel
         */
	xv_set(vacation_button,
		PANEL_LABEL_STRING, gettext("Change"),
		XV_HELP_DATA, "mailtool:VacationPopupChange",
		0);

	win_rect = (Rect *) xv_get(vacation_panel, WIN_RECT);
	item_rect = (Rect *) xv_get(vacation_button, PANEL_ITEM_RECT);

	xv_set(vacation_button, XV_X,
		win_rect->r_width/2 - item_rect->r_width/2, 0);

	mt_vacation_label(TRUE);
}

mt_create_vacation_frame()

{
	Notify_value	vacation_event_proc();

	vacation_frame = xv_create(mt_frame, FRAME_CMD, 
			FRAME_SHOW_RESIZE_CORNER, TRUE,
			0);

	(void)notify_interpose_event_func(vacation_frame,
			vacation_event_proc, NOTIFY_SAFE);

        /* STRING_EXTRACTION -
         *
         * Vacation Setup is the title of the vacation frame.
         */
	mt_label_frame(vacation_frame, gettext("Vacation Setup"));

	vacation_textsw = xv_create(vacation_frame, TEXTSW, 
				WIN_ROWS, 	15, 
				WIN_X,		0,
				WIN_Y,		0,
				0);
	vacation_panel = xv_get(vacation_frame, FRAME_CMD_PANEL); 

	xv_set(vacation_panel,
		WIN_ROWS, 	2, 
		WIN_COLUMNS,	50,
		WIN_X,		0,
		WIN_BELOW,	vacation_textsw,
		0);

	xv_set(vacation_textsw,
		WIN_WIDTH, 	xv_get(vacation_panel, WIN_WIDTH), 
		0);

        /* STRING_EXTRACTION -
         *
         * "Start" is the action button at the bottom of the frame where
         * you compose the vacation message.
         */
	vacation_button = xv_create(vacation_panel, PANEL_BUTTON,
				PANEL_LABEL_STRING, gettext("Start"),
				PANEL_NOTIFY_PROC, mt_update_vacation_data,
				XV_Y,		xv_row(vacation_panel, 0),
				XV_HELP_DATA, "mailtool:VacationPopupStart",
				0);

	(void)xv_set(vacation_panel, PANEL_DEFAULT_ITEM, vacation_button, 0);
	ds_center_items(vacation_panel, 0, vacation_button, 0);

	window_fit(vacation_frame);
}

int
mt_start_vacation_proc(menu, menu_item)

Menu		menu;
Menu_item	menu_item;

{
	char		messagefile[256];
	int		vacation_running;
	Rect		*win_rect;
	Rect		*item_rect;
	FILE		*d_ptr;

	sprintf(messagefile, "%s/.vacation.msg", getenv("HOME"));

	vacation_running = mt_vacation_running();

	TRACK_BUTTON(menu, menu_item, "start_vacation");

	if (!vacation_frame) {
		mt_create_vacation_frame();
		ds_position_popup(mt_frame, vacation_frame, DS_POPUP_LOR);
	}

	if (vacation_running)
	{
		xv_set(vacation_button,
			PANEL_LABEL_STRING, gettext("Change"),
			XV_HELP_DATA,   "mailtool:VacationPopupChange",
			0);
	}
	else
	{
                /* STRING_EXTRACTION -       
                 *                           
                 * "Start" is the button label at the bottom that will enable
                 * a vacation.               
                 */
		xv_set(vacation_button,
			PANEL_LABEL_STRING, gettext("Start"),
			XV_HELP_DATA,   "mailtool:VacationPopupStart",
			0);
	}

	if (access(messagefile, F_OK) != 0)
	{
		if ((d_ptr = fopen(messagefile, "w")) == NULL)
		{
			vacation_not_start (vacation_frame, messagefile, errno);
			return (-1);
		}
		fchmod (fileno(d_ptr), 0644);

                /* STRING_EXTRACTION -
		 *
		 * This string is the text of the vacation message that
		 * will be returned when mail is received and vacation
		 * is turned on.  This will form the actual text
		 * of a returned message.
		 */
		fprintf(d_ptr, gettext(
"Subject:  I am on vacation\n\
Precedence: junk\n\
\n\
Your mail regarding \"$SUBJECT\" will be read when I return.\n\
\n\
If you have something urgent, please contact...\n"));

		fclose(d_ptr);
	}

	xv_set(vacation_textsw, TEXTSW_FILE, messagefile, 0);

	win_rect = (Rect *) xv_get(vacation_panel, WIN_RECT);
	item_rect = (Rect *) xv_get(vacation_button, PANEL_ITEM_RECT);

	xv_set(vacation_button, XV_X,
		win_rect->r_width/2 - item_rect->r_width/2, 0);


	xv_set(vacation_frame, XV_SHOW, TRUE, 0);
	return (0);
}

int
mt_stop_vacation_proc(menu, menu_item)

Menu		menu;
Menu_item	menu_item;

{
	char		forwardfile[256];

	TRACK_BUTTON(menu, menu_item, "stop_vacation");

	sprintf(forwardfile, "%s/%s", getenv("HOME"), FORWARDFILE);
	unlink(forwardfile);
	mt_recover_forwardfile(forwardfile);

	mt_vacation_label(FALSE);

}

Menu
mt_gen_vac_menu(m, operation)

Menu		m;
Menu_generate	operation;

{
	int		i;
	Menu_item	start_item;
	Menu_item	stop_item;
	int		vacation_running;

	vacation_running = mt_vacation_running();

	switch (operation) {

	case MENU_DISPLAY:
		TRACK_BUTTON(m, 0, "vacation_menu");

		mt_vacation_menu = xv_create(XV_NULL, MENU, 0);
		
		/* STRING_EXTRACTION -
		 *
		 * Start/Change and Stop are menu labels.  Start/change
		 * starts up the vacation edit menu.  Stop disables
		 * automatice replies to received mail.
		 */
		start_item = xv_create(XV_NULL, MENUITEM,
			MENU_STRING,	gettext("Start/Change..."),
			MENU_ACTION_PROC, mt_start_vacation_proc,
			XV_HELP_DATA,   "mailtool:VacationStart",
			0);
	
		stop_item = xv_create(XV_NULL, MENUITEM,
			MENU_STRING,	gettext("Stop"),
			MENU_INACTIVE, !vacation_running,
			MENU_ACTION_PROC, mt_stop_vacation_proc,
			XV_HELP_DATA,   "mailtool:VacationStop",
			0);

		if (!vacation_running)
		{
			xv_set(mt_vacation_menu,
				MENU_APPEND_ITEM, start_item,
				0);

			xv_set(mt_vacation_menu,
				MENU_APPEND_ITEM, stop_item,
				0);
		}
		else
		{

			xv_set(mt_vacation_menu,
				MENU_APPEND_ITEM, stop_item,
				0);

			xv_set(mt_vacation_menu,
				MENU_APPEND_ITEM, start_item,
				0);
		}

		break;

	}

	return(mt_vacation_menu);
}

mt_vacation_label(on)

	int	on;

{
	char	label_buf[1024];
	char	*p, *label;
	char	already_on;
	char	*vacation_text;

        /* STRING_EXTRACTION -
         *
         * If you are running the vacation program, "[Vacation]" is displayed
         * at the end of your frame title.
         */
        vacation_text = gettext("[Vacation]");

	label = (char *)xv_get(mt_frame, FRAME_LABEL);

	if ((p = strrchr(label, '[')) == NULL || strcmp(p, vacation_text) != 0)
		already_on = FALSE;
	else
		already_on = TRUE;

	if (on && already_on || !on && !already_on)
		return;

	if (on) {
		strcpy(label_buf, label);
		strcat(label_buf, " ");
		strcat(label_buf, vacation_text);
	} else {
		*p = '\0';
		strcpy(label_buf, label);
	}

	xv_set(mt_frame, FRAME_LABEL, label_buf, 0);
}

static void
vacation_resize(frame)

	Frame	frame;

{
	int	n;

	/*
	 * The frame has been re-sized.  Layout the pop-up.  If we didn't
	 * do this then the bottom panel would change in size instead of
	 * the textsw
	 */
	(void)xv_set(vacation_panel, WIN_ROWS, 1, 0);

	n = (int)xv_get(frame, XV_HEIGHT) -
		 2*(int)xv_get(frame, XV_TOP_MARGIN) -
		 (int)xv_get(vacation_panel, XV_HEIGHT);

	xv_set(vacation_textsw, XV_HEIGHT, n, 0);
	xv_set(vacation_panel, WIN_BELOW, vacation_textsw, 0);

	ds_center_items(vacation_panel, 0, vacation_button, 0);
}

static Notify_value
vacation_event_proc(frame, event, arg, type)

	Frame		frame;
	Event		*event;
	Notify_arg	arg;
	Notify_event_type	type;

{
	Notify_value	value;

	value = notify_next_event_func(frame, (Notify_event) event, arg, type);

	if (event_action(event) == WIN_RESIZE)
		vacation_resize(frame);

	return(value);
}

static void
vacation_not_start (frame, filename, error)

	Frame	frame;
	char	*filename;
	int	error;

{
        /* STRING_EXTRACTION -
         *
         * This message is displayed when the vacation file could not
         * be read or written.  The first argument is the name of the file;
         * the second is the system error message.
         */
	mt_vs_warn(frame, gettext(
"Could not open\n\
%s\n\
%s\n\
Vacation not started"),
		filename,
		sys_errlist[error]);
}

mt_vacation_running()

{
	char	buf[256];
	FILE	*fp;
	int	retval = FALSE;

	sprintf(buf, "%s/%s", getenv("HOME"), FORWARDFILE);

	if ((fp = fopen(buf, "r")) == NULL)
		return(FALSE);
	
	buf[sizeof buf -1] = '\0';
	while (fgets(buf, (sizeof buf) - 1, fp) != NULL) {
#ifdef SVR4
		if (strstr(buf, "/usr/bin/vacation")) {
#else
		if (strstr(buf, "/usr/ucb/vacation")) {
#endif SVR4
			retval = TRUE;
			break;
		}
	}

	fclose(fp);
	return(retval);
}


mt_backup_forwardfile(file)

	char	*file;

{
	char	buf[256];

	strcpy(buf, file);
	strcat(buf, BACKUPSUFFIX);

	if (rename(file, buf) < 0) {
                /* STRING_EXTRACTION -
                 *
                 * We tried to make a backup copy of your .forward file, but
                 * it failed.  The first %s is the name of the rename
                 * target; the second %s is the system error string.
                 */
		mt_vs_warn(vacation_frame,
			gettext(
"Could not move .forward file to\n\
%s\n\
%s\n\
Vacation not started."),
			buf,
			sys_errlist[errno]);
	
		return(-1);
	}

	return(0);
}

mt_recover_forwardfile(file)

	char	*file;

{
	char	buf[256];

	strcpy(buf, file);
	strcat(buf, BACKUPSUFFIX);

	if (rename(buf, file) < 0) {

		if (errno == ENOENT)
			return(0);

                /* STRING_EXTRACTION -
                 *
                 * We tried to restore your original .forward file, but could
                 * not.  The first %s is the name of the original .forward file,                 * the second %s is the the system error string.
                 */
		mt_vs_warn(vacation_frame,
			gettext("Could not recover .forward file from\n%s\n%s"),
			buf,
			sys_errlist[errno]);
	
		return(-1);
	}

	return(0);
}
