#ifndef lint
static char sccsid[]="@(#)fm.file.c	4.48 11 Jun 1992 Copyright 1987-1991 Sun Microsystem, Inc.";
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
#include <errno.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/file.h>
#include <sys/wait.h>
#include <string.h>
#include <dirent.h>
#include <rpc/rpc.h>
#include <rpcsvc/ypclnt.h>
#include <rpcsvc/yp_prot.h>

#include <xview/xview.h>
#include <xview/panel.h>
#include <xview/tty.h>
#include <xview/textsw.h>
#include <xview/canvas.h>
#include <xview/scrollbar.h>
#include <xview/svrimage.h>
#include <xview/alert.h>
#include <xview/fullscreen.h>
#include <xview/seln.h>
#include <xview/xv_xrect.h>
#include <xview/dragdrop.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>

#include "fm.h"
#include "fm.extern.h"

#define LIST_SHOW(attr)		(Fm.listopts & attr)

#define THRESHOLD    4  	/* Move/copy mode (in pixels) */
#define SIX_MONTHS_IN_SECS  15552000
#define HOUR_IN_SECS    3600
#define LIST_OFFSET 4   	/* pixel offset in list mode for cursor hot spot */
#define OVER_NAME   1		/* include name portion of file object? */
#define CLEAR_SEL   1		/* clear the incremental selection? */
#define THRESHHOLD  4		/* pixels to move start dnd dragging */
#define ICON_IMAGE  0		/* get icon image? */
#define ICON_MASK   1		/* get icon mask? */

enum select_type { UNIQUE_SELECTION, EXTEND_SELECTION } ;

static struct cache {
  WCHAR *name;
  BYTE type;
  Pixrect *image;		/* XXX probably unneeded */
  Bind_Object *c_icon;		/* XXX probably unneeded */
  CE_ENTRY tns_entry ;		/* index to CE type namespace */
  XPixel icon_fg_index ;        /* icon foreground color */
  XPixel icon_bg_index ;        /* icon foreground color */
} *Cache[FM_MAXHISTORY];

static short Cache_nfiles[FM_MAXHISTORY];
static time_t Cache_time[FM_MAXHISTORY];
static Boolean Cache_status[FM_MAXHISTORY];
static int *Last_visit ;           /* Index into Fm.history[] */
static time_t *Last_visit_time ;

static int marquis_started = 0 ;   /* Set when starting marquis selection. */
static int Icon_area_height=56;    /* Icon height + text height + gap */
static int *Maxfilespercol ;       /* Maximum files per column */
static int *Maxfilesperline ;      /* Maximum files per line */
static int *Incx ;                 /* Columnar Increment */
static int *Startx ;               /* Starting location */
static short *Widest_name ;        /* Widest file name */
static int *Canvas_height ;        /* Previous canvas height */
static int *Max_alloc ;            /* Number of allocated File_Pane_Object */
static Boolean Set_canvas_height = TRUE;/* Set canvas height? */
static Panel Rename_panel;      /* Used for renaming files */
static Panel_item Rename_item;
static int Renamed_file;      /* Index in Fm.file[] */
static int Rename_wno ;            /* Window number rename is taking place. */

Boolean Renaming = FALSE;      /* Renaming a file? */
static char Network[64];      /* Local network address */
int Scroll_increment;        /* Differs for list or icon */
int wno_key = -1 ;	/* XV_KEY_DATA key to attach wno to */

#ifdef OW_I18N
Font font;                   /* used for i18n to get the font_set */
XFontSet font_set;           /* font_set for the drawing routine */
#else
int font_set;                /* just a dummy to make compiler happy in non-internationalized version */
#endif OW_I18N

/* Variable and fixed widths for List Options */
static short Permission_width[2] = {8, 11};  
static short Link_width[2] = {3, 5};
static short Owner_width[2] = {5, 9};
static short Group_width[2] = {5, 9};
static short Size_width[2] = {5, 9};
static short Date_width[2] = {9, 14};


extern void resize_window_drop_sites() ;
extern Server_image get_generic_list_icon_xid() ;
extern XPixel get_default_bg_index(), get_default_fg_index() ;
extern XPixel get_bg_index(), get_fg_index() ;
extern Notify_value folder_event() ;
extern int sb_width() ;			/* get scrollbar width */

void stop_rename(), file_content(), file_rop(), file_stencil() ;
void draw_icon(), draw_list_icon() ;
static int YP_wno;

/* Sort routines */
static int compare_name(), compare_time(), compare_size(), compare_type();
static ROUTINE Compare_fn[4] = {
  compare_name, compare_type, compare_size, compare_time
};

static int alloc_more_files         P((register int)) ;
static int build_cache              P((register int, time_t, register int)) ;
static int build_folder             P((time_t *, register short *,
                                       register int)) ;
static int compare_name             P((File_Pane_Object **,
                                       File_Pane_Object **)) ;
static int compare_size             P((register File_Pane_Object **,
                                       register File_Pane_Object **)) ;
static int compare_time             P((register File_Pane_Object **,
                                       register File_Pane_Object **)) ;
static int compare_type             P((register File_Pane_Object **,
                                       register File_Pane_Object **)) ;
static int display_folder           P((Canvas, Xv_Window, Display *,
                                       Xv_Window, Xv_xrectlist *)) ;
static int display_icon             P((Xv_Window, Rect *, int)) ;
static int display_list             P((register Xv_Window, register Rect *,
                                       register int)) ;
static int finish_marquis_selection P((Event_Context)) ;
static int finish_panning           P((Event_Context)) ;
static int fm_adjust_folder_pan_sb  P((Scrollbar, int, int)) ;
static int fm_draw_rect             P((int, int, int, int, int)) ;
static int free_cache               P((register int)) ;
static int get_yplist               P((int)) ;
static int my_stat                  P((char *, register File_Pane_Object **)) ;
static int read_cache               P((int, register short *, register int)) ;
static int repaint_by_content       P((Xv_Window, Rect *, int)) ;
static int select_item                 P((Event_Context, enum select_type)) ;
static int set_canvas_height        P((int, int)) ;
static int text_x_coord             P((register int, register int)) ;
static int text_y_coord             P((register int, register int)) ;
static int toggle_item              P((Event_Context, enum select_type)) ;
static int yp_collect_names         P((int, char *, int, char *,
                                       int, char *)) ;

static Notify_value pw_event        P((Xv_window, register Event *,
                                       Notify_arg, Notify_event_type)) ;

static void check_viewable_rect     P((Rect *, int)) ;
static void fm_folder_join          P((Xv_Window)) ;
static void fm_folder_split         P((Xv_Window, Xv_Window, int)) ;

static WCHAR *fmtmode               P((WCHAR *, int)) ;


/*
 *  Sets the menu items on/off on a given menu.  Need to do in case the
 *  user has pinned a menu up, and then selects an object on the main file
 *  or tree pane.
 */
void
set_pinned_menus()
{
  extern void set_edit_button_menu() ;
  extern void set_file_button_menu() ;
  extern void set_view_button_menu() ;

  set_file_button_menu() ;
  set_view_button_menu() ;
  set_edit_button_menu() ;
}


void
adjust_directory_view(dir)
char *dir ;
{
  File_Pane_Object **curr, **end ;
  time_t ltime = 0 ;
  int latest, n, w ;

  for (w = 0; w < Fm.num_win; w++)
    if ((char *) Fm.file[w]->path != NULL)
      if (EQUAL(dir, (char *) Fm.file[w]->path))
        {
          latest = n = 0 ;
          end = Fm.file[w]->object + Fm.file[w]->num_objects ;
          for (curr = Fm.file[w]->object; curr != end; curr++, n++)
            {
              if ((*curr)->type == FT_UNCHECKED)
                my_stat((char *) Fm.file[w]->path, curr) ;
              if ((*curr)->mtime > ltime)
                {
                  latest = n ;
                  ltime  = (*curr)->mtime ;
                }
            }
          if (Fm.file[w]->num_objects)
            {
              fm_scroll_to(latest, w) ;
              Fm.file[w]->object[latest]->selected = TRUE ;
              draw_ith(latest, w) ;
            }
        }
}


void
fm_create_folder_canvas(parent, wno)    /* Create folder canvas */
  Frame parent;
  register int wno;
{
  int y;
  static void fm_folder_split(), fm_folder_join() ;
  static int display_folder();
  extern int init_dnd() ;	/* setup to receive new dnd events */
  int dnd_event() ;	/* setup to receive new dnd events */
  Xv_Window	first_pw;
  int sb_wid ;

  if (Fm.file[wno]->path == NULL)
    Fm.file[wno]->path = (WCHAR *) fm_malloc((unsigned) (MAXPATH+1)) ;
 
  if ( wno_key == -1 )
    wno_key = xv_unique_key() ;		/* init key to associate wno with */
 
  Fm.file[wno]->canvas = xv_create(parent, CANVAS,
#ifdef OW_I18N
    WIN_USE_IM,            FALSE,
#endif
    CANVAS_RETAINED,       FALSE,
    CANVAS_FIXED_IMAGE,    FALSE,	/* sets BitGravity=ForgetGravity */
    CANVAS_REPAINT_PROC,   display_folder,
    CANVAS_X_PAINT_WINDOW, TRUE,
    CANVAS_AUTO_SHRINK,    FALSE,
    CANVAS_AUTO_CLEAR,     FALSE,
    OPENWIN_SPLIT,
      OPENWIN_SPLIT_INIT_PROC, fm_folder_split,
      OPENWIN_SPLIT_DESTROY_PROC, fm_folder_join,
      0,
    WIN_X,                 0,
    XV_HELP_DATA,          "filemgr:File_Pane",
    XV_KEY_DATA, wno_key,  wno,
    0);

  if (!Fm.file[wno]->canvas)
    ERR_EXIT(EGET("Unable to create canvas")) ;

  /* need to set y coord to overcome damn command panel! */
  if ( wno != FM_WIN )
    XV_SET(Fm.file[wno]->canvas, WIN_Y, 0, XV_NULL);

  if (xv_create(Fm.file[wno]->canvas,  SCROLLBAR,
                SCROLLBAR_DIRECTION,  SCROLLBAR_VERTICAL,
                SCROLLBAR_SPLITTABLE, TRUE,
                0) == NULL)
    ERR_EXIT(EGET("Unable to create scrollbar")) ;

  Fm.file[wno]->pw = first_pw = (Xv_Window)
                                canvas_paint_window(Fm.file[wno]->canvas) ;
  Fm.file[wno]->xid = xv_get(Fm.file[wno]->pw, XV_XID) ;

  XV_SET(first_pw,
    WIN_CONSUME_PICK_EVENTS,
      WIN_ASCII_EVENTS,
      WIN_META_EVENTS,
      LOC_WINENTER,
      LOC_WINEXIT,
      LOC_DRAG, 
      ACTION_DRAG_MOVE,
      ACTION_DRAG_COPY,
      ACTION_DRAG_PREVIEW,
      SHIFT_CTRL, 
      ACTION_PROPS,
      ACTION_COPY,
      ACTION_PASTE,
      ACTION_FIND_FORWARD,
      ACTION_FIND_BACKWARD,
      ACTION_CUT, 
      0,
    XV_KEY_DATA, wno_key,  wno,
    WIN_BIT_GRAVITY, ForgetGravity,
    0);
 
  /*
   * If this is the main file pane, close up the area where the
   * the hidden horizonatal scrollbar is.
   */
  if ( wno == FM_WIN )
  {
    sb_wid = sb_width(Fm.file[wno]->canvas) ;
    y = xv_get(Fm.file[wno]->canvas, WIN_Y) ;
    XV_SET(Fm.file[wno]->canvas, WIN_Y, y - sb_wid, 0) ;
  }
 
  fm_file_scroll_height(wno);
 
  create_drop_site(wno, first_pw) ;  /* create dnd drop site on 0th pw */


/* interpose on both NOTIFY_SAFE & NOTIFY_IMMEDIATE events */

  notify_interpose_event_func(first_pw, pw_event, 
                              NOTIFY_SAFE);
  notify_interpose_event_func(first_pw, pw_event, 
                              NOTIFY_IMMEDIATE);

  notify_interpose_event_func(Fm.file[wno]->canvas, folder_event, 
                              NOTIFY_SAFE);
  notify_interpose_event_func(Fm.file[wno]->canvas, folder_event, 
                              NOTIFY_IMMEDIATE);
 
  /* X Drawing Stuff */

#ifdef OW_I18N
  font = xv_get(first_pw, WIN_FONT);
  font_set = (XFontSet)xv_get(font, FONT_SET_ID);
#else
  font_set = NULL;
#endif OW_I18N

  XSetFont(Fm.display, Fm.gcs.ftext, 
       xv_get(xv_get(first_pw, WIN_FONT), XV_XID));

  if (Fm.color)
    fm_set_colormap(Fm.file[wno]->canvas) ;
}
 
/*ARGSUSED*/
static void
fm_folder_join(win)
Xv_Window win ;
{
  Scrollbar vsb ;
  Xv_Window pw_view ;
  int wno ;

  wno = (int)xv_get(win, XV_KEY_DATA, wno_key) ;

  pw_view = xv_get(Fm.file[wno]->canvas, OPENWIN_NTH_VIEW, 0) ;
  if (pw_view != NULL)
    {
      vsb = xv_get(Fm.file[wno]->canvas, OPENWIN_VERTICAL_SCROLLBAR, pw_view) ;
      if (vsb != NULL && (int) xv_get(vsb, SCROLLBAR_VIEW_START))
        scrollbar_scroll_to(vsb, 0) ;
    }   

  resize_window_drop_sites(wno);
}


/*ARGSUSED*/
static void
fm_folder_split(orig, new, pos)
Xv_Window orig, new ;
int pos ;
{
  int wno ;
  Xv_Window npw, opw ;

  opw = (Xv_Window) xv_get(orig, CANVAS_VIEW_PAINT_WINDOW) ;
  wno = (int)xv_get(opw, XV_KEY_DATA, wno_key) ;
  npw = (Xv_Window) xv_get(new, CANVAS_VIEW_PAINT_WINDOW) ;

  XV_SET(npw,
    WIN_CONSUME_PICK_EVENTS,
      WIN_ASCII_EVENTS,
      WIN_META_EVENTS,
      LOC_WINENTER,
      LOC_WINEXIT,
      LOC_DRAG, 
      ACTION_DRAG_MOVE,
      ACTION_DRAG_COPY,
      ACTION_DRAG_PREVIEW,
      SHIFT_CTRL, 
      ACTION_PROPS,
      ACTION_COPY,
      ACTION_PASTE,
      ACTION_FIND_FORWARD,
      ACTION_FIND_BACKWARD,
      ACTION_CUT, 
      0,
    XV_KEY_DATA, wno_key,  wno,
    WIN_BIT_GRAVITY, ForgetGravity,
    0);

  create_drop_site(wno, npw) ;	/* create dnd drop site on pw */

  notify_interpose_event_func(npw, pw_event, NOTIFY_SAFE) ;
  notify_interpose_event_func(npw, pw_event, NOTIFY_IMMEDIATE) ;
}


int
fm_file_scroll_height(wno)        /* Set scroll increment */
int wno ;
{
  Xv_Window pw_view ;
  Scrollbar sb ;

  Icon_area_height = Fm.display_mode == VIEW_BY_CONTENT ? 88 : 56;

  if ( Fm.display_mode != VIEW_BY_LIST )
    Scroll_increment = Icon_area_height ;
  else
    Scroll_increment = LIST_HEIGHT ;

  pw_view = xv_get(Fm.file[wno]->canvas, OPENWIN_NTH_VIEW, 0) ;
  if (pw_view != NULL)
  {
    sb = (Scrollbar) xv_get(Fm.file[wno]->canvas,
                            OPENWIN_VERTICAL_SCROLLBAR, pw_view) ;

    if ( sb )
    {
      XV_SET(sb, SCROLL_LINE_HEIGHT, Scroll_increment, 0) ;
      return(1) ;
    }
  }
  FPRINTF(stderr, "filemgr: unable to set scrollbar height\n") ;
  return(0) ;
}


/*
 *  This routine is called when an ascii char is typed in the file pane.
 *  It will try to select files matching the user's input chars.
 */
void
incremental_selection(ec, clear)
Event_Context ec ;
Boolean clear ;
{
  int c ;
  static i, building ;		/* make static to keep around */
  static char buf[32] ;		/* from call to call.         */
  char eoe[16] ;		/* end of expression chars */
  char reg[16] ;		/* regular expression chars */

  if ( clear ) {		/* Clear the search pattern */
    i = 0 ;
    buf[0] = 0 ;
    return ;
  }

  c = event_action(ec->event) ;

/* 
 *  Only search for ascii keys which were released.  This will filter
 *  out keys pressed down and repeating.
 */
  if ( !ec->down ) 
  {

/* 
 * In general, we try to match files on every char typed.  Only when
 * the user is building a regular expression do we wait to match files.
 */
    sprintf(eoe, "%c%c%c", 27, 13, NULL) ;	/* ESC, RETURN */
    sprintf(reg, "%c%c%c", '*', '?', NULL) ;

    if ( strchr(eoe, (int)c) ) {	/* end of expression char found */
      if ( building )
        fm_msg(FALSE, MGET("Matching %s"), buf) ;
      else
        fm_clrmsg();    	/* Clear old message */

      if ( !building || !fm_match_files(ec->wno, buf, FALSE) ) {
        i = 0 ;		/* clear out */
        buf[0] = 0 ;
      }
      building = FALSE ;
    }
    else if ( strchr(reg, (int)c) || /* regular expression char found */
         (c == '.' && buf[i-1] == '*') ) /* period after star found */
    {
      buf[i++] = c ;		/* add char to end */
      buf[i] = NULL ;		/* print without "*" on end */
      fm_msg(FALSE, MGET("Building %s"), buf) ;
      building = TRUE ;
    }
    else {
      buf[i++] = c ;		/* add char to end */
      buf[i++] = '*' ;		/* add '*' to complete regular expression */
      buf[i--] = NULL ;		/*  decr to overwrite the '*' char later */
      fm_msg(FALSE, MGET("Matching %s"), buf) ;
      if ( !fm_match_files(ec->wno, buf, FALSE) ) {
        i = 0 ;			/* clear out */
        buf[0] = 0 ;
      }
      building = FALSE ;
    }
  }
}


