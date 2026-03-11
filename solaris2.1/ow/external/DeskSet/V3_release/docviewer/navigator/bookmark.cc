#ident "@(#)bookmark.cc	1.13 91/08/13 Copyright 1990 Sun Microsystems, Inc."

#include "bookmark.h"
#include <doc/dvlink.h>
#include <ctype.h>

static STRING	BM_COOKIE	= "docid";
static STRING	BM_DOCTITLE	= "doctitle";
static STRING	BM_TITLE	= "title";
static STRING	BM_ANNOTATION	= "comment";
static STRING	BM_SEP		= "=";


/*
 * Load bookmark from file.
 * Returns new bookmark - caller responsible for deallocation.
 */
BOOKMARK *
LoadBookMark(istream &ins, STRING &delim)
{
	BOOKMARK	*bookmark;
	char		buf[BM_MAXLINE];
	STRING		cookie;
	DVLINK		link;
	STRING		doctitle;
	STRING		title;
	STRING		annotation;
	char		*name;
	BOOL		in_annotation = BOOL_FALSE;
	BOOL		bad_format = BOOL_FALSE;


	/*
	 * Check for end of file.
	 */
	if (ins.peek() == EOF)
		return(NULL);


	/*
	 * Parse bookmark entry.
	 */
	while (ins.peek() != EOF) {

		ins.getline(buf, BM_MAXLINE);
		DbgMed("LoadBookMark: next line = " << buf << endl);
		if (buf == delim)
			break;

		if (bad_format)
			continue;

		if (in_annotation) {
			annotation += buf;
			annotation += "\n";
			continue;
		}

		if ((name = strtok(buf, BM_SEP))  ==  NULL) {
			DbgMed("LoadBookMark: format error: " << buf << endl);
			bad_format = BOOL_TRUE;
			continue;
		}

		if (name == BM_COOKIE) {
			cookie = strtok(NULL, "\n");
		} else if (name == BM_DOCTITLE) {
			doctitle = strtok(NULL, "\n");
		} else if (name == BM_TITLE) {
			title = strtok(NULL, "\n");
		} else if (name == BM_ANNOTATION) {
			annotation  = strtok(NULL, "\n");
			annotation += "\n";
			in_annotation = BOOL_TRUE;
		} else {
			DbgMed("LoadBookMark: bad token: " << name << endl);
			bad_format = BOOL_TRUE;
		}
	}


	/*
	 * Check format.
	 */
	if (bad_format) {
		DbgHigh("LoadBookMark: format error\n");
		return(NULL);	
	}


	/*
	 * Make sure we got a valid document id.
	 */
	link.SetCookie(cookie);
	if ( ! link.IsValid()) {
		DbgHigh("LoadBookMark: invalid doc id: " << cookie << endl);
		return(NULL);
	}


	/*
	 * Allocate and init new bookmark.
	 */
	if ((bookmark = new BOOKMARK(link.GetCookie()))  ==  NULL) {
		DbgHigh("LoadBookMark: out of memory\n");
		return(NULL);
	}

	bookmark->SetTitle(title);
	bookmark->SetDocTitle(doctitle);
	bookmark->SetAnnotation(annotation);


	/*
	 * All done.
	 */
	return(bookmark);
}

void
BOOKMARK::SetTitle(STRING &t)
{
	char	*end;

	/*
	 * Make a copy of the title text.
	 */
	if ((title = (char *)t)  ==  NULL_STRING)
		return;

	/*
	 * Truncate after the first newline.
	 */
	if ((end = strchr(title, '\n'))  !=  NULL)
		*end = '\0';

	DbgFunc("BOOKMARK::SetTitle: " << title << endl);
}

void
BOOKMARK::SetDocTitle(STRING &dt)
{
	char	*end;

	/*
	 * Make a copy of the doc title text.
	 */
	if ((doctitle = (char *)dt)  ==  NULL_STRING)
		return;

	/*
	 * Truncate after the first newline.
	 */
	if ((end = strchr(doctitle, '\n'))  !=  NULL)
		*end = '\0';

	DbgFunc("BOOKMARK::SetDocTitle: " << doctitle << endl);
}

void
BOOKMARK::SetAnnotation(STRING &annot)
{
	char	*end;

	/*
	 * Make a copy of the title text.
	 */
	if ((annotation = (char *)annot)  ==  NULL_STRING)
		return;

	/*
	 * Truncate terminating newline.
	 */
	end  = annotation;
	end += strlen(end) - 1;
	if (*end == '\n')
		*end = '\0';

	DbgFunc("BOOKMARK::SetAnnotation: " << annotation << endl);
}

ostream &
operator << (ostream &ostr, BOOKMARK *bookmark)
{
	if (bookmark == NULL)
		return(ostr);

	assert(bookmark->Cookie() != NULL_STRING);


	ostr << BM_COOKIE     << BM_SEP << bookmark->Cookie()	<< endl;
	ostr << BM_DOCTITLE   << BM_SEP << bookmark->DocTitle() << endl;
	ostr << BM_TITLE      << BM_SEP << bookmark->Title()	<< endl;
	ostr << BM_ANNOTATION << BM_SEP << bookmark->Annotation() << endl;

	return(ostr);
}
