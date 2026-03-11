#ident "@(#)book.cc	1.26 92/01/13 Copyright 1989-1991 Sun Microsystems, Inc."

#include <doc/book.h>
#include <doc/bookfinder.h>
#include <doc/document.h>


const float	BOOK_VERSION = 1.0;

STRING		BOOK_INFO_KEY("_CDB_INFO_");
STRING		INFO_BOOKID("CID");
STRING		INFO_VERSION("VER");
STRING		INFO_INFO("INFO");

#ifdef	SVR4
char	_book_keybuf[DB_MAXRECSZ];
char	_book_recbuf[DB_MAXRECSZ];

char   *BOOK::keybuf = _book_keybuf;
char   *BOOK::recbuf = _book_recbuf;
#endif

BOOK::BOOK(STRING &path) : is_inited(BOOL_FALSE)
{
	DbgFunc("BOOK constructor: " << path << endl);

	db = new DATABASE(path);
	bookpath = path;
	version  = 0;
}

BOOK::BOOK(BOOKINFO *bookinfo, STRING &language) : is_inited(BOOL_FALSE)
{
	DbgFunc("BOOK constructor: " << *bookinfo << endl);

	bookid   = bookinfo->BookId();
	bookpath = bookinfo->BookPath();
	docpath  = bookinfo->DocPath();

	if (language != NULL_STRING  &&  language != "C") {
		bookpath += "/locale/" + language;
		docpath  += "/locale/" + language;
	}

	bookpath += "/" + bookid;
	docpath  += "/" + bookid;

	db = new DATABASE(bookpath);

	version = 0;
}

int
BOOK::Init()
{
	DOCUMENT	*infodoc;

	DbgFunc("BOOK Init\n");


	if (IsInited())
		return(0);

	/*
	 * See if book database exists.
	 */
	if (db == NULL  ||  ! db->Exists()) {
		DbgHigh("BOOK Init: database '"
			<< bookpath << "' doesn't exist\n");
		return(-1);
	}

	/*
	 * Open book.
	 */
	if (db->Open(O_RDONLY, 0)  !=  0) {
		DbgHigh("BOOK Init: can't open book\n");
		return(-1);
	}

	
	/*
	 * Read the special record containing this book's info.
	 */
	is_inited = BOOL_TRUE;		//XXX GetDocById assumes IsInited
	if ((infodoc = GetDocById(BOOK_INFO_KEY))  ==  NULL) {
		DbgHigh("BOOK Init: can't get info record\n");
		return(-1);
	}
	is_inited = BOOL_FALSE;		//XXX GetDocById assumes IsInited


	/*
	 * Check book version info.
	 */
	version = atof(infodoc->Attr(INFO_VERSION));
	if (version != BOOK_VERSION) {
		DbgHigh("BOOK Init: invalid version\n");
		return(-1);
	}


	/*
	 * Get book id from info record.
	 * If book id is already set (in constructor),
	 * verify that this is the book	we think it is by comparing book id's.
	 */
	if (bookid == NULL_STRING) {

		if ((bookid  = infodoc->Attr(INFO_BOOKID))  ==  NULL_STRING) {
			DbgHigh("BOOK Init: bad info record\n");
			return(-1);
		}

	} else if (bookid != infodoc->Attr(INFO_BOOKID)) {
		//XXX config error -non fatal
		DbgHigh("BOOK Init: " << bookid << " != "
			<< infodoc->Attr(INFO_BOOKID) << endl);
		return(-1);
	}


	/*
	 * Get misc info string from info record
	 */
	info    = infodoc->Attr(INFO_INFO);

	db->Close();
	is_inited = BOOL_TRUE;

	return(0);
}

int
BOOK::Exists(BOOKINFO *bookinfo, STRING &language)
{
	STRING	bookpath;


	assert(bookinfo != NULL);
	DbgFunc("BOOK::Exists: " << *bookinfo << endl);


	bookpath = bookinfo->BookPath();

	if (language != NULL_STRING  &&  language != "C")
		bookpath += "/locale/" + language;

	bookpath += "/" + bookinfo->BookId();


	return(DATABASE::Exists(bookpath));
}

