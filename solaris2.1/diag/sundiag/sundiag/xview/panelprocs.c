#ifndef lint
static	char sccsid[] = "@(#)panelprocs.c 2.43 92/08/14 Copyright Sun Micro";
#endif

/*
 * Copyright (c) 1987 by Sun Microsystems, Inc.
 */

#include "sundiag.h"
#include <sys/stat.h>
#ifdef SVR4
#include <dirent.h>
#else
#include <sys/dir.h>
#endif  SVR4
#include <sys/file.h>
#include <fcntl.h>
#ifdef   SVR4
#include <unistd.h>
#include <sys/termios.h>
#else
#include <vfork.h>
#endif   SVR4
#include "struct.h"
#include "procs.h"
#include "sundiag_msg.h"
#include "../../lib/include/libonline.h"

int  running=IDLE;			/* to keep the system status */
int  selection_flag=TRUE;
int  log_choice;
int  current_selection=0;
char *prp_path = "/var/adm/sundiaglog/sundiag.prp" ;

extern int errno ;
extern char *sys_errlist[];

#ifndef SVR4
extern	char *malloc();
#endif SVR4
extern char *strcpy();
#ifndef SVR4
extern char *sprintf();
#endif
extern FILE *fopen();
extern time_t	time();
extern Panel_item	test_item;			/* defined in panel.c */

/* forward references */
extern frame_destroy_proc();
extern load_option_files();
extern store_option_files();
extern list_option_files();
extern remove_option_files();
extern Menu list_option_files_menu_proc(); 
extern list_option_files_menu(); 
extern Menu list_option_files_menu_create(); 
void list_option_files_menu_notify(); 

static Frame display_frame=NULL;
static Textsw display_sw=NULL;
static Textsw_status status; 
static char *cur_logname=" ";
static Frame of_frame=NULL;
static Panel of_panel;
static Panel_item	core_item;
static Panel_item	single_item;
static Panel_item	quick_item;
static Panel_item	verbose_item;
static Panel_item	trace_item;
static Panel_item	auto_item;
static Panel_item	run_error_item;
static Panel_item	max_passes_item;
static Panel_item	max_errors_item;
static Panel_item	max_tests_item;
static Panel_item	email_item;
static Panel_item	address_item;
static Panel_item	log_period_item;
static Panel_item	printer_name_item;
static Panel_item 	log_file_item;
static Panel_item 	of_fname_item;
static Panel_item	instance_item;
static Panel_item	scale_pam_item;
static Panel_item	nonscale_pam_item;
static Frame		o_frame=NULL;
static Frame		log_frame=NULL;
static Panel		o_panel;
static Panel		log_panel;
static int		new_instances;
static int		new_scale_pam, new_nonscale_pam;
static int		previous_scale_pam, previous_nonscale_pam;

/******************************************************************************
 * Grays out the image of the button on the screen.			      *
 * Input: ip, the handle of the button to be grayed.			      *
 ******************************************************************************/
static	gray_button(ip)
Panel_item	ip;
{
   /* gray out the button label */
   xv_set(ip, PANEL_INACTIVE, TRUE, NULL);
}

/******************************************************************************
 * Grays out all the buttons which are not accessible while the tests are     *
 * running(i.e. the System status is "testing").			      *
 ******************************************************************************/
static	gray_all_buttons()
{
  gray_button(ttime_item);
  gray_button(options_item);
  gray_button(option_files_item);
  if (!has_sbus())
      gray_button(eeprom_item);
}

/******************************************************************************
 * Un-grays all the buttons which are not accessible while the tests are      *
 * running(i.e. the System status is "testing").			      *
 ******************************************************************************/
light_all_buttons()
{
  xv_set(ttime_item, PANEL_INACTIVE, FALSE, NULL);
  xv_set(options_item, PANEL_INACTIVE, FALSE, NULL);
  xv_set(option_files_item, PANEL_INACTIVE, FALSE, NULL);
  if (!has_sbus())
    xv_set(eeprom_item, PANEL_INACTIVE, FALSE, NULL);
}

/******************************************************************************
 * Notify procedure for "Start Tests" button.				      *
 ******************************************************************************/
extern	int	fb_delay;		/* defined in tests.c */

start_proc()
{
  disable_batch();      /* disable batch processing for now */
  if (running != IDLE)
  {
    (void)confirm("Already started testing!", TRUE);
    return;
  }

  init_vmem();		/* initialize initial free swap space, init_vmem_free */
  fb_delay = 0;		/* initialize the frame buffer delay */
  chk_semph();
  time_display();	/* redisplay the "Elapsed Time" */
  last_elapse = (long)time((time_t *)0);  /* get the current time of the day */
  running = GO;
  status_display();

  logmsg(start_all_info, 1, START_ALL_INFO); /* *** start all tests *** */
  log_status();	/* also log current status to information file */

  if (tty_mode) return;	/* that's it for TTY mode */

  if (o_frame != NULL)	/* close the system option popup if it was opened */
    frame_destroy_proc(o_frame);
  if (of_frame != NULL)	/* close the option file popup if it was opened */
    frame_destroy_proc(of_frame);

  (void)xv_set(test_item, 
    PANEL_LABEL_STRING, "     Stop     ",
    PANEL_NOTIFY_PROC, stop_proc, 0);

  (void) xv_set(reset_item,
    PANEL_LABEL_STRING, "   Suspend    ",
    PANEL_NOTIFY_PROC, suspend_proc, 0);

  gray_all_buttons();	/* Gray out the unaccessible buttons */
}
 
/******************************************************************************
 * Notify procedure for "Stop Tests" button.				      *
 ******************************************************************************/
stop_proc()
{
  if (running == GO || running == SUSPEND)
    disable_batch();      /* disable batch processing for now */
  else if (running != KILL)
  {
    (void)confirm("No tests are running!", TRUE);
    return;
  }

  if (running == GO)
  {
    elapse_count += (int)time((time_t *)0) - last_elapse;
				/* increment the elapsed seconds */
    (void)time_display();	/* display elapse time on status subwindow */
  }

  kill_all_tests();	/* kill all tests before quiting */

  status_display();
  logmsg(stop_all_info, 1, STOP_ALL_INFO); /* *** Stop all tests *** */
}
 
/******************************************************************************
 * Notify procedure for "Reset" button.					      *
 * Note: the "Reset" button will be disabled when tests are running.	      *
 ******************************************************************************/
reset_proc()
{
  int	test_id;

  if (running != IDLE)
  {
    (void)confirm("Can't reset while running tests!", TRUE);
    return;
  }

  for (test_id=0; test_id != exist_tests; ++test_id)
  {
    tests[test_id]->pass = 0;
    tests[test_id]->error = 0;
  }

  logmsg(reset_pecount_info, 1, RESET_PECOUNT_INFO); 
				/* *** Reset pass/error counts *** */

  elapse_count = 0;		/* also reset the elaspse counter */
  time_display();		/* update it on screen too */
  print_status();		/* refresh the status */
}

/******************************************************************************
 * log_print(), prints the specified log file.				      *
 ******************************************************************************/
static	int	lpr_object;
static	int	*lpr_handle = &lpr_object;
/*ARGSUSED*/
static	void	log_print(filename)
char	*filename;
{
  char	buff[162];
  int	pid;

  (void)sprintf(buff, "fold %s | lpr -p -P%s -T %s",
				filename, printer_name, filename);

  if ((pid=vfork()) == 0)		/* child */
  {
    (void)execl("/bin/csh", "csh", "-c", buff, (char *)0);
    _exit(127);
  }

  if (pid != -1)			/* succeeded */
    (void)notify_set_wait3_func((Notify_client)lpr_handle,
			notify_default_wait3, pid);
}

