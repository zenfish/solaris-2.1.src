#ident "@(#)xvcanvas.cc	1.115 23 Oct 1991 Copyright 1990 Sun Microsystems, Inc."

#include "common.h"
#include <math.h>
#include "xvcanvas.h"
#include "cps_iface.h"
#include "viewer.h"

#ifdef SVR4
#include <locale.h>
#endif

#define	FUDGE_FACTOR	 2
#define	CHARSPERLINE	70

extern	"C" {
	void	xv_help_show(Xv_opaque, char *, Event *);
};

#ifdef	DEBUG
extern	void		PrintRect(char *, Xv_opaque);
#define	DbgRect(s, xv)	(debug >= 3 ? (PrintRect((s),(xv)),1) : 0)
#else
#define	DbgRect(s, xv)
#endif	/* DEBUG */

EXTERN_FUNCTION(void frame_get_rect, (Frame frame, Rect *rptr));

#ifdef	CANVASMENU
typedef enum {
	NEXT_PAGE	= 1,
	PREV_PAGE	= 2,
	REDISPLAY	= 3,
	GO_BACK		= 4
} CanMenuValue;
#endif	/* CANVASMENU */

XVCANVAS::XVCANVAS(Frame	frame,
		   int		pixWdth,
		   int		pixHght,
		   int		xv_y,
		   VIEWER      *viewerArg)
{
	DbgFunc("XVCANVAS::XVCANVAS: entered" << endl);

	clipRects	= NULL;
	ignoreRepaint	= -1;
	newsCanId	= NULL;
	sbar		= NULL;
	viewer		= viewerArg;		// parent object
	viewWin		= NULL;

	// Create canvas
	pscan		= (PScanvas)
		xv_create(frame,			PSCANVAS,
			  PSCANVAS_REPAINT_PROC,	XVCANVAS::RepaintProc,
			  PSCANVAS_SYNC,		FALSE,
			  WIN_BIT_GRAVITY,		ForgetGravity,
			  WIN_CLIENT_DATA,		(caddr_t)this,
			  WIN_COLLAPSE_EXPOSURES,	TRUE,
			  XV_HEIGHT,			pixHght,
			  XV_VISUAL_CLASS,		StaticColor,
			  XV_WIDTH,			pixWdth,
			  XV_X,				0,
			  XV_Y,				xv_y,
			  XV_NULL);
// Events
	(void)	   xv_set(pscan,
			  WIN_CONSUME_EVENTS,
			  WIN_NO_EVENTS,
			  ACTION_ADJUST,
			  ACTION_GO_DOCUMENT_END,
			  ACTION_GO_DOCUMENT_START,
			  ACTION_GO_PAGE_BACKWARD,
			  ACTION_GO_PAGE_FORWARD,
			  ACTION_HELP,
			  ACTION_SELECT,
			  ACTION_UNDO,
			  WIN_ASCII_EVENTS,
			  WIN_LEFT_KEYS,
			  WIN_META_EVENTS,
			  WIN_MOUSE_BUTTONS,
			  WIN_RIGHT_KEYS,
			  XV_NULL,
			  WIN_IGNORE_EVENTS,
			  WIN_TOP_KEYS,
			  WIN_UP_ASCII_EVENTS,
			  WIN_UP_META_EVENTS,
			  XV_NULL,
			  WIN_EVENT_PROC,		EventProc,
			  XV_NULL);

#ifdef	CANVASMENU
	CreateCanvasMenu(frame);
#endif	/* CANVASMENU */

	// Get the newsCanId for ps_setcanvas()
	newsCanId = (NeWStoken) xv_get(pscan, PSCANVAS_NEWSTOKEN);

	DbgMed("XVCANVAS::XVCANVAS: set newsCanId to \"" <<
	       newsCanId << "\"" << endl);

#ifdef DEBUG
	ps_InitNeWS(debug);
#else
	ps_InitNeWS();
#endif DEBUG

	ps_Save();
	ps_flush_PostScript();

	viewWin = (Xv_window) xv_get(pscan, OPENWIN_NTH_VIEW, 0);
}

