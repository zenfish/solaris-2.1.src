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
#include <string.h>
#include <sys/types.h>
#include <sys/param.h>
#include "makestate.h"

/*
 * Add a item to a linked list of strings.
 */
void
nse_makestate_add(bpatchp, str)
	Stritem		**bpatchp;
	char		*str;
{
	Stritem		*bpatch;
	Stritem		si;

	if (getenv(SUNPRO_DEPENDENCIES) == NULL) {
		return;
	}
	bpatch = *bpatchp;
	si = NEW(Stritem);
	si->str = STRDUP(str);
	*bpatch = si;
	bpatch = &si->next;
	*bpatchp = bpatch;
}

/*
 * Given a list of strings write them to the .make.state
 * tmpfile in the form of dependencies.  The tmpfile is
 * given by the SUNPRO_DEPENDENCIES environment variable.
 */
void
nse_makestate_done(si)
	Stritem		si;
{
	FILE		*ofp;
	char		*tmpfile;
	char		*space;
	char		*target;
	char		*err;
	char		lockfile[MAXPATHLEN];

	tmpfile = getenv(SUNPRO_DEPENDENCIES);
	if (tmpfile == NULL) {
		return;
	}
	space = strchr(tmpfile, ' ');
	if (space == NULL) {
		return;
	}
	*space = '\0';
	target = &space[1];

	sprintf(lockfile, "%s.lock", tmpfile);
	err = file_lock(tmpfile, lockfile, 0);
	if (err) {
		fprintf(stderr, "%s\n", err);
		return;
	}
	ofp = fopen(tmpfile, "a");
	if (ofp == NULL) {
		return;
	}

	if (si != NULL) {
		fprintf(ofp, "%s: ", target);
		while (si != NULL) {
			fprintf(ofp, " %s", si->str);
			si = si->next;
		}
		fprintf(ofp, "\n");
	}
	fclose(ofp);
	unlink(lockfile);
	*space = ' ';
}
