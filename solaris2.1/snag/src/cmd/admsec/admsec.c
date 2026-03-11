/*
 *  Copyright (c) 1991 Sun Microsystems, Inc.
 */

#pragma ident	"@(#)admsec.c	1.14	92/01/30 SMI"

/*
 *  FILE:  admsec
 *
 *	Command line interface to set, update, and list the Administration
 *	security information for a class or method.
 */

#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <stdarg.h>
#include <unistd.h>
#include <locale.h>
#include <sys/types.h>
#include <sys/param.h>
#include "adm_auth.h"
#include "adm_err_msgs.h"
#include "adm_cache.h"
#include "admsec_impl.h"
#include "admsec_msgs.h"

/*
 * ------------------------------------------------------------------------
 *	ADMSEC COMMAND LINE SYNTAX
 *
 *
 *	admsec <command> <target> <source>
 *
 *	COMMAND	SOURCE			SOURCE
 *	-------	-----------------------	----------------------------------
 *
 *	dump	-class <class_name>	-file <file>	(FUTURE)
 *
 *	load	-class <class_name>	-file <file>	(FUTURE)
 *
 *	delete	<class_method>
 *
 *	set	<class_method>		{-use <class_method> [-file <file]}
 *					{-file <file>			  }
 *
 *	setacl	<class_method>		[{-off}] <acl_entry> [ ...]
 *	sac				 {-on }
 *
 *	setauth	<class_method>		<type> [<flavor> [ ...]]
 *	sau
 *
 *	setid	<class_method>		{<user> <group> }
 *	sid				{-sid	{client}}
 *						{agent }}
 *
 *	editacl	<class_method>		{-a <acl_entry> [ ...]	}
 *	edac				{-m <acl_entry> [ ...]	}
 *					{-r <acl_entry> [ ...]	}
 *					{-x			}
 *					{-on			}
 *					{-off			}
 *
 *	list	 <class_method>
 *
 *	listacl	 <class_method>
 *
 *	listauth <class_method>
 *
 *	listid	 <class_method>
 *
 *	where...
 *
 *	<class_method>:
 *
 *	-class <class> [-version <vers>] [{-method <method>}]
 *					 [{-default	   }]
 *					 [{-class	   }]
 *
 *					 [{-all		   }] (list only)
 *	<class>	  => class name
 *	<vers>	  => class version number
 *	<method>  => method name
 *	<file>	  => pathname to file containing ASCII format security info
 *	<type>	  => authentication type name; e.g., "weak", "strong"
 *	<flavor>  => authentication flavor name; e.g., "unix", "des"
 *	<user>	  => user name or user uid
 *	<group>	  => group name or group gid
 *	<acl_entry> => Blank separated list of ACL entries in
 *			"<type>:<identifier>:<permissions>" format
 *
 * ------------------------------------------------------------------------
 */

/*
 * -----------------------------------------------------------------------
 * PROGRAM GLOBAL VARIABLES
 * -----------------------------------------------------------------------
 */

static char glob_domain[I18N_DOMAIN_NAMESIZE]; /* I18n domain name */

/*
 * -----------------------------------------------------------------------
 * PROGRAM INTERNAL FUNCTION PROTOTYPE DEFINITIONS
 * -----------------------------------------------------------------------
 */

static int  get_cmd_option(char ***, u_int *);
static int  get_class_method(char ***, u_int, u_int *, char *, char *,
	    char *);
static int  get_setall_target(char ***, u_int *, char *, char *, char *,
	    char *);
static int  get_setall_source(char ***, u_int *, char *, char *, char *,
	    char *);
static int  get_acl_from_args(char ***, char *, u_int *, u_int *);
static int  get_auth_from_args(char ***, char *, char *);
static int  get_sid_from_args(char ***, u_int *, char *, char *);
static int  get_flag_from_args(char ***, u_int *);
static int  get_optarg(char ***, char *, char *, u_int);
static int  get_edit_option(char ***, u_int *);
static int  open_src_file(char *, FILE **);
static int  get_hdr_from_file(FILE *, char *, u_int *, char *, char *,
	    char *);
static int  get_acl_from_file(FILE *, char *, char *, u_int *, u_int *,
	    u_int *);
static int  get_auth_from_file(FILE *, char *, char *, char *);
static int  get_sid_from_file(FILE *, char *, u_int *, char *, char *);
static int  get_line_from_file(FILE *, char *);
static void close_src_file(FILE *);
static void write_hdr(u_int, char *, char *, char *);
static void write_acl(u_int, char *);
static void write_auth(char *, char *);
static void write_sid(u_int, char *, char *);
static void write_skip();
static void err_write(u_int, ...);
static void err_write2(u_int, char *);
static void err_write3(u_int, u_int, char *);
static void err_domain();
static char *err_format(u_int);

/*
 * -------------------------------------------------------------------
 *  MAIN (int argc, char **argv)
 *
 *	Admin security information command line interface main routine
 *	Returns zero if successfull; otherwise, writes an error message
 *	to the terminal and returns 1.
 * -------------------------------------------------------------------
 */