/*
 * Proc to handle new dnd drops
 */
void
do_new_dnd_drop(ec)
Event_Context ec ;
{
  Selection_requestor sel ;
  extern Selection_requestor create_seln_requestor() ;
  extern int load_from_dnd() ;
  extern int Catch_key;
  Catch catch;

  sel = create_seln_requestor(ec) ;

/* This is a bogus hack, but it serves a purpose.  Let's check 
   to see if any of the files in any of our active pitches have 
   the destination of the drop as a substring.  If so, then there 
   is a potential cycle, and we want to disallow the drop operation. */

  catch = (Catch) xv_get(sel, XV_KEY_DATA, Catch_key);

/* 
 *  To acknowledge the drop and to associate the rank of the 
 *  source's selection to our requestor selection object, 
 *  we call dnd_decode_drop()  
 */
  if ( dnd_decode_drop(sel, ec->event) != XV_ERROR ) {

    if (catch->destdir && compare_with_plist(catch->destdir)) {
      fm_msg(TRUE, MGET("The source for a drag operation may not be part of the destination.  Operation cancelled."));
      really_stop_dnd(sel, FALSE);
      return;
    }
  
    if (catch->over_file && compare_with_plist(catch->over_file)) {
      fm_msg(TRUE, MGET("The source for a drag operation may not be part of the destination.  Operation cancelled."));
        really_stop_dnd(sel, FALSE);
      return;
    }

    load_from_dnd(sel) ;
  }
  else
    FPRINTF(stderr, EGET("filemgr: %s: dnd drop error"), __FILE__) ;
}


/*
 * Proc to handle panning in file pane
 */

int
do_panning(ec)
Event_Context ec ;
{
  Scrollbar vsb ;
  Xv_window pw_view ;
  int y_delta ;
  static int pcoff, polen, pvlen, y_offset ;

/*
 *  Create the pixmap which is used for folder panning, if we haven't
 *  already done it, and copy the currently visible portion to it.
 */

  if (Fm.panpix == NULL)
  {
    int pixh, pixw, pixx, pixy ;

    fm_set_pan_cursor(Fm.file[ec->wno]->pw, TRUE) ;

    pixw = ((int) xv_get(Fm.file[ec->wno]->canvas, XV_WIDTH)) - SB_SIZE ;
    pixh = ((int) xv_get(Fm.file[ec->wno]->canvas, XV_HEIGHT)) - 2 ;
    fm_make_panpix(pixw, pixh) ;

    pw_view = xv_get(Fm.file[ec->wno]->pw, CANVAS_PAINT_VIEW_WINDOW) ;
    vsb = xv_get(Fm.file[ec->wno]->canvas,
                 OPENWIN_VERTICAL_SCROLLBAR, pw_view) ;

    pixx = 0 ;
    pixy = (int) xv_get(vsb, SCROLLBAR_VIEW_START) * Scroll_increment ;
    fm_pane_to_pixmap(Fm.file[ec->wno]->xid, pixx, pixy) ;

    y_offset = 0 ;
    pcoff = (int) xv_get(vsb, SCROLLBAR_VIEW_START) ;
    polen = (int) xv_get(vsb, SCROLLBAR_OBJECT_LENGTH) ;
    pvlen = (int) xv_get(vsb, SCROLLBAR_VIEW_LENGTH) ;
 
    Fm.TLx = 0 ;
    Fm.TLy = 0 ;
    Fm.BRx = pixw ;
    Fm.BRy = (int) xv_get(vsb, SCROLLBAR_OBJECT_LENGTH) * Scroll_increment ;
  }

  y_delta = ec->y - ec->old_y ;
  y_offset += y_delta ;
       if (y_delta == 0) return ;
  else if (y_delta > 0 && y_offset > 0 && pcoff == 0)
    {
      y_offset -= y_delta ;
      return ;
    }
  else if (y_delta < 0 && y_offset < 0 && (pcoff + pvlen) == polen)
    {
      y_offset -= y_delta ;
      return ;
    }

  Fm.panx1 = Fm.panx2 ;
  Fm.pany1 = Fm.pany2 ;
  Fm.panx2 += 0 ;
  Fm.pany2 += ec->y - ec->old_y ;
  ec->old_x = ec->x ;
  ec->old_y = ec->y ;
  fm_update_pan(Fm.file[ec->wno]->xid) ;
}


/*
 * Proc to handle marquis selection (bounding box) in file pane
 */

int
do_marquis_selection(ec)
Event_Context ec ;
{
  if (!marquis_started)
    {
      marquis_started++ ;
      set_timer(0) ;          /* Turn off interval timer. */
    }

/* Xor (erase) old line */
  fm_draw_rect(ec->wno, ec->start_x, ec->start_y, ec->old_x, ec->old_y) ;

/* draw new line */
  fm_draw_rect(ec->wno, ec->start_x, ec->start_y, ec->x, ec->y) ;
}


/*
 * Create/initialize the event context describing the latest event
 * occurring on the file pane.  This include information about
 * button presses, x & y location, wno, etc.
 */
Event_Context
setup_event_context(canvas, event)
Canvas canvas ;
Event *event ;
{
  static Event_Context ec = NULL ;

  /* create the event context if needed */
  if ( !ec ) 
  {
    ec = (Event_Context)LINT_CAST(malloc(sizeof(Event_Context_Object))) ;
    memset((char *) ec, NULL, sizeof(Event_Context_Object)) ;
    ec->state = CLEAR ;
  }

  if (!event) {
#ifdef DEBUG_EVENT
    printf("setup_event_context: NULL event handle passed\n");
#endif
    return(ec);
  }

  ec->id 	= event_action(event) ;
  ec->meta 	= event_meta_is_down(event) ;
  ec->control 	= event_ctrl_is_down(event) ;
  ec->down 	= event_is_down(event) ;
  ec->wno 	= (int)xv_get(canvas, XV_KEY_DATA, wno_key) ;
  ec->event 	= event ;

  if ( ec->id == ACTION_SELECT || ec->id == ACTION_MENU || 
       ec->id == ACTION_ADJUST || ec->id == LOC_DRAG    ||
       ec->id == ACTION_DRAG_MOVE ||
       ec->id == ACTION_DRAG_COPY ||
       ec->id == ACTION_DRAG_PREVIEW )
  {
    ec->old_x   = ec->x ;
    ec->old_y   = ec->y ;
    ec->x 	= event_x(event) ;
    ec->y 	= event_y(event) ;
  }

/* redefine the event id if it is an ascii or function key press */

  if ( event_is_ascii(event) )
    ec->id = MY_ASCII ;

  if ( event_is_key_left(event) )
    ec->id = MY_FKEY ;

#ifdef DEBUG_EVENT
  printf("event : x=%d, y=%d, old_x=%d, old_y=%d, start_x=%d, start_y=%d\n", 
         ec->x, ec->y, ec->old_x, ec->old_y, ec->start_x, ec->start_y) ;
  printf("        down=%d, meta=%d, control=%d, id=%d, event=%d\n\n", 
         ec->down, ec->meta, ec->control, ec->id, event_action(event)) ;
#endif DEBUG_EVENT

  return(ec) ;
}


/*
 * Select an item on the file pane.
 */

static int
select_item(ec, unique)
Event_Context ec ;
enum select_type unique ;
{
  if ( Fm.tree.selected ) fm_treedeselect() ;

  if ( unique == UNIQUE_SELECTION )
  {
    register File_Pane_Object **curr, **last ;  /* Files array pointers */
    register int i ;

/* deselect all files first, except for item we are over */

    curr = Fm.file[ec->wno]->object ;
    last = Fm.file[ec->wno]->object+Fm.file[ec->wno]->num_objects ;
    for ( i=0; curr < last; curr++, i++)
      if ( (*curr)->selected && *curr != Fm.file[ec->wno]->object[ec->item] )
      {  
        (*curr)->selected = FALSE;
        draw_ith(i, ec->wno);
      }  
  }

/* make sure the item we are over is selected */
 
  if (!Fm.file[ec->wno]->object[ec->item]->selected)
  {
    Fm.file[ec->wno]->object[ec->item]->selected = TRUE ;
    draw_ith(ec->item, ec->wno) ;
  }
  set_pinned_menus() ;
}


/*
 * Select/Unselect an item on the file pane.
 */

static int
toggle_item(ec, unique)
Event_Context ec ;
enum select_type unique ;
{
  if ( Fm.tree.selected ) fm_treedeselect() ;

  if ( unique == UNIQUE_SELECTION )
    fm_filedeselect(ec->wno) ;		/* deselect all files first */
 
  Fm.file[ec->wno]->object[ec->item]->selected = 
    !Fm.file[ec->wno]->object[ec->item]->selected ;

  draw_ith(ec->item, ec->wno) ;
}


/*
 *  Check to see if over an item and its filename.  Sets the 
 *  appropiate fields of the Event Context.  Done here all at once for
 *  efficiency.
 *
 *  XXX -- I lied above about efficiency.  fm_over_item() should be 
 *  rewritten to do this this, rather than call it twice.
 */
Event_Context
check_if_over_item(ec)
Event_Context ec ;
{
  ec->over_item = ec->over_name = FALSE ;
  ec->item = fm_over_item(ec->x, ec->y, OVER_NAME, ec->wno) ;
  if (ec->item != FM_EMPTY)
    {
      ec->over_item = ec->over_name = TRUE ;
    }
  else
    {
      ec->item = fm_over_item(ec->x, ec->y, !OVER_NAME, ec->wno) ;
      if (ec->item != FM_EMPTY)
        ec->over_item = TRUE ;
    }

  return(ec) ;
}


/*
 *  User dropped an item over the root window -- start it up using its
 *  defined OPEN method.
 */
void
open_item(ec, dnd_object)
Event_Context ec ;
Dnd dnd_object ;
{
  extern int Pitch_key ;
  Pitch p = (Pitch)xv_get(dnd_object, XV_KEY_DATA, Pitch_key) ;
  int i, x, y ;
  int sh, sw ;          /* Screen width and height. */

  Window root, child ;
  int rx, ry, wx, wy ;
  unsigned int kbut ;

#define  FDR_OFF  40    /* Folder stagger offset. */

  if ( !p->files )
  {
    fm_msg(TRUE, EGET("Unable to get dnd selections") ) ;
    return ;
  }

  sw = DisplayWidth(Fm.display,  DefaultScreen(Fm.display)) ;
  sh = DisplayHeight(Fm.display, DefaultScreen(Fm.display)) ;

/* Get the current X/Y location of the pointer, and fudge it into the event. */

  XQueryPointer(Fm.display, Fm.file[0]->xid,
                &root, &child, &rx, &ry, &wx, &wy, &kbut) ;
  ec->x = rx ;
  ec->y = ry ;

  for (i = 0; i < p->num_items && !Fm.stopped; i++)
  {

/*  If we are dropping multiple objects onto the desktop, then we need to
 *  stagger them. If it looks like we're going off the screen, then don't
 *  increment, just dump one on top of the other.
 */

    x = ((ec->x + (i * FDR_OFF)) < sw) ? (ec->x + (i * FDR_OFF)) : ec->x ;
    y = ((ec->y + (i * FDR_OFF)) < sh) ? (ec->y + (i * FDR_OFF)) : ec->y ;

    if ( p->files[i].index == FT_UNCHECKED )
/* 
 * tree folder  has been dropped -- open subframe
 */
      fm_new_folder_window("", p->files[i].name, x, y) ;
    else
/*
 *  open file in window[wno] at pos x, y, 1-copy only, using default
 *  open method, using subframes, no editor, no args.
 */
      open_object(Fm.file[p->files[i].wno]->object[p->files[i].index],
                  (char *) Fm.file[p->files[i].wno]->path,
                  p->files[i].wno, x, y, NULL, TRUE, FALSE, FALSE) ;
  }
}
 

/*
 * Start up a dnd drag using the new selection/dnd service package.
 */
void
start_dnd(ec)
Event_Context ec ;
{
  Dnd dnd_object ;
  Boolean clean_now = TRUE ;	/* clean up dnd object immediately? */
  extern Dnd create_dnd_object() ;
  extern void destroy_dnd_object() ;
  extern Boolean Show_dnd_error ;	/* XXX kludge variable */

  dnd_object = create_dnd_object(ec) ;

  if ( !dnd_object )
    return ;

  switch( dnd_send_drop(dnd_object) )
  {
  case XV_OK:
    clean_now = FALSE ;
    break;
  case DND_ROOT:
    open_item(ec, dnd_object) ;
    break;
  case DND_TIMEOUT:
    if ( Show_dnd_error )
      fm_msg(TRUE, EGET("Drag and Drop: Timed Out") );
    break;
  case DND_ILLEGAL_TARGET:
    fm_msg(TRUE, EGET("Drag and Drop: Illegal Target") );
    break;
  case DND_SELECTION:
    fm_msg(TRUE, EGET("Drag and Drop: Bad Selection") );
    break;
  case XV_ERROR:
    fm_msg(TRUE, EGET("Drag and Drop: Failed") );
    break;
  }

  if ( clean_now )
    destroy_dnd_object( dnd_object ) ;
}


/*
 * Sets the current state of the event, and cleans up any previous
 * states which were in the middle of doing something.
 */
int
set_event_state(ec, newstate)
Event_Context ec ;
enum state_type newstate ;
{
/*  A folder repaint may cause the rename op to stop -- correct the
 *  event context in this case.
 */
  if ( !Renaming && ec->state == RENAMING )
    ec->state = CLEAR ;

  if ( newstate == ec->state )
    return ;	/* no change */

#ifdef DEBUG_EVENT
  switch( newstate )
  {
    case MAYBE_DRAG : 	 puts("MAYBE_DRAG state") ; break ;
    case MAYBE_PAN :	 puts("MAYBE_PAN state") ; break ;
    case MAYBE_MARQUIS : puts("MAYBE_MARQUIS state") ; break ;
    case PAN :		 puts("PAN state") ; break ;
    case MARQUIS :	 puts("MARQUIS state") ; break ;
    case CLEAR :	 puts("CLEAR state") ; break ;
    case INCR_SEL :	 puts("INCR_SEL state") ; break ;
    case RENAMING :	 puts("RENAMING state") ; break ;
    case RESIZING :	 puts("RESIZING state") ; break ;
    case DND_OVER_ITEM : puts("DND_OVER_ITEM state") ; break ;
    case OPENING : 	 puts("OPENING state") ; break ;
  }
#endif DEBUG_EVENT

  switch( ec->state )
  {
    case PAN :
    case CLEAR :
    case MAYBE_DRAG :
    case MAYBE_PAN :
    case MAYBE_MARQUIS :
    case DND_OVER_ITEM :
      fm_clrmsg() ;
      break ;

    case MARQUIS :
      if ( newstate == MAYBE_MARQUIS ) {
        finish_marquis_selection(ec) ;		/* erase box */
        ec->start_x = ec->old_x = ec->x ; 	/* record starting x */
        ec->start_y = ec->old_x = ec->y ;	/* and y position */
      }
      break ;

    case INCR_SEL :
      incremental_selection(ec, CLEAR_SEL) ;	/* clear incr search */
      break ;

    case RENAMING :
      stop_rename() ;
      break ;

    case OPENING :
      /* do not clear the opening message */
      break ;

  }

/*  The state machine does not know if the user is renaming a NewFolder
 *  or NewDocument, so check the global boolean Renaming. If
 *  Renaming, then stop it.
 */
  if ( Renaming && ec->state != RENAMING )
    stop_rename() ;
  
  ec->state = newstate ;
}


/*
 *  KLUDGE:  XView will not send a repaint event to the canvas when
 *  resizing the view smaller, even though ForgetGravity is set.  
 *  Return TRUE if the resize will probably not trigger a repaint.
 */
Boolean
another_messed_up_resize(ec)
Event_Context ec ;
{
  static int old_w, old_h ;	/* old width and height */ 
  int w, h ;			/* current width and height */
  Rect *currp ;
  Boolean screwed = FALSE ;

  currp = (Rect *) xv_get(Fm.file[ec->wno]->canvas, WIN_RECT) ;
  w = currp->r_width ;
  h = currp->r_height ;

  if ( w < old_w && h < old_h )
    screwed = TRUE ;

  old_w = w ;
  old_h = h ;
  return(screwed) ;
}


/* 
 * Event interpose proc for the canvas paint window
 */
static Notify_value
pw_event(pw, event, arg, type)
Xv_window 	  pw;
register Event 	 *event;
Notify_arg 	  arg;
Notify_event_type type;
{
  int wno = (int)xv_get(pw, XV_KEY_DATA, wno_key) ;

/* save the paint window and its XID, then call canvas event proc */

  Fm.file[wno]->pw = pw ;
  Fm.file[wno]->xid = (Drawable) xv_get(pw, XV_XID) ;

  return( folder_event(pw, event, arg, type) );
}


/*
 * Return if a valid dnd target (for highlighting)
 */
Boolean
is_dnd_target(fpo)
File_Pane_Object *fpo ;
{
  char *get_drop_method() ;

/* This is a flawed approach to handle dropping an item on another
 * item.  We would like to allow the dropped object to be coverted
 * to something the recipient will understand.  However, this means
 * we have to identify what is being dropped, which seems almost
 * impossible with the current dnd solution.  So this is used to
 * implement only half the solution, that is we will setup and get
 * a drop method filter from the CE, but leave the dropped object
 * identification for later.
 */

  /* A valid dnd target can be a directory or anything with a 
   * drop method defined in the CE.
   */
  if ( fpo->type == FT_DIR )
    return TRUE ;
  else if ( get_drop_method(fpo) != NULL )
    return TRUE ;

  return FALSE ;
}


/* 
 * Event proc for BOTH the canvas and its pixwin.
 */
