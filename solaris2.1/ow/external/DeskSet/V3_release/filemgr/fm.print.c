#ifndef lint
static char sccsid[]="@(#)fm.print.c	4.10 16 Jul 1992 Copyright (c) 1987-1991 Sun Microsystems, Inc.";
#endif

/*
 *  Copyright (c) 1987-1991 Sun Microsystems, Inc.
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

/*  This file contains those routines needed to print files in filemgr,
 *  and to create the custom print popup.
 */

#include <sys/param.h>			/* for MAXPATHLEN */
#include "fm.h"
#include "fm.extern.h"
#include "ds_popup.h"

typedef struct Custom_Print_Struct {
  Frame frame ;
  Panel panel ;
  Panel_item method_item ;
  Panel_item copies_item ;
  Panel_item print_button ;
} Custom_Print_Object ;

typedef struct Custom_Print_Struct *CPO ;

static CPO cpo ;	/* Custom Print Object */

static int cpo_make_frame  P(()) ;
static int cpo_make_panel  P(()) ;

static void cpo_done_proc  P((Frame)) ;
static void cpo_print_proc P((Panel_item, Event *)) ;
static void print_files    P((char *, int, int)) ;
static void set_print_method P(()) ;


/* 
 *  Print selected objects using bound print method or default print method.
 */

/*ARGSUSED*/
void
default_print_proc(m, mi)
Menu m ;
Menu mi ;
{
  static void print_files() ;

  MENU_PRESSED(m, mi) ;            /* for usability testing */
 
  fm_busy_cursor(TRUE, 0);
  print_files(NULL, 1, ALL_WINDOWS) ;  /* NULL =  use default printing */
  fm_busy_cursor(FALSE, 0) ;
}


/*  
 *  Create the custom print popup which allows the user to print all
 *  selected files with a special print method.
 */

/*ARGSUSED*/
void
custom_print_popup(m, mi)
Menu m ;
Menu_item mi ;
{
  static int cpo_make_frame(), cpo_make_panel() ;

  MENU_PRESSED(m, mi) ;		/* for usability testing */

  /* if the popup already exists, just show it on the screen */
  if (cpo && cpo->frame) {
    set_print_method() ;
    xv_set(cpo->frame, XV_SHOW, TRUE, FRAME_CMD_PUSHPIN_IN, FALSE, 0) ;
    return ;
  }

  /* otherwise, create the popup and position it */
  cpo = (CPO) LINT_CAST(malloc(sizeof(Custom_Print_Object))) ;

  if (!cpo || !cpo_make_frame() || !cpo_make_panel()) {
    if (cpo->frame) (void)xv_destroy_safe(cpo->frame) ;
    fm_msg(TRUE, Fm.msg[XV_CREATE_ERROR]) ;
    return ;
  }

  window_fit(cpo->frame) ;
  ds_position_popup(Fm.frame[0], cpo->frame, DS_POPUP_RIGHT) ;
  set_print_method() ;
  XV_SET(cpo->frame, XV_SHOW, TRUE, 0);
}


static void
set_print_method()   /* Set print method for selected item(s) in popup. */
{
  char *pm  = NULL ;                 /* Pointer to print method. */
  File_Pane_Object **f_p, **l_p ;    /* Files array pointers */
  int i ;
  int start = 0 ;                    /* Start window number. */
  int end = Fm.num_win+1 ;           /* End window number. */
  Boolean found = FALSE ;
  Boolean multiple = FALSE ;         /* Set true for multiple selections. */

  for (i = start; i <= end; i++)
    {
      l_p = Fm.file[i]->object + Fm.file[i]->num_objects ;
      for (f_p = Fm.file[i]->object; f_p != l_p; f_p++)
      if ((*f_p)->selected)
        {         
          pm = get_print_method(*f_p) ;
          if (found == TRUE)
            {
              multiple = TRUE ;
              break ;
            }
          else found = TRUE ;
        }
    }
  if (pm && multiple == FALSE) XV_SET(cpo->method_item, PANEL_VALUE, pm, 0) ;
  else                         XV_SET(cpo->method_item, PANEL_VALUE, "", 0) ;
}