int
main(int argc, char **argv)
{
	Adm_auth_handle_t *auhp; /* Security info handle */
	FILE  *src_fp;		/* Source file pointer */
	char   src_filename[FILE_MAXNAMESIZE+1];   /* Source file name */
	char   src_buff[FILE_MAXLINESIZE+1];	   /* Source file buffer */
	char   acl_buff[ACL_MAXBUFFSIZE+1];	   /* ACL entry buffer */
	char   tar_class_name[ADM_AUTH_NAMESIZE+1];  /* Target class name */
	char   tar_class_vers[ADM_AUTH_NAMESIZE+1];  /* Target class vers */
	char   tar_method_name[ADM_AUTH_NAMESIZE+1]; /* Target method name*/
	char   src_class_name[ADM_AUTH_NAMESIZE+1];  /* Source class name */
	char   src_class_vers[ADM_AUTH_NAMESIZE+1];  /* Source class vers */
	char   src_method_name[ADM_AUTH_NAMESIZE+1]; /* Source method name*/
	char   hdr_class_name[ADM_AUTH_NAMESIZE+1];  /* File class name */
	char   hdr_class_vers[ADM_AUTH_NAMESIZE+1];  /* File class vers */
	char   hdr_method_name[ADM_AUTH_NAMESIZE+1]; /* File method name*/
	char   type_name[AUTH_MAXTYPESIZE+1];	   /* Auth type name */
	char   flavor_name[AUTH_MAXFLAVORSIZE+1];  /* Auth flavor names */
	char   user_name[ADM_AUTH_NAMESIZE+1];	   /* Set id user name */
	char   group_name[ADM_AUTH_NAMESIZE+1];	   /* Set id group name */
	char  *class_name;	/* Class name for auth read or write */
	char  *class_vers;	/* Class version for auth read or write */
	char  *method_name;	/* Method name for auth read or write */
	char  *entry_name;	/* Security entry name */
	char  *ep;		/* Pointer to error message buffer */
	u_int  cmd_flag;	/* Command option flag */
	u_int  tar_flag;	/* Target class and method flag */
	u_int  src_flag;	/* Security info source flag */
	u_int  hdr_flag;	/* File header source flag */
	u_int  edit_flag;	/* ACL edit option flag */
	u_int  acl_flag;	/* ACL flags */
	u_int  sid_flag;	/* Set identity flags */
	u_int  acl_size;	/* Length of ACL buffer string */
	u_int  acl_num;		/* Number of ACL entries */
	u_int  options;		/* Option to getinfo, putinfo */
	int    stat;		/* Local error status code */

	/*
	 *****************************************************************
	 * INITIALIZE ENVIRONMENT
	 *****************************************************************
	 */

	/* XXX - DEBUG - Turn on framework library debug messages
	extern char *adm_debug_cats;
	adm_debug_cats = "";	*/

	/* Turn off caching in the object manager */
	adm_cache_off(&adm_om_cache);

	/* Initialize I18n domain for messages */
	(void) err_domain();

	/*
	 *****************************************************************
	 * PARSE COMMAND LINE INPUT
	 *****************************************************************
	 */

	argc--;
	argv++;

	/* Get major command option.  Must be first option on line */
	if ((get_cmd_option(&argv, &cmd_flag)) != RET_SUCCESS)
		return (RET_FAIL);

	if (*argv == (char *)NULL) {
		switch (cmd_flag) {
		case SETALL:
			(void) err_write(ADMSEC_ERR_SETALL_USAGE);
			break;
		case SETACL:
			(void) err_write(ADMSEC_ERR_SETACL_USAGE);
			break;
		case SETAUTH:
			(void) err_write(ADMSEC_ERR_SETAUTH_USAGE);
			break;
		case SETID:
			(void) err_write(ADMSEC_ERR_SETID_USAGE);
			break;
		case EDITACL:
			(void) err_write(ADMSEC_ERR_EDITACL_USAGE);
			break;
		case LISTALL:
			(void) err_write(ADMSEC_ERR_LIST_USAGE, CMD_LISTALL);
			break;
		case LISTACL:
			(void) err_write(ADMSEC_ERR_LIST_USAGE, CMD_LISTACL);
			break;
		case LISTAUTH:
			(void) err_write(ADMSEC_ERR_LIST_USAGE, CMD_LISTAUTH);
			break;
		case LISTID:
			(void) err_write(ADMSEC_ERR_LIST_USAGE, CMD_LISTID);
			break;
		case DELETEALL:
			(void) err_write(ADMSEC_ERR_DELETE_USAGE);
			break;
		default:
			(void) err_write(ADMSEC_ERR_SYN_TARGET);
		}
		return (RET_FAIL);
	}

	/* Process the target CLI syntax */
	tar_flag = (u_int)0;
	src_flag = (u_int)0;
	stat = get_class_method(&argv, cmd_flag, &tar_flag, tar_class_name,
	    tar_class_vers, tar_method_name);
	if (stat != RET_SUCCESS) {
		(void) err_write(ADMSEC_ERR_SYN_TARGET);
		return (RET_FAIL);
	}

	/* Process remainder of command line depending on command option */
	stat = 0;
	switch (cmd_flag) {
		case SETALL:			/* Set all info */
			src_filename[0] = STR_DELIMITER;
			strcpy(src_class_name, tar_class_name);
			strcpy(src_class_vers, tar_class_vers);
			strcpy(src_method_name, tar_method_name);
			src_flag = tar_flag;
			stat = get_setall_source(&argv, &src_flag,
			    src_filename, src_class_name, src_class_vers,
			    src_method_name);
			break;
		case SETACL:			/* Set ACL info */
			stat = get_flag_from_args(&argv, &acl_flag);
			if (stat != RET_SUCCESS)
				break;
			acl_size = ACL_MAXBUFFSIZE;
			acl_num = 0;
			stat = get_acl_from_args(&argv, acl_buff, &acl_size,
			    &acl_num);
			break;
		case SETAUTH:			/* Set auth info */
			stat = get_auth_from_args(&argv, type_name,
			    flavor_name);
			break;
		case SETID:			/* Set id info */
			stat = get_sid_from_args(&argv, &sid_flag,
			    user_name, group_name);
			break;
		case EDITACL:			/* Edit ACL info */
			stat = get_edit_option(&argv, &edit_flag);
			if (stat == RET_SUCCESS)
				if (edit_flag & ACL_ENTRY_OPTIONS) {
					acl_size = ACL_MAXBUFFSIZE;
					acl_num = 0;
					stat = get_acl_from_args(&argv,
					    acl_buff, &acl_size, &acl_num);
				}
			break;
		case LISTALL:			/* List all info */
		case LISTACL:			/* List ACL info */
		case LISTAUTH:			/* List auth info */
		case LISTID:			/* List id info */
		case DELETEALL:			/* Delete all info */
			break;
		default:			/* Should never happen! */
			(void) err_write(ADMSEC_ERR_INTERNAL, (u_int)1);
			return (RET_FAIL);
			break;
	}					/* End of switch */

	/* If we got an error, return.  Subroutine wrote error */
	if (stat != 0)
		return (RET_FAIL);

	/* Make sure no extra command line arguments */
	if (*argv != (char *)NULL) {
		(void) err_write(ADMSEC_ERR_SYN_EXTRA, *argv);
		return (RET_FAIL);
	}

	/*
	 *****************************************************************
	 * READ SECURITY INFORMATION
	 *****************************************************************
	 *
	 * We have parsed the command line.  Now retrieve the security
	 * information to operate on.  If a source file or class/method
	 * was specified, read that data; otherwise, try to read the
	 * target class/method security info.  If no info exists, we will
	 * continue to process if doing a "set" command option; otherwise,
	 * return an error.
	 */

	/* Get an empty security info handle */
	if ((auhp = adm_auth_newh()) == (Adm_auth_handle_t *)NULL) {
		(void) err_write(ADMSEC_ERR_BAD_HANDLE);
		(void) adm_auth_freeh(auhp);
		return (RET_FAIL);
	}

	/* Get the specified security information entry */
	options = 0;
	if (src_flag & (USE_OPTION)) {		/* Get from -use class */
		class_name = src_class_name;
		class_vers = src_class_vers;
		method_name = src_method_name;
		if (src_flag & CLASS_OPTION)
			options = (u_int)ADM_AUTH_CLASS;
		if (src_flag & DEFAULT_OPTION)
			options = (u_int)ADM_AUTH_DEFAULT;
	} else {				/* Get from target class */
		class_name = tar_class_name;
		class_vers = tar_class_vers;
		method_name = tar_method_name;
		if (tar_flag & ALL_OPTION)
			options = (u_int)ADM_AUTH_FIRST;
		if (tar_flag & CLASS_OPTION)
			options = (u_int)ADM_AUTH_CLASS;
		if (tar_flag & DEFAULT_OPTION)
			options = (u_int)ADM_AUTH_DEFAULT;
	}

	/* 
	 * Skip .acl file read for some cases...
	 *	If -file option, source will be ASCII file.
	 *	If delete operation, no need to read entry first.
	 */

	if ((src_flag & FILE_OPTION) || (cmd_flag == DELETEALL))
		stat = 0;
	else
		stat = adm_auth_getinfo(auhp, class_name, class_vers,
		    method_name, options);

	/* If error, keep going if doing set without use option */
	if (stat != 0) {
		if ((stat == ADM_ERR_NOAUTHMETHOD) || (stat == ADM_ERR_OPENACL))
			if ((cmd_flag & SETALL) &&
			    (! (src_flag & USE_OPTION))) {
				(void) adm_auth_clearh(auhp);
				stat = 0;
			}
		if (stat != 0) {
			(void) adm_auth_geterr(auhp, &ep);
			(void) err_write2(stat, ep);
			(void) adm_auth_freeh(auhp);
			return (RET_FAIL);
		}
	}

	/*
	 *****************************************************************
	 * PROCESS COMMAND OPTION
	 *****************************************************************
	 *
	 * Process each major command option as follows:
	 *
	 *	set	If file option, get all security info from the file,
	 *		otherwise, use info in auth entry from source class
	 *		and method.
	 *	setacl	Use ACL entries from command line to replace ACL.
	 *	setauth	Use auth type and flavors from command line to
	 *		replace auth info.
	 *	setsid	Use set identity from command line to replace
	 *		method's set identity info.
	 *	editacl	Use ACL entries from command line to update ACL.
	 *	list	Write all security info to stdout as formatted
	 *		strings (same format as input file syntax).
	 *	listacl	Write ACL entries to stdout as formatted strings.
	 *	listauth Write auth info to stdout as formatted strings.
	 *	listsid	Write set identity info to stdout as formatted
	 *		strings.
	 *	delete	Call library routine to delete entry
	 */

	switch (cmd_flag) {
	case SETALL:					/* Set all info */
		if (src_flag & FILE_OPTION) {
			if ((stat = open_src_file(src_filename, &src_fp))
			    != 0)
				break;
			while (stat == 0) {
				stat = get_hdr_from_file(src_fp, src_buff,
				    &hdr_flag, hdr_class_name, hdr_class_vers,
				    hdr_method_name);
				if (stat != RET_SUCCESS) {
					ep = src_method_name;
					if (src_flag & CLASS_OPTION)
						ep = HDR_CLASS_ENTRY_NAME;
					if (src_flag & DEFAULT_OPTION)
						ep = HDR_DEFAULT_ENTRY_NAME;
					(void) err_write(ADMSEC_ERR_NOHDRMATCH,
					    src_class_name, src_class_vers,
					    ep, src_filename);
					break;		/* Error! */
				}
				if (STRNE(src_class_name, hdr_class_name))
					continue;
				if (STRNE(src_class_vers, hdr_class_vers))
					continue;
				if ((hdr_flag & CLASS_ENTRIES) !=
				    (src_flag & CLASS_ENTRIES))
					continue;
				if ((hdr_flag & CLASS_ENTRIES)
				    != METHOD_OPTION)
					break;		/* Match! */
				if (STREQ(src_method_name, hdr_method_name))
					break;		/* Match! */
				continue;
			}				/* End of while */
			if (stat != 0)
				break;
			acl_size = ACL_MAXBUFFSIZE;
			acl_num = 0;
			if ((stat = get_acl_from_file(src_fp, src_buff,
			    acl_buff, &acl_flag, &acl_size, &acl_num))
			    != RET_SUCCESS)
				break;
			if ((stat = get_auth_from_file(src_fp, src_buff,
			    type_name, flavor_name)) != RET_SUCCESS)
				break;
			if ((stat = get_sid_from_file(src_fp, src_buff,
			    &sid_flag, user_name, group_name)) != RET_SUCCESS)
				break;
			(void) close_src_file(src_fp);
			if ((stat = adm_auth_setacl(auhp, acl_buff,
			    acl_size, &acl_num, acl_flag)) != 0) {
				(void) adm_auth_geterr(auhp, &ep);
				(void) err_write2(stat, ep);
				break;
			}
			if ((stat = adm_auth_setauth(auhp, type_name,
			    flavor_name)) != 0) {
				(void) adm_auth_geterr(auhp, &ep);
				(void) err_write2(stat, ep);
				break;
			}
			if ((stat = adm_auth_setsid(auhp, user_name,
			    group_name, sid_flag)) != 0) {
				(void) adm_auth_geterr(auhp, &ep);
				(void) err_write2(stat, ep);
				break;
			}
		}					/* End src file */
		break;
	case SETACL:					/* Set ACL info */
		stat = adm_auth_setacl(auhp, acl_buff, acl_size, &acl_num,
		    acl_flag);
		if (stat != 0) {
			(void) adm_auth_geterr(auhp, &ep);
			(void) err_write2(stat, ep);
		}
		break;
	case SETAUTH:					/* Set auth info */
		stat = adm_auth_setauth(auhp, type_name, flavor_name);
		if (stat != 0) {
			(void) adm_auth_geterr(auhp, &ep);
			(void) err_write2(stat, ep);
		}
		break;
	case SETID:					/* Set id info */
		stat = adm_auth_setsid(auhp, user_name, group_name,
		    sid_flag);
		if (stat != 0) {
			(void) adm_auth_geterr(auhp, &ep);
			(void) err_write2(stat, ep);
		}
		break;
	case EDITACL:					/* Edit ACL info */
		switch (edit_flag) {
		case ADD_OPTION:			/* Add to ACL */
			stat = adm_auth_addacl(auhp, acl_buff);
			break;
		case MODIFY_OPTION:			/* Change to ACL */
			stat = adm_auth_modacl(auhp, acl_buff);
			break;
		case REMOVE_OPTION:			/* Delete in ACL */
			stat = adm_auth_delacl(auhp, acl_buff);
			break;
		case EXPUNGE_OPTION:			/* Clear ACL */
			stat = adm_auth_clracl(auhp);
			break;
		case OFF_OPTION:			/* Set ACL off */
			stat = adm_auth_rstacl(auhp, (u_int)ADM_AUTH_ACLOFF);
			break;
		case ON_OPTION:				/* Set ACL on */
			stat = adm_auth_rstacl(auhp, (u_int)0);
			break;
		default:				/* No editing */
			(void) err_write(ADMSEC_ERR_INTERNAL, (u_int)2);
			stat = -1;
			break;
		}					/* End switch */
		if (stat > 0) {
			(void) adm_auth_geterr(auhp, &ep);
			(void) err_write2(stat, ep);
		}
		break;
	case LISTALL:					/* List all info */
		stat = 0;
		while (stat == 0) {
			acl_size = ACL_MAXBUFFSIZE;
			stat = adm_auth_getacl(auhp, acl_buff, &acl_size,
			    &acl_num, &acl_flag, (u_int)ADM_AUTH_LONGTYPE);
			if (stat == 0)
				stat = adm_auth_getauth(auhp, type_name,
				    (u_int)AUTH_MAXTYPESIZE, flavor_name,
				    (u_int)AUTH_MAXFLAVORSIZE);
			if (stat == 0)
				stat = adm_auth_getsid(auhp, &sid_flag,
				    user_name, (u_int)ADM_AUTH_NAMESIZE,
				    group_name, (u_int)ADM_AUTH_NAMESIZE,
				    (u_int)0);
			if (stat != 0) {
				(void) adm_auth_geterr(auhp, &ep);
				(void) err_write2(stat, ep);
				break;
			}
			(void) write_hdr(tar_flag, class_name, class_vers,
			    adm_auth_getname(auhp));
			(void) write_acl(acl_flag, acl_buff);
			(void) write_auth(type_name, flavor_name);
			(void) write_sid(sid_flag, user_name, group_name);
			(void) write_skip();
			if (! (tar_flag & ALL_OPTION))
				break;
			stat = adm_auth_getinfo(auhp, class_name, class_vers,
			    method_name, (u_int)ADM_AUTH_NEXT);
			if ((stat != 0) && (stat != ADM_ERR_NOACLINFO)) {
				(void) adm_auth_geterr(auhp, &ep);
				(void) err_write2(stat, ep);
				break;
			}
		}					/* End of while */
		break;
	case LISTACL:					/* List ACL info */
		stat = 0;
		while (stat == 0) {
			acl_size = ACL_MAXBUFFSIZE;
			stat = adm_auth_getacl(auhp, acl_buff, &acl_size,
			    &acl_num, &acl_flag, (u_int)ADM_AUTH_LONGTYPE);
			if (stat != 0) {
				(void) adm_auth_geterr(auhp, &ep);
				(void) err_write2(stat, ep);
				break;
			}
			if (tar_flag & ALL_OPTION)
				(void) write_hdr(tar_flag, class_name,
				    class_vers, adm_auth_getname(auhp));
			(void) write_acl(acl_flag, acl_buff);
			(void) write_skip();
			if (! (tar_flag & ALL_OPTION))
				break;
			stat = adm_auth_getinfo(auhp, class_name, class_vers,
			    method_name, (u_int)ADM_AUTH_NEXT);
			if ((stat != 0) && (stat != ADM_ERR_NOACLINFO)) {
				(void) adm_auth_geterr(auhp, &ep);
				(void) err_write2(stat, ep);
				break;
			}
		}					/* End of while */
		break;
	case LISTAUTH:					/* List auth info */
		stat = 0;
		while (stat == 0) {
			stat = adm_auth_getauth(auhp, type_name,
			    (u_int)AUTH_MAXTYPESIZE, flavor_name,
			    (u_int)AUTH_MAXFLAVORSIZE);
			if (stat != 0) {
				(void) adm_auth_geterr(auhp, &ep);
				(void) err_write2(stat, ep);
				break;
			}
			if (tar_flag & ALL_OPTION)
				(void) write_hdr(tar_flag, class_name,
				    class_vers, adm_auth_getname(auhp));
			(void) write_auth(type_name, flavor_name);
			(void) write_skip();
			if (! (tar_flag & ALL_OPTION))
				break;
			stat = adm_auth_getinfo(auhp, class_name, class_vers,
			    method_name, (u_int)ADM_AUTH_NEXT);
			if ((stat != 0) && (stat != ADM_ERR_NOACLINFO)) {
				(void) adm_auth_geterr(auhp, &ep);
				(void) err_write2(stat, ep);
				break;
			}
		}					/* End of while */
		break;
	case LISTID:					/* List id info */
		stat = 0;
		while (stat == 0) {
			stat = adm_auth_getsid(auhp, &sid_flag, user_name,
			    (u_int)ADM_AUTH_NAMESIZE, group_name,
			    (u_int)ADM_AUTH_NAMESIZE, (u_int)0);
			if (stat != 0) {
				(void) adm_auth_geterr(auhp, &ep);
				(void) err_write2(stat, ep);
				break;
			}
			if (tar_flag & ALL_OPTION)
				(void) write_hdr(tar_flag, class_name,
				    class_vers, adm_auth_getname(auhp));
			(void) write_sid(sid_flag, user_name, group_name);
			(void) write_skip();
			if (! (tar_flag & ALL_OPTION))
				break;
			stat = adm_auth_getinfo(auhp, class_name, class_vers,
			    method_name, (u_int)ADM_AUTH_NEXT);
			if ((stat != 0) && (stat != ADM_ERR_NOACLINFO)) {
				(void) adm_auth_geterr(auhp, &ep);
				(void) err_write2(stat, ep);
				break;
			}
		}					/* End of while */
		break;
	case DELETEALL:					/* Delete all info*/
		if (tar_flag & CLASS_OPTION)
			options = (u_int)ADM_AUTH_CLASS;
		if (tar_flag & DEFAULT_OPTION)
			options = (u_int)ADM_AUTH_DEFAULT;
		stat = adm_auth_delinfo(auhp, class_name, class_vers,
		    method_name, options);
		if (stat != 0) {
			(void) adm_auth_geterr(auhp, &ep);
			(void) err_write2(stat, ep);
		}
		break;
	default:					/* Cannot happen */
		(void) err_write(ADMSEC_ERR_INTERNAL, (u_int)3);
		stat = -1;
		break;
	}						/* End of switch */

	/*
	 *****************************************************************
	 * WRITE SECURITY INFORMATION
	 *****************************************************************`
	 */

	/* If error or list, delete cmd, release auth handle and return */
	if (stat != 0) {
		(void) adm_auth_freeh(auhp);
		return (RET_FAIL);
	}
	if (cmd_flag & (LISTALL + DELETEALL)) {
		(void) adm_auth_freeh(auhp);
		return (RET_SUCCESS);
	}

	/* If updating security info, verify that info is valid */
	if ((stat = adm_auth_verinfo(auhp)) != 0) {
		(void) adm_auth_geterr(auhp, &ep);
		(void) err_write2(stat, ep);
		(void) adm_auth_freeh(auhp);
		return (RET_FAIL);
	}

	/* if updating security info, write the security info */
	options = 0;
	class_name = tar_class_name;
	class_vers = tar_class_vers;
	method_name = tar_method_name;
	if (tar_flag & CLASS_OPTION)
		options = (u_int)ADM_AUTH_CLASS;
	if (tar_flag & DEFAULT_OPTION)
		options = (u_int)ADM_AUTH_DEFAULT;
	if ((stat = adm_auth_putinfo(auhp, class_name, class_vers,
	    method_name, options)) != 0) {
		(void) adm_auth_geterr(auhp, &ep);
		(void) err_write2(stat, ep);
		(void) adm_auth_freeh(auhp);
		return (RET_FAIL);
	}

	/* Free up the security info handle */
	(void) adm_auth_freeh(auhp);

	/* Return */
	return (RET_SUCCESS);
}

