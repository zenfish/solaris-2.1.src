#ident "@(#)searcher.cc	1.74 92/01/23 Copyright 1990 Sun Microsystems, Inc."

#include <errno.h>
#include <doc/toklist.h>
#include <doc/pathname.h>
#include "searcher.h"
#include "searchkey.h"
#include "query.h"
#include <doc/abclient.h>
#include <doc/console.h>
#include <locale.h>
#include <ctype.h>

// Create stubs for the index and extended filter mechanisms of the s&r engine.
extern "C" {
#define   FTADSMSG
#define   FTADSIOPN
#define   FTADSIUPD
#define   FTADSINDX
#include  <ft/ftads.h>
}

#ifndef	MAXINT
// XXX END_OF_STRING is defined as MAXINT in <doc/string.h>,
// XXX but MAXINT is not defined!
#define	MAXINT	999999
#endif	/*MAXINT*/

#define	MAX_COLLECTIONS	100

static ZONEWEIGHTS	default_zoneweights[] = {
	{ 32,	1,	"Body" } ,
	{ 33,	50,	"Headers" },
	{ 34,	20,	"Notes" },
	{ 35,	10,	"Captions"},
	{ 36,	5,	"Index"},
};

SEARCHER::SEARCHER()
{
	DbgFunc("SEARCHER::SEARCHER" << endl);

	collection_list = NULL;
	collection_handles = NULL;
	num_collections = 0;
	current_collection = 0;
	api = NULL;

	is_inited = BOOL_FALSE;
}

STATUS
SEARCHER::Init(STRING &collections)
{
	FTCOLL	*ftcoll;			// Ful/Text collection object
	TOKLIST	clist(collections, ',');	// tokenized collection list
	STRING	cpath;				// collection path name 
	STRING	lang_cpath;			// ditto, but language-specific
	int	i;


	if ( IsInited())
		return(STATUS_OK);

	DbgFunc("SEARCHER::Init: " << collections << endl);


	// Initialize the Ful/Text search engine.
	//
	if (InitFT() != STATUS_OK)
		return(STATUS_FAILED);


	// Create collection list.
	// XXX - we should do this as a linked list so we don't
	// have a hard-wired collection limit.
	//
	if ((collection_list = new FTCOLL *[MAX_COLLECTIONS])  ==  NULL) {
		console.Message(gettext("Can't initialize searcher: out of memory"));
		return(STATUS_FAILED);
	}


	// Open each collection in index list.
	//
	for (cpath=clist.First(); cpath != NULL_STRING; cpath = clist.Next()) {

		// No need to open collection more than once.
		//
		for (i = 0; i < NumCollections(); i++) {
			if (cpath == GetCollection(i)->GetName())
				break;
		}
		if (i < NumCollections())
			continue;

		// Create and init collection, add it to collection list.
		//
		if ((ftcoll = new FTCOLL())  ==  NULL) {
			console.Message(gettext("Can't initialize searcher: out of memory"));
			return(STATUS_FAILED);
		}

		if (ftcoll->Init(cpath) == STATUS_FAILED) {
			delete(ftcoll);
			return(STATUS_FAILED);
		}

		collection_list[num_collections++] = ftcoll;


		// Now attempt to do the same thing with the
		// foreign language index for the Preferred Language.
		//
		if ((lang_cpath = GetLanguagePath(cpath))  ==  NULL_STRING)
			continue;

		if ((ftcoll = new FTCOLL())  ==  NULL) {
			console.Message(gettext("Can't initialize searcher: out of memory"));
			return(STATUS_FAILED);
		}

		if (ftcoll->Init(lang_cpath) == STATUS_FAILED) {
			delete(ftcoll);
			return(STATUS_FAILED);
		}

		collection_list[num_collections++] = ftcoll;


		// Use the key list from the foreign language index
		// rather than the English index.
		//
		FTCOLL	*foreign = GetCollection(num_collections-1);
		FTCOLL	*english = GetCollection(num_collections-2);

		if (foreign->key_list != NULL) {
			if (english->key_list != NULL)
				delete(english->key_list);
			english->key_list = foreign->key_list;
			foreign->key_list = NULL;
		}
	}

	DbgLow(this);


	// Put together list of collection handles needed by search engine.
	//
	if ((collection_handles = new FTBH [num_collections])  ==  NULL) {
		console.Message(gettext("Can't initialize searcher: out of memory"));
		return(STATUS_FAILED);
	}
	for (i = 0; i < NumCollections(); i++)
	       collection_handles[i] = GetCollection(i)->GetCollectionHandle();


	is_inited = BOOL_TRUE;
	return(STATUS_OK);
}