/******************************************************************************
 * Notify procedure for "Log Files" button.				      *
 ******************************************************************************/
static display_log_proc();
static remove_log_proc();
static print_log_proc();

log_files_proc()
{
  char  tmp1[12];
  char	tmp2[12];
  char	tmp3[12];
  int	which_row=1;

	/* repaint the system log files popup */
	if (log_frame != NULL)
	  return(NOTIFY_DONE);		/* already up */

	log_frame = xv_create(sundiag_frame, FRAME_CMD,
	    FRAME_CMD_PUSHPIN_IN, TRUE,
	    FRAME_SHOW_LABEL,	TRUE,
	    XV_LABEL,	"Log Files Menu",
	    WIN_X,	(int)((STATUS_WIDTH+PERFMON_WIDTH)*frame_width)+8,
	    WIN_Y,	28,
            FRAME_DONE_PROC, frame_destroy_proc, 
	    0);

	log_panel = (Panel)xv_get(log_frame, FRAME_CMD_PANEL);
	
	if ( prp_avail() == 0 )
	    log_file_item = xv_create(log_panel, PANEL_CHOICE,
            PANEL_LABEL_STRING,         "Log File:",
            PANEL_LABEL_BOLD,         	TRUE,
	    PANEL_CHOICE_STRINGS,	"Error","Information","Unix Msgs","POST Msgs",0,
            PANEL_VALUE,                log_choice,
            PANEL_VALUE_X,              xv_col(log_panel, 10),
            XV_Y,                	xv_row(log_panel, which_row++),
	    XV_HELP_DATA,		"sundiag:LogFilesItem",
            0);
	else

	    log_file_item = xv_create(log_panel, PANEL_CHOICE,
            PANEL_LABEL_STRING,         "Log File:",
            PANEL_LABEL_BOLD,           TRUE,
            PANEL_CHOICE_STRINGS,       "Error", "Information", "Unix Msgs", 0,
            PANEL_VALUE,                log_choice,
            PANEL_VALUE_X,              xv_col(log_panel, 10),
            XV_Y,                       xv_row(log_panel, which_row++),
            XV_HELP_DATA,               "sundiag:LogFilesItem",
            0);

	(void) xv_create(log_panel, PANEL_BUTTON,
	    PANEL_LABEL_STRING,		"Display",
            XV_X,              		xv_col(log_panel, 3),
            XV_Y,                	xv_row(log_panel, 3),
	    PANEL_NOTIFY_PROC,		display_log_proc,
	    XV_HELP_DATA,		"sundiag:DisplayLogItem",
            NULL);

	(void) xv_create(log_panel, PANEL_BUTTON,
	    PANEL_LABEL_STRING,		"Remove",
	    PANEL_NOTIFY_PROC,		remove_log_proc,
	    XV_HELP_DATA,		"sundiag:RemoveLogItem",
            NULL);

	(void) xv_create(log_panel, PANEL_BUTTON,
	    PANEL_LABEL_STRING,		"Print",
	    PANEL_NOTIFY_PROC,		print_log_proc,
	    XV_HELP_DATA,		"sundiag:PrintLogItem",
            NULL);

	window_fit(log_panel);
	window_fit(log_frame);
        (void)xv_set(log_frame, XV_SHOW, TRUE, 0);
}

/******************************************************************************
 * Notify procedure for "Display Log Files" button.			      *
 ******************************************************************************/
static	char	*unix_msg="/var/adm/messages";
static	char	*unix_msg1="/var/adm/messages.0";
static	char	*unix_msg2="/var/adm/messages.1";
static	char	*unix_tmp_msg="/tmp/unix.msg";
static	display_log();	/* forward reference */
static	append_text();	/* forward reference */
static
display_log_proc()
{
  int	log_file_action;
  FILE	*tmp;

	log_choice = (int)xv_get(log_file_item, PANEL_VALUE);
	switch(log_choice) {
		case 0: 		/* error log file */
			display_log(error_file);
		    	cur_logname = error_file;
		    	(void)xv_set(display_frame, XV_LABEL,
				cur_logname, XV_SHOW, TRUE, 0);
			break;
		case 1: 		/* Info log file */
		    	display_log(info_file);
		    	cur_logname = info_file;
		    	(void)xv_set(display_frame, XV_LABEL,
				cur_logname, XV_SHOW, TRUE, 0);
			break;
		case 2: 		/* Unix msg log file */
		    	if (access(unix_msg, F_OK) != 0)	/* not exist */
		      	  if ((tmp=fopen(unix_msg, "a")) != NULL)
			    (void)fclose(tmp);			/* create it */
		    	display_log(unix_msg);
		    	cur_logname = unix_msg;

		    	(void)xv_set(display_sw,
				TEXTSW_INSERTION_POINT, 0, 0);
		    	(void)xv_set(display_sw,
				TEXTSW_INSERT_FROM_FILE, unix_msg2,
				TEXTSW_INSERT_FROM_FILE, unix_msg1, 0);
		    	(void)unlink(unix_tmp_msg);
		    	(void)textsw_store_file(display_sw, unix_tmp_msg, 0, 0);
		    	(void)unlink(unix_tmp_msg);
		    	(void)xv_set(display_frame, XV_LABEL,
				unix_tmp_msg, XV_SHOW, TRUE, 0);
			break;
		case 3:                 /* POST report */
                        display_log(prp_path);
                        cur_logname = prp_path ;
                        (void)xv_set(display_frame, XV_LABEL,
                                cur_logname, XV_SHOW, TRUE, 0);
                        break;
			   }
}

/******************************************************************************
 * Notify procedure for "Remove Log Files" button.			      *
 ******************************************************************************/
static
remove_log_proc()
{
  FILE	*tmp;
	log_choice = (int)xv_get(log_file_item, PANEL_VALUE);
	switch(log_choice) {
		case 0: 		/* error log file */
                    if (confirm_yes("OK to remove sundiag error logs?"))
		    {
			(void)fclose(error_fp);
			if (unlink(error_file) != 0)
			  perror("unlink(error_file)");
			error_fp = fopen(error_file, "a");

			if (strcmp(cur_logname, error_file) == 0)
			  (void)xv_set(display_sw, TEXTSW_FILE,
								error_file, 0);
			  /* reopen(in case it was opened now) */
			
		    }
			   break;
                case 1:			/* remove INFO log file */
                    if (confirm_yes("OK to remove sundiag information logs?"))
		    {
			(void)fclose(info_fp);
			if (unlink(info_file) != 0)
			  perror("unlink(info_file)");
			info_fp = fopen(info_file, "a");

			if (strcmp(cur_logname, info_file) == 0)
			  (void)xv_set((Frame)display_sw, TEXTSW_FILE,
								info_file, 0);
			  /* reopen(in case it was opened now) */
		    }
		    break;
                case 2:			/* remove UNIX log file */
                    if (confirm_yes("OK to remove Unix logs?"))
		    {
			(void)unlink(unix_msg1);
			(void)unlink(unix_msg2);
			(void)unlink(unix_tmp_msg);

			tmp = fopen(unix_msg, "w");
			fclose(tmp);

			if (strcmp(cur_logname, unix_msg) == 0)
			  (void)xv_set((Frame)display_sw, TEXTSW_FILE,
							unix_tmp_msg, 0);
			  /* reopen(in case it was opened now) */
		    }
		    break;
                case 3:			/* remove POST log file */
                    if (confirm_yes("OK to remove POST logs?"))
		    {
			unlink(prp_path);
			tmp = fopen(prp_path, "w");
			fclose(tmp);
			if (strcmp(cur_logname, prp_path) == 0)
			    xv_set((Frame)display_sw, TEXTSW_FILE,
							  prp_path, 0);
			/* reopen(in case it was opened now) */
		    }
		    break;
			   }	/* end switch */
}

