/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)method.c	1.34	92/04/28 SMI"

/*
 *	File:		method.c
 *
 *	Description:	This file contains routines required to
 *			execute a method using the SNAG Framework.
 *
 *			It also contains support for a "test" mode,
 *			whereby TCL code can be excercised without
 *			modification, but without incurring the
 *			overhead of the SNAG Framework.  This "test"
 *			mode implies execution of a "method" on the
 *			local machine via `popen(3S)'.
 *
 *			For SunOS 4.x, this program will only support
 *			test mode, and is in fact enforced.
 */


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/param.h>
#include <sys/wait.h>
#include <errno.h>
#include "tcl.h"
#include "common.h"


#ifdef SVR4
#include "admin/adm_fw.h"

#else

#ifdef sun386
#define	WEXITSTATUS(stat)	((int)(((stat)>>8)&0377))
#endif
#define	ADM_SUCCESS		0
#define	ADM_ERR_ENDOFINPUTS	1
#define	ADM_ERR_ENDOFTABLE	2
#define	ADM_ERR_ENDOFROW	3
#define	ADM_ERR_BADHANDLE	4
#define ADM_ERR_NOVALUE		5
#define ADM_ERR_CLASS		98
#define ADM_ERR_SYSTEM		99
#define	ADM_FORMATTED		1
#define	ADM_STRING		0
#define	ADM_CLASS		0
#define	ADM_HOST		0
#define	ADM_REP_TIMEOUT		0
#define	ADM_ENDOPTS		0
#define	ADM_LOCALHOST		NULL
#define	ADM_MAX_NAMESIZE	127
#define	adm_args_newh		tadm_args_newh
#define	adm_args_puta		tadm_args_puta
#define	adm_args_geta		tadm_args_geta
#define	adm_args_nexta		tadm_args_nexta
#define	adm_args_nextr		tadm_args_nextr
#define	adm_args_reset		tadm_args_reset
#define	adm_perf_method		tadm_perf_method
#define	adm_args_freeh		free
#define adm_args_htype		tadm_args_htype
#define	strerror(err)		sys_errlist[err]

typedef struct Adm_arg Adm_arg;
struct Adm_arg {
	char	name[ADM_MAX_NAMESIZE + 1];
	char	*valuep;
};

typedef char			Adm_data;
typedef char			Adm_error;

extern	char			*sys_errlist[];
#endif


#define tadm_args_nexta		tadm_args_geta
#define tadm_args_reset		tadm_args_nextr
#define XVIEWARG	"XVIEWARG_"
#define	NULLVALUE	"????"
#define	BLOCK_SIZE	64000
#define	CANT_EXECUTE	"Unable to execute method %s.\n  Reason: `%s'\n"
#define	CANT_CHDIR	"Unable to change to directory %s.\n  Reason: `%s'\n"

#define CANT_FORK \
"The program is unable to fork a process to run the method `%s'\n\
for the class `%s' on the host `%s'.\nReason: `%s'."


#define	NEW_ARGS	(test_flag ? tadm_args_newh() : adm_args_newh())
#define	FREE_ARGS(h)	\
	if (test_flag) (void)free((Adm_data *)h); \
	else (void)adm_args_freeh((Adm_data *)h)

#define CLOSE_ARGS(h)	\
	if (test_flag) { \
		if (h) (void)pclose((FILE *)h); \
	} else (void)adm_args_freeh((Adm_data *)h)

#define ARG_HTYPE(h)	\
	(test_flag ? tadm_args_htype(h) \
		   : adm_args_htype(h))

#define	GET_ARG(h, key, type, argp) \
	(test_flag ? tadm_args_geta(&rowp, key, type, &argp) \
		   : adm_args_geta(h, key, type, &argp))

#define	NEXT_ARG(h, type, argp) \
	(test_flag ? tadm_args_nexta(&rowp, NULL, type, &argp) \
		   : adm_args_nexta(h, type, &argp))

#define	PUT_ARGS(handle, name, type, len, value) \
	if (test_flag)  tadm_args_puta(&handle, name, type, len, value); \
	else  adm_args_puta(handle, name, type, len, value)

#define NEXT_ROW(h) \
	(test_flag ? tadm_args_nextr(h, line, &rowp) \
		   : adm_args_nextr(h))

