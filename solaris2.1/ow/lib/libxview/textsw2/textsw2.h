#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)textsw2.h 1.8 92/02/24";
#endif
#endif

/*
 * (c) Copyright 1989 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * textsw2.h	- externally available include file
 * 
 * this is the textsw file that is to be used with the rewrite. it originates
 * from the original textsw.h file for the old code.
 * 
 */

/*
 * (c) Copyright 1989 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

#ifndef xview_textsw2_DEFINED
#define xview_textsw2_DEFINED

/*
 ***********************************************************************
 * 
 * Include Files
 **********************************************************************
 * 
 */

#include <xview/openwin.h>
#include <xview/pkg.h>
#include <xview/attrol.h>
#include <xview/notify.h>

/*
 * **********************************************************************
 * 
 * Definitions and Macros **********************************************************************
 * 
 */

/*
 * PUBLIC #defines
 */

#define TEXTSW        		&xv_textsw2_pkg
#define TEXTSW2        		&xv_textsw2_pkg

#define TERMSW			TEXTSW2, TEXTSW_IS_TTY, TRUE

#define	TEXTSW_NULL		((Textsw)0)

#define	TEXTSW_INFINITY		((Textsw_index)0x77777777)
#define	TEXTSW_CANNOT_SET	((Textsw_index)0x80000000)

#define TEXTSW_FONT		XV_FONT


/*
 * fields flags
 */
#define	TEXTSW_NOT_A_FIELD		0	/* This tells the field code
						 * don't do the search, only
						 * do a match. */
#define	TEXTSW_FIELD_FORWARD		1
#define	TEXTSW_FIELD_BACKWARD		2
#define	TEXTSW_FIELD_ENCLOSE		3
#define TEXTSW_DELIMITER_FORWARD	4
#define TEXTSW_DELIMITER_BACKWARD	5
#define TEXTSW_DELIMITER_ENCLOSE	6

/*
 * Support for marking of positions in the textsw
 */
#define	TEXTSW_NULL_MARK		((Textsw_mark)0)

/*
 * Flags for use with textsw_add_mark
 */
#define	TEXTSW_MARK_DEFAULTS		0x0
#define	TEXTSW_MARK_MOVE_AT_INSERT	0x1
#define	TEXTSW_MARK_READ_ONLY		0x2

/*
 * PRIVATE #defines
 */

#define textsw_attr_next(attr)	((Textsw_attribute *)attr_next((caddr_t *)attr))

#define TEXTSW_ATTR(type, ordinal)	ATTR(ATTR_PKG_TEXTSW, type, ordinal)
#define TEXTSW_ATTR_LIST(ltype, type, ordinal)	\
	TEXTSW_ATTR(ATTR_LIST_INLINE((ltype), (type)), (ordinal))

/*
 * Flag values for textsw_add_glyph_on_line().
 */
#define	TEXTSW_GLYPH_DISPLAY		0x0000001
#define	TEXTSW_GLYPH_LINE_START		0x0000002
#define	TEXTSW_GLYPH_WORD_START		0x0000004
#define	TEXTSW_GLYPH_LINE_END		0x0000008

/*
 * For SunView 1 compatibility
 */
#define	TEXTSW_NO_CD			TEXTSW_DISABLE_CD
#define TEXTSW_LEFT_MARGIN		XV_LEFT_MARGIN
#define TEXTSW_RIGHT_MARGIN		XV_RIGHT_MARGIN
#define TEXTSW_SCROLLBAR		WIN_VERTICAL_SCROLLBAR
#define TEXTSW_MENU			WIN_MENU
#define TEXTSW_TOOL			WIN_FRAME
#define TEXTSW_PIXWIN			WIN_PIXWIN
#define TEXTSW_TYPE	       		ATTR_PKG_TEXTSW

/*
 * **********************************************************************
 * 
 * Typedefs, enumerations, and structs **********************************************************************
 * 
 */

#if lint
typedef void   *Textsw_opaque;
#else
typedef char   *Textsw_opaque;
#endif

typedef Xv_opaque Textsw;
typedef Xv_opaque Textsw2;
typedef Xv_opaque Textsw_view;
typedef long int Textsw_index;
typedef Textsw_opaque Textsw_mark;

/*
 * Enumerations
 */

