
/*      Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
        Sun considers its source code as an unpublished, proprietary
        trade secret, and it is available only under strict license
        provisions.  This copyright notice is placed here only to protect
        Sun in the event the source is deemed a published work.  Dissassembly,
        decompilation, or other means of reducing the object code to human
        readable form is prohibited by the license agreement under which
        this code is provided to the user or company in possession of this
        copy.

        RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the 
        Government is subject to restrictions as set forth in subparagraph 
        (c)(1)(ii) of the Rights in Technical Data and Computer Software 
        clause at DFARS 52.227-7013 and in similar clauses in the FAR and 
        NASA FAR Supplement.
 */

/*
 * xview_space.c
 *
 * Global parameters needed for executing Xview
 */
#include <stdio.h>
#include <sys/param.h>
#include <sys/types.h>
#include <xview/xview.h>
#include <xview/canvas.h>
#include <xview/icon_load.h>
#include <xview/font.h>
#include <xview/panel.h>
#include <xview/scrollbar.h>
#include <xview/svrimage.h>
#include <xview/termsw.h>
#include <xview/text.h>
#include <xview/tty.h>
#include <xview/cms.h>
#include <xview/openmenu.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include "instb_defs.h"
#include "instb_types.h"
#include "instb_app.h"
#include "instb_category.h"
#include "instb_info_file.h"
#include "instb_ui.h"
#include "instb_xview.h"
#include "instb_xview_extern.h"
#include "instb_extern.h"



instb_base_objects      	Instb_base, *instb_base;
instb_curapp_pu_objects 	Instb_curapp_pu, *instb_curapp_pu;
instb_genprop_pu_objects        Instb_genprop_pu, *instb_genprop_pu;
instb_text_pu_objects        	Instb_text_pu, *instb_text_pu;
instb_cat_popup_objects 	Instb_cat_popup, *instb_cat_popup;
instb_app_menu_objects		Instb_app_menus, *instb_app_menus;

/* The graphical context needed for display */
GC		Instb_gc;
GC		Instb_tgc;
XGCValues	Gc_val;

/* Indicates color monitor */
BOOLEAN		Instb_color;

/* Color inheritance off of Base frame */
BOOLEAN		Instb_3d;

BOOLEAN		Instb_fixed;


/* Other color stuff, including Colormap */
int Instb_ncolors=COLORMAP_SIZE;               /* Number of colors */
unsigned long Instb_xcolors[COLORMAP_SIZE];	/* XVIEW-X11 Color Translation */

/* Font information */
Xv_font Instb_font;               /* Current font */
short Instb_fontwidth[96];         /* Current font character widths */
struct pr_size Instb_fontsize;     /* Width and height of standard character */
int Instb_maxwidth;		   /* Maximum width allowed */
Drawable Instb_app_image;
Drawable Instb_curapp_image;

/* Needed when repaint algorithm must be called from other than the notifier */
Display	*display;

/* For foreground and background colors */

unsigned long Foreground;
unsigned long Background;

/* Paint window standard width and height */
int Width;
int Height;
