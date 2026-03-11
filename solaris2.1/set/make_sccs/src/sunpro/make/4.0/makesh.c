#ifndef lint
static char sccsid[]= "@(#)makesh.c 1.12 87/12/08 Copyr 1987 Sun Micro";
#endif lint

/*
 *	Copyright (c) 1987 by Sun Microsystems, Inc	[Remotely from S5R2]
 */

#define PARALLEL
#include "defs.h"
#include "report.h"
#include <sys/wait.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>

	Cmd_line	ar_replace_rule;
	Cached_names	cached_names;
	Name		current_path;
	Cmd_line	default_rule;
	Name		default_target_to_build;
	char		*env_port;
	Boolean		fatal_in_progress = false;
	Flag		flag;
	char		funny[128];
	Name		hashtab[HASHSIZE];
	Makefile_type	makefile_type;
	Dependency	makefiles_used;
	int		parallel_process_cnt=0;
	Percent		percent_list;
	Cmd_line	sccs_get_rule;
	Dependency	suffixes;
	Boolean		vpath_defined;
	Boolean		working_on_targets;
	int		process_running= -1;
#ifdef V4_0
	void		(*sigivalue)()= SIG_DFL;
	void		(*sigqvalue)()= SIG_DFL;
#else
	int		(*sigivalue)()= SIG_DFL;
	int		(*sigqvalue)()= SIG_DFL;
#endif
	pathpt		vroot_path = VROOT_DEFAULT;

#ifdef lint
	char		**environ;
	int		errno;
	char		*sys_siglist[1];
#endif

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
	(void)fflush(stdout);
	/* Make sure the process running under us terminates first */
	while (wait((union wait *)NULL) != -1);
	exit(2);
}

/*
 *	This routine sets a new interrupt handler for the signals makesh want to deal with
 */
void
enable_interrupt(handler)
	register int		(*handler) ();

{
	if (sigivalue != SIG_IGN)
		(void)signal(SIGINT, handler);
	if (sigqvalue != SIG_IGN)
		(void)signal(SIGQUIT, handler);
}

void
main(argc, argv)
	register int		argc;
	register char		*argv[];
{
	register char		*cp;
	Boolean			silent, ignore;
	Name			command;
	Doname			result;
#ifdef V4_0
	char			str[MAXPATHLEN+100];
#endif
	char			currdir[MAXPATHLEN];

	if (argc < 4) {
		(void)fprintf(stderr, "makesh: Too few arguments\n");
		exit(1);
	}
	/* Make the vroot package scan the path using shell semantics */
	set_path_style(0);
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

	/* Load the cached_names struct */
	cached_names.ar_replace= getname(".AR_REPLACE", FIND_LENGTH);
	cached_names.built_last_make_run= getname(".BUILT_LAST_MAKE_RUN", FIND_LENGTH);
	cached_names.c_at= getname("@", FIND_LENGTH);
	cached_names.current_make_version= getname("VERSION-1.0", FIND_LENGTH);
	cached_names.default_makefile= getname_fn("default.mk", FIND_LENGTH, FILE_TYPE);
	cached_names.default_rule= getname(".DEFAULT", FIND_LENGTH);
	cached_names.dollar= getname("$", FIND_LENGTH);
	cached_names.done= getname(".DONE", FIND_LENGTH);
	cached_names.dot= getname(".", FIND_LENGTH);
	cached_names.dotdot= getname("..", FIND_LENGTH);
	cached_names.dot_a= getname(".a", FIND_LENGTH);
	cached_names.dot_keep_state= getname(".KEEP_STATE", FIND_LENGTH);
	cached_names.empty_suffix_name= getname("", FIND_LENGTH);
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
	cached_names.makefile= getname("makefile", FIND_LENGTH);
	cached_names.Makefile= getname("Makefile", FIND_LENGTH);
	cached_names.makeflags= getname("MAKEFLAGS", FIND_LENGTH);
	cached_names.make_version= getname(".MAKE_VERSION", FIND_LENGTH);
	cached_names.mflags= getname("MFLAGS", FIND_LENGTH);
	cached_names.no_parallel= getname(".NO_PARALLEL", FIND_LENGTH);
	cached_names.parallel= getname(".PARALLEL", FIND_LENGTH);
	cached_names.path= getname("PATH", FIND_LENGTH);
	cached_names.percent= getname("%", FIND_LENGTH);
	cached_names.plus= getname("+", FIND_LENGTH);
	cached_names.precious= getname(".PRECIOUS", FIND_LENGTH);
	cached_names.query= getname("?", FIND_LENGTH);
	cached_names.quit= getname("quit", FIND_LENGTH);
	cached_names.remote_command= getname("REMOTE_COMMAND", FIND_LENGTH);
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

	sigivalue= signal(SIGINT, (int (*) ()) SIG_IGN);
	sigqvalue= signal(SIGQUIT, (int (*) ()) SIG_IGN);
	enable_interrupt(handle_interrupt);

	argv++;
#ifdef V4_0
	if (chdir(*argv) < 0) {
		(void)sprintf(str, "makesh: Unable to connect to %s from %s",
			*argv, getwd(currdir));
		perror(str);
		exit(1);
	}
#endif
	cached_names.shell= getname(*++argv, FIND_LENGTH);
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
	/*
	 * Make sure that the NSE_DEP environment variable reflects the current
	 * directory on this machine (which may be different due to symlinks).
	 */
	if (getenv("NSE_DEP") != NULL)
		(void)setenv("NSE_DEP", getwd(currdir));
	if ((*++argv)[1] == 's')
		flag.silent= true;
	else	flag.silent= false;
	for (argv++; *argv; argv++) {
		if (**argv == '@') {
			silent = true;
			(*argv)++;
		} else	silent = false;
		if (**argv == '-') {
			ignore = true;
			(*argv)++;
		} else	ignore = false;
		command = getname(*argv, FIND_LENGTH);
		if (command->hash.length > 0 && is_false(silent) && is_false(flag.silent))
			(void)printf("%s\n", command->string);
		result = dosys(command, ignore, false,
			       boolean(is_true(silent) && is_true(ignore)),
			       (Name)NULL);
		if (result == build_failed) {
			if (is_true(flag.silent))
				(void)printf("The following command caused the error:\n%s\n",
					     command->string);
			if (is_false(ignore)) {
				exit(1);
			}
		}
	}
	exit(0);
}

