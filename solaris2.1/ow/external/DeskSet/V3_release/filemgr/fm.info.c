#ifndef lint
static char sccsid[]="@(#)fm.info.c	4.20 17 Aug 1992 Copyright (c) 1987-1991 Sun Microsystems, Inc.";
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

/*
 *  This file contains those routines needed to create and show 
 *  the file information popup.
 *
 *  In order to accomplish "indeterminate selection" (see OL specs)
 *  when more than one file is selected, the panel items are created
 *  in label-value pairs, i.e. a label and a value panel item is created
 *  for each file property item we are displaying.
 *
 *  This approach is taken since there is no toolkit support for correct
 *  indeterminate selection.  I love XView...
 */

#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/file.h>
#ifdef SVR4
#include <sys/mnttab.h>			/* for MOUNTED */
#include <sys/statvfs.h>		/* for MOUNTED */
#else  /* SVR4 */
#include <mntent.h>			/* for MOUNTED */
#include <sys/vfs.h>			/* for statfs() */
#endif /* SVR4 */
#include <pwd.h>			/* for getpwuid() */
#include <grp.h>			/* for getgrgid() */
#include <utmp.h>			/* for struct utmp */
#include <sys/param.h>			/* for MAXPATHLEN */
#include <sys/stat.h>			/* for stat() */
#include <xview/notice.h>		/* for notice package */

#include "fm.h"
#include "fm.extern.h"
#include "ds_popup.h"

/* enumerated panel items on the file info popup */
enum fio_items {
	FILE_NAME, 	/* the following are label-value pairs */
	OWNER, 
	GROUP, 
	BITE_SIZE,
	MOD_TIME, 
	ACCESS_TIME, 
	FILE_TYPE, 
	PERM,
	OWNER_PERM,
	GROUP_PERM,
	WORLD_PERM,
	OPEN_METHOD,
	PRINT_METHOD,
	MOUNT_POINT,
	MOUNT_FROM,
	FREE_SPACE,
	ICON_ITEM,	/* these next items are not label-value pairs */
	CONTENTS,
	TOGGLES,
	APPLY_BUTTON,
	RESET_BUTTON
} ;


/* 
 * for get_name() and get_group() functions
 */
struct  utmp utmp;
#define NMAX  (sizeof(utmp.ut_name))
#define MINUID  -2    		/* for nfs */
#undef  MAXUID
#define MAXUID  2048
#define MAXGID  300

/*
 * Adjust these if more toggles or enumerated items are added
 */                                  
#define NUM_ITEMS	21	/* number of enumerated panel items above */
#define NUM_TOGGLES 	9	/* number of toggles for file permissions */
#define TEXT_LENGTH  	22	/* length of text field */

typedef struct File_Info_Struct {

/* Panel popup items */
  Frame frame ;
  Panel panel ;
  Panel_item label[NUM_ITEMS] ;		/* label items, never inactive */
  Panel_item value[NUM_ITEMS] ;		/* value items, maybe inactive */
  Panel_item toggle[NUM_TOGGLES] ;	/* more value items, maybe inactive */

/* State variables - used for apply, reset procs */
  char *f_owner ;			/* 1st owner name */
  char *f_group ;			/* 1st group name */
  struct stat f_status ;		/* 1st file permissions status */

/* Misc variables */
  char *fullname ;			/* curr file's full pathname */
  char *basename ;			/* curr file's base name only */
  int nseln ;				/* number of files currently selected */
  struct stat status ;			/* current file status */

} File_Info_Object, *FIO ;

static FIO fio ;			/* File Info Object */

static char *fio_add_commas             P((off_t)) ;

static int fio_apply_change             P((char *)) ;
static int fio_compare_and_update_panel P((File_Pane_Object *, int, int)) ;
static int fio_make_frame               P(()) ;
static int fio_make_panel               P(()) ;
static int fio_prefix                   P((register char *, register char *)) ;
static int fio_toggle_to_int            P(()) ;

static void fio_activate_panel_item     P((Panel_item, Event *)) ;
static void fio_apply_proc              P((Panel_item, Event *)) ;
static void fio_clear_panel             P(()) ;
static void fio_done_proc               P((Frame)) ;
static void fio_file_free               P(()) ;
static void fio_folder_by_content       P((Panel_item, Event *)) ;
static void fio_reset_proc              P((Panel_item, Event *)) ;
static void fio_set_panel_value         P((int, char *, int)) ;
static void fio_setup_help_strings      P((char *[])) ;
static void fio_setup_label_strings     P((char *[])) ;
static void fio_update_panel            P(()) ;
static void set_toggles                 P((struct stat, int)) ;


/*  
 *  Create the file info popup
 */

/*ARGSUSED*/
void
file_info_popup(m, mi)
Menu m ;
Menu_item mi ;
{
  static int fio_make_frame(), fio_make_panel() ;
  static void fio_update_panel() ;

  MENU_PRESSED(m, mi) ;		/* for usability testing */

  /* if the popup already exists, just show it on the screen */
  if ( !fio || !fio->frame ) 
  {
    /* otherwise, create the popup and position it */
    fio = (FIO)fm_malloc(sizeof(File_Info_Object)) ;

    if ( !fio || !fio_make_frame() || !fio_make_panel() ) 
    {
      if (fio->frame) (void)xv_destroy_safe(fio->frame) ;
      fm_msg(TRUE, Fm.msg[XV_CREATE_ERROR]) ;
      return ;
    }
    ds_position_popup(Fm.frame[0], fio->frame, DS_POPUP_RIGHT) ;
  }

  fio_update_panel() ;
  window_fit(fio->panel);
  ds_center_items(fio->panel, -1,
	fio->value[APPLY_BUTTON],
	fio->value[RESET_BUTTON], 
	NULL);
  window_fit(fio->frame);
  XV_SET(fio->frame, XV_SHOW, TRUE, 0);
  Fm.fprops_showing = TRUE ;
}


static int
fio_make_frame()
{
  static void fio_done_proc() ;

  fio->frame = xv_create(Fm.frame[0], FRAME_CMD, 
    XV_LABEL, LGET("File Manager: File Properties"),
    WIN_IS_CLIENT_PANE,
    FRAME_SHOW_FOOTER,          FALSE,
    FRAME_SHOW_LABEL,           TRUE,
    FRAME_NO_CONFIRM,           TRUE,
    FRAME_DONE_PROC,            fio_done_proc,
    0);
  return(fio->frame ? 1 : 0);
}


static void
fio_setup_label_strings(label)
char *label[] ;
{
	/* need to be localized */
	label[ FILE_NAME ]  	= LGET("Name:") ;
	label[ OWNER ]  	= LGET("Owner:") ;
	label[ GROUP ]  	= LGET("Group:") ;
	label[ BITE_SIZE ]  	= LGET("Size:") ;
	label[ MOD_TIME ]  	= LGET("Last Modified:") ;
	label[ ACCESS_TIME ]  	= LGET("Last Accessed:") ;
	label[ FILE_TYPE ]  	= LGET("Type:") ;
	label[ PERM ]  		= LGET("Permissions") ;
	label[ OWNER_PERM ]  	= LGET("Owner:") ;
	label[ GROUP_PERM ]  	= LGET("Group:") ;
	label[ WORLD_PERM ] 	= LGET("World:") ;
	label[ OPEN_METHOD ] 	= LGET("Open Method:") ;
	label[ PRINT_METHOD ] 	= LGET("Print Method:") ;
	label[ MOUNT_POINT ] 	= LGET("Mount Point:") ;
	label[ MOUNT_FROM ] 	= LGET("Mounted From:") ;
	label[ FREE_SPACE ] 	= LGET("Free Space:") ;
	label[ ICON_ITEM ] 	= DGET("") ;
	label[ CONTENTS ] 	= LGET("Contents") ;
	label[ TOGGLES ] 	= DGET("") ;
	label[ APPLY_BUTTON ] 	= LGET("Apply") ;
	label[ RESET_BUTTON ] 	= LGET("Reset") ;
}


