#ident "@(#)bookmgr.cc	1.37 91/09/10 Copyright 1990 Sun Microsystems, Inc."

#include <doc/bookmgr.h>
#include <doc/book.h>
#include <doc/bookfinder.h>
#include <sys/resource.h>


BOOKMGR::BOOKMGR()
{
	DbgFunc("BOOKMGR::BOOKMGR\n");

	bookfinder = NULL;
	bookcache  = NULL;
	is_inited  = BOOL_FALSE;
}

BOOKMGR::~BOOKMGR()
{
	DbgFunc("BOOKMGR destructor\n");

	/*
	 * Delete book finder.
	 */
	if (bookfinder)
		delete(bookfinder);
}

/*
 * Initialize book manager.
 */
STATUS
BOOKMGR::Init()
{
#ifdef	MC
	STRING	this_book;
	BOOKINFO	*this_info;
	STRING		colon = ":";
	BOOL		first_time;
#endif	MC

	DbgFunc("BOOKMGR::Init\n");

	if (IsInited())
		return(STATUS_OK);


	if ((bookcache  = new BOOKCACHE(this))  ==  NULL  ||
	    (bookfinder = new BOOKFINDER())     ==  NULL  ||
	     bookfinder->Init()                 !=  0)
		return(STATUS_FAILED);

#ifdef	MC
	// build the list of collections
	collections = new COLLECTIONS();
	collections->bookids = NULL;
	collections->titles = NULL;
	
	first_time = BOOL_TRUE;
	this_book = GetFirstBook();
	do	{
		this_info = bookfinder->GetInfoByName (this_book);
		if (this_info && this_info->IsCollection() == BOOL_TRUE)	{
			// check if we have to pre-pend a colon
			if (first_time == BOOL_FALSE)	{
				collections->bookids = collections->bookids + colon;
				collections->titles = collections->titles + colon;
				
			}
			else
				first_time = BOOL_FALSE;
			
			collections->bookids = collections->bookids + this_info->BookId();
			collections->titles = collections->titles + this_info->Title();
			

		}
		
	}
	while ((this_book = GetNextBook()) != NULL);
	
	DbgHigh("BOOKMGR Collection titles::" << collections->titles << "\n");
#endif	MC

	is_inited = BOOL_TRUE;

	return(STATUS_OK);
}

/*
 * Set/get language used by book manager to locate
 * foreign language books.
 */
STATUS
BOOKMGR::SetLanguage(STRING &lang)
{
	assert(IsInited());
	DbgFunc("BOOKMGR::SetLanguage: " << lang << endl);

	/*
	 * Remember new language, flush book cache so we'll automatically
	 * pick up translated books when they're available.
	 */
	if (lang != language) {
		language = lang;
		bookcache->Flush();
	}

	return(STATUS_OK);
}

/*
 * Expand a document - retrieve all its children and add them
 * to parent's 'child' list.
 * If document is a link (reference) to another book,
 * resolve that link before expanding the document.
 *
 * Assumes 'parent' is a non-terminal node in the document hierarchy
 * (i.e., has children).
 */
STATUS
BOOKMGR::Expand(DOCUMENT *parent)
{
	DOCUMENT	*child;
	int		nkids = 0;


	assert(IsInited());
	assert(parent != NULL);
	assert( ! parent->IsLeaf());
	DbgFunc("BOOKMGR Expand: " << parent << endl);


	/*
	 * Is document already expanded?
	 */
	if (parent->IsExpanded())
		return(STATUS_OK);


	/*
	 * If parent is a book link (reference to another book),
	 * resolve it before expanding.
	 */
	if (parent->IsBookLink()) {

		DOCUMENT *linkdest;

		if ((linkdest = ResolveBookLink(parent))  ==  NULL)
			return(STATUS_FAILED);

		parent->Transplant(linkdest); //XXX this has weird side effects
		delete(linkdest);
	}


	/*
	 * Add each child document to parent.
	 */
	for (child = GetFirstChild(parent);
	     child != NULL;
	     child = GetNextSibling(child)) {

		parent->AddChild(child);
		++nkids;
	}


	/*
	 * We were successful if we found one or more of document's children.
	 */
	return(nkids > 0  ?  STATUS_OK  :  STATUS_FAILED);
}

/*
 * Resolve link to another book.
 *
 * Returns new document.  Caller is responsible for deallocation.
 * Returns null on error.
 *
 * Assumes doc is a book link.
 */
DOCUMENT *
BOOKMGR::ResolveBookLink(DOCUMENT *doc)
{
	assert(doc->IsBookLink());
	DbgFunc("BOOKMGR::ResolveBookLink: " << doc << endl);

	return(GetFirstChild(doc));
}

/*
 * Retrieve root document from book 'bookid'.
 *
 * Returns new document.  Caller is responsible for deallocation.
 * Returns null on error (can't find
 */
DOCUMENT *
BOOKMGR::GetRoot(STRING &bookid)
{
	STRING	rootid = MakeDocId(bookid, NULL_STRING);

	return(GetDocById(rootid));
}

