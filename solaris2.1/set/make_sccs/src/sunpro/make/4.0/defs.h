/*	@(#)defs.h 1.43 87/12/28 SMI	*/

/*
 *	Copyright (c) 1986 Sun Microsystems, Inc.	[Remotely from S5R2]
 */

#include <stdio.h>
#include <errno.h>
#include <sys/param.h>
#include <sys/time.h>
#include <sys/types.h>
#include <values.h>
#include <vroot.h>
#ifdef V4_0
#include <vfork.h>
#endif
#ifdef sparc
#  include <alloca.h>
#endif

#define UPDATE_DELAY 30			/* time between rstat checks */
#define MAX_FAILS 3			/* max no. of rstat failures then call host dead */
#define AR_MEMBER_NAME_LEN	15
#define HASHSIZE		2048

#define AMPERSAND		'&'
#define ASTERISK		'*'
#define AT			'@'
#define BACKSLASH		'\\'
#define BAR			'|'
#define BRACELEFT		'{'
#define BRACERIGHT		'}'
#define BRACKETLEFT		'['
#define BRACKETRIGHT		']'
#define COLON			':'
#define COMMA			','
#define DOLLAR			'$'
#define EQUAL			'='
#define EXCLAM			'!'
#define GREATER			'>'
#define HYPHEN			'-'
#define NEWLINE			'\n'
#define NUL			'\0'
#define NUMBERSIGN		'#'
#define PARENLEFT		'('
#define PARENRIGHT		')'
#define PERCENT			'%'
#define PERIOD			'.'
#define PLUS			'+'
#define QUESTION		'?'
#define SEMICOLON		';'
#define SLASH			'/'
#define SPACE			' '
#define TAB			'\t'
#define TILDE			'~'

/* This macro supplies the arguments printf() needs to indent trace output */
#define BLANKS recursion_level, ""

#define max(a,b)		((a)>(b)?(a):(b))
#define out_of_date(a,b)	(((a) < (b)) || (((a) == 0) && ((b) == 0)))
#define setvar(name, value, append) \
				setvar_daemon(name, value, append, no_daemon)
#define getname(a,b)		getname_fn((a), (b), 0)
#define FIND_LENGTH		-1
#define is_equal(a,b)		(!strcmp((a), (b)))
#define is_equaln(a,b,n)	(!strncmp((a), (b), (n)))

typedef time_t			Timetype;
#define FILE_NO_TIME		-1
#define FILE_DOESNT_EXIST	0
#define FILE_IS_DIR		1
#define FILE_MAX_TIME		MAXINT

typedef enum {
	false= 0,
	true= 1,
	failed= 0,
	succeeded= 1
}				Boolean;
#define boolean(expr)		((expr) ? true:false)
#define is_true(expr)		((expr) != false)
#define is_false(expr)		((expr) == false)

typedef struct {
	Boolean			continue_after_error:8;		/* `-k' */
	Boolean			do_not_exec_rule:8;		/* `-n' */
	Boolean			env_wins:8;			/* `-e' */
	Boolean			ignore_default_mk:8;		/* `-r' */
	Boolean			ignore_errors:8;		/* `-i' */
	Boolean			interactive:8;			/* `-l' */
	Boolean			keep_state:8;			/* KEEP_STATE */
	Boolean			report_dependencies:8;		/* -P */
	Boolean			report_pwd:8;
	Boolean			trace_reader:8;			/* `-D' */
	Boolean			trace_status:8;			/* `-p' */
	Boolean			quest:8;			/* `-q' */
	Boolean			silent:8;			/* `-s' */
	Boolean			touch:8;			/* `-t' */
	Boolean			target_variants:8;		/* `-T' */
	Boolean			filter_stderr:8;		/* `-X' */
	Boolean			parallel:8;			/* PARALLEL */
#ifdef PARALLEL
	Boolean			no_parallel:8;			/* PARALLEL */
	Boolean			only_parallel:8;		/* PARALLEL */
	Boolean			all_parallel:8;			/* PARALLEL */
	Boolean			local:8;			/* PARALLEL */
	Boolean			parent:8;			/* PARALLEL */
#endif
#ifdef NSE
	Boolean			nse:8;				/* `-E' */
#endif
	Boolean			nse_active:8;			/* NSE active */
} Flag;

