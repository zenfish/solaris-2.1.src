#ifndef lint
static char sccsid[]="@(#)xview.c	2.81 23 Mar 1992 Copyright 1988-1990 Sun Microsystem, Inc.";
#endif

/*
 *  The DeskSet clock    (graphics dependent routines).
 *
 *  Copyright (c) 1988-1990  Sun Microsystems, Inc.  
 *  All Rights Reserved.
 *
 *  Sun considers its source code as an unpublished, proprietary
 *  trade secret, and it is available only under strict license
 *  provisions.  This copyright notice is placed here only to protect
 *  Sun in the event the source is deemed a published work.  Dissassembly,
 *  decompilation, or other means of reducing the object code to human
 *  readable form is prohibited by the license agreement under which
 *  this code is provided to the user or company in posesion of this copy.
 *
 *  RESTRICTED RIGHTS LEGEND:  Use, duplication, or disclosure by the
 *  Government is subject to restrictions as set forth in subparagraph
 *  (c)(1)(ii) of the Rights in Technical Data and Computer Software
 *  clause at DFARS 52.227-7013 and in similar clauses in the FAR and
 *  NASA FAR Supplement.
 */

#include <stdio.h>
#include <unistd.h>
#include <sys/param.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <dirent.h>
#include <tzfile.h>
#include <sys/time.h>
#include <sys/wait.h>
#include "clock.h"
#include "xdefs.h"
#include "ds_popup.h"

#define  NOTIFY_INTERPOSE_EVENT_FUNC  (void) notify_interpose_event_func
#define  NOTIFY_SET_ITIMER_FUNC       (void) notify_set_itimer_func
#define  NOTIFY_SET_SIGNAL_CHECK      (void) notify_set_signal_check
#define  NOTIFY_SET_WAIT3_FUNC        (void) notify_set_wait3_func
#define  XV_CREATE                    (void) xv_create
#define  XV_DESTROY                   (void) xv_destroy
#define  XV_GET                       (void) xv_get
#define  XV_SET                       (void) xv_set

#define  WORKSPACE_CLASS_RES  "OpenWindows.WorkspaceColor"
#define  WORKSPACE_RES        "openwindows.workspacecolor"

#define  DEFFONT              "fixed"

static unsigned short icon_data[] = {
#include "clock.icon"
} ;
 
static unsigned short icon_rom_data[] = {
#include "clock.rom.icon"
} ;

static unsigned short gray_data[] = {
  0xAAAA, 0x5555, 0xAAAA, 0x5555, 0xAAAA, 0x5555, 0xAAAA, 0x5555,
  0xAAAA, 0x5555, 0xAAAA, 0x5555, 0xAAAA, 0x5555, 0xAAAA, 0x5555
} ;

Server_image gray_patch ;

static void clock_repaint_proc P((Canvas, Xv_Window, Display *,
                                  Xv_Window, Xv_xrectlist *)) ;
static void init_point P((XPoint *, int, int)) ;
static void menu_choose P((Menu, Menu_item)) ;
static void show_props P((Menu, Menu_item)) ;
static void stopwatch_proc P((Panel_item, int, Event *)) ;
static void timezone_choice_proc P((Panel_item, int, Event *)) ;
static void xerror_interpose P((Display *, XErrorEvent *)) ;

static Menu gen_tzmenu P((char *)) ;
static Server_image make_image P((enum sv_type, int, int)) ;

static Notify_value canvas_interpose P((Xv_Window, Event *,
                                        Notify_arg, Notify_event_type)) ;
static Notify_value clock_apply P((Panel_item, Event *)) ;
static Notify_value clock_defaults P((Panel_item, Event *)) ;
static Notify_value clock_reset P((Panel_item , Event *)) ;
static Notify_value clock_resize_proc P((Canvas, int, int)) ;
static Notify_value frame_interpose P((Frame, Event *,
                                       Notify_arg, Notify_event_type)) ;
static Notify_value icon_interpose P((Icon, Event *,
                                      Notify_arg, Notify_event_type)) ;
static Notify_value wait3_handler P((Notify_client, int,
#ifdef SVR4
                                     int *,
#else
                                     union wait *,
#endif /*SVR4*/
                                     struct rusage *)) ;

extern Notify_value timer_expired P((Notify_value, int)) ;

XPoint partA[4] = { {  1,  0 }, {  3,  2 }, { 15,  2 }, { 17,  0 } } ;
XPoint partB[4] = { {  0,  0 }, {  2,  2 }, {  2, 10 }, {  0, 12 } } ;
XPoint partC[4] = { { 18,  0 }, { 16,  2 }, { 16, 10 }, { 18, 12 } } ;
XPoint partD[4] = { {  0, 12 }, {  2, 14 }, {  2, 22 }, {  0, 24 } } ;
XPoint partE[4] = { { 18, 12 }, { 16, 14 }, { 16, 22 }, { 18, 24 } } ;
XPoint partF[4] = { {  1, 24 }, {  3, 22 }, { 15, 22 }, { 17, 24 } } ;
XPoint partG[4] = { { 12,  0 }, { 10,  2 }, { 10, 10 }, { 12, 12 } } ;
XPoint partH[4] = { { 12, 12 }, { 10, 14 }, { 10, 22 }, { 12, 24 } } ;
XPoint partI[4] = { {  0,  0 }, {  2,  2 }, { 15,  2 }, { 17,  0 } } ;
XPoint partJ[4] = { {  1, 24 }, {  3, 22 }, { 16, 22 }, { 18, 24 } } ;
XPoint partK[4] = { {  0, 24 }, {  2, 22 }, { 15, 22 }, { 17, 24 } } ;
XPoint partL[4] = { {  1,  0 }, {  3,  2 }, { 16,  2 }, { 18,  0 } } ;
XPoint partM[4] = { { 10,  6 }, { 12,  8 }, { 10, 10 }, {  8,  8 } } ;
XPoint partN[4] = { { 10, 14 }, { 12, 16 }, { 10, 18 }, {  8, 16 } } ;
XPoint partO[6] = { {  1, 12 }, {  2, 11 }, { 16, 11 }, { 17, 12 },
                    { 16, 13 }, {  2, 13 } } ;

XPoint *defaultFont[] = {
  partA, partB, partC, partD, partE, partF, partG, partH,
  partI, partJ, partK, partL, partM, partN, partO
} ;

ClockXlib cX ;

extern Clock clk ;
extern Options options ;
extern ClockDisplay display ;

extern int Sfsize[] ;              /* Sizes for seconds font at each scale. */
extern int DTfsize[] ;             /* Sizes for date/timezone font. */
extern int numpos[] ;
extern int numvals[] ;
extern int scaleH[] ;

extern char *clk_res[] ;           /* Valid clock resource strings. */
extern char *hstr[] ;              /* Help messages. */
extern char *mess[] ;              /* Messages. */
extern char *pstr[] ;              /* Property sheet strings. */
extern char *vstrs[] ;             /* Various. */


void
beep()
{
  XBell(cX->dpy, 0) ;
}


void
build_numbers(width, height)
int width, height ;
{
  int i, j, n ;

  XSetFunction(cX->dpy, cX->svgc, GXclear) ;
  for (i = 0; i < MAXIMAGES; i++)
    {
      if (cX->images[i] != NULL) XV_DESTROY(cX->images[i]) ;
      cX->images[i] = (Server_image) xv_create(XV_NULL, SERVER_IMAGE,
                                              XV_WIDTH,           width,
                                              XV_HEIGHT,          height,
                                              SERVER_IMAGE_DEPTH, 1,
                                              0) ;
      cX->ixid[i] = (Drawable) xv_get(cX->images[i], XV_XID) ;
      XCopyArea(cX->dpy, cX->ixid[i], cX->ixid[i], cX->svgc,
                0, 0, width, height, 0, 0) ;
    }
  XSetFunction(cX->dpy, cX->svgc, GXcopy) ;

  for (i = 0; i < 11; i++)
    for (j = 0; j < numvals[numpos[i]]; j++)
      {
        n = numvals[numpos[i] + j + 1] ;
        XSetFunction(cX->dpy, cX->svgc, GXset) ;
        XFillPolygon(cX->dpy, cX->ixid[i], cX->svgc, &cX->workingFont[n][0],
                     (n == 14) ? 6 : 4, Convex, CoordModeOrigin) ;
      }
}


static Notify_value
canvas_interpose(pw, event, arg, type)
Xv_Window pw ;
Event *event ;
Notify_arg arg ;
Notify_event_type type ;
{
  Notify_value rc ;
  XEvent *xev ;
  int id ;
 
  rc = notify_next_event_func(pw, (Notify_event) event, arg, type) ;
  if (!display->started) return(rc) ;
  options->doingrepaint = TRUE ;
  id = event_action(event) ;
 
  if (id == WIN_VISIBILITY_NOTIFY)
    {
      xev = (XEvent *) event_xevent(event) ;
      if (xev->xvisibility.state == VisibilityFullyObscured)
        set_timer(0, 0, 0, 0) ;
      else
        {
          handle_timer() ;
          handle_time(options->face) ;
        }
    }
  else if (event_is_ascii(event) && event_is_down(event)) do_char(id) ;
  else
    switch (id)
      {
        case ACTION_PROPS : display_prop_sheet() ;
                            break ;
        case ACTION_MENU  : if (event_is_down(event))
                              {
                                make_menu() ;
                                menu_show((Menu) xv_get(pw, WIN_MENU),
                                          pw, event, 0) ;
                              }
      }
  options->doingrepaint = FALSE ;
  return(rc) ;
}


