#ident "@(#)globals.c 1.3 89/07/24 Copyright 1988 Sun Micro"
/*
 *	globals.c
 *
 *	This declares all global variables
 */

/*
 * Included files
 */

#include "defs.h"
#include <sys/resource.h>
#include <sys/time.h>

/*
 * Defined macros
 */

/*
 * typedefs & structs
 */

/*
 * Global variables used by make only
 */
#ifndef COMPILING_MAKESH
	FILE		*dependency_report_file;
	Boolean		reading_environment;
#endif

/*
 * Global variables used by make and makesh
 */
	Boolean		all_parallel;			/* PARALLEL */
	Boolean		assign_done;
int foo;	
	Boolean		build_failed_seen;
	Name		built_last_make_run;
	Name		c_at;
	char		char_semantics[256];
	Boolean		cleanup;
	Boolean		close_report;
	Boolean		command_changed;
	Boolean		commands_done;
	Macro_list	cond_macro_list;
	Boolean		conditional_macro_used;
	Chain		conditional_targets;
	Name		conditionals;
	Boolean		continue_after_error;		/* `-k' */
	Property	current_line;
	Name		current_make_version;
	Name		current_target;
	short		debug_level;
	Cmd_line	default_rule;
	Name		default_rule_name;
	Name		default_target_to_build;
	Boolean		do_not_exec_rule;		/* `-n' */
	Name		done;
	Name		dot;
	Name		dot_keep_state;
	Name		empty_name;
#ifdef SYSV
	int		exit_status;
#endif
	Boolean		fatal_in_progress;
	char		*file_being_read;
	int		file_number;
	Boolean		filter_stderr;			/* `-X' */
	Name		force;
	Name		hashtab[hashsize];
	Name		host_arch;
	Name		ignore_name;
	Boolean		ignore_errors;			/* `-i' */
	Name		init;
	Boolean		keep_state;
#ifdef DEBUG_PARALLEL
	FILE 		*logfile;
	Boolean		logging_events;
#endif
	Name		make_state;
	Makefile_type	makefile_type = reading_nothing;
	Dependency	makefiles_used;
	Name		makeflags;
	char		*make_state_lockfile;
	Boolean		make_state_locked;
	Name		make_version;
	Boolean		make_word_mentioned;
	char		myhost[33];
	int		line_number;
	Boolean		depinfo_already_read = false;
#ifdef NSE
        Name		derived_src;
	Boolean		nse;				/* NSE on */
        Name            nse_backquote_seen;
	char		nse_depinfo_lockfile[MAXPATHLEN];
	Boolean		nse_depinfo_locked;
        Boolean         nse_did_recursion;
        Name            nse_shell_var_used;
        Boolean         nse_watch_vars = false;
	char		current_makefile[MAXPATHLEN];
#endif
	Boolean		no_parallel;			/* PARALLEL */
	Name		no_parallel_name;
	Name		not_auto;
	Boolean		only_parallel;			/* PARALLEL */
	Boolean		parallel;			/* PARALLEL */
	Name		parallel_name;
	int		parallel_process_cnt;
	Name		path_name;
	Percent		percent_list;
	Name		plus;
	Name		precious;
        Name		primary_makefile;
	Name		query;
	Boolean		query_mentioned;
	Boolean		quest;				/* `-q' */
	short		read_trace_level;
        Boolean 	reading_dependencies = false;
	Name		recursive_name;
	int		recursion_level;
	Name		remote_command_name;
	Boolean		report_dependencies_only;	/* -P */
	Boolean		report_pwd;
	Boolean		rewrite_statefile;
	Running		running_list;
	char		*sccs_dir_path;
	Name		sccs_get_name;
	Cmd_line	sccs_get_rule;
	Name		shell_name;
	Boolean		silent;				/* `-s' */
	Name		silent_name;
	Name		stderr_file;
	Name		stdout_file;
	Boolean		stdout_stderr_same;
	Dependency	suffixes;
	Name		suffixes_name;
	Name		sunpro_dependencies;
        Name		target_arch;
        Boolean		target_variants;
	char		*temp_file_directory = ".";
	Name		temp_file_name;
	short		temp_file_number;
	time_t		timing_start;
	char		*top_level_target;
	Boolean		touch;				/* `-t' */
	Boolean		trace_reader;			/* `-D' */
	Boolean		vpath_defined;
	Name		virtual_root;
	Name		vpath_name;
	pathpt		vroot_path = VROOT_DEFAULT;
	Name		wait_name;
	Boolean		working_on_targets;

#ifdef lint
	char		**environ;
	int		errno;
#endif

/*
 * File table of contents
 */

