/*      Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
        Sun considers its source code as an unpublished, proprietary
        trade secret, and it is available only under strict license
        provisions.  This copyright notice is placed here only to protect
        Sun in the event the source is deemed a published work.  Dissassembly,
        decompilation, or other means of reducing the object code to human
        readable form is prohibited by the license agreement under which
        this code is provided to the user or company in possession of this
        copy.

        RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the 
        Government is subject to restrictions as set forth in subparagraph 
        (c)(1)(ii) of the Rights in Technical Data and Computer Software 
        clause at DFARS 52.227-7013 and in similar clauses in the FAR and 
        NASA FAR Supplement.
 */

#ident	 "@(#)fw_interface.c 1.13 92/06/15 SMI"

/*
 * This module provides wrappers for several common calls to the admin
 * framework. Isolating them here allows us to decouple from the framework
 * for debugging purposes fairly easily.
 *
 * I18N Note - These routines are used to make a library. Since their is one
 *             domain "install_msgs" for all the methods which use this library 
 *             gettext() is used instead of dgettext. This avoids a warning by 
 *             xgettext when message files are created.
 *	       Note that gettext calls are #defined with the string values.
 */


#include	<stdio.h>
#include	<limits.h>		/* For PATH_MAX */
#include	<stdlib.h>
#include 	<locale.h>
#include	<admin/adm_fw.h>
#include	"cl_install_errs.h"

#include	"fw_interface.h"

/*
 * fw_init is called with pointers to the argv, argv pair. When linked with
 * the framework, these are not used. When linked for debugging, these are
 * used to fetch the framework parameters off the command line. Every program
 * using this library should begin with a call to this routine.
 */

#ifdef		FW_DEBUG
static int		DEBUG_argc;
static char		**DEBUG_argv;
static int		fw_argc = 1;	/* Start returning argv[1] */
#endif

static int	value_avail = FALSE;
static char	*nextvalue = NULL;


void
fw_init(				/*ARGSUSED*/
	int		argc,		/* Standard main argc value */
	char		**argv)		/* Standard main argv value */
{
	char		*p;
	FILE		*log_fp;
	char		buf[256];
	int		i;

	p = getenv("METHOD_LOG");
	if (p != NULL) {
		log_fp = fopen(p, "a+");
		if (log_fp != NULL) {
			for (i = 0; i < argc; i++) {
				fprintf(log_fp, "%s%s\n", i == 0 ? "" : "\t",
					argv[i]);
			}
			fclose(log_fp);
		}
	}
#ifdef		FW_DEBUG
	DEBUG_argc = argc;
	DEBUG_argv = argv;
#endif
}

/*LINTLIBRARY*/


/*
 * fw_req_arg fetches a required argument from the framework. If compiled in
 * debug mode, must have global pointers to the argc, argv pair stored in
 * DEBUG_argc, DEBUG_argv. If in debug mode, just returns a pointer to the
 * next command line argument. If not in debug mode, we fetch the parameter
 * from the framework. If the parameter is not available, we take the easy
 * way out and never return.
 */

char *
fw_req_arg(
	char	*method_name,		/* Method formal name */
	char	*parameter_name)	/* Name of parameter to fetch */
{
#ifndef		FW_DEBUG
	Adm_arg		*argp;
	int		status;

	value_avail = FALSE;

	status = adm_args_geti(parameter_name, ADM_STRING, &argp);
	if (status == ADM_SUCCESS) {
		return (argp->valuep);
	}
	
#else
	extern char		**DEBUG_argv;
	extern int		DEBUG_argc;

	value_avail = FALSE;

	if (fw_argc < DEBUG_argc) {
		return (DEBUG_argv[fw_argc++]);
	}
#endif
	fw_reqpar_fail(method_name, parameter_name);	/* Never returns */
	return (NULL);		/* Never reached - Keep compiler happy */
}


/*
 * fw_next_argname fetches the name of the next argument from the framework.
 * If compiled in debug mode, must have global pointers to the argc, argv
 * pair stored in DEBUG_argc, DEBUG_argv. If in debug mode, just
 * returns a pointer to the next command line argument. If not in debug
 * mode, we fetch the parameter from the framework. If the parameter is
 * not available, we return a NULL. A call to this routine can be followed
 * by a call to fw_next_argvalue to get the value associated with the previous
 * argument.
 */

