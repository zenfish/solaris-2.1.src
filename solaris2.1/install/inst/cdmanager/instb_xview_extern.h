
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
 * instb_xview_extern.h
 * externals that do pertain to xview
 */
extern instb_base_objects      		Instb_base, *instb_base;
extern instb_curapp_pu_objects 		Instb_curapp_pu, *instb_curapp_pu;
extern instb_genprop_pu_objects        	Instb_genprop_pu, *instb_genprop_pu;
extern instb_text_pu_objects        	Instb_text_pu, *instb_text_pu;
extern instb_cat_popup_objects 		Instb_cat_popup, *instb_cat_popup;
extern instb_app_menu_objects		Instb_app_menus, *instb_app_menus;

extern GC		Instb_gc;
extern GC		Instb_tgc;
extern XGCValues	Gc_val;

extern int Instb_ncolors;
extern unsigned char Instb_red[];
extern unsigned char Instb_green[];
extern unsigned char Instb_blue[];
extern unsigned long  Instb_xcolors[];

extern BOOLEAN	Instb_color;
extern BOOLEAN	Instb_3d;
extern BOOLEAN	Instb_fixed;

extern Xv_Font Instb_font;
extern short Instb_fontwidth[];
extern struct pr_size Instb_fontsize;
extern int Instb_maxwidth;
extern Drawable Instb_app_image;
extern Drawable Instb_curapp_image;
extern Display	*display;
extern unsigned long Foreground;
extern unsigned long Background;

extern int Height;
extern int Width;
