#ifndef lint
static char sccsid[]="@(#)printtool.c	2.80 16 Sep 1992 Copyr 1987-1990 Sun Micro";
#endif

/*
 *  Copyright (c) 1987-1990 Sun Microsystems, Inc.
 *  All Rights Reserved.
 *
 *  Sun considers its source code as an unpublished, proprietary
 *  trade secret, and it is available only under strict license
 *  provisions.  This copyright notice is placed here only to protect
 *  Sun in the event the source is deemed a published work.  Dissassembly,
 *  decompilation, or other means of reducing the object code to human
 *  readable form is prohibited by the license agreement under which
 *  this code is provided to the user or company in possession of this
 *  copy.
 *
 *  RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the
 *  Government is subject to restrictions as set forth in subparagraph
 *  (c)(1)(ii) of the Rights in Technical Data and Computer Software
 *  clause at DFARS 52.227-7013 and in similar clauses in the FAR and
 *  NASA FAR Supplement.
 */ 

#include <stdio.h>
#include <string.h>
#include <sys/param.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <signal.h>
#include <rpcsvc/ypclnt.h>
#include <stdlib.h>

#ifdef SVR4
#include <stdarg.h>
#endif "SVR4"

#include <X11/X.h>
#include <xview/xview.h>
#include <xview/panel.h>
#include <xview/text.h>
#include <xview/canvas.h>
#include <xview/scrollbar.h>
#include <xview/selection.h>
#include <xview/sel_svc.h>
#include <xview/sel_attrs.h>
#include <xview/notice.h>
#include <xview/svrimage.h>
#include <xview/font.h>
#include <xview/seln.h>
#include <xview/cms.h>
#include <locale.h>
#include "../ce/ce.h"
#include "../ce/ce_err.h"
#include "printtool.h"
#include "ds_popup.h"
#include "patchlevel.h"

static unsigned short image[] = {
#include  "print.icon" 
};

static unsigned short image_mask[] = {
#include  "print_mask.icon" 
};

extern int errno;

typedef struct Printtool_Struct *PTO ;  /* printtool object */
PTO pto ; 		/* ptr to printtool object */

static void msg(), err_alert(), console_alert();
int load_event_proc();
#ifdef SVR4
static char *username;
#endif SVR4

main(argc, argv)
int argc;
char **argv;
{
  char bind_home[MAXPATHLEN];
  void         init_printtool(), window_check(); 
  static void  make_panel() ; 
  void         init_fonts(), init_gc() ;
  static Notify_value frame_event_proc();
  static Notify_value panel_event_proc();
  static Notify_value quit_proc();
  static char *pt_get_relname();

  xv_init(XV_INIT_ARGC_PTR_ARGV, &argc, argv,
	XV_USE_LOCALE, TRUE,
  	0);

  ds_expand_pathname( "$OPENWINHOME/lib/locale" , bind_home);
  bindtextdomain(MSGFILE, bind_home);
  textdomain(MSGFILE);

#ifdef SVR4
  if ((username = getenv("LOGNAME")) == NULL)
    fprintf(stderr, MGET("LOGNAME environment variable not set\n"));
#endif SVR4

  init_printtool() ;		/* malloc off memory, null out vars, etc. */

  get_options(argc, argv) ;	/* Read and process command line options. */

  pto->icon = (Server_image) xv_create (NULL, SERVER_IMAGE,
    XV_WIDTH, 		ICON_DEFAULT_WIDTH,
    XV_HEIGHT, 	ICON_DEFAULT_HEIGHT,
    SERVER_IMAGE_BITS, image,
    NULL);
  pto->icon_mask = (Server_image) xv_create (NULL, SERVER_IMAGE,
    XV_WIDTH, 		ICON_DEFAULT_WIDTH,
    XV_HEIGHT, 	ICON_DEFAULT_HEIGHT,
    SERVER_IMAGE_BITS, image_mask ,
    NULL);

  pto->frame = xv_create(NULL, FRAME,
    WIN_ROWS, 		15,
    WIN_COLUMNS, 	30,
    XV_LABEL, 		 (char*)pt_get_relname(),
    FRAME_ICON, 	xv_create(NULL, ICON,
      				ICON_IMAGE, 	 pto->icon,
				ICON_MASK_IMAGE, pto->icon_mask,
				WIN_RETAINED, TRUE,
				NULL),
    FRAME_ARGS, 	 argc, argv,
    FRAME_NO_CONFIRM, 	 TRUE,
    FRAME_SHOW_FOOTER,  TRUE,
    XV_HELP_DATA, 	 "printtool:PRINT_FRAME",
    0);
  window_check(pto->frame, "pto->frame" );

  pto->panel = xv_create(pto->frame, PANEL, 0);
  window_check(pto->panel, "pto->panel" );

  make_panel() ;

  init_dragdrop();

  /* Get the display and XID of the icon's server image */
  pto->display = (Display *)xv_get(pto->frame, XV_DISPLAY);
  pto->xid = (Drawable)xv_get(pto->icon, XV_XID);

  init_fonts() ; 	/* Initialize font info */
  init_gc() ;		/* Initialize the GC for drawing on icon */
  writerc();            /* save printtool current status */

  notify_interpose_event_func(pto->frame,
    frame_event_proc, NOTIFY_SAFE);
  notify_interpose_event_func(xv_get(pto->panel, CANVAS_PIXWIN),
    panel_event_proc, NOTIFY_SAFE);
  notify_interpose_destroy_func(pto->frame, quit_proc) ;

  xv_set(pto->panel,  
    XV_WIDTH, 	  WIN_EXTEND_TO_EDGE, 
    XV_HEIGHT, 	  WIN_EXTEND_TO_EDGE, 
    XV_HELP_DATA, "printtool:PRINT_PANEL",
    NULL);
  window_fit(pto->frame);

  window_main_loop(pto->frame);

  exit(0);
}


void
init_gc() 		/* Initialize the GC for drawing on the icon */
{
  XGCValues value;
  int       mask;

  value.function           = GXcopy;
  value.fill_style         = FillSolid;
  value.graphics_exposures = False; 
  value.font               = (Font)xv_get(pto->font, XV_XID);
  value.foreground = BlackPixel(pto->display, DefaultScreen(pto->display)); 
  value.background = WhitePixel(pto->display, DefaultScreen(pto->display)); 

  mask = GCFunction | GCFillStyle | GCFont | GCGraphicsExposures;

  /*create normal render gc for image rendering */
  pto->gc = XCreateGC(pto->display, pto->xid, mask, &value);
}


void
init_printtool() 
{
  	pto = (PTO) (calloc(1, sizeof(Printtool_Object))) ;
  	if ( !pto ) 
    		FPRINTF(stderr, MGET("printtool: Unable to allocate memory\n") ) ;

/* make a temporary file to store error messages */

  	strcpy(pto->errfile,  "/tmp/PTXXXXXX" ) ;
  	mktemp(pto->errfile) ;

  	pto->bell = TRUE ;
  	pto->method_copy = NULL ;
  	pto->check_interval = 
		defaults_get_integer("deskset.printtool.checkinterval",
			     		"Deskset.Printtool.Checkinterval", 
			     		INTERVAL) ;
}


/*
 *  Save current status of printtool in printtool command line.
 */
/*ARGSUSED*/
static 
writerc()
{
  	static char buf[256] ;
  	static char buf1[256] ;
  	char *printer ;
  	int pos ;

#ifdef SVR4
  	Rect *item_rect;
	/* gotten rid of filter related code - 2/25/92 */
#endif

/* on change of printer, set timer on the new printer. */

  	set_print_check(1, 1, pto->check_interval, 0);

/* on change of printer, update icon label */

	label_icon(pto->frame, (char *)xv_get(pto->stack_i, PANEL_CHOICE_STRING, (int)xv_get(pto->stack_i, PANEL_VALUE)));

/* save the last printer looked at if its not the default (pos=0) */
   
  	buf[0] = NULL ;
  	pos = (int)xv_get(pto->stack_i, PANEL_VALUE) ;
  
  	printer = (char *)xv_get(pto->stack_i, PANEL_CHOICE_STRING, pos) ;
#ifdef SVR4
  	item_rect = (Rect *)xv_get(pto->stack_i, XV_RECT);
  	xv_set(pto->info_bt, XV_X, xv_get(pto->stack_i, XV_X) + item_rect->r_width, NULL);
#endif /*SVR4*/
  	sprintf(buf,  " -P \"%s\"" , printer) ;

	/* if the other filter is set, then save that value for the 
	   next invocation */

#ifdef SVR4
	sprintf(buf1, " -f \"%s\"", (char *)xv_get(pto->other_i, PANEL_VALUE));
	strcat(buf, buf1);
#else
	if ((int) xv_get(pto->filter_choice, PANEL_VALUE) == pto->other_value)
	{
		sprintf(buf1, " -f \"%s\"", (char *) xv_get(pto->other_i, PANEL_VALUE));
		strcat(buf, buf1);
	}
#endif SVR4

  	if (buf[0]) XV_SET(pto->frame, WIN_CMD_LINE, buf, 0) ;
}