static int
cpo_make_frame()
{
  static void cpo_done_proc() ;

  cpo->frame = xv_create(Fm.frame[0], FRAME_CMD, 
    XV_LABEL, LGET("File Manager: Custom Print Properties"),
    WIN_IS_CLIENT_PANE,
    FRAME_SHOW_FOOTER,          FALSE,
    FRAME_SHOW_LABEL,           TRUE,
    FRAME_NO_CONFIRM,           TRUE,
    FRAME_DONE_PROC,            cpo_done_proc,
    0);
  return(cpo->frame ? 1 : 0);
}


static int
cpo_make_panel()
{
  int row = 0 ;
  static void cpo_print_proc();

  /* command frame already comes with a panel, so use that one */
  cpo->panel = (Panel)xv_get(cpo->frame, FRAME_CMD_PANEL);

  if (!cpo->panel) 
    return(0) ;
  else
    XV_SET(cpo->panel, XV_HELP_DATA, "filemgr:Custom_Print_Panel", 
		       WIN_CMS, Fm.cmd_cms, 0) ;

  cpo->method_item = xv_create(cpo->panel, PANEL_TEXT,
    PANEL_LABEL_STRING, LGET("Print Method:"),
    PANEL_LABEL_BOLD, 		TRUE,
    PANEL_VALUE_DISPLAY_LENGTH, 25,
    PANEL_VALUE_STORED_LENGTH, 	80,
    PANEL_ITEM_Y, 		xv_row(cpo->panel, row++),
    XV_HELP_DATA,   		"filemgr:Custom_Print_Print_Method",
    0);  
 
  cpo->copies_item = xv_create(cpo->panel, PANEL_NUMERIC_TEXT,
    PANEL_LABEL_STRING,         LGET("Copies:"),
    PANEL_LABEL_BOLD, 		TRUE,
    PANEL_VALUE_DISPLAY_LENGTH, 2,
    PANEL_VALUE_STORED_LENGTH, 	2,
    PANEL_MIN_VALUE, 		1,
    PANEL_MAX_VALUE, 		99,
    PANEL_ITEM_Y, 		xv_row(cpo->panel, row++),
    XV_HELP_DATA,   		"filemgr:Custom_Print_Copies",
    0);  

  cpo->print_button = xv_create(cpo->panel, PANEL_BUTTON,
    PANEL_LABEL_STRING,         LGET("Print"),
    PANEL_NOTIFY_PROC, 		cpo_print_proc,
    XV_X,			0,
    PANEL_ITEM_Y, 		xv_row(cpo->panel, row),
    XV_HELP_DATA,   		"filemgr:Custom_Print_Print",
    0);

/* XXX need to add cancel button */

  /* center items around the colon ":" */
 
  ds_justify_items(cpo->panel, FALSE) ;
  window_fit(cpo->panel);
  ds_center_items(cpo->panel, row, cpo->print_button, NULL);
  return(1);
}


static void
cpo_done_proc(frame)
Frame frame ;
{
  XV_SET(frame, XV_SHOW, FALSE, 0) ;
}


Boolean
valid_print_cmd()
{
  char *method = (char *)xv_get(cpo->method_item, PANEL_VALUE) ;
  extern Boolean find_pattern() ;
 
/* make sure print command is not empty */
 
  if ( !method || isempty((WCHAR *) method) ) 
  {
    fm_msg(TRUE, EGET("Please enter a print method")) ;
    return FALSE ;
  }
 
/* check UNIX command for $FILE */
 
  if ( !find_pattern(method, "$FILE") )            /* check for $FILE */
  {
    extern int give_file_warning() ;
    int choice ;
    char buf[256] ;
 
    /* give warning and get user's choice */
    choice = give_file_warning() ;
 
    if ( choice == 100 ) /* do nothing. */ ;    /* user continued */
    else if ( choice == 101 )
      return FALSE ;                            /* user cancelled */
    else if ( choice == 102 ) {
      sprintf(buf, "%s $FILE", method) ;        /* user wants $FILE added */
      XV_SET(cpo->method_item, PANEL_VALUE, buf, 0) ;
    }
    else
      ERR_EXIT(EGET("Invalid notice value returned")) ;
  }
 
  return TRUE ;
}


