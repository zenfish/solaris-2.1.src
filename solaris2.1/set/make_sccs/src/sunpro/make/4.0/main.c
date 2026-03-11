#ifndef lint
static char sccsid[]= "@(#)main.c 1.47 88/01/19 Copyr 1986 Sun Micro";
#endif lint

/*
 *	main.c				
 *	Copyright (c) 1986 by Sun Microsystems, Inc	[Remotely from S5R2]
 */

#include "defs.h"
#include "report.h"
#include <signal.h>
#include <ctype.h>
#include <pwd.h>
#include <sys/file.h>
#include <sys/wait.h>
#include <sys/resource.h>
#ifdef PARALLEL
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/stat.h>
#include <sys/dk.h>
#include <rpcsvc/rstat.h>
#endif

#define strdup(str)	strcpy(malloc(strlen(str) + 1), str)

	Cmd_line	ar_replace_rule;
	Boolean		assign_done;
	Boolean		build_failed_seen = false;
	Boolean		built_last_make_run_seen;
	Cached_names	cached_names;
	Property	current_line;
	Boolean		command_changed;
	Boolean		commands_done;
	Name		current_path;
	Name		current_target;
	short		debug_level;
#ifdef DEBUG
	char		debug_filename[MAXPATHLEN];
	FILE		*debugfl;
#endif /*DEBUG*/
	Cmd_line	default_rule;
	Name		default_target_to_build;
	int		depth;
	Envvar		envvar = NULL;
	Boolean		fatal_in_progress = false;
	int		file_number;
	FILE		*fin;
#ifdef PARALLEL
	Boolean		first_time;
#endif
	Flag		flag;
	char		funny[128];
	Name		hashtab[HASHSIZE];
	Boolean		is_conditional;
	Boolean		is_out_of_date;
	int		line_length;
#ifdef PARALLEL
	char		**machines;
	u_long		*machine_addr;
	long		*machine_boot;
	int		machine_cnt=0;
	int		*machine_failcnt;
	int		*machine_limit;
	int		*machine_load;
	int		*machine_max;
#endif
	Makefile_type	makefile_type;
	pathpt		makefile_path;
	Dependency	makefiles_used;
	String		makeflags_string;
	Boolean		make_word_mentioned;
	u_long		maketool_addr;
	int		maketool_port;
	Boolean		maketool_report;
#ifdef PARALLEL
	u_long		myaddr;
	char		myhost[33];
	int		mymachine;
#endif
#ifdef NSE
	Name		nse_backquote_seen;
	Boolean         nse_did_recursion;
	Name	        nse_shell_var_used;
	Boolean         nse_watch_vars;
#endif
	struct timeval	next_load_check;
	static struct Dependency  not_auto_depen_struct;
	Dependency 	not_auto_depen = &not_auto_depen_struct;
	Percent		percent_list;
#ifdef PARALLEL
	int		parallel_process_cnt=0;
#endif
	Name		primary_makefile;
	Boolean		query_mentioned;
	short		read_trace_level;
	Boolean		reading_dependencies = false;
	Boolean		reading_environment = false;
	int		recursion_level;
	Boolean		rewrite_statefile;
#ifdef PARALLEL
	Running		running_list=NULL;
	Running		*running_tail;
	struct rusage 	rusage;
#endif
	char		*sccs_dir_path = NULL;
	Cmd_line	sccs_get_rule;
#ifdef PARALLEL
	Name		stderr_file;
	Name		stdout_file;
	Boolean		stdout_stderr_same;
#endif
	Dependency	suffixes;
	char		*target_name;
	char		*temp_file_directory="/tmp";
	Name		temp_file_name;
	short		temp_file_number;
	char		*top_level_target;
	Boolean		vpath_defined;
	Boolean		working_on_targets;
#ifdef PARALLEL
	int		process_machine= -1;
#endif
	int		process_running= -1;
#ifdef V4_0
	void		(*sigivalue)()= SIG_DFL;
	void		(*sigqvalue)()= SIG_DFL;
#else
	int		(*sigivalue)()= SIG_DFL;
	int		(*sigqvalue)()= SIG_DFL;
#endif
	pathpt		vroot_path = VROOT_DEFAULT;
	char		*lock_file_name = NULL;

#ifdef lint
	char		**environ;
	int		errno;
	char		*sys_siglist[1];
#endif

static	int	myexit();
static	void	read_command_options();
static	void	set_target_host_arch();
static  void	read_environment();
static	Boolean	read_makefile();
static	void	report_recursion();

