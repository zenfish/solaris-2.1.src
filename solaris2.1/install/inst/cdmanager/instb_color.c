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

#include <sys/types.h>
#include <sys/file.h>
#include <xview/xview.h>
#include <xview/panel.h>
#include <xview/tty.h>
#include <xview/textsw.h>
#include <xview/canvas.h>
#include <xview/alert.h>
#include <xview/scrollbar.h>
#include <xview/cursor.h>
#include <xview/svrimage.h>
#include <xview/server.h>
#include <xview/cms.h>
#include <xview/font.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include "instb_types.h"
#include "instb_defs.h"
#include "instb_ui.h"
#include "instb_xview.h"
#include "instb_xview_extern.h"



instb_set_colormap(obj, color_index)
	Xv_opaque obj;
	short color_index;
{
	unsigned long	*xpixels;
	int		i;
	Xv_Singlecolor	Instb_colors[COLORMAP_SIZE];
	static Cms	cms;

	static short Colormap_set = 0;

	if (Instb_color) {
	  if (!Colormap_set) {
	    Instb_colors[WHITE].red = 255;   Instb_colors[WHITE].green = 255; Instb_colors[WHITE].blue = 255;
	    Instb_colors[BLACK].red = 0;     Instb_colors[BLACK].green = 0;   Instb_colors[BLACK].blue = 0;
	    Instb_colors[RED].red = 255;     Instb_colors[RED].green = 0;     Instb_colors[RED].blue = 0;
	    Instb_colors[GREEN].red = 0;     Instb_colors[GREEN].green = 255; Instb_colors[GREEN].blue = 0;
	    Instb_colors[BLUE].red = 0;      Instb_colors[BLUE].green = 0;    Instb_colors[BLUE].blue = 255;
	    Instb_colors[MID_BLUE].red = 88;  Instb_colors[MID_BLUE].green = 230;Instb_colors[MID_BLUE].blue = 255; 
	    Instb_colors[PURPLE].red = 176;  Instb_colors[PURPLE].green = 0;  Instb_colors[PURPLE].blue = 255;
	    Instb_colors[FG].red = 0;  Instb_colors[FG].green = 0;  Instb_colors[FG].blue = 0;

	    cms = xv_create(0, CMS,
		    CMS_CONTROL_CMS,	TRUE,
		    CMS_SIZE,		COLORMAP_SIZE + CMS_CONTROL_COLORS,
		    CMS_COLORS,		Instb_colors,
		    0);
	}
	else {
		xv_set(cms, CMS_COLORS, Instb_colors, 0);
	}
	xv_set(obj,
		WIN_CMS, cms,
		WIN_BACKGROUND_COLOR, 	CMS_CONTROL_COLORS + color_index,
		0);
 	/* Get XView - X color translation table */
	xpixels = (unsigned long  *)xv_get(obj, WIN_X_COLOR_INDICES);
	for (i=0; i<Instb_ncolors; i++){
		Instb_xcolors[i] = xpixels[i + CMS_CONTROL_COLORS];
  	}
	 Colormap_set = 1;
    }
}
