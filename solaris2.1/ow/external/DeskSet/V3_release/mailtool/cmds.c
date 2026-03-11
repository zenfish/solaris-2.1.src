#ident  "@(#)cmds.c 2.116 92/06/26 Copyr 1987 Sun Micro"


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
 * Mailtool - tool command handling
 */

#include <stdio.h>
#include <errno.h>
#include <signal.h>
#include <fcntl.h>
#include <ctype.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/param.h>
#include <sys/stat.h>
#ifdef	SVR4
#include <sys/kbd.h>
#include <sys/kbio.h>
#else
#include <sundev/kbd.h>
#endif	SVR4

#include <xview/sel_svc.h>
#include <xview/sel_attrs.h>
#include <xview/panel.h>
#include <xview/text.h>
#include <xview/font.h>
#include <xview/cursor.h>
#include <xview/window.h>
#include <xview/xview.h>
#include <xview/scrollbar.h>

#include "glob.h"
#include "tool.h"
#include "../maillib/obj.h"
#include "../maillib/assert.h"
#include "instrument.h"
#include "header.h"
#include "attach.h"
#include "mle.h"

#define DEBUG_FLAG mt_debugging
#include "debug.h"

#ifdef PEM
#include "/home/internet/pem-5.0/src/h/pem.h"
#endif PEM

#define	PRIMARY_PD_SELECTION	0x0010 
#define	PRIMARY_SELECTION	0x0001 
#define ELOGGINGMSG		-2



extern char	*sys_errlist[];
extern Panel_item	file_fillin;

void	mt_do_del(), mt_do_save();

static void	mt_do_deliver();
#ifdef PEM
static void	mt_do_deliver_pem();
#endif PEM
static void	mt_set_nomail();
static void	mt_do_sort();
void		mt_do_undel();
static int	msort_compare_proc();
static char	*mt_get_file();
struct msg	*mt_any_selected();

extern Frame	mt_undel_frame;

extern long	mt_msgsizewarning;
extern long	mt_msgsizelimit;

int	mt_submit_attachment();

struct sort_rec {
	int	sr_link;
	struct msg *sr_msg;
	int	sr_key;
	char	*sr_keystr;
};


/* notify procs, in alphabetical order */


/*
 * Cancel the current reply (or send, or forward).
 */
void
mt_do_cancel(ptr)

	struct reply_panel_data *ptr;
	
{
	Panel           panel;
	Textsw		next_split;
	char		scratch[256];

        /* STRING_EXTRACTION -
         *
         * "Clear Window" and "Do Not Clear Window" are button labels.
         * "Are you sure you want to Clear window?" is a notice prompt.
         * This notice comes up when you hit the Clear button in the
         * compose window
         */

	if (mt_compose_window_inuse(ptr) &&
		!mt_vs_confirm(ptr->replysw, TRUE, 
		gettext("Clear Window"),
		gettext("Do NOT Clear Window"),
		gettext("Are you sure you want to Clear window?")))
	{
		return;
	}

	while (next_split = (Textsw)textsw_next(
		(Textsw)textsw_first(ptr->replysw)))
		(void)notify_post_destroy(next_split, DESTROY_CLEANUP,
					NOTIFY_IMMEDIATE);
	mt_clear_compose_window(ptr);
	ptr->inuse = FALSE;

}

/*
 * Commit the current set of changes.
 */
/* ARGSUSED */
void
mt_commit_proc(menu, menu_item)
	Menu      	menu;
	Menu_item       menu_item;
{
	TRACK_BUTTON(menu, menu_item, "save_changes");
	/* Check first if in-box is empty */
	if ((strcmp(mt_folder, name_none) == 0)
	   || (strcmp(mt_folder, mt_mailbox) == 0))
		mt_new_folder("%", FALSE, FALSE, FALSE, FALSE);
	else
		mt_new_folder(mt_folder, FALSE, FALSE, FALSE, FALSE);
}

/* Compose a new mail message.
 */
void
mt_comp_proc(menu, item)
	Menu		menu;
	Menu_item	item;
{
	struct reply_panel_data *ptr;
	struct msg	*m;
	int             orig;
	int		lower_context;
	int		option;
	Msg_attr	flag;
	struct header_data *hd;

	option = (int) xv_get(item, MENU_CLIENT_DATA);

	orig = (option > 1);

#ifdef INSTRUMENT
	if (orig) {
		TRACK_BUTTON(menu, item, "forwared_msg");
	} else {
		TRACK_BUTTON(menu, item, "compose_new_msg");
	}
#endif INSTRUMENT
	
	/* orig says whether we are to have the original text included */

	/* allocate a frame for the composition session */

	if (!(ptr = mt_get_compose_frame(menu)))
		return;

	xv_set(ptr->reply_panel, PANEL_DEFAULT_ITEM, ptr->dest_fillin, 0);

	/* ZZZ: too bad that we can't use menu to get the header data */
	hd = mt_get_header_data(mt_frame);
	mt_save_curmsgs(hd);

	if (orig)
	{
		lower_context = (int)xv_get(ptr->replysw, TEXTSW_LOWER_CONTEXT);

		/* work around to suppress scrolling as you insert */
		(void) xv_set(ptr->replysw, TEXTSW_LOWER_CONTEXT, -1, 0);

		if (mt_any_selected())
			flag = MSG_SELECTED;
		else
			flag = MSG_CURRENT;

		/* Now we look for selected messages */
	
		for( m = FIRST_NDMSG(current_folder); m != NULL;
		     m = NEXT_NDMSG( m ) )
		{
			if (msg_methods.mm_get(m, flag))
			{
				if (m->mo_subject != NULL)
				{
					xv_set(ptr->subject_fillin, PANEL_VALUE,
						m->mo_subject, 0);
				}

				if (!mt_include_msg(m, ptr->replysw, FALSE,
						ptr)) {
					return;
				}
			}
		}

		/* Set insertion point to be top of textsw */
		(void)xv_set(ptr->replysw,
			TEXTSW_LOWER_CONTEXT, lower_context,
			TEXTSW_INSERTION_POINT, 0,
			0);
	}
	
	mt_display_reply(ptr);

}


/*
 * Copy the selected message to the specified file.
 */
/* ARGSUSED */
void
mt_copy_proc(menu, menu_item)

Menu		menu;
Menu_item	menu_item;

{
	char	*file;
	Msg_attr flag;
	struct header_data *hd;

	TRACK_BUTTON(menu, menu_item, "copy_msg");

	if (mt_any_selected())
		flag = MSG_SELECTED;
	else
		flag = MSG_CURRENT;

	if ((file = mt_get_file(mt_frame, file_fillin)) != NULL) {
		/* ZZZ: we can't use "menu" to find the header data because
		 * menu is not bound with header data and it may be NULL.
		 */
		hd = mt_get_header_data(mt_frame);
		mt_do_save(hd, 0, flag, file);
	}

	return;
}

/* ARGSUSED */

/* put the currently selected items to the shelf */

void
mt_copyshelf_proc(menu, menu_item)
	Menu		menu;
	Menu_item	menu_item;
{
	struct msg	*m;
	char           *file;
	extern char    *index();

	if (mt_nomail) {
		mt_nomail_warning();
		return;
	}

	TRACK_BUTTON(menu, menu_item, "copyshelf_msg");

	make_selection(SELN_SHELF);
}


/* ARGSUSED */
/* put the currently selected items to the shelf, and then delete them */

void
mt_cut_proc(menu, menu_item)
	Menu		menu;
	Menu_item	menu_item;
{
	struct header_data *hd;

	if (! mt_any_selected()) {
		/* there is nothing selected -- don't bother */
		return;
	}

	TRACK_BUTTON(menu, menu_item, "cut_msg");

	make_selection(SELN_SHELF);

	/* ZZZ: too bad that we can't use menu to get header data */
	hd = mt_get_header_data(mt_frame);
	mt_do_del(hd, MSG_SELECTED);
}




void
mt_del_proc_hd(hd)
	struct header_data *hd;
{
	char           *trash;
	struct msg	*m;
	Msg_attr	flag;
	char		trash_path[MAXPATHLEN];

	if (mt_nomail) {
		mt_nomail_warning();
		return;
	}

	if (mt_any_selected())
		flag = MSG_SELECTED;
	else
		flag = MSG_CURRENT;

	/* save all of the mail items in the trash folder 
	 * (if there is one).
	 */

	if ((trash = mt_value("trash")))
		mt_expand_foldername(trash, trash_path);

	for( m = FIRST_NDMSG(hd->hd_folder); m != NULL; m = NEXT_NDMSG(m))
	{
		if (msg_methods.mm_get(m, flag))
		{
			if (trash || m != mt_curmsg)
			{
				/* no need to save current message if
				 * no trash folder
				 */
				mt_save_curmsgs(hd);
				if (trash) {
					(void)mt_copy_msg(m, trash_path, 0);
				}
			}
		}
	}
	mt_do_del(hd, flag);
}



/* Delete the current message and display the next message.
 */

void
mt_del_proc(menu, menu_item, ie)
	Menu		menu;
	Menu_item	menu_item;
	Event		*ie;
{
	struct header_data *hd;

	TRACK_BUTTON(menu, menu_item, "delete_msg");

	if (menu) {
		hd = mt_get_header_data(menu);
	} else {
		ASSERT(ie);
		hd = mt_get_header_data(event_window(ie));
	}

	mt_del_proc_hd(hd);
}




/*
 * Actually send the current reply-type message.
 */
/* ARGSUSED */
void
mt_deliver_proc(menu, menu_item)

Menu		menu;
Menu_item	menu_item;

{

#ifdef INSTRUMENT
	{
		char *msg;
		char buffer[90];

		switch(xv_get(menu_item, MENU_CLIENT_DATA)) {
		case 0: msg = "quit_win"; break;
		case 1: msg = "close_win"; break;
		case 2: msg = "clear_msg"; break;
		case 3: msg = "leave_msg"; break;
		}
		sprintf(buffer, "deliver_%s", msg);
		TRACK_BUTTON(menu, menu_item, buffer);
	}
#endif INSTRUMENT

	mt_do_deliver(menu, menu_item);
}

#ifdef PEM

