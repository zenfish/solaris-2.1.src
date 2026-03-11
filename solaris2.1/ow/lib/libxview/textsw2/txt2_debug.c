#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_debug.c 1.16 92/02/24";
#endif
#endif

/*
 * (c) Copyright 1989 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * txt2_debug.c	-- text debugging routines
 * 
 * these routines have been created to allow a little easier debugging of the
 * code that is being written.
 * 
 */

#include <xview_private/txt2_impl.h>
#include <fcntl.h>
#include <sgtty.h>
#include <ctype.h>
#include <string.h>


/*
 * translate the event type code of an X event to a string
 */
char *
txt2_debug_X_event_type_name(event_type)
    int             event_type;
{
    char           *p;

    /* convert the event type to something human understandable */
    switch (event_type) {
      case KeyPress:
	p = "KeyPress";
	break;
      case KeyRelease:
	p = "KeyRelease";
	break;
      case ButtonPress:
	p = "ButtonPress";
	break;
      case ButtonRelease:
	p = "ButtonRelease";
	break;
      case MotionNotify:
	p = "MotionNotify";
	break;
      case EnterNotify:
	p = "EnterNotify";
	break;
      case LeaveNotify:
	p = "LeaveNotify";
	break;
      case FocusIn:
	p = "FocusIn";
	break;
      case FocusOut:
	p = "FocusOut";
	break;
      case KeymapNotify:
	p = "KeymapNotify";
	break;
      case Expose:
	p = "Expose";
	break;
      case GraphicsExpose:
	p = "GraphicsExpose";
	break;
      case NoExpose:
	p = "NoExpose";
	break;
      case VisibilityNotify:
	p = "VisibilityNotify";
	break;
      case DestroyNotify:
	p = "DestroyNotify";
	break;
      case UnmapNotify:
	p = "UnmapNotify";
	break;
      case MapNotify:
	p = "MapNotify";
	break;
      case MapRequest:
	p = "MapRequest";
	break;
      case ReparentNotify:
	p = "ReparentNotify";
	break;
      case ConfigureNotify:
	p = "ConfigureNotify";
	break;
      case ConfigureRequest:
	p = "ConfigureRequest";
	break;
      case ResizeRequest:
	p = "ResizeRequest";
	break;
      case CirculateNotify:
	p = "CirculateNotify";
	break;
      case CirculateRequest:
	p = "CirculateRequest";
	break;
      case SelectionClear:
	p = "SelectionClear";
	break;
      case SelectionRequest:
	p = "SelectionRequest";
	break;
      case ColormapNotify:
	p = "ColormapNotify";
	break;
      case ClientMessage:
	p = "ClientMessage";
	break;
      case MappingNotify:
	p = "MappingNotify";
	break;
      default:
	p = "** Unknown Event Type **";
	break;
    }

    return p;
}



