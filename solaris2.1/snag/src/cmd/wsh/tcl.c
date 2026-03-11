/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)tcl.c	1.20	92/02/24 SMI"


/*
 *	File:		tcl.c
 *
 *	Description:	This file contains functions for initializing
 *			a TCL interpreter, access to TCL utilities,
 *			and the interface to the extensions to TCL
 *			which provide access to the window system
 *			and the SNAG framework.
 */

#include <stdio.h>
#include <string.h>
#include <sys/param.h>
#include <sys/ioctl.h>
#include <sys/filio.h>
#include <xview/notify.h>
#include "common.h"
#include "tcl.h"



static Tcl_Interp	*interp;

/* These are the TCL extension interface functions */
static 		WCreate();
static		WSet();
static		WGet();
static		WRowCol();
static		WDestroy();
static		WLoop();
static		apm();
static		filter();
static		where_am_i();
static		load_n_display();

/* These are the actual worker functions for the above interfaces */
extern int	xvset();
extern int	xvdestroy();
extern int	xvget();
extern int	xvrowcol();
extern int	xvloop();
extern int	admapm();
extern int	admfilter();
extern char	*find_pwd();
extern int	load_db_n_display();	/* XXX SHould this return char *? */



/*
 * Table of extended TCL commands.
 */
typedef struct tcl_cmds		Tcl_cmds;
struct tcl_cmds {
	char		*name;
	int		(*func)();
	ClientData	clientdata;
};


static Tcl_cmds		tcl_cmds[] = {
	"WCreate",	WCreate,	(ClientData)("WCreate"),
	"WSet",		WSet,		(ClientData)("WSet"),
	"WGet",		WGet,		(ClientData)("WGet"),
	"WRow",		WRowCol,	(ClientData)0,
	"WRows",	WRowCol,	(ClientData)1,
	"WCol",		WRowCol,	(ClientData)2,
	"WCols",	WRowCol,	(ClientData)3,
	"WLoop",	WLoop,		(ClientData)("WLoop"),
	"WDestroy",	WDestroy,	(ClientData)("WDestroy"),
	"apm", 		apm, 		(ClientData)("apm"),
	"filter", 	filter, 	(ClientData)("filter"),
	"where_am_i", 	where_am_i, 	(ClientData)("where_am_i"),
	"load_n_display",  load_n_display, (ClientData)("load_n_display"),
	NULL,		NULL,		(ClientData)NULL,
};


/*
 * Setup a TCL Interpreter.
 */
int
tcl_init(tclfile)
	char	*tclfile;
{
	char	line[MAXPATHLEN+10];
	int	i;

	/*
	 * Create a TCL interpreter, and register extended functions.
	 */
	interp = Tcl_CreateInterp();
	for (i=0; tcl_cmds[i].name != NULL; i++)
		Tcl_CreateCommand(interp, tcl_cmds[i].name,
				tcl_cmds[i].func,
				(ClientData) tcl_cmds[i].clientdata,
				NULL);

	/*
	 * Create a global variable: errno
	 */
	Tcl_SetVar(interp, "errno", "0", TCL_GLOBAL_ONLY);

	/*
	 * Check for access to TCL file.
	 */
	if (!tclfile || (tclfile[0] == NULL))
		return (0);
	if (access(tclfile, 0) != 0) {
		sprintf(line, "Unable to access %s\n", tclfile);
		set_result(line, TCL_VOLATILE);
		return (2);
	}

	/*
	 * Assemble the TCL script file, via `sourcing' it, ala .cshrc
	 */
	sprintf(line, "source %s", tclfile);
	return (Tcl_Eval(interp, line, 0, NULL));
}




/*
 *	GENERAL INTERFACE UTILITIES FOR TCL-PROVIDED FUNCTIONALITY
 */


/*
 *	Tcl_execute:
 *
 *	Execute a TCL command.
 */

int
Tcl_execute(ss)
	char	*ss;
{
	return (Tcl_Eval(interp, ss, 0, NULL));
}




/*
 *	split_list:
 *
 *	Given a string, break it down into argc-argv format
 */

split_list(s, argc, argv)
	char	*s;
	int	*argc;
	char	***argv;
{
	Tcl_SplitList(interp, s, argc, argv);
}




