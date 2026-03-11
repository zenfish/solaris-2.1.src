static char sccsid[] = "@(#)attrlist_test.cc	1.6 90/07/09 Copyright 1990 Sun Microsystems, Inc.";

#include <doc/attrlist.h>

main()
{
	ATTRLIST	alist;
	ATTRLIST	blist;
	
#ifdef DEBUG
	extern int	attrlist_debug;
	attrlist_debug = 1;	// enable debugging
#endif DEBUG
	
	alist["DD"] = "ddvalue";
	alist["AA"] = "xxvalue";
	alist["CC"] = "ccvalue";
	alist["BB"] = "bbvalue";
	alist["AA"] = "aavalue";
	cout << "attribute list dump:\n" << alist;
	
	assert(alist.InList("AA"));
	assert(alist.InList("BB"));
	assert(alist.InList("CC"));
	assert(alist.InList("DD"));
	assert( ! alist.InList("EE"));
	assert(alist.Size() == 4);
	assert(alist["AA"] == "aavalue");
	assert(alist["BB"] == "bbvalue");
	assert(alist["CC"] == "ccvalue");
	assert(alist["DD"] == "ddvalue");

	cout << "attribute list dump:\n" << alist;


	// test assignment operator
	blist["XXX"] = "this shouldn't be in the list!!!";
	blist = alist;
	
	assert(blist.InList("AA"));
	assert(blist.InList("BB"));
	assert(blist.InList("CC"));
	assert(blist.InList("DD"));
	assert( ! blist.InList("EE"));
	assert(blist.Size() == 4);
	assert(blist["AA"] == "aavalue");
	assert(blist["BB"] == "bbvalue");
	assert(blist["CC"] == "ccvalue");
	assert(blist["DD"] == "ddvalue");

	cout << "attribute list dump:\n" << blist;

	// XDR encoding/decoding
	XDR	xdrs;
	char	xdrbuf[1024];
	ATTRLIST	clist;

	xdrmem_create(&xdrs, xdrbuf, 1024, XDR_ENCODE);	// create xdr stream
	xdr_ATTRLIST(&xdrs, &alist);			// encode list
	xdr_destroy(&xdrs);				// destroy stream

	xdrmem_create(&xdrs, xdrbuf, 1024, XDR_DECODE);	// create xdr stream
	if ( ! xdr_ATTRLIST(&xdrs, &clist))		// decode list
		assert(0);
	xdr_destroy(&xdrs);				// destroy stream
	
	assert(blist.InList("AA"));
	assert(blist.InList("BB"));
	assert(blist.InList("CC"));
	assert(blist.InList("DD"));
	assert( ! blist.InList("EE"));
	assert(blist.Size() == 4);
	assert(blist["AA"] == "aavalue");
	assert(blist["BB"] == "bbvalue");
	assert(blist["CC"] == "ccvalue");
	assert(blist["DD"] == "ddvalue");

	cout << "attribute list dump:\n" << clist;
}