get_cmdstr(str, argv)
char **str, **argv ;
{
  if (*str != NULL) (void)free(*str) ;
  *str = NULL ;
  argv++ ;
  if (*argv == NULL || CMD_ARG( "-" )) return(FALSE) ;
  else
    { 
      *str = (char *) malloc((unsigned) (strlen(*argv) + 1)) ;
      (void)strcpy(*str, *argv) ;
    }
  return(TRUE) ;
}


/*
 *  Checks to see if printer exists
 */

/*ARGSUSED*/
printer_exists(users_printer)
char *users_printer ;
{
  FILE *fp ;
  char *printer ;
  char  buf[256] ;
  int   count = 0;
  char *parse_printer_name() ;

  /* Get a list of available printers */
#ifdef SVR4

  if ((fp = popen("lpstat -p all", "r")) == NULL)
    {
      FPRINTF(stderr, MGET("printtool: Unable to issue \"lpstat -p all\"\n"));
      exit(1);
    }
    
  /* get printers names by reading output of "lpsat -p all" */
  /* STRING_EXTRACTION 
   * Only translate the following string if the Operating System's lpstat
   * command has the string "printer" translated.
   */
  while(fgets(buf, sizeof(buf), fp) != NULL)
    {
      if ((strstr(buf, MGET("printer"))) != NULL)
	{
	  strtok(buf, " ");
	  printer = (char *) strtok(NULL, " ");
	  if ( printer && EQUAL(users_printer, printer) ) return(1) ;
	  count++;
	}
    }

  if (fp) pclose(fp);

  if (count == 0) 
    {
      FPRINTF(stderr,  MGET("printtool: No printers found.  Consult your system administrator\n") ) ;
      exit(1) ;
    }

  if (count == 0) 
    {
      FPRINTF(stderr,  MGET("printtool: No printers found in /etc/lp/printers\n") ) ;
      exit(1) ;
    }
#else
  if ((fp=fopen( "/etc/printcap" , "r"))==NULL) {
    FPRINTF(stderr,  MGET("printtool: Unable to open /etc/printcap\n") ) ;
    exit(1) ;
  }
  
  while (fgets(buf, sizeof(buf), fp))
  {
    int 	continued = (buf[strlen(buf) - 2] == '\\');
    char	*printer_entry;
    
    printer_entry = (char *) strdup(buf);
    while (continued)
    {
	/* did we get the expected continuation line? */

    	if (fgets(buf, sizeof(buf), fp))
	{
		/* allocate enough space to concatenate the 
		   continuation line to the previous line.  I don't 
		   need to allocate space for the continuation character 
		   on the previous line, as it will be blown away */

		printer_entry = (char *) realloc(printer_entry, strlen(printer_entry) + strlen(buf) - 1 );

		/* blow away the continuation mark */

		printer_entry[strlen(printer_entry) - 2] = NULL;

		/* add the continuation line */

		strcat(printer_entry, buf);

		/* determine if another continuation line is expected */

		continued = (buf[strlen(buf) - 2] == '\\');
	}
	else
		continued = FALSE;
	
    }
    if (printer_entry != NULL && *printer_entry != '#' && *printer_entry != ' ' && 
        *printer_entry != '\n' && *printer_entry != '\t')
    {
      int is_default;

      printer = parse_printer_name(printer_entry, &is_default) ;

      if (is_default)
	return(1);

      count++ ;
    }

    free(printer_entry);
    printer_entry = NULL;
  }
  (void)fclose(fp);

  if (count == 0) {
    FPRINTF(stderr,  MGET("printtool: No printers found in /etc/printcap\n") ) ;
    exit(1) ;
  }
#endif SVR4
  return(0) ;
}


void
usage(prog)
char *prog ;
{
  extern char *xv_version ;	/* library version ptr declared by XV */

  FPRINTF(stderr,  MGET("%s: version 3.1.%1d running on %s\n\n") , 
          prog, PATCHLEVEL, xv_version) ;
  FPRINTF(stderr,  MGET("Usage: %s [-P printer] [-f filter] [-v] [-?]\n") , prog) ;
  exit(1) ;

}


get_options(argc, argv)      /* Read and process command line options. */
int argc ;
char *argv[] ;
{
  int i ;
  char *progname;
 
  progname = *argv ;       /* Save program name for usage(). */
  argc-- ;                 /* Skip program name. */
  argv++ ;
 
  while (*argv && argc-- > 0)
    {
      if (CMD_ARG( "-v" ) || CMD_ARG( "-?" ) || CMD_ARG( "-help" ))
        usage(progname) ;
      else if (CMD_ARG( "-test" ))
	pto->testing = TRUE ;
      else if (CMD_ARG( "-P" ))
        {
          if (get_cmdstr(&pto->printer, argv) == FALSE) usage(progname) ;
          argc-- ;
          argv++ ;
          if ( !printer_exists(pto->printer) )  
	    {
#ifdef SVR4
	      FPRINTF(stderr,
		      MGET("%s: %s not found by \"lpstat -p all\"\n"),
		      progname, pto->printer);
#else	  
	      FPRINTF(stderr, 
		      MGET("%s: %s not defined in /etc/printcap\n"), 
		      progname, pto->printer) ;
#endif SVR4	      
	    }
        }
      else if (CMD_ARG( "-f" ))
        {
          if (get_cmdstr(&pto->method_copy, argv) == FALSE) usage(progname) ;
          argc-- ;
          argv++ ;
        }
      else
        {
          if ((i = xv_parse_one(progname, argc, argv)) == -1)
            {
              (void) xv_usage(progname) ;
              exit(1) ;
            }
          else if (i == 0) usage(progname) ;
          argc -= (i - 1) ;
          argv += (i - 1) ;
        }
      argv++ ;
    }
}