/*
 * Attributes for textsw_init, textsw_set and textsw_get.
 */
typedef enum {
    TEXTSW_ADJUST_IS_PENDING_DELETE = TEXTSW_ATTR(ATTR_BOOLEAN, 1),
    TEXTSW_AGAIN_RECORDING = TEXTSW_ATTR(ATTR_BOOLEAN, 2),
    TEXTSW_AUTO_INDENT = TEXTSW_ATTR(ATTR_BOOLEAN, 4),
    TEXTSW_AUTO_SCROLL_BY = TEXTSW_ATTR(ATTR_INT, 6),
    TEXTSW_BLINK_CARET = TEXTSW_ATTR(ATTR_BOOLEAN, 8),
    TEXTSW_BROWSING = TEXTSW_ATTR(ATTR_BOOLEAN, 10),
    TEXTSW_CHECKPOINT_FREQUENCY = TEXTSW_ATTR(ATTR_INT, 12),
    TEXTSW_CLIENT_DATA = TEXTSW_ATTR(ATTR_OPAQUE, 14),
    TEXTSW_CONFIRM_OVERWRITE = TEXTSW_ATTR(ATTR_BOOLEAN, 16),
    TEXTSW_CONTENTS = TEXTSW_ATTR(ATTR_STRING, 18),
    TEXTSW_CONTROL_CHARS_USE_FONT = TEXTSW_ATTR(ATTR_BOOLEAN, 20),
    TEXTSW_DISABLE_CD = TEXTSW_ATTR(ATTR_BOOLEAN, 22),
    TEXTSW_DISABLE_LOAD = TEXTSW_ATTR(ATTR_BOOLEAN, 24),
    TEXTSW_SUBMENU_EDIT = TEXTSW_ATTR(ATTR_NO_VALUE, 26),
    TEXTSW_EDIT_COUNT = TEXTSW_ATTR(ATTR_INT, 28),
    TEXTSW_EXTRAS_CMD_MENU = TEXTSW_ATTR(ATTR_INT, 30),
    TEXTSW_FILE = TEXTSW_ATTR(ATTR_STRING, 32),
    TEXTSW_SUBMENU_FILE = TEXTSW_ATTR(ATTR_NO_VALUE, 34),
    TEXTSW_FILE_CONTENTS = TEXTSW_ATTR(ATTR_STRING, 36),
    TEXTSW_SUBMENU_FIND = TEXTSW_ATTR(ATTR_NO_VALUE, 38),
    TEXTSW_FIRST = TEXTSW_ATTR(ATTR_INT, 40),
    TEXTSW_FIRST_LINE = TEXTSW_ATTR(ATTR_INT, 42),
    TEXTSW_HISTORY_LIMIT = TEXTSW_ATTR(ATTR_INT, 44),
    TEXTSW_IGNORE_LIMIT = TEXTSW_ATTR(ATTR_INT, 46),
    TEXTSW_INSERTION_POINT = TEXTSW_ATTR(ATTR_INT, 48),
    TEXTSW_INSERT_FROM_FILE = TEXTSW_ATTR(ATTR_STRING, 50),
    TEXTSW_INSERT_MAKES_VISIBLE = TEXTSW_ATTR(ATTR_ENUM, 52),
    TEXTSW_IS_TTY		= TEXTSW_ATTR(ATTR_BOOLEAN,		150),
    TEXTSW_LENGTH = TEXTSW_ATTR(ATTR_INT, 54),
    TEXTSW_LINE_BREAK_ACTION = TEXTSW_ATTR(ATTR_ENUM, 56),
    TEXTSW_LOWER_CONTEXT = TEXTSW_ATTR(ATTR_INT, 58),
    TEXTSW_MEMORY_MAXIMUM = TEXTSW_ATTR(ATTR_INT, 60),
    TEXTSW_MODIFIED = TEXTSW_ATTR(ATTR_BOOLEAN, 62),
    TEXTSW_MULTI_CLICK_SPACE = TEXTSW_ATTR(ATTR_INT, 64),
    TEXTSW_MULTI_CLICK_TIMEOUT = TEXTSW_ATTR(ATTR_INT, 66),
    TEXTSW_NOTIFY_PROC = TEXTSW_ATTR(ATTR_FUNCTION_PTR, 68),
    TEXTSW_READ_ONLY = TEXTSW_ATTR(ATTR_BOOLEAN, 70),
    TEXTSW_STATUS = TEXTSW_ATTR(ATTR_OPAQUE, 72),
    TEXTSW_STORE_CHANGES_FILE = TEXTSW_ATTR(ATTR_BOOLEAN, 74),
    TEXTSW_UPDATE_SCROLLBAR = TEXTSW_ATTR(ATTR_NO_VALUE, 78),
    TEXTSW_UPPER_CONTEXT = TEXTSW_ATTR(ATTR_INT, 80),
    TEXTSW_SUBMENU_VIEW = TEXTSW_ATTR(ATTR_NO_VALUE, 82),
    TEXTSW_AGAIN_LIMIT = TEXTSW_ATTR(ATTR_INT, 84),
    TEXTSW_COALESCE_WITH = TEXTSW_ATTR(ATTR_OPAQUE, 86),
    TEXTSW_DESTROY_ALL_VIEWS = TEXTSW_ATTR(ATTR_BOOLEAN, 92),
    TEXTSW_EDIT_BACK_CHAR = TEXTSW_ATTR(ATTR_CHAR, 98),
    TEXTSW_EDIT_BACK_LINE = TEXTSW_ATTR(ATTR_CHAR, 100),
    TEXTSW_EDIT_BACK_WORD = TEXTSW_ATTR(ATTR_CHAR, 102),
    TEXTSW_ERROR_MSG = TEXTSW_ATTR(ATTR_STRING, 104),
    TEXTSW_ES_CREATE_PROC = TEXTSW_ATTR(ATTR_FUNCTION_PTR, 106),
    TEXTSW_INSERT_ONLY = TEXTSW_ATTR(ATTR_BOOLEAN, 108),
    TEXTSW_LOAD_DIR_IS_CD = TEXTSW_ATTR(ATTR_ENUM, 110),
    TEXTSW_MUST_SHOW_CARET = TEXTSW_ATTR(ATTR_BOOLEAN, 114),
    TEXTSW_NAME_TO_USE = TEXTSW_ATTR(ATTR_STRING, 116),
    TEXTSW_NOTIFY_LEVEL = TEXTSW_ATTR(ATTR_INT, 118),
    TEXTSW_NO_REPAINT_TIL_EVENT = TEXTSW_ATTR(ATTR_BOOLEAN, 120),
    TEXTSW_NO_RESET_TO_SCRATCH = TEXTSW_ATTR(ATTR_BOOLEAN, 122),
    TEXTSW_NO_SELECTION_SERVICE = TEXTSW_ATTR(ATTR_BOOLEAN, 124),
    TEXTSW_RESET_MODE = TEXTSW_ATTR(ATTR_ENUM, 128),
    TEXTSW_RESET_TO_CONTENTS = TEXTSW_ATTR(ATTR_NO_VALUE, 130),
    TEXTSW_SPARE_1 =
    TEXTSW_ATTR(ATTR_LIST_INLINE(ATTR_NULL, ATTR_INT),
		132),
    TEXTSW_SPARE_2 =
    TEXTSW_ATTR(ATTR_LIST_INLINE(ATTR_NULL, ATTR_INT),
		134),
    TEXTSW_TAB_WIDTH = TEXTSW_ATTR(ATTR_INT, 136),
    TEXTSW_TAB_WIDTHS = TEXTSW_ATTR_LIST(ATTR_NULL, ATTR_INT, 138),
    TEXTSW_TEMP_FILENAME = TEXTSW_ATTR(ATTR_STRING, 140),
    TEXTSW_WRAPAROUND_SIZE = TEXTSW_MEMORY_MAXIMUM,
    TEXTSW_END_ALL_VIEWS = TEXTSW_ATTR(ATTR_NO_VALUE, 144),
    TEXTSW_FOR_ALL_VIEWS = TEXTSW_ATTR(ATTR_NO_VALUE, 146),
    TTY2_INPUT = TEXTSW_ATTR(ATTR_STRING, 148)
} Textsw_attr;

