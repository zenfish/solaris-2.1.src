#ifndef	_XVSUBWIN_H_
#define	_XVSUBWIN_H_

#ident "@(#)xvsubwin.h	1.12 19 Feb 1991 Copyright 1989 Sun Microsystems, Inc."

#include <xview/xview.h>
#include <xview/panel.h>

#ifndef MAXPATHLEN
#define MAXPATHLEN	1024
#endif

#ifndef MAXNAMLEN
#define MAXNAMLEN	255
#endif

// Forward declarations

class	XVPANEL;

class	SUBWIN {
protected:
	Frame		frame;
	Panel		panel;

	SUBWIN(Frame parentFrame)
	{
		frame = (Frame)
			xv_create(parentFrame,		FRAME_PROPS,
				  FRAME_NO_CONFIRM,	TRUE,
				  XV_SHOW,		FALSE,
				  XV_NULL);

		panel = (Panel) xv_get(frame, FRAME_PROPS_PANEL);
	}

	~SUBWIN()
	{
		xv_destroy_safe(frame);
	}

public:
	void		Show()
	{
		(void) xv_set(frame,
			      XV_SHOW,			TRUE,
			      XV_NULL);

	}
};

class	MAGWIN : public SUBWIN {
private:
	// XView items
	Panel_item	applyButton;
	BOOL		isInited;
	float		localMagFactor;
	Panel_item	magItem;
	Panel_item	resetButton;

	// Others
	XVPANEL	       *parentPanel;

	// Private functions
	static int	ApplyNotifyProc(Panel_item, Event *);
	void		LayOutPanel();
	static int	ResetNotifyProc(Panel_item, Event *);

public:
	MAGWIN(Frame parentFrame) : SUBWIN(parentFrame)
	{
		isInited = BOOL_FALSE;
	}

	STATUS		Init(XVPANEL *parentPanelArg);
	BOOL		IsInited()	{ return(isInited); }
	void		ShowWin();
};
#endif	/* _XVSUBWIN_H_ */
