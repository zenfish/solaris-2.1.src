#ifndef lint
static char sccsid[] = "@(#)xview.c 2.72 92/09/17 Copyr 1987 Sun Micro";
#endif

/*  Copyright (c) 1987 - 1990, Sun Microsystems, Inc.  All Rights Reserved.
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
#include <unistd.h>
#include <string.h>
#include <sys/param.h>
#include <fcntl.h>
#include "color.h"
#include "calctool.h"
#include "ds_popup.h"
#include "extern.h"
#include <xview/xview.h>
#include <xview/canvas.h>
#include <xview/notice.h>
#include <xview/panel.h>
#include <xview/cms.h>
#include <xview/sel_svc.h>
#include <xview/sel_attrs.h>
#include <xview/svrimage.h>
#include <xview/xv_xrect.h>
#include <xview/font.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xresource.h>
#include <X11/keysym.h>

#define  WINDOW_CLASS_RES     "OpenWindows.WindowColor"
#define  WINDOW_RES           "openwindows.windowcolor"
#define  WORKSPACE_CLASS_RES  "OpenWindows.WorkspaceColor"
#define  WORKSPACE_RES        "openwindows.workspacecolor"

#define  DEFFONT              "fixed"

#define  NOTIFY_INTERPOSE_EVENT_FUNC  (void) notify_interpose_event_func
#define  SELN_QUERY                   (void) seln_query
#define  WINDOW_DONE                  (void) window_done
#define  XV_SET                       (void) xv_set

typedef struct Xobject {            /* XView/Xlib graphics object. */
  Canvas canvas[MAXFCP] ;
  Canvas_paint_window pw[MAXFCP] ;
  Event *cur_event ;
  Frame frame[MAXFCP] ;
  Icon calctool_icon ;
  Server_image corner_sv[MAXIMAGES] ;
  Server_image server_icon_image ;
  Server_image server_icon_mask_image ;
  Server_image svbut_pr[MAXIMAGES] ;
  Menu menus[MAXMENUS] ;
  Seln_client sel_client ;
  Seln_holder holder ;
  Seln_rank rank ;

  Frame Aframe ;                    /* Graphics items for ASC function. */
  Panel Apanel ;
  Panel_item Api_but, Api_text ;

  Frame CFframe ;              /* Graphics items for new constant/function. */
  Panel CFpanel ;
  Panel_item CFpi_cftext ;
  Panel_item CFpi_dtext ;
  Panel_item CFpi_vtext ;
  Panel_item CFpi_cbut ;
  Panel_item CFpi_fbut ;
  enum menu_type CFtype ;

  Frame Pframe ;                    /* Graphics items for property sheet. */
  Panel Ppanel ;
  Panel_item Pappearance ;
  Panel_item Pdisplay ;
  Panel_item Pstyle ;
  Panel_item Papply ;
  Panel_item Preset ;
  Panel_item Pdefaults ;

  Display *dpy ;                    /* Display ids of calctool frames. */
  Drawable xid[MAXFCP] ;            /* Xids for calctool canvases. */
  Drawable but_pr[MAXIMAGES] ;      /* Xids for button server images. */
  Drawable corner_pr[MAXIMAGES] ;   /* Xids for button corners. */
  Drawable grey_pr ;
  Drawable menu_pr[MAXIMAGES] ;     /* Xid for menu button glyphs. */
  Pixmap scratch1 ;                 /* First scratch area for images. */
  Pixmap scratch2 ;                 /* Second scratch area for images. */

  GC gc ;                           /* Main drawing graphics context. */
  GC ropgc ;                        /* Graphics context for rops. */
  GC stencilgc ;                    /* Graphics context for stencils. */
  GC svgc ;                         /* Main GC for 1 bit server images. */
  GC svropgc ;                      /* Rop GC for 1 bit server images. */
  XFontStruct *font[MAXFONTS] ;     /* Xlib handles to the fonts. */
  XGCValues gc_val ;                /* To setup graphics context values. */
  XrmDatabase desksetDB ;           /* Deskset resources database. */
  XrmDatabase rDB ;                 /* Combined resources database. */
  char *home ;                      /* Pointer to user's home directory. */
  int gc_flags ;                    /* To set up graphics context flags. */
  int screen ;                      /* Default graphics display screen. */
  unsigned long backgnd ;           /* Default background color. */
  unsigned long foregnd ;           /* Default foreground color. */
  unsigned long gc_mask ;           /* Mask for graphic context values. */
  unsigned long palette[CALC_COLORSIZE] ;  /* Xlib color palette. */

/* Data for holding information about the server's keyboard mapping. */

  int kcmin ;                       /* Minimum keycode. */
  int kcmax ;                       /* Maximum keycode. */
  int keysyms_per_key ;             /* Keysyms per keycode. */
  unsigned char *kparray ;          /* Array indicating if key is on keypad. */

  int cmap_loaded ;                 /* Has the colormap being loaded? */
  int firstpaint ;                  /* TRUE for first valid canvas repaint. */
  int menu_showing ;                /* Set if popup menu visible. */
  int menuval ;                     /* Index to button array at menu time. */
  int repaint ;                     /* Set in canvas_repaint when ready. */
} XObject ;

typedef struct Xobject *XVars ;

static int event_is_keypad P((Event *)) ;
static int get_next_event  P((Event *)) ;
static int xview_error_proc P((Xv_object, Attr_avlist)) ;

static Drawable make_server_image  P((unsigned short *)) ;
static KeySym keypad_keysym        P((Event *)) ;
static Seln_result reply_proc      P((Seln_attribute,
                                      Seln_replier_data *, int)) ;
static XRectangle compress_repaint P((Xv_Window, Xv_xrectlist *)) ;

static void add_but_corner     P((Drawable, enum but_state, enum scale_type,
                                  enum corner_type, int, int)) ;
static void canvas_repaint     P((Canvas, Xv_Window, Display *,
                                  Xv_Window, Xv_xrectlist *)) ;
static void canvas_resize      P((Canvas, int, int)) ;
static void create_aframe      P(()) ;
static void create_cfframe     P(()) ;
static void display_prop_sheet P(()) ;
static void done_proc          P((Frame)) ;
static void func_key_proc      P((char *, Seln_function_buffer *)) ;
static void get_proc           P((Seln_request *)) ;
static void load_colors        P(()) ;
static void menu_done_proc     P((Menu, Xv_opaque)) ;
static void menu_proc          P((Menu, Menu_item)) ;
static void new_cf_value       P((Menu, Menu_item)) ;
static void prop_apply         P((Panel_item, Event *)) ;
static void set_color          P((char *, int, int)) ;
static void write_cf_value     P((Panel_item, Event *)) ;

static Notify_value canvas_proc   P((Xv_Window, Event *,
                                     Notify_arg, Notify_event_type)) ;
static Notify_value prop_defaults P((Panel_item, Event *)) ;
static Notify_value prop_reset    P((Panel_item, Event *)) ;
static Notify_value show_ascii    P((Panel_item, Event *)) ;

static XVars X ;

static unsigned short icon_image[] = {
#include "calctool.icon"
} ;

static unsigned short icon_mask_image[] = {
#include "calctool.mask.icon"
} ;

static unsigned short grey_image[] = {
#include "grey.icon"
} ;

static unsigned short menu_normal_image[] = {
#include "menu.normal.icon"
} ;

static unsigned short menu_invert_image[] = {
#include "menu.invert.icon"
} ;

static unsigned short menu_stencil_image[] = {
#include "menu.stencil.icon"
} ;


void
add_3D_corner(fcptype, scale, corner, x, y, width, height, color)
enum fcp_type fcptype ;
enum scale_type scale ;
enum corner_type corner ;
int x, y, width, height, color ;
{
  int s ;
  int dx, dy ;    /* Position of corner piece in the calctool window. */
  int sx, sy ;    /* Position of appropriate corner in corner image. */

/*  Depending upon the current scale and the corner in question, work
 *  out the position of where it's got to go, and where to find it in
 *  the corner server image.
 */

  s = cornerR[(int) scale] ;
  if (corner == TL_CORNER || corner == BL_CORNER) dx = x ;
  else                                            dx = x + width - s ;

  if (corner == TL_CORNER || corner == TR_CORNER) dy = y ;
  else                                            dy = y + height - s ;

  sx = cornerX[(int) scale] ;
  if (corner == TR_CORNER || corner == BR_CORNER) sx += s ;

  sy = cornerY[(int) scale] ;
  if (corner == BL_CORNER || corner == BR_CORNER) sy += s ;

  XCopyArea(X->dpy, X->corner_pr[(int) B_NORMAL], X->scratch1, X->svgc,
            sx, sy, s, s, 0, 0) ;

  X->gc_val.foreground = X->palette[color] ;
  X->gc_val.clip_x_origin = dx ;
  X->gc_val.clip_y_origin = dy ;
  X->gc_val.clip_mask = X->scratch1 ;
  X->gc_val.stipple = X->scratch1 ;
  X->gc_val.ts_x_origin = dx ;
  X->gc_val.ts_y_origin = dy ;
  X->gc_mask = GCForeground | GCClipMask | GCClipXOrigin | GCClipYOrigin |
               GCStipple | GCTileStipXOrigin | GCTileStipYOrigin ;
  XChangeGC(X->dpy, X->stencilgc, X->gc_mask, &X->gc_val) ;
  XFillRectangle(X->dpy, X->xid[(int) fcptype], X->stencilgc,
                 dx, dy, s, s) ;
}


static void
add_but_corner(xid, bstate, scale, corner, width, height)
Drawable xid ;
enum but_state bstate ;
enum scale_type scale ;
enum corner_type corner ;
int width, height ;
{
  int s ;
  int dx, dy ;    /* Position of corner piece in server image. */
  int sx, sy ;    /* Position of appropriate corner in corner image. */

/*  Depending upon the current scale and the corner in question, work
 *  out the position of where it's got to go, and where to find it in
 *  the corner server image.
 */
 
  s = cornerR[(int) scale] ;
  if (corner == TL_CORNER || corner == BL_CORNER) dx = 0 ;
  else                                            dx = width - s ;
 
  if (corner == TL_CORNER || corner == TR_CORNER) dy = 0 ;
  else                                            dy = height - s ;
 
  sx = cornerX[(int) scale] ;
  if (corner == TR_CORNER || corner == BR_CORNER) sx += s ;
 
  sy = cornerY[(int) scale] ;
  if (corner == BL_CORNER || corner == BR_CORNER) sy += s ;
 
  XCopyArea(X->dpy, X->corner_pr[(int) bstate], xid, X->svgc,
            sx, sy, s, s, dx, dy) ;
}


void
beep()
{
  XBell(X->dpy, 0) ;
}


static Notify_value
canvas_proc(window, event, arg, type)
Xv_Window window ;
Event *event ;
Notify_arg arg ;
Notify_event_type type ;
{
  int id ;
  Notify_value rc ;

  rc = notify_next_event_func(window, (Notify_event) event, arg, type) ;
  if (!v->started) return(rc) ;
  X->cur_event  = event ;
  id = event_id(event) ;
  if (id != KBD_USE && id != KBD_DONE)
    {
           if (window == X->pw[(int) FCP_KEY])  v->curwin = FCP_KEY ;
      else if (window == X->pw[(int) FCP_REG])  v->curwin = FCP_REG ;
      else if (window == X->pw[(int) FCP_MODE]) v->curwin = FCP_MODE ;
    }
  process_event(v->event_type = get_next_event(event)) ;
  return(rc) ;
}


/*ARGSUSED*/
static void
canvas_repaint(canvas, window, display, xid, xrects)
Canvas canvas ;             /* Canvas handle */
Xv_Window window ;              /* Pixwin/Paint window */
Display *display ;          /* Server connection */
Xv_Window xid ;             /* X11 window handle */
Xv_xrectlist *xrects ;      /* Damage rectlist */
{
  Window w ;
  XRectangle xr ;
  XSizeHints hints ;
  int x, y, width, height ;
  long supplied ;

  if (!v->started) return ;
  X->repaint = TRUE ;        /* Ready to handle resize events now. */

/*  The window manager does not read the NormalHints property until the
 *  frame comes out of it's withdrawn state. So we set minimal size hints
 *  here, the very first time through.
 */

  if (X->firstpaint == TRUE)
    {
      X->firstpaint    = FALSE ;
      w = (Window) xv_get(X->frame[(int) FCP_KEY], XV_XID) ;
      XGetWMNormalHints(X->dpy, w, &hints, &supplied) ;
      hints.flags      = PMinSize ;
      hints.min_width  = v->minwidth ;
      hints.min_height = v->minheight ;
      XSetWMNormalHints(X->dpy, w, &hints) ;
    }

       if (window == X->pw[(int) FCP_KEY])  v->curwin = FCP_KEY ;
  else if (window == X->pw[(int) FCP_REG])  v->curwin = FCP_REG ;
  else if (window == X->pw[(int) FCP_MODE]) v->curwin = FCP_MODE ;

  if (v->curwin == FCP_REG) make_registers() ;
  else
    {
      if (xrects)
        {
          xr     = compress_repaint(xid, xrects) ;
          x      = xr.x ;
          y      = xr.y ;
          width  = xr.width ;
          height = xr.height ;
        }
      else get_frame_size(FCP_KEY, &x, &y, &width, &height) ;

      switch (v->curwin)
        {
          case FCP_KEY  : make_canvas(x, y, width, height, 0) ;
                          break ;
          case FCP_MODE : make_modewin(x, y, width, height) ;
        }
    }
}


