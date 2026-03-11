#ifndef	_TOKLST_H_
#define	_TOKLST_H_

#ident "@(#)toklst.h	1.1 03 Jun 1991 Copyright 1990 Sun Microsystems, Inc."

#include <doc/common.h>
#include <unistd.h>

class	TOKLST {
private:
	char	       *currtok;
	STRING		toklst;
	STRING		token;
	char		toksep;
	char	       *nexttok;
	char	       *prevtok;

	void		Init();

public:

	/*
	 * Limitations:
	 * 
	 * Each separate item in the token string cannot be larger than BUFSIZ,
	 * which is defined in <stdio.h> - usually 1024.
	 */

	TOKLST(char sep)
	{
		token = toklst = currtok = nexttok = prevtok = NULL;
		toksep = sep;
	}

	TOKLST(STRING &list, char sep)
	{
		toklst = list;
		toksep = sep;
		currtok = toklst;
		token = nexttok = prevtok = NULL;
		Init();
	}

	TOKLST(char *list, char sep)
	{
		toklst = list;
		toksep = sep;
		currtok = toklst;
		token = nexttok = prevtok = NULL;
		Init();
	}

	TOKLST &operator =(STRING &list)
	{
		toklst = list;
		token = nexttok = prevtok = NULL;
		currtok = toklst;
		Init();
		return (*this);
	}

	TOKLST &operator =(char *list)
	{
		toklst = list;
		token = nexttok = prevtok = NULL;
		currtok = toklst;
		Init();
		return (*this);
	}

	friend ostream &operator << (ostream &ostr, TOKLST &list)
	{
		return(ostr << list.toklst);
	}

	STRING &CurrTok()
	{
		return (token);
	}

	STRING &First();
	STRING &Last();
	STRING &Next();
	STRING &Prev();
};
#endif	/* _TOKLST_H_ */
