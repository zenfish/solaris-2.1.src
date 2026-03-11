#ifndef lint
static char sccsid[]= "@(#)rep.c 1.2 87/12/21 Copyr 1987 Sun Micro";
#endif lint

/*
 *	Copyright (c) 1987 by Sun Microsystems, Inc
 */

#include "defs.h"
#include "report.h"

#define strdup(str)	strcpy(malloc(strlen(str) + 1), str)

struct	recursive {
	struct	recursive *next;	/* Linked list */
	char	*target;		/* Name of target */
	char	*oldline;		/* Original line in .nse_depinfo */
	char	*newline;		/* New line in .nse_depinfo */
	char	*top_level_target;	/* top level target in this build */
	Boolean	removed;		/* This target is no longer recursive */
};

static	struct	recursive *recursive_list;
static	struct	recursive **bpatch = &recursive_list;
static	char	dotrecur[] = ".RECURSIVE";
static	Boolean	changed;

static	struct	recursive	*find_recursive_target();
extern	char	*strcpy();

/* 
 * Read the .nse_depinfo file and make a list of all the
 * .RECURSIVE entries.
 */
void
report_recursive_init()
{
	FILE		*fp;
	char		*search_dir;
	char		*colon;
	char		*dollar1, *dollar2;
	char		buf[MAXPATHLEN];
	char		line[MAXPATHLEN];
	char		nse_depinfo[MAXPATHLEN];
	int		n;
	int		len;
	String		str;
	struct	recursive *rp;

	search_dir = getenv("NSE_DEP");
	if (search_dir == NULL) {
		return;
	}
	(void)sprintf(nse_depinfo, "%s/%s", search_dir, NSE_DEPINFO);
	fp = fopen(nse_depinfo, "r");
	if (fp == NULL) {
		return;
	}
	len = strlen(dotrecur);
	while (fgets(line, sizeof(line), fp) != NULL) {
		/*
		 * Handle very long lines. 
		 */
		init_string_from_stack(str, buf);
		n = strlen(line);
		append_string(line, &str, n);
		while (n == sizeof(line) - 1 && line[n-2] != '\n') {
			if (fgets(line, sizeof(line), fp) != NULL) {
				append_string(line, &str, n - 1);
				n = strlen(line);
			} else {
				goto done;
			}
		}
		colon = index(str.buffer.start, ':');
                dollar1 = index(str.buffer.start, '$');
                if ( dollar1 != NULL ){
			dollar2 = index(&dollar1[1], '$');
		}
		if (colon == NULL) {
			continue;
		}
		str.text.p--;		
		*str.text.p = '\0';		/* Get rid of newline */
		if (strncmp(&colon[2], dotrecur, len) == 0) {
			rp = (struct recursive *)
			    calloc(sizeof(struct recursive), 1);
			rp->oldline = strdup(str.buffer.start);
			if ( dollar1 != NULL ){
				rp->top_level_target = strdup(&dollar2[1]);
				*dollar2 = '\0';
				rp->target = strdup(&dollar1[1]);
			} else {
				*colon = '\0';
				rp->target = strdup(str.buffer.start);
			}
			*colon = ':';
			*bpatch = rp;
			bpatch = &rp->next;
		}
		if (is_true(str.free_after_use)) {
			Free(str.buffer.start);
		}
	}
done:
	(void)fclose(fp);
}

/*
 * Report a target as recursive.
 */
void
report_recursive_dep(line)
	char		*line;
{
	char		*colon;
        char            *dollar1, *dollar2;
	char		*top_level_target;
	char		*target;
	struct	recursive *rp;

	colon = index(line, ':');
	if (colon == NULL) {
		return;
	}
        /*
	 * parse the version$targ$toptarg field
	 */
	dollar1 = index(line, '$');
	if ( dollar1 != NULL ){
		dollar2 = index(&dollar1[1], '$');

		top_level_target = strdup(&dollar2[1]);

		*dollar2 = '\0';
		target = strdup(&dollar1[1]);
		*dollar2 = '$';
	}
	rp = find_recursive_target(target, top_level_target);
	if (rp == NULL) {
		rp = (struct recursive *) calloc(sizeof(struct recursive), 1);
		if ( dollar1 != NULL )
		  rp->top_level_target = top_level_target;
		rp->target = strdup(line);
		*colon = ':';
		rp->newline = strdup(line);
		*bpatch = rp;
		bpatch = &rp->next;
		changed = true;
	} else {
		*colon = ':';
		if (strcmp(rp->oldline, line) != 0) {
			rp->newline = strdup(line);
			changed = true;
		}
		rp->removed = false;
	}
}