/*
 * Send the current reply-type message using PEM integrity and/or confidentiality.
 */
/* ARGSUSED */
void
mt_pem_proc(menu, menu_item)

Menu		menu;
Menu_item	menu_item;

{

	mt_do_deliver_pem(menu, menu_item);
}

#endif PEM

void
mt_done_proc_hd(hd)
struct header_data *hd;
{
	char           *p;


        /* STRING_EXTRACTION -
         *
         * "Saving changes and closing..." is a message that appears
         * in the window footer when the user has hit the "done" button.
         */

	mt_busy(TRUE, gettext("Saving changes and closing..."), TRUE);
	(void)xv_set(mt_frame, FRAME_RIGHT_FOOTER, "", 0);
	mt_save_curmsgs(hd);
	mt_set_state_no_mail(FALSE); /* Assure the icon is in nomail state */
	(void) xv_set(mt_frame, FRAME_CLOSED, TRUE, 0);
	(void) win_post_id(mt_frame, WIN_RESIZE, NOTIFY_IMMEDIATE);
	(void) win_post_id(mt_frame, WIN_REPAINT, NOTIFY_IMMEDIATE);

	mt_lose_selections(hd);

	mt_set_nomail();

	if (!mt_idle_mail()) {	/* can fail if can't problems writing to /tmp */
		mt_busy(FALSE, "", TRUE);
		return;
	}
	mt_idle = TRUE;
	mt_load_from_folder = NULL;
	(void) strcpy(mt_folder, name_none);
	mt_set_state_no_mail(TRUE); /* Assure the icon is updated properly */
	if (p = mt_value("trash"))
		mt_del_trash(p);

	CLEAR_MSGS();
	mt_busy(FALSE, "", TRUE);

	TRACK_MESSAGE("done");
}

void
mt_del_trash(trash_name)

	char	*trash_name;

{
	char		path[MAXPATHLEN + 1];
	struct stat	statb;

	mt_expand_foldername(trash_name, path);

	if (stat(path, &statb) == -1)
		return;

	if (S_ISDIR(statb.st_mode)) {
               	mt_vs_warn(mt_frame,
gettext("Could not remove trash file\n%s\nbecause it is a directory.\n\n\
The .mailrc variable \"trash\" must be set to a file,\n\
not a directory.  Mail Tool will ignore \"trash\"\n\
for the remainder of this session"), path);
		mt_deassign("trash");
		return;
	} else {
		unlink(path);
	}

	return;
}

void
mt_done_menu_proc(menu, item, ie)
Menu menu;
Menu_item item;
Event *ie;
{
	struct header_data *hd;

	TRACK_BUTTON(menu, item, "done");

	if (menu) {
		hd = mt_get_header_data(menu);
	} else {
		ASSERT(ie);

		hd = mt_get_header_data(event_window(ie));
	}

	mt_done_proc_hd(hd);
}


/*
 * Include the selected message in the message composition window.
 */
/* ARGSUSED */
void
mt_include_proc(menu, menu_item)

	Menu		menu;
	Menu_item	menu_item;
{
	Frame           frame;
	struct reply_panel_data *ptr;
	struct header_data	*hd;
	int		status;
	int		lower_context;
	struct msg	*m;
	Panel_item      item;
	Msg_attr	flag;
	int		upper_context;
	int		screen_line_count;

	if (mt_nomail) {
		mt_nomail_warning();
		return;
	} else if (mt_curmsg == NULL)  {
		/* warning displayed in mt_get_curselmsg */
		return;
	}

#ifdef INSTRUMENT
	if (xv_get(menu_item, MENU_CLIENT_DATA)) {
		TRACK_BUTTON(menu, menu_item, "include_bracketed");
	} else {
		TRACK_BUTTON(menu, menu_item, "include_indented");
	}
#endif INSTRUMENT

	if (mt_any_selected())
		flag = MSG_SELECTED;
	else
		flag = MSG_CURRENT;

	/* ZZZ: too bad that we can't use menu to find header data */
	hd = mt_get_header_data(mt_frame);
	mt_save_curmsgs(hd);

	item = (Panel) xv_get(menu, MENU_CLIENT_DATA);

	ptr = (struct reply_panel_data *)xv_get(
		xv_get(item, XV_OWNER), WIN_CLIENT_DATA);

	frame = xv_get(ptr->replysw, XV_OWNER);

	/* Now we look for selected messages */

	/* work around to suppress scrolling as you insert */
	lower_context = (int)xv_get(ptr->replysw, TEXTSW_LOWER_CONTEXT);
	(void) xv_set(ptr->replysw, TEXTSW_LOWER_CONTEXT, -1, 0);

	for( m = FIRST_NDMSG(current_folder); m != NULL; m = NEXT_NDMSG( m ) )
	{
		if (msg_methods.mm_get(m, flag))
		{
			if (!mt_include_msg(m, ptr->replysw,
				(int)xv_get(menu_item, MENU_CLIENT_DATA), ptr))
			{
				return;
			}
		}
	}

	(void)xv_set(ptr->replysw,
		TEXTSW_LOWER_CONTEXT, lower_context,
		0);

	/* unfortunately, textsw_possibly_normalize moves the current
	 * insertion point to the *top* of the window.  We want it on
	 * the bottom so you actually get some context.
	 *
	 * here is the plan: get the screen line count, and set the
	 * upper context to two less than it.  This should keep things
	 * pretty much on screen...
	 */
	screen_line_count = textsw_screen_line_count(ptr->replysw);
	upper_context = xv_get(ptr->replysw, TEXTSW_UPPER_CONTEXT);
	xv_set(ptr->replysw, TEXTSW_UPPER_CONTEXT, screen_line_count -2, 0);

	/* Scroll to insertion point */
	textsw_possibly_normalize(ptr->replysw,
		(Textsw_index)xv_get(ptr->replysw, TEXTSW_INSERTION_POINT));

	/* reset upper context */
	xv_set(ptr->replysw, TEXTSW_UPPER_CONTEXT, upper_context, 0);
}

/*
 * Display the next message.
 */
/* ARGSUSED */
void
mt_next_proc(menu, menu_item)

Menu		menu;
Menu_item	menu_item;
{
	struct msg	*nextmsg;
	int		force_view;

	if (mt_nomail) {
		mt_nomail_warning();
		return;
	}

	TRACK_BUTTON(menu, menu_item, "next");

	nextmsg = mt_next_msg(mt_curmsg, FALSE);

	force_view = (menu != NULL);

	/* ZZZ: we only can use mt_frame to get header data because menu
	 * can be NULL and there may not have any event.
	 */
	mt_update_msgsw(nextmsg, force_view, TRUE, TRUE,
		mt_get_header_data(mt_frame));
}


/*
 * Handles "new mail" and "done"
 */
void
mt_new_mail_proc(menu, menu_item)
	Menu      	menu;
	Menu_item          menu_item;
{
	TRACK_BUTTON(menu, menu_item, "new_mail");
	mt_new_folder("%", mt_system_mail_box, mt_system_mail_box, FALSE, TRUE);
}

/*
 * Display the previous message.
 */
/* ARGSUSED */
void
mt_prev_proc(menu, menu_item)

Menu		menu;
Menu_item	menu_item;
{
	int savescandir;
	int	force_view;
	struct msg *nextmsg;

	if (mt_nomail) {
		mt_nomail_warning();
		return;
	}

	TRACK_BUTTON(menu, menu_item, "prev_msg");

	savescandir = mt_scandir;
	mt_scandir = -mt_scandir;	/* reverse scan direction */
	nextmsg = mt_next_msg(mt_curmsg, FALSE);
	if (mt_scandir == -savescandir)	/* if no change, put it back */
		mt_scandir = savescandir;

	/* ZZZ: we only can use mt_frame to get header data because menu
	 * can be NULL and there may not have any event.
	 */
	force_view = (menu != NULL);
	mt_update_msgsw(nextmsg, force_view, TRUE, TRUE,
		mt_get_header_data(mt_frame));
}

/*
 * View the selected message
 */
/* ARGSUSED */
void
mt_view_messages(hd, abbrev_headers)

struct header_data *hd;
int	abbrev_headers;	/* TRUE to display message with abbreviated headers */

{
	int	flag;

	if (mt_nomail) {
		mt_nomail_warning();
		return;
	}

	if (mt_any_selected()) 
		flag = MSG_SELECTED;
	else
		flag = MSG_CURRENT;

	mt_save_curmsgs(hd);
	mt_create_views(hd, abbrev_headers, flag);
}

#ifdef PEM
/*
 * Decrypt the selected messages
 */
/* ARGSUSED */
void
mt_decrypt_PEM_messages(hd)
	struct header_data *hd;

{
	int	flag;

	if (mt_nomail) {
		mt_nomail_warning();
		return;
	}

	if (mt_any_selected())
		flag = MSG_SELECTED;
	else
		flag = MSG_CURRENT;
	
	mt_save_curmsgs(hd);
	mt_create_PEM_views(hd, FALSE, flag);
}

#endif PEM


/*
 * Print the selected message on a printer.
 */
/* ARGSUSED */
void
mt_print_proc(menu, menu_item)

Menu		menu;
Menu_item	menu_item;

{
	Msg_attr		flag;
	struct header_data	*hd;
	int			n;
	char			s[40];

	n = 0;
	s[0] = '\0';

	TRACK_BUTTON(menu, menu_item, "print_msg");

	if (mt_nomail) {
		mt_nomail_warning();
		return;
	}

	if (mt_any_selected())
		flag = MSG_SELECTED;
	else
		flag = MSG_CURRENT;

	mt_busy(TRUE, gettext("Printing..."), FALSE);

	/* ZZZ: too bad that we can't use menu to find header data */
	hd = mt_get_header_data(mt_frame);
	n = print_msgs(hd, current_folder, flag, TRUE);
	if (n < 1) {
		mt_busy(FALSE, "", FALSE);
	} else if (n == 1) {
		sprintf(s, gettext("Sent %d message to the printer"), n);
		mt_busy(FALSE, s, FALSE);
	} else if (n > 1) {
		sprintf(s, gettext("Sent %d messages to the printer"), n);
		mt_busy(FALSE, s, FALSE);
	}
}

