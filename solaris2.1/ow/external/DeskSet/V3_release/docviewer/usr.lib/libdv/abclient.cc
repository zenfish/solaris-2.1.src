#ident "@(#)abclient.cc	1.7 92/01/10 Copyright 1990 Sun Microsystems, Inc."

#include <doc/abclient.h>
#include <doc/book.h>
#include <doc/bookfinder.h>
#include <doc/pathname.h>
#include <doc/console.h>
#include <sys/resource.h>
#include <locale.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>	// for #define R_OK

// Placeholder implementation of AnswerBook client-side interface.
// Once we implement a true AnswerBook server, all this code will be
// replace with RPC calls (or the equivalent) to the AnswerBook server.


// AnswerBook book cache.
//
class	BOOKCACHE {

    private:

	BOOK	*first_book;	// list of books in cache
	BOOK	*mru_book;	// most recently used book
	int	max_open;	// max number of books open concurrently
	int	curr_open;	// number of books currently open
	int	access_count;	// used to implement LRU caching

	STATUS		Add(STRING &bookid);
	STATUS		OpenBook(BOOK *book);

	ABCLIENT	*answerbook;

    public:

	BOOKCACHE(ABCLIENT *);
	~BOOKCACHE();

	BOOK		*LookUp(STRING &bookid);
	void		Flush();
};

extern CONSOLE	console;	// where error messages go

ABCLIENT::ABCLIENT()
{
	DbgFunc("ABCLIENT::ABCLIENT\n");

	bookfinder = NULL;
	bookcache  = NULL;
	is_inited  = BOOL_FALSE;
}

ABCLIENT::~ABCLIENT()
{
	DbgFunc("ABCLIENT destructor\n");

	if (bookfinder)
		delete(bookfinder);
	if (bookcache)
		delete(bookcache);
}

// Initialize AnswerBook 'ab_id'.
// 'language' should be a standard ISO 639 language/territory abbreviation
// (e.g., de=German, fr=French).  If 'language' is "C" or NULL, we'll use
// the default language of the AnswerBook (XXX - but what if the default
// language is not English?).
//
STATUS
ABCLIENT::Init(STRING &ab_id, STRING &language)
{
	DOCUMENT	*root_doc;	// root document for this AnswerBook
	BOOKINFO	*info;		// configuration info for this AB


	assert(ab_id != NULL_STRING);
	DbgFunc("ABCLIENT::Init:"
		<< " answerbook: "		<< ab_id
		<< "; primary language: "	<< language
		<< endl);

	if (IsInited())
		return(STATUS_OK);


	// Set primary language (this info is needed later in this routine).
	//
	if (language == NULL_STRING)
		primary_language = "C";
	else
		primary_language = language;

	// Provisionally mark ourselves as initialized.
	// This enables us to use some of our own methods
	// in the process of initialization (e.g., GetBookConfigInfo...).
	//
	is_inited = BOOL_TRUE;

	// Create, initialize book cache, book config mechanism.
	//
	if ((bookcache  = new BOOKCACHE(this))  ==  NULL  ||
	    (bookfinder = new BOOKFINDER())     ==  NULL) {
		console.Message(gettext("out of memory"));
		is_inited = BOOL_FALSE;
		return(STATUS_FAILED);
	}

	if (bookfinder->Init() != 0) {
		STRING	bookinfo_file = getenv("BOOKINFO");

		console.Message(gettext("Can't find configuration info for AnswerBook '%s'."),
			(char *)ab_id);

		if (bookinfo_file == NULL_STRING) {
			console.Message(gettext("\tDid you forget to set $BOOKINFO?"));
		} else if (access(bookinfo_file, R_OK) != 0) {
			console.Perror(gettext("\tCheck the AnswerBook configuration file '$BOOKINFO' (%s)"),
				(char *)bookinfo_file);
		}

		is_inited = BOOL_FALSE;
		return(STATUS_FAILED);
	}

	// Get AnswerBook info.
	//
	if ((info = GetBookConfigInfo(ab_id))  ==  NULL) {

		console.Message(gettext("No entry in the AnswerBook configuration file for '%s'."),
			(char *)ab_id);
		console.Message(gettext("\tCheck the configuration file: '$BOOKINFO' (%s)"),
			getenv("BOOKINFO"));

		is_inited = BOOL_FALSE;
		return(STATUS_FAILED);
	}


	// Get the list of Ful/Text indices we're searching.
	//
	answerbook_index = info->SearchList();
	answerbook_title = info->Title();
	answerbook_id    = ab_id;


	// Validate AnswerBook by attempting to fetch its root document.
	//
	if ((root_doc = GetRoot(ab_id))  ==  NULL) {
		console.Message(gettext("invalid AnswerBook: %s"),
			(char *)answerbook_id);
		is_inited = BOOL_FALSE;
		return(STATUS_FAILED);
	}
	delete(root_doc);

	return(STATUS_OK);
}