char *
fw_next_argname(			/*ARGSUSED*/
	char	*method_name)		/* Method formal name */
{
#ifndef		FW_DEBUG
	Adm_arg		*argp;
	int		status;

	status = adm_args_nexti(ADM_STRING, &argp);
	if (status == ADM_SUCCESS) {
		nextvalue = argp->valuep;
		value_avail = TRUE;
		return (argp->name);
	} else {
		return (NULL);
	}
	
#else
	extern char		**DEBUG_argv;
	extern int		DEBUG_argc;
	char			*p;

	if (fw_argc < DEBUG_argc - 1) {
		p = DEBUG_argv[fw_argc++];
		nextvalue = DEBUG_argv[fw_argc++];
		value_avail = TRUE;
		return (p);
	} else {
		return (NULL);
	}
#endif
}

char *
fw_next_argvalue(			/*ARGSUSED*/
	char	*method_name)		/* Method formal name */
{
	if (value_avail) {
		value_avail = FALSE;
		return (nextvalue);
	} else {
		return (NULL);
	}
}


/*
 * Routine to return string-type (ADM_STRING) parameters to the framework.
 */
void
fw_stringarg_set(
	char		*parameter_name,	/* Name of parameter */
	char		*parameter_text)	/* Value to return */
{
#ifdef		FW_DEBUG
	printf("Returning %s <= \"%s\"\n", parameter_name, parameter_text);
#else
	adm_args_set(parameter_name, ADM_STRING, strlen(parameter_text),
		parameter_text);
#endif
}


/*
 * Routine to mark the end of a row of framework output parameters.
 */
void
fw_endrow(void)
{
#ifdef		FW_DEBUG
	static int	row_count = 1;

	printf("\tEnd argument row %d\n", row_count);
	row_count++;
#else
	adm_args_markr();
#endif
}


/*
 * Called to handle a missing input parameter. Must be called while a "clean"
 * exit is still possible
 */
void
fw_reqpar_fail(
	char	*method_name,		/* Method formal name */
	char	*parameter_name)	/* Name of parameter to fetch */
{
#ifdef		FW_DEBUG
	fprintf(stderr, "%s: Missing parameter: %s\n",
		method_name, parameter_name);
	exit(1);
#else
	adm_err_setf(ADM_NOCATS, INST_ERR_REQ_PARM, INST_ERR_REQ_PARM_TXT,
		method_name, parameter_name);
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
	exit(ADM_FAILURE);
#endif
}


/*
 * Called to handle a bad value for an input parameter. Must be called while
 * a "clean" exit is still possible
 */
void
fw_badval_fail(
	char	*method_name,		/* Method formal name */
	char	*parameter_name,	/* Name of parameter */
	char	*bad_value)		/* Value that caused error */
{
#ifdef		FW_DEBUG
	fprintf(stderr, "%s: Bad value: %s; for parameter: %s\n",
		method_name, bad_value, parameter_name);
	exit(1);
#else
	adm_err_setf(ADM_NOCATS, INST_ERR_BAD_VAL, INST_ERR_BAD_VAL_TXT,
		method_name, bad_value, parameter_name);
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
	exit(ADM_FAILURE);
#endif
}


/*
 * Called to handle a directory that was expected to exist but does not.
 */
void
fw_baddir_fail(				/*ARGSUSED*/
	char	*method_name,		/* Method formal name */
	char	*parameter_name,	/* Name of parameter */
	char	*bad_directory,		/* Directory that was not found */
	int	dirty)			/* TRUE if this is dirty failure */
{
#ifdef		FW_DEBUG
	fprintf(stderr, "%s: Bad directory: %s; for parameter: %s\n",
		method_name, bad_directory, parameter_name);
	exit(1);
#else
	adm_err_setf(ADM_NOCATS, INST_ERR_NO_DIRECTORY,
		INST_ERR_NO_DIRECTORY_TXT, method_name, bad_directory);
	adm_err_cleanup(ADM_NOCATS, dirty ? ADM_FAILDIRTY : ADM_FAILCLEAN);
	exit(ADM_FAILURE);
#endif
}


