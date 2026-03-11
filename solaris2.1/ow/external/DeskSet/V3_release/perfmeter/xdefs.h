
/*  @(#)xdefs.h 1.8 92/02/12 Copyright (c) Sun Microsystems Inc. */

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

#include <xview/xview.h>
#include <xview/notice.h>
#include <xview/font.h>
#include <xview/panel.h>
#include <xview/svrimage.h>
#include <xview/xv_xrect.h>
#include <xview/cms.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xresource.h>

typedef struct {
  Panel_item  track_name ;
  Panel_item  track_type ;
  Panel_item  dir_type ;
  Panel_item  disp_type ;
  Panel_item  graph_type ;
  Panel_item  machine ;
  Panel_item  machine_name ;
  Panel_item  sampletime ;
  Panel_item  stime_secs ;
  Panel_item  hour_hand ;
  Panel_item  htime_secs ;
  Panel_item  do_log ;
  Panel_item  minute_hand ;
  Panel_item  mtime_secs ;
  Panel_item  log_name ;
  Panel_item  apply_but ;
  Panel_item  def_but ;
  Panel_item  reset_but ;
} pm_propitems ;

typedef struct Xobject {          /* XView/Xlib graphics object. */
  Canvas canvas ;
  Canvas_paint_window pw ;
  Cms cms ;
  Frame frame ;
  Frame pm_props_frame ;
  Icon meter_icon ;
  Menu pm_menu ;
  Panel pm_props_panel ;
  Panel_item cur_item ;
  pm_propitems *items ;
  Server_image sv_icon_image, sv_icon_mask_image ;

  Display *dpy ;              /* Display ids of perfmeter frames. */
  Drawable images[3] ;        /* Server images blitted onto the display. */
  Drawable wid ;              /* Xid for perfmeter open window. */
  GC gc ;                     /* Main drawing graphics context. */
  GC ropgc ;                  /* Graphics context for rops. */
  Window root ;
  XFontStruct *font ;         /* Xlib handle to the font. */
  XGCValues gc_val ;          /* Used to setup graphics context values. */
  XrmDatabase desksetDB ;     /* Deskset resources database. */
  XrmDatabase rDB ;           /* Combined resources database. */
  char *home ;                /* Pointer to user's home directory. */
  int ch_ascent ;             /* Character ascent of current font. */
  int firstpaint ;            /* TRUE for first valid canvas repaint. */
  int meter_client ;
  int opvals[2] ;             /* Rasterop values used. */
  int props_item_key ;
  int repaint ;               /* Set in canvas_repaint when ready. */
  int screen ;                /* Default graphics display screen. */
  int started ;               /* Kludge to prevent excessive repainting. */
  unsigned long backgnd ;     /* Default background color. */
  unsigned long foregnd ;     /* Default foreground color. */
  unsigned long gc_mask ;     /* Mask for graphics context values. */

  unsigned long palette[MAXMETERS+1] ;   /* Xlib color palette. */
} XObject ;

typedef struct Xobject *XVars ;
