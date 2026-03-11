#ifndef	_PATHLIST_H
#define	_PATHLIST_H

#ident "@(#)pathlist.h	1.7 90/08/17 Copyright (c) 1990 Sun Microsystems, Inc."

#include <doc/common.h>
#include <doc/toklist.h>
#include <unistd.h>

/*
 * Class PATHLIST manages filename search paths.
 */
class	PATHLIST : public TOKLIST {

    private:

	STRING	path;


    public:

	PATHLIST(STRING &list) : TOKLIST(list, ':')	{}
	PATHLIST()             : TOKLIST(':')		{}

	/*
	 * Search path list for file.
	 * Uses 'access' to determine whether file exists.
	 * 'Mode' is the same as for 'access(2)', e.g, R_OK, W_OK, X_OK.
	 * 'Mode' defaults to 'F_OK' (file exists) if not specified.
	 */
	STRING	&Find(STRING &file, int mode=F_OK);
};

#endif	_PATHLIST_H
