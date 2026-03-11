/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	"@(#)paths.c	1.15	92/07/21 SMI"

/*
 * PATH setup and search directory functions.
 */
#include	<limits.h>
#include	<fcntl.h>
#include	<string.h>
#include	<unistd.h>
#include	"rtld.h"
#include	"externs.h"
#include	"profile.h"

#define	NODENUM	10	/* number of nodes allocated at once */

/*
 * Environment variable (LD_LIBRARY_PATH) search path list.
 */
static Pnode *_env_list = 0;

/*
 * Run-time (RPATH) search path list.
 */
static Pnode *_run_list = 0;

/*
 * Defines for local functions.
 */
static Pnode * _get_dir_list();

/*
 * Generate a pathname from a directory and file name.
 */
const char *
_so_gen_path(Pnode * dir, char * file, Rt_pmap * lm)
{
	PRF_MCOUNT(44, _so_gen_path);
	DPRINTF(DBG_FILE, (2, "rtld: _so_gen_path(): dir=%s, file=%s\n",
		dir->p_name, file));

	/*
	 * Check the filename length (there probably should be a warning
	 * here should this ever fail).
	 */
	if ((int)(strlen(file) + dir->p_len + 2) > PATH_MAX)
		return ((char *)0);

	/*
	 * If running a setuid/setgid program check if this directory is a
	 * trusted directory.  If not continue.
	 */
	if (_rt_secure) {
		Pnode *	tdir;
		int	okay = 0;
		for (tdir = _trusted;
		    (tdir && tdir->p_name); tdir = tdir->p_next) {
			if ((tdir->p_name)[0] != '/')
				continue;
			if (!(strcmp(dir->p_name, tdir->p_name))) {
				okay = 1;
				break;
			}
		}
		if (!okay) {
			for (tdir = LM_SECURE_DIRS(_lm_head);
			    (tdir && tdir->p_name); tdir = tdir->p_next) {
				if (!(strcmp(dir->p_name, tdir->p_name))) {
					okay = 1;
					break;
				}
			}
		}
		if (!okay)
			return ((char *)0);
	}
	return (LM_GET_SO(lm)(dir->p_name, file, lm));
}


/*
 * Function to locate an object and open it;
 * Returns open file descriptor for object and full path name,
 * if successful, -1 if not successful.
 */
int
_so_find(const char * file, Rt_pmap * lm, const char ** path)
{
	char *		cp;
	const char *	pname;
	Pnode *		dir, *dirlist = (Pnode *)0;
	int		fd, slash = 0, flen = 0;

	PRF_MCOUNT(45, _so_find);
	DPRINTF(DBG_FILE, (2, "rtld: _so_find(): file=%s\n", file));

	if (!file) {
		_rtlasterr("%s: %s: attempt to open file with null name",
			(char *)_rt_name, _proc_name);
		return (-1);
	}

	/*
	 * If filename contains any '/'s, use filename itself as the pathname.
	 */
	for (cp = (char *)file; *cp; cp++) {
		if (*cp == '/')
			slash++;
	}

	flen = (cp - file) + 1; /* length includes null at end */
	if (flen >= PATH_MAX) {
		_rtlasterr("%s: %s: file name too long: %s",
			(char *)_rt_name, _proc_name, file);
		return (-1);
	}
	if (slash) {
		if ((fd = open(file, O_RDONLY)) == -1) {
			_rtlasterr(Lstmsg_cofl, _rt_name, _proc_name,
				file, errno);
			return (-1);
		}
		if ((cp = (char *)_rtmalloc(strlen(file) + 1)) == 0) {
			(void) close(fd);
			return (-1);
		}
		(void) strcpy(cp, file);
		*path = cp;
		return (fd);
	}

	/*
	 * No '/' - for each directory on list, make a pathname using that
	 * directory and filename and try to open that file.
	 */
	for (dir = _get_next_dir(&dirlist, lm); dir;
		dir = _get_next_dir(&dirlist, lm)) {
		/*
		 * Generate a pathname.
		 */
		if ((pname = _so_gen_path(dir, (char *)file, lm)) == 0)
			continue;

		DPRINTF(DBG_FILE, (2, "rtld: _so_find(): path=%s\n",
			pname));

		if ((fd = open(pname, O_RDONLY)) != -1) {
			if ((cp = (char *)_rtmalloc(strlen(pname) + 1)) == 0) {
				(void) close(fd);
				return (-1);
			}
			(void) strcpy(cp, pname);
			*path = cp;
			return (fd);
		}
	}
	return (-1);
}

