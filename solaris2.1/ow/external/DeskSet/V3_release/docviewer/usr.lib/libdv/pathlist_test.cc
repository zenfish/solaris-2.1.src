#ident @(#)pathlist_test.cc	1.3 90/07/30 Copyright (c) 1990 Sun Microsystems, Inc.

#include <doc/pathlist.h>
#include <assert.h>

main()
{
#ifdef	DEBUG
	pathlist_debug = 1;
#endif	DEBUG

	PATHLIST	pathlist(".:/etc:/usr/bin");

	assert(pathlist.First() == ".");
	assert(pathlist.Next() == "/etc");
	assert(pathlist.Next() == "/usr/bin");
	assert(pathlist.Next() == NULL);

	assert(pathlist.Find("rc.local")  ==  "/etc/rc.local");
	assert(pathlist.Find("grep")  ==  "/usr/bin/grep");
	assert(pathlist.Find("/vmunix")  ==  "/vmunix");
	assert(pathlist.Find("pathlist_test")  ==  "./pathlist_test");
	assert(pathlist.Find("invalid.file.name")  ==  NULL);
	assert(pathlist.Find("/invalid.file.name")  ==  NULL);

	exit(0);
}