static void
make_panel()
{
  Menu     	menu;
  int     	row = 0;
  char	    *string;

  Panel_item  printer_item;
  Xv_Font font = (Xv_Font)xv_get(pto->frame, XV_FONT);
  Font_string_dims dims;
  int longest = 0;
  Rect *item_rect;

  int width, height, fitted_width, fitted_height;

  static int    print_button() ;
  static void    info_button() ;
  static void   queue_button(), remove_selected_jobs(), remove_all_jobs();
  static void   other_filter(), build_printer_choices(), filter_toggle() ;
  void   window_check();


/* XXX - need to convert to use ds_justify_items() in libdeskset */

  pto->drop_site_i = (Panel_item)xv_create(pto->panel, PANEL_DROP_TARGET,
    XV_Y, 			xv_row(pto->panel, row++),
    XV_X, 			xv_col(pto->panel, 1),
    PANEL_DROP_SITE_DEFAULT,	TRUE,
    PANEL_NOTIFY_PROC,		load_event_proc,
    XV_HELP_DATA, 		"printtool:PRINT_DROP_SITE",
    0);

  string = MGET("File:");
  pto->file_i = (Panel_item)xv_create(pto->panel, PANEL_TEXT,
    PANEL_LABEL_STRING, 	 string,
    PANEL_VALUE_DISPLAY_LENGTH, 25,
    PANEL_VALUE_STORED_LENGTH, 	255,
    PANEL_LABEL_BOLD, 		TRUE,
    XV_Y, 			xv_row(pto->panel, row++),
    XV_HELP_DATA, 		"printtool:FILE",
    0);

  (void)xv_get(font, FONT_STRING_DIMS, string, &dims); 
  longest = dims.width;

  string = MGET("Printer:");
  printer_item = (Panel_item)xv_create(pto->panel, PANEL_MESSAGE,
    PANEL_LABEL_STRING, 	 string,
    PANEL_LABEL_BOLD, 		TRUE,
    XV_Y, 			xv_row(pto->panel, row),
    XV_HELP_DATA, 		"printtool:PRINTERNAME", 
    0);

#ifdef SVR4
  /* STRING_EXTRACTION -
   * "About..." is a button label.  It means more information about
   * the current selected printer.
   */	
  string = MGET("About...");
  pto->info_bt = (Panel_item)xv_create(pto->panel, PANEL_BUTTON,
    PANEL_LABEL_STRING, 	 string,
    PANEL_LABEL_BOLD, 		TRUE,
    XV_Y, 			xv_row(pto->panel, row),
    PANEL_NOTIFY_PROC,          info_button,
    XV_HELP_DATA, 		"printtool:PRINTERINFO", 
    0);
#endif

  (void)xv_get(font, FONT_STRING_DIMS, string, &dims);
  if ( dims.width > longest ) {
	longest = dims.width;
  }

  pto->stack_i = (Panel_item)xv_create(pto->panel, PANEL_CHOICE_STACK,
    XV_Y, 		xv_row(pto->panel, row++),
    XV_HELP_DATA, 	"printtool:PRINTERLIST", 
    0);

  /* builds menu w/ list of printers */
  build_printer_choices() ;

  string = MGET("Copies:");
  pto->copies_i = (Panel_item)xv_create(pto->panel, PANEL_NUMERIC_TEXT,
    PANEL_LABEL_STRING, 	 string,
    PANEL_MIN_VALUE, 		1,
    PANEL_MAX_VALUE, 		999,
    PANEL_VALUE, 		1,
    PANEL_VALUE_DISPLAY_LENGTH, 3,
    PANEL_LABEL_BOLD, 		TRUE,
    XV_Y, 			xv_row(pto->panel, row++),
    XV_HELP_DATA, 		"printtool:COPIES", 
    0);

  (void)xv_get(font, FONT_STRING_DIMS, string, &dims);
  if ( dims.width > longest ) {
	longest = dims.width;
  }

#ifdef SVR4
  /* allow user to specify and enable/disable print method - 2/25/92 */
    
    string = MGET("Custom Filter:");
  pto->filter_choice = (Panel_item)xv_create(pto->panel, PANEL_CHECK_BOX,
    PANEL_LABEL_STRING, string,
    PANEL_CHOICE_STRINGS, "", NULL,
    XV_Y, xv_row(pto->panel, row),
    PANEL_NOTIFY_PROC, filter_toggle,
    XV_HELP_DATA, "printtool:FILTER_SVR4",
    0);

  (void)xv_get(font, FONT_STRING_DIMS, string, &dims);
  if ( dims.width > longest ) {
	longest = dims.width;
  }

  pto->other_i = (Panel_item)xv_create(pto->panel, PANEL_TEXT,
    PANEL_VALUE_DISPLAY_LENGTH, 25,
    PANEL_VALUE_STORED_LENGTH, 80,
    PANEL_READ_ONLY, FALSE,
    XV_SHOW, FALSE,
    XV_Y, xv_row(pto->panel, row++),
    XV_HELP_DATA, "printtool:FILTER_SVR4",
    0);
#else
  string = MGET("Filter:");
  pto->filter_i = (Panel_item)xv_create(pto->panel, PANEL_MESSAGE,
    PANEL_LABEL_STRING,      string,
    PANEL_LABEL_BOLD, 		TRUE,
    XV_Y,     xv_row(pto->panel, row),
    XV_HELP_DATA,     "printtool:FILTER", 
    0);

  pto->filter_choice = (Panel_item)xv_create(pto->panel, PANEL_CHOICE_STACK,
    XV_Y, 		xv_row(pto->panel, row),
    XV_HELP_DATA, 	"printtool:FILTERCHOICE",
    0);

  get_filters();

  (void)xv_get(font, FONT_STRING_DIMS, string, &dims);
  if ( dims.width > longest ) {
	longest = dims.width;
  }

  pto->other_i = (Panel_item)xv_create(pto->panel, PANEL_TEXT,
    PANEL_VALUE_DISPLAY_LENGTH, 15,
    PANEL_LABEL_BOLD,   TRUE,
    XV_SHOW,   FALSE,
    XV_Y,     xv_row(pto->panel, row++),
    XV_HELP_DATA,     "printtool:FILTER", 
    0);
#endif SVR4

  xv_set(pto->file_i, PANEL_VALUE_X, xv_col(pto->panel, OFFSET) + DROP_IMAGE_WIDTH + longest, NULL);
  xv_set(printer_item, PANEL_VALUE_X, xv_col(pto->panel, OFFSET) + DROP_IMAGE_WIDTH + longest, NULL);
  xv_set(pto->stack_i, XV_X, xv_col(pto->panel, OFFSET) + DROP_IMAGE_WIDTH + longest, NULL);

#ifdef SVR4
  item_rect = (Rect *)xv_get(pto->stack_i, XV_RECT);
  xv_set(pto->info_bt, XV_X, xv_get(pto->stack_i, XV_X) + item_rect->r_width, NULL);
  xv_set(pto->other_i, PANEL_VALUE_X, xv_col(pto->panel, OFFSET+3) + DROP_IMAGE_WIDTH + longest, NULL);
#else
  xv_set(pto->filter_i, PANEL_VALUE_X, xv_col(pto->panel, OFFSET) + DROP_IMAGE_WIDTH + longest, NULL);
  xv_set(pto->other_i, PANEL_VALUE_X, xv_col(pto->panel, OFFSET+10) + DROP_IMAGE_WIDTH + longest, NULL);
#endif 

  xv_set(pto->copies_i, PANEL_VALUE_X, xv_col(pto->panel, OFFSET) + DROP_IMAGE_WIDTH + longest, NULL);
  xv_set(pto->filter_choice, PANEL_VALUE_X, xv_col(pto->panel, OFFSET) + DROP_IMAGE_WIDTH + longest, NULL);

  pto->print_bt = (Panel_item)xv_create(pto->panel, PANEL_BUTTON,
    PANEL_LABEL_STRING,    MGET("Print") ,
    PANEL_NOTIFY_PROC,   print_button,
    XV_X,     xv_col(pto->panel, 3),
    XV_Y,     xv_row(pto->panel, row),
    XV_HELP_DATA,     "printtool:PRINT", 
    0);

  pto->status_bt = (Panel_item)xv_create(pto->panel, PANEL_BUTTON,
    PANEL_LABEL_STRING,    MGET("Status") ,
    PANEL_NOTIFY_PROC,   queue_button,
    XV_HELP_DATA,     "printtool:STATUS", 
    0);

  menu = (Menu)xv_create(XV_NULL, MENU,
    MENU_ITEM,
      MENU_STRING,      MGET("Selected Print Job") ,
      MENU_NOTIFY_PROC,  remove_selected_jobs,
      XV_HELP_DATA,     "printtool:STOPPRINTING", 
      0,
    MENU_ITEM,
      MENU_STRING,     MGET("All Print Jobs") ,
      MENU_NOTIFY_PROC,  remove_all_jobs,
      XV_HELP_DATA,     "printtool:STOPALL", 
      0,
    0);

  pto->stop_bt = (Panel_item)xv_create(pto->panel, PANEL_BUTTON,
    PANEL_ITEM_MENU,    menu,
    PANEL_LABEL_STRING,    MGET("Stop Printing") ,
    XV_HELP_DATA,     "printtool:STOP", 
    0);

  ds_center_items(pto->panel, -1, pto->print_bt, 
                  pto->status_bt, pto->stop_bt, 0) ;

  /* set up other filter with right value, assuming one was 
     specified on the command line */

  if (pto->method_copy)
  {
#ifdef SVR4
        xv_set(pto->other_i, PANEL_VALUE, pto->method_copy, XV_SHOW, TRUE, NULL);
#else
	xv_set(pto->filter_choice, PANEL_VALUE, pto->other_value, 0);
	xv_set(pto->other_i, PANEL_VALUE, pto->method_copy, XV_SHOW, TRUE, 0);
#endif SVR4
  }

/* XXX - need to fix list title to handle different sized fonts */

  row++;
#ifdef SVR4
  pto->list_i = xv_create (pto->panel, PANEL_LIST,
      PANEL_LIST_TITLE, 	
         MGET(" Job                    Owner         Size      Time            ") ,
      PANEL_LIST_DISPLAY_ROWS,  6,
      PANEL_CHOOSE_ONE, FALSE,
        PANEL_READ_ONLY, TRUE,
      XV_Y,   xv_row(pto->panel, row++),
      XV_X,   xv_col(pto->panel, 0),
      XV_HELP_DATA,    "printtool:PRINT_SCROLL_LIST", 
      0);
#else
  pto->list_i = xv_create (pto->panel, PANEL_LIST,
      PANEL_LIST_TITLE, 	
         MGET(" Rank    Owner       Files                        Job          Size") ,
      PANEL_LIST_DISPLAY_ROWS,  6,
      PANEL_CHOOSE_ONE, FALSE,
        PANEL_READ_ONLY, TRUE,
      XV_Y,   xv_row(pto->panel, row++),
      XV_X,   xv_col(pto->panel, 0),
      XV_HELP_DATA,    "printtool:PRINT_SCROLL_LIST", 
      0);
#endif SVR4
  window_check(pto->list_i, "pto->list" );

  xv_set(pto->panel,  XV_WIDTH, WIN_EXTEND_TO_EDGE, 0);

  /* get panel width and height before doing window_fit() */
  width = xv_get(pto->panel, XV_WIDTH);
  height = xv_get(pto->panel, XV_HEIGHT);

  window_fit(pto->panel);

  /* get new panel width and height */
  fitted_width = xv_get(pto->panel, XV_WIDTH);
  fitted_height = xv_get(pto->panel, XV_HEIGHT);

  /* set panel width and height to the larger of fitted and specified size */
  xv_set(pto->panel,
	 XV_WIDTH, (fitted_width > width) ? fitted_width : width,
	 XV_HEIGHT, (fitted_height > height) ? fitted_height : height,
	 NULL);

}


void
window_check(win, title)
Xv_Window win;
char *title;
{
  if (win == NULL)
  {
      FPRINTF(stderr, MGET("printtool: Unable to create window %s\n") , title);
      exit(1);
  }
}


/*
 * Event callback function for base frame.
 */
static Notify_value
frame_event_proc(win, event, arg, type) 
Xv_Window  win;
Event     *event;
Notify_arg   arg;
Notify_event_type type;
{
  Notify_value value;
  static void resize_scrolling_list();

  value = notify_next_event_func(win, (Notify_event) event, arg, type);

  switch (event_action(event))
  {
  case ACTION_OPEN:
    break;

  case WIN_RESIZE:

/* Resize the various panel items since XView does not do so */

    if ( pto->panel ) {
      ds_resize_text_item(pto->panel, pto->file_i) ;
      ds_resize_text_item(pto->panel, pto->other_i) ;
      ds_center_items(pto->panel, -1, pto->print_bt, 
                      pto->status_bt, pto->stop_bt, 0) ;
      resize_scrolling_list();
    }
    break;

  }

  return(value);
}


