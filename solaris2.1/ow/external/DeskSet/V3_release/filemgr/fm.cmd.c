#ifndef lint
static char sccsid[]="@(#)fm.cmd.c	4.31 16 Sep 1992 Copyright (c) 1987-1991 Sun Microsystems, Inc.";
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

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/file.h>
#include <sys/param.h>
#include <sys/wait.h>

#include <xview/xview.h>
#include <xview/scrollbar.h>
#include <xview/panel.h>
#include <xview/canvas.h>
#include <xview/notice.h>
#include <xview/tty.h>
#include <xview/seln.h>

#include "fm.h"
#include "fm.extern.h"
#include "ds_popup.h"

#define CMD_FILE               ".fmcmd"	/* file commands are loaded from */
#define OLD_CMD_FILE           ".fvcmd"

#define M_OPEN_FILE             1       /* Open's pull right menu */
#define M_RUN_WITH_ARGS         2
#define M_OPEN_EDIT             3

/* Control panel items */
static Menu open_menu = NULL ;    	/* Pullright menu used in diff. spots */
static Menu open_dir_menu = NULL ;      /* Open menu used for directories. */
static Menu Filemenu = NULL ;           /* Access the file system menu */
static Menu Viewmenu = NULL ;           /* Change the visual state menu */
static Menu Editmenu = NULL ;    	/* Modify object menu */
static Menu Propsmenu = NULL ;          /* Modify properties menu */
static Menu Gotomenu = NULL ;     	/* Contains field entry and FIND */
static Menu pp_menu = NULL ;    	/* Path pane floating menu */
static Menu tp_menu = NULL ;    	/* Tree pane floating menu */
static Menu fp_menu = NULL ;    	/* Folder pane floating menu */
Panel_item Path_item = NULL ;

static Menu Custom_cmd_menu;            /* Filled in from $HOME/CMD_FILE */

#define  M_EL_CUT              1    /* Edit list button menu commands. */
#define  M_EL_COPY             2
#define  M_EL_PASTE            3
#define  M_EL_DELETE           4

#define  M_EL_PASTE_BEFORE     31   /* Edit list paste menu commands. */
#define  M_EL_PASTE_AFTER      32
#define  M_EL_PASTE_TOP        33
#define  M_EL_PASTE_BOTTOM     34

#define  CMDBUFSIZE            255
#define  MAXCMDITEMS           9    /* Max # of command frame panel items. */

#define  CMDLINE_KEY           100  /* Keys for XV_KEY_DATA for menu items. */
#define  ALIAS_KEY             200
#define  OUTPUT_KEY            300
#define  PROMPT_KEY            400
#define  PTEXT1_KEY            500 
#define  PTEXT2_KEY            600

static enum cmd_pitype { CMD_LIST,   CMD_MLABEL, CMD_CMDLINE, CMD_PROMPT,
                         CMD_PTEXT1, CMD_PTEXT2, CMD_OUTPUT,  CMD_APPLY,
                         CMD_RESET } ;

static Frame Cmd_frame = NULL ;
static Menu Cmd_el_menu, Cmd_el_paste_menu ;
static Panel_item Cmditems[MAXCMDITEMS] ;

static int Cmd_menuitem_no = -1 ;
static int Cmd_new_cmd     = FALSE ;
static int add_old         = TRUE ;   /* Add in commands from ~/.fvcmd? */
static int isgoto_select   = FALSE ;  /* Set for goto button click SELECT. */
static int props_def ;                /* Props menu default menu item. */

static Frame Cmd_run_frame = NULL ;
static Menu_item Cmd_exec_mi ;
static Panel_item Cmd_run_message ;
static Panel_item Cmd_run_args = NULL ;
static char *Cmd_el_label = NULL ;
static int Cmd_el_mno = -1 ;
static void fm_exec_cmd_run() ;
extern int paste_like_dnd_from_menu();
extern int fm_copy_like_dnd();
extern int fm_link_like_dnd();
extern int fm_cut_like_dnd();

char *Path_s[2];	/* holds "Path" or "Tree" string to init Path_p */
char Path_p[32];	/* holds "Path" or "Tree" string for view menu */

extern void default_print_proc(), custom_print_popup() ;

/* used for both menu indexes and current viewing state */
static enum View_Indexes {
    /* Title item 	  1 */
    VIEW_PATH 		= 2,
    /* blank              3 */
    VIEW_ICON_BY_NAME 	= 4,
    VIEW_ICON_BY_TYPE 	= 5,
    VIEW_LIST_BY_NAME 	= 6,
    VIEW_LIST_BY_TYPE 	= 7,
    VIEW_LIST_BY_SIZE 	= 8,
    VIEW_LIST_BY_DATE 	= 9,
    /* blank             10 */
    VIEW_CUSTOM 	=11
  } ;
static int View_menu_key = -1 ;

typedef struct Custom_View_Struct {
  Frame frame ;
  Panel panel ;
  Panel_item display_i ;	/* display mode toggle */
  Panel_item content_i ;        /* view by content choices */
  Panel_item sort_i ;		/* sort mode toggle */
  Panel_item hidden_i ;		/* show hidden files toggle */
  Panel_item list_i ;		/* list choices */
  Panel_item layout_i ;		/* layout by row or column toggle */
  Panel_item apply_b ;		/* apply button */
  Panel_item reset_b ;		/* reset button */
} Custom_View_Object, *CVO ;

static CVO cvo = NULL ;		/* Custom View Object ptr */

static char *fm_get_single_cmd     P((char *, int *, int *)) ;

static int cmd_popup_modified      P(()) ;
static int create_file             P((Menu, Menu_item)) ;
static int create_folder           P((Menu, Menu_item)) ;
static int create_shell            P(()) ;
static int cvo_make_frame          P(()) ;
static int cvo_make_panel          P(()) ;
static int edit_button             P((Panel_item, Event *)) ;
static int enter_cmd               P(()) ;
static int file_button             P((Panel_item, Event *)) ;
static int fm_exec_your_cmd        P((Menu, Menu_item)) ;
static int fm_get_list_row         P((Panel_item)) ;
static int give_cmd_popup_warning  P(()) ;
static int goto_button             P((Panel_item, Event *)) ;
static int goto_line_proc          P((Panel_item, Event *)) ;
static int goto_object             P((Menu, Menu_item)) ;
static int new_file                P((int, char *)) ;
static int props_button            P((Panel_item, Event *)) ;
static int view_button             P((Panel_item, Event *)) ;

static Menu create_open_dir_menu   P(()) ;
static Menu open_menu_gen_proc     P((Menu, Menu_generate)) ;

static void build_cmd_panel_list   P((Panel_item)) ;
static void build_custom_cmd_menu  P(()) ;
static void change_view_style      P((Menu, Menu_item)) ;
static void cvo_apply_proc         P((Panel_item, Event *)) ;
static void cvo_display_item_proc  P((Panel_item, Event *)) ;
static void cvo_list_item_proc     P((Panel_item, Event *)) ;
static void cvo_reset_proc         P((Panel_item, Event *)) ;
static void done                   P(()) ;
static void fm_cmd_apply           P((Panel_item, Event *)) ;
static void fm_cmd_el_menu_proc    P((Menu, Menu_item)) ;
static void fm_cmd_list_notify     P((Panel_item, char *, Xv_opaque,
                                      Panel_list_op, Event *)) ;
static void fm_cmd_new             P((Panel_item, Event *)) ;
static void fm_cmd_reset           P((Panel_item, Event *)) ;
static void fm_el_paste            P((int)) ;
static void fm_exec_cmd_run        P((Panel_item, Event *)) ;
static void fm_include_old         P((char *)) ;
static void fm_process_cmdfile     P((char *)) ;
static void goto_menu_proc         P((Menu, Menu_item)) ;
static void open_menu_file         P((Menu, Menu_item)) ;
static void set_layout_item        P(()) ;
static void set_list_item          P(()) ;
static void update_custom_cmd_menu P(()) ;


int
fm_chdir(wno)
int wno ;
{
  CHDIR((char *) Fm.file[wno]->path) ;
  Fm.curr_wno = wno;
}


static Menu
open_menu_gen_proc(m, op)
Menu m ;
Menu_generate op ;
{
  int j = 0 ;
  int end = Fm.num_win ;
  File_Pane_Object **f_p, **l_p ;    /* Files array pointers */

  if (op == MENU_DISPLAY)
    {
      if (Fm.tree.selected) return(open_dir_menu) ;
      else
        {
          for (j = 0; j < end; j++)
            {      
              l_p = Fm.file[j]->object + Fm.file[j]->num_objects ;
              for (f_p = Fm.file[j]->object; f_p != l_p; f_p++)
                if ((*f_p)->selected && (*f_p)->type == FT_DIR)
                  return(open_dir_menu) ;
            }
          return(open_menu) ;
        }
    }
  return(m) ;
}


/*ARGSUSED*/
static void
open_menu_file(m, mi) 			/* Process Open's pull right */
Menu m ;
Menu_item mi ;
{
  int opt ;

  MENU_PRESSED(m, mi) ;         /* for usability testing */

  opt = (int)xv_get(mi, MENU_CLIENT_DATA) ;
 
/*
 *  Open files in all windows, at no particular position, 1 copy only
 */
  if ( opt == M_OPEN_FILE )
  {
    /* use subframes, no editor, no args */
    open_files(ALL_WINDOWS, NULL_X, NULL_Y, NULL, TRUE, FALSE, FALSE) ;
  }
  else if ( opt == M_OPEN_EDIT )
  {
    /* use subframes, use editor, no args */
    open_files(ALL_WINDOWS, NULL_X, NULL_Y, NULL, TRUE, TRUE, FALSE) ;
  }
  else if ( opt == M_RUN_WITH_ARGS )
  {
    /* use subframes, no editor, use args */
    open_files(ALL_WINDOWS, NULL_X, NULL_Y, NULL, TRUE, FALSE, TRUE) ;
  }
  else
    FPRINTF(stderr, EGET("filemgr: bad menu data (%d) detected\n"), opt) ;
}


/*
 *  Collect all selected files in a window(s) into a char buffer and return 
 *  the number of files in the buffer.
 *
 *  If Give error message and return NULL if selected file's length is 
 *  greater than 4096 bytes.
 */
int
get_selections(wno, buf, no_folders)
  int wno ;
  char *buf ;
  Boolean no_folders ;		/* include folders? */
{
  register int j=0, end=Fm.num_win, len=0, cnt=0;
  register File_Pane_Object **f_p, **l_p;  /* Files array pointers */

  if ( wno != ALL_WINDOWS ) {
    j = wno ;
    end = wno+1 ;
  }

  STRCPY(buf, "");			/* initialize string */
  for (j = 0; j < end ; j++)
  {
    l_p = Fm.file[j]->object + Fm.file[j]->num_objects ;
    for (f_p = Fm.file[j]->object; f_p != l_p; f_p++)
    {
      if ((*f_p)->selected)
      {
        if (no_folders && (*f_p)->type != FT_DOC &&
          (*f_p)->type != FT_APP)
          continue;
        len += strlen((char *) Fm.file[j]->path) + 1 ;
        len += strlen((char *)(*f_p)->name)+1 ;
        if (len >= 4096) {
          fm_msg(TRUE, MGET( 
"Not enough memory to hold selected files -- please select fewer files")) ;
          return(NULL) ;
        }
        if (cnt) STRCAT(buf, " ");
        STRCAT(buf, (char *) Fm.file[j]->path) ;
        STRCAT(buf, "/");
        STRCAT(buf, (char *)(*f_p)->name);
        cnt++ ;
      }
    }
  }
  return(cnt) ;
}


/*
 * Returns the first selected item in a given window(s).
 */
File_Pane_Object *
get_first_selection(wno)
int wno ;
{
  register File_Pane_Object **f_p, **l_p;  /* Files array pointers */
  register int j = 0, end = Fm.num_win ;

  if ( wno != ALL_WINDOWS ) {
    j = wno ;
    end = wno+1 ;
  }

  /* Stop at first selection */
  for (; j < end; j++)
    for (f_p = Fm.file[j]->object,
         l_p = Fm.file[j]->object + Fm.file[j]->num_objects; f_p < l_p; f_p++)
      if ((*f_p)->selected)
        return((File_Pane_Object *)*f_p);

  return(NULL);
}


/*ARGSUSED*/
int
fm_select_all(m, mi)
Menu m;
Menu_item mi;
{
  register File_Pane_Object **f_p, **l_p;  /* Files array pointers */
  register int i;           /* Index */
  int wno=0;

  MENU_PRESSED(m, mi) ;		/* for usability testing */

  wno = xv_get(m, MENU_CLIENT_DATA);

  for (f_p = Fm.file[wno]->object,
       l_p = Fm.file[wno]->object + Fm.file[wno]->num_objects, i = 0;
       f_p < l_p; f_p++, i++)
    if (!(*f_p)->selected)
    {
      (*f_p)->selected = TRUE;
      draw_ith(i, wno);
    }

  if (Fm.tree.selected)
  {
    /* Turn off tree selection.  Only 1 window
     * can have selected objects...
     */
 
    fm_treedeselect();
  }
}
 
 
/*ARGSUSED*/
static int
create_folder(m, mi)
Menu m ;
Menu_item mi ;
{
  MENU_PRESSED(m, mi) ;		/* for usability testing */

  new_file(TRUE, LGET("NewFolder")) ;
}


/*ARGSUSED*/
static int
create_file(m, mi)
Menu m ;
Menu_item mi ;
{
  MENU_PRESSED(m, mi) ;		/* for usability testing */

  new_file(FALSE,  LGET("NewDocument")) ;
}


char *
unique_filename(name)
char *name ;
{
  char buf[MAXPATHLEN] ;	/* possibly changed filename */

  if (access(name, F_OK) == 0) {
    fm_increment_copy_number((char *) name, (char *) buf);
    strcpy(name, buf) ;
  }
  return(name) ;
}


static int
new_file(folder, fname)     /* Create an empty file */
  Boolean folder;       /* Create folder? */
  char *fname;           /* Object name */
{
  register Tree_Pane_Object *t_p, *nt_p, *ot_p;   /* Tree pointers */
  register File_Pane_Object **f_p, **l_p;        /* Files array pointers */
  int fd;
  int i;
  char name[64] ;


  /* be sure to create folders & documents in the main frame! */
  fm_chdir(FM_WIN);

  strcpy(name, fname);	

  (void)unique_filename(name) ;	/* get a unique file name */

  errno = 0;
  if (folder)
    MKDIR(name, 0777);
  else
    if ((fd = open(name, O_WRONLY|O_CREAT, 00666)) != -1)
      CLOSE(fd);

  if (errno)
  {
    /* No luck, bitch and return */
    fm_msg(TRUE, Fm.msg[MECREAT], name, sys_errlist[errno]);
    return;
  }

  if (folder)
  {
    /* Build structure and insert it into tree, placing it in
     * correct alphabetic order..
     */
 
    if ( ((t_p=(Tree_Pane_Object *) LINT_CAST(fm_malloc((unsigned) (sizeof(Tree_Pane_Object))))) == NULL) ||
         ((t_p->name = (WCHAR *)fm_malloc((unsigned)strlen(name)+1)) == NULL))
      return;
 
    t_p->child = NULL;
    t_p->parent = Fm.tree.current;
    t_p->mtime = time((time_t *)0);
    t_p->status = 0;
    STRCPY((char *)t_p->name, name);
 
    for (ot_p = NULL, nt_p = Fm.tree.current->child; nt_p;
      ot_p = nt_p, nt_p = nt_p->sibling)
      if (strcmp((char *)t_p->name, (char *)nt_p->name) < 0)
      {
        if (ot_p)
          ot_p->sibling = t_p;
        else
          Fm.tree.current->child = t_p;
        t_p->sibling = nt_p;
        break;
      }
 
    /* Deselect folder in tree, select folder in folder pane,
     * redraw... */
 
    if (Fm.tree.selected)
      fm_treedeselect();
    fm_drawtree(TRUE);
  }

  /* MAJOR KLUDGE
   * 
   * fm_rename() depends on the x value to be set in display_icon() 
   * which is called by fm_display_folder().
   * 
   * The first display folder does not neccessarily display the folder;
   * it can bail out if the canvas height changes, and causes a redisplay
   * event later from the scrollbar changing.  In this event, x is not
   * set until too late, and screws up fm_rename().
   * 
   * So, the 2nd display will force a redisplay, but also can cause it to
   * repaint 2x.
   *
   * The redrawing stuff has to be separated so that you can build 
   * Fm.file[] w/o painting it at the same time.
   */
  fm_display_folder((BYTE) FM_NEW_FOLDER, FM_WIN);
  fm_display_folder((BYTE) FM_BUILD_FOLDER, FM_WIN);
 
  /*
   * Let's assume that the next thing the user will do is to
   * rename that newly created file.
   */
  l_p = Fm.file[FM_WIN]->object + Fm.file[FM_WIN]->num_objects ;
  for (f_p = Fm.file[FM_WIN]->object, i = 0; f_p != l_p; f_p++, i++)
    if (strcmp(name, (char *)(*f_p)->name) == 0) {
      fm_scroll_to(i, FM_WIN);
      fm_rename(FM_WIN, i);
      break;
    }
}