/* Edit unit for textsw2_edit() */
typedef enum {
    TEXTSW_UNIT_IS_CHAR,
    TEXTSW_UNIT_IS_WORD,
    TEXTSW_UNIT_IS_LINE
} Textsw_edit_unit;

/*
 * Following are actions defined for client provided notify_proc. Two
 * standard notify procs are textsw_default_notify and textsw_nop_notify.
 */
typedef enum {
    /*
     * Public Attributes
     */
    TEXTSW_ACTION_CAPS_LOCK = TEXTSW_ATTR(ATTR_BOOLEAN, 1),
    TEXTSW_ACTION_CHANGED_DIRECTORY = TEXTSW_ATTR(ATTR_STRING, 5),
    TEXTSW_ACTION_EDITED_FILE = TEXTSW_ATTR(ATTR_STRING, 10),
    TEXTSW_ACTION_EDITED_MEMORY = TEXTSW_ATTR(ATTR_NO_VALUE, 15),
    TEXTSW_ACTION_FILE_IS_READONLY = TEXTSW_ATTR(ATTR_STRING, 20),
    TEXTSW_ACTION_LOADED_FILE = TEXTSW_ATTR(ATTR_STRING, 25),
    TEXTSW_ACTION_TOOL_CLOSE = TEXTSW_ATTR(ATTR_NO_VALUE, 30),
    TEXTSW_ACTION_TOOL_DESTROY = TEXTSW_ATTR(ATTR_OPAQUE, 35),
    TEXTSW_ACTION_TOOL_MGR = TEXTSW_ATTR(ATTR_OPAQUE, 40),
    TEXTSW_ACTION_TOOL_QUIT = TEXTSW_ATTR(ATTR_OPAQUE, 45),
    TEXTSW_ACTION_USING_MEMORY = TEXTSW_ATTR(ATTR_NO_VALUE, 50),
} Textsw_action;


