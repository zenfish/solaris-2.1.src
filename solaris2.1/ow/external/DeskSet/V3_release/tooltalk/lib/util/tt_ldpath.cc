/*
 *
 * tt_ldpath.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */
#include <stdlib.h>
#include <dirent.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <util/tt_string.h>
#include <stdio.h>
#include <string.h>     

static int
find_lib(_Tt_string &cpath, _Tt_string &libname, _Tt_string &fullpath)
{
	class stat		st;

	fullpath = cpath.cat("/").cat(libname);
	if (stat((char *)fullpath, &st) == 0) {
		return(1);
	} else {
		// need to find a version in cpath if possible
		DIR		*cdir = opendir((char *)cpath);
		dirent		*dentry;
		_Tt_string	cname;
		_Tt_string	prefix;
		_Tt_string	vinfo;
		int		vmajor, vminor;
		int		max_vmajor, max_vminor;
		_Tt_string	best_version;
		int		dlen, llen;


		if (!cdir) {
			return(0);
		}
		max_vmajor = -1;
		max_vminor = -1;
		llen = libname.len();
		while ((dentry = readdir(cdir)) != (dirent *)0) {
			dlen = strlen(dentry->d_name);
			if (dlen >= llen) {
				cname = dentry->d_name;
				prefix = cname.left(llen);
				if (libname == prefix) {
					vinfo = cname.mid(llen + 1,
							  cname.len());
					sscanf((char *)vinfo,"%d.%d",
					       &vmajor, &vminor);
					if (vmajor >= max_vmajor &&
					    vminor > max_vminor) {
						max_vmajor = vmajor;
						max_vminor = vminor;
						best_version = cname;
					}
				}
			}
		}
		closedir(cdir);
		if (max_vmajor == -1) {
			return(0);
		} else {
			fullpath = cpath.cat("/").cat(best_version);
			return(1);
		}
	}
}



int
tt_ldpath(_Tt_string libname, _Tt_string &path)
{
	// iterate through the directories specified in
	// LD_LIBRARY_PATH with the addition of the hardcoded
	// directories /lib, /usr/lib, and /usr/local/lib to find a
	// version of libname. For each directory we try find libname
	// first. If that fails then we stat the directory and find
	// all the instances of libname plus major and minor versions.
	_Tt_string	cpath;
	_Tt_string	rpath;
	_Tt_string	ldpath;

	if (getenv("LD_LIBRARY_PATH") != (char *)0) {
		ldpath = getenv("LD_LIBRARY_PATH");
		ldpath = ldpath.cat(":/lib:/usr/lib:/usr/local/lib");
	} else {
		ldpath = "/lib:/usr/lib:/usr/local/lib";
	}

	while (ldpath.len()) {
		rpath = ldpath.split(':', cpath);
		if (cpath.len() == 0) {
			cpath = rpath;
		}
		if (find_lib(cpath, libname, path)) {
			return(1);
		}
		if (ldpath == rpath) {
			return(0);
		}
		ldpath = rpath;
	}

	return(0);
}


#ifdef TEST_MAIN
main(int argc, char **argv)
{
	_Tt_string	lib = argv[1];
	_Tt_string	path;
	
	if (_tt_ldpath(lib, path)) {
		printf("full_ldpath: %s\n", (char *)path);
	}
}
#endif				// TEST_MAIN