/*
 *  custom view done proc
 */
int
cvo_done_proc()
{
  (void)xv_destroy_safe(cvo->frame) ;
  cvo->frame = NULL ;
}


/*
 *  Create the custom view frame
 */
static int
cvo_make_frame()
{
  cvo->frame = xv_create(Fm.frame[0], FRAME_CMD,
    XV_LABEL, LGET("File Manager: Customize View"),
    WIN_IS_CLIENT_PANE,
    FRAME_SHOW_FOOTER,          FALSE,
    FRAME_SHOW_LABEL,           TRUE,
    FRAME_NO_CONFIRM,           TRUE,
#ifdef OW_I18N
	WIN_USE_IM,		FALSE,
#endif
    FRAME_DONE_PROC,            cvo_done_proc,
    0);
  return(cvo->frame ? 1 : 0);
}


/*
 *  custom view apply button proc.
 */
/*ARGSUSED*/
static void
cvo_apply_proc(pi, event)
Panel_item pi ;
Event *event ;
{
  register int i;   		/* tmp value to compare against current */
  BYTE redisplay=0;     	/* need to redisplay folder? */

  PANEL_PRESSED(pi, event) ;    /* for usability studies */

/* check display toggle */

  /* KLUDGE - since we do not have a variable which saves the state of the
   * old display value, check the static value we have previously saved.
   */
  i = (int)xv_get(cvo->display_i, PANEL_VALUE);
  if ( i != Fm.display_mode )
  {
    redisplay = FM_BUILD_FOLDER;
    Fm.display_mode = i ;

/* set the scroll height (also used for repaint procs) */
    for (i=0; i<Fm.num_win; i++)
      if (Fm.frame[i])
        fm_file_scroll_height(i);
  }

/* check view by content choices. */

  i = (int)xv_get(cvo->content_i, PANEL_VALUE);
  if ( i != Fm.content_types )
  {
    redisplay = FM_BUILD_FOLDER;
    Fm.content_types = i ;
  }

/* check sort toggle */

  i = (int)xv_get(cvo->sort_i, PANEL_VALUE);
  if ( i != Fm.sortby )
  {
    redisplay = FM_BUILD_FOLDER;
    Fm.sortby = i ;
  }
 
/* check hidden toggle */

  i = (int)xv_get(cvo->hidden_i, PANEL_VALUE);
  if ( i != (Fm.see_dot ? 1 : 0) )
  {
    redisplay = FM_BUILD_FOLDER;
    Fm.see_dot = (i ? 1 : 0);

    fm_busy_cursor(TRUE, FM_WIN);
    fm_drawtree(TRUE);		/* redraw tree */
    fm_busy_cursor(TRUE, FM_WIN);
  }
 
/* check list options choices */

  i = (int)xv_get(cvo->list_i, PANEL_VALUE);

  if (i != Fm.listopts)
  {
    redisplay = FM_STYLE_FOLDER;
    Fm.listopts = i;

/* set the scroll height (also used for repaint procs) */
    for (i=0; i<Fm.num_win; i++)
      if (Fm.frame[i])
        fm_file_scroll_height(i);
  }
 
/* check icon layout toggle */

  i = (int)xv_get(cvo->layout_i, PANEL_VALUE);
  if ( i != Fm.dispdir)
  {
    redisplay = FM_STYLE_FOLDER;
    Fm.dispdir = i ;
  }
 
/* redisplay directory if needed */
 
  if (redisplay)
  {
    fm_msg(FALSE, MGET("Redrawing folder pane...") ) ;
    for (i=0; i<Fm.num_win; i++)
      if (Fm.frame[i])
      {
        fm_busy_cursor(TRUE, i);
        fm_display_folder(redisplay, i);
        fm_busy_cursor(FALSE, i);
      }
    fm_clrmsg() ;
  }

  write_cmdline();
  write_resources();
}


/* 
 *  Grayout/Activate custom popup layout item
 */
static void
set_layout_item()
{
  int opt = (int)xv_get(cvo->list_i, PANEL_VALUE) ;

  if ( opt != 0 )
    XV_SET(cvo->layout_i, PANEL_INACTIVE, TRUE, 0) ;
  else
    XV_SET(cvo->layout_i, PANEL_INACTIVE, FALSE, 0) ;
}


/* 
 *  Grayout/Activate custom popup list item
 */
static void
set_list_item()
{
  int opt = (int)xv_get(cvo->display_i, PANEL_VALUE) ;

  if ( opt == VIEW_BY_CONTENT )
  {
    XV_SET(cvo->sort_i, PANEL_VALUE, SORT_BY_NAME, 0) ;
    XV_SET(cvo->layout_i, PANEL_VALUE, 0, 0) ;

    XV_SET(cvo->content_i, PANEL_INACTIVE, FALSE, 0) ;
    XV_SET(cvo->sort_i,    PANEL_INACTIVE, TRUE, 0) ;
    XV_SET(cvo->list_i,    PANEL_INACTIVE, TRUE, 0) ;
    XV_SET(cvo->layout_i,  PANEL_INACTIVE, TRUE, 0) ;
  }
  else if ( opt == VIEW_BY_LIST )
  {
    XV_SET(cvo->content_i, PANEL_INACTIVE, TRUE, 0) ;
    XV_SET(cvo->sort_i,    PANEL_INACTIVE, FALSE, 0) ;
    XV_SET(cvo->list_i,    PANEL_INACTIVE, FALSE, 0) ;
    /* call to gray out layout item if needed */
    set_layout_item() ;
  }
  else 
  {
    XV_SET(cvo->content_i, PANEL_INACTIVE, TRUE, 0) ;
    XV_SET(cvo->sort_i,    PANEL_INACTIVE, FALSE, 0) ;
    XV_SET(cvo->list_i,    PANEL_INACTIVE, TRUE, 0) ;
    XV_SET(cvo->layout_i,  PANEL_INACTIVE, FALSE, 0) ;
  }

}


/* 
 *  Panel notify proc for the custom popup list item
 */
/*ARGSUSED*/
static void
cvo_list_item_proc(pi, event)
Panel_item pi ;
Event *event ;
{
  PANEL_PRESSED(item, event) ;          /* for usability studies */
  set_layout_item() ;
}


/* 
 *  Panel notify proc for the custom popup display item
 */
/*ARGSUSED*/
static void
cvo_display_item_proc(pi, event)
Panel_item pi ;
Event *event ;
{
  PANEL_PRESSED(item, event) ;          /* for usability studies */
  set_list_item() ;
}


/*
 *  Set values of custom view popup
 */
int
set_view_values()
{
  XV_SET(cvo->display_i, PANEL_VALUE, Fm.display_mode, 0) ;
  XV_SET(cvo->content_i, PANEL_VALUE, Fm.content_types, 0) ;
  XV_SET(cvo->sort_i, PANEL_VALUE, Fm.sortby, 0) ;
  XV_SET(cvo->hidden_i, PANEL_VALUE, (Fm.see_dot ? 1 : 0), 0);
  XV_SET(cvo->list_i, PANEL_VALUE, Fm.listopts, 0);
  XV_SET(cvo->layout_i, PANEL_VALUE, Fm.dispdir , 0);
}


/*
 *  custom view reset button proc.
 */
/*ARGSUSED*/
static void
cvo_reset_proc(item, event)
Panel_item item ;
Event *event ;
{
  PANEL_PRESSED(item, event) ;          /* for usability studies */

  set_view_values() ;			/* set values on popup */
 
  /* KLUDGE -- so XView will not dismiss the possibly unpinned popup */
  (void)xv_set(item, PANEL_NOTIFY_STATUS, XV_ERROR, 0);
}


/*
 *  Create the custom view panel
 */
static int
cvo_make_panel()
{
  int row = 0 ;

  Server_image row_image ;
  static unsigned short row_icon_bits[] = {
#include "row_pi.icon"		/* icon for showing icon layout by row */
  } ;

  Server_image col_image ;
  static unsigned short col_icon_bits[] = {
#include "col_pi.icon"		/* icon for showing icon layout by cols */
  } ;
 
  /* command frame already comes with a panel, so use that one */
  cvo->panel = (Panel)xv_get(cvo->frame, FRAME_CMD_PANEL);
  XV_SET(cvo->panel, XV_HELP_DATA, "filemgr:Custom_View_Panel", 
		     WIN_CMS, Fm.cmd_cms, 0) ;
 
  if (!cvo->panel) return(0) ;
 
/* display mode toggle */
 
  cvo->display_i = xv_create(cvo->panel, PANEL_CHOICE,
    PANEL_LABEL_STRING,         LGET("Display Mode:"),
    PANEL_LABEL_BOLD,           TRUE,
    PANEL_LAYOUT,               PANEL_HORIZONTAL,
    PANEL_CHOICE_STRINGS,
      LGET("Icon"),		/* need to update VIEW_BY... defines */
      LGET("List"),		/* if order is changed.              */
      LGET("Content"),
      0,
    PANEL_VALUE, 		Fm.display_mode,
    PANEL_NOTIFY_PROC,		cvo_display_item_proc,
    PANEL_ITEM_Y,               xv_row(cvo->panel, row++),
    XV_HELP_DATA,               "filemgr:Custom_View_Display_Mode",
    0);

/* view by content options */

  cvo->content_i = xv_create(cvo->panel, PANEL_TOGGLE,
    PANEL_LABEL_STRING,         LGET("Files to View:"),
    PANEL_LABEL_BOLD,           TRUE,
    PANEL_LAYOUT,               PANEL_HORIZONTAL,
    PANEL_CHOICE_STRINGS,
      LGET("Monochrome Icons"),
      LGET("Monochrome Images"),
      LGET("Color Icons"),
      0,
    PANEL_VALUE,                Fm.content_types,
    PANEL_INACTIVE,             (Fm.display_mode != VIEW_BY_CONTENT),
    PANEL_ITEM_Y,               xv_row(cvo->panel, row++),
    XV_HELP_DATA,               "filemgr:Custom_View_Content_Mode",
    0);

/* sort by toggle */
 
  cvo->sort_i = xv_create(cvo->panel, PANEL_CHOICE,
    PANEL_LABEL_STRING,         LGET("Sort By:"),
    PANEL_LABEL_BOLD,           TRUE,
    PANEL_LAYOUT,               PANEL_HORIZONTAL,
    PANEL_CHOICE_STRINGS,
      LGET("Name"),		/* need to update SORT_BY... defines */
      LGET("Type"),		/* if order is changed.              */
      LGET("Size"),
      LGET("Date"),
      0,
    PANEL_VALUE, 		Fm.sortby,
    PANEL_ITEM_Y,               xv_row(cvo->panel, row++),
    XV_HELP_DATA,               "filemgr:Custom_View_Sort",
    0);
 
/* hidden items toggle */

  cvo->hidden_i = xv_create(cvo->panel, PANEL_CHOICE,
    PANEL_LABEL_STRING,         LGET("Hidden Files:"),
    PANEL_LABEL_BOLD,           TRUE,
    PANEL_LAYOUT,               PANEL_HORIZONTAL,
    PANEL_CHOICE_STRINGS,
      LGET("Hide"),
      LGET("Show"),
      0,
    PANEL_VALUE, 		(Fm.see_dot ? 1 : 0),
    PANEL_ITEM_Y,               xv_row(cvo->panel, row++),
    XV_HELP_DATA,               "filemgr:Custom_View_Hidden_Items",
    0);

/* list options */

  cvo->list_i = xv_create(cvo->panel, PANEL_TOGGLE,
    PANEL_LABEL_STRING,         LGET("List Options:"),
    PANEL_LABEL_BOLD,           TRUE,
    PANEL_LAYOUT,               PANEL_HORIZONTAL,
    PANEL_CHOICE_NCOLS,		2,
    PANEL_CHOICE_STRINGS,
      LGET("Permissions"),
      LGET("Links"),
      LGET("Owner"),
      LGET("Group"),
      LGET("Size"),
      LGET("Date"),
      0, 
    PANEL_VALUE, 		Fm.listopts,
    PANEL_NOTIFY_PROC,		cvo_list_item_proc,
    PANEL_ITEM_Y,               xv_row(cvo->panel, row++),
    XV_HELP_DATA,               "filemgr:Custom_View_List_Options",
    0);

  row += 2 ;			/* get past 6 items div 2 cols */

/* layout (column vs row) toggle */

  row_image = (Server_image)xv_create(XV_NULL, SERVER_IMAGE,
    SERVER_IMAGE_BITS, 		row_icon_bits,
    SERVER_IMAGE_DEPTH,		1,
    XV_WIDTH,			16,
    XV_HEIGHT,			16,
    0) ;

  col_image = (Server_image)xv_create(XV_NULL, SERVER_IMAGE,
    SERVER_IMAGE_BITS, 		col_icon_bits,
    SERVER_IMAGE_DEPTH,		1,
    XV_WIDTH,			16,
    XV_HEIGHT,			16,
    0) ;

  cvo->layout_i = xv_create(cvo->panel, PANEL_CHOICE,
    PANEL_LABEL_STRING,         LGET("Icon Layout:"),
    PANEL_LABEL_BOLD,           TRUE,
    PANEL_LAYOUT,               PANEL_HORIZONTAL,
    PANEL_CHOICE_IMAGES,
      row_image,
      col_image,
      0,
    PANEL_VALUE, 		Fm.dispdir,
    PANEL_ITEM_Y,               xv_row(cvo->panel, row++),
    XV_HELP_DATA,               "filemgr:Custom_View_Icon_Layout",
    0);
  
  row++ ;			/* blank line before buttons */

/* apply button */

  cvo->apply_b = xv_create(cvo->panel, PANEL_BUTTON,
    PANEL_LABEL_STRING,         LGET("Apply"),
    PANEL_NOTIFY_PROC,          cvo_apply_proc,
    PANEL_ITEM_Y,               xv_row(cvo->panel, row),
    XV_HELP_DATA,               "filemgr:apply",
    0);

/* reset button */

  cvo->reset_b = xv_create(cvo->panel, PANEL_BUTTON,
    PANEL_LABEL_STRING,         LGET("Reset"),
    PANEL_NOTIFY_PROC,          cvo_reset_proc,
    PANEL_ITEM_Y,               xv_row(cvo->panel, row),
    XV_HELP_DATA,               "filemgr:reset",
    0);

/* center items around the colon ":" */

  ds_justify_items(cvo->panel, FALSE) ;

/* Call these to gray out certain panel items */

  set_list_item() ;

  window_fit(cvo->panel);
  ds_center_items(cvo->panel, row, cvo->apply_b, cvo->reset_b, NULL);
  return(1);
}



/*
 *  Create the custom view popup which allows the user to customize
 *  the way he views files.
 */

/*ARGSUSED*/
void
custom_view_popup(m, mi)
Menu m ;
Menu_item mi ;
{
  MENU_PRESSED(m, mi) ;         /* for usability testing */
 
  /* if the popup already exists, just show it on the screen */
  if (cvo && cvo->frame) {
    xv_set(cvo->frame, XV_SHOW, TRUE, FRAME_CMD_PUSHPIN_IN, FALSE, 0) ;
    return ;
  }

  /* otherwise, create the popup and position it */
  cvo = (CVO) LINT_CAST(malloc(sizeof(Custom_View_Object))) ;

  if (!cvo || !cvo_make_frame() || !cvo_make_panel()) {
    if (cvo->frame) (void)xv_destroy_safe(cvo->frame) ;
    fm_msg(TRUE, Fm.msg[XV_CREATE_ERROR]) ;
    return ;
  }

  window_fit(cvo->frame) ;
  ds_position_popup(Fm.frame[0], cvo->frame, DS_POPUP_RIGHT) ;
  XV_SET(cvo->frame, XV_SHOW, TRUE, 0);
}


int
change_all_list_options(on)
int on ;
{
  if ( on )
  {
    Fm.listopts |= LS_DATE ;
    Fm.listopts |= LS_PERMS ;
    Fm.listopts |= LS_LINKS ;
    Fm.listopts |= LS_OWNER ;
    Fm.listopts |= LS_GROUP ;
    Fm.listopts |= LS_SIZE ;
  }
  else
  {
    Fm.listopts &= ~LS_DATE ;
    Fm.listopts &= ~LS_PERMS ;
    Fm.listopts &= ~LS_LINKS ;
    Fm.listopts &= ~LS_OWNER ;
    Fm.listopts &= ~LS_GROUP ;
    Fm.listopts &= ~LS_SIZE ;
  }
}
 