void
main(argc, argv)
	register int		argc;
	register char		*argv[];
{
	register Name		name;
	register char		*cp;
	register int		i;
	register Boolean	makefile_read= false;
	register Boolean	target_to_make_found= false;
	char			command[128];
	char                    curdir[MAXPATHLEN];
	register Property	macro;
	Doname			result;
	Boolean			do_not_exec_rule;
	char			path[MAXPATHLEN];
#ifdef PARALLEL
	struct stat		out_stat, err_stat;
	Boolean			parallel_flag= false;
	char			host[33];
	char			machines_path[MAXPATHLEN];
	Boolean			default_make_machines;
	char			*machines_list;
	FILE			*machines_file;
	struct stat		machines_buf;
	struct sigvec		vec;

	running_tail = &running_list;
	/* find out if stdout and stderr point to the same place */
	if (fstat(1, &out_stat) < 0)
		fatal("fstat of standard out failed: %s", errmsg(errno));
	if (fstat(2, &err_stat) < 0)
		fatal("fstat of standard error failed: %s", errmsg(errno));
	if (out_stat.st_dev == err_stat.st_dev && out_stat.st_ino == err_stat.st_ino)
		stdout_stderr_same = true;
	else	stdout_stderr_same = false;
#endif
	/* Make the vroot package scan the path using shell semantics */
	set_path_style(0);
	/* Prepare to build the MAKEFLAGS and MFLAGS strings */
	append_char(HYPHEN, &makeflags_string);

	/* Load the vector funny[] with lexical markers */
	for (cp= "=@-?!"; *cp; ++cp)
		funny[*cp] |= COMMAND_PREFIX_FUNNY;
	funny[DOLLAR] |= DOLLAR_FUNNY;
	for (cp= "#|=^();&<>*?[]:$`'\"\\\n"; *cp; ++cp)
		funny[*cp] |= META_FUNNY;
	funny[PERCENT] |= PERCENT_FUNNY;
	for (cp= "@*<%?"; *cp; ++cp)
		funny[*cp] |= SPECIAL_MACRO_FUNNY;
	for (cp= "?[*"; *cp; ++cp)
		funny[*cp] |= WILDCARD_FUNNY;

	/* Check if we should use PROJECTDIR when reading the SCCS dir */
	sccs_dir_path = getenv("PROJECTDIR");
	if ((sccs_dir_path != NULL) && (sccs_dir_path[0] != '/')) {
		struct passwd *pwent;

		if ((pwent= getpwnam(sccs_dir_path)) == NULL)
			fatal("Bogus PROJECTDIR '%s'", sccs_dir_path);
		(void)sprintf(path, "%s/src", pwent->pw_dir);
		if (access(path, F_OK) == 0) {
			sccs_dir_path= path;
		} else {
			(void)sprintf(path, "%s/source", pwent->pw_dir);
			if (access(path, F_OK) == 0) {
				sccs_dir_path= path;
			} else {
				sccs_dir_path= NULL;
			}
		}
	};

	/* if running with .KEEP_STATE curdir will be set with
	 * the connected directory */
	curdir[0] = '\0';
	(void)on_exit(myexit, curdir);

	/* Load the cached_names struct */
	cached_names.ar_replace= getname(".AR_REPLACE", FIND_LENGTH);
	cached_names.built_last_make_run= getname(".BUILT_LAST_MAKE_RUN", FIND_LENGTH);
	cached_names.c_at= getname("@", FIND_LENGTH);
	cached_names.conditionals= getname(" *conditionals* ", FIND_LENGTH);
	/*
	 * A version of make was release with NSE 1.0 that used
	 * VERSION-1.1 but this version is identical to VERSION-1.0.
	 * The version mismatch code makes a special case for this
	 * situation.  If the version number is changed from 1.0
	 * it should go to 1.2.
	 */
	cached_names.current_make_version= getname("VERSION-1.0", FIND_LENGTH);
	cached_names.default_makefile= getname_fn("default.mk", FIND_LENGTH, FILE_TYPE);
	cached_names.default_rule= getname(".DEFAULT", FIND_LENGTH);
#ifdef NSE
	cached_names.derived_src= getname(".DERIVED_SRC", FIND_LENGTH);
#endif
	cached_names.dollar= getname("$", FIND_LENGTH);
	cached_names.done= getname(".DONE", FIND_LENGTH);
	cached_names.dot= getname(".", FIND_LENGTH);
	cached_names.dotdot= getname("..", FIND_LENGTH);
	cached_names.dot_a= getname(".a", FIND_LENGTH);
	cached_names.dot_keep_state= getname(".KEEP_STATE", FIND_LENGTH);
	cached_names.empty_suffix_name= getname("", FIND_LENGTH);
	cached_names.failed= getname(".FAILED", FIND_LENGTH);
	cached_names.force= getname(" FORCE", FIND_LENGTH);
	cached_names.host_arch= getname("HOST_ARCH", FIND_LENGTH);
#ifdef V4_0
	cached_names.host_mach= getname("HOST_MACH", FIND_LENGTH);
#endif
	cached_names.ignore= getname(".IGNORE", FIND_LENGTH);
	cached_names.init= getname(".INIT", FIND_LENGTH);
	cached_names.keep_state= getname("KEEP_STATE", FIND_LENGTH);
	cached_names.less= getname("<", FIND_LENGTH);
	cached_names.make= getname("MAKE", FIND_LENGTH);
	cached_names.make_state= getname(".make.state", FIND_LENGTH);
#ifdef PARALLEL
	cached_names.make_machines= NULL;
	cached_names.MAKE_MACHINES= getname("MAKE_MACHINES", FIND_LENGTH);
#endif
	cached_names.makefile= getname("makefile", FIND_LENGTH);
	cached_names.Makefile= getname("Makefile", FIND_LENGTH);
	cached_names.makeflags= getname("MAKEFLAGS", FIND_LENGTH);
	cached_names.make_version= getname(".MAKE_VERSION", FIND_LENGTH);
	cached_names.mflags= getname("MFLAGS", FIND_LENGTH);
#ifdef PARALLEL
	cached_names.no_parallel= getname(".NO_PARALLEL", FIND_LENGTH);
#endif
	cached_names.not_auto= getname(".NOT_AUTO", FIND_LENGTH);
#ifdef PARALLEL
	cached_names.parallel= getname(".PARALLEL", FIND_LENGTH);
#endif
	cached_names.path= getname("PATH", FIND_LENGTH);
	cached_names.percent= getname("%", FIND_LENGTH);
	cached_names.plus= getname("+", FIND_LENGTH);
	cached_names.precious= getname(".PRECIOUS", FIND_LENGTH);
	cached_names.query= getname("?", FIND_LENGTH);
	cached_names.quit= getname("quit", FIND_LENGTH);
#ifdef PARALLEL
	cached_names.remote_command= getname("REMOTE_COMMAND", FIND_LENGTH);
#endif
	cached_names.recursive= getname(".RECURSIVE", FIND_LENGTH);
	cached_names.sccs_get= getname(".SCCS_GET", FIND_LENGTH);
	cached_names.sh= getname("/bin/sh", FIND_LENGTH);
	cached_names.shell= getname("SHELL", FIND_LENGTH);
	cached_names.silent= getname(".SILENT", FIND_LENGTH);
	cached_names.standard_in= getname("Standard in", FIND_LENGTH);
	cached_names.star= getname("*", FIND_LENGTH);
	cached_names.suffixes= getname(".SUFFIXES", FIND_LENGTH);
	cached_names.sunpro_dependencies= getname(SUNPRO_DEPENDENCIES, FIND_LENGTH);
	cached_names.target_arch= getname("TARGET_ARCH", FIND_LENGTH);
#ifdef V4_0
	cached_names.target_mach= getname("TARGET_MACH", FIND_LENGTH);
#endif
	cached_names.usr_include= getname("/usr/include", FIND_LENGTH);
	cached_names.usr_include_sys= getname("/usr/include/sys", FIND_LENGTH);
	cached_names.virtual_root= getname("VIRTUAL_ROOT", FIND_LENGTH);
	cached_names.vpath= getname("VPATH", FIND_LENGTH);
	cached_names.wait= getname(".WAIT", FIND_LENGTH);
	cached_names.wait->state = build_ok;

	/* Mark special targets so that the reader treats them properly */
	cached_names.ar_replace->special_reader= ar_replace_special;
	cached_names.built_last_make_run->special_reader= built_last_make_run_special;
	cached_names.default_rule->special_reader= default_special;
#ifdef NSE
	cached_names.derived_src->special_reader= derived_src_special;
#endif
	cached_names.dot_keep_state->special_reader= keep_state_special;
	cached_names.ignore->special_reader= ignore_special;
	cached_names.make_version->special_reader= make_version_special;
#ifdef PARALLEL
	cached_names.no_parallel->special_reader= no_parallel_special;
	cached_names.parallel->special_reader= parallel_special;
#endif
	cached_names.precious->special_reader= precious_special;
	cached_names.sccs_get->special_reader= sccs_get_special;
	cached_names.silent->special_reader= silent_special;
	cached_names.suffixes->special_reader= suffixes_special;

	set_target_host_arch();
	/* The value of $$ is $ */
	(void)setvar(cached_names.dollar, cached_names.dollar, false);
	cached_names.dollar->dollar= false;
	/* Set the value of $(SHELL) */
	(void)setvar(cached_names.shell, cached_names.sh, false);
	/* Use " FORCE" to simulate a FRC dependency for :: type targets with no dependencies */
	(void)append_prop(cached_names.force, line_prop);
	cached_names.force->stat.time= FILE_MAX_TIME;
	/* Make sure VPATH is defined before current dir is read */
	if ((cp= getenv(cached_names.vpath->string)) != NULL)
		(void)setvar(cached_names.vpath, getname(cp, FIND_LENGTH), false);
	/* Check if there is NO PATH variable. If not we construct one. */
	if (getenv(cached_names.path->string) == NULL) {
		vroot_path = NULL;
		add_dir_to_path(".", &vroot_path, -1);
		add_dir_to_path("/bin", &vroot_path, -1);
		add_dir_to_path("/usr/bin", &vroot_path, -1);
	};

	/* initialize global dependency entry for .NOT_AUTO */
	not_auto_depen->next = NULL;
	not_auto_depen->name = cached_names.not_auto;
	not_auto_depen->automatic = not_auto_depen->stale = false;

/*
 *	Set command line flags
 */
	for (cp= getenv(cached_names.makeflags->string);
	     (cp != NULL) && (*cp != NUL);
	     cp++)
		(void)parse_command_option(*cp);
	read_command_options(argc, argv);
	if (debug_level > 0) {
		cp= getenv(cached_names.makeflags->string);
		(void)printf("MAKEFLAGS value: %s\n", cp == NULL ? "":cp);
	};

/*
 *	Set flag if NSE is active
 */
	if (getenv("NSE_ENV") != NULL) {
		flag.nse_active = true;
#ifdef NSE
		if (is_false(flag.nse))
			append_char('E', &makeflags_string);
		flag.nse = true;
		nse_init_source_suffixes();
#endif
	}
			     
/*
 *	Make sure MAKEFLAGS is exported
 */
	maybe_append_prop(cached_names.makeflags, macro_prop)->body.macro.exported= true;

/*
 *	Read internal definitions and rules.
 */
	if (read_trace_level > 1)
		flag.trace_reader= true;
	if (is_false(flag.ignore_default_mk))
		(void)read_makefile(cached_names.default_makefile, true, false,
		    true);
	flag.trace_reader= false;

/*
 *	Read environment args.  Let file args which follow override unless 
 *      -e option seen.
 */
	read_environment(flag.env_wins);
	if (getvar(cached_names.virtual_root)->hash.length == 0) {
		maybe_append_prop(cached_names.virtual_root,
		           macro_prop)->body.macro.exported = true;
		(void)setvar(cached_names.virtual_root,
			     getname("/", FIND_LENGTH), false);
	}

/*
 *	Read state file
 */
	makefile_type= reading_statefile;
	if (read_trace_level > 1)
		flag.trace_reader= true;
	if (is_false(flag.report_dependencies))
		(void)read_simple_file(cached_names.make_state, false, false, false, false, false, true);
	flag.trace_reader= false;
	default_target_to_build= NULL;

/*
 *	Set MFLAGS and MAKEFLAGS
 */
	if (makeflags_string.buffer.start[1] != NUL)
		(void)setvar(cached_names.mflags,
			     getname(makeflags_string.buffer.start, FIND_LENGTH), false);
	(void)setvar(cached_names.makeflags,
		     getname(makeflags_string.buffer.start + 1, FIND_LENGTH), false);
	Free(makeflags_string.buffer.start);
	makeflags_string.buffer.start= NULL;

/*
 *	Read command line "=" type args and make them readonly.
 */
	for (i= 1; i < argc; ++i)
	    if ((argv[i] != NULL) &&
		(argv[i][0] != HYPHEN) &&
		((cp= index(argv[i], EQUAL)) != NULL) &&
		((argv[i-1] == NULL) || (argv[i-1][0] != HYPHEN))) {
		while (isspace(*(cp-1)))
			cp--;
		maybe_append_prop(name= getname(argv[i], cp-argv[i]), macro_prop)->
						body.macro.exported= true;
		while (*cp != '=')
			cp++;
		cp++;
		while (isspace(*cp) && (*cp != NUL))
			cp++;
		if (*cp == NUL)
			macro= setvar(name, (Name) NULL, false);
		else
			macro= setvar(name, getname(cp, FIND_LENGTH), false);
		macro->body.macro.read_only= true;
#ifdef NSE
		depvar_add_to_list(name, true);
#endif
		argv[i]= NULL;
	    };

/*
 *	Read command line "-f" arguments and ignore "-F", "-M", and "-V" 
 *      arguments.
 */
	do_not_exec_rule= flag.do_not_exec_rule;
	flag.do_not_exec_rule= false;
	if (read_trace_level > 0)
		flag.trace_reader= true;
	for (i= 1; i < argc; i++)
		if (argv[i] &&
		    (argv[i][0] == HYPHEN) &&
		    (argv[i][1] == 'f') &&
		    (argv[i][2] == NUL)) {
			argv[i]= NULL;		/* Remove -f */
			if (i >= argc - 1)
				fatal("No filename argument after -f flag");
			primary_makefile = getname(argv[++i], FIND_LENGTH);
			(void)read_makefile(primary_makefile, true, true, true);
			argv[i]= NULL;		/* Remove filename */
			makefile_read= true;
		} else if (argv[i] &&
			   (argv[i][0] == HYPHEN) &&
			   (argv[i][1] == 'F') &&
			   (argv[i][2] == NUL)) {
			argv[i++]= NULL;
			argv[i]= NULL;
#ifdef PARALLEL
		} else if (argv[i] &&
			   (argv[i][0] == HYPHEN) &&
			   (argv[i][1] == 'M') &&
			   (argv[i][2] == NUL)) {
			argv[i++]= NULL;
			argv[i]= NULL;
#endif
		} else if (argv[i] &&
			   (argv[i][0] == HYPHEN) &&
			   (argv[i][1] == 'V') &&
			   (argv[i][2] == NUL)) {
			argv[i++]= NULL;
			argv[i]= NULL;
		}

/*
 *	If no command line "-f" args then look for "makefile", and then for
 *	"Makefile" if "makefile" isn't found
 */
	if (is_false(makefile_read)) {
		(void)read_dir(cached_names.dot, (char *)NULL, (Property)NULL, (char *)NULL);
		if (is_true(cached_names.makefile->stat.is_file)) {
			primary_makefile = cached_names.makefile;
			makefile_read= read_makefile(cached_names.makefile, false, false, true);
		}
		if (is_false(makefile_read) && is_true(cached_names.Makefile->stat.is_file)) {
			primary_makefile = cached_names.Makefile;
			makefile_read= read_makefile(cached_names.Makefile,
				false, false, true);
		}
	};
	flag.trace_reader= false;
	flag.do_not_exec_rule= do_not_exec_rule;

/*
 *	Make sure KEEP_STATE is in the environment if KEEP_STATE is on
 */
	if (((macro= get_prop(cached_names.keep_state->prop, macro_prop)) != NULL) &&
	    is_true(macro->body.macro.exported))
		flag.keep_state= true;
	if (is_true(flag.keep_state)) {
		if (macro == NULL)
			macro= maybe_append_prop(cached_names.keep_state, macro_prop);
		macro->body.macro.exported= true;
		(void)setvar(cached_names.keep_state, cached_names.empty_suffix_name, false);
	};

#ifdef PARALLEL
/*
 *	Set the parallel variables in the environment
 */
	if ((macro= get_prop(cached_names.remote_command->prop, macro_prop)) != NULL) {
		macro->body.macro.exported= true;
		(void)setvar(cached_names.remote_command, macro->body.macro.value, false);
	}

/*
 *	If this is a parallelizable run, read the MAKE_MACHINES environment
 *	variable or read the .make.machines file.
 */
	flag.parent = true;
	if (cached_names.make_machines == NULL) {
		(void)sprintf(machines_path, "%s/.make.machines", getenv("HOME"));
		cached_names.make_machines = getname(machines_path, FIND_LENGTH);
		default_make_machines = true;
	} else	default_make_machines = false;
	if (is_true(flag.no_parallel) || is_true(flag.touch) || is_true(flag.quest)
		    || is_true(flag.do_not_exec_rule) || is_true(flag.report_dependencies))
		parallel_flag = false;
	else if ((machines_list = getenv(cached_names.MAKE_MACHINES->string)) != NULL) {
		parallel_flag = true;
		flag.parent = false;
	} else if ((machines_file = fopen(cached_names.make_machines->string, "r")) != NULL) {
		if (fstat(fileno(machines_file), &machines_buf) < 0)
			fatal("fstat of %s failed: %s",
			      cached_names.make_machines->string, errmsg(errno));
		machines_list = (char *)Malloc(machines_buf.st_size + 2 +
					       cached_names.MAKE_MACHINES->hash.length);
		(void)sprintf(machines_list, "%s=", cached_names.MAKE_MACHINES->string);
		if (fread(machines_list+cached_names.MAKE_MACHINES->hash.length+1,
			  sizeof(char), machines_buf.st_size, machines_file)
		    				!= machines_buf.st_size) {
			warning("Unable to read %s", cached_names.make_machines->string);
			(void)fclose(machines_file);
		} else {
			(void)fclose(machines_file);
			*(machines_list+cached_names.MAKE_MACHINES->hash.length
			     +1+machines_buf.st_size) = '\0';
			if (putenv(machines_list) != 0) {
				warning("Couldn't put %s in environment",
					cached_names.make_machines->string);
			} else {
				machines_list += cached_names.MAKE_MACHINES->hash.length+1;
				parallel_flag = true;
			}
		}
	} else if (is_false(default_make_machines)) {
			fatal("Open of `%s' failed: %s",
			      cached_names.make_machines->string, errmsg(errno));
		}
/*
 *	Set up the array of remote machines and machine process loads
 */
#define skipspace(x) while(*x && (*x == ' ' || *x == '\t' || *x == ',')) x++
#define skipword(x) while(*x && *x != ' ' && *x != '\t' && *x != '\n' && *x != ',' && *x != '=') x++
#define skiptoend(x) while(*x && *x != '\n') x++

	if (is_true(parallel_flag)) {
		char *machine_string, *ms, **mp, *arg;
		int i, *ml, *lp, *mm, *fp, limit;
		Boolean foundeq, foundend;
		long *bp;
		u_long *ap;
		struct statsswtch stat;
		struct hostent *hp;

		(void)gethostname(myhost, 32);
		myhost[32] = '\0';
		hp = gethostbyname(myhost);
		bcopy(hp->h_addr, (char *)&myaddr, hp->h_length);
		ms = machines_list;
		while (*ms && isspace(*ms)) ms++;
		machine_string = (char *)Malloc(strlen(ms)+1);
		(void)strcpy(machine_string, ms);
		ms = machine_string;
		while (*ms) {
			machine_cnt++;
			skiptoend(ms);
			if (*ms) ms++;
		}
		machines = (char **)Malloc((machine_cnt+1) * sizeof(char *));
		machine_addr = (u_long *)Malloc(machine_cnt * sizeof(u_long));
		machine_load = (int *)Malloc(machine_cnt * sizeof(int));
		machine_limit = (int *)Malloc(machine_cnt * sizeof(int));
		machine_max = (int *)Malloc(machine_cnt * sizeof(int));
		machine_boot = (long *)Malloc(machine_cnt * sizeof(long));
		machine_failcnt = (int *)Malloc(machine_cnt * sizeof(int));
		for (ms=machine_string, mp=machines, ml=machine_limit,
		     ap=machine_addr, lp=machine_load, mm=machine_max,
		     bp=machine_boot, fp=machine_failcnt;
		     *ms != NULL;) {
			skipspace(ms);
			*mp = ms;
			skipword(ms);
			if (*ms && *ms == '\n')
				foundend = true;
			else	foundend = false;
			if (*ms)
				*ms++ = '\0';
			if (is_false(foundend)) {
				skipspace(ms);
				if (*ms && *ms == '\n') {
					ms++;
					foundend = true;
				}
			}
			if (**mp == '\0' || (hp=gethostbyname(*mp)) == NULL) {
				if (**mp != '\0')
					warning("Ignoring unknown host `%s'", *mp);
				machine_cnt--;
				if (is_false(foundend)) {
					skiptoend(ms);
					if (*ms) ms++;
				}
			} else {
				limit = 2;
				while (*ms && is_false(foundend)) {
					foundeq = false;
					arg = ms;
					skipword(ms);
					if (*ms && *ms == '=')
						foundeq = true;
					if (*ms && *ms == '\n')
						foundend = true;
					if (*ms) *ms++ = '\0';
					skipspace(ms);
					if (strcmp(arg, "max") == 0) {
						if (*ms && is_false(foundend)
						      && *ms == '=') {
							foundeq = true;
							ms++;
							skipspace(ms);
						}
						if (is_true(foundeq)
						      && is_false(foundend)) {
							arg = ms;
							skipword(ms);
							if (*ms && *ms == '\n')
								foundend = true;
							if (*ms) *ms++ = '\0';
							limit = (int)strtol(arg, &arg, 10);
							if (*arg) {
								warning("Expected number for max option for host %s", *mp);
								limit = 2;
							}
							else if (limit < 1)
								warning("Max option value must be positive number for host %s", *mp);
							if (limit < 1) limit = 2;
						}
					}
					/* else if ... for each option */
					else {
						warning("Unknown option: `%s'", arg);
						if (*ms && is_false(foundend)
						      && *ms == '=') {
							ms++;
							skipword(ms);
							skipspace(ms);
						}
					}
					if (is_false(foundend))
						skipspace(ms);
					if (*ms && *ms == '\n') {
						foundend = true;
						ms++;
					}
				}
				bcopy(hp->h_addr, (char *)ap, hp->h_length);
				if (*ap != myaddr) {
					if (is_false(host_stat(*ap, &stat))) {
						*fp = 1;
						*mm = -1;
						*bp = 0;
					} else {
						for (i=0, *lp=0; i<CP_IDLE; i++)
							*lp += stat.cp_time[i];
						*mm = stat.cp_time[CP_IDLE];
						*bp = stat.boottime.tv_sec;
						*fp = 0;
					}
				}
				*ml = limit;
				mp++;
				ml++;
				ap++;
				lp++;
				mm++;
				bp++;
				fp++;
			}
		}
		if (machine_cnt < 1) {
			parallel_flag = false;
		} else {
			*mp = NULL;
			mymachine = -1;
			for (mp=machines, ap=machine_addr, i=0;
			     *mp; mp++, ap++, i++)
				if (*ap == myaddr) {
					mymachine = i;
					break;
				}
			(void)getrusage(RUSAGE_SELF, &rusage);
			first_time = true;
		}
	}
#endif

	sigivalue= signal(SIGINT, (int (*) ()) SIG_IGN);
	sigqvalue= signal(SIGQUIT, (int (*) ()) SIG_IGN);
	enable_interrupt(handle_interrupt);

#ifdef PARALLEL
/*
 *	Enable interrupt handler for alarms
 */
	vec.sv_handler = doalarm;
	vec.sv_mask = 0;
	vec.sv_flags = SV_INTERRUPT;
	if (sigvec(SIGALRM, &vec, (struct sigvec *)0) < 0)
		fatal("sigvec for alarm failed: %s", errmsg(errno));
#endif

/*
 *	Check if make should report
 */
	if (getenv(cached_names.sunpro_dependencies->string) != NULL) {
		report_dependency("");
		(void)fprintf(get_report_file(), "\n");
	};

/*
 *	Make sure SUNPRO_DEPENDENCIES is exported (or not) properly
 *      and NSE_DEP.
 */
	if (is_true(flag.keep_state)) {
		maybe_append_prop(cached_names.sunpro_dependencies, macro_prop)->
			body.macro.exported= true;
		(void)setvar(cached_names.sunpro_dependencies,
			     getname("", FIND_LENGTH),
			     false);
		(void)setenv("NSE_DEP", getwd(curdir));
	} else
		maybe_append_prop(cached_names.sunpro_dependencies, macro_prop)->
			body.macro.exported= false;


#ifdef PARALLEL
	cp = getenv("MAKETOOL_PORT");
	if (cp != NULL) {
		maketool_report = true;
		(void)sscanf(cp, "%s %d", host, &maketool_port);
		maketool_addr =
		  ((struct in_addr *)gethostbyname(host)->h_addr)->s_addr;
	} else	maketool_report = false;
#endif

	working_on_targets= true;
	makefile_type= reading_nothing;
	if (is_true(flag.trace_status))
		printdesc();
	flag.trace_reader= false;
	check_current_path();
#ifdef PARALLEL
	if (is_true(parallel_flag))
		temp_file_directory = current_path->string;
#endif
	(void)doname(cached_names.init, true, true);
	recursion_level= 1;
#ifdef PARALLEL
	flag.parallel = parallel_flag;
#else
	flag.parallel = false;
#endif
/*
 *	make remaining args
 */
#ifdef PARALLEL
	if (is_false(flag.report_dependencies) && is_true(flag.parallel)) {
		for (i= 1; i < argc; i++)
			if ((cp= argv[i]) != NULL) {
				commands_done= false;
				default_target_to_build= getname(cp, FIND_LENGTH);
				top_level_target = strdup(default_target_to_build->string);
				result = doname_check(default_target_to_build,
						      true, false, false);
				if (is_false(commands_done) &&
				    (result == build_ok) &&
				    is_false(flag.quest) &&
				    (exists(default_target_to_build) > FILE_DOESNT_EXIST))
					(void)printf("`%s' is up to date.\n",
						     default_target_to_build->string);
			}
		finish_running();
	}
#endif
	for (i= 1; i < argc; i++)
	    if ((cp= argv[i]) != NULL) {
		target_to_make_found= true;
		default_target_to_build= getname(cp, FIND_LENGTH);
                top_level_target = strdup(default_target_to_build->string);
		commands_done= false;
		if (is_true(flag.parallel))
			result= default_target_to_build->state;
		else	result= doname_check(default_target_to_build, true, false, false);
		if (result != build_failed)
			report_recursion(default_target_to_build);
		if (is_true(build_failed_seen))
			warning("Target `%s' not remade because of errors",
			      default_target_to_build->string);
		build_failed_seen = false;
		if (is_true(flag.report_dependencies))
			print_dependencies(default_target_to_build,
				get_prop(default_target_to_build->prop, line_prop));
		default_target_to_build->stat.time= FILE_NO_TIME;
		if (default_target_to_build->colon_splits > 0)
			default_target_to_build->state = build_dont_know;
		if (is_false(flag.parallel) &&
		    is_false(commands_done) &&
		    (result == build_ok) &&
		    is_false(flag.quest) &&
		    is_false(flag.report_dependencies) &&
		    (exists(default_target_to_build) > FILE_DOESNT_EXIST))
			(void)printf("`%s' is up to date.\n",
				     default_target_to_build->string);
	    };

/*
 *	If no file arguments have been encountered,
 *	make the first name encountered that doesnt start with a dot
 */
	if (is_false(flag.interactive) && is_false(target_to_make_found)) {
		if (default_target_to_build == NULL)
			fatal("No arguments to build");
		commands_done= false;
		top_level_target = strdup(default_target_to_build->string);
		result= doname_parallel(default_target_to_build, true, false);
		report_recursion(default_target_to_build);
		if (is_true(build_failed_seen))
			warning("Target `%s' not remade because of errors",
			      default_target_to_build->string);
		build_failed_seen = false;
		if (is_true(flag.report_dependencies))
			print_dependencies(default_target_to_build,
				get_prop(default_target_to_build->prop, line_prop));
		default_target_to_build->stat.time= FILE_NO_TIME;
		if (default_target_to_build->colon_splits > 0)
			default_target_to_build->state = build_dont_know;
		if (is_false(commands_done) &&
		    (result == build_ok) &&
		    is_false(flag.quest) &&
		    is_false(flag.report_dependencies) &&
		    (exists(default_target_to_build) > FILE_DOESNT_EXIST))
			(void)printf("`%s' is up to date.\n",
				     default_target_to_build->string);
	};

	if (is_true(flag.interactive))
	    while (1) {
		(void)fflush(stderr);
		(void)printf("Target: ");
		(void)fflush(stdout);
		if (gets(command) == NULL)
			break;
		if (command[0] == HYPHEN) {
			(void)parse_command_option(command[1]);
			continue;
		};
		if ((name= getname(command, FIND_LENGTH)) == cached_names.quit)
			break;
		commands_done= false;
		(void)doname_parallel(name, true, false);
		report_recursion(name);
		if (is_true(flag.report_dependencies))
			print_dependencies(name,
				get_prop(name->prop, line_prop));
		name->stat.time= FILE_NO_TIME;
		if (is_false(commands_done) &&
		    is_false(flag.quest) &&
		    is_false(flag.report_dependencies) &&
		    (exists(name) > FILE_DOESNT_EXIST))
			(void)printf("`%s' is up to date.\n", name->string);
		for (i= HASHSIZE - 1; i >= 0; i--)
			for (name= hashtab[i]; name != NULL; name= name->next) {
				name->stat.time= FILE_NO_TIME;
				name->state= build_dont_know;
			};
	    };

#ifdef NSE
	exit(nse_exit_status());
#else
	exit(0);
#endif
}

