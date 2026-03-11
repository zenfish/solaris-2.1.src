#ifndef lint
static char sccsid[]="@(#)fm.props.c	4.10 17 Aug 1992 Copyright (c) 1987-1991 Sun Microsystems, Inc.";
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

#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>

#include <xview/xview.h>
#include <xview/panel.h>
#include <xview/canvas.h>
#include <xview/scrollbar.h>
#include <xview/alert.h>

#include "fm.h"
#include "fm.extern.h"
#include "ds_popup.h"

#define TEXT_LINE_LENGTH  30

typedef struct Props_Struct {
  Frame frame ;
  Panel panel ;

  Panel_item editor_i ;		/* editor toggle */
  Panel_item other_editor_i ;	/* other editor text item */
  Panel_item delete_i ;		/* delete preference toggle */
  Panel_item filter_i ;		/* View filter pattern toggle */
  Panel_item print_i ;		/* default print method text item */
  Panel_item width_i ;		/* number of filename chars to view item */
  Panel_item apply_b ;		/* apply button */
  Panel_item reset_b ;		/* reset button */

#ifdef DISKETTE_SUPPORT
  Panel_item disk_i ;		/* diskette detection on toggle */
  Panel_item disk_device_i ;	/* diskette device text item */
#endif /*DISKETTE_SUPPORT*/

#ifdef CD_SUPPORT
  Panel_item cd_i ;		/* cd detection on toggle */
  Panel_item cd_device_i ;	/* cd device text item */
#endif /*CD_SUPPORT*/

} Props_Object, *PO ;

static PO po = NULL ;			/* Props Object ptr */

static int po_make_frame         P(()) ;
static int po_make_panel         P(()) ;

static void po_apply_proc        P((Panel_item, Event *)) ;
static void po_done_proc         P(()) ;
static void po_reset_proc        P((Panel_item, Event *)) ;
static void po_show_other_editor P((Panel_item, Event *)) ;


/*
 *  Get the default open method
 */
char *
get_default_open_method(fpo, useEditor)
File_Pane_Object *fpo ;
Boolean useEditor ;
{
  char *method = NULL ;
  static char buf[128] ;

  if ( fpo->type == FT_DOC || 
       (fpo->type == FT_APP && useEditor ) )
  {
    if ( Fm.editor == FM_TEXTEDIT )
    {
      SPRINTF(buf, "%s", "textedit $ARG $FILE") ;
      method = (char *)buf ;
    }
    else 
    {
      method = (char *)Fm.other_editor ;
      if ( method && isempty((WCHAR *) method) )
        method = NULL ;
    }
  }
  else if ( fpo->type == FT_APP )
  {
    SPRINTF(buf, "%s", fpo->name) ;
    method = (char *)buf ;
  }

  /* XXX need to add check to CE for default */

  return(method) ;
}


/*
 *  Get the default print method
 */
char *
get_default_print_method()
{
  char *method ;

  method = (char *)Fm.print_script ;
  if ( method && isempty((WCHAR *) method) )
    method = NULL ;

  /* XXX need to add check to CE for default */

  return(method) ;
}


/*
 * Props popup done proc
 */
static void
po_done_proc()
{
  xv_destroy_safe(po->frame);
  po->frame = NULL;
}


/*
 * Make the frame for the Props popup
 */
static int
po_make_frame()
{
  po->frame = xv_create(Fm.frame[FM_WIN], FRAME_CMD,
    XV_LABEL,    	LGET("File Manager: Tool Properties"),
    WIN_IS_CLIENT_PANE,
    FRAME_SHOW_FOOTER,  FALSE,
    FRAME_SHOW_LABEL,   TRUE,
    FRAME_NO_CONFIRM,   TRUE, 
    FRAME_DONE_PROC,   	po_done_proc,
    0);

  return(po->frame ? 1 : 0);
}   


/*
 *  Show props popup other editor text item (if needed)
 */
/*ARGSUSED*/
static void
po_show_other_editor(pi, event)
Panel_item pi ;
Event *event ;
{
  PANEL_PRESSED(pi, event) ;		/* for usability studies */ 

  XV_SET(po->other_editor_i, XV_SHOW, 
    (int)xv_get(po->editor_i, PANEL_VALUE) == FM_OTHER_EDITOR, 0);
}