/*ARGSUSED*/
static void
change_view_style(m, mi)
  Menu m;
  Menu_item mi;
{
  register File_Pane_Object **curr, **last;  /* Files array pointers */
  register int i ;
  int opt = (int)xv_get(mi, XV_KEY_DATA, View_menu_key) ;
  static int old_opt ;	/* last options pressed */

  MENU_PRESSED(m, mi) ;		/* for usability testing */

  if ( opt == old_opt ) 
    return ;			/* chose same option twice - ignore */

  old_opt = opt ;
  fm_busy_cursor(TRUE, FM_WIN);

  switch ( opt )
  {
    case VIEW_ICON_BY_NAME :
      Fm.display_mode = VIEW_BY_ICON ;
      Fm.sortby = SORT_BY_NAME ;
      break ;
    case VIEW_ICON_BY_TYPE :
      Fm.display_mode = VIEW_BY_ICON ;
      Fm.sortby = SORT_BY_TYPE ;
      break ;
    case VIEW_LIST_BY_NAME :
      Fm.display_mode = VIEW_BY_LIST ;
      Fm.sortby = SORT_BY_NAME ;
      break ;
    case VIEW_LIST_BY_TYPE :
      Fm.display_mode = VIEW_BY_LIST ;
      Fm.sortby = SORT_BY_TYPE ;
      break ;
    case VIEW_LIST_BY_SIZE :
      Fm.display_mode = VIEW_BY_LIST ;
      Fm.sortby = SORT_BY_SIZE ;
      break ;
    case VIEW_LIST_BY_DATE :
      Fm.display_mode = VIEW_BY_LIST ;
      Fm.sortby = SORT_BY_TIME ;
      break ;
  }

  for (i=0; i<Fm.num_win; i++) 
  {
    curr = Fm.file[i]->object ;
    last = Fm.file[i]->object + Fm.file[i]->num_objects ;
    for (; curr < last; curr++)
    {
      if ( opt == VIEW_ICON_BY_NAME || opt == VIEW_ICON_BY_TYPE )
        /* Can't tell if we've file-typed list icons */
        (*curr)->type = FT_UNCHECKED;
      else
      {
        if ((*curr)->type > FT_APP)
          (*curr)->color = FM_APP_COLOR;
        else
          (*curr)->color = Fm.folder_color+(*curr)->type;
      }
    }
  }

  for (i=0; i<Fm.num_win; i++)
  if (Fm.frame[i]) 
  {
    fm_file_scroll_height(i);
    fm_display_folder((BYTE) FM_BUILD_FOLDER, i);
  }

/* XXX - need to stop view preset panel items from resetting the
 *       custom view popup.  For now, set them if frame is showing.
 */
  if ( cvo && cvo->frame && (int)xv_get(cvo->frame, XV_SHOW) )
  {
    set_view_values() ;		/* set view panel items */
    set_list_item() ;		/* grayout/activate view panel items */
  }

  fm_busy_cursor(FALSE, FM_WIN);
  write_resources();
}


/*ARGSUSED*/
int
delete(m, mi)          /* Move to Waste or Delete selected object */
Menu m;
Menu_item mi;
{
  MENU_PRESSED(m, mi) ;		/* for usability testing */

  if ( Fm.confirm_delete )
    fm_cut_to_wastebasket(NULL, NULL) ;
  else
    fm_delete_object(m, NULL) ;	/* requires menu passed */
}


/*ARGSUSED*/
int
fm_delete_object(m, mi)          /* Delete selected object */
Menu m;
Menu_item mi;
{
  int wno ;

  MENU_PRESSED(m, mi) ;		/* for usability testing */

  wno = xv_get(m ,MENU_CLIENT_DATA);
  fm_delete_by_pane(wno);
}


int
fm_delete_by_pane(wno)
int wno ;
{
  Boolean drawtree = FALSE;
  register File_Pane_Object **f_p, **l_p;  /* Files array pointers */
  WCHAR *av[256];
  WCHAR *fv[256];
  register int argc;
  int fcnt = 0;      /* Count of folders deleted. */
  int  j;

  fm_busy_cursor(TRUE, wno);

  set_timer(0);			/* turn timer repaint check off */
  argc = 0;
  av[argc++] = (WCHAR *) "/bin/rm";
  av[argc++] = (WCHAR *) "-rf";       /* Recursive, silent */

  for (f_p = Fm.file[wno]->object, 
       l_p = Fm.file[wno]->object + Fm.file[wno]->num_objects; f_p != l_p; f_p++)
    if ((*f_p)->selected) 
    {
      av[argc++] = (*f_p)->name;
      (*f_p)->mtime = 1;

/*  If any of the files we are deleting are folders, then set drawtree to
 *  true, and save the folder name. If we are displaying a tree view, and
 *  drawtree is true, then we need to update the tree node structure before
 *  redisplaying the path/tree pane.
 */
      if ((*f_p)->type == FT_DIR)
        {
          drawtree = TRUE;
          fv[fcnt++] = (*f_p)->name;
        } 
    }

  if (argc>2) 
  {
    av[argc] = NULL;
    Fm.tree.current->status &= ~TEXPLORE;
    if (fm_run_argv((char **) av, TRUE)) FM_SHOWERR() ;
    else 
    {
      fm_display_folder((BYTE) FM_BUILD_FOLDER, wno);

/*  If we've deleted a folder and we are displaying a tree view, then the
 *  tree node structure needs to be updated, before redisplaying the path/
 *  tree pane. It's done here, rather then where drawtree is set, just in
 *  case the delete failed.
 */
      if (drawtree && Fm.treeview) 
      {
          for (j = 0; j < fcnt; j++)
            remove_tree_entry(Fm.tree.current, fv[j]);
          fm_drawtree(TRUE);
      }
    }
  }

  set_timer(Fm.interval);	/* turn timer repaint check back on */

  /* change to empty wastebasket icon */
  if (wno == WASTE && Fm.file[WASTE]->num_objects == 0)
    set_waste_icon();

  fm_busy_cursor(FALSE, wno);
}
 

int
fm_delete_selected()            /* Really delete all selected files. */
{
  int i ;

  for (i = 0; i < Fm.num_win; i++)
    if (i != WASTE)
      fm_delete_by_pane(i) ;
}


/*ARGSUSED*/
int
up(m, mi)
Menu m;
Menu_item mi;
{
  char *ptr ;
  int wno = (int)xv_get(m, MENU_CLIENT_DATA);

  if (Fm.follow_links) CHDIR("..") ;
  else
    {
      if ((ptr = strrchr((char *) Fm.file[wno]->path, '/')) !=
                         (char *) Fm.file[wno]->path)
        *ptr = '\0' ;
      else if (strlen((char *) Fm.file[wno]->path) > 1) *(ptr+1) = '\0' ;
    }
  FM_GETCWD((char *) Fm.file[wno]->path, MAXPATH);
  fm_display_folder((BYTE) FM_NEW_FOLDER, wno);
  if ( wno == FM_WIN )
  {
    Fm.tree.current = Fm.tree.current->parent;
    fm_drawtree(TRUE);
  }
}


static int
create_shell()        /* Create a tty window */
{
  if (fm_run_str(Fm.shellname, FALSE)) FM_SHOWERR() ;
}


/*
 *  Execute a custom user command
 */
/*ARGSUSED*/
static int
fm_exec_your_cmd(m, mi)
Menu m ;
Menu_item mi ;
{
  char default_msg[MAXPATH], *label, *prompt, *ptext1 ;
  Panel panel ;
  Panel_item run_pi ;
  int row = 1 ;

  Cmd_exec_mi = mi ;
  STRCPY(default_msg, LGET("Enter any command arguments here:")) ;

  label  = (char *) xv_get(mi, MENU_STRING) ;
  prompt = (char *) xv_get(mi, XV_KEY_DATA, PROMPT_KEY) ;
  ptext1 = (char *) xv_get(mi, XV_KEY_DATA, PTEXT1_KEY) ;

  if ( !prompt || isempty((WCHAR *) prompt) || EQUAL(prompt,"0") )
  {
    fm_exec_cmd_run((Panel_item) NULL, (Event *) NULL) ;
    return ;
  }

  if ( !ptext1 || isempty((WCHAR *) ptext1) )
    ptext1 = default_msg ;

  if (Cmd_run_frame)
  {
    XV_SET(Cmd_run_frame, FRAME_LABEL, label, 0) ;
    XV_SET(Cmd_run_message, PANEL_LABEL_STRING, ptext1, 0) ;

    if ((int) xv_get(Cmd_run_frame, XV_SHOW) == FALSE)
    {
      ds_position_popup(Fm.frame[0], Cmd_run_frame, DS_POPUP_RIGHT) ;
      XV_SET(Cmd_run_frame, XV_SHOW, TRUE, 0) ;
    }
    return ;
  }

  Cmd_run_frame = (Frame)xv_create(Fm.frame[0], FRAME_CMD,
	FRAME_CMD_PUSHPIN_IN, TRUE,
	XV_LABEL,             label,
	FRAME_SHOW_FOOTER,    FALSE,
	0) ;

  panel = (Panel)xv_get(Cmd_run_frame, FRAME_CMD_PANEL, 0) ;
  if ( !panel )
  {
    xv_destroy_safe(Cmd_run_frame) ;
    fm_msg(TRUE, Fm.msg[MEWIN]) ;
    return ;
  }
  XV_SET(panel, WIN_CMS, Fm.cmd_cms, NULL );

  Cmd_run_message = xv_create(panel, PANEL_MESSAGE,
	PANEL_LABEL_STRING,         ptext1,
	PANEL_LABEL_BOLD,           TRUE,
	PANEL_ITEM_Y,               xv_row(panel, row),
	XV_HELP_DATA,  "filemgr:Create_Command_Prompt_Question",
	0) ;

  Cmd_run_args = xv_create(panel, PANEL_TEXT,
	PANEL_VALUE_DISPLAY_LENGTH, 30,
	PANEL_VALUE_STORED_LENGTH,  255,
	PANEL_ITEM_Y,               xv_row(panel, row++),
	XV_HELP_DATA,  "filemgr:Create_Command_Prompt_Question",
	0) ;

/* 
 * XXX need to add a cancel button 
 */
  run_pi = (Panel_item)xv_create(panel, PANEL_BUTTON,
	PANEL_LABEL_STRING, LGET("Run"),
	PANEL_ITEM_Y,       xv_row(panel, row),
	PANEL_NOTIFY_PROC,  fm_exec_cmd_run,
	XV_HELP_DATA,       "filemgr:Create_Command_Prompt_Run",
	0) ;

  window_fit(panel) ;
  window_fit(Cmd_run_frame) ;

  ds_resize_text_item(panel, Cmd_run_args) ;
  ds_center_items(panel, row, run_pi, NULL);
  ds_position_popup(Fm.frame[0], Cmd_run_frame, DS_POPUP_RIGHT) ;

  XV_SET(Cmd_run_frame, XV_SHOW, TRUE, 0) ;
}


/*ARGSUSED*/
static void
fm_exec_cmd_run(item, event)
Panel_item item ;
Event *event ;
{
/*  User wants to execute a custom command. Two shell variables have to be
 *  setup first:
 *
 *  1) $ARG will be set to whatever the user typed in.
 *  2) $FILE will be set to whatever is currently selected.
 *
 *  If there are no current selections, and the command has a $FILE, then
 *  bitch to the user. We could wind up having the command reading our stdin,
 *  which wouldn't do!
 */
  char *args=NULL, *alias=NULL, *cmdline=NULL, *output=NULL ;
  char cmd[4096], buf[4096] ;
  register char *s_p=NULL ;
  Boolean need_file ;		/* does command need selected files? */

  cmdline = (char *) xv_get(Cmd_exec_mi, XV_KEY_DATA, CMDLINE_KEY) ;
  if ( !cmdline ) {
    fm_msg(TRUE, EGET("Unable to find the UNIX command to run")) ;
    return ;
  }

  need_file = FALSE ;
  for (s_p = cmdline; *s_p; s_p++)
    if (*s_p == '$' && strncmp(s_p+1, "FILE", 4) == 0)
	need_file = TRUE ;

  buf[0] = NULL ;
  if (need_file && !get_selections(ALL_WINDOWS, buf, FALSE)) 
  {
    /* let the user know "You must select something first" */
    fm_msg(TRUE, EGET(Fm.msg[MESELFIRST])) ;
    return ;
  }

  output  = (char *) xv_get(Cmd_exec_mi, XV_KEY_DATA, OUTPUT_KEY) ;

  if ( Cmd_run_args )
    args = (char *)xv_get(Cmd_run_args, PANEL_VALUE) ;

  if (output != NULL && atoi(output) == 1)
    SPRINTF(cmd,
        "ARG='%s';FILE='%s';export ARG FILE;cmdtool -Wl \"Press return to quit.\" sh -c \"%s;read ans\"",
                  args ? args : "", buf, cmdline) ;
  else 
    SPRINTF(cmd, "ARG='%s';FILE='%s';export ARG FILE;%s", 
                  args ? args : "", buf, cmdline) ;

  /* show human readable command alias on footer if possible */
  alias = (char *)xv_get(Cmd_exec_mi, XV_KEY_DATA, ALIAS_KEY) ;
  SPRINTF(buf, "Running %s", alias ? alias : cmd) ;
  fm_msg(FALSE, buf) ;

  if (fm_run_str(cmd, FALSE)) FM_SHOWERR() ;
  (void)xv_destroy_safe(Cmd_run_frame) ;
  Cmd_run_frame = NULL ;
  Cmd_run_args = NULL ;
}


static int
cmd_popup_modified()  /* Return TRUE, if command popup has been modified. */
{
  int ltotal, mtotal ;

  if (Cmd_new_cmd == TRUE) return(TRUE) ;
  ltotal = (int) xv_get(Cmditems[(int) CMD_LIST], PANEL_LIST_NROWS) ;
  mtotal = (int) xv_get(Custom_cmd_menu, MENU_NITEMS) - 4 ;
  if (ltotal != mtotal) return(TRUE) ;
  return(FALSE) ;
}


#define  CCMD_APPLY    100     /* Apply changes and dismiss popup. */
#define  CCMD_DISCARD  101     /* Discard changes and dismiss popup. */
#define  CCMD_CANCEL   102     /* Cancel operation (leave pinned). */


static int
give_cmd_popup_warning()
{
  int result ;

  result = notice_prompt(Fm.frame[0], NULL,
    NOTICE_MESSAGE_STRINGS,
      MGET("You have unapplied changes to your custom commands worksheet"),
    0,
    NOTICE_BUTTON, MGET("Apply and dismiss"),           CCMD_APPLY,
    NOTICE_BUTTON, MGET("Discard changes and dismiss"), CCMD_DISCARD,
    NOTICE_BUTTON, MGET("Cancel"),                      CCMD_CANCEL,
    0) ;
  return(result) ;
}


static void
done()        /* User can unpinned the Create Command popup. */
{
  int i, row ;

  if (cmd_popup_modified())
    switch (give_cmd_popup_warning())
      {
        case CCMD_APPLY   : fm_cmd_apply((Panel_item) NULL, (Event *) NULL) ;
                            break ;
        case CCMD_DISCARD : fm_cmd_reset((Panel_item) NULL, (Event *) NULL) ;
                            break ;
        case CCMD_CANCEL  : XV_SET(Cmd_frame, FRAME_CMD_PUSHPIN_IN, TRUE, 0) ;
                            return ;
      }

  Cmd_new_cmd     = FALSE ;
  Cmd_menuitem_no = -1 ;
  XV_SET(Cmditems[(int) CMD_MLABEL],  PANEL_VALUE, "", 0) ;
  XV_SET(Cmditems[(int) CMD_CMDLINE], PANEL_VALUE, "", 0) ;
  XV_SET(Cmditems[(int) CMD_PROMPT],  PANEL_VALUE, 0,  0) ;
  XV_SET(Cmditems[(int) CMD_PTEXT1],  PANEL_VALUE, "", 0) ;
  XV_SET(Cmditems[(int) CMD_PTEXT2],  PANEL_VALUE, "", 0) ;
  XV_SET(Cmditems[(int) CMD_OUTPUT],  PANEL_VALUE, 0,  0) ;

  for (i = (int) CMD_MLABEL; i <= (int) CMD_RESET; i++)
    XV_SET(Cmditems[i], PANEL_INACTIVE, TRUE, 0) ;

  XV_SET(Cmd_frame, XV_SHOW, FALSE, 0) ;

  if ((row = fm_get_list_row(Cmditems[(int) CMD_LIST])) == -1) return ;
  XV_SET(Cmditems[(int) CMD_LIST], PANEL_LIST_SELECT, row, FALSE, 0) ;
}


