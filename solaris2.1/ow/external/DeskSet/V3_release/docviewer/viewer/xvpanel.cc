#ident "@(#)xvpanel.cc	1.53 23 Oct 1991 Copyright 1989 Sun Microsystems, Inc."

#include "common.h"
#include <stdio.h>	// This is needed for notify.h
#include <math.h>
#include <xview/xview.h>
#include "psviewer.h"
#include "xvpanel.h"
#include "spothelp.h"

#ifdef SVR4
#include <locale.h>
#endif

#define	DV_PGBUTTONS_GLYPH_HGHT	11

#ifndef	MAX
#define	MAX(a,b)	((a) > (b) ? (a) : (b))
#endif	/* MAX */

#define	INTER_ITEM_SPACE	10

// Functions called
#ifdef DEBUG
extern void		PrintRect(char *, Xv_opaque);
#endif /* DEBUG */

XVPANEL::XVPANEL(Frame		parentFrameArg,
		 ViewerType	viewerTypeArg,
		 PSVIEWER      *psViewerArg)
{
	int		hght;
	const int	wdth	= (int) xv_get(parentFrameArg, XV_WIDTH);

	DbgFunc("XVPANEL::XVPANEL: entered" << endl);

	frame		= parentFrameArg;
	followLinkItem	= XV_NULL;
	minWdth		= -1;
	psViewer	= psViewerArg;
	viewerType	= viewerTypeArg;

	panel		= (Panel)
		xv_create(frame,		PANEL,
			  PANEL_CLIENT_DATA,	(caddr_t) this,
			  PANEL_LAYOUT,		PANEL_HORIZONTAL,
			  XV_X,			0,
			  XV_Y,			0,
			  XV_NULL);

	DbgFunc("XVPANEL::XVPANEL: creating panel buttons" << endl);

	// XXX - Order of these two calls is important
	CreateButtons();

	hght = MAX((int) xv_get(magButton, XV_HEIGHT),
		   (int) xv_get(pgBwdButton, XV_HEIGHT));

	// Caculate the height of the panel from the buttons
	hght += (2 * PANEL_ITEM_Y_START);

	xv_set(panel, XV_HEIGHT, hght, XV_WIDTH, wdth, XV_NULL);

	LayOutPanel();

	magWin = new(MAGWIN)(frame);
}