/*
 *	merge_list:
 *
 *	Given a string vector, merge all elements into one string
 */

char *
merge_list(argc, argv)
	int	argc;
	char	**argv;
{
	return (Tcl_Merge(argc, argv));
}




/*
 *	setvar:
 *
 *	Set a TCL variable to a specified value
 */

setvar(var, val)
	char	*var;
	char	*val;
{
	Tcl_SetVar(interp, var, val, TCL_GLOBAL_ONLY);
}




/*
 *	add_errorinfo:
 *
 *	Add error information to the global TCL variable `errorInfo'.
 */

add_errorinfo(s)
	char	*s;
{
	Tcl_AddErrorInfo(interp, s);
}



/*
 *	get_errorinfo:
 *
 *	Return the contents of the global TCL variable `errorInfo'.
 */

char *
get_errorinfo()
{
	return (Tcl_GetVar(interp, "errorInfo", TCL_GLOBAL_ONLY));
}



/*
 *	set_result:
 *
 *	Set the return result and allocation status for the
 *	function being executed in the current interpreter.
 */

set_result(result, status)
	char		*result;
	Tcl_FreeProc	*status;
{
	Tcl_SetResult(interp, result, status);
}



/*
 *	get_result:
 *
 *	Return the contents of the results field for the current
 *	interpreter.
 */

char *
get_result()
{
	return (interp->result);
}


/*
 *	EXPORTED FUNCTIONS AVAILABLE TO TCL
 */


/*
 *	WCreate:
 *
 *	TCL interface to XView xv_create() function
 */

static
WCreate(clientData, interp, argc, argv)
	ClientData	clientData;
	Tcl_Interp	*interp;
	int		argc;
	char		**argv;
{
	int	ret;

	ret = xvset(XV_CREATE, argc, argv);

	/*
	 * non-zero return value from  a notice prompt could
	 * could be just the numerical return value assigned
	 * to the selected NOTICE_BUTTON, so we always return
	 * success.
	 */
	if (!strcmp(argv[1], "notice")) {
		sprintf(interp->result, "%d", ret);
		interp->freeProc = (Tcl_FreeProc *)0;
		return (TCL_OK);
	}

	if (ret)
		return (TCL_ERROR);

	return (TCL_OK);
}



/*
 *	load_n_display:
 *
 *	Load a database (the hosts) and put it into the scrolling list
 */

load_n_display(clientData, interp, argc, argv)
	ClientData	clientData;
	Tcl_Interp	*interp;
	int		argc;
	char 		**argv;
{
	int	ret;

	ret = load_db_n_display(argc, argv);
	if (ret)
		return (TCL_ERROR);

	return (TCL_OK);
}





/*
 *	WSet:
 *
 *	TCL interface to XView xv_set() function
 */

static
WSet(clientData, interp, argc, argv)
	ClientData	clientData;
	Tcl_Interp	*interp;
	int		argc;
	char		**argv;
{
	int	ret;

	ret = xvset(XV_SET, argc, argv);
	if (ret)
		return (TCL_ERROR);

	return (TCL_OK);
}



/*
 *	WDestroy:
 *
 *	TCL interface to XView xv_destroy() function
 */

static
WDestroy(clientData, interp, argc, argv)
	ClientData	clientData;
	Tcl_Interp	*interp;
	int		argc;
	char		**argv;
{
	int	ret;

	ret = xvdestroy(argc, argv);
	if (ret)
		return (TCL_ERROR);

	return (TCL_OK);
}



/*
 *	WGet:
 *
 *	TCL interface to XView xv_get() function
 */

static
WGet(clientData, interp, argc, argv)
	ClientData	clientData;
	Tcl_Interp	*interp;
	int		argc;
	char		**argv;
{
	int	ret;

	ret = xvget(argc, argv);
	if (ret)
		return (TCL_ERROR);

	return (TCL_OK);
}



/*
 *	WRowCol:
 *
 *	TCL interface to XView xv_row(), xvrows(), xv_col(), and
 *	xv_cols() functions.
 */

