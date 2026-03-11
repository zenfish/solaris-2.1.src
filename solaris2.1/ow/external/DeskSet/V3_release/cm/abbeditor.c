#ifndef lint
static  char sccsid[] = "@(#)abbeditor.c 1.37 90/01/24 Copyr 1988 Sun Micro";
#endif

/* abbeditor.c */
#include <xview/xview.h>
#include <xview/panel.h>
#include <xview/font.h>
#include <rpc/types.h>
#include "util.h"
#include "graphics.h"
#include "editor.h"
#include "calendar.h"
#include "ds_popup.h"
#include "appt.h"

extern  Notify_value done_proc();
extern  Notify_value date_notify();
extern  Notify_value e_insert_proc();
extern  Notify_value e_delete_proc();
extern  void editor_list_select(), editor_list_deselect();
extern  void listbox_notify();
extern  Appt *ca;


extern void
set_abb_defaults(e)
        Editor *e;
{
        int i=0;
        Calendar *c=calendar;

        if(e==NULL) return;
        ca=NULL;

        cm_strcpy(e->timeval, "9:00");
        cm_strcpy(e->durval,  "10:00");
        cm_strcpy(e->dateval, "");
        for(i=0; i<5; i++) {
                sprintf(e->what[i].itemval, "");
                xv_set(e->what[i].item ,PANEL_VALUE, e->what[i].itemval, 0);
        }

        e->ampmval=e->minhrval=e->periodval=e->remindval=0;

        xv_set(e->duration, PANEL_VALUE, e->durval, 0);
        xv_set(e->time, PANEL_VALUE, e->timeval, 0);

        xv_set(e->ampm, PANEL_VALUE, e->ampmval, 0);
        xv_set(e->minhr, PANEL_VALUE, e->minhrval, 0);
}


