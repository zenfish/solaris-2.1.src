#ifndef	_QUERY_H
#define	_QUERY_H

#ident "@(#)query.h	1.56 92/09/04 Copyright 1990 Sun Microsystems, Inc."

/*
 * This header file defines the interface for the QUERY class.
 * The QUERY class is used to store and maintain an active user query
 * within the navigator application.
 *
 * The SEARCHMGR class coordinates the transfer of textual query data
 * from the user interface * class QUERYWIN and the semantics
 * search engine/ class SEARCHER.
 *
 * The SEARCHER class extracts the text from the QUERY class with
 * all of the appropiate search engine syntax embedded within
 * the query text string.
 *
 * The user interface class QUERYPROPS, also interacts with
 * the query class by presenting and updating user settable properties.
 */


#include "searchdoc.h"
#include "searchkey.h"

/*
 * Three types of searches are currently supported at the user
 * interface level. These are defined as:
 *
 *	All:	search the entire collection
 *
 *	Scoped:	limit the search to the book collections or
 *		user levels defined on the first page of the
 *		search and retrieval properties panel list
 *
 *	Titles:	limits the search to title and header fields only.
 */

typedef enum {
	SEARCH_ALL,
	SEARCH_SCOPED,
} SEARCHMODE;

#define MAX_QUERY_SIZE	1024

// Forward references.
//
class	SEARCHER;

/*
 * Formal definition for the QUERY class.
 */
class	QUERY {

    private:

	STRING	text;		// Plain text for current query
	STRING	qstring;	// Query string with embedded Ful/Text commands

	int	titlestate;	// 0-search text & titles, 1-search titles only
	int	algorithm;	// F/T ranking algorithm (currently 1 or 4)
	int	maxdocs;	// Max number of documents to retrieve (0-100)
	int	firstdoc;	// 0-no action, 1-display first hit item
	int	wildcard;	// 0-no action, 1-parse search text operators
	SEARCHMODE	searchmode;	// search mode
	BOOL	strip_accents;	// strip accents from query string

	// Parse query, converting query operators [(), "", -, *]
	// into the equivalent Ful/Text query operators.
	// Returns static STRING that will be overwritten on subsequent calls.
	//
	static STRING	&ParseQuery(STRING &query);


    protected:

	int	num_hits;	// Actual number of document hits found.
	friend	SEARCHER;	// SEARCHER fills in 'results' records


    public:

	QUERY();
	~QUERY();

	STATUS		Init()		{ return(STATUS_OK); }

	/*
	 * Query property manipulation interfaces for
	 * getting/setting query parameters prior to search operations.
	 */
	int		GetMaxDocuments()	{ return maxdocs; }
	int		GetAlgorithm()		{ return algorithm; }
	int		GetTitleState()		{ return titlestate; }
	int		GetFirstDoc()		{ return firstdoc; }
	int		GetWildCard()		{ return wildcard; }
	SEARCHMODE	GetSearchMode()		{ return searchmode; }

	void		SetMaxDocuments(int i)	{ maxdocs = i; }
	void		SetAlgorithm(int i)	{ algorithm = i; }
	void		SetTitleState(int i)	{ titlestate = i; }
	void		SetFirstDoc(int i)	{ firstdoc = i; }
	void		SetWildCard(int i)	{ wildcard = i; }
	void		SetSearchMode(SEARCHMODE mode) { searchmode = mode; }
	void		StripAccents(BOOL strp)	{ strip_accents = strp; }
	BOOL		StripAccents()		{ return(strip_accents); }

	/*
	 * Array of result records.
	 */
	SEARCHDOC	*results;
	int		HitCount() 		{ return num_hits; }

	/*
	 * Get/set (unformatted) query string.
	 */
	STRING		&GetText()		{ return text; };
	void		operator=(STRING &s)	{ text = s; }

	/*
	 * Query text manipulation interfaces.
	 * GetString returns a pointer to a Ful/Text formatted query string.
	 */
	STRING		&GetString(SEARCH_KEY *, int, ZONEWEIGHTS *, int);

	/*
	 * The ostream operator provides a detailed output of the
	 * query textual data and the search engine parameters.
	 * It is primarily used in debugging statements when there
	 * has been an error returned from the low level
	 * search engine interfaces.
	 */
        friend          ostream & operator <<  (ostream &, QUERY *);
};

// Map ISO Latin-1 characters in a string to Ful/Text character set
// and vice-versa.
//
void	Map_ISO_To_FTCS(STRING &iso_string,  STRING &ftcs_string);
void	Map_FTCS_To_ISO(STRING &ftcs_string, STRING &iso_string);

#endif	_QUERY_H
