#ifndef lint
static  char sccsid[] = "@(#)xview.c 2.65 92/08/17 Copyright (c) Sun Microsystems Inc." ;
#endif

/*  Copyright (c) 1987, 1988, Sun Microsystems, Inc.  All Rights Reserved.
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

#include <unistd.h>
#include "meter.h"
#include "ds_popup.h"
#include "xdefs.h"

static unsigned short icon_image[] = {
#include "perfmeter.icon"
} ;

static unsigned short icon_mask_image[] = {
#include "perfmeter.mask.icon"
} ;

static unsigned short ricon_data[] = {    /* Icons for the meters. */
#include "rspeedometer.icon"
} ;

static unsigned short dead_data[] = {
#include "dead.icon"
} ;

static unsigned short sick_data[] = {
#include "sick.icon"
} ;

#define  METER_ITIMER_EXPIRED         (void) meter_itimer_expired
#define  NOTIFY_INTERPOSE_EVENT_FUNC  (void) notify_interpose_event_func
#define  XV_CREATE                    (void) xv_create
#define  XV_SET                       (void) xv_set

#define  DEFFONT  "fixed"         /* Default font name. */

extern char *hstr[] ;             /* Spot help messages. */
extern char *mess[] ;             /* Message strings. */
extern char *nstrs[] ;            /* Notice strings. */
extern char *perf_res[] ;         /* Perfmeter resource strings. */
extern char *pmenu_items[] ;      /* Property menu string values. */
extern char *pmenu_help[] ;       /* Frame menu help values. */
extern char *pstr[] ;             /* Property sheet strings. */
extern char *vstrs[] ;            /* Various strings. */
extern Vars v ;                   /* Perfmeter variables and options. */

extern Notify_value meter_itimer_expired P((Notify_client, int)) ;

#ifdef OW_I18N
XFontSet font_set ;
#endif /*OW_I18N*/

static Notify_value canvas_resize P((Canvas, int, int)) ;
static Notify_value icon_interpose P((Icon, Event *,
                                      Notify_arg, Notify_event_type)) ;
static Notify_value meter_event P((Xv_Window, Event *,
                                   Notify_arg, Notify_event_type)) ;
static Notify_value pm_props_apply_proc P((Panel_item, Event *)) ;
static Notify_value pm_props_default_proc P((Panel_item, Event *)) ;
static Notify_value pm_props_reset_proc P((Panel_item, Event *)) ;

static Xv_opaque do_menu P((Menu, Menu_item)) ;
static XRectangle compress_repaint P((Xv_Window, Xv_xrectlist *)) ;

static int item_label_width P((Panel_item)) ;

static void canvas_repaint P((Canvas, Xv_Window, Display *,
                              Xv_Window, Xv_xrectlist *)) ;
static void load_colors P(()) ;
static void pm_display_choice_proc P((Panel_item, int, Event *)) ;
static void pm_log_choice_proc P((Panel_item, int, Event *)) ;
static void pm_machine_choice_proc P((Panel_item, int, Event *)) ;
static void xerror_interpose P((Display *, XErrorEvent *)) ;

XVars X ;


void
adjust_frame_size()      /* Set perfmeter open frame dimensions. */
{

/*  To remain compatible with OW V2, if there was no initial size given,
 *  and there is only one graph being displayed, and we are monitoring a
 *  remote machine, then the height should be the same as if we were
 *  monitoring a local machine.
 *
 *  Similarily, if we are displaying horizontally.
 */

  switch (v->direction)
    {
      case HORIZONTAL : if (v->iwidth == -1)
                          v->iwidth = v->iconwidth * v->dlen ;
                        if (v->iheight == -1) v->iheight = v->iconheight ;
                        break ;
      case VERTICAL   : if (v->iwidth == -1) v->iwidth = v->iconwidth ;
                        if (v->iheight == -1)
                          {
                            v->iheight = v->iconheight * (v->dlen - 1) ;
                            if (v->remote && v->dlen > 1)
                              v->iheight += v->riconheight ;
                            else v->iheight += v->iconheight ;
                          }
    }

  if (v->dtype == DIAL) set_dial_dims(&v->iwidth, &v->iheight, v->dlen) ;
  XV_SET(X->frame,
         FRAME_SHOW_HEADER, v->istitle,
         XV_WIDTH,          v->iwidth,
         XV_HEIGHT,         v->iheight,
         0) ;
  set_dims(v->iwidth, v->iheight) ;
}


/*ARGSUSED*/
static void
canvas_repaint(canvas, pw, display, xid, xrects)
Canvas canvas ;             /* Canvas handle */
Xv_Window pw ;              /* Pixwin/Paint window */
Display *display ;          /* Server connection */
Xv_Window xid ;             /* X11 window handle */
Xv_xrectlist *xrects ;      /* Damage rectlist */
{
  static int wwidth = 0 ;
  int w ;
  XRectangle xr ;

/* If window width changes; repaint entire window. */

  if (!X->started) return ;
  X->repaint = TRUE ;        /* Ready to handle size hints now. */

/*  The window manager does not read the NormalHints property until the
 *  frame comes out of it's withdrawn state. So we set the initial minimal
 *  size hints here, the very first time through.
 */

  if (X->firstpaint == TRUE)
    { 
      X->firstpaint = FALSE ;
      set_frame_hints() ;
    }

  w = (int) xv_get(canvas, WIN_WIDTH) ;
  if (w != wwidth)
    {
      xrects = NULL ;
      wwidth = w ;
    }

  if (xrects)
    {
      xr = compress_repaint(xid, xrects) ;
      repaint_from_cache(xr.x, xr.y, xr.width, xr.height) ;
    }
  else meter_paint() ;
}


/*ARGSUSED*/
static Notify_value
canvas_resize(canvas, width, height)
Canvas canvas ;
int width, height ;
{
  Rect *r ;

  if (!X->started) return(NOTIFY_DONE) ;

  adjust_cache_size(width, height) ;
  r = (Rect *) xv_get(X->frame, FRAME_OPEN_RECT) ;
  v->winwidth  = r->r_width ;
  v->winheight = r->r_height ;
  if (v->dtype == GRAPH) set_dims(r->r_width, r->r_height) ;
  meter_paint() ;
  return(NOTIFY_DONE) ;
}


/*  Checks for font, width, height, scale, header, geometry, icon image
 *  and icon label. 
 */