/*
 *	myexit() is called from exit() and performs cleanup actions
 */
/*ARGSUSED*/
static int
myexit(status, cwd)
	int	status;
	char	*cwd;
{
#ifdef PARALLEL
	Running		rp;
	Property	line;
#endif
	char		push_cmd[MAXPATHLEN + MAXPATHLEN + NSE_TFS_PUSH_LEN +3];
	char		*active;


#ifdef PARALLEL
	flag.parallel= false;
#endif
	/* Build the target .DONE or .FAILED if we caught an error */
	if (is_false(flag.quest)) {
		if ((status != 0) && (cached_names.failed->prop != NULL)) {
			(void)doname(cached_names.failed, false, true);
		} else {
			(void)doname(cached_names.done, false, true);
		}
	}
	/* Remove the temp file utilities report dependencies thru if it is */
	/* still around */
	if (temp_file_name != NULL) {
		(void)unlink(temp_file_name->string);
	};
	/* Do not save the current command in .make.state if make was interrupted */
	if (current_line != NULL) {
		command_changed= true;
		current_line->body.line.command_used= NULL;
	};
#ifdef PARALLEL
	for(rp = running_list; rp != NULL; rp = rp->next) {
		if (rp->temp_file != NULL)
			(void)unlink(rp->temp_file->string);
		if (rp->stdout_file != NULL)
			(void)unlink(rp->stdout_file->string);
		if (rp->stderr_file != NULL)
			(void)unlink(rp->stderr_file->string);
		command_changed= true;
		line = get_prop(rp->target->prop, line_prop);
		if (line != NULL)
			line->body.line.command_used= NULL;
	}
#endif
	/* Remove the statefile lock file */
	if (lock_file_name != NULL) {
		(void)unlink(lock_file_name);
	};
	/* Write .make.state */
	write_state_file();
        /* if running inside an activated environment, push the
	 * .nse_depinfo file (if written) */
	active = getenv(NSE_VARIANT_ENV);
	if ((cwd[0] != 0) && (NULL != active) &&
	    (0 != strcmp(active, NSE_RT_SOURCE_NAME)) &&
	    !flag.do_not_exec_rule && !flag.report_dependencies) {
		(void)sprintf(push_cmd, "%s %s/%s",NSE_TFS_PUSH,
			      cwd, NSE_DEPINFO);
		(void)system(push_cmd);
	}
}

