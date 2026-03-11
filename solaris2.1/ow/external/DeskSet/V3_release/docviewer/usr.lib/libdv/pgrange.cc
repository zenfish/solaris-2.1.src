#ident "@(#)pgrange.cc	1.2 91/08/12 Copyright 1990 Sun Microsystems, Inc."


#include <doc/pgrange.h>


/*
 * Parse page range string.
 */
PGRANGE &
PGRANGE::operator = (STRING &s)
{
	if (s == NULL_STRING) {
		DbgMed("PGRANGE::assign: no page range\n");
		is_valid = BOOL_FALSE;
	} else if (sscanf(s, "%d - %d", &first, &last) != 2 || first > last) {
		DbgMed("PGRANGE::assign: invalid range: " << s << endl);
		is_valid = BOOL_FALSE;
	} else {
		is_valid = BOOL_TRUE;
	}

	return(*this);
}

/*
 * Does page lie within page range?
 */
BOOL
PGRANGE::Includes(int page)
{
	assert(IsValid());

	return( (BOOL) (page >= first  &&  page <= last));
}
