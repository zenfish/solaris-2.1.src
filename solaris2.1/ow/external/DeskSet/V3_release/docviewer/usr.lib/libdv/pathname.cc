#ident "@(#)pathname.cc	1.2 91/09/18 Copyright 1991 Sun Microsystems, Inc."

#include <doc/pathname.h>
#include <values.h>		// for MAXINT definition

PATHNAME	ROOT_PATHNAME("/");
PATHNAME	DOT_PATHNAME(".");
PATHNAME	DOTDOT_PATHNAME("..");
PATHNAME	NULL_PATHNAME;

// Get path's tail (last component of pathname).
// Returns reference to static STRING that will get overwritten
// on subsequent calls.
//
STRING &
PATHNAME::BaseName()
{
	static STRING	basename;
	int		slash;

	if ((slash = RightIndex('/'))  <  0)
		basename = *this;
	else
		basename = SubString(slash+1, END_OF_STRING);

	DbgFunc("PATHNAME::BaseName: " << basename << endl);
	return(basename);
}

// Get path's head (everything but the tail).
// Returns reference to static PATHNAME that will get overwritten
// on subsequent calls.
//
PATHNAME &
PATHNAME::DirName()
{
	static PATHNAME	dirname;
	int		slash;

	if ((slash = RightIndex('/'))  <  0)
		dirname = DOT_PATHNAME;
	else if (slash == 0)
		dirname = ROOT_PATHNAME;
	else
		dirname = SubString(0, slash-1);

	DbgFunc("PATHNAME::DirName: " << dirname << endl);
	return(dirname);
}

// Determine whether path is absolute (starts with "/") or
// relative.  "dot relative" means relative to current or parent
// directory ("./" or "../").
//
BOOL
PATHNAME::IsRelativePath()
{
	return((BOOL)(IsAbsolutePath() == BOOL_FALSE));
}

BOOL
PATHNAME::IsDotRelativePath()
{
	//XXX - TBD
	return(BOOL_TRUE);
}

BOOL
PATHNAME::IsAbsolutePath()
{
	//XXX - TBD
	return(BOOL_TRUE);
}
