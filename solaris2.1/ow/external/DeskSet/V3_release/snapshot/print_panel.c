#include <stdio.h>
#include <fcntl.h>
#include <xview/xview.h>
#include <xview/wmgr.h>
#include <xview/panel.h>
#include <sys/stat.h>

#define ShowPanelItem(item)  (xv_set(item, XV_SHOW, TRUE, 0))
#define HidePanelItem(item)  (xv_set(item, XV_SHOW, FALSE, 0))

#define ActivatePanelItem(item)  (xv_set(item, PANEL_INACTIVE, FALSE, 0))
#define InActivatePanelItem(item)  (xv_set(item, PANEL_INACTIVE, TRUE, 0))

#define SNAP_BUTTON_VIEW	3

extern  Panel_item  snap_control_buttons[];

#define MAXPATHLEN	1024 
#define VALUECOL 	12 
#define BUTCOL		62 
#define TXTDISPLEN	(BUTCOL - VALUECOL - 8) 

char	current_directory[MAXPATHLEN];

Panel_item      snap_destination_item;
Panel_item      snap_printer_name_item;
Panel_item      snap_print_directory_item;
Panel_item      snap_print_file_item;
Panel_item      snap_print_orientation_item;
Panel_item      snap_print_position_item;
Panel_item      snap_scaleto_item;
Panel_item      snap_double_bits_item;
Panel_item	snap_print_left_position_value_item;
Panel_item	snap_print_left_position_title_item;
Panel_item	snap_print_bottom_position_value_item;
Panel_item	snap_print_bottom_position_title_item;
Panel_item	snap_width_value_item;
Panel_item	snap_width_title_item;
Panel_item	snap_height_value_item;
Panel_item	snap_height_title_item;

#define	SNAP_BUTTON_PRINT	0

#define	VALUE_COLUMN_1	12

extern void     printfile();
 
snap_destination_proc(item, value, event)
    Panel_item	item;
    int 	value;
    Event	*event;
{
    if (value == 0) {
	HidePanelItem(snap_print_directory_item);
	HidePanelItem(snap_print_file_item);
	ShowPanelItem(snap_printer_name_item);
    } else {
	HidePanelItem(snap_printer_name_item);
	ShowPanelItem(snap_print_directory_item);
	ShowPanelItem(snap_print_file_item);
    }
}
snap_orientation_proc(item, value, event)
    Panel_item	item;
    int 	value;
    Event	*event;
{
}

snap_scaleto_proc(item, value, event)
    Panel_item	item;
    int 	value;
    Event	*event;
{
  switch(value)
    {
    case 0:
      InActivatePanelItem(snap_width_value_item);
      InActivatePanelItem(snap_width_title_item);
      InActivatePanelItem(snap_height_value_item);
      InActivatePanelItem(snap_height_title_item);
      break;
    case 1:
      ActivatePanelItem(snap_width_value_item);
      ActivatePanelItem(snap_width_title_item);
      InActivatePanelItem(snap_height_value_item);
      InActivatePanelItem(snap_height_title_item);
      break;
    case 2:
      ActivatePanelItem(snap_height_value_item);
      ActivatePanelItem(snap_height_title_item);
      InActivatePanelItem(snap_width_value_item);
      InActivatePanelItem(snap_width_title_item);
      break;
    case 3:
      ActivatePanelItem(snap_width_value_item);
      ActivatePanelItem(snap_width_title_item);
      ActivatePanelItem(snap_height_value_item);
      ActivatePanelItem(snap_height_title_item);
      break;
    default:
      break;
    }
}

snap_double_bits_proc(item, value, event)
    Panel_item	item;
    int 	value;
    Event	*event;
{
}

print_proc(item, event)
    Panel_item	item;
    Event	*event;
{
    if (!verify_paths(TRUE))
	return;

    print_snapfile();
}