// Set/get language used by AnswerBook server to locate
// foreign language books.
//
STATUS
ABCLIENT::SetPrimaryLanguage(STRING &language)
{
	assert(IsInited());
	DbgFunc("ABCLIENT::SetPrimaryLanguage: " << language << endl);

	// Remember new language, flush book cache so we'll automatically
	// pick up translated books when they're available.
	//
	if (language != primary_language) {
		primary_language = language;
		bookcache->Flush();
	}

	return(STATUS_OK);
}

// Get list of languages available on this AnswerBook.
// Returns new list of STRINGs - caller is responsible for
// deallocating list.
//
STRING *
ABCLIENT::GetLanguageList()
{
	STRING		*lang_list;	// list of available languages
	PATHNAME	locale_path;	// locale-specific AB data directory
	PATHNAME	index_path;
	DIR		*locale_dirp;
	dirent		*locale_dirent;
	PATHNAME	tmp_path;
	struct stat	statbuf;
	int		lang_count = 0;
#define	MAX_LANGUAGES	100

	assert(IsInited());
	DbgFunc("ABCLIENT::GetLanguageList" << endl);

	// Allocate language list.
	//
	if ((lang_list = new STRING[MAX_LANGUAGES+1])  ==  NULL) {
		console.Message(gettext("out of memory"));
		return(NULL);
	}

	lang_list[lang_count++] = "C";		// must have default locale
	lang_list[lang_count] = NULL_STRING;	// list must be null-terminated

	// A language is 'available' on an AnswerBook if there is
	// a search index for that language.
	// So we just look in the search index locale directory for a list of
	// language-specific search index directories.  We assume that
	// the name of each language-specific search index directory is
	// the standard ISO 639 language/territory abbreviation for
	// the corresponding language.
	// XXX This seems like a bit of a hack, but...
	//
	if ((index_path = GetAnswerBookIndex()) == NULL_PATHNAME) {
		console.Message(gettext("No search index for AnswerBook '%s'"),
			(char *)GetAnswerBookTitle());
		return(lang_list);
	}

	locale_path = index_path.DirName() + "/locale";
	if ((locale_dirp = opendir(locale_path))  ==  NULL) {
		DbgMed("ABCLIENT::GetLanguageList: can't open directory "
			<< locale_path << endl);
		return(lang_list);
	}

	// Get the name of each entry in the locale directory.
	// Each entry represents an available language.
	//
	while ((locale_dirent = readdir(locale_dirp))  !=  NULL) {

		// Skip all dot files.
		// Also skip "C" locale (it's already in the list).
		//
		if (locale_dirent->d_name[0] == '.'	||
		    locale_dirent->d_name[0] == '\0'	||
		    locale_dirent->d_name    == "C")
			continue;

		// Make sure it's a directory.
		//
		tmp_path  = locale_path + "/";
		tmp_path += locale_dirent->d_name;
		if (stat(tmp_path, &statbuf) != 0) {
			console.Perror(
				gettext("can't stat file/directory '%s'"),
				(char *)tmp_path);
			continue;
		}
		if ( ! S_ISDIR(statbuf.st_mode))
			continue;

		// Add directory name to language list.
		//
		lang_list[lang_count] = locale_dirent->d_name;

		if (++lang_count >= MAX_LANGUAGES)
			break;
	}

	lang_list[lang_count] = NULL_STRING;	// NULL-terminate the list

	return(lang_list);
}

// Determine whether book 'bookid' exists.
// If 'language' is specified, look for book
// translated to that language.
// Value of 'language' should presumably be one of the values
// obtained via 'GetLanguageList()' above.
//
BOOL
ABCLIENT::BookExists(STRING &bookid, STRING &language)
{
	BOOKINFO	*info;

	if ((info = GetBookConfigInfo(bookid))  ==  NULL)
		return(BOOL_FALSE);
	else
		return((BOOL)BOOK::Exists(info, language));
}

