/*
 * Copyright (c) 1988, Sun Microsystems, Inc.  All Rights Reserved.
 * Sun considers its source code as an unpublished, proprietary
 * trade secret, and it is available only under strict license
 * provisions.  This copyright notice is placed here only to protect
 * Sun in the event the source is deemed a published work.  Dissassembly,
 * decompilation, or other means of reducing the object code to human
 * readable form is prohibited by the license agreement under which
 * this code is provided to the user or company in possession of this
 * copy.

 * RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the 
 * Government is subject to restrictions as set forth in subparagraph 
 * (c)(1)(ii) of the Rights in Technical Data and Computer Software 
 * clause at DFARS 52.227-7013 and in similar clauses in the FAR and 
 * NASA FAR Supplement.
 */

#include <stdio.h>
#include <sys/types.h>
#include <sys/param.h>
#include "makestate.h"

static	Stritem		hdr;
static	Stritem		*bpatch = &hdr;

/*
 * Keep a linked list of directory names.
 * The relocate flag controls whether or not the
 * directory name is adjusted if the compile is being
 * done in a different directory than where the make is
 * being run.
 */
void
nse_depinfo_cpp_add(str)
	char		*str;
{
	Stritem		si;
	char		*makesdir;
	char		*newstr;
	char		*option;
	char		*dir;
	char		curdir[MAXPATHLEN];
	int		makeslen;
	int		curlen;

	makesdir = getenv(NSE_DEP);
	if (makesdir == NULL) {
		return;
	}
#ifdef __STDC__
	(void)getcwd(curdir, MAXPATHLEN);
#else
	getwd(curdir);
#endif
	if (str[0] == '-' && str[1] == 'I' && strcmp(curdir, makesdir) != 0 &&
	    str[2] != '/') {
		option = "-I";
		dir = &str[2];
		/* 
		 * Makefile must have had an "cd xx; cc ..." 
		 * Modify the directory to be relative to make's original
		 * directory by prepending the current directory.
		 */
		makeslen = strlen(makesdir);
		if (strncmp(makesdir, curdir, makeslen) == 0 &&
		    curdir[makeslen] == '/') {
			/*
			 * Curdir is a subdirectory of makesdir.
			 * Keep the value relative.
			 */
			curlen = strlen(curdir);
			newstr = (char *) malloc(strlen(option) + 
			    curlen - makeslen + 1 + strlen(dir) + 1);
			sprintf(newstr, "%s%s/%s", option, 
			    &curdir[makeslen + 1], dir);
		} else {
			/*
			 * Convert to a fully qualified name.
			 */
			newstr = (char *) malloc(strlen(option) + strlen(dir) + 
			    1 + strlen(curdir) + 1);
			sprintf(newstr, "%s%s/%s", option, curdir, dir);
		}
	} else {
		newstr = STRDUP(str);
	}
	nse_depinfo_add(&bpatch, newstr);
	free(newstr);
}

/*
 * Write the list of directories to the .nse_depinfo file.
 */
void
nse_depinfo_cpp_done()
{
	nse_depinfo_done(hdr, "-CPP");
}
