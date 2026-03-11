static  char sccsid[] = "@(#)printer.c 1.12 90/01/26 Copyr 1988 Sun Micro";

/* props.c */

#ifdef SVR4
#include <unistd.h>
#endif /* SVR4 */
#include <stdio.h>
#include <ctype.h>
#include <sys/param.h>
#include <xview/xview.h>
#include <xview/canvas.h>
#include <xview/textsw.h>
#include <xview/panel.h>
#include <xview/scrollbar.h>
#include	<xview/font.h>
#include "util.h"
#include "printer.h"
#include "graphics.h"
#include "calendar.h"
#include "ds_popup.h"


extern int debug;
static void make_print_opts();

/*extern*/ caddr_t
print_opts_show_proc(frame/*, action*/)
	Frame frame;
#ifdef	COMPLETE
	Frame_props_operation action;		/* laf */
#endif
{
	Calendar *c;
	Printopts *p;

	c = (Calendar *) xv_get(frame, WIN_CLIENT_DATA, 0);
	if(c==NULL) return;
	p = (Printopts *) c->print_opts;
	if(p==NULL) return;

	update_printunits(c);

	xv_set(p->frame, XV_SHOW, TRUE, 0);
}

extern caddr_t
show_print_opts(m, mi)
	Menu m;
	Menu_item mi;
{
	Calendar *c;
	Printopts *p;

	c = (Calendar *) xv_get(m, MENU_CLIENT_DATA, 0);
	p = (Printopts *) c->print_opts;

	if (!p->frame)
		make_print_opts(c);
	
	ds_position_popup(c->frame, p->frame, DS_POPUP_LOR);

	print_opts_show_proc(p->frame, NULL);
}


static Panel_setting
validate_number(item, event)

Panel_item	item;
Event		*event;

{
	char	*v_ptr = (char*)xv_get(item, PANEL_VALUE);
	int	decimal_seen = FALSE;
	int	error = FALSE;
	Panel_setting	status;
	int	input = event_action(event);

	while (*v_ptr)
	{
		if (*v_ptr == '.')
			decimal_seen = TRUE;

		v_ptr++;
	}

	/* determine if the new string fits within out criteria for 
	   a floating point number.  if not, put it back to what it 
	   was before. */

	switch (input) {

	case '.':
		if (decimal_seen)
			error = TRUE;
		break;

	default:
		if (isalnum(input) && !isdigit(input))
		      error = TRUE; 
		
		break;
	}

	if (error)
	{
		/* produce some sort of notice.here */

		return(PANEL_NONE);
	}
	else
		return(panel_text_notify(item, event));
}

dest_choice_proc(item, value, event)

Panel_item	item;
int		value;
Event		*event;

{
	Panel	panel = xv_get(item, XV_OWNER);
	Calendar *c = (Calendar *) xv_get(panel, WIN_CLIENT_DATA);
	Printopts *p = (Printopts *) c->print_opts;

	if (value)
	{
		xv_set(p->printer_name, XV_SHOW, FALSE, 0);
		xv_set(p->printer_label, XV_SHOW, FALSE, 0);
		xv_set(p->file_name, XV_SHOW, TRUE, 0);
		xv_set(p->file_label, XV_SHOW, TRUE, 0);
		xv_set(p->directory_name, XV_SHOW, TRUE, 0);
		xv_set(p->directory_label, XV_SHOW, TRUE, 0);
	}
	else
	{
		xv_set(p->file_name, XV_SHOW, FALSE, 0);
		xv_set(p->file_label, XV_SHOW, FALSE, 0);
		xv_set(p->directory_name, XV_SHOW, FALSE, 0);
		xv_set(p->directory_label, XV_SHOW, FALSE, 0);
		xv_set(p->printer_name, XV_SHOW, TRUE, 0);
		xv_set(p->printer_label, XV_SHOW, TRUE, 0);
	}
}

print_current_view(item, event)

Panel_item	item;
Event		*event;

{
	Panel	panel = xv_get(item, XV_OWNER);
	Calendar *c = (Calendar *) xv_get(panel, WIN_CLIENT_DATA);
	Printopts *p = (Printopts *) c->print_opts;
	Glance glance = c->view->glance;

	set_print_opts(c);

	switch(glance) {
	case yearGlance:
		print_alt_year(year(c->view->date));
		break;

	case weekGlance:
		print_week(c);
		break;

	case dayGlance:
		print_day(c);
		break;
	case monthGlance:
	default:
		print_month(c);
		break;
	}
}