/*
 * Print messages in folder based on flag:
 *
 *		MSG_SELECTED	prints selected messages
 *		MSG_CURRENT	prints current message
 *
 * batch is TRUE to batch all messages into 1 print job.  If batch is FALSE
 * then each message is printed in as a seperate print job.
 */
static int
print_msgs(hd, folder, flag, batch)

	struct header_data	*hd;
	struct folder_obj	*folder;
	Msg_attr		flag;
	int			batch;

{
	struct msg	*m;
	char		form_feed = '\f';
	FILE		*fp;
	char		*print_method;
	int		status = 0;
	int		write_error = 0;
	int		n;

	n = 0;

	if ((print_method = mt_value("printmail")) == NULL)
#ifdef SVR4
		print_method = "lp -s";
#else
		print_method = "lpr -p";
#endif SVR4

	fp = NULL;
	for( m = FIRST_NDMSG(folder); m != NULL; m = NEXT_NDMSG( m ) ) {

		if (!msg_methods.mm_get(m, flag))
			continue;

		/* Print message */
		if (fp == NULL) {
			/* 1st message of print job.  Open pipe */
			if ((fp = popen(print_method, "w")) == NULL) {
               			mt_vs_warn(mt_frame,
                      		gettext("Could not execute print script\n%s"),
                       			print_method);
				goto EXIT;
			}
		} else {
			/* Subsequent message.  Write page break */
			fwrite(&form_feed, 1, 1, fp);
		}

		if (m == mt_curmsg)
			mt_save_curmsgs(hd);

		if (mt_write_msg(m, fp) < 0) {
			write_error = TRUE;
			goto EXIT;
		};

		if (!batch) {
			/* One print job per message.  Close pipe */
			status = pclose(fp);
			fp = NULL;
			if (status != 0)
				goto EXIT;
		}
		/* Keep track of number of messages printed */
		n++;
	}
	
EXIT:
	if (fp) 
		status = pclose(fp);

	if (status != 0) {
		mt_vs_warn(mt_frame,
		gettext("Print script failed\nCould not print message"));
		return(-1);
	} else if (write_error) {
              	mt_vs_warn(mt_frame,
			gettext("Write error\nCould not print message"));
		return(-1);
	} else {
		return(n);
	}
}

/*
 * Write a message to fp.  If a message has attachments then we only 
 * write out the first attachment if it is text.  We replace all other
 * attachments with a line telling the user that the message contains
 * attachments.
 */
mt_write_msg(m, fp)

	struct msg	m;
	FILE		*fp;

{
	struct attach	*at, *mt_get_next_attach();
	int		rcode = 0;
	char		buf[80];
	int		n_attachments = 0;
	int		mt_msg_fwrite();

	if ((at = attach_methods.at_first(m)) != NULL) {
		/* Message has attachments */

		/* Write header fields to print job */
		if (msg_methods.mm_copyheader(m, TRUE, mt_msg_fwrite, fp))
			return(-1);

		/* If first attachment is text, print it */
		if (mt_is_text_attachment(at)) {
			/* output a blank line between the header and the body */
			if ((int)fwrite("\n", 1, 1, fp) < 1)
				return(-1);
			attach_methods.at_decode(at);
			if (attach_methods.at_copy(at, AT_BODY,
					msg_methods.mm_write_bytes, fp) != 0)
				return(-1);
		}

		/* Count the number of attachments */
		while ((at = mt_get_next_attach(at)) != NULL) {
			n_attachments++;
		}

		if (n_attachments > 0) {
			sprintf(buf,
	"\n\n\t<This message contains %d attachments (not printed)>\n\n",
				n_attachments);
			
			if ((int)fwrite(buf, strlen(buf), 1, fp) < 1)
				return(-1);
		}
	} else {
		if (msg_methods.mm_write_msg(m, MSG_ABBR_HDRS, fp) != 0)
			return(-1);
	}

	return(0);
}

mt_msg_fwrite(buffer, len, fp)

	char	*buffer;
	int	len;
	FILE	*fp;
{
	if ((int)fwrite(buffer, len, 1, fp) < 1)
		return(-1);
	else
		return(0);
}


/*
 * Reply to the selected message.
 */
/* ARGSUSED */
void
mt_reply_proc(menu, item)
	Menu		menu;
	Menu_item	item;
{
	struct header_data	*hd;
	struct reply_panel_data *ptr;
	int             lower_context;
	struct msg	*m;
	int		option;
	Msg_attr	flag;

	option = (int) xv_get(item, MENU_CLIENT_DATA);

	if (mt_nomail) {
		mt_nomail_warning();
		return;
	}

#ifdef INSTRUMENT
	{
		char *string;

		switch (option) {
		case 0: string = "reply_sender"; break;
		case 1: string = "reply_all"; break;
		case 2: string = "reply_sender_include"; break;
		case 3: string = "reply_all_include"; break;
		default: string = "reply_ILLEGAL"; break;
		}

		TRACK_BUTTON(menu, item, string);
	}
#endif INSTRUMENT

	if (mt_any_selected())
		flag = MSG_SELECTED;
	else
		flag = MSG_CURRENT;

	/* ZZZ: too bad that we can't use menu to get header data */
	hd = mt_get_header_data(mt_frame);
	mt_save_curmsgs(hd);

	for( m = FIRST_NDMSG(current_folder); m != NULL; m = NEXT_NDMSG( m ) )
	{
		if (msg_methods.mm_get(m, flag))
		{
		
			/* allocate a frame for the composition session */
		
			if (!(ptr = mt_get_compose_frame()))
				return;

			lower_context = (int)xv_get(ptr->replysw,
				TEXTSW_LOWER_CONTEXT);

			(void) xv_set(ptr->replysw,
				TEXTSW_LOWER_CONTEXT, -1, /* work around to
							   * suppress scrolling
							   * as you insert */
				TEXTSW_INSERTION_POINT, TEXTSW_INFINITY,
				0);

			if (!(mt_reply_msg(m, ptr->replysw,
				(option & 1), (option > 1), ptr)))
			{
			    	return;
			}
		
			(void) xv_set(ptr->replysw,
				TEXTSW_LOWER_CONTEXT, lower_context,
				TEXTSW_INSERTION_POINT, 0, 0); 

			mt_display_reply(ptr);

			/*
			 * Place the input focus into the textsw
			 */
			xv_set(ptr->replysw, WIN_SET_FOCUS, 0);

			(void) xv_set(ptr->composing_icon,
					ICON_IMAGE, reply_image,
					ICON_MASK_IMAGE, reply_image_mask,
					XV_LABEL, name_mailtool, 
					0);
			xv_set(ptr->frame, FRAME_ICON, ptr->composing_icon, 0);
		}
	}
}

/*
 * Save the selected message in the specified file.
 */
/* ARGSUSED */
void
mt_save_proc(menu, menu_item)

Menu		menu;
Menu_item	menu_item;
{
	Msg_attr flag;
	char	*file;
	struct header_data *hd;

	TRACK_BUTTON(menu, menu_item, "move_msg");

	if (mt_any_selected())
		flag = MSG_SELECTED;
	else
		flag = MSG_CURRENT;

	if ((file = mt_get_file(mt_frame, file_fillin)) != NULL) {
		/* ZZZ: we have to use mt_frame to get header data because
		 * menu may be NULL and there may not be any event.
		 */
		hd = mt_get_header_data(mt_frame);
		mt_do_save(hd, 1, flag, file);
	}
	return;
}

/*
 * Sort messages in indicated folder. Remove duplicates.
 */
/* ARGSUSED */
void
mt_sort_proc(menu, item)
	Menu		menu;
	Menu_item	item;
{
	char	*field_string;
	TRACK_BUTTON(menu, item, "sort_date_time");

	if (!(field_string = (char *)xv_get(item, MENU_CLIENT_DATA)))
		return;

	mt_do_sort(field_string);
}

/*
 * Undelete the most recently deleted message.
 */
mt_undel_last(menu, menu_item)
Menu		menu;
Menu_item	menu_item;

{
	char	*s;
	int	msg;


	TRACK_BUTTON(menu, menu_item, "undelete_last");

	if (mt_delp == NULL) 
		return;

	s = mt_delp->m_header;
	while (s && *s)
		if ((*s == '\001') || (*s == '\t') || (*s == ' '))
			s++;
		else
			break;

	/* figure out what message */

	msg = atoi(s);

	/* remove if from the undeletion list item */

	mt_remove_last_from_undel_list();

	/* return the message to the world */

	mt_do_undel(NUM_TO_MSG(msg));

	/* fix the "%d deleted message */

	mt_update_folder_status();

	/* ZZZ: use mt_frame to get header data because menu is unbound */
	mt_update_msgsw(NUM_TO_MSG(msg), FALSE, TRUE, TRUE,
		mt_get_header_data(mt_frame));
}


mt_delete_items(hd, flag)

	struct header_data	*hd;
	Msg_attr		 flag;

{
	register struct msg *m;
	int		ndeleted;
	Rect		frame_rect;
	struct	view_window_list *vwl;
	struct	view_window_list *list_scanner;

	ndeleted = 0;
	vwl = hd->hd_vwl;
	for( m = FIRST_NDMSG(current_folder); m != NULL; m = NEXT_NDMSG( m ) )
	{
		if (!msg_methods.mm_get(m, flag))
			continue;

		if (m->mo_new && mt_new_count)
		{
			mt_new_count--;
		}

		ndeleted++;
		mt_del_msg(m);

		/* Nuke the viewing window for this item */

		list_scanner = vwl;

		while (list_scanner)
		{
			if (list_scanner->vwl_msg == m)
			{
				/*
				 * Clear deleted message view window
				 */
				mt_clear_view_window(list_scanner);
				break;
			}
			else
			{
				list_scanner = list_scanner->vwl_next;
			}
		}

		if (mt_delp == NULL)
		{
			mt_set_undelete_inactive(FALSE);
			if (mt_undel_frame) {
				xv_set(mt_undel_frame, XV_SHOW, FALSE, 0);
			}
		}

		m->m_next = mt_delp;
		mt_delp = m;
		mt_undel_list_add_member( m );

		if (mt_system_mail_box)
			mt_log_transaction(current_folder, m, TRUE);
	}

	mt_shrink_canvas();

	return (ndeleted);
}