static void
update_custom_cmd_menu()
{
  Frame frame ;			/* pinup frame */
  Boolean pinned = FALSE ;	/* pinup frame pinned? */
  Menu_item mi ;		/* new menu item to add */
  char fname[MAXPATHLEN], *ptr ;
  int i ;

  /* 
   *  When modifying a pinup menu, you need to make sure the
   *  the pin is pulled, modify the menu, then pin it up
   *  again to get the new menu item to show.
   */

  frame = (Frame) xv_get(Custom_cmd_menu, MENU_PIN_WINDOW) ;

  if (frame)
    pinned = (Boolean)xv_get(frame, FRAME_CMD_PUSHPIN_IN) ;

  if (pinned)
    XV_SET(frame, FRAME_CMD_PUSHPIN_IN, FALSE, 0) ;

/*  All the items in the custom command menu (apart from the bottom
 *  three, and the first one (which is really the pushpin and null title))
 *  are destroyed, and the menu is built up again from the saved file.
 */

  for (i = (int) xv_get(Custom_cmd_menu, MENU_NITEMS) - 3; i > 1; i--)
    {
      mi = xv_get(Custom_cmd_menu, MENU_NTH_ITEM, i) ;
      if ((ptr = (char *) xv_get(mi, XV_KEY_DATA, ALIAS_KEY))   != NULL)
        free(ptr) ;
      if ((ptr = (char *) xv_get(mi, XV_KEY_DATA, CMDLINE_KEY)) != NULL)
        free(ptr) ;
      if ((ptr = (char *) xv_get(mi, XV_KEY_DATA, PTEXT1_KEY)) != NULL)
        free(ptr) ;
      if ((ptr = (char *) xv_get(mi, XV_KEY_DATA, PTEXT2_KEY)) != NULL)
        free(ptr) ;
      if ((ptr = (char *) xv_get(mi, XV_KEY_DATA, OUTPUT_KEY))  != NULL)
        free(ptr) ;
      XV_SET(Custom_cmd_menu, MENU_REMOVE, i, 0) ;
      xv_destroy_safe(mi) ;
    }

  SPRINTF(fname, "%s/%s", Fm.home, CMD_FILE) ;
  fm_process_cmdfile(fname) ;

/*  Now that the custom command menu is complete, we need to rebuild the
 *  panel list, so that each item's client data points to the correct menu
 *  entry, first destroying all existing items.
 */

  for (i = (int) xv_get(Cmditems[(int) CMD_LIST], PANEL_LIST_NROWS);
       i >= 0; i--)
    XV_SET(Cmditems[(int) CMD_LIST], PANEL_LIST_DELETE, i, 0) ;

  build_cmd_panel_list(Cmditems[(int) CMD_LIST]) ;

  if (pinned)
    XV_SET(frame, FRAME_CMD_PUSHPIN_IN, TRUE, 0) ;

/* Give feedback that the custom command menu has been updated. */

  fm_msg(FALSE, LGET("Custom command menu updated")) ;

  /* make edit command frame go away if unpinned */
  if (!xv_get(Cmd_frame, FRAME_CMD_PUSHPIN_IN)) done() ;
}


static void
build_cmd_panel_list(list)
Panel_item list ;
{
  Menu_item mitem ;
  char *label ;
  int i, j, total ;

  total = (int) xv_get(Custom_cmd_menu, MENU_NITEMS) ;  /* # of user cmds. */
  j = 0 ;
  for (i = 0; i < total; i++)
    {
      mitem = (Menu_item) xv_get(Custom_cmd_menu, MENU_NTH_ITEM, i) ;
      if (mitem != NULL)
        {
	  /* get label (either alias or UNIX command) */
          label = (char *) xv_get(mitem, XV_KEY_DATA, ALIAS_KEY) ;
          if ( !label )
           label = (char *) xv_get(mitem, XV_KEY_DATA, CMDLINE_KEY) ;

	  if ( label )
            {
              XV_SET(list,
                     PANEL_LIST_INSERT,        j,
                     PANEL_LIST_STRING,        j, label,
                     PANEL_LIST_CLIENT_DATA,   j, i,
                     0) ;
              j++ ;
            }
        }
    }
}


static int
enter_cmd()         		/* Allow user to add new command to menu */
{
  Frame frame ;			/* Pinup frame */
  Boolean pinned = FALSE ;	/* Pinup frame pinned? */
  Panel panel ;
  int x ;

  /* 
   *  If the custom cmd menu is pinned up, then position the enter cmd
   *  popup relative to that, otherwise position to the main frame.
   */

  frame = (Frame)xv_get(Custom_cmd_menu, MENU_PIN_WINDOW) ;

  if (frame)
    pinned = (Boolean)xv_get(frame, FRAME_CMD_PUSHPIN_IN) ;

  if (!pinned)
    frame = Fm.frame[0] ;

  if (Cmd_frame) {
    ds_position_popup(frame, Cmd_frame, DS_POPUP_RIGHT) ;
    XV_SET(Cmd_frame, XV_SHOW, TRUE, 0);
    return;
  }

  Cmd_frame = xv_create(Fm.frame[0],              FRAME_CMD,
		FRAME_CMD_PUSHPIN_IN,     TRUE,
		XV_LABEL,          LGET("File Manager: Create Command"),
		FRAME_SHOW_FOOTER, FALSE,
		FRAME_DONE_PROC,   done,
		0) ;

  if ((panel = xv_get(Cmd_frame, FRAME_CMD_PANEL, 0)) == NULL)
    {
      xv_destroy_safe(Cmd_frame) ;
      fm_msg(TRUE, Fm.msg[MEWIN]) ;
      return ;
    }

  XV_SET(panel, XV_HELP_DATA, "filemgr:Create_Command_Panel", 0) ;

  Cmditems[(int) CMD_LIST] = xv_create(panel, PANEL_LIST,
		PANEL_LABEL_STRING, LGET("Custom Commands:"),
		PANEL_LABEL_BOLD,   TRUE,
		PANEL_LIST_DISPLAY_ROWS, 4,
		PANEL_LIST_WIDTH,  xv_cols(panel, 35),
		PANEL_READ_ONLY,         TRUE,
		PANEL_CHOOSE_ONE,        TRUE,
		PANEL_CHOOSE_NONE,       TRUE,
		PANEL_NOTIFY_PROC, fm_cmd_list_notify,
		PANEL_ITEM_Y,      xv_row(panel, 0),
		XV_HELP_DATA, "filemgr:Create_Command_Custom_Commands",
		0) ;

  build_cmd_panel_list(Cmditems[(int) CMD_LIST]) ;

  /* find x position of the left edge of the scrolling list */

  x = (int)xv_get(Cmditems[(int) CMD_LIST], PANEL_VALUE_X) +
      (int)xv_get(panel, PANEL_ITEM_X_GAP) ;

  XV_CREATE(panel, PANEL_BUTTON,
		PANEL_LABEL_STRING, LGET("New Command"),
		XV_X,       	    x,
		PANEL_ITEM_Y,       xv_row(panel, 3),
		PANEL_NOTIFY_PROC,  fm_cmd_new,
		XV_HELP_DATA,       "filemgr:Create_Command_New_Command",
		0) ;

  Cmd_el_paste_menu = xv_create(XV_NULL, MENU,
		MENU_NOTIFY_PROC, fm_cmd_el_menu_proc,
		MENU_ITEM,
		  MENU_VALUE,   M_EL_PASTE_BEFORE,
		  MENU_STRING,  LGET("Before"),
		  XV_HELP_DATA, "filemgr:Create_Command_Edit_Paste",
		  0,
		MENU_ITEM,
		  MENU_VALUE,   M_EL_PASTE_AFTER,
		  MENU_STRING,  LGET("After"),
		  XV_HELP_DATA, "filemgr:Create_Command_Edit_Paste",
		  0,
		MENU_ITEM,
		  MENU_VALUE,   M_EL_PASTE_TOP,
		  MENU_STRING,  LGET("Top"),
		  XV_HELP_DATA, "filemgr:Create_Command_Edit_Paste",
		  0,
		MENU_ITEM,
		  MENU_VALUE,   M_EL_PASTE_BOTTOM,
		  MENU_STRING,  LGET("Bottom"),
		  XV_HELP_DATA, "filemgr:Create_Command_Edit_Paste",
		  0,
		0) ;

  Cmd_el_menu = xv_create(XV_NULL, MENU,
		MENU_NOTIFY_PROC,   fm_cmd_el_menu_proc,
		MENU_ITEM,
		  MENU_VALUE,   M_EL_CUT,
		  MENU_STRING,  LGET("Cut"),
		  XV_HELP_DATA, "filemgr:Create_Command_Edit_Cut",
		  0,
		MENU_ITEM,
		  MENU_VALUE,   M_EL_COPY,
		  MENU_STRING,  LGET("Copy"),
		  XV_HELP_DATA, "filemgr:Create_Command_Edit_Copy",
		  0,
		MENU_ITEM,
		  MENU_VALUE,     M_EL_PASTE,
		  MENU_STRING,    LGET("Paste"),
		  MENU_PULLRIGHT, Cmd_el_paste_menu,
		  XV_HELP_DATA,   "filemgr:Create_Command_Edit_Paste",
		  0,
		MENU_ITEM,
		  MENU_VALUE,   M_EL_DELETE,
		  MENU_STRING,  LGET("Delete"),
		  XV_HELP_DATA, "filemgr:Create_Command_Edit_Delete",
		  0,
		0) ;

  XV_CREATE(panel, PANEL_BUTTON,
		PANEL_LABEL_STRING, LGET("Edit Menu"),
		PANEL_ITEM_MENU,    Cmd_el_menu,
		XV_HELP_DATA,       "filemgr:Create_Command_Edit_Menu",
		0) ;

  Cmditems[(int) CMD_MLABEL] = xv_create(panel, PANEL_TEXT,
		PANEL_LABEL_STRING, LGET("Menu Label:"),
		PANEL_VALUE_DISPLAY_LENGTH, 35,
		PANEL_VALUE_STORED_LENGTH,  40,
		PANEL_LABEL_BOLD,           TRUE,
		PANEL_INACTIVE,             TRUE,
		PANEL_ITEM_Y,     xv_row(panel, 4),
		XV_HELP_DATA,     "filemgr:Create_Command_Menu_Label",
		0) ;
  Cmditems[(int) CMD_CMDLINE] = xv_create(panel, PANEL_TEXT, 
		PANEL_LABEL_STRING, LGET("UNIX Command:"),
		PANEL_VALUE_DISPLAY_LENGTH, 35, 
		PANEL_VALUE_STORED_LENGTH,  255,
		PANEL_LABEL_BOLD,           TRUE,
		PANEL_INACTIVE,             TRUE,
		PANEL_ITEM_Y,     xv_row(panel, 5), 
		XV_HELP_DATA,     "filemgr:Create_Command_UNIX_Command", 
		0) ;

  Cmditems[(int) CMD_PROMPT] = xv_create(panel, PANEL_CHOICE,
		PANEL_LABEL_STRING, LGET("Prompt Window"),
		XV_Y,               xv_row(panel, 6),
		PANEL_INACTIVE,     TRUE,
		PANEL_LABEL_BOLD,   TRUE,
		PANEL_CHOICE_STRINGS,
		  LGET("No"),
		  LGET("Yes"),
		  0,
		PANEL_VALUE,        0,
		XV_HELP_DATA,       "filemgr:Create_Command_Prompt_Window",
		0) ;

  Cmditems[(int) CMD_PTEXT1] = xv_create(panel, PANEL_TEXT,
		PANEL_LABEL_STRING,         LGET("Prompt:"),
		PANEL_VALUE_DISPLAY_LENGTH, 35, 
		PANEL_VALUE_STORED_LENGTH,  35,
		PANEL_LABEL_BOLD,           TRUE,
		PANEL_INACTIVE,             TRUE,
		PANEL_ITEM_Y,               xv_row(panel, 7),
		XV_HELP_DATA,         "filemgr:Create_Command_Prompt", 
		0) ;

  Cmditems[(int) CMD_PTEXT2] = xv_create(panel, PANEL_TEXT,
		PANEL_VALUE_DISPLAY_LENGTH, 35,
		PANEL_VALUE_STORED_LENGTH,  35,
		PANEL_INACTIVE,             TRUE,
		PANEL_ITEM_Y,               xv_row(panel, 8),
		XV_HELP_DATA,         "filemgr:Create_Command_Prompt",
		0) ;

  Cmditems[(int) CMD_OUTPUT] = xv_create(panel, PANEL_CHOICE,
		PANEL_LABEL_STRING, LGET("Output Window"),
		XV_Y,               xv_row(panel, 9),
		PANEL_INACTIVE,     TRUE,
		PANEL_LABEL_BOLD,   TRUE,
		PANEL_CHOICE_STRINGS,
		  LGET("No"),
		  LGET("Yes"),
		  0,
		PANEL_VALUE,        0,
		XV_HELP_DATA,       "filemgr:Create_Command_Output_Window",
		0) ;

/* center items around the colon ":" */

  ds_justify_items(panel, FALSE) ;

  Cmditems[(int) CMD_APPLY] = xv_create(panel, PANEL_BUTTON,
		PANEL_LABEL_STRING, LGET("Apply"),
		PANEL_ITEM_Y,       xv_row(panel, 11),
		PANEL_INACTIVE,     TRUE,
		PANEL_NOTIFY_PROC,  fm_cmd_apply,
		XV_HELP_DATA,       "filemgr:apply",
		0) ;

  Cmditems[(int) CMD_RESET] = xv_create(panel, PANEL_BUTTON,
		PANEL_LABEL_STRING, LGET("Reset"),
		PANEL_ITEM_Y,       xv_row(panel, 11),
		PANEL_INACTIVE,     TRUE,
		PANEL_NOTIFY_PROC,  fm_cmd_reset,
		XV_HELP_DATA,       "filemgr:reset",
		0) ;
  window_fit(panel) ;
  ds_center_items(panel, 11, 
                  Cmditems[(int) CMD_APPLY], Cmditems[(int) CMD_RESET], NULL);
  window_fit(Cmd_frame) ;
  ds_position_popup(frame, Cmd_frame, DS_POPUP_RIGHT) ;
  XV_SET(Cmd_frame, XV_SHOW, TRUE, 0) ;
}


Boolean
valid_new_cmd()
{
  char *cmd ;
  extern Boolean find_pattern() ;
 
  cmd = (char *)xv_get(Cmditems[(int) CMD_CMDLINE], PANEL_VALUE) ;

/* make sure UNIX command is not empty */

  if ( cmd == NULL || isempty((WCHAR *)cmd) )
  {
    notice(MGET("You need to enter a UNIX command"), MGET("Ok"), NULL) ;
    return FALSE ;
  }

/* check UNIX command for $FILE */
 
  if ( !find_pattern(cmd, "$FILE") )            /* check for $FILE */
  {
    extern int give_file_warning() ;
    int choice ;

    /* give warning and get user's choice */
    choice = give_file_warning() ;

    if ( choice == 100 ) /* do nothing. */ ;    /* user continued */
    else if ( choice == 101 )
      return FALSE ;                          	/* user cancelled */
    else if ( choice == 102 ) {
      char *newcmd = fm_malloc(strlen(cmd)+6) ;
      sprintf(newcmd, "%s $FILE", cmd) ; 	/* user wants $FILE added */
      XV_SET(Cmditems[(int) CMD_CMDLINE], PANEL_VALUE, newcmd, 0) ;
      FREE(cmd) ;
    }
    else
      ERR_EXIT(EGET("Invalid notice value returned")) ;
  }

  return TRUE ;
}