Notify_value
folder_event(canvas, event, arg, typ)    /* Process canvas events */
  Canvas canvas;
  register Event *event;
  Notify_arg arg;
  Notify_event_type typ;
{
  Event_Context ec ;

/* create/initialize event context */
  ec = setup_event_context(canvas, event) ;

/* change to the directory if not there already */
  fm_chdir(ec->wno);

  switch( ec->id )
  {
  case MY_ASCII :		/* user pressed an ascii key */
    set_event_state(ec, INCR_SEL) ;	
    /* select files with input chars */
    incremental_selection(ec, !CLEAR_SEL) ;
    break ;

  case MY_FKEY :		/* user pressed a function key */
    /* if incr. searching when a func. key is pressed, stop search */
    if ( ec->state == INCR_SEL ) set_event_state(ec, CLEAR) ;	
    if ( ec->down )
      fm_check_keys(event);
    break ;

  case WIN_RESIZE :		/* window resized */
    resize_window_drop_sites(ec->wno) ;

    if (ec->wno == FM_WIN)
      ds_resize_text_item(Fm.panel, Path_item) ;

    if ( another_messed_up_resize(ec) )
      fm_display_folder( FM_STYLE_FOLDER, ec->wno ) ; /* redisplay folder */
    break ;

  case ACTION_DRAG_COPY :	/* new style dnd drop event */
  case ACTION_DRAG_MOVE :	/* new style dnd drop event */
    do_new_dnd_drop(ec) ;
    if (Fm.interval_timer_off == TRUE)
      {
        Fm.interval_timer_off = FALSE ;
        set_timer(Fm.interval) ;
      }
    break ;

  case ACTION_DRAG_PREVIEW :	/* new style dnd preview events */
    if (event_id(event) == LOC_WINENTER)
      {
        Fm.interval_timer_off = TRUE ;
        set_timer(0) ;
      }
    else if (event_id(event) == LOC_WINEXIT)
      {
        Fm.interval_timer_off = FALSE ;
        set_timer(Fm.interval) ;
        if (ec->state == DND_OVER_ITEM)
          {

/* Clear the old image */

            set_event_state(ec, CLEAR) ;
            draw_ith(ec->old_item, ec->wno) ; 
          }
      }
    else if ( event_id(event) == LOC_DRAG )
    {
      ec = check_if_over_item(ec) ;
      if ( ec->state == DND_OVER_ITEM )
      {
        if ( !ec->over_item || ec->old_item != ec->item )
        {
          /* clear the old image */
          set_event_state(ec, CLEAR) ;
          draw_ith(ec->old_item, ec->wno) ; 
        }
      }
      else
      {
        if ( ec->over_item && !ec->over_name &&
             is_dnd_target(Fm.file[ec->wno]->object[ec->item]) )
        {
          /* invert the image to show we are over it */
          set_event_state(ec, DND_OVER_ITEM) ;
          fm_msg(FALSE, MGET("Over %s"), 
                 Fm.file[ec->wno]->object[ec->item]->name) ;
          reverse_ith(ec->item, ec->wno) ; 
          ec->old_item = ec->item ;
        }
      }
    }
    break ;

  case ACTION_DRAG_LOAD :	/* old style dnd drop event */
    fm_msg(TRUE, EGET("Old style drag and drop events are not supported\n")) ;
    break ;

  case ACTION_MENU :
    if ( ec->state == MARQUIS ) {
      set_event_state(ec, CLEAR) ;
      finish_marquis_selection(ec) ;		/* erase box */
    }
    file_pane_menu(canvas, event, ec->wno) ;  /* show/hide floating menu */
    break ;

  case ACTION_ADJUST :
    ec = check_if_over_item(ec) ;
    if ( ec->down )
    {
      if ( ec->meta )
      {
        set_event_state(ec, MAYBE_PAN) ;
        ec->start_x = ec->old_x = ec->x ;
        ec->start_y = ec->old_y = ec->y ;
      }
      else if ( ec->over_item )
      {
        /* select on down stroke */
        toggle_item(ec, EXTEND_SELECTION) ;
        ec->old_item = ec->item ;
      }
      else
      {
        set_event_state(ec, MAYBE_MARQUIS) ;
        ec->start_x = ec->old_x = ec->x ;
        ec->start_y = ec->old_y = ec->y ;
      }
      ec->old_sec = 0 ;		/* clear the possible double-click */
      ec->old_usec = 0 ;	/* clear the possible double-click */
    }
    else /* key is up */
    {
      if ( ec->state == MARQUIS )
        finish_marquis_selection(ec) ;
      else if ( ec->state == PAN )
        finish_panning(ec) ;

      /* set/clear file info popup if showing */
      if ( Fm.fprops_showing )
        file_info_popup((Menu) NULL, (Menu_item) NULL) ;

      set_event_state(ec, CLEAR) ;
    }
    break ;

  case ACTION_SELECT :
    if (Fm.interval_timer_off == TRUE)
      {
        Fm.interval_timer_off = FALSE ;
        set_timer(Fm.interval) ;
      }
    ec = check_if_over_item(ec) ;
    if ( ec->down )
    {
      if ( ec->meta )
        set_event_state(ec, MAYBE_PAN) ;
      else if ( ec->over_item )
      {
        set_event_state(ec, MAYBE_DRAG) ;
        ec->sec = event->ie_time.tv_sec ;
        ec->usec = event->ie_time.tv_usec ;
        if ( !ec->over_name && 
              ec->item == ec->old_item && 
             fm_is_double_click(ec->old_sec, ec->old_usec,
                                ec->sec, ec->usec,
                                ec->old_x, ec->old_y, ec->x, ec->y))
        {
          set_event_state(ec, OPENING) ;

/*  Open double-clicked file in window[wno] at pos x,y, using default open
 *  method, no subframes, no editor, no args.
 */

          open_files(ec->wno, ec->x, ec->y, NULL, FALSE, FALSE, FALSE) ;

          ec->old_sec = 0 ;	/* clear the double-click */
          ec->old_usec = 0 ;
        }
        else if (!Fm.file[ec->wno]->object[ec->item]->selected)
        {
/* If not selected, then make a unique selection, else maybe a drag */
          ec->old_sec = ec->sec ;	/* setup double-click */
          ec->old_usec = ec->usec ;
          select_item(ec, UNIQUE_SELECTION) ;
        }
        else
        {
          ec->old_sec = ec->sec ;	/* setup double-click */
          ec->old_usec = ec->usec ;
        }

        ec->old_item = ec->item ;
      }
      else
      {
        set_event_state(ec, MAYBE_MARQUIS) ;
        ec->old_sec = 0 ;			/* clear the double-click */
        ec->old_usec = 0 ;
        fm_treedeselect();      		/* deselect tree items */
        fm_filedeselect(ec->wno) ;		/* deselect all files */
        set_pinned_menus() ;
      }

      ec->start_x = ec->old_x = ec->x ;	/* record starting x & y position */
      ec->start_y = ec->old_x = ec->y ;
    }
    else /* key is up */
    {
      if ( ec->state == MARQUIS )
        finish_marquis_selection(ec) ;
      else if ( ec->state == PAN )
        finish_panning(ec) ;
      else if ( ec->state == MAYBE_DRAG )
      {
        fm_filedeselect(ALL_WINDOWS) ;          /* deselect all files */
        if ( ec->over_item )
          /* user did not drag -- make sure to deselect other files now */
          select_item(ec, UNIQUE_SELECTION) ;

        if ( ec->over_name )
        {
          set_event_state(ec, RENAMING) ;
          fm_rename(ec->wno, ec->item) ;
          ec->old_sec = 0 ;	/* clear the double-click */
          ec->old_usec = 0 ;
        }
      }

      /* set/clear file info popup if showing */
      if ( Fm.fprops_showing )
        file_info_popup((Menu) NULL, (Menu_item) NULL) ;

      if ( ec->state != RENAMING )
        set_event_state(ec, CLEAR) ;
    }
    break ;

  case LOC_DRAG :
    if ( ec->state == MAYBE_PAN || ec->state == PAN ) 
    {
      set_event_state(ec, PAN) ;
      do_panning(ec) ;
    }
    else if ( ec->state == MAYBE_MARQUIS || ec->state == MARQUIS )
    {
      set_event_state(ec, MARQUIS) ;
      do_marquis_selection(ec) ;
    }
    else if ( ec->state == MAYBE_DRAG )
    {
      if ( abs(ec->x - ec->start_x) > THRESHOLD ||
           abs(ec->y - ec->start_y) > THRESHOLD )
      {
        set_event_state(ec, CLEAR) ;
        start_dnd(ec) ;
      }
    }
    break ;

  case LOC_WINENTER : if (Fm.interval_timer_off == TRUE)
                        {
                          Fm.interval_timer_off = FALSE ;
                          set_timer(Fm.interval) ;
                        }
                      break ;
  default :
    break ;

  } /* switch */
 
  return(notify_next_event_func(canvas, (Notify_event) event, arg, typ));
}
 

int
fm_display_folder(mode, wno)
  BYTE mode;        /* Build, style change, display? */
  int wno;
{
  Scrollbar vsb ;
  Xv_Window pw_view ;
  register File_Pane_Object **f_p, **nf_p, **l_p;  /* Files array pointers */
  time_t mtime;       /* Change date on folder */

  if (Renaming && wno == Rename_wno) stop_rename() ;

  if (mode == FM_NEW_FOLDER)
    {
      pw_view = xv_get(Fm.file[wno]->pw, CANVAS_PAINT_VIEW_WINDOW) ;
      vsb = xv_get(Fm.file[wno]->canvas, OPENWIN_VERTICAL_SCROLLBAR, pw_view) ;
      if ((int) xv_get(vsb, SCROLLBAR_VIEW_START))
        scrollbar_scroll_to(vsb, 0);
    }

  if (mode == FM_BUILD_FOLDER || mode == FM_NEW_FOLDER)
  {
    build_folder(&mtime, &Widest_name[wno], wno);
    Fm.mtime[wno] = mtime;
    if (strcmp((char *) Fm.file[wno]->path, "/net") == 0)
      Fm.sortby = 0;
    l_p = Fm.file[wno]->object + Fm.file[wno]->num_objects ;
    for (f_p = Fm.file[wno]->object; f_p < l_p; f_p++)
    {
      (*f_p)->selected = FALSE;

/* An alphabetic sort doesn't need stat()ed files */

      if (Fm.sortby != SORT_BY_NAME)
        my_stat((char *) Fm.file[wno]->path, f_p);
    }
    qsort((char *) Fm.file[wno]->object, Fm.file[wno]->num_objects, 
        sizeof(File_Pane_Object *), Compare_fn[Fm.sortby]);
    if (Fm.file[wno]->num_objects &&
        Fm.file[wno]->object[0]->type == FT_UNCHECKED &&
        strcmp((char *) Fm.file[wno]->path, "/net") &&
        Fm.sortby == SORT_BY_NAME &&
        Fm.display_mode != VIEW_BY_LIST &&
        Fm.display_mode != VIEW_BY_CONTENT)
    {
      /* Stat the first screenload of files for apparent speed */
      l_p = (Fm.file[wno]->num_objects > 20 && !Fm.check_all) ?
          Fm.file[wno]->object + 20 :
          Fm.file[wno]->object + Fm.file[wno]->num_objects ;
      for (f_p = Fm.file[wno]->object; f_p < l_p; f_p++)
        my_stat((char *) Fm.file[wno]->path, f_p) ;
    }
  }
  else if (mode <= FM_STYLE_FOLDER)
  {
    l_p = Fm.file[wno]->object + Fm.file[wno]->num_objects ;
    for (f_p = Fm.file[wno]->object; f_p < l_p; f_p++)
      (*f_p)->selected = FALSE;
       
    /* Sort files */
    qsort((char *) Fm.file[wno]->object, Fm.file[wno]->num_objects, 
      sizeof(File_Pane_Object *), Compare_fn[Fm.sortby]);
  }    
  else if (mode == FM_SMALLER_FOLDER)
  {
    /*
     * Remove folders marked for deletion by squeezing array.
     * Keep track of largest string width.
     */
    Widest_name[wno]= ( Fm.display_mode != VIEW_BY_LIST ?
                        GLYPH_WIDTH : 0 ) ;

    l_p = Fm.file[wno]->object + Fm.file[wno]->num_objects ;
    for (f_p = Fm.file[wno]->object; f_p < l_p; )
    {
      if ((*f_p)->mtime == 1) 
      {
        free((*f_p)->name);
        if ((*f_p)->image)
        {
          XFreePixmap(Fm.display, (Pixmap)(*f_p)->image);
          (*f_p)->image = NULL ;
        }
        nf_p = f_p;
        Fm.file[wno]->num_objects-- ;
        l_p = Fm.file[wno]->object + Fm.file[wno]->num_objects ;
        while (nf_p < l_p) 
        {
          **nf_p = **(nf_p+1);
          nf_p++;
        }
      }
      else
      {
        if ((*f_p)->width > Widest_name[wno])
          Widest_name[wno] = (*f_p)->width;
        f_p++;
      }
    }
    Set_canvas_height = FALSE;
    Fm.mtime[wno] = time((time_t *)0);
  }
 
  CANVAS_EACH_PAINT_WINDOW(Fm.file[wno]->canvas, pw_view)
    display_folder(Fm.file[wno]->canvas, pw_view,
                   Fm.display, (Xv_Window) 0, (Xv_xrectlist *)0);
  CANVAS_END_EACH

  if ( wno == WASTE )
    (void)set_waste_icon() ;

  /* Don't resize canvas when files are deleted */
  if (mode == FM_SMALLER_FOLDER)
    Set_canvas_height = TRUE;
 
  set_pinned_menus() ;		/* highlight/grayout button menus */
}      


/* 
 * Redisplay all folders which are viewing a given path.
 */
void
display_all_folders(mode, path)
BYTE mode;        /* Build, style change, display? */
char *path ;
{
  int wno ;

  for (wno = 0; wno < Fm.num_win; wno++)
  {
/* The wastebasket, diskette, etc. may not be around when this is
 * called, so make sure path exists before checking.
 */
    if (Fm.file[wno]->path && EQUAL((char *) Fm.file[wno]->path, path))
      fm_display_folder(mode, wno) ;
  }
}


#ifdef DEBUG
static int saved_repaints = 0;
static int last_saved_repaints = 0;
#endif

XRectangle
compress_damage(display, xid, xrects)
    Display    *display;
    Xv_Window      xid;
    Xv_xrectlist *xrects;
{
    XEvent ev;
    XRectangle *xr = xrects->rect_array;
    XRectangle  clip;

    int         i;
    int         minx = xr->x;
    int         miny = xr->y;
    int         maxx = minx + xr->width;
    int         maxy = miny + xr->height;

    /* look through this expose event building the bbox */
    for (i = 1, xr++; i < xrects->count; i++, xr++) {
  if (xr->x < minx)
      minx = xr->x;
  if (xr->y < miny)
      miny = xr->y;
  if ((int) (xr->x + xr->width) > maxx)
      maxx = xr->x + xr->width;
  if ((int) (xr->y + xr->height) > maxy)
      maxy = xr->y + xr->height;
    }

    XSync(display, 0);
    /* look through pending expose events building the bbox */
    while (XPending(display) && (XPeekEvent(display, &ev),
       (ev.type == Expose && ev.xany.window == xid))) {
  XNextEvent(display, &ev);
  if (ev.xexpose.x < minx)
      minx = ev.xexpose.x;
  if (ev.xexpose.y < miny)
      miny = ev.xexpose.y;
  if ((int) (ev.xexpose.x + ev.xexpose.width) > maxx)
      maxx = ev.xexpose.x + ev.xexpose.width;
  if ((int) (ev.xexpose.y + ev.xexpose.height) > maxy)
      maxy = ev.xexpose.y + ev.xexpose.height;
#ifdef DEBUG
  ++saved_repaints;
#endif
    }
#ifdef DEBUG
    if (saved_repaints - last_saved_repaints > 8) {
      fprintf(stderr,  EGET("%d saved repaints this expose, %d total\n"),
                       saved_repaints - last_saved_repaints, saved_repaints) ;
    }
    last_saved_repaints = saved_repaints;
#endif

    /* confine drawing to the extent of the damage */
    clip.x = minx;
    clip.y = miny;
    clip.width = maxx - minx;
    clip.height = maxy - miny;
    return (clip);
}


/*  If this rect is different from the stored one for this window, save the
 *  new one, and use as the basis for recreating the drop sites for this
 *  window.
 */

static void
check_viewable_rect(r, wno)
Rect *r ;
int wno ;
{
  if (r == NULL) return ;
  if (r->r_left   != Fm.file[wno]->r.r_left  ||
      r->r_top    != Fm.file[wno]->r.r_top   ||
      r->r_width  != Fm.file[wno]->r.r_width ||
      r->r_height != Fm.file[wno]->r.r_height)
    {
      Fm.file[wno]->r.r_left   = r->r_left ;
      Fm.file[wno]->r.r_top    = r->r_top ;
      Fm.file[wno]->r.r_width  = r->r_width ;
      Fm.file[wno]->r.r_height = r->r_height ;
      resize_window_drop_sites(wno) ;
    }
}


/* 
 * Repaint Proc - displays files in a given folder
 */
static int
display_folder(canvas, pw, display, xid, xrects)
  Canvas canvas;        /* Canvas handle */
  Xv_Window pw;        /* Pixwin/Paint window */
  Display *display;      /* server connection */
  Xv_Window xid;        /* X11 window handle */
  Xv_xrectlist *xrects;      /* damage rectlist */
{
  Rect *r;        /* Canvas dimensions */
  static int wwidth=0;
  int w, wno;
  static int display_icon(), repaint_by_content() ;

  if (Fm.dont_paint)
    return;

  /* XView only: If window width changes; repaint entire window */
  w = (int)xv_get(canvas, WIN_WIDTH);
  if (w != wwidth)
  {
    xrects = NULL;
    wwidth = w;
  }

  if (Fm.panning)    /* Force a clear screen and repaint if we're panning. */
    {
      xrects = NULL ;
      Fm.panning = FALSE ;
    }

  if (xrects) {
    XRectangle xr;
    xr = compress_damage(display, xid, xrects);
    XSetClipRectangles(display, Fm.gcs.image, 0, 0, &xr, 1, Unsorted);
    XSetClipRectangles(display, Fm.gcs.ftext, 0, 0, &xr, 1, Unsorted);
    r = (Rect *)&xr;
  } else {
    Drawable fxid;

    /* If null, the area is the entire window */
    r = (Rect *)xv_get(canvas, CANVAS_VIEWABLE_RECT, pw);
    fxid = (Drawable) xv_get(pw, XV_XID);
    XClearArea(display, fxid,
      r->r_left, r->r_top, r->r_width, r->r_height, FALSE);
  }

  /* find window number */
  wno = (int)xv_get(canvas, XV_KEY_DATA, wno_key) ;

  if (Fm.file[wno]->num_objects)
  {
    if ( Fm.display_mode == VIEW_BY_LIST && Fm.listopts )
      display_list(pw, r, wno) ;
    else if ( Fm.display_mode == VIEW_BY_CONTENT )
      repaint_by_content(pw, r, wno) ;
    else
      display_icon(pw, r, wno);
  }

  XSetClipMask(display, Fm.gcs.image, (Pixmap)None);
  XSetClipMask(display, Fm.gcs.ftext, (Pixmap)None);
}



