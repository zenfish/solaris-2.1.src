/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)main.c	1.21	92/07/12 SMI"

/*
 *	File:		main.c
 *
 *	Description:	This file is the top-level entry point
 *			for the program.  It's main tasks are to
 *			initialize XView, initialize TCL, and
 *			start the notifier.
 *
 *			Typically, the name of a TCL script is
 *			supplied as an argument, although this
 *			is not required.  Unlike /bin/sh & /bin/csh,
 *			the program listens for input on stdin
 *			regardless of whether or not a TCL script
 *			is supplied.  This is done via the -i command
 *			line option.
 *
 *			For the lack of a better term, this program
 *			is referred to as "wsh", for "window shell",
 *			simple because it provides a "shell-like"
 *			interpretive interface to the window system
 *			via XView.
 *
 *	Usage:		wsh [xview args] [-i] [filename]
 *				where [filename] must be the last
 *				argument supplied on the command line.
 */


#include "parser.h"
#include "common.h"
#include "disp_env.h"
#include <sys/types.h>
#include <sys/param.h>
#include <sys/wait.h>
#include <errno.h>
#include <locale.h>

#ifndef SVR4

#ifdef sun386
#if !(defined WEXITSTATUS)
#define	WEXITSTATUS(stat)	((int)(((stat)>>8)&0377))
#endif
#endif

extern	char		*sys_errlist[];
#define strerror(err)	sys_errlist[err]
#endif

#define	USAGE		"Usage: %s [xview args] [-i] [file]\n"

#define ABORT \
	"The program cannot continue because a base frame does\n \
	 not exist on which to start the XView Notifier.  This\n \
	 is due to a fatal syntax error in one of your TCL scripts."

#define MUTE_CHILD \
	"Unable to run the requested program, and unable to obtain any\n \
	 status information because the child process was unable to\n \
	 create the status file `/tmp/%s%d' for this reason: `%s'."

#define MUTE_PARENT \
	"Unable to run the requested program, and unable to obtain the\n \
	 status information from the child process because `%s'was unable to\n \
	 open the status file `/tmp/%s%d' for this reason: `%s'."

extern char		*optarg;
extern int		optind;
extern Tool_object	*tool_head;
extern Tool_object	*tool_main;
extern Event		input_event;
extern Xv_opaque	input_focus;
extern char		*find_pwd();
extern Notify_value 	handle_tty_input();
extern void		put_prompt();
extern char		*get_result();

char			*progname;


main(argc, argv)
	int	argc;
	char	**argv;
{
	int		c;
	Xv_opaque	root;
	int		interactive = 0;
	char		script[MAXPATHLEN];
	char		*msg;

	/* Initialize Ourself */
	progname = argv[0];

	/* Initialize Library */
	setlocale(LC_ALL, "");

	/* Initialize any environment variables beyond what "framework" does */
	env_init(&argc, argv);

	/* Initialize XView */
	xv_init(XV_INIT_ARGC_PTR_ARGV, &argc, argv, 
#ifdef xview_xv_version_DEFINED
		XV_USE_LOCALE, TRUE,
#endif
		NULL);


	while ((c = getopt(argc, argv, "i")) != -1) {
		switch (c) {
		case 'i' :
			interactive++;
			break;
		case '?' :
			msg = (char *)malloc(strlen(USAGE) +
				strlen(progname) + 10);
			sprintf(msg, USAGE, progname);
			process_failed(NULL, NULL, msg, 1);
			break;
		}
	}

	/*
	 * If TCL script named, get full path to it.  If explicitly
	 * relative or absolute, then use it as specified, otherwise
	 * use environment variables to find the script.
	 */
	script[0] = NULL;
	/* if nothing on command line, assume "display.t" */
	sprintf (script, "display.t");
	if (optind <= argc-1) {
		optarg = argv[optind];
		if ((optarg[0] == '.') || (optarg[0] == '/'))
			sprintf(script, "%s", optarg);
		else
			sprintf(script, "%s/%s", find_pwd(), argv[optind]);
	}


	/*
	 * Setup a TCL Interpreter, and execute TCL script.
	 * Even if no script was provided, we still want to
	 * initialize a TCL interpreter.
	 * If there was some syntax error in the TCL script,
	 * then nothing would be displayed.  So display the error,
	 * but don't exit, 'cause you can still enter commands
	 * on stdin if interactive mode was requested.
	 */
	if (tcl_init(script)) {

		/*
		 * If we don't have a base frame in which to `parent'
		 * the notice, then create a temporary one.  Otherwise,
		 * the existing base frame is the parent.
		 */
		c = 0;
		if (tool_main == NULL) {
			root = (Xv_opaque)xv_create(NULL, FRAME,
				XV_SHOW, FALSE, NULL);
			c = 1;
		} else
			root = tool_main->handle;

		/* Display error in popup notice */
		display_error(root, get_result(),
			(int)xv_get(
			    (Xv_opaque)xv_get(root, XV_OWNER),
			    XV_WIDTH) / 2,
			(int)xv_get(
			    (Xv_opaque)xv_get(root, XV_OWNER),
			    XV_HEIGHT) / 2,
			0);

		/* If temporary base frame was created, then delete it */
		if (c)
			xv_destroy(root);
	}


	/*
	 * If interactive mode requested, then set handler so
	 * we can see input on stdin.
	 */
	if (interactive) {
		notify_set_input_func((Notify_client)10101,
			handle_tty_input, fileno(stdin));
		put_prompt();
	}

	/*
	 * If we don't have a base frame that can be passed to
	 * xv_main_loop(), then we have to start the Notifier
	 * manually.  Once a base frame is created, the user
	 * can "force" xv_main_loop() via the "WLoop" command.
	 * This only applies if interactive mode is requested,
	 * or if we have some frame that can be displayed.
	 */
	if (tool_main == NULL) {
		flush_display();
		if ((tool_head != NULL) || interactive)
			notify_start();
	}


	/*
	 * Check to see whether a base frame exists.  If not,
	 * then display notice and exit.  We can exit because at
	 * this point, we don't have a base frame to pass to
	 * xv_main_loop().
	 */
	if ((tool_main == NULL) || (tool_main->handle == NULL))
		process_failed(NULL, NULL, ABORT, 99);

	xv_main_loop(tool_main->handle);
	exit(0);
}



