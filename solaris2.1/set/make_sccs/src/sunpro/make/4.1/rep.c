#ident "@(#)rep.c 1.5 89/07/24 Copyright 1987,1988 Sun Micro"

/*
 *	rep.c
 *
 *	This file handles the .nse_depinfo file
 */

/*
 * Included files
 */ 
#include "defs.h"
#include "report.h"

/*
 * Static variables
 */
static	Recursive_make	recursive_list;
static	Recursive_make	*bpatch = &recursive_list;
static	Boolean		changed;

/*
 * File table of contents
 */
extern	void		report_recursive_init();
extern	void		report_recursive_dep();
extern	Recursive_make	find_recursive_target();
extern	void		remove_recursive_dep();
extern	void		report_recursive_done();
extern	void		gather_recursive_deps();


/*
 *	report_recursive_init()
 *
 *	Read the .nse_depinfo file and make a list of all the
 *	.RECURSIVE entries.
 *
 *	Parameters:
 *
 *	Static variables used:
 *		bpatch		Points to slot where next cell should be added
 *
 *	Global variables used:
 *		recursive_name	The Name ".RECURSIVE", compared against
 */
void
report_recursive_init()
{
	FILE		*fp;
	char		*search_dir;
	char		*colon;
	char		*dollar; 
	char		*line;
	char		*bigger_line;
	int		line_size, line_index;
	char		nse_depinfo[MAXPATHLEN];
	Recursive_make	rp;
	/*
	 * This routine can be called more than once,  don't do
	 * anything after the first time
	 */
	if (depinfo_already_read) {
		return;
	} else {
		depinfo_already_read = true;
	}
					
	search_dir = getenv("NSE_DEP");
	if (search_dir == NULL) {
		return;
	}
	(void) sprintf(nse_depinfo, "%s/%s", search_dir, NSE_DEPINFO);
	fp = fopen(nse_depinfo, "r");
	if (fp == NULL) {
		return;
	}
	line_size = MAXPATHLEN;
	line_index = line_size - 1;
	line = getmem(line_size);
	while (fgets(line, line_size, fp) != NULL ) {
		while (strlen(line) == line_index) {
			if (line[strlen(line) - 1] == '\n') {
				continue;
			}
			bigger_line = getmem(2 * line_size);
			strcpy(bigger_line, line);
			retmem(line);
			line = bigger_line;
			if (fgets(&line[line_index], line_size, fp) == NULL)
				continue;
			line_index = 2 * line_index;
			line_size = 2 * line_size;
		}

		colon = strchr(line, (int) colon_char);
		if (colon == NULL) {
			continue;
		}
		dollar = strchr(line, (int) dollar_char);
		line[strlen(line) - 1] = (int) nul_char;
		if (IS_EQUALN(&colon[2], recursive_name->string,
	            (int) recursive_name->hash.length)) {
			/*
			 * If this entry is an old entry, ignore it
			 */
			if (dollar == NULL ||
			    !IS_EQUALN(DEPINFO_FMT_VERSION, (dollar+1)-VER_LEN,
			    VER_LEN)){
				continue;
			    }
			rp = ALLOC(Recursive_make);
			(void) memset((char *) rp, 0, sizeof (Recursive_make_rec));
			/*
			 * set conditional_macro_string if string is present
			 */
			rp->oldline = strdup(line);
			if ( dollar != NULL ){
				rp->cond_macrostring = 
				    strdup(dollar-strlen(DEPINFO_FMT_VERSION) + 1);
			}
			/* 
			 * get target name into recursive struct
			 */
			*colon = (int) nul_char;
			rp->target = strdup(line);
			*bpatch = rp;
			bpatch = &rp->next;
		}
	}
	(void) fclose(fp);
}

#ifndef COMPILING_MAKESH
/*
 *	report_recursive_dep(target, line)
 *
 *	Report a target as recursive.
 *
 *	Parameters:
 *		line		Dependency line reported
 *
 *	Static variables used:
 *		bpatch		Points to slot where next cell should be added
 *		changed		Written if report set changed
 */