// Expand a document - retrieve all its children and add them
// to parent's 'child' list.
// If document is a link (reference) to another book,
// resolve that link before expanding the document.
//
// Assumes 'parent' is a non-terminal node in the document hierarchy
// (i.e., has children).
//
STATUS
ABCLIENT::Expand(DOCUMENT *parent)
{
	DOCUMENT	*child;
	int		nkids = 0;


	assert(IsInited());
	assert(parent != NULL);
	assert( ! parent->IsLeaf());
	DbgFunc("ABCLIENT Expand: " << parent << endl);


	// Is document already expanded?
	//
	if (parent->IsExpanded())
		return(STATUS_OK);


	// If parent is a book link (reference to another book),
	// resolve it before expanding.
	//
	if (parent->IsBookLink()) {

		DOCUMENT *linkdest;

		if ((linkdest = ResolveBookLink(parent))  ==  NULL)
			return(STATUS_FAILED);

		parent->Transplant(linkdest); //XXX this has weird side effects
		delete(linkdest);
	}


	// Add each child document to parent.
	//
	for (child = GetFirstChild(parent);
	     child != NULL;
	     child = GetNextSibling(child)) {

		parent->AddChild(child);
		++nkids;
	}


	// We were successful if we found one or more of document's children.
	//
	return(nkids > 0  ?  STATUS_OK  :  STATUS_FAILED);
}

// Resolve link to another book.
//
// Returns new document.  Caller is responsible for deallocation.
// Returns null on error.
//
// Assumes doc is a book link.
//
DOCUMENT *
ABCLIENT::ResolveBookLink(DOCUMENT *doc)
{
	assert(doc->IsBookLink());
	DbgFunc("ABCLIENT::ResolveBookLink: " << doc << endl);

	return(GetFirstChild(doc));
}

// Retrieve root document from book 'bookid'.
//
// Returns new document.  Caller is responsible for deallocation.
// Returns null on error (can't find
//
DOCUMENT *
ABCLIENT::GetRoot(STRING &bookid)
{
	STRING	rootid = MakeDocId(bookid, NULL_STRING);

	return(GetDocById(rootid));
}

// Retrieve document by document id.
//
// Returns new document.  Caller is responsible for deallocation.
// Returns null on error (can't find record, etc.).
//
DOCUMENT *
ABCLIENT::GetDocById(STRING &docid)
{
	BOOK	*book;
	STRING	bookid;		// document's book id


	if (docid == NULL_STRING  ||  ! IsValidDocId(docid)) {
		DbgHigh("ABCLIENT::GetDocById: null or invalid id: "
			<< docid << endl);
		return(NULL);
	}

	
	assert(IsInited());
	DbgFunc("ABCLIENT GetDocById: " << docid << endl);


	// Get document's book from the book cache.
	//
	bookid = GetBookIdFromDocId(docid);
	if ((book = bookcache->LookUp(bookid))  ==  NULL)
		return(NULL);

	assert(book->IsOpen());


	return(book->GetDocById(docid));
}

// Retrieve book's configuration information (BOOKINFO).
//
// Returns null on error (can't find book configuration entry, etc.).
//
BOOKINFO *
ABCLIENT::GetBookConfigInfo(STRING &bookid)
{
	if (bookid == NULL_STRING)
		return(NULL);
	
	assert(IsInited());
	assert(bookfinder != NULL  &&  bookfinder->IsInited());
	DbgFunc("ABCLIENT::GetBookConfigInfo: " << bookid << endl);

	return(bookfinder->GetInfoByName(bookid));
}

// There's no way to get 'previous sibling' directly.
// We'll have to get doc's parent, then look at each child
// in order until we find the one immediately preceding this doc.
// XXX - this is potentially very inefficient.  Need to implement
//	 a 'GetPrevSibling()' function in the LDA.
//
// Returns new document.  Caller is responsible for deallocation.
// Returns null on error (no previous sibling, configuration error).
//
DOCUMENT *
ABCLIENT::GetPrevSibling(DOCUMENT *doc)
{
	DOCUMENT	*parent, *sibling, *nextsib;


	DbgFunc("ABCLIENT::GetPrevSibling: " << doc << endl);


	if ((parent = GetParent(doc))  ==  NULL) {
		DbgHigh("ABCLIENT::GetPrevSibling: no parent: " << doc <<endl);
		return(NULL);
	}

	if ((sibling = GetFirstChild(parent))  ==  NULL) {
		DbgHigh("ABCLIENT::GetPrevSibling: parent has no children: "
					<< parent << endl);
		delete(parent);
		return(NULL);
	}

	delete(parent);


	// If doc is first child of its parent, it has no previous sibling.
	//
	if (sibling->Id() == doc->Id()) {
		DbgHigh("ABCLIENT::GetPrevSibling: no previous siblings\n");
		delete(sibling);
		return(NULL);
	}


	// Scan list of siblings from first to last looking for the one
	// whose next sibling is 'doc'.
	//
	while (sibling->SiblingId() != doc->Id()) {

		if ((nextsib = GetNextSibling(sibling))  ==  NULL) {
			DbgHigh("ABCLIENT::GetPrevSibling: no sibling: "
				<< sibling << endl);
			delete(sibling);
			return(NULL);
		}

		delete(sibling);
		sibling = nextsib;
	}

	return(sibling);
}

