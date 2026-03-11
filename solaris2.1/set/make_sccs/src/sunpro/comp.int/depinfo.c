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

/*
 * If appropriate, keep a linked list of names.
 */
void
nse_depinfo_add(bpatchp, str)
	Stritem		**bpatchp;
	char		*str;
{
	Stritem		*bpatch;
	Stritem		si;

	if (getenv(NSE_DEP) == NULL) {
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
 * Edit the list of names into the .nse_depinfo file.
 * Read the .nse_depinfo file and copy each line that does
 * not match the target that we have here.
 * Lock the file to avoid simultaneous update.
 */
void
nse_depinfo_done(si, suffix)
	Stritem		si;
	char		*suffix;
{
	FILE		*ifp;
	FILE		*ofp;
	char		*deps;
	char		*space;
	char		*target;
	char		*makesdir;
	char		*err;
	char		targname[MAXPATHLEN];
	char		depinfo[MAXPATHLEN];
	char		tmpfile[MAXPATHLEN];
	char		lockfile[MAXPATHLEN];
	char		line[MAXPATHLEN];
	int		len;

	makesdir = getenv(NSE_DEP);
	if (makesdir == NULL) {
		return;
	}
	deps = getenv(SUNPRO_DEPENDENCIES);
	if (deps == NULL) {
		return;
	}
	space = index(deps, ' ');
	if (space == NULL) {
		return;
	}
	target = &space[1];
	if (suffix != NULL) {
		sprintf(targname, "%s%s", target, suffix);
	} else {
		strcpy(targname, target);
	}

	sprintf(depinfo, "%s/%s", makesdir, DEPINFO);
	sprintf(tmpfile, "%s/cpp.%s.%d", makesdir, DEPINFO, getpid());
	sprintf(lockfile, "%s/%s", makesdir, DEPINFO_LOCK);
	err = file_lock(depinfo, lockfile, 0);
	if (err) {
		fprintf(stderr, "%s\n", err);
		return;
	}
	ofp = fopen(tmpfile, "w");
	if (ofp == NULL) {
		fclose(ifp);
		unlink(lockfile);
		return;
	}
	ifp = fopen(depinfo, "r");
	if (ifp != NULL) {
		/*
		 * Copy the lines that aren't for this file.
		 */
		len = strlen(targname);
		while (fgets(line, sizeof(line), ifp) != NULL) {
			if (strncmp(targname, line, len) != 0 || 
			    line[len] != ':') {
				fprintf(ofp, "%s", line);
			}
		}
		fclose(ifp);
	}

	/*
	 * Write the line for this file.
	 */
	if (si != NULL) {
		fprintf(ofp, "%s:", targname);
		while (si != NULL) {
			fprintf(ofp, " %s", si->str);
			si = si->next;
		}
		fprintf(ofp, "\n");
	}
	fclose(ofp);
	unlink(depinfo);
	rename(tmpfile, depinfo);
	unlink(lockfile);
}
