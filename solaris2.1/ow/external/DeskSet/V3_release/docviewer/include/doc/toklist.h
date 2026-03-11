#ifndef	_TOKLIST_H
#define	_TOKLIST_H

#ident "@(#)toklist.h	1.4 90/08/17 Copyright (c) 1990 Sun Microsystems, Inc."

#include <doc/common.h>
#include <unistd.h>

class	TOKLIST {

    private:

	STRING	toklist;
	STRING	token;
	char	separator;
	char	*nexttok;


    public:

	TOKLIST(STRING &list, char sepchar)
		{ toklist = list; separator = sepchar; nexttok = NULL; }

	TOKLIST(char sepchar)
		{ separator = sepchar; nexttok = NULL; }

	TOKLIST	&operator = (STRING &list)
		{ toklist = list; nexttok = NULL; return(*this); }

	STRING	&First()
		{ nexttok = toklist; return(Next()); }

	STRING	&Next();
};

#endif	_TOKLIST_H