void
check_args()         /* Check for font, size, label, scale and position. */
{
  char *tempstr ;

  if (defaults_exists("font.name", "Font.Name"))
    {
      tempstr = (char *) defaults_get_string("font.name",
                                             "Font.Name", DEFFONT) ;
      read_str(&display->fontnames[(int) DTFONT], tempstr) ;
      read_str(&display->fontnames[(int) SFONT],  tempstr) ;
    }

  display->clock_usersetsize = FALSE ;
  if (defaults_exists("window.width", "Window.Width"))
    {
      display->iwidth = defaults_get_integer("window.width",
                                             "Window.Width", 1) ;
      if (display->iwidth < 0) display->iwidth = -1 ;
    } 
  if (defaults_exists("window.height", "Window.Height"))
    {
      display->iheight = defaults_get_integer("window.height",
                                              "Window.Height", 1) ;
      if (display->iheight < 0) display->iheight = -1 ;
    } 
  if (display->iwidth != -1 && display->iheight != -1)
    display->clock_usersetsize = TRUE ;

  if (defaults_exists("window.scale", "Window.Scale"))
    {
      tempstr = (char *) defaults_get_string("window.scale",
                                             "Window.Scale", "medium") ;
      get_font_scale(tempstr) ;
    }
  if (defaults_exists("window.header", "Window.Header"))
    {
      tempstr = (char *) defaults_get_string("window.header",
                                             "Window.Header", "clock") ;
      if (tempstr == NULL || *tempstr == '\0') tempstr = " " ;
      read_str(&options->titleline, tempstr) ;
    }
  if (defaults_exists("window.geometry", "Window.Geometry"))
    {
      tempstr = (char *) defaults_get_string("window.geometry",
                                             "Window.Geometry", "") ;
      get_geometry_size(tempstr, &display->iwidth, &display->iheight) ;
      if (display->iwidth != -1 && display->iheight != -1)
        display->clock_usersetsize = TRUE ;
    }
  if (defaults_exists("icon.pixmap", "Icon.Pixmap"))
    {
      tempstr = (char *) defaults_get_string("icon.pixmap",
                                             "Icon.Pixmap", "") ;
      if (tempstr != NULL && *tempstr != '\0' && access(tempstr, R_OK) == 0)
        read_str(&options->iconpath, tempstr) ;
      else
        {
          FPRINTF(stderr, mess[(int) M_ICON], display->progname, tempstr) ;
          xv_usage(vstrs[(int) V_LABEL]) ;
          exit(1) ;
        }
    }
  if (defaults_exists("icon.footer", "Icon.Footer"))
    {
      tempstr = (char *) defaults_get_string("icon.footer", "Icon.Footer", "") ;
      if (tempstr && *tempstr == '\0') tempstr = NULL ;
      read_str(&options->iconlabel, tempstr) ;
    }
}


/*ARGSUSED*/
static Notify_value
clock_apply(item, event)
Panel_item item ;
Event *event ;
{
  char cval ;
  int olddate, oldtzval ;

  options->face      = (Face) xv_get(cX->faceChoice, PANEL_VALUE) ;
  options->savedFace = options->face ;
 
  options->doingprops = TRUE ;
  options->icontype = (IconType) xv_get(cX->iconChoice,    PANEL_VALUE) ;
  options->digtype  = (DigType)  xv_get(cX->digChoice,     PANEL_VALUE) ;
  options->seconds  = (int)      xv_get(cX->secondsToggle, PANEL_VALUE) ;
  options->achoice  = (RepType)  xv_get(cX->repeat,        PANEL_VALUE) ;

  cval = (char) xv_get(cX->hrval, PANEL_VALUE) ;
  if (cval == ' ') options->ahrval = -1 ;
  else             options->ahrval = (int) xv_get(cX->hrval, PANEL_VALUE) ;

  cval = (char) xv_get(cX->minval, PANEL_VALUE) ;
  if (cval == ' ') options->aminval = -1 ;
  else             options->aminval = (int) xv_get(cX->minval, PANEL_VALUE) ;

  read_str(&options->tzname, (char *) xv_get(cX->tzname,   PANEL_VALUE)) ;
  read_str(&options->acmd,   (char *) xv_get(cX->acommand, PANEL_VALUE)) ;
  read_str(&options->hcmd,   (char *) xv_get(cX->hcommand, PANEL_VALUE)) ;
 
  olddate = options->date ;
  options->date = (int) xv_get(cX->dateToggle, PANEL_VALUE) ;

  oldtzval = options->tzval ;
  options->tzval = (int) xv_get(cX->timezone, PANEL_VALUE) ;

  set_min_frame_size() ;
  if (olddate  != options->date)  adjust_date_size() ;
  if (oldtzval != options->tzval) adjust_timezone_size() ;

  set_frame_hints() ;
  set_clock_props() ;
  options->doingprops = FALSE ;
  return(NOTIFY_DONE) ;
}


/*ARGSUSED*/
static Notify_value
clock_defaults(item, event)
Panel_item item ;
Event *event ;
{
  clock_apply(item, event) ;
  write_resources() ;
  return(NOTIFY_DONE) ;
}


void
clock_exec(av)       /* Exec a command. */
char *av[] ;
{
  int pid ;

  switch (pid = fork())
    {
      case -1 : perror(DGET("fork")) ;
                return ;
      case  0 : EXECVP(*av, av) ;  /* execvp doesn't return unless failed. */
                perror(DGET("execvp")) ;
                _exit(1) ;
      default : NOTIFY_SET_WAIT3_FUNC(cX->canvas, wait3_handler, pid) ;
    }
}


/*ARGSUSED*/
static void
clock_repaint_proc(canvas, pw, dpy, xid, xrects)
Canvas canvas ;             /* Canvas handle */
Xv_Window pw ;              /* Pixwin/Paint window */
Display *dpy ;              /* Server connection */
Xv_Window xid ;             /* X11 window handle */
Xv_xrectlist *xrects ;      /* Damage rectlist */
{
  XEvent ev ;

  if (!display->started) return ;
  cX->repaint = TRUE ;        /* Ready to handle size hints now. */

/*  The window manager does not read the NormalHints property until the
 *  frame comes out of it's withdrawn state. So we set the initial minimal
 *  size hints here, the very first time through.
 */
 
  if (cX->firstpaint == TRUE)
    {
      cX->firstpaint = FALSE ;
      set_frame_hints() ;
    }

  XSync(cX->dpy, 0) ;

  while (XPending(cX->dpy) && (XPeekEvent(cX->dpy, &ev),
         (ev.type == Expose && ev.xany.window == xid)))
    XNextEvent(cX->dpy, &ev) ;

/*  XXX: Another bloody kludge. If the clock is started from the command
 *       line, it is possible it won't get a WIN_RESIZE event. Because of
 *       this, the canvas dimensions aren't correctly initialised, it which
 *       case we should do it here.
 */

  if (!display->resized)
    {
      clk->width  = (int) xv_get(canvas, XV_WIDTH) ;
      clk->height = (int) xv_get(canvas, XV_HEIGHT) ;
      clk->cheight = clk->height ;

      if (DATE_ON(options))
        clk->cheight -= (display->fheight[(int) DTFONT] + GAP) ;
      if (options->tzval == TRUE && IS_TIMEZONE(options))
        clk->cheight -= (display->fheight[(int) DTFONT] + GAP) ;
    }

  if ((int) xv_get(cX->frame, FRAME_CLOSED) == FALSE)
    {
      options->face = options->savedFace ;
      handle_repaint(options->face) ;
    }
}


/*ARGSUSED*/
static Notify_value
clock_reset(item, event)
Panel_item item ;
Event *event ;
{
  set_option_values() ;   /* Set property items from option values. */
  return(NOTIFY_DONE) ;
}


/*ARGSUSED*/
static Notify_value
clock_resize_proc(canvas, width, height)
Canvas canvas ;
int width, height ;
{
  int i ;

  if (!display->started) return(NOTIFY_DONE) ;
  clk->width  = width ;
  clk->height = height ;
  clk->cheight = height ;
  display->resized = 1 ;

  display->OLscale = S_SMALL ;
  for (i = 0; i < MAXSCALES; i++)
    if (height > scaleH[i]) display->OLscale = (enum scale_type) i ;

  get_font(Sfsize[(int) display->OLscale],  SFONT) ;
  get_font(DTfsize[(int) display->OLscale], DTFONT) ;

  if (DATE_ON(options))
    clk->cheight -= (display->fheight[(int) DTFONT] + GAP) ;
  if (options->tzval == TRUE && IS_TIMEZONE(options))
    clk->cheight -= (display->fheight[(int) DTFONT] + GAP) ;
  handle_resize() ;
  return(NOTIFY_DONE) ;
}


