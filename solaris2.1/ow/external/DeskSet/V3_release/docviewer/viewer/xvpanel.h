#ifndef	_XVPANEL_H_
#define	_XVPANEL_H_

#ident "@(#)xvpanel.h	1.29 05 Jun 1991 Copyright 1989 Sun Microsystems, Inc."

#ifndef SVR4
#include <strings.h>
#endif
#include <xview/xview.h>
#include <xview/panel.h>
#include "xvsubwin.h"

// Forward declarations

class	MAGWIN;
class	PSVIEWER;

typedef enum {
	FOLLOW_LINK		= 1,
	HIDE_SHOW_LINKS 	= 2,
	PAGE_INFO 		= 3,
	PARTIAL_FULL_PAGE	= 4
} ViewMenuValue;

class XVPANEL {

	private:

	Menu_item	followLinkItem;
	Frame		frame;
	Panel_item	goBkButton;
	Panel_item	magButton;
	Menu		magMenu;
	MAGWIN	       *magWin;
	int		minWdth;
	Panel		panel;
	Panel_item	pgBwdButton;
	Panel_item	pgFwdButton;
	PSVIEWER       *psViewer;
	Panel_item	viewButton;
	Menu		viewMenu;
	ViewerType	viewerType;

	static int	GoBkButtonNotifyProc(Panel_item button, Event *);
	static void	MagMenuActionProc(Menu, Menu_item);
	static void	PgButtonNotifyProc(Panel_item button, Event *);
	static void	ViewMenuActionProc(Menu, Menu_item);

	void		CreateButtons();
	void		LayOutPanel();


	public:

	XVPANEL(Frame, ViewerType, PSVIEWER *);
	~XVPANEL();

	void		CustomMag();

	void		DisableGoBack(BOOL bool)
	{
		(void) xv_set(goBkButton, PANEL_INACTIVE, bool, XV_NULL);
	}
	void		DisablePgBwdButton(BOOL bool)
	{
		(void) xv_set(pgBwdButton, PANEL_INACTIVE, bool, XV_NULL);
	}
	void		DisablePgFwdButton(BOOL bool)
	{
		(void) xv_set(pgFwdButton, PANEL_INACTIVE, bool, XV_NULL);
	}

	void		EnableFollowLinkItem(BOOL bool);

	Frame		GetFrameXViewHandle()	{ return(frame); }
	int		MinWidth();
	Panel		GetXViewHandle()	{ return(panel); }
	void		SetWidth(int);

	// Friend classes
	friend		MAGWIN;
};
#endif	/* _XVPANEL_H_ */