/******************************************************************************
 * Notify procedure for "Print Log Files" button.			      *
 ******************************************************************************/
static
print_log_proc()
{
	log_choice = (int)xv_get(log_file_item, PANEL_VALUE);
	switch(log_choice) {
			case 0:		/* print ERROR log file */
		    	log_print(error_file);
		    	break;
			case 1:		/* print INFO log file */
		    	log_print(info_file);
		    	break;
			case 2:		/* print UNIX log file */
		    	log_print(unix_msg);
		    	break;
			case 3:		/* print UNIX log file */
		    	log_print(prp_path);
		    	break;
			   }
}

/******************************************************************************
 * Displays(shows) the specified log file in the popup text subwindow.	      *
 * Input: log_name, the name of the log file to be displayed.		      *
 ******************************************************************************/
static	display_log(log_name)
char *log_name;
{

	/* if the text subwindow was not created yet */
	if (display_sw == (Textsw)NULL)
	{
          display_frame = xv_create(sundiag_frame, FRAME_CMD,
	    FRAME_CMD_PUSHPIN_IN, TRUE,
	    FRAME_SHOW_LABEL,	TRUE,
	    WIN_WIDTH,		80,
	    /*
	    WIN_HEIGHT,		35,
	    */
	    WIN_HEIGHT,		40,
	    WIN_X,		(int)(STATUS_WIDTH*frame_width)+8,
	    WIN_Y,		28,
	    FRAME_CLOSED,	TRUE,
            0);

          display_sw = (Textsw)xv_create(display_frame, TEXTSW,
	    WIN_WIDTH,		xv_col(display_frame, 80),
	    WIN_HEIGHT,		xv_row(display_frame, 40),
	    0);

	  window_fit(display_sw);
	  window_fit(display_frame);
	}

	/* always reopen the file for TEXT subwindow */
        (void)xv_set(display_sw, TEXTSW_FILE, 	log_name,
	    TEXTSW_STATUS, 	&status,
	    TEXTSW_FIRST, 	0,
	    NULL);
}

/******************************************************************************
 * append_text(), appends the contents of the passed file into the TEXT	      *
 * subwindow(display_sw).						      *
 * input: the name of the file to be appended.				      *
 ******************************************************************************/
static	append_text(filename)
char *filename;
{
  int	fd, count;
  char	read_buf[514];

    if ((fd=open(filename, O_RDONLY)) == -1) return;

    (void)xv_set(display_sw, TEXTSW_INSERTION_POINT, TEXTSW_INFINITY, 0);

    while ((count=read(fd, read_buf, 512)) == 512)
      (void)textsw_insert(display_sw, read_buf, 512);

    if (count != 0)
      (void)textsw_insert(display_sw, read_buf, count);

    (void)close(fd);
}

/******************************************************************************
 * Notify procedure for "Option Files" button.				      *
 ******************************************************************************/
/*****	forward references *****/
static	done_option_files();

/*ARGSUSED*/
option_files_proc(item, event)
Panel_item item;
Event	   *event;
{
	Panel_item 	tmp_item;
	Menu		of_menu;

	if (running == GO) return(NOTIFY_DONE);
	/* not accessible when testing */

	if (of_frame != NULL)
	  return(NOTIFY_DONE);		/* already up */
	else of_frame = -1;		/* lock out the others */

	if (o_frame != NULL)
	  frame_destroy_proc(o_frame);	/* force system option to be updated */

	/* Create the Option Files abbreviated menu */
	of_menu = list_option_files_menu_create();

	of_frame = xv_create(sundiag_frame, FRAME_CMD,
	    FRAME_CMD_PUSHPIN_IN, TRUE,
	    FRAME_SHOW_LABEL,	TRUE,
	    XV_LABEL,	"Load/Store/Remove Option Files",
	    WIN_X,	(int)((STATUS_WIDTH+PERFMON_WIDTH)*frame_width)+8,
	    WIN_Y,	28,
            FRAME_DONE_PROC, done_option_files,
	    0);

	of_panel = (Panel)xv_get(of_frame, FRAME_CMD_PANEL);

	of_fname_item = xv_create(of_panel, PANEL_ABBREV_MENU_BUTTON,
	    PANEL_LABEL_STRING,		"Option File Name:",
	    XV_X,               	xv_col(of_panel, 0),
	    XV_Y,               	xv_row(of_panel, 1),
	    PANEL_ITEM_MENU,		of_menu,
	    PANEL_LABEL_BOLD,		TRUE,
	    XV_HELP_DATA,		"sundiag:OFFNameItem",
            0);

	of_fname_item = xv_create(of_panel, PANEL_TEXT,
	    XV_X,               	xv_col(of_panel, 23),
	    XV_Y,               	xv_row(of_panel, 1),
	    PANEL_VALUE_DISPLAY_LENGTH,	22,
	    XV_HELP_DATA,		"sundiag:OFFNameItem",
            0);
	(void)xv_set(of_fname_item, PANEL_VALUE, option_fname, 0);

	(void)xv_create(of_panel, PANEL_BUTTON,
     	    PANEL_LABEL_STRING, 	"Load", 
	    XV_X,               	xv_col(of_panel, 2),
	    XV_Y,               	xv_row(of_panel, 3),
	    PANEL_NOTIFY_PROC,		load_option_files,
	    XV_HELP_DATA,		"sundiag:OFFLoadItem",
	    0);

	(void)xv_create(of_panel, PANEL_BUTTON,
     	    PANEL_LABEL_STRING, 	"Store", 
	    PANEL_NOTIFY_PROC,		store_option_files,
	    XV_HELP_DATA,		"sundiag:OFFStoreItem",
	    0);

	(void)xv_create(of_panel, PANEL_BUTTON,
     	    PANEL_LABEL_STRING, 	"Remove", 
	    PANEL_NOTIFY_PROC,		remove_option_files,
	    XV_HELP_DATA,		"sundiag:OFFRemoveItem",
	    0);

	window_fit(of_panel);
	window_fit(of_frame);
        (void)xv_set(of_frame, XV_SHOW, TRUE, 0);
}

/******************************************************************************
 * Gets names of all files in the specified directory.			      *
 * Input: directory, the name of the directory to be searched.		      *
 * Output: pointer to the array of file names.				      *
 ******************************************************************************/
char **get_file_names(directory)
char *directory;
{
  static char *list[BUFSIZ+1];
  DIR *dirp;
#ifdef SVR4
  struct dirent *dp;
#else
  struct direct *dp;
#endif SVR4
  int i = 0;
         
  dirp = opendir(directory);
  if (dirp != NULL)
  {
        while (dp = readdir(dirp))
	{
            if ((strcmp(dp->d_name, ".") != 0) &&
            	(strcmp(dp->d_name, "..") != 0))
	    {
                list[i] = malloc((unsigned)strlen(dp->d_name)+4);
		(void)strcpy(list[i++], dp->d_name);
	    }
        }
    (void)closedir(dirp);
  }
  list[i] = NULL;
  return(list);
}

/******************************************************************************
 * Panel notify procedure for the "Load" button item in "Option Files"	      *
 * popup window.						              *
 ******************************************************************************/
load_option_files()
{
  char	*tmp;

  if (!tty_mode)
  {
    tmp = (char *)xv_get(of_fname_item, PANEL_VALUE);
    if (*tmp == '\0') return;	/* no file specified */
    (void)strcpy(option_fname, tmp);
  }

  (void)load_option(option_fname, 1);
}

