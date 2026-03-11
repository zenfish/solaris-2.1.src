#ident "@(#)greet.c	1.8 91/04/19 OWLOGIN SMI"



#include "misc.h"
#include <xview/xview.h>
#include <xview/frame.h>
#include <xview/panel.h>
#include <xview/font.h>
#include <xview/xv_xrect.h>
#include <xview/cms.h>
#include <xview/rect.h>
#include <xview/textsw.h>

#include <pwd.h>
#include <string.h>

extern struct passwd *loginPW;
extern int timeToDie;
void setenv();
void setfocus();
void help_activate();
void info_activate();


int loginAttempts;

GC gc_bigtext;
static GC gc_bigline;

static Xv_opaque login, passwd, start;
static Xv_opaque message;
static Xv_opaque loginpanel;


#define TICK 10
static int login_timer, saver_timer;
static int login_in_progress;



static Xv_Font
BuildBigText(frame, dpy)
    Frame frame;
    Display *dpy;
{
    Xv_Font bigfont;
    XGCValues gcv;
    Cms cms;

    bigfont = xv_find(frame, FONT,
	FONT_NAME, GR.BigTextFont,
	NULL);

    if (!bigfont) {
	bigfont = xv_get(frame, XV_FONT);
	if (!bigfont)
	    FatalError("Couldn't allocate text font");
    }

    cms = xv_get(frame, WIN_CMS);
    gcv.foreground = xv_get(cms, CMS_FOREGROUND_PIXEL);
    gcv.font = xv_get(bigfont, XV_XID);
    gcv.line_width = 1;
    gc_bigtext = XCreateGC(dpy, DefaultRootWindow(dpy),
	GCForeground|GCFont|GCLineWidth, &gcv);

    gcv.line_width = 2;
    gc_bigline = XCreateGC(dpy, DefaultRootWindow(dpy),
	GCForeground|GCLineWidth, &gcv);
    return bigfont;
}


static void
ResetToDefaults()
{
    xv_set(login, PANEL_VALUE, "", NULL);
    xv_set(passwd, PANEL_VALUE, "", NULL);
    xv_set(start, PANEL_VALUE, 0, NULL);
    xv_set(xv_get(start, XV_OWNER), PANEL_CARET_ITEM, start, NULL);
    return;
}


void
ClearMessage()
{
    xv_set(message,
	PANEL_LABEL_STRING, "",
	NULL);
    return;
}

void
SetMessage(msg)
    char *msg;
{
    xv_set(message,
	PANEL_LABEL_STRING, msg,
	NULL);
    return;
}


static void
TimeoutLogin()
{
    login_in_progress = False;

    ResetToDefaults();
    SetMessage(GR.Timeout);
    return;
}


static void
itimer_callback()
{
    extern void StartScreenSaver();
    extern screensaver_is_up;

    if (!screensaver_is_up) {
	saver_timer += TICK;
	if (saver_timer > GR.ScreenSaverTimeout) {
	    StartScreenSaver();
	    saver_timer = 0;
	}
    }

    if (login_in_progress) {
	login_timer += TICK;
	if (login_timer > GR.LoginTimeout) {
	    TimeoutLogin();
	    login_timer = 0;
	}
    }
    return;
}




/* ARGSUSED */
static void
paint_baseframe(frame, event, arg)
    Xv_Window frame;
    Event *event;
    Notify_arg arg;
{
    Display *dpy;
    int width, height;
    XID xid;
    extern void paint_infoframe();

    saver_timer = 0;

    dpy = (Display *) xv_get(frame, XV_DISPLAY);
    xid = xv_get(frame, XV_XID);

    width = xv_get(frame, XV_WIDTH);
    height = xv_get(frame, XV_HEIGHT);
    XDrawRectangle(dpy, xid,
	gc_bigline, 1, 1, (unsigned) width - 2, (unsigned) height - 2);
    XDrawRectangle(dpy, xid,
	gc_bigtext, 4, 4, (unsigned) width - 9, (unsigned) height - 9);

    return;
}


