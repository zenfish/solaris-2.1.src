#ifndef	_ABCLIENT_H
#define	_ABCLIENT_H

#ident "@(#)abclient.h	1.5 92/01/10 Copyright 1990 Sun Microsystems, Inc."


#include <doc/common.h>
#include <doc/bookfinder.h>
#include <doc/document.h>

// Forward references.
//
class	BOOK;
class	BOOKCACHE;
class	BOOKINFO;


// Client-side interface to AnswerBook server.
// This is an architectural placeholder - the AnswerBook server
// is not yet implemented, but this is a first step towards restructuring
// DocViewer toward a client/server architecture.
//
// There is a lot of stuff in this class that will eventually migrate
// to the server side - bookfinder, bookcache, etc.
//
// In theory, all access to AnswerBook data goes through this interface,
// including document database lookups, PostScript file access,
// search & retrieval operations, etc.
// Currently only a subset of the above go through this interface.
//
class	ABCLIENT {

    private:

	// AnswerBook id, title (for display purposes), search index.
	//
	STRING	answerbook_id;
	STRING	answerbook_title;
	STRING	answerbook_index;

	// Current "primary language" for multilingual AnswerBooks.
	// If a given AnswerBook document is available in the primary
	// language, the system will always use that document.
	// Otherwise, the system will use the English version of the document.
	//
	STRING		primary_language;

	// The BOOKFINDER manages all AnswerBook configuration information
	// and helps us find the various AnswerBook components.
	//
	BOOKFINDER	*bookfinder;

	// Cache for accessing AnswerBook book databases.
	//
	BOOKCACHE	*bookcache;

	// Is this document the root of a book?
	//
	BOOL	IsRoot(DOCUMENT *doc)
		{ return(IsRootDocId(doc->Id())); }

	// Has 'Init()' been called successfully?
	//
	BOOL	is_inited;


    public:

	ABCLIENT();
	~ABCLIENT();

	// Initialize AnswerBook client-side interface for AnswerBook 'ab_id'.
	// Must be done before use.
	// 'language' should be a standard ISO 639 language/territory
	// abbreviation (e.g., de=German, fr=French).
	// If 'language' is "C" or NULL_STRING, we'll use the default language
	// of the AnswerBook (XXX - but what if the default language
	// is not English?).
	//
	STATUS		Init(STRING &ab_id, STRING &language=NULL_STRING);
	BOOL		IsInited()		{ return(is_inited); }

	// Get AnswerBook id, title, search index.
	//
	STRING		&GetAnswerBookId()	{ return(answerbook_id); }
	STRING		&GetAnswerBookTitle()	{ return(answerbook_title); }
	STRING		&GetAnswerBookIndex()	{ return(answerbook_index); }

	// Set/get primary language used by AB server to locate
	// foreign language books.  'lang' should be an ISO 639
	// language/territory abbreviation, preferably one found in
	// 'GetLanguageList()' (i.e., available on this AnswerBook).
	//
	STATUS		SetPrimaryLanguage(STRING &lang);
	STRING		&GetPrimaryLanguage()	{ return(primary_language); }

	// Get list of languages available on this AnswerBook.
	// Each language is represented by its standard ISO 639
	// language/territory abbreviation.  "C" means plain ol' English.
	// Returns new list of STRINGs - caller is responsible for
	// deallocating list.
	//
	STRING		*GetLanguageList();

	// Get book configuration info from 'bookinfo' file.
	// This information describes location of various
	// AnswerBook components.
	//
	BOOKINFO	*GetBookConfigInfo(STRING &bookid);

	// Determine whether book 'bookid' exists.
	// If 'language' is specified, look for book
	// translated to that language.
	// Value of 'language' should presumably be one of the values
	// obtained via 'GetLanguageList()' above.
	//
	BOOL		BookExists(STRING &bookid, STRING &lang=NULL_STRING);

	// Get book id of first/next book in the AnswerBook.
	// Returns NULL when no more book ids.
	//
	STRING		&GetFirstBook()	{ return(bookfinder->GetFirstBook()); }
	STRING		&GetNextBook()	{ return(bookfinder->GetNextBook()); }



	// The remaining routines comprise the AnswerBook book database
	// access methods.


	// Expand document - retrieve all its children.
	//
	STATUS		Expand(DOCUMENT *);

	// Retrieve root document from a book.
	//
	// Returns new document.  Caller is responsible for deallocation.
	// Returns null on error (can't find record, etc.).
	//
	DOCUMENT	*GetRoot(STRING &bookname);

	// Retrieve document's relatives from AB server.
	//
	DOCUMENT	*GetParent(DOCUMENT *doc)
		{ return( GetDocById(doc->ParentId())); }

	DOCUMENT	*GetFirstChild(DOCUMENT *doc)
		{ return( GetDocById(doc->ChildId())); }

	DOCUMENT	*GetNextSibling(DOCUMENT *doc)
		{ return( GetDocById(doc->SiblingId())); }

	DOCUMENT	*GetPrevSibling(DOCUMENT *doc);

	// Retrieve document by object id
	// Returns new DOCUMENT (caller is responsible for deallocation),
	// or NULL if object id doesn't match.
	//
	DOCUMENT	*GetDocById(STRING &);

	// Resolve link (reference) to another book.
	// Returns new DOCUMENT (caller is responsible for deallocation),
	// or NULL if link can't be resolved.
	//
	DOCUMENT	*ResolveBookLink(DOCUMENT *);
};

#endif	_ABCLIENT_H
