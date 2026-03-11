#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_impl.h 1.19 92/03/10";
#endif
#endif

/*
 * (c) Copyright 1991 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * txt2_impl.h  
 *
 * This file contains all the internal declarations for the TEXTSW2 package.
 * The TEXTSW2 package is made up of two main functions: a Text Editor ("txt2"
 * prefix) and a Terminal Emulator ("tty2" prefix).
 * 
 */

#ifndef xview_txt2_impl_DEFINED
#define xview_txt2_impl_DEFINED


/*
 **********************************************************************
 * Include Files
 **********************************************************************
 */

#include <sys/errno.h>
#ifdef SVR4
#include <sys/machtypes.h>	/* BUG work around: required for file.h */
#endif /* SVR4 */
#include <sys/file.h>
#include <sys/ioctl.h>
#include <sys/time.h>	/* must preceed resource.h */
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/stream.h>
#include <sys/wait.h>
#include <ctype.h>
#include <pwd.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <pixrect/pixrect.h>
#include <xview/base.h>
#include <xview/frame.h>
#include <xview/openmenu.h>
#include <xview/rectlist.h>
#include <xview/scrollbar.h>
#include <xview/sel_pkg.h>
#include <xview/textsw2.h>
#include <xview/tty2.h>		/* should be eliminated */
#include <xview_private/i18n_impl.h>
#include <xview_private/portable.h>
#include <xview_private/txt2_actions.h>
#include <xview_private/txt2_ctype.h>


/*
 *********************************************************************
 * Definitions and Macros 
 *********************************************************************
 */

#define TEXTSW_PRIVATE(t)	XV_PRIVATE(Textob, Xv_textsw, t)
#define	TEXTSW_PUBLIC(t)	XV_PUBLIC(t)

#ifdef DEBUG
Pkg_private void *txt2_calloc();
Pkg_private void *txt2_malloc();
#define txt2_alloc(t) \
  ((( xv_alloc_save_ret = (void *)txt2_calloc( 1, sizeof( t ))) ? (void)0 : \
    xv_alloc_error()) \
   , xv_alloc_save_ret )
#else
#define txt2_calloc(num, size) xv_calloc(num, size)
#define txt2_malloc(size) xv_malloc(size)
#define txt2_alloc(t) xv_alloc(t)
#endif /* DEBUG */

/* Status return definitions */
#define	TEXT_NOMATCH   -1
#define	TEXT_FAILURE	0
#define	TEXT_SUCCESS	1
#define	TEXT_UNIMPLM	2
#define	TEXT_SUC_VALUE	3

/* Error definitions */
#define	FIRST_ERROR_NUM		2000
#define	TEXT_ERR_NO_MEMORY	(FIRST_ERROR_NUM +  0)
#define	TEXT_ERR_BAD_FONT	(FIRST_ERROR_NUM +  1)
#define	TEXT_ERR_LOAD_FILE	(FIRST_ERROR_NUM +  2)
#define	TEXT_ERR_SAVE_FILE	(FIRST_ERROR_NUM +  3)

/* Note: these need to be the same in textsw/ttysw objects */
#define	STEXT_LEN	128
#define	PTEXT_LEN	100
#define	PDATA_LEN	4

/* Note: The followed are copied from the original textsw implementation. */
#define	TEXTSW_INFINITY	((Textsw_index)0x77777777)
#define	TEXTSW_MAGIC_NUMBER	12345678
#define	TEXTSW_DELIMITERS	" \t,.:;?!\'\"`*/-+=(){}[]<>\\|~@#$%^&"

/* Bit settings for buffer flags */
#define	TEXT_EDITTED	0x0000

/*
 * Bit settings for line flags
 */

/* --- Bit settings for character attributes.  Character attributes are only
 * used in cursor addressable ttysw mode.
 */
#define	TEXT_BOLD	0x00000001
#define	TEXT_ITALIC	0x00000002
#define	TEXT_UNDERLINE	0x00000004
#define	TEXT_INVERSE	0x00000008
#define	TEXT_PLAIN	0x00000010
#define	TEXT_CHR_ATTR	0x0000000F  /* non-plain character attributes mask */
#define	TEXT_CHR_MASK	0x0000001F  /* all character attributes mask */

/* --- General state flags for text */
#define	TEXT_EXTENT	0x00000020  /* FALSE = implied NEWLINE at end of text */
#define	TEXT_GLYPHED	0x00000040
#define	TEXT_MARKED	0x00000080
#define	TEXT_TAB_INVLD	0x00000100
#define	TEXT_TAB_PRESNT	0x00000200

/* --- Cursor Addressable (a.k.a., fullscreen, or "ca") mode flags */
#define	TEXT_VISIBLE	0x00000400
#define	TEXT_CA_LINE	0x00000800
#define	TEXT_FIRST_CA	0x00001000

/* --- Primary selection flags */
#define	TEXT_SELECTP	0x00002000
#define	TEXT_ENDPNTP	0x00004000

/* --- Secondary selection flags */
#define	TEXT_SELECTS	0x00008000
#define	TEXT_ENDPNTS	0x00010000
#define	TEXT_QUICK_MOVE 0x00020000  /* set: Quick Move; clear: Quick Copy */




/* Shortcuts to read the flag settings */
#define	EXTENT(a)	(((a)->flags & TEXT_EXTENT) 		!= 0)
#define	VISIBLE(a)	(((a)->flags & TEXT_VISIBLE) 		!= 0)
#define	CHR_ATTR(a)	(((a)->flags & TEXT_CHR_ATTR) 		!= 0)
#define	IS_LINE_CA(a)	(((a)->flags & TEXT_CA_LINE) 		!= 0)
#define	IS_FIRST_CA(a)	(((a)->flags & TEXT_FIRST_CA) 		!= 0)
#define	MARKED(a)	(((a)->flags & TEXT_MARKED) 		!= 0)
#define	GLYPHED(a)	(((a)->flags & TEXT_GLYPHED) 		!= 0)
#define	TAB_INVALID(a)	(((a)->flags & TEXT_TAB_INVLD) 		!= 0)
#define	TAB_PRESENT(a)	(((a)->flags & TEXT_TAB_PRESNT)		!= 0)