static void
display_prop_sheet()
{
  init_options() ;
  if (xv_get(cX->pframe, XV_SHOW) == FALSE)
    {
      XV_SET(cX->pframe, FRAME_PROPS_PUSHPIN_IN, TRUE, 0) ;
      ds_position_popup(cX->frame, cX->pframe, DS_POPUP_LOR) ;
      XV_SET(cX->pframe, XV_SHOW, TRUE, 0) ;
    }
}


static void
draw_circle(svtype, r)
enum sv_type svtype ;
int r ;
{
  XFillArc(cX->dpy, cX->xid[(int) svtype], cX->svgc,
           0, 0, 2 * r, 2 * r, 0, 360 * 64) ;
}


static Notify_value
frame_interpose(frame, event, arg, type)
Frame frame ;
Event *event ;
Notify_arg arg ;
Notify_event_type type ;
{
  int action ;
  Notify_value rc ;

  rc = notify_next_event_func(frame, (Notify_event) event, arg, type) ;
  if (!display->started) return(rc) ;
  action = event_action(event) ;
       if (action == WIN_RESIZE) set_min_frame_size() ;
  else if (action == ACTION_CLOSE)
    {
      options->savedFace = options->face ;
      options->face = ICON_ANALOG ;
      display->centerX = 0 ;
      display->centerY = 0 ;
      handle_timer() ;
      handle_repaint(options->face) ;
    }
  else if (action == ACTION_OPEN)
    {
      options->face = options->savedFace ;
      handle_repaint(options->face) ;
    }
  return(rc) ;
}


static Menu
gen_tzmenu(path)    /* Generate pull-right menu of available timezones. */
char *path ;
{
  char *fname ;               /* Pointer to current filename. */
  char *pname ;               /* Pointer to current pathname. */
  DIR *dirp ;                 /* Stream for monitoring directory. */
  struct dirent *filep ;      /* Pointer to current directory entry. */
  struct stat cstat ;         /* For information on current file. */
  Menu menu, pullright ;
  Menu_item item ;

  menu = (Menu) xv_create(XV_NULL, MENU, 0) ;
  if ((dirp = opendir(path)) == NULL)
    {
      FPRINTF(stderr, mess[(int) M_TZINFO]) ;
      return(menu) ;
    }
  while ((filep = readdir(dirp)) != NULL)
    {
#ifdef SVR4
      if (filep->d_ino == 0) continue ;
#else
      if (filep->d_fileno == 0) continue ;
#endif /*SVR4*/
      if (!DOTS(filep->d_name))  /* Is it the . or .. entry? */
        {
          fname = malloc((unsigned) (strlen(filep->d_name)+1)) ;
          STRCPY(fname, filep->d_name) ;
          pname = malloc((unsigned) (strlen(path) + strlen(filep->d_name)+2)) ;
          SPRINTF(pname, "%s/%s", path, filep->d_name) ;
          STAT(pname, &cstat) ;
          if ((cstat.st_mode & S_IFMT) == DIRECTORY)      /* Directory? */
            {
              pullright = gen_tzmenu(pname) ;
              item = xv_create(XV_NULL,            MENUITEM,
                               MENU_CLIENT_DATA,   pname,
                               MENU_STRING,        fname,
                               MENU_PULLRIGHT,     pullright,
                               0) ;
            }
          else if ((cstat.st_mode & S_IFMT) == REGULAR)   /* Ordinary file? */
            item = xv_create(XV_NULL,          MENUITEM,
                             MENU_CLIENT_DATA, pname,
                             MENU_ACTION_ITEM, fname, menu_choose,
                             0) ;

          XV_SET(menu, MENU_APPEND_ITEM, item, 0) ;
        }
    }    
  CLOSEDIR(dirp) ;
  return(menu) ;
}


void
get_font(size, ftype)
int size ;
enum font_type ftype ;
{
  char fname[MAXSTRING] ;     /* Used to construct the required font name. */
  int f ;

  f = (int) ftype ;
  SPRINTF(fname,
          "-b&h-lucidatypewriter-medium-r-*-*-*-%1d0-*-*-*-*-iso8859-1",
          size) ;
  if (cX->font[f] != NULL) XUnloadFont(cX->dpy, cX->font[f]->fid) ;
  if (display->fontnames[f] == NULL ||
      !(cX->font[f] = XLoadQueryFont(cX->dpy, display->fontnames[f])))
    if (!(cX->font[f] = XLoadQueryFont(cX->dpy, fname)))
      if (!(cX->font[f] = XLoadQueryFont(cX->dpy, DEFFONT)))
        {
          FPRINTF(stderr, mess[(int) M_FONT], display->progname) ;
          exit(1) ;
        }
  display->fheight[f] = cX->font[f]->max_bounds.ascent +
                        cX->font[f]->max_bounds.descent ;
  display->fascent[f] = cX->font[f]->max_bounds.ascent ;
}


