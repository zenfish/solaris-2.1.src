#ifndef lint
#ifdef sccs
static  char sccsid[] = "@(#)list.c 2.4 90/10/11 Copyr 1987 Sun Micro";
#endif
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
 * Mailtool - tool creation, termination, handling
 */

#include <stdio.h>
#include <errno.h>
#include <signal.h>
#include <ctype.h>
#include <sys/file.h>
#include <sys/types.h>
#include <sys/dir.h>
#include <sys/stat.h>
#include <sys/wait.h>

#include <xview/scrollbar.h>
#include <xview/window_hs.h>
#include <xview/panel.h>
#include <xview/text.h>
#include <xview/xview.h>

#include "tool.h"
#include "glob.h"
#include "instrument.h"

enum mt_browsetype {MT_SAVE, MT_COPY, MT_FOLDER};

Frame	mt_save_popup_frame;
Frame	mt_copy_popup_frame;
Frame	mt_folder_popup_frame;
Panel_item	folder_fillin;
Panel_item	copy_fillin;
Panel_item	save_fillin;
extern Panel_item	file_fillin;
void	mt_do_save();

enum mt_browsetype mt_browse;

char *
mt_get_current_file()

{
	char	*filename;

	filename = (char *)xv_get(file_fillin, PANEL_VALUE);

	if (filename == NULL || *filename == '\0')
	{
                /* STRING_EXTRACTION -
		 *
		 * You tried to do a folder operation without a folder name
		 * entered.  This is the error message.
		 */
		mt_vs_warn(mt_frame, gettext(
			"No Mail File specified.  Please enter one."));
		filename = NULL;
	}

	return(filename);
}


void
mt_set_new_folder(menu, menu_item)

Menu		menu;
Menu_item	menu_item;

{
	TRACK_BUTTON(menu, menu_item, "open_folder");

	strcpy(mt_folder, xv_get(file_fillin, PANEL_VALUE));
	if (strcmp(mt_folder, mt_mailbox) == 0)
		mt_new_folder("%", FALSE, FALSE, FALSE);
	else
		mt_new_folder(mt_folder, FALSE, FALSE, FALSE);
}