/* Bits stored in funny vector to classify chars */
#define DOLLAR_FUNNY		0001
#define META_FUNNY		0002
#define PERCENT_FUNNY		0004
#define WILDCARD_FUNNY		0010
#define COMMAND_PREFIX_FUNNY	0020
#define SPECIAL_MACRO_FUNNY	0040

/* Flags passed to the getname function */
#define DONT_ENTER		1
#define FILE_TYPE		2

/* Type returned from doname class functions */
typedef enum {
	build_dont_know= 0,
	build_failed,
	build_ok,
#ifdef PARALLEL
	build_in_progress,
	build_running,		/* PARALLEL */
	build_pending,		/* PARALLEL */
	build_serial,		/* PARALLEL */
	build_subtree		/* PARALLEL */
#else
	build_in_progress
#endif
}				Doname;

/* The String struct defines a string with the following layout
	"xxxxxxxxxxxxxxxCxxxxxxxxxxxxxxx________________"
	^		^		^		^
	|		|		|		|
	buffer.start	text.p		text.end	buffer.end
	text.p points to the next char to read/write.
 */
typedef struct {
	struct Text {
		char		*p;	/* Read/Write pointer */
		char		*end;	/* Read limit pointer */
	}		text;
	struct Physical_buffer {
		char		*start;	/* Points to start of buffer */
		char		*end;	/* End of physical buffer */
	}		buffer;
	Boolean		free_after_use:1;
} String;

#define STRING_BUFFER_LENGTH	1024
#define init_string_from_stack(str, buf) { \
			str.buffer.start= str.text.p= buf; \
			str.text.end= NULL; \
			str.buffer.end= buf+sizeof(buf); \
			str.free_after_use= false;}

#define alloc(x)		((struct x *)Malloc(sizeof(struct x)))

typedef struct Chain		*Chain;
typedef struct Cmd_line		*Cmd_line;
typedef struct Dependency	*Dependency;
typedef struct Name		*Name;
typedef struct Percent		*Percent;
typedef struct Property		*Property;
typedef struct Source		*Source;
#ifdef PARALLEL
typedef struct Running		*Running;	/* PARALLEL */
#endif
typedef struct Envvar		*Envvar;

/* Used for storing the $? list and also for the "target + target:" construct */
struct Chain {
	Chain			next;
	Name			name;
};

/* Stores one command line for a rule */
struct Cmd_line {
	Cmd_line		next;
	Name			command_line;
	Boolean			make_refd:1;	/* $(MAKE) referenced? */
	/* Remeber command line prefixes */
	Boolean			ignore_command_dependency:1;	/* `?' */
	Boolean			assign:1;			/* `=' */
	Boolean			ignore_error:1;			/* `-' */
	Boolean			silent:1;			/* `@' */
};

/* Linked list of targets/files */
struct Dependency {
	Dependency		next;
	Name			name;
	Boolean			automatic:1;
	Boolean			stale:1;
	Boolean			built:1;
};

