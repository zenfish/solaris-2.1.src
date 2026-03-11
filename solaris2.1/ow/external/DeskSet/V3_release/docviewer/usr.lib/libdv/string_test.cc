static char sccsid[] = "@(#)string_test.cc	1.6 9/20/91 Copyright 1990 Sun Microsystems, Inc.";

#include <stream.h>
#include <assert.h>
#include <doc/common.h>
#include <doc/string.h>

#ifdef	DEBUG
	int	debug = 0;
#endif

main()
{
#ifdef	DEBUG
//	extern int	string_debug;
//	string_debug = 1;	// enable debugging output for STRING class
#endif	DEBUG


	STRING	s1;
	STRING	s2 = "string 2";
	STRING	s3("string 3");
	STRING	s4("combo ", "string");
	STRING	tmp(s2);
	STRING	tmp2;
static	STRING	static_string;

	

	// test constructors
	assert(s1 == NULL_STRING);
	assert(s2 == "string 2");
	assert(s3 == "string 3");
	assert(s4 == "combo string");
	assert(tmp == s2);
	
	// test assign ops
	s1  = "assignment test";
	s2  = s1;
	s3  = "assignment ";
	s3 += "test";
	s4  = tmp = "assignment ";
	tmp = "test";
	s4 += tmp;

	assert(s1 == "assignment test");
	assert(s2 == "assignment test");
	assert(s3 == "assignment test");
	assert(s4 == "assignment test");


	// test concatenate (+) operator
	tmp = "concat ";
	tmp2 = "test";
	s1 = tmp + tmp2;
	s2 = tmp + "test";
	s3 = "concat " + tmp2;

	assert(s1 == "concat test");
	assert(s2 == "concat test");
	assert(s3 == "concat test");


	// test relational operators
	s1 = "abc";
	s2 = "xyz";
	s3 = NULL;
	
	assert(s1 < s2);
	assert(s1 <= s2);
	assert(s1 != s2);
	assert(s1 == s1);
	
	assert(s2 > s1);
	assert(s2 >= s1);

	assert(s3 != s1);
	assert(s3 != "abc");
	assert(s3 != "");
	assert(s3 == NULL_STRING);
	assert(s3 < s1);
	
	assert(s1 == "abc");
	assert("abc" >= s1);
	assert(s1 <= "abc");


	// output operator
	s1 = "output test";
	cout << "this should say 'output test': " << s1 << "\n";


	// XDR encoding/decoding
	XDR	xdrs;
	char	xdrbuf[1024];

	xdrmem_create(&xdrs, xdrbuf, 1024, XDR_ENCODE);	// create xdr stream
	s1 = "XDR encode/decode";
	xdr_STRING(&xdrs, &s1);				// encode string
	xdr_destroy(&xdrs);				// destroy stream

	xdrmem_create(&xdrs, xdrbuf, 1024, XDR_DECODE);	// create xdr stream
	if ( ! xdr_STRING(&xdrs, &s2))			// encode string
		assert(0);
	xdr_destroy(&xdrs);				// destroy stream

	assert(s2 == "XDR encode/decode");
}

