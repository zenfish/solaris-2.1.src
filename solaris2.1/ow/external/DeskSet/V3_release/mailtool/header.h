/* @(#)header.h	2.7 - 92/01/28 */

/* header.h */

/*
 * Our long term desire is to eliminate global data, and to allow
 * multiple header windows.  I'm sure that this structure will grow
 * with time; for now it can evolve to track useful data
 */

#include <xview/xview.h>
#include <xview/font.h>
#include "../maillib/obj.h"

struct header_data {
	struct view_window_list *hd_vwl;
	struct folder_obj *hd_folder;

	Xv_opaque	hd_frame;
	Xv_opaque	hd_canvas;
	Xv_opaque	hd_paintwin;
	Xv_opaque	hd_scrollbar;
	Xv_opaque	hd_dropsite;
	Xv_opaque	hd_cmdpanel;
	Xv_Font		hd_textfont;
	Xv_opaque	hd_textfontset;	/* only for I18N level 4 */
	Xv_opaque	hd_screen;
	void		*hd_al;

	/* data needed for find functionality.  In a perfect world,
	 * this would be an opaque object
	 */
	Xv_opaque	hd_findframe;
	Xv_opaque	hd_findselect;
	Xv_opaque	hd_findforward;

	Drawable	hd_drawable;
	Drawable	hd_icon_drawable;
	Display		*hd_display;
	GC		hd_gc;
	GC		hd_cleargc;
	GC		hd_icongc;
	GC		hd_attachgc;
	int		hd_foreground;
	int		hd_background;

	int		hd_last_x;	/* position of last mouse click */
	int		hd_last_y;	/* for dnd */

	int		hd_lineheight;	/* how tall is each line */
	int		hd_maxlines;	/* the max # of lines in a canvas */
	char		hd_toomanylines;/* TRUE if there are too many times */

	char		hd_looking_for_dnd; /* 2nd click; checking for dnd */
	char		hd_selection_drag;
	char		hd_copy : 1;	/* TRUE if drag for copy */
	char		hd_cache_vw : 1;/* TRUE to cache 1 view window */

	void	(*hd_old_compute_proc)();
};


extern int KEY_HEADER_DATA;

extern struct header_data *mt_get_header_data();
extern void mt_set_header_data();