/*
 *	This is where C-C traps are caught
 */
#ifdef V4_0
void
#else
int
#endif
handle_interrupt()
{
	Property		member;
#ifdef PARALLEL
	Running			rp;
#endif

	(void)fflush(stdout);
#ifdef PARALLEL
        finish_children(false);    /* Clean up all parallel children already finished */
#endif
	/* Make sure the processes running under us terminate first */
	while (wait((union wait *)NULL) != -1);
	/* Delete the current targets unless they are precious */
	if ((current_target != NULL) &&
	    (current_target->member_class != not_member) &&
	    ((member= get_prop(current_target->prop, member_prop)) != NULL))
		current_target= member->body.member.library;
	if (is_false(flag.do_not_exec_rule) && is_false(flag.touch) &&
	    is_false(flag.quest) &&
	    (current_target != NULL) &&
	    is_false(current_target->stat.is_precious)) {
		if (exists(current_target) != FILE_DOESNT_EXIST) {
		    (void)fprintf(stderr, "\n*** %s ", current_target->string);
		    if (current_target->stat.is_dir)
			(void)fprintf(stderr, "not removed.\n", current_target->string);
		    else if (unlink(current_target->string) == 0)
			(void)fprintf(stderr, "removed.\n", current_target->string);
		    else
			(void)fprintf(stderr, "could not be removed: %s.\n",
					current_target->string,
					errmsg(errno));
		}
	};
#ifdef PARALLEL
	for(rp=running_list; rp != NULL; rp=rp->next) {
		if (rp->state != build_running)
			continue;
		if ((rp->target->member_class != not_member) &&
		    ((member= get_prop(rp->target->prop, member_prop)) != NULL))
			rp->target= member->body.member.library;
		if (is_false(flag.do_not_exec_rule) && is_false(flag.touch) &&
		    is_false(flag.quest) &&
		    is_false(rp->target->stat.is_precious)) {
			if (exists(rp->target) != FILE_DOESNT_EXIST) {
			    (void)fprintf(stderr, "\n*** %s ", rp->target->string);
			    if (rp->target->stat.is_dir)
				(void)fprintf(stderr, "not removed.\n", rp->target->string);
			    else if (unlink(rp->target->string) == 0)
				(void)fprintf(stderr, "removed.\n", rp->target->string);
			    else
				(void)fprintf(stderr, "could not be removed: %s.\n",
						rp->target->string,
						errmsg(errno));
			}
		}
	}
#endif
	exit(2);
}