void
init_print_panel(panel)
{
    short	current_row = 0;

    snap_destination_item = xv_create(panel, PANEL_CHOICE,
	    PANEL_NOTIFY_PROC,	snap_destination_proc,
	    PANEL_VALUE_X,	xv_col(panel, VALUE_COLUMN_1),
	    PANEL_VALUE_Y,	xv_row(panel, current_row),
	    PANEL_LABEL_STRING, "Destination:",
	    PANEL_LABEL_BOLD, TRUE,
	    PANEL_CHOICE_STRINGS, "Printer", "File", 0,
	    XV_HELP_DATA,                   "snapshot:Destination",
	0);

    snap_printer_name_item = xv_create(panel, PANEL_TEXT,
	    PANEL_VALUE_X,	xv_col(panel, VALUE_COLUMN_1),
	    PANEL_VALUE_Y,	xv_row(panel, current_row + 1),
	    PANEL_LABEL_STRING, "     Printer:",
	    PANEL_LABEL_BOLD, TRUE,
	    PANEL_VALUE_STORED_LENGTH, 80,
	    PANEL_VALUE_DISPLAY_LENGTH, 16,
	    PANEL_VALUE, "lw",
	    XV_HELP_DATA,                   "snapshot:Printer",
	0);
    
    {
	char	*getenv();
	char	*printer_name;

	if ((printer_name = getenv("PRINTER")) != NULL)
	    xv_set(snap_printer_name_item, printer_name);
    }

    snap_print_directory_item = xv_create(panel, PANEL_TEXT,
	    PANEL_VALUE_X,	xv_col(panel, VALUE_COLUMN_1),
	    PANEL_VALUE_Y,	xv_row(panel, current_row + 1),
	    PANEL_LABEL_STRING, "Directory:",
	    PANEL_LABEL_BOLD, TRUE,
	    PANEL_VALUE_STORED_LENGTH, 80,
	    PANEL_VALUE_DISPLAY_LENGTH, 16,
	    PANEL_VALUE, "",
	    PANEL_SHOW_ITEM, FALSE,
	    XV_HELP_DATA,                   "snapshot:PrintFile",
	0);

    snap_print_file_item = xv_create(panel, PANEL_TEXT,
	    PANEL_VALUE_X,	xv_col(panel, VALUE_COLUMN_1),
	    PANEL_VALUE_Y,	xv_row(panel, current_row + 2),
	    PANEL_LABEL_STRING, "File:",
	    PANEL_LABEL_BOLD, TRUE,
	    PANEL_VALUE_STORED_LENGTH, 80,
	    PANEL_VALUE_DISPLAY_LENGTH, 16,
	    PANEL_VALUE, "",
	    PANEL_SHOW_ITEM, FALSE,
	    XV_HELP_DATA,                   "snapshot:PrintFile",
	0);

    snap_print_orientation_item = xv_create(panel, PANEL_CHOICE,
	    PANEL_NOTIFY_PROC,	snap_orientation_proc,
	    PANEL_VALUE_X,	xv_col(panel, VALUE_COLUMN_1),
	    PANEL_VALUE_Y,	xv_row(panel, current_row + 3),
	    PANEL_LABEL_STRING, "Orientation:",
	    PANEL_LABEL_BOLD, TRUE,
	    PANEL_CHOICE_STRINGS, "Upright", "Sideways", 0,
	    XV_HELP_DATA,                   "snapshot:Orientation",
	0);

    snap_print_left_position_value_item =
			xv_create(panel, PANEL_TEXT,
	    PANEL_VALUE_X,	xv_col(panel, VALUE_COLUMN_1),
	    PANEL_VALUE_Y,	xv_row(panel, current_row + 4),
	    PANEL_LABEL_STRING, "Position:",
	    PANEL_LABEL_BOLD, TRUE,
	    PANEL_VALUE_STORED_LENGTH, 80,
	    PANEL_VALUE_DISPLAY_LENGTH, 5,
	    PANEL_VALUE, "0.25",
	    XV_HELP_DATA,                   "snapshot:Position",
	0);

    snap_print_left_position_title_item =
			xv_create(panel, PANEL_MESSAGE,
	    PANEL_LABEL_Y,	xv_row(panel, current_row + 4),
	    PANEL_LABEL_STRING, "inches from left, ",
	    XV_HELP_DATA,                   "snapshot:Position",
	0);

    snap_print_bottom_position_value_item =
			    xv_create(panel, PANEL_TEXT,
	    PANEL_VALUE_Y,	xv_row(panel, current_row + 5),
	    PANEL_VALUE_X,	xv_col(panel, VALUE_COLUMN_1),
	    PANEL_VALUE_STORED_LENGTH, 80,
	    PANEL_VALUE_DISPLAY_LENGTH, 5,
	    PANEL_VALUE, "0.25",
	    XV_HELP_DATA,                   "snapshot:Position",
	0);

    snap_print_bottom_position_title_item =
				xv_create(panel, PANEL_MESSAGE,
	    PANEL_LABEL_Y,	xv_row(panel, current_row + 5),
	    PANEL_LABEL_STRING, "inches from bottom",
	    XV_HELP_DATA,                   "snapshot:Position",
	0);

    snap_scaleto_item = xv_create(panel, PANEL_CHOICE,
	    PANEL_VALUE_X,      xv_col(panel, VALUE_COLUMN_1),
	    PANEL_VALUE_Y,	xv_row(panel, current_row + 6),
	    PANEL_LABEL_BOLD, TRUE,
	    PANEL_LABEL_STRING, "  Scale to:",
	    PANEL_NOTIFY_PROC,	snap_scaleto_proc,
	    PANEL_CHOICE_STRINGS, "Actual Size", "Width", "Height", "Both", 0,
	    XV_HELP_DATA,                   "snapshot:Appearance",
	0);

    snap_width_value_item = xv_create(panel, PANEL_TEXT,
	    PANEL_VALUE_Y,	xv_row(panel, current_row + 7),
	    PANEL_VALUE_X,	xv_col(panel, VALUE_COLUMN_1),
	    PANEL_LABEL_STRING, "     Width:",
	    PANEL_LABEL_BOLD, TRUE,
	    PANEL_VALUE_STORED_LENGTH, 80,
	    PANEL_VALUE_DISPLAY_LENGTH, 3,
	    PANEL_VALUE, "8",
	    PANEL_INACTIVE, TRUE,
	    XV_HELP_DATA,                   "snapshot:Appearance",
	0);

    snap_width_title_item = xv_create(panel, PANEL_MESSAGE,
	    PANEL_LABEL_Y,	xv_row(panel, current_row + 7),
	    PANEL_LABEL_STRING, "inches",
	    PANEL_INACTIVE, TRUE,
	    XV_HELP_DATA,                   "snapshot:Appearance",
	0);

    snap_height_value_item = xv_create(panel, PANEL_TEXT,
	    PANEL_LABEL_Y,	xv_row(panel, current_row + 7),
	    PANEL_LABEL_STRING, "    Height:",
	    PANEL_LABEL_BOLD, TRUE,
	    PANEL_VALUE_STORED_LENGTH, 80,
	    PANEL_VALUE_DISPLAY_LENGTH, 3,
	    PANEL_VALUE, "10",
	    PANEL_INACTIVE, TRUE,
	    XV_HELP_DATA,                   "snapshot:Appearance",
	0);

    snap_height_title_item = xv_create(panel, PANEL_MESSAGE,
	    PANEL_LABEL_Y,	xv_row(panel, current_row + 7),
	    PANEL_LABEL_STRING, "inches",
	    PANEL_INACTIVE, TRUE,
	    XV_HELP_DATA,                   "snapshot:Appearance",
	0);

    snap_double_bits_item = xv_create(panel, PANEL_CHOICE,
	    PANEL_NOTIFY_PROC,	snap_double_bits_proc,
	    PANEL_LABEL_STRING, "Double Size:",
	    PANEL_LABEL_BOLD, TRUE,
	    PANEL_VALUE_X,	xv_col(panel, VALUE_COLUMN_1),
	    PANEL_VALUE_Y,	xv_row(panel, current_row + 8),
	    PANEL_LABEL_BOLD, TRUE,
	    PANEL_CHOICE_STRINGS, "No", "Yes", 0,
	    XV_HELP_DATA,                   "snapshot:Double",
	0);

    xv_create(panel, PANEL_BUTTON,
	    PANEL_ITEM_X, xv_col(panel, VALUE_COLUMN_1 + 4),
	    PANEL_ITEM_Y, xv_row(panel, current_row + 9),
	    PANEL_LABEL_STRING, "Print",
	    PANEL_NOTIFY_PROC,	 print_proc,
	    XV_HELP_DATA,                   "snapshot:PrintBut",
	0);

    window_fit(panel);
}