/*ARGSUSED*/
static void
canvas_resize(canvas, width, height)
Canvas canvas ;
int width, height ;
{
  int x, y ;

  if (!(v->started && X->repaint)) return ;
  if (canvas == X->canvas[(int) FCP_KEY])
    {
      if (width != v->twidth || height != v->theight)
        {
          if (width < v->minwidth || height < v->minheight)
            {
              v->scale = S_SMALL ;
              get_frame_size(FCP_KEY, &x, &y, &width, &height) ;
              if (width  < v->minwidth)  width  = v->minwidth ;
              if (height < v->minheight) height = v->minheight ;
              set_frame_size(FCP_KEY, x, y, width, height) ;
            } 

          v->theight = height ;
          v->twidth  = width ;
          do_canvas_resize() ;
          v->theight = (int) xv_get(X->canvas[(int) FCP_KEY], XV_HEIGHT) ;
          v->twidth  = (int) xv_get(X->canvas[(int) FCP_KEY], XV_WIDTH) ;
        }
    }
}


/*  Checks for font, width, height, scale, header, geometry, icon image
 *  icon label, reverse video, foreground color and background color.
 */

void
check_args()
{
  char *tempstr ;
  int reverse = 0 ;

  if (defaults_exists("font.name", "Font.Name"))
    {
      tempstr = (char *) defaults_get_string("font.name",
                                             "Font.Name", DEFFONT) ;
      read_str(&v->fontnames[(int) NFONT], tempstr) ;
      read_str(&v->fontnames[(int) SFONT], tempstr) ;
      read_str(&v->fontnames[(int) MFONT], tempstr) ;
      read_str(&v->fontnames[(int) BFONT], tempstr) ;
    }
  if (defaults_exists("window.width", "Window.Width"))
    {
      v->iwidth = defaults_get_integer("window.width", "Window.Width", 1) ;
      if (v->iwidth < 0) v->iwidth = -1 ;
    }
  if (defaults_exists("window.height", "Window.Height"))
    {
      v->iheight = defaults_get_integer("window.height", "Window.Height", 1) ;
      if (v->iheight < 0) v->iheight = -1 ;
    }

  if (defaults_exists("window.scale", "Window.Scale"))
    {
      tempstr = (char *) defaults_get_string("window.scale",
                                             "Window.Scale", "medium") ;
      get_font_scale(tempstr) ;
      v->isscale = TRUE ;
    }
  if (defaults_exists("window.header", "Window.Header"))
    {
      tempstr = (char *) defaults_get_string("window.header",
                                             "Window.Header", "Calculator") ;
      if (tempstr == NULL || *tempstr == '\0') tempstr = " " ;
      read_str(&v->titleline, tempstr) ;
    }
  if (defaults_exists("window.geometry", "Window.Geometry"))
    {
      tempstr = (char *) defaults_get_string("window.geometry",
                                             "Window.Geometry", "") ;
      get_geometry_size(tempstr, &v->iwidth, &v->iheight) ;
    }
  if (defaults_exists("icon.pixmap", "Icon.Pixmap"))
    {
      tempstr = (char *) defaults_get_string("icon.pixmap",
                                             "Icon.Pixmap", "") ;
      if (tempstr != NULL && *tempstr != '\0' && access(tempstr, R_OK) == 0)
        v->hasicon = TRUE ;
      else
        {
          FPRINTF(stderr, mess[(int) MESS_ICON], v->progname, tempstr) ;
          xv_usage(vstrs[(int) V_CALCTOOL]) ;
          exit(1) ;
        }
    }
  if (defaults_exists("icon.footer", "Icon.Footer"))
    {
      tempstr = (char *) defaults_get_string("icon.footer", "Icon.Footer",
                                             lstrs[(int) L_LCALC]) ;
      if (tempstr == NULL || *tempstr == '\0') tempstr = " " ;
      read_str(&v->iconlabel, tempstr) ;
    }
  if (defaults_exists("window.reverseVideo", "Window.ReverseVideo"))
    {
      reverse = defaults_get_boolean("window.reverseVideo",
                                     "Window.ReverseVideo", 0) ;
    }
  if (defaults_exists("window.color.foreground", "Window.Color.Foreground"))
    {
      tempstr = (char *) defaults_get_string("window.color.foreground",
                                             "Window.Color.Foreground", "") ;
      set_color(tempstr, TRUE, reverse) ;
    }
  if (defaults_exists("window.color.background", "Window.Color.Background"))
    {
      tempstr = (char *) defaults_get_string("window.color.background",
                                             "Window.Color.Background", "") ;
      set_color(tempstr, FALSE, reverse) ;
    }
}


void
color_area(fcptype, x, y, width, height, color)
enum fcp_type fcptype ;
int x, y, width, height, color ;
{
  if (X->menu_showing && !v->iscolor) return ;
  if (v->iscolor) X->gc_val.foreground = X->palette[color] ;
  else
    { 
      if (color == C_WHITE) X->gc_val.foreground = X->backgnd ;
      else                  X->gc_val.foreground = X->foregnd ;
    }
  X->gc_val.function = GXcopy ;
  X->gc_mask = GCForeground | GCFunction ;
  XChangeGC(X->dpy, X->gc, X->gc_mask, &X->gc_val) ;
  XFillRectangle(X->dpy, X->xid[(int) fcptype], X->gc,
                 x, y, (unsigned int) width, (unsigned int) height) ;
}


static XRectangle
compress_repaint(xid, xrects)
Xv_Window xid ;
Xv_xrectlist *xrects ;
{
  XEvent ev ;
  XRectangle *xr = xrects->rect_array ;
  XRectangle clip ;

  int i ;
  int minx = xr->x ;
  int miny = xr->y ;
  int maxx = minx + xr->width ;
  int maxy = miny + xr->height ;

/* Look through this expose event building the bbox */

  for (i = 1, xr++; i < xrects->count; i++, xr++)
    {
      if (xr->x < minx)                      minx = xr->x ;
      if (xr->y < miny)                      miny = xr->y ;
      if ((int) (xr->x + xr->width) > maxx)  maxx = xr->x + xr->width ;
      if ((int) (xr->y + xr->height) > maxy) maxy = xr->y + xr->height ;
    }
 
  XSync(X->dpy, 0) ;
 
/* Look through pending expose events building the bbox */
 
  while (XPending(X->dpy) && (XPeekEvent(X->dpy, &ev),
         (ev.type == Expose && ev.xany.window == xid)))
    {
      XNextEvent(X->dpy, &ev) ;
      if (ev.xexpose.x < minx) minx = ev.xexpose.x ;
      if (ev.xexpose.y < miny) miny = ev.xexpose.y ;
      if ((int) (ev.xexpose.x + ev.xexpose.width) > maxx)
        maxx = ev.xexpose.x + ev.xexpose.width ;
      if ((int) (ev.xexpose.y + ev.xexpose.height) > maxy)
        maxy = ev.xexpose.y + ev.xexpose.height ;
    }

/* Confine drawing to the extent of the damage */

  clip.x      = minx ;
  clip.y      = miny ;
  clip.width  = maxx - minx ;
  clip.height = maxy - miny ;
  return(clip) ;
}


static void
create_aframe()  /* Create auxiliary frame for ASC key. */
{
  X->Aframe = xv_create(X->frame[(int) FCP_KEY],  FRAME_CMD,
                        FRAME_LABEL,              lstrs[(int) L_AFRAME],
                        FRAME_SHOW_RESIZE_CORNER, FALSE,
                        FRAME_CMD_PUSHPIN_IN,     FALSE,
                        FRAME_SHOW_FOOTER, FALSE,
#ifdef OW_I18N
				WIN_USE_IM, FALSE,
#endif
                        XV_HELP_DATA,      hstrs[(int) H_AFRAME],
                        XV_SHOW,           FALSE,
                        XV_X,              v->twidth / 2,
                        XV_Y,              v->theight + v->ndisplay + 15,
                        XV_WIDTH,          150,
                        XV_HEIGHT,         75,
                        0) ;
  X->Apanel = xv_create(X->Aframe, PANEL,
                        XV_X,   0,
                        XV_Y,   0,
                        XV_HELP_DATA, hstrs[(int) H_APANEL],
                        0) ;
  X->Api_text = xv_create(X->Apanel,                  PANEL_TEXT,
                          PANEL_LABEL_STRING,         lstrs[(int) L_APITEXT],
                          PANEL_NOTIFY_STRING,        "\n\r",
                          PANEL_NOTIFY_PROC,          show_ascii,
                          PANEL_LABEL_BOLD,           TRUE,
                          PANEL_VALUE_DISPLAY_LENGTH, 1,
                          PANEL_VALUE_STORED_LENGTH,  1,
                          XV_HELP_DATA,               hstrs[(int) H_ATEXT],
                          0) ;
  X->Api_but = xv_create(X->Apanel,          PANEL_BUTTON,
                         PANEL_LABEL_STRING, lstrs[(int) L_APIBUT],
                         PANEL_NOTIFY_PROC,  show_ascii,
                         XV_HELP_DATA,       hstrs[(int) H_ABUT],
                         0) ;
  window_fit(X->Apanel) ;
  ds_center_items(X->Apanel, 1, X->Api_but, NULL);
  window_fit(X->Aframe) ;
}


static void
create_cfframe()    /* Create auxiliary frame for CON/FUN key. */
{
  X->CFframe = xv_create(X->frame[(int) FCP_KEY], FRAME_CMD,
                         FRAME_CMD_PUSHPIN_IN,    FALSE,
#ifdef OW_I18N
					WIN_USE_IM, TRUE,
#endif
                         XV_HELP_DATA,            hstrs[(int) H_CFFRAME],
                         XV_SHOW,   FALSE,
                         XV_X,      0,
                         XV_Y,      v->theight + v->ndisplay + 25,
                         XV_WIDTH,  250,
                         XV_HEIGHT, 130,
                         0) ;
  X->CFpanel = xv_create(X->CFframe, PANEL,
                         XV_HELP_DATA, hstrs[(int) H_CFPANEL],
                         XV_X,    0,
                         XV_Y,    0,
                         0) ;
  X->CFpi_cftext = xv_create(X->CFpanel,                 PANEL_TEXT,
                             PANEL_LABEL_STRING,         lstrs[(int) L_CONNO],
                             PANEL_LABEL_BOLD,           TRUE,
                             PANEL_VALUE_DISPLAY_LENGTH, 2,
                             PANEL_VALUE_STORED_LENGTH,  2,
                             XV_HELP_DATA,               hstrs[(int) H_CFNO],
                             0) ;
  X->CFpi_dtext = xv_create(X->CFpanel,                 PANEL_TEXT,
                            PANEL_LABEL_STRING,         lstrs[(int) L_CFDESC],
                            PANEL_LABEL_BOLD,           TRUE,
                            PANEL_VALUE_DISPLAY_LENGTH, 22,
                            PANEL_VALUE_STORED_LENGTH,  256,
                            XV_X,                       xv_col(X->CFpanel, 0),
                            XV_Y,                       xv_row(X->CFpanel, 1),
                            XV_HELP_DATA,               hstrs[(int) H_CFDESC],
                            0) ;
  X->CFpi_vtext = xv_create(X->CFpanel,                 PANEL_TEXT,
                            PANEL_LABEL_STRING,         lstrs[(int) L_CFVAL],
                            PANEL_LABEL_BOLD,           TRUE,
                            PANEL_VALUE_DISPLAY_LENGTH, 22,
                            PANEL_VALUE_STORED_LENGTH,  256,
                            XV_X,                       xv_col(X->CFpanel, 0),
                            XV_Y,                       xv_row(X->CFpanel, 2),
                            XV_HELP_DATA,               hstrs[(int) H_CFVAL],
                            0) ;
  X->CFpi_cbut = xv_create(X->CFpanel,         PANEL_BUTTON,
                           PANEL_LABEL_STRING, lstrs[(int) L_ENTCON],
                           PANEL_NOTIFY_PROC,  write_cf_value,
                           XV_HELP_DATA,       hstrs[(int) H_CFCBUT],
                           0) ;
  X->CFpi_fbut = xv_create(X->CFpanel,         PANEL_BUTTON,
                           PANEL_LABEL_STRING, lstrs[(int) L_ENTFUN],
                           PANEL_NOTIFY_PROC,  write_cf_value,
                           XV_HELP_DATA,       hstrs[(int) H_CFFBUT],
                           0) ;
  window_fit(X->CFpanel) ;
  ds_center_items(X->CFpanel, 3, X->CFpi_cbut, NULL) ;
  ds_center_items(X->CFpanel, 3, X->CFpi_fbut, NULL) ;
  window_fit(X->CFframe) ;
}