/*
 * ------------------------------------------------------------------------
 * get_cmd_option (char ***argv, u_int *flagp)
 *
 *	Function to check the command line arguments for a valid major
 *	command option.
 *	Returns flag indicating which option was selected, and resets the
 *	argv to the next argument in the list to be processed.
 *	Returns a status: 0 if a successful command option; otherwise, -1.
 * ------------------------------------------------------------------------
 */

static int
get_cmd_option(
	char ***argvp,		/* Address of pointer to argv list */
	u_int *flagp)		/* Pointer to command option flag value */
{
	char **argv;		/* Local argv list pointer */
	int    stat;		/* Local status code */

	/* Get major command option.  Must be first option on line */
	stat = RET_SUCCESS;
	argv = *argvp;
	*flagp = 0;
	if (*argv != (char *)NULL) {
		if (STREQ(*argv, CMD_SETALL))
			*flagp = SETALL;
		else if (STREQ(*argv, CMD_SETACL))
			*flagp = SETACL;
		else if (STREQ(*argv, CMD_SAC))
			*flagp = SETACL;
		else if (STREQ(*argv, CMD_SETAUTH))
			*flagp = SETAUTH;
		else if (STREQ(*argv, CMD_SAU))
			*flagp = SETAUTH;
		else if (STREQ(*argv, CMD_SETID))
			*flagp = SETID;
		else if (STREQ(*argv, CMD_SID))
			*flagp = SETID;
		else if (STREQ(*argv, CMD_EDITACL))
			*flagp = EDITACL;
		else if (STREQ(*argv, CMD_EDAC))
			*flagp = EDITACL;
		else if (STREQ(*argv, CMD_LISTALL))
			*flagp = LISTALL;
		else if (STREQ(*argv, CMD_LISTACL))
			*flagp = LISTACL;
		else if (STREQ(*argv, CMD_LAC))
			*flagp = LISTACL;
		else if (STREQ(*argv, CMD_LISTAUTH))
			*flagp = LISTAUTH;
		else if (STREQ(*argv, CMD_LAU))
			*flagp = LISTAUTH;
		else if (STREQ(*argv, CMD_LISTID))
			*flagp = LISTID;
		else if (STREQ(*argv, CMD_LID))
			*flagp = LISTID;
		else if (STREQ(*argv, CMD_DELETE))
			*flagp = DELETEALL;
		else if (STREQ(*argv, CMD_DEL))
			*flagp = DELETEALL;
		else {
			(void) err_write(ADMSEC_ERR_BAD_COMMAND, *argv);
			stat = RET_BAD;
		}
	} else {
		(void) err_write(ADMSEC_ERR_COMMAND_USAGE);
		stat = RET_BAD;
	}

	/* Return pointer to next argument in list */
	if (*argv != (char *)NULL) {
		argv++;
		*argvp = argv;
	}

	/* Return with status */
	return (stat);
}

/*
 * ------------------------------------------------------------------------
 * get_class_method (char ***argv, u_int cmd_flag, u_int *flagp,
 *		char *class_name, char *class_vers, char *method_name,
 *		char **nextargv)
 *
 *	Function to check the command line arguments for a valid class
 *	and method name.  Accepts the following syntax:
 *
 *	-class <class> [-version <vers>] {-method <method>}
 *					 {-default	  }
 *					 {-class	  }
 *					 {-all		  }
 *
 *	where	"-method" indicates a class method entry,
 *		"-default" indicates the class default entry,
 *		"-class" indicates the class entry itself.
 *		"-all" indicates all class entries (only for list targets)
 *	Returns flag indicating which target was selected, the class and
 *	method name of the target, and resets the argv list to the next
 *	argument in the list to be processed.
 *	Returns a status: 0 if a successful target option; otherwise, -1
 *
 *	!!! WARNING !!!	class name, class version, and method name arguments
 *			must be at least ADM_AUTH_NAMESIZE bytes long.
 * ------------------------------------------------------------------------
 */

