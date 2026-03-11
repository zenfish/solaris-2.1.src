#ident "@(#)gen_link.cc	1.47 10 Mar 1992 Copyright 1989 Sun Microsystems, Inc."

#include <doc/abclient.h>
#include <doc/book.h>
#include <doc/pgrange.h>
#include <doc/console.h>
#include "common.h"
#include "viewer.h"
#include "viewmgr.h"
#include "gen_link.h"
#include <doc/toklist.h>


GENERIC_LINK::GENERIC_LINK(VIEWMGR *viewMgrArg, char *linkcookie)
{
	DbgFunc("GENERIC_LINK constructor: " << linkcookie << endl);

	viewMgr = viewMgrArg;
	assert(viewMgr != NULL);

	SetCookie(linkcookie);
}

GENERIC_LINK::~GENERIC_LINK()
{
	DbgFunc("GENERIC_LINK destructor" << endl);
}

void
GENERIC_LINK::SetCookie(char *linkcookie)
{
	STRING	cookie;
	int	linkcount = 0;


	DbgFunc("GENERIC_LINK::SetCookie: " << linkcookie << endl);


	is_valid       = BOOL_FALSE;
	is_object_link = BOOL_FALSE;


	/*
	 *
	 */
	dvlink.SetCookie(cookie=linkcookie);


	/*
	 * If this is an object link, resolve it to a 'view file' type link.
	 */
	while (dvlink.IsValid()  &&  dvlink.LinkType() == DVLINK_VIEWOBJECT) {

		/*
		 * Detect circular references.
		 */
		if (++linkcount > 7) {
			console.Message(gettext(
			    "hypertext link contains circular reference: %s"),
					NULL_PTR_CHECK((char *) linkcookie));
			return;
		}

		if (ResolveObjectLink() != STATUS_OK) {
			dvlink.SetCookie(NULL_STRING);	// invalidate link
			return;
		}

		is_object_link = BOOL_TRUE;
	}


	if ( ! dvlink.IsValid()) {
		console.Message(gettext("hypertext link is invalid: %s"),
				NULL_PTR_CHECK((char *) linkcookie));
		return;
	}


	is_valid = BOOL_TRUE;

	if ( ! IsObjectLink()) {
		objectid        = NULL;
		objectpath      = NULL;
		object_pgoffset = 0;
	}
}

STATUS
GENERIC_LINK::ExecuteLink()
{
	STRING		dir;
	VIEWER	       *viewer;
	extern STATUS   System(STRING &, STRING &);
	STATUS          status = STATUS_FAILED;


	DbgFunc("GENERIC_LINK::ExecuteLink: cookie="
		<< dvlink.GetCookie() << endl);


	/*
	 * Verify link cookie.
	 */
	if ( ! IsValid())
		return (STATUS_FAILED);
	assert(dvlink.IsValid());


	/*
	 * Execute link.
	 */
	switch (dvlink.LinkType()) {

	case DVLINK_VIEWFILE:

		DbgLow("GENERIC_LINK::ExecuteLink: view file link" << endl);


		/*
		 * If a file was explicitly specified in this link,
		 * load it into the viewer.
		 * Otherwise, the specified operation will be performed
		 * on the current file.
		 */
		if (dvlink.ViewFile() != NULL_STRING  &&
		    viewMgr->LoadDocument(	objectid,
						dvlink.ViewFile(),
						objectpath)  !=  STATUS_OK)
		{
			return(STATUS_FAILED);
		}


		/*
		 * Get the current Viewer.
		 */
		viewer = viewMgr->GetViewer();
		assert(viewer != NULL);


		/*
		 * Perform the viewing operation specified in the link.
		 */
		switch (dvlink.ViewPage()) {

		case VIEWPAGE_FIRST:
			status = viewer->GotoPage(1 + object_pgoffset);
			break;
		case VIEWPAGE_LAST:
			status = viewer->GotoLastPage();
			break;
		case VIEWPAGE_NEXT:
			status = viewer->GotoNextPage();
			break;
		case VIEWPAGE_PREV:
			status = viewer->GotoPrevPage();
			break;
		case VIEWPAGE_INVALID:
			assert(0);
			break;
		default:
			status = viewer->GotoPage(dvlink.ViewPage() +
						  object_pgoffset);
			break;
		}
		break;

	case DVLINK_SYSTEM:
		DbgLow("GENERIC_LINK::ExecuteLink: system link" << endl);
		GetCurrDocPath();
		status = System(dvlink.SystemCmd(), currDocDir);
		break;

	default:
		assert(0);
		break;
	}

	return(status);
}

/*
 * Resolve (follow) object link to a regular document link.
 */