// Low-level canvas input event handler.
void
XVCANVAS::EventProc(Xv_Window pWin, Event *event, Notify_arg)
{
	XVCANVAS       *canObj;
	const int	xloc		= event_x(event);
	const int	yloc		= event_y(event);


	DbgLow("XVCANVAS::EventProc: entered" << endl);
	DbgLow("XVCANVAS::EventProc:" << endl);
	DbgLow("\tevent->ie_code\t= " << event->ie_code << endl);
	DbgLow("\tevent->action\t= " << event_action(event) << endl);
	DbgLow("\tevent->ie_shiftmask\t= " << event_shiftmask(event) << endl);
	DbgLow("\tevent->ie_locx\t= " << event_x(event) << endl);
	DbgLow("\tevent->ie_locy\t= " << event_y(event) << endl);
	DbgLow("\tevent->ie_time\t= " << event_time(event).tv_sec << " "
	       << event_time(event).tv_usec << endl);

	if (event_is_up(event))
		return;

	// Get the C++ object associated with this canvas
	canObj	= (XVCANVAS *) xv_get(pWin, WIN_CLIENT_DATA);

	switch (event_action(event)) {

	case ACTION_HELP:
		if (event_is_down(event)) {
			DbgLow("XVCANVAS::EventHandler: ACTION_HELP at:\t"
			       << "(" << xloc << ", " << yloc << ")" << endl);
			xv_help_show(canObj->viewWin, VIEWER_CANVAS_HELP,
				     event);
		}
		break;

	case ACTION_SELECT:
	case MS_LEFT:
		event = pscanvas_xlate_event_xy(canObj->pscan, event);
		DbgLow("XVCANVAS::EventHandler: ACTION_SELECT at:\t"
		       << "(" << xloc << ", " << yloc << ")" << endl);
		(void) canObj->viewer->SetSelection(event);
		break;

#ifdef	CANVASMENU
	case ACTION_MENU:
	case MS_RIGHT:
		if (event_is_down(event)) {
			DbgLow("XVCANVAS:EventHandler: ACTION_MENU at:\t"
			       << "(" << xloc << ", " << yloc << ")"
			       << endl);
			menu_show(canObj->canvasMenu, canObj->viewWin, event,
				  XV_NULL);
		}
		break;
#endif	/* CANVASMENU */

	case ACTION_GO_PAGE_FORWARD:
	case KEY_RIGHT(15):		//Go to next page
		DbgLow("XVCANVAS:EventHandler: "
		       << "ACTION_GO_PAGE_FORWARD at:\t"
		       << "(" << xloc << ", " << yloc << ")" << endl);

		(void) canObj->viewer->GotoNextPage();
		break;
		
	case ACTION_GO_DOCUMENT_START:
	case KEY_RIGHT(7):		//Go to first page
		DbgLow("XVCANVAS:EventHandler: "
		       << "ACTION_GO_DOCUMENT_START at:\t"
		       << "(" << xloc << ", " << yloc << ")" << endl);

		(void) canObj->viewer->GotoPrevDoc();
		break;
		
	case ACTION_GO_PAGE_BACKWARD:
	case KEY_RIGHT(9):		//Go to previous page
		DbgLow("XVCANVAS:EventHandler: "
		       << "ACTION_GO_PAGE_BACKWARD at:\t"
		       << "(" << xloc << ", " << yloc << ")" << endl);

		(void) canObj->viewer->GotoPrevPage();
		break;

	case ACTION_GO_DOCUMENT_END:
	case KEY_RIGHT(13):		//Go to last page
		DbgLow("XVCANVAS:EventHandler: "
		       << "ACTION_GO_DOCUMENT_END at:\t"
		       << "(" << xloc << ", " << yloc << ")" << endl);

		(void) canObj->viewer->GotoNextDoc();
		break;

	case ACTION_UNDO:
	case KEY_LEFT(4):
		DbgLow("XVCANVAS:EventHandler: ACTION_UNDO at:\t"
		       << "(" << xloc << ", " << yloc << ")" << endl);
		(void) canObj->viewer->GoBack();
		break;

#ifdef	DEBUG
	case WIN_RESIZE:
		DbgMed("XVCANVAS:EventHandler: WIN_RESIZE" << endl);
		break;
#endif	/* DEBUG */

	default:
		break;
	}

	return;
}