/*ARGSUSED*/
static int
display_list(pw, r, wno)  /* List style with 1 or more List option */
  register Xv_Window pw;    /* Paint window */
  register Rect *r;       /* Repaint area */
  register int wno;
{
  register int i, j;      /* Indeces */
  register int x, y;      /* Coordinates */
  int k, l;
  register File_Pane_Object **curr, **last;  /* Files array pointers */
  char buffer[256];
  char *b_p;
  struct stat sbuf;
  time_t now, sixmonthsago, onehourfromnow;
  extern char *fio_get_name(), *fio_get_group();

  check_viewable_rect(r, wno) ;
  if (Set_canvas_height)
  {
    /* Ensure that the canvas height corresponds to the number of
     * files in this folder.  Then the scrollbar will reflect the
     * correct visible portion.
     */
    i = set_canvas_height((Fm.file[wno]->num_objects+1) * LIST_HEIGHT, wno) ;
    if (i) return;
  }
 
  if ( LIST_SHOW(LS_DATE) )
  {
    /* Allow for formatting the date sensibly... */
 
    now = time((time_t *)0);
    sixmonthsago = now - SIX_MONTHS_IN_SECS;
    onehourfromnow = now + HOUR_IN_SECS;
  }
 
  l = strlen((char *) Fm.file[wno]->path) ;
  j = r->r_top/LIST_HEIGHT;
  y = (j + 1) * LIST_HEIGHT - 2 ;
 
  curr = &Fm.file[wno]->object[j] ;
  j = r->r_height/LIST_HEIGHT;
  j++;        /* One extra */

  for (last = Fm.file[wno]->object + Fm.file[wno]->num_objects, 
       i=0; curr < last && i<j; curr++,i++)
  {
    if ((*curr)->nlink == 0 || (*curr)->type == FT_UNCHECKED)
      my_stat((char *) Fm.file[wno]->path, curr) ;
    x = MARGIN;
 
    draw_list_icon(wno, x, y-15, *curr) ; 
 
    x += LIST_HEIGHT;
    if ( LIST_SHOW(LS_PERMS) )
    {
      b_p = buffer;
      *b_p++ = (*curr)->type == FT_DIR ? 'd' : '-';
      b_p = (char *) fmtmode((WCHAR *) b_p, (int)(*curr)->mode);
      *b_p = NULL;
      file_text(wno, x, y, buffer);
      x += Fm.filev.font_size.x*Permission_width[Fm.fixed_font];
    }

    if ( LIST_SHOW(LS_LINKS) )
    {
      SPRINTF((char *) buffer, "%3d", (*curr)->nlink);
      file_text(wno, x, y, buffer);
      x += Fm.filev.font_size.x*Link_width[Fm.fixed_font];
    }
  
    if ( LIST_SHOW(LS_OWNER) )
    {
      if ((b_p = fio_get_name((*curr)->uid)) == 0)
      {
        SPRINTF((char *) buffer, "%d", (*curr)->uid);
        b_p = buffer;
      }
  
      file_text(wno, x, y, b_p);
      x += Fm.filev.font_size.x*Owner_width[Fm.fixed_font];
    }

    if ( LIST_SHOW(LS_GROUP) )
    {
      if ((b_p = fio_get_group((*curr)->gid)) == 0)
      {
        SPRINTF((char *) buffer, "%d", (*curr)->gid);
        b_p = buffer;
      }

      file_text(wno, x, y, b_p);
      x += Fm.filev.font_size.x*Group_width[Fm.fixed_font];
    }

    if ( LIST_SHOW(LS_SIZE) )
    {
      SPRINTF((char *) buffer, "%-8ld", (*curr)->size);
      file_text(wno, x, y, buffer);
      x += Fm.filev.font_size.x*Size_width[Fm.fixed_font];
    }

    if ( LIST_SHOW(LS_DATE) )
    {
      b_p = make_time(&((*curr)->mtime)) ;

      if ( (*curr)->mtime < sixmonthsago || 
       (*curr)->mtime > onehourfromnow )
        SPRINTF((char *) buffer,"%-7.7s%-4.4s", b_p+4, b_p+20);
      else
        SPRINTF((char *) buffer,"%-12.12s", b_p+4);

      file_text(wno, x, y, buffer);
      x += Fm.filev.font_size.x*Date_width[Fm.fixed_font];
    }
 
    (*curr)->x = x;
    file_text(wno, x, y, (char *) (*curr)->name);
 
    /* Display symbolic link (if any) */
    b_p = (char *) Fm.file[wno]->path ;
    b_p[l++] = '/';
    STRCPY((char *) b_p+l, (char *) (*curr)->name);
  
    if ((lstat(b_p, &sbuf) == 0) && (sbuf.st_mode & S_IFMT) == S_IFLNK)
    {
      STRCPY((char *) buffer, " -> ");
  
      if ((k=readlink(b_p, &buffer[4], sizeof(buffer))) != -1)
      buffer[4+k] = NULL;
      else
      STRCPY((char *) &buffer[4], "nowhere");
  
      x += fm_strlen((char *) (*curr)->name);
      file_text(wno, x, y, buffer);
    }
  
    l--;
    b_p[l] = NULL;
    
    y += LIST_HEIGHT;
  }
}
 

/*ARGSUSED*/
static int
display_icon(pw, r, wno)
Xv_Window pw ;
Rect *r ;
int wno ;
{
  Boolean is2long ;        /* Set if filename too wide. */
  int i, j ;               /* Indices */
  int x, y ;               /* Coordinates */
  int h ;                  /* Height of icon */
  int w ;                  /* Name width */
  int limit ;
  int lines ;              /* Number of lines of icons. */
  char c, c1 ;
  WCHAR *p ;
  int widest ;             /* For names widest than window */
  int startx ;             /* Where to start display */
  int incx ;               /* Increment, max x coord */
  File_Pane_Object **f_p, **l_p ;   /* Files array pointers */
  int win_width ;
  int xval, yval ;         /* Current row/col displacement into file array. */
  int x_disp, y_disp ;     /* Row/column displacements in file array. */
  int sb_wid ;

  check_viewable_rect(r, wno) ;

/*  Display_icon is used to display filemgr icons in "icon" mode, and in
 *  "list" mode when there are no list options. Icons can be displayed by
 *  row or by column. One of the parameters to this routine is a rect
 *  structure denoting the area that needs to be redrawn. This is used to
 *  work out the start position in the file array for this window and the
 *  row/column offsets to the next file (depending upon whether the display
 *  is by row or columns.
 */

  widest = Widest_name[wno] ;     /* Cannot be wider than screen width */

  i = Fm.num_file_chars * Fm.filev.font_size.x ;
  if ( widest > i ) widest = i ;

  sb_wid = sb_width(Fm.file[wno]->canvas) ;
  win_width = (int) xv_get(Fm.file[wno]->canvas, WIN_WIDTH) - sb_wid ;
  
  if (widest > win_width) widest = win_width - (GLYPH_WIDTH >> 3) ;

/* Collect increments, starting positions, etc... */

  if (Fm.display_mode != VIEW_BY_LIST)
    Incx[wno] = incx = widest + (GLYPH_WIDTH >> 3) ;
  else Incx[wno] = incx = widest + LIST_HEIGHT + (GLYPH_WIDTH >> 3) ;
 
/* Must be at least one file per line */

  if ((Maxfilesperline[wno] = win_width / incx) == 0)
    Maxfilesperline[wno] = 1 ;
 
  startx = win_width % incx / 2 ;   /* Make left and right margins the same */
 
  if ( Fm.display_mode != VIEW_BY_LIST )
    {

/* Icons should be centered over text... */

      if (GLYPH_WIDTH < widest) startx += (widest >> 1) - (GLYPH_WIDTH >> 1) ;

      h = Icon_area_height ;        /* Canvas height */
      lines = Fm.file[wno]->num_objects / Maxfilesperline[wno] ;
      if (lines * Maxfilesperline[wno] != Fm.file[wno]->num_objects) lines++ ;
      i = h * lines + TOP_MARGIN ;

      j = (r->r_top-TOP_MARGIN) / h ;   /* Starting positions */

      if (j < 0) j = 0 ;        /* Portion of previous line may be visible */

      y = j * h + TOP_MARGIN ;

      if (Fm.dispdir == FM_DISP_BY_ROWS) j *= Maxfilesperline[wno] ;
    }
  else                          /* Display list icons. */
    {  
      h = LIST_HEIGHT ;         /* Mini-icon height */
      lines = Fm.file[wno]->num_objects / Maxfilesperline[wno] ;
      if (lines * Maxfilesperline[wno] != Fm.file[wno]->num_objects) lines++ ;
      i = h * lines + TOP_MARGIN ;

      j = r->r_top / h ;        /* Starting positions */

      if (j) j-- ;              /* Portion of previous line may be visible. */

      y = (j + 1) * h ;

      if (Fm.dispdir == FM_DISP_BY_ROWS) j *= Maxfilesperline[wno] ;
    }
 
/* Make canvas height correspond to folder size */

  if (Set_canvas_height)
    if (set_canvas_height(i, wno)) return ; ;
 
  Startx[wno] = startx ;
  Maxfilespercol[wno] = Fm.file[wno]->num_objects / Maxfilesperline[wno] ;
  if ((Maxfilespercol[wno] * Maxfilesperline[wno]) != Fm.file[wno]->num_objects)
    Maxfilespercol[wno]++ ;

  l_p = Fm.file[wno]->object + Fm.file[wno]->num_objects  ;  /* Last icon. */

  if (Fm.dispdir == FM_DISP_BY_ROWS)      /* Display by rows. */
    {
      x_disp = 1 ;
      y_disp = Maxfilesperline[wno] ;
    }
  else                                    /* Display by columns. */
    {
      x_disp = Maxfilespercol[wno] ;
      y_disp = 1 ;
    }

  limit = r->r_top + r->r_height + LIST_HEIGHT ;
  for (yval = 0; yval < (Maxfilespercol[wno] * y_disp); yval += y_disp)
    {
      f_p = Fm.file[wno]->object + j + yval ;
      if (f_p >= l_p) return ;
      if (Fm.dispdir == FM_DISP_BY_COLS && (j+yval) >= Maxfilespercol[wno])
        return ;
      x = startx ;

      for (xval = 0; xval < Maxfilesperline[wno]; xval++)
        {
          if (f_p >= l_p) break ;
          if ((*f_p)->type == FT_UNCHECKED) 
            my_stat((char *) Fm.file[wno]->path, f_p) ;

          if ( Fm.display_mode != VIEW_BY_LIST )
            {
              if (Fm.display_mode == VIEW_BY_CONTENT && (*f_p)->image)
              {
                file_content(wno, x-16, y, 64,
                             (Drawable)((*f_p)->image), (*f_p)->image_depth) ;
                y += GLYPH_HEIGHT ;
              }
              else
                draw_icon(wno, x, y, GLYPH_HEIGHT, *f_p) ;

              w = (*f_p)->width ;
              is2long = FALSE ;
              if (w > widest)
                {
                  is2long = TRUE ;

/*  Name is too long ; truncate it to max width. This is calculated in pixels
 *  for variable width fonts. Indicate truncation with '>'.
 */
                  if (Fm.fixed_font)
                    {
                      p = ((*f_p)->name + (widest / Fm.filev.font_size.x)) ;
                      w = widest ;
                    }
                  else
                    {
                      p = (*f_p)->name ;
                      w = Fm.filev.font_width['>' - ' '] ;
                      while (*p && w < widest)
                        {
                          w += Fm.filev.font_width[*p - ' '] ; 
                          p++ ;
                        }
                    }

                  c = *p ;
                  c1 = *(p+1) ;
                  *p = '>' ;
                  *(p+1) = 0 ;
                }

              file_text(wno, (x + (GLYPH_WIDTH >> 1)) - (w / 2),
                        y + Fm.filev.font_size.y + GLYPH_HEIGHT,
                        (char *) (*f_p)->name) ;

              if (is2long == TRUE)
                {
                  *p = c ;
                  *(p+1) = c1 ;
                }

              if (Fm.display_mode == VIEW_BY_CONTENT) y -= GLYPH_HEIGHT ;
            }
          else
          {
            draw_list_icon(wno, x, y-15, *f_p) ;
            w = (*f_p)->width ;
            is2long = FALSE ;
            if (w > widest)
              {
                is2long = TRUE ;

/*  Name is too long ; truncate it to max width. This is calculated in pixels
 *  for variable width fonts. Indicate truncation with '>'.
 */

                if (Fm.fixed_font)
                  {
                    p = ((*f_p)->name + (widest / Fm.filev.font_size.x)) ;
                    w = widest ;
                  }
                else
                  { 
                    p = (*f_p)->name ;
                    w = Fm.filev.font_width['>' - ' '] ;
                    while (*p && w < widest)
                      {
                        w += Fm.filev.font_width[*p - ' '] ;
                        p++ ;
                      }
                  }    

                c = *p ;
                c1 = *(p+1) ;
                *p = '>' ;
                *(p+1) = 0 ;
              }

            file_text(wno, x+LIST_HEIGHT, y, (char *) (*f_p)->name) ;

            if (is2long == TRUE)
              {
                *p = c ;
                *(p+1) = c1 ;
              }
          }

          (*f_p)->x = x ;

          x += incx ;
          f_p += x_disp ;
        }

      y += h ;
      if (y > limit) return ;
    }
}


/*
 *  Repaint the screen using view_by_content (file's contents)
 */
/*ARGSUSED*/
static int
repaint_by_content(pw, r, wno)
Xv_Window pw ;
Rect *r ;
int wno ;
{
  Boolean is2long ;     /* Set if filename too wide. */
  int i, j ;            /* Indices */
  int x, y ;            /* Coordinates */
  int h ;               /* Height of icon */
  int w ;               /* Name width */
  int lines ;           /* Number of lines of icons. */
  char c, c1 ;
  WCHAR *p ;
  int startx ;          /* Where to start display */
  int incx ;            /* Increment, max x coord */
  File_Pane_Object **f_p, **l_p ;   /* Files array pointers */
  int win_width ;
  int xval, yval ;      /* Current row/col displacement into file array. */
  int x_disp, y_disp ;  /* Row/column displacements in file array. */

  int item_wid ;
  int glyph_wid       = GLYPH_WIDTH ;
  int glyph_wid_div_2 = (GLYPH_WIDTH >> 1) ;
  int glyph_wid_div_8 = (GLYPH_WIDTH >> 3) ;
  int sb_wid ;

/* Determine width to use for displaying item.  Check both the tool props 
 * value for longest filename allowed and the width of the canvas and 
 * adjust accordingly.
 */

  item_wid = Widest_name[wno] ;     /* get width of longest filename */

  i = Fm.num_file_chars * Fm.filev.font_size.x ;
  if ( item_wid > i ) 
    item_wid = i ;

/* If viewing by content, must be at least as wide as the image. */

  if ( item_wid < 64 ) item_wid = 64 ;

  sb_wid = sb_width(Fm.file[wno]->canvas) ;
  win_width = (int) xv_get(Fm.file[wno]->canvas, WIN_WIDTH) - sb_wid ;
  
  if (item_wid > win_width) 
    item_wid = win_width - glyph_wid_div_8 ;

/* Collect increments, starting positions, etc... */

  Incx[wno] = incx = ( item_wid + glyph_wid_div_8 ) ;
 
  Maxfilesperline[wno] = win_width / incx ;
  if ( Maxfilesperline[wno] == 0 )
    Maxfilesperline[wno] = 1 ;		/* need at least 1 file/line */
 
  startx = win_width % incx / 2 ;   	/* Make left/right margins same */
 
/* Icons should be centered over text... */

  if ( glyph_wid < item_wid ) 
    startx += (item_wid >> 1) - glyph_wid_div_2 ;

  h = Icon_area_height ;        	/* Canvas height */
  lines = Fm.file[wno]->num_objects / Maxfilesperline[wno] ;
  if (lines * Maxfilesperline[wno] != Fm.file[wno]->num_objects) lines++ ;
  i = h * lines + TOP_MARGIN ;

  j = (r->r_top-TOP_MARGIN) / h ;   /* Starting positions */

  if (j < 0) j = 0 ;        /* Portion of previous line may be visible */

  y = j * h + TOP_MARGIN ;

  if (Fm.dispdir == FM_DISP_BY_ROWS) j *= Maxfilesperline[wno] ;
 
/* Make canvas height correspond to folder size */

  if (Set_canvas_height)
    if (set_canvas_height(i, wno)) return ; ;
 
  Startx[wno] = startx ;
  Maxfilespercol[wno] = Fm.file[wno]->num_objects / Maxfilesperline[wno] ;
  if ((Maxfilespercol[wno] * Maxfilesperline[wno]) != Fm.file[wno]->num_objects)
    Maxfilespercol[wno]++ ;

  l_p = Fm.file[wno]->object + Fm.file[wno]->num_objects  ;  /* Last icon. */

  if (Fm.dispdir == FM_DISP_BY_ROWS)      /* Display by rows. */
  {
    x_disp = 1 ;
    y_disp = Maxfilesperline[wno] ;
  }
  else                                    /* Display by columns. */
  {
    x_disp = Maxfilespercol[wno] ;
    y_disp = 1 ;
  }

  for (yval = 0; yval < (Maxfilespercol[wno] * y_disp); yval += y_disp)
  {
    f_p = Fm.file[wno]->object + j + yval ;
    if (f_p >= l_p) return ;
    x = startx ;

    for (xval = 0; xval < Maxfilesperline[wno]; xval++)
    {
      if (f_p >= l_p) break ;
      if ((*f_p)->type == FT_UNCHECKED) 
        my_stat((char *) Fm.file[wno]->path, f_p) ;

      y += GLYPH_HEIGHT ;

      if ( (*f_p)->image )
        file_content(wno, x-16, y-GLYPH_HEIGHT, 64,
                     (Drawable)((*f_p)->image), (*f_p)->image_depth) ;
      else
        draw_icon(wno, x, y, GLYPH_HEIGHT, *f_p) ;

      w = (*f_p)->width ;
      is2long = FALSE ;
      if (w > item_wid)
      {
        is2long = TRUE ;

/*  Name is too long ; truncate it to max width. This is calculated in pixels
 *  for variable width fonts. Indicate truncation with '>'.
 */
        if (Fm.fixed_font)
        {
          p = ((*f_p)->name + (item_wid / Fm.filev.font_size.x)) ;
          w = item_wid ;
        }
        else
        {
          p = (*f_p)->name ;
          w = Fm.filev.font_width['>' - ' '] ;
          while (*p && w < item_wid)
          {
            w += Fm.filev.font_width[*p - ' '] ; 
            p++ ;
          }
        }

        c = *p ;
        c1 = *(p+1) ;
        *p = '>' ;
        *(p+1) = 0 ;
      }

      file_text(wno, (x + (GLYPH_WIDTH >> 1)) - (w / 2),
                y + Fm.filev.font_size.y + GLYPH_HEIGHT,
                (char *) (*f_p)->name) ;

      if (is2long == TRUE)
      {
        *p = c ;
        *(p+1) = c1 ;
      }

      y -= GLYPH_HEIGHT ;

      (*f_p)->x = x ;

      x += incx ;
      f_p += x_disp ;
    }

    y += h ;
    if (y > r->r_top + r->r_height + LIST_HEIGHT) return ;
  }
}