/* The specials are markers for targets that the reader should special case */
typedef enum {
	no_special= 0,
	ar_replace_special,
	built_last_make_run_special,
	default_special,
#ifdef NSE
	derived_src_special,
#endif
	ignore_special,
	keep_state_special,
	make_version_special,
	no_parallel_special,
	parallel_special,
	precious_special,
	sccs_get_special,
	silent_special,
	suffixes_special,
	sym_link_to_special
}				Special;
enum Separator {
	no_colon= 0,
	one_colon,
	two_colon,
	equal_seen,
	conditional_seen,
	none_seen
};
typedef enum Member_class {
	not_member= 0,
	old_member,
	new_member
}				Member_class;
struct Name {
	Name			next;		/* pointer to next Name */
	Property		prop;		/* List of properties */
	char			*string;	/* ASCII name string */
	struct {
		unsigned int		length;
		unsigned int		sum;
	}                       hash;
	struct {
		Timetype		time;		/* Modification */
		int			errno;		/* error from "stat" */
		unsigned int		size;		/* Of file */
		unsigned short		mode;		/* Of file */
		Boolean			is_file:1;
		Boolean			is_dir:1;
		Boolean			is_precious:1;
#ifdef NSE
		Boolean			is_derived_src:1;
#endif
		enum {
			dont_know_sccs= 0,
			no_sccs,
			has_sccs
		}			has_sccs:2;
	}                       stat;
	/* Count instances of :: definitions for this target */
	short			colon_splits;
	/* We only clear the automatic depes once per target per report */
	short			temp_file_number;
	/* Count how many conditional macros this target has defined */
	short			conditional_cnt;
	/* A conditional macro was used when building this target */
	Boolean			depends_on_conditional:1;
	Boolean			has_member_depe:1;
	Member_class		member_class:2;
	/* This target is a directory that has been read */
	Boolean			has_read_dir:1;
	/* This name is a macro that is now being expanded */
	Boolean			being_expanded:1;
	/* This name is a magic name that the reader must know about */
	Special			special_reader:4;
	Doname			state:3;
	enum Separator		colons:2;
	Boolean			has_depe_list_expanded:1;
	Boolean			suffix_scan_done:1;
	Boolean			has_complained:1;	/* For sccs */
	/* This target has been built during this make run */
	Boolean			ran_command:1;
	Boolean			with_squiggle:1;	/* for .SUFFIXES */
	Boolean			without_squiggle:1;	/* for .SUFFIXES */
	Boolean			has_read_suffixes:1;	/* Suffix list cached */
	Boolean			has_suffixes:1;
	Boolean			has_target_prop:1;
	Boolean			has_vpath_alias_prop:1;
	Boolean			dependency_printed:1;	/* For printdesc() */
	Boolean			dollar:1;		/* In namestring */
	Boolean			meta:1;			/* In namestring */
	Boolean			percent:1;		/* In namestring */
	Boolean			wildcard:1;		/* In namestring */
#ifdef NSE
	Boolean			has_parent:1;
	Boolean			is_target:1;
	Boolean			has_built:1;
#endif
	Boolean			has_recursive_dependency:1;
	Boolean			has_regular_dependency:1;
	Boolean			is_double_colon:1;
	Boolean			is_double_colon_parent:1;
	Boolean			has_long_member_name:1;
#ifdef PARALLEL
	Boolean			parallel:1;		/* allowed to run in parallel */
	Boolean			no_parallel:1;		/* not allowed to run in parallel */
	Boolean			checking_subtree:1;	/* used in dependency_conflict */
#endif
	Boolean			added_pattern_conditionals:1;
};

/* Stores the % matched default rules */
struct Percent {
	Percent			next;
	Name			target_prefix;
	Name			target_suffix;
	Name			source_prefix;
	Name			source_suffix;
	Cmd_line		command_template;
	Boolean			being_expanded:1;
	Boolean			source_percent:1;
};

/* Each Name has a list of properties */
/* The properties are used to store information that only */
/* a subset of the Names need */
typedef enum {
	no_prop,
	conditional_prop,
	line_prop,
	macro_prop,
	makefile_prop,
	member_prop,
	recursive_prop,
	sccs_prop,
	suffix_prop,
	target_prop,
	vpath_alias_prop,
	long_member_name_prop,
}				Property_id;