void
create_menu(mtype)          /* Create popup menu for right button press. */
enum menu_type mtype ;
{
  char *mstr ;
  int i, invalid ;

  if ((mtype != M_CON && mtype != M_FUN) &&
      X->menus[(int) mtype] != NULL) return ;       /* Already created? */

  X->menus[(int) mtype] = xv_create(XV_NULL,          MENU_COMMAND_MENU,
                                    MENU_TITLE_ITEM,  cmenus[(int) mtype].title,
                                    MENU_NOTIFY_PROC, menu_proc,
                                    MENU_DONE_PROC,   menu_done_proc,
                                    XV_HELP_DATA,     hstrs[(int) mtype],
                                    0) ;
  if (mtype == M_CON)
    XV_SET(X->menus[(int) mtype],
           MENU_ACTION_ITEM, vstrs[(int) V_CONWNAME], new_cf_value,
	   0) ;
  else if (mtype == M_FUN)
    XV_SET(X->menus[(int) mtype],
           MENU_ACTION_ITEM, vstrs[(int) V_FUNWNAME], new_cf_value,
	   0) ;

  for (i = 0; i < cmenus[(int) mtype].total; i++)
    {
      invalid = 0 ;
      switch (mtype)
        {
          case M_CON  : if (strlen(v->con_names[i]))        /* Constants. */
                          mstr = v->con_names[i] ;
                        else invalid = 1 ;
                        break ;
          case M_FUN  : if (strlen(v->fun_names[i]))        /* Functions. */
                          mstr = v->fun_names[i] ;
                        else invalid = 1 ;
                        break ;
          default     : mstr = menu_entries[cmenus[(int) mtype].index + i].str ;
        }
      if (!invalid)
        XV_SET(X->menus[(int) mtype], MENU_STRING_ITEM, mstr,
               menu_entries[cmenus[(int) mtype].index + i].val, 0) ;
    }
  XV_SET(X->menus[(int) mtype], MENU_DEFAULT, cmenus[(int) mtype].defval, 0) ;
}


static void
display_prop_sheet()
{
  init_options() ;
  if (xv_get(X->Pframe, XV_SHOW) == FALSE)
    {
      ds_position_popup(X->frame[(int) FCP_KEY], X->Pframe, DS_POPUP_LOR) ;
      XV_SET(X->Pframe, XV_SHOW, TRUE, 0) ;
    }
}


int
do_menu(fcptype, n, menutype)     /* Popup appropriate menu and get value. */
enum fcp_type fcptype ;
int n ;
enum menu_type menutype ;
{
  X->menu_showing = 1 ;
  X->menuval = n ;
  create_menu(menutype) ;
  menu_show(X->menus[(int) menutype],
            X->pw[(int) fcptype], X->cur_event, 0) ;
  return(0) ;
}


static void
done_proc(f)
Frame f ;
{
       if (f == X->frame[(int) FCP_REG]) v->rstate = 0 ;
  else if (f == X->frame[(int) FCP_MODE])
    {
      v->modetype = BASIC ;
      set_item(MODEITEM, mode_str[(int) v->modetype]) ;
    }
  XV_SET(f, XV_SHOW, FALSE, 0) ;
}


void
draw_image(fcptype, x, y, color, state)
enum fcp_type fcptype ;
int color, x, y ;
enum but_state state ;
{
  if (X->menu_showing && !v->iscolor) return ;
  X->gc_mask = GCForeground | GCStipple |
               GCTileStipXOrigin | GCTileStipYOrigin | GCFillStyle ;
  if (v->iscolor) X->gc_val.foreground = X->palette[color] ;
  else            X->gc_val.foreground = X->foregnd ;
  X->gc_val.stipple = X->but_pr[(int) state] ;
  X->gc_val.ts_x_origin = x ;
  X->gc_val.ts_y_origin = y ;
  X->gc_val.fill_style = FillStippled ;
  XChangeGC(X->dpy, X->ropgc, X->gc_mask, &X->gc_val) ;
  XFillRectangle(X->dpy, X->xid[(int) fcptype], X->ropgc,
                 x, y, v->bwidth, v->bheight) ;
}


void
draw_line(fcptype, x1, y1, x2, y2, color)
enum fcp_type fcptype ;
int x1, y1, x2, y2, color ;
{
  if (X->menu_showing && !v->iscolor) return ;
  if (v->iscolor) X->gc_val.foreground = X->palette[color] ;
  else
    { 
      if (color == C_WHITE) X->gc_val.foreground = X->backgnd ;
      else                  X->gc_val.foreground = X->foregnd ;
    }
  X->gc_val.function = GXcopy ;
  XChangeGC(X->dpy, X->gc, GCForeground | GCFunction, &X->gc_val) ;
  XDrawLine(X->dpy, X->xid[(int) fcptype], X->gc, x1, y1, x2, y2) ;
}


void
draw_menu_image(fcptype, x, y, state)
enum fcp_type fcptype ;
int x, y ;
enum but_state state ;
{
  int m ;      /* Dimension of the menu glyph at this scale. */

  if (X->menu_showing && !v->iscolor) return ;

  m = msizes[(int) v->scale] ;
  XCopyArea(X->dpy, X->menu_pr[(int) state], X->scratch1, X->svgc,
            cornerX[(int) v->scale], cornerY[(int) v->scale], m, m, 0, 0) ;

  X->gc_mask = GCForeground | GCStipple |
               GCTileStipXOrigin | GCTileStipYOrigin | GCFillStyle ;
  X->gc_val.foreground = X->foregnd ;
  X->gc_val.stipple = X->scratch1 ;
  X->gc_val.ts_x_origin = x ;
  X->gc_val.ts_y_origin = y ;
  X->gc_val.fill_style = FillStippled ;
  XChangeGC(X->dpy, X->ropgc, X->gc_mask, &X->gc_val) ;
  XFillRectangle(X->dpy, X->xid[(int) fcptype], X->ropgc, x, y, m, m) ;
}


void
draw_menu_stencil(fcptype, x, y, color, state)
enum fcp_type fcptype ;
int color, x, y ;
enum but_state state ;
{
  int sx, sy ;     /* Position of glyph with menu server image. */
  int m ;          /* Dimension of the menu glyph at this scale. */

  if (X->menu_showing && !v->iscolor) return ;

  m = msizes[(int) v->scale] ;
  sx = cornerX[(int) v->scale] ;
  sy = cornerY[(int) v->scale] ;
  XCopyArea(X->dpy, X->menu_pr[(int) state], X->scratch1, X->svgc,
            sx, sy, m, m, 0, 0) ;
  XCopyArea(X->dpy, X->menu_pr[(int) B_STENCIL], X->scratch2, X->svgc,
            sx, sy, m, m, 0, 0) ;

  if (v->iscolor) X->gc_val.foreground = X->palette[color] ;
  else
    {
      if (color == C_BLACK) X->gc_val.foreground = X->foregnd ;
      else                  X->gc_val.foreground = X->backgnd ;
    }
  X->gc_val.clip_x_origin = x ;
  X->gc_val.clip_y_origin = y ;
  X->gc_val.clip_mask = X->scratch1 ;
  X->gc_val.stipple = X->scratch2 ;
  X->gc_val.ts_x_origin = x ;
  X->gc_val.ts_y_origin = y ;
  X->gc_mask = GCForeground | GCClipMask | GCClipXOrigin | GCClipYOrigin |
               GCStipple | GCTileStipXOrigin | GCTileStipYOrigin ;
  XChangeGC(X->dpy, X->stencilgc, X->gc_mask, &X->gc_val) ;
  XFillRectangle(X->dpy, X->xid[(int) fcptype], X->stencilgc, x, y, m, m) ;
}


void
draw_stencil(fcptype, x, y, color, state)
enum fcp_type fcptype ;
int color, x, y ;
enum but_state state ;
{
  if (X->menu_showing && !v->iscolor) return ;
  if (v->iscolor) X->gc_val.foreground = X->palette[color] ;
  else            X->gc_val.foreground = X->foregnd ;
  X->gc_val.clip_x_origin = x ;
  X->gc_val.clip_y_origin = y ;
  X->gc_val.clip_mask = X->but_pr[(int) B_STENCIL] ;
  X->gc_val.stipple = X->but_pr[(int) state] ;
  X->gc_val.ts_x_origin = x ;
  X->gc_val.ts_y_origin = y ;
  X->gc_mask = GCForeground | GCClipMask | GCClipXOrigin | GCClipYOrigin |
               GCStipple | GCTileStipXOrigin | GCTileStipYOrigin ;
  XChangeGC(X->dpy, X->stencilgc, X->gc_mask, &X->gc_val) ;
  XFillRectangle(X->dpy, X->xid[(int) fcptype], X->stencilgc,
                 x, y, v->bwidth, v->bheight) ;
}


void
draw_text(x, y, fcptype, fonttype, color, str)
enum font_type fonttype ;
enum fcp_type fcptype ;
int x, y, color ;
char *str ;
{
#ifdef OW_I18N
  XFontSet fontset ;
  Xv_Font pf ;
#endif
  if (X->menu_showing && !v->iscolor) return ;
  if (v->iscolor) X->gc_val.foreground = X->palette[color] ;
  else
    { 
      if (color == C_WHITE) X->gc_val.foreground = X->backgnd ;
      else                  X->gc_val.foreground = X->foregnd ;
    }
  X->gc_val.font = X->font[(int) fonttype]->fid ;
  X->gc_val.function = GXcopy ;
  XChangeGC(X->dpy, X->gc, GCFont | GCForeground | GCFunction, &X->gc_val) ;
#ifdef OW_I18N
  pf = (Xv_Font) xv_find(X->frame[(int) fcptype], FONT,
		FONT_FAMILY, FONT_FAMILY_SANS_SERIF,
		FONT_SCALE, WIN_SCALE_SMALL,
		0);
  fontset = (XFontSet) xv_get(pf, FONT_SET_ID) ;
  XmbDrawString(X->dpy, X->xid[(int) fcptype], fontset, X->gc,
		x, y + v->fascent[(int) fonttype], str, strlen(str)) ;	
#else
  XDrawString(X->dpy, X->xid[(int) fcptype], X->gc,
              x, y + v->fascent[(int) fonttype], str, strlen(str)) ;
#endif
}


/*  Tell whether an event is a keyboard event from a keypad key. This function
 *  looks at the raw X event and uses information from Xlib to make this
 *  determination. This function is sometimes necessary because there are
 *  often several keysyms on a keypad key, and XView doesn't always give the
 *  "right" one.
 */

static int
event_is_keypad(event)
Event *event ;
{
  XEvent *xk = event_xevent(event) ;

  if (xk->type != KeyPress && xk->type != KeyRelease) return(0) ;
  return(X->kparray[xk->xkey.keycode - X->kcmin] > 0) ;
}


/*ARGSUSED*/
static void
func_key_proc(client_data, args)
char *client_data ;
Seln_function_buffer *args ;
{
  get_display() ;
}


void
get_but_corners(bstate, data)    /* Load calctool button corners. */
enum but_state bstate ;
unsigned short data[] ;
{
  if (X->corner_sv[(int) bstate] != NULL)
    xv_destroy_safe(X->corner_sv[(int) bstate]) ;
  X->corner_sv[(int) bstate] = xv_create(XV_NULL,           SERVER_IMAGE,
                                         XV_WIDTH,          64,
                                         XV_HEIGHT,         64,
                                         SERVER_IMAGE_BITS, data,
                                         0) ;
  X->corner_pr[(int) bstate] = (Drawable) xv_get(X->corner_sv[(int) bstate],
                                                 XV_XID) ;
}