/******************************************************************************
 * Panel notify procedure for the "Store" button item in "Option Files"	      *
 * popup window.						              *
 ******************************************************************************/
store_option_files()
{
  char	temp[82], *tmp;

  if (!tty_mode)
  {
    tmp = (char *)xv_get(of_fname_item, PANEL_VALUE);
    while (*tmp == ' ') ++tmp;	/* skip leading spaces */
    if (*tmp == '\0') return;	/* no file specified */

    (void)strcpy(option_fname, tmp);
  
    (void)sprintf(temp, "%s/%s", OPTION_DIR, option_fname);
    if (access(temp, F_OK) == 0)	/* the option file already exists */
      if (!confirm_yes("OK to reuse existing option file?")) return;
  }

  (void)store_option(option_fname);
}

/******************************************************************************
 * Create the "Option Files" menus to be used later			      *
 ******************************************************************************/
Menu list_option_files_menu_create()
{
  Menu	menu;

    /* Option Files Abbreviated Menu button menu  */
    menu = (Menu)xv_create(NULL, MENU, 
			MENU_GEN_PROC, 	list_option_files_menu_proc, 
			MENU_NCOLS, 	3, 
			0);
    return(menu);
}

/******************************************************************************
 * Menu Gen proc for "Option Files"					      *
 ******************************************************************************/
Menu list_option_files_menu_proc(of_menu, op) 
Menu	of_menu;
Menu_generate	op;
{
  int	i;
  char	**namelist, **keeplist;
  Menu_item	mi;

  switch (op) 
  {
    case MENU_DISPLAY:
	for( i= (int)xv_get(of_menu, MENU_NITEMS); i>0; i--)
	{
	  xv_set(of_menu, MENU_REMOVE, i, NULL);
	  xv_destroy(xv_get(of_menu, MENU_NTH_ITEM, i));
	}
					
    	namelist = get_file_names(OPTION_DIR);
    	keeplist = namelist;		/* keep the head pointer */

    	if (*namelist == NULL)
    	{
	  (void)xv_set(of_menu, MENU_NCOLS, 1, 0);
	  mi = (Menu_item)xv_create(NULL, MENUITEM, 
		MENU_STRING, "??? no option files", 
		MENU_RELEASE,
		0);

	  (void)xv_set(of_menu, MENU_APPEND_ITEM, mi, NULL);
	  (void)xv_set(of_fname_item, PANEL_VALUE, "", 0);

	  break;
    	}
    	else
    	{
          while (*namelist) 
      	  {
	    mi = (Menu_item)xv_create(NULL, MENUITEM, 
		MENU_STRING,
		(char *)strcpy((char *)malloc(strlen(*namelist)+2), *namelist),
		MENU_RELEASE, 
		MENU_RELEASE_IMAGE,
		0);

	    ++namelist;
	    (void)xv_set(of_menu, MENU_APPEND_ITEM, mi, 0);
          }
	  (void)xv_set(of_menu, MENU_NOTIFY_PROC, list_option_files_menu_notify);
	}

	namelist = keeplist;
	while (*namelist)
	  free(*namelist++);

	break;

    default:
	break;
  }
  return(of_menu);
}

/******************************************************************************
 * Menu Notify proc for "Option Files Menu"				      *
 ******************************************************************************/
void
list_option_files_menu_notify(of_menu, mi)
Menu 		of_menu;
Menu_item 	mi;
{
  (void)xv_set(of_fname_item, PANEL_VALUE, (char *)xv_get(mi, MENU_STRING), 0);
}

/******************************************************************************
 * Panel notify procedure for the "Remove" button item in "Option Files"      *
 * popup window.						              *
 ******************************************************************************/
remove_option_files()
{
  char	temp[82], *tmp;

  if (!tty_mode)
  {
    tmp = (char *)xv_get(of_fname_item, PANEL_VALUE);
    if (*tmp == '\0') return;	    /* no file specified */

    (void)sprintf(temp, "%s/%s", OPTION_DIR, tmp);

    if (access(temp, F_OK) == 0)    /* the specified option file does exist */
      if (confirm_yes("OK to remove sundiag option file?"))
        if (!unlink(temp))	    /* successful */
	  (void)xv_set(of_fname_item, PANEL_VALUE, "", 0);
  }
  else
  {
    (void)sprintf(temp, "%s/%s", OPTION_DIR, option_fname);
    if (unlink(temp))
      (void)confirm("The specified option file was not removed!", TRUE);
  }
}

/******************************************************************************
 * Panel notify procedure for the "Done" button item in "Option Files"	      *
 * popup window.						              *
 ******************************************************************************/
static done_option_files()
{
  (void)strcpy(option_fname, (char *)xv_get(of_fname_item, PANEL_VALUE)); 
  (void)xv_set(of_frame, FRAME_NO_CONFIRM, TRUE, 0);
  (void)xv_destroy_safe(of_frame);
  of_frame = NULL;
}

/******************************************************************************
 * Panel notify procedure for the "Instance per test" in the option popup.    *
 ******************************************************************************/
static	instance_item_proc(item, event)
Panel_item item;
Event	*event;
{
  int	value;

    new_instances = TRUE;

    value = (int)xv_get(item, PANEL_VALUE);

    if (value > max_instances)
    {
	if (event_is_button(event))
	  (void)xv_set(item, PANEL_VALUE, 1, 0);
	else
	  (void)xv_set(item, PANEL_VALUE, max_instances, 0);
    }
    else if (value < 1)
    {
	if (event_is_button(event))
	  (void)xv_set(item, PANEL_VALUE, max_instances, 0);
	else
	  (void)xv_set(item, PANEL_VALUE, 1, 0);
    }
}

/******************************************************************************
 * Panel notify procedure for the "Scalable PAM" in the option popup.	      *
 ******************************************************************************/
static	scale_item_proc(item, event)
Panel_item item;
Event	*event;
{
  int	value;

    new_scale_pam = TRUE;

    value = (int)xv_get(item, PANEL_VALUE);
    if (value == 0)		/* nothing selected */
	previous_scale_pam = 0;
    else
    {
	previous_scale_pam ^= value;
	(void)xv_set(item, PANEL_VALUE, previous_scale_pam, 0);
    }
}

/******************************************************************************
 * Panel notify procedure for the "Nonscalable PAM" in the option popup.      *
 ******************************************************************************/
static	nonscale_item_proc(item, event)
Panel_item item;
Event	*event;
{
  int	value;

    new_nonscale_pam = TRUE;

    value = (int)xv_get(item, PANEL_VALUE);

    if (value == 0)		/* nothing selected */
	previous_nonscale_pam = 0;
    else
    {
	previous_nonscale_pam ^= value;
	(void)xv_set(item, PANEL_VALUE, previous_nonscale_pam, 0);
    }
}

/******************************************************************************
 * Notify procedure for the "Options" button.				      *
 ******************************************************************************/
/***** global flag(switch) variables. *****/
int	core_file=0;	/* generate core files? */
int	single_pass=0;	/* single pass for all enabled tests? */
int	quick_test=0;	/* run tests with "q(uick)" option? */
int	verbose=0;	/* run tests in verbose mode? */
int	trace=0;	/* run tests in trace mode? */
int	auto_start=0;	/* automatically start testing when booted? */
int	run_error=0;	/* enable run_on_error mode? */
int	max_errors=1;	/* max. # of errors allowed if run_on_error enabled */
int	max_tests=2;	/* max. # of tests in a group */
int	log_period=0;	/* period(in minutes) to log the staus, or send email */
int	send_email=0;	/* automatically send mail on conditions */
int	max_sys_pass=0;	/* to keep maximum system pass count */
int	instance_no=0;	/* to keep the "instances per test" */
char	eaddress[52]="root";	/* to contain the email address */