// Initialize the Ful/Text search engine.
//
STATUS
SEARCHER::InitFT()
{
	long	initial_values[FTANLONG];
	int	i;

	DbgFunc("SEARCHER::InitFT" << endl);

	for (i = 0; i < FTANLONG; i++)
		initial_values[i] = -1;

//XXX	initial_values[FTALSHIS] = 65536 ;
	initial_values[FTALSHIS] = 1024 * 1024;
	initial_values[FTALNOSV] = FTASVINDX;

	if (ftapiini(NULL, 0, initial_values, FTANLONG, &api)  !=  0) {

		switch (fterrno) {
		case FTENOMEM:
			console.Message(gettext("Can't initialize searcher: out of memory"));
			break;
		default:
			console.Message(gettext("Can't initialize searcher (error code %d)"), fterrno);
			break;
		}

		return(STATUS_FAILED);
	}

	return(STATUS_OK);
}

// Construct the path name of the Primary Language index
// corresponding to the English index 'pathstr'.
//
// If it exists, it will be found in the directory
//
//	<search_path>/locale/<language>
//
// XXX - this AB directory layout knowledge probably
//	doesn't belong here.  It should probably go
//	in the ABCLIENT or ABSERVER object.
//
// Returns static STRING that is overwritten on subsequent calls.
//
STRING &
SEARCHER::GetLanguagePath(STRING &pathstr)
{
	static STRING	language_path;
	STRING		language;	// current foreign language
	PATHNAME	path(pathstr);
	STRING		*language_list;
	STRING		*listp;

	assert(answerbook != NULL);
	assert(pathstr != NULL_STRING);


	// Get primary language for this AnswerBook session.
	//
	language = answerbook->GetPrimaryLanguage();
	if (language == NULL_STRING  ||  language == "C")
		return(NULL_STRING);


	// See if primary language is supported (available)
	// on this AnswerBook.  If it is, then *by definition*
	// there should be a search index for that language.
	//
	if ((language_list = answerbook->GetLanguageList())  ==  NULL)
		return(NULL_STRING);
	for (listp = language_list; *listp != NULL_STRING; listp++)
		if (*listp == language)
			break;
	delete(language_list);	// we're responsible for deallocation

	if (*listp != language) {
		DbgMed("SEARCHER::GetLanguagePath: "
			<< "no search index for language: "
			<< language << endl);
		return(NULL_STRING);
	}


	// Construct the directory path for primary language search index.
	//
	language_path  = path.DirName();
	language_path += "/locale/" + language;
	language_path += "/" + path.BaseName();

	DbgFunc("SEARCHER::GetLanguagePath: " << language_path << endl);

	return(language_path);
}

SEARCHER::~SEARCHER()
{
	DbgFunc("SEARCHER::~SEARCHER" << endl);

	// Close all open collections.
	//
	for (int i = 0; i < NumCollections(); i++)
		delete (GetCollection(i));

	// Terminate this api thread.
	//
	ftapitrm(api);
}