void
text_debug_print_attribute(mode, attribute)
    char           *mode;
    Textsw_attr     attribute;
{
    char           *p;

    switch (attribute) {
      case TEXTSW_ADJUST_IS_PENDING_DELETE:
	p = "TEXTSW_ADJUST_IS_PENDING_DELETE";
	break;
      case TEXTSW_AGAIN_RECORDING:
	p = "TEXTSW_AGAIN_RECORDING";
	break;
      case TEXTSW_AUTO_INDENT:
	p = "TEXTSW_AUTO_INDENT";
	break;
      case TEXTSW_AUTO_SCROLL_BY:
	p = "TEXTSW_AUTO_SCROLL_BY";
	break;
      case TEXTSW_BLINK_CARET:
	p = "TEXTSW_BLINK_CARET";
	break;
      case TEXTSW_BROWSING:
	p = "TEXTSW_BROWSING";
	break;
      case TEXTSW_CHECKPOINT_FREQUENCY:
	p = "TEXTSW_CHECKPOINT_FREQUENCY";
	break;
      case TEXTSW_CLIENT_DATA:
	p = "TEXTSW_CLIENT_DATA";
	break;
      case TEXTSW_CONFIRM_OVERWRITE:
	p = "TEXTSW_CONFIRM_OVERWRITE";
	break;
      case TEXTSW_CONTENTS:
	p = "TEXTSW_CONTENTS";
	break;
      case TEXTSW_CONTROL_CHARS_USE_FONT:
	p = "TEXTSW_CONTROL_CHARS_USE_FONT";
	break;
      case TEXTSW_DISABLE_CD:
	p = "TEXTSW_DISABLE_CD";
	break;
      case TEXTSW_DISABLE_LOAD:
	p = "TEXTSW_DISABLE_LOAD";
	break;
      case TEXTSW_EDIT_COUNT:
	p = "TEXTSW_EDIT_COUNT";
	break;
      case TEXTSW_EXTRAS_CMD_MENU:
	p = "TEXTSW_EXTRAS_CMD_MENU";
	break;
      case TEXTSW_FILE:
	p = "TEXTSW_FILE";
	break;
      case TEXTSW_FILE_CONTENTS:
	p = "TEXTSW_FILE_CONTENTS";
	break;
      case TEXTSW_FIRST:
	p = "TEXTSW_FIRST";
	break;
      case TEXTSW_FIRST_LINE:
	p = "TEXTSW_FIRST_LINE";
	break;
      case TEXTSW_HISTORY_LIMIT:
	p = "TEXTSW_HISTORY_LIMIT";
	break;
      case TEXTSW_IGNORE_LIMIT:
	p = "TEXTSW_IGNORE_LIMIT";
	break;
      case TEXTSW_INSERTION_POINT:
	p = "TEXTSW_INSERTION_POINT";
	break;
      case TEXTSW_INSERT_FROM_FILE:
	p = "TEXTSW_INSERT_FROM_FILE";
	break;
      case TEXTSW_INSERT_MAKES_VISIBLE:
	p = "TEXTSW_INSERT_MAKES_VISIBLE";
	break;
      case TEXTSW_LENGTH:
	p = "TEXTSW_LENGTH";
	break;
      case TEXTSW_LINE_BREAK_ACTION:
	p = "TEXTSW_LINE_BREAK_ACTION";
	break;
      case TEXTSW_LOWER_CONTEXT:
	p = "TEXTSW_LOWER_CONTEXT";
	break;
      case TEXTSW_MEMORY_MAXIMUM:
	p = "TEXTSW_MEMORY_MAXIMUM";
	break;
      case TEXTSW_MODIFIED:
	p = "TEXTSW_MODIFIED";
	break;
      case TEXTSW_MULTI_CLICK_SPACE:
	p = "TEXTSW_MULTI_CLICK_SPACE";
	break;
      case TEXTSW_MULTI_CLICK_TIMEOUT:
	p = "TEXTSW_MULTI_CLICK_TIMEOUT";
	break;
      case TEXTSW_NOTIFY_PROC:
	p = "TEXTSW_NOTIFY_PROC";
	break;
      case TEXTSW_READ_ONLY:
	p = "TEXTSW_READ_ONLY";
	break;
      case TEXTSW_STATUS:
	p = "TEXTSW_STATUS";
	break;
      case TEXTSW_STORE_CHANGES_FILE:
	p = "TEXTSW_STORE_CHANGES_FILE";
	break;
      case TEXTSW_SUBMENU_EDIT:
	p = "TEXTSW_SUBMENU_EDIT";
	break;
      case TEXTSW_SUBMENU_FILE:
	p = "TEXTSW_SUBMENU_FILE";
	break;
      case TEXTSW_SUBMENU_FIND:
	p = "TEXTSW_SUBMENU_FIND";
	break;
      case TEXTSW_SUBMENU_VIEW:
	p = "TEXTSW_SUBMENU_VIEW";
	break;
      case TEXTSW_UPDATE_SCROLLBAR:
	p = "TEXTSW_UPDATE_SCROLLBAR";
	break;
      case TEXTSW_UPPER_CONTEXT:
	p = "TEXTSW_UPPER_CONTEXT";
	break;
      case WIN_CMS_CHANGE:
	p = "WIN_CMS_CHANGE";
	break;
      case WIN_FONT:
	p = "WIN_FONT";
	break;
      case WIN_MENU:
	p = "WIN_MENU";
	break;
      case WIN_SET_FOCUS:
	p = "WIN_SET_FOCUS";
	break;
      case XV_END_CREATE:
	p = "XV_END_CREATE";
	break;
      case XV_LEFT_MARGIN:
	p = "XV_LEFT_MARGIN";
	break;
      case XV_RIGHT_MARGIN:
	p = "XV_RIGHT_MARGIN";
	break;
      default:
	p = attr_name(attribute);
	/* suppress hexidecimal junk */
	if (strncmp(p, "attr #", 6) == 0)
	    p = NULL;
	break;
    }

    if (p != NULL)
	printf("%s: %s\n", mode, p);
}