/*
 *	This routine sets a new interrupt handler for the signals make want to deal with
 *	It is used to turn signals off around vroot() calls
 */
void
enable_interrupt(handler)
#ifdef V4_0
	register void		(*handler) ();
#else
	register int		(*handler) ();
#endif

{
	if (sigivalue != SIG_IGN)
		(void)signal(SIGINT, handler);
	if (sigqvalue != SIG_IGN)
		(void)signal(SIGQUIT, handler);
}

#ifdef PARALLEL
/*
 *	Handle the alarm interrupt but do nothing.  Side effect is to
 *	cause return from wait3.
 */
/*ARGSUSED*/
#ifdef V4_0
void
#else
int
#endif
doalarm(sig, code, scp)
int sig, code;
struct sigcontext *scp;
{
#ifdef V4_0
	return;
#else
	return(0);
#endif
}
#endif


/*
 *	Scan the command line options and process the ones that start with "-"
 */
static void
read_command_options(argc, argv)
	register int		argc;
	register char		**argv;
{
	register int		i;
	register int		j;
	register char		ch;
	register int		makefile_next= 0;	/* flag to note -f option. */

	for (i= 1; i < argc; i++) {
		switch (makefile_next) {
		    case 1:
			makefile_next= 0;
			continue;
		    case 2:
			cached_names.make_state= getname(argv[i], FIND_LENGTH);
			makefile_next= 0;
			continue;
#ifdef PARALLEL
		    case 4:
			cached_names.make_machines= getname(argv[i], FIND_LENGTH);
			makefile_next= 0;
			continue;
#endif
		    case 8:
			depvar_add_to_list(getname(argv[i], FIND_LENGTH),false);
			makefile_next= 0;
			continue;
		};
		if ((argv[i] != NULL) && (argv[i][0] == HYPHEN)) {
			for (j= 1; (ch= argv[i][j]) != NUL; j++)
				makefile_next |= parse_command_option(ch);
			switch (makefile_next) {
			    case 0:
				argv[i]= NULL;
				break;
			    case 1:	 /* -f seen */
				argv[i]= "-f";
				break;
			    case 2:	/* -F seen */
				argv[i]= "-F";
				break;
#ifdef PARALLEL
			    case 4:	/* -M seen */
				argv[i]= "-M";
				break;
#endif
			    case 8:	/* -V seen */
				argv[i] = "-V";
				break;
			    default:	 /* more than one of -f, -F, -M seen */
				fatal("Illegal command line. More than one option requiring\nfile argument given in the same argument group");
			};
		};
	};
}