#ifdef	CANVASMENU
void
XVCANVAS::CreateCanvasMenu(Frame frame)
{
	static	STRING	title,
			next_page,
			previous_page,
			redisplay,
			go_back;
		

	DbgFunc("XVCANVAS::CreateCanvasMenu: entered" << endl);
	
	title = gettext("Viewer");
	next_page = gettext("Next Page");
	previous_page = gettext("Previous Page");
	redisplay = gettext("Redisplay");
	go_back = gettext("Go Back");

	canvasMenu = (Menu)
		xv_create(XV_NULL,			MENU,
			  MENU_GEN_PIN_WINDOW,		frame,	(char *) title,
			  MENU_ITEM,
			  MENU_STRING,			(char *) next_page,
			  MENU_VALUE,			NEXT_PAGE,
			  MENU_ACTION_PROC,		XVCANVAS::MenuActionProc,
			  XV_HELP_DATA,			NEXTPAGE_MENUITEM_HELP,
			  XV_NULL,
			  MENU_ITEM,
			  MENU_STRING,			(char *) previous_page,
			  MENU_VALUE,			PREV_PAGE,
			  MENU_ACTION_PROC,		XVCANVAS::MenuActionProc,
			  XV_HELP_DATA,			PREVPAGE_MENUITEM_HELP,
			  XV_NULL,
			  MENU_ITEM,
			  MENU_STRING,			(char *) redisplay,
			  MENU_VALUE,			REDISPLAY,
			  MENU_ACTION_PROC,		XVCANVAS::MenuActionProc,
			  XV_HELP_DATA,		       REDISPLAY_MENUITEM_HELP,
			  XV_NULL,
			  MENU_ITEM,
			  MENU_STRING,			(char *) go_back,
			  MENU_VALUE,			GO_BACK,
			  MENU_ACTION_PROC,		XVCANVAS::MenuActionProc,
			  XV_HELP_DATA,			GOBACK_MENUITEM_HELP,
			  XV_NULL,
			  MENU_CLIENT_DATA,		(caddr_t) this,
			  MENU_DEFAULT,			NEXT_PAGE,
			  XV_VISUAL_CLASS,		PseudoColor,
			  0);
	return;
}

// Low-level canvas menu action proc
void
XVCANVAS::MenuActionProc(Menu menu, Menu_item menuItem)
{

	// Local variables
	XVCANVAS       *canObj;
	CanMenuValue	menuValue;

	DbgFunc("XVCANVAS::MenuActionProc: entered" << endl);

	menuValue = (CanMenuValue) xv_get(menuItem, MENU_VALUE);

	assert((int) menuValue >= NEXT_PAGE && (int) menuValue <= GO_BACK);

	// Get the canvas object
	canObj	= (XVCANVAS *) xv_get(menu, MENU_CLIENT_DATA);

	switch (menuValue) {

	case NEXT_PAGE:
		(void) canObj->viewer->GotoNextPage();
		break;

	case PREV_PAGE:
		(void) canObj->viewer->GotoPrevPage();
		break;

	case REDISPLAY:
		(void) canObj->viewer->Repaint();
		break;

	case GO_BACK:
		(void) canObj->viewer->GoBack();
		break;
	}

	return;
}
#endif	/* CANVASMENU */

void
XVCANVAS::DrawBox(BBox *bbox, HiliteType boxType)
{
	const BBox     *vuBox = viewer->GetVuBox();

	PrepCanvas();

	ps_DrawBox((int) boxType,
		   bbox->ll_x, bbox->ll_y, bbox->ur_x, bbox->ur_y);

	ps_flush_PostScript();

	return;
}

void
XVCANVAS::PrepCanvas()
{
	const BBox     *vuBox		= viewer->GetVuBox();
	const float	magFactor	= viewer->GetMagFactor();

	int		origin_dx;
	int		origin_dy;

	DbgFunc("XVCANVAS::PrepCanvas: entered" << endl);

	// Set the damage areas (the clip region)
	(void) xv_set(pscan,
		      PSCANVAS_CLIPRECTS,	clipRects,
		      XV_NULL);


	// NOTE: ORDER OF SCALING & XLATION IS SIGNIFICANT!!

	// If PART_PAGE, ...
	if (viewer->GetViewMode() == PART_PAGE) {
		// ... make the top of the page the top of the viewWin
		DbgMed("\tpscan:XV_HEIGHT\t= "
		       << (int) xv_get(pscan, XV_HEIGHT)
		       << endl);
		DbgMed("\tviewWin:XV_HEIGHT\t= "
		       << (int) xv_get(viewWin, XV_HEIGHT)
		       << endl);
		DbgMed("\tSCROLLBAR_VIEWSTART\t= " << sbar->GetViewStart()
		       << endl);
#ifdef	undef
		origin_dy = sbar->GetViewStart();
#endif	/* undef */

		origin_dy = (sbar->GetViewStart() +
			     (int) xv_get(pscan, XV_HEIGHT) -
			     nint(magFactor*DocHght(vuBox)));

		DbgMed("xlate origin in y direction (due to scroll) by:\t"
		       << origin_dy << endl);

		ps_XlateOrigin(0, origin_dy);
	}

	// Scale the canvas
	ps_ScaleCanvas(magFactor);

	// Xlate the origin to the lower left corner of the VuBox
	origin_dx = -vuBox->ll_x;
	origin_dy = -vuBox->ll_y;

	DbgMed("xlate origin by:\t\t"
	       << origin_dx << ", " << origin_dy
	       << endl);

	// Translate the origin
	ps_XlateOrigin(origin_dx, origin_dy);

	return;
}

