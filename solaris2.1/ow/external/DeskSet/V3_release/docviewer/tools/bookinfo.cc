#ident "@(#)bookinfo.cc	1.11 92/01/15 Copyright 1990 Sun Microsystems, Inc."

#include <doc/abclient.h>
#include <doc/bookfinder.h>
#include <doc/console.h>
#include <libc.h>
#include <sys/file.h>
#include <errno.h>
#include <locale.h>
#ifdef SVR4
#include <unistd.h>
#endif


#define FTLINT
#define FTHANSIC

extern "C" {
#include <ft/ftdefs.h>
}

// Create stubs for the search engine's index and extended filter mechanisms.
//
#define	FTADSMSG
#define	FTADSIOPN
#define	FTADSIUPD
#define	FTADSINDX

extern "C" {
#include <ft/ftads.h>
}


class	SEARCHER {

    private:

	/*
	 * Each thread of Ful/Text api processing requires a separate
	 * handle for tracking non-reentrant data structures.
	 */
	FTAPIH		api;

	/*
	 * Ful/Text interface data structures for subsequent calls
	 * to the Ful/Text api.
	 */
	FTFIG		config;
	FTBH		collection;
	FTCH		catalog;


	/*
	 * Only one active search is currently supported.
	 * The search is performd against all of the currently opened
	 * collections.
	 */
	FTSH		search;

	STRING		collname;	// collection name
	STRING		book;		// book to which collection belongs
	BOOL		is_inited;	// has 'Init()' been called?

	STATUS		SearchError(STRING &reason);


    public:

	SEARCHER(STRING &bookid);
	~SEARCHER();

	/*
	 * Initialize searcher with list of collections
	 * that we'll be searching.
	 */
	STATUS		Init();
	BOOL		IsInited()		{ return(is_inited); }

	STATUS		Open(STRING &);
	STATUS		DoSearch(STRING &query);
};


STATUS	PrintField(STRING &bookid, STRING &field);
STATUS	ListBooks();
STATUS	ListLangs();
STATUS	CheckBook(STRING &bookid);
STATUS	CheckAllBooks();
STATUS	CheckTocPath(STRING &bookid, STRING &path);
STATUS	CheckPSPath(STRING &bookid, STRING &path);
STATUS	CheckSearchPath(STRING &bookid, STRING &path);
STRING	&GetLanguageDisplayName(STRING &abbrev);
void	Usage();

ABCLIENT	*answerbook;

BOOL	docheck    = BOOL_FALSE;
BOOL	listbooks  = BOOL_FALSE;
BOOL	listlangs  = BOOL_FALSE;
BOOL	printfield = BOOL_FALSE;

STRING	pgmname;
CONSOLE	console;
int	debug = 0;
int	verbose = 0;