/*
 * Event callback function for base panel.
 */
static Notify_value
panel_event_proc(win, event, arg, type) 
Xv_window  win;
Event     *event;
Notify_arg   arg;
Notify_event_type type;
{
  switch (event_action(event))
  {
  case  ACTION_OPEN:
    set_print_check(0, 500, 0, 0);
    break;
  }
  return(notify_next_event_func(win, (Notify_event) event, arg, type));
}


static Notify_value
quit_proc(frame, status)
Frame frame;
Destroy_status status;
{
  switch (status)
  {
    case DESTROY_SAVE_YOURSELF:         /* save current state */
      /* XXX -- should save printtool defaults now */
      break;
 
    case DESTROY_CHECKING:              /* use to veto a termination request */
      /* do nothing */
      break;
 
    case DESTROY_PROCESS_DEATH:         /* really dying, so save state info */
    case DESTROY_CLEANUP:               /* terminate request; clean up self */
      /* erase the temporary error file */
      if ( pto && pto->errfile )
        (void)unlink(pto->errfile) ;
      break;

    default:
      /* an unknown termination request has been sent */
      msg(BELL, MGET("Unknown termination status %d"), status);
  }
  return(notify_next_destroy_func(frame, status));
}


/*
 *  Resize the scrolling list to the panel.  This is a KLUDGE since XView
 *  does not do this automatically.
 */
static void
resize_scrolling_list()
{
  int rows, wid ;
  int status_hgt ;		/* status line height */
  int sb_width ;		/* scrollbar width */
  Scrollbar sb ;

  sb = (Scrollbar)xv_get(pto->list_i, PANEL_LIST_SCROLLBAR) ;
  sb_width = (int)xv_get(sb, XV_WIDTH) ;

/*  XXX - no way to get height of the status line.  Estimate it to
 *  be little bigger than the scrollbar width for now.  Need to experiment
 *  with catching the panel resize to do properly.
 */
  status_hgt = sb_width + 3 ;

  rows  = (int)xv_get(pto->panel, XV_HEIGHT) - 
          (int)xv_get(pto->list_i, XV_Y) - 
          (int)xv_get(pto->list_i, XV_X) - 	/* border */
          status_hgt ;

  rows /= (int)xv_get(pto->list_i, PANEL_LIST_ROW_HEIGHT);
  rows-- ;					/* subtract list title line */

  if (rows <= 0) rows = 1;

  wid = (int)xv_get(pto->panel, XV_WIDTH) -
        (int)xv_get(pto->list_i, XV_X) - sb_width;

  if (wid <= 0) wid = 1;
 
  XV_SET(pto->list_i,
         PANEL_LIST_DISPLAY_ROWS,  rows,
         PANEL_LIST_WIDTH,         wid,
         0);
}


/*ARGSUSED*/
static void
info_button(pi, event)
Panel_item pi;
Event *event;
{
  static Frame_cmd info_popup = NULL;
  static Textsw info_text;
  Panel panel;
  FILE *fp;
  char cmd_str[128];
  char *tmp_str, *desc, *printer;

  if (info_popup == NULL)
    {
      info_popup = xv_create(pto->frame, FRAME_CMD,
			     FRAME_LABEL, MGET("About the printer"),
#ifdef OW_I18N
				WIN_USE_IM, FALSE,
#endif
			     FRAME_CMD_PUSHPIN_IN,     TRUE,
			     FRAME_SHOW_RESIZE_CORNER, TRUE,
			     FRAME_SHOW_FOOTER,        FALSE,
			     0) ;
      panel = xv_get(info_popup, FRAME_CMD_PANEL);
      xv_destroy(panel);

      info_text = xv_create(info_popup, TEXTSW,
			    TEXTSW_READ_ONLY, TRUE,
			    XV_X, 0,
			    XV_Y, 0,
				WIN_ROWS, 10,
			    WIN_COLUMNS, 80,
			    FRAME_NO_CONFIRM, TRUE,
			    TEXTSW_CONFIRM_OVERWRITE, FALSE,
			    TEXTSW_IGNORE_LIMIT, TEXTSW_INFINITY,
			    XV_HELP_DATA, "printtool:INFOTEXT",
			    0) ;
    }

  printer = (char *)xv_get(pto->stack_i, PANEL_CHOICE_STRING, 
			   (int)xv_get(pto->stack_i, PANEL_VALUE));
  sprintf(cmd_str, "lpstat -p %s -D", printer);

  textsw_reset(info_text, 0, 0);

  if ((fp = popen(cmd_str, "r")) != NULL) {
    while (fgets(cmd_str, sizeof(cmd_str), fp) != NULL)
      {
	/* STRING_EXTRACTION
	 * Only translate the following string if the Operating System print
	 * command, lpstat, messages are translated.  And please make the
	 * translation to be the same as the print command translation.
	 */
	if ((tmp_str = strstr(cmd_str, MGET("Description"))) != NULL)
	  {
	    strtok(tmp_str, ":");
	    desc = (char *) strtok(NULL, "\n");
	    textsw_insert(info_text, desc, strlen(desc));
	    textsw_insert(info_text, "\n", 1);
	    while (fgets(cmd_str, sizeof(cmd_str), fp) != NULL)
	      {
		textsw_insert(info_text, cmd_str, strlen(cmd_str));
	      }
	  }
      }
    pclose(fp);
  }
  window_fit(info_text);
  window_fit(info_popup);
  ds_position_popup(pto->frame, info_popup, DS_POPUP_LOR);
  xv_set(info_popup, XV_SHOW, TRUE, NULL);
}


static void
filter_toggle(pi, event) /* Display Text line if filter is toggled (SVR4) */
Panel_item pi;
Event *event;
{
#ifdef SVR4
 if (TRUE == (int)xv_get(pto->filter_choice, PANEL_VALUE)) {
    xv_set(pto->other_i, XV_SHOW, TRUE, NULL);
    xv_set(pto->panel, PANEL_CARET_ITEM, pto->other_i, NULL);
  }
 else {
    xv_set(pto->panel, PANEL_CARET_ITEM, pto->file_i, NULL);
    xv_set(pto->other_i, XV_SHOW, FALSE, NULL);
  }
#endif SVR4
}

static void
other_filter()      /* Display OTHER's */
{

#ifndef SVR4
  char *filtern;

  filtern = (char *) xv_get(pto->filter_choice, PANEL_CHOICE_STRING,
			    (int)xv_get(pto->filter_choice, PANEL_VALUE));

  if ((strcmp(filtern, "other:")) == NULL) {
    xv_set(pto->other_i, XV_SHOW, TRUE, NULL);
    xv_set(pto->panel, PANEL_CARET_ITEM, pto->other_i, NULL);
  }
  else {
    xv_set(pto->panel, PANEL_CARET_ITEM, pto->file_i, NULL);
    xv_set(pto->other_i, XV_SHOW, FALSE, NULL);
  }

#endif
}


/*
 *  Return a printer name parsed from the buffer.
 */
char *
parse_printer_name(buf, is_default)
char *buf ;
int  *is_default ;
{
  	char 		*end;
  	char 		*name;
  	int		longest = 0;
  	int		length = 0;
  	int		count = 0;
	char		*copy;

/*
 *  By convention, the printer name should be the last name found.
 *  In reality, few printcap files follow the correct format.
 */

	*is_default = FALSE;

  	end = (char *) strchr(buf, ':');
	*end = NULL;

	/* copy the printer entries string, as the pinheads 
	   that implemented strtok don't return the string to 
	   it's normal state when you've cycled thru it. */

	copy = (char *)strdup(buf);

	/* cycle thru the list of printer names, and pick 
	   out the longest one for return. */

	name = (char *) strtok(copy, "|");

	if (!name)
		return(NULL);

	length = strlen(name);
	while (name)
	{
		if (EQUAL(pto->printer, name))
			*is_default = TRUE;

		/* choose the later name, even if they are 
		   the same length */

		if (((int)strlen(name)) >= length)
		{
			length = strlen(name);
			longest = count;
		}
		count++;
		name = (char *) strtok(NULL, "|");
	}

	free(copy);

	name = (char *) strtok(buf, "|");
	while (longest)
	{
		name = (char *) strtok(NULL, "|");
		longest--;
	}

	return(name);

}


get_filters()
{
/* no filter list for SVR4 - 2/25/92 */

#ifndef SVR4
  xv_set(pto->filter_choice,
	 PANEL_CHOICE_STRINGS,    MGET("None") ,
           MGET("Raster") ,
           MGET("TeX") ,
           MGET("Plot") ,
           MGET("CifPlot") ,
           MGET("troff") ,
           MGET("pr") ,
           MGET("control") ,
           MGET("other:") , 0,
	 PANEL_VALUE,     0,
	 PANEL_NOTIFY_PROC,   other_filter,
	 0);

	pto->other_value = OTHER;
#endif  
}