/*ARGSUSED*/
static void
fm_cmd_apply(item, event)
Panel_item item ;
Event *event ;
{
  Menu_item mitem ;
  int i, no, oval, pval, total ;
  char *cptr, *lptr, *optr, *pptr, *pptr1, *pptr2 ;
  char fname[MAXPATHLEN] ;
  FILE *fp ;

/* 
 *  check to see if a valid new command has been entered before
 *  opening up the command file.
 */

  if ( Cmd_new_cmd == TRUE && !valid_new_cmd() ) 
  {
    /* do this so XView will not dismiss the possibly unpinned popup */
    XV_SET(Cmditems[(int) CMD_APPLY], PANEL_NOTIFY_STATUS, XV_ERROR, 0) ;
    return ;                            /* err msg already given */
  }

  total = (int) xv_get(Cmditems[(int) CMD_LIST], PANEL_LIST_NROWS) ;

  SPRINTF(fname, "%s/%s", Fm.home, CMD_FILE) ;
  if ((fp = fopen(fname, "w")) != NULL)
    {
      FPRINTF(fp, "deskset.filemgr.oldcmds.include:\tFalse\n") ;
      for (i = 0; i < total; i++)
        {
          no = (int) xv_get(Cmditems[(int) CMD_LIST],
                            PANEL_LIST_CLIENT_DATA, i) ;
          mitem = (Menu_item) xv_get(Custom_cmd_menu, MENU_NTH_ITEM, no) ;

          lptr = (char *) xv_get(mitem, XV_KEY_DATA, ALIAS_KEY) ;
          if ( lptr != NULL && !isempty((WCHAR *)lptr) )
            FPRINTF(fp, "deskset.filemgr.cmd%1d.alias:\t%s\n",   i, lptr) ;

          cptr = (char *) xv_get(mitem, XV_KEY_DATA, CMDLINE_KEY) ;
          if ( cptr != NULL && !isempty((WCHAR *)cptr) )
            FPRINTF(fp, "deskset.filemgr.cmd%1d.command:\t%s\n", i, cptr) ;

          pptr = (char *) xv_get(mitem, XV_KEY_DATA, PROMPT_KEY) ;
          if ( pptr != NULL && !isempty((WCHAR *)pptr) )
            FPRINTF(fp, "deskset.filemgr.cmd%1d.prompt:\t%s\n",  i, pptr) ;

          pptr1 = (char *) xv_get(mitem, XV_KEY_DATA, PTEXT1_KEY) ;
          if ( pptr1 != NULL && !isempty((WCHAR *)pptr1) )
            FPRINTF(fp, "deskset.filemgr.cmd%1d.prompt1:\t%s\n",   i, pptr1) ;

          pptr2 = (char *) xv_get(mitem, XV_KEY_DATA, PTEXT2_KEY) ;
          if ( pptr2 != NULL && !isempty((WCHAR *)pptr2) )
            FPRINTF(fp, "deskset.filemgr.cmd%1d.prompt2:\t%s\n",   i, pptr2) ;

          optr = (char *) xv_get(mitem, XV_KEY_DATA, OUTPUT_KEY) ;
          if ( optr != NULL && !isempty((WCHAR *)optr) )
            FPRINTF(fp, "deskset.filemgr.cmd%1d.output:\t%s\n",  i, optr) ;
        }
    }

/*  If there wasn't a selected item in the panel list, it means there's a
 *  new command to append to the end of the file. If the command field
 *  is empty, then ignore this command, but output a message to the user.
 */

  if (Cmd_new_cmd == TRUE)
    {
      cptr  = (char *) xv_get(Cmditems[(int) CMD_CMDLINE], PANEL_VALUE) ;
      lptr  = (char *) xv_get(Cmditems[(int) CMD_MLABEL],  PANEL_VALUE) ;
      oval  = (int)    xv_get(Cmditems[(int) CMD_OUTPUT],  PANEL_VALUE) ;
      pval  = (int)    xv_get(Cmditems[(int) CMD_PROMPT],  PANEL_VALUE) ;
      pptr1 = (char *) xv_get(Cmditems[(int) CMD_PTEXT1],  PANEL_VALUE) ;
      pptr2 = (char *) xv_get(Cmditems[(int) CMD_PTEXT2],  PANEL_VALUE) ;

      if (lptr != NULL && !isempty((WCHAR *)lptr) )
        FPRINTF(fp, "deskset.filemgr.cmd%1d.alias:\t%s\n",   total, lptr) ;
 
      if (cptr != NULL && !isempty((WCHAR *)cptr) )
        FPRINTF(fp, "deskset.filemgr.cmd%1d.command:\t%s\n", total, cptr) ;
 
      FPRINTF(fp, "deskset.filemgr.cmd%1d.prompt:\t%d\n",    total, pval) ;

      if (pptr1 != NULL && !isempty((WCHAR *)pptr1) )
        FPRINTF(fp, "deskset.filemgr.cmd%1d.prompt1:\t%s\n", total, pptr1) ;

      if (pptr2 != NULL && !isempty((WCHAR *)pptr2) )
        FPRINTF(fp, "deskset.filemgr.cmd%1d.prompt2:\t%s\n", total, pptr2) ;
 
      FPRINTF(fp, "deskset.filemgr.cmd%1d.output:\t%d\n",    total, oval) ;
    }
  FCLOSE(fp) ;

  Cmd_new_cmd = FALSE ;
  update_custom_cmd_menu() ;
}


static int
fm_get_list_row(list)    /* Return the row number of the selected list item. */
Panel_item list ;
{
  int i, total ;

  total = (int) xv_get(list, PANEL_LIST_NROWS) ;
  for (i = 0; i < total; i++)
    if ((int) xv_get(list, PANEL_LIST_SELECTED, i)) return(i) ;
 
  return(-1) ;
}


static void
fm_el_paste(row)
int row ;
{
  char *label ;

  if (Cmd_el_label == NULL) return ;
  label = fm_malloc((unsigned) (strlen(Cmd_el_label) + 1)) ;
  STRCPY(label, Cmd_el_label) ;
  XV_SET(Cmditems[(int) CMD_LIST],
         PANEL_LIST_INSERT,      row,
         PANEL_LIST_STRING,      row, label,
         PANEL_LIST_CLIENT_DATA, row, Cmd_el_mno,
         0) ;
}


/*ARGSUSED*/
static void
fm_cmd_el_menu_proc(menu, item)
Menu menu ;
Menu_item item ;
{
  Menu_item mitem ;
  char *label ;
  int row, total, val ;

  val = (int) xv_get(item, MENU_VALUE) ;
  if (Cmd_menuitem_no == -1) return ;       /* No selected list item. */

  mitem = (Menu_item) xv_get(Custom_cmd_menu, MENU_NTH_ITEM, Cmd_menuitem_no) ;
  if (mitem != NULL)
    label = (char *) xv_get(mitem, XV_KEY_DATA, ALIAS_KEY) ;

  if ((row = fm_get_list_row(Cmditems[(int) CMD_LIST])) == -1) return ;
  total = (int) xv_get(Cmditems[(int) CMD_LIST], PANEL_LIST_NROWS) ;
  switch (val)
    {
      case M_EL_PASTE_BEFORE : fm_el_paste(row) ;
                               break ;
      case M_EL_PASTE_AFTER  : fm_el_paste(row+1) ;
                               break ;
      case M_EL_PASTE_TOP    : fm_el_paste(0) ;
                               break ;
      case M_EL_PASTE_BOTTOM : fm_el_paste(total) ;
                               break ;
      case M_EL_CUT          : XV_SET(Cmditems[(int) CMD_LIST],
                                      PANEL_LIST_DELETE, row,
                                      0) ;
      case M_EL_COPY         : Cmd_el_label = label ;
                               Cmd_el_mno = Cmd_menuitem_no ;
                               break ;
      case M_EL_DELETE       : XV_SET(Cmditems[(int) CMD_LIST],
                                      PANEL_LIST_DELETE, row,
                                      0) ;
                               Cmd_el_label = NULL ;
    }
}


/*ARGSUSED*/
static void
fm_cmd_list_notify(item, string, client_data, op, event)
Panel_item item ;
char *string ;
Xv_opaque client_data ;
Panel_list_op op ;
Event *event ;
{
  char *command, *label, *output, *prompt, *ptext1, *ptext2 ;
  Menu_item mitem ;
  int i ;

  if ((int) xv_get(Cmditems[(int) CMD_MLABEL], PANEL_INACTIVE) == TRUE)
    for (i = (int) CMD_MLABEL; i <= (int) CMD_RESET; i++)
      XV_SET(Cmditems[i], PANEL_INACTIVE, FALSE, 0) ;

  if (op == PANEL_LIST_OP_SELECT)
    {
      Cmd_menuitem_no = (int) client_data ;
      mitem = (Menu_item) xv_get(Custom_cmd_menu,
                                 MENU_NTH_ITEM, Cmd_menuitem_no) ;
      command = (char *) xv_get(mitem, XV_KEY_DATA, CMDLINE_KEY) ;
      label   = (char *) xv_get(mitem, XV_KEY_DATA, ALIAS_KEY) ;
      output  = (char *) xv_get(mitem, XV_KEY_DATA, OUTPUT_KEY) ;
      prompt  = (char *) xv_get(mitem, XV_KEY_DATA, PROMPT_KEY) ;
      ptext1  = (char *) xv_get(mitem, XV_KEY_DATA, PTEXT1_KEY) ;
/* 
 * XXX why are we using a 2nd text line?  Review to delete for SVR4.
 */
      ptext2  = (char *) xv_get(mitem, XV_KEY_DATA, PTEXT2_KEY) ;

      if (command != NULL && *command != '\0')
        XV_SET(Cmditems[(int) CMD_CMDLINE], PANEL_VALUE, command, 0) ;
      else
        XV_SET(Cmditems[(int) CMD_CMDLINE], PANEL_VALUE, "", 0) ;

      if (label != NULL && *label != '\0')
        XV_SET(Cmditems[(int) CMD_MLABEL],  PANEL_VALUE, label,   0) ;
      else
        XV_SET(Cmditems[(int) CMD_MLABEL],  PANEL_VALUE, "", 0) ;

      if (ptext1 != NULL && *ptext1 != '\0')
        XV_SET(Cmditems[(int) CMD_PTEXT1],  PANEL_VALUE, ptext1,  0) ;
      else
        XV_SET(Cmditems[(int) CMD_PTEXT1], PANEL_VALUE, "", 0) ; 

      if ( ptext2 && isempty((WCHAR *) ptext2) )
        XV_SET(Cmditems[(int) CMD_PTEXT2],  PANEL_VALUE, ptext2,  0) ;
      else
        XV_SET(Cmditems[(int) CMD_PTEXT2], PANEL_VALUE, "", 0) ;

      if (prompt == NULL)
        XV_SET(Cmditems[(int) CMD_PROMPT],  PANEL_VALUE, 0, 0) ;
      else
        XV_SET(Cmditems[(int) CMD_PROMPT],  PANEL_VALUE, atoi(prompt), 0) ;
      if (output == NULL)
        XV_SET(Cmditems[(int) CMD_OUTPUT],  PANEL_VALUE, 0, 0) ;
      else
        XV_SET(Cmditems[(int) CMD_OUTPUT],  PANEL_VALUE, atoi(output), 0) ;
    }
}


/*ARGSUSED*/
static void
fm_cmd_new(item, event)
Panel_item item ;
Event *event ;
{
  int i, row ;

  Cmd_new_cmd     = TRUE ;
  Cmd_menuitem_no = -1 ;
  XV_SET(Cmditems[(int) CMD_MLABEL],  PANEL_VALUE, "", 0) ;
  XV_SET(Cmditems[(int) CMD_CMDLINE], PANEL_VALUE, "", 0) ;
  XV_SET(Cmditems[(int) CMD_PROMPT],  PANEL_VALUE, 0,  0) ;
  XV_SET(Cmditems[(int) CMD_PTEXT1],  PANEL_VALUE, "", 0) ;
  XV_SET(Cmditems[(int) CMD_PTEXT2],  PANEL_VALUE, "", 0) ;
  XV_SET(Cmditems[(int) CMD_OUTPUT],  PANEL_VALUE, 0,  0) ;

  if ((int) xv_get(Cmditems[(int) CMD_MLABEL], PANEL_INACTIVE) == TRUE)
    for (i = (int) CMD_MLABEL; i <= (int) CMD_RESET; i++)
      XV_SET(Cmditems[i], PANEL_INACTIVE, FALSE, 0) ;

  if ((row = fm_get_list_row(Cmditems[(int) CMD_LIST])) == -1) return ;
  XV_SET(Cmditems[(int) CMD_LIST], PANEL_LIST_SELECT, row, FALSE, 0) ;
}


/*ARGSUSED*/
static void
fm_cmd_reset(item, event)
Panel_item item ;
Event *event ;
{
  char *command, *label, *ptext1, *ptext2, *reply ;
  int i ;
  int output = 0 ;
  int prompt = 0 ;
  Menu_item mitem ;

  if (Cmd_menuitem_no != -1)
    {
      mitem = (Menu_item) xv_get(Custom_cmd_menu,
                                 MENU_NTH_ITEM, Cmd_menuitem_no) ;
      command = (char *) xv_get(mitem, XV_KEY_DATA, CMDLINE_KEY) ;
      label   = (char *) xv_get(mitem, XV_KEY_DATA, ALIAS_KEY) ;
      if ((reply = (char *) xv_get(mitem, XV_KEY_DATA, OUTPUT_KEY)) != NULL)
         output = atoi(reply) ;
      if ((reply = (char *) xv_get(mitem, XV_KEY_DATA, PROMPT_KEY)) != NULL)
         prompt = atoi(reply) ;
      ptext1  = (char *) xv_get(mitem, XV_KEY_DATA, PTEXT1_KEY) ;
      ptext2  = (char *) xv_get(mitem, XV_KEY_DATA, PTEXT2_KEY) ;
      XV_SET(Cmditems[(int) CMD_CMDLINE], PANEL_VALUE, command, 0) ;
      XV_SET(Cmditems[(int) CMD_MLABEL],  PANEL_VALUE, label,   0) ;
      XV_SET(Cmditems[(int) CMD_OUTPUT],  PANEL_VALUE, output,  0) ;
      XV_SET(Cmditems[(int) CMD_PROMPT],  PANEL_VALUE, prompt,  0) ;
      XV_SET(Cmditems[(int) CMD_PTEXT1],  PANEL_VALUE, ptext1,  0) ;
      XV_SET(Cmditems[(int) CMD_PTEXT2],  PANEL_VALUE, ptext2,  0) ;
    }
  else if (Cmd_new_cmd == TRUE)
    {
      XV_SET(Cmditems[(int) CMD_MLABEL],  PANEL_VALUE, "", 0) ;
      XV_SET(Cmditems[(int) CMD_CMDLINE], PANEL_VALUE, "", 0) ;
      XV_SET(Cmditems[(int) CMD_PROMPT],  PANEL_VALUE, 0,  0) ;
      XV_SET(Cmditems[(int) CMD_PTEXT1],  PANEL_VALUE, "", 0) ;
      XV_SET(Cmditems[(int) CMD_PTEXT2],  PANEL_VALUE, "", 0) ;
      XV_SET(Cmditems[(int) CMD_OUTPUT],  PANEL_VALUE, 0,  0) ;
    }
  else
    {
      for (i = (int) CMD_MLABEL; i <= (int) CMD_RESET; i++)
        XV_SET(Cmditems[i], PANEL_INACTIVE, FALSE, 0) ;
    }
}


/* Read and process a line from the user's ~/.fmcmd file. */

static char *
fm_get_single_cmd(buf, cmdtype, cmdno)
char *buf ;
int *cmdtype, *cmdno ;
{
  int len ;
  char *cmdptr, *iptr, *ptr, *rptr ;

  *cmdno = -1 ;
  if ((len = strlen(buf)) == NULL) return((char *) NULL) ;
  if (EQUALN(buf, "deskset.filemgr.cmd"))
    {
      rptr = iptr = strchr(buf, ':') + 1 ;
      while (*iptr == ' ' || *iptr == '\t') iptr++ ;
      if ((len = strlen(iptr)) == NULL) return((char *) NULL) ;
      if (iptr[--len] == '\n') iptr[len] = '\0' ;
      ptr = fm_malloc((unsigned) (len + 1)) ;
      STRCPY(ptr, iptr) ;
      *rptr = '\0' ;       /* Strip off the resource "value". */
      iptr = (char *) strrchr(buf, '.') ;
      cmdptr = iptr + 1 ;
      *iptr = '\0' ;
      iptr = (char *) strrchr(buf, '.') ;
      if (EQUALN(iptr, ".cmd")) *cmdno = atoi(iptr + 4) ;
      if (*cmdno < 0) return((char *) NULL) ;
           if (EQUALN(cmdptr, "alias"))   *cmdtype = ALIAS_KEY ;
      else if (EQUALN(cmdptr, "command")) *cmdtype = CMDLINE_KEY ;
      else if (EQUALN(cmdptr, "prompt2")) *cmdtype = PTEXT2_KEY ;
      else if (EQUALN(cmdptr, "prompt1")) *cmdtype = PTEXT1_KEY ;
      else if (EQUALN(cmdptr, "prompt"))  *cmdtype = PROMPT_KEY ;
      else if (EQUALN(cmdptr, "output"))  *cmdtype = OUTPUT_KEY ;
      else                               *cmdtype = 0 ;
      return(ptr) ;
    }
  else if (EQUALN(buf, "deskset.filemgr.oldcmds.include"))
    {
      iptr = strchr(buf, ':') + 1 ;
      while (*iptr == ' ' || *iptr == '\t') iptr++ ;
      cmdptr = iptr ;
      while (*iptr != '\0')
        {
          if (isupper(*iptr)) *iptr = tolower(*iptr) ;
          iptr++ ;
        }
           if (EQUALN(cmdptr, "true"))  add_old = TRUE ;
      else if (EQUALN(cmdptr, "false")) add_old = FALSE ;
      return((char *) NULL) ;
    }
  else return((char *) NULL) ;
}


