#ident "@(#)xvscrollbar.cc	1.10 29 May 1991 Copyright 1990 Sun Microsystems, Inc."

#include "common.h"
#include <math.h>
#include "xvscrollbar.h"
#include "viewer.h"

#define	VIEWWIN_FUDGE_FACTOR	2
#define	UNITS_PER_PAGE		66

#define	Get(x)			(xv_get(scrollBar, (x)))

#ifndef	MAX
#define	MAX(a,b)		(((a) > (b)) ? (a) : (b))
#define	MIN(a,b)		(((a) < (b)) ? (a) : (b))
#endif	/* MAX */

XVSCROLLBAR::XVSCROLLBAR(Xv_opaque canArg, VIEWER *viewerArg)
{
	can		= canArg;
	scrollBar	= NULL;
	viewer		= viewerArg;
}

void
XVSCROLLBAR::ComputeScrollProc(Scrollbar	sb,
			       int		pos,
			       int		length,
			       Scroll_motion	motion,
			       u_long	       *offset,
			       u_long	       *object_length)
{
	const int viewStart	= (int) xv_get(sb, SCROLLBAR_VIEW_START);
	const int max		= UNITS_PER_PAGE -
		((int) xv_get(sb, SCROLLBAR_VIEW_LENGTH));

	DbgFunc("XVSCROLLBAR::ComputeScrollProc: entered" << endl);

	*object_length	= UNITS_PER_PAGE;

	switch (motion) {

	case SCROLLBAR_TO_END:
		*offset	= max;
		break;

	case SCROLLBAR_PAGE_FORWARD:
		*offset	= viewStart +
			(int) xv_get(sb, SCROLLBAR_VIEW_LENGTH) - 1;
		break;

	case SCROLLBAR_LINE_FORWARD:
		*offset = viewStart + 1;
		break;

	default:
		scrollbar_default_compute_scroll_proc(sb, pos, length,
						      motion, offset,
						      object_length);
		break;
	}


	if (*offset > max)
		*offset = max;

	DbgMed("offset\t= " << *offset << endl);

	return;
}

STATUS
XVSCROLLBAR::Init()
{
	int		docHght;
	float		ppu;
	STATUS		status		= STATUS_OK;

	assert(scrollBar == NULL);
	assert(can);
	assert(viewer);

	DbgFunc("XVSCROLLBAR::Init: entered");

	docHght	= nint(viewer->GetMagFactor()*DocHght(viewer->GetVuBox()));
	ppu	= (docHght/(float)UNITS_PER_PAGE);
	
	DbgMed("\ndocHght\t\t= "	<< docHght <<
	       "\nppu\t\t= "		<< ppu <<
	       endl);

	scrollBar = (Scrollbar)
		xv_create(can,				SCROLLBAR,
			  SCROLLBAR_COMPUTE_SCROLL_PROC,
			  XVSCROLLBAR::ComputeScrollProc,
			  SCROLLBAR_DIRECTION,		SCROLLBAR_VERTICAL,
			  SCROLLBAR_PIXELS_PER_UNIT,	nint(ppu),
			  SCROLLBAR_OBJECT_LENGTH,	UNITS_PER_PAGE,
			  SCROLLBAR_SPLITTABLE,		FALSE,
			  SCROLLBAR_VIEW_LENGTH,	UNITS_PER_PAGE,
			  SCROLLBAR_VIEW_START,		0,
			  XV_VISUAL_CLASS,		PseudoColor,
			  XV_NULL);

	if (!scrollBar)
		status = STATUS_FAILED;

	return(status);
}

void
XVSCROLLBAR::Resize(int /* wdth */, int hght)
{
	int		docHght;
	float		ppu;
	int		viewLen;
	int		viewStart	= (int) Get(SCROLLBAR_VIEW_START);

	DbgFunc("XVSCROLLBAR::Resize: entered");

	docHght	= nint(viewer->GetMagFactor()*DocHght(viewer->GetVuBox()));
	ppu	= (docHght/(float)UNITS_PER_PAGE);
	viewLen	= nint(hght/ppu);

	if (docHght == hght)
		viewStart = 0;

	DbgMed("\ndocHght\t\t= "	<< docHght <<
	       "\nppu\t\t= "		<< ppu <<
	       "\nviewStart\t= "	<< viewStart <<
	       "\nviewLen\t\t= "	<< viewLen <<
	       endl);

	(void) xv_set(scrollBar,
		      SCROLLBAR_OBJECT_LENGTH,		UNITS_PER_PAGE,
		      SCROLLBAR_PIXELS_PER_UNIT,	nint(ppu),
		      SCROLLBAR_VIEW_LENGTH,		viewLen,
		      SCROLLBAR_VIEW_START,		viewStart,
		      XV_NULL);

	(void) xv_set(scrollBar, WIN_HEIGHT, hght, XV_NULL);
	return;
}