#define PROPERTY_HEAD_SIZE (sizeof(struct Property)-sizeof(union Body))
struct Property {
	Property		next;
	Property_id		type:4;
	union Body {
		struct Conditional {
			/* For "foo := ABC [+]= xyz" constructs */
			/* Name "foo" gets one conditional prop */
			Name			target;
			Name			name;
			Name			value;
			int			sequence;
			Boolean			append:1;
		}			conditional;
		struct Line {
			/* For "target : dependencies" constructs */
			/* Name "target" gets one line prop */
			Cmd_line		command_template;
			Cmd_line		command_used;
			Dependency		dependencies;
			Timetype		dependency_time;
			Chain			target_group;
			Boolean			is_out_of_date:1;
			Boolean			sccs_command:1;
			Boolean			command_template_redefined:1;
			/* Values for the dynamic macros */
			Name			target;
			Name			star;
			Name			less;
			Name			percent;
			Chain			query;
		}			line;
		struct Macro {
			/* For "ABC = xyz" constructs */
			/* Name "ABC" get one macro prop */
			Name			value;
#ifdef NSE
			Boolean			imported:1;
#endif
			Boolean			exported:1;
			Boolean			read_only:1;
			/* This macro is defined conditionally */
			Boolean			is_conditional:1;
			/*
			 * The list for $? is stored as a structured list that
			 * is translated into a string iff it is referenced.
			 * This is why  some macro values need a daemon. 
			 */
			enum daemon {
				no_daemon= 0,
				chain_daemon
			}			daemon:2;
		}			macro;
		struct Makefile {
			/* Names that reference makefiles gets one prop */
			char			*contents;
			int			size;
		}			makefile;
		struct Member {
			/* For "lib(member)" and "lib((entry))" constructs */
			/* Name "lib(member)" gets one member prop */
			/* Name "lib((entry))" gets one member prop */
			/* The member field is filled in when the prop is refd*/
			Name			library;
			Name			entry;
			Name			member;
		}			member;
		struct Recursive {
			/* For "target: .RECURSIVE dir makefiles" constructs */
			/* Used to keep track of recursive calls to make */
			/* Name "target" gets one recursive prop */
			Name			directory;
			Name			target;
			Dependency		makefiles;
			char			*top_targ;
			Boolean			has_built;
			Boolean			in_depinfo;
		}			recursive;
		struct Sccs {
			/* Each file that has a SCCS s. file gets one prop */
			Name			file;
		}			sccs;
		struct Suffix {
			/* Cached list of suffixes that can build this target */
			/* suffix is built from .SUFFIXES */
			Name			suffix;
			Cmd_line		command_template;
		}			suffix;
		struct Target {
			/* For "target:: dependencies" constructs */
			/* The "::" construct is handled by converting it to */
			/* "foo: 1@foo" + "1@foo: dependecies" */
			/* "1@foo" gets one target prop */
			/* This target prop cause $@ to be bound to "foo" */
			/* not "1@foo" when the rule is evaluated */
			Name			target;
		}			target;
		struct Vpath_alias {
			/* If a file was found using the VPATH it gets a vpath_alias prop */
			Name			alias;
		}			vpath_alias;
		struct Long_member_name {
			/* Targets with a truncated member name carries */
			/* the full lib(member) name for the state file */
			Name			member_name;
		}			long_member_name;
	}			body;
};

/* Macros for the reader */
#define uncache_source()	if (source != NULL) \
					source->string.text.p= source_p
#define cache_source(comp)	if (source != NULL) { \
					source_p= source->string.text.p-(comp);\
					source_end= source->string.text.end;}
#define get_next_block(source)	{ uncache_source(); \
				 source= get_next_block_fn(source); \
				 cache_source(0)}
#define get_char()		((source == NULL) || \
				(source_p >= source_end)?0:*source_p)
struct Source {
	String			string;
	Source			previous;
	int			bytes_left_in_file;
	short			fd;
	Boolean			already_expanded:1;
};

#ifdef PARALLEL
struct Running {
	Running			next;
	Doname			state;
	Name			target;
	Name			true_target;
	int			recursion_level;
	Boolean			do_get;
	Boolean			implicit;
	Boolean			redo;
	int			auto_count;
	Name			*automatics;
	int			pid;
	int			host;
	Name			stdout_file;
	Name			stderr_file;
	Name			temp_file;
};
#endif

struct Envvar {
	Name			name;
	Name			value;
	Envvar			next;
};