/*
 * Called to handle a directory that was expected to be absolutely specified,
 * but was not. Third parameter indicates whether this was a clean or dirty
 * failure.
 */
void
fw_absdir_fail(
	char	*method_name,		/* Method formal name */
	char	*bad_directory,		/* Directory that was not absolute */
	int	dirty)			/* True if dirty failure */
{
#ifdef		FW_DEBUG
	fprintf(stderr, "%s: Directory must be absolute: %s\n",
		method_name, bad_directory);
	exit(1);
#else
	adm_err_setf(ADM_NOCATS, INST_ERR_ABS_DIRECTORY,
		INST_ERR_ABS_DIRECTORY_TXT, method_name, bad_directory);
	adm_err_cleanup(ADM_NOCATS, dirty ? ADM_FAILDIRTY : ADM_FAILCLEAN);
	exit(ADM_FAILURE);
#endif
}


/*
 * Called to handle a directory that was expected to be writable, but was not.
 * Must be called while a "clean" exit is still possible
 */
void
fw_cantwrite_fail(			/*ARGSUSED*/
	char	*method_name,		/* Method formal name */
	char	*parameter_name,	/* Name of parameter */
	char	*bad_directory)		/* Directory that was not writable */
{
#ifdef		FW_DEBUG
	fprintf(stderr, "%s: Can't write in directory: %s; for parameter: %s\n",
		method_name, bad_directory, parameter_name);
	exit(1);
#else
	adm_err_setf(ADM_NOCATS, INST_ERR_RO_DIRECTORY,
		INST_ERR_RO_DIRECTORY_TXT, method_name, bad_directory);
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
	exit(ADM_FAILURE);
#endif
}


/*
 * Called to handle a file that was expected to exist but does not. Must
 * be called while a "clean" exit is still possible
 */
void
fw_badfile_fail(			/*ARGSUSED*/
	char	*method_name,		/* Method formal name */
	char	*parameter_name,	/* Name of parameter */
	char	*bad_file)		/* File that was not found */
{
#ifdef		FW_DEBUG
	fprintf(stderr, "%s: Bad file: %s; for parameter: %s\n",
		method_name, bad_file, parameter_name);
	exit(1);
#else
	adm_err_setf(ADM_NOCATS, INST_ERR_NO_FILE, INST_ERR_NO_FILE_TXT,
		method_name, bad_file);
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
	exit(ADM_FAILURE);
#endif
}


/*
 * When reading either a softinfo or archinfo file, call this routine to
 * complain of a missing required entry
 */
void
fw_noentry_fail(
	char	*method_name,		/* Method formal name */
	char	*entry_name,		/* Name of missing entry */
	char	*database_name,		/* Type of file (softinfo, archinfo) */
	char	*bad_file)		/* File that had missing entry */
{
#ifdef		FW_DEBUG
	fprintf(stderr, "%s: Missing %s entry in %s file: %s\n",
		method_name, entry_name, database_name, bad_file);
	exit(1);
#else
	adm_err_setf(ADM_NOCATS, INST_ERR_ENTRY_MISSING,
		INST_ERR_ENTRY_MISSING_TXT, method_name, entry_name,
		database_name, bad_file);
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
	exit(ADM_FAILURE);
#endif
}


/*
 * When reading either a softinfo or archinfo file, call this routine to
 * complain of an invalid required entry
 */
void
fw_badentry_fail(
	char	*method_name,		/* Method formal name */
	char	*entry_name,		/* Name of invalid entry */
	char	*database_name,		/* Type of file (softinfo, archinfo) */
	char	*bad_file)		/* File that had invalid entry */
{
#ifdef		FW_DEBUG
	fprintf(stderr, "%s: Invalid %s entry in %s file: %s\n",
		method_name, entry_name, database_name, bad_file);
	exit(1);
#else
	adm_err_setf(ADM_NOCATS, INST_ERR_ENTRY_INV,
		INST_ERR_ENTRY_INV_TXT, method_name, entry_name,
		database_name, bad_file);
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
	exit(ADM_FAILURE);
#endif
}