static int
fm_draw_rect(wno, x1, y1, x2, y2)    /* Xor a rectangle onto the folder pane. */
int wno, x1, y1, x2, y2 ;
{
  XDrawLine(Fm.display, Fm.file[wno]->xid, Fm.gcs.margc, x1, y1, x2, y1) ;
  XDrawLine(Fm.display, Fm.file[wno]->xid, Fm.gcs.margc, x2, y1, x2, y2) ;
  XDrawLine(Fm.display, Fm.file[wno]->xid, Fm.gcs.margc, x2, y2, x1, y2) ;
  XDrawLine(Fm.display, Fm.file[wno]->xid, Fm.gcs.margc, x1, y2, x1, y1) ;
}


#define  MAXFILESPERROW  25

/* Select the items which are somewhere touching the bounding box. */

static int
finish_marquis_selection(ec)    /* Possible marquis selection. */
Event_Context ec ;
{
  int BRx, BRy ;    /* Bottom right coordinates of selection box. */
  int TLx, TLy ;    /* Top left coordinates of the selection box. */
  int incr_x ;
  register int i, w, x, y ;

  w = ec->wno ;

/* Xor (erase) old bounding box */

  fm_draw_rect(w, ec->start_x, ec->start_y, ec->old_x, ec->old_y) ;

  marquis_started = 0 ;
  set_timer(Fm.interval) ;      /* Restart interval timer. */

  TLx = (ec->start_x < ec->x) ? ec->start_x : ec->x ;
  TLy = (ec->start_y < ec->y) ? ec->start_y : ec->y ;
  BRx = (ec->start_x < ec->x) ? ec->x       : ec->start_x ;
  BRy = (ec->start_y < ec->y) ? ec->y       : ec->start_y ;

  if (Fm.display_mode == VIEW_BY_LIST && Fm.listopts)
    {
      TLx = 0 ;
      BRx = Fm.file[w]->r.r_width ;
    }

/*  The x & y coords below represent the top left hand corner of the item.
 *  Adjust the bounding box size so as to include any object it may
 *  touch. It is done here for performance reasons, rather than adjusting
 *  the item x & y coords to fit the box.
 */

  incr_x = (Fm.display_mode == VIEW_BY_LIST ? 16 : GLYPH_HEIGHT) ;
  for (x = 0, i = 0; x < TLx &&  i < MAXFILESPERROW; i++)
    {

/* Use actual x positions from items to ensure proper x coordinate. */

      x = Fm.file[w]->object[i]->x ;
      if ((TLx-x) < incr_x) TLx = x ; 
    }

  for (y = 0; y < BRy; y += Scroll_increment)
    {
      if (abs(TLy-y) < Scroll_increment) TLy = y ;
      if (   (BRy-y) < Scroll_increment) BRy = y ; 
    }
  BRy += Scroll_increment ;

  for (i = 0; i < Fm.file[w]->num_objects; i++)
    {
      x = Fm.file[w]->object[i]->x ;
      y = fm_trans(i, w) ;

      if (y >= BRy &&
          y < Fm.file[w]->r.r_height && Fm.dispdir == FM_DISP_BY_ROWS) return ;
      if (x >= BRx &&
          y < Fm.file[w]->r.r_height && Fm.dispdir == FM_DISP_BY_COLS) return ;

      if (x >= TLx && x < BRx && y >= TLy && y < BRy)
        {

/* Toggle item on/off. */

          Fm.file[w]->object[i]->selected = !Fm.file[w]->object[i]->selected ;
          draw_ith(i, w) ;
        }
    }
  set_pinned_menus() ;
}


/* 
 *  Redisplay folder pane at new position, after a possible pan, and tidyup. 
 */
static int
finish_panning(ec)
Event_Context ec ;
{
  Scrollbar vsb ;
  Xv_Window pw_view ;
  int y ;

  Fm.panx1 = Fm.pany1 = Fm.panx2 = Fm.pany2 = 0 ;
  if ( (ec->start_x == ec->x) && (ec->start_x == ec->y) ) 
    return ;     /* No movement. */

  y = (ec->y - ec->start_y) / Scroll_increment ;

/* Adjust vertically. */

  pw_view = xv_get(Fm.file[ec->wno]->pw, CANVAS_PAINT_VIEW_WINDOW) ;
  vsb = xv_get(Fm.file[ec->wno]->canvas, OPENWIN_VERTICAL_SCROLLBAR, pw_view) ;
  fm_adjust_folder_pan_sb(ec->wno, vsb, y) ;
  XFreePixmap(Fm.display, Fm.panpix) ;
  Fm.panpix = NULL ;
  fm_set_pan_cursor(Fm.file[ec->wno]->pw, FALSE) ;
}
 
 
static int
fm_adjust_folder_pan_sb(wno, sb, delta)
Scrollbar sb ;
int delta, wno ;
{
  int coff, drawpane, olen, val, vlen ;

  drawpane = FALSE ;
  coff = (int) xv_get(sb, SCROLLBAR_VIEW_START) ;
  olen = (int) xv_get(sb, SCROLLBAR_OBJECT_LENGTH) ;
  vlen = (int) xv_get(sb, SCROLLBAR_VIEW_LENGTH) ;
       if (delta == 0) drawpane = TRUE ;
  else if (delta > 0)
    {
           if (coff == 0)    drawpane = TRUE ;
      else if (coff < delta) val = 0 ;
      else                   val = coff - delta ;
    }
  else if (delta < 0)
    {
           if ((coff + vlen) == olen)        drawpane = TRUE ;
      else if ((coff + vlen - delta) > olen) val = olen - vlen ;
      else                                   val = coff - delta ;
    }
  if (drawpane == TRUE)
    display_folder(Fm.file[wno]->canvas, Fm.file[wno]->pw, Fm.display,
                   (Xv_Window) NULL, (Xv_xrectlist *) NULL) ;
  else
    {
      Fm.panning = TRUE ;
      scrollbar_scroll_to(sb, val) ;
    }
}


static int
set_canvas_height(new_height, wno)
  int new_height;
  int wno;
{
  Scrollbar vsb ;
  Xv_window pw_view ;
  static int old_display_mode ;
  int visible_height=(int)xv_get(Fm.file[wno]->canvas, WIN_HEIGHT);

  if (new_height<visible_height)
    new_height = visible_height;

  pw_view = xv_get(Fm.file[wno]->pw, CANVAS_PAINT_VIEW_WINDOW) ;
  vsb = xv_get(Fm.file[wno]->canvas, OPENWIN_VERTICAL_SCROLLBAR, pw_view) ;

  if (new_height != Canvas_height[wno])
  {

/*  The folder canvas has changed size. If we are currently displaying
 *  folders in list mode, and there are options set, so that there is only
 *  one file per line, and if the previous style was the same, then leave
 *  the scrollbar position where it is, otherwise scroll back to the top.
 */
    if (  Fm.display_mode != VIEW_BY_LIST || !Fm.listopts ||
         old_display_mode != VIEW_BY_LIST || !old_display_mode )
      if ((int) xv_get(vsb, SCROLLBAR_VIEW_START)) 
      {
        scrollbar_scroll_to(vsb, 0);
        return(1);
      }

    Fm.dont_paint = TRUE;
    XV_SET(Fm.file[wno]->canvas, CANVAS_HEIGHT, new_height, 0);
    XV_SET(vsb,
           SCROLLBAR_VIEW_LENGTH, visible_height / Scroll_increment,
           0);
    Fm.dont_paint = FALSE;
    Canvas_height[wno] = new_height;
    old_display_mode = Fm.display_mode ;
    return(1);
  }
  return(0);
}


/*  View by content. Rop icons' image onto the file pane. */

void
file_content(wno, x, y, size, image, image_depth)
int wno, x, y, size ;
Drawable image ;
BYTE image_depth ;
{
  if (image_depth == 1) 
    file_stencil(wno, x, y, size, image) ;
  else
  {
    unsigned long fg = (unsigned long) xv_get(Fm.cms, CMS_FOREGROUND_PIXEL) ;

    XSetForeground(Fm.display, Fm.gcs.image, fg) ;
    XCopyArea(Fm.display, image, Fm.file[wno]->xid, Fm.gcs.image,
              0, 0, size, size, x, y) ;
  }
}


/*
 * XView wrapper using XLib calls to draw an icon on the screen
 */
void
draw_stencil(pw_xid, x, y, size, color_index, image)
int pw_xid, x, y, size ;
XPixel color_index ;
int image ;
{
  Fm.gcs.val.ts_x_origin = x;
  Fm.gcs.val.ts_y_origin = y;
  Fm.gcs.val.stipple = image;
  Fm.gcs.val.foreground = color_index ;
  Fm.gcs.mask = GCTileStipXOrigin | GCTileStipYOrigin | 
                GCStipple | GCForeground ;

  XChangeGC(Fm.display, Fm.gcs.image, Fm.gcs.mask, &Fm.gcs.val);

  XFillRectangle(Fm.display, pw_xid, Fm.gcs.image, x, y, size, size);
}


/*
 * Reverse icon on the screen (w/o selecting)
 */
void
reverse_icon(wno, x, y, fpo)
int wno, x, y;
File_Pane_Object *fpo ;
{
  Xv_Window pw_view ;
  int xid ;

/* The Hitchhiker's Guide to down & dirty item drawing:  right now,
 * filemgr cannot use an icon mask to make one Xlib drawing call
 * to render an item -- the repaint proc needs to set the clipping
 * on the same GC so the whole window is not painted.
 *
 * So filemgr draws each portion of the item separately.  It draws
 * the background color with the mask image, then draws the image
 * over that using the foreground color.  In addition, it needs to
 * make sure it does it for each paint window, hence the use of the
 * CANVAS_EACH_PAINT_WINDOW macro.
 *
 * Once the repaint procs can be tuned to not depend on clipping to
 * limit the are drawn, then we can use image masks to render the
 * image in one Xlib call.
 */

  CANVAS_EACH_PAINT_WINDOW(Fm.file[wno]->canvas, pw_view) 
    xid = (int)xv_get(pw_view, XV_XID) ; 

    /* draw background color */
    draw_stencil(xid, x, y, GLYPH_HEIGHT, fpo->icon_fg_index,
                 get_icon_xid(fpo, ICON_MASK) ) ;

    /* stencil icon on top */
    draw_stencil(xid, x, y, GLYPH_HEIGHT, fpo->icon_bg_index,
	         get_icon_xid(fpo, ICON_IMAGE) ) ;
  CANVAS_END_EACH   
}


/*
 * Draw icon on the screen
 */
void
draw_icon(wno, x, y, size, fpo)
int wno, x, y, size ;
File_Pane_Object *fpo ;
{
  XPixel fg = fpo->icon_fg_index ;
  XPixel bg = fpo->icon_bg_index ;
  Xv_Window pw_view ;
  int xid ;

/* The Hitchhiker's Guide to down & dirty item drawing:  right now,
 * filemgr cannot use an icon mask to make one Xlib drawing call
 * to render an item -- the repaint proc needs to set the clipping
 * on the same GC so the whole window is not painted.
 *
 * So filemgr draws each portion of the item separately.  It draws
 * the background color with the mask image, then draws the image
 * over that using the foreground color.  In addition, it needs to
 * make sure it does it for each paint window, hence the use of the
 * CANVAS_EACH_PAINT_WINDOW macro.
 *
 * Once the repaint procs can be tuned to not depend on clipping to
 * limit the are drawn, then we can use image masks to render the
 * image in one Xlib call.
 */

  if ( fpo->selected )		/* reverse the colors to invert image */
  {
    fg = fpo->icon_bg_index ;
    bg = fpo->icon_fg_index ;
  }

  CANVAS_EACH_PAINT_WINDOW(Fm.file[wno]->canvas, pw_view) 
    xid = (int)xv_get(pw_view, XV_XID) ; 
 
    /* draw background color */
    draw_stencil(xid, x, y, size, bg, get_icon_xid(fpo, ICON_MASK) ) ;

    /* stencil icon on top */
    draw_stencil(xid, x, y, size, fg, get_icon_xid(fpo, ICON_IMAGE) ) ; 

  CANVAS_END_EACH   
}


/*
 * Reverse list icon on the screen
 */
void
reverse_list_icon(wno, x, y, fpo)
int wno, x, y;
File_Pane_Object *fpo ;
{
Xv_Window pw_view ;
  int xid ;
/* XXX - need to optimise to one xlib call which uses a mask image,
 * once the repaint proc stops using a clip mask.  The two are incompatible.
 */

CANVAS_EACH_PAINT_WINDOW(Fm.file[wno]->canvas, pw_view) 
  xid = (int)xv_get(pw_view, XV_XID) ; 
 
/* if on color monitor, draw background color with mask image */

    draw_stencil(xid, x, y, 16, fpo->icon_fg_index,
	         get_generic_list_icon_xid(fpo->type, ICON_MASK) ) ;

/* stencil icon on top */

  draw_stencil(xid, x, y, 16, fpo->icon_bg_index,
	       get_generic_list_icon_xid(fpo->type, ICON_IMAGE) ) ;

CANVAS_END_EACH   
}


/*
 * Draw list icon on the screen
 */
void
draw_list_icon(wno, x, y, fpo)
int wno, x, y;
File_Pane_Object *fpo ;
{
  XPixel fg = fpo->icon_fg_index ;
  XPixel bg = fpo->icon_bg_index ;
  Xv_Window pw_view ;
  int xid ;

/* XXX - need to optimise to one xlib call which uses a mask image,
 * once the repaint proc stops using a clip mask.  The two are incompatible.
 */

  if ( fpo->selected )		/* reverse the colors to invert image */
  {
    fg = fpo->icon_bg_index ;
    bg = fpo->icon_fg_index ;
  }

  CANVAS_EACH_PAINT_WINDOW(Fm.file[wno]->canvas, pw_view) 
    xid = (int)xv_get(pw_view, XV_XID) ; 
 
/* if on color monitor, draw background color with mask image */

    draw_stencil(xid, x, y, 16, bg,
	         get_generic_list_icon_xid(fpo->type, ICON_MASK) ) ;

/* stencil icon on top */

    draw_stencil(xid, x, y, 16, fg,
	         get_generic_list_icon_xid(fpo->type, ICON_IMAGE) ) ;

  CANVAS_END_EACH   
}


/*
 * Rop's icon's image onto file pane. Old routine which should only be
 * used to draw in content view mode.
 */

/*ARGSUSED*/
void
file_rop(wno, x, y, size, color, image)
    int wno, x, y;
    int size, color;
    Drawable image;
{
    Fm.gcs.val.ts_x_origin = x;
    Fm.gcs.val.ts_y_origin = y;
    Fm.gcs.val.stipple = image;
    Fm.gcs.mask = GCTileStipXOrigin | GCTileStipYOrigin | GCStipple;

    if (Fm.color) 
    {
        unsigned long fg = (unsigned long) xv_get(Fm.cms, CMS_FOREGROUND_PIXEL) ;

        Fm.gcs.val.foreground = fg ;	/* reset to canvas foreground color */
        Fm.gcs.mask |= GCForeground;
    }

    XChangeGC(Fm.display, Fm.gcs.image, Fm.gcs.mask, &Fm.gcs.val);

    XFillRectangle(Fm.display, Fm.file[wno]->xid, Fm.gcs.image,
                   x, y, size, size);
}


/*
 * Stencils icon's image onto file pane
 */
void
file_stencil(wno, x, y, size, image)
    int wno, x, y, size;
    Drawable image;
{
    Fm.gcs.val.ts_x_origin = x;
    Fm.gcs.val.ts_y_origin = y;
    Fm.gcs.val.stipple = image;
    Fm.gcs.mask = GCTileStipXOrigin | GCTileStipYOrigin | GCStipple;

    if (Fm.color) 
    {
      unsigned long fg = (unsigned long) xv_get(Fm.cms, CMS_FOREGROUND_PIXEL) ;

      Fm.gcs.val.foreground = fg ;	/* reset to canvas foreground color */
      Fm.gcs.mask |= GCForeground;
    }
 
    XChangeGC(Fm.display, Fm.gcs.image, Fm.gcs.mask, &Fm.gcs.val);
 
    XFillRectangle(Fm.display, Fm.file[wno]->xid, Fm.gcs.image,
                   x, y, size, size);
}

 
/*
 * Draws file name under icon 
 */