typedef struct {
	Name				ar_replace;
	Name				built_last_make_run;
	Name				c_at;
	Name				conditionals;
	Name				current_make_version;
	Name				default_makefile;
	Name				default_rule;
#ifdef NSE
	Name				derived_src;
#endif
	Name				dollar;
	Name				done;
	Name				dot;
	Name				dotdot;
	Name				dot_a;
	Name				dot_keep_state;
	Name				empty_suffix_name;
	Name				failed;
	Name				force;
	Name				host_arch;
#ifdef V4_0
	Name				host_mach;
#endif
	Name				ignore;
	Name				init;
	Name				keep_state;
	Name				less;
	Name				make;
	Name				make_state;
#ifdef PARALLEL
	Name				make_machines;
	Name				MAKE_MACHINES;
#endif
	Name				makefile;
	Name				Makefile;
	Name				makeflags;
	Name				make_version;
	Name				mflags;
#ifdef PARALLEL
	Name				no_parallel;
#endif
	Name				not_auto; /*.NOT_AUTO magic depen. */ 
#ifdef PARALLEL
	Name				parallel;
#endif
	Name				path;
	Name				percent;
	Name				plus;
	Name				precious;
	Name				query;
	Name				quit;
	Name				recursive;
#ifdef PARALLEL
	Name				remote_command;
#endif
	Name				sccs_get;
	Name				sh;
	Name				shell;
	Name				silent;
	Name				standard_in;
	Name				star;
	Name				suffixes;
	Name				sunpro_dependencies;
	Name				target_arch;
#ifdef V4_0
	Name				target_mach;
#endif
	Name				usr_include;
	Name				usr_include_sys;
	Name				virtual_root;
	Name				vpath;
	Name				wait;
}				Cached_names;

typedef enum {
	reading_nothing,
	reading_makefile,
	reading_statefile,
	rereading_statefile,
	reading_cpp_file
}				Makefile_type;

/*
 *	extern declarations for all global variables.
 *	The actual declarations are in main.c
 */
extern Cmd_line		ar_replace_rule;
extern Boolean		assign_done;
extern Boolean		build_failed_seen;
extern Boolean		built_last_make_run_seen;
extern Cached_names	cached_names;
extern Property		current_line;
extern Boolean		command_changed;
extern Boolean		commands_done;
extern Name		current_path;
extern Name		current_target;
extern short		debug_level;
#ifdef DEBUG
extern char		debug_filename[MAXPATHLEN];
extern FILE		*debugfl;
#endif /*DEBUG*/
extern Cmd_line		default_rule;
extern Name		default_target_to_build;
extern int		depth;
extern Envvar		envvar;
extern Boolean		fatal_in_progress;
extern int		file_number;
extern FILE		*fin;
#ifdef PARALLEL
extern Boolean		first_time;
#endif
extern Flag		flag;
extern char		funny[];
extern Name		hashtab[];
extern Boolean		is_conditional;
extern Boolean		is_out_of_date;
extern int		line_length;
#ifdef PARALLEL
extern char		**machines;
extern u_long		*machine_addr;
extern long		*machine_boot;
extern int		machine_cnt;
extern int		*machine_failcnt;
extern int		*machine_limit;
extern int		*machine_load;
extern int		*machine_max;
#endif
extern Makefile_type	makefile_type;
extern pathpt		makefile_path;
extern Dependency	makefiles_used;
extern String		makeflags_string;
extern Boolean		make_word_mentioned;
#ifdef PARALLEL
extern u_long		maketool_addr;
extern int		maketool_port;
extern Boolean		maketool_report;
extern u_long		myaddr;
extern char		myhost[];
extern int		mymachine;
#endif
#ifdef NSE
extern Name          	nse_backquote_seen;
extern Boolean          nse_did_recursion;
extern Name          	nse_shell_var_used;
extern Boolean		nse_watch_vars;
#endif
extern struct timeval	next_load_check;
extern Dependency	not_auto_depen;
#ifdef PARALLEL
extern int		parallel_process_cnt;
#endif
extern Percent		percent_list;
extern Name		primary_makefile;
#ifdef PARALLEL
extern int		process_machine;
#endif
extern int		process_running;
extern Boolean		query_mentioned;
extern short		read_trace_level;
extern Boolean		reading_dependencies;
extern Boolean          reading_environment;
extern int		recursion_level;
extern Boolean		rewrite_statefile;
#ifdef PARALLEL
extern Running		running_list;
extern Running 		*running_tail;
extern struct rusage 	rusage;
#endif
extern char		*sccs_dir_path;
extern Cmd_line		sccs_get_rule;
#ifdef V4_0
extern void		(*sigivalue)();
extern void		(*sigqvalue)();
#else
extern int		(*sigivalue)();
extern int		(*sigqvalue)();
#endif
#ifdef PARALLEL
extern Name		stderr_file;
extern Name		stdout_file;
extern Boolean		stdout_stderr_same;
#endif
extern Dependency	suffixes;
extern Cmd_line		sym_link_to_rule;
extern char		*target_name;
extern char		*temp_file_directory;
extern Name		temp_file_name;
extern short		temp_file_number;
extern	char		*top_level_target;
extern Boolean		vpath_defined;
extern Boolean		working_on_targets;