static void
fio_setup_help_strings(help)
char *help[] ;
{
	/* do not need to be localized */
        help[ FILE_NAME ]       = "filemgr:Info_File_Name" ;
        help[ OWNER ]           = "filemgr:Info_Owner" ;
        help[ GROUP ]           = "filemgr:Info_Group" ;
        help[ BITE_SIZE ]       = "filemgr:Info_Byte_Size" ;
        help[ MOD_TIME ]        = "filemgr:Info_Modify_Time" ;
        help[ ACCESS_TIME ]     = "filemgr:Info_Access_Time" ;
        help[ FILE_TYPE ]       = "filemgr:Info_File_Type" ;
        help[ PERM ]            = "filemgr:Info_Permissions" ;
        help[ OWNER_PERM ]      = "filemgr:Info_Permissions" ;
        help[ GROUP_PERM ]      = "filemgr:Info_Permissions" ;
        help[ WORLD_PERM ]      = "filemgr:Info_Permissions" ;
        help[ OPEN_METHOD ]     = "filemgr:Info_Open_Method" ;
        help[ PRINT_METHOD ]    = "filemgr:Info_Print_Method" ;
        help[ MOUNT_POINT ]     = "filemgr:Info_Mount_Point" ;
        help[ MOUNT_FROM ]      = "filemgr:Info_Mount_From" ;
        help[ FREE_SPACE ]      = "filemgr:Info_Free_Space" ;
        help[ ICON_ITEM ]       = "filemgr:Info_Icon" ;
        help[ CONTENTS ]        = "filemgr:Info_Contents" ;
        help[ TOGGLES ]         = "filemgr:Info_Permissions" ;
        help[ APPLY_BUTTON ]    = "filemgr:apply" ;
        help[ RESET_BUTTON ]    = "filemgr:reset" ;
}


#ifdef DEBUG
static char *
fio_enum_label(i)
int i ;
{
  static char *label[] = {
	"FILE_NAME", 	/* the following are label-value pairs */
	"OWNER", 
	"GROUP", 
	"BITE_SIZE",
	"MOD_TIME", 
	"ACCESS_TIME", 
	"FILE_TYPE", 
	"PERM",
	"OWNER_PERM",
	"GROUP_PERM",
	"WORLD_PERM",
	"OPEN_METHOD",
	"PRINT_METHOD",
	"MOUNT_POINT",
	"MOUNT_FROM",
	"FREE_SPACE",
	"ICON_ITEM",	/* these next items are not label-value pairs */
	"CONTENTS",
	"TOGGLES",
	"APPLY_BUTTON",
	"RESET_BUTTON"
  } ;

  if ( i >= 0 && i <= NUM_ITEMS )
    return(label[i]) ;
  else
    return("UNKNOWN") ;
}
#endif DEBUG


/*
 *	Returns the width (in pixels) of panel items's label,
 *	based on its font.
 */
int
get_label_width(pi)
Panel_item pi ;
{
  Xv_font font ;
  Font_string_dims font_size;
  char *string;
  
  font = (Xv_Font)xv_get(pi, PANEL_LABEL_FONT);
  string = (char *)xv_get(pi, PANEL_LABEL_STRING);
  (void)xv_get(font, FONT_STRING_DIMS, string, &font_size);
  return(font_size.width) ;
}


/*
 *	Returns the width (in pixels) of a string based on the
 *	panel items's font.
 */
int
get_panel_item_value_width(pi, s)
Panel_item pi ;
char *s ;
{
  Xv_font font ;
  Font_string_dims font_size;
  
  font = (Xv_Font)xv_get(pi, PANEL_LABEL_FONT);
  (void)xv_get(font, FONT_STRING_DIMS, s, &font_size);
  return(font_size.width) ;
}

void
fio_set_panel_x_values()
{
  char buf[255] ;
  int i, col_x, left_x, tmp_x, icon_wid ;

/*
 * Setting the X coordinate is tricky.  We want to:
 *
 * - line up colons of the label-value pairs 
 * - make sure the icon is not obscured
 * - set the CONTENTS toggle to the right of the BITE_SIZE message item
 * - and (of course) work in all international environments.
 */

/*
 * ds_justify_items() will include the PERM label string width,
 * so save a copy of the string, set the item label to NULL, 
 * run ds_justify_items(), then reset the item label to the saved string.
 */

  (void)strcpy(buf, (char *)xv_get(fio->value[PERM], PANEL_LABEL_STRING)) ;
  XV_SET(fio->value[PERM], PANEL_LABEL_STRING, "", 0) ;

/* Let ds_justify_items() find the X coord the items are centered around */

  ds_justify_items(fio->panel, FALSE) ;

  XV_SET(fio->value[PERM], PANEL_LABEL_STRING, buf, 0) ;

/* get the X coordinate items are centered around */

  col_x = (int)xv_get(fio->value[FILE_NAME], PANEL_VALUE_X) ;

/* find the icon width */

  icon_wid = GLYPH_WIDTH ;	/* assuming icon width */
	
/* find X coordinate of left-most label of the 1st 3 items */

  left_x = (int)xv_get(fio->label[FILE_NAME], XV_X) ;

  tmp_x = (int)xv_get(fio->label[OWNER], XV_X) ;
  if ( tmp_x < left_x ) 
    left_x = tmp_x ;

  tmp_x = (int)xv_get(fio->label[GROUP], XV_X) ;
  if ( tmp_x < left_x ) 
    left_x = tmp_x ;

/* if no room for 2 icon's, then increase column starting pt. */

  if ( left_x < (2*icon_wid) )
  {
    col_x += (2*icon_wid)-left_x ;
    left_x = 2*icon_wid ;
  }

/* set the X coord of the icon to the middle of the empty space */

  tmp_x = (left_x/2)-(icon_wid/2) ;
  XV_SET(fio->value[ICON_ITEM], XV_X, tmp_x, 0) ;

/* loop and set the X coord of the rest of the panel's items */

  for ( i= 0 ; i<NUM_ITEMS ; i++ )
  {
    switch(i)
    {
      case FILE_NAME :
      case FILE_TYPE  :
      case OWNER  :
      case GROUP :
      case PERM :
      case OPEN_METHOD :
      case PRINT_METHOD :
      case MOUNT_POINT :
      case MOUNT_FROM :
        XV_SET(fio->label[i], PANEL_VALUE_X, col_x, 0) ;
        XV_SET(fio->value[i], XV_X, col_x, 0) ;
        break ;

      case BITE_SIZE :
      case MOD_TIME :
      case ACCESS_TIME :
      case FREE_SPACE :
        XV_SET(fio->label[i], PANEL_VALUE_X, col_x, 0) ;
        XV_SET(fio->value[i], PANEL_LABEL_X, col_x, 0) ;
        break ;

      case OWNER_PERM :
      case GROUP_PERM :
      case WORLD_PERM :
        XV_SET(fio->label[i], PANEL_VALUE_X, col_x, 0) ;
        break ;

      case TOGGLES :
      {
        int j, tab=0 ;

	tab = get_label_width(fio->value[PERM]) / 3 ;

	for ( j=0 ; j<NUM_TOGGLES; j++ )
          XV_SET(fio->toggle[j], PANEL_ITEM_X, col_x+((j%3)*tab)+5, 0) ;
        break ;
      }

      case CONTENTS :
      {
	int x, w ;

	/* position toggle to the right of the BITE_SIZE value item */
	x = (int)xv_get(fio->value[BITE_SIZE], PANEL_LABEL_X) ;

	/* set PANEL_VALUE so there will be a width */
        w = get_panel_item_value_width(fio->value[BITE_SIZE], 
                                       LGET("XXXXXXXXX bytes")) ;

        XV_SET(fio->value[CONTENTS], PANEL_VALUE_X, x+w, 0) ;
	break ;
      }

      case ICON_ITEM :
      case APPLY_BUTTON :
      case RESET_BUTTON :
	/* ignore */
	break ;

      default :
        FPRINTF(stderr, EGET("filemgr: invalid popup item %d\n"), i ) ;
        break ;

    } /* switch */
  } /* for */
}