extern Editor *
make_abbrev_editor(c)
	Calendar *c;
{

	int gap, i;
	char *t;
	Font_string_dims dims;
	struct pr_size size;
	Xv_Font	pf;
	Rect *rect;
	int wd;
	Menu appt_lb_menu;

	Editor *p = (Editor *) ckalloc(sizeof(Editor));
	pf = c->fonts->fixed12;

	p->frame = xv_create(c->frame, FRAME_CMD,
		FRAME_SHOW_LABEL, TRUE,
		FRAME_CMD_PUSHPIN_IN, TRUE,
		FRAME_SHOW_FOOTER, TRUE,
		XV_LABEL, "CM Appointment Editor",
		XV_SHOW, FALSE,
		WIN_CLIENT_DATA, c,
		WIN_ROW_GAP, 9,
		XV_WIDTH, 510,
		XV_HEIGHT, 270,
		FRAME_DONE_PROC, done_proc,		
		0);
        p->panel = xv_get(p->frame, FRAME_CMD_PANEL);
	xv_set(p->panel,
		WIN_X, 0,
		WIN_Y, 0,
		WIN_CLIENT_DATA, c,
		WIN_ROW_GAP, 9,
		XV_HELP_DATA, "cm:ApptPanel",
		0);

	wd = 50;

	t = "Date:";
	(void)xv_get(pf, FONT_STRING_DIMS, t, &dims);
	size.x = dims.width;
	size.y = dims.height;
	p->datestr = xv_create(p->panel, PANEL_MESSAGE,
		PANEL_LABEL_STRING, t,
		PANEL_LABEL_BOLD, TRUE,
		XV_X, wd - size.x,
		XV_Y, xv_row(p->panel, 1),
		XV_HELP_DATA, "cm:DateField",
		0);
	p->date = xv_create(p->panel, PANEL_TEXT,
		XV_SHOW, TRUE,
		PANEL_READ_ONLY, /* TRUE, */ FALSE,
		PANEL_VALUE_DISPLAY_LENGTH, 22,
		XV_X, (int)xv_get(p->datestr, XV_X) + size.x + 10,
		XV_Y, xv_row(p->panel,1),
		PANEL_NOTIFY_STRING, "\n\r\t",
		PANEL_NOTIFY_LEVEL, PANEL_ALL,
		PANEL_NOTIFY_PROC, date_notify,
		XV_HELP_DATA, "cm:DateField",
		0);

	gap = 6;
	t = "Start:";
	(void)xv_get(pf, FONT_STRING_DIMS, t, &dims);
	size.x = dims.width;
	size.y = dims.height;
	p->timestr = xv_create(p->panel, PANEL_MESSAGE,
		PANEL_LABEL_STRING, t,
		PANEL_LABEL_BOLD, TRUE,
		XV_X, wd - size.x + 4,
		XV_Y, xv_row(p->panel, 2) + gap,
		XV_HELP_DATA, "cm:ApptTime",
		0);
	p->timestack = xv_create(p->panel, PANEL_ABBREV_MENU_BUTTON,
		XV_X, xv_get(p->date, XV_X) + 2,
		XV_Y, xv_get (p->timestr, XV_Y),
		XV_HELP_DATA, "cm:ApptTime",
		0);

	xv_set(p->timestack, PANEL_ITEM_MENU, e_make_time_menu(p), 0);

	rect = (Rect *) xv_get(p->timestack, PANEL_ITEM_RECT);
	p->time = xv_create(p->panel, PANEL_TEXT,
		PANEL_VALUE_DISPLAY_LENGTH, 6,
		XV_SHOW, TRUE,
		XV_X, xv_get(p->timestack, XV_X) + 
			rect->r_width + 12,
		XV_Y, xv_row(p->panel, 2) + gap,
		XV_HELP_DATA, "cm:ApptTime",
		0);
	p->ampm = xv_create(p->panel, PANEL_CHOICE,
		PANEL_CHOICE_STRINGS, " AM ", " PM ", 0,
		XV_X, xv_get(p->time, XV_X) + 
			xv_get(p->time, XV_WIDTH) + 10 ,
		XV_Y, xv_row(p->panel, 2) + 3,
		XV_HELP_DATA, "cm:ApptTimeUnit",
		0);

	t = "End:";
	(void)xv_get(pf, FONT_STRING_DIMS, t, &dims);
	size.x = dims.width;
	size.y = dims.height;
	p->durstr = xv_create(p->panel, PANEL_MESSAGE,
		PANEL_LABEL_STRING, t,
		PANEL_LABEL_BOLD, TRUE,
		XV_X, wd - size.x,
		XV_Y, xv_row(p->panel, 3) + gap,
		XV_HELP_DATA, "cm:ApptDuration",
        	0);
	p->durationstack = xv_create(p->panel, PANEL_ABBREV_MENU_BUTTON,
		XV_X, xv_get(p->timestack, XV_X),
		XV_Y, xv_row(p->panel, 3) + gap,
		XV_HELP_DATA, "cm:ApptDuration",
		0);

	/*add_duration_strings(p);*/
	xv_set(p->durationstack, PANEL_ITEM_MENU, e_make_duration_menu(p), 0);

	p->duration = xv_create(p->panel, PANEL_TEXT,
		PANEL_VALUE_DISPLAY_LENGTH, 6,
		XV_X, xv_get(p->time, XV_X),
		XV_Y, xv_row(p->panel, 3) + gap,
		XV_HELP_DATA, "cm:ApptDuration",
		0);
        p->minhr = xv_create(p->panel, PANEL_CHOICE,
		PANEL_CHOICE_STRINGS, " AM "," PM ", 0,
		XV_X, xv_get(p->ampm, XV_X),
		XV_Y, xv_row(p->panel, 3) + 3,
		XV_HELP_DATA, "cm:ApptDurationUnit",
         	0);

	t = "What:";
	(void)xv_get(pf, FONT_STRING_DIMS, t, &dims);
	size.x = dims.width;
	size.y = dims.height;
	p->whatstr = xv_create(p->panel, PANEL_MESSAGE,
		PANEL_LABEL_STRING, t,
		PANEL_LABEL_BOLD, TRUE,
		XV_X, wd - size.x - 1,
		XV_Y, xv_row(p->panel, 4) + 10,
		XV_HELP_DATA, "cm:WhatField",
		0);

	gap = 24;
	p->what[0].item = xv_create(p->panel, PANEL_TEXT,
			PANEL_VALUE_DISPLAY_LENGTH, 22,
			XV_X, xv_get(p->date, XV_X),
			XV_Y, xv_get(p->whatstr, XV_Y),
			XV_HELP_DATA, "cm:WhatField",
			0);
	p->what[1].item = xv_create(p->panel, PANEL_TEXT,
			PANEL_VALUE_DISPLAY_LENGTH, 22,
			XV_X, xv_get(p->date, XV_X),
			XV_Y, xv_get(p->what[0].item, XV_Y) + gap, 
			XV_HELP_DATA, "cm:WhatField",
			0);
	p->what[2].item = xv_create(p->panel, PANEL_TEXT,
			PANEL_VALUE_DISPLAY_LENGTH, 22,
			XV_X, xv_get(p->date, XV_X),
			XV_Y, xv_get(p->what[1].item, XV_Y) + gap, 
			XV_HELP_DATA, "cm:WhatField",
			0);
	p->what[3].item = xv_create(p->panel, PANEL_TEXT,
			PANEL_VALUE_DISPLAY_LENGTH, 22,
			XV_X, xv_get(p->date, XV_X),
			XV_Y, xv_get(p->what[2].item, XV_Y) + gap, 
			XV_HELP_DATA, "cm:WhatField",
			0);
	p->what[4].item = xv_create(p->panel, PANEL_TEXT,
			PANEL_VALUE_DISPLAY_LENGTH, 22,
			XV_SHOW, FALSE,
			XV_X, xv_get(p->date, XV_X),
			XV_Y, xv_get(p->what[3].item, XV_Y) + gap, 
			XV_HELP_DATA, "cm:WhatField",
			0);

	for (i=0; i<5; i++) 
		p->what[i].itemval[0] = NULL;
	xv_set(p->panel, PANEL_DEFAULT_ITEM, p->what[0].item, NULL);

	appt_lb_menu = menu_create(
                MENU_TITLE_ITEM, "Appointments",
		MENU_CLIENT_DATA, 	c,
                MENU_ITEM,
                        MENU_STRING, "Select All",
                        MENU_ACTION_PROC, editor_list_select,
                        0,
                MENU_ITEM,
                        MENU_STRING, "Deselect All",
                        MENU_ACTION_PROC, editor_list_deselect,
                        0,
                NULL);

	p->box = (Panel_item) xv_create(p->panel, PANEL_LIST,
		PANEL_LIST_DISPLAY_ROWS,	6, 
		PANEL_LIST_WIDTH,  30*xv_get(pf, 
				FONT_DEFAULT_CHAR_WIDTH),
		XV_X,    (int)xv_get(p->date, XV_X) +
                        (int)xv_get(p->date, XV_WIDTH) + 20,
		XV_Y, xv_row(p->panel, 1) - 9,
		PANEL_CHOOSE_ONE,		FALSE,
		PANEL_CHOOSE_NONE,		TRUE,
		PANEL_NOTIFY_PROC,		listbox_notify, 
		PANEL_ITEM_MENU,		appt_lb_menu,
		PANEL_CLIENT_DATA,		 c,
		PANEL_LIST_TITLE, 		"           Appointments", 
		XV_HELP_DATA,			"cm:AppointmentList",
		0);

        p->private = xv_create(p->panel, PANEL_CHOICE,
		PANEL_CHOICE_STRINGS, "My Eyes Only","Default Access", 0,
		PANEL_VALUE, 1,
		XV_X, xv_get(p->box, XV_X),
		XV_Y, xv_get(p->what[3].item, XV_Y) - 8,
		XV_SHOW, FALSE,
		XV_HELP_DATA, "cm:ApptDurationUnit",
         	0);

	gap = 15;
	p->ok_button = xv_create(p->panel, PANEL_BUTTON,
		PANEL_LABEL_STRING, "  Insert  ",
		PANEL_LABEL_BOLD, TRUE,
		XV_X, xv_get(p->ampm, XV_X), 
		XV_Y, xv_get(p->what[3].item, XV_Y) + 45,
		PANEL_NOTIFY_PROC, e_insert_proc,
		PANEL_CLIENT_DATA, c,
		XV_HELP_DATA, "cm:ApptAdd",
		0);

	p->delete_button = xv_create(p->panel, PANEL_BUTTON,
		PANEL_LABEL_STRING, " Delete ",
		PANEL_LABEL_BOLD, TRUE,
		XV_X, xv_get(p->box, XV_X), 
		XV_Y, xv_get(p->ok_button, XV_Y), 
		PANEL_NOTIFY_PROC, e_delete_proc,
		PANEL_CLIENT_DATA, c,
		XV_HELP_DATA, "cm:ApptDelete",
		0);

        xv_set(p->panel, XV_WIDTH, WIN_EXTEND_TO_EDGE, 0);
        xv_set(p->panel, XV_HEIGHT, WIN_EXTEND_TO_EDGE, 0);
        window_fit(p->panel);
	window_fit(p->frame); 

	c->editor = (caddr_t) p;

	set_abb_defaults(p);
	ds_position_popup(c->frame, p->frame, DS_POPUP_LOR);

	return(p);
}