extern char		**environ;
extern int		errno;
extern char		*sys_siglist[];

extern char		*alloca();
extern char		*getenv();
extern char		*index();
extern long		lseek();
extern char		*rindex();
extern int		sleep();
extern char		*sprintf();
extern char		*strcat();
extern char		*strcpy();
extern char		*strncat();
extern char		*strncpy();
extern long		strtol();

extern void		add_makefile();
extern void		append_char();
extern Property		append_prop();
extern void		append_string();
extern void		build_suffix_list();
extern void		check_current_path();
extern void		check_read_state_file();

#ifdef PARALLEL
extern void		add_running();
extern void		add_pending();
extern void		add_serial();
extern void		add_subtree();
#endif
extern Boolean		await();
#ifdef PARALLEL
extern void		await_parallel();
#endif
extern Boolean		check_auto_dependencies();
extern void		check_state();
extern void		depvar_add_to_list();
extern void		depvar_dep_macro_used();
extern void		depvar_rule_macro_used();
extern void		depvar_print_results();
extern Doname		doname();
extern Doname		doname_check();
extern Doname		doname_parallel();
extern Doname		dosys();
extern void		enable_interrupt();
extern void		enter_dependency();
extern void		enter_equal();
extern char		*errmsg();
extern Boolean		exec_vp();
extern Timetype		exists();
extern void		expand_macro();
extern void		expand_string();
extern void		expand_value();
extern void		fatal();
extern void		fatal_reader();
#ifdef PARALLEL
extern void		finish_children();
extern void		finish_doname();
extern void		finish_running();
#endif
extern void		warning();
extern void		Free();
extern Boolean		host_stat();
extern	char		*get_current_path();
extern Source		get_next_block_fn();
extern Property		get_prop();
extern Name		getname_fn();
extern char		*getwd();
extern Name		getvar();
#ifdef V4_0
extern void		handle_interrupt();
#else
extern int		handle_interrupt();
#endif
#ifdef NSE
extern	Boolean		nse_backquotes();
extern	void		nse_check_cd();
extern	void		nse_check_derived_src();
extern	void		nse_check_no_deps_no_rule();
extern	void		nse_check_file_backquotes();
extern	void		nse_check_sccs();
extern	void		nse_dep_cmdmacro();
extern	int		nse_exit_status();
extern	void		nse_init_source_suffixes();
extern	void		nse_rule_cmdmacro();
extern	void		nse_wildcard();
extern	void		nse_no_makefile();
#endif
#ifdef PARALLEL
extern Boolean		parallel();
#endif
extern void		print_dependencies();
extern Timetype		read_archive();
extern char		*Malloc();
extern Property		maybe_append_prop();
#ifdef PARALLEL
extern void		process_next();
#endif
extern void		read_dependency_file();
extern Boolean		read_simple_file();
extern void		remove_recursive_dep();
extern void		report_recursive_dep();
extern void		report_recursive_done();
extern void		report_recursive_init();
extern Property		setvar_daemon();
extern void		setvar_envvar();
extern int		read_dir();
extern void		update_target();
extern void		write_state_file();
extern char		*time_to_string();
extern pathpt		vroot_path;
extern void		lock_file();
extern char		*lock_file_name;

/*
 *  NSE version for depinfo format
 */
#define DEPINFO_FMT_VERSION "VERS1"