char *pam_string[]=
{
  "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13",
  "14", "15", "16", "17", "18", "19", "20", "21", "22", "23", "24", "25", "26",
  "27", "28", "29", "30", "31", NULL, NULL
};

/***** forward references *****/
static option_done_proc();
static option_default_proc();

/*ARGSUSED*/
options_proc()
{
  char  tmp1[12];
  char	tmp2[12];
  char	tmp3[12];
  int	which_row=0, i;

	if (running == GO) return(NOTIFY_DONE);

	/* force repainting the system option popup */
	if (o_frame != NULL)
	  return(NOTIFY_DONE);		/* already up */
	else o_frame = -1;		/* lock out the others */

	/* o_frame & of_frame can't be up at the same time */
	if (of_frame != NULL)
	  frame_destroy_proc(of_frame);

	o_frame = xv_create(sundiag_frame, FRAME_CMD,
	    FRAME_SHOW_LABEL,	TRUE,
	    XV_LABEL,	"Set Sundiag Options",
#ifdef SVR4
	    WIN_X,	(int)((STATUS_WIDTH+PERFMON_WIDTH)*frame_width)-16,
#else SVR4
	    WIN_X,	(int)((STATUS_WIDTH+PERFMON_WIDTH)*frame_width)+8,
#endif SVR4
	    WIN_Y,	28,
            FRAME_DONE_PROC, frame_destroy_proc, 
	    0);

	o_panel = xv_get(o_frame, FRAME_CMD_PANEL);

	core_item = xv_create(o_panel, PANEL_CHOICE,
            PANEL_LABEL_STRING,         "Core Files:  ",
	    PANEL_CHOICE_STRINGS,	"Disable ", "Enable", 0,
	    PANEL_VALUE,		core_file,
            PANEL_VALUE_X,              xv_col(o_panel, 22),
            XV_Y,                	xv_row(o_panel, which_row++),
	    XV_HELP_DATA,		"sundiag:CoreItem",
            0);

	single_item = xv_create(o_panel, PANEL_CHOICE,
            PANEL_LABEL_STRING,         "Single Pass:  ",
	    PANEL_CHOICE_STRINGS,	"Disable ", "Enable", 0,
	    PANEL_VALUE,		single_pass,
            PANEL_VALUE_X,              xv_col(o_panel, 22),
            XV_Y,                	xv_row(o_panel, which_row++),
	    XV_HELP_DATA,		"sundiag:SinglePassItem",
            0);

	quick_item = xv_create(o_panel, PANEL_CHOICE,
            PANEL_LABEL_STRING,         "Quick Test:  ",
	    PANEL_CHOICE_STRINGS,	"Disable ", "Enable", 0,
	    PANEL_VALUE,		quick_test,
            PANEL_VALUE_X,              xv_col(o_panel, 22),
            XV_Y,                	xv_row(o_panel, which_row++),
	    XV_HELP_DATA,		"sundiag:QuickTestItem",
            0);

	verbose_item = xv_create(o_panel, PANEL_CHOICE,
            PANEL_LABEL_STRING,         "Verbose:  ",
	    PANEL_CHOICE_STRINGS,	"Disable ", "Enable", 0,
	    PANEL_VALUE,		verbose,
            PANEL_VALUE_X,              xv_col(o_panel, 22),
            XV_Y,                	xv_row(o_panel, which_row++),
	    XV_HELP_DATA,		"sundiag:VerboseItem",
            0);

	trace_item = xv_create(o_panel, PANEL_CHOICE,
            PANEL_LABEL_STRING,         "trace:  ",
	    PANEL_CHOICE_STRINGS,	"Disable ", "Enable", 0,
	    PANEL_VALUE,		trace,
            PANEL_VALUE_X,              xv_col(o_panel, 22),
            XV_Y,                	xv_row(o_panel, which_row++),
	    XV_HELP_DATA,		"sundiag:TraceItem",
            0);

	auto_item = xv_create(o_panel, PANEL_CHOICE,
            PANEL_LABEL_STRING,         "Auto Start:  ",
	    PANEL_CHOICE_STRINGS,	"Disable ", "Enable", 0,
	    PANEL_VALUE,		auto_start,
            PANEL_VALUE_X,              xv_col(o_panel, 22),
            XV_Y,                	xv_row(o_panel, which_row++),
	    XV_HELP_DATA,		"sundiag:AutoStartItem",
            0);

	run_error_item = xv_create(o_panel, PANEL_CHOICE,
            PANEL_LABEL_STRING,         "Run On Error:  ",
	    PANEL_CHOICE_STRINGS,	"Disable ", "Enable", 0,
	    PANEL_VALUE,		run_error,
            PANEL_VALUE_X,              xv_col(o_panel, 22),
            XV_Y,                	xv_row(o_panel, which_row++),
	    XV_HELP_DATA,		"sundiag:RunOnErrorItem",
            0);

	email_item = xv_create(o_panel, PANEL_CYCLE,
            PANEL_LABEL_STRING,         "Send Email:  ",
	    PANEL_CHOICE_STRINGS,
		"Disable", "On_Error", "Periodically", "Both", 0,
	    PANEL_VALUE,		send_email,
            PANEL_VALUE_X,              xv_col(o_panel, 22),
            XV_Y,                	xv_row(o_panel, which_row++),
	    XV_HELP_DATA,		"sundiag:SendEmailItem",
            0);

	(void)sprintf(tmp1, "%u", max_sys_pass);
	max_passes_item = xv_create(o_panel, PANEL_TEXT,
            PANEL_LABEL_STRING,         "Max. # of Passes:  ",
	    PANEL_VALUE,		tmp1,
	    PANEL_VALUE_DISPLAY_LENGTH,	5,
	    PANEL_VALUE_STORED_LENGTH,	5,
            PANEL_VALUE_X,              xv_col(o_panel, 22),
            XV_Y,                	xv_row(o_panel, which_row++),
	    XV_HELP_DATA,		"sundiag:MaxPassItem",
            0);

	(void)sprintf(tmp1, "%u", max_errors);
	max_errors_item = xv_create(o_panel, PANEL_TEXT,
            PANEL_LABEL_STRING,         "Max. # of Errors:  ",
	    PANEL_VALUE,		tmp1,
	    PANEL_VALUE_DISPLAY_LENGTH,	5,
	    PANEL_VALUE_STORED_LENGTH,	5,
            PANEL_VALUE_X,              xv_col(o_panel, 22),
            XV_Y,                	xv_row(o_panel, which_row++),
	    XV_HELP_DATA,		"sundiag:MaxErrorItem",
            0);

	(void)sprintf(tmp2, "%u", max_tests);
	max_tests_item = xv_create(o_panel, PANEL_TEXT,
            PANEL_LABEL_STRING,         "Concurrent Tests #:  ",
	    PANEL_VALUE,		tmp2,
	    PANEL_VALUE_DISPLAY_LENGTH,	5,
	    PANEL_VALUE_STORED_LENGTH,	5,
            PANEL_VALUE_X,              xv_col(o_panel, 22),
            XV_Y,                	xv_row(o_panel, which_row++),
	    XV_HELP_DATA,		"sundiag:ConcurrentTestItem",
            0);

	(void)sprintf(tmp3, "%u", log_period);
	log_period_item = xv_create(o_panel, PANEL_TEXT,
            PANEL_LABEL_STRING,         "Log/Email Period:  ",
	    PANEL_VALUE,		tmp3,
	    PANEL_VALUE_DISPLAY_LENGTH,	8,
	    PANEL_VALUE_STORED_LENGTH,	10,
            PANEL_VALUE_X,              xv_col(o_panel, 22),
            XV_Y,                	xv_row(o_panel, which_row++),
	    XV_HELP_DATA,		"sundiag:LogEmailItem",
            0);

	address_item = xv_create(o_panel, PANEL_TEXT,
            PANEL_LABEL_STRING,         "Email Address:  ",
	    PANEL_VALUE,		eaddress,
	    PANEL_VALUE_DISPLAY_LENGTH,	12,
	    PANEL_VALUE_STORED_LENGTH,	20,
            PANEL_VALUE_X,              xv_col(o_panel, 22),
            XV_Y,                	xv_row(o_panel, which_row++),
	    XV_HELP_DATA,		"sundiag:EmailAddressItem",
            0);

	printer_name_item = xv_create(o_panel, PANEL_TEXT,
            PANEL_LABEL_STRING,         "Printer Name:  ",
	    PANEL_VALUE,		printer_name,
	    PANEL_VALUE_DISPLAY_LENGTH,	12,
	    PANEL_VALUE_STORED_LENGTH,	20,
            PANEL_VALUE_X,              xv_col(o_panel, 22),
            XV_Y,                	xv_row(o_panel, which_row++),
	    XV_HELP_DATA,		"sundiag:PrinterNameItem",
            0);

	if (instance_no == 0) instance_no = number_processors;
	new_instances = FALSE;	/* to keep track of whether change is needed */
	instance_item= xv_create(o_panel, PANEL_NUMERIC_TEXT,
	    PANEL_LABEL_STRING,     	"Instances per test:  ",
	    PANEL_VALUE_DISPLAY_LENGTH, 3,
	    PANEL_VALUE_STORED_LENGTH,  3,
	    PANEL_VALUE,  		instance_no,
	    PANEL_MIN_VALUE,  		0,
	    PANEL_MAX_VALUE,  		99,
	    PANEL_NOTIFY_LEVEL,		PANEL_SPECIFIED,
	    PANEL_NOTIFY_STRING,	"\n\r\t\033",
	    PANEL_NOTIFY_PROC,		instance_item_proc,
            PANEL_VALUE_X,              xv_col(o_panel, 22),
	    XV_Y,			xv_row(o_panel, which_row++),
	    XV_HELP_DATA,		"sundiag:InstanceItem",
	    0);

	if (number_processors > 1)
	{
	  new_scale_pam = FALSE;
	  new_nonscale_pam = FALSE;
	  scale_pam_item = xv_create(o_panel, PANEL_CHECK_BOX,
	    PANEL_LABEL_STRING,		"PAM(scalable):  ",
	    PANEL_LAYOUT,		PANEL_HORIZONTAL,
	    PANEL_CHOICE_NCOLS,		5,
	    PANEL_CHOOSE_ONE,		FALSE,
	    PANEL_NOTIFY_PROC,		scale_item_proc,
            PANEL_VALUE_X,              xv_col(o_panel, 22),
	    XV_Y,			xv_row(o_panel, which_row++),
	    XV_HELP_DATA,		"sundiag:ScalePamItem",
	    0);
	  which_row += (number_processors-1)/5;

	  nonscale_pam_item = xv_create(o_panel, PANEL_CHECK_BOX,
	    PANEL_LABEL_STRING,		"PAM(non-scalable):  ",
	    PANEL_LAYOUT,		PANEL_HORIZONTAL,
	    PANEL_CHOICE_NCOLS,		5,
	    PANEL_CHOOSE_ONE,		FALSE,
	    PANEL_NOTIFY_PROC,		nonscale_item_proc,
            PANEL_VALUE_X,              xv_col(o_panel, 22),
	    XV_Y,			xv_row(o_panel, which_row++),
	    XV_HELP_DATA,		"sundiag:NonscalePamItem",
	    0);
	  which_row += (number_processors-1)/5;

	  for (i = 0; i < number_processors; ++i)
	  {
	    (void)xv_set(scale_pam_item,PANEL_CHOICE_STRING,i,pam_string[i], 0);
	    (void)xv_set(nonscale_pam_item,PANEL_CHOICE_STRING,
						i,pam_string[i],0);
	  }

	  (void)xv_set(scale_pam_item, PANEL_VALUE, 0, 0);
	  (void)xv_set(nonscale_pam_item, PANEL_VALUE, 0, 0);
	  previous_scale_pam = 0;
	  previous_nonscale_pam = 0;
	}

	(void)xv_create(o_panel, PANEL_BUTTON,
      	    PANEL_LABEL_STRING, 	"Reset",
            XV_X,               	xv_col(o_panel, 10),
            XV_Y,                	xv_row(o_panel, which_row),
	    PANEL_NOTIFY_PROC,		option_default_proc,
	    XV_HELP_DATA,		"sundiag:SetOptionsResetItem",
	    0);

	(void)xv_create(o_panel, PANEL_BUTTON,
            PANEL_LABEL_STRING,         "Apply", 
	    PANEL_NOTIFY_PROC,		option_done_proc,
	    XV_HELP_DATA,		"sundiag:SetOptionsApplyItem",
	    0);

	window_fit(o_panel);
        
	window_fit(o_frame);
        (void)xv_set(o_frame, XV_SHOW, TRUE, 0);
}

