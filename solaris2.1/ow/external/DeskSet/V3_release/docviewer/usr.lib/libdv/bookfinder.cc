#ident "@(#)bookfinder.cc	1.22 91/11/19 Copyright 1990 Sun Microsystems, Inc."


#include <doc/bookfinder.h>
#include <doc/toklist.h>
#include <libc.h>
#include <rpcsvc/ypclnt.h>
#include <rpcsvc/yp_prot.h>
#include <ctype.h>


STRING	YP_BOOKINFO_MAP = "bookinfo.byname";	// bookinfo YP map
STRING	USERFILE         = "/.bookinfo";	// $HOME/.bookinfo
STRING	SYSFILE         = "/etc/bookinfo";	// /etc/bookinfo
STRING	BOOKINFO_ENV    = "BOOKINFO";		// bookinfo environ. variable


extern	"C" {
	int	usingypmap(char **, char *);
};

#ifndef	SVR4
//XXX not properly declared in <rpcsvc/ypclnt.h>
typedef int (*YPALLCALLBACK)(...);
#endif

BOOKFINDER::BOOKFINDER()
{
	DbgFunc("BOOKFINDER::BOOKFINDER\n");

	ypdomain = NULL_STRING;
	envfp = userfp = sysfp = NULL;

	booklist = NULL;

	is_inited = BOOL_FALSE;
}

BOOKFINDER::~BOOKFINDER()
{
	DbgFunc("BOOKFINDER::~BOOKFINDER\n");

	if (envfp)
		fclose(envfp);
	if (userfp)
		fclose(userfp);
	if (sysfp)
		fclose(sysfp);

	if (booklist)
		delete(booklist);
}

/*
 * Initialize book finder service.
 * Find book files, YP maps, etc.
 */
STATUS
BOOKFINDER::Init()
{
	char	*domain;
	STRING	userfile;
	STRING	envfile;


	if (IsInited())
		return(STATUS_OK);


	DbgFunc("BOOKFINDER::Init\n");


	/*
	 * Open book file specified in environment variable $BOOKINFO
	 */
	if ((envfile = getenv(BOOKINFO_ENV))  !=  NULL_STRING  &&
	    (envfp = fopen(envfile, "r"))     !=  NULL) {
		DbgMed("BOOKFINDER Init: using " << envfile << endl);
	}


	/*
	 * Open per-user book file.
	 */
	userfile  = getenv("HOME") + USERFILE;
	if (getenv("HOME")                  !=  NULL  &&
	   (userfp = fopen(userfile, "r"))  !=  NULL) {
		DbgMed("BOOKFINDER Init: using " << userfile << endl);
	}


	/*
	 * Open local (per-system) book file.
	 */
	if ((sysfp = fopen(SYSFILE, "r"))  !=  NULL) {
		DbgMed("BOOKFINDER Init: using " << SYSFILE << endl);
	}


	/*
	 * See of bookinfo YP map exists.
	 * (Gets default YP domain as a side effect).
	 */
	if (usingypmap(&domain, YP_BOOKINFO_MAP)) {
		ypdomain = domain;
		DbgMed("BOOKFINDER Init: YP domain is " << ypdomain << endl);
	} else {
		DbgHigh("BOOKFINDER Init: no bookinfo YP map" << endl);
	}


	if (envfp==NULL && userfp==NULL && sysfp==NULL && ypdomain==NULL_STRING)
		return(STATUS_FAILED);
	else {
		is_inited = BOOL_TRUE;
		return(STATUS_OK);
	}
}

/*
 * Get book info by name.
 * Searches "search path" for book.
 * Search path is defined as:
 *	~/.bookinfo
 *	/etc/bookinfo
 *	"bookinfo.byname" YP map
 * and is searched in that order.
 * Uses first occurence of book it finds.
 *
 * Returns static BOOKINFO object that is overwritten on subsequent calls.
 * Returns NULL on failure.
 */
BOOKINFO *
BOOKFINDER::GetInfoByName(STRING &name)
{
	BOOKINFO	*info;

	assert(IsInited());
	DbgFunc("BOOKFINDER::GetInfoByName: " << name << endl);


	if (name == NULL_STRING)
		return(NULL);

	/*
	 * Search bookinfo files/maps in this order:
	 *	1) environment file
	 *	2) personal file
	 *	3) system file
	 *	4) NIS map
	 */
	if ((info = GetFileMatch(name, envfp))   ==  NULL  &&
	    (info = GetFileMatch(name, userfp))  ==  NULL  &&
	    (info = GetFileMatch(name, sysfp))   ==  NULL  &&
	    (info = GetYPMatch(name))            ==  NULL) {
		DbgMed("BOOKFINDER::GetInfoByName: no info: " << name << endl);
		return(NULL);
	}


	/*
	 * Expand any environment variables that may be embedded
	 * in the bookinfo field.
	 */
	if (info->Expand() != STATUS_OK) {
		DbgHigh("BOOKFINDER::GetInfoByName: can't expand "
			<< name << endl);
		return(NULL);
	}


	return(info);
}