main(int argc, char **argv)
{
	STRING		bookid;
	STATUS		status;
	STRING		fieldname;
	STRING		answerbook_id;
	char		*slash;
	int		c;
	extern char    *optarg;
	extern int	optind;

	
	if ((slash = strrchr(argv[0], '/'))  !=  NULL)
		pgmname = slash + 1;
	else
		pgmname = argv[0];


	// Set up for localization.
	//
	setlocale(LC_ALL, "");
	textdomain("bookinfo");


	console.Init(pgmname);


	while ((c = getopt (argc, argv, "a:cf:lvtx:")) != EOF) {

		switch (c) {
#ifdef	DEBUG
		case 'x':
			debug = atoi(optarg);
			break;
#endif
		case 'a':
			answerbook_id = optarg;
			break;
		case 'c':
			if (printfield || listbooks || listlangs)
				{ Usage(); exit(1); }
			docheck = BOOL_TRUE;
			break;
		case 'f':
			if (listbooks || docheck || listlangs)
				{ Usage(); exit(1); }
			printfield = BOOL_TRUE;
			fieldname = optarg;
			break;
		case 'l':
			if (printfield || docheck || listlangs)
				{ Usage(); exit(1); }
			listbooks = BOOL_TRUE;
			break;
		case 't':
			if (printfield || docheck || listbooks)
				{ Usage(); exit(1); }
			listlangs = BOOL_TRUE;
			break;
		case 'v':
			verbose = BOOL_TRUE;
			break;
		default:
			Usage();
			exit(1);
		}
	}

	if (answerbook_id == NULL_STRING) {
		Usage();
		exit(1);
	}

	/*
	 * Initialize book manager.
	 */
	if ((answerbook = new ABCLIENT())  ==  NULL) {
		console.Message(gettext("out of memory"));
		return(STATUS_FAILED);
	}


	if (answerbook->Init(answerbook_id) != STATUS_OK)
		exit(1);


	/*
	 * Do the Right Thing.
	 */
	if (listbooks) {
		if (optind != argc)	{ Usage(); exit(1); }
		status = ListBooks();

	} else if (listlangs) {
		if (optind != argc)	{ Usage(); exit(1); }
		status = ListLangs();

	} else if (printfield) {
		if (optind != argc-1)	{ Usage(); exit(1); }
		bookid = argv[optind];
		status = PrintField(bookid, fieldname);

	} else if (docheck) {
		if (optind == argc-1) {
			bookid = argv[optind];
			status = CheckBook(bookid);
		} else if (optind == argc) {
			status = CheckAllBooks();
		} else {
			Usage();
			exit(1);
		}

	} else {
		Usage();
		exit(1);
	}



	delete(answerbook);

	exit(status == STATUS_OK ? 0 : 1);
}

STATUS
PrintField(STRING &bookid, STRING &field)
{
	BOOKINFO	*info;
	STRING		value;


	if ((info = answerbook->GetBookConfigInfo(bookid))  ==  NULL) {
		console.Message(gettext(
		   "No entry for book '%s' in answerbook configuration file."),
		   (char *)bookid);
		return(STATUS_FAILED);
	}

	if (field == "tocpath")
		value = info->BookPath();
	else if (field == "pspath")
		value = info->DocPath();
	else if (field == "searchpath")
		value = info->SearchList();
	else if (field == "title")
		value = info->Title();
	else if (field == "id")
		value = info->BookId();
	else {
		Usage();
		return(STATUS_FAILED);
	}

	if (value != NULL_STRING)
		cout << value << endl;

	return(STATUS_OK);
}

STATUS
ListBooks()
{
	STRING	bookid;


	for (bookid  = answerbook->GetFirstBook();
	     bookid != NULL_STRING;
	     bookid  = answerbook->GetNextBook()) {
		cout << bookid << endl;
	}

	return(STATUS_OK);
}

STATUS
ListLangs()
{
	STRING	*language_list;
	STRING	*language;


	if ((language_list = answerbook->GetLanguageList())  ==  NULL) {
		return(STATUS_FAILED);
	}

	for (language = language_list; *language != NULL_STRING; language++) {
		cout << *language;
		if (verbose)
			cout	<< " ("
				<< GetLanguageDisplayName(*language)
				<< ")";
		cout << endl;
	}

	delete(language_list);	// we're responsible for deallocation

	return(STATUS_OK);
}

STATUS
CheckAllBooks()
{
	STRING	bookid;
	STATUS	status = STATUS_OK;


	for (bookid  = answerbook->GetFirstBook();
	     bookid != NULL_STRING;
	     bookid  = answerbook->GetNextBook()) {
		if (CheckBook(bookid) != STATUS_OK)
			status = STATUS_FAILED;
	}

	return(status);
}

STATUS
CheckBook(STRING &bookid)
{
	BOOKINFO	*info;
	STRING		path;


	if ((info = answerbook->GetBookConfigInfo(bookid))  ==  NULL) {
		console.Message(gettext(
		   "No entry for book '%s' in answerbook configuration file."),
		   (char *)bookid);
		return(STATUS_FAILED);
	}


	if (CheckTocPath(bookid, info->BookPath())       !=  STATUS_OK)
		return(STATUS_FAILED);

	if (CheckPSPath(bookid, info->DocPath())         !=  STATUS_OK)
		return(STATUS_FAILED);

	if (info->SearchList() != NULL_STRING  &&
	    info->SearchList() != ""    &&
	    CheckSearchPath(bookid, info->SearchList())  !=  STATUS_OK)
		return(STATUS_FAILED);


	return(STATUS_OK);
}