/*
 *	Parse make command line options
 */
static int
parse_command_option(ch)
	register char		ch;
{
	switch (ch) {
	    case 'B':			 /* Obsolete */
		return(0);
	    case 'b':			 /* Obsolete */
		append_char(ch, &makeflags_string);
		return(0);
	    case 'D':			 /* Show lines read */
		read_trace_level++;
		return(0);
	    case 'd':			 /* debug flag */
		debug_level++;
		return(0);
#ifdef NSE
	    case 'E':
		if (is_false(flag.nse))
			append_char(ch, &makeflags_string);
		flag.nse= true;		 /* NSE checking */
		nse_init_source_suffixes();
		return(0);
#endif
	    case 'e':			 /* environment override flag */
		if (is_false(flag.env_wins))
			append_char(ch, &makeflags_string);
		flag.env_wins= true;
		return(0);
	    case 'F':			 /* Read alternative .make.state */
		return(2);
	    case 'f':			 /* Read alternative makefile(s) */
		return(1);
	    case 'g':			 /* sccs get files not found */
		return(0);
	    case 'i':			 /* ignore errors */
		if (is_false(flag.ignore_errors))
			append_char(ch, &makeflags_string);
		flag.ignore_errors= true;
		return(0);
	    case 'k':			 /* Keep making even after errors */
		if (is_false(flag.continue_after_error))
			append_char(ch, &makeflags_string);
		flag.continue_after_error= true;
		return(0);
	    case 'l':			 /* Interactive mode */
		flag.interactive= true;
		return(0);
	    case 'm':			 /* Obsolete */
		return(0);
#ifdef PARALLEL
	    case 'M':			 /* Read alternative make.machines file */
		return(4);
#endif
	    case 'n':			 /* print, not exec commands */
		if (is_false(flag.do_not_exec_rule))
			append_char(ch, &makeflags_string);
		flag.do_not_exec_rule= true;
		return(0);
	    case 'N':			 /* Reverse -n */
		if (is_true(flag.do_not_exec_rule))
			append_char(ch, &makeflags_string);
		flag.do_not_exec_rule= false;
		return(0);
	    case 'P':			 /* print for selected targets */
		flag.report_dependencies= true;
		return(0);
	    case 'p':			 /* print description */
		flag.trace_status= true;
		return(0);
	    case 'q':			 /* question flag */
		if (is_false(flag.quest))
			append_char(ch, &makeflags_string);
		flag.quest= true;
		return(0);
	    case 'r':			 /* turn off internal rules */
		flag.ignore_default_mk= true;
		return(0);
#ifdef PARALLEL
	    case 'R':			/* don't run in parallel */
		if (is_false(flag.no_parallel))
			append_char(ch, &makeflags_string);
		flag.no_parallel= true;
		return(0);
#endif
	    case 'S':			 /* Reverse -k */
		if (is_true(flag.continue_after_error))
			append_char(ch, &makeflags_string);
		flag.continue_after_error= false;
		return(0);
	    case 's':			 /* silent flag */
		if (is_false(flag.silent))
			append_char(ch, &makeflags_string);
		flag.silent= true;
		return(0);
	    case 't':			 /* touch flag */
		if (is_false(flag.touch))
			append_char(ch, &makeflags_string);
		flag.touch= true;
		return(0);
	    case 'T':			/* Combined with -P */
					/* Temp flag to aid conversion */
		flag.target_variants= true;
		return(0);
	    case 'V':
		return(8);		/* Combined with -P */
					/* Does a shell var affect deps? */
#ifdef V4_0
	    case 'X':			/* Filter stdout */
		if (is_false(flag.filter_stderr))
			append_char(ch, &makeflags_string);
		flag.filter_stderr= true;
		return(0);
#endif
	    default:
		if (is_false(flag.interactive))
			fatal("Unknown option `-%c'", ch);
	}
	return(0);
}


