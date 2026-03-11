#ifndef lint
static char sccsid[]= "@(#)state.c 1.2 87/12/21 Copyr 1986 Sun Micro";
#endif lint

/*
 *	Copyright (c) 1986 by Sun Microsystems, Inc
 */


#include "defs.h"
#include <setjmp.h>

static jmp_buf          long_jump;
static int		built_this_run = 0;

/*
 *	Check if .make.state has changed
 *	If it has we reread it
 */
void
check_read_state_file()
{
	register Timetype	previous= cached_names.make_state->stat.time;
	register Makefile_type	save_makefile_type;
	register Property	makefile;

	cached_names.make_state->stat.time= FILE_NO_TIME;
	if ((exists(cached_names.make_state) == FILE_DOESNT_EXIST) ||
	    (cached_names.make_state->stat.time == previous))
		return;
	save_makefile_type= makefile_type;
	makefile_type= rereading_statefile;
	/* Make sure we clear the old cached contents of .make.state */
	makefile= maybe_append_prop(cached_names.make_state, makefile_prop);
	if (makefile->body.makefile.contents != NULL) {
		Free(makefile->body.makefile.contents);
		makefile->body.makefile.contents= NULL;
	};
	if (read_trace_level > 1)
		flag.trace_reader= true;
	(void)read_simple_file(cached_names.make_state, false, false, false, false, false, true);
	flag.trace_reader= false;
	makefile_type= save_makefile_type;
}

/*
 *	Apply a function to each element on a dependency list
 *	Abort when the function fails
 */
static int
map_dependencies(lines, fn, arg)
	register Property	lines;
	register int		(*fn) ();
	register Name		arg;

{
	register Dependency     dependency;
	register int            result;

	if (lines != NULL)
		for (dependency= lines->body.line.dependencies;
		     dependency != NULL;
		     dependency= dependency->next)
			if (result= (*fn) (dependency, arg))
				return(result);
	return(0);
}

/*
 *	Passed to map_dependencies()
 *	This finds out if there are any dependencies that should be save in .make.state
 */
static int
check_for_dependencies(dependency)
	register Dependency	dependency;
{
	return(is_false(dependency->stale)
	       && (dependency->name != cached_names.force)
#ifndef PRINT_EXPLICIT_DEPEN
	       && is_true(dependency->automatic)
#endif
	      );
}

#define LONGJUMP_VALUE 17
#define xfwrite(string, length, fd) {if (fwrite(string, 1, length, fd) == 0) \
					longjmp(long_jump, LONGJUMP_VALUE);}
#define xputc(ch, fd) {if (putc(ch, fd) == EOF) longjmp(long_jump, LONGJUMP_VALUE);}
#define xfputs(string, fd) fputs(string, fd)

/*
 *	Passed to map_dependencies()
 *	Will print a dependency list for automatic entries
 */
static int
print_auto_depes(dependency, fd)
	register Dependency	dependency;
	register FILE		*fd;
{
	if (is_false(dependency->automatic) ||
	    is_true(dependency->stale) ||
	    (dependency->name == cached_names.force))
		return(0);
	xfwrite(dependency->name->string, (int)dependency->name->hash.length, fd);
	/* Check if the dependency line is too long. If so break it and start a */
	/* new one */
	if ((line_length += dependency->name->hash.length + 1) > 450) {
		line_length= 0;
		xputc(NEWLINE, fd);
		if (built_this_run) {
			xfputs(cached_names.built_last_make_run->string, fd);
			xputc(COLON, fd);
			xputc(NEWLINE, fd);
		};
		xfputs(target_name, fd);
		xputc(COLON, fd);
		xputc(TAB, fd);
	} else {
		xfputs(" ", fd);
	};
	return(0);
}

/*
 *	Write a new  version of .make.state
 */
