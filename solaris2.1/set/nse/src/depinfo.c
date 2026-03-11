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
#include <string.h>
#include <sys/errno.h>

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
	si->str = strdup(str);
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
	int		copying;
	char		depinfo[MAXPATHLEN];
	char		*deps;
	FILE		*ifp;
	int		len;
	char		line[MAXPATHLEN];
	int		lock_err;
	char		lockfile[MAXPATHLEN];
	char		*makesdir;
	FILE		*ofp;
	char		*space;
	char		*target;
	char		targname[MAXPATHLEN];
	char		tmpfile[MAXPATHLEN];


	makesdir = getenv(NSE_DEP);
	if (makesdir == NULL) {
		return;
	}
	deps = getenv(SUNPRO_DEPENDENCIES);
	if (deps == NULL) {
		return;
	}
	space = strchr(deps, ' ');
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
	lock_err = file_lock(depinfo, lockfile, 0);
	if (lock_err) {
		if (lock_err == EEXIST) {
			fprintf(stderr, "%s %s \n%s %s %s %s\n%s %s %s %s\n",
				"cpp: Error locking", depinfo,
				"Writing dependency information for", targname,
				"to", tmpfile,
				"To recover, merge", tmpfile, "with", depinfo);
		} else {
			fprintf(stderr, "cpp: fatal error: can't lock .nse_depinfo\n");
			exit(1);
		}
	}	  

	ofp = fopen(tmpfile, "w");
	if (ofp == NULL) {
		fprintf(stderr, "%s %s..\n%s %s\n",
		       "Error opening", 
		       tmpfile,
		       "Couldn't write dependency information for", 
		       targname);
		fclose(ifp);
		if (!lock_err) {
			unlink(lockfile); /* if we've locked the file,
					   * we remove the lock.
					   */
		}
		exit(1);
	}

	ifp = NULL;
	if (!lock_err) {
		ifp = fopen(depinfo, "r");
	}

	if (ifp != NULL) {
		/*
		 * Copy the lines that aren't for this file.
		 */
		len = strlen(targname);
		while (fgets(line, MAXPATHLEN, ifp) != NULL) {
			/* if we found the target, but we haven't read
			 * a '\n', keep reading till you find it and skip
			 * all this stuff
			 */
			if ((strncmp(targname, line, len) == 0) && 
			    (line[len] == ':')) {
				/* If this is the target we skip it,
				 * otherwise, we print it.
				 */
				copying = 0;
			} else {
				copying = 1;
			}
				
			do {
				/* keep reading till you reach end of line */
				if (copying) {
					/* copy this line */
					fprintf(ofp, "%s", line);
				}

			} while ( (line[strlen(line) - 1] != '\n') &&
				 (fgets(line, MAXPATHLEN, ifp) != NULL));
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

	if (!lock_err) {
		unlink(depinfo);
		rename(tmpfile, depinfo);
		unlink(lockfile);
	}
}
