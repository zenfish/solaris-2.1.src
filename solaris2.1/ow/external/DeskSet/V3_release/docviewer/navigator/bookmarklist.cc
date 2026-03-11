#ident "@(#)bookmarklist.cc	1.33 91/03/19 Copyright 1990 Sun Microsystems, Inc."


#include "bookmarklist.h"
#include "bookmark.h"
#include <locale.h>
#include <doc/notify.h>


STRING	BOOKMARK_DELIM = "<<>>";
STRING	BOOKMARK_HEADER = "<<bookmarks v1.0>>";


BOOKMARKLIST::BOOKMARKLIST()
{ 
	DbgFunc("BOOKMARKLIST::BOOKMARKLIST\n");

	is_inited = BOOL_FALSE;
}

BOOKMARKLIST::~BOOKMARKLIST()
{
	DbgFunc("BOOKMARKLIST::~BOOKMARKLIST\n");

	Clear();
}

STATUS
BOOKMARKLIST::Init(Xv_opaque panel, int x, int y)
{
	DbgFunc("BOOKMARKLIST::Init\n");

	if (IsInited())
		return(STATUS_OK);


	if (WINLIST::Init(panel, x, y) != STATUS_OK)
		return(STATUS_FAILED);

	is_inited = BOOL_TRUE;
	return(STATUS_OK);
}

STATUS
BOOKMARKLIST::Load(STRING &loadfile)
{
	BOOKMARK	*bookmark;
	fstream		bmfs;
	char		buf[50];

	assert(IsInited());
	DbgFunc("BOOKMARKLIST::Load\n");

	/*
	 * See if bookmark file is already loaded.
	 */
	if (loadfile == bookmark_file)
		return(STATUS_OK);


	/*
	 * Remember bookmark file for future reference
	 * (used by 'Save()').
	 */
	bookmark_file = loadfile;


	/*
	 * If a bookmark list is already loaded,
	 * get rid of it.
	 */
	Clear();


	/*
	 * Open bookmark file.
	 */
	bmfs.open(loadfile, ios::in|ios::out);
	if (bmfs.fail()) {
		notify->Warning(gettext("Can't open bookmark file: %s"),
				(char *)loadfile);
		return(STATUS_FAILED);
	}


	/*
	 * Make sure this is a valid bookmark file.
	 * Verify that the first line is the standard bookmark header.
	 */
	if (bmfs.peek() == EOF)
		return(STATUS_OK);	// empty or non-existent file - ok
	bmfs.getline(buf, 40);
	if (buf != BOOKMARK_HEADER) {
		notify->Warning(gettext("Not a valid bookmark file: %s"),
				(char *)loadfile);
		return(STATUS_FAILED);
	}


	/*
	 * Read bookmarks from file.
	 */
	while ((bookmark = LoadBookMark(bmfs, BOOKMARK_DELIM))  !=  NULL)
		Add(bookmark);


	bmfs.close();

	return(STATUS_OK);
}

STATUS
BOOKMARKLIST::Save(STRING &savefile)
{
	BOOKMARK	*bookmark;
	fstream		bmfs;
	STRING		tmp_savefile = savefile;
	

	assert(IsInited());
	DbgFunc("BOOKMARKLIST::Save\n");


	/*
	 * If save file is not specified,
	 * put 'em back where we found 'em.
	 */
	if (tmp_savefile == NULL_STRING  &&
	    (tmp_savefile = bookmark_file) == NULL_STRING)
		return(STATUS_FAILED);


	/*
	 * Open save file.
	 */
	bmfs.open(tmp_savefile, ios::out);
	if (bmfs.fail()) {
		notify->Alert(gettext("Can't save changes to bookmark file: %s"),
			      (char *)tmp_savefile);
		return(STATUS_FAILED);
	}


	/*
	 * Write out bookmark header.
	 */
	bmfs << BOOKMARK_HEADER << endl;


	/*
	 * Write out each bookmark in the list to the bookmark file.
	 */
	for (int i = 0; i < NumEntries(); i++) {

		bookmark = (BOOKMARK *) GetEntryCookie(i);
		assert(bookmark != NULL);

		DbgMed("BOOKMARKLIST::Save: " << bookmark << endl);

		bmfs << bookmark << BOOKMARK_DELIM << endl;

		if (bmfs.fail()) {
			notify->Alert(gettext("Can't save changes to bookmark file: %s"),
			      (char *)tmp_savefile);
			return(STATUS_FAILED);
		}
	}


	bmfs.close();

	return(STATUS_OK);
}

/*
 * Add bookmark to the list.
 */
void
BOOKMARKLIST::Add(BOOKMARK *bookmark)
{
	DbgFunc("BOOKMARKLIST::Add: " << bookmark << endl);

	assert(IsInited());
	assert(bookmark != NULL);


	/*
	 * Display the bookmark title in the list.
	 */
	AppendEntry((caddr_t)bookmark, bookmark->Title());
}

/*
 * Clear existing bookmark list.
 */
void
BOOKMARKLIST::Clear()
{
	BOOKMARK	*bookmark;


	assert(IsInited());
	DbgFunc("BOOKMARKLIST::Clear\n");


	/*
	 * Delete each bookmark object in list.
	 * Note that GetEntryCookie may return NULL
	 * if WINLIST has already been xv_destroyed.
	 * This should only happen as our application is exiting.
	 */
	for (int i = 0; i < NumEntries(); i++) {

		bookmark = (BOOKMARK *) GetEntryCookie(i);
		if (bookmark != NULL)
			delete(bookmark);
	}

	/*
	 * Clear display.
	 */
	WINLIST::ClearList();
}

STRING &
BOOKMARKLIST::GetEntryId(int entry)
{
	BOOKMARK	*bookmark;


	assert(IsInited());

	if (NumEntries() == 0)
		return(NULL_STRING);

	bookmark = (BOOKMARK *) GetEntryCookie(entry);

	assert(bookmark != NULL);
	assert(bookmark->Cookie() != NULL_STRING);	// should check when reading bm
	DbgFunc("BOOKMARKLIST::GetEntryId: " << bookmark->Cookie() << endl);

	return(bookmark->Cookie());

}

void
BOOKMARKLIST::UpdateEntry(int entry)
{
	BOOKMARK	*bookmark;

	assert(IsInited());
	DbgFunc("BOOKMARKLIST::UpdateEntry\n");

	if ((bookmark = (BOOKMARK *) GetEntryCookie(entry))  ==  NULL)
		return;

	WINLIST::UpdateEntry(entry, bookmark->Title());
}

void
BOOKMARKLIST::DeleteEntry(int entry)
{
	BOOKMARK	*bookmark;

	assert(IsInited());
	assert(entry >= 0  &&  entry < NumEntries());
	DbgFunc("BOOKMARKLIST::DeleteEntry\n");


	/*
	 * Find and delete bookmark object.
	 */
	bookmark = (BOOKMARK *) GetEntryCookie(entry);
	assert(bookmark != NULL);
	delete(bookmark);


	/*
	 * Delete bookmark entry from bookmark list.
	 */
	WINLIST::DeleteEntry(entry);
}