int
file_text(wno, x, y, string)
  int wno, x, y;
  char *string;
{
  Xv_Window pw_view ;
  int xid ;

  CANVAS_EACH_PAINT_WINDOW(Fm.file[wno]->canvas, pw_view)
    xid = (int)xv_get(pw_view, XV_XID) ;

    XDRAWSTRING(Fm.display, xid, font_set, Fm.gcs.ftext,
	        x, y, string, strlen(string));
  CANVAS_END_EACH
}


int
fm_trans(y, wno)    /* Translate File index to y coordinate */
  register int y;
  register int wno;
{
  if ( Fm.display_mode != VIEW_BY_LIST )
  {
    if (Fm.dispdir == FM_DISP_BY_ROWS)
      y /= Maxfilesperline[wno];
    else
      y %= Maxfilespercol[wno];
    y *= Icon_area_height;
    if (Fm.display_mode == VIEW_BY_CONTENT)
      y += GLYPH_HEIGHT;
    return(y+TOP_MARGIN);
  }
  else if ( !Fm.listopts )	/* if no list options set */
  {
    if (Fm.dispdir == FM_DISP_BY_ROWS)
      y /= Maxfilesperline[wno];
    else
      y %= Maxfilespercol[wno];
  }
 
  return(y*LIST_HEIGHT);
}


/* 
 *  Returns the x coordinate where the file's name starts on the canvas.
 */
static int
text_x_coord(i, wno)
  register int i, wno;
{
  int x ;

  if ( Fm.display_mode != VIEW_BY_LIST )
    x = Fm.file[wno]->object[i]->x + (GLYPH_WIDTH >> 1) -
        (Fm.file[wno]->object[i]->width >> 1) ;
  else if ( Fm.listopts )	/* small icon, 1 per line */
    x = Fm.file[wno]->object[i]->x ;
  else				/* small icon, multiple icons per line */
    x = Fm.file[wno]->object[i]->x + LIST_HEIGHT ;

  /* offset by left scrollbar if there */
  if (Fm.left_scrollbar) x += SCROLLBAR_WIDTH ;

  /* offset by width of canvas */
  x += xv_get(Fm.file[wno]->canvas, WIN_X) ;
 
  return(x) ;
}


/* 
 *  Returns the y coordinate where the file's name starts on the canvas.
 */
static int
text_y_coord(i, wno)
  register int i, wno;
{
  Scrollbar vsb ;
  Xv_window pw_view ;
  int y ;

  /* translate file index to y coordinate */
  pw_view = xv_get(Fm.file[wno]->pw, CANVAS_PAINT_VIEW_WINDOW) ;
  vsb = xv_get(Fm.file[wno]->canvas, OPENWIN_VERTICAL_SCROLLBAR, pw_view) ;
  y = fm_trans(i, wno) - ((int) xv_get(vsb,
                                   SCROLLBAR_VIEW_START) * Scroll_increment) ;

  /* offset by size of icon */
  if ( Fm.display_mode != VIEW_BY_LIST )
    y += GLYPH_HEIGHT+Fm.filev.font_size.y-10;
  else
    y += 10;

  /* offset by canvas height */
  y += xv_get(Fm.file[wno]->canvas, WIN_Y) ;

  return(y) ;
}


int
fm_over_item(x, y, name, wno) /* Return file index if over icon/name */
  register int x, y;
  Boolean name;
  register int wno;
{
  File_Pane_Object *f_p ;
  register int i, j, k, l;
  int origy;

  /* Validate coordinates */
  if (x<0 || y<0)
    return(FM_EMPTY);

  if (!Fm.file[wno]->num_objects)
    return(FM_EMPTY);

  if ( Fm.display_mode != VIEW_BY_LIST )
  {
    if (Fm.dispdir == FM_DISP_BY_ROWS)
    {
      i = y/Icon_area_height;
      i *= Maxfilesperline[wno];
      i += x / Incx[wno];
    }
    else
    {
      i = x / Incx[wno];
      i *= Maxfilespercol[wno];
      i += (y / Icon_area_height);
    }

    if (i >= Fm.file[wno]->num_objects)
      return(FM_EMPTY);
    l = fm_trans(i, wno);
    if (name)
    {
      j = Fm.file[wno]->object[i]->x + (GLYPH_WIDTH / 2) ;
      k = Fm.file[wno]->object[i]->width / 2 ;
      if (x >= j-k && x <= j+k &&
        y >= l+GLYPH_HEIGHT &&
        y <= l+GLYPH_HEIGHT+Fm.filev.font_size.y)
        return(i);
    }
    else
    {
      if (Fm.display_mode == VIEW_BY_CONTENT && Fm.file[wno]->object[i]->image)
      {
        if (x >= Fm.file[wno]->object[i]->x - 16 &&
          x <= Fm.file[wno]->object[i]->x + GLYPH_WIDTH + 16 &&
          y >= l-GLYPH_HEIGHT &&
          y <= l+GLYPH_HEIGHT+Fm.filev.font_size.y)
          return(i);
      }
      else
        if (x >= Fm.file[wno]->object[i]->x &&
          x <= Fm.file[wno]->object[i]->x + GLYPH_WIDTH &&
          y >= l &&
          y <= l+GLYPH_HEIGHT+Fm.filev.font_size.y)
          return(i);
    }
  }
  else if ( !Fm.listopts )	/* if no list options set */
  {
    /* Columnar names */
 
    if (Fm.dispdir == FM_DISP_BY_ROWS)
    {
      y = (y-LIST_OFFSET)/LIST_HEIGHT;
      y *= Maxfilesperline[wno];
      y += (x-Startx[wno])/Incx[wno];
    }
    else
    {
      origy = y;
      y = (x - Startx[wno]) / Incx[wno];
      y *= Maxfilespercol[wno];
      y += ((origy - LIST_OFFSET) / LIST_HEIGHT);
    }
 
    if (y < Fm.file[wno]->num_objects)
      if (name)
      {
        if (x >= Fm.file[wno]->object[y]->x + LIST_HEIGHT &&
          x <= Fm.file[wno]->object[y]->x +
               LIST_HEIGHT + Fm.file[wno]->object[y]->width)
          return(y);
      }
      else
        if (x >= Fm.file[wno]->object[y]->x &&
          x <= Fm.file[wno]->object[y]->x +
               LIST_HEIGHT + Fm.file[wno]->object[y]->width)
          return(y);
  }
  else                               /* Single file per line. */
  {
    y = (y-LIST_OFFSET)/LIST_HEIGHT;
    if (y >= Fm.file[wno]->num_objects) return(FM_EMPTY) ;
    f_p = Fm.file[wno]->object[y] ;
    if (name)
      {
        if (x > f_p->x && x < (f_p->x + f_p->width)) return(y) ;
      }
    else if (x > MARGIN && x < (f_p->x + f_p->width)) return(y) ;
  }
 
  return(FM_EMPTY);
}


int
draw_ith(i, wno)        /* Reverse object on canvas */
  register int i;
  register int wno;
{
  int x, y;
  SBYTE color;
  File_Pane_Object *f_p;

  if ( i < 0 ) return ;

  f_p = Fm.file[wno]->object[i] ;

  if (f_p->type == FT_UNCHECKED)    /* Invisible file */
    return;

/* XXX -- this looks hokey, cannot guarentee Fm.xcolors[1] is defined */
  color = f_p->color;
  if (!color)
    color = 1;  /* index to forground color in Fm.xcolors[] */
 
  if ( Fm.display_mode != VIEW_BY_LIST )
  {
    /* iconic view */
    y = fm_trans(i, wno);

    if (Fm.display_mode == VIEW_BY_CONTENT && f_p->image)
    {
      int op ;
      int fg = Fm.black ;
      int bg = (XPixel)xv_get( (Cms)xv_get(Fm.frame[FM_WIN], WIN_CMS),
                             CMS_BACKGROUND_PIXEL ) ;

      if ((int) xv_get(Fm.frame[wno], WIN_DEPTH) == 1 &&
          BlackPixel(Fm.display, DefaultScreen(Fm.display)) == 0)
        op = PIX_NOT(PIX_SRC) ^ PIX_DST | PIX_COLOR(bg) ;
      else
        op = PIX_SRC ^ PIX_DST | PIX_COLOR(fg) ;
      pw_rop(Fm.file[wno]->pw, f_p->x-17, y-33, 66, 66, op,
             (Server_image) 0, 0, 0) ;
    }
    else
      draw_icon(wno, f_p->x, y, GLYPH_HEIGHT, f_p) ;
  }
  else  /* list mode */
  {
    if ( Fm.listopts )		/* if some list options set */
    {
      x = MARGIN;
      y = i*LIST_HEIGHT+3;
    } else {
      x = Fm.file[wno]->object[i]->x ;
      if (Fm.dispdir == FM_DISP_BY_ROWS)
        y = (i/Maxfilesperline[wno]) * LIST_HEIGHT+5;
      else
        y = (i % Maxfilespercol[wno]) * LIST_HEIGHT+5;
    }

    draw_list_icon(wno, x, y, f_p) ;
  }
}


int
reverse_ith(i, wno)        /* Reverse object on canvas */
  register int i;
  register int wno;
{
  int x, y;
  File_Pane_Object *f_p;
 
  if ( i < 0 ) return ;

  f_p = Fm.file[wno]->object[i] ;

  if ( Fm.display_mode != VIEW_BY_LIST )
  {
    /* iconic view */
    y = fm_trans(i, wno);

    if (Fm.display_mode == VIEW_BY_CONTENT && f_p->image)
    {
      /* XXX get VBC inverting to work on NCD X terminal.  Fix after beta */

      /* BTW, this code should never be called since you only need to do 
       * this when dnd'g over a doc, and most people will not make a 
       * TYPE_DROP entry over a raster image.
       */
      int black = Fm.black ;

      pw_rop(Fm.file[wno]->pw, f_p->x-17, y-33, 66, 66,
        (PIX_SRC^PIX_DST) | PIX_COLOR(black),
        (Server_image)0, 0, 0);
    }
    else
      reverse_icon(wno, f_p->x, y, f_p) ;
  }
  else  /* list mode */
  {
    if ( Fm.listopts )		/* if some list options set */
    {
      x = MARGIN;
      y = i*LIST_HEIGHT+5;
    } else {
      x = Fm.file[wno]->object[i]->x;
      if (Fm.dispdir == FM_DISP_BY_ROWS)
        y = (i/Maxfilesperline[wno]) * LIST_HEIGHT+5;
      else
        y = (i % Maxfilespercol[wno]) * LIST_HEIGHT+5;
    }

    reverse_list_icon(wno, x, y, f_p) ;
  }
}


static int
build_folder(mtime, widest, wno)
  time_t *mtime;        /* Change date on folder */
  register short *widest;    /* Return widest name */
  register int wno;
{
  char tmpname[MAXPATHLEN] ;
  register File_Pane_Object **f_p;     /* File array pointers */
  register int i, j;        /* Indeces */
  register struct dirent *dp;  /* Directory content */
  register DIR *dirp;       /* Directory file pointer */
  struct stat fstatus;    /* File status */
  Boolean cache = FALSE;
 
  fm_namestripe(wno);
 
  /* Is this folder different than previous folders? */
  for (i=0; i<Fm.nhistory; i++)
    if (strcmp((char *) Fm.history[i], (char *) Fm.file[wno]->path) == 0)
      break;
 
  /* Changing to new folder; save old information */
  if ((Last_visit[wno] != FM_EMPTY) &&
    (i != Last_visit[wno]) && (strlen((char *) Fm.filter)==0))
    build_cache(Last_visit[wno], Last_visit_time[wno], wno);

  if (i==Fm.nhistory)
  {
    /* It's different; add it to our collection */
 
    if (Fm.nhistory==FM_MAXHISTORY)
    {
      free(Fm.history[Fm.nhistory-1]);
      free_cache(Fm.nhistory-1);
    }
    else
      Fm.nhistory++;

    for (i=Fm.nhistory-1; i>=1; i--)
    {
      Fm.history[i] = Fm.history[i-1];
      Cache[i] = Cache[i-1];
      Cache_nfiles[i] = Cache_nfiles[i-1];
      Cache_time[i] = Cache_time[i-1];
      Cache_status[i] = Cache_status[i-1];
    }
    Fm.history[1] = (WCHAR *)
                  fm_malloc((unsigned) strlen((char *) Fm.file[wno]->path)+1) ;
    Cache[1] = 0;
    if (Fm.history[1])
      STRCPY((char *) Fm.history[1], (char *) Fm.file[wno]->path) ;

    /* Keep track of folders last visited in the various windows */
    for (i=0; i<Fm.num_win; i++) {
      if (Last_visit[i] > 0)
        Last_visit[i]++;
      if (Last_visit[i] == FM_MAXHISTORY)
        Last_visit[i] = FM_EMPTY;
    }
    Last_visit[wno] = 1;
  }
  else
  {
    cache = TRUE, Last_visit[wno] = i;
  }
 
  Fm.file[wno]->num_objects = 0 ;
  if (!Fm.writable)
    Fm.writable = (fm_writable((char *) Fm.file[wno]->path) == 0) ;
  *widest = Fm.display_mode != VIEW_BY_LIST ? GLYPH_WIDTH : 0;
 
  if (cache && Cache[i])
  {
    /* We've been here before.  Can we use the cached file type
     * data?  Check time and invisible file status.  Don't cache
     * if the folder is being filtered.  Ignore empty caches.
     */
    if (stat((char *) Fm.file[wno]->path, &fstatus) == 0)
    {
      /* To test against current node */
      *mtime = fstatus.st_mtime;
      Last_visit_time[wno] = *mtime;
      if ((fstatus.st_mtime <= Cache_time[i]) &&
        Cache_status[i] == (Fm.see_dot ? 1 : 0)+
                           (Fm.display_mode != VIEW_BY_LIST) &&
        Cache_nfiles[i] &&
        strlen((char *) Fm.filter) == 0)
      {
        read_cache(i, widest, wno);
        return;
      }
    }
    Cache_nfiles[i] = Fm.file[wno]->num_objects ;
    free_cache(i);
  }
 
  /* Read directory */
  if (((dirp = opendir((char *) Fm.file[wno]->path)) == NULL) ||
    fstat(dirp->dd_fd, &fstatus))
  {   
    if (dirp)
      CLOSEDIR(dirp);
    fm_msg(TRUE, Fm.msg[MECHDIR],
        (int) Fm.file[wno]->path, (int) sys_errlist[errno]) ;
    return;
  }
 
 
  *mtime = fstatus.st_mtime;    /* To test against current node */
  Last_visit_time[wno] = *mtime;
 
  i = 0;
  f_p = Fm.file[wno]->object ;
 
 
  /* Read yellow pages if we've changed to the automounter's folder */
 
  if (Fm.automount && (strcmp((char *) Fm.file[wno]->path, "/net") == 0))
    get_yplist(wno);
  else 
  {
    READDIR(dirp);  /* Skip '.' */
    READDIR(dirp);  /* Skip '..' */

    while ((dp = readdir(dirp)) != NULL)
    {
      if (!Fm.see_dot)
      {
        /* Ignore dot files if "hidden" toggle is pressed */
        if (dp->d_name[0] == '.')
          continue;
      }

      if (!Fm.writable)
        {
          SPRINTF(tmpname, "%s/%s", (char *) Fm.file[wno]->path, dp->d_name) ;
          Fm.writable = (fm_writable(tmpname) == 0) ;
        }

      /* Allocate more memory to file array */
      if (i==Max_alloc[wno])
        if (alloc_more_files(wno) == FALSE)
          break;

      /* Apply filter... */
      if (Fm.filter[0])
      {
        j = b_match(dp->d_name, (char *) Fm.filter);
        if (j==0)
          continue;
        else if (j==-1)   /* Pattern in error, null it. */
          Fm.filter[0] = NULL;
      }

      j = strlen(dp->d_name);
      if (((*f_p)->name = (WCHAR *) fm_malloc((unsigned)j+1)) == NULL)
        return;

      STRCPY((char *) (*f_p)->name, dp->d_name);
      (*f_p)->width = fm_strlen((char *) (*f_p)->name);
      if ((*f_p)->width > *widest)
        *widest = (short)(*f_p)->width;

      (*f_p)->type = FT_UNCHECKED;
      (*f_p)->color = 1;  /* foreground index = 1 */
      (*f_p)->fpo_icon = NULL;		/* XXX unneeded */
      (*f_p)->image = NULL;		/* XXX unneeded */
      (*f_p)->tns_entry = NULL;
      (*f_p)->icon_fg_index = -1;
      (*f_p)->icon_bg_index = -1;
      f_p++;
      i++;
    }
    Fm.file[wno]->num_objects = i ;
  }
  CLOSEDIR(dirp);
}
 

static int
alloc_more_files(wno)
  register int wno;
{
  register int i;
 
  /* Allocate enough memory for file structures.
   * Allocating memory dynamically instead of statically allows
   * us to swap pointers instead of copying structures whilst
   * sorting, etc.
   */
  if (Max_alloc[wno] == MAXFILES) {
    fm_msg(FALSE, Fm.msg[ME2MANYFILES], MAXFILES, 0);
    return(FALSE);
  }
 
  /* Allocate another chunk of memory for these file structures.  (We
   * never free this memory)
   */
  i = Max_alloc[wno];
  Max_alloc[wno] += 128;
  for (; i<Max_alloc[wno]; i++)
  {
    if ((Fm.file[wno]->object[i] = (File_Pane_Object *)
          LINT_CAST(fm_malloc((unsigned) (sizeof(File_Pane_Object)))))==NULL)
      return(FALSE);
    Fm.file[wno]->object[i]->name = NULL ;
    Fm.file[wno]->object[i]->image_depth = 1 ;
  }
 
  return(TRUE);
}