/*
 * Delete a message.
 * Called by "delete" and "save".
 */
/* ARGSUSED */
void
mt_do_del(hd, flag)

struct header_data *hd;
Msg_attr flag;

{
	register struct msg *m;
	register struct msg *first_deleted;
	register struct msg *last_deleted;
	register int	target;
	register int	top;
	short		views_were_up;
	short		views_left_up;
	struct msg	*next_msg;
	int		first_line_onscreen;
	int		ndeleted;
	char		*s;

	top = xv_get(hd->hd_scrollbar, SCROLLBAR_VIEW_START);

	first_deleted = NULL;
	first_line_onscreen = 0;
	views_were_up = FALSE;
	views_left_up = FALSE;

	/*
	 * Find the first item to delete, the last item to delete and
	 * the first item to delete which is currently visible on the screen
	 * Also check if any view windows were up, and if there will be
	 * any view windows up after the delete.
	 */
	for( m = FIRST_NDMSG(current_folder); m != NULL; m = NEXT_NDMSG( m ) )
	{
		/*
		 * Look for a current message which is not going to be
		 * deleted
		 */
		if (!msg_methods.mm_get(m, flag))
		{
			if (m->mo_current)
				views_left_up = TRUE;
			continue;
		}

		/*
		 * Message n is going to be deleted
		 */
		if (first_deleted == NULL) {
			first_deleted = m;
		}
		last_deleted = m;

		target = m->m_lineno;


		if (!first_line_onscreen) {
			first_line_onscreen = target;
		}
	}

	if (first_deleted == NULL)
		return;

	views_were_up = mt_view_windows_up(hd);

	ndeleted = mt_delete_items(hd, flag);
	next_msg = mt_next_msg(
		mt_scandir > 0 ? last_deleted : first_deleted, FALSE);

	if (first_line_onscreen) {
		if (ndeleted == 1) {
			mt_shift_nlines(first_line_onscreen + 1, -1, hd);
		} else {
			force_repaint_from_line(
				first_line_onscreen > 1 ?
				first_line_onscreen - 1 :
				first_line_onscreen, TRUE, hd);
		}
	}

	DP(("mt_do_del: num_msgs %d, last lineno %d\n",
		hd->hd_folder->fo_num_msgs,
		LAST_NDMSG(hd->hd_folder) ?
			LAST_NDMSG(hd->hd_folder)->m_lineno : -1));

	if (LAST_NDMSG(hd->hd_folder) == NULL) {
		mt_set_nomail();
	} else {
		next_msg->mo_selected = 1;
		force_repaint_on_line(next_msg->m_lineno, hd);
		mt_update_headersw(next_msg, hd);
		if (views_were_up && !views_left_up)
			mt_create_views(hd, TRUE, MSG_SELECTED);
	}

	mt_hide_view_garbage(hd);
	mt_update_folder_status();

        /* STRING_EXTRACTION -
         *
         * The user has just deleted 0, 1 or more than 1 mail message.
	 * Give them some feedback
         */
	if (ndeleted == 0) {
		s = gettext("No messages deleted");
	} if (ndeleted == 1)
		s = gettext("Message deleted");
	else {
		char	buf[LINE_SIZE];
		sprintf(buf, gettext("%d messages deleted"), ndeleted);
		s = buf;
	}

	mt_frame_msg(hd->hd_frame, FALSE, s);
}

static
cmds_write_header_fields(msg, panel)

	struct msg *msg;
	Panel	panel;

{
	Panel_item	item;
	char		*header;
	char		*ptr;
	char		*value;

	/*
	 * Write all fillin fields from the reply panel as header fields into
	 * the file specified by fp
	 */
	PANEL_EACH_ITEM(panel, item)
	{
		/*
		 * If it is a text item and it is visible then write it
		 */
		if (xv_get(item, PANEL_SHOW_ITEM) && (Panel_item_type)
		    xv_get(item, PANEL_ITEM_CLASS) == PANEL_TEXT_ITEM &&
		    *(value = (char *)xv_get(item, PANEL_VALUE)) != '\0')
		{
			header = (char *) strdup ((char *) xv_get(item,
					PANEL_LABEL_STRING));
			if (ptr = (char *) strrchr (header, ':'))
				*ptr = '\0';
			msg_methods.mm_set(msg, MSG_HEADER, header, value);
			if (header)
				free (header);
		}
	}
	PANEL_END_EACH;

	return(0);
}

static
invalid_recipient(item)

	Panel_item	item;

{
	char	*value;

	/* 
	 * Make sure that the field is visible and filled in.
	 */
	if (!(int)xv_get(item, XV_SHOW))
		return(TRUE);

	value = (char *)xv_get(item, PANEL_VALUE);

	while (*value == ' ')
		value++;

	return(*value == '\0');
}



/* ARGSUSED */
static void
mt_do_deliver(menu, menu_item)

Menu		menu;
Menu_item	menu_item;

{
	Panel_item	panel_item;
	Panel           panel;
	struct reply_panel_data *ptr;
	int		intact = FALSE;
	int		stay_up = TRUE;
	int		make_iconic = FALSE;
	int		length;
	int		ecode;
	char		*buf;
	int		suppressrecord;

	stay_up = (int) xv_get(menu_item, MENU_CLIENT_DATA) > 0;
	make_iconic = (int) xv_get(menu_item, MENU_CLIENT_DATA) == 1;
	intact = (int) xv_get(menu_item, MENU_CLIENT_DATA) > 2;
	panel_item = (Panel) xv_get(menu, MENU_CLIENT_DATA);

	panel = xv_get(panel_item, XV_OWNER);
	ptr = (struct reply_panel_data *)xv_get(panel, WIN_CLIENT_DATA);

	suppressrecord = !(int)xv_get(ptr->rpd_record_item,
					PANEL_TOGGLE_VALUE, 0);

        /* STRING_EXTRACTION -
         *
         * "Please specify a recipient." -- the user tried to send a message
         * without having any to, cc, or bcc fields filled in.
         */
	if (invalid_recipient(ptr->dest_fillin) &&
	    invalid_recipient(ptr->cc_fillin) &&
	    invalid_recipient(ptr->bcc_fillin)) {
		mt_vs_warn(ptr->frame,
			gettext("Please specify a recipient."));
		return;
	}

	if (!valid_message_size(ptr))
		return;

	buf = NULL;
	if ((length = xv_get(ptr->replysw, TEXTSW_LENGTH)) > 0)
	{
		buf = (char *) ck_zmalloc (length);
		if (buf == NULL)
			goto ERROR_EXIT;
		xv_get(ptr->replysw, TEXTSW_CONTENTS, 0, buf, length);
	}
	ecode = mt_submit_message(ptr, buf, length, suppressrecord);
	(void) ck_unmap(buf);
        /*
         * If ecode is ELOGGINGMSG, then there was a problem writing to the log
         * file, and mt_submit_message already handled the error message to
         * the user.  For other errors, we handle them in ERROR_EXIT or
         * INT_ERROR_EXIT.
         */
        if (ecode == ELOGGINGMSG)
                return;
	if (ecode < 0)
		goto ERROR_EXIT;
	if (ecode > 0)
		goto INT_ERROR_EXIT;

	if (!stay_up)
	{
		/* delivery success; remove the dead letter when compose
		 * window is destroyed.  If the compose window is cached,
		 * at least truncate the dead letter.
		 */

		/* Unmap compose frame so clearing it is not visible */
		(void)xv_set(ptr->frame, XV_SHOW, FALSE, 0);
		mt_clear_compose_window(ptr);
		ptr->rpd_rmdead = TRUE;
		if (ptr->rpd_dead_letter)
			truncate(ptr->rpd_dead_letter, 0);
		xv_destroy_safe(ptr->frame);
	}

	if (!intact) {
		mt_clear_compose_window(ptr);
		ptr->inuse = FALSE;
	}

	if (make_iconic)
		xv_set(ptr->frame, FRAME_CLOSED, TRUE, 0);

	return;

ERROR_EXIT:
        /* STRING_EXTRACTION -
         *
         * There was a problem to fork a child process to  the message
	 * for delivery.  This is the message we display to let the user know
	 * we croaked.
         */
	mt_vs_warn(mt_frame,
		gettext("Unable to deliver this message.\nTry quitting some other applications\nand then deliver this message again."));

	return;

INT_ERROR_EXIT:
        /* STRING_EXTRACTION -
         *
         * Somehow ptr->reply_msg becomes a NULL pointer.  It is an internal
	 * error.
         */
	mt_vs_warn(mt_frame,
		gettext("Unable to deliver the message because\nMailtool has detected an internal error.\nPlease save any changes and quit Mailtool."));
	return;
}

#ifdef PEM

/* ARGSUSED */
static void
mt_do_deliver_pem(menu, menu_item)

Menu		menu;
Menu_item	menu_item;