static int
get_class_method(
	char ***argvp,		/* Address of pointer to argv list */
	u_int cmd_flag,		/* Command operation flag */
	u_int *flagp,		/* Pointer to target option flag value */
	char *class_name,	/* Pointer to class name buffer */
	char *class_vers,	/* Pointer to class version buffer */
	char *method_name)	/* Pointer to method name buffer */
{
	char **argv;		/* Local argument list pointer */
	int    stat;		/* Local status code */

	/* Assume class entry; later code will modify flag if necessary */
	class_name[0] = STR_DELIMITER;
	class_vers[0] = STR_DELIMITER;
	method_name[0] = STR_DELIMITER;
	*flagp = CLASS_OPTION;

	/* Check for and process required class option and class name */
	stat = -1;
	argv = *argvp;
	if (*argv != (char *)NULL)
		if ((*argv)[0] == OPT_DELIMITER)
			if ((*argv)[1] == OPT_CLASS)
				stat = get_optarg(argvp, OPT_CLASS_NAME,
				    class_name, ADM_AUTH_NAMESIZE);
	if (stat != 0)
		return (stat);

	/* Check for and process optional version option and version name */
	stat = 0;
	argv = *argvp;
	if (*argv != (char *)NULL)
		if ((*argv)[0] == OPT_DELIMITER)
			if ((*argv)[1] == OPT_VERSION)
				stat = get_optarg(argvp, OPT_VERSION_NAME,
				    class_vers, ADM_AUTH_NAMESIZE);
	if (stat != 0)
		return (stat);

	/*
	 * Check for one of method, default, class, or all entry options
	 *	If all, make sure we are processing a list operation
	 *	If method, get required method name argument
	 */

	stat = 0;
	argv = *argvp;
	if (*argv != (char *)NULL)
		if ((*argv)[0] == OPT_DELIMITER)
			switch ((*argv)[1]) {
			case OPT_ALL:			/* all entries */
				if ((*argv)[2] != STR_DELIMITER)
					if (STRNE((*argv + 1),
					    OPT_ALL_NAME))
						stat = -1;
				if (! (cmd_flag & LISTALL))
					stat = -1;
				*flagp = ALL_OPTION;
				argv++;
				*argvp = argv;
				break;
			case OPT_CLASS:			/* class entry */
				if ((*argv)[2] != STR_DELIMITER)
					if (STRNE((*argv + 1),
					    OPT_CLASS_NAME))
						stat = -1;
				*flagp = CLASS_OPTION;
				argv++;
				*argvp = argv;
				break;
			case OPT_DEFAULT:		/* default entry */
				if ((*argv)[2] != STR_DELIMITER)
					if (STRNE((*argv + 1),
					    OPT_DEFAULT_NAME))
						stat = -1;
				*flagp = DEFAULT_OPTION;
				argv++;
				*argvp = argv;
				break;
			case OPT_METHOD:		/* method entry */
				stat = get_optarg(argvp, OPT_METHOD_NAME,
				    method_name, ADM_AUTH_NAMESIZE);
				*flagp = METHOD_OPTION;
				break;
			default:			/* Invalid entry */
				stat = -1;
				break;
			}				/* End of switch */
		else
			stat = -1;
	else
		stat = -1;

	/* Return with status */
	return (stat);

}

/*
 * ------------------------------------------------------------------------
 * get_setall_target (char ***argv, u_int *flagp, char *filename,
 *		char *class_name, char *class_vers, char *method_name)
 *
 *	Function to check the command line arguments for a valid source file
 *	or class and method.  Accepts the file or class options.
 *	If file option, returns filename of source file.
 *	If class option, returns the class, version, and method names.
 *	Returns the pointer to the next argument in argv list to process.
 *	Returns a status: 0 if a successful source option; otherwise, -1
 *
 *	!!! WARNING !!!	class name, class version, and method name arguments
 *			must be at least ADM_AUTH_NAMESIZE bytes long.
 * ------------------------------------------------------------------------
 */

static int
get_setall_target(
	char ***argvp,		/* Address of pointer to argv list */
	u_int *flagp,		/* Pointer to target option flag value */
	char *filename,		/* Pointer to file name buffer */
	char *class_name,	/* Pointer to class name buffer */
	char *class_vers,	/* Pointer to class version buffer */
	char *method_name)	/* Pointer to method name buffer */
{
	char **argv;		/* Local argument list pointer */
	int    stat;		/* Local status code */

	/* Check for and process optional file option and file name */
	*flagp = 0;
	stat = 0;
	argv = *argvp;
	if (*argv != (char *)NULL)
		if ((*argv)[0] == OPT_DELIMITER)
			if ((*argv)[1] == OPT_FILE) {
				stat = get_optarg(argvp, OPT_FILE_NAME,
				    filename, MAXPATHLEN);
				*flagp = FILE_OPTION;
			}
	if (stat != 0) {
		(void) err_write(ADMSEC_ERR_SYN_TARGET);
		return (RET_BAD);
	}

	/* If not file option, process the class and method names */
	if (! (*flagp & FILE_OPTION)) {
		stat = get_class_method(argvp, (u_int)0, flagp, class_name,
		    class_vers, method_name);
		if (stat != 0) {
			(void) err_write(ADMSEC_ERR_SYN_TARGET);
			return (RET_BAD);
		}
	}

	/* Return success */
	return (RET_SUCCESS);
}

/*
 * ------------------------------------------------------------------------
 * get_setall_source (char ***argv, u_int *flagp, char *filename,
 *		char *class_name, char *class_vers, char *method_name)
 *
 *	Function to check the command line arguments for a valid source
 *	class and method.  The -use option must be specified first.
 *	The -file option may be specified either instead of the -use
 *	option (in which case, use target info as source names); or
 *	after -use option (use source info as names in source file).
 *	Returns the class, version, and method names if -use specified.
 *	Returns the filename is -file specified.
 *	If -file was specified, sets flag to FILE_OPTION; otherwise,
 *	sets flag to USE_OPTION.
 *	Returns the pointer to the next argument in argv list to process.
 *	Returns a status: 0 if a successful source option; otherwise, -1
 *
 *	!!! WARNING !!!	class name, class version, and method name arguments
 *			must be at least ADM_AUTH_NAMESIZE bytes long.
 * ------------------------------------------------------------------------
 */

static int
get_setall_source(
	char ***argvp,		/* Address of pointer to argv list */
	u_int *flagp,		/* Pointer to target option flag value */
	char *filename,		/* Pointer to filename buffer */
	char *class_name,	/* Pointer to class name buffer */
	char *class_vers,	/* Pointer to class version buffer */
	char *method_name)	/* Pointer to method name buffer */
{
	char **argv;		/* Local argument list pointer */
	u_int  tflag;		/* Local flag */
	int    stat;		/* Local status code */

	/* Check for and process use or file option */
	tflag = 0;
	stat = -1;
	argv = *argvp;
	if (*argv != (char *)NULL)
		if ((*argv)[0] == OPT_DELIMITER)
			if ((*argv)[1] == OPT_USE) {
				stat = 0;
				if ((*argv)[2] != STR_DELIMITER)
					if (STRNE((*argv + 1), OPT_USE_NAME))
						stat = -1;
				tflag = USE_OPTION;
				argv++;
				*argvp = argv;
				}
			else if ((*argv)[1] == OPT_FILE) {
				stat = 0;
				if ((*argv)[2] != STR_DELIMITER)
					if (STRNE((*argv + 1), OPT_FILE_NAME))
						stat = -1;
				tflag = FILE_OPTION;
				argv++;
				*argvp = argv;
				}

	if (stat != 0) {
		(void) err_write(ADMSEC_ERR_SYN_SOURCE);
		return (RET_BAD);
	}

	/* If -file option, process the file pathname */
	if (tflag & FILE_OPTION) {
		if (*argv == (char *)NULL)
			return (RET_BAD);
		if ((*argv)[0] == OPT_DELIMITER)
			return (RET_BAD);
		strncpy(filename, *argv, FILE_MAXNAMESIZE);
		filename[FILE_MAXNAMESIZE] = STR_DELIMITER;
		*flagp |= FILE_OPTION;
		 argv++;
		*argvp = argv;
		return (0);
	}

	/* Got -use option, process the class and method names */
	stat = get_class_method(argvp, (u_int)0, flagp, class_name,
	    class_vers, method_name);
	if (stat != 0) {
		(void) err_write(ADMSEC_ERR_SYN_SOURCE);
		return (RET_BAD);
	}
	*flagp |= USE_OPTION;

	/* Check if the optional -file option is specified as well */
	argv = *argvp;
	if (*argv != (char *)NULL) {
		stat = get_optarg(argvp, OPT_FILE_NAME, filename,
		    (u_int)FILE_MAXNAMESIZE);
		if (stat != 0) {
			(void) err_write(ADMSEC_ERR_SYN_SOURCE);
			return (RET_BAD);
		}
		*flagp |= FILE_OPTION;
	}

	/* Return success */
	return (RET_SUCCESS);
}

/*
 * ------------------------------------------------------------------------
 * get_optarg (char ***argv, char * opt_name, char *opt_buff,
 *		u_int opt_size)
 *
 *	Function to check for a specified command line option with a
 *	required option argument.
 *	Accepts a pointer to the argv list, the name of the option, and
 *	a pointer to the option argument return buffer.
 *	Returns the option argument if specified option is found.
 *	Returns a status: 0 if a successful target option; otherwise, -1
 *
 *	!!! WARNING !!!	The opt_buff argument buffer must be at least
 *			ADM_AUTH_NAMESIZE bytes long.
 * ------------------------------------------------------------------------
 */

static int
get_optarg(
	char ***argvp,		/* Address of pointer to argv list */
	char *opt_name,		/* Pointer to option name */
	char *opt_buff,		/* Pointer to option argument buffer */
	u_int opt_size)		/* Maximum size of option arg buffer */
{
	char **argv;		/* Local argument list pointer */
	int    stat;		/* Local status code */

	/* Check for the specified option argument */
	argv = *argvp;
	stat = -1;
	if (*argv != (char *)NULL)
		if ((*argv)[0] == OPT_DELIMITER)
			if ((*argv)[1] == *opt_name) {
				if ((*argv)[2] != STR_DELIMITER)
					if (STRNE((*argv + 1), opt_name))
						return (stat);
				argv++;
				*argvp = argv;
				if (*argv == (char *)NULL)
					return (stat);
				if ((*argv)[0] == OPT_DELIMITER)
					return (stat);
				strncpy(opt_buff, *argv, opt_size);
				*(opt_buff + opt_size - 1) =
				    STR_DELIMITER;
				argv++;
				*argvp = argv;
				stat = 0;
			}

	/* Return with status */
	return (stat);
}

