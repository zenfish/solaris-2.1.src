#ident "@(#)pm_props.c	3.10 01 Aug 1991 SMI"

/*
 Copyright (c) 1990, Sun Microsystems, Inc.  RESTRICTED RIGHTS LEGEND:
 Use, duplication, or disclosure by the Government is subject to
 restrictions as set forth in subparagraph (c)(1)(ii) of the Rights in
 Technical Data and Computer Software clause at DFARS 52.227-7013 and
 in similar clauses in the FAR and NASA FAR Supplement.
*/

#include <xview/xview.h>
#include <xview/panel.h>
#include <xview/notice.h>
#include <xview/defaults.h>

#include <pm_private/pm.h>
#include <pm/pm_proto.h>
#include "pm_ui.h"
#include "pm_database.h"
#include "pm_view.h"
#include "pm_mgr.h"
#include "pm_globals.h"


static void
defaults_setup(class_buf, name_buf, prog, class, name)
    char *class_buf;
    char *name_buf;
    char *prog;
    char *class;
    char *name;
{
    sprintf(class_buf, "%s.%s", prog, class);
    sprintf(name_buf, "%s.%s", prog, name);
}

void
pm_PropsApply(ProgramName)
char	*ProgramName;
{
    char	name[256];
    char	class[256];

    char       *newLogFile = (char *) xv_get(pm_PropsWindow->DefaultLogFile_Text,
					     PANEL_VALUE);

    pm_ActionFlags = xv_get(pm_PropsWindow->PropMessages_Setting, PANEL_VALUE);

    if (strcmp(newLogFile, pm_LogFileName)) {
	int         status = pm_ChangeLog(newLogFile);
	if (status < 0) {
	    char        buf[512];
	    Panel_item  b = pm_PropsWindow->PropsApply_Button;
	    int         x = xv_get(b, XV_X) + xv_get(b, XV_WIDTH) / 2;
	    int         y = xv_get(b, XV_Y) + xv_get(b, XV_HEIGHT) / 2;

	    sprintf(buf, "Can't open the log file '%s'",
		    newLogFile);
	    (void) notice_prompt(pm_PropsWindow->PropsWindow, NULL,
				 NOTICE_MESSAGE_STRINGS,
				 buf,
				 "Please use another file name.",
				 NULL,
				 NOTICE_FOCUS_XY, x, y,
				 NOTICE_BUTTON, "Dismiss this notice", 1,
				 NULL);
	}

        defaults_setup(class, name, ProgramName, "logfile", "Logfile");
        defaults_set_string (class, newLogFile); 
    }
}

static char       *
basename(path)
    char       *path;
{
    static char buffer[512];
    char       *rpos;
 
    strncpy(buffer, path, 512);
    rpos = strrchr(buffer, '/');
    if (rpos)
        return rpos + 1;
    else
        return buffer;
}



void
pm_InitDefaults (ProgramName)
char	*ProgramName;
{
    char class[256];
    char name[256];

    /*	Set up default values	*/
    xv_set(pm_PropsWindow->PropMessages_Setting,
	   PANEL_VALUE, DEFAULT_ACTION_FLAGS, NULL);
    xv_set(pm_PropsWindow->DefaultLogFile_Text,
	   PANEL_VALUE, DEFAULT_LOG_FILE, NULL);

    /*	Initalize defaults database	*/
    ProgramName = basename (ProgramName);

    defaults_setup(class, name, ProgramName, "beep", "Beep");
    defaults_set_string (class, "False");

    defaults_setup(class, name, ProgramName, "flash", "Flash");
    defaults_set_string (class, "False");

    defaults_setup(class, name, ProgramName, "open", "Open");
    defaults_set_string (class, "False");

    defaults_setup(class, name, ProgramName, "logfile", "Logfile");
    defaults_set_string (class, "/tmp/pm.log"); 
}

void
pm_PropsDefault(ProgramName)
char    *ProgramName;
{
    char class[256];
    char name[256];

    ProgramName = basename (ProgramName);

    defaults_setup(class, name, ProgramName, "logfile", "Logfile");
    
    xv_set(pm_PropsWindow->DefaultLogFile_Text,
	PANEL_VALUE, defaults_get_string (name, class, 
	DEFAULT_LOG_FILE), NULL);

    /* Put defaults setup code here. */

    xv_set(pm_PropsWindow->PropMessages_Setting,
	PANEL_VALUE, DEFAULT_ACTION_FLAGS, NULL);

}

void
pm_PropsShow()
{
    xv_set(pm_PropsWindow->PropMessages_Setting,
	   PANEL_VALUE, pm_ActionFlags, NULL);
    xv_set(pm_PropsWindow->DefaultLogFile_Text,
	   PANEL_VALUE, pm_LogFileName, NULL);

    place_props ();

    if (xv_get(pm_PropsWindow->PropsWindow,
		FRAME_CMD_PUSHPIN_IN) == TRUE); /* Do nothing if pin already in */
    	else
		xv_set(pm_PropsWindow->PropsWindow,
		FRAME_CMD_PUSHPIN_IN, FALSE,
		NULL);
 
    xv_set(pm_PropsWindow->PropsWindow,
	   XV_SHOW, TRUE, NULL);

}