/*
 *  Creates the panel choice stack of printers.  The default item
 *  is set to the user's cmd-line printer or PRINTER environment
 *  variable, in that order, if they exist.
 */
static void
build_printer_choices()
{
  FILE *fp ;
  char *printer ;
  char  buf[256] ;
  int   count = 0;
  char message[40];

  if ( !pto->printer )
    pto->printer = (char *)getenv( "PRINTER" ) ;

  if ( !pto->printer )
    pto->printer = (char *)getenv( "LPDEST" ) ;

  /* Get a list of available printers */
#ifdef SVR4

  if ( !pto->printer )
    {
      /* get the default printer from lpstat -d command */
      fp = popen("lpstat -d", "r");
      if (fp) {
        fread(message, 39, 1, fp);
        if (strchr(message, ':') != NULL)
	  {
	    pto->printer = (char *)strtok(message, ":");
	    pto->printer = (char *)strtok((char *)NULL, "\0");
	  }
        pclose(fp);
      }
    }

  if ( !pto->printer )
    pto->printer = "" ;

  if ((fp = popen("lpstat -p all", "r")) == NULL)
    {
      FPRINTF(stderr, MGET("printtool: Unable to issue \"lpstat -p all\"\n"));
      exit(1);
    }

  /* STRING_EXTRACTION 
   * Only translate the following string if the Operating System's lpstat
   * command has the string "printer" translated.
   */
    
  /* get printers names by reading output of "lpsat -p all" */
  while(fgets(buf, sizeof(buf), fp) != NULL)
    {
      if ((strstr(buf, MGET("printer"))) != NULL)
	{
	  strtok(buf, " ");
	  printer = (char *) strtok(NULL, " ");
	  if (printer) 
	    {
	      XV_SET(pto->stack_i,
		     PANEL_CHOICE_STRING,  count, printer,
		     PANEL_NOTIFY_PROC,  writerc,
		     0) ;
	      /* set default printer to whatever "lpstat -d" returned */
	      if (pto->printer && EQUAL(pto->printer, printer))
		XV_SET(pto->stack_i, PANEL_VALUE, count, 0) ;
	    }
	  count++;
	}
    }
  if (fp) pclose(fp);

  if (count == 0) 
    {
      FPRINTF(stderr,  MGET("printtool: No printers found.  Consult your system administrator\n") ) ;
      exit(1) ;
    }
#else
  if ((fp=fopen( "/etc/printcap" , "r"))==NULL) {
    FPRINTF(stderr,  MGET("printtool: Unable to open /etc/printcap\n") ) ;
    exit(1) ;
  }

  if ( !pto->printer )
    pto->printer = "" ;
  
  while (fgets(buf, sizeof(buf), fp))
  {
    int 	continued = (buf[strlen(buf) - 2] == '\\');
    char	*printer_entry;
    
    printer_entry = (char *) strdup(buf);
    while (continued)
    {
	/* did we get the expected continuation line? */

    	if (fgets(buf, sizeof(buf), fp))
	{
		/* allocate anough space to concatenate the 
		   continuation line to the previous line.  I don't 
		   need to allocate space for the continuation character 
		   or newline on the previous line, as they will be 
		   blown away */

		printer_entry = (char *) realloc(printer_entry, strlen(printer_entry) + strlen(buf) - 1);

		/* blow away the continuation mark and newline */

		printer_entry[strlen(printer_entry) - 2] = NULL;

		/* add the continuation line */

		strcat(printer_entry, buf);

		/* determine if another continuation line is expected */

		continued = (buf[strlen(buf) - 2] == '\\');
	}
	else
		continued = FALSE;
	
    }
    if (printer_entry != NULL && *printer_entry != '#' && *printer_entry != ' ' && 
        *printer_entry != '\n' && *printer_entry != '\t')
    {
      int	is_default;

      printer = parse_printer_name(printer_entry, &is_default) ;
      if (printer) {
        XV_SET(pto->stack_i,
          PANEL_CHOICE_STRING,  count, printer,
          PANEL_NOTIFY_PROC,  writerc,
          0) ;

/* set default printer to cmd line or environment PRINTER variable */

        if (is_default)
          XV_SET(pto->stack_i, PANEL_VALUE, count, 0) ;
      }

      count++ ;
    }

    free(printer_entry);
    printer_entry = NULL;
  }
  (void)fclose(fp);

  if (count == 0) {
    FPRINTF(stderr,  MGET("printtool: No printers found in /etc/printcap\n") ) ;
    exit(1) ;
  }
#endif SVR4
}

static char *
init_ce()
{
  extern CE_NAMESPACE ce_get_namespace_id() ;
  extern CE_ATTRIBUTE ce_get_attribute_id() ;
  int errno = 0 ;

  /* Establish a connection to the Classing Engine (CE) */
  if ( (errno = (int)ce_begin(NULL)) != 0 ) {
    if ( errno == CE_ERR_WRONG_DATABASE_VERSION )
      return( MGET("Invalid CE database version") ) ;
    else if ( errno == CE_ERR_ERROR_READING_DB )
      return( MGET("Unable to connect with the CE database") ) ;
  }
  
  /* Get a handle to the file & type namespace */
  pto->file_ns = ce_get_namespace_id( "Files" );
  if ( !pto->file_ns )
    return( MGET("Unable to find the File namespace")  );
  
  pto->type_ns = ce_get_namespace_id( "Types" );
  if ( !pto->type_ns )
    return( MGET("Unable to find the Type namespace")  );
  
  /*  Get a handle to the type id attribute in the file namespace  */
  pto->file_type = ce_get_attribute_id(pto->file_ns,  "FNS_TYPE" );
  if ( !pto->file_type )
    return( MGET("Unable to find the fns type attribute")  );
  
  /* Get a handle to the print method attribute in the type namespace */
  pto->type_print = ce_get_attribute_id( pto->type_ns,  "TYPE_PRINT"  );
  if ( !pto->type_print )
    return( MGET("Unable to find the tns print attribute\n")  );

  /* Get a handle to the print method attribute in the type namespace */
  pto->type_name_template = ce_get_attribute_id( pto->type_ns,  "TYPE_FILE_TEMPLATE"  );
  if ( !pto->type_name_template )
    return( MGET("Unable to find the tns name template attribute\n")  );

  return(NULL) ;
}


static char *
get_method(name, label, print_method, name_template)    /* Get print method assoc with file */
char *name;	/* actual path to the file to type */
char *label;	/* auxilliary label to use as typing info */
char **print_method; /* returned print method */
char **name_template; /* returned naming template */
{
  int fd ;
  char buf[512] ;
  int bufsize ;
  CE_ENTRY entry ;
  char *fname = NULL ;		/* filename w/o path component */
  char *type = NULL ;		/* type id to type namespace */
  extern char *ce_get_attribute() ;

  *print_method = NULL;
  *name_template = NULL;

  if ( !pto->ce_running )
  {
    char *err_msg, err_str[128] ;

    err_msg = init_ce() ;  /* setup the classing engine connection */
    if ( err_msg ) {
      sprintf(err_str,  MGET("Classing Engine Error: %s") , err_msg) ;
      notice_prompt(pto->frame, (Event *) NULL,
        NOTICE_MESSAGE_STRINGS,  
          err_str, 
          "",
           MGET("Using printtool's default print method") ,
          NULL,  
        NOTICE_BUTTON,      MGET("OK") ,   101,
        0);
      pto->ce_running = FALSE ;
      return(NULL) ;
    }
    else
      pto->ce_running = TRUE ;
  }

  if (!label)
  {
    /* get the last component of the filename */
    if ((fname = strrchr(name, '/')) != NULL)
      fname++ ;
    else
      fname = name ;
  }
  else
    fname = label;

  /* 
   *  Open file and get first 512 bytes.  Used by the file namespace manager
   *  to identify the type of the file in the file namespace.
   */
  if ((fd=open(name, 0)) !=-1) {
    bufsize = read(fd, buf, sizeof(buf));
    if( bufsize == -1) bufsize = 0;
    close(fd) ;
  }

  /*
   *  Find the file in the file namespace.  If its not there, then
   *  there is no entry for that file in the CE.
   */
  entry = (CE_ENTRY) ce_get_entry( pto->file_ns, 3, fname, buf, bufsize) ;
  if ( !entry ) return(NULL) ;

  /*  
   *  Get the type id attached to the file entry to later find the file's
   *  attributes (stored in the type namespace).
   */
  type = ce_get_attribute( pto->file_ns, entry, pto->file_type);
  if ( !type ) return(NULL) ;
  
  /* Find the file's type entry */
  entry = (CE_ENTRY) ce_get_entry( pto->type_ns, 1, type);
  if ( !entry ) {
    /* 
     *  No error should occur at this point, since all file namespace
     *  entries should have an associated type namespace entry.  An 
     *  error here points to an inconsistancy with the CE databases.
     *  
     *  However, since the database is probably screwed, just return
     *  NULL if an error occurs.
     */
    return(NULL) ;
  }

  *print_method = ce_get_attribute( pto->type_ns, entry, pto->type_print) ;
  *name_template = ce_get_attribute( pto->type_ns, entry, pto->type_name_template) ;
}