BOOKINFO *
BOOKFINDER::GetFileMatch(STRING &name, FILE *fp)
{
	BOOKINFO	*info;


	assert(IsInited());
	DbgFunc("BOOKFINDER::GetFileMatch: " << name << endl);


	/*
	 * Scan file for matching entry.
	 */
	for (info = GetFileFirst(fp); info != NULL; info = GetFileNext(fp))
		if (info->BookId() == name)
			break;


	if (info == NULL)
		return(NULL);


	DbgMed("BOOKFINDER GetFileMatch: found " << *info << endl);
	return(info);
}

BOOKINFO *
BOOKFINDER::GetYPMatch(STRING &name)
{
	BOOKINFO	*info = NULL;
	char	*infobuf;
	int	infobuflen;
	int	status;


	assert(IsInited());
	DbgFunc("BOOKFINDER::GetYPMatch: " << name << endl);


	if (ypdomain == NULL_STRING)
		return(NULL);


	status = yp_match(ypdomain, YP_BOOKINFO_MAP,
		name, strlen(name), &infobuf, &infobuflen);

	if (status) {
		DbgHigh("BOOKFINDER GetYPMatch: can't get "
			<< name << " (status = " << status << ")" << endl);
		return(NULL);

	}


	if (infobuf) {
		info = ParseBookInfo(infobuf);
		delete(infobuf);	// malloc'd by 'yp_match'
	}

	if (info == NULL  ||  info->BookId() != name) {

		DbgHigh("BOOKFINDER GetYPMatch: invalid info for "
			<< name << endl);
		return(NULL);

	} else {

		DbgMed("BOOKFINDER GetYPMatch: " << *info << endl);
		return(info);
	}
}

/*
 * Get bookid of "first" book in bookinfo.
 * Returns bookid, or NULL if no books.
 */
STRING &
BOOKFINDER::GetFirstBook()
{
	DbgFunc("BOOKFINDER::GetFirstBook\n");
	assert(IsInited());


	/*
	 * Generate a new book list.
	 * If there's already a book list, delete it first.
	 * This is handy for catching bookinfo updates during
	 * an extended application session.
	 */
	if (booklist != NULL)
		delete(booklist);

	if ((booklist = new BOOKLIST(this))  ==  NULL  ||
	     booklist->Init()  !=  STATUS_OK) {
		DbgHigh("BOOKFINDER::GetFirstBook: no books\n");
		booklist = NULL;
		return(NULL_STRING);
	}


	/*
	 * Return bookid of first book.
	 */
	return(booklist->GetFirstBook());
}

/*
 * Get bookid of "next" book in bookinfo.
 * Returns bookid, or if no more books deletes book list and returns NULL.
 */
STRING &
BOOKFINDER::GetNextBook()
{
	DbgFunc("BOOKFINDER::GetNextBook\n");
	assert(IsInited());
	assert(booklist != NULL);


	/*
	 * Return bookid of next book.
	 */
	return(booklist->GetNextBook());
}

/*
 * Get next info entry from file.
 * If rewind_flag is TRUE, start at the beginning of the file,
 * else pick up where we left off.
 *
 * Returns NULL if no more entries.
 */
BOOKINFO *
BOOKFINDER::GetFileNext(FILE *fp, BOOL rewind_flag)
{
	BOOKINFO	*info;
#define	INFOBUFLEN	1024
	char		infobuf[INFOBUFLEN];
	int		len;


	assert(IsInited());
	DbgFunc("BOOKFINDER::GetFileNext\n");


	if (fp == NULL)
		return(NULL);


	if (rewind_flag)
		rewind(fp);	// start at the beginning

	/*
	 * Return next valid info entry (line) from file.
	 */
	while (fgets(infobuf, INFOBUFLEN, fp)  !=  NULL) {
		
		/*
		 * 'fgets()' leaves newline - strip it off.
		 */
		len = strlen(infobuf);
		if (infobuf[len-1] == '\n')
			infobuf[len-1] = '\0';

		/*
		 * Skip comment lines (lines beginning with '#').
		 */
		if (*infobuf == '#')
			continue;

		/*
		 * Parse info.  See if it's valid.
		 */
		if ((info = ParseBookInfo(infobuf))  ==  NULL)
			continue;

		DbgMed("BOOKFINDER GetFileNext: got "
			<< *info << endl);
		return(info);
	}

	return(NULL);
}

