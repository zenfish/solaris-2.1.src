#ifndef lint
static char sccsid[]="@(#)fm.tree.c	4.10 11 Jun 1992 Copyright (c) 1987-1991 Sun Microsystems, Inc.";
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
#include <sys/param.h>
#include <sys/stat.h>
#include <sys/file.h>
#include <dirent.h>

#include <xview/xview.h>
#include <xview/panel.h>
#include <xview/canvas.h>
#include <xview/scrollbar.h>
#include <xview/alert.h>
#include <xview/font.h>
#include <xview/xv_xrect.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>

#include "fm.h"
#include "fm.extern.h"

unsigned short panning_image[] = {
#include "panning.cursor"
} ;

#define MAXSTACKDEPTH   5    		/* Folder overlap depth */
#define THRESHOLD   4    		/* Pixels before object move*/

static short Xpos;      		/* Tree position global */
static short Xmax, Ymax;    		/* Width, height of canvas */
static int Npath;      			/* Number of path buttons */
static Tree_Pane_Object *Chosen;    	/* Chosen folder (mouse()) */
static Tree_Pane_Object *Lastselected; 	/* Last node selected */
static BYTE Lasttype ;			/* type of last node selected */
static Tree_Pane_Object *Mouse_stack[MAXSTACKDEPTH+1];  /* Selection in folder stack */
static Tree_Pane_Object *Child;      	/* Descendant node */
static Boolean Found_child;    		/* Did we find it? */
static short Fontwidth[256];    	/* Tree font character widths */
static int StateChanged;    		/* Switch between tree/path */
static int ascent, descent; 		/* to factor ascent and descent of strings */
Drawable Txid;        			/* Xid of tree canvas */
Xv_Font Fm_tree_font;

extern Boolean Renaming ;               /* Renaming a file? */
extern int wno_key ;       		/* XV_KEY_DATA key to attach wno to. */

#ifdef OW_I18N
static XFontSet font_set;
static XFontSetExtents	*font_extents ;
#else
int font_set;  				/* dummy to avoid compilation errors */
#endif

GCS  gcs;      				/* struct of gc's for tree drawing */

/* XXX kludge - using this global to stop start_dnd() from printing a
 * generic dnd error message.  Can't think of a better way to do it
 * for now.
 */
Boolean Show_dnd_error = TRUE ;	

enum tree_select_type { TREE_UNIQUE_SELECTION, TREE_EXTEND_SELECTION } ;

extern void do_new_dnd_drop() ;
extern void resize_window_drop_sites() ;
extern void start_dnd() ;
extern Event_Context setup_event_context() ;

static void tree_select_item() ;
static Boolean tree_another_messed_up_resize() ;
static Event_Context tree_check_if_over_item() ;

static Tree_Pane_Object *path_chosen();
static Tree_Pane_Object *mouse();
void tree_rop(), tree_invert();
void erase_folder(), draw_selected_folder() ;

/* Variables and definitions associated with dynamic tree pane folder icons. */

#define  MAXTICONS  6          /* Maximum number of tree folder icons. */

/*  To cut down on the amount of code that has to be modified to get the
 *  dynamic tree pane folders working, the following four variables have
 *  been added. There equivalent definitions have been removed from fm.h
 *
 *  NOTE: This code should be tidied up after sundae.
 */

static int SCROLL_UNIT  ; 	/* Scrolling increment */
static int SB_HEIGHT ;  	/* width of scrollbars */
static int PATH_HEIGHT ;  	/* TREE_GLYPH_HEIGHT + MARGIN*2 + SCROLLBAR */
static int TREE_GLYPH_HEIGHT ; 	/* Height of the created server images. */
static int TREE_GLYPH_WIDTH ;  	/* Width of the created server images. */

/*static int nochars = 3 ;*/   	/* Minimum no. of chars. per row in icons. */
static int norows  = 2 ;       	/* Number of rows of characters in icons. */

/* Tree folder server images. */
static Server_image sv[MAXTICONS] = { NULL, NULL, NULL, NULL, NULL, NULL } ;

static int sv_x ;       /* X position of top corner of icon in server image. */
static int sv_y ;       /* Y position of top corner of icon in server image. */
static int sv_w ;       /* Width of the drawn icon in the server image. */
static int sv_h ;       /* Height of the drawn icon in the server image. */
static int sv_tw ;      /* Width of the drawn icons folder tab. */
static int sv_th ;      /* Height of the drawn icons folder tab. */
static XFontStruct *fontstruct ;

Drawable tsv_xid[MAXTICONS] ;  /* Xids for tree folder server images. */

/* The pertinant colors to use in filemgr are the panel fore and background
 * colors, and the window fore and background colors.
 */
XPixel Folder_fg ;		/* foreground color index */
XPixel Folder_bg ;		/* background color index */
XPixel Panel_fg ;	
XPixel Panel_bg ;
XPixel Window_fg ;
XPixel Window_bg ;

static Boolean tree_another_messed_up_resize P((Event_Context)) ;

static Event_Context tree_check_if_over_item P((Event_Context)) ;

static int add_children           P((register Tree_Pane_Object *, Boolean *)) ;
static int add_parent             P((Tree_Pane_Object *)) ;
static int calc_tree              P((register Tree_Pane_Object *, int)) ;
static int compare_child          P((Tree_Pane_Object *,
                                     Tree_Pane_Object *, Boolean *)) ;
static int compare_name           P((Tree_Pane_Object **,
                                     Tree_Pane_Object **)) ;
static int descendant             P((register Tree_Pane_Object *)) ;
static int display_tree           P((register Tree_Pane_Object *)) ;
static int draw_path              P(()) ;
static int expand_all             P((register Tree_Pane_Object *)) ;
static int expand_node            P((register Tree_Pane_Object *, Boolean *)) ;
static int fm_adjust_tree_pan_sb  P((Scrollbar, int)) ;
static int mouse_recursive        P((register int, register int,
                                     register Tree_Pane_Object *)) ;
static int strwidth               P((register WCHAR *)) ;
static int tree_finish_panning    P((Event_Context, Xv_Window)) ;
static int wrap_text_on_folder    P((register Tree_Pane_Object *, int, int)) ;

static Notify_value tree_event    P((Canvas, register Event *,
                                     Notify_arg, Notify_event_type)) ;
static Notify_value tree_pw_event P((Xv_window, register Event *,
                                     Notify_arg, Notify_event_type)) ;

static Tree_Pane_Object *mouse       P((int, int, Tree_Pane_Object *)) ;
static Tree_Pane_Object *path_chosen P((register int, register int)) ;

static void draw_folder           P((Tree_Pane_Object *, int)) ;
static void fm_tree_join          P((Xv_Window)) ;
static void fm_tree_split         P((Xv_Window, Xv_Window, int)) ;
static void init_gcs              P((GCS *)) ;
static void tree_repaint          P((Canvas, Xv_Window, Display *,
                                     Xv_Window, Xv_xrectlist *)) ;
static void tree_select_item      P((Event_Context, enum tree_select_type)) ;


