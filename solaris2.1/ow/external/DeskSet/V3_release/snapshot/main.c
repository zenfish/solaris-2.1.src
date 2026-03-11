#ifndef lint
static char     sccsid[] = "@(#)main.c 1.5 87/07/31 Copyr 1985 Sun Micro";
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

static char ident1[] = "@(#)Copyright (c) 1987, 1988, Sun Microsystems, Inc.  All Rights Reserved.\n";
static char ident2[] = "@(#)Sun considers its source code as an unpublished, proprietary\n";
static char ident3[] = "@(#)trade secret, and it is available only under strict license\n";
static char ident4[] = "@(#)provisions.  This copyright notice is placed here only to protect\n";
static char ident5[] = "@(#)Sun in the event the source is deemed a published work.  Dissassembly,\n";
static char ident6[] = "@(#)decompilation, or other means of reducing the object code to human\n";
static char ident7[] = "@(#)readable form is prohibited by the license agreement under which\n";
static char ident8[] = "@(#)this code is provided to the user or company in possession of this\n";
static char ident9[] = "@(#)copy.\n";
static char ident10[] = "@(#)\n";
static char ident11[] = "@(#)RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the \n";
static char ident12[] = "@(#)Government is subject to restrictions as set forth in subparagraph \n";
static char ident13[] = "@(#)(c)(1)(ii) of the Rights in Technical Data and Computer Software \n";
static char ident14[] = "@(#)clause at DFARS 52.227-7013 and in similar clauses in the FAR and \n";
static char ident15[] = "@(#)NASA FAR Supplement. \n";

#include "ds_popup.h"
#include <stdio.h>
#include <xview/xview.h>
#include <xview/font.h>
#include <xview/notice.h>
#include <xview/wmgr.h>
#include <xview/panel.h>
#include <xview/fullscreen.h>
#include <xview/win_screen.h>
#include <sys/stat.h>
#include <sys/file.h>

static short    icon_data[256] = {
#include "./snapshot.icon"
};
unsigned short icon_mask_image[] = {
#include "snapshot.mask.icon"
} ;
mpr_static(icon_pr, 64, 64, 1, icon_data);

short    confirm_data[16] = {
	0x1FF8, 0x3FFC, 0x336C, 0x336C, 0x336C, 0x336C, 0x336C, 0x336C,
	0x3FFC, 0x3FFC, 0x3FFC, 0x3FFC, 0x3FFC, 0x3FC4, 0x3FFC, 0x1FF8
};

mpr_static(confirm_pr, 16, 16, 1, confirm_data);

static short    select_data[16] = {
	0x2000, 0x7000, 0xF800, 0x7C01, 0x3E01, 0x1F03, 0x0F83, 0x07C3,
	0x03E3, 0x01F3, 0x00FF, 0x007F, 0x003F, 0x003F, 0x07FF, 0x1FFF
};

mpr_static(select_pr, 16, 16, 1, select_data);

static short    blank_data[16] = {
	0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
	0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0
};

mpr_static(blank_pr, 16, 16, 1, blank_data);
#ifdef NOT_DEF
Cursor original_cur = {0, 0, 0, &blank_pr};
#endif NOT_DEF

#define CMAP_SIZE 	256
#define MAXPATHLEN	1024 
#define VALUECOL 	12
#define BUTTONCOL	62 
#define TXTDISPLEN	(BUTTONCOL - VALUECOL - 8) 
#define DEFAULT_DELAY	0
#define DEFAULT_DEV	"" 
#define DEFAULT_FILE	"snapshot.rs" 
#define DEFAULT_PRINT	"pssun -S 8 | lpr -Plw"
#define SNAP_FILE	"Snap File:"
#define SNAP_DIR	"Snap Directory:"
#define SNAP_PRINT	"Print Using:"
#define SNAP_TIMER	"Self Timer:"
#define SNAP_VISIBLE	"This Window:"
#define SNAP_BELL	"Timer Bell:"

#define  COLUMN_1  12

static char	*pssun_options[5]  = {
		"pssun -S 8 | lpr -Plw",
		"pssun -S 8 -r | lpr -Plw",
       		"pssun -2 | lpr -Plw",
		"pssun -2 -r | lpr -Plw",
		"rasfilter8to1 | pssun -S 8 | lpr -Plw"
		};

Frame   snapshot_frame;
Frame   root_frame;
Panel   snap_panel;
Menu    printer_menu;		/* menu of printer command options */
Icon	frame_icon;
char	current_directory[MAXPATHLEN];
Panel_item      panelitems[7];

