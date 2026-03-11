#ident "@(#)xvsubwin.cc	1.24 05 Jun 1991 Copyright 1990 Sun Microsystems, Inc."

#include "common.h"
#include "psviewer.h"
#include <doc/notify.h>
#include "xvpanel.h"
#include "xvsubwin.h"
#include "spothelp.h"
#include <xview/xview.h>

#ifndef SVR4
#include <strings.h>
#endif

#include <math.h>

#define	ToPercent(m)		(nint((m) * 100.0))
#define	ToFraction(m)	((m) / 100.0)
#define	GetItemValue(i)		xv_get((i), PANEL_VALUE)
#define	SetItemValue(i,v)	(void) xv_set((i), PANEL_VALUE, (v), XV_NULL)


// Functions called
#ifdef DEBUG
extern void		PrintRect(char *, Xv_opaque);
#endif /* DEBUG */

extern void		CenterFrame(Frame);

STATUS
MAGWIN::Init(XVPANEL *parentPanelArg)
{
	int		hght;
	int		wdth;

	DbgFunc("MAGWIN::MAGWIN: entered" << endl);

	// Initialize some internal variables
	parentPanel	= parentPanelArg;
	localMagFactor	= parentPanel->psViewer->GetMagFactor();

	(void)	xv_set(frame,
		       FRAME_LABEL,		gettext("Custom Magnification"),
		       FRAME_SHOW_FOOTER,		FALSE,
		       FRAME_SHOW_LABEL,		TRUE,
		       WIN_CLIENT_DATA,			(caddr_t) this,
		       FRAME_PROPS_PUSHPIN_IN,		FALSE,
		       XV_NULL);

	(void)	xv_set(panel,
		       PANEL_LAYOUT,			PANEL_VERTICAL,
		       XV_NULL);

	magItem	= (Panel_item)
		xv_create(panel,			PANEL_SLIDER,
			  PANEL_SLIDER_WIDTH,		150,
			  PANEL_LABEL_BOLD,		TRUE,
			  PANEL_LABEL_STRING,	
					gettext("Magnification Percentage:"),
			  PANEL_LAYOUT,			PANEL_HORIZONTAL,
			  PANEL_DIRECTION,		PANEL_HORIZONTAL,
			  PANEL_SLIDER_END_BOXES,	FALSE,
			  PANEL_SHOW_RANGE,		TRUE,
			  PANEL_SHOW_VALUE,		TRUE,
			  PANEL_READ_ONLY,		TRUE,
			  PANEL_MIN_VALUE,		25,
			  PANEL_MAX_VALUE,		200,
			  PANEL_TICKS,			10,
			  XV_HELP_DATA,			MAGNIFY_SLIDER_HELP,
			  XV_NULL);
			  
	(void)	xv_set(panel, PANEL_LAYOUT, PANEL_VERTICAL, XV_NULL);

	applyButton	= (Panel_item)
		xv_create(panel,			PANEL_BUTTON,
			  PANEL_CLIENT_DATA,		(caddr_t) this,
			  PANEL_LABEL_STRING,		gettext("Apply"),
			  PANEL_LAYOUT,			PANEL_HORIZONTAL,
			  PANEL_NOTIFY_PROC,		MAGWIN::ApplyNotifyProc,
			  XV_HELP_DATA,			APPLY_BUTTON_HELP,
			  XV_NULL);

	(void)	xv_set(panel, PANEL_LAYOUT, PANEL_HORIZONTAL, XV_NULL);

	resetButton =
		xv_create(panel,			PANEL_BUTTON,
			  PANEL_CLIENT_DATA,		(caddr_t) this,
			  PANEL_LABEL_STRING,		gettext("Reset"),
			  PANEL_LAYOUT,			PANEL_HORIZONTAL,
			  PANEL_NOTIFY_PROC,		MAGWIN::ResetNotifyProc,
			  XV_HELP_DATA,			RESET_BUTTON_HELP,
			  XV_NULL);

	if (!(magItem && applyButton && resetButton)) {
		DbgHigh("MAGWIN::Init: creation of XView objects failed\n");
		return(STATUS_FAILED);
	}

	wdth	= ((int) xv_get(magItem, XV_WIDTH) +
		   (2 * (int) xv_get(panel, PANEL_ITEM_X_GAP)) +
		   (2 * PANEL_ITEM_X_START));
		
	hght	= ((int) xv_get(magItem, XV_HEIGHT) +
		   (int) xv_get(applyButton, XV_HEIGHT) +
		   (2 * (int) xv_get(panel, PANEL_ITEM_Y_GAP)) +
		   (2 * PANEL_ITEM_Y_START));
			
	(void) xv_set(panel, XV_WIDTH, wdth, XV_HEIGHT, hght, XV_NULL);

	window_fit(frame);

	LayOutPanel();

	CenterFrame(frame);

	isInited = BOOL_TRUE;

	return(STATUS_OK);
}