/*
 *	Set the magic macros TARGET_ARCH & HOST_ARCH.
 *	If version 4.0, also set TARGET_MACH & HOST_MACH
 */
static void
set_target_host_arch()
{
	String		result_string;
	char		buffer[STRING_BUFFER_LENGTH];
	FILE		*pipe;
	Name		name;
	register int	ch;
	Property	macro;

	init_string_from_stack(result_string, buffer);
	append_char('-', &result_string);
	if ((pipe= popen("/bin/arch", "r")) == NULL)
		fatal("Execute of /bin/arch failed");
	while ((ch= getc(pipe)) != EOF)
		append_char(ch, &result_string);
	if (pclose(pipe) != NULL)
		fatal("Execute of /bin/arch failed");

	name= getname(result_string.buffer.start, strlen(result_string.buffer.start)-1);
#ifdef NSE
	macro = setvar(cached_names.host_arch, name, false);
	macro->body.macro.imported= true;
	macro = setvar(cached_names.target_arch, name, false);
	macro->body.macro.imported= true;
#else
	(void)setvar(cached_names.host_arch, name, false);
	(void)setvar(cached_names.target_arch, name, false);
#endif
#ifdef V4_0
	init_string_from_stack(result_string, buffer);
	append_char('-', &result_string);
	if ((pipe= popen("/bin/mach", "r")) == NULL)
		fatal("Execute of /bin/mach failed");
	while ((ch= getc(pipe)) != EOF)
		append_char(ch, &result_string);
	if (pclose(pipe) != NULL)
		fatal("Execute of /bin/mach failed");

	name= getname(result_string.buffer.start, strlen(result_string.buffer.start)-1);
#ifdef NSE
	macro = setvar(cached_names.host_mach, name, false);
	macro->body.macro.imported= true;
	macro = setvar(cached_names.target_mach, name, false);
	macro->body.macro.imported= true;
#else
	(void)setvar(cached_names.host_mach, name, false);
	(void)setvar(cached_names.target_mach, name, false);
#endif
#endif
}


