#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_ext.h 1.9 91/06/19";
#endif
#endif

/*
 *	(c) Copyright 1989 Sun Microsystems, Inc. Sun design patents 
 *	pending in the U.S. and foreign countries. See LEGAL NOTICE 
 *	file for terms of the license.
 */

/*
 *	Externally available data structures for the text windows
 *
 * 	Copyright (c) 1989 by Sun Microsystems, Inc.
 */

#ifndef xview_text_ext_DEFINED
#define xview_text_ext_DEFINED

/*	(this moves from ours to XView for the cast 	*/
#define	SBar		void

/*	some status return declarations	*/

#define	TEXT_NOMATCH   -1
#define	TEXT_FAILURE	0
#define	TEXT_SUCCESS	1
#define	TEXT_UNIMPLM	2
#define	TEXT_SUC_VALUE	3

/*	these need to be the same in textsw/ttysw objects */
#define	STEXT_LEN	128
#define	PTEXT_LEN	100
#define	PDATA_LEN	4

/*	line storage definition		*/
typedef	struct	 tline_struct	{
  	struct tline_struct *next_line;	/* next  in the linked list	*/
	struct tline_struct *last_line;	/* prior in the linked list	*/
	char	       *text;		/* content of the line		*/
	char	       *attr;		/* optional character attributes*/
	int		buf_index;	/* index into global char count	*/
	int		line_index;	/* line number of current line	*/
	unsigned short	flags;		/* state/status flags of line	*/
	unsigned short	length;		/* valid length of the line	*/
	unsigned short	alloc_length;	/* allocated length of the line */
} TLine;

/*	this is used for the selection markers		*/
typedef	struct		{
	TLine	       *tline;		/* pointer to line selected	*/
	int		tindex;		/* char index into this line	*/
} Textob_index;

/*	this is used for potential glyphs on marks	*/
typedef	struct	textsw_glyph	{
	Pixrect		*pixdata;
	int		X, Y;
	int		operation;
	int		flags;
} TGlyph;

/*	this is used for programmatic markers		*/
typedef	struct	textsw_marker	{
	struct textsw_marker *next_mark;
	Xv_opaque	mark_id;
	int		mindex;
	int		lindex;
	TLine		*tline;
	int		tindex;
	TGlyph		*glyph;
	short		move_at_insert;
	short		is_glyph_mark;
} TMarker;

/*	this is used for the direction of finds		*/
typedef	enum	{
	FindForward,
	FindBackward,
	FindExpand
} Textsw_find_dir;


/*	this tells us about selection local		*/
typedef	enum	{
	FullyOnscreen,
	FullyAbove,
	FullyBelow,
	PartiallyAbove,
	PartiallyBelow,
	BothSides,
	Inactive
} Textsw_selmode;

 
/*	what type of secondary selection pends?		*/
typedef	enum	{
	SelectionNone,
	SelectionCut,
	SelectionCopy,
	SelectionPaste
} Textsw_seltype;


/*	view level specific information		*/
typedef	struct	textsw_view_struct	{
	Xv_opaque	public_self;	/* pointer to self (needed?)	*/
	int		ViewMagic;	/* magic number for a view	*/
	struct textsw_view_struct *next_view; /* next  view in the linked-list*/
	struct textsw_view_struct *last_view; /* prior view in the linked-list*/
	struct textsw_struct *parent;	/* pointer to the textsw obj	*/
	TLine	       *first_vis;	/* first line that is in view	*/
	TLine	       *last_vis;	/* last  line that is in view	*/
	int		first_line;	/* number of the first line	*/
	int		num_lines;	/* number of lines in the view	*/
	int		view_flags;	/* data flags for the view	*/
	int		X, Y, W, H;	/* location in parent and size  */
	Xv_opaque	win_fd;		/* xview window file descriptor */
	Window		win;		/* window associated with view	*/
	SBar		*sbar;		/* scrollbar of the view	*/
} Textob_view;

/*	selection buffer created upon select	*/
typedef	struct	textsw_select		{
	short		is_used;	/* if the selection buffer used	*/
	char	       *buffer;		/* pointer to the char array	*/
	int		buflen;		/* length of the char array	*/
} TSelect;