int
BOOK::Create(STRING &bookid, STRING &info)
{
	DOCUMENT	*infodoc;
	ATTRLIST	infoattr;
	char		versionbuf[10];

	DbgFunc("BOOK Create: " << bookid << " (" << info << ")\n");


	if (bookid == NULL_STRING) {
		DbgHigh("BOOK Create: null bookid\n");
		return(-1);
	}

	if (db->Exists()) {
		DbgHigh("BOOK Create: book already exists\n");
		return(-1);
	}

	if (db->Open(O_RDWR|O_CREAT, 0644)  !=  0) {  //XXX get mode from umask
		DbgHigh("BOOK Create: 'open' failed\n");
		return(-1);
	}

	
	infoattr[DOC_ID]      = BOOK_INFO_KEY;
	infoattr[INFO_BOOKID] = bookid;
	infoattr[INFO_INFO]   = info;

	sprintf(versionbuf, "%1.1f", BOOK_VERSION);
	infoattr[INFO_VERSION] = versionbuf;

	if ((infodoc = new DOCUMENT(infoattr))  ==  NULL) {
		DbgHigh("BOOK Create: out of memory\n");
		db->Remove();	// delete book database
		return(-1);
	}

	is_inited = BOOL_TRUE;		//XXX AddDoc assumes IsInited
	if (AddDoc(infodoc) != 0) {
		DbgHigh("BOOK Create: can't create info record\n");
		db->Remove();	// delete book database
		return(-1);
	}
	is_inited = BOOL_FALSE;		//XXX AddDoc assumes IsInited

	db->Close();

	if (Init() == 0) {
		return(0);
	} else {
		db->Remove();	// delete book database
		return(-1);
	}
}

int
BOOK::IsValid()
{
	cerr << "BOOK IsValid: not yet implemented\n";
	return(1);
}

/*
 * Retrieve document by document id.
 *
 * Returns new document.  Caller is responsible for deallocation.
 * Returns null on error (can't find record, etc.).
 */
DOCUMENT *
BOOK::GetDocById(STRING &docid)
{
	DOCUMENT	*doc;

	if (docid == NULL_STRING)
		return(NULL);
	
	assert(IsInited());
	DbgFunc("BOOK GetDocById: " << docid << endl);

	if ((doc = CvtRecToDoc(db->Find(CvtStringToKey(docid))))  !=  NULL)
		doc->book = this;
	return(doc);
}

/*
 * Retrieve "first" document from the book.
 * Documents are retrieved in no particular order.
 *
 * Returns new document.  Caller is responsible for deallocation.
 * Returns null on error (no docs in book, etc.).
 */
DOCUMENT *
BOOK::GetFirstDoc()
{
	DOCUMENT	*doc;

	assert(IsInited());

	if ((doc = CvtRecToDoc(db->Find(db->FirstKey())))  !=  NULL)
		doc->book = this;
	return(doc);
}

/*
 * Retrieve "next" document from the book.
 * Documents are retrieved in no particular order.
 *
 * Returns new document.  Caller is responsible for deallocation.
 * Returns null on error (no docs in book, etc.).
 */
DOCUMENT *
BOOK::GetNextDoc()
{
	DOCUMENT	*doc;

	assert(IsInited());

	if ((doc = CvtRecToDoc(db->Find(db->NextKey())))  !=  NULL)
		doc->book = this;
	return(doc);
}

int
BOOK::AddDoc(DOCUMENT *doc)
{
	DOCUMENT	*verify;

	assert(IsInited());

	if (DocIsPresent(doc->Id())) {
		cerr << "BOOK::AddDoc: duplicate entry: " << doc->Id() << endl;
		return(-1);
	}


	/*
	 * Convert record to machine independent format,
	 * then add to this book's database.
	 */
	if (db->Insert(CvtStringToKey(doc->Id()), CvtDocToRec(doc))  !=  0) {
		cerr	<< "BOOK::AddDoc: dbm error: can't add "
			<< doc->Id() << endl;
		return(-1);
	}


	/*
	 * Verify that record was added correctly.
	 */
	if ((verify = GetDocById(doc->Id()))  ==  NULL) {
		cerr << "BOOK::AddDoc: can't verify " << doc->Id() << endl;
		return(-1);
	}

	if ( ! doc->Equal(verify)) {
		cerr	<< "BOOK::AddDoc: verify failed for "
			<< doc->Id() << endl;
		delete(verify);
		return(-1);
	}

	delete(verify);
	return(0);
}