{
	Panel_item	panel_item;
	Panel           panel;
	struct reply_panel_data *ptr;
	int		intact = FALSE;
	int		stay_up = TRUE;
	int		make_iconic = FALSE;
	int		length;
	int		ecode;
	char		*buf;
	int		suppressrecord;
	int		i;
	int		options;
	Menu		parent_menu, pullright_item;

	options = (int) xv_get(menu_item, MENU_CLIENT_DATA);

	stay_up = 0;
	make_iconic = 0;
	intact = 0;
	/* Since we're in a pullright menu, we need to get the pullright
	 * item and then its parent menu */
	pullright_item = xv_get(menu, MENU_PARENT);
	parent_menu = (Menu) xv_get(pullright_item, MENU_PARENT);
	panel_item = (Panel) xv_get(parent_menu, MENU_CLIENT_DATA);

	panel = xv_get(panel_item, XV_OWNER);
	ptr = (struct reply_panel_data *)xv_get(panel, WIN_CLIENT_DATA);

	suppressrecord = !(int)xv_get(ptr->rpd_record_item,
					PANEL_TOGGLE_VALUE, 0);

        /* STRING_EXTRACTION -
         *
         * "Please specify a recipient." -- the user tried to send a message
         * without having any to, cc, or bcc fields filled in.
         */
	if (invalid_recipient(ptr->dest_fillin) &&
	    invalid_recipient(ptr->cc_fillin) &&
	    invalid_recipient(ptr->bcc_fillin)) {
		mt_vs_warn(ptr->frame,
			gettext("Please specify a recipient."));
		return;
	}

	if (!valid_message_size(ptr))
		return;

	buf = NULL;
	if ((length = xv_get(ptr->replysw, TEXTSW_LENGTH)) > 0)
	{
		buf = (char *) ck_zmalloc (length);
		if (buf == NULL)
			goto ERROR_EXIT;
		xv_get(ptr->replysw, TEXTSW_CONTENTS, 0, buf, length);
	}
	ecode = mt_submit_pem_message(ptr, buf, length, suppressrecord, options);
	(void) ck_unmap(buf);
	if (ecode < 0)
		goto ERROR_EXIT;
	if (ecode > 0)
		goto INT_ERROR_EXIT;

	if (!stay_up)
	{
		/* delivery success; remove the dead letter when compose
		 * window is destroyed.  If the compose window is cached,
		 * at least truncate the dead letter.
		 */

		/* Unmap compose frame so clearing it is not visible */
		(void)xv_set(ptr->frame, XV_SHOW, FALSE, 0);
		mt_clear_compose_window(ptr);
		ptr->rpd_rmdead = TRUE;
		if (ptr->rpd_dead_letter)
			truncate(ptr->rpd_dead_letter, 0);
		xv_destroy_safe(ptr->frame);
	}

	if (!intact) {
		mt_clear_compose_window(ptr);
		ptr->inuse = FALSE;
	}

	if (make_iconic)
		xv_set(ptr->frame, FRAME_CLOSED, TRUE, 0);

	return;

ERROR_EXIT:
        /* STRING_EXTRACTION -
         *
         * There was a problem to fork a child process to  the message
	 * for delivery.  This is the message we display to let the user know
	 * we croaked.
         */
	mt_vs_warn(mt_frame,
		gettext("Unable to deliver this message.\nTry quitting some other applications\nand then deliver this message again."));

	return;

INT_ERROR_EXIT:
        /* STRING_EXTRACTION -
         *
         * Somehow ptr->reply_msg becomes a NULL pointer.  It is an internal
	 * error.
         */
	mt_vs_warn(mt_frame,
		gettext("Unable to deliver the message because\nMailtool has detected an internal error.\nPlease save any changes and quit Mailtool."));
	return;

}

#endif PEM

/*
 * Check if the message is big.  If it is, warn user and see if they still
 * want to send it.
 */
static
valid_message_size(rpd)

	struct reply_panel_data *rpd;

{
	int	text_length;
	int	attachments;
	int	cancel = 0;
	char	*alert_text;

	attachments = mt_attachment_in_msg(rpd->reply_msg);
	text_length = (int)xv_get(rpd->replysw, TEXTSW_LENGTH);

	if (mt_msgsizelimit && 
	   ((mt_attach_list_size(rpd->rpd_al, FALSE) + text_length) > mt_msgsizelimit)) {
		/* STRING_EXTRACTION -
		 *
		 * These messages are printed when a message or an attachment
		 * are larger than some internal threshhold. The user is not
		 * given a choice here. If this appears the next notice
		 * warning the user about the same thing will not appear.
		 */
		if (attachments) {
                   mt_vs_warn(rpd->frame,
                        gettext("Sorry, you cannot send this message because\nit is too large. It may not reach the recipient, and\nif it does it may overload the recipient's mailbox.\nPlease consider removing some of the larger attachments\nand using another method to transfer them."));
		} else {
                   mt_vs_warn(rpd->frame,
                        gettext("Sorry, you cannot send this message because\nit is too large. It may not reach the recipient, and\nif it does it may overload the recipient's mailbox.\nPlease consider removing some of the message text"));
		}
                return(FALSE);
        }

	if (mt_attach_list_size(rpd->rpd_al, FALSE) + text_length >
	    mt_msgsizewarning)
	{
		/* STRING_EXTRACTION -
		 *
		 * These messages are printed when a message or an attachment
		 * are larger than some internal threshhold.  There are two
		 * actions that are put in the popup with the text: either
		 * Cancel or Deliver.
		 *
		 */
		if (attachments) {
		   /* 
    		    * Make sure oversize notice hasn't appeared already
		    * if it has, skip rest and return (TRUE)
		    */
		   if (rpd->rpd_al->oversize_notice) {
			return(TRUE);
		   } else {
			alert_text = gettext("This message is very large.  It may not reach the\nrecipient, and if it does it may overload the\nrecipient's mailbox.  Please consider removing some\nof the larger attachments and using another\nmethod to transfer them.  You may:");
		   }
		} else {
			alert_text = gettext("This message is very large.  It may not reach the\nrecipient, and if it does it may overload the\nrecipient's mailbox.  Please consider removing\nsome of the message text.  You may:");
		}

		/* Fix bugid 1065569 - non-optional confirmation */
		cancel = mt_vs_confirm(rpd->frame, FALSE,
			gettext("Cancel"), gettext("Deliver"), alert_text);
	}

	if (cancel)
		return(FALSE);
	else
		return(TRUE);
}

/*
 * Do the save or copy.
 */
void
mt_do_save(hd, del, flag, file)
	struct header_data *hd;
	int             del;
	Msg_attr	flag;
	char		*file;
{
	char		full_path[MAXPATHLEN];
	char		*s;
	struct msg	*m;
	int		n;
	int		new_file;

	if (mt_nomail) {
		mt_nomail_warning();
		return;
	}

	mt_busy(TRUE, "", FALSE);

	mt_file_history_list_add(file, FALSE);

	/* Check if changes to current message should be saved.
	 */
	mt_save_curmsgs(hd);

	/* Now we look for selected messages */
	
	mt_expand_foldername(file, full_path);

	/* Check if file exists so we can put up an intelligent message */
	if (access(full_path, F_OK) == 0)
		new_file = FALSE;	/* File exists */
	else
		new_file = TRUE;	/* File does not exist */

	if (new_file && (s = strrchr(full_path, '/')) != NULL) {
		/* File doesn't exist.  Make sure parent directories exist */
		*s = '\0';
		mt_check_and_create(full_path, TRUE, mt_frame, TRUE);
		*s = '/';
	}
		
	n = 0;
	for(m = FIRST_NDMSG(current_folder); m != NULL; m = NEXT_NDMSG( m ) ) {

		if (msg_methods.mm_get(m, flag)) {

			if (!mt_copy_msg(m, full_path, 1)) {
				del = 0;	/* don't delete if copy fails */
				break;
			} else {
				n++;
			}
		}
	}

	/* STRING_EXTRACTION -
	 *
	 * The user has just saved one or more messages to a file.  This
	 * tells them that the operation is completed.
	 *
	 * The message is concatenated with the file name that was saved to.
	 */
	if (n == 0) {
		strcpy(full_path, gettext("No messages saved"));
		goto EXIT;
	} if (n == 1)
		sprintf(full_path, gettext("Message saved to %s"), file);
	else {
		sprintf(full_path, gettext("%d messages saved to %s"), n, file);
	}

	/* STRING_EXTRACTION -
	 *
	 * If the save operation created a new file tell the user by
	 * appending this string to the "Message saved to" message
	 */
	if (new_file)
		strcat(full_path, gettext(" (new file)"));

	if (del) {
		mt_do_del(hd, flag);
	}
EXIT:
	mt_busy(FALSE, full_path, FALSE);
	return;
}
/*
 * Sort messages in current folder
 */
/* ARGSUSED */
static void
mt_do_sort(field_string)
	char	*field_string;
{
	register struct msg *prev;
	register struct msg *m;
	register int	i;
	register int	n;
	struct sort_rec	*msg_array;
	char	*mt_get_char_field();
	char	*field, *p;
	register struct sort_rec *mp;
	struct header_data *hd;

	hd = mt_get_header_data(mt_frame);

	if ((n = hd->hd_folder->fo_num_msgs) < 2) {
		/* there is 0 or 1 message in the folder */
		return;
	}

	mt_lose_selections(hd);

        /* STRING_EXTRACTION -
         *
         * The sorting message appear in footer of the window while
	 * the mailbox is being sorted.
         */
	mt_busy(TRUE, gettext("Sorting messages..."), TRUE);
	mt_save_curmsgs(hd);

	/* Use "stable" list-merge sort from Knuth (5.2.4) Algorithm L which
	 * needs 2 artificial records R(0) and R(n+1), and the "link fields."
	 */
	msg_array = (struct sort_rec *)calloc(n+2, sizeof(struct sort_rec));

	/* initialize msg_array */
	mp = &msg_array[1];
	for (m = msg_methods.mm_first(hd->hd_folder); m != NULL;
	     m = msg_methods.mm_next(m)) {

		/*
		 * Get field value.  First try getting it as an integer.
		 * If that doesn't work, then we get it as a string.
		 */
		if ((mp->sr_key = mt_get_num_field(field_string, m)) == -1) {
			mp->sr_keystr = mt_get_char_field(field_string, m,TRUE);
		}
		mp->sr_msg = m;
		mp++;
	}
	msort(msg_array, n, sizeof(struct sort_rec),
	      ((caddr_t) &msg_array->sr_link - (caddr_t)msg_array),
	      msort_compare_proc);

	/* save the sorted messages to the linked list and mark the folder
	 * being changed.
	 */
	mp = msg_array;
	i = mp[0].sr_link;
	m = mp[i].sr_msg;
	hd->hd_folder->fo_first_msg = m;
	m->mo_prev = NULL;
	while ((i = mp[i].sr_link) != 0)
	{
		ck_free(mp->sr_keystr);
		prev = m;
		m = mp[i].sr_msg;
		prev->mo_next = m;
		m->mo_prev = prev;
	}
	m->mo_next = NULL;
	hd->hd_folder->fo_last_msg = m;
	hd->hd_folder->fo_changed = 1;
	
	cfree(msg_array);

	/* set the line number for all non-deleted messages after the sort */
	i = 0;
	for (m = msg_methods.mm_first(hd->hd_folder); m != NULL;
	     m = msg_methods.mm_next(m))
	{
		if (!m->mo_deleted)
			m->m_lineno = ++i;
	}

	mt_busy(FALSE, "", TRUE);
	mt_repaint_headers(hd->hd_canvas, hd->hd_paintwin, NULL, TRUE);
}