/* Read in lines from the user's ~/.fmcmd file and setup custom menu. */

static void
fm_process_cmdfile(fname)
char *fname ;
{
  FILE *fp ;
  Menu_item mi = NULL ;
  int cmdno = -1 ;          /* Current command number being processed. */
  int cmdtype, insert_pt, n ;
  char buf[CMDBUFSIZE], *str ;

  if ((fp = fopen(fname, "r")) != NULL)
    {
      while (fgets(buf, CMDBUFSIZE, fp) != NULL)
        {
          if ((str = fm_get_single_cmd(buf, &cmdtype, &n)) == NULL) continue ;
          if (n > cmdno)
            {
              if (mi != NULL)
                {
                  if ((char *) xv_get(mi, XV_KEY_DATA, ALIAS_KEY) == NULL)
                    XV_SET(mi, XV_KEY_DATA, ALIAS_KEY,
                          (char *) xv_get(mi, XV_KEY_DATA, CMDLINE_KEY), 0) ;

                  insert_pt = (int) xv_get(Custom_cmd_menu, MENU_NITEMS) - 3 ;
                  XV_SET(Custom_cmd_menu, MENU_INSERT, insert_pt, mi, 0) ;
                }
              mi = xv_create(XV_NULL,                  MENUITEM,
                             MENU_NOTIFY_PROC,         fm_exec_your_cmd,
                             XV_KEY_DATA, ALIAS_KEY,   (char *) NULL,
                             XV_KEY_DATA, CMDLINE_KEY, (char *) NULL,
                             XV_KEY_DATA, PROMPT_KEY,  (char *) NULL,
                             XV_KEY_DATA, PTEXT1_KEY,  (char *) NULL,
                             XV_KEY_DATA, PTEXT2_KEY,  (char *) NULL,
                             XV_KEY_DATA, OUTPUT_KEY,  (char *) NULL,
                             0) ;
              cmdno = n ;
            }

          switch (cmdtype)
            {
              case ALIAS_KEY   : XV_SET(mi, MENU_STRING, str, 0) ;
              case CMDLINE_KEY :
              case PROMPT_KEY  :
              case PTEXT1_KEY  :
              case PTEXT2_KEY  :
              case OUTPUT_KEY  : XV_SET(mi, XV_KEY_DATA, cmdtype, str, 0) ;
            }
/*
 * Check to see if the Alias string has been set.  If not then use the
 * Cmdline string.  Assume the output key marks the end of a command.
 */
	  if ( cmdtype == OUTPUT_KEY )
	  {
	    char *label = (char *)xv_get(mi, MENU_STRING, str) ;

	    if ( !label )
	      label = (char *)xv_get(mi, XV_KEY_DATA, CMDLINE_KEY) ;
	    if ( !label )
	    {
		FPRINTF(stderr, 
		EGET("Invalid command read from $HOME/.fmcmd\n")) ;
	/* 
	 * XXX Destroy the faulty command -- need to add free for keys. 
	 */
		(void)xv_destroy_safe(mi) ;
		mi = NULL ;
            }
	    else
	     XV_SET(mi, MENU_STRING, label, 0) ;
	  }
        }
      FCLOSE(fp) ;
    }

  if (mi != NULL)
    {
      int total ;

      insert_pt = (int) xv_get(Custom_cmd_menu, MENU_NITEMS) - 3 ;
      XV_SET(Custom_cmd_menu, MENU_INSERT, insert_pt, mi, 0) ;
/* 
 * Set the default to "Create Command..." -- assume at total-1 spot 
 */
      total = (int) xv_get(Custom_cmd_menu, MENU_NITEMS) ;
      mi = (Menu_item) xv_get(Custom_cmd_menu, MENU_NTH_ITEM, total-1) ;
      XV_SET(Custom_cmd_menu, MENU_DEFAULT_ITEM, mi, 0) ;
    }
}


static void
fm_include_old(fname)    /* Incorporate lines from users ~/.fvcmd file. */
char *fname ;
{
  FILE *fp ;
  Menu_item mi = NULL ;
  char buf[CMDBUFSIZE], *str ;
  int insert_pt, l ;

  if ((fp = fopen(fname, "r")) != NULL)
    {
      while (fgets(buf, CMDBUFSIZE, fp) != NULL)
        {
          str = fm_malloc((unsigned) (l = strlen(buf))) ;
          if (buf[--l] == '\n') buf[l] = 0 ;     /* Remove possible newline */
          STRCPY(str, buf) ;
          mi = xv_create(XV_NULL,                  MENUITEM,
                         MENU_NOTIFY_PROC,         fm_exec_your_cmd,
                         MENU_STRING,              str,
                         XV_KEY_DATA, ALIAS_KEY,   str,
                         XV_KEY_DATA, CMDLINE_KEY, str,
                         XV_KEY_DATA, PROMPT_KEY,  (char *) NULL,
                         XV_KEY_DATA, PTEXT1_KEY,  (char *) NULL,
                         XV_KEY_DATA, PTEXT2_KEY,  (char *) NULL,
                         XV_KEY_DATA, OUTPUT_KEY,  (char *) NULL,
                         0) ;

          insert_pt = (int) xv_get(Custom_cmd_menu, MENU_NITEMS) - 3 ;
          XV_SET(Custom_cmd_menu, MENU_INSERT, insert_pt, mi, 0) ;
        }     
      FCLOSE(fp) ;
    }
}


static void
build_custom_cmd_menu()      /* Initialize user's commands menu */
{
  Menu_item mi ;
  char fname[MAXPATHLEN] ;

  Custom_cmd_menu = xv_create(XV_NULL, MENU,
	MENU_GEN_PIN_WINDOW, Fm.frame[0], LGET("Custom Commands"),
	XV_HELP_DATA, 	"filemgr:File_Custom_Commands",
	0) ;

  /* blank item */
  mi = menu_create_item(MENU_STRING,   "",
	MENU_FEEDBACK, FALSE,
	MENU_INACTIVE, TRUE,
	0) ;
  XV_SET(Custom_cmd_menu, MENU_APPEND_ITEM, mi, 0) ;

  mi = xv_create(XV_NULL,          MENUITEM,
	MENU_STRING,      LGET("Create Command..."),
	MENU_NOTIFY_PROC, enter_cmd,
	XV_HELP_DATA,     "filemgr:File_Custom_Commands_Create_Commands",
	0) ;
  XV_SET(Custom_cmd_menu, 
	MENU_APPEND_ITEM, mi, 
	MENU_DEFAULT_ITEM, mi,	/* set the default to "Create Command..." */
	0) ;

  mi = xv_create(XV_NULL,          MENUITEM,
	MENU_STRING,      LGET("UNIX Shell..."),
	MENU_NOTIFY_PROC, create_shell,
	XV_HELP_DATA,     "filemgr:File_Custom_Commands_UNIX_Shell",
	0) ;
  XV_SET(Custom_cmd_menu, MENU_APPEND_ITEM, mi, 0) ;

  SPRINTF(fname, "%s/%s", Fm.home, CMD_FILE) ;
  fm_process_cmdfile(fname) ;

  if (add_old == TRUE)
    {
      SPRINTF(fname, "%s/%s", Fm.home, OLD_CMD_FILE) ;
      fm_include_old(fname) ;
    }
}


/*ARGSUSED*/
static void
goto_menu_proc(m, mi)    /* Open folder chosen in menu */
  Menu m;
  Menu_item mi;
{
  char *s = (char *)xv_get(mi, MENU_STRING);
  char *str_p ;
  char expanded[MAXPATH];    	/* Resolve regular expression */
  char resolved_name[MAXPATH];  /* Fixup references to "." and ".." */
  struct stat fstatus;          /* Check for folder */

  MENU_PRESSED(m, mi) ;		/* for usability testing */

/*  If the user has clicked SELECT on the Goto button, and if there's
 *  something on the path text item, try to go there.
 */

  if (isgoto_select == TRUE)
    {
      isgoto_select = FALSE ;
      if ((str_p = (char *) xv_get(Path_item, PANEL_VALUE)) && *str_p)
        {
          goto_object(NULL, NULL) ;
          return ;
        }
    }

  if (strcmp(s, LGET("Home")) == 0)
    ds_expand_pathname("$HOME", expanded);	/* get path of user's home */
  else
    STRCPY(expanded, s) ;			/* goto previous dir */

/* Resolve references to "." and ".." */
 
  if (fm_realpath(expanded, resolved_name) == 0)
    fm_msg(TRUE, sys_errlist[errno]) ;
  else if (stat(resolved_name, &fstatus))
    fm_msg(TRUE, sys_errlist[errno]) ;
  else
    {
      fm_busy_cursor(TRUE, FM_WIN);
      fm_treedeselect();
      (void) fm_openfile(resolved_name, (char *) NULL,
                         ((fstatus.st_mode & S_IFMT) == S_IFDIR), FM_WIN) ;
      fm_busy_cursor(FALSE, FM_WIN);
    }
}


/*ARGSUSED*/
static int
goto_line_proc(item, event)
Panel_item item;
Event *event;
{
  PANEL_PRESSED(item, event) ;		/* for usability studies */
  goto_object(NULL, NULL) ;
}


/*ARGSUSED*/
static int
goto_object(m, mi)        /* Either match or goto */
Menu m ;
Menu_item mi ;
{
  register char *str_p;    /* User's input */
  struct stat fstatus;    /* Check for folder */
  char dir[MAXPATHLEN] ;             /* Current dir +/or goto line. */
  char resolved_name[MAXPATHLEN]  ;  /* Resolve indirection */
  char expanded[MAXPATHLEN] ;        /* Resolve indirection */

  MENU_PRESSED(m, mi) ;		/* for usability testing */

  if ((str_p=(char *) xv_get(Path_item, PANEL_VALUE)) && *str_p)
  {

/* Regular expression?  If so, match and select those files */

    if (fm_regex_in_string(str_p))
      fm_match_files(ALL_WINDOWS, str_p, FALSE);
    else
    {

/*  If the contents of the goto line starts with a slash, dollar or tilde
 *  then expand the pathname, otherwise append to the end of the
 *  current path.
 */
          if (*str_p == '/' || *str_p == '~' || *str_p == '$')
			  ds_expand_pathname(str_p, dir) ;
          else
            {
              STRCPY(dir, Fm.file[FM_WIN]->path) ;
              STRCAT(dir, "/") ;
              STRCAT(dir, str_p) ;
            }
          str_p = dir ;

/* Must be a directory.  Try and change directories there */

      fm_busy_cursor(TRUE, FM_WIN);

      ds_expand_pathname(str_p, expanded);
      str_p = expanded;

/* Resolve references to "." and ".." */

      if (fm_realpath(str_p, resolved_name) == 0)
        fm_msg(TRUE, sys_errlist[errno]);
      else if (stat(resolved_name, &fstatus))
        fm_msg(TRUE, sys_errlist[errno]);
      else
      {
        fm_treedeselect();
        if (fm_openfile(resolved_name, (char *)0,
          ((fstatus.st_mode & S_IFMT)==S_IFDIR), FM_WIN) )
          /* successfully moved so clear goto line */
          XV_SET(Path_item, PANEL_VALUE, "", 0) ;
      }
      fm_busy_cursor(FALSE, FM_WIN);
    }
  }
}


Menu
create_open_menu()
{
  if ( !open_menu ) {
    open_menu = (Menu)xv_create(XV_NULL, MENU,
#ifdef UI_STUDY
      XV_KEY_DATA, ui_key, "Open pullright menu",
#endif UI_STUDY
      MENU_GEN_PROC,            open_menu_gen_proc,
      MENU_NOTIFY_PROC, 	open_menu_file,
      MENU_ITEM, MENU_STRING,  	LGET("File"),
        MENU_CLIENT_DATA, 	M_OPEN_FILE,
        XV_HELP_DATA,   	"filemgr:File_Open_File",
        0, 
      MENU_ITEM, MENU_STRING,  	LGET("With 'Goto' Arguments"),
        MENU_CLIENT_DATA, 	M_RUN_WITH_ARGS,
        XV_HELP_DATA,   	"filemgr:File_Open_Goto",
        0, 
      MENU_ITEM, MENU_STRING,  	LGET("In Document Editor"),
        MENU_CLIENT_DATA, 	M_OPEN_EDIT,
        XV_HELP_DATA,   	"filemgr:File_Open_Editor",
        0, 
      0);
  }
  return(open_menu) ;
}


static Menu
create_open_dir_menu()
{
  if ( !open_dir_menu ) {
    open_dir_menu = (Menu) xv_create(XV_NULL, MENU,
#ifdef UI_STUDY
      XV_KEY_DATA, ui_key, "Open dir pullright menu",
#endif UI_STUDY
      MENU_GEN_PROC,            open_menu_gen_proc,
      MENU_NOTIFY_PROC,         open_menu_file,
      MENU_ITEM, MENU_STRING,   LGET("Folder"),
        MENU_CLIENT_DATA,       M_OPEN_FILE,
        XV_HELP_DATA,           "filemgr:File_Open_File",
        0,
      0);
  }      
  return(open_dir_menu) ;
}


Menu
create_path_pane_menu()
{
  open_menu = create_open_menu() ;
  open_dir_menu = create_open_dir_menu() ;

  if ( !pp_menu ) {
    pp_menu = (Menu)xv_create(XV_NULL, MENU,
#ifdef UI_STUDY
      XV_KEY_DATA, ui_key, 	"Path Pane menu",
#endif UI_STUDY
      MENU_TITLE_ITEM, 		LGET("Path Pane"),
      MENU_ITEM, MENU_STRING,  	LGET("Show Tree"),
        MENU_NOTIFY_PROC, 	fm_switch_tree,
        XV_HELP_DATA,   	"filemgr:View_Path",
        0,
      MENU_ITEM, MENU_STRING,  	LGET("Open"),
        MENU_PULLRIGHT, 	open_menu,
        XV_HELP_DATA,   	"filemgr:File_Open",
        0, 
      0) ;
  }

  return( pp_menu ) ;
}


Menu
get_path_pane_menu()
{

enum menu_indexes {
    /* Title item 	  1 */
    SHOW_TREE 		= 2,
    OPEN_MENU 		= 3,
  } ;

  if ( !pp_menu )
    pp_menu = create_path_pane_menu() ;

  if ( pp_menu ) {
    Menu_item mi = NULL ;

    /* show tree item always on */

    mi = (Menu_item)xv_get(pp_menu, MENU_NTH_ITEM, OPEN_MENU) ;
    XV_SET(mi, MENU_INACTIVE, !Fm.tree.selected, 0) ;
  }

  return( pp_menu ) ;
}


Menu
create_tree_pane_menu()
{
  if ( !tp_menu ) {
    tp_menu = (Menu)xv_create(XV_NULL, MENU,
#ifdef UI_STUDY
      XV_KEY_DATA, ui_key, "Tree Pane menu",
#endif UI_STUDY
      MENU_TITLE_ITEM, LGET("Tree Pane"),
      MENU_ITEM, MENU_STRING,  LGET("Show Path"),
        MENU_NOTIFY_PROC, fm_switch_tree,
        XV_HELP_DATA,   "filemgr:View_Path",
        0,
      MENU_ITEM, MENU_STRING,  	LGET("Open"),
        MENU_PULLRIGHT, 	open_menu,
        XV_HELP_DATA,   	"filemgr:File_Open",
        0, 
      MENU_ITEM, MENU_STRING,  LGET("Hide Subfolders"),
        MENU_NOTIFY_PROC, fm_hide_node,
        XV_HELP_DATA,   "filemgr:Tree_Pane_Hide_Subfolders",
        0,
      MENU_ITEM, MENU_STRING,  LGET("Show All Subfolders"),
        MENU_NOTIFY_PROC, fm_expand_all_nodes,
        XV_HELP_DATA,   "filemgr:Tree_Pane_Show_All_Subfolders",
        0,
      MENU_ITEM, MENU_STRING,  LGET("Begin Tree Here"),
        MENU_NOTIFY_PROC, fm_set_root,
        XV_HELP_DATA,   "filemgr:Tree_Pane_Begin_Tree_Here",
        0,
      MENU_ITEM, MENU_STRING,  LGET("Add Tree's Parent"),
        MENU_NOTIFY_PROC, fm_addparent_button,
        XV_HELP_DATA,   "filemgr:Tree_Pane_Add_Trees_Parent",
        0,
      0) ;
  }

  return( tp_menu ) ;
}