// Handle canvas repaint events.
void
XVCANVAS::RepaintProc(PScanvas		pscan,
		      Xv_Window		/* IGNORED */,
		      Display *		/* IGNORED */,
		      Window		/* IGNORED */,
		      Xv_xrectlist     *xrects)
{
	XVCANVAS       *canObj;

	DbgFunc("XVCANVAS::RepaintProc - entered" << endl);

	// Get the C++ canvas object
	canObj = (XVCANVAS *) xv_get(pscan, WIN_CLIENT_DATA);

	if (--canObj->ignoreRepaint > 0) {
		DbgMed("XVCANVAS::RepaintProc: ignoreRepaint = "
		       << canObj->ignoreRepaint << " - ignoring repaint"
		       << endl);
		return;
	}
	else if (canObj->ignoreRepaint < 0) {
		canObj->ignoreRepaint = 0;
	}

	canObj->clipRects = xrects;

	DbgMed("XVCANVAS::RepaintProc: calling view->Repaint()"
		<< endl);

	// Repaint the window
	canObj->viewer->Repaint();

	canObj->clipRects = NULL;

	return;
}

void
XVCANVAS::ResetPSState()
{
	ps_Restore();
	ps_Save();
	ps_flush_PostScript();
}

STATUS
XVCANVAS::SendData(char *ptr, int nbytes)
{
	STATUS	status;

	DbgFunc("XVCANVAS::SendData: entered" << endl);

	status = ((psio_write((u_char *) ptr, sizeof(u_char), nbytes,
			      PostScript)) ? STATUS_OK : STATUS_FAILED);

	if (status == STATUS_OK) {
		ps_flush_PostScript();
	}

	return(status);
}

STATUS
XVCANVAS::SendPage(char *ptr, int nbytes)
{
	DbgFunc("XVCANVAS::SendPage: entered" << endl);


	PrepCanvas();

	ps_gsave();
	ps_EraseCanvas();
	ps_grestore();

	return(SendData(ptr, nbytes));
}

void
XVCANVAS::SetPScanSize(int wdth, int hght)
{
	const int	currHght = (int) xv_get(pscan, XV_HEIGHT);
	const int	currWdth = (int) xv_get(pscan, XV_WIDTH);

	DbgFunc("XVCANVAS::SetPScanSize: desired(wdth, hght):\t"
		<< "(" << wdth << ", " << hght << ")" << endl);

	DbgMed("XVCANVAS::SetPScanSize: current(wdth, hght):\t"
	       << "(" << currWdth << ", " << currHght << ")" << endl);

	/*
	 * XXX - Kludge
	 * 
	 * Enlarging the canvas and viewWin causes 3 calls to RepaintProc() and
	 * shrinking it causes 2 calls ... the canvas gets repainted too many
	 * times. This can be extremely expensive. Use ignoreRepaint to avoid
	 * the extra repaints.
	 * 
	 * See also RepaintProc()
	 */

	ignoreRepaint++;

	if (hght && wdth && currWdth != wdth && currHght != hght) {
		(void) xv_set(pscan,
			      XV_HEIGHT, hght,
			      XV_WIDTH, wdth,
			      XV_NULL);

	}
	else if (wdth && currWdth != wdth) {
		(void) xv_set(pscan,
			      XV_WIDTH, wdth,
			      XV_NULL);
	}
	else if (hght && currHght != hght) {
		(void) xv_set(pscan,
			      XV_HEIGHT, hght,
			      XV_NULL);
	}
	else {
		ignoreRepaint--;
		return;
	}

	DbgMed("XVCANVAS::SetPScanSize: final(wdth, hght):\t"
	       << "(" << (int) xv_get(pscan, XV_WIDTH)
	       << ", " << (int) xv_get(pscan, XV_HEIGHT)
	       << ")" << endl);


	return;
}