static
WRowCol(clientData, interp, argc, argv)
	ClientData	clientData;
	Tcl_Interp	*interp;
	int		argc;
	char		**argv;
{
	int	ret;

	switch ((int) clientData) {
	case 0:
		ret = xvrowcol(argc, argv, "row");
		break;
	case 1:
		ret = xvrowcol(argc, argv, "rows");
		break;
	case 2:
		ret = xvrowcol(argc, argv, "column");
		break;
	case 3:
		ret = xvrowcol(argc, argv, "columns");
		break;
	}

	if (ret)
		return (TCL_ERROR);
	return (TCL_OK);
}


/*
 *	where_am_i:
 */

static
where_am_i(clientData, interp, argc, argv)
	ClientData	clientData;
	Tcl_Interp	*interp;
	int		argc;
	char		**argv;
{
	Tcl_SetResult(interp, find_pwd(), TCL_STATIC);
	return (TCL_OK);
}



/*
 *	apm:
 *
 *	TCL interface to adm_perf_method.
 */

static
apm(clientData, interp, argc, argv)
	ClientData	clientData;
	Tcl_Interp	*interp;
	int		argc;
	char		**argv;
{
	int	ret;

	ret = admapm(argc, argv);

	if (ret)
		return (TCL_ERROR);
	return (TCL_OK);
}



static
filter(clientData, interp, argc, argv)
	ClientData	clientData;
	Tcl_Interp	*interp;
	int		argc;
	char		**argv;
{
	int	ret;

	ret = admfilter(argc, argv);

	if (ret)
		return (TCL_ERROR);
	return (TCL_OK);
}






/*
 *	WLoop:
 *
 *	TCL interface to stop the XView Notifier, and implies
 *	a subsequent call to xv_main_loop() (see main.c).
 */

static
WLoop(clientData, interp, argc, argv)
	ClientData	clientData;
	Tcl_Interp	*interp;
	int		argc;
	char		**argv;
{
	int	ret;

	ret = xvloop(argc, argv);

	if (ret)
		return (TCL_ERROR);
	return (TCL_OK);
}




#define	TTY_PROMPT	"> "

/*
 *	put_prompt:
 *
 *	Utility to print prompt character on stdout.
 */

void
put_prompt()
{
	fputs(TTY_PROMPT, stdout);
	fflush(stdout);
}



/*
 *	handle_tty_input:
 *
 *	Input handler for stdin.  At any time, input can be entered
 *	on stdin.  The command is executed, and any errors are printed
 *	on stdout.
 */

Notify_value
handle_tty_input(client, fd)
	Notify_client	client;
	int		fd;
{
	static char		*line = NULL;
	static char		*cmd;
	static int		result, gotPartial;
	static Tcl_CmdBuf	buffer=NULL;
	char			*errorinfo;
	int			bytes, i;


	/* If no new command, allocate a command buffer */
	if (buffer == NULL) {
		buffer = Tcl_CreateCmdBuf();
		gotPartial = 0;
	}

	/*
	 * Read input into a character array, making sure to
	 * NULL-terminate it.
	 */
	if ((ioctl(fd, FIONREAD, &bytes) < 0) ||
	    (bytes <= 0)) {
		/*
		 * no data, why are we here?
		 * "punt"
		 * ...and try not to hog the CPU
		 */
		sleep(0);
		sleep(0);
		sleep(0);
		return;
	}
	line = (char *)malloc(bytes+1);
	i = read(fd, line, bytes);
	line[i] = 0;

	/*
	 * If we didn't get anything, and we're not in the middle
	 * of another command, then just re-display the prompt.
	 */
	if (i == 0) {
		if (!gotPartial) {
			put_prompt();
			free(line);
			return;
		}
		line[0] = 0;
	}

	/*
	 * Assemble the command.  If a partial command, note it
	 * and return.
	 */
	cmd = Tcl_AssembleCmd(buffer, line);
	free(line);
	if (cmd == NULL) {
		gotPartial = 1;
		return;
	}

	/*
	 * A full command is assembled, now evaluate it, and if
	 * there's an error, print it out on stdout.
	 */
	result = Tcl_RecordAndEval(interp, cmd, 0);
	if (result == TCL_ERROR) {
		if (interp->result)
			printf("%s\n", interp->result);
	}

	/* Reset everything for new input */
	gotPartial = 0;
	Tcl_DeleteCmdBuf(buffer);
	buffer = NULL;

	put_prompt();
}