static Panel_setting
login_callback(item)
    Panel_item item;
{
    char *loginname;

    saver_timer = 0;

    loginname = (char *) xv_get(item, PANEL_VALUE);

    if (strlen(loginname) == 0) {
	SetMessage(GR.LoginHelp);
	return PANEL_NONE;
    }

    ClearMessage();
    panel_advance_caret(xv_get(item, XV_OWNER));
    return PANEL_NONE;
}


#ifndef DEBUGUI
/* REMIND: we may be able to just do a notify_stop in the DoLogin routine
* and get the same effect */
static Notify_value
stopAfterDestruction(client, status)
    Notify_client client;
    Destroy_status status;
{
    notify_next_destroy_func(client, status);
    notify_stop();
    return NOTIFY_DONE;
}
#endif


static void
DoLogin()
{
    Xv_Server ServerXvServer();
    extern char thepasswd[];
    extern void resetfocus();

    saver_timer = 0;
    login_in_progress = False;

    if (!TryToLogin((char *) xv_get(login, PANEL_VALUE),
		    (char *) xv_get(passwd, PANEL_VALUE))) {
	/*
	 * Destroy old login and passwd string
	 */
	ResetToDefaults();
    } else {
#ifndef DEBUGUI
	memccpy(thepasswd, (char *) xv_get(passwd, PANEL_VALUE), '\0', 8);
	notify_set_itimer_func(client, NOTIFY_FUNC_NULL,
		ITIMER_REAL, NULL, NULL);

	textsw_save(GR.console_log, 0, 0);
	resetfocus(ServerXvServer());
	notify_interpose_destroy_func(GR.infoframe, stopAfterDestruction);
	xv_destroy_safe(GR.loginframe);
	xv_destroy_safe(GR.helpframe);
	xv_destroy_safe(GR.infoframe);
	xv_destroy_safe(ServerXvServer());

	GR.loginframe = NULL;
	GR.infoframe = NULL;
	GR.helpframe = NULL;
	GR.console_log = NULL;
#else
	exit(0);
#endif
    }
    return;
}


/* ARGSUSED */
static Panel_setting
password_callback(item)
    Panel_item item;
{
    DoLogin();
    return PANEL_NONE;
}

static void
startws_callback(item)
    Panel_item item;
{
    int result;

    saver_timer = 0;

    result = xv_get(item, PANEL_VALUE);
    GR.DefaultSession = result;
    panel_advance_caret(xv_get(item, XV_OWNER));
    return;
}


static void
loginbutton_callback()
{
    DoLogin();
    return;
}

static void
cancelbutton_callback()
{
    saver_timer = 0;
    login_in_progress = False;
    ResetToDefaults();
    ClearMessage();
    return;
}

static void
help_callback()
{
    saver_timer = 0;
    help_activate();
    return;
}

static void
info_callback()
{
    saver_timer = 0;

    info_activate();
    xv_set(GR.loginframe, XV_SHOW, False, NULL);
    return;
}



static void
panel_screen_events(panel, event)
    Panel panel;
    Event *event;
{
    extern void panel_default_handle_event();

    saver_timer = 0;
    if (event_is_ascii(event))
	login_in_progress = True;

    panel_default_handle_event(panel, event);
    return;
}



void
login_activate()
{
    ClearMessage();
    ResetToDefaults();
    xv_set(GR.loginframe, XV_SHOW, True, NULL);
    setfocus(xv_get(login, XV_OWNER));
    return;
}


static int
MessageWidth(label)
    Xv_opaque label;
{
    int width;

    width = 0;

    xv_set(label, PANEL_LABEL_STRING, GR.LoginHelp, NULL);
    width = MAX(width, xv_get(label, XV_WIDTH));
    xv_set(label, PANEL_LABEL_STRING, GR.RejectLogin, NULL);
    width = MAX(width, xv_get(label, XV_WIDTH));
    xv_set(label, PANEL_LABEL_STRING, GR.NoLogins, NULL);
    width = MAX(width, xv_get(label, XV_WIDTH));
    xv_set(label, PANEL_LABEL_STRING, GR.Timeout, NULL);
    width = MAX(width, xv_get(label, XV_WIDTH));
    xv_set(label, PANEL_LABEL_STRING, " ", NULL);

    return width;
}