void
report_recursive_dep(target, line)
	Name		target;
	char		*line;
{
	Recursive_make	rp;
	char		rec_buf[STRING_BUFFER_LENGTH];
	String_rec	string;

	INIT_STRING_FROM_STACK(string, rec_buf);
	cond_macros_into_string(target, &string);
	/* 
	 * find an applicable recursive entry, if there isn't one, create it
	 */
	rp = find_recursive_target(target);
	if (rp == NULL) {
		rp = ALLOC(Recursive_make);
		(void) memset((char *) rp, 0, sizeof (Recursive_make_rec));
                rp->target = target->string;
		rp->newline = strdup(line);
		rp->cond_macrostring = strdup(rec_buf);
		*bpatch = rp;
		bpatch = &rp->next;
		changed = true;
	} else {
		if ((rp->oldline != NULL) && !IS_EQUAL(rp->oldline, line)) {
			rp->newline = strdup(line);
			changed = true;
		}
		rp->removed = false;
	}
}
#endif COMPILING_MAKESH

/*
 *	find_recursive_target(target)
 *
 *	Search the list for a given target.
 *
 *	Return value:
 *				The target cell
 *
 *	Parameters:
 *		target		The target we need
 *		top_level_target more info used to determinde the 
 *				 target we need
 *
 *	Static variables used:
 *		recursive_list	The list of targets
 */
Recursive_make
find_recursive_target(target)
	Name		target;
{
	Recursive_make	rp;
	String_rec	string;
	char		rec_buf[STRING_BUFFER_LENGTH]; 

	INIT_STRING_FROM_STACK(string, rec_buf);
	cond_macros_into_string(target, &string);

	for (rp = recursive_list; rp != NULL; rp = rp->next) {
		/* 
		 * If this entry has already been removed, ignore it.
		 */
		if (rp->removed)
			continue;
		/* 
		 * If this target, and the target on the list are the same
		 * and if one of them contains conditional macro info, while
		 * the other doesn't,  remove this entry from the list of
		 * recursive entries.  This can only happen if the Makefile
		 * has changed to no longer contain conditional macros.
		 */
		if (IS_EQUAL(rp->target, target->string)) {
			if (rp->cond_macrostring[VER_LEN] == '\0' &&
			    string.buffer.start[VER_LEN] != '\0'){
				rp->removed = true;
				continue;
			} else if (rp->cond_macrostring[VER_LEN] != '\0' &&
			    string.buffer.start[VER_LEN] == '\0'){
				rp->removed = true;
				continue;
			} 
		}
		/*
		 * If this is not a VERS2 entry,  only need to match
		 * the target name.  toptarg information from VERS1 entries
		 * are ignored.
		 */
		if (IS_EQUALN(DEPINFO_FMT_VERSION, string.buffer.start,
		    VER_LEN)) { 
			if (IS_EQUAL(rp->cond_macrostring, 
			    string.buffer.start) &&
			    IS_EQUAL(rp->target, target->string))
				return rp;
		} else {
			if (IS_EQUAL(rp->target, target->string)) {
				return rp;
			}
		}
	}
	return NULL;
}

#ifndef COMPILING_MAKESH
/*
 *	remove_recursive_dep(target, top_level_target)
 *
 *	Mark a target as no longer recursive.
 *
 *	Parameters:
 *		target		The target we want to remove
 *		top_level_target target we want to remove must be built from 
 *				 the same top level target
 *
 *	Static variables used:
 *		changed		Written if report set changed
 */
void
remove_recursive_dep(target)
	Name		target;
{
	Recursive_make	rp;

	rp = find_recursive_target(target);

	if ( rp != NULL ) {
		rp->removed = true;	
		changed = true;
	}
}
#endif COMPILING_MAKESH