void
check_args()     /* Check for font, size, label, scale and position. */
{
  char *tempstr ;

  if (defaults_exists("font.name", "Font.Name"))
    {
      tempstr = (char *) defaults_get_string("font.name",
                                             "Font.Name", DEFFONT) ;
      read_str(&v->fontname, tempstr) ;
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
    }
  if (defaults_exists("window.header", "Window.Header"))
    {
      tempstr = (char *) defaults_get_string("window.header",
                                             "Window.Header", "perfmeter") ;
      if (tempstr == NULL || *tempstr == '\0') tempstr = " " ;
      read_str(&v->titleline, tempstr) ;
      v->istitle = TRUE ;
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
          FPRINTF(stderr, mess[(int) M_ICON], tempstr) ;
          xv_usage(vstrs[(int) V_ILABEL]) ;
          exit(1) ;
        }
    }
  if (defaults_exists("icon.footer", "Icon.Footer"))
    {
      tempstr = (char *) defaults_get_string("icon.footer", "Icon.Footer",
                                             vstrs[(int) V_ILABEL]) ;
      if (tempstr && *tempstr == '\0') tempstr = NULL ;
      read_str(&v->iconlabel, tempstr) ;
    }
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


void
display_prompt(etype)
enum error_type etype ;
{
  Event ie ;

  switch ((int) etype)
    {
      case ENOTFOUND : notice_prompt(X->frame, &ie,
                                     NOTICE_MESSAGE_STRINGS,
                                       nstrs[(int) N_NOTFOUND],
                                       0,
                                     NOTICE_BUTTON_YES, nstrs[(int) N_CONT],
                                     0) ;
                       if (X->items != NULL)
                         XV_SET(X->items->machine_name,
                                PANEL_INACTIVE, TRUE,
                                0) ;
                       break ;
      case EBADLOG  : notice_prompt(X->frame, &ie,
                                    NOTICE_MESSAGE_STRINGS,
                                      nstrs[(int) N_BADLOG],
                                      0,
                                    NOTICE_BUTTON_YES, nstrs[(int) N_CONT],
                                    0) ;
                      if (X->items != NULL)
                        XV_SET(X->items->log_name, PANEL_INACTIVE, TRUE, 0) ;
    }

  if (v->curch != CHAR_MONTYPE && X->cur_item)
    XV_SET(X->cur_item, PANEL_NOTIFY_STATUS, XV_ERROR, 0) ;
}


/*ARGSUSED*/
static Xv_opaque
do_menu(menu, mi)
Menu menu ;
Menu_item mi ;
{
  int i, n ;
  int itrackval = 0 ;
  int olddlen = v->dlen ;

  n = (int) xv_get(mi, MENU_CLIENT_DATA) ;

  if (strcmp(vstrs[(int) V_PROPS], (char *) xv_get(mi, MENU_STRING)))
    {

/*  If there is one one dial/chart currently being displayed, then this new
 *  selection will replace it. If there is more than one, then the new entry
 *  is appended to the list (assuming it's not already there).
 */

      if (v->dlen == 1)
        {
          v->meters[v->visible].m_showing = 0 ;
          v->meters[n].m_showing = 1 ;
        }
      else v->meters[n].m_showing = 1 ;

      v->visible = n ;
      v->dlen = 0 ;
      for (i = MAXMETERS-1; i >= 0; i--)
        {
          itrackval = (itrackval << 1) + v->meters[i].m_showing ;
          if (v->meters[i].m_showing) v->dlen++ ;
        }
      if (olddlen != v->dlen)
        resize_display(v->dtype, olddlen, v->dlen,
                       v->direction, v->direction) ;
      if (X->pm_props_panel)  item_set_val(ITRACK, itrackval) ;
      set_frame_hints() ;
    }    
  else pm_create_props() ;
 
  meter_paint() ;
  return(mi) ;
}


void
draw_text(x, y, op, str)
int x, y ;
enum op_type op ;
char *str ;
{
  if (!X->started) return ;
  X->gc_val.foreground = X->foregnd ;
  X->gc_val.function   = X->opvals[(int) op] ;

#ifdef OW_I18N
  XChangeGC(X->dpy, X->gc, GCForeground | GCFunction, &X->gc_val) ;
  XmbDrawImageString(X->dpy, X->wid, font_set, X->gc, 
		     x, y + BORDER + X->ch_ascent, str, strlen(str)) ;
#else
  X->gc_val.font       = X->font->fid ;
  XChangeGC(X->dpy, X->gc, GCForeground | GCFont | GCFunction, &X->gc_val) ;
  XDrawImageString(X->dpy, X->wid, X->gc, x, y + BORDER + X->ch_ascent,
                   str, strlen(str)) ;
#endif /*OW_I18N*/
}