int
BOOK::ReplaceDoc(DOCUMENT *doc)
{
	DOCUMENT	*verify;

	assert(IsInited());

	/*
	 * Convert record to machine independent format,
	 * then add to this book's database.
	 * If document with same doc id already exists, it is replaced.
	 */
	if (db->Replace(CvtStringToKey(doc->Id()), CvtDocToRec(doc))  !=  0) {
		cerr << "BOOK::ReplaceDoc: dbm error: can't replace "
			<< doc->Id() << endl;
		return(-1);
	}


	/*
	 * Verify that record was added correctly.
	 */
	if ((verify = GetDocById(doc->Id()))  ==  NULL) {
		cerr	<< "BOOK::ReplaceDoc: can't verify "
			<< doc->Id() << endl;
		return(-1);
	}

	if ( ! doc->Equal(verify)) {
		cerr	<< "BOOK::ReplaceDoc: verify failed for "
			<< doc->Id() << endl;
		delete(verify);
		return(-1);
	}

	delete(verify);
	return(0);
}

int
BOOK::DeleteDoc(STRING &docid)
{
	assert(IsInited());
	return(db->Delete(CvtStringToKey(docid)));
}

int
BOOK::DocIsPresent(STRING &docid)
{
	datum		record;		// raw database record

	assert(IsInited());

	record = db->Find(CvtStringToKey(docid));

	return(record.dptr != NULL);
}

datum
BOOK::CvtStringToKey(STRING &s)
{
	XDR	xdrs;
	datum	key;

	if (s == NULL_STRING) {
		DbgHigh("BOOK CvtStringToKey: null string\n");
		key.dptr  = NULL;
		key.dsize = 0;
		return(key);
	}

	xdrmem_create(&xdrs, keybuf, DB_MAXRECSZ, XDR_ENCODE);

	if ( ! xdr_STRING(&xdrs, &s)) {
		DbgHigh("BOOK CvtStringToKey: xdr conversion failed\n");
		key.dptr  = NULL;
		key.dsize = 0;
		return(key);
	}


	key.dptr  = keybuf;
	key.dsize = xdr_getpos(&xdrs);	//XXX - does this really work?

	xdr_destroy(&xdrs);	//XXX necessary?

	DbgFunc("BOOK CvtStringToKey: " << s << "(" << key.dsize << ")\n");
	return(key);
}

datum
BOOK::CvtDocToRec(DOCUMENT *doc)
{
	XDR		xdrs;
	datum		rec;


	if (doc == NULL) {
		DbgHigh("BOOK CvtDocToRec: null document\n");
		rec.dptr  = NULL;
		rec.dsize = 0;
		return(rec);
	}


	xdrmem_create(&xdrs, recbuf, DB_MAXRECSZ, XDR_ENCODE);

	if ( ! xdr_ATTRLIST(&xdrs, &doc->attr)) {
		DbgHigh("BOOK CvtDocToRec: xdr conversion failed\n");
		rec.dptr  = NULL;
		rec.dsize = 0;
		return(rec);
	}


	rec.dptr  = recbuf;
	rec.dsize = xdr_getpos(&xdrs);	//XXX - does this really work?

	xdr_destroy(&xdrs);	//XXX necessary?

	DbgFunc("BOOK CvtDocToRec: " << doc->Id()
			<<  "(" << rec.dsize << ")\n");
	return(rec);
}

DOCUMENT *
BOOK::CvtRecToDoc(datum rec)
{
	ATTRLIST	alist;		// doc's attribute list
	XDR		xdrs;		// XDR stream used in conversion


	if (rec.dptr == NULL) {		// no record to convert
		DbgHigh("BOOK CvtRecToDoc: empty record\n");
		return(NULL);
	}

	assert((rec.dsize & 0x3) == 0);	// xdrmem_create expects longword align
	xdrmem_create(&xdrs, rec.dptr, rec.dsize, XDR_DECODE);

	if ( ! xdr_ATTRLIST(&xdrs, &alist)) {
		DbgHigh("BOOK CvtRecToDoc: failed to cvt attr list\n");
		return(NULL);
	}

	xdr_destroy(&xdrs);	//XXX necessary?

	DbgFunc("BOOK CvtRecToDoc\n");
	return( new DOCUMENT(alist) );
}

ostream &
operator << (ostream &ostr, BOOK &book)
{
	return(ostr
		<< "book id:	"	<< book.bookid		<< endl
		<< "book path:	"	<< book.bookpath	<< endl
		<< "doc path:	"	<< book.docpath		<< endl
		<< "info:	"	<< book.info		<< endl
		<< "version:	"	<< book.version		<< endl
		);
}
