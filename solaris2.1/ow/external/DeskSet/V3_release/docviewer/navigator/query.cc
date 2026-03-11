#ident "@(#)query.cc	1.69 92/09/04 Copyright 1990 Sun Microsystems, Inc."

// This module contains the implementation for the semantic QUERY class.
#include "query.h"
#include "searchkey.h"
#include <ctype.h>

// The following char control sequences or recognized by the Ful/Text 
// search and retrieval engine to induce boolean operations and 
// relevance ranking of the result list.
// The boolean AND and OR operators are terminated by and END_GROUP sequence.
//
static STRING	FTQUERY_AND       = "\\Ct ";
static STRING	FTQUERY_OR        = "\\Cu ";
static STRING	FTQUERY_END_GROUP = "\\C}";

// The KEY_ZONE sequence is used during scope-limited searches to
// match keywords in zone 67 .
// This convention requires the document indexing filters to supply 
// the appropriate keywords in order for the scoping mechanism to work.
// Any hits found in this zone will be given a weight of zero so that
// the ranking results will not be affected.
//
static STRING	FTQUERY_KEY_ZONE = "\\C67s \\C0$s";

// Document titles will be stored in zone 33.
// The TITLE_ZONES control sequence is used with titles-only
// searching to restrict searches to this zone.
//
static STRING	FTQUERY_TITLE_ZONES = "\\C33s ";

// Other query operators.
//
static STRING	FTQUERY_EXPAND_SUFFIX        = "\\C-w";
static STRING	FTQUERY_META_HYPHEN          = "\\C-~";
static STRING	FTQUERY_BEGIN_LITERAL_PHRASE = "\\Cp ";
static STRING	FTQUERY_BEGIN_PROXIMITY      = "\\Cy ";

STRING &
FTQUERY_ZONE(int zone)
{
	static STRING	tmp;
	char		buf[20];

	sprintf(buf, "\\C%ds", zone);
	return(tmp = buf);
}

STRING &
FTQUERY_WEIGHT(int weight)
{
	static STRING	tmp;
	char		buf[20];

	sprintf(buf, "\\C%d$s", weight);
	return(tmp = buf);
}

STRING &
FTQUERY_RANKING_ALGORITHM(int algorithm)
{
	static STRING	tmp;
	char		buf[20];

	sprintf(buf, "\\C2:%d$v", algorithm);
	return(tmp = buf);
}


/*
 * Query constructor and destructor.
 */
QUERY::QUERY()
{
	algorithm = 4;		// Default to relevance ranking 
	maxdocs = 30;		// Default to 2 pages of results
	titlestate = 0;		// Default to search text & titles
	firstdoc = 0;		// Don't auto-display first doc found
	wildcard = 1;		// Use wildcard parsing as default
	strip_accents = BOOL_TRUE;	// strip accents from incoming query
	num_hits = 0;		// Initialize to no documents found
	results = NULL;		// Initialize to no documents found
	searchmode = SEARCH_ALL;
}

QUERY::~QUERY()
{
	if (num_hits != 0 && results != NULL)	// Free any document storage.
		delete results ;
}

/*
 * Ful/Text query string construction routine.
 */
STRING &
QUERY::GetString(SEARCH_KEY *key_list,		int num_keys,
		ZONEWEIGHTS *weight_list,	int num_weights) 
{
	STRING	parsed_text;
	STRING	tmpstr;
	int	i;


	/*
 	 * Expand any embedded wildcarding sequences in the user typed
	 * text first. e.g. hyphens, phrases, near groupings, and word
	 * ending expansions.
	 */
	if (wildcard)
		parsed_text = ParseQuery(text);
	else
		parsed_text = text;


	// Map ISO Latin-1 characters to FTCS.
	//
	Map_ISO_To_FTCS(parsed_text, tmpstr);
	parsed_text = tmpstr;


	/*
	 * Fill in the specified ranking algorithm.
	 */
	qstring = FTQUERY_RANKING_ALGORITHM(algorithm) + "\n";


	/*
	 * The user may select one of two searching strategy at
	 * query invocation.  The scoped search restricts the search
	 * to the documents which match a keyword list specified in
	 * key_list and the normal relevance ranking
	 * specified in the weight_list parameter.
	 */
	if (GetSearchMode() == SEARCH_SCOPED) {
		// For scoped seaches the query string contains
		//	Select zone 67 
		//		OR the keywords 
		//      AND the results with the query string constructed 
		// 		in the ALL case.
		qstring += FTQUERY_AND + FTQUERY_KEY_ZONE + FTQUERY_OR;
		for (i = 0; i < num_keys; i++) {
			if (key_list[i].IsEnabled())
				qstring += key_list[i].GetKey() + " ";
		}
		qstring += FTQUERY_END_GROUP;
	}


	if (titlestate == 0) {
		// Searching in text and titles.
		// For each of the zones that will be searched 
		//	OR the numeric search results together
		//		Select the zone to be searched
		//		OR the terms together with the desired weight
		//
		qstring += FTQUERY_OR;
		for (i = 0; i < num_weights; i++) {
			if(weight_list[i].weight == 0 )
				continue;
			qstring += "\n" +
				   FTQUERY_ZONE(weight_list[i].zone) +
				   FTQUERY_WEIGHT(weight_list[i].weight) +
				   FTQUERY_OR +
				   parsed_text +
				   FTQUERY_END_GROUP;
		}
		qstring += FTQUERY_END_GROUP ;
		qstring += "\n" ;

	} else {
		// For titles only searches weighting is not required, so
		//	Select the title zones and
		//		OR the terms together.
		//
		qstring += FTQUERY_TITLE_ZONES + FTQUERY_OR + parsed_text +
				FTQUERY_END_GROUP;
	}


	/*
	 * Terminate the AND grouping for scoped searches.
	 */
	if (GetSearchMode() == SEARCH_SCOPED) {
		qstring += FTQUERY_END_GROUP;
	}


	DbgFunc("QUERY::GetString: " << text << endl);

	return(qstring);
}

