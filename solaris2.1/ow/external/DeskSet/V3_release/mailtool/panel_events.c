#ident  "@(#)panel_events.c 2.7 91/05/14 Copyr 1987 Sun Micro"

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
 * Mailtool - generic processing of panel events
 */

#include <stdio.h>
#ifdef SVR4
#include <unistd.h>
#endif SVR4
#include <errno.h>
#include <signal.h>
#include <ctype.h>
#include <sys/types.h>
#include <sys/stat.h>
#ifdef SVR4
#include <sys/kbd.h>
#include <sys/kbio.h>
#else
#include <sundev/kbd.h>
#endif SVR4

#include <xview/panel.h>
#include <xview/text.h>
#include <xview/font.h>
#include <xview/xview.h>

#include "glob.h"
#include "tool.h"

char    *strcpy(), *strcat();

struct Menu_client_data {
	char           *fdir_name;	/* name of dir */
	time_t          fdir_time;	/* time fdir last modified */
	char           *path_string;	/* the concatenation of the items
					 * leading to this menu */
	char           *strtab;	/* string table for pullright menu */
};

static int	mt_mail_get_next_line();
static caddr_t	pullright_action_proc();


/*
 * use this procedure when you have an item in hand and want to achieve the
 * effect of having the operation specified by notify_proc and mask to occur.
 * separate procedure so can be used from mt_headersw_event_proc 
 */
void
mt_call_cmd_proc(item, event, notify_proc)
	Panel_item      item;
	Event          *event;
	Void_proc       notify_proc;
{
	Void_proc       old_notify_proc;

	if (notify_proc) {
		old_notify_proc = (void (*)())xv_get(
			item, PANEL_NOTIFY_PROC);
		if (notify_proc != old_notify_proc)
			xv_set(item, PANEL_NOTIFY_PROC, notify_proc, 0);
	}
	panel_begin_preview(item, event); /* panel_accept_preview
					 * assumes that the item
					 * has been inverted */
	panel_accept_preview(item, event);
	if (notify_proc)
		xv_set(item, PANEL_NOTIFY_PROC, old_notify_proc, 0);
}