/* Selection flag macros */
#define	PRIMARY(a)	(((a)->flags & TEXT_SELECTP) 		!= 0)
#define	SECONDARY(a)	(((a)->flags & TEXT_SELECTS) 		!= 0)
#define	PRIMARY_END(a)	(((a)->flags & TEXT_ENDPNTP) 		!= 0)
#define	SECOND_END(a) 	(((a)->flags & TEXT_ENDPNTS) 		!= 0)
#define	QUICK_MOVE(a)	(((a)->flags & TEXT_QUICK_MOVE)		!= 0)
#define	SELECTED(a)	(((a)->flags & (TEXT_SELECTP|TEXT_SELECTS))!= 0)
#define	ENDPNTE(a)	(((a)->flags & (TEXT_ENDPNTP|TEXT_ENDPNTS))!= 0)
#define	SEL_BOTH(a)	(PRIMARY(a) && SECONDARY(a))

/* Selection levels for clicks on the same area */
#define	TEXT_SEL_NONE	0
#define	TEXT_SEL_CHAR	1
#define	TEXT_SEL_WORD	2
#define	TEXT_SEL_LINE	3
#define	TEXT_SEL_DOC	4

/* Indices into selection information */
#define	TSEL_PRIMARY	0
#define	TSEL_SECONDARY	1

/* Selection byte offset start and end points */
#define	SEL_START_INDEX(textsw, sel_index)	\
    (textsw->sel_start[sel_index].tline->buf_index + \
     textsw->sel_start[sel_index].index)

#define	SEL_END_INDEX(textsw, sel_index) \
    (textsw->sel_end[sel_index].tline->buf_index + \
     textsw->sel_end[sel_index].index)

/* Stuff for markers */
#define	MARKER_STARTNUM	10000


/*
 * Flag values for TEXTSW_NOTIFY_LEVEL attribute.
 */
#define	TEXTSW_NOTIFY_NONE		0x00
#define	TEXTSW_NOTIFY_DESTROY_VIEW	0x01
#define	TEXTSW_NOTIFY_EDIT_DELETE	0x02
#define	TEXTSW_NOTIFY_EDIT_INSERT	0x04
#define	TEXTSW_NOTIFY_EDIT		(TEXTSW_NOTIFY_EDIT_DELETE | \
					 TEXTSW_NOTIFY_EDIT_INSERT)
#define	TEXTSW_NOTIFY_PAINT		0x08
#define	TEXTSW_NOTIFY_REPAINT		0x10
#define	TEXTSW_NOTIFY_SCROLL		0x20
#define	TEXTSW_NOTIFY_SPLIT_VIEW	0x40
#define	TEXTSW_NOTIFY_STANDARD		0x80
#define	TEXTSW_NOTIFY_ALL		(TEXTSW_NOTIFY_DESTROY_VIEW | \
					 TEXTSW_NOTIFY_EDIT	    | \
					 TEXTSW_NOTIFY_PAINT	    | \
					 TEXTSW_NOTIFY_REPAINT	    | \
					 TEXTSW_NOTIFY_SCROLL	    | \
					 TEXTSW_NOTIFY_SPLIT_VIEW   | \
					 TEXTSW_NOTIFY_STANDARD)

#define	TEXTSW_ATTR_RECT_PAIR		ATTR_TYPE(ATTR_BASE_RECT_PTR, 2)
#define	TEXTSW_ATTR_REPLACE_5		ATTR_TYPE(ATTR_BASE_INT, 5)

/* globally understood, locally defined... 	 */
#define	TRUE		1
#define	FALSE		0
#define	SYSERR	       -1
#define	TTY_SUCCESS	1
#define	TTY_FAILURE	0
#define	PNAME_LEN	32

/* these need to be aligned in the textsw and ttysw objects */
#define	PTEXT_LEN	100
#define	PDATA_LEN	4

/* default sizes for the pty read/write buffers	 */
#define	DEF_PTY_W_BUFS	4
#define	DEF_PTY_R_BUFS	4
#define	DEF_PTY_W_SIZE	32
#define	DEF_PTY_R_SIZE	2048
#define	DEF_EXEC_CMD	"/bin/csh"

/* errors are currently defined here		 */
#define	TTY_FIRST_ERROR		3000
#define	TTY_ERR_NO_MEMORY	(TTY_FIRST_ERROR+  1)
#define	TTY_ERR_NO_SLOTS	(TTY_FIRST_ERROR+  2)
#define	TTY_ERR_CANT_FORK	(TTY_FIRST_ERROR+  3)
#define	TTY_ERR_NO_FREE_BUF	(TTY_FIRST_ERROR+  4)
#define	TTY_ERR_PTY_READ	(TTY_FIRST_ERROR+  5)
#define	TTY_ERR_PTY_WRITE	(TTY_FIRST_ERROR+  6)
#define	TTY_ERR_PTY_EOF		(TTY_FIRST_ERROR+  7)

/* errors that are understood by the slave process	 */
#define	TTY_ERR_IOCTL 		(TTY_FIRST_ERROR+100)
#define	TTY_ERR_BAD_MODE	(TTY_FIRST_ERROR+101)
#define	TTY_ERR_GET_PASSWD	(TTY_FIRST_ERROR+102)
#define	TTY_ERR_OPEN_CONTROL	(TTY_FIRST_ERROR+103)
#define	TTY_ERR_EXECVE		(TTY_FIRST_ERROR+104)
#define	TTY_ERR_OPEN_TTY	(TTY_FIRST_ERROR+105)
#define	TTY_ERR_DUP1		(TTY_FIRST_ERROR+106)
#define	TTY_ERR_DUP2		(TTY_FIRST_ERROR+107)