print_file(file_name, label)

char	*file_name;
char	*label;

{
	/* Need to make buf big enough for full_file_name, filter, label_cmd, printerstr, filestr */
  	char    	buf[2048];   
  	FILE   	*fp;
#ifndef SVR4
	/* gotten rid of static option list for SVR4 - 2/25/92 */
  	static char 	*opts[8] = { "-v" ,  "-d" ,  "-g" ,  "-c" ,  "-t" ,  "-p" ,  "-l" };
#endif
  	int   	fopt;
  	char  	*filter;
  	char   	*printer ;
  	char   	full_file_name[MAXPATHLEN];
  	char   	new_label[MAXPATHLEN];
  	char		*s, *p;
  	char   	label_cmd[MAXPATHLEN];
  	char		*template;
  	static char printerstr[128];  /* needs to be static for putenv() */
	/* 1029 = MAXPATHLEN + 5 */
  	static char filestr[1029];  /* needs to be static for putenv() */

  	xv_set(pto->file_i, PANEL_VALUE, file_name, 0);

  	ds_expand_pathname( file_name, full_file_name );

  	printer = (char *)xv_get(pto->stack_i, PANEL_CHOICE_STRING, 
                           	(int)xv_get(pto->stack_i, PANEL_VALUE));

  	if (*full_file_name == NULL) 
	{
    		msg(BELL,  MGET("No File to print") );
    		return(0) ;
  	}

#ifdef SVR4
  	sprintf(printerstr,  "%s=%s, %s=%s" ,  "PRINTER" , printer, "LPDEST", printer);
#else
	sprintf(printerstr,  "%s=%s" ,  "PRINTER" , printer);
#endif
  	if (putenv(printerstr)) 
	{
    		msg(BELL,  MGET("Unable to set environment var %s") , printer);
    		return(0) ;
  	}

  	sprintf(filestr,  "%s=%s" ,  "FILE" , full_file_name);
  	if (putenv(filestr)) 
	{
    		msg(BELL,  MGET("Unable to set environment var %s") , full_file_name);
    		return(0) ;
  	}

  	XV_SET(pto->frame, FRAME_BUSY, TRUE, 0);

/* Note: a document's print method has precedence if available */

  	get_method(full_file_name, (label == (char *) -1) ? NULL : label, &filter, &template);

/* if there was no label, but we need one, generate one from the template */

  	if (label == (char *) -1)
	{
    		if (template)
    		{
			p = template;
			s = new_label;
			while (*p)
        		{
	  			if ((*p == '%') && (*(p + 1) == 't'))
					p += 2;
          			else
            				*s++ = *p++;
        		}
        		*s = NULL;
			label =  new_label;
    		}

		if (label == (char *) -1)
		{
			/* hmmm.  label is still -1.  Set it to null */
			label = NULL;
		}
	}

#ifdef SVR4
    	if (label)
		sprintf(label_cmd, " -t\"%s\" ", label);
    	else
		strcpy(label_cmd, "");
#else
    	if (label)
		sprintf(label_cmd, " -T\"%s\" ", label);
    	else
		strcpy(label_cmd, "");
#endif SVR4

  	msg(NO_BELL,  MGET("Printing %s") , label ? label : full_file_name);


  	if ( filter && *filter )
  	{
		if (str_contains(filter, "$FILE") != -1)
		{
			/* This is a special file manager type print 
			   method, and needs to be handles thru the 
			   environment variables.  Adding it to the 
			   "other" filter value would be useless to 
			   normal humans. */

#ifdef SVR4
			/* sincel lp will ignore the $LPDEST or $PRINTER
			   with -T option, this enforces the lp using the
			   selected printer (-d) instead to use the random
			   one */
    			sprintf(buf,  "PRINTER=\"%s\";FILE=\"%s\";LPDEST=\"%s\";(%s -d %s -n %d) > %s 2>&1" , 
			   printer, full_file_name, printer, filter, printer,
			   xv_get(pto->copies_i, PANEL_VALUE), pto->errfile);
#else
			sprintf(buf,  "PRINTER=\"%s\";FILE=\"%s\"; (%s) > %s 2>&1" , printer, full_file_name, filter, pto->errfile);
#endif

		}
		else
		{
			/* this is a normal filter type filter, and can 
			   actually go on the "other" line */

#ifdef SVR4
      			sprintf(buf,"cat %s | %s | /usr/bin/lp -d \"%s\" %s -n%d > %s 2>&1" ,
	      			full_file_name, filter, printer, 
	      			label_cmd,
	      			xv_get(pto->copies_i, PANEL_VALUE), 
              			pto->errfile);


#else
      			sprintf(buf,"cat %s | %s | /usr/ucb/lpr -P\"%s\" %s -#%d > %s 2>&1" ,
	      			full_file_name, filter, printer, 
	      			label_cmd,
	      			xv_get(pto->copies_i, PANEL_VALUE), 
              			pto->errfile);


#endif SVR4
		}
  	}
  	else
  	{
    		if ((fopt = (int) xv_get(pto->filter_choice, PANEL_VALUE)) != NULL)
#ifdef SVR4
		        filter = (char *)xv_get(pto->other_i, PANEL_VALUE);
#else
      			if (fopt == pto->other_value)
        			filter = (char *)xv_get(pto->other_i, PANEL_VALUE);
      			else
        			filter = opts[fopt-1];
#endif SVR4
    		else
      			filter = NULL;


#ifdef SVR4

    		if (filter && *filter)
      			sprintf(buf,"cat %s | %s | /usr/bin/lp -d \"%s\" %s -n%d > %s 2>&1" ,
	      			full_file_name, filter, printer, 
	      			label_cmd,
	      			xv_get(pto->copies_i, PANEL_VALUE), 
              			pto->errfile);
    		else 
      			sprintf(buf, "/usr/bin/lp -c -d \"%s\" %s -n%d %s %s > %s 2>&1" ,
	      			printer,
	      			label_cmd,
	      			xv_get(pto->copies_i, PANEL_VALUE),
	      			filter ? filter : "",
	      			full_file_name, pto->errfile);
#else
    		if ((fopt == pto->other_value) && filter && *filter)
      			sprintf(buf,"cat %s | %s | /usr/ucb/lpr -P\"%s\" %s -#%d > %s 2>&1" ,
	      			full_file_name, filter, printer, 
	      			label_cmd,
	      			xv_get(pto->copies_i, PANEL_VALUE), 
              			pto->errfile);
    		else 
      			sprintf(buf, "/usr/ucb/lpr %s -#%d %s %s > %s 2>&1" ,
	      			label_cmd,
	      			xv_get(pto->copies_i, PANEL_VALUE),
	      			filter ? filter : "",
	      			full_file_name, pto->errfile);
#endif
  	}

  	if ( pto->testing )
    		FPRINTF (stdout,  MGET("printtool: test: building print command \n\"%s\"\n"), 
             		buf);
  	else if ( !system(buf) ) 
	{
    		set_print_check(1, 1, pto->check_interval, 0);
  	}
  	else 
	{
    		if ((fp = fopen(pto->errfile, "r")) != NULL)
    		{
      			fgets(buf, 80, fp);
      			fclose(fp);
      			msg(BELL, buf);
    		}
    		else
      			msg(BELL,  MGET("Print Error - check the console for more details") );

    		XV_SET(pto->frame, FRAME_BUSY, FALSE, 0);
    		return(0) ;
  	}

  	XV_SET(pto->frame, FRAME_BUSY, FALSE, 0);

  	return(0);
}



/*ARGSUSED*/
static int
print_button(pi, event)      /* Called when button pressed */
Panel_item pi ;
Event *event ;
{
  char   	*file    = (char *)xv_get(pto->file_i, PANEL_VALUE);

  print_file(file, NULL);

  return(1);
}

#if 0
/*
 * If s2 is contained in s1, return the offset, else return -1
 */
int
str_contains(s1, s2)
char s1[], s2[];
{
  register int    i = 0;
  int       notfound = 1;
  int       srchlen;  /* min length needed to search */
  int       len2 = strlen(s2);
 
  if (!s1 || !s2 || !*s1 || !*s2)
	return (-1);

  srchlen = strlen(s1) - len2;
  for (; notfound && i <= srchlen; i++)
    if (s1[i] == s2[0])
      notfound = strncmp(&s1[i], &s2[0], len2);
  if (notfound)
    return(-1);
  else
    return(i-1);
}
#endif

int
str_contains(s1, s2)
char s1[], s2[];
{
	char *str1;
	char *str2;
	char *str;

	str1 = (char *)strdup(s1);
	str2 = (char *)strdup(s2);
	if ( (str = strstr(str1, str2)) == NULL ) {
		free(str1);
		free(str2);
		return (-1);
	} else {
		free(str1);
		free(str2);
		return (1);
	}
}
 
static void
status_printer()

