/*
 *  @(#)fm.extern.h	4.3 22 Jan 1992
 *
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

#include <xview/font.h>

#ifdef UI_STUDY
	extern int ui_key ;	/* identifies UI client data */
#endif UI_STUDY

extern char *xv_version ;       /* XView variable showing library version */
extern char **environ ;         /* Program environment variables. */
extern int errno;

extern char *getenv(), *getcwd() ;
extern char *strcat(), *strchr(), *strcpy(), *strncpy();
extern char *strrchr(), *strtok();
extern char *sys_errlist[], *fm_malloc(), *fm_showerr();
extern char *unique_filename() ;
extern char *expand_keywords() ;	/* expand $FILE and $ARG in a string */

extern struct dirent *readdir();
extern time_t time();

extern Boolean is_dnd_target();

extern int fm_expand_all_nodes();
extern int fm_find_object();
extern int fm_hide_node(); 		/* Hide notify proc */
extern int fm_open_folder();
extern int fm_paste();
extern int fm_props();
extern int fm_set_root(); 		/* Change root proc */
extern int run_cmd();			/* run a UNIX command */

extern void add_tree_entry();
extern void adjust_tree();
extern void delete_wastebasket();
extern void do_new_dnd_drop();
extern void file_rop();
extern void file_stencil();
extern void fm_addparent_button();
extern void fm_copy_to_shelf();
extern void fm_create_folder_canvas();
extern void fm_cut_to_shelf();
extern void fm_cut_to_wastebasket();
extern void fm_link_to_shelf();
extern void fm_remote_transfer();
extern void fm_set_filemenu() ;
extern void fm_switch_tree();
extern void frame_get_rect();
extern void remove_tree_entry();
extern void stop_editing();
extern void file_info_popup();		/* file properties popup */
extern void write_cmdline();

extern Fm_Object Fm ;

extern Drawable Txid;
extern Drawable get_bitmap_content() ;  /* display X bitmap file contents. */
extern Drawable get_icon_content() ;    /* displays Sun icon contents */
extern Drawable get_raster_content() ;	/* displays rasterfile contents */
extern Drawable get_xpm_content() ;     /* displays XPM file contents. */
extern XRectangle compress_damage();

extern Tree_Pane_Object *path_to_node();

/* XXX extern Server_image Fm_Mticon[]; */
extern Server_image Fm_sv_icon[];
extern Server_image server_image();

extern int Scroll_increment;            /* Differs for list/icon */

/* Properties */

extern File_Pane_Object *get_first_selection();

extern int Fm_nbind;            	/* # of bound objects */
extern Bind_Object Fm_bind[];            	/* array of bound objects */
extern int Fm_nappbind;         	/* # of sorted application icons */

extern char *display_name ;             /* Possible X11 display information. */
extern char Path_p[];
extern char *Path_s[2];
extern int  nochars;
extern Panel_item Path_item;