Pixfont	*font;
struct itimerval tv;
Pixrect	*dump_pr;
Xv_Cursor confirm_cur;
Xv_Cursor select_cur;
Xv_Cursor null_cur;
Panel_item      snap_filename_item;
Panel_item      snap_directory_item;
Panel_item      snap_hide_window_item;
Panel_item      snap_self_timer_item;
Panel_item      snap_timer_bell_item;

char  snap_pathname[MAXPATHLEN];
Panel_item  snap_delay_item;
Panel_item  snap_bell_item;
static  Panel_item  snap_window_item;
static  Panel_item  snap_region_item;
static  Panel_item  snap_screen_item;
static  Panel_item  snap_view_item;
Panel_item  print_pulldown;

Panel_item  snap_control_buttons[5] = { NULL, NULL, NULL, NULL, NULL };

Frame print_popup;
Panel print_panel;

#define SNAP_WINDOW_BUTTON	0
#define SNAP_REGION_BUTTON	1
#define SNAP_SCREEN_BUTTON	2
#define SNAP_BUTTON_VIEW	3
#define SNAP_PRINT_BUTTON       4

Panel_item      snap_buttons_1[5] = { NULL };
Panel_item      snap_buttons_2[2] = { NULL };

struct pixfont	*font;
struct itimerval tv;
struct fullscreen *fs;

int             monochrome_enable = NULL; /* do we have a 110 display? */

int     	charheight, charwidth;  /* size of default font */
int		handle;			/* notifier client handle */
short		snapshot_delay = DEFAULT_DELAY;	/* seconds to delay */
int		delay_count;		/* counter used in callbacks */
char           *tool_name = "Snapshot";
char           *default_filter = "cat";
char           *default_file = DEFAULT_FILE;
char           *default_command = DEFAULT_PRINT;

#define OPT_FILE	0	/* indices into panelitems[] */
#define OPT_DIR		1
#define OPT_COMMAND	2
#define OPT_DELAY	3
#define OPT_HIDEFRAME	4
#define	OPT_BELL	5
#define ShowFrameMessage(frame, message) \
	(xv_set(frame, FRAME_LEFT_FOOTER, message, 0))

static void     init_snap_panel();
void	start_timer(); 

extern void     set_hide_choice();
extern void	print_command_proc();
extern void	set_namestripe();
extern void	dump_to_file(); 
extern void	copyrect();
 
extern void     dumpscreen();
extern void     dumprect();
extern void     dumpwindow();
extern void     printfile();
extern void     view_snap_proc();
extern void     print_proc();
 
extern int	change_dir();
extern int	delay_choice();

extern Panel_setting dir_proc();
extern Notify_value	time_delay();
extern Notify_value	snap_load_event_proc();