{
	char   buf[256], buf2[128];
	FILE   *fp = NULL;
	void   clear_list(), list_insert_end();
	char   *owner, *job, *size, *date_time, *rank, *file;
	char   *printer;
  
	printer = (char *)xv_get(pto->stack_i, PANEL_CHOICE_STRING, 
                           (int)xv_get(pto->stack_i, PANEL_VALUE));

#ifdef SVR4
	sprintf(buf,  "/usr/bin/lpstat \"%s\"" , printer);
#else
	sprintf(buf,  "/usr/ucb/lpq -P\"%s\"" , printer);
#endif

	label_icon(pto->frame, (char *)xv_get(pto->stack_i, PANEL_CHOICE_STRING, (int)xv_get(pto->stack_i, PANEL_VALUE)));
  
	if ( pto->testing )
		FPRINTF (stdout,  
			MGET("printtool: test: building status command\n\"%s\"\n") , 
			buf);
	else 
#ifdef SVR4
	{
		clear_list();

		if (username == NULL)
			msg(BELL, MGET("LOGNAME environment variable not set"));
		else
			if ((fp = popen(buf, "r")) != NULL)
			{
				int no_entry = 1;
				while(fgets(buf, sizeof(buf), fp) != NULL)
	  			{
	    				char *p1;
	
	    				if (str_contains(buf, MGET("ERROR")) != -1)
	      				{
						p1 = strstr(buf, MGET("ERROR"));
						msg(NO_BELL, buf);  /* pto->display 1st line as status line */
						label_icon(pto->frame, MGET("*ERROR*"));
	      				}
	    				else if (str_contains(buf, MGET("WARNING")) != -1)
					{
		  				p1 = strstr(buf, MGET("WARNING"));
		  				msg(NO_BELL, buf);
					}
	    				else if (str_contains(buf, MGET("Bad printcap")) != -1)
					{
		  				p1 = strstr(buf, MGET("WARNING"));
		  				msg(NO_BELL, buf);
					}
	      				else if (strlen(buf) == 0)
					{
		  				msg(NO_BELL, MGET("no entries"));
						set_print_check(0, 0, 0, 0);
					}
	    
	    /* if lpstat returns a valid print job which is not cancelled */
	    /* parse it to display the info in the correct places.        */

	    				if (str_contains(buf, username) && 
					   (str_contains(buf, MGET("cancelled")) == -1) &&
					   (str_contains(buf, MGET("canceled")) == -1))
	      				{
						char	file_buf[MAXPATHLEN];
		
						if (buf && buf[0])
		  /* break out fields to set up nicely */
		  				job = (char *) strtok(buf, " ");
						owner = (char *) strtok(NULL, " ");
						size = (char *) strtok(NULL, " ");
						date_time = (char *) strtok(NULL, "");
						
						sprintf(buf2, "%-15.15s %-9.9s %-5s %10s", job,
							owner, size, date_time);
						list_insert_end(buf2);
						no_entry = 0;
					}
				}
				if (no_entry) {
				   msg(NO_BELL, MGET("no entries"));
				   set_print_check(0, 0, 0, 0);
				}
				else {
				   char *tmpbuf =
				      (char*)xv_get(pto->frame,
				                   FRAME_LEFT_FOOTER);
				   if (tmpbuf && *tmpbuf)   /* clear footer if any msg */
				      msg(NO_BELL, MGET(""));

				}
			}
	}
#else
	if ((fp = popen(buf, "r")) != NULL)
	{
		if (fgets(buf, sizeof(buf), fp))
		{

	/*Display 1st line as status line; strip out "may need..." for space */

			if ((str_contains(buf,  "Error" )   != -1) ||
		 	   (str_contains(buf,  "Warning" ) != -1))
			{       /* some error detected */
	    			char    *p1, *p2;
	    			int     offset;
	
				if (str_contains(buf, "Error") != -1)
					label_icon(pto->frame, MGET("*ERROR*"));
				else
					set_print_check(0, 0, 0, 0);
	   	 
	    			offset = str_contains(buf,  "may need attention! " );
	    			if (offset != -1)
	      			{
					p1 = buf + offset + 20;
					p2 = buf + offset;
	
					while (*p1 != NULL)
		  				*p2++ = *p1++;
	
					*p2 = NULL;
	      			}
				msg(BELL, buf);  /* pto->display 1st line as status line */
	  		}
			else if (str_contains(buf, "no entries") != -1)
			{
				msg(NO_BELL, MGET("no entries"));
				set_print_check(0, 0, 0, 0);
			}
			else if (strlen(buf) == 0)
			{
				msg(NO_BELL, MGET("no entries"));
				set_print_check(0, 0, 0, 0);
			}
			
			clear_list();
		
			/* skip past 2nd header line */
			/* Skip to print job queue list */
	
    			while (fgets(buf, sizeof(buf), fp)) 
	  		{
	    			if (strstr (buf, "Rank"))
	      				break;
	  		}
		
			while (fgets(buf, sizeof(buf), fp)) 
	  		{
	    			int	multi_file = FALSE;
	    			char	file_buf[MAXPATHLEN];
	   	 
	      			/* break out fields to set up nicely */
	
	    			if (buf && buf[0])
	      				rank  = (char *) strtok(buf, " ");
	
	    			owner = (char *) strtok(NULL, " ");
	    			job   = (char *) strtok(NULL, " "); 
	    			file  = (char *) strtok(NULL, " "); 
	   	 
	    	/* check to see if the entry is for a multiple file 
	       	submission.  If so, remove the additional files, and 
	       	add ellipses to the file name entry. */
	   	 
	    			if (file)
	      			{
					if (file[strlen(file) - 1] == ',')
		  			{
		    				char	*prune;
		   	 
		    			/* prune the comma from the real file entry */
		   	 
		    				file[strlen(file) - 1] = NULL;
		   		 
		    				multi_file = TRUE;
		   	 
		    	/* There is at least one token left to strip out.  
		       	Keep stripping until the token has no comma. */
		   	 
		    				do
		      				{
							prune = (char *) strtok(NULL, " "); 
		      				}
		    				while (prune[strlen(prune) - 1] == ',');
		  			}
	      			}
	   	 
	    			size = (char *) strtok(NULL, " ");
	    			if ( file && EQUAL(file,  "standard" ) ) 
	      			{
					if ( size && EQUAL(size,  "input" ) ) 
		  			{
		    				file =  "stdin" ;
		    				size  = (char *) strtok(NULL, " "); 
		  			}
	      			}
	   	 
	    		/* strip out leading path from file name */
	
	    			if (file)
	      				if (*file == '/' && *file+1)
						file = (char *)strrchr(file, '/') + 1;
	   	 
	/* BUG - need to fix to handle diff. sized fonts and match title line */
	
	    			if (file)
	      			{
					if (multi_file)
		  				sprintf(file_buf, "%s, ...", file);
					else
		  				strcpy(file_buf, file);
	      			}
	    			else
	      				strcpy(file_buf, "");
	   	 
	    			sprintf(buf2, "%-7.7s %-9.9s %-15.15s %5s %9s bytes" ,
		    			rank, owner, file_buf, job, size);
	   	 
	/* BUG - change to create the list in one xv_set call for performance */
	   	 
	    			list_insert_end(buf2);
	  		}
		}
		else
		{
			msg(NO_BELL, MGET("no entries"));
			set_print_check(0, 0, 0, 0);
		}
	}
	else
	{
		msg(NO_BELL, MGET("no entries"));
		set_print_check(0, 0, 0, 0);
	}
#endif SVR4
  
	if (fp) 
		pclose(fp);
}


/*ARGSUSED*/
static void
queue_button(pi, event)
Panel_item pi ;
Event *event ;
{
  char   *printer;
  
  printer = (char *)xv_get(pto->stack_i, PANEL_CHOICE_STRING, 
                           (int)xv_get(pto->stack_i, PANEL_VALUE));
  
  msg(NO_BELL,  MGET("Checking %s print queue") , printer);
  XV_SET(pto->frame, FRAME_BUSY, TRUE, 0);

  set_print_check(pto->check_interval, 0, pto->check_interval, 0);
  status_printer();
  
  XV_SET(pto->frame, FRAME_BUSY, FALSE, 0);
  return ;
}

 
/*ARGSUSED*/
static void
remove_all_jobs(pi, event)
Panel_item pi ;
Event *event ;
{
  	char  buf[256];
  	FILE  *fp=NULL;
  	char  *printer;
  	int   n = 0;

  	printer = (char *)xv_get(pto->stack_i, PANEL_CHOICE_STRING, 
                           (int)xv_get(pto->stack_i, PANEL_VALUE));

  	XV_SET(pto->frame, FRAME_BUSY, TRUE, 0);

#ifdef SVR4

  /* remove all print jobs of a user with the  "cancel"  command */

  	sprintf(buf,  "/usr/bin/cancel -u %s" , username);
#else
  /* remove all print jobs of a user with the  "lprm -"  command */

  	sprintf(buf,  "/usr/ucb/lprm -P\"%s\" -" , printer);
#endif

  	if ( pto->testing )
    		FPRINTF (stdout,  MGET("printtool: test: building remove command \n\"%s\"\n") , 
             		buf);
  	else if ((fp = popen(buf, "r")) != NULL) 
	{
    		while (fgets(buf, sizeof(buf), fp)) 
		{
      			n++;
      			msg (NO_BELL, buf);        /* pto->display 1st line */
#ifndef SVR4
      			fgets (buf, sizeof(buf), fp);  /* ignore 2nd line */
#endif
    		}

    		if (n > 0) 
		{
      			(void) queue_button((Panel_item) NULL, (Event *) NULL);
    		}

    		msg(NO_BELL,  MGET("%d Print Job(s) Removed") , n);
  	}
  	else if (errno) 
    		console_alert ( MGET("Unable to stop print jobs") );
	
  	if (fp) pclose(fp);

  	XV_SET(pto->frame, FRAME_BUSY, FALSE, 0);
}
 