int
fm_create_tree_canvas()
{
  extern XPixel get_default_bg_index(), get_default_fg_index() ;
  extern unsigned long ds_x_index(), ds_x_pixel() ;
  static void fm_tree_split(), tree_repaint(), init_gcs();
  static void fm_tree_join() ;
  static Notify_value tree_event(), tree_pw_event() ;
  register int i;   /* Index */
  char s[2];      /* For font character */
  register XFontStruct *font_info;
  Server_image panning_sv ;
  Xv_Font font;    /* Tree font (Xv_Font format) */
  Xv_Window	first_pw;
  Xv_Window     first_view ;
  int		sb_width() ;

  if (wno_key == -1)
    wno_key = xv_unique_key() ;  /* Initialise key to associate wno with. */

  if (defaults_exists("font.name", "Font.Name"))
    font = (Xv_Font ) xv_get(Fm.frame[0], XV_FONT) ;
  else

/* Setup tree font */
#ifdef OW_I18N
  font = (Xv_Font )xv_find(Fm.frame[0], FONT,
			   FONT_FAMILY,    FONT_FAMILY_SANS_SERIF,
			   FONT_STYLE,     FONT_STYLE_NORMAL,
			   FONT_SCALE,     WIN_SCALE_SMALL,
			   0);
#else
  font = (Xv_Font ) xv_find(Fm.frame[0], FONT,
                            FONT_FAMILY, FONT_FAMILY_LUCIDA,
                            FONT_STYLE,  FONT_STYLE_NORMAL,
                            /*FONT_SIZE,   10,*/
			    FONT_SCALE, WIN_SCALE_SMALL,
                            0) ;
#endif

  if (!font)
    {
      fm_msg(TRUE, MGET("Lucida font unavailable, using frame font")) ;
      font = (Xv_Font ) xv_get(Fm.frame[0], XV_FONT) ;
    }

  Fm_tree_font = font ;

/*  Create the server images used with the tree pane. These are dependent
 *  on three values:
 *   a) the size of the bounding box for a single character of the font
 *      used to display the directory names in the tree pane.
 *   b) the minimum number of characters in each row in the folder icon.
 *      This value is currently hard-wired to 5 (see note below).
 *   c) the number of rows of characters to display. This value is currently
 *      hard-wired to 2 (see note below).
 *
 *  XXX: These three values should really be determined from lines in the
 *       users .filemgrc file, but said file needs to be in the new format
 *       before this is possible.
 */
#ifdef OW_I18N
  font_set = (XFontSet)xv_get(Fm_tree_font, FONT_SET_ID);
#else
  font_set = NULL;
#endif

  fontstruct = (XFontStruct *) xv_get(Fm_tree_font, FONT_INFO) ;
  gen_tree_folders(fontstruct, nochars, norows, &sv_x, &sv_y, &sv_w, &sv_h,
                   &sv_tw, &sv_th, &TREE_GLYPH_WIDTH, &TREE_GLYPH_HEIGHT) ;
  PATH_HEIGHT = TREE_GLYPH_HEIGHT + MARGIN*2 + 21 ;
  SCROLL_UNIT = TREE_GLYPH_HEIGHT ;

#ifdef SEPTREE
  if (Fm.septree == TRUE)
    {
      Fm.tree.frame = xv_create(Fm.frame[0],          FRAME,
                                FRAME_INHERIT_COLORS, TRUE,
                                FRAME_SHOW_FOOTER,    FALSE,
                                FRAME_LABEL,          LGET("Path View"),
                                XV_SHOW,              TRUE,
                                0) ;
    }
  else Fm.tree.frame = Fm.frame[0] ;

  Fm.tree.canvas = (Canvas) xv_create(Fm.tree.frame, CANVAS,
#else
  Fm.tree.canvas = (Canvas) xv_create(Fm.frame[0], CANVAS,
#endif /*SEPTREE*/
#ifdef OW_I18N
    WIN_USE_IM,            FALSE,
#endif 
    CANVAS_RETAINED,       FALSE,
    CANVAS_FIXED_IMAGE,    FALSE,
    CANVAS_REPAINT_PROC,   tree_repaint,
    CANVAS_X_PAINT_WINDOW, TRUE,
    CANVAS_AUTO_SHRINK,    FALSE,
    CANVAS_AUTO_CLEAR,     FALSE,
    OPENWIN_SPLIT,
      OPENWIN_SPLIT_INIT_PROC, fm_tree_split,
      OPENWIN_SPLIT_DESTROY_PROC, fm_tree_join,
      0,
    XV_X,           0,
    XV_HELP_DATA,   "filemgr:Tree_Pane",
#ifndef SEPTREE
    WIN_BELOW,      Fm.panel,
#endif /*!SEPTREE*/
    XV_HEIGHT,      PATH_HEIGHT,
    XV_KEY_DATA,    wno_key, WNO_TREE,
    0) ;

  if (!Fm.tree.canvas) ERR_EXIT(EGET("Unable to create tree canvas")) ;

#ifdef SEPTREE
  if (Fm.septree == FALSE)
    XV_SET(Fm.tree.canvas, WIN_BELOW, Fm.panel, 0) ;
  else
    window_fit(Fm.tree.frame) ;
#endif /*SEPTREE*/

  /*
   * XView scrollbars occupy space even when invisible.  Create
   * them now, make them invisible, then move the folder window
   * up so as to close up this space.
   */
  if (xv_create(Fm.tree.canvas,       SCROLLBAR,
                SCROLLBAR_DIRECTION,  SCROLLBAR_VERTICAL, 
                SCROLL_LINE_HEIGHT,   SCROLL_UNIT,
                SCROLLBAR_SPLITTABLE, TRUE,
                XV_SHOW,              FALSE,
                0) == NULL)
    ERR_EXIT(EGET("Unable to create tree verical scrollbar")) ;

  if (xv_create(Fm.tree.canvas,       SCROLLBAR,
                SCROLLBAR_DIRECTION,  SCROLLBAR_HORIZONTAL,
                SCROLL_LINE_HEIGHT,   SCROLL_UNIT,
                SCROLLBAR_SPLITTABLE, TRUE,
                XV_SHOW,              FALSE,
                0) == NULL)
    ERR_EXIT(EGET("Unable to create tree horizontal scrollbar")) ;

  SB_HEIGHT = sb_width(Fm.tree.canvas) ;	/* setup scrollbar height */

  Fm.tree.r.r_width  = (int)xv_get(Fm.tree.canvas, WIN_WIDTH);
  Fm.tree.r.r_height = (int)xv_get(Fm.tree.canvas, WIN_HEIGHT);
  Fm.tree.pw = first_pw = (Xv_Window)canvas_paint_window(Fm.tree.canvas);

  Txid = (Drawable)xv_get(Fm.tree.pw, XV_XID);
  init_gcs(&Fm.gcs);

  XV_SET(first_pw,
    WIN_CONSUME_PICK_EVENTS,
      WIN_META_EVENTS,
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
    XV_KEY_DATA, wno_key,  WNO_TREE,
    WIN_BIT_GRAVITY, ForgetGravity,
    0);

/* Create dnd drop site on 0th tree pw */
  create_drop_site(WNO_TREE, first_pw) ;

/* interpose on both NOTIFY_SAFE & NOTIFY_IMMEDIATE events */

  notify_interpose_event_func(Fm.tree.canvas, tree_event, NOTIFY_SAFE) ;
  notify_interpose_event_func(Fm.tree.canvas, tree_event, NOTIFY_IMMEDIATE) ;

  notify_interpose_event_func(first_pw, tree_pw_event, NOTIFY_SAFE) ;
  notify_interpose_event_func(first_pw, tree_pw_event, NOTIFY_IMMEDIATE) ;

  panning_sv = xv_create(XV_NULL,            SERVER_IMAGE,
                         XV_WIDTH,           16,
                         XV_HEIGHT,          16,
                         SERVER_IMAGE_BITS,  panning_image,
                         SERVER_IMAGE_DEPTH, 1,
                         0) ;
  Fm.pan_cursor = xv_create(XV_NULL,      CURSOR,
                            CURSOR_IMAGE, panning_sv,
                            CURSOR_XHOT,  0,
                            CURSOR_YHOT,  12,
                            CURSOR_OP,    PIX_SRC ^ PIX_DST,
                            0) ;
  Fm.def_cursor = xv_get(first_pw, WIN_CURSOR, NULL) ;

  if (Fm.color)
  {
    fm_init_colormap();
    fm_set_colormap(Fm.tree.canvas);
  }

  /* Set text context's font */
  XSetFont(Fm.display, Fm.gcs.ttext, xv_get(font, XV_XID));

  /* Remember character sizes for tree font */
  s[1] = NULL;

#ifndef OW_I18N
  font_info = (XFontStruct *) xv_get(font, FONT_INFO);
  for ( i = ' '; i <= 255; i++ ) {
    *s = (char ) i ;
                if (font_info->per_char)  
    {
      Fontwidth[i-' '] = (int)font_info->per_char[i - 
           font_info->min_char_or_byte2].width;
                }
                else  
    {
                    Fontwidth[i-' '] = (int)font_info->min_bounds.width;
                }
  }
#endif

  /* XXX kludge - set Folder_fg & Folder_bg to default folder 
   *     colors.  Should be cleaned up and removed entirely sometime.
   */
  Folder_fg = get_default_fg_index(FT_DIR) ;
  Folder_bg = get_default_bg_index(FT_DIR) ;

  if (Fm.color)
  {
    XPixel cms_index ;

    Panel_fg = (XPixel)xv_get(Fm.cms, CMS_FOREGROUND_PIXEL) ;
    Panel_bg = (XPixel)xv_get(Fm.cms, CMS_BACKGROUND_PIXEL) ;
  
    cms_index = (XPixel)xv_get(Fm.tree.canvas, WIN_FOREGROUND_COLOR) ;
    Window_fg = (XPixel)ds_x_index(cms_index) ;

    cms_index = (XPixel)xv_get(Fm.tree.canvas, WIN_BACKGROUND_COLOR) ;
    Window_bg = (XPixel)ds_x_index(cms_index) ;

    /* Can't do earlier; XV_SET on colormap causes a repaint */

    /* set forground & background color for color system */
    XSetBackground(Fm.display, Fm.gcs.image, Folder_bg) ;
    XSetForeground(Fm.display, Fm.gcs.image, Folder_fg) ;

/* set text color to default folder's colors */

    XSetBackground(Fm.display, Fm.gcs.ttext, Panel_bg) ;
    XSetForeground(Fm.display, Fm.gcs.ttext, Panel_fg) ;

    XSetBackground(Fm.display, Fm.gcs.ftext, Panel_bg) ;
    XSetForeground(Fm.display, Fm.gcs.ftext, Panel_fg) ;

/* set mask gc to draw in window fg/bg colors */
    XSetForeground(Fm.display, Fm.gcs.margc, Window_bg^Window_fg) ;
  }

  first_view = xv_get(Fm.tree.canvas, OPENWIN_NTH_VIEW, 0) ;
  XV_SET(xv_get(Fm.tree.canvas, OPENWIN_VERTICAL_SCROLLBAR, first_view),
         XV_SHOW, Fm.treeview,
         0) ;
  XV_SET(xv_get(Fm.tree.canvas, OPENWIN_HORIZONTAL_SCROLLBAR, first_view),
         XV_SHOW, Fm.treeview,
         0) ;
}

/*
 *	Returns the width of a scrollbar from the canvas passed to it.
 */
int
sb_width(win)
        Xv_Window       win ;
{
        Xv_Window       view ;
        Scrollbar       sb ;
        int             wid ;
 
        /* get first view */
        view = (Xv_Window)xv_get(win, OPENWIN_NTH_VIEW, 0) ;
        if ( !view )
                return(0) ;
 
        /* get a scrollbar from the view */
        sb = (Scrollbar)xv_get(win, OPENWIN_VERTICAL_SCROLLBAR, view);
        if ( !sb )
          sb = (Scrollbar)xv_get(win, OPENWIN_HORIZONTAL_SCROLLBAR, view);
        if ( !sb )
                return(0) ;
 
        wid = (int) xv_get(sb, XV_WIDTH);
 
        return(wid) ;
}


/*ARGSUSED*/
static void
fm_tree_join(win)
Xv_Window win ;
{
  resize_window_drop_sites(WNO_TREE);
}


/*ARGSUSED*/
static void
fm_tree_split(orig, new, pos)
Xv_Window orig, new ;
int pos ;
{
  static Notify_value tree_pw_event() ;
  int wno ;
  Xv_Window npw, opw ;

  opw = (Xv_Window) xv_get(orig, CANVAS_VIEW_PAINT_WINDOW) ;
  wno = (int)xv_get(opw, XV_KEY_DATA, wno_key) ;
  npw = (Xv_Window) xv_get(new, CANVAS_VIEW_PAINT_WINDOW) ;

  XV_SET(npw,
    WIN_CONSUME_PICK_EVENTS,
      WIN_META_EVENTS,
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
    XV_KEY_DATA, wno_key, wno,
    WIN_BIT_GRAVITY, ForgetGravity,
    0);

  create_drop_site(wno, npw) ;   /* create dnd drop site on pw */

  notify_interpose_event_func(npw, tree_pw_event, NOTIFY_SAFE) ;
  notify_interpose_event_func(npw, tree_pw_event, NOTIFY_IMMEDIATE) ;
}


/*  Generate the tree folder icons.
 *
 *  There are three types of basic folder icon:
 *   a) the basic folder icon + mask.
 *   b) the unexplored folder icon + mask.
 *   c) the open folder icon + mask.
 *
 *  These need to be resized depending upon three values:
 *   a) the size of the bounding box for a single character of the font
 *      used to display the directory names in the tree pane.
 *   b) the minimum number of characters in each row in the folder icon.
 *   c) the number of rows of characters to display.
 *
 *  Parameters:
 *
 *  Input:  font    - XFontStruct * of text font.
 *          nochars - number of characters per row.
 *          norows  - number of rows of characters.
 *
 *  Output: x       - X position of top left corner of drawn image.
 *          y       - Y position of top left corner of drawn image.
 *          w       - Width of the drawn icon.
 *          h       - Height of the drawn icon.
 *          svw     - width of the server images.
 *          svh     - height of the server images.
 */

int
gen_tree_folders(font, nochars, norows, x, y, w, h, tabwd, tabht, svw, svh)
XFontStruct *font ;
int nochars, norows, *x, *y, *w, *h, *tabwd, *tabht, *svw, *svh ;
{
  GC gc = NULL ;             /* Main drawing graphics context. */
  XGCValues gc_val ;         /* Used to setup graphics context values. */
  XPoint pt[9] ;             /* Points to generate the mask images. */
  unsigned long backgnd ;    /* Default background color. */
  unsigned long foregnd ;    /* Default foreground color. */
  unsigned long gc_mask ;    /* Mask for setting graphic context values. */

  int cw ;        /* Current width value to use to generate this icon. */
  int twd ;       /* Current tab width used to generate this icon. */
  int i ;
  int minh ;      /* Minimum text height for norows * char height. */
  int minw ;      /* Minimum text width for nochars * char width. */

/*  Work out the amount of space a row of characters in this font will take
 *  up (width), and the amount of space the no of rows of characters in this
 *  font will take up (height).
 */

#ifdef OW_I18N
  font_extents = XExtentsOfFontSet(font_set) ;
  minh = (font_extents->max_logical_extent.height) * norows ;
  minw = (font_extents->max_logical_extent.width) * nochars ;
#else
  minh = (font->max_bounds.ascent + font->max_bounds.descent) * norows ;
  minw = (font->max_bounds.rbearing - font->min_bounds.lbearing) * nochars ;
#endif

/*  Determine the width and height of the folder icon server images.
 *
 *  Height will be minh plus a 2 pixel gap between each row and at the top
 *  and bottom plus the height of the folder tab.
 *
 *  Width will be minw plus the allowance for the slice (off the right side
 *  of the open folder icon and mask).
 */

  *h = minh + (norows + 1) * 2 ;
  *w = minw + 4 ;
  *tabht = *h / 8 ;
  *svw = *w + *tabht + 2 ;
  *svh = *h + *tabht ;

/*  Create the server images with the appropriately scaled sizes:
 *  basic folder + mask, unexplored folder + mask and open folder + mask.
 */

 for (i = 0; i < MAXTICONS; i++)
    {
      if (sv[i] != NULL) (void) xv_destroy(sv[i]) ;
      sv[i] = (Server_image) xv_create(XV_NULL,            SERVER_IMAGE,
                                       SERVER_IMAGE_DEPTH, 1,
                                       XV_HEIGHT,          *svh,
                                       XV_WIDTH,           *svw,
                                       0) ;
      tsv_xid[i] = (Drawable) xv_get(sv[i], XV_XID) ;

/* We need a graphics context for working with 1 bit deep server images. */

  if (gc == NULL)
    {
      foregnd = (XPixel)xv_get( (Cms)xv_get(Fm.frame[FM_WIN], WIN_CMS), 
                                CMS_FOREGROUND_PIXEL ) ;
      backgnd = (XPixel)xv_get( (Cms)xv_get(Fm.frame[FM_WIN], WIN_CMS), 
                                CMS_BACKGROUND_PIXEL ) ;
      gc_mask = GCForeground | GCBackground ;
      gc_val.foreground = foregnd ;
      gc_val.background = backgnd ;
      gc = XCreateGC(Fm.display, tsv_xid[i], gc_mask, &gc_val) ;
    }

/*  Clear the newly created folder server image. */

      gc_val.foreground = backgnd ;
      gc_val.function = GXclear ;
      XChangeGC(Fm.display, gc, GCForeground | GCFunction, &gc_val) ;
      XFillRectangle(Fm.display, tsv_xid[i], gc, 0, 0, *svw, *svh) ;
      gc_val.foreground = foregnd ;
      gc_val.function = GXcopy ;
      XChangeGC(Fm.display, gc, GCForeground | GCFunction, &gc_val) ;
    }

/*  Generate the basic images of the folders icons and masks in the newly
 *  created server images.
 *
 *  Stuff that is "standard" to all icons and masks is drawn here. There
 *  is a rectangle which is large enough to hold the number of rows of the
 *  number of characters with a 2 pixel gap on each side, between each row
 *  and at the top and bottom.
 *
 *  This rectangle has a "tab" of the top edge.  This will have a height of
 *  1/8th of the icon height. The sides of the tab are lines drawn at 45
 *  degrees. The right side starts 1/16th in from the right side of the icon.
 *  The width of the tab will be 1/4th of the width of the basic icon.
 *
 *  If this is an icon then an outline shape is generated, otherwise if this
 *  is a mask, then a solid polygon is constructed. The mask is the internal
 *  equivalent of what would be inside the outline shape (also allowing for
 *  the two pixel thick lines on the bottom and right side of the icons.
 *
 *  Finally two single pixels are cleared; in the top right corner and the
 *  bottom left corner.
 */

  *tabwd = *svw / 4 ;
  for (i = (int) BASICICON; i < MAXTICONS; i += 2)      /* Icons. */
    {
      twd = *svw / 4 ;
      if (i == (int) OPENICON) twd -= (*svw - *w) ;
      cw = (i == (int) OPENICON) ? *w : *svw ;
      pt[0].x = 0 ;                            pt[0].y = *svh - *h ;
      pt[1].x = 0 ;                            pt[1].y = *svh - 1 ;
      pt[2].x = cw - 1 ;                       pt[2].y = *svh - 1 ;
      pt[3].x = cw - 1 ;                       pt[3].y = *svh - *h ;
      pt[4].x = cw - (cw / 16) - 1 ;           pt[4].y = *svh - *h ;
      pt[5].x = cw - (cw / 16) - *tabht - 1 ;  pt[5].y = *svh - *h - *tabht ;
      pt[6].x = cw - (cw / 16) - *tabht - twd - 1 ;
      pt[6].y = *svh - *h - *tabht ;
      pt[7].x = cw - (cw / 16) - (2 * *tabht) - twd - 1 ;
      pt[7].y = *svh - *h ;
      pt[8].x = 0 ;                            pt[8].y = *svh - *h ;

      XSetFunction(Fm.display, gc, GXset) ;
      XSetForeground(Fm.display, gc, foregnd) ;
      XDrawLines(Fm.display, tsv_xid[i], gc, pt, 9, CoordModeOrigin) ;

/*  Clear the pixels in the bottom left corner and top right corner of
 *  the generated shape.
 */

      XSetFunction(Fm.display, gc, GXclear) ;
      XSetForeground(Fm.display, gc, backgnd) ;
      XDrawPoint(Fm.display, tsv_xid[i], gc, 0, *svh-1) ;
      XDrawPoint(Fm.display, tsv_xid[i], gc, cw-1, *svh-*h) ;
    }

  for (i = (int) BASICMASK; i < MAXTICONS; i += 2)     /* Masks. */
    {
      twd = *svw / 4 ;
      if (i == (int) OPENMASK) twd -= (*svw - *w) ;
      cw = (i == (int) OPENMASK) ? *w : *svw ;
      pt[0].x = 1 ;                         pt[0].y = *svh - *h + 1 ;
      pt[1].x = 1 ;                         pt[1].y = *svh - 2 ;
      pt[2].x = cw - 2 ;                    pt[2].y = *svh - 2 ;
      pt[3].x = cw - 2 ;                    pt[3].y = *svh - *h + 1 ;
      pt[4].x = cw - (cw / 16) - 1 ;        pt[4].y = *svh - *h + 1 ;
      pt[5].x = cw - (cw / 16) - *tabht ;   pt[5].y = *svh - *h - *tabht + 1 ;
      pt[6].x = cw - (cw / 16) - *tabht - twd - 1 ;
      pt[6].y = *svh - *h - *tabht + 1 ;
      pt[7].x = cw - (cw / 16) - (2 * *tabht) - twd - 1 ;
      pt[7].y = *svh - *h + 1 ;
 
      XSetFunction(Fm.display, gc, GXset) ;
      XSetForeground(Fm.display, gc, foregnd) ;
      XFillPolygon(Fm.display, tsv_xid[i], gc, pt, 8, Convex, CoordModeOrigin) ;
    }

/*  We now have to customize each of the folder icon and mask server images.
 *
 *  The following customisation occurs:
 *
 *  The BASICICON, UNEXPICON and OPENICON images have a extra line added on
 *  the bottom and right edges to simulate a 3D look.
 *
 *  The UNEXPICON has a line drawn across the tab portion on the top edge.
 *
 *  The OPENICON has a slice added to the bottom edge. The sides of the slice
 *  are lines drawn at 45 degrees. The height of the slice is 1/8th of the
 *  icon height + 2. Two extra lines are drawn on the right hand side of the
 *  slice to simulate a 3D look.
 *
 *  The OPENMASK has slice added which is a filled polygon to the internal
 *  dimensions as the slice generated for the OPENICON icon.
 */

  XSetFunction(Fm.display, gc, GXset) ;
  XSetForeground(Fm.display, gc, foregnd) ;
  for (i = (int) BASICICON; i < MAXTICONS; i += 2)
    {
      cw = (i == (int) OPENICON) ? *w : *svw ;
      XDrawLine(Fm.display, tsv_xid[i], gc, 0, *svh-2, cw-1, *svh-2) ;
      XDrawLine(Fm.display, tsv_xid[i], gc, cw-2, *svh-*h, cw-2, *svh-1) ;
      if (i == (int) UNEXPICON)
        XDrawLine(Fm.display, tsv_xid[i], gc, 0, *svh-*h, cw-2, *svh-*h) ;
    }

  pt[0].x = 0 ;                 pt[0].y = *svh ;
  pt[1].x = *tabht + 1 ;        pt[1].y = *svh - *tabht - 2 ;
  pt[2].x = *w + *tabht + 1 ;   pt[2].y = *svh - *tabht - 2 ;
  pt[3].x = *w ;                pt[3].y = *svh ;

  XSetFunction(Fm.display, gc, GXclear) ;
  XSetForeground(Fm.display, gc, backgnd) ;
  XFillPolygon(Fm.display, tsv_xid[(int) OPENICON], gc, pt,
               4, Convex, CoordModeOrigin) ;
  XSetFunction(Fm.display, gc, GXset) ;
  XSetForeground(Fm.display, gc, foregnd) ;

  pt[0].x = 0 ;                 pt[0].y = *svh - 1 ;
  pt[1].x = *tabht + 2 ;        pt[1].y = *svh - *tabht - 3 ;
  pt[2].x = *w + *tabht + 1 ;   pt[2].y = *svh - *tabht - 3 ;
  pt[3].x = *w - 1 ;            pt[3].y = *svh - 1 ;
  pt[4].x = 0 ;                 pt[4].y = *svh - 1 ;

  XDrawLines(Fm.display, tsv_xid[(int) OPENICON], gc, pt, 5, CoordModeOrigin) ;
  XDrawLine(Fm.display, tsv_xid[(int) OPENICON], gc,
            1, *svh - 2, *w, *svh - 2) ;
  XDrawLine(Fm.display, tsv_xid[(int) OPENICON], gc,
            *w + *tabht, *svh - *tabht - 3, *w - 2, *svh - 1) ;
  XDrawLine(Fm.display, tsv_xid[(int) OPENICON], gc,
            *w + *tabht - 1, *svh - *tabht - 3, *w - 3, *svh - 1) ;

  pt[0].x = *w - 2 ;            pt[0].y = *svh - 2 ;
  pt[1].x = *w - 2 ;            pt[1].y = *svh - *tabht - 2 ;
  pt[2].x = *w + *tabht - 2 ;   pt[2].y = *svh - *tabht - 2 ;
  XFillPolygon(Fm.display, tsv_xid[(int) OPENMASK], gc, pt,
                        3, Convex, CoordModeOrigin) ;

  *x = 0 ;              /* X position of top left corner of drawn image. */
  *y = *svh - *h ;      /* Y position of top left corner of drawn image. */
}


/*
 * Init the GC's needed to draw icon images, 3d shadowing, text for
 * both the tree and file, and stenciling.
 */
static void
init_gcs(g)
  GCS *g;
{
  XPixel fg, bg ;

  fg = (XPixel)xv_get( (Cms)xv_get(Fm.frame[FM_WIN], WIN_CMS), 
                                   CMS_FOREGROUND_PIXEL ) ;
  bg = (XPixel)xv_get( (Cms)xv_get(Fm.frame[FM_WIN], WIN_CMS), 
                                   CMS_BACKGROUND_PIXEL ) ;

/* init and create image gc */

  g->val.foreground = fg;
  g->val.background = bg;
  g->val.fill_style = FillStippled;

  g->mask = GCForeground | GCBackground | GCFillStyle;
  g->image = (GC)XCreateGC(Fm.display, Txid, g->mask, &g->val);

/* init and create tree's text gc */

  g->ttext = (GC)XCreateGC(Fm.display, Txid, g->mask, &g->val);

/* init and create file's text gc */

  g->ftext = (GC)XCreateGC(Fm.display, Txid, g->mask, &g->val);

/* init and create cursor gc */

  g->cursor = (GC)XCreateGC(Fm.display, Txid, g->mask, &g->val);

/* init and create line gc */

  g->line = (GC)XCreateGC(Fm.display, Txid, g->mask, &g->val);

/* init and create panning gc's */

  g->mask = GCFunction | GCForeground | GCSubwindowMode ;
  g->val.foreground =
              ~((~0L) << DisplayPlanes(Fm.display,DefaultScreen(Fm.display))) ;
  g->val.function = GXxor ;
  g->val.subwindow_mode = IncludeInferiors ;
  g->margc = XCreateGC(Fm.display, Txid, g->mask, &g->val) ;

  /* DefaultGC macro can give back the wrong GCs multivisual displays.  
   * Create one instead.  Assuming XDefaultGC is the same as DefaultGC.
   */
  g->val.foreground = fg ;
  g->val.background = bg ;
  g->mask = GCForeground | GCBackground ;
  g->pangc = XCreateGC(Fm.display, Txid, g->mask, &g->val) ;

  if (!g->image || !g->ttext || !g->ftext ||
      !g->line  || !g->margc || !g->pangc || !g->cursor )
    ERR_EXIT(EGET("GC create failed"));
}


/*ARGSUSED*/
void
fm_switch_tree(m, mi)      /* Toggle between path and tree */
Menu m ;
Menu_item mi ;
{
  int th, fh, y;
  extern void resize_window_drop_sites() ;
#ifdef SEPTREE
  Rect *r ;
#endif /*SEPTREE*/
  Xv_Window	first_view;

  MENU_PRESSED(m, mi) ;    /* for usability testing */

  /* Flip toggle every time we enter this function */

  Fm.treeview = !Fm.treeview;
  StateChanged = TRUE;

#ifdef SEPTREE
  if (Fm.septree == TRUE && xv_get(Fm.tree.frame, XV_SHOW) == FALSE)
    XV_SET(Fm.tree.frame, XV_SHOW, TRUE, 0) ;
#endif /*SEPTREE*/

/*
 * In tree mode, tree canvas height (th) + file canvas height (fh) = total 
 * visible height of canvases.
 *
 * In path mode, you need to use SB_WIDTH to adjust the heights since you
 * are hiding the scrollbar.
 */
  th = (int)xv_get(Fm.tree.canvas, XV_HEIGHT);
  fh = (int) xv_get(Fm.file[0]->canvas, XV_HEIGHT) ;

  if ( Fm.treeview )
  {
    int half_height = (th+fh)/2;

    if (Fm.tree.head && Fm.tree.head != Fm.tree.root)
    {
      /* Is the current folder a descendent of the current
       * root?  If not, then change the root back to '/'.
       */
      if (!fm_descendant(Fm.tree.current, Fm.tree.head)) {
      
        Fm.tree.head->sibling = Fm.tree.sibling;
        Fm.tree.head = Fm.tree.root;
      }
    }
 
#ifdef SEPTREE
    if (Fm.septree == FALSE)
      {
	y = (int)xv_get(Fm.tree.canvas, XV_Y);

	XV_SET(Fm.tree.canvas, WIN_HEIGHT, half_height, 0);
	XV_SET(Fm.file[0]->canvas,
		WIN_HEIGHT, 	half_height - SB_HEIGHT,
		WIN_Y, 		y + half_height,
		0);
      }
    else
      {
        r = (Rect *) xv_get(Fm.tree.frame, FRAME_OPEN_RECT) ;
        r->r_height = Fm.sep_theight ;
        XV_SET(Fm.tree.frame, FRAME_OPEN_RECT, r, 0) ;
        XV_SET(Fm.tree.frame, FRAME_LABEL, LGET("Tree View"), 0) ;
      }
#else
    y = (int)xv_get(Fm.tree.canvas, XV_Y);

    XV_SET(Fm.tree.canvas, WIN_HEIGHT, half_height, 0);
    XV_SET(Fm.file[0]->canvas,
	WIN_HEIGHT, 	half_height - SB_HEIGHT,
	WIN_Y, 		y + half_height,
	0);
#endif /*SEPTREE*/
  }
  else
  {
    int view ;

    view = (int) xv_get(Fm.tree.canvas, OPENWIN_NVIEWS) - 1 ;

    while (view)
      {
        XV_DESTROY(xv_get(Fm.tree.canvas, OPENWIN_NTH_VIEW, view)) ;
        view-- ;
      }

/*
 *  This is to make sure that the one and other remaining paint window is
 *  completely visible.
 */
    first_view = xv_get(Fm.tree.canvas, OPENWIN_NTH_VIEW, 0) ;
    scrollbar_scroll_to(xv_get(Fm.tree.canvas, OPENWIN_VERTICAL_SCROLLBAR, 
                        first_view), 0) ;
    scrollbar_scroll_to(xv_get(Fm.tree.canvas, OPENWIN_HORIZONTAL_SCROLLBAR, 
                        first_view), 0) ;

    Fm.tree.pw         = (Xv_Window) canvas_paint_window(Fm.tree.canvas) ;
    Txid               = (Drawable) xv_get(Fm.tree.pw, XV_XID) ;

    fm_treedeselect();

#ifdef SEPTREE
    if (Fm.septree == FALSE)
      {
	fh += th;
	th = PATH_HEIGHT;
	fh -= th;
	y = (int)xv_get(Fm.tree.canvas, XV_Y);
	XV_SET(Fm.tree.canvas, WIN_HEIGHT, th, 0);
	XV_SET(Fm.file[0]->canvas,
		WIN_Y,      	y + PATH_HEIGHT - SB_HEIGHT,
		WIN_HEIGHT, 	fh + SB_HEIGHT, 
		0);
      }
    else
      {
        r = (Rect *) xv_get(Fm.tree.frame, FRAME_OPEN_RECT) ;
        r->r_height = PATH_HEIGHT ;
        XV_SET(Fm.tree.frame, FRAME_OPEN_RECT, r, 0) ;
        XV_SET(Fm.tree.frame, FRAME_LABEL, LGET("Path View"), 0) ;
      }
#else
    fh += th;
    th = PATH_HEIGHT;
    fh -= th;
    y = (int)xv_get(Fm.tree.canvas, XV_Y);
    XV_SET(Fm.tree.canvas, WIN_HEIGHT, th, 0);
    XV_SET(Fm.file[0]->canvas,
	WIN_Y,      	y + PATH_HEIGHT - SB_HEIGHT,
	WIN_HEIGHT, 	fh + SB_HEIGHT, 
	0);
#endif /*SEPTREE*/
    fm_drawtree(TRUE);
  }

  /* show/hide scrollbars */

  first_view = xv_get(Fm.tree.canvas, OPENWIN_NTH_VIEW, 0) ;
  XV_SET(xv_get(Fm.tree.canvas, OPENWIN_VERTICAL_SCROLLBAR, first_view), 
         XV_SHOW, Fm.treeview, 0);
  XV_SET(xv_get(Fm.tree.canvas, OPENWIN_HORIZONTAL_SCROLLBAR, first_view), 
         XV_SHOW, Fm.treeview, 0);

  /*
   * We have explicitly set the folder height which disables
   * WIN_EXTEND_TO_EDGE.  Should this resize make the frame
   * taller then we'd better enable it again.
   */

  XV_SET(Fm.file[0]->canvas, WIN_DESIRED_HEIGHT, WIN_EXTEND_TO_EDGE, 0);

  /* resizing should all be done before resizing dnd sites */
  resize_window_drop_sites(FM_WIN) ;

  set_pinned_menus() ;
  write_resources();
}


/*
 * Event interpose proc for the canvas paint window
 */
static Notify_value
tree_pw_event(pw, event, arg, type)
Xv_window         pw;
register Event   *event;
Notify_arg        arg;
Notify_event_type type;
{
  static Notify_value tree_event() ;

/* save the paint window and its XID, then call canvas event proc */

  Fm.tree.pw = pw ;
  Txid = (Drawable) xv_get(pw, XV_XID) ;

  return( tree_event(pw, event, arg, type) );
}


/*
 * Event interpose proc for the canvas
 */
static Notify_value
tree_event(canvas, event, arg, typ)    /* Catch SELECT, MENU buttons */
Canvas canvas ;
register Event *event ;
Notify_arg arg ;
Notify_event_type typ ;
{
  Event_Context ec ;
#ifdef SEPTREE
  Rect *r ;
#endif /*SEPTREE*/

/* create/initialize event context */
  ec = setup_event_context(canvas, event) ;

  switch( ec->id )
  {
  case MY_FKEY :                /* user pressed a function key */
    fm_check_keys(event);
    break ;

  case WIN_RESIZE :             /* window resized */
#ifdef SEPTREE
    if (Fm.septree == TRUE && Fm.treeview)
      {
        r = (Rect *) xv_get(Fm.tree.frame, FRAME_OPEN_RECT) ;
        Fm.sep_theight = r->r_height ;
      }
#endif /*SEPTREE*/
    resize_window_drop_sites(ec->wno) ;

/* XXX change to use function another_messed_up_resize() later */
    if (tree_another_messed_up_resize(ec)) fm_drawtree(TRUE) ;
    break ;
 
  case ACTION_DRAG_COPY :       /* new style dnd drop event */
  case ACTION_DRAG_MOVE :       /* new style dnd drop event */
    ec = tree_check_if_over_item(ec) ;
    if ( ec->over_item )
      do_new_dnd_drop(ec) ;
    else
    {
      Show_dnd_error = FALSE ;	/* XXX kludge */
      fm_msg(TRUE, EGET("Not over a folder") ) ;
    }
    break ;
 
  case ACTION_DRAG_PREVIEW :    /* new style dnd preview events */
    if ( event_id(event) == LOC_WINEXIT )
    {
      if ( ec->state == DND_OVER_ITEM )
      {
        /* clear the old image */
        tree_set_event_state(ec, CLEAR) ;
        draw_folder(ec->old_tree_item, FT_DIR) ;
      }
    }  
    else if ( event_id(event) == LOC_DRAG )
    {
      ec = tree_check_if_over_item(ec) ;
      if ( ec->state == DND_OVER_ITEM )
      {
        if ( !ec->over_item || ec->old_tree_item != ec->tree_item )
        {
          /* clear the old image */
          tree_set_event_state(ec, CLEAR) ;
          draw_folder(ec->old_tree_item, FT_DIR) ;
        }
      }  
      else
      {   
        if ( ec->over_item )
        {
          /* invert the image to show we are over it */
          tree_set_event_state(ec, DND_OVER_ITEM) ;
          fm_msg(FALSE, MGET("Over %s"), ec->tree_item->name),
          /* XXX tree_reverse_ith(ec->tree_item, ec->wno) ; */
          draw_folder(ec->tree_item, FT_DIR_OPEN) ;
          ec->old_tree_item = ec->tree_item ;
        }
      }  
    }  
    break ;

  case ACTION_DRAG_LOAD :       /* old style dnd drop event */
    fm_msg(TRUE, EGET("Old style drag and drop events are not supported\n")) ;
    break ;

  case ACTION_MENU :
    tree_pane_menu(canvas, event) ;  /* show/hide floating menu */
    break ;

  case ACTION_SELECT :
    ec = tree_check_if_over_item(ec) ;
    if ( ec->down )
    {
      if ( ec->meta )
        tree_set_event_state(ec, MAYBE_PAN) ;
      else if ( ec->over_item )
      {
        tree_set_event_state(ec, MAYBE_DRAG) ;
        fm_filedeselect(ALL_WINDOWS) ;          /* deselect all files */
        ec->sec = event->ie_time.tv_sec ;
        ec->usec = event->ie_time.tv_usec ;
        if (ec->tree_item == ec->old_tree_item &&
            fm_is_double_click(ec->old_sec, ec->old_usec,
                               ec->sec, ec->usec,
                               ec->old_x, ec->old_y, ec->x, ec->y))
        {
          if (Fm.treeview) fm_open_folder(NULL, NULL) ;
          else             fm_open_path() ;
          ec->old_sec = 0 ;     /* clear the double-click */
          ec->old_usec = 0 ;
        }
        else
        {
          tree_select_item(ec, TREE_UNIQUE_SELECTION) ;
          ec->old_sec = ec->sec ;
          ec->old_usec = ec->usec ;
        }
        ec->old_tree_item = ec->tree_item ;
        Lastselected = Fm.tree.selected ;
        Lasttype = FT_DIR_OPEN ;
      }
      else
      {   
        ec->old_sec = 0 ;                       /* clear the double-click */
        ec->old_usec = 0 ;
        fm_treedeselect() ;
        fm_filedeselect(ALL_WINDOWS) ;          /* deselect all files */
        set_pinned_menus() ;
      }

      ec->start_x = ec->old_x = ec->x ; /* record starting x & y position */
      ec->start_y = ec->old_x = ec->y ;
    }
    else /* key is up */
    {
      if (ec->state == PAN) tree_finish_panning(ec, canvas) ;
      else if (ec->state == MAYBE_DRAG)
      {
        if (ec->over_item)
          /* user did not drag -- make sure to deselect other files now */
          tree_select_item(ec, TREE_UNIQUE_SELECTION) ;
      }

/*  If the file properties window is currently visible, and there is a
 *  path/tree folder selected, then show file property information.
 */
      if ( Fm.fprops_showing )
        file_info_popup((Menu) NULL, (Menu_item) NULL) ;

      if ( ec->state != RENAMING )
        tree_set_event_state(ec, CLEAR) ;
    }
    break ;

  case LOC_DRAG :
    if ( ec->state == MAYBE_PAN || ec->state == PAN )
    {
      tree_set_event_state(ec, PAN) ;
      tree_do_panning(ec, canvas) ;
    }
    else if ( ec->state == MAYBE_DRAG )
    {
      if ( abs(ec->x - ec->start_x) > THRESHOLD ||
           abs(ec->y - ec->start_y) > THRESHOLD )
      {
        tree_set_event_state(ec, CLEAR) ;
        start_dnd(ec) ;
      }
    }  
    break ;

  default :
    break ;

  } /* switch */

  return(notify_next_event_func(canvas, (Notify_event) event, arg, typ));
}


/*  Sets the current state of the event, and cleans up any previous
 *  states which were in the middle of doing something.
 */

int
tree_set_event_state(ec, newstate)
Event_Context ec ;
enum state_type newstate ;
{

/*  A repaint may cause the rename op to stop -- correct the  event context
 *  in this case.
 */

  if (!Renaming && ec->state == RENAMING) ec->state = CLEAR ;

  if (newstate == ec->state) return ;    /* no change */

#ifdef DEBUG_EVENT
  switch (newstate)
    {
      case MAYBE_DRAG    : puts("MAYBE_DRAG state") ;    break ;
      case MAYBE_PAN     : puts("MAYBE_PAN state") ;     break ;
      case PAN           : puts("PAN state") ;           break ;
      case CLEAR         : puts("CLEAR state") ;         break ;
      case RESIZING      : puts("RESIZING state") ;      break ;
      case DND_OVER_ITEM : puts("DND_OVER_ITEM state") ; break ;
    }
#endif DEBUG_EVENT

  switch (ec->state)
    {
      case PAN           :
      case CLEAR         :
      case MAYBE_DRAG    :
      case MAYBE_PAN     :
      case DND_OVER_ITEM : fm_clrmsg() ;
                           break ;
      case RENAMING      : stop_rename() ;
    }

/*  The state machine does not know if the user is renaming a NewFolder
 *  or NewDocument, so check the global boolean Renaming. If Renaming,
 *  then stop it.
 */

  if (Renaming && ec->state != RENAMING) stop_rename() ;

  ec->state = newstate ;
}


/*  KLUDGE:  XView will not send a repaint event to the canvas when
 *  resizing the view smaller, even though ForgetGravity is set.
 *  Return TRUE if the resize will probably not trigger a repaint.
 */

/*ARGSUSED*/
static Boolean
tree_another_messed_up_resize(ec)
Event_Context ec ;
{
  static int old_w, old_h ;     /* old width and height */
  int w, h ;                    /* current width and height */
  Rect *currp ;
  Boolean screwed = FALSE ;

  currp = (Rect *)xv_get(Fm.tree.canvas, WIN_RECT) ;

  w = currp->r_width ;
  h = currp->r_height ;

  if ( w < old_w && h < old_h )
    screwed = TRUE ;

  old_w = w ;
  old_h = h ;
  return(screwed) ;
}


/*
 *  Check to see if over an item . Sets the appropiate fields of the
 *  Event Context.
 */
static Event_Context
tree_check_if_over_item(ec)
Event_Context ec ;
{
  if (Fm.treeview)
    Fm.tree.selected = mouse(ec->x, ec->y, Fm.tree.head) ;
  else
    Fm.tree.selected = path_chosen(ec->x - Fm.tree.r.r_left,
                                   ec->y - Fm.tree.r.r_top) ;

  ec->tree_item = Fm.tree.selected ;
  if (ec->tree_item != NULL) ec->over_item = TRUE ;
  else                       ec->over_item = FALSE ;
  return(ec) ;
}


/* Redisplay tree pane at new position, after a possible pan, and tidyup. */

static int
tree_finish_panning(ec, pw)
Event_Context ec ;
Xv_Window pw;
{
  int x, y ;
  Xv_Window	pw_view;

  pw_view = xv_get(pw, CANVAS_PAINT_VIEW_WINDOW);

  Fm.panx1 = Fm.pany1 = Fm.panx2 = Fm.pany2 = 0 ;
  if ((ec->start_x == ec->x) && (ec->start_y == ec->y))
    return ;   /* No movement. */
  x = (ec->x - ec->start_x) / SCROLL_UNIT ;
  y = (ec->y - ec->start_y) / SCROLL_UNIT ;

  fm_adjust_tree_pan_sb(xv_get(Fm.tree.canvas, 
				OPENWIN_HORIZONTAL_SCROLLBAR, 
				pw_view), 
			x) ;    /* Adjust horizontally. */

  fm_adjust_tree_pan_sb(xv_get(Fm.tree.canvas, 
				OPENWIN_VERTICAL_SCROLLBAR, 
				pw_view), 
			y) ;    /* Adjust vertically. */

  XFreePixmap(Fm.display, Fm.panpix) ;
  Fm.panpix = NULL ;
  fm_set_pan_cursor(pw, FALSE) ;
}


/*
 * Select an item on the tree pane.
 */
/*ARGSUSED*/
static void
tree_select_item(ec, unique)
Event_Context ec ;
enum tree_select_type unique ;
{
  BYTE ftype ;

  ftype = (ec->old_tree_item == Fm.tree.current) ? FT_DIR_OPEN : FT_DIR ;
  draw_folder(ec->old_tree_item, ftype) ;
  ftype = (ec->tree_item     == Fm.tree.current) ? FT_DIR_OPEN : FT_DIR ;
  draw_selected_folder(ec->tree_item, ftype) ;
  set_pinned_menus() ;
}


/* Proc to handle panning in tree pane. */

int
tree_do_panning(ec, pw)
Event_Context ec ;
Xv_Window pw;
{
  int do_X_pan, do_Y_pan, x_delta, y_delta ;
  static int x_pcoff, x_polen, x_pvlen, x_offset ;
  static int y_pcoff, y_polen, y_pvlen, y_offset ;
  Xv_Window	current_view;
  Scrollbar	hbar, vbar;

  current_view = xv_get(pw, CANVAS_PAINT_VIEW_WINDOW);

  hbar = xv_get(Fm.tree.canvas, OPENWIN_HORIZONTAL_SCROLLBAR, current_view);
  vbar = xv_get(Fm.tree.canvas, OPENWIN_VERTICAL_SCROLLBAR, current_view);

/*  Create the pixmap which is used for tree panning, if we haven't already
 *  done it, and copy the currently visible portion to it.
 */

  if (Fm.panpix == NULL)
    {
      int pixh, pixw, pixx, pixy ;

      fm_set_pan_cursor(pw, TRUE) ;
        
      pixw = ((int) xv_get(Fm.tree.canvas, XV_WIDTH))  - SB_SIZE ;
      pixh = ((int) xv_get(Fm.tree.canvas, XV_HEIGHT)) - SB_SIZE ;
      fm_make_panpix(pixw, pixh) ;
        
      pixx = (int) xv_get(hbar, SCROLLBAR_VIEW_START) * SCROLL_UNIT ;
      pixy = (int) xv_get(vbar, SCROLLBAR_VIEW_START) * SCROLL_UNIT ;
      fm_pane_to_pixmap(Txid, pixx, pixy) ;
        
      x_offset = 0 ;
      x_pcoff = (int) xv_get(hbar, SCROLLBAR_VIEW_START) ;
      x_polen = (int) xv_get(hbar, SCROLLBAR_OBJECT_LENGTH) ;
      x_pvlen = (int) xv_get(hbar, SCROLLBAR_VIEW_LENGTH) ;
        
      y_offset = 0 ;
      y_pcoff = (int) xv_get(vbar, SCROLLBAR_VIEW_START) ;
      y_polen = (int) xv_get(vbar, SCROLLBAR_OBJECT_LENGTH) ;
      y_pvlen = (int) xv_get(vbar, SCROLLBAR_VIEW_LENGTH) ;
        
      Fm.TLx = 0 ;
      Fm.TLy = 0 ;
      Fm.BRx = (int) xv_get(hbar, SCROLLBAR_OBJECT_LENGTH) *
                            SCROLL_UNIT ;
      Fm.BRy = (int) xv_get(vbar, SCROLLBAR_OBJECT_LENGTH) *
                            SCROLL_UNIT ;
    }
  do_X_pan = TRUE ;
  x_delta = ec->x - ec->old_x ;
  x_offset += x_delta ;
       if (x_delta == 0) do_X_pan = FALSE ;
  else if (x_delta > 0 && x_offset > 0 && x_pcoff == 0)
    {
      x_offset -= x_delta ;
      do_X_pan = FALSE ;
    }
  else if (x_delta < 0 && x_offset < 0 && (x_pcoff + x_pvlen) == x_polen)
    {
      x_offset -= x_delta ;
      do_X_pan = FALSE ;
    }
     
  do_Y_pan = TRUE ;
  y_delta = ec->y - ec->old_y ;
  y_offset += y_delta ;
       if (y_delta == 0) do_Y_pan = FALSE ;
  else if (y_delta > 0 && y_offset > 0 && y_pcoff == 0)
    {
      y_offset -= y_delta ;
      do_Y_pan = FALSE ;
    }
  else if (y_delta < 0 && y_offset < 0 && (y_pcoff + y_pvlen) == y_polen)
    {
      y_offset -= y_delta ;
      do_Y_pan = FALSE ;
    }
      
  if (do_X_pan == TRUE)
    {
      Fm.panx1 = Fm.panx2 ;
      Fm.panx2 += ec->x - ec->old_x ;
      ec->old_x = ec->x ;
    }
  if (do_Y_pan == TRUE)
    {
      Fm.pany1 = Fm.pany2 ;
      Fm.pany2 += ec->y - ec->old_y ;
      ec->old_y = ec->y ;
    }
  if (Fm.treeview && (do_X_pan == TRUE|| do_Y_pan == TRUE))
    fm_update_pan(Txid) ;
}


/*ARGSUSED*/
static void
tree_repaint(canvas, pw, display, xid, xrects)
  Canvas canvas;
  Xv_Window pw;
  Display *display;
  Xv_Window xid;
  Xv_xrectlist *xrects;
{
  /* Keep the visible canvas window dimensions to avoid repainting
   * unnecessary bits.
   */

  Xv_window	this_view = xv_get(pw, CANVAS_PAINT_VIEW_WINDOW);
  Scrollbar	hsb, vsb;

  hsb = xv_get(Fm.tree.canvas, OPENWIN_HORIZONTAL_SCROLLBAR, this_view);
  vsb = xv_get(Fm.tree.canvas, OPENWIN_VERTICAL_SCROLLBAR, this_view);

  Fm.tree.r.r_height = (int)xv_get(canvas, WIN_HEIGHT);
  Fm.tree.r.r_width  = (int)xv_get(canvas, WIN_WIDTH);

  /* XView measures scrolling_units; convert to pixels */
  Fm.tree.r.r_top  = (int)xv_get(vsb,
        SCROLLBAR_VIEW_START) * SCROLL_UNIT;
  Fm.tree.r.r_left = (int)xv_get(hsb,
        SCROLLBAR_VIEW_START) * SCROLL_UNIT;

  if (Fm.dont_paint)
    return;

  /* Set Clip Mask for X; otherwise it will draw everything */
  if (!StateChanged)
  {
    if (xrects)
    {
    XRectangle xr;

    xr = compress_damage(display, xid, xrects);
    XSetClipRectangles(display, Fm.gcs.image, 0, 0, &xr, 1, Unsorted);
    XSetClipRectangles(display, Fm.gcs.ttext, 0, 0, &xr, 1, Unsorted);
    }
  }

  /* Recalculate tree positions when the tree view changes.  Always
   * keep open folder visible when state changes from path to tree...
   */
  fm_drawtree(StateChanged);
  if (StateChanged)
  {
    StateChanged = FALSE;
    if (Fm.panning) Fm.panning = FALSE ;
    else if (Fm.treeview && Fm.tree.current)
      fm_visiblefolder(Fm.tree.current);
  }

/* turn of clipping */
  XSetClipMask(display, Fm.gcs.image, (Pixmap)None);
  XSetClipMask(display, Fm.gcs.ttext, (Pixmap)None);
}


int
Fm_tree_feedback(t_p, tree_target, tree_lock, self, target_tree_path)
  register Tree_Pane_Object *t_p;      /* We're over this node */
  register Tree_Pane_Object **tree_target;  /* Current open node */
  register Tree_Pane_Object **tree_lock;    /* Current locked node */
  Tree_Pane_Object *self;        /* Dragged node */
  WCHAR *target_tree_path;      /* Open path */
{
  if (t_p && t_p != self)
  {
    if (t_p != *tree_target)
    {
      if (*tree_target)
      {
        /* Close previously opened folder */
        draw_folder(*tree_target, FT_DIR) ;
        *tree_target = NULL;
      }

      fm_getpath(t_p, target_tree_path);
      if (access((char *) target_tree_path, W_OK) == 0)
      {
        /* clean up interior color */
        erase_folder(t_p, FT_DIR) ;

	/* draw open folder */
        draw_folder(t_p, FT_DIR_OPEN) ;

        tree_invert(t_p->x, t_p->y, 
          (Drawable) Fm.treev.mask[FT_DIR_OPEN]);

        *tree_target = t_p;
      }
      else if (*tree_lock != t_p)
      {
        draw_folder(*tree_lock, FT_DIR) ;

        /* We can't place objects in this folder.  Show lock.  */
        *tree_target = NULL;

        if (Fm.color)
          tree_rop(t_p->x, t_p->y, Folder_bg,
            (Drawable) Fm.treev.mask[FT_DIR]);

        /* rop in lock image - no need to shadow */
        tree_rop(t_p->x, t_p->y, Folder_fg, (Drawable) Fm.treev.lock);

        *tree_lock = t_p;
      }
    }
  }
  else if (*tree_target || *tree_lock)
  {
    /* Over empty space; close/unlock old folders */
    if (*tree_lock)
      *tree_target = *tree_lock;

    draw_folder(*tree_target, FT_DIR) ;

    *tree_target = NULL;
    *tree_lock = NULL;
  }
}


static int
fm_adjust_tree_pan_sb(sb, delta)
Scrollbar sb ;
int delta ;
{
  int coff, drawtree, olen, val, vlen ;

  drawtree = FALSE ;
  coff = (int) xv_get(sb, SCROLLBAR_VIEW_START) ;
  olen = (int) xv_get(sb, SCROLLBAR_OBJECT_LENGTH) ;
  vlen = (int) xv_get(sb, SCROLLBAR_VIEW_LENGTH) ;
       if (delta == 0) drawtree = TRUE ;
  else if (delta > 0)
    {
           if (coff == 0)    drawtree = TRUE ;
      else if (coff < delta) val = 0 ;
      else                   val = coff - delta ;
    }
  else if (delta < 0)
    {
           if ((coff + vlen) == olen)        drawtree = TRUE ;
      else if ((coff + vlen - delta) > olen) val = olen - vlen ;
      else                                   val = coff - delta ;
    }
  if (drawtree == TRUE)
    {
      XClearArea(Fm.display, Txid, Fm.tree.r.r_left, Fm.tree.r.r_top,
                 Fm.tree.r.r_width, Fm.tree.r.r_height, FALSE);
      fm_drawtree(FALSE) ;
    }
  else
    { 
      StateChanged = Fm.panning = TRUE ;
      scrollbar_scroll_to(sb, val) ;
    }
}


int
fm_init_tree()    /* Initialize tree. Called before window main loop. */
{
  register Tree_Pane_Object *f_p, *nf_p;    /* Node pointers */
  register WCHAR *n_p, *s_p;    /* String pointers */
  Boolean new;        /* function parameter */


  if (!fm_getcwd((char *) Fm.file[0]->path, MAXPATHLEN))
    err_exit(FILE_LINE, EGET("Cannot open folder %s"), Fm.file[0]->path) ;

  /* Build tree */

  f_p = (Tree_Pane_Object *)
        LINT_CAST(fm_malloc((unsigned) (sizeof(Tree_Pane_Object)))) ;
  f_p->name = (WCHAR *) fm_malloc((unsigned) 2) ;
  if (!f_p || !f_p->name) {
    EXIT_UI_STUDY();            /* for usability studies */
    exit(1);
  }

  Fm.tree.root = Fm.tree.head = f_p;
  STRCPY((char *)f_p->name, "/");
  f_p->parent = f_p->sibling = NULL;
  f_p->mtime = 0;
  f_p->status = 0;
  n_p = (WCHAR *) &Fm.file[0]->path[1] ;

  while ( *n_p )
  {
    /* Go down chain collecting names. (I assumed longest name
     * to be 32 characters...)
     */

    nf_p = (Tree_Pane_Object *) 
           LINT_CAST(fm_malloc((unsigned) (sizeof(Tree_Pane_Object)))) ;
    nf_p->name = (WCHAR *) fm_malloc((unsigned) 32) ;
    if (!nf_p || !nf_p->name) {
      EXIT_UI_STUDY();            /* for usability studies */
      exit(1);
    }

    f_p->child = nf_p;
    nf_p->parent = f_p;
    nf_p->sibling = NULL;
    nf_p->mtime = 0;
    nf_p->status = 0;
    s_p = nf_p->name;
    while (*n_p && *n_p != '/')
    {
      if ( s_p - nf_p->name < 31 )
        *s_p++ = *n_p;
      n_p++;
    }
    *s_p = NULL;
    if ( *n_p )
      n_p++;  /* Skip next / (if any) */
    f_p = nf_p;
  }
  f_p->child = NULL;
  Fm.tree.current = f_p;
  Fm.tree.last = f_p;
  ADD_CHILDREN(f_p, &new);
}


static int
add_children(f_p, new)      /* Add children to current node */
  register Tree_Pane_Object *f_p;      /* Node */
  Boolean *new;        /* Children found? */
{
  char stat_fname[MAXPATHLEN];    /* Full pathname to stat */
  register Tree_Pane_Object *nf_p;    /* Next tree pointer */
  Tree_Pane_Object *child[256];      /* Subdirectories */
  register Tree_Pane_Object *existing_child;  /* Ignore existing child */
  register int nchild;      /* Number of children */
  register struct dirent *dp;    /* File in directory */
  DIR *dirp;        /* Directory file ptr */
  struct stat fstatus;      /* Status info */
  register int i;        /* Index */
  Boolean compare;

/*  Add_children will return 0 on success. There are also two error exits:
 *  -1  - cannot allocate memory for tree node.
 *  -2  -  cannot open directory.
 */

  /* If this directory is a symbolic link, note it and return */

  if ((lstat((char *) Fm.file[Fm.curr_wno]->path, &fstatus) == 0) &&
    (fstatus.st_mode & S_IFMT) == S_IFLNK)
  {
    f_p->status |= SYMLINK;
    *new = TRUE;
    return(FM_SUCCESS);
  }

  /* Bitch if we can't get in... */

  if ((stat((char *) Fm.file[Fm.curr_wno]->path, &fstatus) == -1) ||
     ((dirp = opendir((char *) Fm.file[Fm.curr_wno]->path)) == NULL))
  {
    fm_msg(TRUE, Fm.msg[MECHDIR], (int) Fm.file[Fm.curr_wno]->path,
                                  (int) sys_errlist[errno]) ;
    return(-2);
  }


  compare = f_p->mtime && f_p->child;
  f_p->mtime = fstatus.st_mtime;
  nchild = 0;
  *new = FALSE;

/* If the directory has greater than two links, then there are
 * subdirectories.
 */

if (fstatus.st_nlink > 2)
  while ((dp = readdir(dirp)) != NULL)
  {
    /* Ignore '.' and '..' and any existing child.
     * (Names beginning with ".." are hidden for undelete)
     */

    if (dp->d_name[0] == '.' && 
      (dp->d_name[1] == '.' || dp->d_name[1] == NULL))
      continue;

    if (!compare)
      if ((f_p->child && 
        (strcmp((char *)f_p->child->name,dp->d_name)==0)))
        continue;

    SPRINTF(stat_fname, "%s/%s", Fm.file[Fm.curr_wno]->path, dp->d_name) ;
    if ((stat(stat_fname, &fstatus) == 0) &&
      (fstatus.st_mode & S_IFMT) == S_IFDIR )
    {
      /* Found a directory, bitch and return if we can't
       * allocate memory for structure or name.
       */
      if (((nf_p = (Tree_Pane_Object *) LINT_CAST(fm_malloc((unsigned) (sizeof(Tree_Pane_Object))))) == NULL)||
        ((nf_p->name = (WCHAR *) fm_malloc((unsigned)strlen(dp->d_name)+1))==NULL))
        return(-1);

      nf_p->parent = f_p;
      nf_p->child = NULL;
      STRCPY((char *)nf_p->name, dp->d_name);
      nf_p->mtime = 0;
      nf_p->status = 0;

      /* Remember each child */

      child[nchild] = nf_p;
      nchild++;
      if (nchild==256)
        break;
    }
  }
  CLOSEDIR(dirp);


  if (nchild)
  {
    if (nchild>1)
    {
      /* Sort children alphabetically */
      qsort((char *)child, nchild, sizeof(Tree_Pane_Object *), compare_name);
      
      /* Fix sibling pointers */
      for (i = 1; i < nchild; i++)
        child[i-1]->sibling = child[i];
    }
    child[nchild-1]->sibling = NULL;


    if (compare)
    {
      compare_child(f_p->child, child[0], new);
      return(FM_SUCCESS);
    }

    existing_child = f_p->child;
    f_p->child = child[0];

    if (existing_child)
    {
    /* Insert existing child into sorted array ...*/

    for (i = 0; i < nchild; i++)
      if (strcmp((char *)existing_child->name, (char *)child[i]->name)<0)
      {
        existing_child->sibling = child[i];
        if (i)
          child[i-1]->sibling = existing_child;
        else
          f_p->child = existing_child;
        break;
      }
    
    if (i==nchild)
    {
      /* ...must belong at end */

      child[i-1]->sibling = existing_child;
      existing_child->sibling = NULL;
    }
    }

    *new = TRUE;
  }
  else if (compare)
  {
    fm_destroy_tree(f_p->child);
    f_p->child = NULL;
    *new = TRUE;
  }


  return(FM_SUCCESS);
}

/* Return -1, 0, 1 if less than, equal to, or greater than */

static int
compare_name(f1, f2)
  Tree_Pane_Object **f1, **f2;
{
  return(strcoll((char *)(*f1)->name, (char *)(*f2)->name));
}

static int
compare_child(ff_p, fc_p, new)
  Tree_Pane_Object *ff_p, *fc_p;
  Boolean *new;
{
  register Tree_Pane_Object *f_p, *c_p, *t_p;
  long delete = 1;      /* Unlikely time (delete marker */

  c_p = fc_p;
  while (c_p)
  {
    /* Test current children against previous */

    for (f_p = ff_p; f_p; f_p = f_p->sibling)
      if (strcmp((char *)c_p->name, (char *)f_p->name) == 0)
        break;

    /* Exists, mark for delete */
    if (f_p)
      c_p->mtime = delete;
      
    c_p = c_p->sibling;
  }

  f_p = ff_p;
  while (f_p)
  {
    /* Test previous against current */

    for (c_p = fc_p; c_p; c_p = c_p->sibling)
      if (strcmp((char *)c_p->name, (char *)f_p->name) == 0)
        break;

    /* No longer exists, mark for delete */
    if (!c_p)
      f_p->mtime = delete;
      
    f_p = f_p->sibling;
  }

  /* Remove deleted/moved folders */

  for (f_p = ff_p, c_p = NULL; f_p;)
    if (f_p->mtime == delete)
    {
      if (c_p)
        c_p->sibling = f_p->sibling;
      else
        f_p->parent->child = f_p->sibling;
      t_p = f_p->sibling;
      f_p->sibling = NULL;
      fm_destroy_tree(f_p);
      *new = TRUE;
      f_p = t_p;
    }
    else
    {
      c_p = f_p;
      f_p = f_p->sibling;
    }
  f_p = c_p;

  /* Add new folders */

  for (c_p = fc_p; c_p; c_p = t_p)
    if (c_p->mtime != delete)
    {
      /* Tack it on the end */
      if (f_p)
        f_p->sibling = c_p;
      else
        ff_p->child = c_p;
      f_p = c_p;
      *new = TRUE;
      t_p = c_p->sibling;
    }
    else
    {
      t_p = c_p->sibling;
      /* Delete it */
      free(c_p->name);
      free((char *)c_p);
    }
  if (f_p)
    f_p->sibling = NULL;
}


int
fm_sort_children(t_p)      /* Sort node's children by name */
  Tree_Pane_Object *t_p;
{
  register Tree_Pane_Object *c_p;
  Tree_Pane_Object *child[256];
  register int cno;

  if (t_p->child == NULL || t_p->child->sibling == NULL)
    return;

  for (c_p = t_p->child, cno=0; c_p && cno<256; c_p = c_p->sibling)
    child[cno++] = c_p;

  qsort((char *)child, cno, sizeof(Tree_Pane_Object *), compare_name);
    
  /* Fix sibling pointers */

  child[cno] = NULL;
  while (cno) {
    child[cno-1]->sibling = child[cno];
    cno--;
  }
  t_p->child = child[0];
}


static WCHAR *E_p;        /* Current pathname pointer */

/*ARGSUSED*/
int
fm_expand_all_nodes(m, mi)
Menu m ;
Menu_item mi ;
{
  char sdir[MAXPATHLEN] ;     /* Save initial contents of Fm.file[0]->path. */
  Tree_Pane_Object *sibling;

  MENU_PRESSED(m, mi) ;    /* for usability testing */

  fm_busy_cursor(TRUE, FM_WIN);
  sibling = Fm.tree.selected->sibling;
  Fm.tree.selected->sibling = NULL;

  STRCPY(sdir, (char *) Fm.file[0]->path) ;
  if (fm_getpath(Fm.tree.selected, Fm.file[0]->path) ||
      chdir((char *) Fm.file[0]->path) == -1)
    fm_msg(TRUE, sys_errlist[errno]);
  else
  {
    fm_msg(FALSE, Fm.msg[MEXPANDALL_1]);
    Fm.stopped = FALSE;
    E_p = Fm.file[0]->path + strlen((char *) Fm.file[0]->path) ;
    if (expand_all(Fm.tree.selected) == -1)
    {
      fm_msg(TRUE, MGET("Out of memory. Changing to path view.")) ;
      fm_destroy_tree(Fm.tree.selected);
      Fm.tree.selected->child = NULL;
      Fm.tree.selected->mtime = 0;
      fm_switch_tree((Menu) NULL, (Menu_item) NULL);
      fm_busy_cursor(FALSE, FM_WIN);
      return;
    }
    Fm.tree.selected->sibling = sibling;
    fm_drawtree(TRUE);
    STRCPY((char *) Fm.file[0]->path, sdir) ;
    CHDIR((char *) Fm.file[0]->path) ;
    if (!Fm.stopped)
      fm_msg(FALSE, "");
   }
  fm_busy_cursor(FALSE, FM_WIN);
}


static int
expand_all(f_p)
  register Tree_Pane_Object *f_p;
{
  Boolean new;
  register WCHAR *c_p;

  while (f_p && !Fm.stopped)
  {
    /* Unprune branches */
    if (f_p->status & PRUNE)
      f_p->status &= ~PRUNE;

    if (f_p->mtime == 0 || !(f_p->status & TEXPLORE))
      if (add_children(f_p, &new) == -1) return(-1);
    if (f_p->child)
    {
      c_p = f_p->child->name;
      *E_p++ = '/';
      while ((*E_p++ = *c_p++) != NULL) continue ;
      E_p--;
      if (expand_all(f_p->child) == -1) return(-1);
    }
    if ((f_p = f_p->sibling) != NULL)
    {
      c_p = f_p->name;
      while (*E_p != '/')
        E_p--;
      while ((*(++E_p) = *c_p++) != NULL) continue ;
    }
  }
  while (*E_p != '/')
    E_p--;
  *E_p = NULL;
  return(FM_SUCCESS);
}


static int
expand_node(f_p, new)
  register Tree_Pane_Object *f_p;
  Boolean *new;        /* New children? */
{

  if ( (add_children(f_p, new) == FM_SUCCESS) && *new == FALSE )
  {
    /* No children (but show that it has been explored) */

    draw_folder(f_p, FT_DIR_OPEN);
    if (Fm.color)
      tree_rop(f_p->x, f_p->y, Folder_bg, 
        (Drawable) Fm.treev.mask[FT_DIR]);
    tree_rop(f_p->x, f_p->y, Folder_fg, (Drawable) Fm.treev.icon[FT_DIR]);
    draw_selected_folder(f_p, FT_DIR_OPEN);
  }
}


int
fm_destroy_tree(f_p)  /* Free up memory allocated to (portion of) tree */
  register Tree_Pane_Object *f_p;
{
  for ( ; f_p; f_p = f_p->sibling)
    if (f_p->child)
      fm_destroy_tree(f_p->child);
    else
    {
      free(f_p->name);
      free((char *)f_p);
    }
}


void
adjust_tree(wno)     /* Adjust main pane directory tree for this window no. */
int wno ;
{
  char stat_fname[MAXPATHLEN] ;      /* Full pathname to stat. */
  DIR *dirp ;                        /* Directory file pointer. */
  Tree_Pane_Object *f_p, *p_p ;
  void add_tree_entry(), remove_tree_entry() ;
  struct dirent *dp ;                /* Current file in directory. */
  struct stat fstatus ;              /* Stat/lstat status information. */

/*  NOTE:
 *
 *  This can probably be improved by defining another entry type for the
 *  status field of a tree node. At the start of the routine, this status
 *  field can be turned on for all the childs sibling entries. When a
 *  directory is found, then this status field is turned off. The delete
 *  folder section then only has to look for entries with this field still
 *  set in the status byte and delete them, rather then stat'ing all the
 *  files again.
 */

  Fm.redraw_tree = FALSE ;
  f_p = path_to_node(Fm.file[wno]->path) ;    /* Get tree node for directory. */

/* If this directory is a symbolic link, note it and return */

  if ((lstat((char *) Fm.file[wno]->path, &fstatus) == 0) &&
      (fstatus.st_mode & S_IFMT) == S_IFLNK)
    {
      f_p->status |= SYMLINK ;
      return ;
   }

/* Bitch if we can't get in... */

  if ((stat((char *) Fm.file[wno]->path, &fstatus) == -1) ||
      ((dirp = opendir((char *) Fm.file[wno]->path)) == NULL))
    {
      fm_msg(TRUE, Fm.msg[MECHDIR],
             (int) Fm.file[wno]->path, (int) sys_errlist[errno]) ;
      return ;
    }

  while ((dp = readdir(dirp)) != NULL)  /* Add in new directory tree nodes. */
    {
                                     /*  Ignore '.' and '..' */
      if (dp->d_name[0] == '.' &&
         (dp->d_name[1] == '.' || dp->d_name[1] == NULL)) continue ;

      SPRINTF(stat_fname, "%s/%s", Fm.file[wno]->path, dp->d_name) ;
      if ((stat(stat_fname, &fstatus) == 0) &&
          (fstatus.st_mode & S_IFMT) == S_IFDIR )
        {

/*  Add a tree entry for the directory found. Note that if the tree entry
 *  already exists, then this is a null operation.
 */
          add_tree_entry(f_p, (WCHAR *) dp->d_name) ;
        }
    }
  CLOSEDIR(dirp) ;

/*  Some folders may have been deleted from this directory. The childs
 *  sibling list is followed to the end, and each file is stat'ed to see
 *  if it still exists. If it doesn't, then that entry is removed.
 */

  p_p = f_p ;             /* Save pointer to parent node. */
  f_p = f_p->child ;
  while (f_p != NULL)
    {
      SPRINTF(stat_fname, "%s/%s", Fm.file[wno]->path, f_p->name) ;
      if (stat(stat_fname, &fstatus) == -1)
        {
          remove_tree_entry(p_p, f_p->name) ;
        }
      f_p = f_p->sibling ;
    }
  if (Fm.redraw_tree == TRUE)
    {
      fm_drawtree(TRUE) ;
      Fm.redraw_tree = FALSE ;
    }
}


Tree_Pane_Object *
path_to_node(name)   /* Find the tree node for the given pathname. */
WCHAR *name ;
{
  WCHAR *n_p ;                     /* Name pointer */
  Tree_Pane_Object *f_p, *parent ;        /* Tree pointers */
  int more ;                      /* More of path name to come? */

  more = TRUE ;

  if (*name == '/')               /* Begin at root? */
    {
      name++ ;
      if (*name == NULL)
        {
          more = FALSE ;
          f_p = Fm.tree.root ;
        }
      else
        {   
          f_p = Fm.tree.root->child ;
          parent = Fm.tree.root ;
        }
    }
  else                     /* Begin at selected or current folder... */
    {   
      f_p = Fm.tree.selected ? Fm.tree.selected : Fm.tree.current ;
      parent = f_p ;
      f_p = f_p->child ;
      if (f_p) f_p->status &= ~PRUNE ;
    }

  while (more)                                 /* Get next folder name... */
    {
      while (*name == '/') name++ ;            /* Skip extra /'s */
      n_p = name ;
      while (*n_p && *n_p != '/') n_p++ ;
      if ((more = (*n_p == '/')) != NULL) *n_p = NULL ;
      else if (n_p == name) break ;            /* / at end */

      for (; f_p; f_p = f_p->sibling)
        if (strcmp((char *)f_p->name, (char *)name) == 0) break ;

      if (f_p)                                 /* Found folder? */
        {
          if (more)
            {
              parent = f_p ;
              f_p = f_p->child ;
              if (f_p) f_p->status &= ~PRUNE ;
            }
          else break ;                         /* Last folder in path */
        }
      else                                     /* We have to make folder */
        {
          if (((f_p = (Tree_Pane_Object *)
              LINT_CAST(fm_malloc((unsigned) (sizeof(Tree_Pane_Object))))) == NULL) ||
              ((f_p->name = (WCHAR *) fm_malloc((unsigned) strlen((char *)name)+1)) == NULL))
            return(NULL) ;

/* Assign parent some bogus time so it thinks we've seen this folder,
 * (revisiting folder will expand it, but preserve existing children)
 */
          if (parent && parent->mtime == 0 && parent->child)
             parent->mtime = 10 ;

          STRCPY((char *)f_p->name, (char *)name) ;
          f_p->parent = parent ;
          f_p->sibling = parent->child ;
          f_p->child = NULL ;
          f_p->status = 0 ;
          f_p->mtime = 0 ;
          parent->child = f_p ;
                         
          parent = f_p ;
        }
      if (more)
        {
          *n_p = '/' ;
          name = n_p + 1 ;
        }
    }
  return(f_p) ;
}


void   
add_tree_entry(node, name)   /* Add a node entry beneath this node. */
Tree_Pane_Object *node ;
WCHAR *name ;
{      
  Tree_Pane_Object *f_p ;
  Tree_Pane_Object *l_p = NULL ;   /* Pointer to previous tree node entry. */
  Tree_Pane_Object *nf_p ;         /* Pointer to new folder tree entry. */
  Boolean end = TRUE ;     /* Set false if entry is in middle of list. */

  f_p = node->child ;
  while (f_p != NULL)
    {
      if (!strcmp((char *)f_p->name, (char *)name)) return ;
      if (strcmp((char *)f_p->name, (char *)name) > 0)
        {
          end = FALSE ;
          break ;
        }
      l_p = f_p ;
      f_p = f_p->sibling ;
    }

  if (((nf_p = (Tree_Pane_Object *)
      LINT_CAST(fm_malloc((unsigned) (sizeof(Tree_Pane_Object))))) == NULL)||
      ((nf_p->name = (WCHAR *) fm_malloc((unsigned) strlen((char *)name)+1)) == NULL))
    return ;

  nf_p->parent = (f_p == NULL) ? node : f_p->parent ;
  nf_p->child = NULL ;
  STRCPY((char *)nf_p->name, (char *)name) ;
  nf_p->mtime = 0 ;
  nf_p->status = TEXPLORE ;

/*  Three possible situations could have occured.
 *
 *  (1) The new entry goes at the start of the sibling chain:
 *      (a) New entries sibling pointer will point to the current value of
 *          the parents child pointer.
 *      (b) The parents child pointer will then point to the new entry.
 *
 *  (2) The new entry goes in the middle of the sibling chain:
 *      (a) New entries sibling pointer gets set to the current value of
 *          the previous entries sibling pointer.
 *      (b) The previous entries sibling pointer will point to this new entry.
 *
 *  (3) The new entry goes at the end of the chain:
 *      (a) Previous entries sibling pointer gets points to the new entry.
 *      (b) The new entries sibling pointer points to NULL.
 */

  if (l_p == NULL)                                     /* Start of chain. */
    {
      nf_p->sibling = nf_p->parent->child ;
      nf_p->parent->child = nf_p ;
    }
  else if (end == FALSE)                               /* Middle of chain. */
    {
      nf_p->sibling = l_p->sibling ;
      l_p->sibling = nf_p ;
    }
  else                                                 /* End of chain. */
    {
      l_p->sibling = nf_p ;
      nf_p->sibling = NULL ;
    }
  Fm.redraw_tree = TRUE ;
}


void
remove_tree_entry(node, name)   /* Remove tree entry from below this node. */
Tree_Pane_Object *node ;
WCHAR *name ;
{
  Tree_Pane_Object *f_p ;               /* Pointer to current tree node. */
  Tree_Pane_Object *l_p = NULL ;        /* Pointer to previous tree node. */

  f_p = node->child ;
  while (f_p != NULL)
    {
      if (!strcmp((char *)f_p->name, (char *)name))
        {

/*  We've found the entry that needs removing. If the previous tree node
 *  pointer is NULL, then this node is the first in the sibling chain, and
 *  we have to set the found nodes parents child node pointer to point to
 *  the found nodes sibling pointer.
 *
 *  If the previous tree node pointer isn't NULL, then we are part way
 *  down the chain, and so we need to set the previous nodes sibling pointer
 *  to the found nodes sibling pointer.
 *
 *  Confused?  You won't be after this weeks episode of ...
 */
          if (l_p == NULL) f_p->parent->child = f_p->sibling ;
          else l_p->sibling = f_p->sibling ;

          free(f_p->name) ;             /* Remove node. */
          free((char *) f_p) ;
          Fm.redraw_tree = TRUE ;
          return ;
        }
      l_p = f_p ;
      f_p = f_p->sibling ;
    }
}


int
fm_getpath(c_p, buf)      /* Get full path name from node in tree */
  register Tree_Pane_Object *c_p;    /* Node */
  WCHAR *buf;      /* Place path in buffer */
{
  Tree_Pane_Object *level[33];
  register int levelno;
  register WCHAR *p_p, *s_p;

  /* Get full path name; back up tree and copy it in reverse order. */
  for (levelno = 0; c_p; c_p = c_p->parent, levelno++)
  {
    if ( levelno > 32 )
    {
      /* Too deep; use slower system call instead */
      if (!fm_getcwd((char *) buf, MAXPATHLEN))
      {
        fm_msg(TRUE, buf);
        return(FAILURE);
      }
    }
    level[levelno] = c_p;
  }

  p_p = buf;
  levelno -= 2;    /* Skip root */
  while ( levelno >= 0 )
  {
    *p_p++ = '/';
    s_p = level[levelno]->name;
    while ( *s_p )
      *p_p++ = *s_p++;
    levelno--;
  }
  if ( p_p == buf )
    *p_p++ = '/';
  *p_p = NULL;

  c_p = level[0];

  return(FM_SUCCESS);
}


static Tree_Pane_Object *
mouse(x, y, f_p)                 /* Are we over a folder? */
int x, y ;
Tree_Pane_Object *f_p ;
{
  Chosen = NULL ;
  mouse_recursive(x, y, f_p) ;
  return(Chosen) ;
}


static int
mouse_recursive(x, y, f_p)
  register int x, y;
  register Tree_Pane_Object *f_p;
{
  if (Chosen)
    return;

  for ( ; f_p; f_p = f_p->sibling )
  {
    if (!Fm.see_dot && f_p->name[0] == '.')
      if (strcmp((char *) f_p->name, ".wastebasket")) continue ;

    if (f_p->sibling && f_p->sibling->stack)
    {
      /* The visible portion of a stacked folder should
       * be selectable; since the last stacked folder
       * is completely visible, work backwards...
       */

      Tree_Pane_Object *lf_p = f_p;
      register int sno = 0;

      /* Collect stacked folders... */

      Mouse_stack[sno++] = f_p;
      for (f_p = f_p->sibling; f_p && f_p->stack; f_p = f_p->sibling)
        Mouse_stack[sno++] = f_p;

      /* ... and compare them in reverse order */

      while (sno--)
        if ( ( x >= Mouse_stack[sno]->x && 
             x <= Mouse_stack[sno]->x+TREE_GLYPH_WIDTH ) &&
           ( y >= Mouse_stack[sno]->y && 
             y <= Mouse_stack[sno]->y+TREE_GLYPH_HEIGHT ) )
        {
          Chosen = Mouse_stack[sno];
          return;
        }
      f_p = lf_p;
    }
    

    if ( ( x >= f_p->x && x <= f_p->x+TREE_GLYPH_WIDTH ) &&
       ( y >= f_p->y && y <= f_p->y+TREE_GLYPH_HEIGHT ) )
    {
      Chosen = f_p;
      return;
    }
    if (f_p->child && !(f_p->status & PRUNE))
      mouse_recursive(x, y, f_p->child);
  }
}


Tree_Pane_Object *
fm_infolder(x, y)    /* Return folder name at coordinate */
  int x, y;
{
  if (Fm.left_scrollbar)    /* offset by scrollbar if there */
    x -= SCROLLBAR_WIDTH;

  if (Fm.treeview)
  {
    /* Only the tree can scroll, adjust for scrolling... */
    x += Fm.tree.r.r_left;
    y += Fm.tree.r.r_top;

    return(mouse(x, y, Fm.tree.head));
  }
  else return(path_chosen(x, y));
}


/*ARGSUSED*/
int
fm_open_folder(m, mi)      /* Open selected folder */
Menu m ;
Menu_item mi ;
{
  int len;
  char buf[MAXPATH];
  char last_path[MAXPATH];
  char resolved_name[MAXPATH];
  Boolean children;
  char *b_p = buf;
  char *s_p;
  struct stat fstatus;
  Boolean new;

  MENU_PRESSED(m, mi) ;		/* for usability studies */

  if (!Fm.treeview) {
    fm_open_path();
    return;
  }
  STRCPY(last_path, (char *) Fm.file[0]->path) ;
  if (fm_getpath(Fm.tree.selected, Fm.file[0]->path) ||
      chdir((char *) Fm.file[0]->path) == -1)  {
    fm_msg(TRUE, sys_errlist[errno]);
    return;
  }

  fm_busy_cursor(TRUE, FM_WIN);

  /* Open reveals folder's children, if not currently visible */
  if (Fm.tree.selected->mtime == 0 || !(Fm.tree.selected->status & TEXPLORE))
  {
    expand_node(Fm.tree.selected, &children);
    if (children)
      fm_drawtree(TRUE);
  }
  else if ((stat((char *) Fm.file[0]->path, &fstatus) == 0) &&
     Fm.tree.selected->mtime < fstatus.st_mtime)
  {
    /* Folder has been modified; check subfolders */
    if (add_children(Fm.tree.selected, &new) == 0)
      if (new)
        fm_drawtree(TRUE);
  }
  Fm.tree.selected->status |= TEXPLORE;

  /* Open reveals hidden folder */
  if (Fm.tree.selected->status & PRUNE)
  {
    Fm.tree.selected->status &= ~PRUNE;
    fm_drawtree(TRUE);
  }

  /* Open a symbolically linked folder displays the link contents */
  if (Fm.tree.selected->status & SYMLINK)
  {
    /* Symbolic link to directory; get reference's real name.
     * These names may be relative pathnames...
     */
 
    b_p = buf;
    if ((len=readlink((char *) Fm.file[0]->path, b_p, MAXPATH-1)) == -1)
    {
      fm_msg(TRUE, sys_errlist[errno]);
      fm_busy_cursor(FALSE, FM_WIN);
      return;
    }
    b_p[len] = 0;
 
    /* Relative pathname? */
    if (*b_p != '/')
    {
      /* Translate to absolute */
      STRCPY(resolved_name, (char *) Fm.file[0]->path) ;
      if ((s_p = (char *) strrchr(resolved_name, '/')) != NULL)
        *(s_p+1) = NULL;
      STRCAT(resolved_name, b_p);
      STRCPY(buf, resolved_name);
      FM_REALPATH(b_p, resolved_name) ;
      b_p = resolved_name;
    }
    fm_msg(FALSE, Fm.msg[MLINKEDTO], (int)Fm.tree.selected->name, (int) b_p);
 
    draw_selected_folder(Fm.tree.selected, FT_DIR_OPEN);
    Fm.tree.selected = NULL;
    fm_openfile(b_p, (char *)0, TRUE, 0);
  }
  else
  {
    Fm.tree.current = Fm.tree.selected;  /* Selected is now open */
    draw_folder(Fm.tree.selected, FT_DIR_OPEN);  /* Turn reverse off */
    fm_showopen();    /* Show open folder */
    draw_selected_folder(Fm.tree.selected, FT_DIR_OPEN);  /* Turn reverse back on */
    if (!EQUAL(last_path, (char *) Fm.file[0]->path))
      fm_display_folder((BYTE) FM_NEW_FOLDER, 0); /* Open & paint directory */
  }
  fm_busy_cursor(FALSE, FM_WIN);
}
 

int
fm_open_path()
{
  char last_path[MAXPATH];

  fm_busy_cursor(TRUE, FM_WIN);
  Fm.tree.current = Fm.tree.selected;
  STRCPY(last_path, (char *) Fm.file[0]->path) ;
  fm_getpath(Fm.tree.selected, Fm.file[0]->path) ;
  if (chdir((char *) Fm.file[0]->path) == -1)
    fm_msg(TRUE, sys_errlist[errno]);
  fm_drawtree(TRUE);

  if (!EQUAL(last_path, (char *) Fm.file[0]->path))
    fm_display_folder((BYTE) FM_NEW_FOLDER, 0);
  fm_busy_cursor(FALSE, FM_WIN);
}
 

static int
calc_tree(f_p, y)      /* Calculate tree's coordinates */
  register Tree_Pane_Object *f_p;    /* Current node */
  int y;        /* Current y level */
{
  register Tree_Pane_Object *nf_p = NULL;    /* Previous sibling */
  register int stack = 0;      /* Current stack level */
  register Tree_Pane_Object *first_visible;   /* 1st visible sibling */
  register Tree_Pane_Object *last_visible;  /* last visible sibling */

/*  Note: this is a tricky function using recursion.  Starting with a
 *  parent (current) node, loop through all its sibling and check
 *  their children to determing the x & y positions of the folder icons.
 *  Ignore invisible folders (i.e. starting with ".") if the tool props
 *  showing invisible files is off.
 */
  for (; f_p; f_p = f_p->sibling)
  {
    if (!Fm.see_dot && f_p->name[0] == '.') 
      if (strcmp((char *) f_p->name, ".wastebasket")) continue ;

    if (f_p->child && !(f_p->status & PRUNE))
    {
      /* recursive call to check the child folder */
      calc_tree(f_p->child,y+(TREE_GLYPH_HEIGHT<<1));

/*  The child's x & y coordinates are now set.  Check through the child's
 *  sibling folders to get the beginning and ending x position, excluding
 *  hidden folders of course.
 */ 
      nf_p = f_p->child;
      first_visible = NULL; 
      last_visible = NULL;
      for (; nf_p; nf_p = nf_p->sibling)
      {
        if (Fm.see_dot || nf_p->name[0] != '.') 
        {
          if (!first_visible)
            first_visible = nf_p;

          last_visible = nf_p;
        }
      }

      if (!(first_visible && last_visible))
      {

/*  In this case, there are no visible children folders, so calculate the
 *  x position of the folder from the latest Xpos.
 */
        if (stack>MAXSTACKDEPTH)
        {
          nf_p = NULL;
          Xpos -= TREE_GLYPH_WIDTH;
        }

        if (nf_p && (nf_p->child == NULL ||
               nf_p->status == PRUNE))
        {
          Xpos += TREE_GLYPH_WIDTH>>2;
          ++stack;
        }
        else
        {
          stack = 0;
          Xpos += TREE_GLYPH_WIDTH+(TREE_GLYPH_WIDTH>>2);
        }
        f_p->x = Xpos;
      }
      else
      {

/*  Otherwise, since there were visible children folders, calculate the
 *  x position of the folder from its children folders.
 */
        f_p->x = first_visible->x+
          ((last_visible->x-first_visible->x)/2);
        stack = 0;
      }
    }
    else
    {

/*  In this case, there are no children folders, so calculate the
 *  x position of the folder from the latest Xpos.
 */
      if (stack>MAXSTACKDEPTH)
      {
        nf_p = NULL;
        Xpos -= TREE_GLYPH_WIDTH;
      }

      if (nf_p && (nf_p->child == NULL ||
          nf_p->status == PRUNE))
      {
        Xpos += TREE_GLYPH_WIDTH>>2;
        ++stack;
      }
      else
      {
        stack = 0;
        Xpos += TREE_GLYPH_WIDTH+(TREE_GLYPH_WIDTH>>2);
      }
      f_p->x = Xpos;
    }
    if (Xpos>Xmax)
      Xmax = Xpos;
    f_p->stack = stack;
    f_p->y = y+(f_p->stack*((TREE_GLYPH_HEIGHT>>1)+
      (TREE_GLYPH_HEIGHT>>3)));
    if (f_p->y > Ymax)
      Ymax = f_p->y;
    nf_p = f_p;
  }
}


static int
display_tree(f_p)      /* Display tree at folder */
  register Tree_Pane_Object *f_p;
{
  int type ;
  register int x;
  XPoint arc[3];

  for (; f_p; f_p = f_p->sibling)
  {
    if (!Fm.see_dot && f_p->name[0] == '.')
      if (strcmp((char *) f_p->name, ".wastebasket")) continue ;

    if ( f_p == Fm.tree.current )
      type = FT_DIR_OPEN ;
    else if ( f_p->mtime && !(f_p->status & PRUNE) )
      type = FT_DIR ;
    else
      type = FT_DIR_UNEXPLORED ;

    draw_folder(f_p, type) ;

    /* Connect node with parent */

    if (f_p != Fm.tree.head && f_p->stack == 0)
    {
      /* Straight up to tab height... */
      x = f_p->x+(TREE_GLYPH_WIDTH>>1);
      arc[0].x = x;
      arc[0].y = f_p->y+(TREE_GLYPH_HEIGHT>>3);
      arc[1].x = x;
      arc[1].y = f_p->y;
      arc[2].x = f_p->parent->x+(TREE_GLYPH_WIDTH>>1);
      arc[2].y = f_p->y-TREE_GLYPH_HEIGHT;
      XDrawLines(Fm.display, Txid, Fm.gcs.line, arc, 3, CoordModeOrigin);
    }

    if (f_p->child && !(f_p->status & PRUNE))
      display_tree(f_p->child);
  }
}


int
fm_drawtree(calc)      /* Draw path pane */
  Boolean calc;      /* Recalculate tree positions */
{
  Tree_Pane_Object *saved_sibling;

  /* Lock and clear canvas... */

  if (calc)
  {
    XClearArea(Fm.display, Txid, Fm.tree.r.r_left, Fm.tree.r.r_top,
      Fm.tree.r.r_width, Fm.tree.r.r_height, FALSE);
  }

  if (Fm.treeview)
  {
    if (Fm.tree.head == NULL) 
    {
      return;  /* Tree not setup yet. */
    }
    if (calc)
    {
      Xpos = MARGIN - (TREE_GLYPH_WIDTH+ (TREE_GLYPH_WIDTH>>2));
      Xmax = Xpos;
      Ymax = MARGIN;
      calc_tree(Fm.tree.head, Ymax);
      
      Fm.dont_paint = TRUE;
      /* This clears canvas */
      XV_SET(Fm.tree.canvas, 
        CANVAS_WIDTH, Xmax+(TREE_GLYPH_WIDTH<<1),
        CANVAS_HEIGHT, Ymax+TREE_GLYPH_HEIGHT, 
        0);
      Fm.dont_paint = FALSE;
    }

    /* If we've changed the tree's root, we don't want to
     * display any of it's possible sibling...
     */

    saved_sibling = Fm.tree.head->sibling;
    Fm.tree.head->sibling = NULL;
    display_tree(Fm.tree.head);
    Fm.tree.head->sibling = saved_sibling;

    draw_selected_folder(Fm.tree.selected, FT_DIR_OPEN);
  }
  else draw_path();
}


int
fm_showopen()      /* Avoid repainting tree to show open folder */
{
  int type ;

  if (!Fm.treeview)
  {
    draw_path();
    Fm.tree.last = Fm.tree.current;
    return;
  }

  /* We've seen this folder already.  Just exchange the open folder icons
   */
  if (Fm.tree.last)
  {
    register Tree_Pane_Object *f_p;

    draw_folder(Fm.tree.last, FT_DIR) ;

    f_p = Fm.tree.last->sibling;
    if (!Fm.tree.last->child && f_p && f_p->stack)
    {
      /* Open folder was in stack -- repaint rest of stack */
      for (; f_p && f_p->stack; f_p = f_p->sibling)
      {
        type = ( f_p->mtime ? FT_DIR : FT_DIR_UNEXPLORED ) ;
        draw_folder(f_p, type) ;
      }
    }
  }

  erase_folder(Fm.tree.current, FT_DIR) ;
  draw_folder(Fm.tree.current, FT_DIR_OPEN) ;

  /* Ensure that this folder is visible... */

  fm_visiblefolder(Fm.tree.current);
  Fm.tree.last = Fm.tree.current;
}


static int
draw_path()          /* Draw folder path */
{
  Tree_Pane_Object *level[32];      /* Nodes in path */
  int itype ;
  register int x;        /* X coordinate */
  register int y;        /* Y coordinate */
  register int levelno;      /* level array index */
  register Tree_Pane_Object *f_p;      /* Node pointer */


  /* Get full path name; back up tree */

  f_p = Fm.tree.current;
  for ( levelno = 0; f_p; f_p = f_p->parent, levelno++ )
  {
    if ( levelno > 32 )
    {
      fm_msg(TRUE, MGET("> 32 levels deep")) ;
      return;
    }
    level[levelno] = f_p;
  }

  y = MARGIN+Fm.tree.r.r_top;
  x = (TREE_GLYPH_WIDTH>>2)+Fm.tree.r.r_left;

  /* Do we have enough room to display full path?  If not then
   * display from current folder back with a line to indicate
   * the truncation.
   */

  if ((levelno*TREE_GLYPH_WIDTH) +((levelno)*(TREE_GLYPH_WIDTH>>2))
    > Fm.tree.r.r_width)
  {
    levelno = (Fm.tree.r.r_width-MARGIN)/(TREE_GLYPH_WIDTH+
      (TREE_GLYPH_WIDTH>>2));

    if (levelno<1)
      levelno = 1;    /* MUST be one visible! */

    XDrawLine(Fm.display, Txid, Fm.gcs.line, 0, y+(TREE_GLYPH_HEIGHT>>1), 
      TREE_GLYPH_WIDTH>>2, y+(TREE_GLYPH_HEIGHT>>1));
  }

  /* Display path */

  Npath = levelno;
  levelno--;
  while (levelno > -1)
  {
    f_p = level[levelno];
    itype = (levelno) ? FT_DIR : FT_DIR_OPEN ;
    f_p->x = x;
    f_p->y = y;
    draw_folder(f_p, itype) ;

    x += TREE_GLYPH_WIDTH + (TREE_GLYPH_WIDTH>>2);

    /* Connecting arc to next folder */

    if (levelno)
      XDrawLine(Fm.display, Txid, Fm.gcs.line,
                x-(TREE_GLYPH_WIDTH>>2),
                y+(TREE_GLYPH_HEIGHT>>1),
                x, y+(TREE_GLYPH_HEIGHT>>1));

    levelno--;
  }
  Fm.tree.last = Fm.tree.current;
  draw_selected_folder(Fm.tree.selected, FT_DIR_OPEN);
}


static Tree_Pane_Object *
path_chosen(x, y)               /* What path item was chosen? */
register int x, y ;
{
  register int w, fno;
  Tree_Pane_Object *f_p;

  /* Check reasonable boundaries */

  w = TREE_GLYPH_WIDTH+(TREE_GLYPH_WIDTH>>2);
  if (x<MARGIN || y<MARGIN || y>(MARGIN+TREE_GLYPH_HEIGHT) || x>(w*Npath))
    return(NULL);

  /* Get folder number chosen (ensure that we're not in folder gap) */

  x -= TREE_GLYPH_WIDTH>>2;
  fno = x / w;
  if (fno>0)
    x -= w*fno;
  if (x>TREE_GLYPH_WIDTH)
    return(NULL);

  fno++;
  f_p = Fm.tree.current;
  while (fno < Npath)
  {
    f_p = f_p->parent;
    fno++;
  }
  return(f_p);
}


int
fm_visiblefolder(f_p)      /* Make folder visible in tree */
  register Tree_Pane_Object *f_p;
{
  Xv_Window first_view ;
  int newpos;

  first_view = xv_get(Fm.tree.canvas, OPENWIN_NTH_VIEW, 0) ;

  /* Try and center folder in window */

  if (f_p->x < Fm.tree.r.r_left || 
    f_p->x+(TREE_GLYPH_WIDTH>>1) > Fm.tree.r.r_left+Fm.tree.r.r_width)
  {
    newpos = f_p->x - (Fm.tree.r.r_width>>1);
    if (newpos<0)
      newpos = 0;
    newpos /= 10;
    scrollbar_scroll_to(xv_get(Fm.tree.canvas,
                        OPENWIN_HORIZONTAL_SCROLLBAR, first_view), newpos) ;
  }

  if (f_p->y < Fm.tree.r.r_top ||
    f_p->y+(TREE_GLYPH_HEIGHT>>1) > Fm.tree.r.r_top+Fm.tree.r.r_height)
  {
    newpos = f_p->y - (Fm.tree.r.r_height>>1);
    if (newpos<0)
      newpos = 0;
    newpos /= 10;
    scrollbar_scroll_to(xv_get(Fm.tree.canvas,
                        OPENWIN_VERTICAL_SCROLLBAR, first_view), newpos) ;
  }
}


/*ARGSUSED*/
void
fm_addparent_button(m, mi)    /* Add tree root's parent */
Menu m ;
Menu_item mi ;
{
  MENU_PRESSED(m, mi) ;    /* for usability testing */

  /* Restore current head */
  if (Fm.tree.sibling && Fm.tree.sibling->parent == Fm.tree.head->parent)
    Fm.tree.head->sibling = Fm.tree.sibling;
  add_parent(Fm.tree.head->parent);
}


static int
add_parent(f_p)      /* Add parent to folder */
  Tree_Pane_Object *f_p;
{
  Fm.tree.head = f_p;
  fm_drawtree(TRUE);
  if (Fm.tree.selected)
    fm_visiblefolder(Fm.tree.selected);    /* Track selected */
}


/*ARGSUSED*/
int
fm_hide_node(m, mi)      /* Don't show selected folder's descendents */
Menu m ;
Menu_item mi ;
{

  MENU_PRESSED(m, mi) ;    /* for usability testing */

/* Bug fix 1041681: stop "hide subfolders" option from toggling */

  if (!(Fm.tree.selected->status & PRUNE))
  {
    if (Fm.tree.selected != Fm.tree.current)
    {
      fm_destroy_tree(Fm.tree.selected->child);
      Fm.tree.selected->child = NULL;
      Fm.tree.selected->mtime = 0;
    }
    else
      Fm.tree.selected->status |= PRUNE;
  }

  fm_drawtree(TRUE);
  fm_visiblefolder(Fm.tree.selected);    /* Track selected */
}


/*ARGSUSED*/
int
fm_set_root(m, mi)      /* Set tree root to current folder */
Menu m ;
Menu_item mi ;
{
  Xv_Window this_view ;
  Scrollbar hsb, vsb ;

  MENU_PRESSED(m, mi) ;    /* for usability testing */

  this_view = xv_get(Fm.tree.pw, CANVAS_PAINT_VIEW_WINDOW) ;
  hsb = xv_get(Fm.tree.canvas, OPENWIN_HORIZONTAL_SCROLLBAR, this_view) ;
  vsb = xv_get(Fm.tree.canvas, OPENWIN_VERTICAL_SCROLLBAR,   this_view) ;

  if (Fm.tree.selected != Fm.tree.head)
  {
    if (xv_get(hsb, SCROLLBAR_VIEW_START)) scrollbar_scroll_to(hsb, 0) ;
    if (xv_get(vsb, SCROLLBAR_VIEW_START)) scrollbar_scroll_to(vsb, 0) ;
    Fm.tree.sibling = Fm.tree.selected->sibling;
    Fm.tree.selected->sibling = NULL;
    add_parent(Fm.tree.selected);
    Fm.tree.last = NULL;
  }
}


int
fm_openfile(name, pattern, folder, wno) /* Open a file */
  char *name;       /* File name (incl path) */
  char *pattern;      /* Pattern it matched */
  Boolean folder;     /* Goto folder? */
  int wno;
{
  register char *n_p;     /* Name pointer */
  char *fname;      /* File name (excl path) */
  register Tree_Pane_Object *f_p, *parent;/* Tree pointers */
  register int more;      /* More of path name to come? */
  Boolean make_folder = FALSE;  /* Did we make a folder? */
  Tree_Pane_Object *child;    /* Temp folder child */


  /* Automounter mounts folders to /tmp_mnt/net/<m/c name> when you
   * cd to /net/<m/c name>.  Peel this off if the user wants to
   * revisit some folder...
   */

  if (EQUALN(name, "/tmp_mnt/net")) name += 8 ;

  if (folder)
    fname = NULL;
  else
  {
    /* Remove last component of path */

    n_p = name;
    while (*n_p)
      n_p++;
    while (*n_p != '/' && n_p != name)
      n_p--;
 
    /* It's a filename, match it */
    if (n_p == name)
    {
      fname = n_p;
      goto match;
    }
 
    fname = n_p+1;
    *n_p = NULL;
  }
 
  more = TRUE;
 
  if (*name == '/')
  {
    /* Begin at root... */
    name++;
    if (*name == NULL)
    {
      more = FALSE;
      f_p = Fm.tree.root;
    }
    else
    {
      f_p = Fm.tree.root->child;
      parent = Fm.tree.root;
    }
  }
  else
  {
    /* Begin at selected or current folder... */
    f_p = Fm.tree.selected ? Fm.tree.selected : Fm.tree.current;
    parent = f_p;
    f_p = f_p->child;
    if (f_p)
      f_p->status &= ~PRUNE;
  }
 
  while (more)
  {
    /* Get next folder name... */
 
    while (*name == '/') name++ ;         /* Skip extra /'s */
    n_p = name;
    while (*n_p && *n_p != '/')
      n_p++;
    if ((more = (*n_p=='/')) != NULL) *n_p = NULL ;
    else if (n_p==name)     /* / at end */
      break;
  
    for (; f_p; f_p = f_p->sibling)
      if (strcmp((char *)f_p->name, name)==0)
        break;
 
    if (f_p)      /* Found folder? */
    {
      if (more)
      {
        parent = f_p;
        f_p = f_p->child;
        if (f_p)
          f_p->status &= ~PRUNE;
      }
      else
        break;    /* Last folder in path */
    }
    else
    {        
      /* We have to make folder */
      make_folder = TRUE;
      if (((f_p=(Tree_Pane_Object *) LINT_CAST(fm_malloc((unsigned) (sizeof(Tree_Pane_Object)))))==NULL) ||
        ((f_p->name=(WCHAR *) fm_malloc((unsigned)strlen(name)+1))==NULL))
        return(0) ;
 
      if (parent && parent->mtime == 0 && parent->child)
      {
        /* Assign parent some bogus time so it thinks
         * we've seen this folder, (revisiting folder
         * will expand it, but preserve existing
         * children)
         */
 
         parent->mtime = 10;
      }
      STRCPY((char *)f_p->name, name);
      f_p->parent = parent;
      f_p->sibling = parent->child;
      f_p->child = NULL;
      f_p->status = 0;
      f_p->mtime = 0;
      parent->child = f_p;
 
      parent = f_p;
    }
    if (more)
    {
      *n_p = '/';
      name = n_p+1;
    }
  }
 
  /* We've arrived at the correct folder */
 
  if (fname)
    *(fname-1) = '/';       /* Restore name */
 
  if (f_p != (Fm.tree.selected ? Fm.tree.selected : Fm.tree.current))
  {
    /* File isn't in current directory... */
 
    fm_getpath(f_p, Fm.file[wno]->path) ;
    if (chdir((char *) Fm.file[wno]->path) == -1)
    {
      fm_msg(TRUE, sys_errlist[errno]);
      return(0);
    }
    Fm.tree.current = f_p;
 
    /* Did folder repaint discover new folders? */
 
    child = f_p->child;
    fm_display_folder((BYTE) FM_NEW_FOLDER, wno);
    if (child != f_p->child)
      make_folder = TRUE;
 
    if (Fm.tree.head != Fm.tree.root && !fm_descendant(f_p, Fm.tree.head))
    {
      /* Folder not in current subtree; back to real root
*/
 
      Fm.tree.head->sibling = Fm.tree.sibling;
      Fm.tree.head = Fm.tree.root;
      make_folder = TRUE;
    }
 
    if (make_folder || !Fm.treeview)
      fm_drawtree(TRUE);
    else
      fm_showopen();
  
    if (Fm.treeview)
    {
      fm_visiblefolder(Fm.tree.current);
      draw_selected_folder(Fm.tree.current, FT_DIR_OPEN);
      Lastselected = Fm.tree.selected = Fm.tree.last = Fm.tree.current;
      Lasttype = FT_DIR_OPEN ;
    }
    else
      Lastselected = Fm.tree.selected = Fm.tree.last = NULL;  }
 
  /* If we were passed a pattern, then try and edit it, otherwise
   * just match it.
   */
  if (fname) {
match:
    if (*fname == '.' && !Fm.see_dot)
      fm_msg(TRUE, Fm.msg[MEHIDDEN]);
    else
      fm_match_files(ALL_WINDOWS, fname, (pattern ? TRUE : FALSE));
  }
  return(1) ;
}



int
fm_treedeselect()    /* Deselect folder */
{
  BYTE ftype ;

  if ( Fm.tree.selected )
    {
      ftype = (Fm.tree.selected == Fm.tree.current) ? FT_DIR_OPEN : FT_DIR ;
      draw_folder(Fm.tree.selected, ftype) ;
    }
  else
    {
      ftype = (Lastselected == Fm.tree.current) ? FT_DIR_OPEN : FT_DIR ;
      draw_folder(Lastselected, ftype) ;
    }
  Lastselected = NULL;
  Lasttype = FT_DIR ;
  Fm.tree.selected = NULL;
}


int
fm_descendant(c_p, f_p)    /* Search folder tree for descendant of folder */
  Tree_Pane_Object *c_p;
  Tree_Pane_Object *f_p;
{
  if (c_p == f_p)
    return(TRUE);
  Child = c_p;
  Found_child = FALSE;
  descendant(f_p);
  return(Found_child);
}

static int
descendant(f_p)
  register Tree_Pane_Object *f_p;
{
  if (Found_child)
    return;

  for ( ; f_p; f_p = f_p->sibling)
    if (f_p == Child)
    {
      Found_child = TRUE;
      break;
    }
    else if (f_p->child)
      descendant(f_p->child);
}


static int
strwidth(str)        /* Return pixel width of string */
  register WCHAR *str;
{
  register int width = 0;

  width = XTextWidth(fontstruct, (char *)str, strlen((char *)str));
  return(width);
}


int
fm_cut_node(s_p)
  register Tree_Pane_Object *s_p;
{
  register Tree_Pane_Object *t_p;

  /* Cut node from tree... */

  if (s_p == s_p->parent->child)
    s_p->parent->child = s_p->sibling;
  else
  {
    /* Fix sibling pointers... */

    for (t_p = s_p->parent->child; t_p && t_p->sibling != s_p;
         t_p = t_p->sibling)
      continue ;
    if (t_p)
      t_p->sibling = s_p->sibling;
  }
}


void
tree_rop(x, y, color, image)
  int x, y;
  XPixel color;
  Drawable image;
{
  Fm.gcs.val.ts_x_origin = x;
  Fm.gcs.val.ts_y_origin = y;
  Fm.gcs.val.stipple = image;
  Fm.gcs.val.foreground = color ;
  Fm.gcs.mask = GCTileStipXOrigin | GCTileStipYOrigin | 
                GCStipple | GCForeground;

  XChangeGC(Fm.display, Fm.gcs.image, Fm.gcs.mask, &Fm.gcs.val);

  XFillRectangle(Fm.display, Txid, Fm.gcs.image, x, y, 
      TREE_GLYPH_WIDTH, TREE_GLYPH_HEIGHT);
}


void
tree_stencil(x, y, image)
  int x, y;
  Drawable image;
{
  Fm.gcs.val.ts_x_origin = x;
  Fm.gcs.val.ts_y_origin = y;
  Fm.gcs.val.stipple = image;
  Fm.gcs.mask = GCTileStipXOrigin | GCTileStipYOrigin | GCStipple;

  if (Fm.color) {
    /* reset to foreground color */
    Fm.gcs.val.foreground = Fm.xcolors[1];
    Fm.gcs.mask |= GCForeground;
  }

  XChangeGC(Fm.display, Fm.gcs.image, Fm.gcs.mask, &Fm.gcs.val);

  XFillRectangle(Fm.display, Txid, Fm.gcs.image, x, y, 
      TREE_GLYPH_WIDTH, TREE_GLYPH_HEIGHT);
}


void
tree_invert(x, y, image)
  int x, y;
  Drawable image;
{
  /* draw background in foreground color */
  tree_rop(x, y, Folder_fg, image);

  /* draw image with background color */
  tree_rop(x, y, Folder_bg, image);
}


int
fm_put_text_on_folder(itype, f_p, color) /* Place folder name on folder */
  int itype ;
  register Tree_Pane_Object *f_p;      /* Tree node */
  XPixel color ;
{
  int tlen ;     /* Total length to compare string against for this icon. */
  int l ;

  /* Don't bother if not visible */

  tlen = ((itype == FT_DIR_OPEN) ? sv_w : TREE_GLYPH_WIDTH) - 4 ;
  if (Fm.treeview &&
    (f_p->y >= Fm.tree.r.r_top + Fm.tree.r.r_height ||
     f_p->x >= Fm.tree.r.r_left + Fm.tree.r.r_width))
    return;

  /* Some portion must be visible... */

  if ((l = strwidth(f_p->name)) == 0) return ;

#ifdef OW_I18N
  ascent = -(font_extents->max_logical_extent.y);
#else
  ascent = fontstruct->max_bounds.ascent;
#endif

  XSetForeground(Fm.display, Fm.gcs.ttext, color) ;

  if (l < tlen)
    XDRAWSTRING(Fm.display, Txid, font_set, Fm.gcs.ttext,
                f_p->x + sv_x + 2,
                f_p->y + sv_y + ascent + 2,
                (char *)f_p->name, strlen((char *)f_p->name));
  else
    wrap_text_on_folder(f_p, tlen, f_p->x) ;

/* XXX ttext gc overloaded to draw lines and text -- need to decide if
   separate gc's are better */

/* set color back for line drawing between folders */
  XSetForeground(Fm.display, Fm.gcs.ttext, Window_fg) ;
}


static int
wrap_text_on_folder(f_p, w, x)  /* Wrap overflow text onto two lines in folder */
  register Tree_Pane_Object *f_p;
  int w, x;
{
  register unsigned char *s_p, *n_p;
  WCHAR first[16];
  WCHAR second[16];
  register short width;
  register Boolean shadow;

  /* Name too large to fit within folder: so wrap within two lines and 
   * truncate it if necessary.  (If displaying tree, don't bother with
   * second line if there's another folder stacked over it.)
   */

  shadow = Fm.treeview && f_p->sibling && f_p->sibling->stack>0;
  *second = NULL;
  s_p = first;
  n_p = (WCHAR *) f_p->name;
  width = 0;

  while (*n_p)
  {
#ifdef OW_I18N    
    width += XTextWidth(fontstruct, n_p, 1);
#else
    width += Fontwidth[*n_p-' '];
#endif
    if (width > w)
      if (shadow)
        break;
      else if (*second)
          break;
        else
        {
          *s_p = NULL;
          s_p = second;
#ifdef OW_I18N
	  width = XTextWidth(fontstruct, n_p, 1);
#else
          width = Fontwidth[*n_p-' '];
#endif
        }
    *s_p++ = *n_p++;
  }
  *s_p = NULL;

#ifdef OW_I18N
  ascent = -(font_extents->max_logical_extent.y);
  descent = font_extents->max_logical_extent.height - ascent;
#else
  ascent = fontstruct->max_bounds.ascent;
  descent = fontstruct->max_bounds.descent;
#endif

  XDRAWSTRING(Fm.display, Txid, font_set, Fm.gcs.ttext,
	      x + 2, f_p->y + sv_y + ascent + 2,
	      (char *)first, strlen((char *)first)) ;
  if (!shadow)
    XDRAWSTRING(Fm.display, Txid, font_set, Fm.gcs.ttext, x,
		f_p->y + sv_y + (2 * ascent) + descent + 4,
		(char *)second, strlen((char *)second)) ;
}



/*
 * Draw a folder at a tree object's x & y coordinates
 */
static void
draw_folder(t, type)
Tree_Pane_Object *t ;
BYTE type ;
{
  Xv_Window pw_view ;
  int old_xid ;

  if ( !t ) return ;	/* sanity check */
	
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

/* XXX kludge to erase previous folder's image -- need to do better */
  erase_folder(t, FT_DIR) ;
	
  old_xid = Txid ;
  CANVAS_EACH_PAINT_WINDOW(Fm.tree.canvas, pw_view) 
    Txid = (int)xv_get(pw_view, XV_XID) ; 
  
    /* draw background color */
    tree_rop( t->x, t->y, Folder_bg, (Drawable)Fm.treev.mask[type]);
  
    /* draw stencil with foreground color */
    tree_rop( t->x, t->y, Folder_fg, (Drawable)Fm.treev.icon[type]);
  
    fm_put_text_on_folder(type, t, Folder_fg);
  
  CANVAS_END_EACH   
  Txid = old_xid ;
}


/*
 * Draw a selected folder at a tree object's x & y coordinates
 */
void
draw_selected_folder(t, type)
Tree_Pane_Object *t ;
BYTE type ;
{
  Xv_Window pw_view ;
  int old_xid ;

  if ( !t ) return ;	/* sanity check */
 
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

/* XXX kludge to erase previous folder's image -- need to do better */
  erase_folder(t, FT_DIR) ;
	
  old_xid = Txid ;
  CANVAS_EACH_PAINT_WINDOW(Fm.tree.canvas, pw_view) 
    Txid = (int)xv_get(pw_view, XV_XID) ; 
  
    /* draw background color */
    tree_rop( t->x, t->y, Folder_fg, (Drawable)Fm.treev.mask[type]);
  
    /* draw stencil with foreground color */
    tree_rop( t->x, t->y, Folder_bg, (Drawable)Fm.treev.icon[type]);
  
    fm_put_text_on_folder(type, t, Folder_bg);

  CANVAS_END_EACH   
  Txid = old_xid ;
}


/*
 * Erase a folder at a tree object's x & y coordinates by drawing
 * it with the background color.
 */
void
erase_folder(t, type) 
Tree_Pane_Object *t ;
BYTE type ;
{
  Xv_Window pw_view ;
  int old_xid ;

  if ( !Fm.color ) return ;	/* no need to erase anything */

  old_xid = Txid ;
  CANVAS_EACH_PAINT_WINDOW(Fm.tree.canvas, pw_view) 
    Txid = (int)xv_get(pw_view, XV_XID) ; 

    /* clean up mask */
    tree_rop( t->x, t->y, Window_bg, (Drawable)Fm.treev.mask[type]);

/* XXX if we fix the mask image to fill out the stencil, then we can
 * get rid of this next call.
 */
    /* clean up stencil */
    tree_rop( t->x, t->y, Window_bg, (Drawable)Fm.treev.icon[type]);

  CANVAS_END_EACH   
  Txid = old_xid ;
}