void
get_frame_size(x, y, w, h)
int *x, *y, *w, *h ;
{
  Rect *r ;

  r = (Rect *) xv_get(cX->frame, FRAME_OPEN_RECT) ;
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


char *
get_resource(rtype)      /* Get clock resource from server. */
enum res_type rtype ;
{
  char cstr[MAXSTRING], nstr[MAXSTRING], str[MAXSTRING] ;
  char *str_type[20] ;
  XrmValue value ;

  STRCPY(str, clk_res[(int) rtype]) ;

  if (isupper(options->appname[0]))
    options->appname[0] = tolower(options->appname[0]) ;
  SPRINTF(nstr, "%s.%s.%s", vstrs[(int) V_RESN], options->appname, str) ;

  if (islower(str[0])) str[0] = toupper(str[0]) ;
  if (islower(options->appname[0]))
    options->appname[0] = toupper(options->appname[0]) ;
  SPRINTF(cstr, "%s.%s.%s", vstrs[(int) V_RESC], options->appname, str) ;

  if (XrmGetResource(cX->rDB, nstr, cstr, str_type, &value) == NULL)
    return((char *) NULL) ;
  else return(value.addr) ;
}


int
get_str_width(ftype, buf)
enum font_type ftype ;
char *buf ;
{
  return(XTextWidth(cX->font[(int) ftype], buf, strlen(buf))) ;
}


void
grow_font(factor)
int factor ;
{
  int i, j ;

  for (i = 0; i < 14; i++)
    for (j = 0; j < 4;  j++)
      {
        cX->workingFont[i][j].x = (defaultFont[i][j].x * factor) ;
        cX->workingFont[i][j].y = (defaultFont[i][j].y * factor) ;
      }
  for (i = 14; i < 15; i++)
    for (j = 0; j < 6; j++)
      {
        cX->workingFont[i][j].x = (defaultFont[i][j].x * factor) ;
        cX->workingFont[i][j].y = (defaultFont[i][j].y * factor) ;
      }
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
  if (!display->started) return(rc) ;
  if ((int) xv_get(cX->frame, FRAME_CLOSED) == TRUE &&
      event_action(event) == WIN_REPAINT)
    {
      options->face = ICON_ANALOG ;
      display->centerX = 0 ;
      display->centerY = 0 ;
      handle_repaint(options->face) ;
    }
  return(rc) ;
}


void
init_analog(w, h)       /* Initialise ANALOG display. */
int w, h ;
{
  if (w == cX->latest_analog_w &&      /* Don't redo if already done. */
      h == cX->latest_analog_h)
    return ;

  if (cX->handspr != NULL) XV_DESTROY(cX->handspr) ;
  cX->handspr = make_image(HANDSPR, w, h) ;
  display->hands_height = (int) xv_get(cX->handspr, XV_HEIGHT) ;
  display->hands_width  = (int) xv_get(cX->handspr, XV_WIDTH) ;

  if (cX->dotspr != NULL) XV_DESTROY(cX->dotspr) ;
  cX->dotspr = make_image(DOTSPR, w, h) ;

  if (cX->spotpr != NULL) XV_DESTROY(cX->spotpr) ;
  cX->spotpr = make_image(SPOTPR, w / 12, h / 12) ;
  draw_circle(SPOTPR, armwidth(w) / 8) ;
  paint_ticks(DOTSPR, w / 2, SPOTPR) ;

  XV_DESTROY(cX->spotpr) ;       /* Done with spot. */
  cX->spotpr = NULL ;
  cX->latest_analog_w = w ;      /* Remember what did. */
  cX->latest_analog_h = h ;
}


void
init_gray_patch()
{
  gray_patch = (Server_image) xv_create(XV_NULL,            SERVER_IMAGE,
                                        XV_WIDTH,           16,
                                        XV_HEIGHT,          16,
                                        SERVER_IMAGE_DEPTH, 1,
                                        SERVER_IMAGE_BITS,  gray_data,
                                        0) ;
  cX->xid[(int) GRAY_PATCH] = (Drawable) xv_get(gray_patch, XV_XID) ;

/* We need graphics contexts for working with the 1 bit deep server images. */

  cX->gc_mask = GCForeground | GCBackground ;
  cX->gc_val.foreground = 1 ;
  cX->gc_val.background = 0 ;

  cX->svgc = XCreateGC(cX->dpy, cX->xid[(int) GRAY_PATCH],
                       cX->gc_mask, &cX->gc_val) ;
 
  cX->svlinegc = XCreateGC(cX->dpy, cX->xid[(int) GRAY_PATCH],
                           cX->gc_mask, &cX->gc_val) ;
  XSetFunction(cX->dpy, cX->svlinegc, GXxor) ;

  cX->svropgc = XCreateGC(cX->dpy, cX->xid[(int) GRAY_PATCH],
                          cX->gc_mask, &cX->gc_val) ;
  XSetFillStyle(cX->dpy, cX->svropgc, FillOpaqueStippled) ;
 
  cX->svtilegc = XCreateGC(cX->dpy, cX->xid[(int) GRAY_PATCH],
                          cX->gc_mask, &cX->gc_val) ;
  XSetFillStyle(cX->dpy, cX->svtilegc, FillTiled) ;
}


void
init_icon_images()
{
  char errmes[MAXSTRING] ;
  int w = 64 ;
  int h = 64 ;

  if (cX->xid[(int) ICONANALOG]) return ;    /* Don't do multiple times. */

  MAKE_IMAGE(ICONHANDSPR, w, h) ;
  if (options->iconpath != NULL)
    {
      cX->iconface = (Server_image)
                     icon_load_svrim(options->iconpath, errmes) ;
      cX->romface  = (Server_image)
                     icon_load_svrim(options->iconpath, errmes) ;
      if (cX->iconface == NULL || cX->romface == NULL)
        {
          FPRINTF(stderr, "%s", errmes) ;
          xv_usage(vstrs[(int) V_LABEL]) ;
        }
    }
  else
    {
      cX->iconface = (Server_image) xv_create(XV_NULL,            SERVER_IMAGE,
                                              XV_WIDTH,           w,
                                              XV_HEIGHT,          h,
                                              SERVER_IMAGE_DEPTH, 1,
                                              SERVER_IMAGE_BITS,  icon_data,
                                              0) ;

      cX->romface = (Server_image) xv_create(XV_NULL,            SERVER_IMAGE,
                                             XV_WIDTH,           w,
                                             XV_HEIGHT,          h,
                                             SERVER_IMAGE_DEPTH, 1,
                                             SERVER_IMAGE_BITS,  icon_rom_data,
                                             0) ;
    }
  cX->xid[(int) ICONANALOG] = (Drawable) xv_get(cX->iconface, XV_XID) ;
  cX->xid[(int) ICONROMAN]  = (Drawable) xv_get(cX->romface, XV_XID) ;
}


void
init_icon()
{
  Rect ir, lr ;

  cX->icon = (Icon) xv_create(XV_NULL,      ICON,
                              WIN_RETAINED, TRUE,
                              0) ;
  NOTIFY_INTERPOSE_EVENT_FUNC(cX->icon, icon_interpose, 0) ;
  if (options->iconlabel)
    {
      rect_construct(&ir, 0, 0, 64, 64) ;
      rect_construct(&lr, 0, 67, 64, 20) ;
      XV_SET(cX->icon,
             XV_HEIGHT,        84,
             ICON_TRANSPARENT, TRUE,
             ICON_IMAGE_RECT,  &ir,
             ICON_LABEL_RECT,  &lr,
             XV_LABEL,         options->iconlabel,
             0) ;
    }
  XV_SET(cX->frame, FRAME_ICON, cX->icon, 0) ;
}


void
init_options()
{
  int islocal ;      /* Set if timezone is set to "local". */
  Rect *rect ;
  int panel_value_x = 0 ;
  Xv_Font font ;
  Font_string_dims dims ;

  if (cX->pframe) return ;        /* Punt if already created. */

  cX->pframe = (Frame) xv_create(cX->frame,         FRAME_PROPS,
                                 XV_LABEL,          pstr[(int) P_FRAME],
                                 XV_X,              0,
                                 XV_Y,              0,
                                 XV_SHOW,           FALSE,
#ifdef OW_I18N
						WIN_USE_IM, TRUE,
#endif
                                 FRAME_SHOW_FOOTER, TRUE,
                                 XV_HELP_DATA,      hstr[(int) H_PFRAME],
                                 0) ;
  cX->panel = (Panel) xv_get(cX->pframe, FRAME_PROPS_PANEL) ;
  XV_SET(cX->panel, XV_HELP_DATA, hstr[(int) H_PPANEL], 0) ;

  cX->faceChoice = (Panel_item) xv_create(cX->panel, PANEL_CHOICE,
                                  PANEL_VALUE_X, xv_col(cX->panel, PCOL_JUST),
                                  XV_Y,          xv_row(cX->panel, PROW_FACE),
                                  PANEL_LABEL_BOLD,   TRUE,
                                  PANEL_LABEL_STRING, pstr[(int) P_FCHOICE],
                                  PANEL_CHOICE_STRINGS,
                                    pstr[(int) P_FCH1],
                                    pstr[(int) P_FCH2],
                                    0,
                                  PANEL_VALUE,        options->face,
                                  XV_HELP_DATA,       hstr[(int) H_FCHOICE],
                                  0) ;

  cX->iconChoice = (Panel_item) xv_create(cX->panel, PANEL_CHOICE,
                                  PANEL_VALUE_X, xv_col(cX->panel, PCOL_JUST),
                                  XV_Y,          xv_row(cX->panel, PROW_ICON),
                                  PANEL_LABEL_BOLD,   TRUE,
                                  PANEL_LABEL_STRING, pstr[(int) P_ICHOICE],
                                  PANEL_CHOICE_STRINGS,
                                    pstr[(int) P_ICH1],
                                    pstr[(int) P_ICH2],
                                    0,
                                  PANEL_VALUE,        options->icontype,
                                  XV_HELP_DATA,       hstr[(int) H_ICHOICE],
                                  0) ;

  cX->digChoice = (Panel_item) xv_create(cX->panel, PANEL_CHOICE,
                                 PANEL_VALUE_X, xv_col(cX->panel, PCOL_JUST),
                                 XV_Y,          xv_row(cX->panel, PROW_DIGITAL),
                                 PANEL_LABEL_BOLD,   TRUE,
                                 PANEL_LABEL_STRING, pstr[(int) P_DIG],
                                 PANEL_CHOICE_STRINGS,
                                   pstr[(int) P_DIGCH1],
                                   pstr[(int) P_DIGCH2],
                                   0,
                                 PANEL_VALUE,        options->digtype,
                                 XV_HELP_DATA,       hstr[(int) H_DIGSTYLE],
                                 0) ;

  XV_CREATE(cX->panel,          PANEL_MESSAGE,
            PANEL_VALUE_X,      xv_col(cX->panel, PCOL_JUST),
            XV_Y,               xv_row(cX->panel, PROW_DISPLAY),
            PANEL_LABEL_BOLD,   TRUE,
            PANEL_LABEL_STRING, pstr[(int) P_DISP],
            XV_HELP_DATA,       hstr[(int) H_DISPSTYLE],
            0) ;
  cX->secondsToggle = (Panel_item) xv_create(cX->panel, PANEL_TOGGLE,
                                     XV_Y,     xv_row(cX->panel, PROW_DISPLAY),
                                     PANEL_CHOICE_STRINGS,
                                       pstr[(int) P_SEC],
                                       0,
                                     PANEL_VALUE,  options->seconds,
                                     XV_HELP_DATA, hstr[(int) H_DISPSTYLE],
                                     0) ;
  cX->dateToggle = (Panel_item) xv_create(cX->panel, PANEL_TOGGLE,
                                  XV_Y,     xv_row(cX->panel, PROW_DISPLAY),
                                  PANEL_CHOICE_STRINGS,
                                    pstr[(int) P_DATE],
                                    0,
                                  PANEL_VALUE,       options->date,
                                  XV_HELP_DATA,      hstr[(int) H_DISPSTYLE],
                                  0) ;

  cX->timezone = (Panel_item) xv_create(cX->panel, PANEL_CHOICE,
                                PANEL_VALUE_X, xv_col(cX->panel, PCOL_JUST),
                                XV_Y,          xv_row(cX->panel, PROW_TZONE),
                                PANEL_SHOW_ITEM,    TRUE,
                                XV_HELP_DATA,       hstr[(int) H_TZSTYLE],
                                PANEL_LABEL_STRING, pstr[(int) P_TZ],
                                PANEL_CHOICE_STRINGS,
                                  pstr[(int) P_TZCH1],
                                  pstr[(int) P_TZCH2],
                                0,
                                PANEL_VALUE,        options->tzval,
                                PANEL_NOTIFY_PROC,  timezone_choice_proc,
                                0) ;
  cX->tzmenu = gen_tzmenu(TZDIR) ;
  islocal = ((int) xv_get(cX->timezone, PANEL_VALUE) == 0) ;
  cX->tzbut = (Panel_item) xv_create(cX->panel,    PANEL_ABBREV_MENU_BUTTON,
                                  PANEL_ITEM_X, xv_col(cX->panel, PCOL_TZBUT),
                                  PANEL_ITEM_Y, xv_row(cX->panel, PROW_TZONE),
                                  XV_SHOW,         !islocal,
                                  PANEL_ITEM_MENU, cX->tzmenu,
                                  XV_HELP_DATA,    hstr[(int) H_TZBUT],
                                  0) ;
  cX->tzname = (Panel_item) xv_create(cX->panel, PANEL_TEXT,
                              XV_X,          xv_col(cX->panel, PCOL_TZNAME),
                              XV_Y,          xv_row(cX->panel, PROW_TZONE),
                              PANEL_VALUE_DISPLAY_LENGTH, 14,
                              PANEL_VALUE_STORED_LENGTH,  MAXSTRING,
                              PANEL_INACTIVE,     islocal,
                              PANEL_VALUE,        options->tzname,
                              XV_HELP_DATA,       hstr[(int) H_TZNAME],
                              0) ;

  cX->stopwatch = (Panel_item) xv_create(cX->panel, PANEL_CHOICE,
                                 PANEL_VALUE_X, xv_col(cX->panel, PCOL_JUST),
                                 XV_Y,          xv_row(cX->panel, PROW_SWATCH),
                                 PANEL_SHOW_ITEM,      TRUE,
                                 XV_HELP_DATA,         hstr[(int) H_SCHOICE],
                                 PANEL_LABEL_STRING,   pstr[(int) P_STOP],
                                 PANEL_CHOICE_STRINGS,
                                   pstr[(int) P_SCH1],
                                   pstr[(int) P_SCH2],
                                   pstr[(int) P_SCH3],
                                   pstr[(int) P_SCH4],
                                 0,
                                 PANEL_VALUE,          (int) options->schoice,
                                 PANEL_NOTIFY_PROC,    stopwatch_proc,
                                 0) ;

  cX->alarm = (Panel_item) xv_create(cX->panel, PANEL_MESSAGE,
                             PANEL_VALUE_X, xv_col(cX->panel, PCOL_JUST),
                             XV_Y,          xv_row(cX->panel, PROW_ALARM),
                             PANEL_SHOW_ITEM,    TRUE,
                             PANEL_LABEL_STRING, pstr[(int) P_ALARM],
                             PANEL_LABEL_BOLD,   TRUE,
                             XV_HELP_DATA,       hstr[(int) H_ACHOICE],
                             0) ;
  cX->hrval = (Panel_item) xv_create(cX->panel, PANEL_NUMERIC_TEXT,
                             PANEL_VALUE_X, xv_col(cX->panel, PCOL_HRTEXT),
                             XV_Y,          xv_row(cX->panel, PROW_ALARM),
                             PANEL_SHOW_ITEM,            TRUE,
                             PANEL_VALUE_DISPLAY_LENGTH, 2,
                             PANEL_VALUE_STORED_LENGTH,  2,
                             PANEL_MAX_VALUE,            MAXHRVAL,
                             PANEL_VALUE,                options->ahrval,
                             PANEL_LABEL_STRING, pstr[(int) P_HR],
                             XV_HELP_DATA,       hstr[(int) H_HRCHOICE],
                             0) ;
  cX->minval = (Panel_item) xv_create(cX->panel, PANEL_NUMERIC_TEXT,
                              PANEL_VALUE_X, xv_col(cX->panel, PCOL_MINTEXT),
                              XV_Y,          xv_row(cX->panel, PROW_ALARM),
                              PANEL_SHOW_ITEM,            TRUE,
                              PANEL_VALUE_DISPLAY_LENGTH, 2,
                              PANEL_VALUE_STORED_LENGTH,  2,
                              PANEL_MAX_VALUE,            MAXMINVAL,
                              PANEL_VALUE,                options->aminval,
                              PANEL_LABEL_STRING, pstr[(int) P_MIN],
                              XV_HELP_DATA,       hstr[(int) H_MINCHOICE],
                              0) ;
  cX->acommand = (Panel_item) xv_create(cX->panel, PANEL_TEXT,
                              PANEL_VALUE_X, xv_col(cX->panel, PCOL_JUST),
                              XV_Y,          xv_row(cX->panel, PROW_ACMD),
                              PANEL_VALUE_DISPLAY_LENGTH, 30,
                              PANEL_VALUE_STORED_LENGTH,  MAXSTRING,
                              PANEL_LABEL_STRING,         pstr[(int) P_ACMD],
                              PANEL_LABEL_BOLD,           TRUE,
                              PANEL_VALUE,                options->acmd,
                              XV_HELP_DATA,               hstr[(int) H_ACMD],
                              0) ;
  cX->repeat = (Panel_item) xv_create(cX->panel, PANEL_CHOICE,
                              PANEL_VALUE_X, xv_col(cX->panel, PCOL_JUST),
                              XV_Y,          xv_row(cX->panel, PROW_REPEAT),
                              PANEL_SHOW_ITEM,      TRUE,
                              XV_HELP_DATA,         hstr[(int) H_REPEAT],
                              PANEL_LABEL_STRING,   pstr[(int) P_REPEAT],
                              PANEL_CHOICE_STRINGS,
                                pstr[(int) P_RCH1],
                                pstr[(int) P_RCH2],
                                pstr[(int) P_RCH3],
                              0,
                              PANEL_VALUE,          (int) options->achoice,
                              0) ;

  cX->hcommand = (Panel_item) xv_create(cX->panel, PANEL_TEXT,
                                PANEL_VALUE_X, xv_col(cX->panel, PCOL_JUST),
                                XV_Y,          xv_row(cX->panel, PROW_HOURLY),
                                PANEL_VALUE_DISPLAY_LENGTH, 30,
                                PANEL_VALUE_STORED_LENGTH,  MAXSTRING,
                                PANEL_LABEL_STRING,         pstr[(int) P_HCMD],
                                PANEL_LABEL_BOLD,           TRUE,    
                                PANEL_VALUE,                options->hcmd,
                                XV_HELP_DATA,               hstr[(int) H_HCMD],
                                0) ;

  cX->apply_button = (Panel_item) xv_create(cX->panel, PANEL_BUTTON,
                                    XV_X,     xv_col(cX->panel, 0),
                                    XV_Y,     xv_row(cX->panel, PROW_BUTTONS),
                                    PANEL_LABEL_BOLD,   TRUE,
                                    PANEL_LABEL_STRING, pstr[(int) P_APPLY],
                                    PANEL_NOTIFY_PROC,  clock_apply,
                                    XV_HELP_DATA,       hstr[(int) H_APPLY],
                                    0) ;
  cX->defaults_button = (Panel_item) xv_create(cX->panel, PANEL_BUTTON,
                                       PANEL_LABEL_BOLD,   TRUE,
                                       PANEL_LABEL_STRING, pstr[(int) P_DEF],
                                       PANEL_NOTIFY_PROC,  clock_defaults,
                                       XV_HELP_DATA,       hstr[(int) H_DEF],
                                       0) ;
  cX->reset_button = (Panel_item) xv_create(cX->panel, PANEL_BUTTON,
                                    PANEL_LABEL_BOLD,   TRUE,
                                    PANEL_LABEL_STRING, pstr[(int) P_RESET],
                                    PANEL_NOTIFY_PROC,  clock_reset,
                                    XV_HELP_DATA,       hstr[(int) H_RESET],
                                    0) ;

  panel_value_x = ds_justify_items(cX->panel, FALSE) ;

  font = (Xv_Font) xv_get(cX->frame, XV_FONT) ;
  rect = (Rect *)  xv_get(cX->secondsToggle, PANEL_ITEM_RECT) ;
  XV_SET(cX->dateToggle,
         XV_X, (int) (panel_value_x + rect->r_width + OFFSET),
         0) ;
  rect = (Rect *) xv_get(cX->timezone, PANEL_ITEM_RECT) ;
  XV_SET(cX->tzbut,
         PANEL_ITEM_X, panel_value_x + rect->r_width -
                       (int) xv_get(cX->timezone, PANEL_LABEL_WIDTH) + OFFSET,
         0) ;
  rect = (Rect *) xv_get(cX->tzbut, PANEL_ITEM_RECT) ;
  XV_SET(cX->tzname,
         XV_X, (int) xv_get(cX->tzbut, PANEL_ITEM_X) + rect->r_width + OFFSET,
         0) ;
  XV_GET(font, FONT_STRING_DIMS, pstr[(int) P_HR], &dims) ;
  XV_SET(cX->hrval,
         PANEL_VALUE_X, panel_value_x + 2 * OFFSET + dims.width + OFFSET,
         0) ;
  rect = (Rect *) xv_get(cX->hrval, PANEL_ITEM_RECT) ;
  XV_GET(font, FONT_STRING_DIMS, pstr[(int) P_MIN], &dims) ;
  XV_SET(cX->minval,
         PANEL_VALUE_X, (int) xv_get(cX->hrval, PANEL_ITEM_X) +
                        rect->r_width + dims.width + 4 * OFFSET,
         0) ;

  window_fit(cX->panel) ;
  ds_center_items(cX->panel, PROW_BUTTONS, cX->apply_button,
                  cX->defaults_button, cX->reset_button, NULL) ;
  window_fit(cX->pframe) ;
}


static void
init_point(pt, index, n)
XPoint pt[] ;
int index, n ;
{
  int i ;

  for (i = 0; i < n; i++)
    {
      pt[i].x = 0 ;
      pt[i].y = 0 ;
    }
  cX->workingFont[index] = pt ;
}


void
init_points()
{
  init_point(cX->dummyA,  0, 4) ;
  init_point(cX->dummyB,  1, 4) ;
  init_point(cX->dummyC,  2, 4) ;
  init_point(cX->dummyD,  3, 4) ;
  init_point(cX->dummyE,  4, 4) ;
  init_point(cX->dummyF,  5, 4) ;
  init_point(cX->dummyG,  6, 4) ;
  init_point(cX->dummyH,  7, 4) ;
  init_point(cX->dummyI,  8, 4) ;
  init_point(cX->dummyJ,  9, 4) ;
  init_point(cX->dummyK, 10, 4) ;
  init_point(cX->dummyL, 11, 4) ;
  init_point(cX->dummyM, 12, 4) ;
  init_point(cX->dummyN, 13, 4) ;
  init_point(cX->dummyO, 14, 6) ;
}


void
load_deskset_defs()     /* Load current deskset resource database. */
{
  char *ptr ;
  char name[MAXPATHLEN] ;

  if (cX->desksetDB != NULL) XrmDestroyDatabase(cX->desksetDB) ;
  if ((ptr = getenv("DESKSETDEFAULTS")) == NULL)
    {
      SPRINTF(name, "%s/.desksetdefaults", cX->home) ;
      cX->desksetDB = XrmGetFileDatabase(name) ;
    }
  else cX->desksetDB = XrmGetFileDatabase(ptr) ;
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
  XrmMergeDatabases(db, &cX->rDB) ;

/* Merge server defaults, created by xrdb. If nor defined, use ~/.Xdefaults. */

  if (XResourceManagerString(cX->dpy) != NULL)
    db = XrmGetStringDatabase(XResourceManagerString(cX->dpy)) ;
  else
    {
      SPRINTF(name, "%s/.Xdefaults", cX->home) ;
      db = XrmGetFileDatabase(name) ;
    }
  XrmMergeDatabases(db, &cX->rDB) ;

/*  Open XENVIRONMENT file or, if not defined, the .Xdefaults, and merge
 *  into existing database.
 */

  if ((ptr = getenv("XENVIRONMENT")) == NULL)
    {
      SPRINTF(name, "%s/.Xdefaults-", cX->home) ;
      len = strlen(name) ;
      GETHOSTNAME(name+len, 1024-len) ;
      db = XrmGetFileDatabase(name) ;
    }
  else db = XrmGetFileDatabase(ptr) ;
  XrmMergeDatabases(db, &cX->rDB) ;

/*  Finally merge in Deskset defaults via DESKSETDEFAULTS or, if not
 *  defined, the ~/.desksetdefaults file.
 */

  if ((ptr = getenv("DESKSETDEFAULTS")) == NULL)
    {
      SPRINTF(name, "%s/.desksetdefaults", cX->home) ;
      db = XrmGetFileDatabase(name) ;
    }
  else db = XrmGetFileDatabase(ptr) ;
  XrmMergeDatabases(db, &cX->rDB) ;      
}


void
make_canvas()
{
  cX->canvas = (Canvas) xv_create(cX->frame,             CANVAS,
                                  CANVAS_AUTO_EXPAND,    TRUE,
                                  CANVAS_AUTO_SHRINK,    TRUE,
                                  CANVAS_AUTO_CLEAR,     TRUE,
                                  CANVAS_RETAINED,       FALSE,
                                  CANVAS_X_PAINT_WINDOW, TRUE,
                                  CANVAS_REPAINT_PROC,   clock_repaint_proc,
                                  CANVAS_RESIZE_PROC,    clock_resize_proc,
                                  XV_SHOW,            TRUE,
                                  XV_HELP_DATA,       hstr[(int) H_CANVAS],
                                  CANVAS_PAINTWINDOW_ATTRS,
                                    WIN_CONSUME_EVENTS,
                                      WIN_ASCII_EVENTS,
                                      WIN_LEFT_KEYS, WIN_TOP_KEYS,
                                      WIN_RIGHT_KEYS, WIN_REPAINT,
                                      0,
                                    0,  
                                  0) ;
  cX->pw = canvas_paint_window(cX->canvas) ;
  cX->xid[(int) CLOCK_WIN]  = (Drawable) xv_get(cX->pw,   XV_XID) ;
  cX->xid[(int) CLOCK_ICON] = (Drawable) xv_get(cX->icon, XV_XID) ;

  XV_SET(cX->pw, WIN_CONSUME_X_EVENT_MASK, VisibilityChangeMask, 0) ;
  NOTIFY_INTERPOSE_EVENT_FUNC(cX->pw, canvas_interpose, 0) ;

  cX->gc_mask = GCForeground | GCBackground | GCFunction | GCGraphicsExposures ;
  if (cX->depth > 1) cX->gc_val.foreground = cX->foregnd ^ cX->backgnd ;
  else               cX->gc_val.foreground = cX->foregnd ;
  cX->gc_val.background = cX->backgnd ;
  cX->gc_val.function   = GXxor ;
  cX->gc_val.graphics_exposures = False ;
  cX->iconlinegc = XCreateGC(cX->dpy, cX->xid[(int) CLOCK_ICON],
                             cX->gc_mask, &cX->gc_val) ;
}


void
make_frame()
{
  extern char *ds_relname(), *ds_hostname() ;
  Colormap def_cmap ;
  char *str_type[20], *tool_label ;
  XColor ccol ;
  XrmValue value ;

/* Set label on frame. We couldn't do this before we got the display. */

  if (options->titleline == NULL)
    {
      tool_label = malloc(strlen(vstrs[(int) V_LABEL]) +
                          strlen(ds_relname()) +
                          strlen(ds_hostname(cX->dpy)) + 3) ;

      SPRINTF(tool_label, "%s %s%s", vstrs[(int) V_LABEL],
              ds_relname(), ds_hostname(cX->dpy)) ;
    }
  else tool_label = options->titleline ;

  XV_SET(cX->frame,
         FRAME_NO_CONFIRM,      TRUE,
         FRAME_SHOW_HEADER,     TRUE,
         FRAME_SHOW_FOOTER,     FALSE,
         FRAME_SHOW_LABEL,      options->title,
         FRAME_LABEL,           tool_label,
         FRAME_PROPERTIES_PROC, show_props,
         XV_HELP_DATA,          hstr[(int) H_FRAME],
         0) ;
  NOTIFY_INTERPOSE_EVENT_FUNC(cX->frame, frame_interpose, NOTIFY_SAFE) ;

  cX->opvals[(int) GOR]  = GXor ;
  cX->opvals[(int) GSRC] = GXcopy ;
  cX->opvals[(int) GSET] = GXset ;
  cX->opvals[(int) GXOR] = GXxor ;
 
  cX->screen  = DefaultScreen(cX->dpy) ;
  cX->depth   = (int) xv_get(cX->frame, XV_DEPTH) ;
  cX->cms     = (Cms) xv_get(cX->frame, WIN_CMS) ;
  cX->foregnd = xv_get(cX->cms, CMS_FOREGROUND_PIXEL) ;
  cX->backgnd = xv_get(cX->cms, CMS_BACKGROUND_PIXEL) ;

/*  XXX: Kludge to get the clock working correctly on monochrome NCD screens.
 *       Surely, there has got to be a better way of doing this?
 */

  if (cX->depth == 1 && BlackPixel(cX->dpy, cX->screen) == 0)
    cX->opvals[(int) GXOR] = GXequiv ;

  def_cmap    = (Colormap) xv_get(cX->cms, CMS_CMAP_ID) ;
  cX->wscolor = cX->backgnd ;      /* Default in case of error. */

  if (options->use_wincol == FALSE)
    {
      if (XrmGetResource(cX->rDB, WORKSPACE_RES, WORKSPACE_CLASS_RES,
                         str_type, &value) == NULL)
        return ;
 
      if (XParseColor(cX->dpy, def_cmap, value.addr, &ccol) != 0)
        if (XAllocColor(cX->dpy, def_cmap, &ccol) == True)
          cX->wscolor = ccol.pixel ;
    }
  else cX->wscolor = cX->backgnd ;

/*  If the screen depth is 1, and the workspace color is the same as 
 *  the foreground color, then the background color for the icon is
 *  automatically set to the background color of the window.
 */

  if (cX->depth == 1 && (cX->foregnd == cX->wscolor))
    {
      cX->wscolor         = cX->backgnd ;
      options->use_wincol = TRUE ;
    }
}


void
make_gcs()
{
  Drawable xid ;

  xid = (Drawable) xv_get(cX->frame, XV_XID) ;

  cX->gc_mask = GCForeground | GCBackground | GCGraphicsExposures ;
  cX->gc_val.foreground = cX->foregnd ;
  cX->gc_val.background = cX->backgnd ;
  cX->gc_val.graphics_exposures = False ;
  cX->gc = XCreateGC(cX->dpy, xid, cX->gc_mask, &cX->gc_val) ;

  cX->linegc = XCreateGC(cX->dpy, xid, cX->gc_mask, &cX->gc_val) ;
  if (cX->depth > 1)
    XSetForeground(cX->dpy, cX->linegc, cX->foregnd ^ cX->backgnd) ;
  XSetFunction(cX->dpy, cX->linegc, GXxor) ;

  cX->ropgc = XCreateGC(cX->dpy, xid, cX->gc_mask, &cX->gc_val) ;
  XSetFillStyle(cX->dpy, cX->ropgc, FillOpaqueStippled) ;

  cX->icongc = XCreateGC(cX->dpy, xid, cX->gc_mask, &cX->gc_val) ;
  XSetBackground(cX->dpy, cX->icongc, cX->wscolor) ;
  XSetFillStyle(cX->dpy, cX->icongc, FillOpaqueStippled) ;
}

char *MSGFILE_ERROR = "clock.error";
char *MSGFILE_LABEL = "clock.label";
char *MSGFILE_MESSAGE = "clock.message";


void
make_graphics(argc, argv)       /* Allocate memory for graphics objects. */
int *argc ;
char **argv ;
{
  int i ;
  char bind_home[MAXPATHLEN] ;

  cX = (ClockXlib) LINT_CAST(calloc(1, sizeof(XObject))) ;
  for (i = 0; i < MAXIMAGES; i++) cX->images[i] = NULL ;
  for (i = 0; i < MAXFONTS;  i++) cX->font[i]   = NULL ;

  xv_init(XV_INIT_ARGC_PTR_ARGV, argc, argv,
          XV_USE_LOCALE, TRUE,
          XV_X_ERROR_PROC, xerror_interpose,
          0) ;

  ds_expand_pathname("$OPENWINHOME/lib/locale", bind_home) ;
  bindtextdomain(MSGFILE_ERROR, bind_home) ;
  bindtextdomain(MSGFILE_LABEL, bind_home) ;
  bindtextdomain(MSGFILE_MESSAGE, bind_home) ;

  cX->frame     = (Frame) xv_create(XV_NULL, FRAME,
#ifdef OW_I18N
	WIN_USE_IM, FALSE,
#endif
  	0) ;
  cX->dpy       = (Display *) xv_get(cX->frame, XV_DISPLAY) ;
  cX->home      = getenv("HOME") ;
  cX->desksetDB = NULL ;
  cX->rDB       = NULL ;
  cX->firstpaint = TRUE ;
}


static Server_image
make_image(svtype, w, h)
enum sv_type svtype ;
int w, h ;
{
  Server_image i ;

  i = (Server_image) xv_create(XV_NULL,            SERVER_IMAGE,
                               XV_WIDTH,           w,
                               XV_HEIGHT,          h,
                               SERVER_IMAGE_DEPTH, 1,
                               0) ;
  cX->xid[(int) svtype] = (Drawable) xv_get(i, XV_XID) ;
  xclear(CLOCK_IMAGE, svtype, 0, 0, w, h) ;
  return(i) ;
}


void
make_menu()
{
  Menu_item tmp_item ;

  if (cX->menu) return ;     /* Punt if already made menu. */

  cX->menu = xv_create(XV_NULL,         MENU,
                       MENU_TITLE_ITEM, vstrs[(int) V_MTITLE],
                       0) ;
 
  tmp_item = xv_create(XV_NULL,          MENUITEM,
                       MENU_STRING,      vstrs[(int) V_MSTR],
                       MENU_ACTION_PROC, show_props,
                       MENU_CLIENT_DATA, 0,
                       XV_HELP_DATA,     hstr[(int) H_PROPS],
                       0) ;
   
  XV_SET(cX->menu, MENU_APPEND_ITEM, tmp_item, 0) ;
  XV_SET(cX->pw,
         WIN_MENU,        cX->menu,
         WIN_BIT_GRAVITY, ForgetGravity,
         0) ;
}


/*ARGSUSED*/
static void
menu_choose(menu, item)   /* Set timezone name for timezone menu selection. */
Menu menu ;
Menu_item item ;
{  
  char *data, fstr[MAXSTRING], tz[MAXSTRING] ;
   
  SPRINTF(fstr, "%s/%%s", TZDIR) ;
  data = (char *) xv_get(item, MENU_CLIENT_DATA, 0) ;
  SSCANF(data, fstr, tz) ;
  XV_SET(cX->tzname, PANEL_VALUE, tz, 0) ;
}


void
paint_hand(svtype, x1, y1, x2, y2, x3, y3, angle, diameter)
enum sv_type svtype ;
int x1, y1, x2, y2, x3, y3, angle, diameter ;
{
  XPoint vlist[3] ;
  register int radius = diameter / 2 ;

  vlist[0].x = rotx(x1, y1, radius, angle) ;        /* Rotate */
  vlist[0].y = roty(x1, y1, radius, angle) ;
  vlist[1].x = rotx(x2, y2, radius, angle) ;
  vlist[1].y = roty(x2, y2, radius, angle) ;
  vlist[2].x = rotx(x3, y3, radius, angle) ;
  vlist[2].y = roty(x3, y3, radius, angle) ;

  cX->gc_mask = GCTile | GCTileStipXOrigin | GCTileStipYOrigin | GCFunction ;
  cX->gc_val.tile = cX->xid[(int) GRAY_PATCH] ;
  cX->gc_val.ts_x_origin = 0 ;
  cX->gc_val.ts_y_origin = 0 ;
  cX->gc_val.function = GXcopy ;
  XChangeGC(cX->dpy, cX->svtilegc, cX->gc_mask, &cX->gc_val) ;
  XFillPolygon(cX->dpy, cX->xid[(int) svtype], cX->svtilegc, &vlist[0], 3,
               Convex, CoordModeOrigin) ;
  xline(CLOCK_IMAGE, svtype, GSET,
        vlist[0].x, vlist[0].y, vlist[1].x, vlist[1].y) ;
  xline(CLOCK_IMAGE, svtype, GSET,
        vlist[0].x, vlist[0].y, vlist[2].x, vlist[2].y) ;
  xline(CLOCK_IMAGE, svtype, GSET,
        vlist[1].x, vlist[1].y, vlist[2].x, vlist[2].y) ;
}


void
put_resource(rtype, value)   /* Put clock resource into deskset database. */
enum res_type rtype ;
char *value ;
{
  char resource[MAXSTRING] ;

  if (isupper(options->appname[0]))
    options->appname[0] = tolower(options->appname[0]) ;
  SPRINTF(resource, "%s.%s.%s",
          vstrs[(int) V_RESN], options->appname, clk_res[(int) rtype]) ;
  XrmPutStringResource(&cX->desksetDB, resource, value) ;
}


void
save_cmdline(argc, argv)
int argc ;
char *argv[] ;
{
  XV_SET(cX->frame, FRAME_WM_COMMAND_ARGC_ARGV, argc, argv, 0) ; 
}


void
save_resources()
{
  char *ptr ;
  char name[MAXPATHLEN] ;

  if ((ptr = getenv("DESKSETDEFAULTS")) == NULL)
    {
      SPRINTF(name, "%s/.desksetdefaults", cX->home) ;
      XrmPutFileDatabase(cX->desksetDB, name) ;
    }
  else XrmPutFileDatabase(cX->desksetDB, ptr) ;
}


void
set_def_dims()
{
  int ht, twd, wd ;

  if (display->clock_usersetsize == TRUE)
    if (display->iwidth != -1 && display->iheight != -1)
      {
        clk->width = display->iwidth ;
        clk->cheight = clk->height = display->iheight ;
        return ;
      }

/*  Set the default dimension for the clock based on the current scale.
 *  If the scale is SMALL, then the minimum dimensions are used; if the
 *  scale is medium (true when no scale given), then the default dimensions
 *  are used. Otherwise, dimensions are taken from an array of values,
 *  dependant upon the current scale.
 */

       if (display->OLscale == S_SMALL)
    ht = DIGITAL_ON(options) ? MIN_DIG_HEIGHT : MIN_ANALOG_HEIGHT ;
  else if (display->OLscale == S_MEDIUM)
    ht = DIGITAL_ON(options) ? DEF_DIG_HEIGHT : DEF_ANALOG_HEIGHT ;
  else ht = scaleH[(int) display->OLscale] ;

  if (DATE_ON(options))
    ht += display->fheight[(int) DTFONT] + GAP ;
  if (options->tzval == TRUE && IS_TIMEZONE(options))
    ht += display->fheight[(int) DTFONT] + GAP ;
  clk->height = clk->cheight = ht ;
  XV_SET(cX->canvas, XV_HEIGHT, ht, 0) ;

       if (display->OLscale == S_SMALL)
    wd = DIGITAL_ON(options) ? MIN_DIG_WIDTH : MIN_ANALOG_WIDTH ;
  else if (display->OLscale == S_MEDIUM)
    wd = DIGITAL_ON(options) ? DEF_DIG_WIDTH : DEF_ANALOG_WIDTH ;
  else wd = scaleH[(int) display->OLscale] ;

  if (options->tzval == TRUE && IS_TIMEZONE(options))
    {
      twd = get_str_width(DTFONT, options->tzname) ;
      twd += (2 * GAP) ;
      if (wd < twd) wd = twd ;
    }
  clk->width = wd ;
  XV_SET(cX->canvas, XV_WIDTH, wd, 0) ;
}


void
set_frame_hints()     /* Setup minimum and maximum frame size hints. */
{
  int twd ;           /* Width in pixels of the timezone name. */
  long supplied ;
  Window w ;
  XSizeHints h ;

  if (cX->repaint == FALSE) return ;   /* Is the poor window withdrawn? */

  w = (Window) xv_get(cX->frame, XV_XID) ;
  XGetWMNormalHints(cX->dpy, w, &h, &supplied) ;
  h.flags     |= PMinSize ;
  h.min_height = ((options->face == ANALOG) ? MIN_ANALOG_HEIGHT
                                            : MIN_DIG_HEIGHT) +
                 display->fheight[(int) DTFONT] + GAP +
                 (DATE_ON(options) ? display->fheight[(int) DTFONT] + GAP
                                   : 0) ;
  h.min_width  = ((options->face == ANALOG)
                 ? 64 : 6 * (MIN_FONT_WIDTH + MIN_FONT_SPACE)) ;
 
  if (options->tzval == TRUE && IS_TIMEZONE(options))
    {
      twd = get_str_width(DTFONT, options->tzname) ;
      twd += (2 * GAP) ;
      if (h.min_width < twd) h.min_width = twd ;
    }

  XSetWMNormalHints(cX->dpy, (Window) xv_get(cX->frame, XV_XID), &h) ;
}


void
set_frame_size(x, y, w, h)
int x, y, w, h ;
{
  Rect r ;

  r.r_left = x ;
  r.r_top = y ;
  r.r_width = w ;
  r.r_height = h ;
  XV_SET(cX->frame, FRAME_OPEN_RECT, &r, 0) ;
}


void
set_option_values()       /* Set property items from option values. */
{
  XV_SET(cX->faceChoice,    PANEL_VALUE, (int) options->face,     0) ;
  XV_SET(cX->iconChoice,    PANEL_VALUE, (int) options->icontype, 0) ;
  XV_SET(cX->digChoice,     PANEL_VALUE, (int) options->digtype,  0) ;
  XV_SET(cX->secondsToggle, PANEL_VALUE,       options->seconds,  0) ;
  XV_SET(cX->dateToggle,    PANEL_VALUE,       options->date,     0) ;
  XV_SET(cX->tzname,        PANEL_VALUE,       options->tzname,   0) ;
  XV_SET(cX->hrval,         PANEL_VALUE,       options->ahrval,   0) ;
  XV_SET(cX->minval,        PANEL_VALUE,       options->aminval,  0) ;
  XV_SET(cX->repeat,        PANEL_VALUE, (int) options->achoice,  0) ;
  XV_SET(cX->stopwatch,     PANEL_VALUE, (int) options->schoice,  0) ;
  XV_SET(cX->acommand,      PANEL_VALUE,       options->acmd,     0) ;
  XV_SET(cX->hcommand,      PANEL_VALUE,       options->hcmd,     0) ;
  set_clock_props() ;
}


void
set_stopwatch_val(val)
StopType val ;
{
  XV_SET(cX->stopwatch, PANEL_VALUE, (int) val, 0) ;
}


void
set_timer(vsec, vusec, isec, iusec)
int vsec, vusec, isec, iusec ;
{
  int setfunc = FALSE ;
  struct timeval tv ;

  display->timer.it_value.tv_usec    = vusec ;
  display->timer.it_value.tv_sec     = vsec ;
  display->timer.it_interval.tv_usec = iusec ;
  display->timer.it_interval.tv_sec  = isec ;

/* Utilise notifier hack to avoid stopped clock bug */

  tv = display->timer.it_value ;
  tv.tv_sec *= 2 ;
  NOTIFY_SET_SIGNAL_CHECK(tv) ;
 
  if (vsec > 0 || options->testing == TRUE) setfunc = TRUE ;
  NOTIFY_SET_ITIMER_FUNC(cX->frame,
                         setfunc ? (Notify_func) timer_expired :
                                    NOTIFY_FUNC_NULL,
                         ITIMER_REAL, &display->timer, ITIMER_NULL) ;
}


void
set_tzval(tzval)
int tzval ;
{
  int islocal ;

  XV_SET(cX->timezone, PANEL_VALUE, tzval, 0) ;
  islocal = (tzval == 0) ;

  options->tzval = (int) xv_get(cX->timezone, PANEL_VALUE) ;

  read_str(&options->tzname, (char *) xv_get(cX->tzname, PANEL_VALUE)) ;
  XV_SET(cX->tzbut,  XV_SHOW,        !islocal, 0) ;
  XV_SET(cX->tzname, PANEL_INACTIVE,  islocal, 0) ;

  adjust_timezone_size() ;
}


/*ARGSUSED*/
static void
show_props(m, mi)
Menu m ;
Menu_item mi ;
{
  display_prop_sheet() ;
}


void
start_tool()
{
  window_fit(cX->frame) ;
  display->started = 1 ;
  xv_main_loop(cX->frame) ;
}


/*ARGSUSED*/
static void
stopwatch_proc(panel_item, value, event)
Panel_item panel_item ;
int value ;
Event *event ;
{
  options->schoice = (StopType) value ;
  do_stopwatch(value) ;
}


/*ARGSUSED*/
static void
timezone_choice_proc(panel_item, value, event)
Panel_item  panel_item ;
int value ;
Event *event ;
{
  int islocal ;

  islocal = ((int) xv_get(cX->timezone, PANEL_VALUE) == 0) ;
  XV_SET(cX->tzbut,  XV_SHOW,        !islocal, 0) ;
  XV_SET(cX->tzname, PANEL_INACTIVE,  islocal, 0) ;
}


/*ARGSUSED*/
static Notify_value
wait3_handler(me, pid, status, rusage)
Notify_client me ;
int pid ;
#ifdef SVR4
int *status ;
#else
union wait *status ;
#endif /*SVR4*/
struct rusage *rusage ;
{
  if (WIFEXITED(*status)) return(NOTIFY_DONE) ;
  return(NOTIFY_IGNORED) ;
}


void
xclear(dtype, svtype, x, y, width, height)
enum drawing_type dtype ;
enum sv_type svtype ;
int x, y, width, height ;
{
  if (dtype == CLOCK_IMAGE)
    {
      XSetFunction(cX->dpy, cX->svgc, GXclear) ;
      XCopyArea(cX->dpy, cX->xid[(int) svtype], cX->xid[(int) svtype],
                cX->svgc, 0, 0, width, height, 0, 0) ;
      XSetFunction(cX->dpy, cX->svgc, GXcopy) ;
    }
  else XClearArea(cX->dpy, cX->xid[(int) svtype], x, y, width, height, False) ;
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


void
ximage(dtype, dest, x, y, width, height, op, src)
enum drawing_type dtype ;
enum sv_type dest, src ;
enum op_type op ;
int x, y, width, height ;
{
  GC gc ;

  cX->gc_mask = GCFunction | GCStipple | GCTileStipXOrigin | GCTileStipYOrigin ;
  cX->gc_val.function = cX->opvals[(int) op] ;
  cX->gc_val.stipple = cX->xid[(int) src] ;
  cX->gc_val.ts_x_origin = x ;
  cX->gc_val.ts_y_origin = y ;
       if (dtype == CLOCK_IMAGE) gc = cX->svropgc ;
  else if (dest  == CLOCK_WIN)   gc = cX->ropgc ;
  else                           gc = cX->icongc ;
  XChangeGC(cX->dpy, gc, cX->gc_mask, &cX->gc_val) ;
  XFillRectangle(cX->dpy, cX->xid[(int) dest], gc, x, y, width, height) ;
}
 
 
void
xnumimage(x, y, width, height, src)
int src, x, y, width, height ;
{
  cX->gc_mask = GCFunction | GCStipple | GCTileStipXOrigin | GCTileStipYOrigin ;
  cX->gc_val.function = GXcopy ;
  cX->gc_val.stipple = cX->ixid[src] ;
  cX->gc_val.ts_x_origin = x ;
  cX->gc_val.ts_y_origin = y ;
  XChangeGC(cX->dpy, cX->ropgc, cX->gc_mask, &cX->gc_val) ;
  XFillRectangle(cX->dpy, cX->xid[(int) CLOCK_WIN], cX->ropgc,
                 x, y, width, height) ;
}