Menu
get_tree_pane_menu()
{
  Boolean hide = FALSE ;		/* hide folders inactive? */
  Menu_item mi = NULL ;
  enum menu_indexes {
    /* Title item 	  1 */
    PATH 		= 2,
    OPEN_MENU           = 3,
    HIDE_FOLDERS 	= 4,
    SHOW_FOLDERS 	= 5,
    BEGIN_TREE 		= 6,
    ADD_TREE_PARENT 	= 7
  } ;

  if ( !tp_menu )
    tp_menu = create_tree_pane_menu() ;

  if ( tp_menu ) {

/* only highlight those options which apply */

    hide = (Boolean)Fm.treeview && Fm.tree.selected && 
                       Fm.tree.selected->mtime ;

    /* show path item always on */

    mi = (Menu_item)xv_get(tp_menu, MENU_NTH_ITEM, OPEN_MENU) ;
    XV_SET(mi, MENU_INACTIVE, !Fm.treeview || !Fm.tree.selected, 0) ;

    mi = (Menu_item)xv_get(tp_menu, MENU_NTH_ITEM, HIDE_FOLDERS) ;
    XV_SET(mi, MENU_INACTIVE, !hide, 0) ;

    mi = (Menu_item)xv_get(tp_menu, MENU_NTH_ITEM, SHOW_FOLDERS) ;
    XV_SET(mi, MENU_INACTIVE, !Fm.treeview || !Fm.tree.selected, 0) ;

    mi = (Menu_item)xv_get(tp_menu, MENU_NTH_ITEM, BEGIN_TREE) ;
    XV_SET(mi, MENU_INACTIVE, !Fm.treeview || !Fm.tree.selected, 0) ;

    mi = (Menu_item)xv_get(tp_menu, MENU_NTH_ITEM, ADD_TREE_PARENT) ;
    XV_SET(mi, MENU_INACTIVE, Fm.tree.root == Fm.tree.head, 0) ;
  }

  return( tp_menu ) ;
}


Menu
create_file_pane_menu()
{

  if ( !fp_menu ) {
    Menu copy_menu, print_menu ;
    extern void default_print_proc(), custom_print_popup() ;

    copy_menu = (Menu)xv_create(XV_NULL, MENU,
#ifdef UI_STUDY
      XV_KEY_DATA, ui_key, "Copy pullright menu",
#endif UI_STUDY
      MENU_ITEM, MENU_STRING,  LGET("File"),
        MENU_NOTIFY_PROC, fm_copy_like_dnd,
        XV_HELP_DATA,   "filemgr:Edit_Copy_File",
        0, 
      MENU_ITEM, MENU_STRING,  LGET("as a Link"),
        MENU_NOTIFY_PROC, fm_link_like_dnd,
        XV_HELP_DATA,   "filemgr:Edit_Copy_Link",
        0, 
      0);

    print_menu = (Menu)xv_create(XV_NULL, MENU,
#ifdef UI_STUDY
      XV_KEY_DATA, ui_key, "Print pullright menu",
#endif UI_STUDY
      MENU_ITEM, MENU_STRING,  LGET("Default Print"),
        MENU_CLIENT_DATA,      0,
        MENU_NOTIFY_PROC,      default_print_proc,
        XV_HELP_DATA,          "filemgr:File_Print_Default",
        0,
      MENU_ITEM, MENU_STRING,  LGET("Custom Print..."),
        MENU_CLIENT_DATA,      1,
        MENU_NOTIFY_PROC,      custom_print_popup,
        XV_HELP_DATA,          "filemgr:File_Print_Custom",
        0,
      0);

    fp_menu = (Menu)xv_create(XV_NULL, MENU,
#ifdef UI_STUDY
      XV_KEY_DATA, ui_key, "File Pane menu",
#endif UI_STUDY
      MENU_TITLE_ITEM, LGET("File Pane"),
      MENU_ITEM, MENU_STRING,  LGET("Select All"),
        MENU_NOTIFY_PROC, fm_select_all,
        XV_HELP_DATA,   "filemgr:Edit_Select_All",
        0,
      MENU_ITEM, MENU_STRING,  "",
        MENU_FEEDBACK,  FALSE,
        MENU_INACTIVE,  TRUE,
        0,
      MENU_ITEM, MENU_STRING,  LGET("Cut"),
        MENU_NOTIFY_PROC, fm_cut_like_dnd,
        XV_HELP_DATA,   "filemgr:Edit_Cut",
        0,
      MENU_ITEM, MENU_STRING,  LGET("Copy"),
        MENU_PULLRIGHT, copy_menu,
        XV_HELP_DATA,   "filemgr:Edit_Copy",
        0,
      MENU_ITEM, MENU_STRING,  LGET("Paste"),
        MENU_NOTIFY_PROC, paste_like_dnd_from_menu,
        XV_HELP_DATA,   "filemgr:Edit_Paste",
        0,
      MENU_ITEM, MENU_STRING,  "",
        MENU_FEEDBACK,  FALSE,
        MENU_INACTIVE,  TRUE,
        0,
      MENU_ITEM, MENU_STRING,  LGET("Delete"),
        MENU_NOTIFY_PROC, delete,
        XV_HELP_DATA,   "filemgr:Edit_Delete",
        0,
      MENU_ITEM, MENU_STRING,  LGET("Print"),
        MENU_PULLRIGHT, print_menu,
        XV_HELP_DATA,   "filemgr:File_Print",
        0,
      MENU_ITEM, MENU_STRING,  LGET("Up"),
        MENU_NOTIFY_PROC, up,
        XV_HELP_DATA,   "filemgr:File_Float_Up",
        0,
      0) ;
  }

  return( fp_menu ) ;
}


Menu
get_file_pane_menu(wno)
int wno ;
{
  Boolean empty    = TRUE  ;	/* empty folder? */
  Boolean selected = FALSE ;	/* something selected? */
  Boolean top      = FALSE ;	/* at root? or in main window? */
  Boolean print    = FALSE ;	/* something selected and printable? */
  File_Pane_Object *f_p = get_first_selection(wno);
  Menu_item mi = NULL ;
  enum menu_indexes {
    /* Title item 	  1 */
    SELECT_ALL 		= 2,
    /* Blank item 	  3 */
    CUT 		= 4,
    COPY 		= 5,
    PASTE 		= 6,
    /* Blank item 	  7 */
    DELETE 		= 8,
    PRINT 		= 9,
    UP 			= 10
  } ;

  if ( !fp_menu )
    fp_menu = create_file_pane_menu() ;

  if ( fp_menu ) {

/* only highlight those options which apply */

    empty = (Boolean) !Fm.file[wno]->num_objects ;

    if ( f_p ) {
      selected = TRUE ;
      if ( f_p->type == FT_DOC || f_p->type == FT_APP )
        print = TRUE ;
    }

    if ( !strcmp("/", (char *) Fm.file[wno]->path)) 
      top = TRUE ;

    mi = (Menu_item)xv_get(fp_menu, MENU_NTH_ITEM, SELECT_ALL) ;
    XV_SET(mi, MENU_INACTIVE, empty, 0) ;

    mi = (Menu_item)xv_get(fp_menu, MENU_NTH_ITEM, CUT) ;
    XV_SET(mi, MENU_INACTIVE, !selected || !Fm.writable, 0) ;

    mi = (Menu_item)xv_get(fp_menu, MENU_NTH_ITEM, COPY) ;
    XV_SET(mi, MENU_INACTIVE, !selected, 0) ;

    mi = (Menu_item)xv_get(fp_menu, MENU_NTH_ITEM, PASTE) ;
/*
    XV_SET(mi, MENU_INACTIVE, !Fm.writable, 0) ;
*/
    XV_SET(mi, MENU_INACTIVE, FALSE, 0) ;

    mi = (Menu_item)xv_get(fp_menu, MENU_NTH_ITEM, DELETE) ;
    XV_SET(mi, MENU_INACTIVE, !selected, 0) ;

    mi = (Menu_item)xv_get(fp_menu, MENU_NTH_ITEM, PRINT) ;
    XV_SET(mi, MENU_INACTIVE, !print, 0) ;

    mi = (Menu_item)xv_get(fp_menu, MENU_NTH_ITEM, UP) ;
    XV_SET(mi, MENU_INACTIVE, top, 0) ;
  }

  return( fp_menu ) ;
}


Menu
create_file_button_menu()
{
  if ( !Filemenu ) {
    Menu print_menu ;

    open_menu = create_open_menu() ;
    open_dir_menu = create_open_dir_menu() ;

    print_menu = (Menu)xv_create(XV_NULL, MENU,
#ifdef UI_STUDY
      XV_KEY_DATA, ui_key, "Print pullright menu",
#endif UI_STUDY
      MENU_ITEM, MENU_STRING,  LGET("Default Print"),
        MENU_CLIENT_DATA,      0,
        MENU_NOTIFY_PROC,      default_print_proc,
        XV_HELP_DATA,          "filemgr:File_Print_Default",
        0,
      MENU_ITEM, MENU_STRING,  LGET("Custom Print..."),
        MENU_CLIENT_DATA,      1,
        MENU_NOTIFY_PROC,      custom_print_popup,
        XV_HELP_DATA,          "filemgr:File_Print_Custom",
        0,
      0);
  
    build_custom_cmd_menu() ;

    Filemenu = (Menu)xv_create(XV_NULL, MENU,
#ifdef UI_STUDY
      XV_KEY_DATA, ui_key, "File button menu",
#endif UI_STUDY
      MENU_GEN_PIN_WINDOW, 	Fm.frame[0], LGET("File"),
      MENU_ITEM, MENU_STRING,  	LGET("Open"),
        MENU_PULLRIGHT, 	open_menu,
        XV_HELP_DATA,   	"filemgr:File_Open",
        0, 
      MENU_ITEM, MENU_STRING,  	LGET("Print"),
        MENU_PULLRIGHT, 	print_menu,
        XV_HELP_DATA,   	"filemgr:File_Print",
        0,
      MENU_ITEM, MENU_STRING,  	LGET("Create File"),
        MENU_NOTIFY_PROC, 	create_file,
        XV_HELP_DATA,   	"filemgr:File_Document",
        0,
      MENU_ITEM, MENU_STRING,  	LGET("Create Folder"),
        MENU_NOTIFY_PROC, 	create_folder,
        XV_HELP_DATA,   	"filemgr:File_Folder",
        0,
      MENU_ITEM, MENU_STRING,  	LGET("Find..."),
        MENU_NOTIFY_PROC, 	fm_find_object,
        XV_HELP_DATA,   	"filemgr:File_Find",
        0,
      MENU_ITEM, MENU_STRING,  	LGET("Remote Copy..."),
        MENU_NOTIFY_PROC, 	fm_remote_transfer,
        XV_HELP_DATA,   	"filemgr:File_Remote_Copy",
        0,
      MENU_ITEM, MENU_STRING,  	"",
        MENU_FEEDBACK, 		FALSE,
        MENU_INACTIVE,  TRUE,
        0,
      MENU_ITEM, MENU_STRING,  	LGET("Custom Commands"),
        MENU_PULLRIGHT, 	Custom_cmd_menu,
        XV_HELP_DATA,   	"filemgr:File_Custom_Commands",
        0,
      0) ;
  }

  return( Filemenu ) ;
}


void
set_file_button_menu()
{
  Boolean selected = FALSE ;	/* something selected? */
  Boolean print    = FALSE ;	/* something selected and printable? */
  File_Pane_Object *f_p = get_first_selection(ALL_WINDOWS);
  Menu_item mi = NULL ;
  enum menu_indexes {
    /* Title item 	  1 */
    OPEN 		= 2,
    PRINT 		= 3,
    CREATE_FILE 	= 4,
    CREATE_FOLDER 	= 5,
    FIND 		= 6,
    REMOTE_COPY 	= 7,
    /* blank item 	  8 */
    CUSTOM_CMDS 	= 9
  } ;

  if ( !Filemenu )
    Filemenu = create_file_button_menu() ;

  if ( Filemenu ) {

   int pinned = 0 ;
   Frame frame = (Frame) xv_get(Filemenu, MENU_PIN_WINDOW);
   if (frame)
     {
       pinned = xv_get(frame, FRAME_CMD_PUSHPIN_IN) ;
       if (pinned)
         XV_SET(frame, FRAME_CMD_PUSHPIN_IN, FALSE, 0) ;
     }

/* only highlight those options which apply */

    if ( f_p ) {
      selected = TRUE ;

      if ( f_p->type == FT_DOC || f_p->type == FT_APP )
        print = TRUE ;
    }

    mi = (Menu_item)xv_get(Filemenu, MENU_NTH_ITEM, OPEN) ;
    XV_SET(mi, MENU_INACTIVE, !selected, 0) ;

    mi = (Menu_item)xv_get(Filemenu, MENU_NTH_ITEM, PRINT) ;
    XV_SET(mi, MENU_INACTIVE, !print, 0) ;

    mi = (Menu_item)xv_get(Filemenu, MENU_NTH_ITEM, CREATE_FILE) ;
    XV_SET(mi, MENU_INACTIVE, !Fm.writable, 0) ;

    mi = (Menu_item)xv_get(Filemenu, MENU_NTH_ITEM, CREATE_FOLDER) ;
    XV_SET(mi, MENU_INACTIVE, !Fm.writable, 0) ;

    /* Find... item always on */

    /* Remote Copy... item always on */

    /* Custom Commands... item always on */

    if (pinned)
      XV_SET(frame, FRAME_CMD_PUSHPIN_IN, TRUE, 0) ;
  }
}



Menu
create_view_button_menu()
{
  if ( View_menu_key == -1 )
    View_menu_key = xv_unique_key() ;

  if ( !Viewmenu ) {

    Viewmenu = (Menu)xv_create(XV_NULL, MENU,
#ifdef UI_STUDY
      XV_KEY_DATA, ui_key, "View Button menu",
#endif UI_STUDY
      MENU_GEN_PIN_WINDOW, Fm.frame[0], LGET("View"),
      MENU_ITEM, MENU_STRING,  Path_p,
        MENU_NOTIFY_PROC, fm_switch_tree,
        XV_HELP_DATA,   "filemgr:View_Path",
        0,
      MENU_ITEM, MENU_STRING,  "",	/* blank item */
        MENU_FEEDBACK,  FALSE,
        MENU_INACTIVE,  TRUE,
        0,
      MENU_ITEM, MENU_STRING,  LGET("Icon by Name"),
        MENU_NOTIFY_PROC, change_view_style,
        XV_HELP_DATA,   "filemgr:View_Icon_Name",
        XV_KEY_DATA, View_menu_key, VIEW_ICON_BY_NAME,
        0,
      MENU_ITEM, MENU_STRING,  LGET("Icon by Type"),
        MENU_NOTIFY_PROC, change_view_style,
        XV_HELP_DATA,   "filemgr:View_Icon_Type",
        XV_KEY_DATA, View_menu_key, VIEW_ICON_BY_TYPE,
        0,
      MENU_ITEM, MENU_STRING,  LGET("List by Name"),
        MENU_NOTIFY_PROC, change_view_style,
        XV_HELP_DATA,   "filemgr:View_List_Name",
        XV_KEY_DATA, View_menu_key, VIEW_LIST_BY_NAME,
        0,
      MENU_ITEM, MENU_STRING,  LGET("List by Type"),
        MENU_NOTIFY_PROC, change_view_style,
        XV_HELP_DATA,   "filemgr:View_List_Type",
        XV_KEY_DATA, View_menu_key, VIEW_LIST_BY_TYPE,
        0,
      MENU_ITEM, MENU_STRING,  LGET("List by Size"),
        MENU_NOTIFY_PROC, change_view_style,
        XV_HELP_DATA,   "filemgr:View_List_Size",
        XV_KEY_DATA, View_menu_key, VIEW_LIST_BY_SIZE,
        0,
      MENU_ITEM, MENU_STRING,  LGET("List by Date"),
        MENU_NOTIFY_PROC, change_view_style,
        XV_HELP_DATA,   "filemgr:View_List_Date",
        XV_KEY_DATA, View_menu_key, VIEW_LIST_BY_DATE,
        0,
      MENU_ITEM, MENU_STRING,  "",	/* blank item */
        MENU_FEEDBACK,  FALSE,
        MENU_INACTIVE,  TRUE,
        0,
      MENU_ITEM, MENU_STRING,  	LGET("Customize..."),
        MENU_NOTIFY_PROC, 	custom_view_popup,
        XV_HELP_DATA,   	"filemgr:View_Customize",
        0, 
      0) ;
  }

  return( Viewmenu ) ;
}