/*
 *	process_failed
 *
 *	Display the specified message.  If code is non-zero,
 *	exit with it.
 */
process_failed(window, event, msg, code)
	Xv_opaque	window;
	Event		*event;
	char		*msg;
	int		code;
{
	int		x, y;
	Xv_opaque	root = window;

	if (msg && msg[0]) {
		if (!root) {
			root = (Xv_opaque)xv_create(NULL, FRAME,
				XV_SHOW, FALSE, NULL);
			x = (int)xv_get(
		    		(Xv_opaque)xv_get(root, XV_OWNER),
		    		XV_WIDTH) / 2;
			y = (int)xv_get(
		    		(Xv_opaque)xv_get(root, XV_OWNER),
		    		XV_HEIGHT) / 2;
		} else {
			x = event_x(event);
			y = event_y(event);
		}

		display_error(root, msg, x, y, 1);

		if (!window)
			xv_destroy(root);
	}

	if (code != 0)
		exit (code);
}


Notify_value
sigchldcatcher(me, pid, status, rusage)
	Notify_client	me;
	int		pid;
#ifdef sun386
	union wait	*status;
#else
	int		*status;
#endif
	struct rusage	*rusage;
{
	Xv_opaque	owner;
	Event		*event;
	char		*msg;
	char		*tmpptr;
	char		line[1024];
	char		path[MAXPATHLEN];
	FILE		*fp;

	if (WIFEXITED(*status)) {

		/* Check if child process exitted with no error */
		if (WEXITSTATUS(*status) == 0)
			return (NOTIFY_IGNORED);

		/*
		 *Child exitted with error.  So setup input focus
		 * for Notice.
		 */
		if (!input_focus) {
			owner = NULL;
			event = NULL;
		} else {
			owner = xv_get(input_focus, XV_OWNER);
			event = &input_event;
		}

		/*
		 * If child exitted but couldn't post a status message
		 * file, then report at least that.
		 */
		if (WEXITSTATUS(*status) != CHILD_ABORT) {
			msg = (char *)malloc(strlen(MUTE_CHILD) +
				strlen(progname) +
				strlen(strerror(WEXITSTATUS(*status))) + 20);
			sprintf(msg, MUTE_CHILD, progname, pid,
					strerror(WEXITSTATUS(*status)));
		} else {

			/* Message file exists.  Try to open it. */
			sprintf(path, "/tmp/%s%d", progname, pid);
			fp = fopen(path, "r");

			/* If unable to open, then report that at least. */
			if (!fp) {
				msg = (char *)malloc(strlen(MUTE_PARENT) +
					strlen(progname) +
					strlen(progname) +
					strlen(strerror(errno)) + 20);
				sprintf(msg, MUTE_PARENT, progname, progname,
					pid, strerror(errno));
			} else {

				/*
				 * Ah, finally!  Read the status file into
				 * a string, and delete the file.
				 */
				msg = (char *)malloc(1);
				while (fgets(line, 1024, fp) != NULL) {
					tmpptr = (char *)malloc(strlen(msg)
						+ strlen(line) + 1);
					sprintf(tmpptr, "%s%s", msg, line);
					free(msg);
					msg = tmpptr;
				}
				fclose(fp);
				unlink(path);
			}
		}

		/* Post message at specified input focus. */
		process_failed(owner, event, msg, 0);

		free(msg);
		return (NOTIFY_DONE);
	}
	return (NOTIFY_IGNORED);
}