/*
 *	Return expanded value of macro. (simplified version from macro.c)
 */
Name
getvar(name)
	register Name		name;
{
	return(name);
}

/*
 *	Set a macro value, possibly supplying a daemon to be used when referencing the value
 *	(Simplified version from macro.c)
 */
Property
setvar_daemon(name, value, append, daemon)
	register Name		name;
	register Name		value;
	Boolean			append;
	enum daemon		daemon;
{
	register Property	macro= maybe_append_prop(name, macro_prop);
	String			destination;
	char			buffer[STRING_BUFFER_LENGTH];

	if ((makefile_type != reading_nothing) && is_true(macro->body.macro.read_only))
		return(macro);
	if (is_true(append)) {
		/* If we are appending we just tack the new value after the old */
		/* one with a space in between */
		init_string_from_stack(destination, buffer);
		if ((macro != NULL) && (macro->body.macro.value != NULL)) {
			append_string(macro->body.macro.value->string,
				      &destination,
				      (int)macro->body.macro.value->hash.length);
			if (value != NULL)
				append_char(SPACE, &destination);
		};
		if (value != NULL)
			append_string(value->string,
				      &destination,
				      (int)value->hash.length);
		value= getname(destination.buffer.start, FIND_LENGTH);
		if (is_true(destination.free_after_use))
			Free(destination.buffer.start);
	};
	/* Set the new values in the macro property block */
	macro->body.macro.value= value;
	macro->body.macro.daemon= daemon;
	/* If the user changes the VIRTUAL_ROOT we need to flush the vroot package cache */
	if (name == cached_names.path)
		flush_path_cache();
	if (name == cached_names.virtual_root)
		flush_vroot_cache();
	/* If this sets the VPATH we remember that */
	if ((name == cached_names.vpath) && (value != NULL) && (value->hash.length > 0))
		vpath_defined= true;
	return(macro);
}

/* Misc.c calls these but we don't need them */

/*ARGSUSED*/
void
await_parallel(waitflg)
Boolean waitflg;
{
}

/*ARGSUSED*/
void
build_suffix_list(target_suffix)
Name target_suffix;
{
}

/*ARGSUSED*/
void
finish_children(docheck)
Boolean docheck;
{
}