/*
 * Search the list for a given target.
 * If not found, add a target.
 */
static	struct	recursive *
find_recursive_target(target, top_level_target)
	char		*target;
     char		*top_level_target;
{
	struct	recursive *rp;

	for (rp = recursive_list; rp != NULL; rp = rp->next) {
		/*
		 * Pre-version1 format, there is no top_level_target
		 * in recursive_struct
		 */
		if ((strcmp(rp->target, target) == 0) &&
		    rp->top_level_target == NULL)
		  return rp;
		/*
		 * In the case of a target which is no longer
		 * recursive, this allows all instances to be removed
		 */
		if ((strcmp(rp->target, target) == 0) &&
		    top_level_target == NULL)
		  if (!rp->removed) {
			  return rp;
		  } else {
			  continue;
		  }
		/*
		 * Both target and top level target are present
		 */
		if ((strcmp(rp->target, target) == 0) &&
		    (strcmp(rp->top_level_target, top_level_target) == 0))
                    return rp;
	}
	return NULL;
}

/*
 * Mark a target as no longer recursive.
 */
void
remove_recursive_dep(target, top_level_target)
	char		*target;
	char		*top_level_target;
{
	struct	recursive *rp;

	rp = find_recursive_target(target, top_level_target);
	/*
	 * remove ALL entries for targ of top_level_target is NULL
	 */
	if (top_level_target == NULL){
		while (rp != NULL) {
			if (rp != NULL) {
				rp->removed = true;
				changed = true;
			}
			rp = find_recursive_target(target, NULL);
		}
	} else {
		if (rp != NULL) {
			rp->removed = true;
			changed = true;
		}
	}
}

/*
 * Write the .nse_depinfo file.
 */
void
report_recursive_done()
{
	FILE		*ifp;
	FILE		*ofp;
	char		*space;
	char		*search_dir;
	char		*data;
	char		nse_depinfo[MAXPATHLEN];
	char		tmpfile[MAXPATHLEN];
	char		lockfile[MAXPATHLEN];
	char		line[MAXPATHLEN];
	char		*err;
	int		n;
	int		len;
	struct	recursive *rp;

	if (changed == false) {
		return;
	}
	search_dir = getenv("NSE_DEP");
	if (search_dir == NULL) {
		return;
	}
	(void)sprintf(nse_depinfo, "%s/%s", search_dir, NSE_DEPINFO);
	(void)sprintf(tmpfile, "%s.%d", nse_depinfo, getpid());
	ofp = fopen(tmpfile, "w");
	if (ofp == NULL) {
		(void)fprintf(stderr, "Cannot open `%s' for writing\n", tmpfile);
		return;
	}
	(void)sprintf(lockfile, "%s/%s", search_dir, NSE_DEPINFO_LOCK);
	err = file_lock(nse_depinfo, lockfile, 0);
	if (err) {
		(void)fprintf(stderr, "%s\n", err);
		return;
	}
	ifp = fopen(nse_depinfo, "r");
	if (ifp != NULL) {
		/*
		 * Copy all the non-.RECURSIVE lines from the old file to
		 * the new one.  Skip over very long .RECURSIVE lines.
		 */
		len = strlen(dotrecur);
		while (fgets(line, sizeof(line), ifp) != NULL) {
			space = index(line, ' ');
			if (space != NULL && 
			    strncmp(&space[1], dotrecur, len) == 0) {
				n = strlen(line);
				while (n == sizeof(line) - 1 && 
				    line[n-2] != '\n') {
					if (fgets(line, sizeof(line), ifp) == NULL) {
						goto done;
					}
					n = strlen(line);
				}
				continue;
			}
			(void)fprintf(ofp, "%s", line);
		}
done:
		(void)fclose(ifp);
	}

	/*
	 * Write out the .RECURSIVE lines.
	 */
	for (rp = recursive_list; rp != NULL; rp = rp->next) {
		if (rp->removed) {
			continue;
		}
		if (rp->newline != NULL) {
			data = rp->newline;
		} else {
			data = rp->oldline;
		}
		if (data != NULL) {
			(void)fprintf(ofp, "%s\n", data);
		}
	}
	(void)fclose(ofp);
	(void)rename(tmpfile, nse_depinfo);
	(void)unlink(lockfile);
	(void)chmod(nse_depinfo, 0666);
}