#define RESET_ARGS(h) \
	(test_flag ? tadm_args_reset(h, line, &rowp) \
		   : adm_args_reset(h))

#define BLOCK_FIT(n) \
	if (n > (size_left - 1)) { \
		total_size += BLOCK_SIZE; \
		results = (char *)realloc(results, \
			total_size); \
		size_left += BLOCK_SIZE; \
	}


extern int	sigchldcatcher();
extern char	*getenv();
extern char	*get_display_name();
extern char	*progname;
extern char	*optarg;
extern int	optind;

static char	path[MAXPATHLEN];
static char	errmsg[256];



#ifndef SVR4

static int
adm_find_class(class_name, version, path, pathlen)
	char	*class_name;
	char	*version;
	char	*path;
	int	pathlen;
{
	char	*admin_path;

	admin_path = getenv("ADMINPATH");
	if (admin_path == NULL)
		admin_path = ".";
	sprintf(path, "%s/%s", admin_path, class_name);
}

#endif



/*
 *	tadm_args_newh:
 *
 *	Test mode implementation of adm_args_newh()
 */

static Adm_data *
tadm_args_newh()
{
	char	*p = (char *)malloc(2);
	p[0] = NULL;
	return ((Adm_data *)p);
}



/*
 *	tadm_args_htype:
 *
 *	Test mode implementation of adm_args_htype
 */

static int
tadm_args_htype(fp)
	FILE	*fp;
{
	if (!fp) return (0);
	return (feof(fp) ? 0 : ADM_FORMATTED);
}



/*
 *	tadm_args_nextr:
 *
 *	Test mode implementation of adm_args_nextr and adm_args_reset.
 */

static int
tadm_args_nextr(fp, line, p)
	FILE	*fp;
	char	*line;
	char	**p;
{
	if (fp == NULL)
		return (ADM_ERR_BADHANDLE);

	if (fgets(line, 1024, fp) == NULL)
		return (ADM_ERR_ENDOFTABLE);

	if (*p = (char *)strchr(line, '\n'))
		**p = NULL;
	*p = line;
	return (ADM_SUCCESS);
}



/*
 *	tadm_args_puta:
 *
 *	Test mode implementation of adm_args_puta.
 */

static void
tadm_args_puta(in_handlep, name, type, length, valuep)
	Adm_data	**in_handlep;
	char		*name;
	int		type;
	int		length;
	char		*valuep;
{
	char *tmpptr;

	tmpptr = (char *) malloc(strlen((char *)*in_handlep)
			+ strlen(name) + strlen(valuep) + 5);
	if (strncmp(name, XVIEWARG, strlen(XVIEWARG)))
		sprintf(tmpptr, "%s %s=%s", (char *)*in_handlep,
				name, valuep);
	else
		sprintf(tmpptr, "%s %s", (char *)*in_handlep, valuep);
	free(*in_handlep);
	*in_handlep = (Adm_data *)tmpptr;
}



/*
 *	tadm_args_geta:
 *
 *	Test mode implementation of adm_args_geta, and adm_args_nexta.
 *
 *	`key' == NULL implies adm_args_nexta, in which case `*rowp'
 *	should point to the start of the next parameter name when
 *	this routine completes.
 */