// Perform full-text query on all open collections.
//
STATUS
SEARCHER::DoSearch(QUERY *query)
{
	FTSDATA 	search_data;
	FTSH		search;		// search result handle
	FTCOLL		*coll = GetCollection(current_collection);
	int     	collection_index, status, morestatus, ndocs;
	FTCINFO 	*catalog_info;
	FTCID		catalog_id;
	long		weight;
	int		i;
	int		max_hits;
	int		num_hits;
	STRING		fultemp;


	DbgFunc("SEARCHER::DoSearch" << query->GetText() << endl);


	/*
	 * Make sure that there is a valid open set of collections 
	 * before attempting the search.
	 */
	assert(IsInited());
	assert(NumCollections() > 0);


	// Determine where temp files will be put.
	//
	if ((fultemp = getenv("FULTEMP"))  ==  NULL_STRING)
		fultemp = P_tmpdir;	// defined in <stdio.h>


	/*
	 * Clear out any old search results.
	 */
	if (query->results != NULL)
		delete query->results;
	query->results = NULL;
	query->num_hits = 0 ;


	// Set hit limit to be 2X the nominal value to compensate for
	// the hits we may strip out below (see LanguageMask()).
	// "2X" is just a guess - it should be sufficient for most cases.
	//
	max_hits = 2 * query->maxdocs;


	/*
	 * Start the search engine with the query string and and query
	 * parameters from the query object. Use all of the currently
	 * opened collections in this search interface instance.
	 */
	status = ftshstrt(api,
			collection_handles,
			NumCollections(),
#ifdef	SVR4
			(FTCID) max_hits,
#else	SVR4
//XXX a bug in FT5.1b causes the search engine to dump core when
//XXX max_hits is specified.  Take out this workaround once this is fixed!
//XXX			(FTCID) max_hits,	//XXX the right way
			(FTCID) 0,		//XXX the workaround
#endif	SVR4
			FTSQSTRN,
			query->GetString(
				coll->GetSearchKeys(),
				coll->GetNumKeys(),
				coll->GetZoneWeights(),
				coll->GetNumWeights()),
			NULL,
			-1,
			&search);

	if (status != 0) {

		switch (fterrno) {
		case FTENOSPC:
		case FTEXFSZ:
		case FTEWRITEF:
			console.Message(gettext(
				"Search failed: can't write search results."));
			console.Message(gettext(
				"Check permissions, available space in directory '%s'"),
				(char *)fultemp);
			break;
		case FTESYSTEM:
			console.Message(gettext(
				"Search failed: can't initiate search."));
			console.Message(gettext(
				"Does directory '%s' reside on a 'swap' partition? (try 'df %s')"),
				(char *)fultemp, (char *)fultemp);
			console.Message(gettext(
				"If so, use '$FULTEMP' to specify alternate directory."));
			break;
		default:
			console.Message(gettext(
				"Search failed: can't initiate search (error code %d)"),
				fterrno);
			break;
		}

		return(STATUS_FAILED);
	}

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
			ftsclose(search, 0);
			return(STATUS_OK);
		case FTEXFSZ:		// can't write search result (why?)
		case FTEWRITEF:		// ditto (why?)
		case FTENOSPC:		// ditto (out of space in FULTEMP?)
			console.Message(gettext(
				"Search failed: can't write search results."));
			console.Message(gettext(
				"Check permissions, available space in directory '%s'"),
				(char *)fultemp);
			break;
		case FTENOMEM:		// not enough memory to process query
			console.Message(gettext("Can't perform search: out of memory"));
			break;
		case FTESYSTEM:		// other
		default:
			console.Message(gettext(
				"Search failed (error code %d)."),
				fterrno);
			break;
		}

		ftsclose(search, 0);
		return(STATUS_FAILED);
	}

	/*
	 * Make sure that the search completed successfully.
	 */
	if (ftsstat(search, FTSRC, (char *)&status)  !=  0) {
		console.Message(gettext(
			"Search failed: can't get status (error code %d)."),
			fterrno);
		ftsclose(search, 0);
		return(STATUS_FAILED);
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
			console.Message(gettext(
				"Search failed: can't write search results."));
			console.Message(gettext(
				"Check permissions, available space in directory '%s'"),
				(char *)fultemp);
			break;
		case FTENOMEM:
			console.Message(gettext("Search failed: out of memory"));
			break;
		default:
			console.Message(gettext(
				"Search failed (error code %d)."),
				morestatus);
			break;
		}
		ftsclose(search, 0);
		return(STATUS_FAILED);

	case FTEINTSSB:		// non-recoverable search error
		console.Message(gettext(
			"Search failed.  Internal error in searcher."));
		ftsclose(search, 0);
		return(STATUS_FAILED);

	default:		// we weren't expecting this
		console.Message(gettext(
			"Search failed.  Unexpected error code: %d."),
			fterrno);
		ftsclose(search, 0);
		return(STATUS_FAILED);
	}


	/*
	 * Get number of documents found.
	 */
	if (ftsstat(search, FTSNDOCS, (char *)&ndocs)  !=  0) {
		console.Message(gettext(
			"Search failed.  Unexpected error getting doc count (error code %d)."),
			fterrno);
		ftsclose(search, 0);
		return(STATUS_FAILED);
	}


	/*
	 * XXX Workaround fultext search bug (returns more than max_hits).
	 */
	if (ndocs > max_hits)
		ndocs = max_hits;


	/*
	 * Populate the query results list from Ful/Text hit list.
	 */
	if (ndocs > 0  &&  (query->results = new SEARCHDOC[ndocs]) == NULL) {
		console.Message(gettext("Search failed: out of memory"));
		ftsclose(search, 0);
		return(STATUS_FAILED);
	}


	// Go through result list one by one, retrieve the catalog entry
	// for each result, extract the desired information from the
	// catalog entry (document id, title), and add to the query's
	// hit list.
	//
	// If we're doing a multilingual search (e.g., searching a German
	// index as well as the main English index), we need to do some
	// culling of the result list.  The Navigator's "language
	// translucency" scheme will preferentially display the German (say)
	// translation of a book, if available, over the English version.
	// Therefore, we need to cull any search hits in the English book
	// from the hit list because they would not be viewable.
	//
	for (i = num_hits = 0; i < ndocs  &&  num_hits < query->maxdocs; i++) {

		// Get the next entry in the search results ...
		//
		catalog_id = ftsgetc(search, i, &collection_index);

		if (catalog_id == 0) {
			switch (fterrno) {
			case FTEOPENI:
				console.Message(gettext(
				  "Search failed: can't open result file."));
				break;
			case FTEBADARG:
			default:
				console.Message(gettext(
					"Search failed (ftsgetc error=%d)."),
					fterrno);
				break;
			}
			ftsclose(search, 0);
			return(STATUS_FAILED);

		} else if (catalog_id == FTCIDINF) {
			DbgHigh ("SEARCHER::DoSearch Document Not Found \n"
				<< "\tfterrno\t"   << fterrno 		<< endl
				<< "\tfterrsub\t"  << fterrsub 		<< endl
				<< "\tfterrwho\t"  << (int) fterrwho 	<< endl
				<< this << query
				<< endl ) ;
			continue;
		}

		// Save the weight (for this search entry), the 
		// collection name (where the document was found) 
		// and the rest of the relevant information from 
		// the catalog record.
		//
		ftsgwght(search, &weight);
		coll = GetCollection(collection_index);
		if ((catalog_info = coll->GetCatalogEntry(catalog_id)) == NULL)
			continue;

		query->results[num_hits].SetFields(*catalog_info);
		query->results[num_hits].SetHitInfo(weight);

		// Cull hits from list that would not be viewable
		// because of the language translucency scheme.
		//
		if (LanguageMask(coll, &query->results[num_hits])) {
			DbgMed("SEARCHER::LanguageMask: "
				<< "ditching "
				<< query->results[num_hits].ObjectId()
				<< " ("
				<< query->results[num_hits].Title()
				<< ")"
				<< endl);
			continue;
		}

		++num_hits;
	}

	query->num_hits = num_hits;


	/*
	 * After successfully extracting all the relevant document 
	 * information from the catalog record, close the search 
	 * handle for future reuse.
	 */
	ftsclose(search,0);


	DbgMed(query << endl);


