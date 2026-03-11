#ifndef _DVLINK_H
#define	_DVLINK_H

#ident "@(#)dvlink.h	1.1 90/12/10 Copyright 1989 Sun Microsystems, Inc."

#include <doc/common.h>


/*
 * Link types.
 */
typedef enum {
	DVLINK_INVALID,		// invalid link (syntax error, etc.)
	DVLINK_VIEWFILE,		// view (file) link
	DVLINK_VIEWOBJECT,	// view object link
	DVLINK_PRINT,		// print link
	DVLINK_SYSTEM,		// system link
} DVLINKTYPE;


/*
 * View link argument types.
 */
#define	VIEWPAGE_INVALID	0		// not valid
#define	VIEWPAGE_FIRST		(-1)		// goto first page of document
#define	VIEWPAGE_LAST		(-2)		// goto last page of document
#define	VIEWPAGE_NEXT		(-3)		// goto next page
#define	VIEWPAGE_PREV		(-4)		// goto preceding page


/*
 * Link construction tools.
 * Each of these routines returns a pointer to a static STRING
 * that is overwritten on subsequent calls.
 */
STRING	&MakeViewFileLink(STRING &file, int page=1);
STRING	&MakeViewObjectLink(STRING &docid, int page=1);
STRING	&MakeSystemLink(STRING &command);


class DVLINK {

    private:

	STRING		cookie;

	DVLINKTYPE	linktype;
	STRING		linkbody;
	int		viewpage;

	/*
	 * Parse link cookie.  Set 'is_valid' as appropriate.
	 */
	STATUS		ParseIt();
	BOOL		is_valid;


    public:

	DVLINK();
	DVLINK(STRING &cookie);

	void		SetCookie(STRING &);
	STRING		&GetCookie()		{ return(cookie); }

	BOOL		IsValid()		{ return(is_valid); }

	DVLINKTYPE	LinkType()		{ return(linktype); }
	STRING		&ViewFile()		{ return(linkbody); }
	STRING		&ViewObject()		{ return(linkbody); }
	int		ViewPage()		{ return(viewpage); }
	STRING		&PrintFiles()		{ return(linkbody); }
	STRING		&SystemCmd()		{ return(linkbody); }

	friend ostream	&operator <<  (ostream &ostr, DVLINK &link)
		{ return(ostr << link.GetCookie()); }
};

#endif _DVLINK_H