/*
 * Types of bold and underline supported.
 */
#define TTYSW_BOLD_NONE			0x0
#define TTYSW_BOLD_OFFSET_X		0x1
#define TTYSW_BOLD_OFFSET_Y		0x2
#define TTYSW_BOLD_OFFSET_XY		0x4
#define TTYSW_BOLD_INVERT		0x8
#define TTYSW_BOLD_MAX			0x8

/*
 * Modes for invert and underline
 */
#define TTYSW_ENABLE			0x0
#define TTYSW_DISABLE			0x1
#define TTYSW_SAME_AS_BOLD		0x2

/*
 * Forms of key re-mapping
 */
#define	TEXTSW_TEXT_FILTER		0
#define	TEXTSW_TEXT_SMART_FILTER	1
#define	TEXTSW_TEXT_MACRO		2
#define	TEXTSW_TTY_MAP_INPUT		3
#define	TEXTSW_TTY_MAP_OUTPUT		4
#define	TEXTSW_NO_MAP			32767

#define	LEFT_MARGIN	15
#define	RIGHT_MARGIN	15
#define	TOP_MARGIN	10
#define	BOTTOM_MARGIN	10
#define	BUF_SIZE	256
#define	MAX_SIZE	1024
#define	MAX_LINES	100
#define	BELL_PERCENT	100
#define	LINE_LEN	128
#define	CARET_SIZE	7
#define	DEF_ERR_OUTPUT	"/dev/console"
#define	DEF_ERR_OUTPUT2	"/dev/tty"


/*
 **********************************************************************
 * Typedefs, enumerations, and structs
 **********************************************************************
 */

/* Line storage
 *
 * A line is defined to be one row of characters.
 * A line is *not* defined by the presence of a NEWLINE character.
 *
 * Note: When the EXTENT flag is not set, 'text' has an implied NEWLINE at
 * the end.  Thus, one complete NEWLINE-terminated string may be made up of
 * a series of EXTENT-marked TLine's, followed by a non-EXTENT-marked TLine.
 */
typedef struct tline_struct {
    struct tline_struct *next;	/* next in the linked list	 */
    struct tline_struct *previous; /* prior in the linked list	 */
    char           *text;	/* content of the line		 */
    char           *attr;	/* optional character attributes.  Used
				 * only in cursor addressable tty mode. */
    int             buf_index;	/* index of the first character in this line,
				 * relative to the first character in the
				 * buffer */
    int             line_index;	/* line number of current line, relative
				 * to the first line in the buffer. */
    unsigned short  flags;	/* state/status flags of line	 */
    unsigned short  length;	/* valid length of the line	 */
    unsigned short  alloc_length;/* allocated length of the line */
} TLine;

typedef struct {
    TLine          *tline;	/* line */
    int             index;	/* character index, relative to start of line */
} Textob_index;

/* Glyphs on marks */
typedef struct textsw_glyph {
    Pixrect        *pixdata;
    int             x, y;
    int             operation;
    int             flags;
} TGlyph;

/* Programmatic markers	*/
typedef struct textsw_marker {
    struct textsw_marker *next_mark;
    Xv_opaque       mark_id;
    int             mindex;
    int             lindex;
    TLine          *tline;
    int             tindex;
    TGlyph         *glyph;
    short           move_at_insert;
    short           is_glyph_mark;
} TMarker;

/* Direction of finds */
typedef enum {
    FindForward,
    FindBackward,
    FindExpand
} Textsw_find_dir;

/* Local selection information */
typedef enum {
    FullyOnscreen,
    FullyAbove,
    FullyBelow,
    PartiallyAbove,
    PartiallyBelow,
    BothSides,
    Inactive
} Textsw_selmode;

