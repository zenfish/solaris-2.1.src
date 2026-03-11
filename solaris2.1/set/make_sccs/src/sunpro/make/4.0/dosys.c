#ifndef lint
static char sccsid[]= "@(#)dosys.c 1.6 87/12/21 Copyr 1986 Sun Micro";
#endif lint

/*
 *	Copyright (c) 1986 by Sun Microsystems, Inc	[Remotely from S5R2]
 */

#include "defs.h"
#include <sys/wait.h>
#include <sys/signal.h>
#include <sys/stat.h>
#include <sys/file.h>
#include <errno.h>
#include <ctype.h>

static int	filter_file;
char		filter_file_name[MAXPATHLEN];

/*
 *	await() wait for one child process and analyzes
 *	the returned status when the child process terminates.
 */
Boolean
await(ignore_error, silent_error, target, command)
	register Boolean	ignore_error;
	register Boolean	silent_error;
	Name			target;
	char			*command;
{
	union wait		status;
	register int		pid;
	struct stat		stat_buff;
	char			*buffer;
	FILE			*outfp;

	enable_interrupt(handle_interrupt);
	while ((pid= wait(&status)) != process_running)
		if (pid == -1)
			fatal("wait() failed: %s", errmsg(errno));
	process_running= -1;

	if (flag.filter_stderr) {
		(void)close(filter_file);
		if ((filter_file = open(filter_file_name, O_RDONLY, 0)) == -1)
			fatal("Could not open filter file for -X");
		if (fstat(filter_file, &stat_buff) != 0)
			fatal("Could not stat filter file for -X");
		if (stat_buff.st_size > 0) {
			check_current_path();
			(void)fprintf(stderr,
			    "\n**** Error: Directory %s Target %s:\n%s\n",
			    current_path->string, target->string, command);
			buffer = alloca(stat_buff.st_size);
			(void)read(filter_file, buffer, stat_buff.st_size);
			(void)fwrite(buffer, 1, stat_buff.st_size, stderr);
			(void)fwrite(buffer, 1, stat_buff.st_size, stdout);
			(void)fprintf(stdout,
			    "**** Error: Directory %s Target %s\n",
			    current_path->string, target->string);
		}
		(void)close(filter_file);
		(void)unlink(filter_file_name);
		outfp = stdout;
	} else {
		outfp = stderr;
	}

	(void)fflush(stdout);
	(void)fflush(stderr);

	if (status.w_status == 0) {
		return(succeeded);
	}

	/* If the child returned an error we now try to print a nice message */
	/* about that */
	if (is_false(silent_error)) {
		if (status.w_T.w_Retcode != 0)
			(void)fprintf(outfp, "*** Error code %d", status.w_T.w_Retcode);
		else {
			if (status.w_T.w_Termsig > NSIG)
				(void)fprintf(outfp, "*** Signal %d", status.w_T.w_Termsig);
			else
				(void)fprintf(outfp, "*** %s", sys_siglist[status.w_T.w_Termsig]);
			if (status.w_T.w_Coredump)
				(void)fprintf(outfp, " - core dumped");
		};
		if (is_true(ignore_error))
			(void)fprintf(outfp, " (ignored)");
		(void)fprintf(outfp, "\n");
		(void)fflush(outfp);
	};
	return(failed);
}

/*
 * redirect_stderr() will setup to filter stderr messages
 */
static void
redirect_stderr()
{
	(void)sprintf(filter_file_name, "/tmp/make.filter.%d", getpid());
	if ((filter_file = open(filter_file_name,
				O_WRONLY|O_CREAT|O_TRUNC,
				0777)) == -1)
		fatal("Could not open filter file for -X");

	(void)dup2(filter_file, fileno(stderr));
}

/*
 *	doshell() is used to run command lines that include shell meta-characters
 *	The make macro SHELL is supposed to contain a path to the shell
 */
static int
doshell(command, ignore_error)
	char			*command;
	register Boolean	ignore_error;
{
	register char		*shellname;
	char			*argv[4];
	register Name		shell= getvar(cached_names.shell);
	register int		waitpid;

	if ((shellname= rindex(shell->string, SLASH)) == NULL)
		shellname= shell->string;
	else
		shellname++;
	argv[0]= shellname;
	argv[1]= is_true(ignore_error) ? "-ce" : "-c";
	argv[2]= command;
	argv[3]= NULL;
	(void)fflush(stdout);
	if ((waitpid= vfork()) == 0) {
		enable_interrupt((int (*) ()) SIG_DFL);
		if (flag.filter_stderr)
			redirect_stderr();
		shell->string[shell->hash.length]= NUL;
		(void)execve(shell->string, argv, environ);
		fatal("Could not load Shell from `%s': %s", shell->string,
			errmsg(errno));
	};
	return(waitpid);
}