STATUS
CheckTocPath(STRING &bookid, STRING &tocpath)
{
	DOCUMENT	*doc;
	STRING		pathdotdir, pathdotpag;
	STRING		docid;


	pathdotdir = tocpath + "/" + bookid + ".dir";
	pathdotpag = tocpath + "/" + bookid + ".pag";


	/*
	 * Make sure the TOC database ndbm files (bookid.dir, bookid.pag)
	 * exist.
	 */
	if (access(pathdotdir, R_OK)  !=  0  ||
	    access(pathdotpag, R_OK)  !=  0) {
		STRING	tmp = tocpath + "/" + bookid + ".{dir,pag}";
		console.Perror(gettext("Can't access TOC database for book '%s':\n\t\t%s\n\tReason"),
			(char *) bookid, 
			(char *) tmp);
		return(STATUS_FAILED);
	}


	/*
	 * Do an LDA lookup as a minimal consistency check.
	 */
	docid = "<" + bookid + ">";
	if ((doc = answerbook->GetDocById(docid))  ==  NULL) {
		STRING	tmp = tocpath + "/" + bookid + ".{dir,pag}";
		console.Message(gettext("Can't access TOC database for book '%s':\n\t\t%s\n\tReason: database possibly corrupt?"),
			(char *) bookid, 
			(char *) tmp);
		return(STATUS_FAILED);
	}
	delete(doc);


	return(STATUS_OK);
}

STATUS
CheckPSPath(STRING &bookid, STRING &pspath)
{
	STRING	path;


	path = pspath + "/" + bookid;
	if (access(path, R_OK|X_OK)  !=  0) {
		console.Perror(gettext("Can't access PostScript directory for book '%s':\n\t\t%s\n\tReason"),
			(char *) bookid, 
			(char *) path);
		return(STATUS_FAILED);
	}

	return(STATUS_OK);
}

STATUS
CheckSearchPath(STRING &bookid, STRING &searchpath)
{
	SEARCHER	*searcher;
	STRING		query;

	if ((searcher = new SEARCHER(bookid))  ==  NULL) {
		console.Message(gettext("out of memory"));
		return(STATUS_FAILED);
	}


	if (searcher->Init() != STATUS_OK)
		return(STATUS_FAILED);


	if (searcher->Open(searchpath) != STATUS_OK)
		return(STATUS_FAILED);


	/*
	 * Looking for Elvis.
	 */
	query = "\\Cu Elvis Presley\\C}";
	if (searcher->DoSearch(query) != STATUS_OK)
		return(STATUS_FAILED);


	delete(searcher);

	return(STATUS_OK);
}

void
Usage()
{
	console.Message(gettext("usage:"));
	console.Message(gettext("\t%s -a answerbook_id -c [bookid]"),
		(char *)pgmname);
	console.Message(gettext("\t\t(check configuration of 'bookid')"));

	console.Message(gettext("\t%s -a answerbook_id -c"),
		(char *)pgmname);
	console.Message(gettext("\t\t(check configuration of all books)"));

	console.Message(gettext("\t%s -a answerbook_id -l"),
		(char *)pgmname);
	console.Message(gettext("\t\t(list all books in this answerbook)"));

	console.Message(gettext("\t%s -a answerbook_id -t [-v]"),
		(char *)pgmname);
	console.Message(gettext(
		"\t\t(list languages available in this answerbook)"));

	console.Message(gettext("\t%s -a answerbook_id -f [field] [bookid]"),
		(char *)pgmname);
	console.Message(gettext("\t\t(print specified field of 'bookid'; field is one of:\n\t\t\tid tocpath pspath searchpath title)"));
}


SEARCHER::SEARCHER(STRING &bookid)
{
	book       = bookid;

	api        = NULL;
	collection = NULL;
	catalog    = NULL;
	search     = NULL;

	is_inited = BOOL_FALSE;
}

