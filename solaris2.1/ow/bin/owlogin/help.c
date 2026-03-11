#ident "@(#)help.c	1.5 91/04/19 OWLOGIN SMI"


#include "misc.h"
#include <xview/panel.h>

void setfocus();
void login_activate();

static Xv_opaque donebutton;

void
help_activate()
{
    Xv_opaque panel;

    xv_set(GR.helpframe, XV_SHOW, True, NULL);
    panel = xv_get(donebutton, XV_OWNER);
    setfocus(panel);
    xv_set(panel, PANEL_CARET_ITEM, donebutton, NULL);
    return;
}

static void
helpdone_callback()
{
    xv_set(GR.helpframe, XV_SHOW, False, NULL);
    login_activate();
    return;
}


void
InitHelp(frame)
    Frame frame;
{
    Panel panel;
    Xv_opaque item;
    int maxwidth;
    int border;

    panel = xv_create(frame, PANEL, NULL);

    (void) xv_create(panel, PANEL_MESSAGE,
	PANEL_LABEL_STRING, "This is the help window",
	PANEL_LABEL_BOLD, TRUE,
	XV_Y, xv_row(panel, 0),
	NULL);

    (void) xv_create(panel, PANEL_MESSAGE,
	PANEL_LABEL_STRING, "Help is not implemented yet...",
	PANEL_LABEL_BOLD, TRUE,
	XV_Y, xv_row(panel, 1),
	NULL);

    donebutton = xv_create(panel, PANEL_BUTTON,
	PANEL_LABEL_STRING, "Done",
	PANEL_NOTIFY_PROC, helpdone_callback,
	XV_Y, xv_row(panel, 2),
	NULL);

    maxwidth = 0;
    PANEL_EACH_ITEM(panel, item)
	maxwidth = MAX(maxwidth, xv_get(item, XV_WIDTH));
    PANEL_END_EACH

    border = xv_get(panel, PANEL_ITEM_X_GAP);
    PANEL_EACH_ITEM(panel, item)
	xv_set(item,
	    XV_X, border + ((maxwidth - xv_get(item, XV_WIDTH)) / 2),
	    NULL);
    PANEL_END_EACH

    window_fit(panel);

    xv_set(panel,
	XV_X, 20,
	XV_Y, 20,
	NULL);
    xv_set(frame,
	XV_WIDTH, xv_get(panel, XV_WIDTH) + 40,
	XV_HEIGHT, xv_get(panel, XV_HEIGHT) + 40,
	NULL);
    return;
}