static int
tadm_args_geta(rowp, key, type, argp)
	char	**rowp;
	char	*key;
	char	*type;
	Adm_arg	**argp;
{
	static Adm_arg	adm_arg;
	char	*name1, *name2, *value1, *value2;
	char	*p;
	int	err;

	/*
	 * The trick here is to set name1 and name2 to point to the
	 * first and last characters of the parameter name.  Ditto for
	 * value1 and value2.
	 */
	*argp = NULL;
	if (key != NULL) {
		p = strstr(*rowp, key);
		if (!p)
			return (ADM_ERR_NOVALUE);
	} else {
		p = *rowp;
		if (!p)
			return (ADM_ERR_ENDOFROW);
	}

	name1 = (char *)strchr(p, '=');
	value1 = name1 + 1;
	name2 = --name1;
	for (;  (name1 != p) && (*name1 != ' '); name1--);
	if (*name1 == ' ')
		name1++;
	value2 = (char *)strchr(value1, '=');
	if (value2) {
		for (; *value2 != ' '; value2--);
		if (key == NULL)
			p = value2;
		for (; (*value2 == ' ') && (value2 != value1); value2--);
	} else {
		if (key != NULL) {
			p = *rowp;
			value2 = &p[strlen(p) - 1];
		} else {
			value2 = &p[strlen(p) - 1];
			p = NULL;
		}
	}

	/* Format NULL-terminated strings for name & value */
	strncpy(adm_arg.name, name1, name2-name1 + 1);
	adm_arg.name[name2-name1 + 1] = NULL;
	adm_arg.valuep = NULL;
	if ((value1 == value2) && (value1[0] == ' ')) {
		err = ADM_ERR_NOVALUE;
		*argp = NULL;
	} else {
		adm_arg.valuep = (char *)malloc(value2 - value1 + 2);
		strncpy(adm_arg.valuep, value1, value2-value1 + 1);
		adm_arg.valuep[value2-value1 + 1] = NULL;
		err = ADM_SUCCESS;
		*argp = &adm_arg;
	}

	if (key == NULL)
		*rowp = p;
	return (err);
}





/*
 *	tadm_perf_method:
 *
 *	Test mode implementation of adm_perf_method, used to
 *	execute a "method" locally, bypassing the Framework.
 *
 *	We run the process and receive the results via a pipe
 *	to a file.  The file handle is returned in the output
 *	argument handle.
 *
 *	Returns ADM_ERR_SYSTEM if unable to execute the method.  Otherwise,
 *	returns 1 upon method failure, and ADM_SUCCESS upon
 *	method succeeding.
 */

static int
tadm_perf_method(method, in_handle, out_handle, err_handle,
	opt_class, class, opt_host, host, opt_end)

	char		*method;
	caddr_t		in_handle;
	caddr_t		*out_handle;
	caddr_t		*err_handle;
	int		opt_class;
	char		*class;
	int		opt_host;
	char		*host;
	int		opt_end;
{
	char	*command;
	char	*p;
	char	*admin_path;
	char	status[20];
	FILE	*fp;
	char	*args;
	int	err;
	struct stat statbuf;
	char	cwd[MAXPATHLEN];

	admin_path = getenv("ADMINPATH");
	if (admin_path == NULL)
		admin_path = ".";

	getcwd(cwd, MAXPATHLEN + 2);
	sprintf(path, "%s/%s", admin_path, class);
	if (chdir(path)) {
		sprintf(errmsg, CANT_CHDIR, path, strerror(errno));
		*err_handle = errmsg;
		sprintf(status, "%d", errno);
		setvar("errno", status);
		return (ADM_ERR_SYSTEM);
	}

	args = in_handle ? in_handle : "";
	sprintf(path, "%s/%s/%s", admin_path, class, method);
	command = (char *)malloc(strlen(path) + strlen(args) + 5);
	sprintf(command, "%s %s", path, args);

	if ((stat(path, &statbuf) != 0) ||
	    ((fp = popen(command, "r")) == NULL)) {
		sprintf(errmsg, CANT_EXECUTE, path, strerror(errno));
		*err_handle = errmsg;
		sprintf(status, "%d", errno);
		setvar("errno", status);
		free(command);
		chdir(cwd);
		return (ADM_ERR_SYSTEM);
	}

	/*
	 * When a method succeeds, the first line of its output to
	 * its stdout MUST be a blank, or some non-meaningful text.
	 * When a method fails, the first line MUST be "ERROR".
	 */
	err = ADM_SUCCESS;
	if (fgets(status, 20, fp) != NULL) {
		if (p = (char *)strchr(status, '\n'))
			*p = NULL;
		if (!strcmp(status, "ERROR")) {
			*err_handle = (caddr_t)fp;
			err = ADM_ERR_CLASS;
		} else
			*out_handle = (caddr_t)fp;
	} else
		*out_handle = (caddr_t)fp;

	free(command);
	chdir(cwd);
	return (err);
}




/*
 *	invoke method:
 *
 *	Generic interface for invoking a method.  Will execute
 *	the method under test mode or real mode depending on the
 *	variable "test_flag".
 */

