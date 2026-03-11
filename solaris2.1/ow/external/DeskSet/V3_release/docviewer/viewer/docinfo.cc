#ident "@(#)docinfo.cc	1.19 92/03/10 Copyright 1990 Sun Microsystems, Inc."

#include <doc/abclient.h>
#include <doc/bookfinder.h>
#include <doc/book.h>
#include <doc/composite.h>
#include "docinfo.h"
#include "viewmgr.h"
#ifdef SVR4
#include <locale.h>
#endif


#define max(a,b)	((a) > (b)  ?  (a)  :  (b))


DOCINFO::DOCINFO(Xv_opaque handle)
{
	DbgFunc("DOCINFO::DOCINFO\n");
	parent = handle;
	assert(parent != NULL);

	frame = NULL;
	panel = NULL;
	inited = BOOL_FALSE;
}

DOCINFO::~DOCINFO()
{
	DbgFunc("DOCINFO::~DOCINFO\n");
}

STATUS
DOCINFO::Init()
{
	Panel	cmdpanel;	// panel for this command frame


	if (inited)
		return(STATUS_OK);

	DbgFunc("DOCINFO::Init\n");

	frame = xv_create(parent, FRAME_CMD,
			XV_LABEL,		gettext("Page Info"),
			FRAME_SHOW_RESIZE_CORNER,	FALSE,
			NULL);

	if (frame == NULL)
		return(STATUS_FAILED);


	/*
	 * Get the command panel and make it go away.
	 * I think there's an XView bug the prevents us from
	 * xv_destroying the panel, so we'll do the next best thing ...
	 */
	if ((cmdpanel = xv_get(frame, FRAME_CMD_PANEL))  !=  NULL)
		xv_set(cmdpanel,
				XV_WIDTH,	1,
				XV_HEIGHT,	1,
				XV_SHOW,	FALSE,
				NULL);


	inited = BOOL_TRUE;

	return(STATUS_OK);
}

STATUS
DOCINFO::Show(STRING &docid, int page)
{
	STRING		titles[10];
	DOCUMENT	*doc, *next;
	STRING		title;
	STRING		book_title;
	STRING		bookid;
	BOOKINFO	*info;
	STRING		indent;
	char		titlebuf[20];
	Panel_item	info_label;
	int		ndocs;
	int		y, yincr;
	Panel		oldpanel;
	extern ABCLIENT	*answerbook;
	COMPOSITE_STRING	composite_string;


	assert(answerbook != NULL);
	assert(docid   != NULL_STRING);
	DbgFunc("DOCINFO::Show: " << docid << endl);


	if ( ! inited  &&  Init() != STATUS_OK)
		return(STATUS_FAILED);


	/*
	 * Add document and its parents to list.
	 */
	if ((doc = answerbook->GetDocById(docid))  ==  NULL  ||
	     doc->Title()                       ==  NULL_STRING)
		return(STATUS_FAILED);

	for (ndocs = 1; ndocs < 10  && doc != NULL; doc = next) {

		if (doc->Title() != NULL_STRING) {

			titles[ndocs] = doc->Title();
			if (doc->DocLabel() != NULL_STRING)
				titles[ndocs] += " (" + doc->DocLabel() + ")";

			if (ndocs == 1)
				titles[0] = doc->Title();

			++ndocs;
		}

		next = answerbook->GetParent(doc);
		delete(doc);
	}

	assert(ndocs > 0);


	/*
	 * Put together the first title: "Page 3 of Using Foobars".
	 */
	sprintf(titlebuf , "%d" , page);
	composite_string.compose( gettext("Page %s of %s"),
				  NULL_PTR_CHECK(titlebuf),
				  NULL_PTR_CHECK((char *) titles[0]),
				  (char *) NULL);
	title = composite_string.get_string();
	titles[0] = title;


	/*
	 * Create a new panel.
	 * Stash away the old one for later disposal.
	 */
	oldpanel = panel;
	panel = xv_create(frame, PANEL,
			  XV_X,		0,
			  XV_Y,		0,
			  PANEL_LAYOUT,	PANEL_VERTICAL,
			  XV_HELP_DATA,	PAGEINFO_PANEL_HELP,
			  NULL);

	if (panel == NULL)
		return(STATUS_FAILED);


	/*
	 * Create Page Info label.
	 */
	info_label = xv_create(panel, PANEL_MESSAGE,
			XV_X,			xv_col(panel, 0),
			XV_Y,			xv_row(panel, 0),
			PANEL_LABEL_STRING,  gettext("The current page is:"),
			PANEL_LABEL_BOLD,	TRUE,
			NULL);


	/*
	 * Create indented list of document and its ancestors.
	 */
	indent = "   ";
	yincr  = (int) xv_get(info_label, XV_HEIGHT);
	yincr += yincr/4;
	y      = (int) xv_get(info_label, XV_Y)  +  2 * yincr;

	for (int i = 0; i < ndocs; i++) {

		title = indent + titles[ndocs-i-1];

		xv_create(panel, PANEL_MESSAGE,
			XV_X,			xv_col(panel, 0),
			XV_Y,			y + i*yincr,
			PANEL_LABEL_STRING,	(char *) title,
			NULL);

		indent += "   ";
	}


	/*
	 * Create 'Collection:' label.
	 * Use book title from bookinfo file.
	 */
//	book_title = gettext("Collection:") + " ";
	book_title = gettext("Collection:");
	bookid = GetBookIdFromDocId(docid);
	if ((info = answerbook->GetBookConfigInfo(bookid))  !=  NULL)
		book_title += info->Title();

	xv_create(panel, PANEL_MESSAGE,
			PANEL_LABEL_STRING,	(char *) book_title,
			NULL);


	/*
	 * Get rid of old panel.
	 */
	if (oldpanel != NULL) {
		xv_set(oldpanel, XV_SHOW, FALSE, NULL);
		xv_destroy_safe(oldpanel);
	}


	/*
	 * Show Page Info window.
	 */
	window_fit(panel);
	window_fit(frame);
	xv_set(frame, XV_SHOW, TRUE, NULL);


	return(STATUS_OK);
}