/*
 * Constructor for book list.
 */
BOOKLIST::BOOKLIST(BOOKFINDER *finder)
{
	DbgFunc("BOOKLIST::BOOKLIST" << endl);
	assert(finder != NULL);

	bookfinder = finder;

	booklist = NULL;
	numbooks = 0;
	nextbook = 0;

	is_inited = BOOL_FALSE;
}

BOOKLIST::~BOOKLIST()
{
	DbgFunc("BOOKLIST::~BOOKLIST" << endl);
}

/*
 * Generate list of all books known to 'bookfinder'.
 */
STATUS
BOOKLIST::Init()
{
	BOOKINFO		*info;
	struct ypall_callback	callback;


	DbgFunc("BOOKLIST::Init" << endl);
	if (IsInited())
		return(STATUS_OK);


	/*
	 * Create list.
	 * XXX - would be nice if we didn't rely on a fixed-length array.
	 */
	if ((booklist = new STRING[MAXBOOKS])  ==  NULL) {
		DbgHigh("BOOKLIST::Init: out of memory\n");
		return(STATUS_FAILED);
	}


	/*
	 * Fill in book list.
	 */
	for (info  = bookfinder->GetFileFirst(bookfinder->envfp);
	     info != NULL;
	     info  = bookfinder->GetFileNext(bookfinder->envfp))
		AddBook(info->BookId());

	for (info  = bookfinder->GetFileFirst(bookfinder->userfp);
	     info != NULL;
	     info  = bookfinder->GetFileNext(bookfinder->userfp))
		AddBook(info->BookId());

	for (info  = bookfinder->GetFileFirst(bookfinder->sysfp);
	     info != NULL;
	     info  = bookfinder->GetFileNext(bookfinder->sysfp))
		AddBook(info->BookId());

	if (bookfinder->ypdomain != NULL_STRING) {
#ifndef	SVR4
		callback.foreach = (YPALLCALLBACK)YPAddBookToList;
#else
		callback.foreach = (int (*)()) YPAddBookToList;
#endif
		callback.data    = (char *)this;
		yp_all(bookfinder->ypdomain, YP_BOOKINFO_MAP, &callback);
	}


	is_inited = BOOL_TRUE;
	return(STATUS_OK);
}

/*
 * Utility routine for adding a book (bookid) to the book list.
 * Rejects duplicate entries in list.
 */
void
BOOKLIST::AddBook(STRING &bookid)
{
	DbgFunc("BOOKLIST::AddBook: " << bookid << endl);
	assert(booklist != NULL);

	if (numbooks >= MAXBOOKS)
		return;
	if (bookid == NULL_STRING)
		return;

	/*
	 * Avoid duplicate entries in list.
	 */
	for (int i = 0; i < numbooks; i++)
		if (booklist[i] == bookid)
			return;

	/*
	 * Add book to list.
	 */
	booklist[numbooks++] = bookid;
}

/*
 * Get bookid of "first" book in bookinfo.
 * Returns bookid, or NULL if no books.
 */
STRING &
BOOKLIST::GetFirstBook()
{
	DbgFunc("BOOKLIST::GetFirstBook\n");
	assert(IsInited());

	nextbook = 0;
	return(GetNextBook());
}

/*
 * Get bookid of "next" book in bookinfo.
 * Returns bookid, or NULL if no books.
 */
STRING &
BOOKLIST::GetNextBook()
{
	DbgFunc("BOOKLIST::GetNextBook\n");
	assert(IsInited());
	assert(booklist != NULL);


	if (nextbook >= numbooks) {
		DbgMed("BOOKLIST::GetNextBook: no more books\n");
		return(NULL_STRING);
	} else {
		DbgMed("BOOKLIST::GetNextBook: "
			<< booklist[nextbook] << endl);
		return(booklist[nextbook++]);
	}
}

/*
 * Callback for 'yp_all()' for adding book ids to booklist.
 * Called once for each entry in the NIS bookinfo map.
 * Assumes 'data' parameter is the current BOOKLIST object.
 * Returns 0 if it wants more entries, otherwise returns 1.
 */
int
YPAddBookToList(int instatus, char *key, int keylen,
		char *val, int vallen, char *data)
{
	BOOKLIST	*list = (BOOKLIST *)data;
	STRING		keystring;


	assert(list != NULL);
	DbgHigh("YPAddBookToList: " << key << endl);


	switch (instatus) {
	case YP_TRUE:		// ok
		break;
	case YP_NOMORE:		// no more book entries in map
		return(1);
	default:
		DbgHigh("YPAddBookToList: bad instatus: " << instatus << endl);
		return(1);	//XXX should we try to continue???
	}


	if (key == NULL  ||  val == NULL)
		return(0);

	/*
	 * Null-terminate key and value (yp_all doesn't do this for us).
	 */
	val[vallen] = '\0';
	key[keylen] = '\0';


	/*
	 * Parse value to see if it's a valid bookinfo entry.
	 */
	if (ParseBookInfo(val) == NULL)
		return(NULL);


	/*
	 * Add key (bookid) to booklist.
	 */
	list->AddBook(keystring=key);

	return(0);
}