int
invoke_method(class, method, host, in_handle, out_handle, err_handle,
		fork_flag, delay, test_flag)
	char		*class;
	char		*method;
	char		*host;
	Adm_data	*in_handle;
	Adm_data	**out_handle;
	Adm_error	**err_handle;
	short		fork_flag;
	int		delay;
	short		test_flag;
{
	int		errflg;
	int		i;
	int		pid;
	char		*tmpptr;
	char		*results;
	FILE		*fp;

	if (out_handle) *out_handle = NULL;
	if (err_handle) *err_handle = NULL;

	pid = 0;
	if (fork_flag)
		pid = fork();

	switch (pid) {

	case 0 :    /* child */

		/* TEST MODE */
		if (test_flag) {

			errflg = tadm_perf_method(method, in_handle,
				out_handle, err_handle,
				ADM_CLASS, class, ADM_HOST, host,
				ADM_ENDOPTS);

			/*
			 * If no process fork, simply return the
			 * error code.
			 */
			if (!fork_flag)
				return (errflg);

			/*
			 * If method could not be started, then we need
			 * to post the error message to the parent.  We
			 * do this by writing the message to a unique
			 * temporary file, which the parent will read
			 * and then delete.  Then we exit.
			 */
			if (errflg == ADM_ERR_SYSTEM) {
				sprintf(path, "/tmp/%s%d", progname, 
						getpid());
				fp = fopen(path, "w");

				if (!fp)
					exit(errno);

				fprintf(fp, "%s", *err_handle);
				fflush(fp);
				fclose(fp);
				exit (CHILD_ABORT);
			}

			/*
			 * Otherwise, exit.  We make no attempt to handle
			 * error msgs back from GUI's, as they should be
			 * able to do it on their own.
			 */
			exit(CHILD_OK);


		}


		/* REAL MODE */
		errflg = adm_perf_method(method, in_handle, out_handle,
			err_handle, ADM_CLASS, class, ADM_HOST, host,
			ADM_REP_TIMEOUT, (long) 0, (long) 0,
			ADM_ENDOPTS);


		/*
		 * If no process fork, simply return the
		 * error code.
		 */
		if (!fork_flag)
			return (errflg);

		/*
		 * If method could not be started, then we need
		 * to post the error message to the parent.  We
		 * do this by writing the message to a unique
		 * temporary file, which the parent will read
		 * and then delete.  Then we exit.
		 *
		 * Otherwise, exit.  We make no attempt to handle
		 * error msgs back from GUI's, as they should be
		 * able to do it on their own.
		 */

		results = (char *)strdup("");
#ifdef SVR4
		if ((*err_handle)->type != ADM_ERR_SYSTEM)
			exit (CHILD_OK);


		/* Get formatted errors */
		if ((*err_handle)->message != NULL) {
			tmpptr = (char *)malloc(strlen(results)
				+ strlen((*err_handle)->message) + 1);
			sprintf(tmpptr, "%s%s", results,
				(*err_handle)->message);
			free(results);
			results = tmpptr;
		}

		/* Get unformatted errors */
		if (((*err_handle)->unfmt_len > 0) &&
		    ((*err_handle)->unfmt_txt != NULL)) {
			tmpptr = (char *)malloc(strlen(results)
				+ strlen((*err_handle)->unfmt_txt) + 1);
			sprintf(tmpptr, "%s%s", results,
				(*err_handle)->unfmt_txt);
			free(results);
			results = tmpptr;
		}
#endif
		sprintf(path, "/tmp/%s%d", progname, getpid());
		fp = fopen(path, "w");
		if (!fp)
			exit(errno);

		fprintf(fp, "%s\n", results);
		fflush(fp);
		fclose(fp);
		exit (CHILD_ABORT);

		break;

	case -1 :
		sprintf(errmsg, CANT_FORK, method, class, host,
			(errno != 0) ? strerror(errno) : "unknown");
		*err_handle = (Adm_error *)errmsg;
		return ((errno != 0) ? errno : -1);
		break;

	default :  /* parent */
		/*
		 * Wait specified amount before continuing.  Usually
		 * used by casgating GUI's that need to look busy whilst
		 * the children are coming up.
		 */
		notify_set_wait3_func(10101, sigchldcatcher, pid);
		sleep(delay);
		return (ADM_SUCCESS);
		break;
	}
}