STATUS
SEARCHER::Init()
{
	long	initial_values[FTANLONG];
	STRING	reason;
	char	buf[10];


	if ( IsInited())
		return(STATUS_OK);


	// Initialize the fultext api.(with a large search buffer pool 
	// and no indexing)
	for (int i=0; i<FTANLONG; i ++)
		initial_values[i] = -1 ;
	initial_values[FTALSHIS] = 65536 ;
	initial_values[FTALNOSV] = FTASVINDX ;

	if (ftapiini(NULL, 0, initial_values, FTANLONG, &api)  !=  0) {

		switch (fterrno) {
		case FTENOMEM:
			reason = gettext("out of memory");
			break;
		default:
			reason  = gettext("F/T error code ");
			sprintf(buf, "%d", fterrno);
			reason += buf;
			break;
		}

		console.Message(gettext("Can't initiate search on collection '%s'.  Search index is:\n\t\t%s\n\tReason: %s"),
			(char *) book,
			(char *) collname,
			(char *) reason);

		return(STATUS_FAILED);
	}


	is_inited = BOOL_TRUE;
	return(STATUS_OK);
}

STATUS
SEARCHER::Open(STRING &name)
{
	STRING		cname, chost;	// collection name, host
	STRING		reason;
	char		*s;
	char		buf[10];
	static STRING	ftnpath;	// value of 'FTNPATH' environ variable
					//    must be static - see putenv(3)

	assert(IsInited());
	assert(name != NULL_STRING  ||  name.Length() > 0);


	/*
	 * Parse collection name.
	 * If it is of the form 'collection@host',
	 * set the FTNPATH environment variable telling Ful/Text
	 * to look for collection on 'host'.
	 */
	collname = name;
	cname = (char *)collname;	// make a copy of the string
	if ((s = strchr(cname, '@'))  !=  NULL) {
		chost = s + 1;
		*s = '\0';
		if (cname.Length() == 0  ||  chost.Length() == 0) {
			cout	<< pgmname
				<< ": Search path for collection '"
				<< book
				<< "' is invalid:\n\t\t"
				<< collname		<< endl
				<< "\tShould look like 'search_index@host'"
				<< endl;
			return(STATUS_FAILED);
		}

		ftnpath = "FTNPATH=" + chost;
		putenv(ftnpath);	// putenv() requires non-automatic arg
	}


	DbgFunc("SEARCHER::Open:"
			<< " cname="	<< cname
			<< " chost="	<< chost
			<< " ftnpath="	<< ftnpath
			<< endl);


	/*
	 * Open the collection and catalog files.
	 */
	if (ftufgfnd(cname, &config)                         !=  0    ||
	   (collection = ftbopen(&config, "r", "r"))         ==  NULL ||
	   (catalog    = ftcopen(collection,0,0,FTCRDONLY))  ==  NULL) {

		switch (fterrno) {
		case FTEACCESS:
			reason = gettext(
			    "permission denied on one or more index files");
			break;
		case FTENOTDB:
		case FTENOFILE:
			reason = gettext(
			    "one or more index files do not exist");
			break;
		case FTENETIO:
			reason = gettext(
			    "Client/Server search configuration problem");
			break;
		default:
			sprintf(buf, "%d", fterrno);
			reason  = gettext("F/T error code ");
			reason += buf;
			break;
		}

		console.Message(gettext("Can't open search index for answerbook '%s'.  Search index is:\n\t\t%s\n\tReason: %s"),
			(char *) book,
			(char *) collname,
			(char *) reason);
		return(STATUS_FAILED);
	}


	return(STATUS_OK);
}

SEARCHER::~SEARCHER()
{
	// close all opened fultext data structures.
	if (catalog)
		ftcclose(catalog);
	if (collection)
		ftbclose(collection);

	// Terminate this api thread.
	ftapitrm(api);
}