void
write_state_file()
{
	register int		n;
	register int		m;
	register Boolean	name_printed;
	register Name		np;
	register Cmd_line	cp;
	register FILE		*fd;
	register Property	lines;
	Property		cmd;
	Boolean			has_recursive;
	Boolean			entry_found;
	String			str;
	char			buffer[MAXPATHLEN];
	char			buf[MAXPATHLEN];
	register int		attempts= 0;
	Dependency		dp;
        char                    *curr_top_targ = (char *) NULL;

	if (is_false(rewrite_statefile) ||
	    is_false(command_changed) ||
	    is_false(flag.keep_state) ||
	    is_true(flag.do_not_exec_rule) ||
	    is_true(flag.report_dependencies))
		return;
	if ((fd= fopen(cached_names.make_state->string, "w")) == NULL)
		fatal("Could not open statefile `%s': %s",
			cached_names.make_state->string, errmsg(errno));
	(void)fchmod(fileno(fd), 0666);
	/* Lock the file for writing */
	lock_file(cached_names.make_state->string);
	/* Set a trap for failed writes. If a write fails the routine will try */
	/* saving the .make.state */
	/* file under another name in /tmp */
	if (setjmp(long_jump)) {
		(void)fclose(fd);
		if (attempts++ > 5) {
			if (lock_file_name != NULL) {
				(void)unlink(lock_file_name);
				lock_file_name = NULL;
			};
			fatal("Giving up on writing statefile");
		};
		sleep(10);
		(void)sprintf(buffer, "/tmp/.make.state.%d", getpid());
		if ((fd= fopen(buffer, "w")) == NULL)
			fatal("Could not open statefile `%s': %s", buffer,
				errmsg(errno));
		warning("Initial write of statefile failed. Trying again on %s",
			buffer);
	};

	/* Write the version stamp */
	xfwrite(cached_names.make_version->string,
		(int)cached_names.make_version->hash.length,
		fd);
	xputc(COLON, fd);
	xputc(TAB, fd);
	xfwrite(cached_names.current_make_version->string,
		(int)cached_names.current_make_version->hash.length,
		fd);
	xputc(NEWLINE, fd);

	report_recursive_init();
	/* Go thru all targets and dump their dependencies and command used */
	for (n= HASHSIZE - 1; n >= 0; n--)
	    for (np= hashtab[n]; np != NULL; np= np->next) {
		/* Check if any .RECURSIVE lines should be written */
		if (is_true(np->has_recursive_dependency)) {
		    /* Go thru the property list and dump all */
		    /* .RECURSIVE lines */
		    has_recursive = false;
		    entry_found = true;
		    while (entry_found){
			    entry_found = false;
			    init_string_from_stack(str, buf);
			    append_string(np->string, &str, FIND_LENGTH);
			    append_string(":", &str, 1);
			    for (lines= get_prop(np->prop, recursive_prop);
				 lines != NULL;
				 lines= get_prop(lines->next, recursive_prop)){
				    /*
				     * if entry is already in depinfo
				     * file,  ignore it
				     */
				    if (lines->body.recursive.in_depinfo)
				      continue;
				    if (curr_top_targ == NULL){
					    curr_top_targ = (char *)
					      strdup(lines->
						     body.recursive.top_targ);
				    }
				    /*
				     * If this entry's top_targ is not the
				     * current top_targ,  continue
				     */
				    if (strcmp(lines->
					       body.recursive.top_targ,
					       curr_top_targ) != 0)
				      continue;
				    has_recursive = true;
				    entry_found = true;
				    lines->body.recursive.in_depinfo=true;
				    /* Write the .RECURSIVE line */
				    append_string(" ", &str, 1);
				    append_string(cached_names.recursive->
						  string, &str, FIND_LENGTH);
				    append_string(" ", &str, 1);
				    /* Directory the recursive make ran in */
				    append_string(lines->
						  body.recursive.directory->
						  string,
						  &str, FIND_LENGTH);
				    append_string(" ", &str, 1);
				    /* Target made there */
				    append_string(lines->
						  body.recursive.target->
						  string,
						  &str, FIND_LENGTH);
				    
				    dp = lines->body.recursive.makefiles;
				    append_string(" ", &str, 1);
				    append_string(dp->name->string, &str,
						  FIND_LENGTH);
			    }
			    if (curr_top_targ != NULL){
				    append_string(" ", &str, 1);
				    append_string(DEPINFO_FMT_VERSION, &str, 
						  FIND_LENGTH);
				    append_string("$", &str, 1);
				    append_string(np->string, &str, 
						  FIND_LENGTH);
				    append_string("$", &str, 1);
				    append_string(curr_top_targ, &str, 
						  FIND_LENGTH);
				    /*
				     * If this target was build during this 
				     * run, then remove all its old .RECURSIVE
				     * entries from the .nse_depinfo list.
				     * Then, if the target has any new 
				     * .RECURSIVEs, enter them.
				     */
				    cmd = get_prop(np->prop, line_prop);
				    if (is_true(np->has_built)) {
					    remove_recursive_dep(np->string, 
							       curr_top_targ);
				    }
				    if (has_recursive && np->has_built) {
					    report_recursive_dep(str.buffer.start);
				    }
				    if (is_true(str.free_after_use)) {
					    Free(str.buffer.start);
				    }
				    curr_top_targ = (char *)NULL;
			    }
		    }
		} else if (is_true(np->has_built)) {
		    remove_recursive_dep(np->string, curr_top_targ);
		}
		/* If the target has no command used nor dependencies */
		/* we can go to the next one */
		if ((lines= get_prop(np->prop, line_prop)) == NULL)
			continue;
		/* If this target is a special target - don't print */
		if (np->special_reader != no_special)
			continue;
		/* Find out if any of the targets dependencies should */
		/* be written to .make.state */
		m= map_dependencies(lines, check_for_dependencies, (Name) NULL);
		/* only print if dependencies listed or non-sccs command */
		if (m ||
		    ((lines->body.line.command_used != NULL) &&
		     is_false(lines->body.line.sccs_command))) {
			name_printed= false;
			/* If this target was built during this make */
			/* run we mark it */
			built_this_run= 0;
			if (is_true(np->has_built)) {
				built_this_run= 1;
				xfwrite(cached_names.built_last_make_run->string,
					(int)cached_names.built_last_make_run->hash.length,
					fd);
				xputc(COLON, fd);
				xputc(NEWLINE, fd);
			};
			/* If the target has dependencies we dump them */
			target_name= np->string;
			if (np->has_long_member_name)
				target_name= get_prop(np->prop, long_member_name_prop)
					->body.long_member_name.member_name->string;
			if (m) {
				xfputs(target_name, fd);
				xputc(COLON, fd);
				xfputs("\t", fd);
				name_printed= true;
				line_length= 0;
				(void)map_dependencies(lines,
						       print_auto_depes,
						       (Name) fd);
				xfputs("\n", fd);
			};
			/* If there is a command used we dump it */
			if (lines->body.line.command_used != NULL) {
				/* Only write the target name if it */
				/* wasnt done for the dependencies */
				if (is_false(name_printed)) {
					xfputs(target_name, fd);
					xputc(COLON, fd);
					xputc(NEWLINE, fd);
				};
				/* Write the command lines. Prefix each */
				/* textual line with a tab */
				for (cp= lines->body.line.command_used; cp != NULL; cp= cp->next) {
					char                   *csp;
					int                     n;
					xputc(TAB, fd);
					if (cp->command_line != NULL)
						for (csp= cp->command_line->string,
							n= cp->command_line->hash.length;
						     n > 0;
						     n--, csp++) {
							xputc(*csp, fd);
							if (*csp == NEWLINE)
								xputc(TAB, fd);
						};
					xputc(NEWLINE, fd);
				};
			};
		};
	    };
	report_recursive_done();
	if (fclose(fd) == EOF)
		longjmp(long_jump, LONGJUMP_VALUE);
	if (lock_file_name != NULL) {
		(void)unlink(lock_file_name);
		lock_file_name = NULL;
	};
}

/*
 *	Read the temp file used for reporting dependencies to make
 */
void
read_dependency_file(filename)
	register Name		filename;
{
	register Makefile_type	save_makefile_type;

	if (filename == NULL)
		return;
	filename->stat.time= FILE_NO_TIME;
	if (exists(filename) > FILE_DOESNT_EXIST) {
		save_makefile_type= makefile_type;
		makefile_type= reading_cpp_file;
		if (read_trace_level > 1)
			flag.trace_reader= true;
		temp_file_number++;
		(void)read_simple_file(filename, false, false, false, false, false, false);
		flag.trace_reader= false;
		makefile_type= save_makefile_type;
	};
}