/*
 * Undelete the indicated message.
 */
/* ARGSUSED */
void
mt_do_undel(mptr)
	struct	msg	*mptr;
{
	int	index;
	int	top;
	struct header_data *hd;

	hd = mt_get_header_data(mt_frame);

	mt_save_curmsgs(hd);

	if (mt_delp == mptr) {
		mt_delp = mt_delp->m_next;
	} else {
		struct	msg	*m, *next;
		for (m = mt_delp, next = m->m_next; next != NULL; ) {
			if (next == mptr) {
				m->m_next = next->m_next; /* splice it out */
				break;
			}
			m = next;
			next = next->m_next;
		}
	}
	if (mt_delp == NULL) { /* last deleted message */
		mt_set_undelete_inactive(TRUE);
		if (mt_undel_frame)
			xv_set(mt_undel_frame, XV_SHOW, FALSE, 0);
	}

	if (mt_system_mail_box)
		mt_log_transaction(hd->hd_folder, mptr, FALSE);
		
	mt_undel_msg(mptr);

	mt_nomail = FALSE;

	mt_grow_canvas();

	top = (int) xv_get(hd->hd_scrollbar, SCROLLBAR_VIEW_START);

	top++;	/* SCROLLBAR_VIEW_START starts at 0.  m_lineno starts at 1 */

	mt_shift_nlines(mptr->m_lineno, 1, hd);

	mt_frame_msg(hd->hd_frame, FALSE, "");
}



void
mt_new_folder(file, incorporate, quietly, no_views, addtohistorylist)
	char           *file;
	int             quietly, incorporate, no_views, addtohistorylist;
	/*
	 * quietly is used in conjunction with auto-retrieval, which is
	 * currently not implemented. It gets new messages, but leave msgsw
	 * viewing the message that it is currently displaying 
	 * addtohistorylist separates out calls from mt_commit_proc 
	 *   (filename expanded, no need to add to history list) from
	 *   other functions calling mt_new_folder.
	 */

	 /* no_views means that the code is not to pop up any 
	    associated views */
{

	static int	processed_log;
	int		msgno;
	int             n, goto_system_mail_box;
	char		path[MAXPATHLEN];
	char		s[128];
	char		folder_label[128];
	char		*p;
	extern char	*index();
	struct msg	*old_curmsg;
	void		clear_undel();
	int		saving;
	int		good_switch;
	struct header_data *hd;

	DP(( "mt_new_folder(%s, %s, %s, %s)\n",
		file,
		incorporate ? "incorporate" : "no_incorporate",
		quietly ? "quietly" : "no_quietly",
		no_views ? "noviews" : "no_noviews" ));

	if (strcmp(file, "%") == 0) {
		strcpy(path, "%");
	} else {
		mt_expand_foldername(file, path);
	}

	if (!mt_valid_folder(path))
		return;

	hd = mt_get_header_data(mt_frame);

	if (!no_views && mt_view_windows_up(hd) <= 0)
		no_views = TRUE;

	/* retain the current message if not switching folder */
	msgno = -1;
	if (no_views)
	{
		struct msg *m;
		/* find the first selected message if no view window is up */
		if (m = mt_any_selected())
			msgno = m->m_lineno;
	}
	else if (mt_curmsg)
		msgno = mt_curmsg->m_lineno;

	if (!incorporate && !mt_nomail) {
		/* We are not simply incorporating new mail.  Make sure
		 * message modifications are saved and prepare view windows
		 * for re-use
		 */
		mt_save_curmsgs(hd);
		mt_clear_views(hd);
	}

	if (addtohistorylist)
		mt_file_history_list_add(file, FALSE);

	/* Undo the bug fix #1025098: don't change mt_system_mail_box flag, but
	 * change "quietly" to true if headersw is not empty.  -lau
	 */

	goto_system_mail_box = (strcmp(file, "%") == 0);
	quietly = (quietly && strcmp(mt_folder, name_none) &&
		mt_system_mail_box && goto_system_mail_box &&
		msg_methods.mm_last(hd->hd_folder) &&
		(msg_methods.mm_last(hd->hd_folder)->m_lineno > 0));

	(void)xv_set(hd->hd_frame, FRAME_RIGHT_FOOTER, "", 0);

	if (incorporate && strcmp(mt_folder, name_none))
	{
		struct msg *last;
		
		/*
		 * if in system mail box, and asking to get mail from system
		 * mail box, simply incorporate new mail without committing
		 * existing changes. 
		 */

		last = LAST_NDMSG(hd->hd_folder);
		old_curmsg = mt_curmsg;

                /* STRING_EXTRACTION -
                 *
                 * This status message is put up in the window footer pane
                 */
		mt_busy(TRUE, gettext("Retrieving new mail..."), FALSE);
		if (mt_incorporate_mail() < 0) {
			mt_busy(FALSE, "", FALSE);
			return;
		}

		mt_get_headers(last, !quietly ? msgno : 0);

		mt_nomail = FALSE;

		/* Paint headers */
		mt_append_headers(!quietly, last, hd);

		if (!quietly && !no_views) {
			/* mt_load_headers has
			 * already positioned
			 * the header subwindow
			 */
			mt_update_msgsw(mt_curmsg, TRUE, FALSE, FALSE, hd);
		}

		if (quietly) {
			mt_curmsg = old_curmsg;
		}

		mt_scandir = 1;
		mt_busy(FALSE, "", FALSE);

		if (hd->hd_folder->fo_garbage)
		{
			/*
			 * The skipping garbage message occurs if
			 * the user runs Mail while inside of
			 * mailtool, deletes some messages, and
			 * commits, receives some more messages,
			 * and then does an incorporate. It is
			 * caused by the fact that the place that
			 * the Mail that mailtool is attached to
			 * thought was the end of the spool file
			 * is now in the middle of a message. If
			 * the user runs Mail, delets some
			 * messages, commits, and then does an
			 * incorporate before any new messages
			 * have arrived, then Mail will think
			 * there is new mail because the spool
			 * file has been written, but there won't
			 * be any. In this case, mt_get_headers
			 * will not find any new messages and
			 * will return FALSE.
			 */

			mt_error_handle(hd->hd_folder);

#ifdef INSTRUMENT
			{
				char buffer[90];
				sprintf(buffer, "incorporating %d for %d",
					msg_methods.mm_last(hd->hd_folder)->m_msgnum -
					last->m_msgnum,
					msg_methods.mm_last(hd->hd_folder)->m_msgnum);
				TRACK_MESSAGE(buffer);
			}
#endif INSTRUMENT
		}
		return;
	}
	s[0] = '\0';
	
	if (strcmp(mt_folder, name_none) != 0) {
		saving = 1;
	} else {
		saving = 0;
	}

 	if (goto_system_mail_box) {
                /* STRING_EXTRACTION -
                 *
                 * The next four status messages all go into the footer pane.
                 * The %s for the Loading message is the name of the new folder
                 * that is being read.
                 */
		if (saving) {
                        sprintf(s, gettext(
				"Saving changes and retrieving new mail..."));
                } else {
                        sprintf(s, gettext("Retrieving new mail..."));
                }
        } else {
                if (saving) {
                        sprintf(s, gettext( "Saving changes and loading %s..."),
				file);
                } else {
                        sprintf(s, gettext("Loading %s..."), file);
                }       
        }               

	mt_busy(TRUE, s, FALSE);

	xv_set(hd->hd_scrollbar, SCROLLBAR_VIEW_START, 0, 0);

	/* BugId 1065286: mailtool is no longer in idle even though
	 * switching folder is unsuccess.  So, incoporating new mail from an
	 * initially non-existing folder will be success.
	 */
	mt_idle = FALSE;

	/*
	 * If mt_set_folder() can't load the folder specified by "path" then
	 * it will reload the current folder.  In either case n will be 
	 * positive so we need good_switch to tell us if the new folder
	 * was actually loaded.  Note, mt_set_folder() may change "mt_curmsg".
	 */
	if ((n = mt_set_folder(path, &good_switch)) >= 0) {
		clear_undel();

		/* Check if we successfully switched to the system mbox */
		if (good_switch)
			mt_system_mail_box = goto_system_mail_box;

		mt_get_folder();
		mt_prevmsg = NULL;
		mt_scandir = 1;

		if (n == 0) { /* no mail */
			mt_set_nomail();
			mt_new_count = 0;
		} else {

			DP(("mt_curmsg=%x, msgno=%d, new msgno=%d\n",
				mt_curmsg, msgno, mt_curmsg ? msgno : -1));

			mt_nomail = FALSE;
			/* sets mt_curmsg */
			(void) mt_get_headers(NULL, mt_curmsg ? msgno : -1);

			mt_load_headers(hd);
			if (!no_views) {

				/*
			 	* mt_load_headers has already positioned
			 	* the header subwindow
			 	*/
				mt_update_msgsw(mt_curmsg, TRUE, FALSE, FALSE,
						hd);
			}
		}

        	/*
         	* If it's the first time we've loaded the system mail box, then
         	* check for and process the delete transaction log.  This will
         	* restore the undelete list
         	*/
        	if (mt_system_mail_box && !processed_log) {
                	processed_log = TRUE;
                	mt_process_transaction_log(hd);
        	} else if (good_switch) {
                	mt_clear_transaction_log();
        	}
	}

	sprintf(folder_label, "%s - %s", name_Mail_Tool, mt_folder);
	xv_set(mt_frame, XV_LABEL, folder_label, 0);

	if (mt_vacation_running())
		mt_vacation_label(TRUE);

	mt_busy(FALSE, "", FALSE);

	if (!good_switch || n < 0) {
                /* STRING_EXTRACTION -
                 *
                 * For some reason we could not load the specified mail file.
		 * Display a message in the frame footer.  The %s is the name
		 * of the file we could not load.
		 */
		if (strcmp(file, "%") == 0)
                	sprintf(s, gettext("Could not load In-Box"), file);
		else
                	sprintf(s, gettext("Could not load %s"), file);
		mt_frame_msg(mt_frame, TRUE, s);
	}
	mt_update_folder_status();

#ifdef INSTRUMENT
	{
		char buffer[90];

		sprintf(buffer, "new_folder %.50s msgs %d new %d",
			mt_folder,msg_methods.mm_last(hd->hd_folder)->m_msgnum,
			mt_new_count);
		TRACK_MESSAGE(buffer);
	}
#endif INSTRUMENT
}

