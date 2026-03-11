#ifndef	_DOCFINDER_H
#define	_DOCFINDER_H

#ident "@(#)docfinder.h	1.5 91/02/19 Copyright 1990 Sun Microsystems, Inc."

#include "common.h"


typedef enum {
	DOC_ON,
	DOC_BEFORE,
	DOC_AFTER
} doc_where;


class	DOCFINDER {

    private:

	DOCUMENT	*seed_doc;

	DOCUMENT	*DocOnPage(int, DOCUMENT *);

	int		CvtToLogicalPage(int);


    public:

	DOCFINDER();
	~DOCFINDER();

	void		SeedDoc(STRING &);
	BOOL		IsInited()	{ return((BOOL)(seed_doc != NULL)); }

	/*
	 * Determine which document contains 'page'.
	 * Returns doc id of that document, and logical page
	 * within the document.
	 * 'page' is a physical page number within a file,
	 * rather than a logical page number within a document object.
	 */
	STRING		&GetDocOnPage(int page, int *page_in_doc);

	/*
	 *
	 */
	STRING		&GetNextFile();
	STRING		&GetPrevFile();
};


#endif	_DOCFINDER_H