static int
fio_make_panel()
{
  static void fio_activate_panel_item(), fio_apply_proc(), fio_reset_proc() ;
  char *label[NUM_ITEMS] ;
  char *help[NUM_ITEMS];
  char *label_p ;
  int i, row = 0 ;

  /* command frame already comes with a panel, so use that one */
  fio->panel = (Panel)xv_get(fio->frame, FRAME_CMD_PANEL);

  if (!fio->panel) return(0) ;
  XV_SET(fio->panel, WIN_CMS, Fm.cmd_cms, NULL);

  /* setup the strings we use for labels and help in our panel */
  fio_setup_label_strings(label) ;
  fio_setup_help_strings(help) ;

  /* Loop through and create enumerated panel items */
  for ( i= 0 ; i<NUM_ITEMS ; i++ )
  {

#ifdef DEBUG
    FPRINTF(stderr,"Creating panel item  %-15s row %d\n", fio_enum_label(i), row) ;
#endif DEBUG

    label_p = label[i];

    switch(i)
    {
/* 
 * Create Icon item
 */
      case ICON_ITEM :
	fio->value[i] = xv_create(fio->panel, PANEL_MESSAGE,
		PANEL_ITEM_Y,       	xv_row(fio->panel, 1),
                XV_SHOW,		FALSE,
		XV_HELP_DATA,       	help[i],
		0);
        break ;
   
/* 
 * Create Editable Text items (message + r/w text item)
 */
      case FILE_NAME :
      case OWNER  :
      case GROUP :
	fio->label[i] = xv_create(fio->panel, PANEL_MESSAGE,
		PANEL_LABEL_STRING, 	label_p,
		PANEL_LABEL_BOLD, 	TRUE,
		PANEL_VALUE_DISPLAY_LENGTH, 	TEXT_LENGTH,
		PANEL_VALUE_Y, 		xv_row(fio->panel, row),
		XV_HELP_DATA,   	help[i],
		0);
        fio->value[i] = xv_create(fio->panel, PANEL_TEXT,
        	PANEL_VALUE_DISPLAY_LENGTH, TEXT_LENGTH,
        	PANEL_VALUE_STORED_LENGTH, 255,
        	PANEL_READ_ONLY,        FALSE,
		PANEL_EVENT_PROC, 	fio_activate_panel_item,
		XV_HELP_DATA,   	help[i],
        	0);
        row++ ;
        break ;

/* 
 * Create Message Items (message + message)
 * Note: use read-only text items if value may scroll off of panel
 */
      case BITE_SIZE :
      case MOD_TIME :
      case ACCESS_TIME :
      case PERM :
      case FREE_SPACE :
        fio->label[i] = xv_create(fio->panel, PANEL_MESSAGE,
        	PANEL_LABEL_STRING, 	label_p,
        	PANEL_LABEL_BOLD,  	TRUE,
        	PANEL_VALUE_DISPLAY_LENGTH, TEXT_LENGTH,
        	PANEL_VALUE_Y, 		xv_row(fio->panel, row),
		XV_HELP_DATA,   	help[i],
        	0);
        fio->value[i] = xv_create(fio->panel, PANEL_MESSAGE,
        	PANEL_VALUE_DISPLAY_LENGTH, TEXT_LENGTH,
		XV_HELP_DATA,   	help[i],
        	0);
        if ( i == PERM )
        {
            XV_SET(fio->value[PERM], 
                PANEL_LABEL_STRING,     LGET(" Read  Write Execute"),
                PANEL_LABEL_BOLD,       TRUE,
                0) ;
        }
        row++ ;
        break ;

/* 
 * Create Contents Toggle
 */
      case CONTENTS :
      {
        static void fio_folder_by_content() ;

	/* Make toggle to show the container/contents size of a folder.  
	 * Container size is the bytes occupied by the folder file.
	 * Contents is the size of all the files in that folder.
	 */

	fio->value[CONTENTS] = xv_create(fio->panel, PANEL_TOGGLE,
		  PANEL_CHOICE_STRINGS,  label[CONTENTS], 0,
		  XV_SHOW, 		FALSE,
		  PANEL_NOTIFY_PROC, 	fio_folder_by_content,
        	  PANEL_VALUE_Y, 	xv_row(fio->panel, BITE_SIZE)-5,
		  XV_HELP_DATA,   	help[CONTENTS],
		  0);

      }
      break ;

/* 
 * Create file permissions label Items
 */
      case OWNER_PERM :
      case GROUP_PERM :
      case WORLD_PERM :
        fio->label[i] = xv_create(fio->panel, PANEL_MESSAGE,
        	PANEL_LABEL_STRING, 	label_p,
        	PANEL_LABEL_BOLD,  	TRUE,
        	PANEL_VALUE_DISPLAY_LENGTH, TEXT_LENGTH,
        	PANEL_VALUE_Y, 		xv_row(fio->panel, row),
		XV_HELP_DATA,   	help[i],
        	0);
        row++ ;
        break ;

/* 
 * Create Special Toggle Message Items beside file permission items
 */
      case TOGGLES :
      {
        int j ;

	for ( j=0 ; j<NUM_TOGGLES; j++ )
        {
	  fio->toggle[j] = xv_create(fio->panel, PANEL_CHECK_BOX,
		PANEL_CLIENT_DATA, j,
		PANEL_EVENT_PROC, fio_activate_panel_item,
        	PANEL_ITEM_Y, 	xv_row(fio->panel, OWNER_PERM+(j/3))-5,
		XV_HELP_DATA,   help[PERM],
		0);
	}
        break ;
      }
/* 
 * Create Read-only Text items (message + r/o text item)
 * Note: use message items unless value may scroll off of panel
 */
      case FILE_TYPE  :
      case OPEN_METHOD :
      case PRINT_METHOD :
      case MOUNT_POINT :
      case MOUNT_FROM :
        fio->label[i] = xv_create(fio->panel, PANEL_MESSAGE,
        	PANEL_LABEL_STRING, 	label_p,
        	PANEL_LABEL_BOLD,  	TRUE,
        	PANEL_VALUE_DISPLAY_LENGTH, TEXT_LENGTH,
        	PANEL_VALUE_Y, 		xv_row(fio->panel, row),
		XV_HELP_DATA,   	help[i],
        	0);
        fio->value[i] = xv_create(fio->panel, PANEL_TEXT,
        	PANEL_VALUE_STORED_LENGTH, 255,
        	PANEL_VALUE_DISPLAY_LENGTH, TEXT_LENGTH,
		PANEL_VALUE_UNDERLINED, FALSE,
        	PANEL_READ_ONLY,        TRUE,
        	PANEL_VALUE_Y, 		xv_row(fio->panel, row),
		XV_HELP_DATA,   	help[i],
        	0);
        row++ ;
        break ;

/* 
 * Create Button Items
 */
      case APPLY_BUTTON :
	fio->value[i] = xv_create(fio->panel, PANEL_BUTTON,
        	PANEL_LABEL_STRING,     label_p,
		PANEL_NOTIFY_PROC, 	fio_apply_proc,
		PANEL_ITEM_Y, 		xv_row(fio->panel, row),
		XV_HELP_DATA,   	help[i],
		0);
        break ;

      case RESET_BUTTON :
	fio->value[i] = xv_create(fio->panel, PANEL_BUTTON,
        	PANEL_LABEL_STRING,     label_p,
		PANEL_NOTIFY_PROC, 	fio_reset_proc,
		PANEL_ITEM_Y, 		xv_row(fio->panel, row),
		XV_HELP_DATA,   	help[i],
		0);
        break ;

      default :
        FPRINTF(stderr, EGET("filemgr: invalid popup item %d\n"), i ) ;
        break ;

    } /* switch */
  } /* for */

/* set X coordinates of panel items */
  fio_set_panel_x_values() ;	

  window_fit(fio->panel);

/* resize text items once window_fit() has fixed the width */
  ds_resize_text_item(fio->panel, fio->value[FILE_NAME]) ;
  ds_resize_text_item(fio->panel, fio->value[OWNER]) ;
  ds_resize_text_item(fio->panel, fio->value[GROUP]) ;
  ds_resize_text_item(fio->panel, fio->value[OPEN_METHOD]) ;
  ds_resize_text_item(fio->panel, fio->value[PRINT_METHOD]) ;
  ds_resize_text_item(fio->panel, fio->value[MOUNT_POINT]) ;
  ds_resize_text_item(fio->panel, fio->value[MOUNT_FROM]) ;

  return(1);
}