#ifdef	DEBUG
	unsigned int total,available;
	ftapsize(api, &total, &available);
	DbgMed("SEARCHER::DoSearch:"
		<< " total buffer size: "	<< total
		<< " available: "	<< available
		<< endl);
#endif	/*DEBUG*/

	return(STATUS_OK);
}

BOOL
SEARCHER::LanguageMask(FTCOLL *collection, SEARCHDOC *hit)
{
	STRING	language = answerbook->GetPrimaryLanguage();
	STRING	docid = hit->ObjectId();


	// If we're searching a foreign language index...
	//
	// XXX hack alert XXX
	// XXX This code assumes that there is only one primary (English)
	// XXX index and (optionally) one foreign language index.
	// XXX We probably need some way of tagging each index in the
	// XXX list with a language attribute...
	//
	if (NumCollections() != 2) {
		DbgMed("SEARCHER::LanguageMask: "
			<< "not searching foreign language index"
			<< endl);
		return(BOOL_FALSE);
	}
	assert(language != NULL_STRING  &&  language != "C");


	// If this particular hit comes from the English index...
	//
	// XXX hack alert XXX
	// XXX This code assumes that the primary (English) index
	// XXX is always the first one in the collection list.
	//
	if (collection != collection_list[0]) {
		DbgMed("SEARCHER::LanguageMask: "
			<< "hit comes from foreign language index: " << docid
			<< endl);
		return(BOOL_FALSE);
	}

	// If book containing this hit is available in the current
	// foreign language, bounce it...
	//
	if (answerbook->BookExists(GetBookIdFromDocId(docid), language))
		return(BOOL_TRUE);

	return(BOOL_FALSE);
}