/*
 *	exec_vp(name, argv, envp, ignore_error)
 *		(like execve, but does path search)
 *	This starts command when make invokes it directly (without a shell)
 */
static Boolean
exec_vp(name, argv, envp, ignore_error)
	register char		*name;
	register char		**argv;
	char			*envp[NCARGS];
	register Boolean	ignore_error;
{
	register int		etxtbsy= 1;
	register char		*shellname;
	char			*shargv[4];
	register Name		shell= getvar(cached_names.shell);

try_again:
	(void)execve_vroot(name, argv, envp, vroot_path, VROOT_DEFAULT);
	switch (errno) {
	    case ENOEXEC:
	    case ENOENT:
		/* That failed. Let the shell handle it */
		if ((shellname= rindex(shell->string, SLASH)) == NULL)
			shellname= shell->string;
		else
			shellname++;
		shargv[0]= shellname;
		shargv[1]= is_true(ignore_error) ? "-c" : "-ce";
		shargv[2]= argv[0];
		shargv[3]= NULL;

		(void)execve_vroot(getvar(cached_names.shell)->string,
				   shargv,
				   envp,
				   vroot_path,
				   VROOT_DEFAULT);
		return(failed);
	    case ETXTBSY:
		/* The program is busy (debugged?). Wait and then try again */
		if (++etxtbsy > 5)
			return(failed);
		(void)sleep((unsigned) etxtbsy);
		goto try_again;
	    case EACCES:
	    case ENOMEM:
	    case E2BIG:
		return(failed);
	};

	return(failed);
}

/*
 *	doexec() will scan an argument string and split it into words
 *	thus building an argument list that can be passed to exec_ve()
 */
static int
doexec(command, ignore_error)
	register char		*command;
	register Boolean	ignore_error;
{
	register char		*t;
	register char		**p;
	char			**argv;
	register int		waitpid;
	int			arg_count = 10;

	for (t = command; *t != 0; t++)
		if (isspace(*t))
			arg_count++;
	argv= (char **)alloca(arg_count * sizeof(char *) * 2);

	p= &argv[1];			 /* reserve argv[0] for sh in case of
					  * exec_vp failure */
	argv[0] = alloca(strlen(command)+2);
	(void)strcpy(argv[0], command);

	/* Build list of argument words */
	for (t= command; *t;) {
		if (p >= &argv[arg_count])
			fatal("Command `%s' has more than %d arguments",
				command, arg_count);
		*p++= t;
		while (!isspace(*t) && (*t != NUL))
			t++;
		if (*t)
			for (*t++= NUL; isspace(*t); t++);
	};
	*p= NULL;

	/* Then exec the command with that argument list */
	(void)fflush(stdout);
	if ((waitpid= vfork()) == 0) {
		enable_interrupt((int (*) ()) SIG_DFL);
		if (flag.filter_stderr)
			redirect_stderr();
		(void)exec_vp(command, &argv[1], environ, ignore_error);
		fatal("Cannot load command `%s': %s", command, errmsg(errno));
	};
	return(waitpid);
}

/*
 *	Check if arg string contains meta chars and dispatch to the proper routine
 */
Doname
dosys(command, ignore_error, call_make, silent_error, target)
	register Name		command;
	register Boolean	ignore_error;
	register Boolean	call_make;
	Boolean			silent_error;
	Name			target;
{
	register char		*p= command->string;
	register char		*q;
	register int		length= command->hash.length;

	/* Strip spaces from head of command string */
	while (isspace(*p)) {
		p++, length--;
	};
	if (*p == NUL) {
		return(build_failed);
	};
	/* If we are faking it we just return */
	if (is_true(flag.do_not_exec_rule) &&
	    is_true(working_on_targets) &&
	    is_false(call_make)) {
		return(build_ok);
	};

	/* Copy string to make it OK to write it */
	q= alloca(length + 1);
	(void)strcpy(q, p);
	/* Run command directly if it contains no shell meta chars else run it */
	/* using the shell */
	process_running= is_true(command->meta) ?
		doshell(q, ignore_error) :
		doexec(q, ignore_error);
	if (is_true(await(ignore_error, silent_error, target, command->string)))
		return(build_ok);
	else
		return(build_failed);
}