/*
 * Retrieve document by document id.
 *
 * Returns new document.  Caller is responsible for deallocation.
 * Returns null on error (can't find record, etc.).
 */
DOCUMENT *
BOOKMGR::GetDocById(STRING &docid)
{
	BOOK	*book;
	STRING	bookid;		// document's book id


	if (docid == NULL_STRING  ||  ! IsValidDocId(docid)) {
		DbgHigh("BOOKMGR::GetDocById: null or invalid id: "
			<< docid << endl);
		return(NULL);
	}

	
	assert(IsInited());
	DbgFunc("BOOKMGR GetDocById: " << docid << endl);


	/*
	 * Get document's book from the book cache.
	 */
	bookid = GetBookIdFromDocId(docid);
	if ((book = bookcache->LookUp(bookid))  ==  NULL)
		return(NULL);

	assert(book->IsOpen());


	return(book->GetDocById(docid));
}

/*
 * Retrieve book's configuration information (BOOKINFO).
 *
 * Returns null on error (can't find book configuration entry, etc.).
 */
BOOKINFO *
BOOKMGR::GetBookConfigInfo(STRING &bookid)
{
	if (bookid == NULL_STRING)
		return(NULL);
	
	assert(IsInited());
	assert(bookfinder != NULL  &&  bookfinder->IsInited());
	DbgFunc("BOOKMGR::GetBookConfigInfo: " << bookid << endl);

	return(bookfinder->GetInfoByName(bookid));
}

/*
 * There's no way to get 'previous sibling' directly.
 * We'll have to get doc's parent, then look at each child
 * in order until we find the one immediately preceding this doc.
 * XXX - this is potentially very inefficient.  Need to implement
 *	 a 'GetPrevSibling()' function in the LDA.
 *
 * Returns new document.  Caller is responsible for deallocation.
 * Returns null on error (no previous sibling, configuration error).
 */
DOCUMENT *
BOOKMGR::GetPrevSibling(DOCUMENT *doc)
{
	DOCUMENT	*parent, *sibling, *nextsib;


	DbgFunc("BOOKMGR::GetPrevSibling: " << doc << endl);


	if ((parent = GetParent(doc))  ==  NULL) {
		DbgHigh("BOOKMGR::GetPrevSibling: no parent: " << doc <<endl);
		return(NULL);
	}

	if ((sibling = GetFirstChild(parent))  ==  NULL) {
		DbgHigh("BOOKMGR::GetPrevSibling: parent has no children: "
					<< parent << endl);
		delete(parent);
		return(NULL);
	}

	delete(parent);


	/*
	 * If doc is first child of its parent, it has no previous sibling.
	 */
	if (sibling->Id() == doc->Id()) {
		DbgHigh("BOOKMGR::GetPrevSibling: no previous siblings\n");
		delete(sibling);
		return(NULL);
	}


	/*
	 * Scan list of siblings from first to last looking for the one
	 * whose next sibling is 'doc'.
	 */
	while (sibling->SiblingId() != doc->Id()) {

		if ((nextsib = GetNextSibling(sibling))  ==  NULL) {
			DbgHigh("BOOKMGR::GetPrevSibling: no sibling: "
				<< sibling << endl);
			delete(sibling);
			return(NULL);
		}

		delete(sibling);
		sibling = nextsib;
	}

	return(sibling);
}

BOOKCACHE::BOOKCACHE(BOOKMGR *mgr)
{
	struct rlimit	numfiles;


	DbgFunc("BOOKCACHE::BOOKCACHE\n");

	first_book   = NULL;
	mru_book     = NULL;
	curr_open   = 0;
	access_count = 0;

	bookmgr = mgr;


	/*
	 * Determine how many books we can safely open before
	 * we run out of file descriptors.
	 *
	 * Note that each open book uses two file descriptors.
	 * This is specific to the implementation of ndbm.
	 *
	 * XXX	This should be done dynamically based on number
	 * 	of descriptors currently available, but I don't know
	 *	how to get that information.
	 */
#define	DEFAULT_MAX_OPEN	20	// default if 'getrlimit' fails
#define	MIN_MAX_OPEN		3	// allow *at least* this many open
#define	OPEN_DONT_USE		20	// leave this many for everyone else

	if (getrlimit(RLIMIT_NOFILE, &numfiles)  !=  0)
		max_open = DEFAULT_MAX_OPEN;
	else
		max_open = (int) ((numfiles.rlim_cur - OPEN_DONT_USE) / 2);

	if (max_open < MIN_MAX_OPEN)
		max_open = MIN_MAX_OPEN;

	DbgMed("BOOKCACHE::BOOKCACHE: "
		<< " max open: "	<< max_open
		<< " nfiles (soft): "	<< numfiles.rlim_cur
		<< " nfiles (hard): "	<< numfiles.rlim_max
		<< endl);
}

BOOKCACHE::~BOOKCACHE()
{
	DbgFunc("BOOKCACHE::~BOOKCACHE\n");

	Flush();
}