void
XVPANEL::CreateButtons()
{
	static	STRING	follow_link,
			hide_links,
			page_info,
			partial_page ,
			smaller,
			standard_size,
			larger,
			custom_magnification;

	follow_link = gettext("Follow Link");
	hide_links = gettext("Hide Links");
	page_info = gettext("Page Info ...");
	partial_page = gettext("Partial Page");

	viewMenu	= (Menu)
		xv_create(XV_NULL,		MENU,
			  MENU_CLIENT_DATA,	(caddr_t) this,
			  MENU_DEFAULT,		(int) FOLLOW_LINK,
			  MENU_ITEM,
			  MENU_STRING,		(char *) follow_link,
			  MENU_VALUE,		FOLLOW_LINK,
			  MENU_ACTION_PROC,	XVPANEL::ViewMenuActionProc,
			  XV_HELP_DATA,		FOL_LINK_MENUITEM_HELP,
			  XV_NULL,
			  MENU_ITEM,
			  MENU_STRING,		(char *) hide_links,
			  MENU_VALUE,		HIDE_SHOW_LINKS,
			  MENU_ACTION_PROC,	XVPANEL::ViewMenuActionProc,
			  XV_HELP_DATA,		SHOWLINKS_MENUITEM_HELP,
			  XV_NULL,
			  MENU_ITEM,
			  MENU_STRING,		(char *) page_info,
			  MENU_VALUE,		PAGE_INFO,
			  MENU_ACTION_PROC,	XVPANEL::ViewMenuActionProc,
			  XV_HELP_DATA,		PAGEINFO_MENUITEM_HELP,
			  XV_NULL,
			  MENU_ITEM,
			  MENU_STRING,		(char *) partial_page,
			  MENU_VALUE,		PARTIAL_FULL_PAGE,
			  MENU_ACTION_PROC,	XVPANEL::ViewMenuActionProc,
			  XV_HELP_DATA,		PARTPAGE_MENUITEM_HELP,
			  XV_NULL,
			  XV_NULL);

	if (viewerType == HELPVIEWER) {
		Menu_item	pageInfo;

		pageInfo	= (Menu_item)
			xv_find(viewMenu,	MENUITEM,
				MENU_STRING,	gettext("Page Info ..."),
				XV_AUTO_CREATE,	FALSE,
				XV_NULL);

		if (pageInfo) {
			(void) xv_set(pageInfo,
				      MENU_INACTIVE,	TRUE,
				      XV_NULL);
		}
	}

	viewButton	= (Panel_item)
		xv_create(panel,		PANEL_BUTTON,
			  PANEL_CLIENT_DATA,	(caddr_t) this,
			  PANEL_ITEM_MENU,	viewMenu,
			  PANEL_LABEL_BOLD,	TRUE,
			  PANEL_LABEL_STRING,	gettext("View   "),
			  XV_HELP_DATA,		VIEW_BUTTON_HELP,
			  XV_NULL);

	smaller = gettext("Smaller                 ");
	standard_size = gettext("Standard Size           ");
	larger = gettext("Larger                  ");
	custom_magnification = gettext("Custom Magnification ...");

	magMenu		= (Menu)
		xv_create(XV_NULL,		MENU,
			  MENU_CLIENT_DATA,	(caddr_t) this,
			  MENU_DEFAULT,		3,
			  MENU_ITEM,
			  MENU_STRING,		(char *) smaller,
			  MENU_VALUE,		1,
			  MENU_ACTION_PROC,	XVPANEL::MagMenuActionProc,
			  XV_HELP_DATA,		SMALLER_MENUITEM_HELP,
			  XV_NULL,
			  MENU_ITEM,
			  MENU_STRING,		(char *) standard_size,
			  MENU_VALUE,		2,
			  MENU_ACTION_PROC,	XVPANEL::MagMenuActionProc,
			  XV_HELP_DATA,		STD_SIZE_MENUITEM_HELP,
			  XV_NULL,
			  MENU_ITEM,
			  MENU_STRING,		(char *) larger,
			  MENU_VALUE,		3,
			  MENU_ACTION_PROC,	XVPANEL::MagMenuActionProc,
			  XV_HELP_DATA,		LARGER_MENUITEM_HELP,
			  XV_NULL,
			  MENU_ITEM,
			  MENU_STRING,		(char *) custom_magnification,
			  MENU_VALUE,		4,
			  MENU_ACTION_PROC,	XVPANEL::MagMenuActionProc,
			  XV_HELP_DATA,		CUSTOM_MAG_MENUITEM_HELP,
			  XV_NULL,
			  XV_NULL);

	magButton	= (Panel_item)
		xv_create(panel,		PANEL_BUTTON,
			  PANEL_CLIENT_DATA,	(caddr_t) this,
			  PANEL_ITEM_MENU,	magMenu,
			  PANEL_LABEL_BOLD,	TRUE,
			  PANEL_LABEL_STRING,	gettext("Magnify"),
			  XV_HELP_DATA,		MAG_BUTTON_HELP,
			  XV_NULL);

	pgBwdButton = (Panel_item)
		xv_create(panel,		PANEL_BUTTON,
			  PANEL_CLIENT_DATA,	(caddr_t) this,
			  PANEL_LABEL_STRING,	gettext("Previous Page"),
			  PANEL_NOTIFY_PROC,	XVPANEL::PgButtonNotifyProc,
			  XV_HELP_DATA,		PGBWD_BUTTON_HELP,
			  XV_NULL);

	goBkButton = (Panel_item)
		xv_create(panel,		PANEL_BUTTON,
			  PANEL_CLIENT_DATA,	(caddr_t) this,
			  PANEL_INACTIVE,	TRUE,
			  PANEL_LABEL_BOLD,	TRUE,
			  PANEL_LABEL_STRING,	gettext("Go Back"),
			  PANEL_NOTIFY_PROC,	XVPANEL::GoBkButtonNotifyProc,
			  XV_HELP_DATA,		GOBACK_BUTTON_HELP,
			  XV_NULL);

	pgFwdButton = (Panel_item)
		xv_create(panel,		PANEL_BUTTON,
			  PANEL_CLIENT_DATA,	(caddr_t) this,
			  PANEL_LABEL_STRING,	gettext("Next Page"),
			  PANEL_NOTIFY_PROC,	XVPANEL::PgButtonNotifyProc,
			  XV_HELP_DATA,		PGFWD_BUTTON_HELP,
			  XV_NULL);

	return;
}

void
XVPANEL::CustomMag()
{
	if ( ! magWin->IsInited()  &&  magWin->Init(this) != STATUS_OK) {
		console.Message(gettext("out of memory"));
		return;
	}

	magWin->ShowWin();
}