/*
 * If the method cannot allocate any memory, call this routine to complain
 * and exit
 */
void
fw_nomem_fail(
	char	*method_name)		/* Method formal name */
{
#ifdef		FW_DEBUG
	fprintf(stderr, "%s: unable to allocate memory\n", method_name);
	exit(1);
#else
	adm_err_setf(ADM_NOCATS, INST_ERR_NO_MEMORY,
		INST_ERR_NO_MEMORY_TXT, method_name);
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
	exit(ADM_FAILURE);
#endif
}


/*
 * If the method begins an installation, and then runs into a failure, call
 * this routine. Note that this is a "dirty" failure.
 */
void
fw_partinstall_fail(
	char	*method_name,		/* Method formal name */
	char	*root_path)		/* Destimation of install */
{
#ifdef		FW_DEBUG
	fprintf(stderr, "%s: error after partial install in %s\n",
		method_name, root_path);
	exit(1);
#else
	adm_err_setf(ADM_NOCATS, INST_ERR_PARTIAL, INST_ERR_PARTIAL_TXT,
		method_name, root_path);
	adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
	exit(ADM_FAILURE);
#endif
}


/*
 * If the method needs to run a UNIX command, and the command indicates a
 * failure while running, call this routine. This is used for the case when
 * the program started correctly, but something went wrong during execution.
 */
void
fw_cmdrun_fail(
	char	*method_name,		/* Method formal name */
	char	*command,		/* UNIX command that indicated errors */
	int	dirty)			/* TRUE if failure is "dirty" */
{
#ifdef		FW_DEBUG
	fprintf(stderr, "%s: errors detected while running program %s\n",
		method_name, command);
	exit(1);
#else
	adm_err_setf(ADM_NOCATS, INST_ERR_CMDRUN, INST_ERR_CMDRUN_TXT,
		method_name, command);
	adm_err_cleanup(ADM_NOCATS, dirty ? ADM_FAILDIRTY : ADM_FAILCLEAN);
	exit(ADM_FAILURE);
#endif
}


/*
 * If the method needs to run a UNIX command, and the command execution fails,
 * call this routine. This is used for the case when the program never got
 * started.
 */
void
fw_cmdexec_fail(
	char	*method_name,		/* Method formal name */
	char	*command,		/* UNIX command that failed */
	int	dirty)			/* TRUE if failure is "dirty" */
{
#ifdef		FW_DEBUG
	fprintf(stderr, "%s: error trying to run program %s\n",
		method_name, command);
	exit(1);
#else
	adm_err_setf(ADM_NOCATS, INST_ERR_CMDEXEC, INST_ERR_CMDEXEC_TXT,
		method_name, command);
	adm_err_cleanup(ADM_NOCATS, dirty ? ADM_FAILDIRTY : ADM_FAILCLEAN);
	exit(ADM_FAILURE);
#endif
}


/*
 * If a command requires a partition be specified for a given command to
 * make sense, call this routine
 */
void
fw_badpart_fail(
	char	*method_name,		/* Method formal name */
	char	*op,			/* Operation being attempted */
	int	part)			/* Bad partition number */
{
#ifdef		FW_DEBUG
	if (part >= 0) {
		fprintf(stderr,
			"%s: Invalid partition number %d for operation %s\n",
			method_name, part, op);
	} else {
		fprintf(stderr,
			"%s: No partition was specified for operation %s\n",
			method_name, op);
	}
	exit(1);
#else
	if (part >= 0) {
		adm_err_setf(ADM_NOCATS, INST_ERR_NOPART, INST_ERR_NOPART_TXT,
			method_name, op);
	} else {
		adm_err_setf(ADM_NOCATS, INST_ERR_BADPART, INST_ERR_BADPART_TXT,
			method_name, part, op);
	}
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
	exit(ADM_FAILURE);
#endif
}



/*
 * If a requested architecture/implementation/OS/version combination is
 * not supported, return this error
 */