/*
 * return pointer to string of the event name of that passed
 */
static char    *
txt2_debug_action_name(action)
    int             action;
{
    static char     number[10];
    char           *p = NULL;

    switch (action) {
      case ACTION_ADJUST:
	p = "ACTION_ADJUST";
	break;
      case ACTION_AGAIN:
	p = "ACTION_AGAIN";
	break;
      case ACTION_BACK:
	p = "ACTION_BACK";
	break;
      case ACTION_CAPS_LOCK:
	p = "ACTION_CAPS_LOCK";
	break;
      case ACTION_COPY:
	p = "ACTION_COPY";
	break;
      case ACTION_CUT:
	p = "ACTION_CUT";
	break;
      case ACTION_DO_IT:
	p = "ACTION_DO_IT";
	break;
      case ACTION_EMPTY:
	p = "ACTION_EMPTY";
	break;
      case ACTION_ERASE_CHAR_BACKWARD:
	p = "ACTION_ERASE_CHAR_BACKWARD";
	break;
      case ACTION_ERASE_CHAR_FORWARD:
	p = "ACTION_ERASE_CHAR_FORWARD";
	break;
      case ACTION_ERASE_LINE_BACKWARD:
	p = "ACTION_ERASE_LINE_BACKWARD";
	break;
      case ACTION_ERASE_LINE_END:
	p = "ACTION_ERASE_LINE_END";
	break;
      case ACTION_ERASE_WORD_BACKWARD:
	p = "ACTION_ERASE_WORD_BACKWARD";
	break;
      case ACTION_ERASE_WORD_FORWARD:
	p = "ACTION_ERASE_WORD_FORWARD";
	break;
      case ACTION_FIND_BACKWARD:
	p = "ACTION_FIND_BACKWARD";
	break;
      case ACTION_FIND_FORWARD:
	p = "ACTION_FIND_FORWARD";
	break;
      case ACTION_FRONT:
	p = "ACTION_FRONT";
	break;
      case ACTION_GO_CHAR_BACKWARD:
	p = "ACTION_GO_CHAR_BACKWARD";
	break;
      case ACTION_GO_CHAR_FORWARD:
	p = "ACTION_GO_CHAR_FORWARD";
	break;
      case ACTION_GO_COLUMN_BACKWARD:
	p = "ACTION_GO_COLUMN_BACKWARD";
	break;
      case ACTION_GO_COLUMN_FORWARD:
	p = "ACTION_GO_COLUMN_FORWARD";
	break;
      case ACTION_GO_DOCUMENT_END:
	p = "ACTION_GO_DOCUMENT_END";
	break;
      case ACTION_GO_DOCUMENT_START:
	p = "ACTION_GO_DOCUMENT_START";
	break;
      case ACTION_GO_LINE_BACKWARD:
	p = "ACTION_GO_LINE_BACKWARD ";
	break;
      case ACTION_GO_LINE_END:
	p = "ACTION_GO_LINE_END";
	break;
      case ACTION_GO_LINE_FORWARD:
	p = "ACTION_GO_LINE_FORWARD";
	break;
      case ACTION_GO_WORD_BACKWARD:
	p = "ACTION_GO_WORD_BACKWARD";
	break;
      case ACTION_GO_WORD_END:
	p = "ACTION_GO_WORD_END";
	break;
      case ACTION_GO_WORD_FORWARD:
	p = "ACTION_GO_WORD_FORWARD";
	break;
      case ACTION_INCLUDE_FILE:
	p = "ACTION_INCLUDE_FILE";
	break;
      case ACTION_LOAD:
	p = "ACTION_LOAD";
	break;
      case ACTION_MATCH_DELIMITER:
	p = "ACTION_MATCH_DELIMITER";
	break;
      case ACTION_MENU:
	p = "ACTION_MENU";
	break;
      case ACTION_NULL_EVENT:
	p = "ACTION_NULL_EVENT";
	break;
      case ACTION_OPEN:
	p = "ACTION_OPEN";
	break;
      case ACTION_PASTE:
	p = "ACTION_PASTE";
	break;
      case ACTION_PININ:
	p = "ACTION_PININ";
	break;
      case ACTION_PINOUT:
	p = "ACTION_PINOUT";
	break;
      case ACTION_PROPS:
	p = "ACTION_PROPS";
	break;
      case ACTION_REDO:
	p = "ACTION_REDO";
	break;
      case ACTION_REPLACE:
	p = "ACTION_REPLACE";
	break;
      case ACTION_SELECT:
	p = "ACTION_SELECT";
	break;
      case ACTION_SELECT_FIELD_BACKWARD:
	p = "ACTION_SELECT_FIELD_BACKWARD";
	break;
      case ACTION_SELECT_FIELD_FORWARD:
	p = "ACTION_SELECT_FIELD_FORWARD";
	break;
      case ACTION_STOP:
	p = "ACTION_STOP";
	break;
      case ACTION_STORE:
	p = "ACTION_STORE";
	break;
      case ACTION_TAKE_FOCUS:
	p = "ACTION_TAKE_FOCUS";
	break;
      case ACTION_UNDO:
	p = "ACTION_UNDO";
	break;
      case KBD_DONE:
	p = "KBD_DONE";
	break;
      case KBD_MAP:
	p = "KBD_MAP";
	break;
      case KBD_USE:
	p = "KBD_USE";
	break;
      case LOC_DRAG:
	p = "LOC_DRAG";
	break;
      case LOC_MOVE:
	p = "LOC_MOVE";
	break;
      case MAPPING_NOTIFY:
	p = "MAPPING_NOTIFY";
	break;
      case MS_LEFT:
	p = "MS_LEFT";
	break;
      case MS_MIDDLE:
	p = "MS_MIDDLE";
	break;
      case MS_RIGHT:
	p = "MS_RIGHT";
	break;
	/*
	 * case SEL_CLEAR:				p = "SEL_CLEAR";
	 * break; case SEL_NOTIFY:			p = "SEL_NOTIFY";
	 * break; case SEL_REQUEST:			p = "SEL_REQUEST";
	 * break;
	 */
      case SHIFT_ALT:
	p = "SHIFT_ALT";
	break;
      case SHIFT_ALTG:
	p = "SHIFT_ALTG";
	break;
      case SHIFT_BREAK:
	p = "SHIFT_BREAK";
	break;
      case SHIFT_CAPSLOCK:
	p = "SHIFT_CAPSLOCK";
	break;
      case SHIFT_CMD:
	p = "SHIFT_CMD";
	break;
      case SHIFT_LEFT:
	p = "SHIFT_LEFT";
	break;
      case SHIFT_LEFTCTRL:
	p = "SHIFT_LEFTCTRL";
	break;
      case SHIFT_LOCK:
	p = "SHIFT_LOCK";
	break;
      case SHIFT_META:
	p = "SHIFT_META";
	break;
      case SHIFT_NUMLOCK:
	p = "SHIFT_NUMLOCK";
	break;
      case SHIFT_RIGHT:
	p = "SHIFT_RIGHT";
	break;
      case SHIFT_RIGHTCTRL:
	p = "SHIFT_RIGHTCTRL";
	break;
      case SHIFT_TOP:
	p = "SHIFT_TOP";
	break;
      case TEXT_ACTION_INSERT_CHAR:
	p = NULL;
	break;
      case WIN_CIRCULATE_NOTIFY:
	p = "WIN_CIRCULATE_NOTIFY";
	break;
      case WIN_CIRCULATE_REQUEST:
	p = "WIN_CIRCULATE_REQUEST";
	break;
      case WIN_CLIENT_MESSAGE:
	p = "WIN_CLIENT_MESSAGE";
	break;
      case WIN_COLORMAP_NOTIFY:
	p = "WIN_COLORMAP_NOTIFY";
	break;
      case WIN_CONFIGURE_REQUEST:
	p = "WIN_CONFIGURE_REQUEST";
	break;
      case WIN_CREATE_NOTIFY:
	p = "WIN_CREATE_NOTIFY";
	break;
      case WIN_DESTROY_NOTIFY:
	p = "WIN_DESTROY_NOTIFY";
	break;
      case WIN_GRAVITY_NOTIFY:
	p = "WIN_GRAVITY_NOTIFY";
	break;
      case WIN_MAP_NOTIFY:
	p = "WIN_MAP_NOTIFY";
	break;
      case WIN_MAP_REQUEST:
	p = "WIN_MAP_REQUEST";
	break;
      case WIN_PROPERTY_NOTIFY:
	p = "WIN_PROPERTY_NOTIFY";
	break;
      case WIN_REPAINT:
	p = "WIN_REPAINT";
	break;
      case WIN_REPARENT_NOTIFY:
	p = "WIN_REPARENT_NOTIFY";
	break;
      case WIN_RESIZE:
	p = "WIN_RESIZE";
	break;
      case WIN_RESIZE_REQUEST:
	p = "WIN_RESIZE_REQUEST";
	break;
      case WIN_STOP:
	p = "WIN_STOP";
	break;
      case WIN_UNMAP_NOTIFY:
	p = "WIN_UNMAP_NOTIFY";
	break;
      default:
	p = number;
	sprintf(number, "<%d>", action);
	break;
    }

    return p;
}