/*
 * Make the panel for the Props popup
 */
static int
po_make_panel()
{
  int row = 0 ;
  static void po_apply_proc(), po_reset_proc() ;

  /* command panel has a command panel, so use it */
  po->panel = (Panel)xv_get(po->frame, FRAME_CMD_PANEL);
  XV_SET(po->panel, WIN_CMS, Fm.cmd_cms, NULL);

  if (!po->panel) return(0) ;

/* print text item */

  po->print_i = xv_create(po->panel, PANEL_TEXT,
    PANEL_LABEL_STRING, 	LGET("Default Print Script:"),
    PANEL_LABEL_BOLD, 		TRUE,
    PANEL_VALUE_DISPLAY_LENGTH, TEXT_LINE_LENGTH,
    PANEL_VALUE_STORED_LENGTH, 	255,
    PANEL_VALUE, 		Fm.print_script,
    PANEL_ITEM_Y, 		xv_row(po->panel, row++),
    XV_HELP_DATA,   		"filemgr:Props_Default_Print_Script",
    0);

/* filter text item */

  po->filter_i = xv_create(po->panel, PANEL_TEXT,
    PANEL_LABEL_STRING, 	LGET("View Filter Pattern:"),
    PANEL_LABEL_BOLD, 		TRUE,
    PANEL_VALUE_DISPLAY_LENGTH, TEXT_LINE_LENGTH,
    PANEL_VALUE_STORED_LENGTH, 	80,
    PANEL_VALUE, 		Fm.filter,
    PANEL_ITEM_Y, 		xv_row(po->panel, row++),
    XV_HELP_DATA,   		"filemgr:Props_View_Filter_Pattern",
    0);

/* width numeric text item */
  
  if ( Fm.num_file_chars <= 0 || Fm.num_file_chars > 255 )
    Fm.num_file_chars = 15 ;	/* default number of chars wide */

  po->width_i = xv_create(po->panel, PANEL_NUMERIC_TEXT,
    PANEL_LABEL_STRING, 	LGET("Longest Filename:"),
    PANEL_LABEL_BOLD, 		TRUE,
    PANEL_VALUE_DISPLAY_LENGTH, 3,
    PANEL_VALUE_STORED_LENGTH, 	3,
    PANEL_MIN_VALUE, 		1,
    PANEL_MAX_VALUE, 		255,
    PANEL_VALUE, 		Fm.num_file_chars,
    PANEL_ITEM_Y, 		xv_row(po->panel, row++),
    XV_HELP_DATA,   		"filemgr:Props_Longest_Filename",
    0);

#ifdef CD_SUPPORT
/* compact disk detection toggle */

  po->cd_i = xv_create(po->panel, PANEL_CHOICE,
    PANEL_LABEL_STRING, 	LGET("Compact Disk Detection:"),
    PANEL_LABEL_BOLD,   	TRUE,
    PANEL_CHOICE_STRINGS,
      LGET("Automatic"),
      LGET("Off"),
      0,
    PANEL_VALUE,   		!Fm.check_cd,
    PANEL_ITEM_Y,  		xv_row(po->panel, row),
    XV_HELP_DATA,  		"filemgr:Props_Compact_Disk_Detection",
    0) ;

/* compact disk device text item */

  po->cd_device_i = xv_create(po->panel, PANEL_TEXT,
    PANEL_LABEL_STRING, 	LGET("Compact Disk Device:"),
    PANEL_LABEL_BOLD,           TRUE,
    PANEL_VALUE_DISPLAY_LENGTH, 10,
    PANEL_VALUE_STORED_LENGTH,  20,
    PANEL_VALUE,                Fm.cd_name,
    PANEL_ITEM_Y,   		xv_row(po->panel, row++),
    XV_HELP_DATA,   		"filemgr:Props_Compact_Disk_Device",
    0) ;
#endif /*CD_SUPPORT*/

#ifdef DISKETTE_SUPPORT
/* diskette detection toggle */

  po->disk_i = xv_create(po->panel, PANEL_CHOICE,
    PANEL_LABEL_STRING, 	LGET("Diskette Detection:"),
    PANEL_LABEL_BOLD,   	TRUE,
    PANEL_CHOICE_STRINGS,
      LGET("Automatic"),
      LGET("Off"),
      0,
    PANEL_VALUE,   		!Fm.check_diskette,
    PANEL_ITEM_Y,  		xv_row(po->panel, row),
    XV_HELP_DATA,  		"filemgr:Props_Diskette_Detection",
    0) ;

/* diskette device text item */

  po->disk_device_i = xv_create(po->panel, PANEL_TEXT,
    PANEL_LABEL_STRING,         LGET("Diskette Device:"),
    PANEL_LABEL_BOLD,           TRUE,
    PANEL_VALUE_DISPLAY_LENGTH, 10,
    PANEL_VALUE_STORED_LENGTH,  20,
    PANEL_VALUE,                Fm.diskette_name,
    PANEL_ITEM_Y,   		xv_row(po->panel, row++),
    XV_HELP_DATA,   		"filemgr:Props_Diskette_Device",
    0) ;
#endif /*DISKETTE_SUPPORT*/

/* delete toggle */

  po->delete_i = xv_create(po->panel, PANEL_CHOICE,
    PANEL_LABEL_STRING, 	LGET("Delete:"),
    PANEL_LABEL_BOLD, 		TRUE,
    PANEL_CHOICE_STRINGS,
       LGET("to wastebasket"),
       LGET("really delete"),
      0,
    PANEL_LAYOUT, 		PANEL_HORIZONTAL, 
    PANEL_VALUE, 		!Fm.confirm_delete,
    PANEL_ITEM_Y, 		xv_row(po->panel, row++),
    XV_HELP_DATA,   		"filemgr:Props_Delete",
    0);

/* editor toggle */

  po->editor_i = xv_create(po->panel, PANEL_CHOICE,
    PANEL_LABEL_STRING, 	LGET("Default Document Editor:"),
    PANEL_LABEL_BOLD, 		TRUE,
    PANEL_CHOICE_STRINGS, 
      LGET("texteditor"), 
      LGET("Other:"), 
      0,
    PANEL_LAYOUT, 		PANEL_HORIZONTAL, 
    PANEL_NOTIFY_PROC, 		po_show_other_editor,
    PANEL_VALUE, 		Fm.editor,
    PANEL_ITEM_Y, 		xv_row(po->panel, row++),
    XV_HELP_DATA,   		"filemgr:Props_Default_Document_Editor",
    0);

/* other editor text item */

  po->other_editor_i = xv_create(po->panel, PANEL_TEXT,
    PANEL_VALUE_DISPLAY_LENGTH, TEXT_LINE_LENGTH,
    PANEL_VALUE_STORED_LENGTH,  255,
    PANEL_VALUE, 		Fm.other_editor,
    PANEL_ITEM_Y, 		xv_row(po->panel, row++),
/* need to set XV_SHOW to true for ds_justify_items() to work */
    XV_SHOW, 			TRUE,
    XV_HELP_DATA,   		"filemgr:Props_Default_Document_Editor",
    0);

/* apply button */

  po->apply_b = xv_create(po->panel, PANEL_BUTTON,
    PANEL_LABEL_STRING,  	LGET("Apply"),
    PANEL_NOTIFY_PROC, 		po_apply_proc,
    XV_X, 			0,
    PANEL_ITEM_Y, 		xv_row(po->panel, row),
    XV_HELP_DATA,   		"filemgr:apply",
    0);

/* reset button */

  po->reset_b = xv_create(po->panel, PANEL_BUTTON,
    PANEL_LABEL_STRING,  	LGET("Reset"),
    PANEL_NOTIFY_PROC, 		po_reset_proc,
    XV_HELP_DATA,   		"filemgr:reset",
    0);

/* center items around the colon ":" */
 
  ds_justify_items(po->panel, FALSE) ;

/* turn the other editor item off after ds_justify_items() */
  XV_SET(po->other_editor_i, XV_SHOW, Fm.editor == FM_OTHER_EDITOR, 0) ;

  window_fit(po->panel);
  ds_center_items(po->panel, row, po->apply_b, po->reset_b, NULL);
  return(1) ;
}