/*
 *	admapm:
 *
 *	TCL interface to adm_perf_method.
 *
 *	Synopsis:
 *		apm [-ft] [-a <argname>] <class> <method> <host> [inp_args]
 *
 *		-f : fork new process before performing method
 *		-d <#>: specifies number of seconds for parent to wait
 *			before continuing after spawning a child;  used
 *			only when the `-f' option is used.
 *		-t : use test mode, bypass the Framework
 *		-a <argnames>: return only named arguments.  MUST
 *			be a list, generated via [concat arg1 arg2 ...]
 *		inp_args: input arguments, MUST be a list, generated
 *			  via [concat arg1 arg2 ...]
 *
 *	Important to set the global TCL variable `errno' to an
 *	appropriate value indicative of the method status.  Non-zero
 *	implies an error, zero mean success.  Note that thie `errno'
 *	is NOT the same as the global C variable `errno'.
 *
 *	Also important to return any results, whether actual data
 *	or error messages, via the set_result() function.
 */

int
admapm(argc, argv)
	int		argc;
	char		**argv;
{
	Adm_arg		*argp;
	Adm_data	*in_handle = NULL;
	Adm_data	*out_handle = NULL;
	Adm_error	*err_handle = NULL;
	char		*inp_args = NULL;
	char		*class, *method;
	char		*arg_names = NULL;
	char		*tmpptr;
	char		*host;
	char		*name;
	char		*value;
	char		*valuep;
	char		**l_argv;
	char		*rowp;
	char		*results;
	int		l_argc;
	int		c;
	int		err, size_left, tmp, total_size;
	int		delay = 0;
	short		fork_flag = 0;
	short		test_flag = 0;
	FILE		*fp;
	char		line[1024];

#define	APM_USAGE \
"Usage: apm [-f [-d <seconds>]] [-a argname] class method host [inp_args]\n\
 	argname : return only values for named argument\n\
	class   : class name of method being invoked\n\
	method  : name of method to invoke\n\
	host	: host on which to invoke the method\n\
	inp_args: input arguments, MUST be a list, generated\n\
		via [concat arg1 arg2 ...]\n"


	results = NULL;

	optind = 1;

	/* Skip over empty arguments */
	while ((argv[optind] != NULL) && (argv[optind][0] == NULL))
		optind++;

	/* Process optional arguments */
	while ((c = getopt (argc, argv, " a:d:ft")) != -1) {
		switch (c) {

		case 'f' :
			fork_flag++;
			break;

		case 't' :  /* used for testing only, no support for external use */
			test_flag++;
			break;

		case 'a' :	/* return values for these arguments only */
			arg_names = optarg;
			break;

		case 'd' :	/* delay time */
			delay = atoi(optarg);
			break;

		default :
			break;
		}
	}

#ifndef SVR4
	test_flag++;
#endif

	/* Skip over empty arguments */
	while ((argv[optind] != NULL) && (argv[optind][0] == NULL))
		optind++;

	/* Check for required arguments */
	if ((optind+2) >= argc) {
		set_result(APM_USAGE, TCL_VOLATILE);
		return (1);
	}

	/* Get required arguments */
	class = argv[optind++];
	method = argv[optind++];
	host = argv[optind++];

	if (host[0] == NULL)
		host = ADM_LOCALHOST;

	/*
	 * Process optional input arguments
	 */
	if ((inp_args = argv[optind]) != NULL) {

		in_handle = NEW_ARGS;

		/* Format input arguments into argc-argv style. */
		split_list (inp_args, &l_argc, &l_argv);

		/*
		 * For each argument, find it's `name' and `value'.
		 * NOTE: l_argv is NOT NULL-terminated!!  Loop on argc.
		 */
		for (c = 0; c < l_argc; c++) {
			name = l_argv[c];
			value = strchr(l_argv[c], '=');
			if (!value) {
				value = name;
				name = "";
			} else {
				*value = NULL;
				value++;
			}

			PUT_ARGS(in_handle, name, ADM_STRING,
				strlen(value), value);
		}

		free(l_argv);
	}

	/*
	 * Run the method.
	 */
	err = invoke_method(class, method, host, in_handle, &out_handle,
			&err_handle, fork_flag, delay, test_flag);

	/* Free the input handle */
	FREE_ARGS(in_handle);


	/*
	 * Ownership for the memory allocated for the results will
	 * be transferred to the TCL system, which will free it at
	 * the appropriate time.  Thus, we initially allocate
	 * 1 byte for the results, in case there are none.
	 */
	results = (char *)strdup("");

	if (err != ADM_SUCCESS) {

		/*
		 * If unable to fork, err_handle points to a static
		 * message which should be returned.
		 */
		if (fork_flag) {
			results = (char *)strdup((char *)err_handle);
			sprintf(line, "%d", err);
			set_result(results, TCL_DYNAMIC);
			return (0);
		}


		/*	HANDLE ERRORS FROM TEST MODE  */
		if (test_flag) {
			if (err == ADM_ERR_SYSTEM) {
				free(results);
				results = (char *)strdup((char *)err_handle);
				set_result(results, TCL_DYNAMIC);
				return (0);
			}

			fp = (FILE *)err_handle;
			while (fgets(line, 1024, fp) != NULL) {
				tmpptr = (char *)malloc(strlen(results)
					+ strlen(line) + 1);

				sprintf(tmpptr, "%s%s", results, line);
				free(results);
				results = tmpptr;
			}

			err = pclose(fp);
			sprintf(line, "%d", WEXITSTATUS(err));
			setvar("errno", line);
			set_result(results, TCL_DYNAMIC);
			return (0);
		}


		/*	HANDLE ERRORS FROM REAL MODE  */
#ifdef SVR4
		results = (char *)strdup("");

		/* Get formatted errors */
		if (err_handle->message != NULL) {
			tmpptr = (char *)malloc(strlen(results)
				+ strlen(err_handle->message) + 1);
			sprintf(tmpptr, "%s%s", results, err_handle->message);
			free(results);
			results = tmpptr;
		}

		/* Get unformatted errors */
		if ((err_handle->unfmt_len > 0) &&
		    (err_handle->unfmt_txt != NULL)) {
			tmpptr = (char *)malloc(strlen(results)
				+ strlen(err_handle->unfmt_txt) + 1);
			sprintf(tmpptr, "%s%s", results, err_handle->unfmt_txt);
			free(results);
			results = tmpptr;
		}

		sprintf(line, "%d", err_handle->code);
		setvar("errno", line);
		set_result(results, TCL_DYNAMIC);
		adm_err_freeh(err_handle);
		return (0);
#endif
	}


	/*
	 * Wow!  SUCCESS! Now go fetch the results.
	 *
	 * We only support formatted results for now, of course if there
	 * are BOTH formatted and unformatted that's okay
	 */

	size_left = total_size = 0;
	err = RESET_ARGS(out_handle);
	err = ARG_HTYPE(out_handle);

	if (!(err & ADM_FORMATTED)) {
		setvar("errno", "0");
		set_result(results, TCL_DYNAMIC);
		CLOSE_ARGS(out_handle);
		return (0);
	}

	/* Handle formatted data with argument filtering */
	if ((err & ADM_FORMATTED) && (arg_names != NULL)) {
		split_list(arg_names, &l_argc, &l_argv);

		while (1) {

			/* New row should open with left brace */
			BLOCK_FIT(1);
			strcat(results, "{");
			size_left -= 1;

			/*
			 * Loop on each specified parameters requested.
		 	 * NOTE: l_argv is NOT NULL-terminated!!  Loop on argc.
			 */
			for (c = 0; c < l_argc; c++) {

				/* Search for named argument */
				err = GET_ARG(out_handle, l_argv[c],
					ADM_STRING, argp);

				/*
				 * If named argument not found, we skip this
				 * row if only one argument per row was
				 * requested, in which case, we need to strip
				 * off the open left brace for this row.
				 * If more than 1 row argument is requested,
				 * then simply provide an appropriate
				 * substitute.
			 	 */
				if (err != ADM_SUCCESS) {
					if (l_argc == 1) {
						tmp = strlen(results);
						results[tmp-1] = NULL;
						size_left += 1;
						break;
					}
					valuep = NULLVALUE;
				} else {
					valuep = argp->valuep;
					err = ADM_SUCCESS;
				}

				/*
			 	 * Named argument found.  Ensure that
			 	 * results list is big enough and
			 	 * append the value.
			 	 */
				tmp = strlen(valuep) + 1;
				BLOCK_FIT(tmp);
				strcat(results, valuep);
				size_left -= tmp;

				/* Each value is seperated by a space.  */
				if (c < (l_argc-1)) {
					BLOCK_FIT(1);
					strcat(results, " ");
					size_left -= 1;
				}

				if (test_flag && argp->valuep) {
					free(argp->valuep);
					argp->valuep = NULL;
				}
			}

			/*
			 * If end of row, close with right brace.
			 * We implicitly append a NEWLINE in case the
			 * TCL script wants to /bin/sort the list.
			 */
			if (err == ADM_SUCCESS) {
				BLOCK_FIT(2);
				strcat(results, "}\n");
				size_left -= 2;
			}

			err = NEXT_ROW(out_handle);
			if (err == ADM_ERR_ENDOFTABLE)
				break;
		}

		free(l_argv);
	}


	/* Handle formatted data with NO argument filtering */
	if ((err & ADM_FORMATTED) && (arg_names == NULL)) {

		while (1) {

			err = NEXT_ARG(out_handle, ADM_STRING,
				argp);

			if (err == ADM_ERR_ENDOFROW) {

				/* Advance row and continue */
				err = NEXT_ROW(out_handle);
				if (err == ADM_ERR_ENDOFTABLE)
					break;
				continue;
			}

			/*
		 	 * Important to surround each `name=value'
		 	 * pair with braces, in case the value contains
		 	 * embedded space characters.  The braces allow
		 	 * TCL to see everything between them as one
		 	 * string.
		 	 */
			tmpptr = (char *) malloc(strlen(results)
				+ strlen(argp->valuep)
				+ strlen(argp->name)
				+ 10);

			sprintf(tmpptr, "%s {%s=%s}", results,
				argp->name, argp->valuep);
			free(results);
			results = tmpptr;

			if (test_flag && argp->valuep) {
				free(argp->valuep);
				argp->valuep = NULL;
			}
		}
	}

	setvar("errno", "0");
	set_result(results, TCL_DYNAMIC);
	CLOSE_ARGS(out_handle);
	return (0);
}