/*
 * Find book in book cache.
 */
BOOK *
BOOKCACHE::LookUp(STRING &bookid)
{
	BOOK	*book;


	DbgFunc("BOOKCACHE::LookUp: " << bookid << endl);


	/*
	 * See if the most recently accessed book is the one
	 * we're looking for.
	 */
	if (mru_book != NULL  &&  bookid == mru_book->BookId()) {
		DbgLow("BOOKCACHE::LookUp: direct hit on " << bookid << endl);
		assert(mru_book->IsOpen());
		return(mru_book);
	}


	/*
	 * Scan cache list for book.
	 * List is sorted in alphabetical order to speed searches.
	 */
	for (book = first_book; book != NULL; book = book->Next())
		if (bookid <= book->BookId())
			break;


	/*
	 * If book was not in cache, add it then redo the lookup.
	 */
	if (book == NULL  ||  bookid != book->BookId()) {

		DbgLow("BOOKCACHE::LookUp: not in cache: " << bookid << endl);

		if (Add(bookid) != STATUS_OK)
			return(NULL);
		else
			return(LookUp(bookid));
	}

	assert(bookid == book->BookId());


	/*
	 * If book is not open, open it.
	 */
	if ( ! book->IsOpen()  &&  OpenBook(book) != STATUS_OK)
		return(NULL);


	/*
	 * Remember this is the most recently used book,
	 * and set its timestamp.
	 */
	mru_book = book;
	book->timestamp = ++access_count;

	return(book);
}

/*
 * Add book to book cache.
 */
STATUS
BOOKCACHE::Add(STRING &bookid)
{
	BOOK		*book;
	BOOKINFO	*info;
	BOOK		*next;


	assert(bookid != NULL_STRING);
	DbgFunc("BOOKCACHE::Add: " << bookid << endl);


	/*
	 * Ask bookfinder to find book for us.
	 */
	if ((info = bookmgr->GetBookConfigInfo(bookid))  ==  NULL) {
		//XXX config error
		DbgHigh("BOOKCACHE::Add: can't find " << bookid << endl);
		return(STATUS_FAILED);
	}


	/*
	 * Allocate new book.
	 */
	if ((book = new BOOK(info, bookmgr->GetLanguage()))  ==  NULL) {
		//XXX system error
		DbgHigh("BOOKCACHE::Add: out of memory\n");
		return(STATUS_FAILED);
	}


	/*
	 * Initialize book.
	 * Make sure book exists, is valid, etc.
	 */
	if (book->Init()) {
		//XXX system error
		DbgHigh("BOOKCACHE::Add: can't initialize " << bookid << endl);
		delete(book);
		return(STATUS_FAILED);
	}


	/*
	 * Add book to our book list.
	 * Keep list sorted in alphabetical order to speed searches.
	 */
	for (next = first_book; next != NULL; next = next->Next()) {
		assert(bookid != next->BookId());
		if (bookid < next->BookId())
			break;
	}

	if (first_book == NULL) {
		first_book = book;
	} else if (next == NULL) {
		first_book->InsertAtEnd(book);
	} else {
		next->InsertBefore(book);
		if (next == first_book)
			first_book = book;
	}


	return(STATUS_OK);
}

STATUS
BOOKCACHE::OpenBook(BOOK *book)
{
	assert(max_open > 4);
	assert(curr_open <= max_open);
	assert(book != NULL  &&  ! book->IsOpen());
	DbgFunc("BOOKCACHE::OpenBook: " << book->BookId() << endl);


	/*
	 * Avoid having too many books open at once.
	 * Otherwise we run into problems with not enough
	 * file descriptors.
	 */
	if (curr_open == max_open) {

		BOOK	*lru = NULL;
		BOOK	*next;


		/*
		 * Find the least recently used (open) book
		 * and close it.
		 */
		for (next = first_book; next != NULL; next = next->Next()) {
			if ( ! next->IsOpen())
				continue;
			if (lru == NULL  ||  next->timestamp < lru->timestamp)
				lru = next;
		}
		assert(lru != NULL);


		lru->Close();
		DbgHigh("BOOKCACHE::OpenBook: too many open books - closing "
			<< lru->BookId() << endl);
		--curr_open;
	}


	/*
	 * Open book.
	 */
	if (book->Open(O_RDONLY)) {
		DbgHigh("BOOKCACHE::OpenBook: can't open "
			<< book->BookId() << endl);
		return(STATUS_FAILED);
	}

	++curr_open;


	return(STATUS_OK);
}

void
BOOKCACHE::Flush()
{
	BOOK	*book, *next;

	DbgFunc("BOOKCACHE::Flush\n");

	/*
	 * Close and delete all books.
	 */
	for (book = first_book; book != NULL; book = next) {
		next = book->Next();
		book->Close();
		delete(book);
	}

	first_book   = NULL;
	mru_book     = NULL;
	access_count = 0;
	curr_open    = 0;
}