void
get_display()     /* The GET function key has been pressed. */
{
  char selstr[MAXLINE] ;  /* Display value or selected portion thereof. */

  int i, len ;
  int sellen = 0 ;        /* Length of display value (or selected portion). */

  if (seln_acquire(X->sel_client, SELN_SHELF) == SELN_SHELF)
    {
      if (v->shelf != NULL) free(v->shelf) ;
      if (v->histart != -1)                        /* Portion selected? */
        {
          len = strlen(v->display) ;
          for (i = 0; i < len; i++)
            if (v->disp_state[i] == TRUE)
              selstr[sellen++] = v->display[i] ;
          selstr[sellen] = '\0' ;
        }
      else
        {
          sellen = strlen(v->display) ;
          STRCPY(selstr, v->display) ;
        }
      v->shelf = malloc((unsigned int) sellen) ;
      STRCPY(v->shelf, selstr) ;     /* Safely keep copy of display. */
    }
}


get_font(size, ftype)
int size ;
enum font_type ftype ;
{
  char fname[MAXLINE] ;     /* Used to construct the required font name. */
  int f, i ;
 
  f = (int) ftype ;
  SPRINTF(fname,
          "-b&h-lucidatypewriter-medium-r-*-*-*-%1d0-*-*-*-*-iso8859-1",
          size) ;
  if (X->font[f] != NULL) XUnloadFont(X->dpy, X->font[f]->fid) ;
  if (v->fontnames[f] == NULL ||
      !(X->font[f] = XLoadQueryFont(X->dpy, v->fontnames[f])))
    if (!(X->font[f] = XLoadQueryFont(X->dpy, fname)))
      if (!(X->font[f] = XLoadQueryFont(X->dpy, DEFFONT)))
        {
          FPRINTF(stderr, mess[(int) MESS_FONT], v->progname) ;
          exit(1) ;
        }
  v->fascent[f] = X->font[f]->max_bounds.ascent ;
  v->fheight[f] = X->font[f]->max_bounds.ascent +
                  X->font[f]->max_bounds.descent ;
  v->fwidth[f]  = X->font[f]->max_bounds.rbearing -
                  X->font[f]->min_bounds.lbearing ;

  if (ftype == BFONT)
    for (i = 0; i < 128; i++)
      if (X->font[f]->per_char == NULL) v->bchw[i] = v->fwidth[f] ;
      else v->bchw[i] = X->font[f]->per_char[i].width ;

  if (ftype == NFONT)
    for (i = 0; i < 128; i++)
      if (X->font[f]->per_char == NULL) v->nchw[i] = v->fwidth[f] ;
      else v->nchw[i] = X->font[f]->per_char[i].width ;
}


void
get_frame_size(fcptype, x, y, w, h)
enum fcp_type fcptype ;
int *x, *y, *w, *h ;
{
  Rect *r ;

  r = (Rect *) xv_get(X->frame[(int) fcptype], FRAME_OPEN_RECT) ;
  *x = r->r_left ;
  *y = r->r_top ;
  *w = r->r_width ;
  *h = r->r_height ;
}


void
get_geometry_size(str, width, height)
char *str ;
int *width, *height ;
{
  int reply, x, y ;
  unsigned int w, h ;

  *width = *height = -1 ;
  reply = XParseGeometry(str, &x, &y, &w, &h) ;
  if (reply & WidthValue)  *width  = w ;
  if (reply & HeightValue) *height = h ;
}


int
get_menu_def(n)    /* Returns value of default menu item. */
int n ;
{
  enum menu_type menutype ;
  Menu_item item ;

  menutype = button_mtype(n) ;
  create_menu(menutype) ;
  item = (Menu_item) xv_get(X->menus[(int) menutype], MENU_DEFAULT_ITEM) ;
  if (!item) return(-1) ;
  else return((int) xv_get(item, MENU_VALUE)) ;
}


int
get_menu_pos(menutype)   /* Returns position of default menu item. */
enum menu_type menutype ;
{
  create_menu(menutype) ;
  return((int) xv_get(X->menus[(int) menutype], MENU_DEFAULT)) ;
}


static int
get_next_event(event)
Event *event ;
{
  int down, nextc, up ;
  short ev_action;

  down  = event_is_down(event) ;
  nextc = event_id(event) ;
  up    = event_is_up(event) ;
  ev_action = event_action(event) ;
  v->curx = event_x(event) ;
  v->cury = event_y(event) ;
  v->sec  = event->ie_time.tv_sec ;
  v->usec = event->ie_time.tv_usec ;

  if (event_is_keypad(event))
    {
      switch (keypad_keysym(event))
        {
          case XK_KP_0        : v->cur_ch = '0' ;
                                break ;
          case XK_KP_1        : v->cur_ch = '1' ;
                                break ;
          case XK_KP_2        : v->cur_ch = '2' ;
                                break ;
          case XK_KP_3        : v->cur_ch = '3' ;
                                break ;
          case XK_KP_4        : v->cur_ch = '4' ;
                                break ;
          case XK_KP_5        : v->cur_ch = '5' ;
                                break ;
          case XK_KP_6        : v->cur_ch = '6' ;
                                break ;
          case XK_KP_7        : v->cur_ch = '7' ;
                                break ;
          case XK_KP_8        : v->cur_ch = '8' ;
                                break ;
          case XK_KP_9        : v->cur_ch = '9' ;
                                break ;
          case XK_KP_Add      : v->cur_ch = '+' ;
                                break ;
          case XK_KP_Subtract : v->cur_ch = '-' ;
                                break ;
          case XK_KP_Multiply : v->cur_ch = 'x' ;
                                break ;
          case XK_KP_Divide   : v->cur_ch = '/' ;
                                break ;
          case XK_KP_Equal    :
          case XK_KP_Enter    : v->cur_ch = '=' ;
                                break ;
          case XK_KP_Decimal  : v->cur_ch = '.' ;
        }
           if (down) return(KEYBOARD_DOWN) ;
      else if (up)   return(KEYBOARD_UP) ;
    }
  else if (IS_KEY(nextc, KEY_BSP) || IS_KEY(nextc, KEY_CLR))
    {
      v->cur_ch = nextc ;       /* Delete and Back Space keys. */
           if (down) return(KEYBOARD_DOWN) ;
      else if (up)   return(KEYBOARD_UP) ;
    }
  else if (ev_action == ACTION_PROPS && down) display_prop_sheet() ;

  if (event_is_button(event))
         if (down && nextc == MS_LEFT)   return(LEFT_DOWN) ;
    else if (down && nextc == MS_MIDDLE) return(MIDDLE_DOWN) ;
    else if (down && nextc == MS_RIGHT)  return(RIGHT_DOWN) ;
    else if (up   && nextc == MS_LEFT)   return(LEFT_UP) ;
    else if (up   && nextc == MS_MIDDLE) return(MIDDLE_UP) ;
    else if (up   && nextc == MS_RIGHT)  return(RIGHT_UP) ;

  if (event_is_ascii(event))
    {

/*  If this is a '*' or Return key press, then map to their better known
 *  equivalents, so that button highlighting works correctly.
 */

           if (nextc == CTL('m')) nextc = KEY_EQ ;
      else if (nextc == '*')      nextc = KEY_MUL ;

/*  All the rest of the ASCII characters. */
 
      v->cur_ch = nextc ;
           if (down) return(KEYBOARD_DOWN) ;
      else if (up)   return(KEYBOARD_UP) ;
    }
 
       if (ev_action == ACTION_GO_LINE_BACKWARD)
    {
      v->cur_ch = KEY_ASC ;                           /* Asc. */
           if (down) return(KEYBOARD_DOWN) ;
      else if (up)   return(KEYBOARD_UP) ;
    }
  else if (ev_action == ACTION_GO_CHAR_FORWARD)
    {
      v->cur_ch = KEY_FRAC ;                          /* Frac. */
           if (down) return(KEYBOARD_DOWN) ;
      else if (up)   return(KEYBOARD_UP) ; 
    }
  else if (ev_action == ACTION_ERASE_LINE_BACKWARD)
    {
      v->cur_ch = KEY_ABS ;                           /* Abs. */
           if (down) return(KEYBOARD_DOWN) ;
      else if (up)   return(KEYBOARD_UP) ; 
    }

  if (nextc == LOC_DRAG)            return(MOUSE_DRAGGING);
  if ((nextc == KEY_TOP(1))  && up || ev_action == ACTION_HELP)
    return(SHOWHELP) ;
  if ((nextc == KEY_LEFT(6)) && up) return(PUT_ON_SHELF) ;
  if ((nextc == KEY_LEFT(10)) && up) return(PUT_ON_SHELF) ;
  if ((nextc == KEY_LEFT(8)) && up) return(TAKE_FROM_SHELF) ;
  return(LASTEVENTPLUSONE) ;
}


static void
get_proc(buffer)
Seln_request *buffer ;
{
  v->issel = 0 ;
  if (*buffer->requester.context == 0)
    {
      if (buffer == (Seln_request *) NULL ||
          *((Seln_attribute *) buffer->data) != SELN_REQ_CONTENTS_ASCII)
        return ;
      v->selection = buffer->data + sizeof(Seln_attribute) ;
      *buffer->requester.context = 1 ;
    }
  else v->selection = buffer->data ;
  v->issel = 1 ;
}


char *
get_resource(rtype)      /* Get calctool resource from merged database. */
enum res_type rtype ;
{
  char cstr[MAXLINE], nstr[MAXLINE], str[MAXLINE] ;
  char *str_type[20] ;
  XrmValue value ;

  STRCPY(str, calc_res[(int) rtype]) ;

  if (isupper(v->appname[0]))
    v->appname[0] = tolower(v->appname[0]) ;
  SPRINTF(nstr, "%s.%s.%s", vstrs[(int) V_RESN], v->appname, str) ;

  if (islower(str[0])) str[0] = toupper(str[0]) ;
  if (islower(v->appname[0]))
    v->appname[0] = toupper(v->appname[0]) ;
  SPRINTF(cstr, "%s.%s.%s", vstrs[(int) V_RESC], v->appname, str) ;

  if (XrmGetResource(X->rDB, nstr, cstr, str_type, &value) == NULL)
    return((char *) NULL) ;
  else return(value.addr) ;
}


int
get_strwidth(ftype, str)    /* Get width in pixels of string value. */
enum font_type ftype ;
char *str ;
{
  return(XTextWidth(X->font[(int) ftype], str, strlen(str))) ;
}


void
grey_area(fcptype, x, y, width, height)
enum fcp_type fcptype ;
int x, y, width, height ;
{
  if (X->menu_showing && !v->iscolor) return ;
  X->gc_mask = GCStipple | GCTileStipXOrigin | GCTileStipYOrigin | GCFillStyle ;
  X->gc_val.stipple = X->grey_pr ;
  X->gc_val.ts_x_origin = x ;
  X->gc_val.ts_y_origin = y ;
  X->gc_val.fill_style = (v->iscolor) ? FillStippled : FillOpaqueStippled ;
  XChangeGC(X->dpy, X->ropgc, X->gc_mask, &X->gc_val) ;
  XFillRectangle(X->dpy, X->xid[(int) fcptype], X->ropgc, x, y, width, height) ;
}


void
handle_selection()  /* Handle the GET function key being pressed. */
{
  char context = 0 ;

  X->holder = seln_inquire(X->rank) ;
  if (X->holder.state == SELN_NONE) return ;
  SELN_QUERY(&X->holder, get_proc, &context, SELN_REQ_CONTENTS_ASCII, 0, 0) ;
}