STATUS
SEARCHER::DoSearch(STRING &query)
{
	FTSDATA		search_data;
	STRING		reason;
	STRING		fultemp;
	char		buf[10];
	int		status, morestatus;
	int		ndocs;


	DbgMed("SEARCHER::DoSearch" << query);

	if ((fultemp = getenv("FULTEMP"))  ==  NULL_STRING)
		fultemp = P_tmpdir;


	/*
	 * Start the search engine with the specified query string.
	 */
	status = ftshstrt(api,			// FT API handle
			&collection,		// ptr to FTBH
			1,			// number of collections
			(FTCID) 3,		// max # of docs returned
			FTSQSTRN,
			query,			// the query
			NULL,
			-1,
			&search);

	if (status != 0) {

		switch (fterrno) {
		case FTENOSPC:
		case FTEXFSZ:
		case FTEWRITEF:
			reason  = gettext("could not write search results (check permissions, available space in ");
			reason += fultemp + ")";
			break;
		default:
			sprintf(buf, "%d", fterrno);
			reason  = gettext("F/T error code ");
			reason += buf;
			break;
		}

		return(SearchError(reason));
	}

	/*
	 * If the collection is being searched via a network filter we
	 * can display intermediate results at periodic intervals.
	 * For now assume that the collection is 'local' and the user 
	 * wants the search operation to run to completion. 
	 */

	/*
	 * If the collection is being searched via a network filter we
	 * can display intermediate results at periodic intervals.
	 * For now assume that the collection is 'local' and the user 
	 * wants the search operation to run to completion. 
	 */
	while ((status = ftshresm(api, search, 0, 0, &search_data))  ==  0)
		 ;

	/*
	 * If ftshresm status is < 0, search failed for some reason.
	 * Check fterrno.  Unless fterrno is FTESEARCH, in which case
	 * we check fterrsub (seems kinda odd - I wonder why?).
	 */
	if (status < 0) {

		switch (fterrno == FTESEARCH ? fterrsub : fterrno) {

		case FTENOQRY:		// no query terms found in dictionary
		case FTENODOC:		// no docs meet search criteria
			return(STATUS_OK);

		case FTEXFSZ:		// can't write search result (why?)
		case FTEWRITEF:		// ditto (why?)
		case FTENOSPC:		// ditto (out of space in FULTEMP?)
			reason = gettext("could not write search results (check permissions, available space in ");
			reason += fultemp + ")";
			break;

		case FTESYSTEM:		// other
		default:
			sprintf(buf, "%d", fterrno);
			reason  = gettext("F/T error code ");
			reason += buf;
			return(STATUS_FAILED);
		}

		return(SearchError(reason));
	}
				 ;

	/*
	 * Make sure that the search completed successfully.
	 */
	if (ftsstat(search, FTSRC, (char *)&status)  !=  0) {
		reason = gettext("unexpected ftsstat failure.");
		return(SearchError(reason));
	}


	/*
	 * Check search engine status.
	 * See 'ftsstat()' in Ful/Text API Reference Guide for details.
	 */
	switch (status) {

	case 0:			// everything's ok
		break;

	case FTESEARCH:		// recoverable search error

		ftsstat(search, FTSNDOCS, (char *)&morestatus);

		switch (morestatus) {
		case FTEWRITEF:
			reason = gettext("could not write search results (check permissions, available space in ");
			reason += fultemp + ")";
			break;
		case FTENOMEM:
			reason = gettext("out of memory");
			break;
		default:
			sprintf(buf, "%d", morestatus);
			reason  = gettext("F/T error code ");
			reason += buf;
			break;
		}

		return(SearchError(reason));

	case FTEINTSSB:		// non-recoverable search error
		reason = gettext(
			"non-recoverable error (search index may be corrupt)");
		return(SearchError(reason));

	default:		// we weren't expecting this
		sprintf(buf, "%d", status);
		reason  = gettext("unexpected F/T error code ");
		reason += buf;
		return(SearchError(reason));
	}


	/*
	 * Get number of documents found.
	 */
	if (ftsstat(search, FTSNDOCS, (char *)&ndocs)  !=  0) {
		sprintf(buf, "%d", fterrno);
		reason  = gettext("can't get result count: F/T error code ");
		reason += buf;
		return(SearchError(reason));
	}


 	DbgHigh("SEARCHER::DoSearch: number of hits = " << ndocs << endl);


	/*
	 * After successfully extracting all the relevant document
	 * information from the catalog record, close the search
	 * handle for future reuse.
	 */
	ftsclose(search, 0);


	return(STATUS_OK);
}