main(argc, argv)
    int		argc;
    char	**argv;
{
  Server_image server_icon_image, server_icon_mask_image;

	/* connect to the window system */

	xv_init(XV_INIT_ARGC_PTR_ARGV, &argc, argv, 0); 
  
	server_icon_image = xv_create(0, SERVER_IMAGE,
				SERVER_IMAGE_BITS, icon_data,
				SERVER_IMAGE_DEPTH, 1,
				XV_WIDTH, 64,
				XV_HEIGHT, 64,
				0);
 
   	server_icon_mask_image = xv_create(0, SERVER_IMAGE,
				      SERVER_IMAGE_BITS, icon_mask_image,
				      SERVER_IMAGE_DEPTH, 1,
				      XV_WIDTH, 64,
				      XV_HEIGHT, 64,
				      0);

	/* create our icon  */

	frame_icon = xv_create(0, ICON, 
			       ICON_IMAGE, server_icon_image,
			       ICON_MASK_IMAGE, server_icon_mask_image,
			       0);
    
	snapshot_frame = xv_create(0, FRAME,
				WIN_ERROR_MSG, "Couldn't create window.",
				XV_LABEL, "snapshot",
				FRAME_SHOW_FOOTER,	TRUE,
				FRAME_SHOW_LABEL,	TRUE,
				FRAME_NO_CONFIRM, TRUE,
				FRAME_ICON, frame_icon, 
				0);

	if (snapshot_frame == NULL) 
	  {
	    fprintf(stderr, "Unable to create application\n");
	    exit(1);
	  }

	/* build our cursors */

	confirm_cur = xv_create(XV_NULL, CURSOR,
				CURSOR_IMAGE, &confirm_pr, 
				CURSOR_XHOT, 4,
				CURSOR_YHOT, 4, 
				CURSOR_OP, PIX_SRC ^ PIX_DST, 
				0);
	select_cur = xv_create(XV_NULL, CURSOR,
				CURSOR_IMAGE, &select_pr,
				CURSOR_XHOT, 15,
				CURSOR_YHOT, 15, 
				CURSOR_OP, PIX_SRC | PIX_DST, 
				0);
	null_cur = xv_create(XV_NULL, CURSOR,
				CURSOR_IMAGE, &blank_pr,
				CURSOR_XHOT, 0,
				CURSOR_YHOT, 0, 
				CURSOR_OP, PIX_SRC | PIX_DST, 
				0);

	/* get the base frame for later fullscreen drawing */

	root_frame = xv_get(snapshot_frame, XV_ROOT);

	while (--argc)
	{
		++argv;
		if (argv[0][0] == '-') 
		{
			switch (argv[0][1])
			{
				case 'f':
					default_file = argv[1];
					++argv;
					--argc;
					break;
				case 'c':
					default_command = argv[1];
					++argv;
					--argc;
					break;
				default:
					usage(tool_name);
			}
		}
		else
		{
			usage(tool_name);
		}
	}

/*
** Open the default font and save the
** size of characters.
*/
	if ((font = pw_pfsysopen()) == NULL)
	{
		fprintf(stderr, "%s: can't open default font\n", tool_name);
		exit(1);
	}
	charwidth = xv_get(font, FONT_DEFAULT_CHAR_WIDTH);
	charheight = xv_get(font, FONT_DEFAULT_CHAR_HEIGHT);

	set_namestripe();

	snap_panel = xv_create(snapshot_frame, PANEL, 
			WIN_DYNAMIC_VISUAL, TRUE,
			0);

	init_snap_panel(snapshot_frame, snap_panel);
	window_fit(snapshot_frame);

	notify_interpose_event_func(snap_panel, snap_load_event_proc, NOTIFY_SAFE);
	notify_interpose_event_func(frame_icon, snap_load_event_proc, NOTIFY_SAFE);

	xv_main_loop(snapshot_frame);
	exit(0);
}

void
show_message(message)
    char	*message;
{
    ShowFrameMessage(snapshot_frame, message);
}

static
usage(name)
        char *name;
{
	fprintf(stderr, "Usage: %s [-f file] [-c command] [tool args]\n", name);
	exit(1);
}


char *
clipboard_name(buffer)
     char *buffer;
{
  char cwd[255];
  getcwd(cwd, 255);
  sprintf(buffer, "%s/snapshot.rs", cwd);
  return(buffer);
}

print_options(item, event)
     Panel_item item;
     Event *event;
{
  if (print_popup == NULL)
    {
      print_popup = xv_create(snapshot_frame, FRAME_CMD,
			      FRAME_LABEL, "Snapshot: Print Options",
			      0);
      print_panel = xv_get(print_popup, FRAME_CMD_PANEL,
			   0);
      init_print_panel(print_panel);
      window_fit(print_popup);
    }

  if (!xv_get(print_popup, XV_SHOW))
    {
      ds_position_popup(snapshot_frame, print_popup, DS_POPUP_LOR);
      xv_set(print_popup, XV_SHOW, TRUE, 0);
    }
}

static Menu
create_print_pulldown()
{
  Menu		menu;
  Menu_item	tmp_item;

  menu = xv_create(XV_NULL, MENU, 
		   MENU_GEN_PIN_WINDOW, snapshot_frame, "Print Options",
		   MENU_ITEM,
		     MENU_STRING, "Print Snap",
		     MENU_NOTIFY_PROC, print_proc,
		     XV_HELP_DATA, "snapshot:PrintSnap", 
		     0,
		   MENU_ITEM, 
		     MENU_STRING, "Options...",
		     MENU_ACTION_PROC,	print_options,
		     XV_HELP_DATA, "snapshot:PrintOpt", 
		     0,
		   0);
  return(menu);
}