void
init_options()
{
  Rect *rect;  
  Font_string_dims dims;
  int longest = 0;    /* longest panel choice label in pixels */
  Xv_Font pf;

  if (X->Pframe != NULL) return ;    /* Property sheet already created? */

  X->Pframe = (Frame) xv_create(X->frame[(int) FCP_KEY],  FRAME_PROPS,
                                 XV_LABEL,          pstrs[(int) P_FRAME],
                                 XV_X,              0,
                                 XV_Y,              0,
                                 XV_SHOW,           FALSE,
                                 FRAME_SHOW_FOOTER, TRUE,
                                 XV_HELP_DATA,      hstrs[(int) H_PFRAME],
                                 0) ;
  X->Ppanel = (Panel) xv_get(X->Pframe, FRAME_PROPS_PANEL) ;
  XV_SET(X->Ppanel, XV_HELP_DATA, hstrs[(int) H_PPANEL], 0) ;

  X->Pappearance = (Panel_item) xv_create(X->Ppanel, PANEL_CHOICE,
                                  XV_Y,          xv_row(X->Ppanel, PROW_APP),
                                  PANEL_LABEL_BOLD,   TRUE,
                                  PANEL_LABEL_STRING, pstrs[(int) P_APPEARANCE],
                                  PANEL_CHOICE_STRINGS,
                                    pstrs[(int) P_APCH1],
                                    pstrs[(int) P_APCH2],
                                    0,               
                                  PANEL_VALUE,        v->is_3D,
                                  XV_HELP_DATA,       hstrs[(int) H_APPEARANCE],
                                  0) ;               

  X->Pdisplay = (Panel_item) xv_create(X->Ppanel, PANEL_CHOICE,
                                  XV_Y,          xv_row(X->Ppanel, PROW_DISP),
                                  PANEL_LABEL_BOLD,   TRUE,
                                  PANEL_LABEL_STRING, pstrs[(int) P_DISPLAY],
                                  PANEL_CHOICE_STRINGS,
                                    pstrs[(int) P_DCH1],
                                    pstrs[(int) P_DCH2],
                                    0,               
                                  PANEL_VALUE,        v->monochrome,
                                  XV_HELP_DATA,       hstrs[(int) H_DISPLAY],
                                  0) ;

  X->Pstyle = (Panel_item) xv_create(X->Ppanel, PANEL_CHOICE,
                                  XV_Y,          xv_row(X->Ppanel, PROW_STYLE),
                                  PANEL_LABEL_BOLD,   TRUE,
                                  PANEL_LABEL_STRING, pstrs[(int) P_STYLE],
                                  PANEL_CHOICE_STRINGS,
                                    pstrs[(int) P_STYLE1],
                                    pstrs[(int) P_STYLE2],
                                    0,
                                  PANEL_VALUE,        v->righthand,
                                  XV_HELP_DATA,       hstrs[(int) H_STYLE],
                                  0) ;

  /* NOTE that XV_FONT for the frame is different from PANEL_LABEL_FONT.
   */
  pf = (Xv_font) xv_get(X->Pappearance, PANEL_LABEL_FONT);
  (void) xv_get(pf, FONT_STRING_DIMS, pstrs[(int) P_APPEARANCE], &dims);
  longest = dims.width; 
  (void) xv_get(pf, FONT_STRING_DIMS, pstrs[(int) P_DISPLAY], &dims);
  if ( dims.width > longest ) {
	longest = dims.width;
  }
  (void) xv_get(pf, FONT_STRING_DIMS, pstrs[(int) P_STYLE], &dims);
  if ( dims.width > longest ) {
	longest = dims.width;
  }

  (void) xv_set(X->Pappearance, PANEL_VALUE_X, longest + gsizes[2], 0);
  (void) xv_set(X->Pdisplay, PANEL_VALUE_X, longest + gsizes[2], 0);
  (void) xv_set(X->Pstyle, PANEL_VALUE_X, longest + gsizes[2], 0);

  X->Papply = (Panel_item) xv_create(X->Ppanel, PANEL_BUTTON,
                                    XV_X,     xv_col(X->Ppanel, 0),
                                    XV_Y,     xv_row(X->Ppanel, PROW_BUTTONS),
                                    PANEL_LABEL_BOLD,   TRUE,
                                    PANEL_LABEL_STRING, pstrs[(int) P_APPLY],
                                    PANEL_NOTIFY_PROC,  prop_apply,
                                    XV_HELP_DATA,       hstrs[(int) H_APPLY],
                                    0) ;
  X->Pdefaults = (Panel_item) xv_create(X->Ppanel, PANEL_BUTTON,
                                       XV_Y,   xv_row(X->Ppanel, PROW_BUTTONS),
                                       PANEL_LABEL_BOLD,   TRUE,
                                       PANEL_LABEL_STRING, pstrs[(int) P_DEF],
                                       PANEL_NOTIFY_PROC,  prop_defaults,
                                       XV_HELP_DATA,       hstrs[(int) H_DEF],
                                       0) ;
  X->Preset = (Panel_item) xv_create(X->Ppanel, PANEL_BUTTON,
                                    XV_Y,     xv_row(X->Ppanel, PROW_BUTTONS),
                                    PANEL_LABEL_BOLD,   TRUE,
                                    PANEL_LABEL_STRING, pstrs[(int) P_RESET],
                                    PANEL_NOTIFY_PROC,  prop_reset,
                                    XV_HELP_DATA,       hstrs[(int) H_RESET],
                                    0) ;
  window_fit(X->Ppanel) ;
  (void) ds_center_items(X->Ppanel, PROW_BUTTONS,
                         X->Papply, X->Pdefaults, X->Preset,
                         NULL) ;
  window_fit(X->Pframe) ;
}

char *MSGFILE_ERROR = "calctool.error";
char *MSGFILE_LABEL = "calctool.label";
char *MSGFILE_MESSAGE = "calctool.message";

void
init_Xvars(argc, argv)       /* Allocate XView/Xlib area, and initialise. */
int *argc ;
char **argv ;
{
  char bind_home[MAXPATHLEN];

  X = (XVars) LINT_CAST(calloc(1, sizeof(XObject))) ;
  X->rank       = SELN_SHELF ;
  X->home       = getenv("HOME") ;
  X->firstpaint = TRUE ;

  xv_init(XV_INIT_ARGC_PTR_ARGV, argc, argv,
	  XV_ERROR_PROC,         xview_error_proc,
          XV_USE_LOCALE,         TRUE,
  	  0) ;

  ds_expand_pathname("$OPENWINHOME/lib/locale", bind_home) ;
  bindtextdomain(MSGFILE_ERROR, bind_home) ;
  bindtextdomain(MSGFILE_LABEL, bind_home) ;
  bindtextdomain(MSGFILE_MESSAGE, bind_home) ;

  X->frame[(int) FCP_KEY] = xv_create(XV_NULL,          FRAME,
#ifdef OW_I18N
							WIN_USE_IM, FALSE,
#endif
                                      FRAME_NO_CONFIRM, TRUE,
                                      0) ;
  X->dpy = (Display *) xv_get(X->frame[(int) FCP_KEY], XV_DISPLAY) ;
}


int
is_dblclick()
{
  static int time_threshold ;
  static int dist_threshold ;
  static short first_time = TRUE ;
         short ret_value  = FALSE ;
  int delta_time ;
  int delta_x, delta_y ;

/* First time this is called init the thresholds */

  if (first_time)
    {

/* Get time threshold in milliseconds */

      time_threshold  = 100 *
                        defaults_get_integer("OpenWindows.MultiClickTimeout",
                                             "OpenWindows.MultiClickTimeout",
                                             4) ;
      dist_threshold  = defaults_get_integer("OpenWindows.DragThreshold",
                                             "OpenWindows.DragThreshold", 4) ;
      
      first_time      = FALSE ;
    } 
      
  delta_time  = (v->sec - v->old_sec) * 1000 ;
  delta_time += v->usec     / 1000 ;
  delta_time -= v->old_usec / 1000 ;

/* Is the time within bounds? */

  if (delta_time <= time_threshold)
    {

/* Check to see if the distance is ok */

      delta_x = (v->oldx > v->curx ? v->oldx - v->curx : v->curx - v->oldx) ;
      delta_y = (v->oldy > v->cury ? v->oldy - v->cury : v->cury - v->oldy) ;

      if (delta_x <= dist_threshold && delta_y <= dist_threshold)
        ret_value = TRUE ;
    }
  return(ret_value) ;
}


/*  Get information about the keyboard mappings. Determine which keys are
 *  keypad.
 */

void
key_init()
{
  int i, j ;
  KeySym *tmp ;
  KeySym ks ;

  XDisplayKeycodes(X->dpy, &X->kcmin, &X->kcmax) ;
  tmp = XGetKeyboardMapping(X->dpy, X->kcmin, 1, &X->keysyms_per_key) ;
  XFree((char *) tmp) ;

  X->kparray = (unsigned char *) malloc(X->kcmax - X->kcmin + 1) ;

/*  For each key, run through its list of keysyms.  If this keysym is a
 *  keypad keysym, we know this key is on the keypad.  Mark it as such in
 *  kparray[].
 */

  for (i = X->kcmin; i <= X->kcmax; ++i)
    {
      X->kparray[i - X->kcmin] = 0 ;
      for (j = 0; j < X->keysyms_per_key; ++j)
        {
          ks = XKeycodeToKeysym(X->dpy, i, j) ;
          if (IsKeypadKey(ks))
            {
              X->kparray[i - X->kcmin] = 1 ;
              break ;
            }
        }    
    }    
}


/* Given a keyboard event from the keypad, return the KP_whatever keysym
 * corresponding to the key in the event.  If no keypad keysym can be found,
 * returns NoSymbol.
 */

static KeySym
keypad_keysym(event)
Event *event ;
{
  int i ;
  int keycode = event_xevent(event)->xkey.keycode ;
  KeySym ks ;

  for (i = 0; i < X->keysyms_per_key; ++i)
    {
      ks = XKeycodeToKeysym(X->dpy, keycode, i) ;
      if (IsKeypadKey(ks)) return(ks) ;
    }
  return(NoSymbol) ;
}


static void
load_colors()      /* Create and load calctool color map. */
{
  Cms cms ;
  Colormap def_cmap ;
  XColor ccol ;
  int i, numcolors ;

  if (v->iscolor)
    {
      cms        = (Cms)      xv_get(X->frame[(int) FCP_KEY], WIN_CMS) ;
      def_cmap   = (Colormap) xv_get(cms, CMS_CMAP_ID) ;
      ccol.flags = DoRed | DoGreen | DoBlue ;
      numcolors  = 0 ;
      for (i = 0; i < CALC_COLORSIZE; i++)
        {
          if (v->colstr[i] == NULL ||
              (XParseColor(X->dpy, def_cmap, v->colstr[i], &ccol) == 0))
            {
              ccol.red   = (unsigned short) (v->rcols[i] << 8) ;
              ccol.green = (unsigned short) (v->gcols[i] << 8) ;
              ccol.blue  = (unsigned short) (v->bcols[i] << 8) ;
            }
          if (XAllocColor(X->dpy, def_cmap, &ccol) == True)
            X->palette[numcolors++] = ccol.pixel ;
        }
      if (numcolors < CALC_COLORSIZE)
        {
          if (set_min_colors() == FALSE)
            {
              FPRINTF(stderr, mess[(int) MESS_COLOR], v->progname) ;
              FPRINTF(stderr, mess[(int) MESS_MONO]) ;
              v->iscolor = 0 ;
            }
          else X->cmap_loaded = 1 ;
        }
      else X->cmap_loaded = 1 ;
    }
}


void
load_deskset_defs()     /* Load current deskset resource database. */
{
  char *ptr ;
  char name[MAXPATHLEN] ;

  if (X->desksetDB != NULL) XrmDestroyDatabase(X->desksetDB) ;
  if ((ptr = getenv("DESKSETDEFAULTS")) == NULL)
    {
      SPRINTF(name, "%s/.desksetdefaults", X->home) ;
      X->desksetDB = XrmGetFileDatabase(name) ;
    }
  else X->desksetDB = XrmGetFileDatabase(ptr) ;
}


/*  Get the resource databases. These are looked for in the following ways:
 *
 *  Classname file in the app-defaults directory. In this case, Classname
 *  is Deskset.
 *
 *  Classname file in the directory specified by the XUSERFILESEARCHPATH
 *  or XAPPLRESDIR environment variable.
 *
 *  Property set using xrdb, accessible through the XResourceManagerString
 *  macro or, if that is empty, the ~/.Xdefaults file.
 *
 *  XENVIRONMENT environment variable or, if not set, .Xdefaults-hostname
 *  file.
 *
 *  DESKSETDEFAULTS environment variable or, if not set, the
 *  ~/.desksetdefaults file
 */