/*ARGSUSED*/
int
fm_props(m, mi)
Menu m ;
Menu_item mi ;
{

  MENU_PRESSED(m, mi) ;    /* for usability testing */

  if ( po && po->frame )
  {
    /* if already created, then make visible */
    XV_SET(po->frame, XV_SHOW, TRUE, 0);
    return;
  }

  /* otherwise, create the popup and position it */
  po = (PO)LINT_CAST(malloc(sizeof(Props_Object))) ;

  if ( !po || !po_make_frame() || !po_make_panel() ) 
  {
    if (po->frame) (void)xv_destroy_safe(po->frame) ;
    fm_msg(TRUE, Fm.msg[XV_CREATE_ERROR]) ;
    return ;
  }
  
  window_fit(po->frame) ;
  ds_position_popup(Fm.frame[0], po->frame, DS_POPUP_RIGHT) ;
  XV_SET(po->frame, XV_SHOW, TRUE, 0);
}
    

Boolean
find_pattern(s, pat)
  char *s ;	/* string to search */
  char *pat ;	/* pattern to search for */
{
  char *cp ;	/* current pointer */

  for ( cp = s ; *cp ; cp++ )
    if ( *cp == *pat && EQUALN(cp, pat) )
      return TRUE ;	/* found */

  return FALSE ;	/* not found */
}