/*
 *	This routine reads the process environment when make starts and enters it as make macros
 *	The environment variable SHELL is ignored
 */
static void
read_environment(read_only)
	Boolean		read_only;
{
	register char		**environment;
	register char		*value;
	register char		*name;
	register Name		macro;
	register Property       prop;
	Property		val;

	reading_environment= true;
	environment= environ;
	for (; *environment; environment++) {
		name= *environment;
		value= index(name, EQUAL);
		if (is_equaln(name, "SHELL=", 6))
			continue;
		if (is_equaln(name, "MAKEFLAGS=", 6))
			flag.report_pwd= true;
		macro= getname(name, value - name);
		prop= maybe_append_prop(macro, macro_prop);
		prop->body.macro.exported= true;
		if ((value == NULL) || ((value + 1)[0] == NUL))
			val = setvar(macro, (Name) NULL, false);
		else
			val = setvar(macro, getname(value + 1, FIND_LENGTH), false);
#ifdef NSE
		/*
		 * Must be after the call to setvar() as it sets
		 * imported to false.
		 */
		prop->body.macro.imported= true;
#endif
		val->body.macro.read_only = read_only;
	};
	reading_environment= false;
}

/*
 *	Read one makefile and check the result
 */
static Boolean
read_makefile(makefile, complain, must_exist, report_file)
	register Name		makefile;
	Boolean			complain;
	Boolean			must_exist;
	Boolean			report_file;
{
	Boolean			b;

	makefile_type= reading_makefile;
	recursion_level= 0;
	reading_dependencies= true;
	b = read_simple_file(makefile, true, true, complain,
		must_exist, report_file, false);
	reading_dependencies= false;
	return b;
	
}


/*
 *	If this is a recursive make and the parent make has KEEP_STATE on
 *	this routine reports the dependency to the parent make
 */
static void
report_recursion(target)
	register Name		target;
{
	register Dependency	dp;
	register FILE		*report_file= get_report_file();

	if (report_file == NULL) {
		return;
	}
	if (primary_makefile == NULL) {
		/*
		 * This can happen when there is no makefile and
		 * only implicit rules are being used.
		 */
		nse_no_makefile(target);
		return;
	}
	check_current_path();
	(void)fprintf(report_file,
		      "%s: %s ",
		      get_target_being_reported_for(),
		      cached_names.recursive->string);
	report_dependency(current_path->string);
	report_dependency(target->string);
	report_dependency(primary_makefile->string);
#ifdef EWA
	dp = makefiles_used;
	if (is_false(flag.ignore_default_mk)) {
		dp= dp->next;
	}
	report_dependency(dp->name->string);
#endif
	(void)fprintf(report_file, "\n");
}