void
set_view_button_menu()
{
  enum menu_indexes {
    /* Title item         1 */
    SHOW_TREE           = 2,
  } ;
  Menu_item mi ;

  if ( !Viewmenu )
    Viewmenu = create_view_button_menu() ;

  if ( Viewmenu ) {

   int pinned = 0 ;
   Frame frame = (Frame) xv_get(Viewmenu, MENU_PIN_WINDOW);
   if (frame)
     {
       pinned = xv_get(frame, FRAME_CMD_PUSHPIN_IN) ;
       if (pinned)
         XV_SET(frame, FRAME_CMD_PUSHPIN_IN, FALSE, 0) ;
     }

/* XXX: only highlight those options which apply */

    /* all options always on */ ;

/*  Setup "Show Tree" or "Show Path" depending upon the current view. */

    STRCPY(Path_p, Path_s[!Fm.treeview]) ;
    mi = (Menu_item) xv_get(Viewmenu, MENU_NTH_ITEM, (int) SHOW_TREE) ;
    XV_SET(mi, MENU_STRING,  Path_p, 0) ;

    if (pinned)
      XV_SET(frame, FRAME_CMD_PUSHPIN_IN, TRUE, 0) ;
  }
}


Menu
create_edit_button_menu()
{
  if ( !Editmenu ) {
    Menu copy_menu ;

    copy_menu = (Menu)xv_create(XV_NULL, MENU,
#ifdef UI_STUDY
      XV_KEY_DATA, ui_key, "Copy pullright menu",
#endif UI_STUDY
      MENU_ITEM, MENU_STRING,  LGET("File"),
        MENU_NOTIFY_PROC, fm_copy_like_dnd,
        XV_HELP_DATA,   "filemgr:Edit_Copy_File",
        0, 
      MENU_ITEM, MENU_STRING,  LGET("as a Link"),
        MENU_NOTIFY_PROC, fm_link_like_dnd,
        XV_HELP_DATA,   "filemgr:Edit_Copy_Link",
        0, 
      0);

    Editmenu = (Menu)xv_create(XV_NULL, MENU,
#ifdef UI_STUDY
      XV_KEY_DATA, ui_key, "Edit Button menu",
#endif UI_STUDY
      MENU_GEN_PIN_WINDOW, Fm.frame[0], LGET("Edit"),
      MENU_ITEM, MENU_STRING,  LGET("Select All"),
        MENU_NOTIFY_PROC, fm_select_all,
        XV_HELP_DATA,   "filemgr:Edit_Select_All",
        0,
      MENU_ITEM, MENU_STRING,  "",
        MENU_FEEDBACK,  FALSE,
        MENU_INACTIVE,  TRUE,
        0,
      MENU_ITEM, MENU_STRING,  LGET("Cut"),
        MENU_NOTIFY_PROC, fm_cut_like_dnd,
        XV_HELP_DATA,   "filemgr:Edit_Cut",
        0,
      MENU_ITEM, MENU_STRING,  LGET("Copy"),
        MENU_PULLRIGHT, copy_menu,
        XV_HELP_DATA,   "filemgr:Edit_Copy",
        0,
      MENU_ITEM, MENU_STRING,  LGET("Paste"),
        MENU_NOTIFY_PROC, paste_like_dnd_from_menu,
        XV_HELP_DATA,   "filemgr:Edit_Paste",
        0,
      MENU_ITEM, MENU_STRING,  "",
        MENU_FEEDBACK,  FALSE,
        MENU_INACTIVE,  TRUE,
        0,
      MENU_ITEM, MENU_STRING,  LGET("Delete"),
        MENU_NOTIFY_PROC, delete,
        XV_HELP_DATA,   "filemgr:Edit_Delete",
        0,

/* set this to default to the main subwindow */

      MENU_CLIENT_DATA, FM_WIN,
      0) ;
  }

  return( Editmenu ) ;
}


void
set_edit_button_menu()
{
  Boolean empty    = TRUE ;	/* empty folder? */
  Boolean selected = FALSE ;	/* anything selected */
  Menu_item mi = NULL ;
  enum menu_indexes {
    /* Title item 	  1 */
    SELECT_ALL 		= 2,
    /* Blank item 	  3 */
    CUT 		= 4,
    COPY 		= 5,
    PASTE 		= 6,
    /* Blank item 	  7 */
    DELETE 		= 8
  } ;

  if ( !Editmenu )
    Editmenu = create_edit_button_menu() ;

  if ( Editmenu ) {

   int pinned = 0 ;
   Frame frame = (Frame) xv_get(Editmenu, MENU_PIN_WINDOW);
   if (frame)
     {
       pinned = xv_get(frame, FRAME_CMD_PUSHPIN_IN) ;
       if (pinned)
         XV_SET(frame, FRAME_CMD_PUSHPIN_IN, FALSE, 0) ;
     }

/* only highlight those options which apply */

    empty    = (Boolean) !Fm.file[FM_WIN]->num_objects ;
    selected = (Boolean)get_first_selection(FM_WIN) ;

    mi = (Menu_item)xv_get(Editmenu, MENU_NTH_ITEM, SELECT_ALL) ;
    XV_SET(mi, MENU_INACTIVE, empty, 0) ;

    mi = (Menu_item)xv_get(Editmenu, MENU_NTH_ITEM, CUT) ;
    XV_SET(mi, MENU_INACTIVE, !selected || !Fm.writable, 0) ;

    mi = (Menu_item)xv_get(Editmenu, MENU_NTH_ITEM, COPY) ;
    XV_SET(mi, MENU_INACTIVE, !selected, 0) ;

    mi = (Menu_item)xv_get(Editmenu, MENU_NTH_ITEM, PASTE) ;
    XV_SET(mi, MENU_INACTIVE, !Fm.writable, 0);

    mi = (Menu_item)xv_get(Editmenu, MENU_NTH_ITEM, DELETE) ;
    XV_SET(mi, MENU_INACTIVE, !selected, 0) ;

/* bug fix 1038113: set for delete to work in click-to-type mode */

    XV_SET(Editmenu, MENU_CLIENT_DATA, FM_WIN, 0);

    if (pinned)
      XV_SET(frame, FRAME_CMD_PUSHPIN_IN, TRUE, 0) ;
  }
}


Menu
create_props_button_menu()
{
  if ( !Propsmenu ) {
    Propsmenu = xv_create(XV_NULL, MENU,
#ifdef UI_STUDY
      XV_KEY_DATA, ui_key, "Props button menu",
#endif UI_STUDY
      MENU_ITEM, MENU_STRING,  	LGET("File..."),
        MENU_NOTIFY_PROC, 	file_info_popup,
        XV_HELP_DATA,   	"filemgr:Props_File",
        0, 
      MENU_ITEM, MENU_STRING, 	LGET("File Manager..."),
        MENU_NOTIFY_PROC,     	fm_props,
        XV_HELP_DATA,         	"filemgr:Props_Tool",
        0, 
      0); 
  }

  props_def = (int) xv_get(Propsmenu, MENU_DEFAULT) ;
  return( Propsmenu ) ;
}


void
set_props_button_menu()
{
  Boolean selected = (Boolean) (get_first_selection(ALL_WINDOWS) != NULL) ;
  int def ;
  Menu_item mi = NULL ;
  enum menu_indexes {
    FILE_PROPS 	= 1,
    TOOL_PROPS 	= 2
  } ;

  if ( !Propsmenu )
    Propsmenu = create_props_button_menu() ;

  if ( Propsmenu ) {

/* only highlight those options which apply */

    if ( !selected )
      selected = (Boolean)Fm.tree.selected ;

    if (selected) mi = xv_get(Propsmenu, MENU_NTH_ITEM, FILE_PROPS) ;
    else          mi = xv_get(Propsmenu, MENU_NTH_ITEM, TOOL_PROPS) ;

    def = (int) xv_get(Propsmenu, MENU_DEFAULT) ;
    if (def == props_def)
      {
        XV_SET(Propsmenu, MENU_DEFAULT_ITEM, mi, 0) ;
        props_def = (int) xv_get(Propsmenu, MENU_DEFAULT) ;
      }

    mi = (Menu_item)xv_get(Propsmenu, MENU_NTH_ITEM, FILE_PROPS) ;
    XV_SET(mi, MENU_INACTIVE, !selected, 0) ;

    /* File Manager... props always on */
  }
}


Menu
create_goto_button_menu()
{
  if ( !Gotomenu ) {
    Gotomenu = xv_create(XV_NULL, MENU,
#ifdef UI_STUDY
      XV_KEY_DATA, ui_key, "Goto button menu",
#endif UI_STUDY
      MENU_ITEM, MENU_STRING,  	LGET("Home"),
        MENU_NOTIFY_PROC, 	goto_menu_proc,
        XV_HELP_DATA,   	"filemgr:Goto",
        0, 
      0); 
  }

  return( Gotomenu ) ;
}


/*
 *  Setup the goto menu with the latest directories visited.
 *  The first menu item is always "Home".
 */
void
set_goto_button_menu()
{
  Menu_item mi ;
  int i, nitems ;

  if ( !Gotomenu )
    Gotomenu = create_goto_button_menu() ;

  nitems = (int)xv_get(Gotomenu, MENU_NITEMS) ;

/* Replace string values for created menu items */

  for (i=2; i<=nitems; i++)
  {
    mi = xv_get(Gotomenu, MENU_NTH_ITEM, i);
    XV_SET(mi, MENU_STRING, Fm.history[i-1], 0) ;
  }
 
/* Append missing menu items to end */

  for ( ; i<=Fm.nhistory; i++)
    XV_SET(Gotomenu, MENU_APPEND_ITEM,
      xv_create(XV_NULL, 	MENUITEM,
        MENU_STRING_ITEM, 	Fm.history[i-1], (char *)i,
        MENU_NOTIFY_PROC, 	goto_menu_proc,
        XV_HELP_DATA,		"filemgr:Goto",
        0),
      0) ;
}


static int
file_button(item, event)        	/* Process File button */
Panel_item item ;
Event *event ;
{
  void set_file_button_menu() ;

  PANEL_PRESSED(item, event) ;      	/* For usability studies. */

  if ( event_action(event) == ACTION_MENU && event_is_down(event) )
    set_file_button_menu() ;

  panel_default_handle_event(item, event) ;
}


static int
view_button(item, event)    		/* Process View button */
  Panel_item item;
  Event *event;
{
  void set_view_button_menu() ;

  PANEL_PRESSED(item, event) ;      	/* For usability studies. */

  if ( event_action(event) == ACTION_MENU && event_is_down(event) )
    set_view_button_menu() ;

  panel_default_handle_event(item, event);
}


static int
edit_button(item, event)    		/* Process edit button */
  Panel_item item;
  Event *event;
{
  void set_edit_button_menu() ;

  PANEL_PRESSED(item, event) ;      	/* For usability studies. */

  if (event_action(event) == ACTION_MENU && event_is_down(event))
    set_edit_button_menu() ;

  panel_default_handle_event(item, event);
}


static int
props_button(item, event)    		/* Process props button */
  Panel_item item;
  Event *event;
{
  void set_props_button_menu() ;

  PANEL_PRESSED(item, event) ;      	/* For usability studies. */

  set_props_button_menu() ;		/* [in]activate props menu options */

  if (event_is_up(event) && event_action(event) == ACTION_SELECT ) 
  {
    Menu      m  = (Menu) xv_get(item, PANEL_ITEM_MENU) ;
    Menu_item mi = (Menu_item) xv_get(m, MENU_NTH_ITEM, 1) ;

/* if file props inactive, then bring up the tool props instead */

    if ( (int)xv_get(mi, MENU_INACTIVE) )	
      fm_props(NULL, NULL) ;
  }  

  panel_default_handle_event(item, event);
}


static int
goto_button(item, event)  /* Generate most recent visited folders menu */
  Panel_item item;
  Event *event;
{
  char *str_p ;
  void set_goto_button_menu() ;

  PANEL_PRESSED(item, event) ;      /* For usability studies. */

  if ( event_is_down(event) )
    set_goto_button_menu() ;


/*  If the user has clicked SELECT then set flag for testing in
 *  goto_menu_proc.
 */

  if (event_action(event) == ACTION_SELECT && event_is_up(event))
    isgoto_select = TRUE ;
  else
    isgoto_select = FALSE ;

  panel_default_handle_event(item, event);
}


/*
 *  Bring up a floating menu on the tree pane.
 */
int
tree_pane_menu(win, event)
  Xv_Window win;
  Event *event;
{
  Menu m ;
  Menu get_path_pane_menu() ;
  Menu get_tree_pane_menu() ;

  if ( Fm.treeview )
    m = get_tree_pane_menu() ;
  else
    m = get_path_pane_menu() ;

  menu_show(m, win, event, 0);
}


/*
 *  Bring up a floating menu on a given file pane.
 */
int
file_pane_menu(window, event, wno)
  Xv_Window window;
  Event *event;
  int wno;
{
  Menu m ;
  Menu get_waste_pane_menu() ;
  Menu get_file_pane_menu() ;

  if ( wno == WASTE )
    m = get_waste_pane_menu() ;  
  else
    m = get_file_pane_menu(wno) ;

/* bug fix 1038113: set for delete to work in click-to-type mode */

  XV_SET(m, MENU_CLIENT_DATA, wno, 0);
  menu_show(m, window, event, 0);
}


int
fm_create_panel(p)            /* Build control panel */
  register Panel p;           /* Panel */
{
  Panel_item pi;        /* Generic panel item */
  Rect *r;        /* Home button position */

/* init the Path_s array for use in View Menu */

  Path_s[0] = (char *)LGET("Show Path");
  Path_s[1] = (char *)LGET("Show Tree");
  STRCPY(Path_p, Path_s[!Fm.treeview]);

/* 
 *  Note: when building button items, use r to get and store the previous 
 *  button's position, and position the current item relative to that.
 */

/* File button */
 
  pi = xv_create(p, PANEL_BUTTON,
    PANEL_ITEM_MENU,	create_file_button_menu(),
    PANEL_LABEL_Y, xv_row(p, 0),
    PANEL_LABEL_STRING,  LGET("File"),
    PANEL_EVENT_PROC, file_button,
    XV_HELP_DATA,   "filemgr:File",
    0);

/* View button */

  r = (Rect *) xv_get(pi, PANEL_ITEM_RECT);
  pi = xv_create(p, PANEL_BUTTON,
    PANEL_ITEM_MENU,	create_view_button_menu(),
    PANEL_ITEM_X, r->r_left+r->r_width+5,
    PANEL_LABEL_Y, xv_row(p, 0),
    PANEL_LABEL_STRING,  LGET("View"),
    PANEL_EVENT_PROC, view_button,
    XV_HELP_DATA,   "filemgr:View",
    0);
 
/* Edit button */
 
  r = (Rect *) xv_get(pi, PANEL_ITEM_RECT);
  pi = xv_create(p, PANEL_BUTTON,
    PANEL_ITEM_MENU,	create_edit_button_menu(),
    PANEL_LABEL_Y, xv_row(p, 0),
    PANEL_ITEM_X, r->r_left+r->r_width+5,
    PANEL_LABEL_STRING,  LGET("Edit"),
    PANEL_EVENT_PROC, edit_button,
    XV_HELP_DATA,   "filemgr:Edit",
    0);
 
 
/* Props button */
 
  r = (Rect *) xv_get(pi, PANEL_ITEM_RECT);
  pi = xv_create(p, PANEL_BUTTON,
    PANEL_ITEM_MENU,	create_props_button_menu(),
    PANEL_LABEL_Y, xv_row(p, 0),
    PANEL_ITEM_X, r->r_left+r->r_width+5,
    PANEL_LABEL_STRING,  LGET("Props"),
    PANEL_EVENT_PROC, props_button,
    XV_HELP_DATA,   "filemgr:Props",
    0);
 
/* Goto Menu */
 
  r = (Rect *) xv_get(pi, PANEL_ITEM_RECT);
  pi = xv_create(p, PANEL_BUTTON,
    PANEL_LABEL_STRING, LGET("Goto:"),
    PANEL_ITEM_MENU, 	create_goto_button_menu(),
    PANEL_LABEL_Y, 	xv_row(p, 0),
    PANEL_ITEM_X, 	r->r_left+r->r_width+5,
    PANEL_EVENT_PROC, 	goto_button,
    XV_HELP_DATA,   	"filemgr:Goto",
    0);

/* Goto Text line */

  r = (Rect *) xv_get(pi, PANEL_ITEM_RECT);
  Path_item = xv_create(p, PANEL_TEXT,
    PANEL_LABEL_Y, xv_row(p, 0),
    PANEL_ITEM_X, r->r_left+r->r_width+5,
    PANEL_LABEL_BOLD, TRUE,
    PANEL_VALUE_STORED_LENGTH, 256,
    PANEL_NOTIFY_PROC, goto_line_proc,
    XV_HELP_DATA,   "filemgr:Goto_Line",
    0);

  XV_SET(p, WIN_HEIGHT, r->r_height+6, 0);    /* Shortest panel */
}
