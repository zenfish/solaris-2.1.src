#ident "@(#)pathlist.cc	1.6 91/08/12 Copyright (c) 1990 Sun Microsystems, Inc."

#include <doc/pathlist.h>

#define	strneq(s,t,n)	(strncmp(s,t,n)==0)


STRING &
PATHLIST::Find(STRING &file, int mode)
{
	char	*s;

	if (file == NULL_STRING)
		return(path = NULL);


	/*
	 * If file is an "absolute" path name (begins with /, ./, or ../),
	 * we don't need to do any searching.
	 */
	s = file;
	if (*s == '/'  ||  strneq(s, "./", 2)  ||  strneq(s, "../", 3)) {
		DbgPrint("PATHLIST Find: absolute path: " << file << endl);
		if (access(file, mode)  ==  0)
			return(path = file);
		else
			return(path = NULL);
	}


	/*
	 * Look for file in each directory in path list.
	 */
	for (path = First(); path != NULL_STRING; path = Next()) {

		if (path == "")		// e.g. dir1:dir2:::dir5
			continue;

		path += "/" + file;
		DbgPrint("PATHLIST Find: checking: " << path << endl);
		if (access(path, mode)  ==  0)
			return(path);
	}


	/*
	 * If we didn't find the file,
	 * look for it relative to the current directory.
	 * XXX - is this the proper semantics?
	 *	We're effectively adding "." to the path automatically -
	 *	should we just give up instead?
	 */
	DbgPrint("PATHLIST Find: not in path, current dir?: " << file << endl);
	if (access(file, mode)  ==  0)
		return(path = file);
	else
		return(path = NULL);
}
