#ident "@(#)docid.cc	1.19 91/08/13 Copyright 1990 Sun Microsystems, Inc."

#include <doc/docid.h>
#include <ctype.h>


/*
 * Extract book id from doc id.
 * Doc id format is:
 *	'<' book_id '>' unique_key
 *
 * Returns reference to static string, which is overwritten
 * on subsequent calls.
 */
STRING &
GetBookIdFromDocId(STRING &docid)
{
	static STRING	bookid;
	char		*s;


	if (docid == NULL_STRING  ||  (s = strchr(docid, '<'))  ==  NULL) {
		bookid = NULL;

	} else {
		/*
		 * This little trick effectively copies docid string
		 * into bookid.
		 * XXX depends on implementaton of
		 * STRING assignment and casting operators.
		 */
		bookid = ++s;

		if ((s = strchr(bookid, '>'))  ==  NULL) {
			bookid = NULL;
	
		} else {
			*s = '\0';
		}
	}

	return(bookid);
}

/*
 * Extract unique key from doc id.
 * Doc id format is:
 *	'<' book_id '>' unique_key
 *
 * Returns reference to static string, which is overwritten
 * on subsequent calls.
 */
STRING &
GetKeyFromDocId(STRING &docid)
{
	static STRING	key;
	char		*s;

	/*
	 * XXX - there should be STRING methods that allow us to do this,
	 * so we don't have to deal with low-level char * stuff.
	 */

	s = docid;

	if (s == NULL  ||  *s != '<') {
		return(key = NULL);		// no opening bracket '<'

	} else if ((s = strchr(s, '>'))  ==  NULL) {
		return(key = NULL);		// closing bracket '>'
	
	} else if (*++s == '\0') {
		return(key = NULL);		// no key
	
	} else {
		return(key = s);		// convert to STRING
	}
}

BOOL
IsValidDocId(STRING &docid)
{
	char	*s = docid;

	return (BOOL) (s != NULL  &&  *s == '<'  &&  strchr(s, '>') != NULL);
}

BOOL
IsRootDocId(STRING &docid)
{
	char	*s = docid;

	return (BOOL) (s != NULL  &&  *s == '<'    &&
	      (s = strchr(s, '>')) != NULL  &&  s[1] == '\0');
}

STRING &
MakeDocId(STRING &bookid, STRING &key)
{
	static STRING	docid;

	assert(bookid != NULL_STRING);
	
	docid = "<" + bookid + ">" + key;
	return(docid);
}