void
fw_reqarch_fail(
	char	*method_name,		/* Method formal name */
	char	*inst_set_arch,		/* Instruction set: sparc, for now */
	char	*imp_arch,		/* Implementation arch, sun4c etc. */
	char	*os_prod,		/* OS Product name (sunos) */
	char	*os_version)		/* OS Version (5.0, 5.1 etc.) */
{
#ifdef		FW_DEBUG
	fprintf(stderr, "%s: Architecture/OS (%s/%s/%s/%s) not supported\n",
		method_name, inst_set_arch, imp_arch, os_prod, os_version);
	exit(1);
#else
	adm_err_setf(ADM_NOCATS, INST_ERR_REQARCH, INST_ERR_REQARCH_TXT,
		method_name, inst_set_arch, imp_arch, os_prod, os_version);
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
	exit(ADM_FAILURE);
#endif
}


/*
 * If no support for any architectures if found, return this error
 */
void
fw_noarch_fail(char	*method_name)
{
#ifdef		FW_DEBUG
	fprintf(stderr, "%s: No supported architectures found\n", method_name);
	exit(1);
#else
	adm_err_setf(ADM_NOCATS, INST_ERR_NOARCH, INST_ERR_NOARCH_TXT,
		method_name);
	adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
	exit(ADM_FAILURE);
#endif
}

/*
 * Report a failure in pkgadd.
 */
void
fw_pkgadd_fail(
	char	*method_name,		/* Method formal name */
	char	*pkg_directory,		/* Directory containing package */
	int	status)			/* Status returned from pkgadd */
{
#ifdef		FW_DEBUG
	fprintf(stderr, "%s: pkgadd of package in %s failed, status = %d\n",
		method_name, pkg_directory, status);
	exit(1);
#else
	adm_err_setf(ADM_NOCATS, INST_ERR_PKGADDFAIL,
		INST_ERR_PKGADDFAIL_TXT, method_name, pkg_directory,
		status);
	adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
	exit(ADM_FAILURE);
#endif
}

/*
 * Report a failure in pkgadd.
 */
void
fw_cp_fail(
	char	*method_name,		/* Method formal name */
	char	*targ_directory,	/* Directory to which file is copied */
	char	*copyfile,		/* File to be copied */
	int	status)			/* Status returned from pkgadd */
{
#ifdef		FW_DEBUG
	fprintf(stderr, "%s: cp of file %s%s failed, status = %d\n",
		method_name, targ_directory, copyfile, status);
	exit(1);
#else
	adm_err_setf(ADM_NOCATS, INST_ERR_CPFAIL,
		INST_ERR_CPFAIL_TXT, method_name, targ_directory, copyfile,
		status);
	adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
	exit(ADM_FAILURE);
#endif
}

/*
 * Report a failure in executing a system call.
 */
void
fw_syscall_fail(
	char	*method_name,		/* Method formal name */
	char	*errormsg,		/* text of error message */
	int	dirty)			/* dirty or clean */
{
#ifdef		FW_DEBUG
	fprintf(stderr, "%s: %s\n",
		method_name, errormsg);
	exit(1);
#else
	adm_err_setf(ADM_NOCATS, INST_ERR_SYSCALLFAIL,
		INST_ERR_SYSCALLFAIL_TXT, method_name, errormsg);
	adm_err_cleanup(ADM_NOCATS, dirty ? ADM_FAILDIRTY : ADM_FAILCLEAN);
	exit(ADM_FAILURE);
#endif
}


/*
 * Report method being killed.
 */
void
fw_killed(
	char	*method_name,		/* Method formal name */
	int	dirty)			/* dirty or clean */
{
#ifdef		FW_DEBUG
	fprintf(stderr, "%s: Killed\n",
		method_name);
	exit(1);
#else
	adm_err_setf(ADM_NOCATS, INST_ERR_KILLED,
		INST_ERR_KILLED_TXT, method_name);
	adm_err_cleanup(ADM_NOCATS, dirty ? ADM_FAILDIRTY : ADM_FAILCLEAN);
	exit(ADM_FAILURE);
#endif
}