short
verify_paths(nocheck)
     int nocheck;
{
    struct stat      stat_buf;
    int           status;

    if (check_directory(panel_get_value(snap_directory_item),
						snap_pathname) != 0) {
    	show_message("Not a directory");
	return (FALSE);
    }

    strcat(snap_pathname, "/");
    strcat(snap_pathname, panel_get_value(snap_filename_item));
    if (check_pathname(snap_pathname) != 0) {
    	show_message("Pathname incorrect");
	return (FALSE);
    }

    /* unless we want to view the file, put up this alert to confirm */
    /* overwriting of existing file */
    if (!nocheck)
      if (stat(snap_pathname, &stat_buf) == NULL)
	{
	  status = notice_prompt(snapshot_frame, NULL,
				 NOTICE_MESSAGE_STRINGS,
				 "File exists, Overwrite?",
				 0,
				 NOTICE_BUTTON_YES, "Yes",
				 NOTICE_BUTTON_NO, "No",
				 0);
	  switch (status)
	    {
	    case NOTICE_YES: 
	      break;
	    case NOTICE_FAILED: 
	      window_set(snapshot_frame, FRAME_LEFT_FOOTER,
			 "Could not put up alert, check your console.", 0);
	      
	      fprintf(stderr, "Could not put up alert to request confirmation for overwriting the snap file.\n  Proceeding by assuming that this operation was NOT confirmed\n");
	    case NOTICE_NO: 
	      return (FALSE);
	    }
	}
    
    return (TRUE);
}

static void
init_snap_panel(frame, main_panel)
     Frame frame;
     Panel main_panel;
{
  Panel_item	labels[4];
  short	current_row = 0;
  Menu print_menu;
  char  *file_pos;
  char  directory_name[MAXPATHLEN];
  char  file_name[MAXPATHLEN];

  (void)clipboard_name(snap_pathname);

  file_pos = (char *)strrchr(snap_pathname, '/');

  if (file_pos == NULL) 
    {
      strcpy(directory_name, "");
      strcpy(file_name, snap_pathname);
    } 
  else 
    {
      strcpy(file_name, (file_pos + 1));
      *file_pos = '\0';
      strcpy(directory_name, snap_pathname);
    }

  snap_directory_item = xv_create(main_panel, PANEL_TEXT,
				  PANEL_VALUE_X, xv_col(main_panel, COLUMN_1),
				  PANEL_VALUE_Y, xv_row(main_panel, current_row),
				  PANEL_LABEL_STRING, "  Directory:",
				  PANEL_LABEL_BOLD, TRUE,
				  PANEL_VALUE, directory_name,
				  PANEL_VALUE_DISPLAY_LENGTH, TXTDISPLEN,
				  PANEL_NOTIFY_PROC, dir_proc,
				  XV_HELP_DATA, "snapshot:Directory",
				  0);
	
  current_row += 1;

  snap_filename_item = xv_create(main_panel, PANEL_TEXT,
				 PANEL_VALUE_X,	xv_col(main_panel, COLUMN_1),
				 PANEL_VALUE_Y, xv_row(main_panel, current_row),
				 PANEL_LABEL_STRING, "       File:",
				 PANEL_LABEL_BOLD, TRUE,
				 PANEL_VALUE, file_name,
				 PANEL_VALUE_DISPLAY_LENGTH, TXTDISPLEN,
				 XV_HELP_DATA, "snapshot:SnapFile",
				 0);
  
  current_row += 1;

  snap_delay_item = xv_create(main_panel, PANEL_CHOICE,
			      PANEL_VALUE_X, xv_col(main_panel, COLUMN_1),
			      PANEL_VALUE_Y, xv_row(main_panel, current_row),
			      PANEL_LABEL_STRING, "     Timer:",
			      PANEL_CHOICE_STRINGS,
			            "0", "2", "4", "8", "16", 0,
			      PANEL_NOTIFY_PROC, delay_choice,
			      XV_HELP_DATA, "snapshot:SelfTimer",
			      0);

  xv_create(main_panel, PANEL_MESSAGE,
	    PANEL_LAYOUT, PANEL_HORIZONTAL,
	    PANEL_LABEL_STRING,	"seconds",
	    XV_HELP_DATA, "snapshot:SelfTimer",	      
	    0);

  current_row += 1;

  snap_bell_item = xv_create(main_panel, PANEL_TOGGLE,
			     PANEL_VALUE_X, xv_col(main_panel, COLUMN_1),
			     PANEL_VALUE_Y, xv_row(main_panel, current_row),
			     PANEL_LABEL_STRING, "",
			     PANEL_CHOICE_STRINGS, "Timer Bell", 0,
			     PANEL_VALUE, 0,
			     PANEL_INACTIVE, TRUE,
			     XV_HELP_DATA, "snapshot:TimerBell",
			     0);

    snap_hide_window_item = xv_create(main_panel, PANEL_TOGGLE,
	PANEL_NOTIFY_PROC,	set_hide_choice,
	PANEL_VALUE_X, 		xv_col(main_panel, COLUMN_1 + 15),
	PANEL_VALUE_Y, 		xv_row(main_panel, current_row),
	PANEL_CHOICE_STRINGS, 	"Hide Snapshot During Capture", 0,
	PANEL_VALUE, 		0,
	XV_HELP_DATA,                   "snapshot:Hide",
    0);

    current_row += 1;

    snap_screen_item = xv_create(main_panel, PANEL_BUTTON,
	    PANEL_ITEM_X, 		xv_col(main_panel, 32),
	    PANEL_ITEM_Y, 		xv_row(main_panel, current_row),
	    PANEL_LABEL_STRING, "Snap Screen",
	    PANEL_NOTIFY_PROC, 	dumpscreen,
	    XV_HELP_DATA,                   "snapshot:SScreen",
	0);

    snap_region_item = xv_create(main_panel, PANEL_BUTTON,
	    PANEL_ITEM_X, 		xv_col(main_panel, 17),
	    PANEL_ITEM_Y,		xv_row(main_panel, current_row),
	    PANEL_LABEL_STRING, "Snap Region",
	    PANEL_NOTIFY_PROC, 	dumprect,
	    XV_HELP_DATA,                   "snapshot:SRegion",
	0);

    snap_window_item = xv_create(main_panel, PANEL_BUTTON,
	    PANEL_ITEM_X, 		xv_col(main_panel, 1),
	    PANEL_ITEM_Y,		xv_row(main_panel, current_row),
	    PANEL_LABEL_STRING, "Snap Window",
	    PANEL_NOTIFY_PROC, 	dumpwindow,
	    XV_HELP_DATA,                   "snapshot:SWindow",
	0);

    current_row += 1;
    print_pulldown = xv_create(main_panel, PANEL_BUTTON,
	    PANEL_ITEM_X, 		xv_col(main_panel, 30),
	    PANEL_ITEM_Y,		xv_row(main_panel, current_row),
	    PANEL_ITEM_MENU, print_menu = (Menu) create_print_pulldown(),
	    PANEL_LABEL_STRING, "Print Snap",
	    XV_HELP_DATA,                   "snapshot:Print",
	0);

    snap_view_item = xv_create(main_panel, PANEL_BUTTON,
		PANEL_ITEM_X, 		xv_col(main_panel, 15),
		PANEL_ITEM_Y,		xv_row(main_panel, current_row),
		PANEL_LABEL_STRING, "View Snap",
		PANEL_NOTIFY_PROC, view_snap_proc,
	        XV_HELP_DATA,      "snapshot:View",
	    0);

  window_fit_width(main_panel);

  snap_control_buttons[SNAP_WINDOW_BUTTON] = snap_window_item;
  snap_control_buttons[SNAP_REGION_BUTTON] = snap_region_item;
  snap_control_buttons[SNAP_SCREEN_BUTTON] = snap_screen_item;

  sundesk_position_items(main_panel, snap_control_buttons);
  window_fit_height(main_panel);

  print_popup = xv_create(snapshot_frame, FRAME_CMD,
			  FRAME_LABEL, "Snapshot: Print Options",
			  0);

  print_panel = xv_get(print_popup, FRAME_CMD_PANEL, 0);

  init_print_panel(print_panel);
  window_fit(print_popup);
}