/*
 * convert internal representations to a display string
 * 
 */
void
txt2_debug_print_action(action)
    int             action;
{
    printf("%s\n", txt2_debug_action_name(action));
}

/*
 * return name of action starting with the event structure
 */
extern char    *
text_debug_event_name(event)
    Event          *event;
{
    char           *p = txt2_debug_action_name(event_action(event));

    return p;
}


/*
 * this is called as a debugging aid when we want to see if the line indecies
 * are in the correct order still.. currently this is not called except from
 * the debugger.
 */
txt_line_index_chk_debug(textsw)
    Textob         *textsw;
{
    TLine          *cline;
    int             lcount = 0;
    int             lindex = 0;
    short           is_err = FALSE;

    for (cline = textsw->first_line;
	 cline != NULL;
	 cline = cline->next, lcount++) {

	if (lindex > cline->line_index) {
	    printf("inconsistent line_index at line %d\n",
			lcount);
	    is_err = TRUE;
	} else
	    lindex = cline->line_index;
    }

    if (is_err)
	printf("bad logic in line indexing!\n");
    else
	printf("lines are all in correct order.\n");
}


#ifdef DEBUG
Pkg_private void *
txt2_malloc(size)
    int	    size;
{
    return xv_malloc(size);
}


Pkg_private void *
txt2_calloc(nbr_elements, element_size)
    int	    nbr_elements;
    int	    element_size;
{
    return xv_calloc(nbr_elements, element_size);
}


Pkg_private void
txt2_debug_print_string(cp, len)
    char	   *cp;
    int		    len;
{
    int		    i;

    putchar('"');
    for (i=0; i<len; i++) {
	if (isprint(cp[i]))
	    putchar(cp[i]);
	else if (cp[i] == '\033')
	    printf("<ESC>");
	else if (cp[i] == '\n')
	    printf("<NL>");
	else if (cp[i] == '\r')
	    printf("<CR>");
	else if (cp[i] == '\010')
	    printf("<BS>");
	else if (iscntrl(cp[i]))
	    printf("<^%c>", cp[i]+'A'-1);
	else
	    printf("<0x%x>", cp[i]);
    }
    printf("\"\n");
}

#endif /* DEBUG */
