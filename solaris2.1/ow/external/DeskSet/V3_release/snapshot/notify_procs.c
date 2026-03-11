#ifndef lint
static char     sccsid[] = "@(#)notify_procs.c 1.2 87/02/01 Copyr 1985 Sun Micro";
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

#include <X11/X.h>
#include <xview/defaults.h>
#include <xview/font.h>
#include <xview/notice.h>
#include <xview/frame.h>
#include <xview/xview.h>
#include <xview/scrollbar.h>
#include <xview/text.h>
#include <xview/panel.h>
#include <xview/selection.h>
#include <xview/sel_svc.h>
#include <xview/sel_attrs.h>
#include	"snapshot.h"
extern Panel print_panel;

/*
 * Handle input events when over the "Printer Command Line" item.
 * Menu request gives menu of printer options.
 */
void
print_command_proc(item, ie)
    Panel_item item;
    Event *ie;
{
        Menu_item mi;

        if (event_id(ie) == MENU_BUT && event_is_down(ie)) {
                if (printer_menu == NULL) {
                        message("No printer options available.");
                } else {
                        menu_show(printer_menu, print_panel,
                                panel_window_event(print_panel, ie) , 0);
                }
        } else
                panel_default_handle_event(item, ie);
}


#define	STDIN	0
#define	STDOUT	1
#define	STDERR	2
#define	BUFFSIZE	512

void
printfile()
{
FILE	*fp;
char   	buf[BUFFSIZE], *file, *command, *place;
char	*index();
int	pid;
int	pipe_fds[2];

	if (change_dir() == -1)
		return;
	file = (char *)panel_get_value(snap_filename_item);
	if (!strcmp(file, ""))
		file = default_file;
	if ((fp = fopen(file, "r")) == NULL)
	{
		message("Cannot open snap file!");
		return;
	}
	message("Printing...");

	if(pipe(pipe_fds) < 0)
	{
		perror("pipe");
		exit(1);
	}

	if((pid = fork()) < 0)
	{
		perror("fork");
		exit(1);
	}
	else if(pid == 0)
	{
		command = (char *)panel_get_value(print_pulldown);
		if (!strcmp(command, ""))
			command = default_command;
		sprintf(buf, "%s < %s | %s", default_filter, file, command);

		doprint(pipe_fds, buf);
	}
	else
	{
		buf[0] = '\0';

		close(pipe_fds[STDOUT]);
		while(wait(0) != pid);
		read(pipe_fds[STDIN], buf, BUFFSIZE);
		close(pipe_fds[STDIN]);

		if(buf[0] == '\0')
		{
			sprintf(buf, "%s", "Print Succeeded.");
		}
		else
		{
			if((place = index(buf, '\n')) != NULL)
				*place = '\0';
		}

		message(buf);
	}
}

int
doprint(fds, command)
int	*fds;
char	*command;
{
/*
**	Make sure that stderr from this child goes
**	into the stdin of it's parent so that the parent
**	can tell what errors occurred.
*/
	close(fds[STDIN]);
	close(STDERR);
	dup(fds[STDOUT]);
	close(fds[STDOUT]);

/*
**	Right now these return codes are being ignored
*/
	if(system(command))
		_exit(-1);

	_exit(0);
}

/*
 * Quit the tool.
 */
void
quit_proc(item, ie)
        Panel_item item;
        Event *ie;
{
	exit(0);
}

snap_get_drag_name(buffer, window)

char    *buffer;
Window	*window;

{
	int 	*data;
	Atom 	property, actual_type, actual_format;
	int 	nitems, bytes_left;
	XID	win;
        Seln_request    *seln_buffer;
        Seln_holder     seln_holder;
        unsigned        *srcp;
	int		free_data = FALSE;

	data = (int *) xv_get(window, WIN_MESSAGE_DATA);
	property = data[4];
	win = data[3];

	if (!property)
	{

        	seln_holder = seln_inquire(SELN_PRIMARY);
	
        	if (seln_holder.state == SELN_NONE)
                	return(TRUE);
	
        	seln_buffer = seln_ask((Seln_request *)&seln_holder,
                	SELN_REQ_CONTENTS_ASCII, 0,
                	0);
	
        	if (seln_buffer->status == SELN_FAILED)
                	return(TRUE);
	
        	srcp = (unsigned *) seln_buffer->data;
	
        	if (*srcp++ != (unsigned) SELN_REQ_CONTENTS_ASCII)
                	return(TRUE);
	}
	else
	{
		if (XGetWindowProperty(xv_get(snapshot_frame, XV_DISPLAY), 
			win, 
			property, 
			0, 
			1024 / 4 + 1, 
			TRUE,
			AnyPropertyType, 
			&actual_type, 
			&actual_format,
			&nitems, 
			&bytes_left, 
			&srcp) != Success)
		{
        		seln_holder = seln_inquire(SELN_PRIMARY);
		
        		if (seln_holder.state == SELN_NONE)
                		return(TRUE);
		
        		seln_buffer = seln_ask((Seln_request *)&seln_holder,
                		SELN_REQ_CONTENTS_ASCII, 0,
                		0);
		
        		if (seln_buffer->status == SELN_FAILED)
                		return(TRUE);
		
        		srcp = (unsigned *) seln_buffer->data;
		
        		if (*srcp++ != (unsigned) SELN_REQ_CONTENTS_ASCII)
                		return(TRUE);
		}
		else
			free_data = TRUE;
	}
	
       	strcpy(buffer, (char *) srcp);

	if (free_data)
		XFree(srcp);

        return(NULL);
}


/*
 * Return pointer to longest suffix not beginning with '/'
 */
static char *
base_name(full_name)
	char *full_name;
{
	extern char	*rindex();
	register char	*temp;

	if ((temp = rindex(full_name, '/')) == NULL)
	    return(full_name);
	else
	    return(temp+1);
}

Notify_value
snap_load_event_proc(window, event, arg, type)

Xv_opaque               window;
Event                   *event;
Notify_arg              arg;
Notify_event_type       type;

{
	char	document_name[4096];
	int	alert_result;
	char	*f_p;
	char	*s_p;
	char	save_char;

        if (event_action(event) == ACTION_DRAG_LOAD)
        {

               	if (snap_get_drag_name(document_name, window))
                       	return(NOTIFY_DONE);

		/* clip out any files after the first one.  We 
		   don't take multiple file names in snapshot. */

		s_p = document_name;
		while (*s_p && (*s_p != '\t'))
		  s_p++;
		*s_p = NULL;
	
		/* break name up into file and directory portions, 
		   and place then in the right fields. */

		s_p = (char *) strtok(document_name, " ");

		f_p =  base_name(s_p);
		save_char = *f_p;
		xv_set(snap_filename_item, PANEL_VALUE, f_p, 0);
		*f_p = NULL;
		xv_set(snap_directory_item, PANEL_VALUE, s_p, 0);
		*f_p = save_char;

		if (!verify_paths(TRUE))
       			return(NOTIFY_DONE);

		viewfile();

		xv_set(snapshot_frame, FRAME_CLOSED, FALSE, 0);

		s_p = (char *) strtok(NULL, " ");

		if (s_p)
	  		notice_prompt(snapshot_frame, NULL,
				 NOTICE_MESSAGE_STRINGS,
				 "Snapshot may only accept one file at a time.",
				 0,
				 NOTICE_BUTTON_YES, "Continue",
				 0);

                return(NOTIFY_DONE);
        }

        return notify_next_event_func(window, event, arg, type);
}