init_print_opts(c)
       Calendar *c;
{
	char pathname[MAXPATHLEN];
       	Printopts *p = (Printopts *) c->print_opts;

#ifdef SVR4
	getcwd(pathname, MAXPATHLEN + 1);
#else
	getwd(pathname);
#endif "SVR4"

	p->dest_choiceVAL = 0;
	cm_strcpy(p->printer_nameVAL, "lw");
	cm_strcpy(p->dir_nameVAL, pathname);
	cm_strcpy(p->file_nameVAL, "calendar.ps");
	cm_strcpy(p->heightVAL, "10.00");
	cm_strcpy(p->widthVAL, "7.50");
	cm_strcpy(p->xoffsetVAL, "1.00");
	cm_strcpy(p->yoffsetVAL, "1.00");
	cm_strcpy(p->repeatVAL, "1");
	cm_strcpy(p->copiesVAL, "1");

        /* delayed creation of popup */
        if (p->frame==NULL) make_print_opts(c);
}

set_print_opts(c)
       Calendar *c;
{
	char	buf[64];

       	Printopts *p = (Printopts *) c->print_opts;
        /* delayed creation of popup */
        if (p->frame==NULL) {
                make_print_opts(c);
                init_print_opts(c);
        }

	if( p->dest_choice )
		p->dest_choiceVAL = (int) xv_get(p->dest_choice, PANEL_VALUE);
	if( p->printer_name )
		cm_strcpy(p->printer_nameVAL, xv_get(p->printer_name, PANEL_VALUE));
	if( p->directory_name )
		cm_strcpy(p->dir_nameVAL, xv_get(p->directory_name, PANEL_VALUE));
	if( p->file_name )
		cm_strcpy(p->file_nameVAL, xv_get(p->file_name, PANEL_VALUE));
	if( p->scale_height )
		cm_strcpy(p->heightVAL, xv_get(p->scale_height, PANEL_VALUE));
	if( p->scale_width )
		cm_strcpy(p->widthVAL, xv_get(p->scale_width, PANEL_VALUE));
	if( p->offset_width )
		cm_strcpy(p->xoffsetVAL, xv_get(p->offset_width, PANEL_VALUE));
	if( p->offset_height )
		cm_strcpy(p->yoffsetVAL, xv_get(p->offset_height, PANEL_VALUE));
	if( p->repeat_times ) {
		sprintf(buf, "%d", xv_get(p->repeat_times, PANEL_VALUE));
		cm_strcpy(p->repeatVAL, buf);
	}
	if( p->copies ) {
		sprintf(buf, "%d", xv_get(p->copies, PANEL_VALUE));
		cm_strcpy(p->copiesVAL, buf);
	}
}

destroy_print_props(frame)

Frame	frame;

{
	Calendar	*c = (Calendar *) xv_get(frame, WIN_CLIENT_DATA);
	Printopts	*p = (Printopts *) c->print_opts;

	set_print_opts(c);
	xv_destroy_safe(p->frame);
	p->frame = NULL;
	return(0);
}