void
load_resources()
{ 
  XrmDatabase db ;
  char name[MAXPATHLEN] ;
  char *ptr ;
  char *classname = "Deskset" ;
  int len ;
  
  XrmInitialize() ;
  SPRINTF(name, "/usr/lib/X11/app-defaults/%s", classname) ;
  
/* Get applications defaults file, if any. */
  
  db = XrmGetFileDatabase(name) ;
  XrmMergeDatabases(db, &X->rDB) ;

/* Merge server defaults, created by xrdb. If nor defined, use ~/.Xdefaults. */

  if (XResourceManagerString(X->dpy) != NULL)
    db = XrmGetStringDatabase(XResourceManagerString(X->dpy)) ;
  else
    { 
      SPRINTF(name, "%s/.Xdefaults", X->home) ;
      db = XrmGetFileDatabase(name) ;
    }
  XrmMergeDatabases(db, &X->rDB) ;

/*  Open XENVIRONMENT file or, if not defined, the .Xdefaults, and merge
 *  into existing database.
 */

  if ((ptr = getenv("XENVIRONMENT")) == NULL)
    {
      SPRINTF(name, "%s/.Xdefaults-", X->home) ;
      len = strlen(name) ;
      GETHOSTNAME(name+len, 1024-len) ;
      db = XrmGetFileDatabase(name) ;
    }
  else db = XrmGetFileDatabase(ptr) ;
  XrmMergeDatabases(db, &X->rDB) ;

/*  Finally merge in Deskset defaults via DESKSETDEFAULTS or, if not
 *  defined, the ~/.desksetdefaults file.
 */

  if ((ptr = getenv("DESKSETDEFAULTS")) == NULL)
    {
      SPRINTF(name, "%s/.desksetdefaults", X->home) ;
      db = XrmGetFileDatabase(name) ;
    }
  else db = XrmGetFileDatabase(ptr) ;
  XrmMergeDatabases(db, &X->rDB) ;
}


void
make_button(bstate, scale, width, height)    /* Generate a calctool button. */
enum but_state bstate ;
enum scale_type scale ;
int width, height ;
{
  int b ;                 /* The current button state. */
  int c ;                 /* The radius of a corner piece at this scale. */
  Drawable xid ;          /* Xid for the generate calctool button. */

  b = (int) bstate ;
  if (X->svbut_pr[b] != NULL) xv_destroy_safe(X->svbut_pr[b]) ;
  X->svbut_pr[b] = (Server_image) xv_create(XV_NULL,   SERVER_IMAGE,
                                            XV_WIDTH,  width,
                                            XV_HEIGHT, height,
                                            0) ;
  X->but_pr[b] = xid = (Drawable) xv_get(X->svbut_pr[b], XV_XID) ;
 
/* Create graphics contexts for working with 1bit deep server images. */
 
  if (X->svgc == NULL)
    {
      X->gc_mask = GCForeground | GCBackground ;

/*  This is a server image of depth 1. Therefore, set foreground/background
 *  based on a depth of 1, and shouldn't use BlackPixel/WhitePixel
 *  since these are relative to the default colormaps.
 */

      X->gc_val.foreground = 1 ;
      X->gc_val.background = 0 ;
      X->svgc = XCreateGC(X->dpy, xid, X->gc_mask, &X->gc_val) ;
 
      X->svropgc = XCreateGC(X->dpy, xid, X->gc_mask, &X->gc_val) ;
      XSetFillStyle(X->dpy, X->svropgc, FillOpaqueStippled) ;
    }
 
/*  Create the button. Clear the server image area, draw the appropriate
 *  four corners in, at the appropriate scale. Join each of the corners
 *  together by lines (two extra lines for mono), and fill in the middle
 *  appropriately (nothing for B_NORMAL, a gray patch for color B_INVERT
 *  and solid black for mono B_INVERT and the B_STENCIL images.
 */
 
  XSetFunction(X->dpy, X->svgc, GXclear) ;
  XCopyArea(X->dpy, xid, xid, X->svgc, 0, 0, width, height, 0, 0) ;
  XSetFunction(X->dpy, X->svgc, GXcopy) ;

  add_but_corner(xid, bstate, scale, TL_CORNER, width, height) ;
  add_but_corner(xid, bstate, scale, TR_CORNER, width, height) ;
  add_but_corner(xid, bstate, scale, BL_CORNER, width, height) ;
  add_but_corner(xid, bstate, scale, BR_CORNER, width, height) ;
   
  c = cornerR[(int) scale] ;
  if (bstate == B_INVERT)
    if (v->iscolor && v->is_3D)
      {
        X->gc_mask = GCStipple | GCTileStipXOrigin | GCTileStipYOrigin ;
        X->gc_val.stipple = X->grey_pr ;
        X->gc_val.ts_x_origin = 0 ;
        X->gc_val.ts_y_origin = 0 ;
        XChangeGC(X->dpy, X->svropgc, X->gc_mask, &X->gc_val) ;

        XFillRectangle(X->dpy, xid, X->svropgc,
                       1, c, width - 2, height - (2 * c)) ;
        XFillRectangle(X->dpy, xid, X->svropgc,
                       c, 1, width - (2*c), height - 2) ;
      }
    else
      {
        XFillRectangle(X->dpy, xid, X->svgc,
                       2, c, width - 4, height - (2 * c)) ;
        XFillRectangle(X->dpy, xid, X->svgc,
                       c, 2, width - (2 * c), height - 4) ;
      }
 
  if (bstate == B_STENCIL)
    {
      XFillRectangle(X->dpy, xid, X->svgc, 0, c, width, height - (2 * c)) ;
      XFillRectangle(X->dpy, xid, X->svgc, c, 0, width - (2 * c), height) ;
    }
  else
    { 
      XDrawLine(X->dpy, xid, X->svgc, 0, c, 0, height - c) ;
      XDrawLine(X->dpy, xid, X->svgc, c, height - 1, width - c, height - 1) ;
      XDrawLine(X->dpy, xid, X->svgc, width - 1, c, width - 1, height - c) ;
      XDrawLine(X->dpy, xid, X->svgc, c, 0, width - c, 0) ;

      if ((!v->is_3D || !v->iscolor) && bstate == B_NORMAL)
        {
          XDrawLine(X->dpy, xid, X->svgc, c, height-2, width - c, height-2) ;
          XDrawLine(X->dpy, xid, X->svgc, width-2, c, width-2, height - c) ;
        }
    }
}


void
make_frames()
{
  extern char *ds_relname(), *ds_hostname() ;
  char *tool_label = NULL ;

  if (v->titleline == NULL)
    {
      tool_label = malloc(strlen(lstrs[(int) L_UCALC]) + 
                          strlen(ds_relname()) + 
                          strlen(ds_hostname(X->dpy) + 3)) ;
  
      SPRINTF(tool_label, "%s %s%s", lstrs[(int) L_UCALC], ds_relname(), 
              ds_hostname((Display *)
                           xv_get(X->frame[(int) FCP_KEY], XV_DISPLAY))) ;
    }
  else read_str(&tool_label, v->titleline) ;

  X->server_icon_image = xv_create(XV_NULL,            SERVER_IMAGE,
                                   SERVER_IMAGE_BITS,  icon_image,
                                   SERVER_IMAGE_DEPTH, 1,
                                   XV_WIDTH,           64,
                                   XV_HEIGHT,          64,
                                   0) ;

  X->server_icon_mask_image = xv_create(XV_NULL,            SERVER_IMAGE,
                                        SERVER_IMAGE_BITS,  icon_mask_image,
                                        SERVER_IMAGE_DEPTH, 1,
                                        XV_WIDTH,           64,
                                        XV_HEIGHT,          64,
                                        0) ;

  X->calctool_icon = xv_create(XV_NULL,         ICON,
                               ICON_IMAGE,      X->server_icon_image,
                               ICON_MASK_IMAGE, X->server_icon_mask_image,
                               ICON_TRANSPARENT, TRUE,
                               XV_LABEL,        v->iconlabel,
                               WIN_RETAINED,    TRUE,
                               0) ;

  if (!v->hasicon)
    XV_SET(X->frame[(int) FCP_KEY], FRAME_ICON,      X->calctool_icon, 0) ;
  XV_SET(X->frame[(int) FCP_KEY], XV_LABEL,          tool_label,       0) ;
  XV_SET(X->frame[(int) FCP_KEY], FRAME_SHOW_HEADER, v->istitle,       0) ;

  v->iscolor = ((int) xv_get(X->frame[(int) FCP_KEY], XV_DEPTH) > 1) ? 1 : 0 ;

  if (v->monochrome) v->iscolor = 0 ;
  X->sel_client = seln_create(func_key_proc, reply_proc, (char *) 0) ;

  X->frame[(int) FCP_REG] = xv_create(X->frame[(int) FCP_KEY],  FRAME_CMD,
                                      FRAME_LABEL,         lstrs[(int) L_MEM],
                                      FRAME_SHOW_RESIZE_CORNER, FALSE,
                                      FRAME_SHOW_FOOTER,        FALSE,
                                      FRAME_DONE_PROC,          done_proc,
                                      FRAME_CMD_PUSHPIN_IN,     FALSE,
                                      XV_SHOW,                  FALSE,
                                      0) ;
  X->frame[(int) FCP_MODE] = xv_create(X->frame[(int) FCP_KEY],  FRAME_CMD,
                                       FRAME_SHOW_RESIZE_CORNER, FALSE,
                                       FRAME_SHOW_FOOTER,        FALSE,
                                       FRAME_DONE_PROC,          done_proc,
                                       FRAME_CMD_PUSHPIN_IN,     FALSE,
                                       XV_SHOW,                  FALSE,
                                       0) ;
}


void
make_items()
{
  int h, w, x, y ;

  X->menu_pr[(int) B_NORMAL]  = make_server_image(menu_normal_image) ;
  X->menu_pr[(int) B_INVERT]  = make_server_image(menu_invert_image) ;
  X->menu_pr[(int) B_STENCIL] = make_server_image(menu_stencil_image) ;
  X->grey_pr                  = make_server_image(grey_image) ;

  window_fit(X->frame[(int) FCP_KEY]) ;
  window_fit(X->frame[(int) FCP_REG]) ;
  window_fit(X->frame[(int) FCP_MODE]) ;

  get_frame_size(FCP_KEY, &x, &y, &w, &h) ;
  set_frame_size(FCP_KEY, x, y, v->twidth, v->theight) ;

  get_frame_size(FCP_REG, &x, &y, &w, &h) ;
  set_frame_size(FCP_REG, x, y, v->rwidth, v->rheight) ;

  get_frame_size(FCP_MODE, &x, &y, &w, &h) ;
  set_frame_size(FCP_MODE, x, y, v->mwidth, v->mheight) ;
}


static Drawable
make_server_image(image)
unsigned short image[] ;
{
  Server_image temp ;

  temp = xv_create(XV_NULL,           SERVER_IMAGE,
                   XV_WIDTH,          64,
                   XV_HEIGHT,         64,
                   SERVER_IMAGE_BITS, image,
                   0) ;
  return((int) xv_get(temp, XV_XID)) ;
}


