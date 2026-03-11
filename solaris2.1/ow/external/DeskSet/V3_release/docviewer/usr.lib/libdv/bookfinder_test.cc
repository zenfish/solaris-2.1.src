#ident Copyright 1990 Sun Microsystems, Inc.

#include <doc/bookfinder.h>
#include <assert.h>



main()
{
	BOOKFINDER	finder;
	BOOKINFO	*info;

#ifdef	DEBUG
	bookfinder_debug = 1;
#endif	DEBUG


	assert(finder.Init() == 0);

	if ((info = finder.GetInfoByName("ddtop"))  !=  NULL)
		cout << *info << endl;
	if ((info = finder.GetInfoByName("man"))  !=  NULL)
		cout << *info << endl;
	if ((info = finder.GetInfoByName("vq"))  !=  NULL)
		cout << *info << endl;

	exit(0);
}
