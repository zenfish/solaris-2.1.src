#ident "@(#)docfinder.cc	1.24 92/03/10 Copyright 1990 Sun Microsystems, Inc."


#include "docfinder.h"
#include <doc/abclient.h>
#include <doc/pgrange.h>


extern ABCLIENT	*answerbook;


DOCFINDER::DOCFINDER()
{
	seed_doc = NULL;
}

DOCFINDER::~DOCFINDER()
{
	if (seed_doc != NULL)
		delete(seed_doc);
}

void
DOCFINDER::SeedDoc(STRING &docid)
{
	DOCUMENT	*seed;
	DOCUMENT	*parent, *child;
	PGRANGE		range;


	DbgFunc("DOCFINDER::SeedDoc: " << docid << endl);


	/*
	 * Delete current seed document.
	 */
	if (seed_doc != NULL)
		delete(seed_doc);
	seed_doc = NULL;


	/*
	 * Go up the document hierarchy until we find a document
	 * whose 'DocFile' field is non-empty.
	 */
	for (seed  = answerbook->GetDocById(docid);
	     seed != NULL &&  seed->DocFile() == NULL_STRING;
	     seed  = parent) {
		parent = answerbook->GetParent(seed);
		delete(seed);
	}


	/*
	 * If we didn't find document with non-empty 'DocFile' field
	 * on the way up, look for one on the way back down.
	 */
	if (seed == NULL) {
		for (seed  = answerbook->GetDocById(docid);
		     seed != NULL  &&  seed->DocFile() == NULL_STRING;
		     seed  = child) {
			child = answerbook->GetFirstChild(seed);
			delete(seed);
		}
	}

	if (seed == NULL) {
		DbgMed("DOCFINDER::SeedDoc: can't find seed doc\n");
		return;
	}

	assert(seed->DocFile() != NULL_STRING);


	/*
	 * Verify that seed document has a valid page range field.
	 * Our algorithms depend on this fact.
	 */
	range = seed->PageRange();
	if ( ! range.IsValid()) {
		delete(seed);
		DbgMed("DOCFINDER::SeedDoc: bad page range: " << seed << endl);
		return;
	}

	seed_doc = seed;
	DbgMed("DOCFINDER::SeedDoc: got it: " << seed_doc << endl);
}

STRING &
DOCFINDER::GetNextFile()
{
	DOCUMENT	*next;
	static STRING	docid;


	if ( ! IsInited()) {
		DbgHigh("DOCFINDER::GetNextFile: not seeded\n");
		return(NULL_STRING);
	}


	DbgFunc("DOCFINDER::GetNextFile: seed doc = " << seed_doc << endl);
	assert(seed_doc->DocFile() != NULL_STRING);

	if ((next = answerbook->GetNextSibling(seed_doc))  ==  NULL) {
		DbgHigh("DOCFINDER::GetNextFile: seed doc: no next sibling\n");
		return(NULL_STRING);
	}

	if (next->DocFile() == NULL_STRING)	// must have "file=yes" attrib.
		docid = NULL_STRING;
	else
		docid = next->Id();

	delete(next);
	return(docid);
}

STRING &
DOCFINDER::GetPrevFile()
{
	DOCUMENT	*prev;
	static STRING	docid;


	if ( ! IsInited()) {
		DbgHigh("DOCFINDER::GetPrevFile: not seeded\n");
		return(NULL_STRING);
	}


	DbgFunc("DOCFINDER::GetPrevFile: seed doc = " << seed_doc << endl);
	assert(seed_doc->DocFile() != NULL_STRING);

	if ((prev = answerbook->GetPrevSibling(seed_doc))  ==  NULL) {
		DbgHigh("DOCFINDER::GetPrevFile: seed doc: no prev sibling\n");
		return(NULL_STRING);
	}

	if (prev->DocFile() == NULL_STRING)	// must have "file=yes" attrib.
		docid = NULL_STRING;
	else
		docid = prev->Id();
	delete(prev);
	return(docid);
}

/*
 * Find logical document begins on physical page 'page'.
 *
 * If there are several such documents, select the document
 * at the lowest level in the document hierarchy.
 * E.g., if a chapter and the first section within that chapter
 * both begin on that page, select the section rather than the chapter.
 *
 * If no documents actually begin on 'page', select the lowest-level
 * document whose page range includes 'page', and that begins
 * closest to 'page'.
 */
