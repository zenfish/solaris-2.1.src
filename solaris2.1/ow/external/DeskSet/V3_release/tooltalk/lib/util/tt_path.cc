/*
 * Tool Talk Utility - tt_path.cc
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 * Implementation for filepath utility functions
 *
 */

#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <util/tt_assert.h>
#include <util/tt_string.h>

/*
 *  _Tt_dirname - given a path name, returns the char index to the end of
 *  the path's longest prefix (directory), i.e., excluding the basename and the
 *  last '/'.  e.g., given "/home3/dynamo/tan/text", returns 16
 *  (/home3/dynamo/tan^).
 */

int _Tt_dirname(const char *path, int len)
{
	int path_len = len ? len : strlen(path);
	while (path[path_len] != '/') {	/* discard base name */
		ASSERT(path_len >= 0, "Invalid path");
		--path_len;
	}
	return (path_len - 1);		/* discard the suffix '/' */
}

/*
 *  _Tt_basename - given a path name, returns the char index to the beginning of
 *  the path's suffix, e.g., given "/home3/dynamo/tan/text", returns 18
 *  (/home3/dynamo/tan/^).
 */

int _Tt_basename(const char *path, int len)
{
	return (_Tt_dirname(path, len) + 2);
}

/*
 * _tt_dir_entries() - Return a new list of paths, with one entry for each
 *	entry in the directory <path>, each entry consisting of
 *	<path> appended by a slash and the name of the entry.
 *	Returns an empty list if <path> is not a directory.
 *	If !follow_symlinks, returns an empty list if <path> is a symlink.
 */
_Tt_string_list_ptr
_tt_dir_entries( _Tt_string path, bool_t follow_symlinks )
{
	DIR		       *dirp;
	_Tt_string_list_ptr	entries(new _Tt_string_list);

	if (! follow_symlinks) {
		struct stat	lstat_buf;
		int		lstat_status;

		lstat_status = lstat( (char *)path, &lstat_buf );
		if (( lstat_status == 0) && S_ISLNK(lstat_buf.st_mode)) {
			return entries;
		}
	}
	dirp = opendir( (char *)path );
	if (dirp == NULL) {
		return entries;
	}
	while (TRUE) {
		struct dirent  *entry;
		_Tt_string	epath;
		_Tt_string	ename;

		entry = readdir( dirp );
		if (entry == NULL) {
			break;
		}
		ename = entry->d_name;
		if ((ename == ".") || (ename == "..")) {
			continue;
		}
		epath = path.cat("/").cat( ename );
		entries->push( epath );
	}
	int closedir_err = closedir( dirp );
	ASSERT(closedir_err == 0, "Could not close directory");
	return entries;

} /* dir_entries() */

