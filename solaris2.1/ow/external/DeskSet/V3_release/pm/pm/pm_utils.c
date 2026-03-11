#ident	"@(#)pm_utils.c	3.8	91/07/11 SMI"

/*
 Copyright (c) 1990, Sun Microsystems, Inc.  RESTRICTED RIGHTS LEGEND:
 Use, duplication, or disclosure by the Government is subject to
 restrictions as set forth in subparagraph (c)(1)(ii) of the Rights in
 Technical Data and Computer Software clause at DFARS 52.227-7013 and
 in similar clauses in the FAR and NASA FAR Supplement.
*/

#include <stdio.h>
#include <sys/param.h>
#include <sys/types.h>
#include <fcntl.h>
#include <xview/xview.h>
#include <xview/panel.h>
#include <xview/textsw.h>
#include <xview/xv_xrect.h>
#include <xview/notice.h>
#include <xview/xv_version.h>

#include <pm_private/pm.h>
#include <pm/pm_proto.h>
#include "pm_ui.h"
#include "pm_database.h"
#include "pm_view.h"
#include "pm_globals.h"
#include "pm_utils.h"
#include "pm_version.h"
#include "pm_messages.h"

void
errorNotice(msg)
    char       *msg;
{
    Frame       frame = pm_BaseWindow->BaseWindow;
    int         x;
    int         y;

    if (xv_get(frame, FRAME_CLOSED))
	frame = xv_get(frame, FRAME_ICON);

    x = xv_get(frame, XV_X) + xv_get(frame, XV_WIDTH) / 2;
    y = xv_get(frame, XV_Y) + xv_get(frame, XV_HEIGHT) / 2;

    (void) notice_prompt(frame, NULL,
			 NOTICE_MESSAGE_STRINGS,
			 EGET("Process Manager has encountered a fatal error."),
			 msg,
			 NULL,
			 NOTICE_FOCUS_XY, x, y,
			 NOTICE_BUTTON, "Quit Process Manager", 1,
			 NULL);
    exit(1);
}

static void
setFooter(which, msg)
    char        which;
    char       *msg;
{
    xv_set(pm_BaseWindow->BaseWindow,
	   (which == 'L') ? FRAME_LEFT_FOOTER : FRAME_RIGHT_FOOTER,
	   (msg ? msg : ""), NULL);
}


void
setLeftFooter(msg)
    char       *msg;
{
    setFooter('L', msg);
}

void
setRightFooter(msg)
    char       *msg;
{
    setFooter('R', msg);
}


void
setPropsFooter(msg)
    char 	*msg;
{
    xv_set(pm_PropsWindow->PropsWindow, FRAME_LEFT_FOOTER, msg);
}

int
openLogFile(name)
    char *name;
{
    return open(name, O_WRONLY|O_APPEND|O_CREAT, 0666);
}

int
openTaskLog(task)
    pm_task_t  *task;
{
    if (task->task_logFileName)
	task->task_logFileFD = openLogFile(task->task_logFileName);
    else
	task->task_logFileFD = -1;
    return task->task_logFileFD;
}


/*
 * return a pointer to a static string
 */

char *
versionString()
{
    static char s[512];

    sprintf(s, "%s %s, %s", UIGET("Process Manager"), UIGET(PM_VERSION),
	    xv_version);

    return s;
}

/*
 * place property sheet "near" base frame
 */

void
place_props()
{
    Rect base_rect;
    Rect props_rect;
    Rect screen_rect;
    int left_space, right_space;
    int top_space, bottom_space;
 
    /* If already on screen, don't move it! */
    if (xv_get(pm_PropsWindow->PropsWindow, XV_SHOW))
	return;

    frame_get_rect(pm_BaseWindow->BaseWindow, &base_rect);
    frame_get_rect(pm_PropsWindow->PropsWindow, &props_rect);
    screen_rect = * (Rect *) xv_get(pm_BaseWindow->BaseWindow,
					WIN_SCREEN_RECT);

        /* Try on left or right. */
 
    left_space = base_rect.r_left;
    right_space = rect_right(&screen_rect) - rect_right(&base_rect);
 
    if (left_space > props_rect.r_width || right_space > props_rect.r_width) {
        if (left_space > right_space)
            props_rect.r_left = base_rect.r_left - props_rect.r_width - 1;
        else
            props_rect.r_left = rect_right(&base_rect) + 2;
 
        props_rect.r_top = base_rect.r_top;
    } else {
        top_space = base_rect.r_top;
        bottom_space = rect_bottom(&screen_rect) - rect_bottom(&base_rect);
 
        if (top_space > bottom_space)
            props_rect.r_top = base_rect.r_top - props_rect.r_height - 1;
        else
            props_rect.r_top = rect_bottom(&base_rect) + 2;
 
        props_rect.r_left = base_rect.r_left;
    }
 
    frame_set_rect(pm_PropsWindow->PropsWindow, &props_rect);
}