STRING &
DOCFINDER::GetDocOnPage(int page, int *page_in_doc)
{
	DOCUMENT	*doc;
	PGRANGE		range;
	static STRING	docid;


	DbgFunc("DOCFINDER::GetDocOnPage: " << page << endl);
	
	if (answerbook == NULL || !IsInited()) {
		DbgHigh("DOCFINDER::GetDocOnPage: null answerbook or "
			<< "not seeded\n");
		return(NULL_STRING);
	}


	/*
	 * The page number we were given is the physical page number
	 * from the beginning of the physical file.
	 * Translate that to the logical page number.
	 */
	if ((page = CvtToLogicalPage(page))  <  0)
		return(NULL_STRING);


	/*
	 * Find the document on this page that meets our criteria.
	 */
	if ((doc = DocOnPage(page, seed_doc))  ==  NULL)
		return(NULL_STRING);

	docid = doc->Id();


	/*
	 * Determine offset of page from beginning of document.
	 */
	range = doc->PageRange();
	assert(range.IsValid());
	assert(page >= range.FirstPage());
	assert(page <= range.LastPage());

	*page_in_doc = page - range.FirstPage() + 1;
	DbgMed("DOCFINDER::GetDocOnPage:"
		<< "  doc='"	<< doc	<< "'"
		<< ", page="	<< page
		<< ", pgindoc="	<< *page_in_doc
		<< endl);


	/*
	 * Clean up after ourselves, being careful not to delete
	 * the Seed, since it could possibly be the doc we found.
	 */
	if (doc != seed_doc)
		delete(doc);

	return(docid);
}

/*
 * Implement 'GetDocOnPage()' algorithm.
 * Returns new document (caller is responsible for deallocation)
 * or NULL on failure.
 */
DOCUMENT *
DOCFINDER::DocOnPage(int page, DOCUMENT *start)
{
	DOCUMENT	*close, *closer;
	DOCUMENT	*doc;
	DOCUMENT	*next;
	PGRANGE		range;


	assert(answerbook != NULL);
	assert(start != NULL);
	assert(IsInited());
	DbgFunc("DOCFINDER::DocOnPage: " << page << " (" << start << ")\n");



	/*
	 * Get page range of starting document.
	 * Make sure it encompasses the page we're looking for.
	 */
	range = start->PageRange();
	if ( ! range.IsValid()  ||  ! range.Includes(page)) {
		DbgHigh("DOCFINDER::DocOnPage: bad page range: "
			<< start << endl);
		return(NULL);
	}


	/*
	 * If this document is a terminal (lowest level in the
	 * document hierarchy, declare victory.
	 */
	if (start->IsLeaf()) {
		DbgMed("DOCFINDER::DocOnPage: found it: " << start << endl);
		return(start);
	}


	/*
	 * Otherwise, go down to the next level in the doc hierarchy
	 * (search list of 'start's children) looking for the
	 * child that includes 'page' in its page range.
	 */
	for (close =  answerbook->GetFirstChild(start);
	     close != NULL;
	     close =  next) {

		range = close->PageRange();

		if ( ! range.IsValid()) {
			DbgHigh("DOCFINDER::DocOnPage: no page range: "
				<< close << endl);
			delete(close);
			return(NULL);
		}

		if (range.Includes(page)) {
			DbgHigh("DOCFINDER::DocOnPage: page in range: "
				<< close << endl);
			break;
		}

		next = answerbook->GetNextSibling(close);
		delete(close);
	}


	/*
	 * In certain cases, we won't have found any docs at this level
	 * that include 'page' in their page range.  This happens,
	 * e.g., when we're on the second page of a new chapter,
	 * but the first section in that chapter doesn't start until
	 * the third page.
	 * In this case, just return the chapter.
	 */
	if (close == NULL)
		return(start);


	DbgLow("DOCFINDER::DocOnPage: close: " << close << endl);


	/*
	 * In the above loop, we found the first document at this level
	 * in the hierarchy whose page range includes 'page'.
	 * If 'page' is the last page of this document,
	 * it's possible that the next document actually begins on 'page'.
	 * In that case, we'd rather have that next document.
	 */
	if (range.LastPage() == page				&&
	    range.LastPage() != range.FirstPage()		&&
	    (closer = answerbook->GetNextSibling(close))  !=  NULL) {

		range = closer->PageRange();
		if (range.IsValid()  &&  range.FirstPage() == page) {
			delete(close);		// clean up
			close = closer;		// switch
			DbgLow("DOCFINDER::DocOnPage: closer: "
				<< closer << endl);
		} else {
			delete(closer);
		}
	}


	assert(close != NULL);
	range = close->PageRange();
	assert(range.Includes(page));
	DbgLow("DOCFINDER::DocOnPage: got it (intermediate): "
			<< close << endl);


	/*
	 * Recursively descend the hierarchy looking
	 * for the document closest to 'page'.
	 */
	doc = DocOnPage(page, close);

	if (doc == NULL  ||  doc == close) {
		return(close);
	} else {
		delete(close);
		return(doc);
	}
}

int
DOCFINDER::CvtToLogicalPage(int page)
{
	PGRANGE	range;

	assert(IsInited());
	assert(seed_doc->PageRange()  != NULL_STRING);
	DbgFunc("DOCFINDER::CvtToLogicalPage: "
		<< "page="	<< page
		<< ", range="	<< seed_doc->PageRange()
		<< endl);


	range = seed_doc->PageRange();
	if ( ! range.IsValid())
		return(-1);

	return(page + range.FirstPage() - 1);
}