/*
 * For debugging output a complete dump of the query object
 * is available via the ostream operator friend function.
 */
ostream & 
operator <<  (ostream &ostr, QUERY *q) 
{
	// Output all of the private member data, first.
        ostr    << "------------------ QUERY -----------"	<< endl ;
        ostr    << "Text:          " << (char*)q->text		<< endl ;
        ostr    << "Query Text:    " << (char*)q->qstring	<< endl ;
        ostr    << "Title State:   " << q->titlestate		<< endl ;
        ostr    << "Algorithm:     " << q->algorithm		<< endl ;
        ostr    << "Max Documents: " << q->maxdocs		<< endl ;
        ostr    << "Auto First:    " << q->firstdoc		<< endl ;
        ostr    << "Wildcard ops:  " << q->wildcard		<< endl ;
        ostr    << "Strip accents: " << q->strip_accents	<< endl ;
        ostr    						<< endl ;

	// Then output the result information.
        ostr    << "Result List:   " << q->num_hits		<< endl ;
        ostr    						<< endl ;
        for (int i=0; i<q->num_hits ; i++)
        {
                 ostr 	<< "Document  " <<  i+1 
			<< "\t" 	<< q->results[i];
        }

	return ostr ;
}

// Utility routine for converting embedding phrase, proximity,
// and suffix expansion operators to Ful/Text query syntax.
//
// Returns static STRING that will be overwritten on subsequent calls.
//
STRING &
QUERY::ParseQuery(STRING &inquery)
{
	static STRING	outquery;
	BOOL		inphrase = BOOL_FALSE;
	int		balanced = 0;
	int		len, i;


	outquery = NULL_STRING;
	len = inquery.Length();

	for (i = 0; i < len; i++) {

		switch(inquery[i]) {

		case '\\':			// literal next character
			++i;
			// fall through...

		default:
			outquery += inquery.SubString(i, i);
			break;

		case '*':			// suffix expansion
			if (i > 0  &&  isalnum(inquery[i-1])) {
				outquery += FTQUERY_EXPAND_SUFFIX;
			}
			break ;

		case '-':			// Meta-hyphen enumeration
			if (i > 0      &&  isalnum(inquery[i-1])  &&
			    i < len-1  &&  isalnum(inquery[i+1])) {
				outquery += FTQUERY_META_HYPHEN;
			}
			break ;

		case '"':			// Double quoted phrase
			if (inphrase) {
				inphrase = BOOL_FALSE;
				outquery += FTQUERY_END_GROUP;
			} else {
				inphrase = BOOL_TRUE;
				outquery += FTQUERY_BEGIN_LITERAL_PHRASE;
			}
			break ;

		case '(':			// Parenthesized proximity
			++balanced;
			outquery += FTQUERY_BEGIN_PROXIMITY;
			break;

		case ')':
			if (balanced) {
				--balanced;
				outquery += FTQUERY_END_GROUP;
			}
			break ;
		}
	}

	while (balanced-- > 0)
		outquery += FTQUERY_END_GROUP;
	if (inphrase)
		outquery += FTQUERY_END_GROUP;


	return(outquery);
}

void
Map_ISO_To_FTCS(STRING &iso_string, STRING &ftcs_string)
{
	char		*ftcs_buf;	// buffer for xlated string
	int		len;		// length of FTCS buffer;


	if (iso_string == NULL_STRING) {
		ftcs_string = iso_string;
		return;
	}


	// Allocate buffer for the translation.
	// Since a given ISO character might be mapped into
	// an FTCS character sequence of one or 2 characters
	// (e.g., for handling accents), we'll make the buffer
	// 2x the length of the source string.
	//
	len = 3 * iso_string.Length()  +  50;
	ftcs_buf = new char [len+1];


	// Have Ful/Text perform the translation based on the
	// ISO Latin translation table (table 'i') that we supplied.
	//
	if (ftntstr(iso_string, -1, ftcs_buf, len, 0, 'i')  <  0) {
		int	err = fterrno;
		DbgHigh("MapISOToFTCS: xlation failed: " << err << endl);
		ftcs_string = iso_string;
	} else {
		ftcs_string = ftcs_buf;
	}
	delete ftcs_buf;

	DbgFunc("Map_ISO_To_FTCS: "		<< endl
			<< "\t"	<< iso_string	<< endl
			<< "\t"	<< ftcs_string	<< endl);
}

void
Map_FTCS_To_ISO(STRING &ftcs_string, STRING &iso_string)
{
	char		*iso_buf;	// buffer for xlated string
	int		len;		// length of ISO buffer;


	if (ftcs_string == NULL_STRING) {
		iso_string = ftcs_string;
		return;
	}


	// Allocate buffer for the translation.
	// Make it 2x the size of the source string just for kicks.
	//
	len = 3 * ftcs_string.Length()  +  50;
	iso_buf = new char [len+1];


	// Have Ful/Text perform the translation based on the
	// ISO Latin translation table (table 'i') that we supplied.
	//
	if (ftntstr(ftcs_string, -1, iso_buf, len, FTFTCS, 'i')  <  0) {
		int	err = fterrno;
		DbgHigh("MapFTCSToISO: xlation failed: " << err << endl);
		iso_string = ftcs_string;
	} else {
		iso_string = iso_buf;
	}
	delete iso_buf;

	DbgFunc("Map_FTCS_To_ISO: "		<< endl
			<< "\t"	<< ftcs_string	<< endl
			<< "\t"	<< iso_string	<< endl);
}