/*
 * Returns pointer to static BOOKINFO that is overwritten on subsequent calls.
 * Returns NULL on failure.
 *
 * BOOKINFO format:	bookid:bookpath:docpath:searchlist:title
 *
 * Note that if 'docpath' is not specified, its value defaults
 * to that of 'bookpath'.
 */
BOOKINFO *
ParseBookInfo(char *infobuf)
{
	STRING		tmp = infobuf;
	TOKLIST		list(tmp, ':');
	static BOOKINFO	info;


	assert(infobuf != NULL);
	DbgFunc("ParseBookInfo: " << infobuf << endl);


	if ((info.book_id     = list.First())  ==  NULL_STRING  ||
	    (info.bookpath    = list.Next())   ==  NULL_STRING  ||
	    (info.docpath     = list.Next())   ==  NULL_STRING  ||
	    (info.search_list = list.Next())   ==  NULL_STRING  ||
	    (info.title       = list.Next())   ==  NULL_STRING	 )	{
		DbgFunc("ParseBookInfo: syntax error: " << infobuf << endl);
		return(NULL);
	}
#ifdef	MC
	if ((info.book_type   = list.Next())   ==  NULL  ||
	    (info.bookmark_file = list.Next()) ==  NULL) {
		DbgFunc("ParseBookInfo: syntax error - MCS: " << infobuf << endl);
		info.bookmark_file = "";
		info.book_type = "";
	}
#endif	MC

	if (info.book_id == "")
		return(NULL);

	if (info.bookpath == "")
		info.bookpath = NULL;
	if (info.docpath == ""  ||  info.docpath == NULL_STRING)
		info.docpath = info.bookpath;
	if (info.search_list == "")
		info.search_list = NULL;
	if (info.title == "")
		info.title = NULL;
#ifdef	MC
	if (info.bookmark_file == "")
		info.bookmark_file = NULL;
	
	if (info.book_type == "collection")
		info.is_collection = BOOL_TRUE;
	else
		info.is_collection = BOOL_FALSE;
#endif	MC

	DbgMed("ParseBookInfo: " << info);
	return(&info);
}

/*
 * Expand any environment variables embedded
 * in bookinfo fields (except for book_id field).
 */
STATUS
BOOKINFO::Expand()
{
	STATUS		Expand(STRING &);

	DbgFunc("BOOKINFO::Expand" << endl);

	if (Expand(bookpath)    != STATUS_OK  ||
	    Expand(docpath)     != STATUS_OK  ||
	    Expand(search_list) != STATUS_OK  ||
	    Expand(title)       != STATUS_OK)
		return(STATUS_FAILED);

	return(STATUS_OK);
}

STATUS
Expand(STRING &s)
{
	STRING	prevar, postvar, var, value;
	char	*dollar, *v;
#define	isvarchar(c) (isalnum(c) || (c) == '_')


	DbgFunc("Expand: " << s << endl);
	if (s == NULL_STRING)
		return(STATUS_OK);


	prevar = (char *)s;	// make a copy of the string


	/*
	 * Is there a variable embedded in this string?
	 */
	if ((dollar = strchr(prevar, '$'))  ==  NULL)
		return(STATUS_OK);

	*dollar = '\0';
	var = dollar + 1;


	/*
	 * Find the end of the variable name.
	 */
	for (v = var; *v && isvarchar(*v); v++)
		;

	if (*v != '\0') {
		postvar = v;
		*v = '\0';
	}


	/*
	 * Expand the variable.
	 */
	if ((value = getenv(var))  ==  NULL_STRING) {
		cerr	<< "bookinfo: bookinfo variable '$"
			<< var
			<< "' not set"
			<< endl;
		return(STATUS_FAILED);
	}


	s = prevar + value + postvar;
	DbgMed("Expand: expanded to " << s << endl);


	/*
	 * Call ourselves recursively in case there are multiple
	 * variables in this string.
	 */
	return(Expand(s));
}

ostream &
operator << (ostream &ostr, BOOKINFO &info)
{
	return(ostr	<< "book id="		<< info.BookId()
			<< ", title="		<< info.Title()
			<< ", bookpath="	<< info.BookPath()
			<< ", docpath="		<< info.DocPath()
			<< ", search list="	<< info.SearchList()
			<< endl);
}