/*	per textsw internal data information	*/
typedef	struct	textsw_struct	{
  	Xv_opaque       public_self;	/* pointer to itself		*/
	int		Magic1;		/* magic number if needed	*/
	int		X, Y, W, H;	/* location in parent and size  */
	Display	       *dpy;		/* display connection 		*/
	Window		win;		/* window for the object 	*/
	Window		parent_win;	/* window of the parent object	*/
	
	TLine	       *first_line;	/* first line in the buffer	*/
	TLine	       *last_line;	/* last  line in the buffer	*/
	TLine	       *first_vis;	/* first line visible on screen	*/
	TLine	       *last_vis;	/* last  line visible on screen	*/
	TLine	       *current;	/* current line for edit	*/
	TLine	       *last_before_ca;	/* last top line before ca mode */

	SBar	       *sbar;		/* scrollbar for current view	*/
	Xv_opaque	frame;		/* current frame		*/
	Xv_opaque	screen;		/* current screen		*/
	Xv_opaque	server;		/* server object		*/
	Xv_opaque	window_fd;	/* window object		*/
	Xv_opaque	paint_win;	/* paint window			*/

	/*	menu information	*/
	Xv_opaque	menu, tty_menu, text_menu;
	Xv_opaque      *menu_table; 
	Xv_opaque      *sub_menu_table;

	/* 	notify procedures	*/
	Xv_opaque	notify_proc;	/* procedure for normal notify	*/
	Xv_opaque	view_notify_proc;/*procedure for view notify	*/
	
	int		cline,  cchar, lchar, bchar;
	                                /* current line, char indecies  */
	int		cwidth, cheight;/* size of a character		*/
	int		num_views;	/* number of current views	*/
	int		num_lines;	/* number of lines in primary vw*/
	int 		num_chars;	/* number chars wide (max)	*/
	int		num_scrolled;	/* number lines scrolled frm top*/

	                                /** misc booleans for session  **/
	short		is_caret_render;/* is the caret is onscreen?	*/
	short		is_active;	/* is the input window active?	*/
	short		is_mapped;	/* is the window mapped?	*/
	short		is_nonvisible;	/* changes are not repainted	*/
	short		is_numbered;	/* char indecies are synched	*/
	short		is_line_pending;/* TRUE if there are underlines */

	                                /** booleans for behavior mode **/
	short		is_full_hilight;/* if true hilight to right marg*/
	short		is_jump_scroll;	/* true if jump when scrolling	*/
	short		is_buf_line;	/* true if buffering single line*/

	                                /** booleans to flag changes   **/
	short		is_line_change;	/* true if lines were add/deletd*/
	short		is_caret_change;/* true if caret local unknown	*/
	short		is_scroll_change;
	                                /* true if scrollbar needs rendr*/
	short		is_scroll_recalc;
					/* true if need complete rethink*/
	short		is_offscreen_caret;
					/* true if no caret visible	*/
	short		is_file_loaded;	/* true if a file has been loded*/
	short		is_load_pending;/* true if we expect to load fil*/
	short		is_view_getset;	/* true if xv_get/set for view	*/
	short		is_initialized;	/* true once successfully inited*/

	                                /** booleans for tty/pty state **/
	short		is_tty_inited;	/* true if there is a tty around*/
	short		is_tty_mode;	/* true if filter thru pty/tty	*/
	short		is_pty_pending;	/* true if expecting pty output	*/
	short		is_pty_avail;	/* true if pty output available	*/

	                                /** booleans for ttysw insert  **/
	short		is_ca_mode;	/* true if fullpage ttysw mode	*/
	short		is_attr_mode;	/* true if attribute mode	*/
	char		text_attr_mode; /* current attributes for text	*/

	/* the following are all added for the programatic needs of the
	   new textsw rewrite. these go in parallel to those things that
	   are tweakable or readable by the user process. they are named
	   after those names in the documentation for the xv_get/set rou-
	   tines and the existing documentation applies. in addition to the
	   variables needed for get/set are also those things that can be
	   changed within the scope of the defaults file. all of the following
	   are directly the result of the needs of compatablity with the
	   old package (as opposed to the explicit support needs of the
	   new rewrite). they are in sorted alphabetical order also.
	   */

	char		key_delete_char;
	char		key_delete_line;
	char		key_delete_word;
	char	       *alternate_ttyswrc;
	char	       *delimiter_chars;
	char	       *directory_name;
	char	       *extras_menu_filename;
	char	       *file_name;
	int		again_limit;
	int		auto_scroll_by;
	int		bold_style;
	int		checkpoint_frequency;
	int		history_limit;
	int		inverse_style;
	int		line_break;
	int		lower_context;
	int		max_document_size;
	int		memory_maximum;
	int		mouse_delta_pixels;
	int		multi_click_space;
	int		multi_click_timeout;
	int		underline_style;
	int		undo_limit;
	int		upper_context;
	int	       *usr_status;
	short		append_only;
	short		adjust_is_pending_delete;
	short		again_recording;
	short		auto_indent;
	short		blink_caret;
	short		browsing;
	short		confirm_overwrite;
	short		control_chars_use_font;
	short		disable_cd;
	short		disable_load;
	short		display_control_chars;
	short		edit_count;
	short		enable_edit;
	short		enable_scrollbar;
	short		is_frozen;
	short		ignore_limit;
	short		insert_makes_visible;
	short		line_break_action;
	short		modified;
	short		page_mode;
	short		read_only;
	short		retained;
	short	        store_changes_file;
	short		tab_width;
	short		use_alternate_ttyswrc;
	Xv_opaque	client_data;

	int		Magic2;		/* another magic number in middl*/

	void	       *tty_object;	/* opaque pointer to tty object	*/

	short		click_level;	/* level of the multi-click	*/
	Time		click_timeout;	/* time (msec) between multi-clk*/
	Time		last_time;	/* time of the last click	*/

	/* this is selection info. this is cluster as three groups of	*/
	/* data. the first is for the primary selection, the second is	*/
	/* for the secondary selection. the third us used as a storage	*/
	/* location for the change that we do when using the primary	*/
	/* variables for the secondary logic. 				*/

	/* (yes, Virginia, shorts should be grouped.. clear though, eh?)*/

	short		is_secondary;	/* true if secondary selection	*/
	int		save_insert_pt;	/* used for secondary insert pt	*/

	/* primary -- active */
	short		is_selected;	/* there is a current selection	*/
	Textob_index	sel_start;	/* start of the current selectn */
	Textob_index	sel_end;	/* end   of the current selectn */
	TSelect		sel_primary;	/* primary selection info	*/

	/* secondary */
	short		is_2nd_selected;/* there is a secondary also	*/
	Textob_index	sel_2nd_start;	/* start of the secondary select*/
	Textob_index	sel_2nd_end;	/* end   of the secondary select*/
	TSelect		sel_secondary;	/* secondary selection info	*/

	/* bank swap storage */
	short		sel_save_selected;
	Textob_index	sel_save_start;	/* save start selection for swap*/
	Textob_index	sel_save_end;	/* save start selection for swap*/
	TSelect		sel_save;	/* save the actual select info	*/

	/* transitory for selection logic */
	Textsw_seltype	sel_type;	/* what type of secondary active*/
	Textsw_selmode	sel_mode;	/* relativity of current selectn*/

	Textsw_find_dir	find_direction;	/* forward/backward/expand find */

	short		marks_active;	/* true if there are marks!	*/
	int		next_mark_num;	/* next available marker number	*/
	TMarker        *first_mark;	/* first marker user has placed	*/

	int		last_x, last_y;	/* last click placement in x,y	*/
	int		last_tline, last_tindex;
					/* last click in line/char	*/
	int		last_state;	/* last multi-click state	*/

	int		total_chars;	/* number of characters in bufr */
	int		total_lines;	/* number of lines in buffer	*/
					/* (these not always maintaind!)*/

	Font		fid;		/* pointer to the current font	*/
	GC		gc;		/* text rendering GC		*/

	char	       *font_name;	/* name of the font loaded	*/
	XFontStruct    *font_info;	/* info on the loaded font	*/
	Xv_opaque	pixfont;	/* the XView format font ptr	*/
	int		ascent,descent;	/* local copies of size		*/
	int		lmargin,rmargin;/* left and right margins	*/
	int		tmargin,bmargin;/* top  and bottome margins	*/

	int		foreground;	/* foreground color used	*/
	int		background;	/* background color used	*/
	int		border;		/* border     color used	*/
	int		pointer;        /* pointer    color used	*/

	/* this is how the views are managed */
	Textob_view    *f_view;		/* first view in chain		*/
	Textob_view    *l_view;		/* last view in chain		*/
	Textob_view    *c_view; 	/* current view active		*/


	/* these are used for the file editor portion of the textsw..	*/
	struct textsw_struct *textedit;	/* text editor window		*/
	Xv_opaque	textedit_panel;	/* panel button items off here	*/

	/* these change for each time we do dispatch, and are used by it*/
	int		action;		/* current action to dispatch	*/
	int		subaction;	/* subaction for tty actions	*/
	char		action_char;	/* character field for action	*/
	char		action_text[PTEXT_LEN];
					/* text field to augment action	*/
 	int		action_data[PDATA_LEN];
					/* int field to augment action	*/
	int		status;		/* status of last error code	*/
	XEvent	       *xevent;		/* event from the X stream 	*/
	Event	       *nevent;		/* event from the notifier	*/

	int		Magic3;		/* final magic number at end	*/
} Textob;


extern	char	       *txt_calloc();
extern	void		txt_free();

#endif xview_text_ext_DEFINED