STATUS
GENERIC_LINK::ResolveObjectLink()
{
	DVLINK		objlink;	// link object
	DOCUMENT	*linkobj;	// link object (DOCUMENT)
	PGRANGE		range;		// link object's page range
	int		pagecount;	// link object's page count
	extern ABCLIENT	*answerbook;


	DbgFunc("GENERIC_LINK::ResolveObjectLink: "
		<< objlink.ViewObject() << endl);


	if (answerbook == NULL) {
		DbgHigh("GENERIC_LINK::ResolveObjectLink: null answerbook!\n");
		return(STATUS_FAILED);
	}

	objlink.SetCookie(dvlink.GetCookie());
	assert(objlink.IsValid());


	/*
	 * 'objlink.ViewObject()' is a document id.  Retrieve corresponding
	 * document from doc database.
	 */
	if ((linkobj = answerbook->GetDocById(objlink.ViewObject())) == NULL) {
		STRING		docid    = objlink.ViewObject();
		STRING		bookname = GetBookIdFromDocId(docid);
		STRING		bookid   = MakeDocId(bookname, NULL_STRING); 
		DOCUMENT	*bookdoc;

		if ((bookdoc = answerbook->GetDocById(bookid))  ==  NULL) {
		    console.Message(gettext(
			"Can't execute hypertext link: can't find book '%s'."),
				    NULL_PTR_CHECK((char *) bookname));
		    console.Message(gettext(
			"Check answerbook configuration file ($BOOKINFO)."));
		} else {
			console.Message(gettext("Document '%s' not present in book '%s' (%s)"),
					NULL_PTR_CHECK((char *) docid),
					NULL_PTR_CHECK((char *) bookdoc->Title()),
					NULL_PTR_CHECK((char *) bookname));
			delete(bookdoc);
		}

		return(STATUS_FAILED);
	}


	/*
	 * Get document's view method, which should be a
	 * 'view file' link.
	 */
	if (linkobj->ViewMethod() == NULL_STRING) {
		console.Message(gettext(
		    "Document '%s' (%s) cannot be viewed (no view method)"),
				NULL_PTR_CHECK((char *) linkobj->Title()),
				NULL_PTR_CHECK((char *) linkobj->Id()));
		return(STATUS_FAILED);
	}


	/*
	 * Make link object's view method the new link cookie.
	 */
	dvlink.SetCookie(linkobj->ViewMethod());
	if ( ! dvlink.IsValid()) {
		console.Message(gettext("Document '%s' (%s) cannot be viewed (bad view method) \"%s\""),
				NULL_PTR_CHECK((char *) linkobj->Title()),
				NULL_PTR_CHECK((char *) linkobj->Id()),
				NULL_PTR_CHECK((char *)linkobj->ViewMethod()));
		return(STATUS_FAILED);
	}


	/*
	 * Determine how many pages there are in this object.
	 * We'll use this info in just a minute.
	 */
	range = linkobj->PageRange();
	if (range.IsValid())
		pagecount = range.LastPage() - range.FirstPage() + 1;
	else
		pagecount = 1;


	/*
	 * Convert the link argument into an offset from the
	 * first page of the object.
	 * Only certain arguments make sense:
	 *	last
	 *	<page number>
	 * We ignore the rest:
	 *	first		(it's redundant)
	 *	next		(next object maybe?  Is this useful?)
	 *	prev		(previous object maybe?  Is this useful?)
	 */
	switch (objlink.ViewPage()) {

	case VIEWPAGE_INVALID:
	case VIEWPAGE_FIRST:
	case VIEWPAGE_NEXT:
	case VIEWPAGE_PREV:
		object_pgoffset = 0;
		break;

	case VIEWPAGE_LAST:
		object_pgoffset = pagecount - 1;
		break;

	default:
		object_pgoffset = objlink.ViewPage() - 1;
		if (object_pgoffset < 0)
			object_pgoffset = 0;
		else if (object_pgoffset >= pagecount)
			object_pgoffset = pagecount - 1;
		break;
	}


	/*
	 * Get document's doc path which will be used by others
	 * to locate the file specified in the 'view:' link.
	 */
	if (linkobj->book)
		objectpath = linkobj->book->DocPath();
	else
		objectpath = NULL;

	objectid   = objlink.ViewObject();


	/*
	 * Clean up after ourselves.
	 */
	delete(linkobj);


	return(STATUS_OK);
}

void
GENERIC_LINK::GetCurrDocPath()
{
	register char  *beg = viewMgr->GetViewer()->GetDocName();
	register char  *end;
	char		cbuf[MAXPATHLEN];

	if (beg) {
		strcpy(cbuf, beg);
	}
	else {
		currDocDir = NULL_STRING;
		return;
	}

	if (!(end = strrchr(cbuf, SLASH))) {
		currDocDir = NULL_STRING;
		return;
	}

	*end = (char) NULL;

	currDocDir = cbuf;

	return;
}