#define MIN_BORDER 20

static void
BuildLoginPanel(panel)
    Panel panel;
{
    Xv_opaque loginlabel, hostlabel;
    Xv_opaque helpbutton, infobutton, loginbutton, cancelbutton;
    int row, x, i;
    int maxwidth, width;
    int button_width;
    int lw, pw;
    char hostname[1024];

    row = 0;

    /*
     * Welcome label
     */
    loginlabel = xv_create(panel, PANEL_MESSAGE,
	PANEL_LABEL_STRING, GR.Welcome,
	PANEL_LABEL_FONT, GR.bigfont,
	NULL);
    width = xv_get(loginlabel, XV_WIDTH);
    maxwidth = width;

    /*
     * Hostname label
     */
    strcpy(hostname, GR.hostname);
    if (strcmp(GR.domainname, "noname")) {
	strcat(hostname, ".");
	strcat(hostname, GR.domainname);
    }
    hostlabel = xv_create(panel, PANEL_MESSAGE,
	PANEL_LABEL_STRING, hostname,
	PANEL_LABEL_FONT, GR.bigfont,
	NULL);
    width = xv_get(loginlabel, XV_WIDTH);
    maxwidth = MAX(width, maxwidth);

    /*
     * Message footer
     */
    message = xv_create(panel, PANEL_MESSAGE,
	NULL);
    width = MessageWidth(message);
    maxwidth = MAX(width, maxwidth);


    /*
     * Session choice item
     */
    start = xv_create(panel, PANEL_CHOICE,
	PANEL_LAYOUT, PANEL_VERTICAL,
	PANEL_CHOICE_NROWS, (GR.SessionCount - 1) / 5 + 1,
	PANEL_LABEL_STRING, GR.LoginUsingLabel,
	PANEL_NOTIFY_PROC, startws_callback,
	PANEL_VALUE, GR.DefaultSession,
	PANEL_DEFAULT_VALUE, GR.DefaultSession,
	XV_FOCUS_RANK, XV_FOCUS_PRIMARY,
	NULL);

    for (i = 0; i < GR.SessionCount; i++) {
	xv_set(start,
	    PANEL_CHOICE_STRING, i, GR.SessionList[i].sessionlabel,
	    NULL);
    }
    width = xv_get(start, XV_WIDTH);
    maxwidth = MAX(width, maxwidth);



    /*
     * Login text field
     */
    login = xv_create(panel, PANEL_TEXT,
	PANEL_LABEL_STRING, GR.Login,
	PANEL_VALUE_STORED_LENGTH, NMAX,
	PANEL_VALUE_DISPLAY_LENGTH, 2 * NMAX,
	PANEL_NOTIFY_PROC, login_callback,
	PANEL_NOTIFY_LEVEL, PANEL_SPECIFIED,
	PANEL_NOTIFY_STRING, "\n\r",
	NULL);
    lw = xv_get(login, XV_WIDTH);
    maxwidth = MAX(width, maxwidth);

    /*
     * Password text field
     */
    passwd = xv_create(panel, PANEL_TEXT,
	PANEL_LABEL_STRING, GR.Password,
	PANEL_VALUE_STORED_LENGTH, NMAX,
	PANEL_VALUE_DISPLAY_LENGTH, 2 * NMAX,
	PANEL_MASK_CHAR, ' ',
	PANEL_NOTIFY_PROC, password_callback,
	PANEL_NOTIFY_LEVEL, PANEL_SPECIFIED,
	PANEL_NOTIFY_STRING, "\n\r",
	NULL);
    pw = width = xv_get(passwd, XV_WIDTH);
    maxwidth = MAX(width, maxwidth);


    /*
     * All of the buttons
     */
    loginbutton = xv_create(panel, PANEL_BUTTON,
	PANEL_LABEL_STRING, GR.LoginButton,
	PANEL_NOTIFY_PROC, loginbutton_callback,
	NULL);

    cancelbutton = xv_create(panel, PANEL_BUTTON,
	PANEL_LABEL_STRING, GR.CancelButton,
	PANEL_NOTIFY_PROC, cancelbutton_callback,
	NULL);

    helpbutton = xv_create(panel, PANEL_BUTTON,
	PANEL_LABEL_STRING, GR.HelpButton,
	PANEL_NOTIFY_PROC, help_callback,
	NULL);

    infobutton = xv_create(panel, PANEL_BUTTON,
	PANEL_LABEL_STRING, GR.InfoButton,
	PANEL_NOTIFY_PROC, info_callback,
	NULL);

    button_width = xv_get(helpbutton, XV_WIDTH) +
	xv_get(infobutton, XV_WIDTH) +
	xv_get(loginbutton, XV_WIDTH) +
	xv_get(cancelbutton, XV_WIDTH) +
	3 * MIN_BORDER;
    maxwidth = MAX(button_width, maxwidth);

    /*
     * Pad maxwidth so that the supercaret doesn't end up overwriting
     * interesting areas.
     */
    maxwidth += 2 * MIN_BORDER;


    /*
     * Now set x and y location for all objects
     */
    xv_set(loginlabel,
	XV_X, (maxwidth - xv_get(loginlabel, XV_WIDTH)) / 2,
	XV_Y, xv_row(panel, row++),
	NULL);
    xv_set(hostlabel,
	XV_X, (maxwidth - xv_get(hostlabel, XV_WIDTH)) / 2,
	XV_Y, xv_row(panel, row++),
	NULL);

    xv_set(start,
	XV_X, (maxwidth - xv_get(start, XV_WIDTH)) / 2,
	XV_Y, xv_row(panel, row++),
	NULL);
    row += (GR.SessionCount - 1) / 5 + 1;

    if (lw > pw) {
	xv_set(login,
	    XV_X, (maxwidth - lw) / 2,
	    XV_Y, xv_row(panel, row++),
	    NULL);
	xv_set(passwd,
	    XV_X, (maxwidth - lw) / 2 + (lw - pw),
	    XV_Y, xv_row(panel, row++),
	    NULL);
    } else {
	xv_set(login,
	    XV_X, (maxwidth - pw) / 2 + (pw - lw),
	    XV_Y, xv_row(panel, row++),
	    NULL);
	xv_set(passwd,
	    XV_X, (maxwidth - pw) / 2,
	    XV_Y, xv_row(panel, row++),
	    NULL);
    }

    x = (maxwidth - button_width) / 2;
    xv_set(loginbutton,
	XV_X, x,
	XV_Y, xv_row(panel, row),
	NULL);
    x += xv_get(loginbutton, XV_WIDTH) + MIN_BORDER;
    xv_set(cancelbutton,
	XV_X, x,
	XV_Y, xv_row(panel, row),
	NULL);
    x += xv_get(cancelbutton, XV_WIDTH) + MIN_BORDER;
    xv_set(helpbutton,
	XV_X, x,
	XV_Y, xv_row(panel, row),
	NULL);
    x += xv_get(helpbutton, XV_WIDTH) + MIN_BORDER;
    xv_set(infobutton,
	XV_X, x,
	XV_Y, xv_row(panel, row++),
	NULL);


    xv_set(message,
	XV_X, 0,
	XV_Y, xv_row(panel, row),
	NULL);

    xv_set(panel,
	XV_WIDTH, maxwidth,
	XV_HEIGHT, xv_row(panel, row) + xv_get(message, XV_HEIGHT),
	PANEL_DEFAULT_ITEM, loginbutton,
	NULL);
    return;
}