/******************************************************************************
 * Panel notify procedure for the "defualt" button item in "System Options"   *
 * popup subwindow.							      *
 ******************************************************************************/
static option_default_proc()
{
  char	*tmp, *getenv(), buff[16];

  (void)xv_set(core_item, PANEL_VALUE, 0, 0);
  (void)xv_set(single_item, PANEL_VALUE, 0, 0);
  (void)xv_set(quick_item, PANEL_VALUE, 0, 0);
  (void)xv_set(verbose_item, PANEL_VALUE, 0, 0);
  (void)xv_set(trace_item, PANEL_VALUE, 0, 0);
  (void)xv_set(auto_item, PANEL_VALUE, 0, 0);
  (void)xv_set(run_error_item, PANEL_VALUE, 0, 0);
  (void)xv_set(max_passes_item, PANEL_VALUE, "0", 0);
  (void)xv_set(max_errors_item, PANEL_VALUE, "1", 0);
  sprintf(buff, "%d", number_processors*2);
  (void)xv_set(max_tests_item, PANEL_VALUE, buff, 0);
  (void)xv_set(email_item, PANEL_VALUE, 0, 0);
  (void)xv_set(log_period_item, PANEL_VALUE, "0", 0);
  (void)xv_set(address_item, PANEL_VALUE, "root", 0);
  (void)xv_set(printer_name_item, PANEL_VALUE,
	(tmp=getenv("PRINTER"))!=NULL?tmp:"lp", 0);
  (void)xv_set(instance_item, PANEL_VALUE, number_processors, 0);
  new_instances = TRUE;
  if (number_processors > 1)
  {
    new_scale_pam = TRUE;
    new_nonscale_pam = TRUE;
    (void)xv_set(scale_pam_item, PANEL_VALUE, 0, 0);
    (void)xv_set(nonscale_pam_item,PANEL_VALUE, 0,0);
    previous_scale_pam = 0;
    previous_nonscale_pam = 0;
  }

  if ((int)xv_get(o_frame, FRAME_CMD_PUSHPIN_IN) == FALSE)
    option_done_proc();			/* set it permanently */
}

/******************************************************************************
 * Panel notify procedure for the "Done" button item in "System Options"      *
 * popup subwindow.							      *
 ******************************************************************************/
