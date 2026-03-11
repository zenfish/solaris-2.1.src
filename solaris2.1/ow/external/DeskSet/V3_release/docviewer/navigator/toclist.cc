#ident "@(#)toclist.cc	1.15 91/10/03 Copyright 1990 Sun Microsystems, Inc."

#include <doc/document.h>
#include <doc/notify.h>
#include "toclist.h"

static short blank_bits[16] = {
#include <images/blank.pr>
};

static Server_image	blank_glyph;


TOCLIST::TOCLIST()
{
	DbgFunc("TOCLIST::TOCLIST\n");

	is_inited  = BOOL_FALSE;
}

TOCLIST::~TOCLIST()
{
	DbgFunc("TOCLIST::~TOCLIST\n");
}

STATUS
TOCLIST::Init(Xv_opaque panel, int x, int y)
{
	DbgFunc("TOCLIST::Init\n");

	if (IsInited())
		return(STATUS_OK);


	if (WINLIST::Init(panel, x, y) != STATUS_OK)
		return(STATUS_FAILED);

	XvHelpData(TOC_CONTENTS_HELP);


	blank_glyph = xv_create(NULL, SERVER_IMAGE,
			XV_WIDTH,		16,
			XV_HEIGHT,		16,
			SERVER_IMAGE_BITS,	blank_bits,
			NULL);

	if (blank_bits == NULL)
		return(STATUS_FAILED);


	is_inited = BOOL_TRUE;
	return(STATUS_OK);
}

/*
 * Display the TOCLIST from the Query.
 */
STATUS
TOCLIST::Display(DOCUMENT *doc, int indent)
{
	DOCUMENT	*child;
	STRING		istring;
	STRING		title;


	assert(IsInited());
	assert(doc != NULL  &&  doc->IsExpanded());
	DbgFunc("TOCLIST::Display: " << *doc << endl);


	/*
	 * Turn off list to prevent screen flicker.
	 */
	XvShow(BOOL_FALSE);


	/*
	 * Clear the current toc list.
	 */
	Clear();


	/*
	 * Determine correct level of indentation.
	 */
	for (int i = 0; i < indent; i++)
		istring += "  ";


	/*
	 * Add each of parent's children to list.
	 */
	for (child  = doc->FirstChild();
	     child != NULL;
	     child  = child->NextSibling()) {

		/*
		 * If "nodisplay" attribute is "true",
		 * don't display this entry in the toc.
		 * This feature is used to implement certain
		 * special effects in the Docudisc.
		 */
		if (child->NoDisplay() == "true")
			continue;

		/*
		 * Format toc entry.
		 */
		title = istring + child->Title();

		/*
		 * Then add it to the list.
		 */
		BOOL bold = (child->IsLeaf() ? BOOL_FALSE : BOOL_TRUE);
		AppendEntry((caddr_t)child, title, bold, blank_glyph);
	}


	XvShow(BOOL_TRUE);

	return(STATUS_OK);
}

void
TOCLIST::Clear()
{
	WINLIST::ClearList();
}

STRING &
TOCLIST::GetEntryId(int entry)
{
	DOCUMENT	*doc;

	if (NumEntries() == 0)
		return(NULL_STRING);

	doc = (DOCUMENT *) GetEntryCookie(entry);
	assert(doc != NULL);

	DbgFunc("TOCLIST::GetEntryId: " << doc->Id() << endl);

	return(doc->Id());
}