static void
InitLoginScreen(frame)
    Frame frame;
{
    Panel panel;

    panel = xv_create(frame, PANEL,
	XV_X, MIN_BORDER,
	XV_Y, MIN_BORDER,
	PANEL_EVENT_PROC, panel_screen_events,
	NULL);
    BuildLoginPanel(panel);
    xv_set(frame,
	XV_WIDTH, 2 * MIN_BORDER + xv_get(panel, XV_WIDTH),
	XV_HEIGHT, 2 * MIN_BORDER + xv_get(panel, XV_HEIGHT),
	NULL);

    loginpanel = panel;
    return;
}


/*
 * Init clock to tick every TICK seconds
 */
static void
InitTimers()
{
    struct itimerval interval;

    interval.it_value.tv_sec = TICK;
    interval.it_value.tv_usec = 0;
    interval.it_interval.tv_sec = TICK;
    interval.it_interval.tv_usec = 0;
    (void) notify_set_itimer_func(client, itimer_callback,
	ITIMER_REAL, &interval, NULL);
    return;
}

static void
InitFrames(dpy)
    Display *dpy;
{
    Frame frame;
    int x, y;
    Cms cms;
    void InitWorkstationInfo();
    void InitHelp();

    cms = xv_create(NULL, CMS,
	CMS_CONTROL_CMS, TRUE,
	CMS_SIZE, CMS_CONTROL_COLORS + 1,
	CMS_NAMED_COLORS, "black", NULL,
	NULL);

    frame = (Frame) xv_create(NULL, FRAME,
	XV_SHOW, False,
	WIN_CMS, cms,
	WIN_TOP_LEVEL_NO_DECOR, TRUE,
	WIN_CONSUME_EVENTS, WIN_REPAINT, NULL,
	WIN_EVENT_PROC, paint_baseframe,
	WIN_RETAINED, FALSE,
	NULL);
    GR.loginframe = frame;
    GR.bigfont = BuildBigText(frame, dpy);
    InitLoginScreen(frame);
    x = (DisplayWidth(dpy, DefaultScreen(dpy)) - xv_get(frame, XV_WIDTH)) / 2;
    y = (DisplayHeight(dpy, DefaultScreen(dpy)) - xv_get(frame, XV_HEIGHT)) / 2;
    xv_set(frame,
	XV_X, x,
	XV_Y, y,
	NULL);
    login_activate();

    /*
     * this is a bit sleazy, but really improves the "feel" of login.
     * The initial login screen gets painted much faster.
     */
/*
    notify_dispatch();
    XFlush(dpy);
*/
    /* End sleaze */

    frame = (Frame) xv_create(NULL, FRAME,
	XV_SHOW, False,
	WIN_CMS, cms,
	WIN_TOP_LEVEL_NO_DECOR, TRUE,
	WIN_CONSUME_EVENTS, WIN_REPAINT, NULL,
	WIN_EVENT_PROC, paint_baseframe,
	WIN_RETAINED, FALSE,
	NULL);
    GR.infoframe = frame;
    InitWorkstationInfo(frame);
    x = (DisplayWidth(dpy, DefaultScreen(dpy)) - xv_get(frame, XV_WIDTH)) / 2;
    y = (DisplayHeight(dpy, DefaultScreen(dpy)) - xv_get(frame, XV_HEIGHT)) / 2;
    xv_set(frame,
	XV_X, x,
	XV_Y, y,
	NULL);

    frame = (Frame) xv_create(NULL, FRAME,
	XV_SHOW, False,
	WIN_CMS, cms,
	WIN_TOP_LEVEL_NO_DECOR, TRUE,
	WIN_CONSUME_EVENTS, WIN_REPAINT, NULL,
	WIN_EVENT_PROC, paint_baseframe,
	WIN_RETAINED, FALSE,
	NULL);
    GR.helpframe = frame;
    InitHelp(frame);
    x = (DisplayWidth(dpy, DefaultScreen(dpy)) - xv_get(frame, XV_WIDTH)) / 2;
    y += xv_get(GR.loginframe, XV_HEIGHT) + 10;
    xv_set(frame,
	XV_X, x,
	XV_Y, y,
	NULL);

    InitTimers();
    return;
}


static void
ContinueGreetUser()
{
    void ShutDown();
    void InitScreens();
    void GetWindowSystem();
    Display *dpy;

    loginAttempts = 0;
    if (!InitServerConnection(GR.Display))
	ShutDown();

    dpy = (Display *)xv_get(ServerXvServer(), XV_DISPLAY);
    GetWindowSystem(dpy);
    InitScreens(dpy);
    InitFrames(dpy);
    return;
}


void
GreetUser()
{
    void InitServer();
    void unsetenv();

    setenv("OPENWINHOME=", GR.OpenWinHome, True); 
    InitServer(ContinueGreetUser);
    unsetenv("OPENWINHOME=");
    return;
}