FTCOLL *
SEARCHER::GetCollection(int which)
{
	assert(which < NumCollections());
	DbgFunc("SEARCHER::GetCollection" << endl);

	return(collection_list[which]);
}

#ifdef	DEBUG
ostream	& 
operator <<  (ostream &ostr, SEARCHER *s)
{ 
	ostr << "------------------ SEARCHER ------------------" << endl ;
	for (int i = 0; i < s->NumCollections(); i++)
		ostr << s->GetCollection(i);

	return(ostr);
}
#endif	/*DEBUG*/

FTCOLL::FTCOLL()
{
	collection = NULL;
	catalog    = NULL;

	key_list    = NULL;
	num_keys    = 0;
	weight_list = NULL;
	num_weights = 0;

	is_inited = BOOL_FALSE;
}

STATUS
FTCOLL::Init(STRING &fullcpath)
{
	TOKLIST		cparse('@');	// for parsing collection name
	STRING		cpath, chost;	// collection name, host
	int		atchar;
	static STRING	ftnpath;	// value of 'FTNPATH' environ variable
	STRING		keys_file;
					//    must be static - see putenv(3)
	if ( IsInited())
		return(STATUS_OK);

	DbgFunc("FTCOLL::Init: " << fullcpath << endl);


	/*
	 * Check for valid collection name.
	 */
	if (fullcpath == NULL_STRING  ||  fullcpath == "") {
		DbgHigh("FTCOLL::Init: invalid collection name: "
			<< fullcpath << endl);
		return(STATUS_FAILED);
	}


	/*
	 * Parse collection name.
	 * If it is of the form 'collection@host',
	 * set the FTNPATH environment variable telling Ful/Text
	 * to look for collection on 'host'.
	 */
	if ((atchar = fullcpath.Index('@'))  <  0) {
		cpath = fullcpath;
		DbgFunc("FTCOLL::Init: " << cpath << endl);
	} else {
		cpath = fullcpath.SubString(0, atchar-1);
		chost = fullcpath.SubString(atchar+1, END_OF_STRING);
		if (cpath.Length() == 0  ||  chost.Length() == 0) {
			DbgHigh("FTCOLL::Init: invalid collection name: "
				<< fullcpath << endl);
			return(STATUS_FAILED);
		}

		ftnpath = "FTNPATH=" + chost;
		putenv(ftnpath);	// putenv() requires non-automatic arg

		DbgFunc("FTCOLL::Init (FTNPATH: "
			<< cpath << "@" << chost << endl);
	}


	// Open the collection and catalog files.
	//
	if (ftufgfnd(cpath, &config)  != 0) {
		console.Message(gettext(
			"Can't open configuration file for search index '%s'"),
			(char *)fullcpath);
		return(STATUS_FAILED);

	} else if ((collection = ftbopen(&config, "re", "r"))  ==  NULL) {
		STRING	reason;
		char	buf[200];

		switch (fterrno) {
		case FTETOOMNY:
		    reason = gettext(
			"too many search indices included in merged index");
		    break;
		case FTEUNDEF:
		    reason =
			gettext("missing entry(s) in configuration file: ");
		    reason += config.fgfuln;
		    break;
		case FTEOCATI:
		    reason  = gettext("can't open catalog file(s).\n");
		    reason +=
		       gettext("Verify entries in index configuration file: ");
		    reason += config.fgfuln;
		    break;
		case FTEOCATO:
		    reason = gettext("too many open files");
		    break;
		case FTENOFILE:
		    reason  = gettext("can't open index file(s).\n");
		    reason +=
		       gettext("Verify entries in index configuration file: ");
		    reason += config.fgfuln;
		    break;
		case FTEACCESS:
		    reason  = gettext("can't access index files.\n");
		    reason +=
			gettext("Check index file permissions in directory ");
		    reason += config.fgpath;
		    break;
		case FTENSMETA:
		    reason =
		       gettext("can't include one merged index in another: ");
		    reason +=
		       gettext("Check entries in index configuration file: ");
		    reason += config.fgfuln;
		    break;
		case FTENOTDB:
		    reason  =
			gettext("can't find component of merged index: ");
		    reason += config.fgfuln;
		    break;
		default:
		    sprintf(buf, gettext("other (error code %d)"), fterrno);
		    reason = buf;
		    break;
		}
		console.Message(gettext("Can't open search index '%s'"),
				(char *)fullcpath);
		console.Message(gettext("Reason: %s"), (char *)reason);
		return(STATUS_FAILED);

	} else if ((catalog = ftcopen(collection, 0, 0, FTCRDONLY))  ==  NULL){
		switch (fterrno) {
		case FTENOMEM:
		    console.Message(
			gettext("Can't open search index: out of memory"));
		    break;
		default:
		    console.Message(
			gettext("Can't open search index (error code %d)"),
			fterrno);
		    break;
		}
		return(STATUS_FAILED);

	} else {
		name = fullcpath;

		// Initialize zone weights, scoping keys.
		//
		InitWeights();
		keys_file  = config.fgpath;
		keys_file += "/Keys";
		key_list = SEARCH_KEY::ReadKeysFile(keys_file, &num_keys);

		is_inited = BOOL_TRUE;

		return(STATUS_OK);
	}
}