void
get_font(size)
int size ;
{
  char fname[40] ;    /* Used to construct the required font name. */
  int i ;

#ifdef OW_I18N
  Xv_font font;
  XFontSetExtents *font_extents;
#endif OW_I18N

  SPRINTF(fname, vstrs[(int) V_FNAME], size) ;
  if (v->fontname == NULL || !(X->font = XLoadQueryFont(X->dpy, v->fontname)))
    if (!(X->font = XLoadQueryFont(X->dpy, fname)))
      if (!(X->font = XLoadQueryFont(X->dpy, DEFFONT)))
        {
          FPRINTF(stderr, mess[(int) M_FONT]) ;
          exit(1) ;
        }

#ifdef OW_I18N
  if((font = (Xv_Font )xv_find(NULL, FONT,
			       FONT_FAMILY,    FONT_FAMILY_SANS_SERIF,
			       FONT_STYLE,     FONT_STYLE_NORMAL,
			       FONT_SCALE,     WIN_SCALE_SMALL,
			       0)) == 0)
    {
      FPRINTF(stderr, mess[(int) M_FONT]) ;
      exit(1) ;
    }
  else
    {
      font_set = (XFontSet) xv_get(font, FONT_SET_ID);
      font_extents = (XFontSetExtents *)XExtentsOfFontSet(font_set);
      v->charheight = font_extents->max_logical_extent.height + BORDER;
      v->charwidth  = font_extents->max_logical_extent.width;
      /* the max_logical_extent.y is the negative of the ascent */
      X->ch_ascent  = -(font_extents->max_logical_extent.y);
    }
#else
  v->charheight = X->font->max_bounds.ascent +
                  X->font->max_bounds.descent + BORDER ;
  v->charwidth  = X->font->max_bounds.rbearing - X->font->min_bounds.lbearing ;
  X->ch_ascent  = X->font->max_bounds.ascent ;
#endif OW_I18N

  for (i = 0; i < 127; i++)
    if (X->font->per_char == NULL) v->chw[i] = v->charwidth ;
    else                           v->chw[i] = X->font->per_char[i].width ;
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


char *
get_resource(rtype)      /* Get perfmeter resource from merged database. */
enum res_type rtype ;
{
  char cstr[MAXSTRING], nstr[MAXSTRING], str[MAXSTRING] ;
  char *str_type[20] ;
  XrmValue value ;

  STRCPY(str, perf_res[(int) rtype]) ;

  if (isupper(v->appname[0])) v->appname[0] = tolower(v->appname[0]) ;
  SPRINTF(nstr,  "%s.%s.%s", vstrs[(int) V_RESN], v->appname, str) ;

  if (islower(str[0]))        str[0]        = toupper(str[0]) ;
  if (islower(v->appname[0])) v->appname[0] = toupper(v->appname[0]) ;
  SPRINTF(cstr, "%s.%s.%s", vstrs[(int) V_RESC], v->appname, str) ;

  if (XrmGetResource(X->rDB, nstr, cstr, str_type, &value) == NULL)
    return((char *) NULL) ;
  else return(value.addr) ;
}


static Notify_value
icon_interpose(icon, event, arg, type)
Icon icon ;
Event *event ;
Notify_arg arg ;
Notify_event_type type ;
{
  Notify_value rc ;

  rc = notify_next_event_func(icon, (Notify_event) event, arg, type) ;
  if (!X->started) return(rc) ;
  if ((int) xv_get(X->frame, FRAME_CLOSED) == TRUE &&
      event_action(event) == WIN_REPAINT)
    {
      MEMSET((char *) v->save, 0, sizeof(int) * MAXMETERS * v->maxsave) ;
      set_timer(0) ;
    }
  return(rc) ;
}


char *MSGFILE_ERROR = "perfmeter.error";
char *MSGFILE_LABEL = "perfmeter.label";
char *MSGFILE_MESSAGE = "perfmeter.message";

/*ARGSUSED*/
void
init_binds(argc, argv)    /* to specify text domains */
int *argc ;
char *argv[] ;
{
  char bind_home[MAXPATHLEN] ;
 
  X = (XVars) LINT_CAST(calloc(1, sizeof(XObject))) ;
  X->props_item_key = xv_unique_key() ;
  X->firstpaint     = TRUE ;
  X->home           = getenv("HOME") ;
 
  xv_init(XV_INIT_ARGC_PTR_ARGV, argc, argv,
          XV_USE_LOCALE,         TRUE,
          XV_X_ERROR_PROC,       xerror_interpose,
          0) ;

  ds_expand_pathname("$OPENWINHOME/lib/locale", bind_home) ;
  bindtextdomain(MSGFILE_ERROR,   bind_home) ;
  bindtextdomain(MSGFILE_LABEL,   bind_home) ;
  bindtextdomain(MSGFILE_MESSAGE, bind_home) ;
}


static void
load_colors()      /* Create and load reve color map. */
{
  XColor ccol ;
  int i, numcolors ;

  if (v->iscolor)
    {
      numcolors = 0 ;
      for (i = 0; i < MAXMETERS+1; i++)
        {
          if (v->colstr[i] != NULL &&
              (XParseColor(X->dpy, DefaultColormap(X->dpy, X->screen),
                           v->colstr[i], &ccol) != 0))
            {
              if (XAllocColor(X->dpy,
                           DefaultColormap(X->dpy, X->screen), &ccol) == True)
                X->palette[numcolors++] = ccol.pixel ;
            }
          else X->palette[numcolors++] = X->foregnd ;
        }
      if (numcolors < MAXMETERS+1) v->iscolor = FALSE ;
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
make_canvas()
{
  char *tool_label ;

/* Set label on frame. We couldn't do this before we got the display. */

  if (v->titleline == NULL)
    {
      tool_label = calloc(1, (strlen(vstrs[(int) V_FLABEL]) +
                              strlen((char *) ds_relname()) +
                              strlen((char *) ds_hostname(X->dpy)) + 3)) ;
 
      SPRINTF(tool_label, "%s %s%s",
              vstrs[(int) V_FLABEL], ds_relname(), ds_hostname(X->dpy)) ;
    }
  else tool_label = v->titleline ;
 
  XV_SET(X->frame, XV_LABEL, tool_label, 0) ;
  FREE(tool_label) ;

  X->sv_icon_image = xv_create(XV_NULL,            SERVER_IMAGE,
                               SERVER_IMAGE_BITS,  icon_image,
                               SERVER_IMAGE_DEPTH, 1,
                               XV_WIDTH,           64,
                               XV_HEIGHT,          64,
                               0) ;

  X->sv_icon_mask_image = xv_create(XV_NULL,            SERVER_IMAGE,
                                    SERVER_IMAGE_BITS,  icon_mask_image,
                                    SERVER_IMAGE_DEPTH, 1,
                                    XV_WIDTH,           64,
                                    XV_HEIGHT,          64,
                                    0) ;

  X->meter_icon = xv_create(XV_NULL,         ICON,
                            ICON_IMAGE,      X->sv_icon_image,
                            ICON_MASK_IMAGE, X->sv_icon_mask_image,
                            XV_LABEL,        v->iconlabel,
                            ICON_TRANSPARENT, TRUE,
                            WIN_RETAINED,    TRUE,
                            0) ;
  NOTIFY_INTERPOSE_EVENT_FUNC(X->meter_icon, icon_interpose, 0) ;
  if (!v->hasicon) XV_SET(X->frame, FRAME_ICON, X->meter_icon, 0) ;

  X->canvas = (Canvas) xv_create(X->frame,              CANVAS,
                                 CANVAS_AUTO_EXPAND,    TRUE,
                                 CANVAS_AUTO_SHRINK,    TRUE,
                                 CANVAS_AUTO_CLEAR,     TRUE,
                                 CANVAS_RETAINED,       FALSE,
                                 CANVAS_X_PAINT_WINDOW, TRUE,
                                 CANVAS_REPAINT_PROC,   canvas_repaint,
                                 CANVAS_RESIZE_PROC,    canvas_resize,
                                 XV_HELP_DATA,          hstr[(int) H_MCANVAS],
                                 CANVAS_PAINTWINDOW_ATTRS,
                                   WIN_CONSUME_EVENTS,
                                     WIN_ASCII_EVENTS, WIN_MOUSE_BUTTONS,
                                     WIN_LEFT_KEYS, WIN_TOP_KEYS,
                                     WIN_RIGHT_KEYS,
                                     0,
                                   0,
                                 0) ;
  X->pw = canvas_paint_window(X->canvas) ;
  XV_SET(X->pw, WIN_CONSUME_X_EVENT_MASK, VisibilityChangeMask, 0) ;
  NOTIFY_INTERPOSE_EVENT_FUNC(X->pw, meter_event, 0) ;
}


/*ARGSUSED*/
void
make_frame(argc, argv)    /* Create perfmeter window. */
int argc ;
char *argv[] ;
{
  X->frame = xv_create(XV_NULL,           FRAME,
                       FRAME_NO_CONFIRM,  TRUE,
#ifdef OW_I18N
				WIN_USE_IM, FALSE,
#endif
                       XV_HELP_DATA,      hstr[(int) H_MFRAME],
                       0) ;
  if (X->frame == (Frame) NULL)

    {
      FPRINTF(stderr, mess[(int) M_FRAME], argv[0]) ;
      exit(1) ;
    }
  X->dpy = (Display *) xv_get(X->frame, XV_DISPLAY) ;
}


void
make_image(n, width, height, image)    /* Create a ropable image. */
enum image_type n ;
int width, height ;
unsigned short image[] ;
{
  Server_image temp ;

  temp = xv_create(XV_NULL,           SERVER_IMAGE,
                   XV_WIDTH,          width,
                   XV_HEIGHT,         height,
                   SERVER_IMAGE_BITS, image,
                   0) ;
  X->images[(int) n] = (int) xv_get(temp, XV_XID) ;
}


void
make_xlib_stuff()    /* Create Xlib objects for doing graphics. */
{
  Drawable xid ;

  xid = (Drawable) xv_get(X->frame, XV_XID) ;

  X->opvals[(int) GOR]  = GXor ;
  X->opvals[(int) GSRC] = GXcopy ;

  make_image(RSPEEDO, ICONWIDTH, ICONHEIGHT, ricon_data) ;
  make_image(DEAD,    ICONWIDTH, ICONHEIGHT, dead_data) ;
  make_image(SICK,    ICONWIDTH, ICONHEIGHT, sick_data) ;

  X->wid     = (Drawable) xv_get(X->pw,    XV_XID) ;
  v->iscolor = ((int)     xv_get(X->frame, WIN_DEPTH) > 1) ? 1 : 0 ;

  get_font(v->fontsize) ;           /* Open font at correct scale. */

  X->screen = DefaultScreen(X->dpy) ;
  X->cms = (Cms) xv_get(X->frame, WIN_CMS) ;
  X->foregnd = xv_get(X->cms, CMS_FOREGROUND_PIXEL) ;
  X->backgnd = xv_get(X->cms, CMS_BACKGROUND_PIXEL) ;
  X->gc_mask = GCForeground | GCBackground | GCGraphicsExposures ;
  X->gc_val.foreground = X->foregnd ;
  X->gc_val.background = X->backgnd ;
  X->gc_val.graphics_exposures = True ;
  X->gc = XCreateGC(X->dpy, xid, X->gc_mask, &X->gc_val) ;
  X->ropgc = XCreateGC(X->dpy, xid, X->gc_mask, &X->gc_val) ;
  XSetFillStyle(X->dpy, X->ropgc, FillOpaqueStippled) ;

  load_colors() ;                  /* Load the perfmeter colormap. */
  if (v->debug) XSynchronize(X->dpy, TRUE) ;
}


static Notify_value
meter_event(pw, event, arg, type)
Xv_Window pw ;
Event *event ;
Notify_arg arg ;
Notify_event_type type ;
{
  Notify_value value ;
  XEvent *xev ;
  int id ;

  value = notify_next_event_func(pw, (Notify_event) event, arg, type) ;
  if (!X->started) return(value) ;
  id = event_action(event) ;

  if (id == WIN_VISIBILITY_NOTIFY)
    {
      xev = (XEvent *) event_xevent(event) ;

           if (xev->xvisibility.state == VisibilityPartiallyObscured)
        XSetGraphicsExposures(X->dpy, X->gc, TRUE) ;
      else if (xev->xvisibility.state == VisibilityUnobscured)
        XSetGraphicsExposures(X->dpy, X->gc, FALSE) ;

      if (v->collect_data == FALSE)
        if (xev->xvisibility.state == VisibilityFullyObscured)
          {
            MEMSET((char *) v->save, 0, sizeof(int) * MAXMETERS * v->maxsave) ;
            set_timer(0) ;
          } 
        else
          {
            set_timer(v->sampletime) ;
            meter_paint() ;
          } 
    }
  else if (id == ACTION_OPEN)
    {
      set_timer(v->sampletime) ;
      meter_paint() ; 
    }
  else if (id == ACTION_CLOSE)
    {
      MEMSET((char *) v->save, 0, sizeof(int) * MAXMETERS * v->maxsave) ;
      set_timer(0) ;
    }
  else if ((id == ACTION_MENU) && (pw == X->pw))
    menu_show(X->pm_menu, pw, event, 0) ;

  if (event_is_ascii(event) && event_is_down(event)) do_char(id) ;
  else if (id == ACTION_PROPS) pm_create_props() ;
  return(value) ;
}


void
pm_create_frame_menu()     /* Create open window popup menu. */
{
  int i ;

  X->pm_menu = xv_create(XV_NULL,         MENU,
                         MENU_TITLE_ITEM, vstrs[(int) V_MTITLE],
                         0) ;

  for (i = 0; i < MAXMETERS; i++)
    XV_SET(X->pm_menu,
           MENU_APPEND_ITEM, xv_create(XV_NULL,          MENUITEM,
                                       MENU_STRING,      pmenu_items[i],
                                       MENU_ACTION_PROC, do_menu,
                                       MENU_CLIENT_DATA, i,
                                       XV_HELP_DATA,     pmenu_help[i],
                                       0),
           0) ;

  XV_SET(X->pm_menu,
         MENU_APPEND_ITEM, xv_create(XV_NULL,          MENUITEM,
                                     MENU_STRING,      vstrs[(int) V_PROPS],
                                     MENU_ACTION_PROC, do_menu,
                                     XV_HELP_DATA,     hstr[(int) H_PROPS],
                                     0),
         0) ;
}


static int
item_label_width(item)
Panel_item ;
{
  char *string ;
  Font_string_dims font_size ;
  Xv_Font font ;

  font   = (Xv_Font) xv_get(item, PANEL_LABEL_FONT) ;
  string = (char *)  xv_get(item, PANEL_LABEL_STRING) ;
  (void) xv_get(font, FONT_STRING_DIMS, string, &font_size) ;
  return(font_size.width) ;
}


void
pm_create_props()
{
  Rect *r, *sr ;
  int i, lw, rw, w, lx ;
  int itrackval = 0 ;
 
  if (X->pm_props_frame)
    {
      XV_SET(X->pm_props_frame, XV_SHOW, TRUE, 0) ;
      return ;
    }
 
  X->pm_props_frame = xv_create(X->frame,     FRAME_CMD,
#ifdef OW_I18N
						WIN_USE_IM, TRUE,
#endif
                                XV_LABEL,     pstr[(int) P_FRAME],
                                XV_SHOW,      FALSE,
                                XV_HELP_DATA, hstr[(int) H_PFRAME],
                                0) ;
 
  X->pm_props_panel = xv_get(X->pm_props_frame, FRAME_CMD_PANEL, 0) ;
                              
  X->items = (pm_propitems *) LINT_CAST(calloc(1, sizeof(pm_propitems))) ;

  XV_SET(X->pm_props_panel, XV_KEY_DATA, X->props_item_key, X->items, 0) ;
                              
  X->items->track_name = xv_create(X->pm_props_panel,  PANEL_MESSAGE,
            XV_Y,               xv_row(X->pm_props_panel, 0),
            PANEL_SHOW_ITEM,    TRUE,
            PANEL_LABEL_STRING, pstr[(int) P_MON],
            PANEL_LABEL_BOLD,   TRUE,
            XV_HELP_DATA,       hstr[(int) H_VCHOICE],
            0) ;

  X->items->dir_type = xv_create(X->pm_props_panel,  PANEL_CHOICE,
                         XV_Y,                 xv_row(X->pm_props_panel, 2),
                         PANEL_SHOW_ITEM,      TRUE,
                         XV_HELP_DATA,         hstr[(int) H_DIRCHOICE],
                         PANEL_LABEL_STRING,   pstr[(int) P_DIR],
                         PANEL_CHOICE_STRINGS,
                           pstr[(int) P_HORIZ],
                           pstr[(int) P_VERT],
                         0,
                         PANEL_VALUE,          (int) v->direction,
                         0) ;

  X->items->disp_type = xv_create(X->pm_props_panel, PANEL_CHOICE,
                          XV_Y,                  xv_row(X->pm_props_panel, 3),
                          PANEL_SHOW_ITEM,       TRUE,
                          XV_HELP_DATA,          hstr[(int) H_DISPCHOICE],
                          PANEL_LABEL_STRING,    pstr[(int) P_DISP],
                          PANEL_CHOICE_STRINGS,
                            pstr[(int) P_DIAL],
                            pstr[(int) P_GRAPH],
                          0,
                          PANEL_NOTIFY_PROC,     pm_display_choice_proc,
                          PANEL_VALUE,           (int) v->dtype,
                          0) ;

  X->items->machine = xv_create(X->pm_props_panel, PANEL_CHOICE,
                        XV_Y,               xv_row(X->pm_props_panel, 4),
                        PANEL_SHOW_ITEM,    TRUE,
                        XV_HELP_DATA,       hstr[(int) H_RCHOICE],
                        PANEL_LABEL_STRING, pstr[(int) P_MACH],
                        PANEL_CHOICE_STRINGS,
                          pstr[(int) P_LOCAL],
                          pstr[(int) P_REMOTE],
                        0,
                        PANEL_NOTIFY_PROC,  pm_machine_choice_proc,
                        0) ;

  X->items->sampletime = xv_create(X->pm_props_panel, PANEL_NUMERIC_TEXT,
                          XV_Y,               xv_row(X->pm_props_panel, 5),
                          PANEL_SHOW_ITEM,    TRUE,
                          PANEL_VALUE,        v->sampletime,
                          PANEL_MAX_VALUE,            MAXSAMPLETIME,
                          PANEL_MIN_VALUE,            1,
                          PANEL_VALUE_DISPLAY_LENGTH, 4,
                          PANEL_VALUE_STORED_LENGTH,  4,
                          PANEL_LABEL_STRING, pstr[(int) P_STIME],
                          XV_HELP_DATA,       hstr[(int) H_SLEN],
                          0) ;

  X->items->hour_hand = xv_create(X->pm_props_panel, PANEL_NUMERIC_TEXT,
                       XV_Y,          xv_row(X->pm_props_panel, 6),
                       PANEL_SHOW_ITEM,            TRUE,
                       PANEL_VALUE,                v->hourhandintv,
                       PANEL_MAX_VALUE,            MAXINTERVAL,
                       PANEL_MIN_VALUE,            1,
                       PANEL_VALUE_DISPLAY_LENGTH, 4,
                       PANEL_VALUE_STORED_LENGTH,  4,
                       PANEL_LABEL_STRING,         pstr[(int) P_HRHAND],
                       XV_HELP_DATA,               hstr[(int) H_HRHAND],
                       0) ;

  X->items->minute_hand = xv_create(X->pm_props_panel, PANEL_NUMERIC_TEXT,
                         XV_Y,          xv_row(X->pm_props_panel, 7),
                         PANEL_SHOW_ITEM,            TRUE,
                         PANEL_VALUE,                v->minutehandintv,
                         PANEL_MAX_VALUE,            MAXINTERVAL,
                         PANEL_MIN_VALUE,            1,
                         PANEL_VALUE_DISPLAY_LENGTH, 4,
                         PANEL_VALUE_STORED_LENGTH,  4,
                         PANEL_LABEL_STRING,         pstr[(int) P_MINHAND],
                         XV_HELP_DATA,               hstr[(int) H_MINHAND],
                         0) ;

  (void) ds_justify_items(X->pm_props_panel, FALSE) ;

  for (i = MAXMETERS-1; i >= 0; i--)
    itrackval = (itrackval << 1) + v->meters[i].m_showing ;

  X->items->track_type = xv_create(X->pm_props_panel, PANEL_TOGGLE,
                                   PANEL_LAYOUT,      PANEL_VERTICAL,
                                   XV_Y,         xv_row(X->pm_props_panel, 0),
                                   XV_HELP_DATA, hstr[(int) H_VCHOICE],
                                   PANEL_SHOW_ITEM, TRUE,
                                   PANEL_CHOICE_STRINGS,
                                     pstr[(int) P_CPU],
                                     pstr[(int) P_PKTS],
                                     pstr[(int) P_PAGE],
                                     pstr[(int) P_SWAP],
                                     pstr[(int) P_INTR],
                                     pstr[(int) P_DISK],
                                     pstr[(int) P_CNTXT],
                                     pstr[(int) P_LOAD],
                                     pstr[(int) P_COLL],
                                     pstr[(int) P_ERR],
                                     0,
                                   PANEL_VALUE, itrackval,
                                   PANEL_CHOICE_NROWS, 2,
                                   0) ;

  r = (Rect *) xv_get(X->items->track_name, PANEL_ITEM_RECT) ;
  XV_SET(X->items->track_type,
         XV_X, (int) (r->r_left + r->r_width + SMALL_POFFSET),
         0) ;

  X->items->stime_secs = xv_create(X->pm_props_panel,  PANEL_MESSAGE,
            PANEL_LABEL_BOLD,   FALSE,
            PANEL_SHOW_ITEM,    TRUE,
            XV_Y,               xv_row(X->pm_props_panel, 5),
            PANEL_LABEL_STRING, pstr[(int) P_SECS],
            XV_HELP_DATA,       hstr[(int) H_SLEN],
            0) ;
  r = (Rect *) xv_get(X->items->sampletime, PANEL_ITEM_RECT) ;
  XV_SET(X->items->stime_secs,
         XV_X, (int) (r->r_left + r->r_width + SMALL_POFFSET),
         0) ;

  X->items->htime_secs = xv_create(X->pm_props_panel,  PANEL_MESSAGE,
            PANEL_LABEL_BOLD,   FALSE,
            PANEL_SHOW_ITEM,    TRUE,
            XV_Y,               xv_row(X->pm_props_panel, 6),
            PANEL_LABEL_STRING, pstr[(int) P_SECS],
            XV_HELP_DATA,       hstr[(int) H_HRHAND],
            0) ;
  r = (Rect *) xv_get(X->items->hour_hand, PANEL_ITEM_RECT) ;
  XV_SET(X->items->htime_secs,
         XV_X, (int) (r->r_left + r->r_width + SMALL_POFFSET),
         0) ;

  X->items->mtime_secs = xv_create(X->pm_props_panel,  PANEL_MESSAGE,
            PANEL_LABEL_BOLD,   FALSE,
            PANEL_SHOW_ITEM,    TRUE,
            XV_Y,               xv_row(X->pm_props_panel, 7),
            PANEL_LABEL_STRING, pstr[(int) P_SECS],
            XV_HELP_DATA,       hstr[(int) H_MINHAND],
            0) ;
  r = (Rect *) xv_get(X->items->minute_hand, PANEL_ITEM_RECT) ;
  XV_SET(X->items->mtime_secs,
         XV_X, (int) (r->r_left + r->r_width + SMALL_POFFSET),
         0) ;

/*  Layout the four panel items on the right hand side of the property sheet.
 *  Work out the width of the longest panel "item" on the left side of the
 *  property sheet. Create the right hand property items, with correct row
 *  values. Work out the length of the longest label for the right hand items.
 *  Position right items appropriately.
 */

  lw = 0 ;
  r = (Rect *) xv_get(X->items->dir_type, PANEL_ITEM_RECT) ;
  if (r->r_width > lw)
    {
      lx = r->r_left ;
      lw = r->r_width ;
    }

  r = (Rect *) xv_get(X->items->disp_type, PANEL_ITEM_RECT) ;
  if (r->r_width > lw)
    {
      lx = r->r_left ;
      lw = r->r_width ;
    }

  r = (Rect *) xv_get(X->items->machine, PANEL_ITEM_RECT) ; 
  if (r->r_width > lw)
    {
      lx = r->r_left ;
      lw = r->r_width ;
    }

  r  = (Rect *) xv_get(X->items->sampletime, PANEL_ITEM_RECT) ;
  sr = (Rect *) xv_get(X->items->stime_secs, PANEL_ITEM_RECT) ;
  if ((r->r_width + sr->r_width) > lw)
    {
      lx = r->r_left ;
      lw = r->r_width + sr->r_width ;
    }

  r  = (Rect *) xv_get(X->items->sampletime, PANEL_ITEM_RECT) ;  
  sr = (Rect *) xv_get(X->items->htime_secs, PANEL_ITEM_RECT) ;
  if ((r->r_width + sr->r_width) > lw)
    {
      lx = r->r_left ;
      lw = r->r_width + sr->r_width ; 
    }

  r  = (Rect *) xv_get(X->items->sampletime, PANEL_ITEM_RECT) ;  
  sr = (Rect *) xv_get(X->items->mtime_secs, PANEL_ITEM_RECT) ;
  if ((r->r_width + sr->r_width) > lw)
    {
      lx = r->r_left ;
      lw = r->r_width + sr->r_width ; 
    }

  X->items->graph_type = xv_create(X->pm_props_panel,  PANEL_CHOICE,
                       XV_Y,          xv_row(X->pm_props_panel, 3),
                       PANEL_SHOW_ITEM,      TRUE,
                       XV_HELP_DATA,         hstr[(int) H_GCHOICE],
                       PANEL_LABEL_STRING,   pstr[(int) P_GTYPE],
                       PANEL_CHOICE_STRINGS,
                         pstr[(int) P_LINE],
                         pstr[(int) P_SOLID],
                       0,
                       PANEL_VALUE,         (int) v->solid_graph,
                       0) ;
   
  X->items->machine_name = xv_create(X->pm_props_panel, PANEL_TEXT,
                        XV_Y, xv_row(X->pm_props_panel, 4),
                        PANEL_VALUE_DISPLAY_LENGTH, 14,
                        PANEL_VALUE_STORED_LENGTH,  80,
                        PANEL_LABEL_STRING,         pstr[(int) P_MNAME],
                        XV_HELP_DATA,               hstr[(int) H_MNAME],
                        0) ;

  X->items->do_log = xv_create(X->pm_props_panel,    PANEL_CHECK_BOX,
                      XV_Y,          xv_row(X->pm_props_panel, 6),
                      PANEL_SHOW_ITEM,      TRUE,
                      XV_HELP_DATA,         hstr[(int) H_DOLOG],
                      PANEL_LABEL_STRING,   pstr[(int) P_DOLOG],
                      PANEL_NOTIFY_PROC,    pm_log_choice_proc,
                      0) ;

  X->items->log_name = xv_create(X->pm_props_panel, PANEL_TEXT,
                        XV_Y,          xv_row(X->pm_props_panel, 7),
                        PANEL_VALUE_DISPLAY_LENGTH, 14,
                        PANEL_VALUE_STORED_LENGTH,  MAXPATHLEN,
                        PANEL_LABEL_STRING,         pstr[(int) P_LNAME],
                        XV_HELP_DATA,               hstr[(int) H_LNAME],
                        0) ;

  rw = 0 ;
  if ((w = item_label_width(X->items->graph_type))   > rw) rw = w ;
  if ((w = item_label_width(X->items->machine_name)) > rw) rw = w ;
  if ((w = item_label_width(X->items->do_log))       > rw) rw = w ;
  if ((w = item_label_width(X->items->log_name))     > rw) rw = w ;

  XV_SET(X->items->graph_type,
         PANEL_VALUE_X, lx + lw + LARGE_POFFSET + rw,
         0) ;
  XV_SET(X->items->machine_name,
         PANEL_VALUE_X, lx + lw + LARGE_POFFSET + rw,
         0) ;
  XV_SET(X->items->do_log,
         PANEL_VALUE_X, lx + lw + LARGE_POFFSET + rw,
         0) ;
  XV_SET(X->items->log_name,
         PANEL_VALUE_X, lx + lw + LARGE_POFFSET + rw,
         0) ; 

  X->items->apply_but = xv_create(X->pm_props_panel,  PANEL_BUTTON,
		  XV_X, xv_col(X->pm_props_panel, 0),
		  XV_Y, xv_row(X->pm_props_panel, 8),
            PANEL_NOTIFY_PROC,  pm_props_apply_proc,
            PANEL_LABEL_STRING, pstr[(int) P_APPLY],
            XV_HELP_DATA,       hstr[(int) H_APPLY],
            0) ;

  X->items->def_but = xv_create(X->pm_props_panel,  PANEL_BUTTON,
            PANEL_NOTIFY_PROC,  pm_props_default_proc,
            PANEL_LABEL_STRING, pstr[(int) P_DEFS],
            XV_HELP_DATA,       hstr[(int) H_DEFS],
            0) ;

  X->items->reset_but = xv_create(X->pm_props_panel,  PANEL_BUTTON,
            PANEL_NOTIFY_PROC,  pm_props_reset_proc,
            PANEL_LABEL_STRING, pstr[(int) P_RESET],
            XV_HELP_DATA,       hstr[(int) H_RESET],
            0) ;

  v->isprops = TRUE ;
  pm_display_and_locate_props() ;

  (void) ds_center_items(X->pm_props_panel, 8, X->items->apply_but,
                         X->items->def_but, X->items->reset_but, NULL) ;
  ds_position_popup(X->frame, X->pm_props_frame, DS_POPUP_LOR) ;
  if (X->started) XV_SET(X->pm_props_frame, XV_SHOW, TRUE, 0) ;
}


void
pm_display_and_locate_props()
{
  int i ;
  int itrackval = 0 ;

  for (i = MAXMETERS-1; i >= 0; i--)
    itrackval = (itrackval << 1) + v->meters[i].m_showing ;
  item_set_val(ITRACK, itrackval) ;

  item_set_val(IMACH, v->remote) ;
  XV_SET(X->items->machine_name,
         PANEL_INACTIVE, !v->remote,
         PANEL_VALUE,     v->hostname,
         0) ;
 
  item_set_val(ILOG, v->save_log) ;
  XV_SET(X->items->log_name, PANEL_INACTIVE, !v->save_log, 0) ;
  if (v->sname != NULL)
    XV_SET(X->items->log_name, PANEL_VALUE, v->sname, 0) ;

  item_set_val(IDIR,   (int) v->direction) ;
  item_set_val(ITYPE,  (int) v->dtype) ;
  item_set_val(IGRAPH, (int) v->solid_graph) ;
  XV_SET(X->items->graph_type,
         PANEL_INACTIVE, !xv_get(X->items->disp_type, PANEL_VALUE),
         0) ;

  item_set_val(ISTIME, v->sampletime) ;
  item_set_val(IHHAND, v->hourhandintv) ;
  item_set_val(IMHAND, v->minutehandintv) ; 
  window_fit(X->pm_props_panel) ;
  window_fit(X->pm_props_frame) ;
}


/*ARGSUSED*/
static void
pm_display_choice_proc(panel_item, value, event)
Panel_item  panel_item ;
int value ;
Event *event ;
{
  XV_SET(X->items->graph_type, PANEL_INACTIVE, !value, 0) ;
}


/*ARGSUSED*/
static void
pm_log_choice_proc(panel_item, value, event)
Panel_item panel_item ;
int value ;
Event *event ;
{
  XV_SET(X->items->log_name, PANEL_INACTIVE, !value, 0) ;
  if (value)
    XV_SET(X->pm_props_panel, PANEL_CARET_ITEM, X->items->log_name, 0) ;
}


/*ARGSUSED*/
static void
pm_machine_choice_proc(panel_item, value, event)
Panel_item  panel_item ;
int value ;
Event *event ;
{
  XV_SET(X->items->machine_name, PANEL_INACTIVE, !value, 0) ;
  if (value)
    XV_SET(X->pm_props_panel, PANEL_CARET_ITEM, X->items->machine_name, 0) ;
}


/*ARGSUSED*/
static Notify_value
pm_props_apply_proc(item, event)
Panel_item item ;
Event *event ;
{  
  X->cur_item = item ;
  set_prop_vals(item_get_str(IMACHNAME), v->dtype, v->direction,
                v->dlen, v->remote, v->width) ;
  return(NOTIFY_DONE) ;
}


/*ARGSUSED*/
static Notify_value
pm_props_default_proc(item, event)
Panel_item item ;
Event *event ;
{
  pm_props_apply_proc(item, event) ;
  write_resources() ;
  return(NOTIFY_DONE) ;
}


/*ARGSUSED*/
static Notify_value
pm_props_reset_proc(item, event)
Panel_item item ;
Event *event ;
{
  pm_display_and_locate_props() ;
  XV_SET(item, PANEL_NOTIFY_STATUS, XV_ERROR, 0) ;
  return(NOTIFY_DONE) ;
}


void
put_resource(rtype, value)  /* Put perfmeter resource into deskset database. */
enum res_type rtype ;
char *value ;
{
  char resource[MAXSTRING] ;

  if (isupper(v->appname[0])) v->appname[0] = tolower(v->appname[0]) ;
  SPRINTF(resource, "%s.%s.%s",
          vstrs[(int) V_RESN], v->appname, perf_res[(int) rtype]) ;
  XrmPutStringResource(&X->desksetDB, resource, value) ;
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


/* Resize area based on old and new sizes, and old and new direction. */

void
resize_display(area, oldlen, newlen, olddir, newdir)
enum area_type area ;
int oldlen, newlen ;
enum direction_type olddir, newdir ;
{
  int h, temp, w ;
  Rect *r ;

  r = (Rect *) xv_get(X->frame, FRAME_OPEN_RECT) ;
  switch (area)
    {
      case DIAL  : set_dial_dims(&w, &h, newlen) ;
                   r->r_width = w ;
                   r->r_height = h ;
                   break ;

      case GRAPH : if (oldlen == newlen)
                     {
                       if (olddir != newdir)
                         {
                           temp      = v->width ;
                           v->width  = v->height ;
                           v->height = temp ;
                         }
                       if (newdir == HORIZONTAL)
                         {
                           r->r_width = (v->width * newlen) +
                                        (GRAPHGAP * (newlen-1)) +
                                        2 * BORDER + 1 ;
                           r->r_height = v->height + v->charheight +
                                         2*BORDER + 1 ;
                           if (v->remote) r->r_height += v->charheight ;
                         }
                       else
                         {
                           r->r_width = v->width + 2*BORDER + 1 ;
                           r->r_height = (v->height + v->charheight) * newlen +
                                         2*BORDER + 1 ;
                           if (v->remote) r->r_height += v->charheight ;
                         }
                     }
                   else
                     {
                       if (olddir != newdir)
                         {
                           temp         = v->winwidth ;
                           v->winwidth  = v->winheight ;
                           v->winheight = temp ;
                         }
                       if (newdir == HORIZONTAL)
                         {
                           w = v->winwidth - 2*BORDER - 1 ;
                           w -= (GRAPHGAP * (oldlen - 1)) ;
                           w /= oldlen ;
                           r->r_width = (w * newlen) +
                                        (GRAPHGAP * (newlen - 1)) +
                                         2*BORDER + 1 ;
                           r->r_height = v->winheight ;
                         }
                       else
                         {
                           r->r_width = v->winwidth ;
                           h = v->winheight - 2*BORDER - 1 ;
                           h -= v->charheight * oldlen ;
                           if (v->remote) h -= v->charheight ;
                           h /= oldlen ;
                           r->r_height = (h + v->charheight) * newlen +
                                          2*BORDER + 1 ;
                         }
                     }
    }
  XV_SET(X->frame, FRAME_OPEN_RECT, r, 0) ;
}


void
save_cmdline(argc, argv)
int argc ;
char *argv[] ;
{
  XV_SET(X->frame, FRAME_WM_COMMAND_ARGC_ARGV, argc, argv, 0) ;
}


void
set_frame_hints()     /* Setup minimum and maximum frame size hints. */
{
  long supplied ;
  Window w ;
  XSizeHints h ;

  if (X->repaint == FALSE) return ;   /* Is the poor window withdrawn? */

  w = (Window) xv_get(X->frame, XV_XID) ;
  XGetWMNormalHints(X->dpy, w, &h, &supplied) ;
  if (v->dtype == DIAL)
    {
      h.flags |= PMinSize ;
      h.flags |= PMaxSize ;
      h.min_width = ((v->direction == HORIZONTAL) ? v->dlen : 1) ;
      h.min_width *= ICONWIDTH ;

      h.min_height = ((v->direction == HORIZONTAL) ? 1 : v->dlen) ;
      h.min_height *= ICONHEIGHT ;
      h.min_height += (((v->direction == HORIZONTAL) ? 1 : v->dlen) *
                         v->charheight) ;
      if (v->remote) h.min_height += v->charheight ;
      h.max_width  = h.min_width ;
      h.max_height = h.min_height ;
    }
  else
    {
      h.flags &= ~(PMinSize) ;          /* Ignore these hints. */
      h.flags &= ~(PMaxSize) ;
    }

  XSetWMNormalHints(X->dpy, w, &h) ;
}


void
start_events()      /* Assign event handlers to the two drawing surfaces. */
{
  NOTIFY_INTERPOSE_EVENT_FUNC((Notify_client) X->frame,
                              meter_event, NOTIFY_SAFE) ;
}


void
start_tool()       /* Set itimer event handler and show window. */
{
  METER_ITIMER_EXPIRED((Notify_client) &X->meter_client, ITIMER_REAL) ;
  X->started = 1 ;
  xv_main_loop(X->frame) ;

  while (v->want_redisplay)
    {
      v->want_redisplay = 0 ;
      meter_paint() ;
      notify_start() ;
    }
}


static void
xerror_interpose(display, error)
Display *display ;
XErrorEvent *error ;
{
  char msg[80] ;

  XGetErrorText(display, error->error_code, msg, 80) ;
  FPRINTF(stderr, DGET("\nX Error (intercepted): %s\n"), msg) ;
  FPRINTF(stderr, DGET("Major Request Code   : %d\n"),   error->request_code) ;
  FPRINTF(stderr, DGET("Minor Request Code   : %d\n"),   error->minor_code) ;
  FPRINTF(stderr, DGET("Resource ID (XID)    : %u\n"),   error->resourceid) ;
  FPRINTF(stderr, DGET("Error Serial Number  : %u\n"),   error->serial) ;
  abort() ;
}


char *
xv_item_get_str(itype)      /* Get property item string value. */
enum item_type itype ;
{
  switch (itype)
    {
      case IMACHNAME : return((char *)
                              xv_get(X->items->machine_name, PANEL_VALUE)) ;
      case ILOGNAME  : return((char *)
                              xv_get(X->items->log_name,     PANEL_VALUE)) ;
    }
/*NOTREACHED*/
}


int
xv_item_get_val(itype)    /* Get property item integer value. */
enum item_type itype ;
{
  switch (itype)
    {
      case ITRACK  : return((int) xv_get(X->items->track_type,  PANEL_VALUE)) ;
      case IDIR    : return((int) xv_get(X->items->dir_type,    PANEL_VALUE)) ;
      case ITYPE   : return((int) xv_get(X->items->disp_type,   PANEL_VALUE)) ;
      case IGRAPH  : return((int) xv_get(X->items->graph_type,  PANEL_VALUE)) ;
      case IMACH   : return((int) xv_get(X->items->machine,     PANEL_VALUE)) ;
      case ISTIME  : return((int) xv_get(X->items->sampletime,  PANEL_VALUE)) ;
      case IHHAND  : return((int) xv_get(X->items->hour_hand,   PANEL_VALUE)) ;
      case ILOG    : return((int) xv_get(X->items->do_log,      PANEL_VALUE)) ;
      case IMHAND  : return((int) xv_get(X->items->minute_hand, PANEL_VALUE)) ;
    }
/*NOTREACHED*/
}


void
xv_item_set_val(itype, value)    /* Set property item integer value. */
enum item_type itype ;
int value ;
{
  switch (itype)
    {
      case ITRACK : XV_SET(X->items->track_type,  PANEL_VALUE, value, 0) ;
                    break ;
      case IDIR   : XV_SET(X->items->dir_type,    PANEL_VALUE, value, 0) ;
                    break ;
      case ITYPE  : XV_SET(X->items->disp_type,   PANEL_VALUE, value, 0) ;
                    break ;
      case IGRAPH : XV_SET(X->items->graph_type,  PANEL_VALUE, value, 0) ;
                    break ;
      case IMACH  : XV_SET(X->items->machine,     PANEL_VALUE, value, 0) ;
                    break ;
      case ISTIME : XV_SET(X->items->sampletime,  PANEL_VALUE, value, 0) ;
                    break ;
      case IHHAND : XV_SET(X->items->hour_hand,   PANEL_VALUE, value, 0) ;
                    break ;
      case ILOG   : XV_SET(X->items->do_log,      PANEL_VALUE, value, 0) ;
                    break ;
      case IMHAND : XV_SET(X->items->minute_hand, PANEL_VALUE, value, 0) ;
    }
}