/*
 * Free file specific fields in the FIO stucture
 */
static void
fio_file_free()
{
  if ( !fio )
    return ;

  if ( fio->fullname ) {
    FREE(fio->fullname) ;
    fio->fullname = NULL ;
  }

  if ( fio->f_owner ) {
    FREE(fio->f_owner) ;
    fio->f_owner = NULL ;
  }

  if ( fio->f_group ) {
    FREE(fio->f_group) ;
    fio->f_group = NULL ;
  }
}


/*ARGSUSED*/
static void
fio_done_proc(frame)
Frame frame ;
{
  /* destroy popup to save memory */
  (void)xv_destroy_safe(fio->frame) ;
  fio->frame = NULL ;

  fio_file_free() ;		/* free file specific fields */
  FREE(fio) ;
  fio = NULL ;

  Fm.fprops_showing = FALSE ;
}


/* 
 *  Clear all values from the info popup
 */
static void
fio_clear_panel()
{
  int i ;

  for ( i= 0 ; i<NUM_ITEMS ; i++ )
  {

#ifdef DEBUG
    fprintf(stderr,"Clearing panel item %s\n", fio_enum_label(i)) ;
#endif DEBUG

    switch(i)
    {

      case ICON_ITEM :
        XV_SET(fio->value[i], XV_SHOW, FALSE, 0) ;
        break ;
   
      case FILE_NAME :
      case OWNER  :
      case GROUP :
        XV_SET(fio->value[i], PANEL_VALUE, "", PANEL_INACTIVE, TRUE,  0) ;
        break ;

      case BITE_SIZE :
      case MOD_TIME :
      case ACCESS_TIME :
      case FILE_TYPE  :
      case PERM :
      case FREE_SPACE :
        XV_SET(fio->value[i], PANEL_VALUE, "", PANEL_INACTIVE, TRUE, 0) ;
        break ;

      case CONTENTS :
        XV_SET(fio->value[i], XV_SHOW, FALSE, 0) ;
        break ;

      case TOGGLES :
      {
        int j ;

	for ( j=0 ; j<NUM_TOGGLES; j++ )
          XV_SET(fio->toggle[j], PANEL_VALUE, 0, PANEL_INACTIVE, TRUE, 0) ;
        break ;
      }

      case OPEN_METHOD :
      case PRINT_METHOD :
      case MOUNT_POINT :
      case MOUNT_FROM :
        XV_SET(fio->value[i], PANEL_VALUE, "", PANEL_INACTIVE, TRUE, 0) ;
        break ;

      case OWNER_PERM :
      case GROUP_PERM :
      case WORLD_PERM :
      case APPLY_BUTTON :
      case RESET_BUTTON :
        /* nothing to do */
        break ;

      default :
        FPRINTF(stderr, EGET("filemgr: cannot clear info popup item %d\n"), i ) ;
        break ;

    } /* switch */
  } /* for */
}


static void
fio_update_panel()
{
  File_Pane_Object *fpo ;
  Boolean first_file = TRUE ;
  
  fio_file_free() ;		/* free file specific fields */

  if ( Fm.tree.selected )
    (void)fio_compare_and_update_panel( NULL, WNO_TREE, first_file ) ;
  else 
  {
    register int i ;
    register File_Pane_Object **curr, **last ;

    fio->nseln = 0 ;
    for ( i=0 ; i<Fm.num_win ; i++ )
    {
      curr = Fm.file[i]->object ;
      last = Fm.file[i]->object + Fm.file[i]->num_objects ;
      for ( ; curr != last ; curr++ )
      {
        if ( (*curr)->selected )
        {
          fpo = (*curr) ;
          if ( fio_compare_and_update_panel(fpo, i, first_file ) )
          {
            fio->nseln++;
            first_file = FALSE ;
          }
        }
      } /* for curr */
    } /* for i */

    if ( fio->nseln == 0 )
      fio_clear_panel() ;		/* clear the values on the panel */

  } /* else */
}


static void
fio_set_panel_value(i, s, first_file )
int i ;
char *s ;
Boolean first_file ;
{
  char *value_p ;

#ifdef DEBUG
  fprintf(stderr,"Setting panel item  %-15s to (%s)\n", fio_enum_label(i), s) ;
#endif DEBUG

  switch(i)
  {

/* 
 * Set Text Items (message + text item)
 */
    case FILE_NAME :
    case OWNER  :
    case GROUP :
    case FILE_TYPE  :
    case OPEN_METHOD :
    case PRINT_METHOD :
    case MOUNT_POINT :
    case MOUNT_FROM :
      if ( first_file )
        XV_SET(fio->value[i], PANEL_VALUE, s, PANEL_INACTIVE, FALSE, 0) ;
      else 
      {
        value_p = (char *)xv_get(fio->value[i], PANEL_VALUE) ;
        if ( value_p && !EQUAL(value_p, s) )
          xv_set(fio->value[i], PANEL_INACTIVE, TRUE, 0) ;
      }
      break ;

/* 
 * Set Message Items (message + message)
 */
    case BITE_SIZE :
    case MOD_TIME :
    case ACCESS_TIME :
    case PERM :
    case FREE_SPACE :
      if ( first_file )
        XV_SET(fio->value[i], PANEL_LABEL_STRING, s, PANEL_INACTIVE, FALSE, 0) ;
      else 
      {
        value_p = (char *)xv_get(fio->value[i], PANEL_LABEL_STRING) ;
        if ( value_p && !EQUAL(value_p, s) )
          xv_set(fio->value[i], PANEL_INACTIVE, TRUE, 0) ;
      }
      break ;

/* 
 * Cannot set other items here
 */
    default :
      FPRINTF(stderr, EGET("filemgr: cannot set info popup item %d\n"), i ) ;
      break ;

  } /* switch */
}