FTCOLL::~FTCOLL()
{
	DbgFunc("FTCOLL::~FTCOLL" << endl);

	if (catalog)
		ftcclose(catalog);
	if (collection)
		ftbclose(collection);

	if(weight_list)
		delete weight_list;
	if (key_list)
		delete key_list;
}


// Read record from collection's catalog.
// Returns static FTCINFO that is overwritten on subsequent calls.
//
FTCINFO *
FTCOLL::GetCatalogEntry(FTCID cid)
{
	static FTCINFO	cinfo;

	assert(IsInited());
	DbgFunc("FTCOLL::GetCatalogEntry: " << cid << endl);

	cinfo.cicid = cid;

	if (ftcread(catalog, &cinfo, FTCSEEK) != 0) {
		DbgHigh("FTCOLL::GetCatalogEntry: can't read entry" << endl);
		return(NULL);
	} else {
		return(&cinfo);
	}
}

void
FTCOLL::InitWeights()
{
	DbgFunc("FTCOLL::InitWeights" << endl);

	weight_list = default_zoneweights;
	num_weights = sizeof(default_zoneweights) / sizeof(ZONEWEIGHTS);
}

// Read the Keys file for this search index.
// The format of this file is as follows:
//
//	# Lines beginning with '#' are comments - they're ignored
//	# Otherwise, each line is a <key, value> pair.  The key is
//	# a single token composed of alphanumeric characters.
//	# The key and it's value are separated by one or more white space
//	# characters.  Values can be arbitrary text.
//	# Here's an example:
//	USER			Sun User Documentation
//	ADMINISTRATION		Sun Administration Documentation
//	DEVELOPMENT		Sun Software Development Documentation
//	MANPAGES		SunOS Reference Manual
//	HARDWARE		Sun Hardware Documentation
//
// Note also that in AnswerBook 1.1, the first line of the Keys file
// was *always* ignored, so we'll ignore it, too.
// That line began "Collection Keywords ..."
//
SEARCH_KEY *
SEARCH_KEY::ReadKeysFile(STRING &keyfile, int *num_keys)
{
	SEARCH_KEY	*key_list = NULL;	// static list of keys
	FILE		*keyfp;			// Keys file pointer
	char		*key, *val;		// key, value from Keys file
	char		linebuf[MAX_LINE_LEN];	// input buffer
	int		count, i;
	STRING		keystr, valstr;


	key_list = NULL;
	*num_keys = 0;


	// Open Keys file.
	//
	if ((keyfp = fopen(keyfile, "r"))  ==  NULL) {
		console.Perror(gettext("Can't open Search Key file '%s'"),
			(char *)keyfile);
		return(NULL);
	}


	// Get a rough estimate of the number of keys in Key file.
	//
	count = 0;
	while (fgets(linebuf, MAX_LINE_LEN, keyfp)  !=  NULL) {
		if (*linebuf == '#')
			continue;
		++count;
	}
	rewind(keyfp);

	if (count == 0 || (key_list = new SEARCH_KEY[count]) == NULL) {
		console.Message(gettext("No keys in Search Key file '%s'."),
			(char *) keyfile);
		return(NULL);
	}


	// Read each <key, value> pair.
	//
	for (i = 0; fgets(linebuf, MAX_LINE_LEN, keyfp)  !=  NULL; ) {

		// ignore comments, "Collection Keywords"
		//
		if (*linebuf == '#'  ||
		    strncmp(linebuf, "Collection Keywords", 19) == 0)
			continue;

		// eat leading white space
		//
		for (key = linebuf; *key && isspace(*key); key++)
			;

		// look for white space separator
		//
		for (val = key; *val && !isspace(*val); val++)
			;

		if (val == '\0')
			continue;
		else
			*val++ = '\0';

		// eat white space separator
		//
		while (*val && isspace(*val))
			++val;

		if (val == '\0')
			continue;

		key_list[i++].Init(keystr=key, valstr=val);
	}

	fclose(keyfp);

	if (i == 0) {
		console.Message(gettext("No keys in Search Key file '%s'."),
			(char *) keyfile);
		return(NULL);
	} else {
		*num_keys = i;
		return(key_list);
	}
}

