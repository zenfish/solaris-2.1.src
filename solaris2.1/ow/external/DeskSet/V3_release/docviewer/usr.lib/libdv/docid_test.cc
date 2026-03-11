#ident @(#)docid_test.cc	1.2 90/07/21 Copyright 1990 Sun Microsystems, Inc.

#include <doc/docid.h>

void	foo(DOCID &);
void	bar(STRING &);

main()
{
#ifdef	DEBUG
	string_debug = 1;
	docid_debug = 1;
#endif	DEBUG

	DOCID	id("<foo>docid");
	STRING	str = "str";

	foo(str);
	foo(id);

	bar(str);
	bar(id);

	id = "<foo>" + str;
	str = id;
}

void
foo(DOCID &id)
{
}

void
bar(STRING &s)
{
}