/* Textsw internal data information */
typedef struct textsw_struct {
    Xv_opaque       public_self;/* pointer to itself		 */
    int             Magic1;	/* magic number if needed	 */
    int             x, y, w, h;	/* location in parent and size  */
    Display        *dpy;	/* display connection 		*/
    Window          win;	/* view window XID		*/
    Window          parent_win;	/* openwin XID			*/

    TLine          *first_line;	/* first line in the buffer	 */
    TLine          *last_line;	/* last  line in the buffer	 */
    TLine          *first_vis;	/* first line visible on screen	 */
    TLine          *last_vis;	/* last  line visible on screen	 */
    TLine          *current;	/* current line for edit	 */
    TLine          *last_before_ca;	/* last top line before ca mode */

    Scrollbar       sbar;	/* scrollbar for current view	 */
    Xv_opaque       frame;	/* current frame		 */
    Xv_opaque       screen;	/* current screen		 */
    Xv_opaque       server;	/* server object		 */

    /* menu information	 */
    Xv_opaque       menu, tty_menu, text_menu;
    Xv_opaque      *menu_table;
    Xv_opaque      *sub_menu_table;

    /* notify procedures	 */
    void	  (*notify_proc)();	/* procedure for normal notify	 */
    void	  (*view_notify_proc)();/* procedure for view notify	 */

    /* View, line and character state information */
    int             cline;	/* current line index, relative to first
				 * visible line */
    int		    cchar;	/* current character index, relative to
				 * first character in current line */
    int		    lchar;	/* last character index (i.e., the previous
				 * value of textsw->cchar).  Used for
				 * navigating up and down a column. */
    int		    bchar;	/* buffer character index */
    int             char_width;	/* width of a character */
    int		    char_height; /* height of a character */
    int		    line_height; /* height of a line (= char_height +
				  * line spacing) */
    int             view_height_lines;	/* the height of the view window,
					 * in lines */
    int             view_width_chars;	/* the width of the view window,
					 * in characters */
    int             view_start; /* the line number, relative to the start
				 * of the buffer, of the first line in
				 * the view */

    /** misc booleans for session  **/
    short           is_caret_render;	/* is the caret is onscreen?	 */
    short           is_active;	/* is the input window active?	 */
    short           is_mapped;	/* is the window mapped?	 */
    short           is_nonvisible;	/* changes are not repainted	 */
    short           is_numbered;/* char indecies are synched	 */
    short           is_line_pending;	/* TRUE if there are underlines */

    /** booleans for behavior mode **/
    short           is_full_hilight;	/* if true hilight to right marg */
    short           is_jump_scroll;	/* true if jump when scrolling	 */
    short           is_buf_line;/* true if buffering single line */

    /** booleans to flag changes   **/
    short           is_line_change;	/* true if lines were add/deletd */
    short           is_caret_change;	/* true if caret location unknown */
    short           is_scroll_change;	/* true if scrollbar needs rendr */
    short           is_scroll_recalc;	/* true if need complete rethink */
    short           is_offscreen_caret; /* true if caret is not visible	 */
    short           is_file_loaded;	/* true if a file has been loded */
    short           is_load_pending;	/* true if we expect to load fil */
    short           is_view_getset;	/* true if xv_get/set for view	 */
    short           is_initialized;	/* true once successfully inited */

    /** booleans for tty/pty state **/
    short           is_tty_inited;	/* true if there is a tty around */
    short           is_tty_mode;/* true if filter thru pty/tty	 */
    short           is_pty_pending;	/* true if expecting pty output	 */
    short           is_pty_avail;	/* true if pty output available	 */

    /** booleans for ttysw insert  **/
    short           is_ca_mode;	/* true if cursor addressable ttysw mode */
    char            text_attr_mode;	/* current attributes for text	 */

    /*
     * the following are all added for the programatic needs of the new
     * textsw rewrite. these go in parallel to those things that are
     * tweakable or readable by the user process. they are named after those
     * names in the documentation for the xv_get/set routines and the
     * existing documentation applies. in addition to the variables needed
     * for get/set are also those things that can be changed within the scope
     * of the defaults file. all of the following are directly the result of
     * the needs of compatablity with the old package (as opposed to the
     * explicit support needs of the new rewrite). they are in sorted
     * alphabetical order also.
     */

    char           *alternate_ttyswrc;
    char           *delimiter_chars;
    char           *directory_name;
    char           *extras_menu_filename;
    char           *file_name;
    int             again_limit;
    int             auto_scroll_by;
    int             bold_style;
    int             checkpoint_frequency;
    int             history_limit;
    int             inverse_style;
    int             line_break;
    int             lower_context;
    int             max_document_size;
    int             memory_maximum;
    int             mouse_delta_pixels;
    int             multi_click_space;
    int             multi_click_timeout;
    int             underline_style;
    int             undo_limit;
    int             upper_context;
    int            *usr_status;
    short           append_only;
    short           again_recording;
    short           auto_indent;
    short           blink_caret;
    short           browsing;
    short           confirm_overwrite;
    short           control_chars_use_font;
    short           disable_cd;
    short           disable_load;
    short           display_control_chars;
    short           edit_count;
    short           enable_edit;
    short           enable_scrollbar;
    short           is_frozen;
    short           ignore_limit;
    short           insert_makes_visible;
    short           line_break_action;
    short           modified;
    short           page_mode;
    short           read_only;
    short           retained;
    short           store_changes_file;
    short           tab_width;
    short           use_alternate_ttyswrc;
    Xv_opaque       client_data;

    int             Magic2;	/* another magic number in middl */

    struct tty_struct *tty_object;	/* opaque pointer to tty object	 */

    /* Multiclick information */
    short           click_level;	/* level of the multi-click */
    Time            click_timeout;	/* time (msec) between multi-click */
    Time            last_click_time;	/* time of the last click */

    /* Selection atoms */
    struct {
	Atom	    delete;
	Atom	    length;
	Atom	    null;
	Atom	    secondary;
	Atom	    selection_end;
	Atom	    seln_yield;		/* for SunView1 selection clients */
    } atom;

    /* Primary (index 0) and Secondary (index 1) selections */
    short           is_primary_sel;	/* there is a primary selection	*/
    Textob_index    sel_start[2];	/* start of the primary selection */
    Textob_index    sel_anchor[2];	/* anchor point of primary selection */
    Textob_index    sel_end[2];		/* end of the primary selection */
    Selection_owner sel_owner[2];	/* primary selection owner */
    Selection_item  sel_item[2];	/* primary selection item */

    /* Clipboard selection */
    Selection_owner clipbd_owner; /* clipboard selection owner */
    Selection_item  clipbd_item;  /* clipboard selection item */

    /* Selection requests */
    Selection_requestor sel_req; /* selection requestor object */

    /* Data required in order to talk with the old Selection package */
    unsigned long   sel_length_data;	/* length of selection */
    unsigned long   sel_yield_data;	/* always set to SELN_SUCCESS */

    Textsw_find_dir find_direction;	/* forward/backward/expand find */

    short           marks_active;	/* true if there are marks!	 */
    int             next_mark_num;	/* next available marker number	 */
    TMarker        *first_mark;	/* first marker user has placed	 */

    int             total_chars;/* number of characters in bufr */
    int             total_lines;/* number of lines in buffer	 */

    int		    max_nbr_lines;
	/* maximum number of lines allowed in buffer.  Used to implement
	 * TEXTSW_MEMORY_MAXIMUM, using STEXT_LEN as the number of bytes
	 * per line, which is the number of bytes allocated to each Tline's
	 * 'text' buffer.  TEXTSW_MEMORY_MAXIMUM is ignored if it is
	 * <= STEXT_LEN * (textsw->view_height_lines).  This insures that
	 * unnecessary painting is avoided, since the top line (i.e., the
	 * one to be deleted) would have scrolled off the top of the view.
	 */

    Font            fid;	/* pointer to the current font	 */
    GC              gc;		/* text rendering GC		 */

    XFontStruct    *font_info;	/* info on the loaded font	 */
    Xv_opaque       pixfont;	/* the XView format font ptr	 */
    int             ascent, descent;	/* local copies of size		 */
    int             lmargin, rmargin;	/* left and right margins	 */
    int             tmargin, bmargin;	/* top  and bottome margins	 */

    int             foreground;	/* foreground color used	 */
    int             background;	/* background color used	 */
    int             border;	/* border     color used	 */
    int             pointer;	/* pointer    color used	 */

    Xv_window	    view;	/* view window of Textsw */

    /* these are used for the file editor portion of the textsw..	 */
    struct textsw_struct *textedit;	/* text editor window		 */
    Xv_opaque       textedit_panel;	/* panel button items off here	 */

    /* these change for each time we do dispatch, and are used by it */
    int             action;	/* current action to dispatch	 */
    int             subaction;	/* subaction for tty actions	 */
    char            action_char;/* character field for action	 */
    char            action_text[PTEXT_LEN];
    /* text field to augment action	 */
    int             action_data[PDATA_LEN];
    /* int field to augment action	 */
    int             status;	/* status of last error code	 */
    Event          *event;	/* event from the notifier	 */
    XEvent         *xevent;	/* event from the X stream 	 */

    int             Magic3;	/* final magic number at end	 */
} Textob;