static void
make_print_opts(c)
	Calendar *c;
{
	int wd=0, gap=10;
	char *t=NULL;
	struct pr_size size;
	Xv_Font pf;
	Font_string_dims dims;
	Rect *rect, *rect1;
	Menu m;
	Menu_item i;
	int	count;
	Panel_item tmp_item;
	Printopts *p = (Printopts *) c->print_opts;

	p->frame = xv_create(c->frame, FRAME_CMD, 
		FRAME_CMD_PUSHPIN_IN, TRUE,
		FRAME_SHOW_LABEL, TRUE,
		XV_LABEL, "CM Printer Options",
		WIN_CLIENT_DATA, c,
		WIN_ROW_GAP, 9,
		XV_HEIGHT, 20,
		XV_WIDTH, 100,
#ifdef	COMPLETE
		FRAME_ADJUSTABLE, FALSE,		/* laf */
		FRAME_CLASS, FRAME_CLASS_COMMAND,	/* laf */
		FRAME_STAY_UP, TRUE,			/* laf */
#endif
		FRAME_CMD_PUSHPIN_IN, 	TRUE,
		FRAME_DONE_PROC, destroy_print_props,
		0);
	p->panel = xv_create(p->frame, PANEL,
		XV_HEIGHT, xv_row(p->frame, 12),
		XV_WIDTH, xv_col(p->frame, 50),
		WIN_CLIENT_DATA, c,
		WIN_ROW_GAP, 9,
		0);
	wd = 150;

	t = "Destination:";
       	tmp_item = xv_create(p->panel, PANEL_MESSAGE,
                PANEL_LABEL_STRING, t,
                PANEL_LABEL_BOLD, TRUE,
                XV_Y, xv_row(p->panel, 0),
		XV_HELP_DATA, "cm:DestChoice",
                0);

	pf = (Xv_Font) xv_get(tmp_item, PANEL_LABEL_FONT);
	(void) xv_get(pf, FONT_STRING_DIMS, t, &dims);
	size.x = dims.width;
	size.y = dims.height;
	xv_set(tmp_item,
                XV_X, wd - size.x,
		0);

	p->dest_choice = xv_create(p->panel, PANEL_CHOICE,
		PANEL_CHOICE_STRINGS, "Printer", "File", 0,
		XV_X, wd + gap,
		XV_Y, xv_row(p->panel, 0),
		PANEL_LAYOUT, PANEL_HORIZONTAL,
		PANEL_FEEDBACK, PANEL_INVERTED,
		PANEL_VALUE, p->dest_choiceVAL,
		PANEL_NOTIFY_PROC, dest_choice_proc,
		XV_HELP_DATA, "cm:DestChoice",
		0);

	t = "Printer:";
	(void) xv_get(pf, FONT_STRING_DIMS, t, &dims);
	size.x = dims.width;
	size.y = dims.height;
       	p->printer_label = xv_create(p->panel, PANEL_MESSAGE,
                PANEL_LABEL_STRING, t,
                PANEL_LABEL_BOLD, TRUE,
                XV_X, wd - size.x,
                XV_Y, xv_row(p->panel,1),
		XV_SHOW, !p->dest_choiceVAL,
		XV_HELP_DATA, "cm:PrinterName",
                0);

	t = "Directory:";
	(void) xv_get(pf, FONT_STRING_DIMS, t, &dims);
	size.x = dims.width;
	size.y = dims.height;
       	p->directory_label = xv_create(p->panel, PANEL_MESSAGE,
                PANEL_LABEL_STRING, t,
                PANEL_LABEL_BOLD, TRUE,
                XV_X, wd - size.x,
		XV_SHOW, p->dest_choiceVAL,
                XV_Y, xv_row(p->panel, 1),
		XV_HELP_DATA, "cm:FileDir",
                0);

	t = "File:";
	(void) xv_get(pf, FONT_STRING_DIMS, t, &dims);
	size.x = dims.width;
	size.y = dims.height;
       	p->file_label = xv_create(p->panel, PANEL_MESSAGE,
                PANEL_LABEL_STRING, t,
                PANEL_LABEL_BOLD, TRUE,
                XV_X, wd - size.x,
		XV_SHOW, p->dest_choiceVAL,
                XV_Y, xv_row(p->panel, 2),
		XV_HELP_DATA, "cm:FileName",
                0);
        p->printer_name = xv_create(p->panel, PANEL_TEXT,
                PANEL_VALUE_DISPLAY_LENGTH, 25,
                PANEL_VALUE_STORED_LENGTH, 25,
		PANEL_VALUE, p->printer_nameVAL,
                XV_X, wd + gap,
                XV_Y, xv_row(p->panel, 1),
		XV_HELP_DATA, "cm:PrinterName",
                0);
        p->directory_name = xv_create(p->panel, PANEL_TEXT,
                PANEL_VALUE_DISPLAY_LENGTH, 25,
                PANEL_VALUE_STORED_LENGTH, 80,
		PANEL_VALUE, p->dir_nameVAL,
                XV_X, wd + gap,
                XV_Y, xv_row(p->panel, 1),
		XV_SHOW, FALSE,
		XV_HELP_DATA, "cm:FileDir",
                0);
        p->file_name = xv_create(p->panel, PANEL_TEXT,
                PANEL_VALUE_DISPLAY_LENGTH, 25,
                PANEL_VALUE_STORED_LENGTH, 80,
		PANEL_VALUE, p->file_nameVAL,
                XV_X, wd + gap,
                XV_Y, xv_row(p->panel, 2),
		XV_SHOW, FALSE,
		XV_HELP_DATA, "cm:FileName",
                0);

	t = "Output Width:";
	(void) xv_get(pf, FONT_STRING_DIMS, t, &dims);
	size.x = dims.width;
	size.y = dims.height;
	tmp_item = xv_create(p->panel, PANEL_MESSAGE,
		PANEL_LABEL_STRING, t,
		PANEL_LABEL_BOLD, TRUE,
		XV_X, wd - size.x,
		XV_Y, xv_row(p->panel, 3),
		XV_HELP_DATA, "cm:OutputWidth",
		0);
        p->scale_width = xv_create(p->panel, PANEL_TEXT,
                PANEL_VALUE_DISPLAY_LENGTH, 6,
                PANEL_VALUE_STORED_LENGTH, 6,
		PANEL_NOTIFY_PROC, validate_number,
		PANEL_NOTIFY_LEVEL, PANEL_ALL,
		PANEL_VALUE, p->widthVAL,
                XV_X, wd + gap,
                XV_Y, xv_row(p->panel, 3),
		XV_HELP_DATA, "cm:OutputWidth",
                0);
	
	t = "Height:";
	(void) xv_get(pf, FONT_STRING_DIMS, t, &dims);
	size.x = dims.width;
	size.y = dims.height;
	tmp_item = xv_create(p->panel, PANEL_MESSAGE,
		PANEL_LABEL_STRING, "Height:",
		PANEL_LABEL_BOLD, TRUE,
		XV_X, wd - size.x,
		XV_Y, xv_row(p->panel, 4),
		XV_HELP_DATA, "cm:OutputHeight",
		0);
	rect = (Rect *) xv_get(tmp_item, PANEL_ITEM_RECT);
        p->scale_height = xv_create(p->panel, PANEL_TEXT,
                PANEL_VALUE_DISPLAY_LENGTH, 6,
                PANEL_VALUE_STORED_LENGTH, 6,
		PANEL_NOTIFY_PROC, validate_number,
		PANEL_NOTIFY_LEVEL, PANEL_ALL,
		PANEL_VALUE, p->heightVAL,
                XV_X, rect->r_left + rect->r_width + gap,
                XV_Y, xv_row(p->panel, 4),
		XV_HELP_DATA, "cm:OutputHeight",
                0);

	t = "Position:";
	(void) xv_get(pf, FONT_STRING_DIMS, t, &dims);
	size.x = dims.width;
	size.y = dims.height;
	tmp_item = xv_create(p->panel, PANEL_MESSAGE,
		PANEL_LABEL_STRING, t,
		PANEL_LABEL_BOLD, TRUE,
		XV_X, wd - size.x,
		XV_Y, xv_row(p->panel, 5),
		XV_HELP_DATA, "cm:PositionGroup",
		0);
        p->offset_width = xv_create(p->panel, PANEL_TEXT,
                PANEL_VALUE_DISPLAY_LENGTH, 6,
                PANEL_VALUE_STORED_LENGTH, 6,
		PANEL_NOTIFY_PROC, validate_number,
		PANEL_NOTIFY_LEVEL, PANEL_ALL,
		PANEL_VALUE, p->xoffsetVAL,
                XV_X, wd + gap,
                XV_Y, xv_row(p->panel, 5),
		XV_HELP_DATA, "cm:LeftOffset",
                0);
	rect = (Rect *) xv_get(p->offset_width, PANEL_ITEM_RECT);
	tmp_item = xv_create(p->panel, PANEL_MESSAGE,
		PANEL_LABEL_STRING, "Inches from left",
		PANEL_LABEL_BOLD, TRUE,
		XV_X, rect->r_left + rect->r_width + gap,
		XV_Y, xv_row(p->panel, 5),
		XV_HELP_DATA, "cm:LeftOffset",
		0);

        p->offset_height = xv_create(p->panel, PANEL_TEXT,
                PANEL_VALUE_DISPLAY_LENGTH, 6,
                PANEL_VALUE_STORED_LENGTH, 6,
		PANEL_NOTIFY_PROC, validate_number,
		PANEL_NOTIFY_LEVEL, PANEL_ALL,
		PANEL_VALUE, p->yoffsetVAL,
                XV_X, xv_get(p->offset_width, XV_X, 0),
                XV_Y, xv_row(p->panel, 6),
		XV_HELP_DATA, "cm:BottomOffset",
                0);
	rect = (Rect *) xv_get(p->offset_height, PANEL_ITEM_RECT);
	tmp_item = xv_create(p->panel, PANEL_MESSAGE,
		PANEL_LABEL_STRING, "Inches from bottom",
		PANEL_LABEL_BOLD, TRUE,
		XV_X, rect->r_left + rect->r_width + gap,
		XV_Y, xv_row(p->panel, 6),
		XV_HELP_DATA, "cm:BottomOffset",
		0);

	t = "Months:";
	(void) xv_get(pf, FONT_STRING_DIMS, t, &dims);
	size.x = dims.width;
	size.y = dims.height;
	p->repeat_label = xv_create(p->panel, PANEL_MESSAGE,
		PANEL_LABEL_STRING, t,
		PANEL_LABEL_BOLD, TRUE,
		XV_X, wd - size.x,
		XV_Y, xv_row(p->panel, 7),
		XV_HELP_DATA, "cm:NumberOfItems",
		0);
        p->repeat_times = xv_create(p->panel, PANEL_NUMERIC_TEXT,
                PANEL_VALUE_DISPLAY_LENGTH, 2,
                PANEL_VALUE_STORED_LENGTH, 2,
		PANEL_VALUE, atoi(p->repeatVAL),
#ifdef	COMPLETE
		PANEL_DELIMITERS, NULL,
#endif
                XV_X, wd + gap,
                XV_Y, xv_row(p->panel, 7),
		XV_HELP_DATA, "cm:NumberOfItems",
                0);

	t = "Copies:";
	(void) xv_get(pf, FONT_STRING_DIMS, t, &dims);
	size.x = dims.width;
	size.y = dims.height;
	tmp_item = xv_create(p->panel, PANEL_MESSAGE,
		PANEL_LABEL_STRING, t,
		PANEL_LABEL_BOLD, TRUE,
		XV_X, wd - size.x,
		XV_Y, xv_row(p->panel, 8),
		XV_HELP_DATA, "cm:NumberOfPages",
		0);
        p->copies = xv_create(p->panel, PANEL_NUMERIC_TEXT,
                PANEL_VALUE_DISPLAY_LENGTH, 2,
                PANEL_VALUE_STORED_LENGTH, 2,
		PANEL_VALUE, atoi(p->copiesVAL),
#ifdef	COMPLETE
		PANEL_DELIMITERS, NULL,
#endif
                XV_X, wd + gap,
                XV_Y, xv_row(p->panel, 8),
		XV_HELP_DATA, "cm:NumberOfPages",
                0);


        tmp_item = xv_create(p->panel, PANEL_BUTTON,
                PANEL_LABEL_STRING, "  Print  ",
                PANEL_LABEL_BOLD, TRUE,
                XV_X, xv_col(p->panel, 0),
                XV_Y, xv_row(p->panel, 9),
                PANEL_NOTIFY_PROC, print_current_view,
		XV_HELP_DATA, "cm:PrintWithOptions",
                0);

	window_fit(p->panel);
	window_fit(p->frame);

	rect1 = (Rect *) xv_get(p->panel, WIN_RECT);
	rect = (Rect *) xv_get(tmp_item, PANEL_ITEM_RECT);
	xv_set(tmp_item,
		XV_X, rect1->r_width/2 - rect->r_width/2,
		0);
}

update_printunits(c)
	Calendar *c;
{
	Printopts *p = (Printopts *) c->print_opts;
	Glance glance = c->view->glance;
	char	*t;
	struct pr_size size;
	Xv_Font pf;
	Font_string_dims dims;

	/* For delayed creation of popups:
	   If the printer popup frame isn't there,
	   no need to query the widgets		*/

	if (p->frame==NULL) return;
	pf = (Xv_Font ) xv_get(p->repeat_label, PANEL_LABEL_FONT); 

	switch(glance) {
	case yearGlance:
		t = "Years:";
		break;
	case weekGlance:
		t = "Weeks:";
		break;
	case dayGlance:
		t = "Days:";
		break;
	case monthGlance:
	default:
		t = "Months:";
		break;
	}

	(void) xv_get(pf, FONT_STRING_DIMS, t, &dims);
	size.x = dims.width;
	size.y = dims.height;

	xv_set(p->repeat_label, 
		PANEL_LABEL_STRING, t,
		XV_X, 150 - size.x,
		0);
}