int
give_file_warning()
{
  int result ;

  result = notice_prompt(Fm.frame[0], NULL,
    NOTICE_MESSAGE_STRINGS,

MGET( "If you want this command to operate on the file(s)\nyou've selected you must include the word $FILE in\nyour command where the filename should appear.\n\nYou may ignore this warning and apply the command as\nyou wrote it, cancel the Apply, or have $FILE automatically\nappended to the end of your command."),
      0,

    NOTICE_BUTTON,	MGET("Continue"),	100,
    NOTICE_BUTTON,	MGET("Cancel"),		101,
    NOTICE_BUTTON,	MGET("Add $FILE"),	102,
    0) ;

  return result ;
}


Boolean
po_valid_values()
{
  char *s, buf[256] ;

  /* check other editor */

  s = (char *)xv_get(po->other_editor_i, PANEL_VALUE);

  if (!EQUAL((char *)Fm.other_editor, s))	/* other editor changed? */
  {
    if ( !find_pattern(s, "$FILE") )		/* check for $FILE */
    {
      int choice ;

      /* give warning and get user's choice */
      choice = give_file_warning() ;

      if (choice == 100) /* do nothing. */ ;	/* user continued */
      else if ( choice == 101 )
	return FALSE ;				/* user cancelled */
      else if ( choice == 102 ) {
        sprintf(buf, "%s $FILE", s) ;		/* user wants $FILE added */
        XV_SET(po->other_editor_i, PANEL_VALUE, buf, 0) ;
      }
      else
        ERR_EXIT(EGET("Invalid notice value returned")) ;
    }
  }

  /* check printer */

  s = (char *)xv_get(po->print_i, PANEL_VALUE);

  if (!EQUAL((char *)Fm.print_script, s))	/* printer changed? */
  {
    if ( !find_pattern(s, "$FILE") )		/* check for $FILE */
    {
      int choice ;

      /* give warning and get user's choice */
      choice = give_file_warning() ;

      if (choice == 100) /* do nothing. */ ;	/* user continued */
      else if ( choice == 101 )
	return FALSE ;				/* user cancelled */
      else if ( choice == 102 ) {
        sprintf(buf, "%s $FILE", s) ;		/* user wants $FILE added */
        XV_SET(po->print_i, PANEL_VALUE, buf, 0) ;
      }
      else
        ERR_EXIT(EGET("Invalid notice value returned")) ;
    }
  }

  return TRUE ;
}