void
XVPANEL::EnableFollowLinkItem(BOOL bool)
{
	DbgFunc("XVPANEL::EnableFollowLinkItem: entered" << endl);

	// Find and save the "Follow Link" menu item
	if (!followLinkItem) {
		DbgMed("XVPANEL::EnableFollowLinkItem: " <<
		       "followLinkItem == NULL ... trying to find it" <<
		       endl);

		followLinkItem	= (Menu_item)
			xv_find(viewMenu,		MENUITEM,
				MENU_STRING,		gettext("Follow Link"),
				XV_AUTO_CREATE,		FALSE,
				XV_NULL);
	}

	if (followLinkItem) {
		(void) xv_set(followLinkItem,
			      MENU_INACTIVE,	(int) !bool,
			      XV_NULL);
	}
}

int
XVPANEL::GoBkButtonNotifyProc(Panel_item button, Event *)
{
	//Local variables
	XVPANEL	       *panel;

	panel = (XVPANEL *) xv_get(button, PANEL_CLIENT_DATA);
	(void) panel->psViewer->GoBack();
	return(XV_OK);
}

void
XVPANEL::MagMenuActionProc(Menu menu, Menu_item menuItem)
{
	//Local variables
	int		menuValue	= 0;
	XVPANEL	       *panel		= NULL;
	
	DbgFunc("XVPANEL::MagMenuActionProc: entered\n");

	panel = (XVPANEL *) xv_get(menu, MENU_CLIENT_DATA);

	menuValue = (int) xv_get(menuItem, MENU_VALUE);

	switch (menuValue) {
		case 1:		// Make it smaller
		panel->psViewer->Smaller();
		break;

		case 2:		// Standard Size
		panel->psViewer->StdSize();
		break;

		case 3:		// Make it larger
		panel->psViewer->Larger();
		break;

		case 4:		// Allow user to custom magnify
		panel->CustomMag();
		break;

		default:
		DbgHigh("XVPANEL::MagMenuActionProc: \"" << menuValue
			<< "\" unknown menu value" << endl);
		assert(0);
		break;
	}
	return;
}

void
XVPANEL::PgButtonNotifyProc(Panel_item button, Event *)
{
	//Local variables
	XVPANEL	       *panel;

	panel = (XVPANEL *) xv_get(button, PANEL_CLIENT_DATA);

	if (button == panel->pgBwdButton) {	// Prev Page
		(void) panel->psViewer->GotoPrevPage();
	}
	else if (button == panel->pgFwdButton) {	// Next Page
		(void) panel->psViewer->GotoNextPage();
	}

	return;
}

void
XVPANEL::LayOutPanel()
{
	const int	panelHght = (int) xv_get(panel, XV_HEIGHT, XV_NULL);
	const int	panelWdth = (int) xv_get(panel, XV_WIDTH, XV_NULL);
	register int	xloc;
	register int	yloc;

	DbgFunc("XVPANEL::LayOutPanel: entered" << endl);

	// Locate the "Right" set of buttons
	// Calculate & set the location of the "Page Forward" button
	xloc	= panelWdth -
		((int)xv_get(pgFwdButton, XV_WIDTH) + PANEL_ITEM_X_START);
	yloc	= nint((panelHght - (int)xv_get(pgFwdButton, XV_HEIGHT))/2.0);
	(void) xv_set(pgFwdButton, XV_X, xloc, XV_Y, yloc, XV_NULL);


	// Calculate & set the location of the "Go Back" button
	xloc	-= ((int)xv_get(goBkButton, XV_WIDTH) + INTER_ITEM_SPACE);
	yloc	= nint((panelHght - (int)xv_get(goBkButton, XV_HEIGHT))/2.0);
	(void) xv_set(goBkButton, XV_X, xloc, XV_Y, yloc, XV_NULL);


	// Calculate & set the location of the "Page Backward" button
	xloc	-= ((int) xv_get(pgBwdButton, XV_WIDTH) + INTER_ITEM_SPACE);
	yloc	= nint((panelHght - (int)xv_get(pgBwdButton, XV_HEIGHT))/2.0);
	(void) xv_set(pgBwdButton, XV_X, xloc, XV_Y, yloc, XV_NULL);


	// Locate the "Left" set of buttons
	// Calculate & set the location of the "View" button
	xloc	= PANEL_ITEM_X_START;
	yloc	= nint((panelHght - (int)xv_get(viewButton, XV_HEIGHT))/2.0);
	(void) xv_set(viewButton, XV_X, xloc, XV_Y, yloc, XV_NULL);


	// Calculate & set the location of the "Magnification" button
	xloc	+= ((int) xv_get(viewButton, XV_WIDTH) + INTER_ITEM_SPACE);
	yloc	= nint((panelHght - (int)xv_get(magButton, XV_HEIGHT))/2.0);
	(void) xv_set(magButton, XV_X, xloc, XV_Y, yloc, XV_NULL);

	// XXX - Somtimes the buttons don't repaint themselves
	(void) xv_set(magButton, XV_SHOW, TRUE, XV_NULL);
	(void) xv_set(viewButton, XV_SHOW, TRUE, XV_NULL);
	(void) xv_set(pgBwdButton, XV_SHOW, TRUE, XV_NULL);
	(void) xv_set(goBkButton, XV_SHOW, TRUE, XV_NULL);
	(void) xv_set(pgFwdButton, XV_SHOW, TRUE, XV_NULL);
}

