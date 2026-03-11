#ident "@(#)hitlist.cc	1.63 91/10/03 Copyright 1990 Sun Microsystems, Inc."


// This module implements the HITLIST user interface class.

#include "hitlist.h"
#include "searchdoc.h"
#include <doc/notify.h>

/*
 * The following structure defines the bits to be used for
 * the glyphs within the relevance ranked search result list.
 * Glyph_bits contains the 16x16x1 bit patterns and
 * image contains the actual server image handles.
 */

#define	NUMBER_OF_RANGES	(5)
static u_short glyph_bits[NUMBER_OF_RANGES][16] = {
{
#include <images/square_0.pr>
},
{
#include <images/square_25.pr>
},
{
#include <images/square_50.pr>
},
{
#include <images/square_75.pr>
},
{
#include <images/square_black.pr>
}
};

static Server_image	glyphs[NUMBER_OF_RANGES];
static Server_image	GetGlyphForWeight(int);


HITLIST::HITLIST()
{ 
	DbgFunc("HITLIST::HITLIST\n");
	is_inited = BOOL_FALSE;
}

HITLIST::~HITLIST()
{ 
	DbgFunc("HITLIST::~HITLIST\n");
}

STATUS
HITLIST::Init(Xv_opaque panel, int x, int y)
{
	DbgFunc("HITLIST::Init\n");

	if (IsInited())
		return(STATUS_OK);


	if (WINLIST::Init(panel, x, y) != STATUS_OK)
		return(STATUS_FAILED);


	/*
	 * Create server images for each of the relevance ranges.
	 */
	for (int i = 0; i < NUMBER_OF_RANGES; i++) {

		glyphs[i] = xv_create(NULL, SERVER_IMAGE,
				XV_WIDTH,		16,
				XV_HEIGHT,		16,
				SERVER_IMAGE_BITS,	glyph_bits[i],
				NULL);

		if (glyphs[i] == NULL)
			return(STATUS_FAILED);
	}

	xv_set(win_list, XV_HELP_DATA, SEARCH_HITLIST_HELP, NULL);

	is_inited = BOOL_TRUE;
	return(STATUS_OK);
}

/*
 * Display the HITLIST from the Query.
 */
STATUS
HITLIST::Display(QUERY *query)
{
	SEARCHDOC	*results;
	Server_image	glyph;


	assert(IsInited());
	DbgFunc("HITLIST::Display\n");

	// First, clear the current hitlist
	WINLIST::XvShow(BOOL_FALSE);
	WINLIST::ClearList();


	// If there are no documents in the current list, return immediately.
	if (query->HitCount() == 0 ) {
		WINLIST::XvShow(BOOL_TRUE);
		return STATUS_OK;
	}


	results = query->results;

	for (int i = 0; i < query->HitCount(); i++, results++) {

		/*
		 * If there is a valid presentation string and a valid
		 * docviewer link, add the string to the scrolling list.
		 */
		if (IsBlank(results->Title()) || IsBlank(results->ObjectId()))
			continue;

		/*
		 * Convert numeric rank to ranking glyph.
		 * Then insert doc title and glyph into hitlist.
		 */
		glyph = GetGlyphForWeight(results->GetWeight());

		AppendEntry((caddr_t)results, results->Title(), glyph);
	}

	WINLIST::XvShow(BOOL_TRUE);

	return(STATUS_OK);
}

/*
 * Get document id of specified entry.
 */
STRING &
HITLIST::GetEntryId(int entry)
{
	SEARCHDOC	*doc;

	DbgFunc("HITLIST::GetEntryId\n");
	assert(IsInited());

	if (NumEntries() == 0)
		return(NULL_STRING);

	doc = (SEARCHDOC *) GetEntryCookie(entry);
	assert(doc != NULL);

	DbgPrint("HITLIST::GetEntryId: " << doc->ObjectId() << endl);

	return(doc->ObjectId());
}

Server_image
GetGlyphForWeight(int weight)
{
	int	index;

	DbgFunc("GetGlyphForWeight\n");

	// Calculate the relevance range.
	//		 0-19 %	= "images/blank.pr"
	//		20-39 % = "images/square_25.pr"
	//		40-59 % = "images/square_50.pr"
	//		60-79 % = "images/square_75.pr"
	//		80-100% = "images/square_black.pr"

	index = (weight-1)*NUMBER_OF_RANGES/1000;
	if (index >= NUMBER_OF_RANGES)
		index = NUMBER_OF_RANGES -1 ;

	return(glyphs[index]);
}