/*
 * ------------------------------------------------------------------------
 * get_acl_from_args (char ***argv, char *acl_buff, u_int *acl_size,
 *		u_int *acl_number)
 *
 *	Function to retrieve the ACL entries from the command line args.
 *	Fills the ACL string buffer with a concatenated list of string
 *	ACL entries separated by spaces.
 *	Returns the new size of the ACL string buffer and
 *	the number of ACL entries.
 *	Returns a status: 0 if a successful; otherwise, -1
 *
 *	!!! WARNING !!!	acl_buff must be acl_size bytes long.
 * ------------------------------------------------------------------------
 */

static int
get_acl_from_args(
	char ***argvp,		/* Address of pointer to argv list */
	char  *acl_buff,	/* Buffer to contain ACL entries */
	u_int *size,		/* Pointer to ACL buffer size */
	u_int *num)		/* Pointer to ACL number of entries */
{
	char **argv;		/* Local argument list pointer */
	char  *tp;		/* Pointer to string */
	u_int  tlen;		/* Running total length of ACL entries */
	u_int  elen;		/* Length of single ACL entry */
	u_int  count;		/* Running count of ACL entries */
	int    stat;		/* Local error status code */

	/* Check for ACL entry arguments.  If none, error */
	argv = *argvp;
	if (*argv == (char *)NULL) {
		(void) err_write(ADMSEC_ERR_NOACLENTRY);
		return (RET_BAD);
	}

	/* Process the remainder of argument list as ACL entries */
	stat = 0;
	tp = acl_buff;
	tlen = 0;
	count = 0;
	while (*argv != (char *)NULL) {
		elen = (u_int)strlen(*argv);
		if ((tlen + elen + 1) < ACL_MAXBUFFSIZE) {
			if (count != 0) {
				*tp = TOK_DELIMITER;
				tp++;
			}
			strcpy(tp, *argv);
			tp += elen;
			tlen += elen + 1;
			count++;
			argv++;
		} else {
			(void) err_write(ADMSEC_ERR_ACLTOOBIG,
			    ACL_MAXBUFFSIZE);
			stat = RET_BAD;
			break;
		}
	}						/* End of while */

	/* Return the next argument to process */
	if (*argv != (char *)NULL)
		argv++;
	*argvp = argv;

	/* Return size, count and status */
	*size = tlen;
	*num = count;
	return (stat);
}

/*
 * ------------------------------------------------------------------------
 * get_auth_from_args (char ***argv, char *type, char *flavors)
 *
 *	Function to return authentication type and flavors from command
 *	line arguments.
 *	Returns authentication type name and zero or more flavor names.
 *	Returns a status: 0 if a successful; otherwise, -1
 *
 *	!!! WARNING !!!	type & flavor name buffers must be AUTH_MAXTYPESIZE
 *			and AUTH_MAXFLAVORSIZE, respectively.
 * ------------------------------------------------------------------------
 */

static int
get_auth_from_args(
	char ***argvp,		/* Address of pointer to argv list */
	char  *type,		/* Auth type name buffer */
	char  *flavors)		/* Auth flavor names buffer */
{
	char **argv;		/* Local argument list pointer */
	char  *tp;		/* Pointer to string */
	u_int  tlen;		/* Running total length of ACL entries */
	u_int  elen;		/* Length of single ACL entry */
	u_int  count;		/* Running count of ACL entries */
	int    stat;		/* Local error status code */

	/* Process the authentication type */
	stat = 0;
	argv = *argvp;
	if (*argv != (char *)NULL) {
		if ((u_int)strlen(*argv) < AUTH_MAXTYPESIZE)
			strcpy(type, *argv);
		else {
			(void) err_write(ADMSEC_ERR_AUTHTOOBIG, *argv);
			return (RET_BAD);
		}
	} else {
		(void) err_write(ADMSEC_ERR_NOAUTHENTRY);
		return (RET_BAD);
	}

	/* Process the optional authentication flavors */
	argv++;
	tp = flavors;
	tlen = 0;
	count = 0;
	while (*argv != (char *)NULL) {
		elen = (u_int)strlen(*argv);
		if ((tlen + elen + 1) < AUTH_MAXFLAVORSIZE) {
			if (count != 0) {
				*tp = TOK_DELIMITER;
				tp++;
			}
			strcpy(tp, *argv);
			tp += elen;
			tlen += elen + 1;
			count++;
			argv++;
		} else {
			(void) err_write(ADMSEC_ERR_AUTHTOOBIG, *argv);
			stat = RET_BAD;
			break;
		}
	}						/* End of while */

	/* Return the next argument to process */
	if (*argv != (char *)NULL)
		argv++;
	*argvp = argv;

	/* Return status */
	return (stat);
}

/*
 * ------------------------------------------------------------------------
 * get_sid_from_args (char ***argv, u_int *flagp, char *user, char *group)
 *
 *	Function to return set identity information from command line
 *	arguments.
 *	Returns flag indicating special client or agent identity, and
 *	user and group name or identifiers if not client or agent identity.
 *	Returns a status: 0 if a successful; otherwise, -1
 *
 *	!!! WARNING !!!	username and groupname must be ADM_AUTH_NAMESIZE
 *			bytes long.
 * ------------------------------------------------------------------------
 */

static int
get_sid_from_args(
	char ***argvp,		/* Address of pointer to argv list */
	u_int *flagp,		/* Pointer to ACL flag value */
	char  *user,		/* Pointer to user identity buffer */
	char  *group)		/* Pointer to group identity buffer */
{
	char **argv;		/* Local argument list pointer */
	char  *tp;		/* Pointer to string */
	u_int  tlen;		/* Running total length of ACL entries */
	u_int  elen;		/* Length of single ACL entry */
	u_int  count;		/* Running count of ACL entries */
	int    stat;		/* Local error status code */

	/* Process the optional on/off ACL flag option */
	stat = 0;
	argv = *argvp;
	*flagp = 0;
	if (*argv != (char *)NULL) {
		if ((*argv)[0] == OPT_DELIMITER) {
			tp = &((*argv)[1]);
			if (*tp == SID_SPECIAL) {
				if ((*argv)[2] != STR_DELIMITER)
					if (STRNE(tp, SID_SPECIAL_NAME)) {
						(void) err_write(
						    ADMSEC_ERR_BAD_SIDOPTION,
						    *argv);
						return (RET_BAD);
					}
			} else {
				(void) err_write(ADMSEC_ERR_BAD_SIDOPTION,
				    *argv);
				return (RET_BAD);
			}
			argv++;
			if (*argv != (char *)NULL) {
				if (STREQ(*argv, SID_CLIENT_NAME))
					*flagp = (u_int)ADM_AUTH_CLIENT;
				else if (STREQ(*argv, SID_AGENT_NAME))
					*flagp = (u_int)ADM_AUTH_AGENT;
				else {
					(void) err_write(
					    ADMSEC_ERR_BAD_SIDOPTION,
					    *argv);
					return (RET_BAD);
				}
				argv++;
			} else {
				(void) err_write(ADMSEC_ERR_SYN_SIDOPTION);
				return (RET_BAD);
			}
		}
	} else {
		(void) err_write(ADMSEC_ERR_NOSIDENTRY);
		return (RET_BAD);
	}

	/* If not special client or agent identity, process user & group */
	if (! (*flagp & (ADM_AUTH_CLIENT|ADM_AUTH_AGENT))) {
		if (*argv != (char *)NULL) {
			if ((u_int)strlen(*argv) < ADM_AUTH_NAMESIZE)
				strcpy(user, *argv);
			else {
				(void) err_write(ADMSEC_ERR_SIDTOOBIG, *argv);
				return (RET_BAD);
			}
		} else {
			(void) err_write(ADMSEC_ERR_SYN_SIDOPTION);
			return (RET_BAD);
		}
		argv++;
		if (*argv != (char *)NULL) {
			if ((u_int)strlen(*argv) < ADM_AUTH_NAMESIZE)
				strcpy(group, *argv);
			else {
				(void) err_write(ADMSEC_ERR_SIDTOOBIG, *argv);
				return (RET_BAD);
			}
		} else {
			(void) err_write(ADMSEC_ERR_SYN_SIDOPTION);
			return (RET_BAD);
		}
	}

	/* Return the next argument to process */
	if (*argv != (char *)NULL)
		argv++;
	*argvp = argv;

	/* Return success */
	return (RET_SUCCESS);
}

/*
 * ------------------------------------------------------------------------
 * get_flag_from_args (char ***argv, u_int *acl_flag)
 *
 *	Function to retrieve the ACL on/off flag from the command line args.
 *	Returns the ACL flag value.  If no "-on" or "-off" on command line
 *	assumes ACL on and returns success.
 *	Returns a status: 0 if a successful; otherwise, -1
 *
 *	!!!WARNING!!! acl_buff must be acl_size bytes long.
 * ------------------------------------------------------------------------
 */

static int
get_flag_from_args(
	char ***argvp,		/* Address of pointer to argv list */
	u_int *flagp)		/* Pointer to ACL flag value */
{
	char **argv;		/* Local argument list pointer */
	char  *tp;		/* Pointer to string */
	int    stat;		/* Local error status code */

	/* Process the optional on/off ACL flag option */
	stat = 0;
	argv = *argvp;
	*flagp = 0;
	if (*argv != (char *)NULL)
		if ((*argv)[0] == OPT_DELIMITER) {
			tp = &((*argv)[1]);
			if (STREQ(tp, OPT_ON_NAME))
				*flagp = (u_int)0;
			else if (STREQ(tp, OPT_OFF_NAME))
				*flagp = (u_int)ADM_AUTH_ACLOFF;
			else {
				(void) err_write(ADMSEC_ERR_BAD_ACLFLAG,
				    *argv);
				return (RET_BAD);
			}
			argv++;
			*argvp = argv;
		}

	/* Return with status */
	return (stat);
}

/*
 * ------------------------------------------------------------------------
 * get_edit_option (char ***argv, u_int *flagp)
 *
 *	Function to return the edit option flag from the command line
 *	arguments.
 *	Returns a flag with the appropriate internal edit option set.
 *	Returns a status: 0 if a successful; otherwise, -1
 * ------------------------------------------------------------------------
 */