static void
clear_undel()

{
	/*
	 * Clear undelete list and counters
	 */
	mt_undel_list_clear();
	mt_delp = NULL;
	mt_set_undelete_inactive(TRUE);
	if (mt_undel_frame)
		window_set(mt_undel_frame, XV_SHOW, FALSE, 0);
}

static void
mt_set_nomail()
{
	struct header_data *hd;

	mt_nomail = TRUE;
	hd = mt_get_header_data(mt_frame);
	mt_destroy_views(hd, 1);
	mt_hide_view_garbage(hd);
	mt_update_folder_status();
	mt_clear_header_canvas(hd);
}

static int
msort_compare_proc(ptr1, ptr2)
	struct	sort_rec	**ptr1, **ptr2;
{
	char	*keystr1, *keystr2;
	char	savebyte1, savebyte2;
	int	value;

	keystr1 = (*ptr1)->sr_keystr;
	keystr2 = (*ptr2)->sr_keystr;
	if (keystr1 != NULL)
	{
		value = strcoll(keystr1, keystr2);
		return(value);
	}
	else {
		int	key1, key2;
		key1 = (*ptr1)->sr_key;
		key2 = (*ptr2)->sr_key;
		return (key1 < key2 ? -1
			: key1 > key2 ? 1 : 0);
	}
}

mt_destroy_views(hd, leave_n)

	struct header_data *hd;
	int	leave_n;

{
	register int		n;
	struct view_window_list *vwl;

	/* Destroy all but leave_n popup viewing windows */

	if (hd->hd_vwl != NULL) {
		mt_save_curmsgs(hd);
		
		/*
		 * The view destroy proc handles managing "hd->hd_vwl"
		 * -- ugh.  We *must* use xv_destroy() here and not
		 * xv_destroy_safe().  If we use xv_destroy_safe() then
		 * the destroy_proc is not called until we return to the
		 * notifier, so hd->hd_vwl is not changed.  It is modified
		 * to clean up the fix for bug 1069263.
		 */
		for (n = -leave_n, vwl = hd->hd_vwl; vwl != NULL;
		     vwl = vwl->vwl_next)
			n++;

		while (hd->hd_vwl && --n >= 0) {
			xv_destroy(hd->hd_vwl->vwl_frame);
		}
	}


	/*
	 * Make sure all remaining windows are unpinned
	 */
	mt_clear_views(hd);
}

/*
 * support routine to tell if there is a selected message
 */
static struct msg *
check_for_selected(m)
struct msg *m;
{
	return((!m->mo_deleted && m->mo_selected) ? m : NULL);
}

/*
 * check all messages to see if any are selected; return the first selected msg.
 */
struct msg *
mt_any_selected()
{
	return ((struct msg *)folder_methods.fm_enumerate(current_folder,
						check_for_selected));
}	

void
mt_set_new_folder(menu, menu_item)

Menu		menu;
Menu_item	menu_item;

{
	char	*folder;
	TRACK_BUTTON(menu, menu_item, "open_folder");

	if ((folder = mt_get_file(mt_frame, file_fillin)) == NULL)
		return;
	if (strcmp(folder, mt_mailbox) == 0)
		mt_new_folder("%", FALSE, FALSE, FALSE, TRUE);
	else
		mt_new_folder(folder, FALSE, FALSE, FALSE, TRUE);
}


mt_attachment_in_msg(msg)
struct msg *msg;
{
	register struct attach *at;

	/* check if there is any non-deleted attachment in the message */
	for (at = attach_methods.at_first (msg); at != NULL;
	     at = attach_methods.at_next (at))
	{
		if (!(int) attach_methods.at_get (at, ATTACH_DELETED))
			return (1);
	}
	return (0);
}


/*
 * Submit a message for delivery.  Returns:
 *		1	Fatal internal error
 *		0	Everything is AOK
 *		-1	Couldn't fork -- probably out of swap
 */
mt_submit_message(ptr, buf, size, suppressrecord)

	struct reply_panel_data	*ptr;
	char	*buf;
	int	size;
	int	suppressrecord;
	
{
	struct attach	*at = 0;
	int	ecode;
	int	attachment;
	char	*file;
	struct msg	*msg;
	struct submission *sub;
	char fullpath[MAXPATHLEN+1];
        int fd;
        char *openerror;
        int cancel = 0;


	attachment = mt_attachment_in_msg(ptr->reply_msg);

	if ((msg = ptr->reply_msg) == NULL)
		return(1);
	msg_methods.mm_set(msg, MSG_IS_ATTACHMENT, attachment);

	if (cmds_write_header_fields(msg, ptr->reply_panel) < 0) {
		return(-1);
	}

	if (attachment) {
		/* Attachments */
		/* Submit text as first body part */
		if (size > 0)
		{
			at = attach_methods.at_create();
			attach_methods.at_set(at, ATTACH_DATA_TYPE,
					MT_CE_TEXT_TYPE);
			attach_methods.at_set(at, ATTACH_DATA_DESC,
					MT_CE_TEXT_TYPE);
			attach_methods.at_set(at, ATTACH_DATA_NAME,
					MT_CE_TEXT_TYPE);
			attach_methods.at_set(at, ATTACH_BODY, buf);
			attach_methods.at_set(at, ATTACH_CONTENT_LEN, size);
			msg_methods.mm_set(msg, MSG_ATTACH_BODY, at, 1);
		}

	} else {
		/* No attachments.  Text only message */
		msg_methods.mm_set(msg, MSG_CONTENT_LEN, size);
		msg_methods.mm_set(msg, MSG_TEXT_BODY, buf);
	}

	ecode = 0;
	sub = submission_methods.sub_create ("/dev/console");
	if (sub == NULL)
		ecode = -1;
	else {
		/* determine if to wait for the completion of submission,
		 * and/or to record the message
		 */
		submission_methods.sub_set(sub, SUB_WAIT, mt_value("sendwait"));
		if (suppressrecord)
			file = NULL;
		else if (file = mt_value ("record"))
		{
			mt_expand_foldername (file, fullpath);
			file = fullpath;

                        /*
                         * Check to see if we can open the file.  If we can't
                         * prompt the user with an error message so that
                         * he/she will have an idea of what went wrong.
                         */
                        fd = open (file, O_CREAT|O_RDWR, 0600);
                        if (fd < 0)
                        {
                                switch (errno)
                                {
                                case ENOENT:
                                case ENOTDIR:
                                        openerror = (char *) gettext("Mail Tool was not able to deliver your message\nbecause it cannot access the Logged Messages File:\n%s\nPlease check the path of your log file in the Properties\nand change it if necessary.");
                                        break;
                                case EISDIR:
                                        openerror = (char *) gettext("Mail Tool was not able to deliver your message because\nthe name you have assigned for your Logged Messages File:\n%s\nis a directory.  Please assign it to a file name\nin the Properties.");
                                        break;
                                case EACCES:
                                case EROFS:
                                        openerror = (char *) gettext("Mail Tool was not able to deliver your message\nbecause it does not have permission to create the Logged Messages File:\n%s\nin the path specified.  Please change the Logged Message File in the Properties.");
                                        break;
                                default:
                                        openerror = (char *) gettext("Mail Tool was not able to deliver your message\nbecause it could not save the message in the Logged Message File:\n%s\nPlease make sure the path is correct and change it if necessary in the Properties.");
                                        break;
                                }
                                mt_vs_warn(ptr->frame, openerror, file);
                                ecode = ELOGGINGMSG;
                                errno = 0;
                        }
			else
				close(fd);

		}

                if (!ecode) {
			if (file != NULL)
				submission_methods.sub_set (sub, SUB_RECORD, 
							file);

			if (ptr->rpd_dead_letter != NULL)
			{
				submission_methods.sub_set (sub, SUB_DEADLETTER,
							ptr->rpd_dead_letter);
			}

#ifdef PEM
			submission_methods.sub_set (sub, SUB_PEM_NONE);
#endif PEM

			if (submission_methods.sub_done (sub, msg))
				ecode = -1;
			submission_methods.sub_destroy (sub);
		}
	}

	if (attachment)
	{
		if (at != 0) {
			/* destroy the specially created "text" attachment */
			msg_methods.mm_set (msg, MSG_DESTROY_ATTACH, 1);
		}
	}

	return(ecode);
}



#ifdef PEM

/*
 * Submit a message for delivery.  Returns:
 *		1	Fatal internal error
 *		0	Everything is AOK
 *		-1	Couldn't fork -- probably out of swap
 */
mt_submit_pem_message(ptr, buf, size, suppressrecord, pemopt)

	struct reply_panel_data	*ptr;
	char	*buf;
	int	size;
	int	suppressrecord;
	int	pemopt;
	