static option_done_proc()
{
  int	pam, i;

  core_file = (int)xv_get(core_item, PANEL_VALUE);
  single_pass = (int)xv_get(single_item, PANEL_VALUE);
  quick_test = (int)xv_get(quick_item, PANEL_VALUE);
  verbose = (int)xv_get(verbose_item, PANEL_VALUE);
  trace = (int)xv_get(trace_item, PANEL_VALUE);
  auto_start = (int)xv_get(auto_item, PANEL_VALUE);
  run_error = (int)xv_get(run_error_item, PANEL_VALUE);
  max_sys_pass = atoi((char *)xv_get((Xv_object)max_passes_item, PANEL_VALUE));
  max_errors = atoi((char *)xv_get((Xv_object)max_errors_item, PANEL_VALUE));
  max_tests = atoi((char *)xv_get((Xv_object)max_tests_item, PANEL_VALUE));
  send_email = (int)xv_get(email_item, PANEL_VALUE);
  log_period = atoi((char *)xv_get((Xv_object)log_period_item, PANEL_VALUE));
  (void)strcpy(eaddress,(char *)xv_get((Xv_object)address_item, PANEL_VALUE));
  (void)strcpy(printer_name,(char *)xv_get((Xv_object)printer_name_item,
								PANEL_VALUE));

  set_max_tests(max_tests);	/* set the max. # of tests per group */

  if (number_processors > 1)
  {
    if (new_scale_pam)			/* was modified */
    {
      pam = (int)xv_get(scale_pam_item, PANEL_VALUE);
      for (i=0; i != exist_tests; ++i)
        if (tests[i]->scalable)
	  tests[i]->pam = pam;
    }

    if (new_nonscale_pam)		/* was modified */
    {
      pam = (int)xv_get(nonscale_pam_item, PANEL_VALUE);
      for (i=0; i != exist_tests; ++i)
        if (!tests[i]->scalable)
	  tests[i]->pam = pam;
    }
  }

  i = (int)xv_get(instance_item, PANEL_VALUE);
  if (new_instances || i != instance_no)
  {
    instance_no = i;
    if (instance_no > max_instances) instance_no = max_instances;
    else if (instance_no < 1) instance_no = 1;
    (void)xv_set(instance_item, PANEL_VALUE, instance_no, 0);

    for (i=0; i != exist_tests; ++i)
      if (tests[i]->scalable)
	tests[i]->all_inst = instance_no;
    print_status();
  }

  if ((int)xv_get(o_frame, FRAME_CMD_PUSHPIN_IN) == FALSE)
    frame_destroy_proc(o_frame);		/* set it permanently */
}

/******************************************************************************
 * Notify procedure for the "Print Screen" button.			      *
 ******************************************************************************/
static	int	fork_object;
static	int	*fork_handle = &fork_object;
/*ARGSUSED*/
pscrn_proc()
{
  char	buff[162];
  int	pid;

  (void)sprintf(buff, "./diagscrnprnt %s",printer_name);

  if ((pid=vfork()) == 0)		/* child */
  {
    (void)execl("/bin/csh", "csh", "-c", buff, (char *)0);
    _exit(127);
  }

  if (pid != -1)			/* succeeded */
    (void)notify_set_wait3_func((Notify_client)fork_handle,
			notify_default_wait3, pid);
}

/******************************************************************************
 * Notify procedure for the "Suspend" button.				      *
 ******************************************************************************/
/*ARGSUSED*/
suspend_proc()
{
  int	test_id;

  disable_batch();      /* disable batch processing for now */
  if (running != GO)
  {
    (void)confirm("Can't suspend unless tests are running!", TRUE);
    return;
  }

  running = SUSPEND;

  for (test_id=0; test_id != exist_tests; ++test_id)
  {
    if (tests[test_id]->pid != 0)	/* it is running */
	(void)kill(tests[test_id]->pid, SIGSTOP);
  }

  elapse_count += (int)time((time_t *)0) - last_elapse;
				/* increment the elapsed seconds */
  (void)time_display();		/* display elapse time on status subwindow */

  if (!tty_mode)
  {
    (void)xv_set(reset_item,
      PANEL_LABEL_STRING, "   Resume     ",
      PANEL_NOTIFY_PROC, resume_proc, 0);

    light_all_buttons();
  }

  status_display();
}

/******************************************************************************
 * Notify procedure for the "Resume" button.				      *
 ******************************************************************************/
/*ARGSUSED*/
resume_proc()
{
  int	test_id;

  disable_batch();      /* disable batch processing for now */
  if (running != SUSPEND)
  {
    (void)confirm("Can't resume unless tests are suspended!", TRUE);
    return;
  }

  for (test_id=0; test_id != exist_tests; ++test_id)
  {
    if (tests[test_id]->pid != 0)	/* it is loaded */
	(void)kill(tests[test_id]->pid, SIGCONT);
  }

  last_elapse = (int)time((time_t *)0);	/* get current time of the day */
  running = GO;

  if (!tty_mode)
  {
    	
    if (o_frame != NULL)  /* close the system option popup if it was opened */
      frame_destroy_proc(o_frame);
    if (of_frame != NULL) /* close the option file popup if it was opened */
      frame_destroy_proc(of_frame);

    (void)xv_set(reset_item,
      PANEL_LABEL_STRING, "   Suspend    ",
      PANEL_NOTIFY_PROC, suspend_proc, 0);

    gray_all_buttons();
  }

  status_display();
}

/******************************************************************************
 * Notify procedure for the "Quit" button.				      *
 ******************************************************************************/
quit_proc()
{
	(void) xv_set(sundiag_frame, WIN_ALARM, TRUE, 0); /* beep for confirm quit */
        (void) xv_destroy_safe(sundiag_frame);	/* quit sundiag */
}

/******************************************************************************
 * Notify procedure for the "Intervention" cycle.			      *
 ******************************************************************************/
/***** global variables *****/
int	intervention=0;

/*ARGSUSED*/
interven_proc(item, value, event)
Panel_item item;
int	value;
Event	*event;
{
  int	test_id, group_id, id;
  int	update_flag=0;

  intervention = value;
  if (tty_mode)
    tty_int_sel();

  if (intervention)			/* enable the intervention mode */
  {
      for (test_id=0; test_id != exist_tests; ++test_id)
        if (tests[test_id]->type == 2)
	{
	  tests[test_id]->type = 12;		/* enable the tests */
	  if (tests[test_id]->enable)
	  {
	    if (tests[test_id]->my_inst == 1)
	    {
	      if (!tty_mode)
	      {
	        (void)xv_set(groups[tests[test_id]->group].select,
				PANEL_TOGGLE_VALUE, 0, TRUE, 0);
	        (void)xv_set(tests[test_id]->select,
				PANEL_TOGGLE_VALUE, 0, TRUE, 0);
	        (void)xv_set(select_item, PANEL_FEEDBACK, PANEL_NONE, 0);
		/* no slection mark */
	      }
	      else
		display_enable(test_id, TRUE);

	      selection_flag = FALSE;
	    }
	    update_flag = 1;
	  }
	}
  }
  else
  {
      for (test_id=0; test_id != exist_tests; ++test_id)
        if (tests[test_id]->type == 12)
	{
	  tests[test_id]->type = 2;		/* disable the tests */
	  if (tests[test_id]->pid != 0)		/* test is currently running */
	    (void)kill(tests[test_id]->pid, SIGINT);	/* kill it */

	  if (tests[test_id]->enable)
	  {
	    if (tests[test_id]->my_inst == 1)
	      if (!tty_mode)
	        (void)xv_set(tests[test_id]->select,
		  	PANEL_TOGGLE_VALUE, 0, FALSE, 0);
	      else
		display_enable(test_id, FALSE);

	    update_flag = 1;

	    group_id = tests[test_id]->group;
	    id = groups[group_id].first;
	    for (; id != exist_tests; ++id)
  	    {
		if (tests[id]->group != group_id) /* none was enabled */
		  if (!tty_mode)
		    (void)xv_set(groups[group_id].select,
				PANEL_TOGGLE_VALUE, 0, FALSE, 0);

		if (tests[id]->enable && tests[id]->type != 2)
				/* at least one is enabled */
		  break;				/* done */
	    }
	    if (id == exist_tests)		/* none was enabled */
		(void)xv_set(groups[group_id].select,
                                PANEL_TOGGLE_VALUE, 0, FALSE, 0);
	  }
	}
  }

  if (!ats_nohost)
      (void)xv_set(mode_item, PANEL_VALUE, intervention, 0);
  /* update the cycle on the screen too */

  if (update_flag)
    print_status();	/* update status panel also */
}