/*
 * Get the next dir in the search rules path.
 */
Pnode *
_get_next_dir(Pnode ** dirlist, Rt_pmap * lm)
{
	static int *rules = NULL;

	PRF_MCOUNT(46, _get_next_dir);
	/*
	 * If new search, then start at beginning of search rules
	 * else if have a next dir in current list then return it,
	 * else increment search rules list.
	 */
	if (!*dirlist) {
		rules = LM_SEARCH_RULES(lm);
	} else {
		*dirlist = (*dirlist)->p_next;
		if (*dirlist && (*dirlist)->p_name)
			return (*dirlist);
		else
			rules++;
	}

	while (*rules) {
		*dirlist = _get_dir_list(*rules, lm);
		if (*dirlist && (*dirlist)->p_name)
			return (*dirlist);
		else
			rules++;
	}


	/*
	 * If we got here, no more directories to search, return NULL.
	 */
	return ((Pnode *) NULL);
}

/*
 * Given a search rule type, return a list of directories to search
 * according to the rule.
 */
static Pnode *
_get_dir_list(int rules, Rt_pmap * lm)
{
	Pnode *		dirlist = (Pnode *)0;
	static Rt_pmap *plmp = NULL;

	PRF_MCOUNT(47, _get_dir_list);
	switch (rules) {
	case ENVDIRS:
		if (!_env_list && _envdirs) {
			DPRINTF(DBG_FILE, (2, "rtld: _get_dir_list(): "
				"ENVDIRS=%s\n", _envdirs));
			_env_list = _make_dir_list(_envdirs);
		}
		dirlist = _env_list;
		break;
	case RUNDIRS:
		if (RPATH(lm)) {
			if (plmp != lm || !_run_list) {
				DPRINTF(DBG_FILE, (2, "rtld: _get_dir_list(): "
					"RPATH(%s)=%s\n",
					(NAME(lm) ? NAME(lm) : _proc_name),
					RPATH(lm)));
				_run_list = _make_dir_list(RPATH(lm));
			}
			dirlist = _run_list;
			plmp = lm;
		}
		break;
	case DEFAULT:
		dirlist = LM_DFLT_DIRS(lm);
		break;
	default:
		dirlist = (Pnode *)0;
		break;
	}
	return (dirlist);
}

/*
 * Build list of directory names to search.
 */
Pnode *
_make_dir_list(const char * list)
{
	int len = 0;
	int ndx;
	int flen;
	register char *dirs;
	register Pnode *dir_list = (Pnode *)0;
	register Pnode *p1, *p2 = (Pnode *)0;

	PRF_MCOUNT(48, _make_dir_list);
	len = strlen(list);
	if ((dir_list = (Pnode *) _rtmalloc((2*len) +
	    (NODENUM * sizeof (Pnode)))) == 0)
		return ((Pnode *)0);
	dirs = (char *)dir_list + (NODENUM * sizeof (Pnode));
	for (p1 = dir_list, ndx = 0; *list; ndx++) {
		if (*list == ';')
			++list;
		p1->p_name = dirs;
		p2 = p1;
		if (ndx >= NODENUM) {
			/*
			 * Allocate another set of pathnodes.
			 */
			if ((p1->p_next = (Pnode *)_rtmalloc(NODENUM *
			    sizeof (Pnode))) == 0)
				return ((Pnode *)0);
			ndx = 0;
		} else
			p1->p_next = p1 + 1;
		p1 = p1->p_next;
		if (*list == ':') {
			*dirs++ = '.';
			flen = 1;
		} else {
			flen = 0;
			while (*list && *list != ':' && *list != ';') {
				*dirs++ = *list++;
				flen++;
			}
		}
		*dirs++ = '\0';
		p2->p_len = flen;
		if (*list)
			list++;
	}
	return ((Pnode *)dir_list);
}