static int
remove_selection(n)
int n;
{
  char  *printer;
  char  buf[256], *entry ;
  FILE  *fp = NULL;
  char   *job, *file, *owner;

  entry = (char *)xv_get(pto->list_i, PANEL_LIST_STRING, n) ;
  
  /* break out fields */
#ifdef SVR4
  job = (char *)strtok(entry, " ");
  owner = (char *) strtok(NULL, " ");
#else
  /* throw away rank field */

  strtok(entry, " ");

  owner = (char *) strtok(NULL, " ");
  job   = (char *) strtok(NULL, " ");
  file  = (char *) strtok(NULL, " ");
#endif SVR4

  printer = (char *)xv_get(pto->stack_i, PANEL_CHOICE_STRING,
                           (int)xv_get(pto->stack_i, PANEL_VALUE));

  /* check to make sure user matches print job owner */
  if ( owner && !EQUAL(owner, getenv( "LOGNAME" )) ) {
#ifdef SVR4
    sprintf(buf,  MGET("Permision Denied: Not Owner Of Print Job ID %s") , job);
#else
    sprintf(buf,  MGET("Permision Denied: %s - Not Owner") , file);
#endif
    err_alert (buf);
    return(0);
  }

#ifdef SVR4
  /* get print job number & remove with  "cancel"  command */
  sprintf(buf,  "/usr/bin/cancel %s" , job);
#else
  /* get print job number & remove with  "lprm"  command */
  sprintf(buf,  "/usr/ucb/lprm -P\"%s\" %s" , printer, job);
#endif

  if ( pto->testing ) {
    FPRINTF (stdout,  MGET("printtool: test: building remove command \n\"%s\"\n") , 
             buf);
    return(0) ;
  }
  else 
  {
    if ((fp = popen(buf, "r")) != NULL) 
    {
      fgets (buf, sizeof(buf), fp);
#ifdef SVR4
      if (str_contains(buf,  MGET("cancelled") ) != -1)
#else   /* don't translate the following, because 4.x OS is not i18n */
      if (str_contains(buf,  "dequeued" ) != -1) 
#endif SVR4
      {
#ifdef SVR4
        msg(NO_BELL,  MGET("%s removed") , job);
#else
        msg(NO_BELL,  MGET("%s removed") , file);
#endif
        list_delete_entry_n(pto->list_i, n);
  
        /*EMPTY*/
        while (fgets(buf, sizeof(buf), fp)) ;  /* ignore the rest */
  
        return(1);
      }
      if (fp) pclose(fp);
    }
    else if (errno)
    {
#ifdef SVR4
      sprintf(buf,  MGET("Error: could not remove print job %s") , job);
#else
      sprintf(buf,  MGET("Error: could not remove %s") , file);
#endif
      console_alert (buf);
    }
  }


  return(0);
}

/*ARGSUSED*/
static void
remove_selected_jobs(pi, event)    /* Just stop user's own print job */
Panel_item pi ;
Event *event ;
{
  int  nitems = (int)xv_get(pto->list_i, PANEL_LIST_NROWS);
  int  nsel = list_num_selected(pto->list_i);
  int  n, nremoved = 0;
 
  if (!nsel) {
    msg(BELL,  MGET("Nothing has been selected") );
    return ;
  }
 
  XV_SET(pto->frame, FRAME_BUSY, TRUE, 0);

/* Remove selected items from the list. Abort operation if error occurs */

  for (n = nitems-1; n >= 0; n--)
  {
    if ( xv_get(pto->list_i, PANEL_LIST_SELECTED, n) )  {
      if ( !remove_selection(n) ) break ;
      nremoved++;
    }
  }
  msg(NO_BELL,  MGET("%d Print Job(s) Removed") , nremoved);

  XV_SET(pto->frame, FRAME_BUSY, FALSE, 0);
  return ;
}


void
clear_list()
{
  if (pto->list_i) {
    list_flush(pto->list_i);
  }
}


/* 
 *  Find/create fonts for text in the scrolling list and printtool icon.
 */
void
init_fonts()
{
  int font_size ;

  pto->font = (Xv_Font)xv_get(pto->frame, XV_FONT ) ;
  if ( !pto->font ) {
    FPRINTF(stderr,  MGET("printtool: Cannot get frame font\n") ) ;
    exit(1) ;
  }

/* get the font size in order to inherit -scale fonts */

  font_size = xv_get(pto->font, FONT_SIZE) ;

  pto->fixedfont = (Xv_Font) xv_find(pto->frame, FONT,
    FONT_FAMILY,	FONT_FAMILY_DEFAULT_FIXEDWIDTH,
    FONT_SIZE,		font_size,
    0) ;

  if ( !pto->fixedfont ) {
    FPRINTF(stderr,  MGET("printtool: Cannot get fixed font %s, size %d\n") , 
      FONT_FAMILY_DEFAULT_FIXEDWIDTH, font_size) ;
     pto->fixedfont = pto->font ;
  }
}


void
list_insert_end(text)	/* add text to end of list */
char    *text;
{
  int count ;	/* number of list items = end of list */

  count = (int)xv_get(pto->list_i, PANEL_LIST_NROWS) ;

  XV_SET(pto->list_i, 
    PANEL_LIST_INSERT, 	count,
    PANEL_LIST_STRING, 	count, text,
    PANEL_LIST_FONT, 	count, pto->fixedfont, 
    0) ;
}

static
label_icon(frame, name)
Frame frame;
char *name;
{
  Icon edit_icon = (Icon) xv_get(frame, FRAME_ICON);

  if (!edit_icon)
    FPRINTF(stderr, MGET("printtool: unable to get icon in label_icon()\n") );

  if (xv_set(edit_icon, XV_LABEL, name, 0) != 0)
    FPRINTF(stderr, MGET("printtool: unable to set icon in label_icon()\n") );

  /* xv_set actually makes a copy of all the icon fields */
  if (xv_set(frame, FRAME_ICON, edit_icon, 0) != 0)
    FPRINTF(stderr, MGET("printtool: unable to set frame in label_icon()\n") );
}


static        /* set the number of seconds to wait   */
set_print_check(initial_sec, initial_usec, interval_sec, interval_usec)    /* before checking the printer    */
int initial_sec;
int initial_usec;
int interval_sec;
int interval_usec;
{
  struct itimerval period;  /* Itimer interval */

  period.it_interval.tv_sec = interval_sec;
  period.it_interval.tv_usec = interval_usec;
  period.it_value.tv_sec = initial_sec;
  period.it_value.tv_usec = initial_usec;

  notify_set_itimer_func((Notify_client) pto->frame, (Notify_func) status_printer, ITIMER_REAL, &period, (struct itimerval *) 0);
}


/* VARARGS */
static void
#ifdef __STDC__
msg(int bell, char *fmt, ...)
#else /* __STDC__ */
msg(bell, fmt, va_alist)     /* Display message on footer */
  int bell ;
  char *fmt;
  va_dcl
#endif /* __STDC__ */
{
  va_list args;
  char buffer[512];
  int i ;

#ifdef __STDC__
  va_start(args,fmt);
#else /* __STDC__ */
  va_start(args);
#endif /* __STDC__ */

  (void)vsprintf(buffer, fmt, args);
  va_end(args);

  if (bell)
    for (i = 0; i < NUM_BEEPS; i++) window_bell(pto->frame);

  if (pto->frame)
    XV_SET(pto->frame, FRAME_LEFT_FOOTER, buffer, 0);
  else if (*buffer)
    FPRINTF(stderr,  MGET("printtool: %s\n") , buffer);
}


static void
err_alert(msg)    /* pto->display an err msg in an alert */
char *msg;
{
  notice_prompt(pto->frame, (Event *) NULL,
    NOTICE_MESSAGE_STRINGS,  msg, NULL,  
    NOTICE_BUTTON,      MGET("OK") ,   101,
    0);
}

static void
console_alert(msg)      /* pto->display alert with note to check console */
char *msg;
{
  notice_prompt(pto->frame, (Event *) NULL,
    NOTICE_MESSAGE_STRINGS,  msg,
           MGET("Check console for error messages") ,
          0,  
    NOTICE_BUTTON,      MGET("OK") ,   101,
    0);
}
static char*
pt_get_relname()
{
        char *s;
        char *relname;
        static char* pt_name;
        extern char *ds_relname();
 
        /* we now make a composite name for the tool, combining
         * "Print Tool" with a release identifier
         */
        relname = ds_relname();
        s = MGET("Print Tool");
        pt_name = malloc(strlen(relname) + strlen(s) + 2);

        sprintf(pt_name, "%s %s", s, relname);

        return (char*)pt_name;
}