{
	struct attach	*at = 0;
	int	ecode;
	int	attachment;
	char	*file;
	struct msg	*msg;
	struct submission *sub;
	char fullpath[MAXPATHLEN+1];


	attachment = mt_attachment_in_msg(ptr->reply_msg);

	if ((msg = ptr->reply_msg) == NULL)
		return(1);
	msg_methods.mm_set(msg, MSG_IS_ATTACHMENT, attachment);

	if (cmds_write_header_fields(msg, ptr->reply_panel) < 0) {
		return(-1);
	}

	if (attachment) {
		/* Attachments */
		/* Submit text as first body part */
		at = attach_methods.at_create();
		attach_methods.at_set(at, ATTACH_DATA_TYPE, MT_CE_TEXT_TYPE);
		attach_methods.at_set(at, ATTACH_DATA_DESC, MT_CE_TEXT_TYPE);
		attach_methods.at_set(at, ATTACH_DATA_NAME, MT_CE_TEXT_TYPE);
		attach_methods.at_set(at, ATTACH_BODY, buf);
		attach_methods.at_set(at, ATTACH_CONTENT_LEN, size);
		msg_methods.mm_set(msg, MSG_ATTACH_BODY, at, 1);

	} else {
		/* No attachments.  Text only message */
		msg_methods.mm_set(msg, MSG_CONTENT_LEN, size);
		msg_methods.mm_set(msg, MSG_TEXT_BODY, buf);
	}

	ecode = 0;
	sub = submission_methods.sub_create ("/dev/console");
	if (sub == NULL)
		ecode = -1;
	else {
		/* determine if to wait for the completion of submission,
		 * and/or to record the message
		 */
		submission_methods.sub_set(sub, SUB_WAIT, mt_value("sendwait"));
		if (suppressrecord)
			file = NULL;
		else if (file = mt_value ("record"))
		{
			mt_expand_foldername (file, fullpath);
			file = fullpath;
		}

		if (file != NULL)
			submission_methods.sub_set (sub, SUB_RECORD, file);

		if (ptr->rpd_dead_letter != NULL)
		{
			submission_methods.sub_set (sub, SUB_DEADLETTER,
						ptr->rpd_dead_letter);
		}

		switch (pemopt) {
			case 0:
				submission_methods.sub_set (sub, SUB_PEM_INT);
				break;
			case 1:
				submission_methods.sub_set (sub, SUB_PEM_CONF);
				break;
			case 2:
				submission_methods.sub_set (sub, SUB_PEM_PRIV);
				break;
			default:
				submission_methods.sub_set (sub, SUB_PEM_NONE);
		}			


		if (submission_methods.sub_done (sub, msg))
			ecode = -1;
		submission_methods.sub_destroy (sub);
	}

	if (attachment)
	{
		if (at != 0) {
			/* destroy the specially created "text" attachment */
			msg_methods.mm_set (msg, MSG_DESTROY_ATTACH, 1);
		}
	}

	return(ecode);
}

#endif PEM


mt_submit_attachment(al, an, msg)

	Attach_list	*al;
	Attach_node	*an;
	struct msg	*msg;

{
	struct attach	*at;
	/* Submit an attachment as a body part */

	at = an->an_at;
	msg_methods.mm_set(msg, MSG_ATTACH_BODY, at, MSG_LAST_ATTACH);

	return(TRUE);
}



/*
 * Make sure that path points to a valid mail file (folder).
 */
mt_valid_folder(path)

	char	*path;

{
	struct stat	stat_buf;

	if  (strcmp(path, "%") ==  0)
		return(TRUE);

	if (stat(path, &stat_buf) == -1) {
                /* STRING_EXTRACTION -
                 *
                 * A stat() function call failed.  The first %s is the name
                 * of the file that we tried to examine.  The second %s is
                 * the system error message (from sys_errlist).
                 */
                mt_vs_warn(mt_frame,
                        gettext("Cannot access file\n%s\n%s"),
                        path,
                        sys_errlist[errno]);
		return(FALSE);
	} else if (!(stat_buf.st_mode & S_IFREG)) {
                /* STRING_EXTRACTION -
                 *
                 * We examined the file, and it was not a "regular" file
                 * (which means it was a directory or character or block
                 * special device (!), or perhaps a socket.  In any case,
                 * this error message probably won't ever really occur...
                 *
                 * %s is the file name.
                 */
                mt_vs_warn(mt_frame,
                        gettext("%s\nis not a valid mail file."),
                        path);

		return(FALSE);
	}else if (!(stat_buf.st_mode & S_IREAD)) {
                /* STRING_EXTRACTION -
                 *                
                 * No read permission on the file.  %s is the file name
                 */               
                mt_vs_warn(mt_frame,
                        gettext("Cannot read\n%s\nPermission denied"),
                        path);

		return(FALSE);
	}
	return(TRUE);
}

/*
 * Get the filename that the user has typed into the text field.
 */
static char *
mt_get_file(frame, text_field)

	Frame		frame;
	Panel_item	text_field;

{
	static	displayed_message;
	char	*filename;

	filename = (char *)xv_get(text_field, PANEL_VALUE);
	if (filename == NULL || *filename == '\0')
	{
                /* STRING_EXTRACTION -
                 *
                 * You tried to do a folder operation without a folder name
                 * entered.  This is the error message.
                 */
                mt_vs_warn(frame, gettext(
                        "No Mail File specified.  Please enter one."));

		filename = NULL;
	} else {
                /* STRING_EXTRACTION -
                 *
                 * Tell user "In-Box" is invalid Mail File here.
                 */
                if (strcmp(filename, gettext("In-Box")) == 0) {
                        mt_vs_warn(mt_frame, gettext(
"Sorry, you may not specify the word \"In-Box\" as a Mail File here.\nYou have to specify %s."), mt_value("MAIL"));
                        return(NULL);
                }

		/*
		 * Check for leading plus and tell the user that they don't
		 * need it.  We only tell them once.
		 */
		if (*filename == '+') {
			if (!displayed_message) {
				mt_vs_warn(frame, 
gettext("The leading + is no longer required for accessing Mail Files.\nAll path names are considered relative to the Mail File directory.\nContinuing operation..."));

				displayed_message = TRUE;
			}
			/*
			filename++;
			*/
		}
	}

	return(filename);
}

/*
 * Expand a folder path into a full path. ~ and $VARS are expanded.
 * Relative paths are considered relative to the Mail File direcotry.
 * Leading +'s are handled for backwards compatibility.
 */
mt_expand_foldername(file, full_path)

	char	*file;
	char	*full_path;

{
	char	tmp_path[MAXPATHLEN];

	if (strcmp(file, "%") == 0) {
		strcpy(full_path, file);
		return;
	}

	ds_expand_pathname(file, tmp_path);

	/* if the pathname begins with "/" or "./" then use it as is */
	if (*tmp_path == '/' || tmp_path[0] == '.' && tmp_path[1] == '/') {
		(void)strcpy(full_path, tmp_path);
	} else {
		/* prepend the folder path to it */
		mt_fullpath(tmp_path, full_path);
	}

}

/*
 * Convert a relative path to a full path.  Paths are assumed to be
 * relative to the folder directory.  The relative path is assumed
 * to be full expanded (ie all $VARS resolved).
 * If "folder" is not defined this defaults to the home directory
 */
mt_fullpath(path, full_path)
	char           *path;
	char		*full_path;
{
	/* Get folder directory */
	mt_getfolderdir(full_path);

	/* Append file name */
	if (full_path[strlen(full_path) - 1] != '/')
		(void) strcat(full_path, "/");

	/* Check for + */
	if (*path == '+')
		path++;
	(void) strcat(full_path, path);
}

/*
 * Get the current folder directory
 */
mt_getfolderdir(path)
	char *path;
{
	char	buf[MAXPATHLEN];
	char	*folder;

	*path = '\0';
	if ((folder = mt_value("folder")) == NULL) {
		/* folder not specified default to $HOME and return error */
		strcpy(path, getenv("HOME"));
		return(-1);
	}

	/* Expand ~s, $VARS, etc */
	ds_expand_pathname(folder, buf);

	if (*buf == '/')
		strcpy(path, buf);
	else
		sprintf(path, "%s/%s", mt_value("HOME"), buf);

	return(0);
}

static int
check_and_create(path, directory, frame, confirm, first_call)

	char	*path;		/* Full Path to create */
	int	directory;	/* True to create a directory */
	Frame	frame;		/* Parent frame for alerts */
	int	confirm;	/* True to ask for confirmation */
	int	first_call;	/* True if first call in recursion */

{
	char	*p;
	struct stat	stat_buf;
	int	rcode;
	int	fd;
	static int	confirm_done;


	/* Only confirm the first directory created */
	if (first_call)
		confirm_done = FALSE;

	/*
	 * Check and possibly create all components of a path. This
	 * routine returns 0 if path is good or the user had us create
	 * it, -1 if the user said don't create it or an errno value if
	 * the path is bogus and we couldn't create it 
	 */

	/*
	 * Check if path is good
	 */
	if (stat(path, &stat_buf) != -1) {
		if (directory) {
			if (stat_buf.st_mode & S_IFDIR)
				return(0);
			else
				return(ENOTDIR);
		} else {
			if (stat_buf.st_mode & S_IFDIR)
				return(0);
			else
				return(EISDIR);
		}
	}

	if (errno == ENOENT) {
		/*
		 * File does not exist.  Check and create parent directory.
		 */
		p = strrchr(path, '/');

		if (p != path) {
			*p = '\0';
			rcode = check_and_create(path, 1, frame,
				confirm, FALSE);
			*p = '/';

			if (rcode != 0) {
				return(rcode);
			}
		}

		/*
		 * Ask user if they would like us to create the file
		 */
		if (confirm && !confirm_done) {
			/* STRING_EXTRACTION -
			 *
			 * The user specified a mail file (that is,
			 * folder) directory that did not exist.
			 * Before we go ahead and create the directory,
			 * we check with the user.
			 *
			 */
			rcode = mt_vs_confirm(frame, FALSE,
				gettext("Create"), gettext("Cancel"),
				gettext("%s\ndoes not exist.  Create it?"),
				path);
			confirm_done = TRUE;
		} else {
			rcode = TRUE;
		}

		if (!rcode ) {
			return(-1);
		}
		
		/*
		 * Path to parent is good.  Create file (or directory)
		 */
		if (directory) {
			if (mkdir(path, 0755) == -1)
				return(errno);
		} else {
			if ((fd = open(path, O_CREAT, 0644)) == -1)
				return(errno);
			close(fd);
		}

		return(0);
	}
	return(errno);
}

int
mt_check_and_create(path, directory, frame, confirm)

	char	*path;		/* Full Path to create */
	int	directory;	/* True to create a directory */
	Frame	frame;		/* Parent frame for alerts */
	int	confirm;	/* True to ask for a confirmation */

{
	/*
	 * Check and possibly create all components of a path. This
	 * routine returns 0 if path is good or the user had us create
	 * it, -1 if the user said don't create it or an errno value if
	 * the path is bogus and we couldn't create it 
	 */
	return (check_and_create(path, directory, frame, confirm, TRUE));
}

