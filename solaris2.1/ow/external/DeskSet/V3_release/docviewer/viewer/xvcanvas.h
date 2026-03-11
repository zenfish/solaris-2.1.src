#ifndef	_XVCANVAS_H_
#define	_XVCANVAS_H_
#ident "@(#)xvcanvas.h	1.59 29 May 1991 Copyright 1989-1991 Sun Microsystems, Inc."

#define	CANVASMENU

#include <stdio.h>
#include <xview/xview.h>
#include <xview/xv_xrect.h>
#include <xview/rect.h>
#include <xvps/pscanvas.h>
#include "xvscrollbar.h"

typedef enum {
	FillBox = 0,
	OutLineBox
} HiliteType;

// Forward declarations.
class	VIEWER;
class	XVSCROLLBAR;

// DocViewer XView Canvas class.
class	XVCANVAS {
	
	private:
#ifdef	CANVASMENU
	Menu		canvasMenu;
#endif	/* CANVASMENU */
	Xv_xrectlist   *clipRects;
	int		ignoreRepaint;
	NeWStoken	newsCanId;
	PScanvas	pscan;			// Drawing canvas
	XVSCROLLBAR    *sbar;			// Scrollbar
	Xv_window	viewWin;		// Canvas view window
	VIEWER	       *viewer;

	// Private Functions
#ifdef	CANVASMENU
	void		CreateCanvasMenu(Frame frame);
#endif	/* CANVASMENU */

	static void		EventProc(Xv_Window, Event *, Notify_arg);

	static void	MenuActionProc(Menu menu, Menu_item menuItem);
	void		PrepCanvas();
	static void	RepaintProc(PScanvas,
				    Xv_Window,
				    Display	       *,
				    Window,
				    Xv_xrectlist       *);
	void		SetPScanSize(int wdth, int hght);

	void		SetViewWinSize(int wdth, int hght);

	public:
	
	XVCANVAS(Frame, int, int, int, VIEWER *);
	~XVCANVAS();

	// Draw a PostScript BBox on the canvas
	void		DrawBox(BBox *, HiliteType);

	// Return handle to Viewer
	VIEWER	       *GetViewer()	{ return(viewer); }

	// Return handle to XView canvas object
	PScanvas	GetXvHandle()	{ return(pscan); }

	// Return handle to XView view window object
	Xv_window	GetXvViewWin()		{ return(viewWin); }

	// Set canvas dimensions in pixels
//	void		SetSize(int viewWdth, int viewHght, int canHght);
	void		SetSize(int canWdth, int canHght);

	// Is the canvas mapped (i.e. visible)?
	BOOL		IsMapped()
	{
		return((BOOL) xv_get(pscan, WIN_MAP));
	}

	void		ResetPSState();
	STATUS		SendData(char *ptr, int nbytes);
	STATUS		SendPage(char *ptr, int nbytes);

	void		SetViewMode(ViewMode);
};

#endif	/* _XVCANVAS_H_ */