static int
fio_compare_and_update_panel(fpo, wno, first_file )
File_Pane_Object *fpo ;
int wno ;
Boolean first_file  ;		/* first file checked? */
{
  extern char *get_open_method(), *get_print_method() ;
  char buf[MAXPATHLEN], *sp, *label ;
  Boolean sym_link ;  
  Boolean broken_link = FALSE ;
  int i, j, uid, label_len ;
  Font_string_dims dims;
  int value_width;
  Xv_Font font;
#ifdef SVR4
  struct mnttab *mount_pt, *fio_mount_point() ;
#else
  struct mntent *mount_pt, *fio_mount_point() ;
#endif
  void fio_mount_free() ;
  char *fio_get_name(), *fio_get_group() ;

  uid = getuid() ;

  font = (Xv_Font)xv_get(fio->frame, XV_FONT);

/* 
 * get full path name and base name of selected object 
 */

  if ( !fpo )
    fm_getpath(Fm.tree.selected, (WCHAR *) buf) ;
  else
    SPRINTF(buf, "%s%s%s", (char *) Fm.file[wno]->path, 
            Fm.file[wno]->path[1] ? "/" : "", (char *) fpo->name) ;
  sp = buf;

  if (fio->fullname != NULL) FREE(fio->fullname) ;
  fio->fullname = (char *)fm_malloc((unsigned)strlen(sp)+1) ;
  if ( !fio->fullname ) return 0 ;
  STRCPY(fio->fullname, sp) ;

  fio->basename = ( fio->fullname[1] == 0 ? 
                    fio->fullname : strrchr(fio->fullname, '/')+1 ) ;
  
/* 
 * Get the file status (check if sym link first) and mount point
 */

  if ( (i = lstat(fio->fullname, &fio->status)) == -1 )
  {
    /* lstat failed -- return */
    fm_msg(TRUE, Fm.msg[MEREAD], fio->fullname, sys_errlist[errno]);
    return 0 ;
  }

  sym_link = ((fio->status.st_mode & S_IFMT) == S_IFLNK) ;
  if ( sym_link )          
  {
    /* try to get real file */
    if ( (i = stat(fio->fullname, &fio->status)) == -1 )
    {
      fm_msg(TRUE, Fm.msg[MEREAD], fio->fullname, sys_errlist[errno]);
      broken_link = TRUE ;
    }
  }
        
  if (broken_link == FALSE)
    if ( !fpo )
      mount_pt = fio_mount_point(fio->fullname) ;
    else
      mount_pt = fio_mount_point(Fm.file[wno]->path) ;

/* 
 * Loop through and set enumerated panel items based on object 
 */

  for ( i= 0 ; i<NUM_ITEMS ; i++ )
  {
    switch(i)
    {

    case ICON_ITEM :
    {
      Server_image icon_si, get_generic_icon_image(), get_icon_server_image() ;

      if ( !fpo )
        icon_si = get_generic_icon_image(FT_DIR, FALSE) ;
      else
        icon_si = get_icon_server_image(fpo, FALSE) ;
  
      if ( first_file )
        XV_SET(fio->value[i], 
               PANEL_LABEL_IMAGE, icon_si, 
               XV_SHOW, TRUE, 
               PANEL_INACTIVE, FALSE,
               0) ;
      else
      {
        Server_image old_icon_si ;
 
        old_icon_si = (Server_image)xv_get(fio->value[i], PANEL_LABEL_IMAGE) ;

        if ( icon_si != old_icon_si )
          XV_SET(fio->value[i], PANEL_INACTIVE, TRUE, 0) ;
      }
    }
    if (broken_link == TRUE) return(1) ;
    break ;
   
    case FILE_NAME :
      fio_set_panel_value(i, fio->basename, first_file) ;
      if (broken_link == TRUE) i = ICON_ITEM-1 ;
      XV_SET(fio->value[i],
             PANEL_READ_ONLY, (uid != (int) fio->status.st_uid && uid != 0),
             0) ;
      break ;

    case OWNER  :
      if ( (sp = fio_get_name((int)fio->status.st_uid)) == 0 )
      {
        SPRINTF(buf, "%d", fio->status.st_uid);
        sp = buf;
      }
      fio_set_panel_value(i, sp, first_file) ;
      XV_SET(fio->value[i],
             PANEL_READ_ONLY, (uid != (int) fio->status.st_uid && uid != 0),
             0) ;
      if ( first_file )
      {
        /* save for later comparison in apply and reset */
        fio->f_owner = strdup(sp) ;
        fio->f_status.st_mode = fio->status.st_mode ;
      }
      break ;

    case GROUP :
      if ( (sp = fio_get_group((int)fio->status.st_gid)) == 0 )
      {
        SPRINTF(buf, "%d", fio->status.st_gid);
        sp = buf;
      }
      fio_set_panel_value(i, sp, first_file) ;
      XV_SET(fio->value[i],
             PANEL_READ_ONLY, (uid != (int) fio->status.st_uid && uid != 0),
             0) ;
      if ( first_file )
        /* save for later comparison in apply and reset */
        fio->f_group = strdup(sp) ;
      break ;

    case BITE_SIZE :
        SPRINTF(buf, LGET("%s bytes"), fio_add_commas(fio->status.st_size));
        fio_set_panel_value(i, buf, first_file) ;
        break ;

    case MOD_TIME :
      sp = make_time(&fio->status.st_mtime) ;
	  xv_get(font, FONT_STRING_DIMS, sp, &dims);
	  value_width = dims.width + (int)xv_get(fio->value[i], XV_X);
	  if ( value_width > (int)xv_get(fio->frame, XV_WIDTH) ) {
		xv_set(fio->frame, XV_WIDTH, value_width, NULL);
	  }
      fio_set_panel_value(i, sp, first_file) ;
      break ;

    case ACCESS_TIME :
      sp = make_time(&fio->status.st_atime) ;
	  xv_get(font, FONT_STRING_DIMS, sp, &dims);
	  value_width = dims.width + (int)xv_get(fio->value[i], XV_X);
	  if ( value_width > (int)xv_get(fio->frame, XV_WIDTH) ) {
		xv_set(fio->frame, XV_WIDTH, value_width, NULL);
	  }
      fio_set_panel_value(i, sp, first_file) ;
      break ;

    case FILE_TYPE  :
      if ( !sym_link ) 
      {
        FILE *fp ;

#ifdef SVR4
        SPRINTF(buf, "/usr/bin/file \"%s\"", fio->fullname) ;
#else
        SPRINTF(buf, "/usr/bin/file -L \"%s\"", fio->fullname) ;
#endif /*SVR4*/

        if (fm_run_str(buf, TRUE)) FM_SHOWERR() ;

        *buf = 0;
        if ( (fp = fopen(Fm.err_file, "r")) != NULL ) 
        {
          FGETS((char *)buf, 200, fp);
          FCLOSE(fp);
        }

        /* Skip file name */
        if ( (sp = strrchr(buf, '\t')) != NULL ) 
          sp++ ;
        else 
          sp = LGET("Unknown") ;
      }
      else
      {
        /* try to get file symbolic link is pointing to */
		label = LGET("Link to ");
		label_len = strlen(label);
        STRCPY(buf, label) ;
        if ( (j=readlink(fio->fullname, &buf[label_len], sizeof(buf))) == -1 )
          STRCPY((char *)&buf[label_len], LGET("nowhere")) ;
        else
          buf[label_len+j] = NULL;
        sp = buf ;
      }
      fio_set_panel_value(i, sp, first_file) ;
      break ;

    case CONTENTS :
    {
      Boolean show ;

      /* if this is a directory */
      if ( (fio->status.st_mode & S_IFMT) == S_IFDIR )
      {
        if ( first_file )
          show = TRUE ;
        else
          show = (Boolean)xv_get(fio->value[i], XV_SHOW) ;
      }
      else
        show = FALSE ;

      XV_SET(fio->value[i], XV_SHOW, show, 0) ;
    }
    break ;

    case PERM :
    case OWNER_PERM :
    case GROUP_PERM :
    case WORLD_PERM :
      /* done in TOGGLES case */
      break ;

    case TOGGLES :
      set_toggles(fio->status, first_file) ;
      break ;

    case OPEN_METHOD :
      sp = NULL ;
      if ( fpo )
        sp = (char *)get_open_method(fpo) ;

      if ( !sp )
      {
        STRCPY(buf, "") ;
        sp = buf ;
      }
        
      fio_set_panel_value(i, sp, first_file) ;
      break ;

    case PRINT_METHOD :
      sp = NULL ;
      if ( fpo )
        sp = (char *)get_print_method(fpo) ;

      if ( !sp )
      {
        STRCPY(buf, "") ;
        sp = buf ;
      }
        
      fio_set_panel_value(i, sp, first_file) ;
      break ;

    case FREE_SPACE :
      {
#ifdef SVR4
        struct statvfs fsbuf ;  /* File system status */
#else
        struct statfs fsbuf ;   /* File system status */
#endif /*SVR4*/
        char *nptr ;

        if (!fpo) nptr = fio->fullname ;
        else      nptr = (char *) Fm.file[wno]->path ;

#ifdef SVR4
        if (statvfs(nptr, &fsbuf) == 0)
        {
          j = fsbuf.f_blocks - (fsbuf.f_bfree - fsbuf.f_bavail);
          if (!j) SPRINTF(buf, LGET("undefined")) ;
          else 
            SPRINTF(buf, LGET("%s kbytes (%d%%)"),
              fio_add_commas((off_t)((fsbuf.f_bavail*fsbuf.f_bsize)/1024) ),
              100-(100*(j - fsbuf.f_bavail))/j);
        }
#else /* SVR4 */
        if (statfs(nptr, &fsbuf) == 0)
        {
          j = fsbuf.f_blocks - (fsbuf.f_bfree - fsbuf.f_bavail);
          if (!j) SPRINTF(buf, LGET("undefined")) ;
          else 
            SPRINTF(buf, LGET("%s kbytes (%d%%)"),
              fio_add_commas((off_t)((fsbuf.f_bavail*fsbuf.f_bsize)/1024) ),
              100-(100*(j - fsbuf.f_bavail))/j);
        }
#endif /*SVR4 */

        fio_set_panel_value(i, buf, first_file) ;
      }
      break ;

    case MOUNT_POINT :
#ifdef SVR4
      if ( mount_pt )
        fio_set_panel_value(i, mount_pt->mnt_mountp, first_file) ;
#else
      if ( mount_pt )
        fio_set_panel_value(i, mount_pt->mnt_dir, first_file) ;
#endif
      break ;

    case MOUNT_FROM :
#ifdef SVR4
      if ( mount_pt )
        fio_set_panel_value(i, mount_pt->mnt_special, first_file) ;
#else
      if ( mount_pt )
        fio_set_panel_value(i, mount_pt->mnt_fsname, first_file) ;
#endif
      break ;
    
    case APPLY_BUTTON :
      break ;

    case RESET_BUTTON :
      break ;

    default :
      FPRINTF(stderr, EGET("filemgr: unable to set info popup item %d\n"), i);
      break ;

    } /* switch */
  } /* for */
  
  if ( mount_pt ) 
    fio_mount_free(mount_pt);
  return 1 ;
}