/*ARGSUSED*/
static void
po_apply_proc(pi, event)
Panel_item pi ;
Event *event ;
{
  register int i;   	/* Temp value to compare against current */
  char *s_p;      	/* Compare old value */
  BYTE redisplay=0;     /* Do (and how) we need to display folder? */
#ifdef DISKETTE_SUPPORT
  char dname[20] ;
#endif /*DISKETTE_SUPPORT*/

  PANEL_PRESSED(pi, event) ;		/* for usability studies */

  /* check to see if the values are valid */
  if ( !po_valid_values() ) {
    /* do this so XView will not dismiss the possibly unpinned popup */
    (void)xv_set(pi, PANEL_NOTIFY_STATUS, XV_ERROR, 0);
    return ;				/* err msg already given */
  }

  /* PROPERTIES THAT WOULD MAKE US REFRESH THE SCREEN */

  i = (int)xv_get(po->width_i, PANEL_VALUE) ;
  if ( i != Fm.num_file_chars )
  {
    Fm.num_file_chars = i;
    redisplay = FM_STYLE_FOLDER;
  }

  s_p = (char *)xv_get(po->filter_i, PANEL_VALUE);
  if (strcmp((char *)Fm.filter, s_p))
  {
    redisplay = FM_BUILD_FOLDER;
    STRCPY((char *)Fm.filter, s_p);
  }

#ifdef CD_SUPPORT
  Fm.check_cd = !(Boolean) xv_get(po->cd_i, PANEL_VALUE) ;
  STRCPY(Fm.cd_name, (char *) xv_get(po->cd_device_i, PANEL_VALUE)) ;
#endif /*CD_SUPPORT*/

#ifdef DISKETTE_SUPPORT
  Fm.check_diskette = !(Boolean) xv_get(po->disk_i, PANEL_VALUE) ;
  STRCPY(Fm.diskette_name, (char *) xv_get(po->disk_device_i, PANEL_VALUE)) ;
  if (Fm.check_diskette == TRUE)
    {
      SPRINTF(dname, "/dev/r%s", Fm.diskette_name) ;
      if ((Fm.diskette_fd = open(dname, O_RDONLY | O_NDELAY)) == -1)
        {
          fm_msg(TRUE, LGET("Couldn't access diskette drive.")) ;
          Fm.check_diskette = FALSE ;
          XV_SET(po->disk_i, PANEL_VALUE, !Fm.check_diskette, 0) ;
        }
    }
  else if (Fm.diskette_fd != -1) CLOSE(Fm.diskette_fd) ;
#endif /*DISKETTE_SUPPORT*/

  /* PROPERTIES THAT WON'T AFFECT FOLDER DISPLAY */

  Fm.confirm_delete = !(Boolean)xv_get(po->delete_i, PANEL_VALUE);
  Fm.editor = (short)xv_get(po->editor_i, PANEL_VALUE);
  read_str((char **) &Fm.other_editor,
           (char*) xv_get(po->other_editor_i, PANEL_VALUE)) ;
  STRCPY((char *)Fm.print_script, (char*)xv_get(po->print_i, PANEL_VALUE));
 
  /* Reread directory if change */
 
  if (redisplay)
  {
    for (i=0; i<Fm.num_win; i++)
      if (Fm.frame[i])
        fm_display_folder(redisplay, i);
    fm_drawtree(TRUE);
  }
 
  write_resources();
}


/*ARGSUSED*/
static void
po_reset_proc(item, event)
Panel_item item ;
Event *event ;
{
  PANEL_PRESSED(item, event) ;		/* for usability studies */

  XV_SET(po->editor_i, PANEL_VALUE, Fm.editor, 0);
  XV_SET(po->delete_i, PANEL_VALUE, !Fm.confirm_delete, 0);
  XV_SET(po->filter_i, PANEL_VALUE, Fm.filter, 0);
  XV_SET(po->print_i, PANEL_VALUE, Fm.print_script, 0);
  XV_SET(po->other_editor_i, PANEL_VALUE, Fm.other_editor, 0);
  XV_SET(po->width_i, PANEL_VALUE, Fm.num_file_chars, 0);
  po_show_other_editor(NULL, NULL);

#ifdef CD_SUPPORT
  XV_SET(po->cd_i,     PANEL_VALUE, !Fm.check_cd, 0) ;
  XV_SET(po->cd_device_i, PANEL_VALUE, Fm.cd_name,   0) ;
#endif /*CD_SUPPORT*/

#ifdef DISKETTE_SUPPORT
  XV_SET(po->disk_i,     PANEL_VALUE, !Fm.check_diskette, 0) ;
  XV_SET(po->disk_device_i, PANEL_VALUE, Fm.diskette_name,   0) ;
#endif /*DISKETTE_SUPPORT*/

  /* do this so XView will not dismiss the possibly unpinned popup */ 
  (void)xv_set(item, PANEL_NOTIFY_STATUS, XV_ERROR); 
}