/******************************************************************************
 * Notify procedure for the "Test selections" toggle.			      *
 ******************************************************************************/
/***** global variables *****/
int	select_value=SEL_DEF;		/* default to Default(SEL_DEF) */

/*ARGSUSED*/
select_proc(item, value, event)
Panel_item item;
int	value;
Event	*event;
{
  int	test_id, group_id;
  int	tmp;

  select_value = value;

  if (!tty_mode)
  {
    if (option_frame != NULL)	/* destroy the popup test option frame */
      frame_destroy_proc(option_frame);
    (void)xv_set(select_item, PANEL_FEEDBACK, PANEL_INVERTED, 0);
  }
  else
    tty_int_sel();		/* update the control panel */

  selection_flag = TRUE;

  switch (value)
  {
    case SEL_DEF:
	/* disable all the tests first */
	group_id = -1;		/* initialize the id(to flag the first group) */
	for (test_id=0; test_id != exist_tests; ++test_id)
	{
	    if (tests[test_id]->type == 2)
		continue;	/* skip this */

	    if (group_id != tests[test_id]->group)  /* clear the group too */
	    {
		group_id = tests[test_id]->group;	/* save it for next */
		groups[group_id].enable = FALSE;
		if (!tty_mode)
		  (void)xv_set(groups[group_id].select, PANEL_TOGGLE_VALUE,
						0, FALSE, 0);
	    }

	    tests[test_id]->enable = FALSE;
	    if (tests[test_id]->my_inst == 1)
	    {
	      if (!tty_mode)
	        (void)xv_set(tests[test_id]->select, PANEL_TOGGLE_VALUE,
						0, FALSE, 0);
	      else
	        display_enable(test_id, FALSE);
	    }
	}

	for (test_id=0; test_id != exist_tests; ++test_id)
	{
	  if (tests[test_id]->type == 0)	/* this is a default test */
	  {
	    group_id = tests[test_id]->group;
	    if (!groups[group_id].enable)
	    {
		groups[group_id].enable = TRUE;
		if (!tty_mode)
		  (void)xv_set(groups[group_id].select, PANEL_TOGGLE_VALUE,
						0, TRUE, 0);
	    }
	    tests[test_id]->enable = TRUE;

	    if (tests[test_id]->my_inst == 1)
	    {
	      if (!tty_mode)
	        (void)xv_set(tests[test_id]->select, PANEL_TOGGLE_VALUE,
						0, TRUE, 0);
	      else
		display_enable(test_id, TRUE);
	    }
	  }
	}

	if (running == GO)
	{
	  for (test_id=0; test_id != exist_tests; ++test_id)
	    if ((!tests[test_id]->enable) && tests[test_id]->pid != 0) 
		(void)kill(tests[test_id]->pid, SIGINT);
	}

	print_status();
	break;

    case SEL_NON:
	group_id = -1;		/* initialize the id(to flag the first group) */
	for (test_id=0; test_id != exist_tests; ++test_id)
	{
	    if (tests[test_id]->type == 2)
		continue;	/* skip this */

	    if (group_id != tests[test_id]->group)  /* clear the group too */
	    {
		group_id = tests[test_id]->group;	/* save it for next */
		groups[group_id].enable = FALSE;
		if (!tty_mode)
		  (void)xv_set(groups[group_id].select, PANEL_TOGGLE_VALUE,
						0, FALSE, 0);
	    }
	    tests[test_id]->enable = FALSE;
	    if (tests[test_id]->my_inst == 1)
	    {
	      if (!tty_mode)
	        (void)xv_set(tests[test_id]->select, PANEL_TOGGLE_VALUE,
						0, FALSE, 0);
	      else
	        display_enable(test_id, FALSE);
	    }

	    if (tests[test_id]->pid != 0)
		(void)kill(tests[test_id]->pid, SIGINT);
	}

	print_status();
	break;

    case SEL_ALL:
	group_id = -1;		/* initialize the id(to flag the first group) */
	for (test_id=0; test_id != exist_tests; ++test_id)
	{
	    if (tests[test_id]->type == 2)
		continue;	/* skip this */

	    if (group_id != tests[test_id]->group)	/* set the group too */
	    {
		group_id = tests[test_id]->group;	/* save it for next */
		groups[group_id].enable = TRUE;
		if (!tty_mode)
		  (void)xv_set(groups[group_id].select, PANEL_TOGGLE_VALUE,
						0, TRUE, 0);
	    }
	    tests[test_id]->enable = TRUE;
	    if (tests[test_id]->my_inst == 1)
	    {
		  if (!tty_mode)
		    (void)xv_set(tests[test_id]->select, PANEL_TOGGLE_VALUE,
						0, TRUE, 0);
		  else
		    display_enable(test_id, TRUE);
	    }
	}

	print_status();		/* display them */
	break;

    default:
	break;
  }
}

/******************************************************************************
 * Destroys the frame without comfirmer, also is the FRAME_DONE_PROC for      *
 * some frames that like to be destroyed without confirmer.		      *
 * Input: done_frame, the handle of the frame to be destroyed.		      *
 ******************************************************************************/
frame_destroy_proc(done_frame)
Frame	done_frame;
{
  (void)xv_set(done_frame, FRAME_NO_CONFIRM, TRUE, 0);
  (void)xv_destroy_safe(done_frame);

  if (done_frame == o_frame) o_frame = NULL;
  else if (done_frame == option_frame) option_frame = NULL;
  else if (done_frame == of_frame) of_frame = NULL;
  else if (done_frame == log_frame) log_frame = NULL;
  else if (done_frame == ttime_frame) ttime_frame = NULL;
#ifndef SVR4
  else if (done_frame == eeprom_frame) eeprom_frame = NULL;
#endif SVR4
}

#include <sys/ipc.h>
#include <sys/sem.h>

#ifdef   SVR4
union semun {
        int             val;    /* value for SETVAL */
        struct semid_ds *buf;   /* buffer for IPC_STAT & IPC_SET */
        ushort          *array; /* array for GETALL & SETALL */
};
#endif

/*
 *	due to some odd combination, the semaphor used in fstest/rawtest
 *	could be left in a locked state. This is to check and unlock,if
 *	it is locked, the semphor bofore starting the test
 */

chk_semph()
{
	union semun arg;
	int sem1, sem2 ;

	if ( (sem1 = semget((key_t)RAWTEST_DB,1,0666)) < 0 ) {
	    return ;	/* no semaphor created yet */
	}
	arg.val = 1 ;
	semctl(sem1,0,SETVAL,arg);	/* unlock it */

	if ( (sem2 = semget((key_t)FSTEST_DB,1,0666)) < 0 ) {
	    return ;	/* no semaphor created yet */
	}
	arg.val = 1 ;
	semctl(sem2,0,SETVAL,arg);	/* unlock it */
}