/*
 * Possible keystates. Note that the 'K' is because someone else is using one
 * of these names.
 */
typedef enum {
    KNORMAL, KSHIFT_NORMAL,
    KCONTROL, KSHIFT_CONTROL,
    KMETA, KSHIFT_META,
    KILLEGAL,
} Key_State;

/*
 * Map_Table is used for the remapping of keys with the rc files. The hardcoded
 * size of Map_Table matches the possible entries for the remap. There are five
 * different possible combinations.
 */
typedef struct {
    char           *map_entry[5];
} Map_Table;

typedef struct {
    int             Normal;
    int             Shift_Normal;
    int             Control;
    int             Shift_Control;
    int             Meta;
    int             Shift_Meta;
    Map_Table      *Remap_Table;
} Action_Lookup;

/*
 * Menu command tokens
 */
typedef enum {
    TEXTSW_MENU_NO_CMD,
    /*
     * File sub-menu
     */
    TEXTSW_MENU_LOAD,
    TEXTSW_MENU_SAVE,
    TEXTSW_MENU_STORE,
    TEXTSW_MENU_FILE_STUFF,
    TEXTSW_MENU_RESET,
    /*
     * Edit sub-menu
     */
    TEXTSW_MENU_AGAIN,
    TEXTSW_MENU_UNDO,
    TEXTSW_MENU_UNDO_ALL,
    TEXTSW_MENU_COPY,
    TEXTSW_MENU_PASTE,
    TEXTSW_MENU_CUT,
    /*
     * View sub-menu
     */
    TEXTSW_MENU_NORMALIZE_LINE,
    TEXTSW_MENU_COUNT_TO_LINE,
    TEXTSW_MENU_NORMALIZE_INSERTION,
    /*
     * Change line wrap sub-menu
     */
    TEXTSW_MENU_WRAP_LINES_AT_CHAR,
    TEXTSW_MENU_WRAP_LINES_AT_WORD,
    TEXTSW_MENU_CLIP_LINES,
    /*
     * Find sub-menu
     */
    TEXTSW_MENU_FIND_AND_REPLACE,
    TEXTSW_MENU_FIND,
    TEXTSW_MENU_FIND_BACKWARD,
    /*
     * Replace field sub-menu
     */
    TEXTSW_MENU_SEL_MARK_TEXT,
    TEXTSW_MENU_SEL_ENCLOSE_FIELD,	/* Select |> field <| in pending and
					 * delete mode */
    TEXTSW_MENU_SEL_NEXT_FIELD,
    TEXTSW_MENU_SEL_PREV_FIELD,
#ifdef _TEXTSW_FIND_RE
    TEXTSW_MENU_FIND_RE,
    TEXTSW_MENU_FIND_RE_BACKWARD,
    TEXTSW_MENU_FIND_TAG,
    TEXTSW_MENU_FIND_TAG_BACKWARD,
#endif
    TEXTSW_MENU_FILE_CMDS,
    TEXTSW_MENU_EDIT_CMDS,
    TEXTSW_MENU_VIEW_CMDS,
    TEXTSW_MENU_FIND_CMDS,
    TEXTSW_MENU_EXTRAS_CMDS,
    TEXTSW_MENU_LAST_CMD
} Textsw_menu_cmd;

/*
 * These are used to reference the names of the popups within the generated
 * interface code.
 */
typedef enum {
    TEXTSW_POPUP_LOAD,
    TEXTSW_POPUP_STORE,
    TEXTSW_POPUP_INCLUDE,
    TEXTSW_POPUP_LINENUMBER,
    TEXTSW_POPUP_FIND_MARKED,
    TEXTSW_POPUP_FIND_REPLACE
} Textsw_popup_id;

/* Sub menu handles */
typedef enum {
    TXTSW_FILE_SUB_MENU,
    TXTSW_EDIT_SUB_MENU,
    TXTSW_VIEW_SUB_MENU,
    TXTSW_FIND_SUB_MENU,
    TXTSW_EXTRAS_SUB_MENU
} Textsw_sub_menu;

/* current mode that the pty connection is set to	 */
typedef enum {
    pty_original,
    pty_normal,
    pty_remote,
    pty_local
} Tty_mode;

/* used when decoding the stream of chars from pty	 */
typedef enum {
    normal,
    escape,
    mongo
} Tty_esc_state;

typedef struct tty_info_struct {
    /*
     * whoever made the names for the tty structures should be banished to
     * the land of teco macros... (IMHO)
     */
#ifndef SVR4
    struct sgttyb   tparam;	/* tty parameter mode		 */
    struct tchars   tchars;	/* terminal characters		 */
    struct ltchars  ltchars;	/* local special characters	 */
#endif /* ~SVR4 */
    int             lmode;	/* local modes			 */
    int             lined;	/* line discipline	        */
    int             remote;	/* TRUE in non-screen (ca) mode	 */
} Tty_info;