void
make_subframes()
{
  X->canvas[(int) FCP_KEY] = xv_create(X->frame[(int) FCP_KEY], CANVAS,
                                       CANVAS_AUTO_EXPAND,      TRUE,
                                       CANVAS_AUTO_SHRINK,      TRUE,
                                       CANVAS_RETAINED,         FALSE,
                                       CANVAS_X_PAINT_WINDOW,   TRUE,
                                       CANVAS_RESIZE_PROC,   canvas_resize,
                                       CANVAS_REPAINT_PROC,  canvas_repaint,
                                       OPENWIN_AUTO_CLEAR,   FALSE,
                                       XV_WIDTH,             v->twidth,
                                       XV_HEIGHT,            v->theight,
				       WIN_CONSUME_EVENT,    WIN_RESIZE,
                                       WIN_CONSUME_EVENT,    ACTION_HELP,
                                       CANVAS_PAINTWINDOW_ATTRS,
                                         WIN_CONSUME_EVENTS,
                                           MS_LEFT, MS_MIDDLE, MS_RIGHT,
                                           WIN_ASCII_EVENTS, LOC_DRAG,
                                           WIN_LEFT_KEYS, WIN_TOP_KEYS,
                                           WIN_RIGHT_KEYS, WIN_REPAINT,
                                           0,
                                         WIN_IGNORE_EVENTS,
                                           LOC_MOVE,
                                           0,
                                         0,
                                       0) ;

  X->canvas[(int) FCP_REG] = xv_create(X->frame[(int) FCP_REG], CANVAS,
                                       CANVAS_AUTO_EXPAND,      TRUE,
                                       CANVAS_AUTO_SHRINK,      TRUE,
                                       CANVAS_X_PAINT_WINDOW,   TRUE,
                                       CANVAS_RETAINED,      FALSE,
                                       CANVAS_RESIZE_PROC,   canvas_resize,
                                       CANVAS_REPAINT_PROC,  canvas_repaint,
                                       OPENWIN_AUTO_CLEAR,   FALSE,
                                       XV_X,                 0,
                                       XV_Y,                 0,
                                       XV_WIDTH,             v->rwidth,
                                       XV_HEIGHT,            v->rheight,
				       WIN_CONSUME_EVENT,    ACTION_HELP,
                                       CANVAS_PAINTWINDOW_ATTRS,
                                         WIN_CONSUME_EVENTS,
                                           MS_LEFT, MS_RIGHT,
                                           WIN_ASCII_EVENTS, LOC_DRAG,
                                           WIN_LEFT_KEYS, WIN_TOP_KEYS,
                                           WIN_RIGHT_KEYS, WIN_REPAINT,
                                           0,
                                         WIN_IGNORE_EVENTS,
                                           LOC_MOVE,
                                           0,
                                         0,
                                       0) ;

  X->canvas[(int) FCP_MODE] = xv_create(X->frame[(int) FCP_MODE], CANVAS,
                                        CANVAS_AUTO_EXPAND,       TRUE,
                                        CANVAS_AUTO_SHRINK,       TRUE,
                                        CANVAS_RETAINED,          FALSE,
                                        CANVAS_X_PAINT_WINDOW,    TRUE,
                                        CANVAS_RESIZE_PROC,    canvas_resize,
                                        CANVAS_REPAINT_PROC,   canvas_repaint,
                                        OPENWIN_AUTO_CLEAR,    FALSE,
                                        XV_X,                  0,
                                        XV_Y,                  0,
                                        XV_WIDTH,              v->mwidth,
                                        XV_HEIGHT,             v->mheight,
				        WIN_CONSUME_EVENT,     ACTION_HELP,
                                        CANVAS_PAINTWINDOW_ATTRS,
                                          WIN_CONSUME_EVENTS,
                                            MS_LEFT, MS_RIGHT,
                                            WIN_ASCII_EVENTS, LOC_DRAG,
                                            WIN_LEFT_KEYS, WIN_TOP_KEYS,
                                            WIN_RIGHT_KEYS, WIN_REPAINT,
                                            0,
                                          WIN_IGNORE_EVENTS,
                                            LOC_MOVE,
                                            0,
                                          0,
                                        0) ;

  X->pw[(int) FCP_KEY]  = canvas_paint_window(X->canvas[(int) FCP_KEY]) ;
  X->pw[(int) FCP_REG]  = canvas_paint_window(X->canvas[(int) FCP_REG]) ;
  X->pw[(int) FCP_MODE] = canvas_paint_window(X->canvas[(int) FCP_MODE]) ;

  NOTIFY_INTERPOSE_EVENT_FUNC(X->pw[(int) FCP_KEY],  canvas_proc, NOTIFY_SAFE) ;
  NOTIFY_INTERPOSE_EVENT_FUNC(X->pw[(int) FCP_REG],  canvas_proc, NOTIFY_SAFE) ;
  NOTIFY_INTERPOSE_EVENT_FUNC(X->pw[(int) FCP_MODE], canvas_proc, NOTIFY_SAFE) ;

  XV_SET(X->pw[(int) FCP_KEY],  WIN_BIT_GRAVITY, ForgetGravity, 0) ;
  XV_SET(X->pw[(int) FCP_REG],  WIN_BIT_GRAVITY, ForgetGravity, 0) ;
  XV_SET(X->pw[(int) FCP_MODE], WIN_BIT_GRAVITY, ForgetGravity, 0) ;

  X->xid[(int) FCP_KEY]  = (Drawable) xv_get(X->pw[(int) FCP_KEY],  XV_XID) ;
  X->xid[(int) FCP_REG]  = (Drawable) xv_get(X->pw[(int) FCP_REG],  XV_XID) ;
  X->xid[(int) FCP_MODE] = (Drawable) xv_get(X->pw[(int) FCP_MODE], XV_XID) ;

  X->screen = DefaultScreen(X->dpy) ;

/*  Can't use BlackPixel/WhitePixel... get these values from the canvas
 *  instead. (BlackPixel/WhitePixel refer to the DefaultColormap, and
 *  we might have been started with a different depth and/or visual).
 */

  X->foregnd = xv_get(xv_get(X->frame[(int) FCP_KEY], WIN_CMS),
                             CMS_FOREGROUND_PIXEL) ;
  X->backgnd = xv_get(xv_get(X->frame[(int) FCP_KEY], WIN_CMS),
                             CMS_BACKGROUND_PIXEL) ;

  X->gc_mask = GCForeground | GCBackground | GCGraphicsExposures ;
  X->gc_val.foreground = X->foregnd ;
  X->gc_val.background = X->backgnd ;
  X->gc_val.graphics_exposures = False ;

/*  Create GCs using xid of the canvas, not the root (canvas and root
 *  may have different colormaps, visuals...
 */

  X->gc = XCreateGC(X->dpy, X->xid[(int) FCP_KEY], X->gc_mask, &X->gc_val) ;

  X->ropgc     = XCreateGC(X->dpy, X->xid[(int) FCP_KEY],
                           X->gc_mask, &X->gc_val) ;

  X->stencilgc = XCreateGC(X->dpy, X->xid[(int) FCP_KEY],
                           X->gc_mask, &X->gc_val) ;
  XSetFillStyle(X->dpy, X->stencilgc, FillOpaqueStippled) ;

/*  Make a couple of scratch pixmaps for shuffling images to a 0,0 origin
 *  within a pixmap before the image can be manipulated with the screen.
 */

  X->scratch1 = XCreatePixmap(X->dpy, X->xid[(int) FCP_KEY], 32, 32, 1) ;
  X->scratch2 = XCreatePixmap(X->dpy, X->xid[(int) FCP_KEY], 32, 32, 1) ;

  load_colors() ;                       /* Load the calctool colormap. */
}


/*ARGSUSED*/
static void
menu_done_proc(menu, result)
Menu menu ;
Xv_opaque result ;
{
  X->menu_showing = 0 ;
  draw_button(v->curwin, v->row, v->column, B_NORMAL) ;
}


static void
menu_proc(menu, menu_item)
Menu menu ;
Menu_item menu_item ;
{      
  int choice ;
 
  X->menu_showing = 0 ;
  choice = (int) xv_get(menu_item, MENU_VALUE) ;
  if (choice)
    if (menu == X->menus[(int) M_PROPS]) display_prop_sheet() ;
    else handle_menu_selection(X->menuval, choice) ;
}


int
modewin_pinned()
{
  return((int) xv_get(X->frame[(int) FCP_MODE], FRAME_CMD_PUSHPIN_IN) &&
         (int) xv_get(X->frame[(int) FCP_MODE], XV_SHOW)) ;
}


/*ARGSUSED*/
static void
new_cf_value(menu, menu_item)
Menu menu ;
Menu_item menu_item ;
{
  if (X->CFframe == NULL) create_cfframe() ;
  if (menu == X->menus[(int) M_CON])
    {
      X->CFtype = M_CON ;
      XV_SET(X->CFpi_cftext, PANEL_LABEL_STRING, lstrs[(int) L_CONNO], 0) ;
      XV_SET(X->CFpi_fbut, PANEL_SHOW_ITEM, FALSE, 0) ;
      XV_SET(X->CFpi_cbut, PANEL_SHOW_ITEM, TRUE, 0) ;
      XV_SET(X->CFframe, FRAME_LABEL, lstrs[(int) L_NEWCON], 0) ;
    }
  else if (menu == X->menus[(int) M_FUN])
    {
      X->CFtype = M_FUN ;
      XV_SET(X->CFpi_cftext, PANEL_LABEL_STRING, lstrs[(int) L_FUNNO], 0) ;
      XV_SET(X->CFpi_cbut, PANEL_SHOW_ITEM, FALSE, 0) ;
      XV_SET(X->CFpi_fbut, PANEL_SHOW_ITEM, TRUE, 0) ;
      XV_SET(X->CFframe, FRAME_LABEL, lstrs[(int) L_NEWFUN], 0) ;
    }

  XV_SET(X->CFpi_cftext, PANEL_VALUE, "", 0) ;   /* Clear text fields. */
  XV_SET(X->CFpi_dtext,  PANEL_VALUE, "", 0) ;
  XV_SET(X->CFpi_vtext,  PANEL_VALUE, "", 0) ;

  XV_SET(X->CFpanel, PANEL_CARET_ITEM, X->CFpi_cftext, 0) ;
  if ((int) xv_get(X->CFframe, XV_SHOW) == FALSE)
    {
      ds_position_popup(X->frame[(int) FCP_KEY], X->CFframe, DS_POPUP_RIGHT) ;
      XV_SET(X->CFframe, XV_SHOW, TRUE, 0) ;
    }
  wmgr_top(X->CFframe) ;
}


/*ARGSUSED*/
static void
prop_apply(item, event)
Panel_item item ;
Event *event ;
{
  int oldm, oldr, oldt ;

  oldm = v->monochrome ;
  oldr = v->righthand ;
  oldt = v->is_3D ;
  v->is_3D         = (int) xv_get(X->Pappearance, PANEL_VALUE) ;
  v->monochrome    = (int) xv_get(X->Pdisplay,    PANEL_VALUE) ;
  v->righthand     = (int) xv_get(X->Pstyle,      PANEL_VALUE) ;
  set_prop_options(oldm, oldr, oldt) ;
  write_cmdline() ;
}


/*ARGSUSED*/
static Notify_value
prop_defaults(item, event)
Panel_item item ;
Event *event ;
{
  prop_apply(item, event) ;
  write_resources() ;
  return(NOTIFY_DONE) ;
}


/*ARGSUSED*/
static Notify_value
prop_reset(item, event)
Panel_item item ;
Event *event ;
{
  int oldm, oldr, oldt ;
 
  oldm = v->monochrome ;
  oldr = v->righthand ;
  oldt = v->is_3D ;
  reset_prop_vals() ;
  set_prop_options(oldm, oldr, oldt) ;
  write_cmdline() ;
  return(NOTIFY_DONE) ;
}


void
put_resource(rtype, value)   /* Put clock resource into deskset database. */
enum res_type rtype ;
char *value ;
{
  char resource[MAXLINE] ;

  if (isupper(v->appname[0])) v->appname[0] = tolower(v->appname[0]) ;
  SPRINTF(resource, "%s.%s.%s",
          vstrs[(int) V_RESN], v->appname, calc_res[(int) rtype]) ;
  XrmPutStringResource(&X->desksetDB, resource, value) ;
}


/*ARGSUSED*/
static Seln_result
reply_proc(item, context, length)
Seln_attribute item ;
Seln_replier_data *context ;
int length ;
{
  int size ;
  char *destp ;

  switch (item)
    {
      case SELN_REQ_CONTENTS_ASCII :

             if (context->context == NULL)
               {
                 if (v->shelf == NULL) return(SELN_DIDNT_HAVE) ;
                 context->context = v->shelf ;
               }
             size = strlen(context->context) ;
             destp = (char *) context->response_pointer ;
             STRCPY(destp, context->context) ;
             destp += size ;
             while ((int) destp % 4 != 0) *destp++ = '\0' ;
             context->response_pointer = (char **) destp ;
             *context->response_pointer++ = 0 ;
             return(SELN_SUCCESS) ;

      case SELN_REQ_YIELD :

             *context->response_pointer++ = (char *) SELN_SUCCESS ;
             return(SELN_SUCCESS) ;

      case SELN_REQ_BYTESIZE :

             if (v->shelf == NULL) return(SELN_DIDNT_HAVE) ;
             *context->response_pointer++ = (char *) strlen(v->shelf) ;
             return(SELN_SUCCESS) ;

      case SELN_REQ_END_REQUEST : return(SELN_SUCCESS) ;

      default                   : return(SELN_UNRECOGNIZED) ;
    }
}


void
reset_prop_vals()
{
  XV_SET(X->Pappearance, PANEL_VALUE, v->is_3D,         0) ;
  XV_SET(X->Pdisplay,    PANEL_VALUE, v->monochrome,    0) ;
  XV_SET(X->Pstyle,      PANEL_VALUE, v->righthand,     0) ;
}


void
save_cmdline(argc, argv)
int argc ;
char *argv[] ;
{
  XV_SET(X->frame[(int) FCP_KEY], FRAME_WM_COMMAND_ARGC_ARGV, argc, argv, 0) ;
}


void
save_resources()
{
  char *ptr ;
  char name[MAXPATHLEN] ;

  if ((ptr = getenv("DESKSETDEFAULTS")) == NULL)
    {
      SPRINTF(name, "%s/.desksetdefaults", X->home) ;
      XrmPutFileDatabase(X->desksetDB, name) ;
    }
  else XrmPutFileDatabase(X->desksetDB, ptr) ;
}