int
XVPANEL::MinWidth()
{
	register int	wdth = 0;

	// If minWdth has already been calculated, return it
	if (minWdth > 0)
		return(minWdth);

	// Add up the widths of all the widgets
	wdth	+= (int) xv_get(viewButton, XV_WIDTH);
	wdth	+= (int) xv_get(magButton, XV_WIDTH);
	wdth	+= (int) xv_get(pgBwdButton, XV_WIDTH);
	wdth	+= (int) xv_get(goBkButton, XV_WIDTH);
	wdth	+= (int) xv_get(pgFwdButton, XV_WIDTH);

	// Add the widths of all the spaces
	wdth	+= (2 * PANEL_ITEM_X_START);
	wdth	+= (4 * INTER_ITEM_SPACE);

	return(minWdth = wdth);
}

void
XVPANEL::SetWidth(int wdth)
{
	DbgFunc("XVPANEL::SetWidth: wdth:\t" << wdth << endl);

	if (wdth > 0) {
		(void) xv_set(panel, XV_WIDTH, wdth, XV_NULL);
		LayOutPanel();
	}

	return;
}

void
XVPANEL::ViewMenuActionProc(Menu menu, Menu_item menuItem)
{
	//Local variables
	XVPANEL		       *panel;
	ViewMenuValue		menuValue;
	
	DbgFunc("XVPANEL::ViewMenuActionProc: entered\n");

	panel = (XVPANEL *) xv_get(menu, MENU_CLIENT_DATA);

	menuValue = (ViewMenuValue) xv_get(menuItem, MENU_VALUE);

	switch (menuValue) {

	case FOLLOW_LINK:		// Follow selected link
		panel->psViewer->ExecuteSelection();
		panel->EnableFollowLinkItem(BOOL_FALSE);
		break;

	case HIDE_SHOW_LINKS:		// (Show || Hide) Links toggle
		if (streq((char *) xv_get(menuItem, MENU_STRING),
			  gettext("Show Links"))) {
			(void) xv_set(menuItem,
				      MENU_STRING,  gettext("Hide Links"),
				      XV_HELP_DATA, HIDELINKS_MENUITEM_HELP,
				      XV_NULL);
			panel->psViewer->ShowLinks();
		}
		else {
			(void) xv_set(menuItem,
				      MENU_STRING,  gettext("Show Links"),
				      XV_HELP_DATA, SHOWLINKS_MENUITEM_HELP,
				      XV_NULL);
			panel->psViewer->HideLinks();
		}
		break;

	case PAGE_INFO:		// PageInfo
		panel->psViewer->ShowPageInfo();
		break;

	case PARTIAL_FULL_PAGE:		// Full || Partial Page
		if (streq((char *) xv_get(menuItem, MENU_STRING),
			  gettext("Partial Page"))) {
			(void) xv_set(menuItem,
				      MENU_STRING,  gettext("Full Page"),
				      XV_HELP_DATA, FULLPAGE_MENUITEM_HELP,
				      XV_NULL);
			panel->psViewer->SetViewMode(PART_PAGE);
		}
		else {
			(void) xv_set(menuItem,
				      MENU_STRING,  gettext("Partial Page"),
				      XV_HELP_DATA, PARTPAGE_MENUITEM_HELP,
				      XV_NULL);
			panel->psViewer->SetViewMode(FULL_PAGE);
		}
		break;

	default:
		assert(0);
		DbgHigh("XVPANEL::ViewMenuActionProc: \"" << menuValue
			<< "\" unknown menu value" << endl);
		break;
	}
	return;
}

XVPANEL::~XVPANEL()
{
	DbgFunc("XVPANEL::~XVPANEL entered" << endl);

	xv_destroy_safe(panel);
}