/* this is the structure of the info the slave has access to	 */
typedef struct tty_slave_struct {
    Tty_info        cur;	/* current settings in effect	 */
    Tty_info        def;	/* defaults from when started 	 */
    Tty_mode        tmode;	/* our defined operational mode */
} Tty_slave_info;

/* the read and the write pty buffering uses this structure */
typedef struct tty_pbuf {
    struct tty_pbuf *next_buffer;	/* pointer to any more buffers	 */
    short           is_active;	/* is this in use at all?	 */
    short           buf_number;	/* superfluous number in chain	 */
    int             max_buf_size;	/* total number of chars legal	 */
    int             num_used;	/* how many characters valid?	 */
    char           *cur_char;	/* pointer to the current char	 */
    char           *last_char;	/* pointer to last valid in buf	 */
    char           *buffer;	/* buffer char array hangs here	 */
} Tty_pty_buf;

/* this is the major structure for the ttysw part	 */
typedef struct tty_struct {
    Tty_slave_info  modes;	/* contains modal info of slave	 */
    char            pty[PNAME_LEN];	/* name of the pty we opened	 */
    char            tty[PNAME_LEN];	/* name of the tty we opened	 */
    int             tfd;	/* file descriptor to slave tty	 */
    int             pfd;	/* file descriptor to slave pty	 */
    int             slave_pid;	/* process id of the slave	 */

    Tty_pty_buf    *first_read;	/* pointer to first read buffer	 */
    Tty_pty_buf    *first_write;/* pointer to first write buffer */
    Tty_pty_buf    *cur_read;	/* the current read buffer	 */
    Tty_pty_buf    *cur_write;	/* the current write buffer	 */
    char           *cur_read_char;	/* quick pointer to next char	 */

    Tty_esc_state   pty_state;	/* state from reading pty chars	 */
    short           is_alive;	/* true if all created and ok	 */
    short           ca_mode_count;	/* number of ca mode requests	 */
    short           quit_on_child_death;	/* how we exit */

    Textob         *parent_textsw;	/* pointer to the textsw parent	 */

    int             action;	/* current action to dispatch	 */
    int             subaction;	/* subaction for tty actions	 */
    char            action_text[PTEXT_LEN];
    /* text field to augment action	 */
    int             action_data[PDATA_LEN];
    /* int field to augment action	 */
    int             status;	/* status of last error code	 */
    XEvent         *xevent;	/* associated xevent for action	 */
} Ttysw;


/*
 *********************************************************************
 * Package Private Functions
 *********************************************************************
 */