static int
get_edit_option(
	char ***argvp,		/* Address of pointer to argv list */
	u_int *flagp)		/* Pointer to target option flag value */
{
	char **argv;		/* Local argument list pointer */
	char  *tp;		/* Local string pinter */
	int    stat;		/* Local status code */

	/* Process the edit option syntax */
	stat = 0;
	argv = *argvp;
	*flagp = 0;
	if (*argv != (char *)NULL)
		if ((*argv)[0] == OPT_DELIMITER) {
			tp = &((*argv)[1]);
			switch ((*argv)[1]) {
			case OPT_ADD:			/* Add option */
				if ((*argv)[2] != STR_DELIMITER)
					if (STRNE(tp, OPT_ADD_NAME)) {
						stat++;
						break;
					}
				*flagp = ADD_OPTION;
				break;
			case OPT_MODIFY:		/* Modify option */
				if ((*argv)[2] != STR_DELIMITER)
					if (STRNE(tp, OPT_MODIFY_NAME)) {
						stat++;
						break;
					}
				*flagp = MODIFY_OPTION;
				break;
			case OPT_REMOVE:		/* Remove option */
				if ((*argv)[2] != STR_DELIMITER)
					if (STRNE(tp, OPT_REMOVE_NAME)) {
						stat++;
						break;
					}
				*flagp = REMOVE_OPTION;
				break;
			case OPT_EXPUNGE:		/* Expunge option */
				if ((*argv)[2] != STR_DELIMITER)
					if (STRNE(tp, OPT_EXPUNGE_NAME)) {
						stat++;
						break;
					}
				*flagp = EXPUNGE_OPTION;
				break;
			case OPT_ONOFF:			/* On-off option */
				if (STREQ(tp, OPT_OFF_NAME))
					*flagp = OFF_OPTION;
				else if (STREQ(tp, OPT_ON_NAME))
					*flagp = ON_OPTION;
				else
					stat++;
				break;
			default:			/* Bad option */
				stat++;
				break;
			}				/* End of switch */
		} else
			stat++;				/* Bad option */
	else
		stat++;					/* Missing source */
	if (stat != 0) {
		(void) err_write(ADMSEC_ERR_BAD_EDITOPTION, 
		    (*argv == (char *)NULL?"(nil)":*argv));
		return (RET_BAD);
	}

	/* Return next argument */
	if (*argv != (char *)NULL) {
		argv++;
		*argvp = argv;
	}

	/* Return success */
	return (RET_SUCCESS);
}

/*
 * ------------------------------------------------------------------------
 * open_src_file (char *filename, FILE **file_pp)
 *
 *	Function to open the source input file.
 *	Returns a file pointer for user level file I/O.
 *	Returns a status: 0 if a successful; otherwise, -1
 * ------------------------------------------------------------------------
 */

static int
open_src_file(
	char  *filename,	/* Pointer to file name */
	FILE **file_pp)		/* Address of return file pointer value */
{
	FILE  *fp;		/* Local file pointer */

	/* Open the source file for reading */
	errno = 0;
	if ((fp = fopen(filename, "r")) == (FILE *)NULL) {
		(void) err_write(ADMSEC_ERR_SRCOPEN, errno, filename);
		return (RET_BAD);
	}

	/* Return file pointer and success */
	*file_pp = fp;
	return (RET_SUCCESS);
}


/*
 * ------------------------------------------------------------------------
 * get_hdr_from_file (FILE *file_p, char *line_p, u_int *flagp,
 *		char *class_name, char *class_vers, char *method_name);
 *
 *	Function to find the class method entry in the source file.
 *	Reads through the file looking for header lines and tries to
 *	match the class name, class version, and method name.
 *	If a match, returns success (status 0); otherwise returns error
 *	(status -1).
 * ------------------------------------------------------------------------
 */

static int
get_hdr_from_file(
	FILE  *file_p,		/* Source file pointer */
	char  *line_p,		/* Source file line buffer */
	u_int *flagp,		/* Pointer to source option flag */
	char  *class_name,	/* Class name */
	char  *class_vers,	/* Class version */
	char  *method_name)	/* Method name */
{
	char  *tp;		/* Pointer to string */
	char  *errarg;		/* Pointer to error argument string */
	u_int  tlen;		/* Running total length of ACL entries */
	u_int  elen;		/* Length of single ACL entry */
	u_int  count;		/* Running count of ACL entries */
	int    stat;		/* Local error status code */

	/* Check that file is open and ready for reading */
	if (file_p == (FILE *)NULL) {
		(void) err_write (ADMSEC_ERR_NOHDRENTRY);
		return (RET_BAD);
	}

	/* Read file line by line looking for header entry */
	stat = 0;
	while (stat == 0) {
		if ((stat = get_line_from_file(file_p, line_p)) != 0)
			break;
		if (*line_p != CMT_PREFIX)
			continue;
		if ((tp = strtok((line_p + 1), SRC_SEPS)) == (char *)NULL)
			continue;
		if (STREQ(tp, HDR_HEADER))
			break;
	}						/* End of while */

	/* If error finding header line, write error and return */
	if (stat != 0) {
		(void) err_write3(ADMSEC_ERR_SRCFIND, stat, HDR_HEADER);
		return (RET_BAD);
	}

	/* If no error, get class name & method name from header line */
	while (stat == 0) {
		stat = ADMSEC_ERR_BADHDRENTRY;		/* Assume error */

		/* Process class name */
		errarg = HDR_CLASS_NAME;
		if ((tp = strtok((char *)NULL, SRC_SEPS)) == (char *)NULL)
			break;
		if (strncmp(tp, HDR_CLASS_NAME, HDR_CLASS_NAME_SIZE))
			break;
		tp = tp + HDR_CLASS_NAME_SIZE;
		strncpy(class_name, tp, ADM_AUTH_NAMESIZE);
		if (class_name == (char *)NULL)
			break;
		if (strlen(class_name) == 0)
			break;

		/* Process optional class version */
		errarg = HDR_METHOD_NAME;
		if ((tp = strtok((char *)NULL, SRC_SEPS)) == (char *)NULL)
			break;
		if (! (strncmp(tp, HDR_VERSION_NAME, HDR_VERSION_NAME_SIZE))) {
			errarg = HDR_VERSION_NAME;
			tp = tp + HDR_CLASS_NAME_SIZE;
			strncpy(class_vers, tp, ADM_AUTH_NAMESIZE);
			errarg = HDR_METHOD_NAME;
			if ((tp = strtok((char *)NULL, SRC_SEPS)) == (char *)NULL)
				break;
		}

		/* Process special class entry or default entry */
		if (STREQ(tp, HDR_CLASS_ENTRY_NAME)) {
			*flagp = CLASS_OPTION;
			stat = 0;
			break;
		}
		if (STREQ(tp, HDR_DEFAULT_ENTRY_NAME)) {
			*flagp = DEFAULT_OPTION;
			stat = 0;
			break;
		}

		/* Process method name */
		*flagp = METHOD_OPTION;
		if (strncmp(tp, HDR_METHOD_NAME, HDR_METHOD_NAME_SIZE))
			break;
		tp = tp + HDR_METHOD_NAME_SIZE;
		strncpy(method_name, tp, ADM_AUTH_NAMESIZE);
		if (method_name == (char *)NULL)
			break;
		if (strlen(method_name) != 0)
			stat = 0;

		/* Got a valid header */
		if (stat == 0)
			break;
	}						/* End of while */
		
	/* If status zero, clear line buffer; else, some sort of error */
	if (stat == 0)
		*line_p = '\0';
	else
		(void) err_write(ADMSEC_ERR_BADHDRENTRY, errarg);

	/* Return with status */
	return (stat);
}

/*
 * ------------------------------------------------------------------------
 * get_acl_from_file (FILE *file_p, char *line_p, char *acl_buff,
 *		u_int *acl_flag, u_int *acl_size, u_int *acl_number)
 *
 *	Function to retrieve the ACL entries from the source file..
 *	Also looks for an optional ACL flag "-on" or "-off" value.
 *	Returns the ACL flag, if specified, and fills the ACL string
 *	buffer with a concatenated list of string ACL entries separated
 *	by spaces.  Returns the new size of the ACL string buffer and
 *	the number of ACL entries.
 *	Returns a status: 0 if a successful; otherwise, -1
 *
 *	!!! WARNING !!!	acl_buff must be acl_size bytes long.
 * ------------------------------------------------------------------------
 */

static int
get_acl_from_file(
	FILE  *file_p,		/* Source file pointer */
	char  *line_p,		/* Source file line buffer */
	char  *acl_buff,	/* Buffer to contain ACL entries */
	u_int *flagp,		/* Pointer to ACL flag value */
	u_int *size,		/* Pointer to ACL buffer size */
	u_int *num)		/* Pointer to ACL number of entries */
{
	char  *tp;		/* Pointer to string */
	char  *ap;		/* Pointer to ACL buffer string */
	u_int  alen;		/* Running total length of ACL entries */
	u_int  elen;		/* Length of single ACL entry */
	u_int  count;		/* Running count of ACL entries */
	int    stat;		/* Local error status code */

	/* Look for start of ACL information in the file */
	stat = 0;
	while (stat == 0) {
		if (*line_p == CMT_PREFIX) {
			if ((tp = strtok((line_p + 1), SRC_SEPS))
			    != (char *)NULL)
				if (STREQ(tp, ACL_HEADER))
					break;
		}
		if ((stat = get_line_from_file(file_p, line_p)) != 0)
			break;
	}						/* End of while */

	/* If non zero status, return error */
	if (stat != 0) {
		(void) err_write3(ADMSEC_ERR_SRCFIND, stat, ACL_HEADER);
		return (RET_BAD);
	}

	/* If status zero, got ACL header line.  Look for flag status */
	*flagp = 0;
	if ((tp = strtok((char *)NULL, SRC_SEPS)) != (char *)NULL) {
		if (STREQ(tp, ACL_FLAG_OFF))
			*flagp = ADM_AUTH_ACLOFF;
	}

	/* Process ACL entry lines until next line with # prefix */
	ap = acl_buff;
	*ap = STR_DELIMITER;
	alen = 0;
	count = 0;
	stat = 0;
	while (stat == 0) {

		/* Read next line from the file */
		if ((stat = get_line_from_file(file_p, line_p)) != 0) {
			if (stat == -1)
				stat = 0;
			else
				(void) err_write3(ADMSEC_ERR_SRCREAD, stat,
				    ACL_HEADER);
			break;
		}

		/* Check for end of ACL entries */
		if (*line_p == CMT_PREFIX)
			break;

		/* Pull off ACL entries and add to ACL buffer */
		tp = strtok(line_p, SRC_SEPS);
		while (tp != (char *)NULL) {
			elen = (u_int)strlen(tp);
			if ((alen + elen + 1) < ACL_MAXBUFFSIZE) {
				if (count != 0) {
					*ap = TOK_DELIMITER;
					ap++;
				}
				strcpy(ap, tp);
				ap += elen;
				alen += elen + 1;
				count++;
				tp = strtok((char *)NULL, SRC_SEPS);
			} else {
				(void) err_write(ADMSEC_ERR_ACLTOOBIG,
				    ACL_MAXBUFFSIZE);
				stat = RET_BAD;
				break;
			}
		}				/* End of inner while */
	}					/* End of outer while */
	
	/* Return size of ACL's, number of ACL's, and status */
	*size = alen;
	*num = count;
	return (stat);
}

