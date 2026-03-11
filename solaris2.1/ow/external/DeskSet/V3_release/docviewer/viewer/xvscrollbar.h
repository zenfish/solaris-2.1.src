#ifndef	_XVSCROLLBAR_H_
#define	_XVSCROLLBAR_H_

#ident "@(#)xvscrollbar.h	1.9 29 May 1991 Copyright 1990 Sun Microsystems, Inc."

#include <xview/xview.h>
#include <xview/openwin.h>
#include <xview/scrollbar.h>

// Forward declarations
class	VIEWER;

// Scrollbar class
class	XVSCROLLBAR {
private:
	Xv_opaque	can;
	Scrollbar	scrollBar;		// Scroll bar
	VIEWER	       *viewer;

	static void	ComputeScrollProc(Scrollbar	sb,
					  int		pos,
					  int		length,
					  Scroll_motion	motion,
					  u_long       *offset,
					  u_long       *object_length);
public:
	XVSCROLLBAR(Xv_opaque can, VIEWER *viewer);

	~XVSCROLLBAR()
	{
		if ((int) xv_get(scrollBar, SCROLLBAR_VIEW_START))
			Reset();
		(void) xv_destroy_safe(scrollBar);
	}

	int		GetViewStart()
	{
		assert(scrollBar != NULL);

		DbgLow("XVSCROLLBAR::GetViewStart: entered" << endl);
		DbgLow("XVSCROLLBAR::GetViewStart: viewStart\t= "
			<< (int) xv_get(scrollBar, SCROLLBAR_VIEW_START)
			<< "\npixelsPerUnit\t= "
			<< (int) xv_get(scrollBar, SCROLLBAR_PIXELS_PER_UNIT)
			<< endl);

		return((int) xv_get(scrollBar, SCROLLBAR_VIEW_START) *
		       (int) xv_get(scrollBar, SCROLLBAR_PIXELS_PER_UNIT));
	}

	Scrollbar	GetXViewHandle()	{ return(scrollBar); }
	STATUS		Init();
	BOOL		IsInited()
	{
		return((scrollBar) ? BOOL_TRUE : BOOL_FALSE);
	}
	void		Reset()
	{
		assert(scrollBar != NULL);
		(void) xv_set(scrollBar, SCROLLBAR_VIEW_START, 0, XV_NULL);
	}
	void		Resize(int wdth, int hght);

};
#endif	/* _XVSCROLLBAR_H_ */