/*
 * Call the notifier to do a timed screendump
 */
void
start_timer()
{
    /* setup the timer */
    tv.it_interval.tv_usec = 0;
    tv.it_interval.tv_sec = 1;
    tv.it_value = tv.it_interval;
    delay_count = snapshot_delay;
    
    /* register callback with the notifier */
    notify_set_itimer_func(&handle, time_delay, ITIMER_REAL, &tv, 0);
}


/*
 * Call-back proc registered with the notifier to provide a
 * time-delayed screendump.
 */
Notify_value
time_delay()
{
    static struct timeval stall = {0, 50000};
    int bells = 5;
    
    if (delay_count > 0) {
                       	 /* just ring the keyboard bell */
	if(xv_get(snap_bell_item, PANEL_VALUE))
		win_bell(snapshot_frame, stall, 0);
        delay_count--;

    } else {
                                /* disable the timer */
        notify_set_itimer_func(&handle, time_delay, ITIMER_REAL, NULL, 0);
                                /* screendump pending, ring more frequently */
        while (bells > 0) {
                select(0, 0, 0, 0, &stall);        /* pause between bells */

		bells--;
		if(xv_get(snap_bell_item, PANEL_VALUE))
			win_bell(snapshot_frame, stall, 0);
        }
        copyrect();  	/* complete the screendump */
    }

    return NOTIFY_DONE;
}