/*
 * ------------------------------------------------------------------------
 * get_auth_from_file (FILE *file_p, char *line_p, char *type,
 *		char *flavors)
 *
 *	Function to return authentication type and flavors from source file.
 *	Returns authentication type name and zero or more flavor names.
 *	Returns a status: 0 if a successful; otherwise, -1
 *
 *	!!! WARNING !!!	type & flavor name buffers must be AUTH_MAXTYPESIZE
 *			and AUTH_MAXFLAVORSIZE, respectively.
 * ------------------------------------------------------------------------
 */

static int
get_auth_from_file(
	FILE  *file_p,		/* Source file pointer */
	char  *line_p,		/* Source file line buffer */
	char  *type,		/* Auth type name buffer */
	char  *flavors)		/* Auth flavor names buffer */
{
	char  *tp;		/* Pointer to string */
	char  *ep;		/* Pointer to entry string */
	char  *fp;		/* Pointer to flavor name string */
	u_int  flen;		/* Running total length of flavor entries */
	u_int  elen;		/* Length of single flavor name */
	u_int  count;		/* Count of auth flavors */
	int    stat;		/* Local error status code */

	/* Look for start of authentication information in the file */
	stat = 0;
	while (stat == 0) {
		if (*line_p == CMT_PREFIX) {
			if ((tp = strtok((line_p + 1), SRC_SEPS))
			    != (char *)NULL)
				if (STREQ(tp, AUTH_HEADER))
					break;
		}
		if ((stat = get_line_from_file(file_p, line_p)) != 0)
			break;
	}						/* End of while */

	/* If non zero status, return error */
	if (stat != 0) {
		(void) err_write3(ADMSEC_ERR_SRCFIND, stat, AUTH_HEADER);
		return (RET_BAD);
	}

	/* Get next line and look for authentication type */
	if ((stat = get_line_from_file(file_p, line_p)) != 0) {
		(void) err_write3(ADMSEC_ERR_SRCREAD, stat, AUTH_HEADER);
		return (RET_BAD);
	}
	if ((ep = strtok(line_p, SRC_SEPS)) == (char *)NULL) {
		(void) err_write(ADMSEC_ERR_BADTYPE, line_p);
		return (RET_BAD);
	}
	tp = ep;
	stat = 0;
	if (*line_p == AUTH_TYPE_PREFIX)
		if (*(tp + 1) != ENT_DELIMITER)
			if (! (strncmp(tp, AUTH_TYPE_NAME, AUTH_TYPE_NAME_SIZE)))
				tp += AUTH_TYPE_NAME_SIZE;
			else
				stat = ADMSEC_ERR_BADTYPE;
		else
			tp++;
	else
		stat = ADMSEC_ERR_BADTYPE;
	if (stat == 0) {
		tp++;
		if ((strlen(tp)) >= (size_t)AUTH_MAXTYPESIZE)
			stat = ADMSEC_ERR_BADTYPE;
		else
			strcpy(type, tp);
	}
	if (stat != 0) {
		(void) err_write(ADMSEC_ERR_BADTYPE, ep);
		return (RET_BAD);
	}

	/* Process authentication flavors until next line with # prefix */
	fp = flavors;
	*fp = STR_DELIMITER;
	flen = 0;
	count = 0;
	stat = 0;
	while (stat == 0) {

		/* Read next line from the file */
		if ((stat = get_line_from_file(file_p, line_p)) != 0) {
			if (stat == -1)
				stat = 0;
			else
				(void) err_write3(ADMSEC_ERR_SRCREAD, stat,
				    AUTH_HEADER);
			break;
		}

		/* Check for end of authentication entries */
		if (*line_p == CMT_PREFIX)
			break;

		/* Pull off flavor entries and add to flavor buffer */
		ep = strtok(line_p, SRC_SEPS);
		while (ep != (char *)NULL) {

			/* Check if this token is a flavor entry */
			tp = ep;
			if (*line_p == AUTH_FLAVOR_PREFIX)
				if (*(tp + 1) != ENT_DELIMITER)
					if (! (strncmp(tp, AUTH_FLAVOR_NAME,
					    AUTH_FLAVOR_NAME_SIZE)))
						tp += AUTH_FLAVOR_NAME_SIZE;
					else
						stat = ADMSEC_ERR_BADFLAVOR;
				else
					tp++;
			else
				stat = ADMSEC_ERR_BADFLAVOR;
			if (*tp++ != ENT_DELIMITER)
				stat = ADMSEC_ERR_BADFLAVOR;

			/* If not a flavor entry, write error and return */
			if (stat != 0) {
				(void) err_write(ADMSEC_ERR_BADFLAVOR, ep);
				break;
			}

			/* Add flavor name to list of names, if room */
			elen = (u_int)strlen(tp);
			if ((flen + elen + 1) < AUTH_MAXFLAVORSIZE) {
				if (count != 0) {
					*fp = TOK_DELIMITER;
					fp++;
				}
				strcpy(fp, tp);
				fp += elen;
				flen += elen + 1;
				count++;
				ep = strtok((char *)NULL, SRC_SEPS);
			} else {
				(void) err_write(ADMSEC_ERR_AUTHTOOBIG,
				    AUTH_MAXFLAVORSIZE);
				stat = RET_BAD;
				break;
			}
		}				/* End of inner while */
	}					/* End of outer while */
	
	return (stat);
}

/*
 * ------------------------------------------------------------------------
 * get_sid_from_file (FILE *file_p, u_int *flagp, char *user, char *group)
 *
 *	Function to return set identity information from source file.
 *	Returns flag indicating special client or agent identity, and
 *	user and group name or identifiers if not client or agent identity.
 *	Returns a status: 0 if a successful; otherwise, -1
 *
 *	!!! WARNING !!!	username and groupname must be ADM_AUTH_NAMESIZE
 *			bytes long.
 * ------------------------------------------------------------------------
 */

static int
get_sid_from_file(
	FILE  *file_p,		/* Source file pointer */
	char  *line_p,		/* Source file line buffer */
	u_int *flagp,		/* Pointer to ACL flag value */
	char  *user,		/* Pointer to user identity buffer */
	char  *group)		/* Pointer to group identity buffer */
{
	char  *tp;		/* Pointer to string */
	char  *ep;		/* Pointer to entry string */
	u_int  elen;		/* Local length variable */
	int    stat;		/* Local error status code */

	/* Look for start of set identity information in the file */
	stat = 0;
	while (stat == 0) {
		if (*line_p == CMT_PREFIX) {
			if ((tp = strtok((line_p + 1), SRC_SEPS))
			    != (char *)NULL)
				if (STREQ(tp, SID_HEADER))
					break;
		}
		if ((stat = get_line_from_file(file_p, line_p)) != 0)
			break;
	}						/* End of while */

	/* If non zero status, return error */
	if (stat != 0) {
		(void) err_write3(ADMSEC_ERR_SRCFIND, stat, SID_HEADER);
		return (RET_BAD);
	}

	/* Get next line and look for set identity user specification */
	if ((stat = get_line_from_file(file_p, line_p)) != 0) {
		(void) err_write3(ADMSEC_ERR_SRCREAD, stat, SID_HEADER);
		return (RET_BAD);
	}
	if ((ep = strtok(line_p, SRC_SEPS)) == (char *)NULL) {
		(void) err_write(ADMSEC_ERR_BADSIDUSER, line_p);
		return (RET_BAD);
	}
	tp = ep;
	stat = ADMSEC_ERR_BADSIDUSER;
	if (*line_p == SID_USER_PREFIX) {
		if (*(tp + 1) != ENT_DELIMITER) {
			if (! (strncmp(tp, SID_USER_NAME, SID_USER_NAME_SIZE)))
				tp += SID_USER_NAME_SIZE;
		} else
			tp++;
		if (*tp++ == ENT_DELIMITER) {
			elen = (u_int)strlen(tp);
			if ((elen > 0) && (elen < ADM_AUTH_NAMESIZE)) {
				strcpy(user, tp);
				*flagp = 0;
				stat = 0;
			}
		}
	} else if (*tp == SID_SPECIAL_PREFIX) {
		if (*(tp + 1) != ENT_DELIMITER) {
			if (! (strncmp(tp, SID_SPECIAL_NAME,
			    SID_SPECIAL_NAME_SIZE)))
				tp += SID_SPECIAL_NAME_SIZE;
		} else
			tp++;
		if (*tp++ == ENT_DELIMITER)
			if (STREQ(tp, SID_CLIENT_NAME)) {
				*flagp = ADM_AUTH_CLIENT;
				stat = 0;
			} else if (STREQ(tp, SID_AGENT_NAME)) {
				*flagp = ADM_AUTH_AGENT;
				stat = 0;
			}
	}

	/* If error, write message and return */
	if (stat != 0) {
		(void) err_write(ADMSEC_ERR_BADSIDUSER, ep);
		return (RET_BAD);
	}

	/* If special client or agent entry, return */
	if (*flagp != 0)
		return (RET_SUCCESS);

	/* For user entry, get next token and look for group entry */
	if ((ep = strtok((char *)NULL, SRC_SEPS)) == (char *)NULL) {
		if ((stat = get_line_from_file(file_p, line_p)) != 0) {
			(void) err_write3(ADMSEC_ERR_SRCREAD, stat,
			    SID_HEADER);
			return (RET_BAD);
		}
		if ((ep = strtok(line_p, SRC_SEPS)) == (char *)NULL) {
			(void) err_write(ADMSEC_ERR_BADSIDUSER, line_p);
			return (RET_BAD);
		}
	}
	tp = ep;
	stat = ADMSEC_ERR_BADSIDGROUP;
	if (*line_p == SID_GROUP_PREFIX) {
		if (*(tp + 1) != ENT_DELIMITER) {
			if (! (strncmp(tp, SID_GROUP_NAME,
			    SID_GROUP_NAME_SIZE)))
				tp += SID_GROUP_NAME_SIZE;
		} else
			tp++;
		if (*tp++ == ENT_DELIMITER) {
			elen = (u_int)strlen(tp);
			if ((elen > 0) && (elen < ADM_AUTH_NAMESIZE)) {
				strcpy(group, tp);
				stat = 0;
			}
		}
	}

	/* If error, write message */
	if (stat != 0)
		(void) err_write(ADMSEC_ERR_BADSIDGROUP, ep);

	/* Return with status */
	return (stat);
}