/*
 * Status values for textsw_build and textsw_init.
 */
typedef enum {
    TEXTSW_STATUS_OKAY,
    TEXTSW_STATUS_OTHER_ERROR,
    TEXTSW_STATUS_CANNOT_ALLOCATE,
    TEXTSW_STATUS_CANNOT_OPEN_INPUT,
    TEXTSW_STATUS_BAD_ATTR,
    TEXTSW_STATUS_BAD_ATTR_VALUE,
    TEXTSW_STATUS_CANNOT_INSERT_FROM_FILE,
    TEXTSW_STATUS_OUT_OF_MEMORY
} Textsw_status;

/*
 * Status values for textsw_expand.
 */
typedef enum {
    TEXTSW_EXPAND_OK,
    TEXTSW_EXPAND_FULL_BUF,
    TEXTSW_EXPAND_OTHER_ERROR
} Textsw_expand_status;

typedef enum {
    TEXTSW_NEVER = 0,
    /*
     * Additional values for TEXTSW_LOAD_DIR_IS_CD
     */
    TEXTSW_ALWAYS = 1,
    TEXTSW_ONLY = 2,
    /*
     * Additional values for TEXTSW_INSERT_MAKES_VISIBLE
     */
    TEXTSW_IF_AUTO_SCROLL,
    /*
     * same stuff
     */
    TEXTSW_INSERT_SAME_AS_TEXT,
    TEXTSW_AUTO_INDENT_SAME_AS_TEXT,
    TEXTSW_USE_FONT_SAME_AS_TEXT,
    /*
     * Valid values for TEXTSW_LINE_BREAK_ACTION
     */
    TEXTSW_CLIP,
    TEXTSW_WRAP_AT_CHAR,
    TEXTSW_WRAP_AT_WORD,
    TEXTSW_WRAP_AT_LINE,
    /*
     * auto indent pairs
     */
    TEXTSW_DO_NOT_AUTO_INDENT,
    TEXTSW_DO_AUTO_INDENT,
    /*
     * Valid values for control character pairs.
     */
    TEXTSW_DO_NOT_USE_FONT,
    TEXTSW_DO_USE_FONT

} Textsw_enum;

/*
 * Textsw Package Definitions
 */
typedef struct {
    Xv_openwin      parent_data;
    Xv_opaque       private_data;
} Xv_textsw;

extern Xv_pkg   xv_textsw2_pkg;
extern int      TEXTSW_MENU_DATA_KEY;

#endif	/* xview_textsw2_DEFINED */