/*ARGSUSED*/
static void
cpo_print_proc(item, event)
Panel_item item ;
Event *event ;
{
  char *method = (char *)xv_get(cpo->method_item, PANEL_VALUE) ;
  int   copies = (int)xv_get(cpo->copies_item, PANEL_VALUE) ;
  static void print_files() ;

  PANEL_PRESSED(item, event) ;    /* for usability testing */

  if ( !valid_print_cmd() ) {
    /* do this so XView will not dismiss the possibly unpinned popup */
    (void)xv_set(item, PANEL_NOTIFY_STATUS, XV_ERROR, 0);
    return ;
  }

  print_files(method, copies, ALL_WINDOWS) ;	
}

/*  
 *  print_files() inits the print job, including getting the print
 *  method, looping thru the windows, and finding selected files.
 *  It is used by both default and custom print routines.
 *  
 *  Default Printing:
 *
 *  Passing a NULL method will force the routine to look first at the
 *  print method associated with the filetype of the file.  If this
 *  does not exist, then it will default to the print method defined
 *  on the tools property sheet.
 *
 *  Custom Printing:
 *
 *  Passing a method will force the routine to try and execute the
 *  the print command copies times.
 *
 *  COPIES is used for both default & custom printing.
 *
 *  wno is used for both default & custom printing.  If it is set to
 *  ALL_WINDOWS, then all selected files in all panes will be printed.
 *  Otherwise, only the selected files in window wno will be printed.
 */
static void
print_files(method, copies, wno)
char *method ;
int copies ;
int wno ;
{
  extern char *get_print_method() ;
  register File_Pane_Object **f_p, **l_p;  /* Files array pointers */
  int error, i, j ;
  int start = 0, end = Fm.num_win+1 ;	/* start & end windows */
  Boolean found = FALSE ;
  char cmd[MAX_CMD_LEN+1] ;

  cmd[0] = NULL ;

  if (wno != ALL_WINDOWS) 		/* if all panes are to be printed */
    start = end = wno ;			/* set start & end appropiately */

  for (i=start; i<=end; i++) 		/* loop thru affected windows */ 
  {
    /* loop thru selected items in window */
    fm_chdir(i) ;
    f_p = Fm.file[i]->object ;
    l_p = Fm.file[i]->object + Fm.file[i]->num_objects ;
    for (; f_p != l_p; f_p++)
      if ((*f_p)->selected)
      {  
        cmd[0] = NULL ;
        found = TRUE ;
        if ( !method )		/* use default print */
        {
          char *pm ;		/* print method ptr */

          pm = get_print_method(*f_p) ;

          if ( pm )
            STRCPY(cmd, (char *)pm) ;
        }
        else			/* use custom print */
          STRCPY(cmd, method) ;

        if (!cmd || isempty((WCHAR *) cmd)) 
        {
/* XXX
          fm_msg(TRUE, EGET("No print method defined for %s"), (*f_p)->name) ;
*/
          SPRINTF(cmd, EGET("No print method defined for %s"), (*f_p)->name) ;
          (void)notice(cmd, "Ok", NULL) ;
          return ;	/* stop printing all files if error detected */
        }
        
        /* expand $FILE & $ARG */
        (void) expand_keywords(cmd, (char *) Fm.file[i]->path,
                                    (char *) (*f_p)->name, (char *) NULL) ;	

        fm_msg(FALSE,  MGET("Printing %s -- errors may display on console or cmdtool"), (*f_p)->name);
        for (j = 0; j < copies; j++)
          {
            fm_busy_cursor(TRUE, i) ;
            error = fm_run_str(cmd, FALSE) ;
            fm_busy_cursor(FALSE, i) ;
            if (error)
              {
                fm_msg(TRUE,  MGET("Unable to print %s"), (*f_p)->name) ;
                return ;     /* Stop printing all files if error detected. */
              }
            else fm_clrmsg() ;
          }
      }  
  }
 
  if (found == FALSE)
    fm_msg(TRUE, EGET("No Files Selected")) ;
}