/*
 * ------------------------------------------------------------------------
 * close_src_file (FILE *file_pp)
 *
 *	Function to close the source input file.
 *	Returns no status.
 * ------------------------------------------------------------------------
 */

static void
close_src_file(
	FILE  *file_p)		/* Source file pointer */
{
	if (file_p != (FILE *)NULL)
		fclose(file_p);
	return;
}

/*
 * ------------------------------------------------------------------------
 * get_line_from_file (FILE *file_p, char *line_p)
 *
 *	Function to read the next line from the source file.
 *	Skips over blank lines.
 *	Returns the line in the specified line buffer.
 *	Returns a status:  0 if a successful
 *			  -1 if EOF
 *			  >0 if read error (returns read error number)
 *
 *	!!! WARNING !!!	acl_buff must be acl_size bytes long.
 * ------------------------------------------------------------------------
 */

static int
get_line_from_file(
	FILE  *file_p,		/* Source file pointer */
	char  *line_p)		/* Source file line buffer */

{
	int  stat;		/* Local status code */

	stat = 0;
	while (stat == 0) {
		(void) clearerr(file_p);
		line_p = fgets(line_p, FILE_MAXLINESIZE, file_p);
		if (line_p == (char *)NULL) {
			if (feof(file_p))
				stat = -1;
			else
				stat = ferror(file_p);
			break;
		}
		if ((strcspn(line_p, SRC_SEPS)) != 0)
			break;
	}						/* End of while */

	/* Return with status */
	return (stat);
}

/*
 * ------------------------------------------------------------------------
 * write_hdr (u_int flag, char *class_name, char *class_vers,
 *		char *method_name)
 *
 *	Function to write security information header.
 *	Returns no status.
 * ------------------------------------------------------------------------
 */

static void
write_hdr(
	u_int  flag,		/* Target class and method flag */
	char  *class_name,	/* Class name */
	char  *class_vers,	/* Class version number */
	char  *method_name)	/* Method name */
{
	char   vers[ADM_AUTH_NAMESIZE+1]; /* Local class version */
	u_int  tflag;		/* Temporary flag */

	/* Make sure we get right entry name */
	tflag = flag;
	if (tflag & ALL_OPTION) {
		if (STREQ(method_name, ADM_AUTH_CLASS_NAME))
			tflag = CLASS_OPTION;
		else if (STREQ(method_name, ADM_AUTH_DEFAULT_NAME))
			tflag = DEFAULT_OPTION;
	}

	/* Set up class version for writing */
	vers[0] = STR_DELIMITER;
	if (class_vers != (char *)NULL)
		if (STRNE(class_vers, "")) {
			strcpy(vers, HDR_VERSION_NAME);
			strcat(vers, class_vers);
		}

	/* Write comment line */
	(void) printf("%s\n", CMT_PREFIX_STRING);

	/* Write header depending on target options */
	if (tflag & CLASS_OPTION) {
		(void) printf("%s %s  %s%s%s  %s\n", CMT_PREFIX_STRING,
		    HDR_HEADER, HDR_CLASS_NAME, class_name, vers,
		    HDR_CLASS_ENTRY_NAME);
	} else if (tflag & DEFAULT_OPTION) {
		(void) printf("%s %s  %s%s%s  %s\n", CMT_PREFIX_STRING,
		    HDR_HEADER, HDR_CLASS_NAME, class_name, vers,
		    HDR_DEFAULT_ENTRY_NAME);
	} else {
		(void) printf("%s %s  %s%s%s  %s%s\n", CMT_PREFIX_STRING,
		    HDR_HEADER, HDR_CLASS_NAME, class_name, vers,
		    HDR_METHOD_NAME, method_name);
	}

	/* Write comment line */
	(void) printf("%s\n", CMT_PREFIX_STRING);

	return;
}

/*
 * ------------------------------------------------------------------------
 * write_acl (u_int acl_flag, char *aclbuff)
 *
 *	Function to write ACL flag and entries to stdout.
 *	Returns no status.
 * ------------------------------------------------------------------------
 */

static void
write_acl(
	u_int  acl_flag,	/* ACL flag */
	char  *acl_buff)	/* ACL entries buffer */
{
	char  *tp;		/* Local string pointer */

	/* Write ACL header line */
	if (acl_flag & ADM_AUTH_ACLOFF)
		printf("\n%s %s %s\n", CMT_PREFIX_STRING, ACL_HEADER,
		    ACL_FLAG_OFF);
	else
		printf("\n%s %s\n", CMT_PREFIX_STRING, ACL_HEADER);

	/* Loop pulling off and printing each ACL entry on a new line */
	tp = strtok(acl_buff, TOK_DELIMITER_STRING);
	while (tp != (char *)NULL) {
		printf("%s\n", tp);
		tp = strtok((char *)NULL, TOK_DELIMITER_STRING);
	}

	return;
}

/*
 * ------------------------------------------------------------------------
 * write_auth (char *type, char *flavors)
 *
 *	Function to write authentication type and flavors to stdout.
 *	Returns no status.
 * ------------------------------------------------------------------------
 */

static void
write_auth(
	char  *type,		/* Authentication type name */
	char  *flavor)		/* Authentication flavor names */
{
	char  *tp;		/* Local string pointer */

	/* Write authentication header line */
	printf("\n%s %s\n", CMT_PREFIX_STRING, AUTH_HEADER);

	/* Print the authentication type */
	printf("%s:%s\n", AUTH_TYPE_NAME, type);

	/* Loop pulling off and printing each flavor name on a new line */
	tp = strtok(flavor, TOK_DELIMITER_STRING);
	while (tp != (char *)NULL) {
		printf("%s:%s\n", AUTH_FLAVOR_NAME, tp);
		tp = strtok((char *)NULL, TOK_DELIMITER_STRING);
	}

	return;
}

/*
 * ------------------------------------------------------------------------
 * write_sid (u_int sid_flag, char *user, char *group)
 *
 *	Function to write method set identities to stdout.
 *	Returns no status.
 * ------------------------------------------------------------------------
 */

static void
write_sid(
	u_int  sid_flag,	/* Set identity flag */
	char  *user,		/* User name or identifier */
	char  *group)		/* Group name or identifier */
{
	char  *tp;		/* Local string pointer */

	/* Write set identity header line */
	printf("\n%s %s\n", CMT_PREFIX_STRING, SID_HEADER);

	/* Write set identity cases */
	if (sid_flag & ADM_AUTH_CLIENT)
		printf("%s:%s\n", SID_SPECIAL_NAME, SID_CLIENT_NAME);
	else if (sid_flag & ADM_AUTH_AGENT)
		printf("%s:%s\n", SID_SPECIAL_NAME, SID_AGENT_NAME);
	else {
		printf("%s:%s\n", SID_USER_NAME, user);
		printf("%s:%s\n", SID_GROUP_NAME, group);
	}

	return;
}

/*
 * ------------------------------------------------------------------------
 * write_skip (void)
 *
 *	Function to write a blank line to stdout.
 *	Returns no status.
 * ------------------------------------------------------------------------
 */

static void
write_skip()
{
	printf("\n");
	return;
}

/*
 * ------------------------------------------------------------------------
 * err_write (u_int code, ...)
 *
 *	Function to write an error message to stderr given error code and
 *	substitutible arguments.
 *	Returns no status.
 * ------------------------------------------------------------------------
 */

static void
err_write(
	u_int  code,		/* Error status code */
	...)			/* Optional substitutible arguments */
{
	va_list vp;		/* Variable argument list */
	char   errbuff[ERR_MAXBUFFSIZE]; /* Local error message buffer */
	char  *tp;		/* Local string pointer */

	/* Get error message format string */
	tp = err_format(code);

	/* Format error message */
	va_start(vp, code);
	vsprintf(errbuff, tp, vp);
	va_end(vp);

	/* Write error to stderr */
	(void) err_write2(code, errbuff);

	return;
}

/*
 * ------------------------------------------------------------------------
 * err_write2 (u_int code, char *message)
 *
 *	Function to write an error message to stderr given error code and
 *	message string.
 *	Returns no status.
 * ------------------------------------------------------------------------
 */

static void
err_write2(
	u_int  code,		/* Error status code */
	char  *message)		/* Error message string */
{

	/* Watch out for null strings */
	if (message == (char *)NULL)
		fprintf(stderr, "ERROR_%s\n", code);
	else
		fprintf(stderr, "%s\n", message);

	return;
}

/*
 * ------------------------------------------------------------------------
 * err_write3 (u_int code, u_int err, char *subinfo)
 *
 *	Function to write a source file read error message to stderr given
 *	error code, read error and type of security information.
 *	Returns no status.
 * ------------------------------------------------------------------------
 */

static void
err_write3(
	u_int  code,		/* Error status code */
	u_int  err,		/* File io read error */
	char  *subinfo)		/* security info type substitute arg */
{
	char   errinfo[16];	/* Read error conversion buffer */

	/* Convert read error code to string and check for EOF */
	if (err == -1)
		strcpy(errinfo, "EOF");
	else
		sprintf(errinfo, "%d", err);
	(void) err_write(code, errinfo, subinfo);

	return;
}

/*
 * ------------------------------------------------------------------------
 * err_domain (void)
 *
 *	Function to set up the I18n message domain for this command.
 *	Uses a precompiler define constant from the make file.
 *	Returns no status.
 * ------------------------------------------------------------------------
 */

static void
err_domain()
{
	char  *domain_name;	/* Local I18n domain name variable */

	/* Use I18n domain name from make file define constant */
#if defined(SYS_TEXT_DOMAIN)
	strcpy(glob_domain, SYS_TEXT_DOMAIN);
#else
	strcpy(glob_domain, I18N_DOMAIN_DFLTNAME);
#endif
	(void) setlocale(LC_ALL, "");
	(void) bindtextdomain(glob_domain, I18N_DOMAIN_PATHNAME);

	return;
}

/*
 * ------------------------------------------------------------------------
 * char *err_format (u_int code)
 *
 *	Function to return an error message format string given error code.
 *	Returns a null string if code does not map to a format string.
 *	Returns no status.
 * ------------------------------------------------------------------------
 */

static char *
err_format(
	u_int  code)		/* Error status code */
{
	char  *sp;		/* Local string pointer */
	char  *tp;		/* Local string pointer */

	/* Use I18n domain name from global variable set up by err_domain */
	if ((code >= ADMSEC_MSGS_BASE) && (code <= ADMSEC_MSGS_LAST)) {
		tp = admsec_msgs[(code - ADMSEC_MSGS_BASE)];
		sp = dgettext(glob_domain, tp);
	} else
		sp = (char *)NULL;

	return (sp);
}
