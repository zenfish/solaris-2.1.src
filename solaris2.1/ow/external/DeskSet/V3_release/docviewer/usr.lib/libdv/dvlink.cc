#ident "@(#)dvlink.cc	1.6 91/09/16 Copyright 1989 Sun Microsystems, Inc."

#include <doc/dvlink.h>
#include <doc/toklist.h>
#include <doc/docid.h>


DVLINK::DVLINK(STRING &linkcookie)
{
	DbgFunc("DVLINK constructor: " << linkcookie << endl);

	SetCookie(linkcookie);
}


DVLINK::DVLINK()
{
	DbgFunc("DVLINK constructor\n");

	SetCookie(NULL_STRING);
}

void
DVLINK::SetCookie(STRING &linkcookie)
{
	DbgFunc("DVLINK::SetCookie: " << linkcookie << endl);


	cookie   = linkcookie;

	linktype = DVLINK_INVALID;
	linkbody = NULL;
	viewpage = VIEWPAGE_INVALID;


	if (ParseIt() == STATUS_OK)
		is_valid = BOOL_TRUE;
	else
		is_valid = BOOL_FALSE;
}

STATUS
DVLINK::ParseIt()
{
	TOKLIST		toklist(':');
	STRING		tokens[5];
	STRING		token;
	STRING		linkarg;
	int		numtokens = 0;
	STATUS		LinkSyntax(STRING &);


	DbgFunc("DVLINK::ParseIt: " << cookie << endl);


	if (cookie == NULL_STRING  ||  cookie == "")
		return(LinkSyntax(cookie));


	/*
	 * Parse cookie into components tokens.
	 */
	numtokens = 0;
	toklist = cookie;

	for (token = toklist.First();
	     token != NULL_STRING  &&  numtokens < 5;
	     token = toklist.Next()) {
		tokens[numtokens++] = token;
	}


	/*
	 * Interpret link type field (first token).
	 * If no link type field is present, default to 'view' type.
	 */
	if (tokens[0] == "view")
		linktype = DVLINK_VIEWFILE;
	else if (tokens[0] == "system")
		linktype = DVLINK_SYSTEM;
	else if (tokens[0] == "print")
		linktype = DVLINK_PRINT;
	else {
		tokens[4] = tokens[3];
		tokens[3] = tokens[2];
		tokens[2] = tokens[1];
		tokens[1] = tokens[0];
		tokens[0] = "view";
		++numtokens;
		linktype = DVLINK_VIEWFILE;
	}


	/*
	 * All links should also a 'link target' field (second token).
	 * Some also have a link argument (third token).
	 */
	if (numtokens < 2  ||  numtokens > 3)
		return(LinkSyntax(cookie));
	if (numtokens == 3  &&  LinkType() != DVLINK_VIEWFILE)
		return(LinkSyntax(cookie));

	linkbody = tokens[1];
	linkarg  = tokens[2];

	if (linkbody == "")
		linkbody = NULL;
	if (linkarg == "")
		linkarg = NULL_STRING;


	/*
	 * Interpret argument to 'view' link:
	 *	first, last, next, prev, <page number>
	 * If no argument, default to page number "1".
	 */
	if (LinkType() == DVLINK_VIEWFILE) {

		if (linkarg == NULL_STRING)
			linkarg = "1";

		if (linkarg == "first")
			viewpage = VIEWPAGE_FIRST;
		else if (linkarg == "last")
			viewpage = VIEWPAGE_LAST;
		else if (linkarg == "next")
			viewpage = VIEWPAGE_NEXT;
		else if (linkarg == "prev")
			viewpage = VIEWPAGE_PREV;
		else {
			if ((viewpage = atoi(linkarg))  <  1)
				viewpage = 1;
		}
	}


	DbgMed("DVLINK::ParseIt: " << numtokens << " tokens: "
		<< linktype	<< ":"
		<< linkbody	<< ":"
		<< linkarg	<< endl);


	/*
	 * If link target is an LDA document id,
	 * then this is an 'object link'.
	 */
	if (IsValidDocId(linkbody))
		linktype = DVLINK_VIEWOBJECT;


	return(STATUS_OK);
}

STRING &
MakeViewObjectLink(STRING &docid, int page)
{
	static STRING	link;

	if ( ! IsValidDocId(docid))
		return(link = NULL_STRING);
	else
		return(MakeViewFileLink(docid, page));
}

STRING &
MakeViewFileLink(STRING &file, int page)
{
	static STRING	link;
	char		buf[20];


	link = "view:" + file;


	switch (page) {
	case VIEWPAGE_FIRST:
		link += ":first";
		break;
	case VIEWPAGE_LAST:
		link += ":last";
		break;
	case VIEWPAGE_NEXT:
		link += ":next";
		break;
	case VIEWPAGE_PREV:
		link += ":prev";
		break;
	default:
		if (page < 1)
			page = 1;
		sprintf(buf, ":%d", page);
		link += buf;
		break;
	}


	DbgFunc("MakeViewFileLink: " << link << endl);
	return(link);
}

STRING &
MakeSystemLink(STRING &command)
{
	static STRING	link;

	DbgFunc("MakeSystemLink: " << command << endl);
	return(link = "system:" + command);
}



STATUS
LinkSyntax(STRING &link)
{
	DbgHigh("LinkSyntax: invalid link syntax: "<< link << endl);
	return(STATUS_FAILED);
}
