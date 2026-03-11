#ifndef	_PGRANGE_H
#define	_PGRANGE_H

#ident "@(#)pgrange.h	1.2 90/12/03 Copyright 1990 Sun Microsystems, Inc."

#include <doc/common.h>


/*
 * Class PGRANGE - Document Page Range
 *
 * This class handles the document page range field for class 'DOCUMENT'.
 * A page range is the logical (ordinal) range of pages covered by
 * a logical document.
 *
 * PGRANGE is responsible for parsing and validating the page range string
 * in a DOCUMENT object, and performing comparision operations on that
 * page range (e.g., "page lies within page range").
 */

class	PGRANGE {

    private:

	BOOL	is_valid;		// is this a valid page range?
	int	first, last;		// first, last page in range


    public:

	PGRANGE()				{ is_valid = BOOL_FALSE; }
	PGRANGE		&operator = (STRING &s);

	BOOL		Includes(int page);
	int		FirstPage()		{ return(first); }
	int		LastPage()		{ return(last); }
	BOOL		IsValid()		{ return(is_valid); }

	friend ostream	&operator << (ostream &ostr, PGRANGE &rng)
		{ return(ostr << rng.first << " - " << rng.last); }
};

#endif	_PGRANGE_H