#ifdef	DEBUG
ostream	& 
operator <<  (ostream &ostr, FTCOLL *coll)
{ 
	SEARCH_KEY	*keylist;
	ZONEWEIGHTS	*weightlist;
	int		i;

	ostr	<< "Collection\t"	<< coll->GetName()	<< endl
		<< "\tpath\t"		<< coll->config.fgpath	<< endl
		<< "\tdev\t"		<< coll->config.fgdev	<< endl
		<< "\tnode\t"		<< coll->config.fgnode	<< endl
		<< "\tnetfilt\t"	<< coll->config.fgnfid	<< endl
		<< endl ;


	ostr	<< "Scoping keys:"	<< endl;

	keylist = coll->GetSearchKeys();
	for (i = 0; i < coll->GetNumKeys(); i++) {
		if (keylist[i].IsEnabled())
			ostr << "\tX ";
		else
			ostr << "\t  ";
		ostr	<< keylist[i].GetKey()
			<< "\t"	<< keylist[i].GetTitle()
			<< endl;
	}


	ostr	<< "Zone Weights:"	<< endl;

	weightlist = coll->GetZoneWeights();
	for (i = 0; i < coll->GetNumWeights(); i++) {
		ostr	<< weightlist[i].zone
			<< "\t"	<< weightlist[i].weight
			<< "\t"	<< weightlist[i].name
			<< endl;
	}

	return ostr  ;
}
#endif	/* DEBUG */