void
XVCANVAS::SetSize(int canWdth, int canHght)
{
	int		bottom;
	Display	       *dpy = (Display *)xv_get(xv_default_server, XV_DISPLAY);
	Rect		frect;
	int		right;

	DbgFunc("XVCANVAS::SetSize: entered\n");

	if (canWdth < 0 && canHght < 0) {
		return;
	}

	// Clear out the ignoreRepaint flag
	ignoreRepaint = 0;

	SetPScanSize(canWdth, canHght);

	if (viewer->GetViewMode() == PART_PAGE) {
		if (!canHght)
			canHght = (int) xv_get(pscan, XV_HEIGHT);

		sbar->Resize(canWdth, canHght);
	}

	/*
	 * XXX - For some reason we get fewer repaint events if the window is
	 * resized off the bottom of the display. So check for that, and
	 * prepare the canvas for a repaint (set ignoreRepaint to 1 and clear
	 * clipRects).
	 */

	frame_get_rect(xv_get(pscan, WIN_PARENT), &frect);

	bottom	= frect.r_top + frect.r_height;
	right	= frect.r_left + frect.r_width;

	if (right > DisplayWidth(dpy, DefaultScreen(dpy)) &&
	    bottom > DisplayHeight(dpy, DefaultScreen(dpy))) {
		DbgMed("XVCANVAS::SetSize: set up for repaint" << endl);
		ignoreRepaint = 1;
		clipRects = NULL;
	}

	return;
}

void
XVCANVAS::SetViewMode(ViewMode modeArg)
{
	DbgFunc("XVCANVAS::SetViewMode: new-mode = " << modeArg << endl);

	switch (modeArg) {
	case FULL_PAGE:
		assert(sbar != NULL);
		sbar->Reset();
		delete(sbar);
		sbar = NULL;
		break;

	case PART_PAGE:
		assert(sbar == NULL);
		sbar = new XVSCROLLBAR(pscan, viewer);
		if (sbar->Init() != STATUS_OK) {
			console.Message(
				gettext("can't initialize scroll bar"));
			exit(1);
		}
		break;

	default:
		return;
	}
}

void
XVCANVAS::SetViewWinSize(int wdth, int hght)
{
	const int	currHght = (int) xv_get(viewWin, XV_HEIGHT);
	const int	currWdth = (int) xv_get(viewWin, XV_WIDTH);

	DbgFunc("XVCANVAS::SetViewWinSize: desired(wdth, hght):\t"
		<< "(" << wdth << ", " << hght << ")" << endl);

	DbgMed("XVCANVAS::SetViewWinSize: current(wdth, hght):\t"
	       << "(" << currWdth << ", " << currHght << ")" << endl);

	/*
	 * XXX - Kludge
	 *
	 * See the note in SetPSCanSize regarding ignoreRepaint++
	 * 
	 */

	ignoreRepaint++;

	sbar->Resize(wdth, hght);

	if (hght > 0 && wdth > 0) {
		(void) xv_set(viewWin,
			      XV_HEIGHT,		hght,
			      XV_WIDTH,			wdth,
			      XV_NULL);
	}
	else if (wdth > 0) {
		(void) xv_set(viewWin,
			      XV_WIDTH,			wdth,
			      XV_NULL);
	}
	else if (hght > 0) {
		(void) xv_set(viewWin, 
			      XV_HEIGHT,		hght,
			      XV_NULL);
	}
	else {
		ignoreRepaint--;
		return;
	}

	DbgMed("XVCANVAS::SetViewWinSize: final(wdth, hght):\t"
	       << "("	<< wdth
	       << ", "	<< hght
	       << ")"	<< endl);

	return;
}

XVCANVAS::~XVCANVAS()
{
	DbgFunc("XVCANVAS::~XVCANVAS entered" << endl);

	xv_set(pscan,
		WIN_MAP,	FALSE,
		0);

	if (sbar)
		delete(sbar);

	(void) xv_destroy_safe(pscan);
}
