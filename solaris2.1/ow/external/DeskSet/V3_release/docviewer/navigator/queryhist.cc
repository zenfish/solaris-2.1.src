#ident "@(#)queryhist.cc	1.23 91/09/10 Copyright 1990 Sun Microsystems, Inc."

#include "queryhist.h"
#include "inputwin.h"
#include <locale.h>

QUERYHIST::QUERYHIST()
{ 
	DbgFunc("QUERYHIST::QUERYHIST\n");

	frame     = NULL;
	nqueries  = 0;
	is_inited = BOOL_FALSE;
}

QUERYHIST:: ~QUERYHIST()                     
{
	DbgFunc("QUERYHIST::~QUERYHIST\n");
}

STATUS
QUERYHIST::Init(Xv_opaque parent)
{
	Panel	panel;


	if (IsInited())
		return(STATUS_OK);

	DbgFunc("QUERYHIST::Init\n");


	frame = xv_create(parent, FRAME_CMD,
			FRAME_LABEL,   gettext("Previous Searches"),
			FRAME_SHOW_RESIZE_CORNER,	TRUE,
			NULL);

	if (frame == NULL)
		return(STATUS_FAILED);


	/*
	 * We don't need panel.  Get rid of it.
	 */
	if ((panel = xv_get(frame, FRAME_CMD_PANEL))  !=  NULL) {
		xv_set(panel, XV_SHOW, FALSE, NULL);
		//XXX xv_destroy(panel);  Should we do this???
	}

	if ((histwin = new INPUTWIN())  ==  NULL  ||
	     histwin->Init(frame, 0, 0, 8)  !=  STATUS_OK)
		return(STATUS_FAILED);

	histwin->XvSet(WIN_ROWS, 8);
	histwin->XvSet(WIN_COLUMNS, 50);
	histwin->XvSet(XV_SHOW, TRUE);
	histwin->XvHelpData(SEARCH_HISTORY_HELP);

	window_fit(frame);

	histwin->XvSet(WIN_DESIRED_WIDTH, WIN_EXTEND_TO_EDGE);
	histwin->XvSet(WIN_DESIRED_HEIGHT, WIN_EXTEND_TO_EDGE);


	/*
	 * Mission accomplished.
	 */
	is_inited = BOOL_TRUE;

	return(STATUS_OK);
}

/*
 * Display query history popup.
 */
void
QUERYHIST::Show()
{
	assert(IsInited());
	DbgFunc("QUERYHIST::Show\n");
	EVENTLOG("search history");

	xv_set(frame, XV_SHOW, TRUE, NULL);
}

/*
 * Add the query text to the query history list.
 */
void
QUERYHIST::AddQuery(STRING &query)
{
	STRING	format;		// query string formatted for display purposes
	char	*s = query;
	char	buf[8];
	int	len;


	if (query == NULL_STRING  ||  (len = query.Length()) == 0)
		return;


	DbgFunc("QUERYHIST::AddQuery: " << query << endl);


	sprintf(buf, "%d", ++nqueries);
	format  = "[";
	format += buf;
	format += "]\n" + query;

	if (s[len-1] != '\n')
		format += "\n\n";
	else
		format += "\n";

	histwin->AppendText(format);
}