BOOKCACHE::BOOKCACHE(ABCLIENT *ab)
{
	struct rlimit	numfiles;


	DbgFunc("BOOKCACHE::BOOKCACHE\n");

	first_book   = NULL;
	mru_book     = NULL;
	curr_open   = 0;
	access_count = 0;

	answerbook = ab;


	// Determine how many books we can safely open before
	// we run out of file descriptors.
	//
	// Note that each open book uses two file descriptors.
	// This is specific to the implementation of ndbm.
	//
	// XXX	This should be done dynamically based on number
	// 	of descriptors currently available, but I don't know
	//	how to get that information.
	//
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

// Find book in book cache.
//
BOOK *
BOOKCACHE::LookUp(STRING &bookid)
{
	BOOK	*book;


	DbgFunc("BOOKCACHE::LookUp: " << bookid << endl);


	// See if the most recently accessed book is the one
	// we're looking for.
	//
	if (mru_book != NULL  &&  bookid == mru_book->BookId()) {
		DbgLow("BOOKCACHE::LookUp: direct hit on " << bookid << endl);
		assert(mru_book->IsOpen());
		return(mru_book);
	}


	// Scan cache list for book.
	// List is sorted in alphabetical order to speed searches.
	//
	for (book = first_book; book != NULL; book = book->Next())
		if (bookid <= book->BookId())
			break;


	// If book was not in cache, add it then redo the lookup.
	//
	if (book == NULL  ||  bookid != book->BookId()) {

		DbgLow("BOOKCACHE::LookUp: not in cache: " << bookid << endl);

		if (Add(bookid) != STATUS_OK)
			return(NULL);
		else
			return(LookUp(bookid));
	}

	assert(bookid == book->BookId());


	// If book is not open, open it.
	//
	if ( ! book->IsOpen()  &&  OpenBook(book) != STATUS_OK)
		return(NULL);


	// Remember this is the most recently used book,
	// and set its timestamp.
	//
	mru_book = book;
	book->timestamp = ++access_count;

	return(book);
}

// Add book to book cache.
//
STATUS
BOOKCACHE::Add(STRING &bookid)
{
	BOOK		*book;
	BOOKINFO	*info;
	BOOK		*next;
	STRING		language;


	assert(bookid != NULL_STRING);
	DbgFunc("BOOKCACHE::Add: " << bookid << endl);


	// Ask bookfinder to find book for us.
	//
	if ((info = answerbook->GetBookConfigInfo(bookid))  ==  NULL) {
		//XXX config error
		DbgHigh("BOOKCACHE::Add: can't find " << bookid << endl);
		return(STATUS_FAILED);
	}


	// Allocate new book.
	// If current language is something other than English,
	// see if book is available in that language.
	//
	language = answerbook->GetPrimaryLanguage();

	if (language != NULL_STRING	&&
	    language != "C"		&&
	    BOOK::Exists(info, language)) {
		book = new BOOK(info, language);
	} else {
		book = new BOOK(info);
	}

	if (book == NULL) {
		//XXX system error
		DbgHigh("BOOKCACHE::Add: out of memory\n");
		return(STATUS_FAILED);
	}


	// Initialize book.
	// Make sure book exists, is valid, etc.
	//
	if (book->Init()) {
		//XXX system error
		DbgHigh("BOOKCACHE::Add: can't initialize " << bookid << endl);
		delete(book);
		return(STATUS_FAILED);
	}


	// Add book to our book list.
	// Keep list sorted in alphabetical order to speed searches.
	//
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


	// Avoid having too many books open at once.
	// Otherwise we run into problems with not enough
	// file descriptors.
	//
	if (curr_open == max_open) {

		BOOK	*lru = NULL;
		BOOK	*next;


		// Find the least recently used (open) book
		// and close it.
		//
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


	// Open book.
	//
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

	// Close and delete all books.
	//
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
