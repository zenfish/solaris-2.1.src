#include <nlist.h>
#include <stdio.h>
#include <strings.h>
#include <values.h>
#include <fcntl.h>
#include <kvm.h>


#include <sys/dk.h>
#include <sys/file.h>
#include <sys/time.h>
#include <sys/resource.h>
#include <sys/types.h>
#include <sys/vm.h>	/* includes vmmeter.h */
#include <sys/param.h>

#include <xview/xview.h>
#include <xview/text.h>
#include <xview/tty.h>
#include <xview/panel.h>
#include <xview/canvas.h>
#include <xview/cursor.h>
#include <xview/notice.h>
#include <xview/font.h>
#include <xview/fullscreen.h>
#include <xview/openmenu.h>
#include <xview/svrimage.h>
#include <xview/scrollbar.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <xview/cmsrainbow.h>

#define  ERR            0.010
#define  MAX_STR_SIZE   200
#define  DEFAULT_COUNT  100
#define  MAX_NUM_ARG    50
#define  MAX_LOOP_COUNT 10000
#define  STR_SIZE       100
#define  CDLIGHT        100
#define  CDHEAVY        1000
#define  NUM_ITEMS      7
#define  NUM_CR_OPTIONS 10
#define  MAX_NAME_SIZE  50
#define  TIMEDIFF( start, stop ) \
             ((float) ((stop.tv_sec - start.tv_sec) + \
			 (stop.tv_usec - start.tv_usec) / 1000000.0))

#define SERVER_USAGE    1   /* report server memory usage */

/* WARNING: The enumeration "panelArgs", the array panelItems must all be updated
 *     together whenever a new option is added, old option is deleted, and the
 *     order of the existing options is permuted.
*/
typedef enum {
	PANEL_BUTTONS,
	PANEL_MESSAGES,
	PANEL_CHOICES,
	PANEL_TOGGLES,
	PANEL_LISTS,
	PANEL_SLIDERS,
	PANEL_TEXTS,
} panelArgs;

typedef struct {
	char  *name;
	Xv_opaque  data;
} crOption;

static crOption crOptions[] = {
    "frame", (Xv_opaque) FRAME,  /* options to create/destroy benchmark */
    "canvas", (Xv_opaque) CANVAS,
    "panel", (Xv_opaque) PANEL,
    "menu", (Xv_opaque) MENU,
    "cursor", (Xv_opaque) CURSOR,
    "scrollbar", (Xv_opaque) SCROLLBAR,
    "textsw", (Xv_opaque) TEXTSW,
    "window", (Xv_opaque) WINDOW,
    "icon", (Xv_opaque) ICON,
	0, 0
};


static crOption panelItems[] = {
	"button", (Xv_opaque) PANEL_BUTTON,
	"message", (Xv_opaque) PANEL_MESSAGE,
	"choice", (Xv_opaque) PANEL_CHOICE,
	"toggle", (Xv_opaque) 0,
	"list", (Xv_opaque) PANEL_LIST,
	"slider", (Xv_opaque) PANEL_SLIDER,
	"text", (Xv_opaque) PANEL_TEXT,
	0, 0
};

typedef enum {
	CREATE_FRAMES,
	CREATE_CANVASES,
	CREATE_PANELS,
	CREATE_MENUES,
	CREATE_CURSORS,
	CREATE_SCROLLBARS,
	CREATE_TEXTSWS,
/*
	CREATE_TTYS,
*/
	CREATE_WINDOWS,
	CREATE_ICONS,
} crArgs;

typedef enum {
	MAP_FRAMES,
	MAP_CANVASES,
	MAP_PANELS,
	MAP_MENUES,
	MAP_CURSORS,
	MAP_SCROLLBARS,
	MAP_TEXTSWS,
/*
	MAP_TTYS,
*/
	MAP_WINDOWS,
	MAP_ICONS,
} mapArgs;


typedef struct XVParms {
	Display     *display;
	Panel       panel;
	Panel_button_item  button;
	Panel_choice_item  choice;
	Panel_message_item  message;
	Panel_item  toggle;
	Panel_item  list;
	Panel_item  slider;
	Panel_item  text;
	Frame       frame;
	Textsw      txtsw;
	Canvas      canvas;
	Menu        menu;
	Icon        icon;
	Xv_Cursor   cursor;
	Xv_window   canvaspw;
	Scrollbar   scrollbar;
	Textsw      tsw;
	GC          fggc;
	GC          bggc;
	unsigned long   foreground;
	unsigned long   background;
} XVParmRec, *XVParms;

XVParmRec  parms;
XVParmRec  map;

Notify_value Interposer();
							 
/* WARNING: The enumeration "ArgName", the array cmdLineFlags must all be updated
 *     together whenever a new option is added, old option is deleted, and the
 *     order of the existing options is permuted.
*/
    
typedef enum  {
    MAP_ALL,
    MAP,
    ELAPSED_T,
    DISPLAY,
    RETAINED, 
    XDRAW, 
    NUM_EXEC,
    CREATE, 
    ALL,
    CREATE_ALL,
    VECTORS,
    TEXTS, 
    SCROLL,
    IN_FILE,
    FRAMES,
    CANVASES,
    PANELS,
    MENUES,
    CURSORS,
    SCROLLBARS,
    TEXTSWS,
    TTYS,
    WINDOWS,
    ICONS,
} ArgName;

typedef struct {
    char  *name;
    char  *longName;
    Xv_opaque   data;
} cmdLineFlag;

cmdLineFlag *FindCmd();
static cmdLineFlag  cmdLineFlags[] = {
    "-ma", "-mapall", (Xv_opaque) 0,
    "-m", "-map", (Xv_opaque) 0,
    "-e", "-elapse", (Xv_opaque) 0,
    "-d", "-display", (Xv_opaque) 0,
    "-r" , "-retained", (Xv_opaque) 0,
    "-xd", "-xdraw", (Xv_opaque) 0,    
    "-count" , "-num_exec", (Xv_opaque) 0,
    "-c" , "-create", (Xv_opaque) 0,  
    "-a" , "-all", (Xv_opaque) 0,     
    "-ca", "-createall", (Xv_opaque) 0,
    "-vec","-vectors", (Xv_opaque) 0,
    "-t" , "-text", (Xv_opaque) 0,
    "-s" , "-scroll", (Xv_opaque) 0,
    "-in", "-input_file", (Xv_opaque) 0,
    "-frame", "" , (Xv_opaque) FRAME, /* Full benchmark for each object */
    "-canvas", "", (Xv_opaque) CANVAS,
    "-panel", "", (Xv_opaque) PANEL,
    "-menu", "", (Xv_opaque) MENU,
    "-cursor", "", (Xv_opaque) CURSOR,
    "-scrollbar", "", (Xv_opaque) SCROLLBAR,
    "-textsw", "", (Xv_opaque) TEXTSW,
    "-tty", "", (Xv_opaque) TTY,
    "-window", "", (Xv_opaque) WINDOW,
    "-icon", "", (Xv_opaque) ICON,
    0, 0, 0
};

int itemArr[NUM_ITEMS];
int crArr[NUM_CR_OPTIONS];
int optArr[MAX_NUM_ARG];
char display[STR_SIZE];

int mapOpArr[NUM_CR_OPTIONS];

#ifdef SERVER_USAGE
#include "server.h"
#include <errno.h>
float  stUsed, enUsed, stAvail, enAvail, stSize, enSize;
#endif SERVER_USAGE

