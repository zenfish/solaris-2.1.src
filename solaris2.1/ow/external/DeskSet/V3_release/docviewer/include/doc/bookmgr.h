#ifndef	_BOOKMGR_H
#define	_BOOKMGR_H

#ident "@(#)bookmgr.h	1.13 07 Aug 1991 Copyright 1990 Sun Microsystems, Inc."


#include <doc/common.h>
#include <doc/bookfinder.h>
#include <doc/document.h>

/*
 * Forward references.
 */
class	BOOK;
class	BOOKCACHE;
class	BOOKINFO;


class	BOOKMGR {

    private:

	/*
	 * BOOKMGR manages a list of one or more books.
	 * It uses the BOOKFINDER to find books.
	 */
	BOOKCACHE	*bookcache;	// cache for accessing books
	BOOKFINDER	*bookfinder;	// book finder
	STRING		language;	// i18n language info

#ifdef	MC
	COLLECTIONS	*collections;	// collections in this group of books
#endif	MC

	/*
	 * Is this document the root of a book?
	 */
	BOOL	IsRoot(DOCUMENT *doc)
		{ return(IsRootDocId(doc->Id())); }


	BOOL	is_inited;	// has 'Init()' been called successfully?


    public:

	BOOKMGR();
	~BOOKMGR();


	/*
	 * Initialize book manager.
	 * Must be done before use.
	 */
	STATUS		Init();
	BOOL		IsInited()		{ return(is_inited); }


	/*
	 * Set/get language used by book manager to locate
	 * foreign language books.
	 */
	STATUS		SetLanguage(STRING &lang);
	STRING		&GetLanguage()		{ return(language); }


	/*
	 * Expand document - retrieve all its children.
	 */
	STATUS		Expand(DOCUMENT *);


	/*
	 * Retrieve root document from a book.
	 *
	 * Returns new document.  Caller is responsible for deallocation.
	 * Returns null on error (can't find record, etc.).
	 */
	DOCUMENT	*GetRoot(STRING &bookname);


	/*
	 * Retrieve document's relatives from BOOKMGR.
	 */
	DOCUMENT	*GetParent(DOCUMENT *doc)
		{ return( GetDocById(doc->ParentId())); }

	DOCUMENT	*GetFirstChild(DOCUMENT *doc)
		{ return( GetDocById(doc->ChildId())); }

	DOCUMENT	*GetNextSibling(DOCUMENT *doc)
		{ return( GetDocById(doc->SiblingId())); }

	DOCUMENT	*GetPrevSibling(DOCUMENT *doc);


	/*
	 * Retrieve document by object id
	 * Returns new DOCUMENT (caller is responsible for deallocation),
	 * or NULL if object id doesn't match.
	 */
	DOCUMENT	*GetDocById(STRING &);


	/*
	 * Resolve link (reference) to another book.
	 * Returns new DOCUMENT (caller is responsible for deallocation),
	 * or NULL if link can't be resolved.
	 */
	DOCUMENT	*ResolveBookLink(DOCUMENT *);


	/*
	 * Get book configuration info from 'bookinfo' file.
	 * This information describes location of various book components.
	 */
	BOOKINFO	*GetBookConfigInfo(STRING &bookid);

#ifdef	MC
	/*
	 * Get the colon separated list of collection names in the available books
	 */
	COLLECTIONS		*GetCollectionInfo()	{ return (collections); }
#endif	MC

	/*
	 * Get book id of first/next book in bookinfo.
	 * Returns NULL when no more book ids.
	 */
	STRING		&GetFirstBook()	{ return(bookfinder->GetFirstBook()); }
	STRING		&GetNextBook()	{ return(bookfinder->GetNextBook()); }
};


class	BOOKCACHE {

    private:

	BOOK	*first_book;	// list of books in cache
	BOOK	*mru_book;	// most recently used book
	int	max_open;	// max number of books open concurrently
	int	curr_open;	// number of books currently open
	int	access_count;	// used to implement LRU caching

	STATUS		Add(STRING &bookid);
	STATUS		OpenBook(BOOK *book);

	BOOKMGR	*bookmgr;

    public:

	BOOKCACHE(BOOKMGR *);
	~BOOKCACHE();

	BOOK		*LookUp(STRING &bookid);
	void		Flush();
};

#endif	_BOOKMGR_H