static void
set_toggles(status, first_file)
struct stat status ;                /* File permissions status */
Boolean first_file  ;               /* First file checked? */
{
  static unsigned int toggle_mask[] = {
    S_IREAD,      S_IWRITE,      S_IEXEC,
    S_IREAD >> 3, S_IWRITE >> 3, S_IEXEC >> 3,
    S_IREAD >> 6, S_IWRITE >> 6, S_IEXEC >> 6
  } ;

  int j, toggles[NUM_TOGGLES] ;
  unsigned int x ;            

/* Get toggle values for new item */

  for (j = 0; j < NUM_TOGGLES; j++)
     toggles[j] = ((status.st_mode & toggle_mask[j]) != 0) ;
       
  if (first_file)
    for (j = 0; j < NUM_TOGGLES; j++)
      XV_SET(fio->toggle[j],
             PANEL_VALUE,    toggles[j],
             PANEL_INACTIVE, FALSE,
             0) ;
  else
    {
      for (j = 0; j < NUM_TOGGLES; j++)
        {

/* Get toggle values for old item */

          x = (unsigned int) xv_get(fio->toggle[j], PANEL_VALUE) ;
       
/* Compare new and old items, and turn off if not equal */

          if (toggles[j] != x)
            XV_SET(fio->toggle[j], PANEL_INACTIVE, TRUE, 0) ;
        }
    }
}


static char *
fio_add_commas(k)        /* Add thousands commas to number */
  off_t k;
{
  static char buf[20];
  int i, j;
  char *p, *q, tmp;

  j = i = 0;
  if (k < 10000)
    SPRINTF(buf, "%d", k);
  else 
  {
    while (k > 0) 
    {
      j++;
      buf[i++] = '0' + (k%10);
      k = k/10;
      if (k > 0 && j == 3) 
      {
        buf[i++] = ',';
        j = 0;
      }  
    }  
    /* Found string, now reverse in place */
    buf[i] = 0;
    p = buf;
    q = buf+i-1;
    while (p < q) 
    {
      tmp = *p;
      *p = *q;
      *q = tmp;
      p++;
      q--;
    }
  }  
  return(buf);
}


#ifdef SVR4
/* 
 * Duplicate the file's mount point info
 */
static struct mnttab *
fio_mount_copy(mnt)
  register struct mnttab *mnt;
{
  register struct mnttab *new;
 
  new = (struct mnttab *) LINT_CAST(fm_malloc((unsigned) (sizeof(*new))));
 
  new->mnt_special = fm_malloc((unsigned)strlen(mnt->mnt_special) + 1);
  STRCPY(new->mnt_special, mnt->mnt_special);
 
  new->mnt_mountp = fm_malloc((unsigned)strlen(mnt->mnt_mountp) + 1);
  STRCPY(new->mnt_mountp, mnt->mnt_mountp);
 
  new->mnt_fstype = fm_malloc((unsigned)strlen(mnt->mnt_fstype) + 1);
  STRCPY(new->mnt_fstype, mnt->mnt_fstype);
 
  new->mnt_mntopts = fm_malloc((unsigned)strlen(mnt->mnt_mntopts) + 1);
  STRCPY(new->mnt_mntopts, mnt->mnt_mntopts);
 
  new->mnt_time = fm_malloc((unsigned)strlen(mnt->mnt_time) + 1);
  STRCPY(new->mnt_time, mnt->mnt_time);
 
  return(new);
}
#else /* SVR4 */
/* 
 * Duplicate the file's mount point info
 */