static void
set_color(value, isforegnd, isreversed)
char *value ;
int isforegnd, isreversed ;
{
  char colstr[MAXLINE] ;
  int red, green, blue ;

  if (value != NULL && *value != '\0')
    {
      if (isreversed) isforegnd = !isforegnd ;
      if (sscanf(value, "%d %d %d", &red, &green, &blue) == 3)
        {
          SPRINTF(colstr, "#%02x%02x%02x", red, green, blue) ;
          value = colstr ;
        }
      if (isforegnd)
        {
          if (v->colstr[C_TEXT] == NULL)
            read_str(&v->colstr[C_TEXT], value) ;
        }
      else
        {
          if (v->colstr[C_DISPCOL] == NULL)
            read_str(&v->colstr[C_DISPCOL], value) ;
          if (v->colstr[C_MEMORY] == NULL)
            read_str(&v->colstr[C_MEMORY], value) ;
        }
    }
}


void
set_frame_size(fcptype, x, y, w, h)
enum fcp_type fcptype ;
int x, y, w, h ;
{
  Rect r ;

  r.r_left   = x ;
  r.r_top    = y ;
  r.r_width  = w ;
  r.r_height = h  ;
  XV_SET(X->frame[(int) fcptype], FRAME_OPEN_RECT, &r, 0) ;

  if (fcptype != FCP_KEY)
    XV_SET(X->canvas[(int) fcptype],
           XV_WIDTH,  w,
           XV_HEIGHT, h,
           0) ;
}


/*  We can't allocate the full calctool colormap, so instead we cook up a
 *  special colormap using black, white, the workspace color, the default
 *  window color, a shade of gray (for the 3D button inversion), plus the
 *  tools foreground and background colors. The only new color should be
 *  the shade of grey. If we can't get that, or if this all fails for some
 *  other reason, then return FALSE, forcing calctool to monochrome.
 *  Color palette indices will be:
 *
 *  C_WHITE   = white pixel color.
 *  C_BLACK   = black pixel color.
 *  C_GREY    = grey color.
 *  C_BACK    = workspace color.
 *  C_DISPCOL = tool background color.
 *  C_MEMORY  = tool background color.
 *  C_TEXT    = tool foreground color.
 *  the rest will be the window color.
 */

int
set_min_colors()
{
  Cms cms ;
  Colormap def_cmap ;
  char *str_type[20] ;
  XColor ccol ;
  XrmValue value ;
  int i ;

  cms      = (Cms)      xv_get(X->frame[(int) FCP_KEY], WIN_CMS) ;
  def_cmap = (Colormap) xv_get(cms, CMS_CMAP_ID) ;

/* Setup window color initially in every palette entry. */

  if (XrmGetResource(X->rDB, WINDOW_RES, WINDOW_CLASS_RES,
                     str_type, &value) == NULL)
    return(FALSE) ;

  if (XParseColor(X->dpy, def_cmap, value.addr, &ccol) == 0) return(FALSE) ;
  if (XAllocColor(X->dpy, def_cmap, &ccol) != True)          return(FALSE) ;

  for (i = 0; i < CALC_COLORSIZE; i++) X->palette[i] = ccol.pixel ;

/* Setup workspace color in C_BACK palette entry. */

  if (XrmGetResource(X->rDB, WORKSPACE_RES, WORKSPACE_CLASS_RES,
                     str_type, &value) == NULL)
    return(FALSE) ;
  
  if (XParseColor(X->dpy, def_cmap, value.addr, &ccol) == 0) return(FALSE) ;
  if (XAllocColor(X->dpy, def_cmap, &ccol) != True)          return(FALSE) ;
  
  X->palette[C_BACK] = ccol.pixel ;

/* Setup shade of grey. */

  ccol.flags = DoRed | DoGreen | DoBlue ;
  ccol.red   = (unsigned short) (v->rcols[C_GREY] << 8) ;
  ccol.green = (unsigned short) (v->gcols[C_GREY] << 8) ;
  ccol.blue  = (unsigned short) (v->bcols[C_GREY] << 8) ;
  if (XAllocColor(X->dpy, def_cmap, &ccol) != True) return(FALSE) ;
  X->palette[C_GREY] = ccol.pixel ;

/* Setup C_WHITE, C_BLACK, C_DISPCOL, C_MEMORY and C_TEXT. */

/*  Can't use BlackPixel/WhitePixel... get these values from the canvas
 *  instead. (BlackPixel/WhitePixel refer to the DefaultColormap, and
 *  we might have been started with a different depth and/or visual).
 */

  X->palette[C_BLACK]   = xv_get(xv_get(X->frame[(int) FCP_KEY], WIN_CMS),
                                 CMS_FOREGROUND_PIXEL) ;
  X->palette[C_WHITE]   = xv_get(xv_get(X->frame[(int) FCP_KEY], WIN_CMS),
                                 CMS_BACKGROUND_PIXEL) ;

  X->palette[C_DISPCOL] = xv_get(cms, CMS_BACKGROUND_PIXEL) ;
  X->palette[C_MEMORY]  = X->palette[C_DISPCOL] ;
  X->palette[C_TEXT]    = xv_get(cms, CMS_FOREGROUND_PIXEL) ;
  return(TRUE) ;
}


void
set_prop_options(oldm, oldr, oldt)
int oldm, oldr, oldt ;
{
  enum base_type curbase ;

  if (v->monochrome && v->is_3D)
    {
      v->is_3D = 0 ;
      XV_SET(X->Pappearance, PANEL_VALUE, v->is_3D, 0) ;
    }

  if (oldm != v->monochrome || oldt != v->is_3D)
    {
      if (v->monochrome) v->iscolor = 0 ;
      else v->iscolor = ((int) xv_get(X->frame[(int) FCP_KEY],
                                      XV_DEPTH) > 1) ? 1 : 0 ;
      if (v->iscolor && !X->cmap_loaded) load_colors() ;
      load_corners() ;
      make_buttons() ;
    }

  if (oldr != v->righthand)
    {
      curbase = v->base ;
      grey_buttons(HEX) ;
      switch_hands(v->righthand) ;
      grey_buttons(curbase) ;
    }

  v->curwin = FCP_KEY ;
  make_canvas(0, 0, v->twidth, v->theight, 0) ;
  make_registers() ;

  if (v->modetype != BASIC)
    {
      v->curwin = FCP_MODE ;
      make_modewin(0, 0, v->mwidth, v->mheight) ;
    }
}


void
set_title(fcptype, str)     /* Set new title for a window. */
enum fcp_type fcptype ;
char *str ;
{
  XV_SET(X->frame[(int) fcptype], FRAME_LABEL, str, 0) ;
}


/*ARGSUSED*/
static Notify_value
show_ascii(item, event)
Panel_item item ;
Event *event ;
{
  char *ch ;
  int val ;

  ch = (char *) xv_get(X->Api_text, PANEL_VALUE) ;
  val = ch[0] ;
  mpcim(&val, v->MPdisp_val) ;
  show_display(v->MPdisp_val) ;
  return(NOTIFY_DONE) ;
}


void
show_ascii_frame()      /* Display ASCII popup. */
{
  if (X->Aframe == NULL) create_aframe() ;
  if ((int) xv_get(X->Aframe, XV_SHOW) == FALSE)
    {
      ds_position_popup(X->frame[(int) FCP_KEY], X->Aframe, DS_POPUP_LEFT) ;
      XV_SET(X->Aframe, XV_SHOW, TRUE, 0) ;
    }
  wmgr_top(X->Aframe) ;
}


void
show_help(str)     /* Display help using this label. */
char *str ;
{
  xv_help_show(X->canvas[(int) FCP_KEY], str, X->cur_event) ;
}


void
start_popup(mtype)    /* Start constant/function popup. */
enum menu_type mtype ;
{
  new_cf_value(X->menus[(int) mtype],
               (Menu_item) xv_get(X->menus[(int) mtype], MENU_NTH_ITEM, 1)) ;
}


void
start_tool()
{
  v->started = 1 ;
  xv_main_loop(X->frame[(int) FCP_KEY]) ;
}


void
win_display(fcptype, state)
enum fcp_type fcptype ;
int state ;
{
  if (state && xv_get(X->frame[(int) fcptype], XV_SHOW))
    {
      wmgr_top(X->frame[(int) fcptype]) ;
      return ;
    }
  if (state)
    {
      if (fcptype == FCP_REG)
        ds_position_popup(X->frame[(int) FCP_KEY], X->frame[(int) fcptype],
                          DS_POPUP_ABOVE) ;
      else
        ds_position_popup(X->frame[(int) FCP_KEY], X->frame[(int) fcptype],
                          DS_POPUP_BELOW) ;
    }
  XV_SET(X->frame[(int) fcptype], XV_SHOW, state, 0) ;
}


/*ARGSUSED*/
static void
write_cf_value(item, event)
Panel_item item ;
Event *event ;
{
  char str[MAXLINE] ;      /* Temporary buffer for various strings. */
  char *pval ;             /* Points to values returned from panel items. */
  int cfno ;               /* Current constant/function number. */
  int exists ;             /* Set if the constant/function exists. */
  int n ;                  /* Set to 1, if constant value is valid. */
  int result ;
  double tmp ;             /* For converting constant value. */

  pval = (char *) xv_get(X->CFpi_cftext, PANEL_VALUE) ;
  SSCANF(pval, "%d", &cfno) ;
  if (cfno < 0 || cfno > 9)
    {
      SPRINTF(str, vstrs[(int) V_INVALID],
              (X->CFtype == M_CON) ? vstrs[(int) V_LCON]
                                   : vstrs[(int) V_LFUN]) ;
      notice_prompt(X->CFframe, event,
                    NOTICE_MESSAGE_STRINGS,
                      str,
                      vstrs[(int) V_RANGE], 0,
                    NOTICE_BUTTON, vstrs[(int) V_CONTINUE], 0,
                    0) ;
      return ;
    }
 
  exists = 0 ;
  switch (X->CFtype)
    {
      case M_CON : exists = 1 ;    /* Always the default constants. */
                   break ;
      case M_FUN : if (strlen(v->fun_vals[cfno])) exists = 1 ;
    }
  if (exists)
    {
      SPRINTF(str, MGET("%s %1d already exists."),
                   (X->CFtype == M_CON) ? vstrs[(int) V_UCON]
                                        : vstrs[(int) V_UFUN], cfno) ;
      result = notice_prompt(X->CFframe, (Event *) NULL,
                             NOTICE_MESSAGE_STRINGS,
                               str,
                               vstrs[(int) V_OWRITE], 0,
                             NOTICE_BUTTON_YES, vstrs[(int) V_CONFIRM],
                             NOTICE_BUTTON_NO,  vstrs[(int) V_CANCEL],
                             0) ;
      switch (result)
        {
          case NOTICE_YES    : break ;
          case NOTICE_NO     :
          case NOTICE_FAILED : return ;
        }
    }    

  pval = (char *) panel_get_value(X->CFpi_vtext) ;
  switch (X->CFtype)
    {
      case M_CON : n = sscanf(pval, "%lf", &tmp) ;
                   if (n != 1)
                     {                 
                       notice_prompt(X->CFframe, event,
                                     NOTICE_MESSAGE_STRINGS,
                                       vstrs[(int) V_INVCON],
                                       vstrs[(int) V_NOCHANGE], 0,
                                     NOTICE_BUTTON, vstrs[(int) V_CONTINUE], 0,
                                     0) ;
                       return ;
                     } 
                   MPstr_to_num(pval, DEC, v->MPcon_vals[cfno]) ;
                   STRCPY(str, v->MPcon_vals[cfno]) ;
                   SPRINTF(v->con_names[cfno], "%1d: %s [%s]",
                           cfno, str, xv_get(X->CFpi_dtext, PANEL_VALUE)) ;

                   xv_destroy_safe(X->menus[(int) M_CON]) ;
                   create_menu(M_CON) ;
                   break ;
      case M_FUN : STRCPY(v->fun_vals[cfno],
                          convert((char *) xv_get(X->CFpi_vtext, PANEL_VALUE))) ;
                   SPRINTF(v->fun_names[cfno], "%1d: %s [%s]",
                           cfno, xv_get(X->CFpi_vtext, PANEL_VALUE),
                                 xv_get(X->CFpi_dtext, PANEL_VALUE)) ;
                   xv_destroy_safe(X->menus[(int) M_FUN]) ;
                   create_menu(M_FUN) ;
    }
  write_rcfile(X->CFtype, exists, cfno,
              (char *) xv_get(X->CFpi_vtext, PANEL_VALUE),
              (char *) xv_get(X->CFpi_dtext, PANEL_VALUE)) ;
}


/*ARGSUSED*/
static int
xview_error_proc(object, avlist)
Xv_object object ;
Attr_avlist avlist ;
{
  FPRINTF(stderr, "%s\n", xv_error_format(object, avlist)) ;
  if (!v->started)
    {
      xv_usage(vstrs[(int) V_CALCTOOL]) ;
      exit(1) ;
    }
  return(XV_OK) ;
}