static int
read_cache(cno, widest, wno)
  int cno;      /* Cache number */
  register short *widest;   /* Return widest name */
  register int wno;
{
  register int i, j;      /* Indeces */
  register struct cache *c_p, *lc_p;
  register File_Pane_Object **f_p;
 
  f_p = Fm.file[wno]->object ;
  while (Max_alloc[wno] < Cache_nfiles[cno])
    if (!alloc_more_files(wno))
      return;
  i = 0;
  for (c_p = Cache[cno], lc_p = Cache[cno]+Cache_nfiles[cno];
    c_p < lc_p; c_p++)
  {
    (*f_p)->name = c_p->name;
    (*f_p)->type = c_p->type;
    (*f_p)->fpo_icon = c_p->c_icon;		/* XXX unneeded */
    (*f_p)->image = c_p->image;			/* XXX unneeded */
    (*f_p)->tns_entry = c_p->tns_entry;
    (*f_p)->icon_fg_index = c_p->icon_fg_index;
    (*f_p)->icon_bg_index = c_p->icon_bg_index;
 
    if (Fm.filter[0])
    {
      /* Filter files */
 
      j = b_match((char *) (*f_p)->name, (char *) Fm.filter);
      if (j==0)
        continue;
      else if (j==-1) /* Pattern in error, null it. */
        Fm.filter[0] = NULL;
    }
 
    (*f_p)->width = (short) fm_strlen((char *) (*f_p)->name);
    if ((*f_p)->width > *widest)
      *widest = (short)(*f_p)->width;
 
    /* Get color */
    if ((*f_p)->type == FT_DIR)
      (*f_p)->color = Fm.folder_color;
    else if ((*f_p)->type == FT_DOC)
      (*f_p)->color = FM_DOC_COLOR;
    else
      (*f_p)->color = FM_APP_COLOR;
    if ((Fm.display_mode != VIEW_BY_LIST) && (*f_p)->fpo_icon)
      (*f_p)->color = (*f_p)->fpo_icon->color;
    (*f_p)->nlink = 0;
    i++;
    f_p++;
  }
  Fm.file[wno]->num_objects = i ;
}


static int
build_cache(cno, mtime, wno)
  register int cno;         /* Cache number */
  time_t mtime;         /* Timestamp */
  register int wno;
{
  register File_Pane_Object **f_p, **l_p;
  register struct cache *c_p;
 
  Cache_time[cno] = mtime;
  Cache_nfiles[cno] = Fm.file[wno]->num_objects ;
  Cache_status[cno] = (Fm.see_dot ? 1 : 0)+
                      (Fm.display_mode != VIEW_BY_LIST) ;
 
  Cache[cno] = (struct cache *)
      LINT_CAST(fm_malloc((unsigned)
                          (sizeof(struct cache) * Fm.file[wno]->num_objects))) ;
 
  for (f_p = Fm.file[wno]->object, 
       l_p = Fm.file[wno]->object + Fm.file[wno]->num_objects, c_p = Cache[cno] ;
       f_p < l_p; f_p++, c_p++)
  {
    c_p->name = (*f_p)->name;
    c_p->type = (*f_p)->type;
    c_p->c_icon = (*f_p)->fpo_icon;	/* XXX probably unneeded */
    c_p->image = (*f_p)->image;		/* XXX probably unneeded */
    c_p->tns_entry = (*f_p)->tns_entry;
    c_p->icon_fg_index = (*f_p)->icon_fg_index;
    c_p->icon_bg_index = (*f_p)->icon_bg_index;
  }
}


static int
free_cache(cno)
  register int cno;      /* Cache number */
{
  register struct cache *c_p, *lc_p;

  if (Cache[cno])
    for (c_p = Cache[cno], lc_p = Cache[cno]+Cache_nfiles[cno];
      c_p < lc_p; c_p++)
    {
      free(c_p->name);
      if (c_p->image)
        XFreePixmap(Fm.display, (Pixmap)c_p->image);
    }
  free((char *) Cache[cno]);
  Cache[cno] = NULL;
}


/* Return -1, 0, 1 if less than, equal to, or greater than */

static int
compare_name(f1, f2)
  File_Pane_Object **f1, **f2;
{
  return(strcoll((char *) (*f1)->name, (char *) (*f2)->name));
}

static int
compare_time(f1, f2)
  register File_Pane_Object **f1, **f2;
{
  if ((*f1)->mtime > (*f2)->mtime)
    return(-1);
  else if ((*f1)->mtime < (*f2)->mtime) 
    return(1);
  else
    return(0);
}

static int
compare_size(f1, f2)
  register File_Pane_Object **f1, **f2;
{
  if ((*f1)->size > (*f2)->size)
    return(-1);
  else if ((*f1)->size < (*f2)->size) 
    return(1);
  else
    return(0);
}

static int
compare_type(f1, f2)      /* Document type within name */
  register File_Pane_Object **f1, **f2;
{
  if ((*f1)->type > (*f2)->type)
    return(1);
  else if ((*f1)->type < (*f2)->type) 
    return(-1);

  /* Check icon type */
  if ((*f1)->tns_entry > (*f2)->tns_entry)
    return(1);
  else if ((*f1)->tns_entry < (*f2)->tns_entry)
    return(-1);

  return(strcoll((char *) (*f1)->name, (char *) (*f2)->name));
}


int
open_dir(fpo, wno)
File_Pane_Object *fpo;
int wno ;
{
  struct stat fstatus;
  Boolean symlink, draw ;
  char *cp ;
  char buf[MAXPATHLEN+1] ;
  Tree_Pane_Object *t_p;

  fm_busy_cursor(TRUE, wno) ;

  if (lstat((char *) fpo->name, &fstatus)==0)
    symlink = (fstatus.st_mode & S_IFMT) == S_IFLNK;
  else
  {
    fm_msg(TRUE, sys_errlist[errno]);
    fm_busy_cursor(FALSE, wno) ;
    return ;
  }

  if (strcmp("/net", (char *) Fm.file[wno]->path) == 0)
  {
    /* Automounter file reference */
 
    STRCPY((char *) buf, "/net/");
    STRCAT((char *) buf, (char *) fpo->name);
    cp = buf;
  }
  else
    cp = (char *)fpo->name;

  if (chdir((char *) cp) == -1)
  {
    fm_msg(TRUE, sys_errlist[errno]);
    fm_busy_cursor(FALSE, wno) ;
    return ;
  }
 
  if (!Fm.follow_links)
    {
      if (strlen((char *) Fm.file[wno]->path) > 1)
        STRCAT((char *) Fm.file[wno]->path, "/") ;
      STRCAT((char *) Fm.file[wno]->path, (char *) cp) ;
    }
  if (fm_getcwd((char *) Fm.file[wno]->path, MAXPATHLEN+1) == 0 )
    fm_msg(TRUE, Fm.file[wno]->path) ;	/* err msg in pathname */
 
  if ( symlink && wno==0 )
  {
    /* Show correct path for symbolic links */
    fm_openfile((char *) Fm.file[wno]->path, (char *) 0, TRUE, wno) ;
    fm_busy_cursor(FALSE, wno) ;
    return ;
  }
 
  fm_display_folder((BYTE) FM_NEW_FOLDER, wno);
 
  if (wno)
  {
    fm_busy_cursor(FALSE, wno) ;
    return ;
  }
 
  /* Keep current pointer in tree up to date */
 
  draw = Fm.mtime[0] == 0;
  t_p = (Tree_Pane_Object *)Fm.tree.current->child ;
  for ( ; t_p; t_p = t_p->sibling )
    if (strcmp((char *) t_p->name, (char *) cp) == 0)
    {
      Fm.tree.current= t_p;
      break;
    }
 
  if ( !t_p )
  {
    /* Create a folder in the tree */
    if ((t_p = (Tree_Pane_Object *)
        LINT_CAST(fm_malloc((unsigned) (sizeof(Tree_Pane_Object))))) == NULL ||
       (t_p->name = (WCHAR *) fm_malloc((unsigned)strlen((char *) cp)+1))==NULL)
    {
      fm_busy_cursor(FALSE, wno) ;
      return;
    }
 
    t_p->parent = Fm.tree.current;
    if (Fm.tree.current->child)
      Fm.tree.current->child->sibling = t_p;
    else
      Fm.tree.current->child = t_p;
    t_p->child = NULL;
    STRCPY((char *) t_p->name, (char *) cp);
    t_p->mtime = 0;
    t_p->status = 0;
    t_p->sibling = NULL;
    Fm.tree.current= t_p;
    draw = TRUE;
  }
 
  if (draw)
  {
    fm_drawtree(TRUE);
    fm_visiblefolder(Fm.tree.current);
  }
  else
    fm_showopen();

  fm_busy_cursor(FALSE, wno) ;
}


/*
 *  generic function to open a given object
 */
int
open_object(fpo, path, wno, x, y, method, use_subframe, use_editor, use_args)
File_Pane_Object *fpo ;			/* object to open */
char *path ;				/* path where object is located */
int wno ;				/* window number */
int x, y ;				/* x & y coord to open object */
char *method ;				/* custom open method to use */
Boolean use_subframe ;			/* use subframe to display dir? */
Boolean use_editor ;			/* force use of editor? */
Boolean use_args ;			/* use args on goto line? */
{
  extern char *get_open_method(), *get_default_open_method() ;
  int error ;
  char cmd[MAX_CMD_LEN+1] ;
  
  if ( !fpo ) {
    fm_msg(TRUE, EGET("Cannot open invalid object")) ;
    return 0 ;
  }

  cmd[0] = NULL ;
 
  if ( !method )	/* use default open method */
  {
    char *om ; 			/* open method ptr */

    if ( use_editor )
      om = get_default_open_method(fpo, use_editor) ;
    else
      om = get_open_method(fpo) ;
    if ( om )
      STRCPY(cmd, (char *)om) ;
  }
  else 
    STRCPY(cmd, (char *)method) ;

  if ( cmd && !isempty((WCHAR *)cmd) )
  {
    char *args = NULL ;

    if ( use_args )
    {

/* If the open method doesn't contain $ARG, the append it to the end. */

      if (strstr(cmd, "$ARG") == NULL) STRCAT(cmd, "$ARG") ;

      args = (char *)xv_get(Path_item, PANEL_VALUE) ;
      if ( !args || isempty((WCHAR *) args) )
      {
        if ( notice(EGET("No arguments found on goto line"), 
                    MGET("Continue"), MGET("Cancel")) )
          args = NULL ;		/* continue with null args */
        else
          return FALSE ;      	/* stop if user cancels */
      }
    }

    /* expand $FILE & $ARG */
    (void) expand_keywords(cmd, path, (char *) fpo->name, args) ;
 
    fm_msg(FALSE,  MGET("Opening %s -- errors may display on console or cmdtool"), 
           fpo->name);

    if (!use_editor && fm_get_app_type((char *) fpo->name) == FM_SHELL_APP)
      {
        char temp[MAX_CMD_LEN+1] ;
        int reply ;

/* Does it look like it should be run in a shell?  If so, prompt user. */

        reply = (int) notice_prompt(Fm.frame[wno], NULL,
                                    ALERT_MESSAGE_STRINGS,
                                            Fm.msg[MAPPINSHELLTOOL], 0,
                                    ALERT_BUTTON, Fm.msg[MYES],    1,
                                    ALERT_BUTTON, Fm.msg[MNO],     2,
                                    ALERT_BUTTON, Fm.msg[MCANCEL], 0,
                                    0) ;
        if (!reply) return ;
        if (reply == 1)
          {
            SPRINTF(temp,
              "shelltool -Wl \"Press return to quit.\" sh -c \"%s;read ans\"",
              cmd) ;
            STRCPY(cmd, temp) ;
            if (fm_run_str(cmd, FALSE)) FM_SHOWERR() ;
            return ;
          }
      }

    fm_busy_cursor(TRUE, wno) ;
    error = fm_run_str(cmd, FALSE) ;
    fm_busy_cursor(FALSE, wno) ;
    if (error)
    {
      fm_msg(TRUE,  MGET("Unable to open %s"), fpo->name);
      return FALSE ;      	/* stop if error detected */
    }
  }
  else if ( fpo->type == FT_DIR )
  {
    fm_msg(FALSE,  MGET("Opening %s"), fpo->name);
    if ( use_subframe )
      fm_new_folder_window(path, (char *)fpo->name, x, y);
    else
      open_dir(fpo, wno) ;
  }
  else
  {
    SPRINTF(cmd, EGET("No open method defined for %s"), fpo->name) ;
    (void)notice(cmd, "Ok", NULL) ;
    return FALSE ;      /* stop if error detected */
  }
  return(TRUE) ;
}


/*
 *  generic function to open selected files in all or some windows.  
 */
int
open_files(wno, x, y, method, use_subframe, use_editor, use_args)
int wno ;				/* wno to check for selected files */
int x, y ;				/* x & y coord to open object */
char *method ;				/* custom open method to use */
Boolean use_subframe ;			/* use subframe to display dir? */
Boolean use_editor ;			/* force use of editor? */
Boolean use_args ;			/* use args on goto line? */
{
  register File_Pane_Object **cp, **lp;  /* current, last ptr */
  register int i ;
  int start = 0, end = Fm.num_win-1 ; 	/* start & end windows */
  Boolean found = FALSE ;
 
  if (wno != ALL_WINDOWS) 		/* if all panes are to be checked */
    start = end = wno ; 		/* set start & end appropiately */

  if ( Fm.tree.selected )
  {
    fm_msg(FALSE,  MGET("Opening %s"), Fm.tree.selected->name) ;
    if (Fm.treeview) 
      fm_open_folder(NULL, NULL) ;
    else             
      fm_open_path() ;
    return(1) ;
  }
 
  for (i=start; i<=end; i++)     /* loop thru affected windows */
  {
    /* loop thru selected items in window */
    fm_chdir(i) ;
    cp = Fm.file[i]->object ;
    lp = Fm.file[i]->object + Fm.file[i]->num_objects ;
    for ( ; cp != lp; cp++ )
      if ( (*cp)->selected )
      {
        found = TRUE ;
        open_object(*cp, (char *) Fm.file[i]->path, i, x, y, method, 
                    use_subframe, use_editor, use_args) ;
      }
  }
 
  if (found == FALSE)
    fm_msg(TRUE, EGET("No Files Selected")) ;
  return(1) ;
}

Boolean
valid_filename(file)
char *file ;
{
  register char *cp, *ip ;         	/* current ptr, invalid char ptr */
  char invalid_chars[16] ;		/* array of invalid filename chars */

  if ( !file || isempty((WCHAR *)file) ) {
    fm_clrmsg();  			/* clear "renaming..." prompt */
    return FALSE ;			/* no error message for this */
  }
 
/*
 *  Check for invalid chars in the filename.  In UNIX, there seems
 *  to be only two chars which do this: NULL and slash.  The 
 *  following code is overkill, but left in just in case we want
 *  to add other chars to filter.
 */
  (void)sprintf(invalid_chars, "/") ;
  for ( cp = file ; *cp ; cp++ )
  {
    for ( ip = invalid_chars ; *ip && *ip != *cp ; ip++ ) continue ;

    if ( *ip == *cp )
    {
      if ( isprint(*ip) )
        fm_msg(TRUE, EGET("Filenames cannot use the \"%c\" character"), *ip) ;
      else 
        fm_msg(TRUE, EGET("Invalid character used in filename")) ;

      return FALSE ;
    }
  }

  return TRUE ;
}

void
stop_rename()
{
  int nlen, tlen ;
  Tree_Pane_Object *t_p;      /* Tree pointer */
  char *s, new_name[128];     /* New name */
  File_Pane_Object *f_p = Fm.file[Fm.curr_wno]->object[Renamed_file] ;

  Renaming = FALSE ;
  if (!Rename_panel) goto leave_rename ;

/* Copy filename before it is destroyed by XV_DESTROY_SAFE call */

  s = (char *)xv_get(Rename_item, PANEL_VALUE);

  (void)xv_destroy_safe(Rename_panel) ;
  Rename_panel = NULL ;

  if (!valid_filename(s)) goto leave_rename ;

  strcpy(new_name, s) ;

  if ( EQUAL((char *)f_p->name, new_name) ) {
    fm_clrmsg() ;
    goto leave_rename ;		/* assume abort -- no err msg */
  }

  if (access(new_name, F_OK) == 0)
    fm_msg(TRUE, Fm.msg[MEEXIST], (int)new_name);
  else if (rename((char *) f_p->name, new_name) == -1)
    fm_msg(TRUE, Fm.msg[MERENAME],
      (int)sys_errlist[errno], (int) f_p->name);
  else
  {
    WCHAR *m_p;

    /* Change name in tree */

    if (f_p->type == FT_DIR)
    {
      for (t_p = Fm.tree.current->child; t_p; t_p = t_p->sibling)
        if (strcmp((char *) t_p->name, (char *) f_p->name) == 0)
          break;

      if (t_p)
      {
        nlen = strlen(new_name) ;
        tlen = strlen((char *) t_p->name) ;
        if (nlen > tlen)
        {
          m_p = (WCHAR *) fm_malloc((unsigned)strlen(new_name)+1);
          if (m_p == NULL) {
            fm_msg(TRUE, MGET("Unable to rename %s"), f_p->name) ;
            goto leave_rename ;
          }
          free(t_p->name);
          t_p->name = m_p;
        }
        STRCPY((char *) t_p->name, new_name);
        fm_sort_children(t_p->parent);
      }
      if (Fm.treeview)
        fm_drawtree(FALSE);
    }
 
    m_p = (WCHAR *) fm_malloc((unsigned)strlen(new_name)+1);
    if (m_p)
    {
      free(f_p->name);
      f_p->name = m_p;
      STRCPY((char *) f_p->name, new_name);
      fm_clrmsg();  /* clear "renaming..." prompt */
    } else {
      fm_msg(TRUE, MGET("Unable to rename %s"), f_p->name) ;
      goto leave_rename ;
    }
 
    /* Name spacing might change */
    f_p->width = fm_strlen(new_name);
    fm_match_files(Fm.curr_wno, new_name, FALSE) ;
  }

leave_rename:
  set_timer(Fm.interval);	/* turn timer repaint check back on */
}