static struct mntent *
fio_mount_copy(mnt)
  register struct mntent *mnt;
{
  register struct mntent *new;
 
  new = (struct mntent *) LINT_CAST(fm_malloc((unsigned) (sizeof(*new))));
 
  new->mnt_fsname = fm_malloc((unsigned)strlen(mnt->mnt_fsname) + 1);
  STRCPY(new->mnt_fsname, mnt->mnt_fsname);
 
  new->mnt_dir = fm_malloc((unsigned)strlen(mnt->mnt_dir) + 1);
  STRCPY(new->mnt_dir, mnt->mnt_dir);
 
  new->mnt_type = fm_malloc((unsigned)strlen(mnt->mnt_type) + 1);
  STRCPY(new->mnt_type, mnt->mnt_type);
 
  new->mnt_opts = fm_malloc((unsigned)strlen(mnt->mnt_opts) + 1);
  STRCPY(new->mnt_opts, mnt->mnt_opts);
 
  new->mnt_freq = mnt->mnt_freq;
  new->mnt_passno = mnt->mnt_passno;
 
  return(new);
}

#endif /* SVR4 */

#ifdef SVR4
static void
fio_mount_free(mnt)
  struct mnttab *mnt;
{
  free(mnt->mnt_special);
  free(mnt->mnt_mountp);
  free(mnt->mnt_fstype);
  free(mnt->mnt_mntopts);
  free(mnt->mnt_time);
  free((char *)mnt);
}
#else /* SVR4 */
static void
fio_mount_free(mnt)
  struct mntent *mnt;
{
  free(mnt->mnt_fsname);
  free(mnt->mnt_dir);
  free(mnt->mnt_type);
  free(mnt->mnt_opts);
  free((char *)mnt);
}
#endif /* SVR4 */


static int
fio_prefix(s1, s2)
register char *s1, *s2 ;
{
  while ( s1 && s2 && *s1 == *s2++)
    if (*s1++ == 0) return(1);

  return(!*s1);
}


/* 
 * Return the file's mount point info
 */
#ifdef SVR4
static struct mnttab *
#else
static struct mntent *
#endif
fio_mount_point(file)
  char *file;
{
#ifdef SVR4
  struct mnttab mnt, *mntsave;
#else
  struct mntent *mnt, *mntsave;
#endif
  FILE *mntp;
  mntsave = NULL;
/* 
 * Get the filesystem mounted at the lowest point in the path & malloc it
 */

#ifdef SVR4
 
  if ((mntp = fopen(MNTTAB, "r")) == 0)
    return(NULL);
 
  while ((getmntent(mntp, &mnt)) == 0)
  {
    if ( fio_prefix(mnt.mnt_mountp, file) ) 
    {
      if ( !mntsave || (int) strlen(mntsave->mnt_mountp) <= (int) strlen(mnt.mnt_mountp) )
      {  
        if (mntsave)
          fio_mount_free(mntsave);
        mntsave = fio_mount_copy(&mnt);
      }  
    }
  }
  fclose(mntp);
#else
 
  if ((mntp = setmntent(MOUNTED, "r")) == 0)
    return(NULL);
 
  while ((mnt = getmntent(mntp)) != NULL)
  {
    if (strcmp(mnt->mnt_type, MNTTYPE_IGNORE) == 0 ||
        strcmp(mnt->mnt_type, MNTTYPE_SWAP) == 0)
      continue;

    if ( fio_prefix(mnt->mnt_dir, file) ) 
    {
      if ( !mntsave || strlen(mntsave->mnt_dir) <= strlen(mnt->mnt_dir) )
      {  
        if (mntsave)
          fio_mount_free(mntsave);
        mntsave = fio_mount_copy(mnt);
      }  
    }
  }
  ENDMNTENT(mntp);
#endif
  return( mntsave ? mntsave : NULL ) ;
}


char *
fio_get_name(uid)        /* Return user name from user id */
int uid;
{
  register struct passwd *pw;
  static int last_uid = FM_EMPTY ;	/* last uid rec'd */
  static char last_name[NMAX+1] ;	/* last computed name */

  if ( uid == last_uid )
    return( last_name );

  if ( uid < MINUID )
    return (NULL);

  pw = getpwuid(uid);
  if (pw == NULL)
    return (NULL);

  last_uid = uid;
  STRNCPY((char *)last_name, pw->pw_name, NMAX);
  return ((char *)last_name);
}


char *
fio_get_group(gid)        /* Return group name from group id */
int gid;
{
  register struct group *gr;
  static int last_gid = FM_EMPTY ;	/* last gid rec'd */
  static char last_name[NMAX+1] ;	/* last computed name */
 
  if ( gid >= 0 && gid == last_gid )
    return ( last_name );
  if (gid < 0)
    return (NULL);
 
  gr = getgrgid(gid);
  if (gr == NULL)
    return (NULL);
 
  last_gid = gr->gr_gid;
  STRNCPY((char *)last_name, gr->gr_name, NMAX);
  return((char *)last_name);
}


/*
 * Turn on editable text item if selected
 */
static void
fio_activate_panel_item(item, event)
Panel_item item;
Event *event;
{
  if ( xv_get(item, PANEL_INACTIVE) )
    if ( event_action(event) == ACTION_SELECT && event_is_up(event) )
    {
     
/* Activate item unless its the filename.  You cannot apply the 
 * same filename to multiple files.
 */
      if ( item == fio->value[FILE_NAME] && fio->nseln>1 )
        (void)notice_prompt(fio->frame, NULL,
          NOTICE_MESSAGE_STRINGS, 
            EGET("You cannot activate the Name field\nwhen multiple files are selected."),
            0,
          NOTICE_BUTTON_YES, 	LGET("Ok"),
          0) ;
      else
        XV_SET(item, PANEL_INACTIVE, FALSE, 0);
    }

  panel_default_handle_event(item, event);
}


/*
 * Show folder by size of directory or by size of contents
 */
/*ARGSUSED*/
static void
fio_folder_by_content(item, event)
Panel_item item;
Event *event;
{
  char buf[255] ;

  XV_SET(fio->frame, FRAME_BUSY, TRUE, 0);	/* turn on busy cursor */

  /* if contents panel item turned on */
  if ( (int)xv_get(fio->value[CONTENTS], PANEL_VALUE) )
  {
    char contents[255], *b_p ;
    FILE *fp;

    SPRINTF(buf, "/usr/bin/du -s %s", fio->fullname) ;
    if (fm_run_str(buf, TRUE)) FM_SHOWERR() ;

    *contents = 0;
    if ( (fp = fopen(Fm.err_file, "r")) != NULL ) 
    {
      while ( fgets((char *)contents, 255, fp) && !isdigit(*contents) ) 
        continue ;      
      FCLOSE(fp);
    }
    if ( (b_p = strchr((char *)contents, '\t')) != NULL ) 
      *b_p = NULL ;
    SPRINTF(buf, LGET("%s blocks"), contents);
  }
  else 
    SPRINTF(buf, LGET("%s bytes"), fio_add_commas((off_t)fio->status.st_size)) ;

  XV_SET(fio->value[BITE_SIZE], PANEL_LABEL_STRING, buf, 0);
  
  XV_SET(fio->frame, FRAME_BUSY, FALSE, 0);	/* turn off busy cursor */
}