STATUS
SEARCHER::SearchError(STRING &reason)
{
	console.Message(gettext("Can't perform search on collection '%s'.  Search index is:\n\t\t%s\n\tReason: %s"),
		(char *) book,
		(char *) collname,
		(char *) reason);

	ftsclose(search, 0);

	return(STATUS_FAILED);
}

// XXX This code was copied from .../dv1.1src/navigator/propsheet.cc.
// XXX It really should go into libdv somewhere so I can be shared rather
// XXX than copied.
//
// Given the ISO 639 standard locale/territory abbreviation for a language,
// find its full name for display purposes.
// Return value is a static string that is overwritten on subsequent calls.
//
// The information in "lang_table" is from Appendix A,
// "Language and Territory Names" of the "Software Internationalization Guide"
// (Sun Micro, part number 800-5972-08).
// Note that the 'gettext()' calls within the table itself aren't real.
// They are there to allow the 'xgettext' utility to pick up the language
// names for localization purposes.
//
STRING &
GetLanguageDisplayName(STRING &abbrev)
{
	static struct	LANG_ENTRY {
		char	*abbrev;
		char	*full_name;
	} lang_table[] = {
#define	gettext(s)	s
		"C",		gettext("English"),	//XXX
		"ar",		gettext("Arabic"),
		"bg",		gettext("Bulgarian"),
		"ca",		gettext("Catalan"),
		"co",		gettext("Corsican"),
		"cs",		gettext("Czech"),
		"cy",		gettext("Welsh"),
		"da",		gettext("Danish"),
		"de",		gettext("German"),
		"de_CH",	gettext("Swiss German"),
		"el",		gettext("Greek"),
		"en",		gettext("English"),
		"en_UK",	gettext("British English"),
		"en_US",	gettext("American English"),
		"eo",		gettext("Esperanto"),
		"es",		gettext("Spanish"),
		"eu",		gettext("Basque"),
		"fa",		gettext("Persian"),
		"fi",		gettext("Finnish"),
		"fr",		gettext("French"),
		"fr_BE",	gettext("Belgian French"),
		"fr_CA",	gettext("Canadian French"),
		"fr_CH",	gettext("Swiss French"),
		"fy",		gettext("Frisian"),
		"ga",		gettext("Irish"),
		"gd",		gettext("Scots Gaelic"),
		"hu",		gettext("Hungarian"),
		"is",		gettext("Icelandic"),
		"it",		gettext("Italian"),
		"iw",		gettext("Hebrew"),
		"ja",		gettext("Japanese"),
		"japanese",	gettext("Japanese"),	// used by JLE
		"ji",		gettext("Yiddish"),
		"kl",		gettext("Greenlandic"),
		"ko",		gettext("Korean"),
		"korean",	gettext("Korean"),	// used by HLE
		"lv",		gettext("Latvian"),
		"nl",		gettext("Dutch"),
		"no",		gettext("Norwegian"),
		"pl",		gettext("Polish"),
		"pt",		gettext("Portuguese"),
		"ro",		gettext("Romanian"),
		"ru",		gettext("Russian"),
		"sh",		gettext("Serbo-Croatian"),
		"sk",		gettext("Slovak"),
		"sr",		gettext("Serbian"),
		"sv",		gettext("Swedish"),
		"tr",		gettext("Turkish"),
		"zh",		gettext("Chinese"),
		"chinese",	gettext("Chinese"),	// used by CLE
		"zh_TW",	gettext("Taiwanese"),
		"tchinese",	gettext("Taiwanese"),	// used by CLE
#undef	gettext
	};
	static int	num_entries = sizeof(lang_table) / sizeof(LANG_ENTRY);
	static STRING	display_name;
	int		i;


	for (i = 0; i < num_entries; i++) {
		if (abbrev == lang_table[i].abbrev)
			break;
	}

	if (i < num_entries)
		display_name = gettext(lang_table[i].full_name);
	else
		display_name = gettext(abbrev);

	DbgFunc("GetLanguageDisplayName: "
		<< abbrev << " = " << display_name << endl);

	return(display_name);
}
