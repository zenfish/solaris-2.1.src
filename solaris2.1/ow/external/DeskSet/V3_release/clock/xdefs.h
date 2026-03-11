
/*  @(#)xdefs.h	1.8 05 Dec 1991
 *
 *  The DeskSet clock     (XView/Xlib definitions).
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

#include <xview/xview.h>
#include <xview/panel.h>
#include <xview/cms.h>
#include <xview/font.h>
#include <xview/canvas.h>
#include <xview/notify.h>
#include <xview/svrimage.h>
#include <xview/xv_xrect.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xresource.h>

typedef struct Xobject {           /* XView/Xlib graphics object. */
  Frame               frame ;      /* Main clock frame. */
  Canvas              canvas ;
  Cms                 cms ;
  Canvas_paint_window pw ;
  Icon                icon ;
  Menu                menu ;
  Server_image        handspr ;
  Server_image        spotpr ;
  Server_image        dotspr ;
  Server_image        iconface ;
  Server_image        romface ;

  Server_image images[MAXIMAGES] ; /* Number images for digital clock */
  Drawable     ixid[MAXIMAGES] ;   /* Xlib handles for number images. */
  XFontStruct  *font[MAXFONTS] ;   /* Xlib handle to the fonts. */

  Frame      pframe ;              /* Clock properties frame. */
  Menu       tzmenu ;              /* Menu of available timezones. */
  Panel      panel ;

  Panel_item faceChoice ;          /* DIGITAL, ANALOG */
  Panel_item iconChoice ;          /* NORMAL, ROMAN */
  Panel_item digChoice ;           /* HOURS12, HOURS24 */
  Panel_item secondsToggle ;       /* Seconds toggle item */
  Panel_item dateToggle ;          /* Date toggle item */
  Panel_item timezone ;            /* Currently displayed time zone. */
  Panel_item tzbut ;               /* Abbreviated menu button of timezones. */
  Panel_item tzname ;              /* Name of time zone or NULL for local. */
  Panel_item stopwatch ;           /* Stopwatch: none|reset|start|stop. */
  Panel_item alarm ;               /* Alarm setting. */
  Panel_item hrval ;               /* Hour value for alarm to go off. */
  Panel_item minval ;              /* Minute value for alarm to go off. */
  Panel_item acommand ;            /* Command to run when alarm goes off. */
  Panel_item repeat ;              /* How often the alarm should be repeated. */  Panel_item hcommand ;            /* Command to run every hour. */

  Panel_item apply_button ;
  Panel_item reset_button ;
  Panel_item defaults_button ;

  Display *dpy ;                   /* Display id of the clock frames. */
  Drawable xid[MAXSVTYPES] ;       /* Xids for all frames and images. */
  GC gc ;                          /* Main drawing graphics context. */
  GC icongc ;                      /* Graphics context for icon rop. */
  GC iconlinegc ;                  /* Line GC for icon. */
  GC linegc ;                      /* Line GC for window. */
  GC ropgc ;                       /* Graphics context for rasterops. */
  GC svgc ;                        /* Main GC for 1 bit deep images. */
  GC svlinegc ;                    /* Line drawing GC for 1 bit deep images. */
  GC svropgc ;                     /* Rop GC for 1 bit deep images. */
  GC svtilegc ;                    /* Tile GC for 1 bit deep images. */
  XGCValues gc_val ;               /* Used to setup graphics context values. */
  XPoint dummyA[4] ;               /* To stored scaled digital "chars". */
  XPoint dummyB[4] ;
  XPoint dummyC[4] ;
  XPoint dummyD[4] ;
  XPoint dummyE[4] ;
  XPoint dummyF[4] ;
  XPoint dummyG[4] ;
  XPoint dummyH[4] ;
  XPoint dummyI[4] ;
  XPoint dummyJ[4] ;
  XPoint dummyK[4] ;
  XPoint dummyL[4] ;
  XPoint dummyM[4] ;
  XPoint dummyN[4] ;
  XPoint dummyO[6] ;
  XPoint *workingFont[MAXDIGCHARS] ;
  XrmDatabase desksetDB ;          /* Deskset resources database. */
  XrmDatabase rDB ;                /* Combined resources database. */
  char *home ;                     /* Pointer to user's home directory. */
  int opvals[MAXOPS] ;             /* Rasterop values used. */
  int screen ;                     /* Default graphics display screen. */
  int firstpaint ;                 /* TRUE for first valid canvas repaint. */
  int latest_analog_w ;            /* Don't redo init_analog() if match. */
  int latest_analog_h ;            /* Don't redo init_analog() if match. */
  int oldx ;                       /* X mouse position on "left down". */
  int oldy ;                       /* Y mouse position on "left down". */
  int repaint ;                    /* Set in clock_repaint_proc when ready. */
  unsigned int depth ;
  unsigned long backgnd ;          /* Default background color. */
  unsigned long foregnd ;          /* Default foreground color. */
  unsigned long gc_mask ;          /* Mask for graphics context values. */
  unsigned long wscolor ;          /* Workspace color (icon background). */
} XObject ;

typedef struct Xobject *ClockXlib ;
