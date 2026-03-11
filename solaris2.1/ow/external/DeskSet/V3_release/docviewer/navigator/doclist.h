#ifndef	_DOCLIST_H
#define	_DOCLIST_H

#include "common.h"
#include "xview.h"
#include "winlist.h"

#define PRINTWIDTHLIST         41    	// how wide the list is in chars
#define PRINTLISTDISPLAYROWS   7	// how tall the list is in chars


struct	DOCINFO;	// forward reference


/*
 * DOCLIST - Navigator printing window list object.
 *
 * DOCLIST displays a list of items to print,
 * handles the creation and updating of the list,
 * provides methods to pass data back and forth.
 */
class	DOCLIST : public WINLIST {

    private:

	DOCINFO	*docinfo;
	STATUS	MakeDocList(STRING &);	// fill in docinfo list

	int	numdocs;		// # of documents in the list

	BOOL	is_inited;


    public:

	/*
	 * DOCLIST constructor only initializes instance variables.
	 * Does not actually create XView widgets - this is done in 'Init()'.
	 */
	DOCLIST();
	~DOCLIST();

	BOOL	IsInited()	{ return(is_inited); }

	/*
	 * Create XView widget to implement printing list.
	 */
	STATUS	Init(Xv_opaque parent, int x, int y);
	
	/*
	 * SetDocument
	 * Clears the current list, uses WINLIST::ClearList()
	 * Adds new list entries for "cookie" via WINLIST::InsertEntry(...);
         * InsertEntry(NumEntries(), ...)
	 */
	STATUS	SetDocument(STRING &cookie);

	/*
	 * GetDocument, GetPageCount
	 * Get the document id, total number of pages for currently
	 * selected document.
	 */
	STRING	&GetDocument();
	int	GetPageCount();
};

#endif	_DOCLIST_H