int
MAGWIN::ApplyNotifyProc(Panel_item button, Event *)
{
	MAGWIN	       *ptr = (MAGWIN *) xv_get(button, PANEL_CLIENT_DATA);
	PSVIEWER       *psViewer = ptr->parentPanel->psViewer;

	DbgFunc("MAGWIN::ApplyChanges: entered" << endl);

	(void) xv_set(ptr->frame, XV_SHOW, FALSE, XV_NULL);

	notify->Busy(gettext("Applying changes ..."));

	ptr->localMagFactor =
		ToFraction((int) GetItemValue(ptr->magItem));

	if (ABS(ptr->localMagFactor - psViewer->GetMagFactor()) > .0005) {
			psViewer->Magnify(ptr->localMagFactor);
	}
	else {
		ptr->localMagFactor = psViewer->GetMagFactor();
		SetItemValue(ptr->magItem, ToPercent(ptr->localMagFactor));
	}

	notify->Done();
	return(XV_OK);
}

void
MAGWIN::LayOutPanel()
{
	const int	panelWdth = (int) xv_get(panel, XV_WIDTH, XV_NULL);
	int		xgap;
	register int	xloc;
	int		ygap;
	register int	yloc;

	DbgFunc("MAGWIN::LayOutPanel: entered" << endl);

	xgap	= (int) xv_get(panel, PANEL_ITEM_X_GAP);
	ygap	= (int) xv_get(panel, PANEL_ITEM_Y_GAP);

	// Locate the magItem slider object
	xloc	= panelWdth -
		((int)xv_get(magItem, XV_WIDTH) + PANEL_ITEM_X_START + xgap);

	yloc	= PANEL_ITEM_Y_START;

	(void) xv_set(magItem, XV_X, xloc, XV_Y, yloc, XV_NULL);

	// Locate the applyButton
	xloc	= nint((panelWdth/2.0) -
		       ((int)xv_get(applyButton, XV_WIDTH) + xgap));

	yloc	+= ((int) xv_get(magItem, XV_HEIGHT) + ygap);

	(void) xv_set(applyButton, XV_X, xloc, XV_Y, yloc, XV_NULL);



	// Locate the applyButton
	xloc	= nint((panelWdth/2.0) + xgap);
	(void) xv_set(resetButton, XV_X, xloc, XV_Y, yloc, XV_NULL);

}

int
MAGWIN::ResetNotifyProc(Panel_item button, Event *)
{
	MAGWIN	       *ptr = (MAGWIN *) xv_get(button, PANEL_CLIENT_DATA);

	DbgFunc("MAGWIN::ResetNotifyProc: entered" << endl);

	ptr->localMagFactor = ptr->parentPanel->psViewer->GetMagFactor();

	(void) xv_set(ptr->magItem,
		      PANEL_VALUE,	ToPercent(ptr->localMagFactor),
		      XV_NULL);

	return(XV_OK);
}

void
MAGWIN::ShowWin()
{
	const BBox     *bbox	= parentPanel->psViewer->GetVuBox();
	const float	minWdth	= ABS(bbox->ur_x - bbox->ll_x);
	const int	minPct	= ToPercent(parentPanel->MinWidth()/minWdth);

	DbgFunc("MAGWIN::ShowWin: entered" << endl);

	localMagFactor	= parentPanel->psViewer->GetMagFactor();

	(void) xv_set(magItem,
		      PANEL_VALUE,		ToPercent(localMagFactor),
		      PANEL_MIN_VALUE,		minPct,
		      XV_NULL);

	Show();
}
