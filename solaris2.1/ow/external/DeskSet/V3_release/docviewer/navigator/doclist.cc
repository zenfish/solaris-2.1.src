#include <doc/abclient.h>
#include <doc/document.h>
#include <doc/pgrange.h>
#include <doc/dvlink.h>
#include "common.h"
#include "xview.h"
#include "doclist.h"


#define	MAXDOCS			20

struct DOCINFO {
	STRING	title;
	STRING	id;
	int	pagecount;
};


DOCLIST::DOCLIST()
{
	DbgFunc("DOCLIST::DOCLIST" << endl);

	is_inited = BOOL_FALSE;
	docinfo   = NULL;
	numdocs   = 0;
}

DOCLIST::~DOCLIST()
{
	DbgFunc("DOCLIST::~DOCLIST" << endl);

	if (docinfo)
		delete(docinfo);
}

/*
 * Create XView widget to implement printing list.
 */
STATUS
DOCLIST::Init(Xv_opaque parent, int x, int y)
{
	DbgFunc("DOCLIST::Init" << endl);

	if (IsInited())
		return(STATUS_OK);

	if ((docinfo = new DOCINFO[MAXDOCS])  ==  NULL	||
	    WINLIST::Init(parent, x, y)       !=  STATUS_OK) {
		return(STATUS_FAILED);
	}

	is_inited = BOOL_TRUE;
	return(STATUS_OK);
}

/*
 * SetDocument
 * Clears the current list,
 * Creates new list consisting of titles for document and all its ancestors.
 */
STATUS
DOCLIST::SetDocument(STRING &cookie)
{
	DOCINFO	*dip;
	STRING	title, indent;


	assert(IsInited());
	DbgFunc("DOCLIST::SetDocument: " << cookie << endl);


	/*
	 * Construct 'docinfo' list.
	 */
	if (MakeDocList(cookie) != STATUS_OK)
		return(STATUS_FAILED);


	/*
	 * Turn off list to avoid flickering.
	 */
	WINLIST::XvShow(BOOL_FALSE);
	WINLIST::ClearList();


	/*
	 * Create indented list of document and its ancestors.
	 */
	for (dip = &docinfo[numdocs-1]; dip >= docinfo; dip--) {

		title = indent + dip->title;

		AppendEntry((caddr_t)dip, title);
		indent += "  ";
	}


	/*
	 * Turn list back on.
	 */
	WINLIST::XvShow(BOOL_TRUE);


	return(STATUS_OK);
}

/*
 * Fill in each entry in the 'docinfo' list.
 */
STATUS
DOCLIST::MakeDocList(STRING &cookie)
{
	DOCUMENT	*doc, *next;
	DVLINK		link(cookie);
	STRING		docid;
	PGRANGE		pp;
	DOCINFO		*dip;
	int		printpage;
	char		buf[20];
	int		i;


	DbgFunc("DOCLIST::MakeDocList: cookie is " << cookie << endl);
	assert(IsInited());

	numdocs = 0;


	/*
	 * Cookie is a docviewer link.
	 * Make sure it's valid.
	 */
	if ( ! link.IsValid()  ||  link.LinkType() != DVLINK_VIEWOBJECT) {
		DbgHigh("DOCLIST::SetDocument: bad cookie: " << cookie <<endl);
		return(STATUS_FAILED);
	}


	/*
	 * Add document and its parents to list.
	 */
	docid     =  link.ViewObject();
	printpage = (link.ViewPage() >= 1  ?  link.ViewPage() : 1);
	dip       = docinfo;

	for (doc  = answerbook->GetDocById(docid), i = 0;
	     doc != NULL;
	     doc  = next, i++) {

		/*
		 * Make sure document is printable.
		 */
		if (doc->PrintMethod()  ==  NULL_STRING)
			break;

		/*
		 * Special case for first document.
		 * We want it in the list twice - first as
		 * "Page N of Foobars" (so user can print single page),
		 * then as the regular "Foobars" entry.
		 */
		if (i == 0) {
			dip->pagecount = 1;
			dip->id = MakeViewObjectLink(doc->Id(), printpage);
			sprintf(buf, "Page %d of ", printpage);
			dip->title = buf + doc->Title();
			if (doc->DocLabel() != NULL_STRING)
				dip->title += " (" + doc->DocLabel() + ")";

			DbgMed("DOCLIST::MakeDocList: 1st: "
				<< dip->title <<endl);

			++dip, ++numdocs;
		}

		/*
		 * Get doc id.
		 */
		dip->id = doc->Id();

		/*
		 * Construction label: "Document Title (Document Label)"
		 */
		dip->title = doc->Title();
		if (doc->DocLabel() != NULL_STRING)
			dip->title += " (" + doc->DocLabel() + ")";

		/*
		 * Determine document's page range.
		 */
		pp = doc->PageRange();
		if (pp.IsValid())
			dip->pagecount = pp.LastPage() - pp.FirstPage() + 1;
		else
			dip->pagecount = 0;


		DbgMed("DOCLIST::MakeDocList: " << dip->title << endl);


		++dip, ++numdocs;
		if (numdocs == MAXDOCS) {
			delete(doc);
			break;
		}

		next = answerbook->GetParent(doc);
		delete(doc);
	}


	return(numdocs > 0 ? STATUS_OK : STATUS_FAILED);
}

/*
 * Get the document id of the currently selected item.
 */
STRING &
DOCLIST::GetDocument()
{
	DOCINFO	*dip = (DOCINFO *) GetEntryCookie(GetSelection());
	assert(dip != NULL);
	DbgFunc("DOCLIST::GetDocument: " << dip->id << endl);

	return(dip->id);
}

/*
 * Get the page count of the currently selected item.
 */
int
DOCLIST::GetPageCount()
{
	DOCINFO	*dip = (DOCINFO *) GetEntryCookie(GetSelection());
	assert(dip != NULL);
	DbgFunc("DOCLIST::GetPageCount: " << dip->pagecount << endl);

	return(dip->pagecount);
}