Pkg_private int		    tty2_buffer_init();
Pkg_private void	    tty2_buffer_terminate();
Pkg_private int		    tty2_check_for_pending();
Pkg_private void	    tty2_do_menu();
Pkg_private int		    tty2_flush_write_buffers();
Pkg_private void	    tty2_get_current_modes();
Pkg_private int		    tty2_init_ttysw();
Pkg_private int		    tty2_ioctl();
Pkg_private int		    tty2_load_rc_file();
Pkg_private void	    tty2_menu_init();
Pkg_private int		    tty2_read_action();
Pkg_private int		    tty2_read_buffer_ptr();
Pkg_private int		    tty2_read_bytes();
Pkg_private void	    tty2_set_current_modes();
Pkg_private void	    tty2_set_tty_mode();
Pkg_private void	    tty2_slave_exit();
Pkg_private int		    tty2_start_master_process();
Pkg_private int		    tty2_start_slave_process();
Pkg_private void	    tty2_term_ttysw();
Pkg_private int		    tty2_write_a_byte();
Pkg_private int		    tty2_write_bytes();
Pkg_private int		    txt2_action_adjust();
Pkg_private int		    txt2_action_again();
Pkg_private int		    txt2_action_caps_lock();
Pkg_private int		    txt2_action_cut_paste();
Pkg_private int		    txt2_action_default_action();
Pkg_private int		    txt2_action_empty();
Pkg_private int		    txt2_action_insert_char();
Pkg_private int		    txt2_action_insert_string();
Pkg_private int		    txt2_action_menu();
Pkg_private int		    txt2_action_pane_down();
Pkg_private int		    txt2_action_pane_up();
Pkg_private int		    txt2_action_prog_deselect();
Pkg_private int		    txt2_action_prog_select();
Pkg_private int		    txt2_action_prog_select_delete();
Pkg_private int		    txt2_action_prog_select_line();
Pkg_private int		    txt2_action_scroll_absolute();
Pkg_private int		    txt2_action_scroll_line_down();
Pkg_private int		    txt2_action_scroll_line_up();
Pkg_private int		    txt2_action_scroll_pane_down();
Pkg_private int		    txt2_action_scroll_pane_up();
Pkg_private int		    txt2_action_scroll_to_bottom();
Pkg_private int		    txt2_action_scroll_to_top();
Pkg_private int		    txt2_action_select();
Pkg_private int		    txt2_action_unimplemented();
Pkg_private void	    txt2_activate_popup();
Pkg_private void	    txt2_add_char();
Pkg_private Textsw_mark	    txt2_add_mark();
Pkg_private void	    txt2_add_string();
Pkg_private void	    txt2_align_char_count();
Pkg_private void	    txt2_append_line();
Pkg_private void	    txt2_blank_line();
Pkg_private void	    txt2_blanks();
Pkg_private int		    txt2_build_extras_menu_items();
Pkg_private void	    txt2_check_for_caret_normalization();
Pkg_private int		    txt2_check_for_readonly();
Pkg_private int		    txt2_check_for_tabs();
Pkg_private void	    txt2_check_object_integrity();
Pkg_private void	    txt2_check_wrap();
Pkg_private void	    txt2_clear_2nd_selection();
Pkg_private void	    txt2_clear_all();
Pkg_private void	    txt2_clear_buffer();
Pkg_private void	    txt2_clear_from_line();
Pkg_private void	    txt2_clear_line_rect();
Pkg_private void	    txt2_clear_selection();
Pkg_private int		    txt2_construct_path();
Pkg_private int		    txt2_convert_proc();
Pkg_private void	    txt2_convert_tabs();
Pkg_private void	    txt2_copy_lines();
Pkg_private TLine	   *txt2_create_line();
Pkg_private void	    txt2_cursor_beg_line();
Pkg_private void	    txt2_cursor_down();
Pkg_private void	    txt2_cursor_end_line();
Pkg_private void	    txt2_cursor_left();
Pkg_private void	    txt2_cursor_right();
Pkg_private void	    txt2_cursor_to_bottom();
Pkg_private void	    txt2_cursor_to_pane_end();
Pkg_private void	    txt2_cursor_to_top();
Pkg_private void	    txt2_cursor_up();
Pkg_private int		    txt2_delete_char_left();
Pkg_private int		    txt2_delete_char_right();
Pkg_private int		    txt2_delete_line_left();
Pkg_private int		    txt2_delete_line_right();
Pkg_private int		    txt2_delete_selection();
Pkg_private int		    txt2_delete_word_left();
Pkg_private int		    txt2_delete_word_right();
Pkg_private void	    txt2_destroy_textsw();
Pkg_private void	    txt2_do_menu();
Pkg_private int		    txt2_erase_char_backward();
Pkg_private int		    txt2_erase_char_forward();
Pkg_private int		    txt2_erase_line_backward();
Pkg_private int		    txt2_erase_line_end();
Pkg_private int		    txt2_erase_word_backward();
Pkg_private int		    txt2_erase_word_forward();
Pkg_private void	    txt2_expand_tabs();
Pkg_private void	    txt2_destroy_line();
Pkg_private Menu_item	    txt2_extras_gen_proc();
Pkg_private int		    txt2_file_do_menu_action();
Pkg_private void	    txt2_find_caret_loc();
Pkg_private int		    txt2_find_backward();
Pkg_private int		    txt2_find_forward();
Pkg_private Textsw_index    txt2_find_mark();
Pkg_private int		    txt2_find_pair();
Pkg_private int		    txt2_find_pair_backward();
Pkg_private int		    txt2_find_pair_forward();
Pkg_private int		    txt2_find_replace();
Pkg_private int		    txt2_find_selection();
Pkg_private char	   *txt2_get_extras_filename();
Pkg_private int		    txt2_get_insertion_point();
Pkg_private int		    txt2_go_char_backward();
Pkg_private int		    txt2_go_char_forward();
Pkg_private int		    txt2_go_column_backward();
Pkg_private int		    txt2_go_column_forward();
Pkg_private int		    txt2_go_document_end();
Pkg_private int		    txt2_go_document_start();
Pkg_private int		    txt2_go_line_backward();
Pkg_private int		    txt2_go_line_end();
Pkg_private int		    txt2_go_line_forward();
Pkg_private int		    txt2_go_word_backward();
Pkg_private int		    txt2_go_word_end();
Pkg_private int		    txt2_go_word_forward();
Pkg_private int		    txt2_include_file();
Pkg_private void	    txt2_init_scrollbar();
Pkg_private int		    txt2_init_textsw();
Pkg_private int		    txt2_insert();
Pkg_private void	    txt2_insert_char();
Pkg_private void	    txt2_insert_done();
Pkg_private void	    txt2_insert_line();
Pkg_private int		    txt2_insert_pair();
Pkg_private void	    txt2_invert_area();
Pkg_private void	    txt2_invert_strikethru();
Pkg_private void	    txt2_invert_underline();
Pkg_private int		    txt2_kbd_done();
Pkg_private int		    txt2_kbd_use();
Pkg_private void	    txt2_kill_line();
Pkg_private int		    txt2_line_for_tline();
Pkg_private int		    txt2_load();
Pkg_private void	    txt2_load_defaults();
Pkg_private int		    txt2_loc_drag();
Pkg_private void	    txt2_lose_proc();
Pkg_private int		    txt2_match_delimiter();
Pkg_private void	    txt2_menu_init();
Pkg_private Menu	    txt2_menu_ptr();
Pkg_private char	   *txt2_new_string();
Pkg_private void	    txt2_normalize_caret();
Pkg_private int		    txt2_normalize_insert();
Pkg_private void	    txt2_notify_start_pipe_watch();
Pkg_private void	    txt2_notify_stop_pipe_watch();
Pkg_private Notify_value    txt2_notify_view_event();
Pkg_private int		    txt2_null();
Pkg_private void	    txt2_package_find_replace();
Pkg_private void	    txt2_package_delim_direction();
Pkg_private void	    txt2_paint_all();
Pkg_private void	    txt2_paint_current();
Pkg_private void	    txt2_paint_flush_ulines();
Pkg_private void	    txt2_paint_from_line();
Pkg_private void	    txt2_paint_if_visible();
Pkg_private void	    txt2_paint_line();
Pkg_private void	    txt2_paint_right();
Pkg_private int		    txt2_paste_selection();
Pkg_private int		    txt2_perform_action();
Pkg_private void	    txt2_place_current();
Pkg_private void	    txt2_place_cursor();
Pkg_private int		    txt2_programmatic_select();
Pkg_private int		    txt2_props();
Pkg_private int		    txt2_redo();
Pkg_private void	    txt2_remove_cursor();
Pkg_private void	    txt2_remove_mark();
Pkg_private int		    txt2_remove_pair();
Pkg_private void	    txt2_render_cursor();
Pkg_private int		    txt2_replace();
Pkg_private int		    txt2_replace_all();
Pkg_private int		    txt2_replace_find();
Pkg_private int		    txt2_reset_buffer();
Pkg_private void	    txt2_reset_size();
Pkg_private void	    txt2_reset_tty_size();
Pkg_private void	    txt2_rewrap_all();
Pkg_private int		    txt2_save_file();
Pkg_private void	    txt2_set_filename();
Pkg_private void	    txt2_set_insertion_point();
Pkg_private void	    txt2_set_last_showing();
Pkg_private void	    txt2_set_scrollbar();
Pkg_private void	    txt2_set_top_line_by_char();
Pkg_private void	    txt2_set_top_to_line();
Pkg_private void	    txt2_setup_cursor();
Pkg_private void	    txt2_scroll_absolute();
Pkg_private void	    txt2_scroll_line_down();
Pkg_private void	    txt2_scroll_line_up();
Pkg_private void	    txt2_scroll_page_down();
Pkg_private void	    txt2_scroll_page_up();
Pkg_private void	    txt2_scroll_to_bottom();
Pkg_private void	    txt2_scroll_to_top();
Pkg_private int		    txt2_scrollbar_request();
Pkg_private void	    txt2_select_2nd_delete();
Pkg_private int		    txt2_set_clipboard();
Pkg_private int		    txt2_stop();
Pkg_private int		    txt2_store();
Pkg_private void	    txt2_strcpy_line();
Pkg_private void	    txt2_table_remap_key();
Pkg_private void	    txt2_tty_add_char();
Pkg_private void	    txt2_tty_auto_right_margin();
Pkg_private void	    txt2_tty_char_to_insert();
Pkg_private void	    txt2_tty_clear_screen();
Pkg_private void	    txt2_tty_clr_eol();
Pkg_private void	    txt2_tty_clr_eos();
Pkg_private void	    txt2_tty_columns();
Pkg_private int		    txt2_tty_command();
Pkg_private void	    txt2_tty_delete_character();
Pkg_private void            txt2_tty_delete_line();
Pkg_private int	    	    txt2_tty_disable();
Pkg_private int	    	    txt2_tty_enable();
Pkg_private void	    txt2_tty_enter_bold_mode();
Pkg_private void	    txt2_tty_enter_ca_mode();
Pkg_private void	    txt2_tty_enter_insert_mode();
Pkg_private void	    txt2_tty_enter_reverse_mode();
Pkg_private void	    txt2_tty_enter_underline_mode();
Pkg_private void	    txt2_tty_exit_attr_mode();
Pkg_private void	    txt2_tty_exit_ca_mode();
Pkg_private void	    txt2_tty_form_feed();
Pkg_private void	    txt2_tty_has_meta_key();
Pkg_private int		    txt2_tty_initialize();
Pkg_private void	    txt2_tty_insert_character();
Pkg_private void	    txt2_tty_insert_line();
Pkg_private void	    txt2_tty_insert_string_ca_mode();
Pkg_private void	    txt2_tty_insert_string_normal();
Pkg_private void	    txt2_tty_key_address();
Pkg_private void	    txt2_tty_key_down();
Pkg_private void	    txt2_tty_key_f1();
Pkg_private void	    txt2_tty_key_f2();
Pkg_private void	    txt2_tty_key_f3();
Pkg_private void	    txt2_tty_key_f4();
Pkg_private void	    txt2_tty_key_f5();
Pkg_private void	    txt2_tty_key_f6();
Pkg_private void	    txt2_tty_key_f7();
Pkg_private void	    txt2_tty_key_f8();
Pkg_private void	    txt2_tty_key_f9();
Pkg_private void	    txt2_tty_key_home();
Pkg_private void	    txt2_tty_key_left();
Pkg_private void	    txt2_tty_key_right();
Pkg_private void	    txt2_tty_key_up();
Pkg_private void	    txt2_tty_lines();
Pkg_private void	    txt2_lockin_top();
Pkg_private void	    txt2_tty_move_insert_mode();
Pkg_private void	    txt2_tty_move_standout_mode();
Pkg_private void	    txt2_tty_parm_dch();
Pkg_private void	    txt2_tty_parm_delete_line();
Pkg_private void	    txt2_tty_parm_ich();
Pkg_private void	    txt2_tty_parm_insert_line();
Pkg_private void	    txt2_tty_parm_up_cursor();
Pkg_private int		    txt2_tty_process();
Pkg_private void	    txt2_tty_reset_all();
Pkg_private void	    txt2_tty_ring_bell();
Pkg_private void	    txt2_tty_tab_char();
Pkg_private int	    	    txt2_tty_terminate();
Pkg_private void	    txt2_tty_unimplemented();
Pkg_private void	    txt2_tty_up_half_line();
Pkg_private int		    txt2_undo();
Pkg_private void	    txt2_unpackage_find_replace();
Pkg_private int		    txt2_win_map_notify();
Pkg_private int		    txt2_win_refresh();
Pkg_private int		    txt2_win_repaint();
Pkg_private int		    txt2_win_resize();
Pkg_private int		    txt2_win_unmap_notify();

#ifdef DEBUG
Pkg_private void	    txt2_debug_print_string();
#endif /* DEBUG */


/*
 *********************************************************************
 * Package Private Data
 *********************************************************************
 */

extern short		    tty2_exit_signalled;	/* tty2_init.c */

/*
 * Data structures that are defined in txt_idata.c
 */
extern GC	    txt2_gcb;       /* blitting (BLock Transfer) */
extern GC	    txt2_gcx;       /* caret rendering */
extern GC	    txt2_gci;       /* caret inversion */
extern GC	    txt2_gcc;       /* clearing */    
extern GC	    txt2_gct;       /* text rendering */

extern char    	    txt2_scratch[MAX_SIZE];   /* scratch buffer for strcpy() */

extern short    txt_pty_debug;	/* outputs the pty/tty stream	 */
extern short    txt_subaction_debug;	/* outputs the tty subcommands	 */
extern short    txt_paint_debug;/* outputs the lines painted	 */
extern short    txt_defaults_debug;	/* debug loading of the defaults */
extern short    txt_popup_debug;/* debug popup event stream	 */
extern short    txt_trace_int_checks;	/* debug the tracking of obj int */

#endif	/* xview_txt2_impl_DEFINED */