#ifdef NSE
/*
 *	report_recursive_done()
 *
 *	Write the .nse_depinfo file.
 *
 *	Parameters:
 *
 *	Static variables used:
 *		recursive_list	The list of targets
 *		changed		Written if report set changed
 *
 *	Global variables used:
 *		recursive_name	The Name ".RECURSIVE", compared against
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
	char		*line;
	char		*bigger_line;
	int		line_size, line_index;
	int		lock_err;
	Recursive_make	rp;

	if (changed == false) {
		return;
	}
	search_dir = getenv("NSE_DEP");
	if (search_dir == NULL) {
		return;
	}
	(void) sprintf(nse_depinfo, "%s/%s", search_dir, NSE_DEPINFO);
	(void) sprintf(tmpfile, "%s.%d", nse_depinfo, getpid());
	ofp = fopen(tmpfile, "w");
	if (ofp == NULL) {
		(void) fprintf(stderr,
			       "Cannot open `%s' for writing\n",
			       tmpfile);
		return;
	}
	(void) sprintf(nse_depinfo_lockfile, 
		       "%s/%s", search_dir, NSE_DEPINFO_LOCK);
	if ( lock_err = file_lock(nse_depinfo, 
				  nse_depinfo_lockfile, 
				  &nse_depinfo_locked, 0)) {
		(void) fprintf( stderr,
			       "%s %s\n%s%d %s\n", 
			       "writing .RECURSIVE lines to ",
			       tmpfile,
			       "To recover, merge .nse_depinfo.",
			       getpid(),
			       "with .nse_depinfo");
	}

	if (nse_depinfo_locked) {
		ifp = fopen(nse_depinfo, "r");
		if (ifp != NULL) {
			/*
			 * Copy all the non-.RECURSIVE lines from 
			 * the old file to the new one.
			 */
			line_size = MAXPATHLEN;
			line_index = line_size - 1;
			line = getmem(line_size);
			while (fgets(line, line_size, ifp) != NULL ) {
				while (strlen(line) == line_index) {
					if (line[strlen(line) - 1] == '\n') {
						continue;
					}
					bigger_line = getmem(2 * line_size);
					strcpy(bigger_line, line);
					retmem(line);
					line = bigger_line;
					if (fgets(&line[line_index], 
						  line_size, ifp) == NULL)
					  continue;
					line_index = 2 * line_index;
					line_size = 2 * line_size;
				}

				space = strchr(line, (int) space_char);
				if (space != NULL && 
				    IS_EQUALN(&space[1],
					      recursive_name->string,
					      (int) recursive_name->hash.length)) {
					continue;
				}
				(void) fprintf(ofp, "%s", line);
			}
			(void) fclose(ifp);
		}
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
			(void) fprintf(ofp, "%s\n", data);
		}
	}
	(void) fclose(ofp);

	if (nse_depinfo_locked) {
		(void) rename(tmpfile, nse_depinfo);
		(void) unlink(nse_depinfo_lockfile);
		nse_depinfo_locked = false;
		nse_depinfo_lockfile[0] = '\0';
		(void) chmod(nse_depinfo, 0666);
	}
}
#endif NSE

#ifndef COMPILING_MAKESH
/* gather_recursive_deps()
 *
 *	Create or update list of recursive targets.  
 */
void
gather_recursive_deps()
{
	register int		n;
	register Name		np;
	String_rec		rec;
	char			rec_buf[STRING_BUFFER_LENGTH];
	register Property	lines;
	Boolean			has_recursive;
	Dependency		dp;

	report_recursive_init();

	/* Go thru all targets and dump recursive dependencies */
	for (n = hashsize - 1; n >= 0; n--)
	    for (np = hashtab[n]; np != NULL; np = np->next) {
		if (np->has_recursive_dependency){
			has_recursive = false;
			/* 
			 * start .RECURSIVE line with target:
			 */
			INIT_STRING_FROM_STACK(rec, rec_buf);
			append_string(np->string, &rec, FIND_LENGTH);
			append_char((int) colon_char, &rec);
			append_char((int) space_char, &rec);
			
			for (lines = get_prop(np->prop,recursive_prop); 
			    lines != NULL;
			    lines = get_prop(lines->next, recursive_prop)) {
				/* 
				 * if entry is already in depinfo
				 * file or entry was not built, ignore it
				 */
				if (lines->body.recursive.in_depinfo)
					continue;
				if (!lines->body.recursive.has_built)
					continue;
				has_recursive = true;
				lines->body.recursive.in_depinfo=true;
				
				/* 
				* Write the remainder of the
				* .RECURSIVE line 
				*/
				append_string(recursive_name->string, &rec, 
				    FIND_LENGTH);
				append_char((int) space_char, &rec);
				append_string(lines->body.recursive.directory->
				    string, &rec, FIND_LENGTH);
				append_char((int) space_char, &rec);
				append_string(lines->body.recursive.target->
				    string, &rec, FIND_LENGTH);
				append_char((int) space_char, &rec);
				
				/* Complete list of makefiles used */
				for (dp = lines->body.recursive.makefiles; 
				    dp != NULL; 
				    dp = dp->next) {
					append_string(dp->name->string, &rec, 
					    FIND_LENGTH);
					append_char((int) space_char, &rec);
				}
			}  
			/* 
			 * dump list of conditional targets,
			 * and report recursive entry, if needed
			 */
			cond_macros_into_string(np, &rec);
			if (has_recursive){
				report_recursive_dep(np, rec.buffer.start);
			}

		} else if ( np->has_built ) {
			remove_recursive_dep(np);
		}
	}
}
#endif