/* 
 * Convert file permission toggles to one integer
 */
static int
fio_toggle_to_int()
{
  int bit, i, l ;

  l = 0;
  bit = S_IREAD;
  for ( i = 0 ; i < NUM_TOGGLES ; i++ ) 
  {
    if ( xv_get(fio->toggle[i], PANEL_VALUE) )
      l = l | bit;
    bit >>= 1;
  }
  return(l);
}


static int
fio_apply_change(fullname)
char *fullname;			/* full pathname */
{
  struct stat sbuf ;
  Boolean inactive ;
  char buf[MAXPATHLEN+30] ;
  char *sp ;
  int i, error = FALSE;
  int do_rename = TRUE ;
  int status ;

/*
 *  Change the actual file's name
 */
  inactive = (Boolean)xv_get(fio->value[FILE_NAME], PANEL_INACTIVE) ;
  if ( !inactive )
  {
    /* Make sure we have full pathname */
    if ( fullname[0] != '/' )
    {
      FPRINTF(stderr, EGET("filemgr: need full pathname in fio_apply_change(%s)\n"),
              fullname) ;
      error = TRUE ;
    }
    else
    {
      char *basename, newname[MAXPATH] ;
 
      basename = strrchr(fullname, '/')+1 ;
    
      sp = (char *)xv_get(fio->value[FILE_NAME], PANEL_VALUE);
      if ( sp && !EQUAL(sp, basename) )
      {
        STRNCPY(newname, fullname, basename-fullname);
        newname[basename-fullname] = NULL;
        STRCAT(newname, sp);

        if (access(newname, F_OK) == 0)
          {
            SPRINTF(buf, LGET("%s exists.  Overwrite?"), newname) ;
            status = notice_prompt(fio->panel, NULL,
                                   NOTICE_MESSAGE_STRINGS, buf, 0,
                                   NOTICE_BUTTON_YES,     Fm.msg[MYES],
                                   NOTICE_BUTTON_NO,      Fm.msg[MNO],
                                   0) ;
            if (status != NOTICE_YES)
              {
                do_rename = FALSE ;
                XV_SET(fio->value[FILE_NAME], PANEL_VALUE, basename, 0) ;
              }
          }

        if (do_rename && rename(fullname, newname) == -1 )
        {
          fm_msg(TRUE, sys_errlist[errno]);
          error = TRUE;
        }
      }
    }
  }

/*
 * Note: we are comparing the current value of the text item with the 1st
 * file's value, to see if they have changed.  If so, then we apply the
 * changed value to the current selected file we are looking at.  It is 
 * possible to confuse this simple test, but this should work in most cases
 * and saves a lot of system calls to check the currect file's values.
 */
 
/*
 *  Change the actual file's owner
 */
  inactive = (Boolean)xv_get(fio->value[OWNER], PANEL_INACTIVE) ;
  if ( !inactive )
  {
    sp = (char *)xv_get(fio->value[OWNER], PANEL_VALUE);
    if ( sp && !EQUAL(sp, fio->f_owner) )
    {
      if ( (i = fm_getuid(sp)) == -1 )
        fm_msg(TRUE, Fm.msg[MUNKNOWNOWNER]) ;
      else if ( chown(fullname, i, -1) == -1 )
      {
        fm_msg(TRUE, sys_errlist[errno]);
        error = TRUE;
      }
    }
  }
 
/*
 *  Change the actual file's group
 */
  inactive = (Boolean)xv_get(fio->value[GROUP], PANEL_INACTIVE) ;
  if ( !inactive )
  {
    sp = (char *)xv_get(fio->value[GROUP], PANEL_VALUE);
    if ( sp && !EQUAL(sp, fio->f_group) )
    {
      if ( (i = fm_getgid(sp)) == -1 )
        fm_msg(TRUE, Fm.msg[MUNKNOWNGROUP]) ;
      else if ( chown(fullname, -1, i) == -1 )
      {
        fm_msg(TRUE, sys_errlist[errno]);
        error = TRUE;
      }
    }
  }
 
/*
 *  Change the actual file's permissions
 */
  for ( i=0 ; i<NUM_TOGGLES ; i++ )
  {
    inactive = (Boolean)xv_get(fio->toggle[i], PANEL_INACTIVE) ;
    if ( inactive ) break ;
  }

  if (!inactive)
    {
      i = fio_toggle_to_int() ;

      if ((fio->f_status.st_mode & ~S_IFMT) != i)
        {
          if (stat(fullname, &sbuf) == 0)
            {
              if (sbuf.st_mode & S_ISUID) i += S_ISUID ;
              if (sbuf.st_mode & S_ISGID) i += S_ISGID ;
              if (chmod(fullname, i) == -1)
                {
                  fm_msg(TRUE, sys_errlist[errno]) ;
                  error = TRUE ;
                  if (stat(fullname, &sbuf) == 0)
                    set_toggles(sbuf, TRUE) ;    /* Reset permission toggles. */
                }
            }
        }
    }
 
  return(error);
}

 
/*ARGSUSED*/
static void
fio_apply_proc(item, event)
Panel_item item ;
Event *event ;
{
  register int i, error = 1 ;
  char *s, buf[MAXPATHLEN] ;

  PANEL_PRESSED(item, event) ;            /* for usability studies */

  if (Fm.tree.selected)
  { 
    error = fio_apply_change(fio->fullname);

    /* A name-change redraws the window */
    s = (char *)xv_get(fio->value[FILE_NAME], PANEL_VALUE);
    if ( *s && EQUAL(s, (char *)Fm.tree.selected->name) )
    {
      i = strlen((char *)Fm.tree.selected->name);
      STRNCPY((char *)Fm.tree.selected->name, s, i);
      Fm.tree.selected->name[i] = 0;
      fm_drawtree(FALSE);
    }
  }
  else
  {
    register File_Pane_Object **curr, **last ;
    register int nseln = 0 ;

    for ( i=0 ; i<Fm.num_win ; i++ )
    {
      curr = Fm.file[i]->object ;
      last = Fm.file[i]->object + Fm.file[i]->num_objects ;
      for ( ; curr != last ; curr++ )
      {
        if ( (*curr)->selected )
        {
          SPRINTF(buf, "%s/%s", Fm.file[i]->path, (*curr)->name) ;
          error = fio_apply_change(buf) ;
          nseln++ ;
        }
      }

      if ( nseln == 0 )
        fm_msg(TRUE, Fm.msg[MESELFIRST]);
      if ( !error && Fm.frame[i] != NULL)
        fm_display_folder((BYTE) FM_BUILD_FOLDER, i);
    } /* for */
  }
    
  if ( !error && !xv_get(fio->frame, FRAME_CMD_PUSHPIN_IN) )
    fio_done_proc(fio->frame) ;
}   


/*ARGSUSED*/
static void
fio_reset_proc(item, event)
Panel_item item ;
Event *event ;
{
  PANEL_PRESSED(item, event) ;          /* for usability studies */

  fio_update_panel() ;

  /* do this so XView will not dismiss the possibly unpinned popup */
  (void)xv_set(item, PANEL_NOTIFY_STATUS, XV_ERROR, 0);
}   