int
fm_match_files(wno, pattern, open)     /* Select files which match pattern */
  int wno;           /* Window number to match against (or ALL_WINDOWS). */
  char *pattern;      /* Regular expression */
  Boolean open;       /* Open matched file(s)? */
{
  register File_Pane_Object **f_p, **l_p;  /* Files array pointers */
  register int i, j;      /* Index */
  register int y = FM_EMPTY;
  int w;
  int swno = 0;           /* Start window number to match against. */
  int ewno = Fm.num_win;  /* End window number ro match against. */

  fm_treedeselect();      /* Turn off old selections */

  if (wno != ALL_WINDOWS)
    {
      swno = wno;
      ewno = wno + 1;
    }
  for (j = swno; j < ewno; j++)
  for (f_p = Fm.file[j]->object, 
       l_p = Fm.file[j]->object + Fm.file[j]->num_objects, i = 0;
       f_p < l_p; f_p++, i++)
    if (b_match((char *) (*f_p)->name, pattern) == 1)
    {
      if (!(*f_p)->selected)
      {
        (*f_p)->selected = TRUE;

/*  The following two lines were added, so that if a file which is to be
 *  opened is currently unchecked, then a valid file type will be available
 *  by the time open_object is entered.
 */
        if ((*f_p)->type == FT_UNCHECKED)
          my_stat((char *) Fm.file[j]->path, f_p) ;

        if ((*f_p)->x) draw_ith(i, j) ;

        if ( open ) 
/*
 *  open file in window[j] at no particular position, 1-copy only, 
 *  using default open method, no subframes, no editor, no args.
 */
          open_object(*f_p, (char *) Fm.file[j]->path, j, NULL_X, NULL_Y,
                      NULL, FALSE, FALSE, FALSE) ;

      }
      if (y == FM_EMPTY) {
        y = i;
        w = j;
      }
    }
    else if ((*f_p)->selected)
    {
      /* Turn off old selections */

      (*f_p)->selected = FALSE;
      if ((*f_p)->x) draw_ith(i, j) ;
    }

  if (y != FM_EMPTY) fm_scroll_to(y, w) ;   /* Scroll the first into view. */
  else {
    fm_msg(TRUE, Fm.msg[MEFIND], (int)pattern);
    return(0) ;
  }
  return(1) ;
}


int
fm_scroll_to(n, w)     /* Scroll to given file index in given window. */
int n, w ;
{
  Scrollbar vsb ;
  Xv_Window pw_view ;
  int noperline ;

  pw_view = xv_get(Fm.file[w]->pw, CANVAS_PAINT_VIEW_WINDOW) ;
  vsb     = xv_get(Fm.file[w]->canvas, OPENWIN_VERTICAL_SCROLLBAR, pw_view) ;
  if (Fm.display_mode == VIEW_BY_LIST && Fm.listopts) noperline = 1 ;
  else noperline = Maxfilesperline[w] ;

  scrollbar_scroll_to(vsb, n / noperline) ;
}


/* 
 *  Deselect any selected objects in a given window 
 */
int
fm_filedeselect(wno)       
int wno ;
{
  register File_Pane_Object **curr, **last;  /* Files array pointers */
  register int i, j, end = Fm.num_win ;

  if ( wno != ALL_WINDOWS ) 
  {
    j = wno ;
    end = wno+1 ;
  }

  for (j = 0; j < end ; j++)
  {
    curr = Fm.file[j]->object ;
    last = Fm.file[j]->object + Fm.file[j]->num_objects ;
    for (i = 0; curr < last ; curr++, i++)
      if ((*curr)->selected)
      {
        (*curr)->selected = FALSE;
        draw_ith(i, j);
      }
  }
}


static WCHAR *
fmtmode(lp, flags)    /* Display list mode permissions */
  WCHAR *lp;
  int flags;
{
  static int m1[] = { 1, S_IREAD>>0, 'r', '-' };
  static int m2[] = { 1, S_IWRITE>>0, 'w', '-' };
  static int m3[] = { 3, S_ISUID|(S_IEXEC>>0), 's', S_IEXEC>>0, 'x', 
        S_ISUID, 'S', '-' };
  static int m4[] = { 1, S_IREAD>>3, 'r', '-' };
  static int m5[] = { 1, S_IWRITE>>3, 'w', '-' };
  static int m6[] = { 3, S_ISGID|(S_IEXEC>>3), 's', S_IEXEC>>3, 'x', 
        S_ISGID, 'S', '-' };
  static int m7[] = { 1, S_IREAD>>6, 'r', '-' };
  static int m8[] = { 1, S_IWRITE>>6, 'w', '-' };
  static int m9[] = { 2, S_ISVTX, 't', S_IEXEC>>6, 'x', '-' };
  static int *m[] = { m1, m2, m3, m4, m5, m6, m7, m8, m9};
  int **mp;

  for (mp = &m[0]; mp < &m[sizeof(m)/sizeof(m[0])]; ) {
    register int *pairp = *mp++;
    register int n = *pairp++;

    while (n-- > 0) {
      if ((flags&*pairp) == *pairp) {
        pairp++;
        break;
      } else
        pairp += 2;
    }      
    *lp++ = *pairp;
  }
  return (lp);
}


/*
 *  Checks to see if a directory is a typed directory, i.e. requiring
 *  special icons, behavior, etc. 
 */
char *
typed_dir(dir)
char *dir ;		/* full pathname of dir to check */
{
  struct stat fstatus ;
  static char buf[MAXPATH] ;

/* KLUDGE - need to expand to search for multiple dot files */

  sprintf(buf, "%s/%s", dir, ".wui");
  if (stat(buf, &fstatus) == 0) {
    if ((fstatus.st_mode & S_IFMT) == S_IFREG)
      return(buf) ;
  }
  return(NULL) ; 
}


static int
my_stat(path, f_p)
  char *path;
  register File_Pane_Object **f_p;
{
  struct stat fstatus;
  int l;              /* Path length */
  int get_info = TRUE ;     /* Set FALSE to ignore Classing Engine info. */
  BYTE idepth;        /* XPM (by content) image depth. */
  extern char *get_type_name() ;
  extern CE_ENTRY get_tns_entry() ;

  /* Use full path name; we may not be in this directory! */
  l = strlen(path);
  path[l++] = '/';
  STRCPY(path+l, (char *) (*f_p)->name);
 
  if (stat(path, &fstatus) == 0)
  {
    if ((fstatus.st_mode & S_IFMT) == S_IFDIR)
    {
      (*f_p)->type  = FT_DIR;
      (*f_p)->color = Fm.folder_color;
    }
    else if ((fstatus.st_mode & S_IFMT) == S_IFREG)
    {
      if (fstatus.st_mode & S_IEXEC)
      {
        (*f_p)->type  = FT_APP;
        (*f_p)->color = FM_APP_COLOR;
      }
      else if (fstatus.st_mode & S_IFREG)
      {
        (*f_p)->type  = FT_DOC;
        (*f_p)->color = FM_DOC_COLOR;
      }
    }
    else
    {
      (*f_p)->type  = FT_SYS;
      (*f_p)->color = FM_APP_COLOR;
    }

    (*f_p)->mode  = fstatus.st_mode;
    (*f_p)->nlink = fstatus.st_nlink;
    (*f_p)->uid   = fstatus.st_uid;
    (*f_p)->gid   = fstatus.st_gid;
    (*f_p)->mtime = fstatus.st_mtime;
    (*f_p)->ctime = fstatus.st_ctime ;
    (*f_p)->size  = fstatus.st_size;
  }
  else
  {
    (*f_p)->type  = FT_BAD_LINK;
    (*f_p)->color = FM_APP_COLOR;
  }
 
  /* get the type namespace entry handle and icon colors */

  (*f_p)->tns_entry = NULL ;
  if ( (*f_p)->type == FT_DIR )
  {
    (*f_p)->icon_fg_index = get_default_fg_index( (*f_p)->type ) ;
    (*f_p)->icon_bg_index = get_default_bg_index( (*f_p)->type ) ;
  }
  /* else fg/bg will be gotten later */
  (*f_p)->color = NULL ;
 
#ifdef TYPEDIR
/* check for typed directories */

/* KLUDGE - need to fine-tune for performance */

  if ( Fm.display_mode != VIEW_BY_LIST &&  (*f_p)->type == FT_DIR) 
  {
    char *dot_file = NULL ;

    if ( (dot_file = typed_dir(path)) != NULL ) {
      (*f_p)->tns_entry     = get_tns_entry(*f_p, dot_file) ;
      (*f_p)->icon_fg_index = get_fg_index(*f_p) ;
      (*f_p)->icon_bg_index = get_bg_index(*f_p) ;
      (*f_p)->color = NULL ;
    }
  }
#endif TYPEDIR

  if ( (*f_p)->type != FT_DIR )
  {
 
#ifdef TYPEDIR

/* KLUDGE - find proper way to find and discard typed directory files */

    if ( (strcmp(".wui", (*f_p)->name)) == 0)
      (*f_p)->fpo_icon = NULL ;
    else
#endif TYPEDIR

/*  The following it to prevent files on optical jukeboxes such as EPOCH
 *  systems from being staged in, because the Classing Engine needs to read
 *  the first block of information.
 *
 *  If the blocks field of a stat(2) call is zero, then the file is completely
 *  staged out, and the Classing Engine should not be called.
 *
 */
    if (!fstatus.st_blocks) get_info = FALSE ;
    if (get_info) (*f_p)->tns_entry = get_tns_entry(*f_p, path) ;

    (*f_p)->icon_fg_index = get_fg_index(*f_p) ;
    (*f_p)->icon_bg_index = get_bg_index(*f_p) ;
    (*f_p)->color = NULL ;

/*  If we are viewing by content, then check for a variety of formats:
 *  The following formats are currently supported:
 *
 *  Sun rasterfile format - 1 bit depth.
 *  Sun icon format       - 1 bit depth.
 *  X bitmap file format  - 1 bit depth.
 *  XPM (X pixmap) format - 8 bit depth.
 *
 *  If one of these is found, the image is read in and converted to a 64x64
 *  server image, reducing the image if needed.
 */
    if (Fm.display_mode == VIEW_BY_CONTENT)
      {
        (*f_p)->image_depth = 1 ;
        if (Fm.content_types & CON_MONO_IMAGE)
          (*f_p)->image = (Pixrect *) get_raster_content(path) ;
        if ((*f_p)->image == NULL && Fm.content_types & CON_MONO_ICON)
          (*f_p)->image = (Pixrect *) get_icon_content(path) ;
        if ((*f_p)->image == NULL && Fm.content_types & CON_MONO_IMAGE)
          (*f_p)->image = (Pixrect *) get_bitmap_content(path) ;
        if ((*f_p)->image == NULL && Fm.content_types & CON_COLOR_ICON)
          {
            (*f_p)->image = (Pixrect *) get_xpm_content(path, &idepth) ;
            if ((*f_p)->image == NULL) (*f_p)->image_depth = idepth ;
          }                 
      }
  }
  path[l-1] = NULL;
}



/*ARGSUSED*/
static int
yp_collect_names(status, key, keylen, val, vallen, junk)
  int status;
  char *key;
  int keylen;
  char *val;
  int vallen;
  char *junk;
{
  register File_Pane_Object **f_p;

  if (Fm.stopped || status != YP_TRUE)
    return(1);
  if (keylen == 0)
    return(0);

  /* We're only interested in machines from our local network */
  if (strncmp(val, Network, strlen(Network)))
    return(0);

  /* Allocate more memory to file array */
  if (Fm.file[YP_wno]->num_objects == Max_alloc[YP_wno])
    if (alloc_more_files(YP_wno) == FALSE)
      return(1);

  f_p = Fm.file[YP_wno]->object + Fm.file[YP_wno]->num_objects ;
  if (((*f_p)->name = (WCHAR *) fm_malloc((unsigned) (keylen+1))) == NULL)
    return(1);
  STRNCPY((char *) (*f_p)->name, key, keylen);
  (*f_p)->name[keylen] = NULL;

  /* Get name length */

  (*f_p)->width = (short) fm_strlen((char *) (*f_p)->name);
  if ((*f_p)->width > Widest_name[YP_wno])
    Widest_name[YP_wno] = (*f_p)->width;
  (*f_p)->image = NULL;
  (*f_p)->type = FT_DIR;
  (*f_p)->color = Fm.folder_color;
  (*f_p)->fpo_icon = NULL;
  (*f_p)->mode = S_IFDIR;
  (*f_p)->nlink = 1;
  (*f_p)->uid = 0;
  (*f_p)->gid = 0;
  (*f_p)->mtime = time((time_t *)0);
  (*f_p)->ctime = (*f_p)->mtime ;
  (*f_p)->size = 0;
  Fm.file[Fm.curr_wno]->num_objects++ ;

  return(0);
}


void
make_arrays()     /* Make dynamic arrays, create main frame ... */
{
  int i, n ;

  n = Fm.maxwin ;

  if (n > MAXWIN)
    Fm.frame = (Frame *)
                LINT_CAST(realloc((char *) Fm.frame, sizeof(Frame *) * n)) ;

  Fm.file  = (File_Pane **)
              LINT_CAST(fm_malloc((unsigned) sizeof(File_Pane **) * n)) ;
  Fm.mtime = (time_t *)
              LINT_CAST(fm_malloc((unsigned) sizeof(time_t *) * n)) ;

  Last_visit      = (int *)
                    LINT_CAST(fm_malloc((unsigned) sizeof(int *)   * n)) ;
  Last_visit_time = (time_t *)
                    LINT_CAST(fm_malloc((unsigned) sizeof(int *)   * n)) ;
  Maxfilespercol  = (int *)
                    LINT_CAST(fm_malloc((unsigned) sizeof(int *)   * n)) ;
  Maxfilesperline = (int *)
                    LINT_CAST(fm_malloc((unsigned) sizeof(int *)   * n)) ;
  Incx            = (int *)
                    LINT_CAST(fm_malloc((unsigned) sizeof(int *)   * n)) ;
  Startx          = (int *)
                    LINT_CAST(fm_malloc((unsigned) sizeof(int *)   * n)) ;
  Widest_name     = (short *)
                    LINT_CAST(fm_malloc((unsigned) sizeof(short *) * n)) ;
  Canvas_height   = (int *)
                    LINT_CAST(fm_malloc((unsigned) sizeof(int *)   * n)) ;
  Max_alloc       = (int *)
                    LINT_CAST(fm_malloc((unsigned) sizeof(int *)   * n)) ;

  for (i = 0; i < n; i++)
    {
      Fm.file[i] = (File_Pane *)
                   LINT_CAST(fm_malloc((unsigned) sizeof(File_Pane))) ;

      Last_visit[i] = FM_EMPTY ;
      Incx[i]       = 1 ;
    }
}


static int
get_yplist(wno)     /* Get list of local net m/cs */
  int wno;
{
  static char *domain_name = NULL;
  struct ypall_callback ypinfo;
  char buf[256];
  FILE *fp;
  char *s_p;
 
  /* Use Yellow pages hosts map */
  if (!domain_name)
    YP_GET_DEFAULT_DOMAIN(&domain_name);
 
  if (Network[0] == NULL)
    if ((fp = fopen("/etc/hosts", "r")) != NULL)
    {
      /* Look for the local network number */
      while (fgets(buf, sizeof(buf), fp))
        if (*buf >= '0' && *buf <= '9')
        {
          if ((s_p = strrchr(buf, '.')) != NULL)
            *s_p = NULL;
          STRCPY(Network, buf);
          break;
        }
      FCLOSE(fp);
    }
    else
      return;
 
  YP_wno = wno;
  ypinfo.data = NULL;
  ypinfo.foreach = yp_collect_names;
 
  fm_msg(FALSE, MGET("Looking for machines on local network...")) ;
  Fm.stopped = FALSE;
  if (yp_all(domain_name, "hosts.byname", &ypinfo))
    fm_msg(TRUE, "YP: %s", (int)sys_errlist[errno]);
  else
    fm_clrmsg();
}


/* 
 *  rename panel interpose proc
 */
Notify_value
rename_panel_interpose_proc(panel, event, arg, type)
Panel panel ; 
Event *event ; 
Notify_arg arg ; 
Notify_event_type type ;
{
  switch ( event_action(event) ) 
  {

  case WIN_REPAINT :
/* XXX kludge to get around XView's inability to do input focus */
    XV_SET(panel, WIN_SET_FOCUS, 0) ;  /* set input focus on the panel */
    break ;

  default :
    break ;

  } /* switch */

  return(notify_next_event_func(panel, (Notify_event) event, arg, type));
}


/* 
 *  Rename a file by creating a text panel item and placing it on the
 *  canvas for the user to edit.
 */

int
fm_rename(wno, i)
  int wno;	/* window pane number where file is located */
  int i;	/* file index number for file */
{
  int x, y, len ;
  static WCHAR file[128] ;
 
  STRNCPY((char *) file, (char *) Fm.file[wno]->object[i]->name, 128) ;

  if (!Fm.writable) {
    /* unable to rename in current folder */
    fm_msg(TRUE, Fm.msg[MERENAMEPERM], file);
    return ;
  }

  Renamed_file = i;	/* save to stop editing later */
  x = text_x_coord(Renamed_file, wno) ;
  y = text_y_coord(Renamed_file, wno) ;
  len = strlen((char *) file) ;

  /* make sure a minimum length is used */
  if (len < 7) len = 7 ;

  if (Rename_panel) (void) xv_destroy_safe(Rename_panel) ;

/* Create a panel & panel item to place on frame -- note you need 
 * to create a new one each time since it's parent can be any subframe
 */

  Rename_panel = (Panel)xv_create(Fm.frame[wno], PANEL,
    XV_SHOW, 		FALSE,
    WIN_X, 		x,
    WIN_Y, 		y,
    WIN_HEIGHT, 	Fm.filev.font_size.y+4,
    WIN_COLUMNS, 	len+1,
    XV_HELP_DATA,	"filemgr:Rename",
    0) ;

  if (Fm.color) fm_set_colormap(Rename_panel);

  Rename_item = xv_create(Rename_panel, PANEL_TEXT, 
    PANEL_NOTIFY_PROC, 	stop_rename,
    PANEL_VALUE_DISPLAY_LENGTH, len,
    PANEL_VALUE_STORED_LENGTH, 	255,
    XV_X,                       1,
    XV_Y,                       1,
    PANEL_VALUE, 	file,
    XV_HELP_DATA, 	"filemgr:Rename",
    PANEL_TEXT_SELECT_LINE,	/* highlight entire line (V3+) */
    0);

  window_fit_width(Rename_panel);

  (void)notify_interpose_event_func(Rename_panel, 
                                    rename_panel_interpose_proc, NOTIFY_SAFE);

  XV_SET(Rename_panel, XV_SHOW, TRUE, 0) ;	/* make panel visable */

  /* put up "Renaming %s ..." message */
  fm_msg(FALSE, Fm.msg[MRENAME], (int)file);
  set_timer(0);				/* turn timer repaint check off */
  Rename_wno = wno ;
  Renaming = TRUE ;
}