/*
 *	admfilter
 *
 *	For a given table of formatted text, generate a list
 *	of values matching the specified key.
 *
 *	The table of formatted text is in argv[1].
 *	The lookup key is in argv[2].
 *
 *	Note:  We want this to be as fast as possible!  So
 *		no string copies, PLEASE!
 */

int
admfilter(argc, argv)
	int	argc;
	char	**argv;
{
	int	l_argc;
	char	**l_argv;
	char	*key, *value;
	char	**match;
	int	i, k;
	char	*results = NULL;

	if (argc < 3) {
		set_result("", TCL_VOLATILE);
		return (1);
	}

	/*
	 * Each parameter is in {"attribute=value"} format.  Put table
	 * in `argv' format.
	 */
	split_list(argv[1], &l_argc, &l_argv);

	/* We'll have at most as many matches as there are parameters. */
	match = (char **)malloc (l_argc * sizeof (char *));
	k = 0;

	/*
	 * Loop thru each parameter.  For each parameter name that
	 * matches the key, save a pointer to the parameter value in
	 * the match list.  The value is everything in the parameter
	 * after the '=' sign.
	 */
	for (i = 0; i < l_argc; i++) {
		value = strchr(l_argv[i], '=');

		/* No value, go to next one. */
		if (!value)
			continue;
		*value = NULL;

		/* If parameter name does not match, go to next one. */
		if (strcmp(l_argv[i], argv[2]) != 0)
			continue;

		/* A match!  Save value reference. */
		match[k++] = ++value;
	}

	if (k > 0)
		results = Tcl_Merge(k, match);

	set_result(results, TCL_DYNAMIC);

	/* Clean up memory */
	free(l_argv);
	free(match);

	return (0);
}




/*
 *	find_pwd:
 *
 *	Find what class we are, and return the full class pathname.
 */

char *
find_pwd()
{
	char	*class_name;

	strcpy(path, ".");
	class_name = getenv("ADM_CLASS");
	if (class_name != NULL)
		adm_find_class(class_name, NULL, path, MAXPATHLEN);
	return (path);
}
