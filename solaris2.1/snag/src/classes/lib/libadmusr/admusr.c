
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _ADMUSR_C
#define _ADMUSR_C

#pragma	ident	"@(#)admusr.c	1.6	92/07/27 SMI"

/*
 * admusr - USER class exported routines for user account management.
 */

#include <string.h>
#include <malloc.h>
#include <ctype.h>
#include <grp.h>
#include <errno.h>
#include <libintl.h>
#include <netdb.h>
#include <sys/types.h>
#include <rpc/rpc.h>
#include <rpc/key_prot.h>
#include <rpcsvc/nis.h>
#include <admin/adm_fw.h>
#include "cl_user_parms.h"
#include "cl_user_errs.h"
#include "cl_directory_parms.h"
#include "cl_directory_errs.h"
#include "admusr.h"
#include "admusr_impl.h"
#include "admdb.h"
#include "admdb_msgs.h"

/*
 * NIS+ credential types.
 */

#define USR_NIS_LOCAL	"LOCAL"
#define USR_NIS_DES	"DES"

/*
 * Macro for freeing adminstrative framework handles.
 */

#define USR_FREE_HANDLES					\
								\
		adm_args_freeh(inp);				\
		adm_args_freeh(outp);				\
		adm_err_freeh(errp);

/*
 * Macros for returning an error from a user manager routine.
 */

#define USR_SET_ERRORF(code, clean, msg, arg1, arg2)		\
								\
		*err_code = code;				\
		*err_clean = clean;				\
		sprintf(err_msg, msg, arg1, arg2);

#define USR_RETURN_ERRORF(code, clean, msg, arg1, arg2)		\
								\
		USR_SET_ERRORF(code, clean, msg, arg1, arg2);	\
		return(ADM_FAILURE);

#define USR_RETFREE_ERRORF(code, clean, msg, arg1, arg2)	\
								\
		USR_SET_ERRORF(code, clean, msg, arg1, arg2);	\
		USR_FREE_HANDLES;				\
		return(ADM_FAILURE);

#define USR_RETURN_ERROR(code, clean, msg)			\
								\
		*err_code = code;				\
		*err_clean = clean;				\
		strcpy(err_msg, msg);				\
		return(ADM_FAILURE);

/*
 * Macro for conditionally putting arguments into a method input handle.
 */

#define USR_CPUT_ARG(hp, name, vp)					    \
									    \
	      { int _usr_stat;						    \
		if (vp != NULL) {					    \
			_usr_stat = adm_args_puta(hp, name, ADM_STRING,	    \
						strlen(vp), vp);	    \
			if (_usr_stat != ADM_SUCCESS) {			    \
				adm_args_freeh(inp);			    \
				USR_RETURN_ERRORF(USR_ERR_PUTA, ADM_FAILCLEAN, \
					CL_USER_ERRS(USR_ERR_PUTA),	    \
					name, _usr_stat);		    \
			}						    \
		}							    \
	      }

/*
 * Macro to process a return argument.
 */

#define USR_CGET_ARG(hp, name, vp, clean)				\
									\
      { int _usr_stat;							\
	Adm_arg *_usr_argp;						\
	_usr_stat = adm_args_geta(hp, name, ADM_STRING, &_usr_argp);	\
	if (_usr_stat == ADM_SUCCESS) {					\
		if (_usr_argp->valuep != NULL) {			\
			strcpy(vp, _usr_argp->valuep);			\
		}							\
	} else if (_usr_stat != ADM_ERR_NOVALUE) {			\
		USR_RETFREE_ERRORF(USR_ERR_GETA, clean,			\
				CL_USER_ERRS(USR_ERR_GETA), name, _usr_stat); \
	}								\
      }

/*
 * Macro for translating name service code to database class
 * name service mask.
 */

#define USR_DB_NS_MASK(ns_code)					\
								\
	(ulong) (ns_code == USR_NIS_PLUS ? DB_NS_NISPLUS :	\
		(ns_code == USR_UFS      ? DB_NS_UFS :		\
		(ns_code == USR_NIS      ? DB_NS_NIS : 0)))

/*
 * Macro to return a "database" class table pointer.  The macro
 * takes care of allocating the table and re-using it for future
 * requests.
 */

#define USR_AUTO_HOME_CODE	0		/* auto.home */
#define USR_CRED_CODE		1		/* NIS+ cred */
#define USR_GROUP_CODE		2		/* group */
#define USR_MAIL_ALIASES_CODE	3		/* aliases */
#define USR_PASSWD_CODE		4		/* passwd and shadow */

static struct {
	Table *_usr_db_tblp;
	int    _usr_db_tbl;
}
_usr_code2tbl[] = { NULL, DB_AUTO_HOME_TBL,     /* USR_AUTO_HOME_CODE    */
		    NULL, DB_CRED_TBL,		/* USR_CRED_CODE         */
		    NULL, DB_GROUP_TBL,	  	/* USR_GROUP_CODE        */
		    NULL, DB_MAIL_ALIASES_TBL,  /* USR_MAIL_ALIASES_CODE */
		    NULL, DB_PASSWD_TBL };	/* USR_PASSWD_CODE       */

#define USR_DB_TBL(usr_code)						\
									\
		(_usr_code2tbl[usr_code]._usr_db_tblp != NULL ?		\
		    _usr_code2tbl[usr_code]._usr_db_tblp :		\
		    (_usr_code2tbl[usr_code]._usr_db_tblp =		\
			table_of_type(_usr_code2tbl[usr_code]._usr_db_tbl)))

/*
 * Static functions.
 */

static	int	lookup_gid
			(int *err_code, char **err_msg, char **arg1, int *arg2,
			 char *grname, char *gid);

static int	invoke_add_db
			(int *err_code, int *err_clean, char *err_msg,
			 int  ns_code, char *ns, char *domain, char *db_server,
			 char *username, char *gcos, char *epasswd, char *uid,
			 char *gid, char *groups, char *shell, char *min,
			 char *max, char *warn, char *inactive, char *expire,
			 char *home_server, char *home_path, char *home_mode,
			 char *auto_home, char *mail_server, char *cred,
			 char *pubkey, char *seckey, char *eseckey,
			 char *root_update);

static	int	invoke_modify_db
			(int *err_code, int *err_clean, char *err_msg,
			 char *r_uid, char *r_home_server, char *r_home_path,
			 int  ns_code, char *ns, char *domain, char *db_server,
			 char *cusername, char *cuid, char *username,
			 char *gcos, char *passwd, char *epasswd, char *uid,
			 char *gid, char *groups, char *shell, char *min,
			 char *max, char *warn, char *inactive, char *expire,
			 char *home_server, char *home_path, char *auto_home,
			 char *mail_server, char *cred, char *pubkey,
			 char *eseckey, char *root_update);

static	int	invoke_view_db
			(int *err_code, int *err_clean, char *err_msg,
			 int ns_code, char *ns, char *domain, char *db_server,
			 char *cusername, char *cuid, char *view,
			 char *username, char *gcos, char *sp_passwd,
			 char *epasswd, char *uid, char *gid, char *groups,
			 char *shell, char *min, char *max, char *warn,
			 char *inactive, char *expire, char *home_server,
			 char *home_path, char *auto_home, char *mail_server,
			 char *cred);

static	int	invoke_delete_db
			(int *err_code, int *err_clean, char *err_msg,
			 char *username, char *uid, char *mail_server,
			 char *home_server, char *home_path, int ns_code,
			 char *ns, char *domain, char *db_server,
			 char *cusername, char *cuid, char *root_update);

static	int	invoke_home_dir_setup
			(int *err_code, int *err_clean, char *err_msg,
			 int *meth_err, u_int *meth_etype, char *uid, char *gid,
			 char *home_server, char *home_path, char *home_mode,
			 char *skel_path);

static	int	invoke_home_dir_modify
			(int *err_code, int *err_clean, char *err_msg,
			 int *meth_err, u_int *meth_etype, char *home_server,
			 char *home_path, char *uid, char *home_mode);

static	int	invoke_home_dir_removal
			(int *err_code, int *err_clean, char *err_msg,
			 int *meth_err, u_int *meth_etype, char *home_server,
			 char *home_path, char *uid);

static	int	invoke_home_dir_view
			(int *err_code, int *err_clean, char *err_msg,
			 int *meth_err, u_int *meth_etype, char *home_server,
		         char *home_path, char *home_mode);

static	int	invoke_mbox_removal
			(int *err_code, int *err_clean, char *err_msg,
			 int *meth_err, u_int *meth_etype, char *cusername,
			 char *cuid, char *mail_server);

/*
 * LOOKUP_GID:
 *
 *	Lookup the GID of the named group and return the GID as a
 *	a string in the specified buffer.  If the group is already
 *	specified as a GID, the value is returned.
 */

static
int
lookup_gid(
	int *err_code,
	char **err_msg,
	char **arg1,
	int *arg2,
	char *grname,
	char *gid
	)
{
	char *cp;
	struct group *gp;
	boolean_t is_gid;

	/* If entry already specified as a GID, then return that value */

	for (is_gid = B_TRUE, cp = grname; *cp != NULL; cp++) {
		if (!isdigit((int) *cp)) {
			is_gid = B_FALSE;
			break;
		}
	}

	if (is_gid) {
		strcpy(gid, grname);
		return(ADM_SUCCESS);
	}

	/* Convert the group name to a GID */

	gp = getgrnam(grname);
	if (gp == NULL) {
		*err_code = USR_ERR_GRFIND;
		*err_msg = CL_USER_ERRS(*err_code);
		*arg1 = grname;
		*arg2 = errno;
		return(ADM_FAILURE);
	}
	_usr_u2a(gp->gr_gid, -1, gid);

	return(ADM_SUCCESS);
}

/*
 * INVOKE_ADD_DB:
 *
 *	Invoke a method to configure the specified user attributes
 *	in the passwd, shadow, group, auto.home, alias, and cred
 *	files/tables.
 */

static
int
invoke_add_db(
	int	*err_code,
	int	*err_clean,
	char	*err_msg,
	int	 ns_code,
	char	*ns,
	char	*domain,
	char	*db_server,
	char	*username,
	char	*gcos,
	char	*epasswd,
	char	*uid,
	char	*gid,
	char	*groups,
	char	*shell,
	char	*min,
	char	*max,
	char	*warn,
	char	*inactive,
	char	*expire,
	char	*home_server,
	char	*home_path,
	char	*home_mode,
	char	*auto_home,
	char	*mail_server,
	char	*cred,
	char	*pubkey,
	char	*seckey,
	char	*eseckey,
	char	*root_update
	)
{
	char *hpathp;
	int hpath[MAXPATHLEN+1];
	Adm_data *inp = NULL;
	Adm_data *outp = NULL;
	Adm_error *errp = NULL;
	int ocode;
	int oclean;
	char *omsg;
	char obuf[USR_MAX_ERR_SIZE+1];
	int stat;

	/* If adding entries to NIS+, then short-circuit the framework */
	/* for performance. */

	if (ns_code == USR_NIS_PLUS) {
		stat = usr_add_db_entries(&ocode,
					&oclean,
					obuf,
					ns_code,
					ns,
					domain,
					db_server,
					username,
					gcos,
					epasswd,
					uid,
					gid,
					groups,
					shell,
					min,
					max,
					warn,
					inactive,
					expire,
					home_server,
					home_path,
					auto_home,
					mail_server,
					cred,
					pubkey,
					eseckey,
					root_update
					);
		if (stat != ADM_SUCCESS) {
			USR_RETURN_ERROR(ocode, oclean, obuf);
		}
		return(ADM_SUCCESS);
	}

	/* Invoke method to update system database files */

	/* Build argument handle */

	inp = adm_args_newh();
	if (inp == NULL) {
		USR_RETURN_ERRORF(USR_ERR_MALLOC, ADM_FAILCLEAN,
			CL_USER_ERRS(USR_ERR_MALLOC), "db_add_handle", 0);
	}

	USR_CPUT_ARG(inp, USR_NS_PAR, ns);
	USR_CPUT_ARG(inp, USR_DB_SERVER_PAR, db_server);
	USR_CPUT_ARG(inp, USR_USERNAME_PAR, username);
	USR_CPUT_ARG(inp, USR_GCOS_PAR, gcos);
	USR_CPUT_ARG(inp, USR_EPASSWD_PAR, epasswd);
	USR_CPUT_ARG(inp, USR_UID_PAR, uid);
	USR_CPUT_ARG(inp, USR_GID_PAR, gid);
	USR_CPUT_ARG(inp, USR_GROUPS_PAR, groups);
	USR_CPUT_ARG(inp, USR_SHELL_PAR, shell);
	USR_CPUT_ARG(inp, USR_MIN_PAR, min);
	USR_CPUT_ARG(inp, USR_MAX_PAR, max);
	USR_CPUT_ARG(inp, USR_WARN_PAR, warn);
	USR_CPUT_ARG(inp, USR_INACTIVE_PAR, inactive);
	USR_CPUT_ARG(inp, USR_EXPIRE_PAR, expire);
	USR_CPUT_ARG(inp, USR_HOME_SERVER_PAR, home_server);
	USR_CPUT_ARG(inp, USR_HOME_PATH_PAR, home_path);
	USR_CPUT_ARG(inp, USR_AUTO_HOME_PAR, auto_home);
	USR_CPUT_ARG(inp, USR_MAIL_SERVER_PAR, mail_server);
	USR_CPUT_ARG(inp, USR_CRED_PAR, cred);
	USR_CPUT_ARG(inp, USR_PUBLICKEY_PAR, pubkey);
	USR_CPUT_ARG(inp, USR_ESECRETKEY_PAR, eseckey);
	USR_CPUT_ARG(inp, USR_ROOT_UPDATE_PAR, root_update);

	/* Invoke method */

	stat = adm_perf_method(USR_ADD_DB_ENTRIES_MTHD, inp, &outp, &errp,
			ADM_CLASS, USR_CLASS,
			ADM_HOST,
			  (ZSTRCMP(db_server, "") <= 0 ? ADM_LOCALHOST : db_server),
			ADM_ENDOPTS);
	if (stat != ADM_SUCCESS) {
		USR_RETFREE_ERRORF(USR_ERR_DBSETUP, errp->cleanup,
				CL_USER_ERRS(USR_ERR_DBSETUP),
				ZVAL(errp->message), errp->code);
	}
	USR_FREE_HANDLES;

	return(ADM_SUCCESS);
}

/*
 * INVOKE_MODIFY_DB:
 *
 *	Invoke a method to modify the specified user attributes
 *	in the passwd, shadow, group, auto.home, alias, and cred
 *	files/tables.
 */

static
int
invoke_modify_db(
	int	*err_code,
	int	*err_clean,
	char	*err_msg,
	char	*r_uid,
	char	*r_home_server,
	char	*r_home_path,
	int	 ns_code,
	char	*ns,
	char	*domain,
	char	*db_server,
	char	*cusername,
	char	*cuid,
	char	*username,
	char	*gcos,
	char	*passwd,
	char	*epasswd,
	char	*uid,
	char	*gid,
	char	*groups,
	char	*shell,
	char	*min,
	char	*max,
	char	*warn,
	char	*inactive,
	char	*expire,
	char	*home_server,
	char	*home_path,
	char	*auto_home,
	char	*mail_server,
	char	*cred,
	char	*pubkey,
	char	*eseckey,
	char	*root_update
	)
{
	char *hpathp;
	int hpath[MAXPATHLEN+1];
	Adm_data *inp = NULL;
	Adm_data *outp = NULL;
	Adm_error *errp = NULL;
	int ocode;
	int oclean;
	char obuf[USR_MAX_ERR_SIZE+1];
	char *omsg;
	int stat;

	r_uid[0]         = NULL;
	r_home_server[0] = NULL;
	r_home_path[0]   = NULL;

	/* If modifying entries in NIS+, then short-circuit the framework */
	/* for performance. */

	if (ns_code == USR_NIS_PLUS) {
		stat = usr_modify_db_entries(&ocode,
					&oclean,
					obuf,
					r_uid,
					r_home_server,	
					r_home_path,
					ns_code,
					ns,
					domain,
					db_server,
					cusername,
					cuid,
					username,
					gcos,
					epasswd,
					uid,
					gid,
					groups,
					shell,
					min,
					max,
					warn,
					inactive,
					expire,
					home_server,
					home_path,
					auto_home,
					mail_server,
					cred,
					pubkey,
					eseckey,
					root_update
					);
		if (stat != ADM_SUCCESS) {
			USR_RETURN_ERROR(ocode, oclean, obuf);
		}
		return(ADM_SUCCESS);
	}

	/* Invoke method to update system database files */

	/* Build argument handle */

	inp = adm_args_newh();
	if (inp == NULL) {
		USR_RETURN_ERRORF(USR_ERR_MALLOC, ADM_FAILCLEAN,
			CL_USER_ERRS(USR_ERR_MALLOC), "db_modify_handle", 0);
	}

	USR_CPUT_ARG(inp, USR_NS_PAR, ns);
	USR_CPUT_ARG(inp, USR_DB_SERVER_PAR, db_server);
	USR_CPUT_ARG(inp, USR_CURR_USERNAME_PAR, cusername);
	USR_CPUT_ARG(inp, USR_CURR_UID_PAR, cuid);
	USR_CPUT_ARG(inp, USR_USERNAME_PAR, username);
	USR_CPUT_ARG(inp, USR_GCOS_PAR, gcos);
	USR_CPUT_ARG(inp, USR_EPASSWD_PAR, epasswd);
	USR_CPUT_ARG(inp, USR_UID_PAR, uid);
	USR_CPUT_ARG(inp, USR_GID_PAR, gid);
	USR_CPUT_ARG(inp, USR_GROUPS_PAR, groups);
	USR_CPUT_ARG(inp, USR_SHELL_PAR, shell);
	USR_CPUT_ARG(inp, USR_MIN_PAR, min);
	USR_CPUT_ARG(inp, USR_MAX_PAR, max);
	USR_CPUT_ARG(inp, USR_WARN_PAR, warn);
	USR_CPUT_ARG(inp, USR_INACTIVE_PAR, inactive);
	USR_CPUT_ARG(inp, USR_EXPIRE_PAR, expire);
	USR_CPUT_ARG(inp, USR_HOME_SERVER_PAR, home_server);
	USR_CPUT_ARG(inp, USR_HOME_PATH_PAR, home_path);
	USR_CPUT_ARG(inp, USR_AUTO_HOME_PAR, auto_home);
	USR_CPUT_ARG(inp, USR_MAIL_SERVER_PAR, mail_server);
	USR_CPUT_ARG(inp, USR_CRED_PAR, cred);
	USR_CPUT_ARG(inp, USR_PUBLICKEY_PAR, pubkey);
	USR_CPUT_ARG(inp, USR_ESECRETKEY_PAR, eseckey);
	USR_CPUT_ARG(inp, USR_ROOT_UPDATE_PAR, root_update);

	/* Invoke method */

	stat = adm_perf_method(USR_MODIFY_DB_ENTRIES_MTHD, inp, &outp, &errp,
			ADM_CLASS, USR_CLASS,
			ADM_HOST,
			  (ZSTRCMP(db_server, "") <= 0 ? ADM_LOCALHOST : db_server),
			ADM_ENDOPTS);
	if (stat != ADM_SUCCESS) {
		USR_RETFREE_ERRORF(USR_ERR_DBMODIFY, errp->cleanup,
				CL_USER_ERRS(USR_ERR_DBMODIFY),
				ZVAL(errp->message), errp->code);
	}

	/* Retrieve output */

	if ((adm_args_htype(outp) & ADM_FORMATTED) != 0) {
		USR_CGET_ARG(outp, USR_UID_PAR, r_uid,
			     ADM_FAILDIRTY);
		USR_CGET_ARG(outp, USR_HOME_SERVER_PAR, r_home_server,
			     ADM_FAILDIRTY);
		USR_CGET_ARG(outp, USR_HOME_PATH_PAR, r_home_path,
			     ADM_FAILDIRTY);
	}
	USR_FREE_HANDLES;

	return(ADM_SUCCESS);
}

/*
 * INVOKE_VIEW_DB:
 *
 *	Invoke a method to retrieve the attributes of the specified
 *	user account from the passwd, shadow, group, auto.home, alias,
 *	and cred files/tables.
 */

static
int
invoke_view_db(
	int	 *err_code,
	int	 *err_clean,
	char	 *err_msg,
	int	  ns_code,
	char	 *ns,
	char	 *domain,
	char	 *db_server,
	char	 *cusername,
	char	 *cuid,
	char	 *view,
	char	 *username,
	char	 *gcos,
	char	 *sp_passwd,
	char	 *epasswd,
	char	 *uid,
	char	 *gid,
	char	 *groups,
	char	 *shell,
	char	 *min,
	char	 *max,
	char	 *warn,
	char	 *inactive,
	char	 *expire,
	char	 *home_server,
	char	 *home_path,
	char	 *auto_home,
	char	 *mail_server,
	char	 *cred
	)
{
	Adm_data *inp = NULL;
	Adm_data *outp = NULL;
	Adm_error *errp = NULL;
	int ocode;
	int oclean;
	char obuf[USR_MAX_ERR_SIZE+1];
	char *omsg;
	int stat;

	/* If retrieving entries from NIS+, then short-circuit the framework */
	/* for performance. */

	if (ns_code == USR_NIS_PLUS) {
		stat = usr_view_db_entries(&ocode,
					&oclean,
					obuf,
					ns_code,
					ns,
					domain,
					db_server,
					cusername,
					cuid,
					view,
					username,
					gcos,
					sp_passwd,
					epasswd,
					uid,
					gid,
					groups,
					shell,
					min,
					max,
					warn,
					inactive,
					expire,
					home_server,
					home_path,
					auto_home,
					mail_server,
					cred
					);
		if (stat != ADM_SUCCESS) {
			USR_RETURN_ERROR(ocode, oclean, obuf);
		}
		return(ADM_SUCCESS);
	}

	/* Invoke method to read system database files */

	/* Build argument handle */

	inp = adm_args_newh();
	if (inp == NULL) {
		USR_RETURN_ERRORF(USR_ERR_MALLOC, ADM_FAILCLEAN,
			CL_USER_ERRS(USR_ERR_MALLOC), "db_view_handle", 0);
	}

	USR_CPUT_ARG(inp, USR_NS_PAR, ns);
	USR_CPUT_ARG(inp, USR_DB_SERVER_PAR, db_server);
	USR_CPUT_ARG(inp, USR_CURR_USERNAME_PAR, cusername);
	USR_CPUT_ARG(inp, USR_CURR_UID_PAR, cuid);
	USR_CPUT_ARG(inp, USR_VIEW_PAR, view);

	/* Invoke method */

	stat = adm_perf_method(USR_VIEW_DB_ENTRIES_MTHD, inp, &outp, &errp,
			ADM_CLASS, USR_CLASS,
			ADM_HOST,
			  (ZSTRCMP(db_server, "") <= 0 ? ADM_LOCALHOST : db_server),
			ADM_ENDOPTS);
	if (stat != ADM_SUCCESS) {
		USR_RETFREE_ERRORF(USR_ERR_DBVIEW, ADM_FAILCLEAN,
				CL_USER_ERRS(USR_ERR_DBVIEW),
				ZVAL(errp->message), errp->code);
	}

	/* Retrieve output */

	if ((adm_args_htype(outp) & ADM_FORMATTED) != 0) {
		USR_CGET_ARG(outp, USR_USERNAME_PAR, username, ADM_FAILCLEAN);
		USR_CGET_ARG(outp, USR_GCOS_PAR, gcos, ADM_FAILCLEAN);
		USR_CGET_ARG(outp, USR_SPECIAL_PASSWD_PAR, sp_passwd,
			ADM_FAILCLEAN);
		USR_CGET_ARG(outp, USR_EPASSWD_PAR, epasswd, ADM_FAILCLEAN);
		USR_CGET_ARG(outp, USR_UID_PAR, uid, ADM_FAILCLEAN);
		USR_CGET_ARG(outp, USR_GID_PAR, gid, ADM_FAILCLEAN);
		USR_CGET_ARG(outp, USR_GROUPS_PAR, groups, ADM_FAILCLEAN);
		USR_CGET_ARG(outp, USR_SHELL_PAR, shell, ADM_FAILCLEAN);
		USR_CGET_ARG(outp, USR_MIN_PAR, min, ADM_FAILCLEAN);
		USR_CGET_ARG(outp, USR_MAX_PAR, max, ADM_FAILCLEAN);
		USR_CGET_ARG(outp, USR_WARN_PAR, warn, ADM_FAILCLEAN);
		USR_CGET_ARG(outp, USR_INACTIVE_PAR, inactive, ADM_FAILCLEAN);
		USR_CGET_ARG(outp, USR_EXPIRE_PAR, expire, ADM_FAILCLEAN);
		USR_CGET_ARG(outp, USR_HOME_SERVER_PAR, home_server,
			ADM_FAILCLEAN);
		USR_CGET_ARG(outp, USR_HOME_PATH_PAR, home_path, ADM_FAILCLEAN);
		USR_CGET_ARG(outp, USR_AUTO_HOME_PAR, auto_home, ADM_FAILCLEAN);
		USR_CGET_ARG(outp, USR_MAIL_SERVER_PAR, mail_server,
			ADM_FAILCLEAN);
		USR_CGET_ARG(outp, USR_CRED_PAR, cred, ADM_FAILCLEAN);
	}
	USR_FREE_HANDLES;

	return(ADM_SUCCESS);
}

/*
 * INVOKE_DELETE_DB:
 *
 *	Invoke a method to delete the attributes for the specified
 *	user from the passwd, shadow, group, auto.home, alias, and
 *	cred files/tables.
 */

static
int
invoke_delete_db(
	int	 *err_code,
	int	 *err_clean,
	char	 *err_msg,
	char	 *username,
	char	 *uid,
	char	 *mail_server,
	char	 *home_server,
	char	 *home_path,
	int	  ns_code,
	char	 *ns,
	char	 *domain,
	char	 *db_server,
	char	 *cusername,
	char	 *cuid,
	char	 *root_update
	)
{
	Adm_data *inp = NULL;
	Adm_data *outp = NULL;
	Adm_error *errp = NULL;
	int ocode;
	int oclean;
	char obuf[USR_MAX_ERR_SIZE+1];
	char *omsg;
	int stat;

	username[0]    = NULL;
	uid[0]         = NULL;
	home_server[0] = NULL;
	home_path[0]   = NULL;
	mail_server[0] = NULL;

	/* If deleting entries from NIS+, then short-circuit the framework */
	/* for performance. */

	if (ns_code == USR_NIS_PLUS) {
		stat = usr_delete_db_entries(&ocode,
					&oclean,
					obuf,
					username,
					uid,
					mail_server,
					home_server,
					home_path,
					ALL_OP,
					ns_code,
					ns,
					domain,
					db_server,
					cusername,
					cuid,
					root_update
					);
		if (stat != ADM_SUCCESS) {
			USR_RETURN_ERROR(ocode, oclean, obuf);
		}
		return(ADM_SUCCESS);
	}

	/* Invoke method to update system database files */

	/* Build argument handle */

	inp = adm_args_newh();
	if (inp == NULL) {
		USR_RETURN_ERRORF(USR_ERR_MALLOC, ADM_FAILCLEAN,
			CL_USER_ERRS(USR_ERR_MALLOC), "db_delete_handle", 0);
	}

	USR_CPUT_ARG(inp, USR_NS_PAR, ns);
	USR_CPUT_ARG(inp, USR_DB_SERVER_PAR, db_server);
	USR_CPUT_ARG(inp, USR_CURR_USERNAME_PAR, cusername);
	USR_CPUT_ARG(inp, USR_CURR_UID_PAR, cuid);
	USR_CPUT_ARG(inp, USR_ROOT_UPDATE_PAR, root_update);

	/* Invoke method */

	stat = adm_perf_method(USR_DELETE_DB_ENTRIES_MTHD, inp, &outp, &errp,
			ADM_CLASS, USR_CLASS,
			ADM_HOST,
			  (ZSTRCMP(db_server, "") <= 0 ? ADM_LOCALHOST : db_server),
			ADM_ENDOPTS);
	if (stat != ADM_SUCCESS) {
		USR_RETFREE_ERRORF(USR_ERR_DBREM, errp->cleanup,
				CL_USER_ERRS(USR_ERR_DBREM),
				ZVAL(errp->message), errp->code);
	}

	/* Retrieve output */

	if ((adm_args_htype(outp) & ADM_FORMATTED) != 0) {
		USR_CGET_ARG(outp, USR_USERNAME_PAR, username,
			     ADM_FAILDIRTY);
		USR_CGET_ARG(outp, USR_UID_PAR, uid,
			     ADM_FAILDIRTY);
		USR_CGET_ARG(outp, USR_HOME_SERVER_PAR, home_server,
			     ADM_FAILDIRTY);
		USR_CGET_ARG(outp, USR_HOME_PATH_PAR, home_path,
			     ADM_FAILDIRTY);
		USR_CGET_ARG(outp, USR_MAIL_SERVER_PAR, mail_server,
			     ADM_FAILDIRTY);
	}
	USR_FREE_HANDLES;

	return(ADM_SUCCESS);
}

/*
 * INVOKE_HOME_DIR_SETUP:
 *
 *	Invoke a method to create the new user's home directory.
 */

static
int
invoke_home_dir_setup(
	int  *err_code,
	int  *err_clean,
	char *err_msg,
	int  *meth_err,
	u_int *meth_etype,
	char *uid,
	char *gid,
	char *home_server,
	char *home_path,
	char *home_mode,
	char *skel_path
	)
{
	Adm_data *inp = NULL;
	Adm_data *outp = NULL;
	Adm_error *errp = NULL;
	int stat;

	/* Build argument handle */

	inp = adm_args_newh();
	if (inp == NULL) {
		USR_RETURN_ERRORF(USR_ERR_MALLOC, ADM_FAILCLEAN,
			CL_USER_ERRS(USR_ERR_MALLOC), "home_setup_handle", 0);
	}

	USR_CPUT_ARG(inp, DIR_PATH_PAR, home_path);
	USR_CPUT_ARG(inp, DIR_MODE_PAR, home_mode);
	USR_CPUT_ARG(inp, DIR_UID_PAR, uid);
	USR_CPUT_ARG(inp, DIR_GID_PAR, gid);
	USR_CPUT_ARG(inp, DIR_COPYPATH_PAR, skel_path);

	/* Invoke method */

	stat = adm_perf_method(DIR_CREATE_MTHD, inp, &outp, &errp,
			ADM_CLASS, DIR_CLASS,
			ADM_HOST,
			  (ZSTRCMP(home_server, "") <= 0 ? ADM_LOCALHOST :
							   home_server),
			ADM_ENDOPTS);
	if (stat != ADM_SUCCESS) {
		*meth_err = errp->code;
		*meth_etype = errp->type;
		USR_RETFREE_ERRORF(USR_ERR_HDSETUP, errp->cleanup,
				CL_USER_ERRS(USR_ERR_HDSETUP),
				ZVAL(errp->message), errp->code);
	}
	USR_FREE_HANDLES;

	return(ADM_SUCCESS);
}

/*
 * INVOKE_HOME_DIR_MODIFY:
 *
 *	Invoke a method to modify the permissions on a user's
 *	home directory.
 */

static
int
invoke_home_dir_modify(
	int  *err_code,
	int  *err_clean,
	char *err_msg,
	int  *meth_err,
	u_int *meth_etype,
	char *home_server,
	char *home_path,
	char *uid,
	char *home_mode
	)
{
	Adm_data *inp = NULL;
	Adm_data *outp = NULL;
	Adm_error *errp = NULL;
	int stat;

	/* Build argument handle */

	inp = adm_args_newh();
	if (inp == NULL) {
		USR_RETURN_ERRORF(USR_ERR_MALLOC, ADM_FAILCLEAN,
			CL_USER_ERRS(USR_ERR_MALLOC), "home_modify_handle", 0);
	}

	USR_CPUT_ARG(inp, DIR_PATH_PAR, home_path);
	USR_CPUT_ARG(inp, DIR_MODE_PAR, home_mode);
	USR_CPUT_ARG(inp, DIR_UID_PAR,  uid);

	/* Invoke method */

	stat = adm_perf_method(DIR_MODIFY_MTHD, inp, &outp, &errp,
			ADM_CLASS, DIR_CLASS,
			ADM_HOST,
			  (ZSTRCMP(home_server, "") <= 0 ? ADM_LOCALHOST :
							   home_server),
			ADM_ENDOPTS);
	if (stat != ADM_SUCCESS) {
		*meth_err = errp->code;
		*meth_etype = errp->type;
		USR_RETFREE_ERRORF(USR_ERR_HDMODIFY, errp->cleanup,
				CL_USER_ERRS(USR_ERR_HDMODIFY),
				ZVAL(errp->message), errp->code);
	}
	USR_FREE_HANDLES;

	return(ADM_SUCCESS);
}

/*
 * INVOKE_HOME_DIR_REMOVAL:
 *
 *	Invoke a method to delete a user's home directory.
 */

static
int
invoke_home_dir_removal(
	int  *err_code,
	int  *err_clean,
	char *err_msg,
	int  *meth_err,
	u_int *meth_etype,
	char *home_server,
	char *home_path,
	char *uid
	)
{
	Adm_data *inp = NULL;
	Adm_data *outp = NULL;
	Adm_error *errp = NULL;
	int stat;

	/* Build argument handle */

	inp = adm_args_newh();
	if (inp == NULL) {
		USR_RETURN_ERRORF(USR_ERR_MALLOC, ADM_FAILCLEAN,
			CL_USER_ERRS(USR_ERR_MALLOC), "home_delete_handle", 0);
	}

	USR_CPUT_ARG(inp, DIR_PATH_PAR, home_path);
	USR_CPUT_ARG(inp, DIR_UID_PAR,  uid);

	/* Invoke method */

	stat = adm_perf_method(DIR_REMOVE_MTHD, inp, &outp, &errp,
			ADM_CLASS, DIR_CLASS,
			ADM_HOST,
			  (ZSTRCMP(home_server, "") <= 0 ? ADM_LOCALHOST :
							   home_server),
			ADM_ENDOPTS);
	if (stat != ADM_SUCCESS) {
		*meth_err = errp->code;
		*meth_etype = errp->type;
		USR_RETFREE_ERRORF(USR_ERR_HDREM, errp->cleanup,
				CL_USER_ERRS(USR_ERR_HDREM),
				ZVAL(errp->message), errp->code);
	}
	USR_FREE_HANDLES;

	return(ADM_SUCCESS);
}

/*
 * INVOKE_HOME_DIR_VIEW:
 *
 *	Invoke a method to determine the permissions set on a user's
 *	home directory.  The perissions set on the home directory are
 *	returned at the specified address.
 */

static
int
invoke_home_dir_view(
	int  *err_code,
	int  *err_clean,
	char *err_msg,
	int  *meth_err,
	u_int *meth_etype,
	char *home_server,
	char *home_path,
	char *home_mode
	)
{
	Adm_data *inp = NULL;
	Adm_data *outp = NULL;
	Adm_error *errp = NULL;
	int stat;

	/* Build argument handle */

	inp = adm_args_newh();
	if (inp == NULL) {
		USR_RETURN_ERRORF(USR_ERR_MALLOC, ADM_FAILCLEAN,
			CL_USER_ERRS(USR_ERR_MALLOC), "home_view_handle", 0);
	}

	USR_CPUT_ARG(inp, DIR_PATH_PAR, home_path);

	/* Invoke method */

	stat = adm_perf_method(DIR_VIEW_MTHD, inp, &outp, &errp,
			ADM_CLASS, DIR_CLASS,
			ADM_HOST,
			  (ZSTRCMP(home_server, "") <= 0 ? ADM_LOCALHOST :
							   home_server),
			ADM_ENDOPTS);
	if (stat != ADM_SUCCESS) {
		*meth_err = errp->code;
		*meth_etype = errp->type;
		USR_RETFREE_ERRORF(USR_ERR_HDVIEW, errp->cleanup,
				CL_USER_ERRS(USR_ERR_HDVIEW),
				ZVAL(errp->message), errp->code);
	}

	USR_CGET_ARG(outp, DIR_MODE_PAR, home_mode, ADM_FAILCLEAN);
	USR_FREE_HANDLES;

	return(ADM_SUCCESS);
}

/*
 * INVOKE_MBOX_REMOVAL:
 *
 *	Invoke a method to delete a user's mail box.
 */

static
int
invoke_mbox_removal(
	int  *err_code,
	int  *err_clean,
	char *err_msg,
	int  *meth_err,
	u_int *meth_etype,
	char *cusername,
	char *cuid,
	char *mail_server
	)
{
	Adm_data *inp = NULL;
	Adm_data *outp = NULL;
	Adm_error *errp = NULL;
	char mbox_path[MAXPATHLEN+1];
	int stat;

	/* Build argument handle */

	inp = adm_args_newh();
	if (inp == NULL) {
		USR_RETURN_ERRORF(USR_ERR_MALLOC, ADM_FAILCLEAN,
			CL_USER_ERRS(USR_ERR_MALLOC), "mbox_delete_handle", 0);
	}

	strcpy(mbox_path, USR_MBOX_PREFIX);
	strcpy(mbox_path + sizeof(USR_MBOX_PREFIX) - 1, cusername);

	USR_CPUT_ARG(inp, DIR_PATH_PAR, mbox_path);
	USR_CPUT_ARG(inp, DIR_UID_PAR,  cuid);

	/* Invoke method */

	stat = adm_perf_method(DIR_REMOVE_MTHD, inp, &outp, &errp,
			ADM_CLASS, DIR_CLASS,
			ADM_HOST,
			  (ZSTRCMP(mail_server, "") <= 0 ? ADM_LOCALHOST :
							   mail_server),
			ADM_ENDOPTS);
	if (stat != ADM_SUCCESS) {
		*meth_err = errp->code;
		*meth_etype = errp->type;
		USR_RETFREE_ERRORF(USR_ERR_MBOXREM, errp->cleanup,
				CL_USER_ERRS(USR_ERR_MBOXREM),
				ZVAL(errp->message), errp->code);
	}
	USR_FREE_HANDLES;

	return(ADM_SUCCESS);
}

/*
 * USR_ADD_DB_ENTRIES:
 *
 *	Set up the appropriate entries for a new user in the
 *	passwd/shadow, group, auto.home, alias, and cred tables
 *	or files.  The location where the entries are set up is
 *	controlled by the ns, domain, and db_server parameters.
 *	Only parameters that are non-NULL (pointers) are configured
 *	by this routine.
 *
 *	ADM_SUCCESS is returned if the operation is successful.  If not
 *	successful, ADM_FAILURE is returned along with an appropriate
 *	error code, message, and failure cleanliness status.
 */

int
usr_add_db_entries(
	int	*err_code,
	int	*err_clean,
	char	*err_msg,
	int	 ns_code,
	char	*ns,
	char	*domain,
	char	*db_server,
	char	*username,
	char	*gcos,
	char	*epasswd,
	char	*uid,
	char	*gid,
	char	*groups,
	char	*shell,
	char	*min,
	char	*max,
	char	*warn,
	char	*inactive,
	char	*expire,
	char	*home_server,
	char	*home_path,
	char	*auto_home,
	char	*mail_server,
	char	*cred,
	char	*pubkey,
	char	*eseckey,
	char	*root_update
	)
{
	char *hpathp;
	char hpath[MAXPATHLEN+1];
	char rgid[64];
	char *rgidp;
	char alias[MAXPATHLEN];
	char cname[NIS_MAXNAMELEN+1];
	char netname[MAXNETNAMELEN+1];
	char gidlist[NIS_MAXATTRVAL+1];
	char auto_entry[MAXHOSTNAMELEN+MAXPATHLEN+2];
	char expire_days[ADM_MAXINTLEN+1];
	char last_change[ADM_MAXINTLEN+1];
	char *autop;
	char *aliasp;
	char *cnamep;
	char *gidlistp;
	char *atype;
	char *netnamep;
	char *expirep;
	char *lastchgp;
	int ecode;
	int eclean;
	char *emsg;
	char *arg1;
	int arg2;
	int ocode;
	char *omsg;
	char obuf[USR_MAX_ERR_SIZE];
	int oclean;
	int stat;
	int stat2;
	Db_error *dbp;
	char *sp;
	int i;

	int undo_ops = 0;

	gidlist[0] = NULL;

	/* If adding root account, make sure that they really want to do it */

	if (USR_IS_ROOT(username, uid) &&
	    (ZSTRCMP(root_update, USR_VAL_YES) != 0)) {
		USR_RETURN_ERRORF(USR_ERR_ROOTUPDATE, ADM_FAILCLEAN,
				CL_USER_ERRS(USR_ERR_ROOTUPDATE),
				USR_ROOT_UPDATE_PAR, 0);
	}

	/* Determine home directory mount point (if any) */

	if (ZSTRCMP(home_path, USR_VAL_NONE) > 0) {
		if (ZSTRCMP(auto_home, USR_VAL_YES) == 0) {
			strcpy(hpath, USR_DEF_AUTO_PREFIX);
			strcpy(hpath + sizeof(USR_DEF_AUTO_PREFIX) - 1, username);
			hpathp = hpath;
		} else {
			hpathp = home_path;
		}
	} else {
		hpathp = NULL;
	}

	/* Lookup the primary group ID */

	if (gid != NULL) {
		stat = lookup_gid(&ecode, &emsg, &arg1, &arg2, gid, rgid);
		if (stat != ADM_SUCCESS) {
			USR_RETURN_ERRORF(ecode, ADM_FAILCLEAN, emsg,
				         arg1, arg2);
		}
		rgidp = rgid;
		strcpy(gidlist, rgidp);
	} else {
		rgidp = NULL;

	}
	/* Set up the passwd/shadow entry */

	if ((expire != NULL) &&
	    (strcmp(expire, USR_VAL_NONE) != 0)) {
		stat = _usr_date2days(&arg2, expire, expire_days);
		if (stat == -1) {
			USR_RETURN_ERRORF(USR_ERR_CONVDATE, ADM_FAILCLEAN,
					  CL_USER_ERRS(USR_ERR_CONVDATE),
				          ZVAL(strerror(arg2)), arg2);
		}
		expirep = expire_days;
	} else {
		expirep = expire;
	}

	stat = _usr_todaydays(&arg2, last_change);
	if (stat != ADM_SUCCESS) {
		USR_RETURN_ERRORF(USR_ERR_CONVTODAY, ADM_FAILCLEAN,
					  CL_USER_ERRS(USR_ERR_CONVTODAY),
				          ZVAL(strerror(arg2)), arg2);
	}
	lastchgp = last_change;

	if ((username != NULL) && (uid != NULL)) {
		stat = set_table_entry(USR_DB_NS_MASK(ns_code),
					db_server,
					domain,
					DB_ADD,
					&dbp,
					USR_DB_TBL(USR_PASSWD_CODE),
					username,
					uid,
					&username,
					&epasswd,
					&uid,
					&rgidp,
					&gcos,
					&hpathp,
					&shell,
					&lastchgp,
					&min,
					&max,
					&warn,
					&inactive,
					&expirep,
					NULL
					);
		if (stat < 0 ) {
			USR_RETURN_ERRORF(USR_ERR_ADDPASSWD, dbp->dirty,
				CL_USER_ERRS(USR_ERR_ADDPASSWD),
				ZVAL(dbp->msg), dbp->errno);
		}
		undo_ops |= PASSWD_OP;
	}

	/* Set up the groups entry */

	if (ZSTRCMP(groups, "") > 0) {
		if ((i = strlen(gidlist)) > 0) {
			i++;
		}
		sp = strdup(groups);
		if (sp == NULL) {
			stat2 = usr_delete_db_entries(&ocode,
						&oclean,
						obuf,
						NULL,
						NULL,
						NULL,
						NULL,
						NULL,
						undo_ops,
						ns_code,
						ns,
						domain,
						db_server,
						username,
						uid,
						root_update
						);
			eclean = (stat2 == ADM_SUCCESS ? ADM_FAILCLEAN :
							 ADM_FAILDIRTY);
			USR_RETURN_ERRORF(USR_ERR_MALLOC, eclean,
			    CL_USER_ERRS(USR_ERR_MALLOC), "db_add_groups", 0);
		}
		USR_SPACE_SEP(sp);
		stat = set_user_groups(USR_DB_NS_MASK(ns_code),
					domain,
					&dbp,
					username,
					sp,
					&gidlist[i]
					);
		free(sp);
		if (stat < 0 ) {
			if (dbp->dirty == ADM_FAILCLEAN) {
				stat2 = usr_delete_db_entries(&ocode,
							&oclean,
							obuf,
							NULL,
							NULL,
							NULL,
							NULL,
							NULL,
							undo_ops,
							ns_code,
							ns,
							domain,
							db_server,
							username,
							uid,
							root_update
							);
				eclean = (stat2 == ADM_SUCCESS ? ADM_FAILCLEAN :
								 ADM_FAILDIRTY);
			} else {
				eclean = ADM_FAILDIRTY;
			}
			USR_RETURN_ERRORF(USR_ERR_ADDGROUP, eclean,
				CL_USER_ERRS(USR_ERR_ADDGROUP),
				ZVAL(dbp->msg), dbp->errno);
		}
		if ((gidlist[i] != NULL) && (i > 0)) {
			gidlist[i - 1] = *USR_SPACE;
		}
		undo_ops |= GROUP_OP;
	}

	/* Set up the auto.home entry */

	if ((ZSTRCMP(auto_home, USR_VAL_YES) == 0) &&
	    (ZSTRCMP(home_path, USR_VAL_NONE) > 0)) {
		sprintf(auto_entry, USR_AUTO_FMT, home_server, home_path);
		autop = auto_entry;
		stat = set_table_entry(USR_DB_NS_MASK(ns_code),
					db_server,
					domain,
					DB_ADD,
					&dbp,
					USR_DB_TBL(USR_AUTO_HOME_CODE),
					username,
					&username,
					&autop
					);
		if (stat < 0 ) {
			if (dbp->dirty == ADM_FAILCLEAN) {
				stat2 = usr_delete_db_entries(&ocode,
							&oclean,
							obuf,
							NULL,
							NULL,
							NULL,
							NULL,
							NULL,
							undo_ops,
							ns_code,
							ns,
							domain,
							db_server,
							username,
							uid,
							root_update
							);
				eclean = (stat2 == ADM_SUCCESS ? ADM_FAILCLEAN :
								 ADM_FAILDIRTY);
			} else {
				eclean = ADM_FAILDIRTY;
			}
			USR_RETURN_ERRORF(USR_ERR_ADDAUTOHOME, eclean,
				CL_USER_ERRS(USR_ERR_ADDAUTOHOME),
				ZVAL(dbp->msg), dbp->errno);
		}
		undo_ops |= AUTOHOME_OP;
	}

	/* Set up the new user's mail alias */

	if (ZSTRCMP(mail_server, "") > 0) {
		sprintf(alias, USR_ALIAS_FMT, username, mail_server);
		aliasp = alias;
		stat = set_table_entry(USR_DB_NS_MASK(ns_code),
					db_server,
					domain,
					DB_ADD,
					&dbp,
					USR_DB_TBL(USR_MAIL_ALIASES_CODE),
					username,
					&username,
					&aliasp,
					NULL,
					NULL
					);
		if (stat < 0 ) {
			if (dbp->dirty == ADM_FAILCLEAN) {
				stat2 = usr_delete_db_entries(&ocode,
							&oclean,
							obuf,
							NULL,
							NULL,
							NULL,
							NULL,
							NULL,
							undo_ops,
							ns_code,
							ns,
							domain,
							db_server,
							username,
							uid,
							root_update
							);
				eclean = (stat2 == ADM_SUCCESS ? ADM_FAILCLEAN :
								 ADM_FAILDIRTY);
			} else {
				eclean = ADM_FAILDIRTY;
			}
			USR_RETURN_ERRORF(USR_ERR_ADDALIAS, eclean,
				CL_USER_ERRS(USR_ERR_ADDALIAS),
				ZVAL(dbp->msg), dbp->errno);
		}
		undo_ops |= ALIAS_OP;
	}

	/* Set up LOCAL cred table entry */

	if ((ns_code == USR_NIS_PLUS) &&
	    (ZSTRCMP(cred, USR_VAL_YES) == 0)) {
		stat = _usr_gen_cred(&ecode,
				cname,
				netname,
				username,
				uid,
				domain
				);
		if (stat != ADM_SUCCESS) {
			stat2 = usr_delete_db_entries(&ocode,
						&oclean,
						obuf,
						NULL,
						NULL,
						NULL,
						NULL,
						NULL,
						undo_ops,
						ns_code,
						ns,
						domain,
						db_server,
						username,
						uid,
						root_update
						);
			eclean = (stat2 == ADM_SUCCESS ? ADM_FAILCLEAN :
							 ADM_FAILDIRTY);
			USR_RETURN_ERRORF(USR_ERR_GENCRED, eclean,
				CL_USER_ERRS(USR_ERR_GENCRED), NULL, ecode);
		}
		atype = USR_NIS_LOCAL;
		cnamep = cname;
		gidlistp = gidlist;
		USR_COMMA_SEP(gidlist);
		stat = set_table_entry(USR_DB_NS_MASK(ns_code),
					db_server,
					domain,
					DB_ADD,
					&dbp,
					USR_DB_TBL(USR_CRED_CODE),
					cname,
					USR_NIS_LOCAL,
					uid,
					&cnamep,
					&atype,
					&uid,
				        &gidlistp,
					NULL
					);
		if (stat < 0 ) {
			if (dbp->dirty == ADM_FAILCLEAN) {
				stat2 = usr_delete_db_entries(&ocode,
							&oclean,
							obuf,
							NULL,
							NULL,
							NULL,
							NULL,
							NULL,
							undo_ops,
							ns_code,
							ns,
							domain,
							db_server,
							username,
							uid,
							root_update
							);
				eclean = (stat2 == ADM_SUCCESS ? ADM_FAILCLEAN :
								 ADM_FAILDIRTY);
			} else {
				eclean = ADM_FAILDIRTY;
			}
			USR_RETURN_ERRORF(USR_ERR_ADDCRED1, eclean,
				CL_USER_ERRS(USR_ERR_ADDCRED1),
				ZVAL(dbp->msg), dbp->errno);
		}
		undo_ops |= CRED1_OP;
	}

	/* Set up DES cred table entry */

	atype = USR_NIS_DES;
	cnamep = cname;
	netnamep = netname;
	if ((ns_code == USR_NIS_PLUS) &&
	    (ZSTRCMP(cred, USR_VAL_YES) == 0) &&
	    (ZSTRCMP(epasswd, "") >= 0) &&
	    (ZSTRCMP(epasswd, USR_VAL_PASSWD_NONE) != 0) &&
	    (ZSTRCMP(epasswd, USR_VAL_PASSWD_BLANK) != 0) &&
	    (ZSTRCMP(epasswd, USR_VAL_PASSWD_LOCKED) != 0)) {
		stat = set_table_entry(USR_DB_NS_MASK(ns_code),
					db_server,
					domain,
					DB_ADD,
					&dbp,
					USR_DB_TBL(USR_CRED_CODE),
					cname,
					USR_NIS_DES,
					netname,
					&cnamep,
					&atype,
					&netnamep,
				        &pubkey,
					&eseckey
					);
		if (stat < 0 ) {
			if (dbp->dirty == ADM_FAILCLEAN) {
				stat2 = usr_delete_db_entries(&ocode,
							&oclean,
							obuf,
							NULL,
							NULL,
							NULL,
							NULL,
							NULL,
							undo_ops,
							ns_code,
							ns,
							domain,
							db_server,
							username,
							uid,
							root_update
							);
				eclean = (stat2 == ADM_SUCCESS ? ADM_FAILCLEAN :
								 ADM_FAILDIRTY);
			} else {
				eclean = ADM_FAILDIRTY;
			}
			USR_RETURN_ERRORF(USR_ERR_ADDCRED2, eclean,
				CL_USER_ERRS(USR_ERR_ADDCRED2),
				ZVAL(dbp->msg), dbp->errno);
		}
		undo_ops |= CRED2_OP;
	}

	return(ADM_SUCCESS);
}

/*
 * USR_MODIFY_DB_ENTRIES:
 *
 *	Modify the specified attributes (indicated by a non-NULL
 *	pointer) for a user account in the passwd/shadow, group,
 *	auto.home, alias, and cred tables or files.  The location
 *	where the entries are modified is controlled by the ns,
 *	domain, and db_server parameters.
 *
 *	If successful, this routine returns ADM_SUCCESS and places
 *	the name of the user's home directory server and pathname
 *	at the locations specified by r_home_server and r_home_path
 *	parameters.  If not successful, ADM_FAILURE is returned along
 *	with an appropriate error code, message, and failure
 *	cleanliness status.
 */

#define USR_SET_OPTION(s1, s2, s3, buf)		\
						\
		ZSTRCPY(buf, s3);		\
		if (s2 != NULL) {		\
			s1 = s2;		\
		} else if (s3 != NULL) {	\
			s1 = buf;		\
		} else {			\
			s1 = NULL;		\
		}

int
usr_modify_db_entries(
	int	*err_code,
	int	*err_clean,
	char	*err_msg,
	char	*r_uid,
	char	*r_home_server,
	char	*r_home_path,
	int	 ns_code,
	char	*ns,
	char	*domain,
	char	*db_server,
	char	*cusername,
	char	*cuid,
	char	*username,
	char	*gcos,
	char	*epasswd,
	char	*uid,
	char	*gid,
	char	*groups,
	char	*shell,
	char	*min,
	char	*max,
	char	*warn,
	char	*inactive,
	char	*expire,
	char	*home_server,
	char	*home_path,
	char	*auto_home,
	char	*mail_server,
	char	*cred,
	char	*pubkey,
	char	*eseckey,
	char	*root_update
	)
{
	char cname[NIS_MAXNAMELEN+1];
	char o_cname[NIS_MAXNAMELEN+1];
	char netname[MAXNETNAMELEN+1];
	char o_username[MAXPATHLEN+1];
	char o_uid[MAXPATHLEN+1];
	char o_gid[MAXPATHLEN+1];
	char o_epasswd[MAXPATHLEN+1];
	char o_gcos[USR_MAXFIELDLEN+1];
	char o_shell[MAXPATHLEN+1];
	char o_min[MAXPATHLEN+1];
	char o_max[MAXPATHLEN+1];
	char o_warn[MAXPATHLEN+1];
	char o_inactive[MAXPATHLEN+1];
	char o_expire[MAXPATHLEN+1];
	char o_netname[MAXNETNAMELEN+1];
	char o_pubkey[HEXKEYBYTES+1];
	char o_eseckey[HEXKEYBYTES+1];
	char o_gidlist[NIS_MAXATTRVAL+1];
	char o_secgids[NIS_MAXATTRVAL+1];
	char o_aliases[NIS_MAXATTRVAL+1];
	char *r_username;
	char *r_gid;
	char *r_epasswd;
	char *r_gcos;
	char *r_shell;
	char *r_min;
	char *r_max;
	char *r_warn;
	char *r_inactive;
	char *r_expire;
	char *r_uidp;
	char *r_pathp;
	char *r_serverp;
	char *r_mountp;
	char *r_mailp;
	char *r_pubkey;
	char *r_eseckey;
	char *r_lastchgp;
	char r_userid[MAXPATHLEN+1];
	char r_expdate[ADM_MAXINTLEN+1];
	char r_gidlist[NIS_MAXATTRVAL+1];
	char r_hserver[MAXHOSTNAMELEN+1];
	char r_hpath[MAXPATHLEN+1];
	char r_hmount[MAXPATHLEN+1];
	char r_mserver[MAXHOSTNAMELEN+1];
	char r_last_change[MAXPATHLEN+1];
	char t_username[MAXPATHLEN+1];
	char t_mail_server[MAXHOSTNAMELEN+1];
	char t_home_server[MAXHOSTNAMELEN+1];
	char t_home_path[MAXPATHLEN+1];
	char *atype;
	char *aliasp;
	char *cnamep;
	char *netnamep;
	char *autop;
	char *gidlistp;
	char ngid[64];
	char auto_entry[MAXHOSTNAMELEN+MAXPATHLEN+2];
	char auto_path[MAXPATHLEN+1];
	char alias[MAXPATHLEN];
	char temp[MAXPATHLEN];
	boolean_t is_auto_home;
	boolean_t is_new_mount;
	boolean_t is_alias;
	boolean_t is_local_cred;
	boolean_t is_des_cred;

	int ecode;
	char *emsg;
	char *arg1;
	int arg2;
	int ocode;
	char *omsg;
	int oclean;
	char *cp[13];
	char *cp2;
	int stat;
	int stat2;
	Db_error *dbp;
	char obuf[USR_MAX_ERR_SIZE+1];
	char *sp;
	int i;

	int clean = ADM_FAILCLEAN;
	int delete_ops = 0;

	r_mountp = r_hmount;
	if (r_home_path != NULL) {
		r_pathp = r_home_path;
		r_serverp = r_home_server;
	} else {
		r_pathp = r_hpath;
		r_serverp = r_home_server;
	}
	r_pathp[0] = NULL;
	r_serverp[0] = NULL;

	if (r_uid != NULL) {
		r_uidp = r_uid;
	} else {
		r_uidp = r_userid;
	}
	r_uidp[0] = NULL;

	/*
	 * Lookup passwd/shadow entry.
	 */

	stat = list_table(USR_DB_NS_MASK(ns_code),
			db_server,
			domain,
			DB_LIST_SINGLE | DB_LIST_SHADOW,
			&dbp,
			USR_DB_TBL(USR_PASSWD_CODE),
			cusername,
			cuid,
			&cp[0],
			&cp[1],
			&cp[2],
			&cp[3],
			&cp[4],
			&cp[5],
			&cp[6],
			&cp[12],
			&cp[7],
			&cp[8],
			&cp[9],
			&cp[10],
			&cp[11],
			NULL
			);
	if (stat < 0) {
		if (dbp->errno != DB_ERR_NO_ENTRY) {
			USR_RETURN_ERRORF(USR_ERR_MODPASSWD2, clean,
					CL_USER_ERRS(USR_ERR_MODPASSWD2),
					ZVAL(dbp->msg), dbp->errno);
		}
		USR_RETURN_ERRORF(USR_ERR_NOPASSWD, clean,
				CL_USER_ERRS(USR_ERR_NOPASSWD),
				NULL, 0);
	}
	USR_SET_OPTION(r_username, username, cp[0],  o_username);
	USR_SET_OPTION(r_epasswd,  epasswd,  cp[1],  o_epasswd);
	USR_SET_OPTION(cp2,        uid,      cp[2],  o_uid);
	USR_SET_OPTION(r_gid,      gid,      cp[3],  o_gid);
	USR_SET_OPTION(r_gcos,     gcos,     cp[4],  o_gcos);
	USR_SET_OPTION(r_shell,    shell,    cp[6],  o_shell);
	USR_SET_OPTION(r_min,      min,      cp[7],  o_min);
	USR_SET_OPTION(r_max,      max,      cp[8],  o_max);
	USR_SET_OPTION(r_warn,     warn,     cp[9],  o_warn);
	USR_SET_OPTION(r_inactive, inactive, cp[10], o_inactive);

	ZSTRCPY(r_pathp,       cp[5]);
	ZSTRCPY(r_mountp,      cp[5]);
	ZSTRCPY(o_expire,      cp[11]);
	ZSTRCPY(r_uidp,        cp2);
	ZSTRCPY(r_last_change, cp[12]);

	/*
	 * If modifying root account, make sure that they really
	 * want to do it.
	 */

	if ((USR_IS_ROOT(o_username, o_uid) ||
	     USR_IS_ROOT(r_username, r_uidp)) &&
	    (ZSTRCMP(root_update, USR_VAL_YES) != 0)) {
		USR_RETURN_ERRORF(USR_ERR_ROOTUPDATE, ADM_FAILCLEAN,
				CL_USER_ERRS(USR_ERR_ROOTUPDATE),
				USR_ROOT_UPDATE_PAR, 0);
	}

	/*
	 * Determine new expiration date.
	 */

	if (expire != NULL) {
		if (strcmp(expire, USR_VAL_NONE) != 0) {
			stat = _usr_date2days(&arg2, expire, r_expdate);
			if (stat == -1) {
			    USR_RETURN_ERRORF(USR_ERR_CONVDATE, ADM_FAILCLEAN,
					  CL_USER_ERRS(USR_ERR_CONVDATE),
				          ZVAL(strerror(arg2)), arg2);
			}
			r_expire = r_expdate;
		} else {
			r_expire = expire;
		}
	} else {
		r_expire = o_expire;
	}

	/*
	 * Determine "last change" date for the account password.
	 */

	if (epasswd != NULL) {
		stat = _usr_todaydays(&arg2, r_last_change);
		if (stat != ADM_SUCCESS) {
			USR_RETURN_ERRORF(USR_ERR_CONVTODAY, ADM_FAILCLEAN,
					  CL_USER_ERRS(USR_ERR_CONVTODAY),
				          ZVAL(strerror(arg2)), arg2);
		}
	}

	/*
	 * Lookup home directory server and pathname.
	 */

	strcpy(auto_path, USR_DEF_AUTO_PREFIX);
	strcpy(auto_path + sizeof(USR_DEF_AUTO_PREFIX) - 1, o_username);

	is_auto_home = B_FALSE;
	if (ZSTRCMP(r_pathp, auto_path) == 0) {
		stat = list_table(USR_DB_NS_MASK(ns_code),
				db_server,
				domain,
				DB_LIST_SINGLE,
				&dbp,
				USR_DB_TBL(USR_AUTO_HOME_CODE),
				o_username,
				NULL,
				&cp[0]
				);
		if (stat >= 0) {
			is_auto_home = B_TRUE;
			if (cp[0] != NULL) {
				stat2 = _usr_strsplit(cp[0], USR_AUTO_SEP,
					r_serverp, r_pathp);
				if (stat2 != 2) {
					r_serverp[0] = NULL;
					r_pathp[0] = NULL;
				}
			} else {
				r_serverp[0] = NULL;
				r_pathp[0] = NULL;
			}
		} else {
		        if (dbp->errno != DB_ERR_NO_ENTRY) {
				USR_RETURN_ERRORF(USR_ERR_MODAUTOHOME2, clean,
					CL_USER_ERRS(USR_ERR_MODAUTOHOME2),
					ZVAL(dbp->msg), dbp->errno);
		        }
		}
	}

	/*
	 * Lookup current NIS+ credentials.
	 */

	if (ns_code == USR_NIS_PLUS) {
	    stat =  _usr_gen_cred(&ecode,
				o_cname,
				o_netname,
				o_username,
				o_uid,
				domain
				);
	    if (stat != ADM_SUCCESS) {
		USR_RETURN_ERRORF(USR_ERR_GENCNAME, clean,
				CL_USER_ERRS(USR_ERR_GENCNAME), NULL, ecode);
	    }
	    stat = list_table(USR_DB_NS_MASK(ns_code),
			db_server,
			domain,
			DB_LIST_SINGLE,
			&dbp,
			USR_DB_TBL(USR_CRED_CODE),
			o_cname,
			USR_NIS_LOCAL,
			o_uid,
			NULL,
			NULL,
			NULL,
			&cp[0],
			NULL
			);
	    if (stat >= 0) {
		is_local_cred = B_TRUE;
		ZSTRCPY(o_gidlist, cp[0]);
	    } else {
		if (dbp->errno != DB_ERR_NO_ENTRY) {
			USR_RETURN_ERRORF(USR_ERR_MODCRED1, clean,
					CL_USER_ERRS(USR_ERR_MODCRED1),
					ZVAL(dbp->msg), dbp->errno);
		}
		o_gidlist[0] = NULL;
		is_local_cred = B_FALSE;
	    }
	    stat = list_table(USR_DB_NS_MASK(ns_code),
			db_server,
			domain,
			DB_LIST_SINGLE,
			&dbp,
			USR_DB_TBL(USR_CRED_CODE),
			o_cname,
			USR_NIS_DES,
			o_netname,
			NULL,
			NULL,
			NULL,
			&cp[0],
			&cp[1]
			);
	    if (stat >= 0) {
		is_des_cred = B_TRUE;
		ZSTRCPY(o_pubkey, cp[0]);
		ZSTRCPY(o_eseckey, cp[1]);
	    } else {
		if (dbp->errno != DB_ERR_NO_ENTRY) {
			USR_RETURN_ERRORF(USR_ERR_MODCRED2, clean,
					CL_USER_ERRS(USR_ERR_MODCRED2),
					ZVAL(dbp->msg), dbp->errno);
		}
		o_pubkey[0] = NULL;
		o_eseckey[0] = NULL;
		is_des_cred = B_FALSE;
	    }
	}

	/*
	 * Look up the mail alias.
	 */

	stat = list_table(USR_DB_NS_MASK(ns_code),
			db_server,
			domain,
			DB_LIST_SINGLE,
			&dbp,
			USR_DB_TBL(USR_MAIL_ALIASES_CODE),
			o_username,
			NULL,
			&cp[0],
			NULL,
			NULL
			);
	if (stat >= 0) {
		is_alias = B_TRUE;
		ZSTRCPY(alias, cp[0]);
	} else {
		if (dbp->errno != DB_ERR_NO_ENTRY) {
			USR_RETURN_ERRORF(USR_ERR_MODALIAS2, clean,
					CL_USER_ERRS(USR_ERR_MODALIAS2),
					ZVAL(dbp->msg), dbp->errno);
		}
		is_alias = B_FALSE;
		alias[0] = NULL;
	}

	/*
	 * Update the auto.home entry.
	 */

	is_new_mount = B_FALSE;
	if ((ZSTRCMP(auto_home, USR_VAL_NO) == 0) ||
	    (ZSTRCMP(home_path, USR_VAL_NONE) == 0)) {
		if (is_auto_home) {
			delete_ops |= AUTOHOME_OP;
			ZSTRCPY(r_mountp,  home_path);
			is_new_mount = B_TRUE;
		} else if (home_path != NULL) {
			strcpy(r_mountp, home_path);
			is_new_mount = B_TRUE;
		}
		is_auto_home = B_FALSE;
	} else if ((ZSTRCMP(auto_home, USR_VAL_YES) == 0) ||
		   (is_auto_home && ((username != NULL) ||
				     (home_server != NULL) ||
				     (home_path != NULL)))) {
		if (!is_auto_home) {
			if (home_path == NULL) {
				USR_RETURN_ERRORF(USR_ERR_REQHOMEPATH, clean,
					CL_USER_ERRS(USR_ERR_REQHOMEPATH),
					NULL, 0);
			}
			if (home_server == NULL) {
				USR_RETURN_ERRORF(USR_ERR_REQHOMESERVER, clean,
					CL_USER_ERRS(USR_ERR_REQHOMESERVER),
					NULL, 0);
			}
		}
		if (home_server != NULL) {
			strcpy(r_serverp, home_server);
		}
		if (home_path != NULL) {
			strcpy(r_pathp, home_path);
		}
		sprintf(auto_entry, USR_AUTO_FMT, r_serverp, r_pathp);
		autop = auto_entry;
		stat = set_table_entry(USR_DB_NS_MASK(ns_code),
					db_server,
					domain,
					DB_ADD | DB_MODIFY,
					&dbp,
					USR_DB_TBL(USR_AUTO_HOME_CODE),
					o_username,
					&r_username,
					&autop
					);
		if (stat < 0 ) {
			USR_RETURN_ERRORF(USR_ERR_MODAUTOHOME,
				(dbp->dirty == ADM_FAILDIRTY ? dbp->dirty
							     : clean),
				CL_USER_ERRS(USR_ERR_MODAUTOHOME),
				ZVAL(dbp->msg), dbp->errno);
		}
		clean = ADM_FAILDIRTY;
		if ((!is_auto_home) ||
		    (username != NULL)) {
			strcpy(r_mountp, USR_DEF_AUTO_PREFIX);
			strcpy(r_mountp + sizeof(USR_DEF_AUTO_PREFIX) - 1,
			       r_username);
			is_new_mount = B_TRUE;
		}
		is_auto_home = B_TRUE;
	} else if (home_path != NULL) {
		strcpy(r_mountp, home_path);
		is_new_mount = B_TRUE;
	}

	/* Lookup the primary group ID */

	if (gid != NULL) {
		stat = lookup_gid(&ecode, &emsg, &arg1, &arg2, gid, ngid);
		if (stat != ADM_SUCCESS) {
			USR_RETURN_ERRORF(ecode, clean, emsg, arg1, arg2);
		}
		r_gid = ngid;
	}
	ZSTRCPY(r_gidlist, r_gid);

	/* Update the passwd/shadow entry */

	if ((username != NULL)	||
	    (epasswd != NULL)	||
	    (uid != NULL)	||
	    (gid != NULL)	||
	    (gcos != NULL)	||
	    (is_new_mount)	||
	    (shell != NULL)	||
	    (min != NULL)	||
	    (max != NULL)	||
	    (warn != NULL)	||
	    (inactive != NULL)	||
	    (expire != NULL)) {

		r_lastchgp = r_last_change;
		stat = set_table_entry(USR_DB_NS_MASK(ns_code),
					db_server,
					domain,
					DB_ADD | DB_MODIFY,
					&dbp,
					USR_DB_TBL(USR_PASSWD_CODE),
					o_username,
					o_uid,
					&r_username,
					&r_epasswd,
					&r_uidp,
					&r_gid,
					&r_gcos,
					&r_mountp,
					&r_shell,
					&r_lastchgp,
					&r_min,
					&r_max,
					&r_warn,
					&r_inactive,
					&r_expire,
					NULL
					);
		if (stat < 0 ) {
			USR_RETURN_ERRORF(USR_ERR_MODPASSWD,
				(dbp->dirty == ADM_FAILDIRTY ? dbp->dirty
							     : clean),
				CL_USER_ERRS(USR_ERR_MODPASSWD),
				ZVAL(dbp->msg), dbp->errno);
		}
		clean = ADM_FAILDIRTY;
		if (!is_auto_home && is_new_mount) {
			strcpy(r_pathp, r_mountp);
			r_serverp[0] = NULL;
		}
	}

	/* Set up the groups entry */

	stat = list_user_groups(USR_DB_NS_MASK(ns_code),
				domain,
				&dbp,
				o_username,
				NULL,
				o_secgids
				);
	if (stat < 0 ) {
		USR_RETURN_ERRORF(USR_ERR_MODGROUPS2, clean,
			CL_USER_ERRS(USR_ERR_MODGROUPS2),
			ZVAL(dbp->msg), dbp->errno);
	}

	if ((username != NULL) &&
	    (ZSTRCMP(username, o_username) != 0)) {
		delete_ops |= GROUP_OP;
	}

	if ((i = strlen(r_gidlist)) > 0) {
		i++;
	}
	if ((username != NULL) || (groups != NULL)) {
		if (groups != NULL) {
			sp = strdup(groups);
			if (sp == NULL) {
				USR_RETURN_ERRORF(USR_ERR_MALLOC, clean,
			 	   CL_USER_ERRS(USR_ERR_MALLOC),
				   "db_modify_groups", 0);
			}
			USR_SPACE_SEP(sp);
		}
		stat = set_user_groups(USR_DB_NS_MASK(ns_code),
					domain,
					&dbp,
					r_username,
					(groups != NULL ? sp : o_secgids),
					&r_gidlist[i]
					);
		if (groups != NULL) {
			free(sp);
		}
		if (stat < 0 ) {
			USR_RETURN_ERRORF(USR_ERR_MODGROUP,
				(dbp->dirty == ADM_FAILDIRTY ? dbp->dirty :
							       clean),
				CL_USER_ERRS(USR_ERR_MODGROUP),
				ZVAL(dbp->msg), dbp->errno);
		}
		clean = ADM_FAILDIRTY;
	} else {
		strcpy(&r_gidlist[i], o_secgids);
	}
	if ((r_gidlist[i] != NULL) && (i > 0)) {
			r_gidlist[i - 1] = *USR_SPACE;
	}

	/* Update the user's mail alias */

	if (ZSTRCMP(mail_server, USR_VAL_NONE) == 0) {
		if (is_alias) {
			if (_usr_strsplit(alias, USR_ALIAS_SEP, temp, r_mserver) != 2) {
				USR_RETURN_ERRORF(USR_ERR_MALALIAS, clean,
					CL_USER_ERRS(USR_ERR_MALALIAS),
					alias, 0);
			}
			delete_ops |= ALIAS_OP;
		}
	} else if ((mail_server != NULL) ||
		   (is_alias && (username != NULL))) {
		if (is_alias) {
			stat2 = _usr_strsplit(alias, USR_ALIAS_SEP, temp, r_mserver);
		}
		if (is_alias && (mail_server != NULL) && (stat2 != 2)) {
			USR_RETURN_ERRORF(USR_ERR_MALALIAS, clean,
					CL_USER_ERRS(USR_ERR_MALALIAS),
					alias, 0);
		}
		if (mail_server != NULL) {
			sprintf(alias, USR_ALIAS_FMT, r_username, mail_server);
		} else if (stat2 == 2) {
			sprintf(alias, USR_ALIAS_FMT, r_username, r_mserver);
		}
		aliasp = alias;
		stat = set_table_entry(USR_DB_NS_MASK(ns_code),
					db_server,
					domain,
					DB_ADD | DB_MODIFY,
					&dbp,
					USR_DB_TBL(USR_MAIL_ALIASES_CODE),
					o_username,
					&r_username,
					&aliasp,
					NULL,
					NULL
					);
		if (stat < 0 ) {
			USR_RETURN_ERRORF(USR_ERR_MODALIAS,
				(dbp->dirty == ADM_FAILDIRTY ? dbp->dirty
							     : clean),
				CL_USER_ERRS(USR_ERR_MODALIAS),
				ZVAL(dbp->msg), dbp->errno);
		}
		clean = ADM_FAILDIRTY;
	}

	/* Change the username (if necessary) in the other aliases */

/* AL:
	if ((username != NULL) &&
	    (ZSTRCMP(username, o_username) != 0)) {

		stat = list_user_aliases(USR_DB_NS_MASK(ns_code),
					domain,
					&dbp,
					o_username,
					o_aliases
					);
		if (stat < 0 ) {
			USR_RETURN_ERRORF(USR_ERR_MODALIASES2, clean,
				CL_USER_ERRS(USR_ERR_MODALIASES2),
				ZVAL(dbp->msg), dbp->errno);
		}
		delete_ops |= ALIASES_OP;
		stat = set_user_aliases(USR_DB_NS_MASK(ns_code),
					domain,
					&dbp,
					r_username,
					o_aliases
					);
		if (stat < 0 ) {
			USR_RETURN_ERRORF(USR_ERR_MODALIASES,
				(dbp->dirty == ADM_FAILDIRTY ? dbp->dirty :
							       clean),
				CL_USER_ERRS(USR_ERR_MODALIASES),
				ZVAL(dbp->msg), dbp->errno);
		}
		clean = ADM_FAILDIRTY;
	}
*/

	/* Update LOCAL cred table entry */

	if ((ns_code == USR_NIS_PLUS) &&
	    (ZSTRCMP(cred, USR_VAL_NO) == 0)) {
	    	if (is_local_cred) {
			delete_ops |= CRED1_OP;
		}
	} else if ((ns_code == USR_NIS_PLUS) &&
		   ((!is_local_cred && (ZSTRCMP(cred, USR_VAL_YES) == 0)) ||
		    (is_local_cred && ((username != NULL) || (uid != NULL) ||
				       (gid != NULL) || (groups != NULL))))) {
		stat =  _usr_gen_cred(&ecode,
					cname,
					netname,
					r_username,
					r_uidp,
					domain
					);
		if (stat != ADM_SUCCESS) {
			USR_RETURN_ERRORF(USR_ERR_GENCNAME, clean,
				CL_USER_ERRS(USR_ERR_GENCNAME), NULL, ecode);
		}
		atype = USR_NIS_LOCAL;
		cnamep = cname;
		gidlistp = r_gidlist;
		USR_COMMA_SEP(r_gidlist);
		stat = set_table_entry(USR_DB_NS_MASK(ns_code),
					db_server,
					domain,
					DB_ADD | DB_MODIFY,
					&dbp,
					USR_DB_TBL(USR_CRED_CODE),
					(is_local_cred ? o_cname : cnamep),
					atype,
					(is_local_cred ? o_uid : r_uidp),
					&cnamep,
					&atype,
					&r_uidp,
				        &gidlistp,
					NULL
					);
		if (stat < 0 ) {
			USR_RETURN_ERRORF(USR_ERR_MODCRED3,
				(dbp->dirty == ADM_FAILDIRTY ? dbp->dirty
							     : clean),
				CL_USER_ERRS(USR_ERR_MODCRED3),
				ZVAL(dbp->msg), dbp->errno);
		}
		clean = ADM_FAILDIRTY;
	}

	/* Update DES cred table entry */

	if ((ns_code == USR_NIS_PLUS) &&
	    ((ZSTRCMP(cred, USR_VAL_NO) == 0) ||
	     (is_des_cred && ((ZSTRCMP(r_epasswd, USR_VAL_PASSWD_NONE) == 0) ||
			      (ZSTRCMP(r_epasswd, USR_VAL_PASSWD_LOCKED) == 0) ||
			      (ZSTRCMP(r_epasswd, USR_VAL_PASSWD_BLANK) == 0))))) {
	    	if (is_des_cred) {
			delete_ops |= CRED2_OP;
		}
	} else if ((ns_code == USR_NIS_PLUS) &&
	    ((!is_des_cred && (ZSTRCMP(cred, USR_VAL_YES) == 0) &&
			      (ZSTRCMP(r_epasswd, USR_VAL_PASSWD_NONE) != 0) &&
			      (ZSTRCMP(r_epasswd, USR_VAL_PASSWD_LOCKED) != 0) &&
			      (ZSTRCMP(r_epasswd, USR_VAL_PASSWD_BLANK) != 0)) ||
	     (!is_des_cred && is_local_cred && (epasswd != NULL) &&
			       (ZSTRCMP(epasswd, USR_VAL_PASSWD_NONE) != 0) &&
			       (ZSTRCMP(epasswd, USR_VAL_PASSWD_BLANK) != 0) &&
			       (ZSTRCMP(epasswd, USR_VAL_PASSWD_LOCKED) != 0)) ||
	     (is_des_cred && ((username != NULL) || (uid != NULL) ||
	       		      ((epasswd != NULL) &&
			       (ZSTRCMP(epasswd, USR_VAL_PASSWD_NONE) != 0) &&
			       (ZSTRCMP(epasswd, USR_VAL_PASSWD_BLANK) != 0) &&
			       (ZSTRCMP(epasswd, USR_VAL_PASSWD_LOCKED) != 0)))))) {
		if (!is_des_cred &&
		    (epasswd == NULL)) {
			USR_RETURN_ERRORF(USR_ERR_NEEDPASSWD, clean,
				CL_USER_ERRS(USR_ERR_NEEDPASSWD), NULL, 0);
		}
		stat =  _usr_gen_cred(&ecode,
					cname,
					netname,
					r_username,
					r_uidp,
					domain
					);
		if (stat != ADM_SUCCESS) {
			USR_RETURN_ERRORF(USR_ERR_GENCNAME, clean,
				CL_USER_ERRS(USR_ERR_GENCNAME), NULL, ecode);
		}
		atype = USR_NIS_DES;
		if (epasswd == NULL) {
			r_pubkey = o_pubkey;
			r_eseckey = o_eseckey;
		} else {
			r_pubkey = pubkey;
			r_eseckey = eseckey;
		}
		cnamep = cname;
		netnamep = netname;
		stat = set_table_entry(USR_DB_NS_MASK(ns_code),
					db_server,
					domain,
					DB_ADD | DB_MODIFY,
					&dbp,
					USR_DB_TBL(USR_CRED_CODE),
					(is_des_cred ? o_cname : cnamep),
					atype,
					(is_des_cred ? o_netname : netnamep),
					&cnamep,
					&atype,
					&netnamep,
				        &r_pubkey,
					&r_eseckey
					);
		if (stat < 0 ) {
			USR_RETURN_ERRORF(USR_ERR_MODCRED4,
				(dbp->dirty == ADM_FAILDIRTY ? dbp->dirty
							     : clean),
				CL_USER_ERRS(USR_ERR_MODCRED4),
				ZVAL(dbp->msg), dbp->errno);
		}
		clean = ADM_FAILDIRTY;
	}

	/*
	 * Delete unneeded database entries.
	 */

	stat = usr_delete_db_entries(&ocode,
					&oclean,
					obuf,
					t_username,
					NULL,
					t_mail_server,
					t_home_server,	
					t_home_path,
					delete_ops,
					ns_code,
					ns,
					domain,
					db_server,
					o_username,
					o_uid,
					root_update
					);
	if (stat < 0 ) {
		USR_RETURN_ERRORF(USR_ERR_MODDEL,
				(oclean == ADM_FAILDIRTY ? oclean : clean),
				CL_USER_ERRS(USR_ERR_MODDEL),
				ZVAL(obuf), ocode);
	}
	clean = ADM_FAILDIRTY;

	return(ADM_SUCCESS);
}

/*
 * USR_DELETE_DB_ENTRIES:
 *
 *	Delete the entries for a user from the specified system
 *	databases.  The effected databases are specified through
 *	the op_mask by ORing the appropriate bits:
 *
 *		PASSWD_OP	Delete passwd/shadow entry.
 *		GROUP_OP	Delete secondary group entries.
 *		AUTOHOME_OP	Delete home directory automount entry.
 *		ALIAS_OP	Delete mail alias entry.
 *		ALIASES_OP	Delete other mail alias memberships.
 *		CRED1_OP	Delete NIS+ LOCAL cred table entry.
 *		CRED2_OP	Delete NIS+ DES cred table entry.
 *
 *		ALL_OP		Delete all of the above entries.
 *
 *	If successful, this routine returns ADM_SUCCESS, as well
 *	as the appropriate values from the entries it deleted.
 *	Otherwise, this routine returns ADM_FAILURE along with
 *	an appropriate error code, message, and substitution
 *	arguments.
 */

int
usr_delete_db_entries(
	int	 *err_code,
	int	 *err_clean,
	char	 *err_msg,
	char	 *username,
	char	 *uid,
	char	 *mail_server,
	char	 *home_server,
	char	 *home_path,
	int	  op_mask,
	int	  ns_code,
	char	 *ns,
	char	 *domain,
	char	 *db_server,
	char	 *cusername,
	char	 *cuid,
	char	 *root_update
	)
{
	char cname[NIS_MAXNAMELEN+1];
	char netname[MAXNETNAMELEN+1];
	char uname[MAXPATHLEN+1];
	char autopath[MAXPATHLEN+1];
	char pwpath[MAXPATHLEN+1];
	char r_uid[MAXPATHLEN+1];
	char temp[MAXPATHLEN+1];
	char *r_uname;
	char *alias;
	char *auto_entry;
	int clean;
	int ecode;
	char *emsg;
	char *arg1;
	int arg2;
	int pw_stat;
	char *cp1;
	char *cp2;
	char *cp3;
	int stat;
	int stat2;
	Db_error *dp;

	if (username != NULL) {
		r_uname = username;
	} else {
		r_uname = uname;
	}
	r_uname[0] = NULL;
	r_uid[0] = NULL;
	if (cusername != NULL) {
		strcpy(r_uname, cusername);
	}
	if (cuid != NULL) {
		strcpy(r_uid, cuid);
	}
	if (uid != NULL) {
		uid[0] = NULL;
	}
	if (mail_server != NULL) {
		mail_server[0] = NULL;
	}
	if (home_path != NULL) {
		home_server[0] = NULL;
		home_path[0] = NULL;
	}

	clean = ADM_FAILCLEAN;

	/*
	 * Lookup needed user info.
	 */

	pw_stat = list_table(USR_DB_NS_MASK(ns_code),
				db_server,
				domain,
				DB_LIST_SINGLE,
				&dp,
				USR_DB_TBL(USR_PASSWD_CODE),
				cusername,
				cuid,
				&cp1,
				NULL,
				&cp2,
				NULL,
				NULL,
				&cp3,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL
				);
	if (pw_stat >= 0) {
		ZSTRCPY(r_uname, cp1);
		ZSTRCPY(r_uid, cp2);
		ZSTRCPY(pwpath, cp3);
		if (uid != NULL) {
			ZSTRCPY(uid, cp2);
		}
	} else {
		if (dp->errno != DB_ERR_NO_ENTRY) {
			USR_RETURN_ERRORF(USR_ERR_DELPASSWD2, clean,
				    CL_USER_ERRS(USR_ERR_DELPASSWD2),
				    ZVAL(dp->msg), dp->errno);
		}
	}

	/* If deleting root account, make sure that they really want to do it */

	if (USR_IS_ROOT(r_uname, r_uid) &&
	    (ZSTRCMP(root_update, USR_VAL_YES) != 0)) {
		USR_RETURN_ERRORF(USR_ERR_ROOTUPDATE, ADM_FAILCLEAN,
				CL_USER_ERRS(USR_ERR_ROOTUPDATE),
				USR_ROOT_UPDATE_PAR, 0);
	}

	/* Delete DES cred entry */

	if ((ns_code == USR_NIS_PLUS) &&
	    ((op_mask & (CRED1_OP | CRED2_OP)) != 0)) {
		stat = _usr_gen_cred(&ecode,
				cname,
				netname,
				r_uname,
				r_uid,
				domain
				);
		if (stat != ADM_SUCCESS) {
			USR_RETURN_ERRORF(USR_ERR_GENCRED, clean,
				CL_USER_ERRS(USR_ERR_GENCRED), NULL, ecode);
		}
	}

	if ((ns_code == USR_NIS_PLUS) &&
	    ((op_mask & CRED2_OP) != 0)) {
		stat = remove_table_entry(USR_DB_NS_MASK(ns_code),
					db_server,
					domain,
					(ulong_t) 0,
					&dp,
					USR_DB_TBL(USR_CRED_CODE),
					cname,
					USR_NIS_DES,
					netname
					);
		if (stat < 0) {
		    if (dp->errno != DB_ERR_NO_ENTRY) {
			USR_RETURN_ERRORF(USR_ERR_DELCRED2,
				(dp->dirty == ADM_FAILDIRTY ? dp->dirty
							    : clean),
				CL_USER_ERRS(USR_ERR_DELCRED2),
				ZVAL(dp->msg), dp->errno);
		    }
		} else {
			clean = ADM_FAILDIRTY;
		}
	}

	/* Delete LOCAL cred entry */

	if ((ns_code == USR_NIS_PLUS) &&
	    ((op_mask & CRED1_OP) != 0)) {
		stat = remove_table_entry(USR_DB_NS_MASK(ns_code),
					db_server,
					domain,
					(ulong_t) 0,
					&dp,
					USR_DB_TBL(USR_CRED_CODE),
					cname,
					USR_NIS_LOCAL,
					r_uid
					);
		if (stat < 0) {
		    if (dp->errno != DB_ERR_NO_ENTRY) {
			USR_RETURN_ERRORF(USR_ERR_DELCRED1,
				(dp->dirty == ADM_FAILDIRTY ? dp->dirty
							    : clean),
				CL_USER_ERRS(USR_ERR_DELCRED1),
				ZVAL(dp->msg), dp->errno);
		    }
		} else {
			clean = ADM_FAILDIRTY;
		}
	}

	/* Delete alias */

	if ((op_mask & ALIAS_OP) != 0) {

		if (mail_server != NULL) {
		    stat = list_table(USR_DB_NS_MASK(ns_code),
				db_server,
				domain,
				DB_LIST_SINGLE,
				&dp,
				USR_DB_TBL(USR_MAIL_ALIASES_CODE),
				r_uname,
				NULL,
				&alias,
				NULL,
				NULL
				);
		    if (stat < 0) {
		        if (dp->errno != DB_ERR_NO_ENTRY) {
			    USR_RETURN_ERRORF(USR_ERR_DELALIAS2, clean,
				    CL_USER_ERRS(USR_ERR_DELALIAS2),
				    ZVAL(dp->msg), dp->errno);
		        }
		        goto usr_aliases;
		    }
		    stat = _usr_strsplit(alias, USR_ALIAS_SEP, temp, mail_server);
		    if (stat == 2) {
			if (strcmp(temp, r_uname) != 0) {
				mail_server[0] = NULL;
			}
		    } else {
			mail_server[0] = NULL;
		    }
		}

		stat = remove_table_entry(USR_DB_NS_MASK(ns_code),
					db_server,
					domain,
					(ulong_t) 0,
					&dp,
					USR_DB_TBL(USR_MAIL_ALIASES_CODE),
					r_uname
					);
		if (stat < 0) {
		    if (dp->errno != DB_ERR_NO_ENTRY) {
			USR_RETURN_ERRORF(USR_ERR_DELALIAS,
				(dp->dirty == ADM_FAILDIRTY ? dp->dirty
							    : clean),
				CL_USER_ERRS(USR_ERR_DELALIAS),
				ZVAL(dp->msg), dp->errno);
		    }
		} else {
			clean = ADM_FAILDIRTY;
		}
	}

usr_aliases:

	/* Delete user from membership in other mail aliases */

/* AL:
	if ((op_mask & ALIASES_OP) != 0) {

		stat = rmeove_user_aliases(USR_DB_NS_MASK(ns_code),
					domain,
					&dp,
					r_uname
					);
		if (stat < 0) {
			USR_RETURN_ERRORF(USR_ERR_DELALIASES,
				(dp->dirty == ADM_FAILDIRTY ? dp->dirty : clean),
				CL_USER_ERRS(USR_ERR_DELALIASES),
				ZVAL(dp->msg), dp->errno);
		}
		clean = ADM_FAILDIRTY;
	}
*/

	/* Delete auto.home entry */

	if ((op_mask & AUTOHOME_OP) != 0) {

		if (home_path != NULL) {
		    stat = list_table(USR_DB_NS_MASK(ns_code),
				db_server,
				domain,
				DB_LIST_SINGLE,
				&dp,
				USR_DB_TBL(USR_AUTO_HOME_CODE),
				r_uname,
				NULL,
				&auto_entry
				);
		    if (stat >= 0) {
			stat2 = _usr_strsplit(auto_entry, USR_AUTO_SEP,
					home_server, home_path);
			if (stat2 != 2) {
				home_server[0] = NULL;
				home_path[0] = NULL;
			}
		    } else {
		        if (dp->errno != DB_ERR_NO_ENTRY) {
			    USR_RETURN_ERRORF(USR_ERR_DELALIAS2, clean,
				    CL_USER_ERRS(USR_ERR_DELALIAS2),
				    ZVAL(dp->msg), dp->errno);
		        }
		    }
		}

		stat = remove_table_entry(USR_DB_NS_MASK(ns_code),
					db_server,
					domain,
					(ulong_t) 0,
					&dp,
					USR_DB_TBL(USR_AUTO_HOME_CODE),
					r_uname
					);
		if (stat < 0) {
		    if (dp->errno != DB_ERR_NO_ENTRY) {
			USR_RETURN_ERRORF(USR_ERR_DELAUTOHOME,
				(dp->dirty == ADM_FAILDIRTY ? dp->dirty
							    : clean),
				CL_USER_ERRS(USR_ERR_DELAUTOHOME),
				ZVAL(dp->msg), dp->errno);
		    }
		} else {
			clean = ADM_FAILDIRTY;
		}
	}

	/* Delete group entries */

	if ((op_mask & GROUP_OP) != 0) {

		stat = remove_user_groups(USR_DB_NS_MASK(ns_code),
					domain,
					&dp,
					r_uname
					);
		if (stat < 0) {
			USR_RETURN_ERRORF(USR_ERR_DELGROUP,
				(dp->dirty == ADM_FAILDIRTY ? dp->dirty : clean),
				CL_USER_ERRS(USR_ERR_DELGROUP),
				ZVAL(dp->msg), dp->errno);
		}
		clean = ADM_FAILDIRTY;
	}

	/* Delete passwd entry */

	if ((op_mask & PASSWD_OP) != 0) {

		if (home_path != NULL) {
		    if (pw_stat >= 0) {
		        strcpy(autopath, USR_DEF_AUTO_PREFIX);
		        strcpy(autopath + sizeof(USR_DEF_AUTO_PREFIX) - 1, r_uname);
		        if ((ZSTRCMP(pwpath, autopath) != 0) ||
			    (home_path[0] == NULL)) {
				strcpy(home_path, pwpath);
				home_server[0] = NULL;
		        }
		    } else {
		        USR_RETURN_ERRORF(USR_ERR_NOPASSWD, clean,
				    CL_USER_ERRS(USR_ERR_NOPASSWD), NULL, 0);
		    }
		}

		stat = remove_table_entry(USR_DB_NS_MASK(ns_code),
					db_server,
					domain,
					(ulong_t) 0,
					&dp,
					USR_DB_TBL(USR_PASSWD_CODE),
					cusername,
					cuid
					);
		if (stat < 0) {
		    if (dp->errno != DB_ERR_NO_ENTRY) {
			USR_RETURN_ERRORF(USR_ERR_DELPASSWD,
				(dp->dirty == ADM_FAILDIRTY ? dp->dirty
							    : clean),
				CL_USER_ERRS(USR_ERR_DELPASSWD),
				ZVAL(dp->msg), dp->errno);
		    } else {
			USR_RETURN_ERRORF(USR_ERR_NOPASSWD,
				(dp->dirty == ADM_FAILDIRTY ? dp->dirty
							    : clean),
				CL_USER_ERRS(USR_ERR_NOPASSWD), NULL, 0);
		    }
		} else {
			clean = ADM_FAILDIRTY;
		}
	}

	return(ADM_SUCCESS);
}

/*
 * USR_VIEW_DB_ENTRIES:
 *
 *	Retrieve the entries for the specified user account from the
 *	passwd/shadow, group, auto.home, alias, and cred tables
 *	or files.  The location where the entries are read is
 *	controlled by the ns, domain, and db_server parameters.
 *	A NULL value is returned for any values not present in the
 *	databases.
 *
 *	ADM_SUCCESS is returned if the operation is successful.  If not
 *	successful, ADM_FAILURE is returned along with an appropriate
 *	error code, message, and failure cleanliness status.
 */

#define USR_CCOPY(s1, s2)			\
						\
		if (s2 != NULL) {		\
			strcpy(s1, s2);		\
		}

int
usr_view_db_entries(
	int 	 *err_code,
	int	 *err_clean,
	char	 *err_msg,
	int	  ns_code,
	char	 *ns,
	char	 *domain,
	char	 *db_server,
	char	 *cusername,
	char	 *cuid,
	char	 *view,
	char	 *username,
	char	 *gcos,
	char	 *sp_passwd,
	char	 *epasswd,
	char	 *uid,
	char	 *gid,
	char	 *groups,
	char	 *shell,
	char	 *min,
	char	 *max,
	char	 *warn,
	char	 *inactive,
	char	 *expire,
	char	 *home_server,
	char	 *home_path,
	char	 *auto_home,
	char	 *mail_server,
	char	 *cred
	)
{
	char temp[MAXPATHLEN+1];
	char cname[NIS_MAXNAMELEN+1];
	char netname[MAXNETNAMELEN+1];
	char *t_username;
	char *t_epasswd;
	char *t_uid;
	char *t_gid;
	char *t_gcos;
	char *t_home_path;
	char *t_shell;
	char *t_min;
	char *t_max;
	char *t_warn;
	char *t_inactive;
	char *t_expire;
	char *t_auto_entry;
	char *t_alias;
	Db_error *dbp;
	int ecode;
	int arg2;
	int stat;
	int stat2;

	*username	= NULL;
	*gcos		= NULL;
	*sp_passwd	= NULL;
	*epasswd	= NULL;
	*uid		= NULL;
	*gid		= NULL;
	*groups		= NULL;
	*shell		= NULL;
	*min		= NULL;
	*max		= NULL;
	*warn		= NULL;
	*inactive	= NULL;
	*expire		= NULL;
	*home_server	= NULL;
	*home_path	= NULL;
	*auto_home	= NULL;
	*mail_server	= NULL;
	*cred		= NULL;

	/*
	 * Retreive passwd/shadow entry.
	 */

	stat = list_table(USR_DB_NS_MASK(ns_code),
			db_server,
			domain,
			DB_LIST_SINGLE | DB_LIST_SHADOW,
			&dbp,
			USR_DB_TBL(USR_PASSWD_CODE),
			cusername,
			cuid,
			&t_username,
			&t_epasswd,
			&t_uid,
			&t_gid,
			&t_gcos,
			&t_home_path,
			&t_shell,
			NULL,
			&t_min,
			&t_max,
			&t_warn,
			&t_inactive,
			&t_expire,
			NULL
			);
	if (stat < 0) {
		if (dbp->errno != DB_ERR_NO_ENTRY) {
			USR_RETURN_ERRORF(USR_ERR_VIEWPASSWD, ADM_FAILCLEAN,
					CL_USER_ERRS(USR_ERR_VIEWPASSWD),
					ZVAL(dbp->msg), dbp->errno);
		}
		USR_RETURN_ERRORF(USR_ERR_NOPASSWD, ADM_FAILCLEAN,
				CL_USER_ERRS(USR_ERR_NOPASSWD),
				NULL, 0);
	}

	USR_CCOPY(username, t_username);
	USR_CCOPY(uid,      t_uid);
	USR_CCOPY(gid,      t_gid);
	USR_CCOPY(gcos,     t_gcos);
	USR_CCOPY(shell,    t_shell);
	USR_CCOPY(min,      t_min);
	USR_CCOPY(max,      t_max);
	USR_CCOPY(warn,     t_warn);
	USR_CCOPY(inactive, t_inactive);

	if (t_expire != NULL)  {
		if (strcmp(t_expire, USR_VAL_NONE) != 0) {
			stat = _usr_days2date(&arg2, t_expire, expire);
			if (stat == -1) {
			    if (arg2 != 0) {
				USR_RETURN_ERRORF(USR_ERR_CONVDAYS, ADM_FAILCLEAN,
					  CL_USER_ERRS(USR_ERR_CONVDAYS),
				          ZVAL(strerror(arg2)), arg2);
			    } else {
				USR_RETURN_ERRORF(USR_ERR_BADDAYS, ADM_FAILCLEAN,
					  CL_USER_ERRS(USR_ERR_BADDAYS),
				          ZVAL(t_expire), 0);
			    }
			}
		} else {
			strcpy(expire, t_expire);
		}
	}

	if ((ZSTRCMP(t_epasswd, USR_VAL_PASSWD_BLANK) == 0) ||
	    (ZSTRCMP(t_epasswd, USR_VAL_PASSWD_NONE) == 0) ||
	    (ZSTRCMP(t_epasswd, USR_VAL_PASSWD_LOCKED) == 0)) {
		USR_CCOPY(sp_passwd, t_epasswd);
		*epasswd = NULL;
	} else {
		USR_CCOPY(epasswd, t_epasswd);
		*sp_passwd = NULL;
	}

	if (ZSTRCMP(view, USR_VAL_VIEW_ALL) != 0) {
		return(ADM_SUCCESS);
	}

	/*
	 * Read the auto.home entry.
	 */

	USR_CCOPY(home_path, t_home_path);

	strcpy(temp, USR_DEF_AUTO_PREFIX);
	strcpy(temp + sizeof(USR_DEF_AUTO_PREFIX) - 1, username);
	if (ZSTRCMP(home_path, temp) == 0) {
		stat = list_table(USR_DB_NS_MASK(ns_code),
				db_server,
				domain,
				DB_LIST_SINGLE,
				&dbp,
				USR_DB_TBL(USR_AUTO_HOME_CODE),
				username,
				NULL,
				&t_auto_entry
				);
		if (stat < 0) {
		        if (dbp->errno != DB_ERR_NO_ENTRY) {
				USR_RETURN_ERRORF(USR_ERR_VIEWAUTOHOME,
					ADM_FAILCLEAN,
					CL_USER_ERRS(USR_ERR_VIEWAUTOHOME),
					ZVAL(dbp->msg), dbp->errno);
		        }
			strcpy(auto_home, USR_VAL_NO);
		} else {
			if (t_auto_entry != NULL) {
				stat2 = _usr_strsplit(t_auto_entry, USR_AUTO_SEP,
					home_server, home_path);
				if (stat2 != 2) {
					USR_RETURN_ERRORF(USR_ERR_VIEWAUTOHOME2,
					    ADM_FAILCLEAN,
					    CL_USER_ERRS(USR_ERR_VIEWAUTOHOME2),
					    ZVAL(t_auto_entry), 0);
				}
				strcpy(auto_home, USR_VAL_YES);
			} else {
				strcpy(auto_home, USR_VAL_NO);
			}
		}
	} else {
		strcpy(auto_home, USR_VAL_NO);
	}

	/*
	 * Read the mail alias.
	 */

	stat = list_table(USR_DB_NS_MASK(ns_code),
			db_server,
			domain,
			DB_LIST_SINGLE,
			&dbp,
			USR_DB_TBL(USR_MAIL_ALIASES_CODE),
			username,
			NULL,
			&t_alias,
			NULL,
			NULL
			);
	if (stat < 0) {
		if (dbp->errno != DB_ERR_NO_ENTRY) {
			USR_RETURN_ERRORF(USR_ERR_VIEWALIAS, ADM_FAILCLEAN,
					CL_USER_ERRS(USR_ERR_VIEWALIAS),
					ZVAL(dbp->msg), dbp->errno);
		}
		strcpy(mail_server, USR_VAL_NONE);
	} else {
		if (t_alias != NULL) {
			stat2 = _usr_strsplit(t_alias, USR_ALIAS_SEP,
					temp, mail_server);
			if (stat2 != 2) {
				strcpy(mail_server, USR_VAL_NONE);
			}
		} else {
			strcpy(mail_server, USR_VAL_NONE);
		}
	}

	/*
	 * Read the secondary group list.
	 */

	stat = list_user_groups(USR_DB_NS_MASK(ns_code),
				domain,
				&dbp,
				username,
				groups,
				NULL
				);
	if (stat < 0) {
		USR_RETURN_ERRORF(USR_ERR_VIEWGROUP, ADM_FAILCLEAN,
				CL_USER_ERRS(USR_ERR_VIEWGROUP),
				ZVAL(dbp->msg), dbp->errno);
	}

	/*
	 * Read the NIS+ credentials.
	 */

	if (ns_code != USR_NIS_PLUS) {
		return(ADM_SUCCESS);
	}

	stat =  _usr_gen_cred(&ecode,
				cname,
				netname,
				username,
				uid,
				domain
				);
	if (stat != ADM_SUCCESS) {
		USR_RETURN_ERRORF(USR_ERR_GENCNAME, ADM_FAILCLEAN,
				CL_USER_ERRS(USR_ERR_GENCNAME), NULL, ecode);
	}

	stat = list_table(USR_DB_NS_MASK(ns_code),
			db_server,
			domain,
			DB_LIST_SINGLE,
			&dbp,
			USR_DB_TBL(USR_CRED_CODE),
			cname,
			USR_NIS_LOCAL,
			uid,
			NULL,
			NULL,
			NULL,
			NULL,
			NULL
			);
	if (stat < 0) {
		if (dbp->errno != DB_ERR_NO_ENTRY) {
			USR_RETURN_ERRORF(USR_ERR_VIEWCRED1, ADM_FAILCLEAN,
					CL_USER_ERRS(USR_ERR_VIEWCRED1),
					ZVAL(dbp->msg), dbp->errno);
		}
		strcpy(cred, USR_VAL_NO);
		return(ADM_SUCCESS);
	}

	if ((ZSTRCMP(epasswd, USR_VAL_PASSWD_BLANK) == 0) ||
	    (ZSTRCMP(epasswd, USR_VAL_PASSWD_NONE) == 0) ||
	    (ZSTRCMP(epasswd, USR_VAL_PASSWD_LOCKED) == 0)) {
		strcpy(cred, USR_VAL_YES);
		return(ADM_SUCCESS);
	}

	stat = list_table(USR_DB_NS_MASK(ns_code),
			db_server,
			domain,
			DB_LIST_SINGLE,
			&dbp,
			USR_DB_TBL(USR_CRED_CODE),
			cname,
			USR_NIS_DES,
			netname,
			NULL,
			NULL,
			NULL,
			NULL,
			NULL
			);
	if (stat < 0) {
		if (dbp->errno != DB_ERR_NO_ENTRY) {
			USR_RETURN_ERRORF(USR_ERR_VIEWCRED2, ADM_FAILCLEAN,
					CL_USER_ERRS(USR_ERR_VIEWCRED2),
					ZVAL(dbp->msg), dbp->errno);
		}
		strcpy(cred, USR_VAL_NO);
	} else {
		strcpy(cred, USR_VAL_YES);
	}

	return(ADM_SUCCESS);
}

/*
 * USR_ADD_USER:
 *
 *	Create a new user account having the specified attributes.
 *	Defaults are supplied where possible for any missing (NULL)
 *	arguments.
 *
 *	ADM_SUCCESS is returned if the operation is successful.  If not
 *	successful, ADM_FAILURE is returned along with an appropriate
 *	error code, message, and failure cleanliness status.
 */

int
usr_add_user(
	int	*err_code,
	int	*err_clean,
	char	*err_msg,
	char	*ns,
	char	*domain,
	char	*db_server,
	char	*username,
	char	*gcos,
	char	*sp_passwd,
	char	*passwd,
	char	*uid,
	char	*gid,
	char	*groups,
	char	*shell,
	char	*min,
	char	*max,
	char	*warn,
	char	*inactive,
	char	*expire,
	char	*home_create,
	char	*home_server,
	char	*home_path,
	char	*home_mode,
	char	*skel_path,
	char	*auto_home,
	char	*mail_server,
	char	*cred,
	char	*root_update
	)
{
	int ns_code;
	char r_username[MAXPATHLEN+1];
	char r_uid[MAXPATHLEN+1];
	char r_mail_server[MAXHOSTNAMELEN+1];
	char r_home_server[MAXHOSTNAMELEN+1];
	char r_home_path[MAXPATHLEN+1];
	char epasswd[MAXPATHLEN+1];
	char pubkey[HEXKEYBYTES+1];
	char seckey[HEXKEYBYTES+1];
	char eseckey[HEXKEYBYTES+KEYCHECKSUMSIZE+1];

	int merr;
	u_int metype;
	int ecode;
	int eclean;
	char *emsg;
	char ebuf[USR_MAX_ERR_SIZE+1];
	char *arg1;
	int arg2;
	int stat;
	int stat2;

	char *cuid		= NULL;
	char *cusername		= NULL;
	char *delete_home	= NULL;
	char *delete_mbox	= NULL;
	char *view		= NULL;

	stat = _usr_validate_input(USR_LSCOPE_REQ | USR_NID_REQ,
				&ecode,
				&emsg,
				&arg1,
				&arg2,
				&ns_code,
				ns,
				domain,
				db_server,
				username,
				gcos,
				sp_passwd,
				passwd,
				uid,
				gid,
				groups,
				shell,
				min,
				max,
				warn,
				inactive,
				expire,
				home_server,
				home_path,
				home_mode,
				skel_path,
				auto_home,
				mail_server,
				cred,
				cuid,
				cusername,
				home_create,
				delete_home,
				delete_mbox,
				root_update,
				view
				);
	if (stat != ADM_SUCCESS) {
		USR_RETURN_ERRORF(ecode, ADM_FAILCLEAN, emsg, arg1, arg2);
	}

	_usr_supply_defaults(ns_code,
				NULL,
				&ns,
				&domain,
				&db_server,
				&username,
				&gcos,
				&sp_passwd,
				&passwd,
				&uid,
				&gid,
				&groups,
				&shell,
				&min,
				&max,
				&warn,
				&inactive,
				&expire,
				&home_server,
				&home_path,
				&home_mode,
				&skel_path,
				&auto_home,
				&mail_server,
				&cred,
				&cuid,
				&cusername,
				&home_create,
				&delete_home,
				&delete_mbox,
				&root_update,
				&view
				);

	_usr_encrypt_password(sp_passwd, passwd, epasswd);

	stat = _usr_gen_keys(&ecode,
				pubkey,
				seckey,
				eseckey,
				sp_passwd,
				passwd
				);
	if (stat != ADM_SUCCESS) {
		USR_RETURN_ERRORF(USR_ERR_GENKEY, ADM_FAILCLEAN,
				CL_USER_ERRS(USR_ERR_GENKEY), NULL, ecode);
	}

	stat = invoke_add_db(err_code,
				err_clean,
				err_msg,
				ns_code,
				ns,
				domain,
				db_server,
				username,
				gcos,
				epasswd,
				uid,
				gid,
				groups,
				shell,
				min,
				max,
				warn,
				inactive,
				expire,
				home_server,
				home_path,
				home_mode,
				auto_home,
				mail_server,
				cred,
				pubkey,
				seckey,
				eseckey,
				root_update
				);
	if (stat != ADM_SUCCESS) {
		return(ADM_FAILURE);
	}

	if ((ZSTRCMP(home_create, USR_VAL_YES) == 0) &&
	    (ZSTRCMP(home_path, "") > 0) &&
	    (strcmp(home_path, USR_VAL_NONE) != 0)) {
		stat = invoke_home_dir_setup(err_code,
					err_clean,
					err_msg,
					&merr,
					&metype,
					uid,
					gid,
					home_server,
					home_path,
					home_mode,
					skel_path
					);
		if (stat != ADM_SUCCESS) {
			if (*err_clean == ADM_FAILCLEAN) {
				stat2 = invoke_delete_db(&ecode,
							&eclean,
							ebuf,
							r_username,
							r_uid,
							r_mail_server,
							r_home_server,
							r_home_path,
							ns_code,
							ns,
							domain,
							db_server,
							username,
							uid,
							root_update
							);
				if (stat2 != ADM_SUCCESS) {
					*err_clean = ADM_FAILDIRTY;
				}
			}
			return(ADM_FAILURE);
		}
	}

	return(ADM_SUCCESS);
}

/*
 * USR_MODIFY_USER:
 *
 *	Modify the attributes of a user account.  Only the specified
 *	attributes (indicated by a non-NULL pointer) are modified
 *	by this routine.
 *
 *	ADM_SUCCESS is returned if the operation is successful.  If not
 *	successful, ADM_FAILURE is returned along with an appropriate
 *	error code, message, and failure cleanliness status.
 */

int
usr_modify_user(
	int	*err_code,
	int	*err_clean,
	char	*err_msg,
	char	*ns,
	char	*domain,
	char	*db_server,
	char	*cusername,
	char	*cuid,
	char	*username,
	char	*gcos,
	char	*sp_passwd,
	char	*passwd,
	char	*uid,
	char	*gid,
	char	*groups,
	char	*shell,
	char	*min,
	char	*max,
	char	*warn,
	char	*inactive,
	char	*expire,
	char	*home_server,
	char	*home_path,
	char	*home_mode,
	char	*skel_path,
	char	*auto_home,
	char	*mail_server,
	char	*cred,
	char	*root_update
	)
{
	int ns_code;
	char r_uid[MAXPATHLEN+1];
	char r_home_server[MAXHOSTNAMELEN+1];
	char r_home_path[MAXPATHLEN+1];
	char epasswd[MAXPATHLEN+1];
	char pubkey[HEXKEYBYTES+1];
	char seckey[HEXKEYBYTES+1];
	char eseckey[HEXKEYBYTES+KEYCHECKSUMSIZE+1];
	char *epwp;
	char *pkp;
	char *eskp;
	int merr;
	u_int metype;
	int ecode;
	int eclean;
	char *emsg;
	char *arg1;
	int arg2;
	int stat;
	int stat2;

	char *home_create	= NULL;
	char *delete_home	= NULL;
	char *delete_mbox	= NULL;
	char *view		= NULL;

	stat = _usr_validate_input(USR_LSCOPE_REQ | USR_CID_REQ,
				&ecode,
				&emsg,
				&arg1,
				&arg2,
				&ns_code,
				ns,
				domain,
				db_server,
				username,
				gcos,
				sp_passwd,
				passwd,
				uid,
				gid,
				groups,
				shell,
				min,
				max,
				warn,
				inactive,
				expire,
				home_server,
				home_path,
				home_mode,
				skel_path,
				auto_home,
				mail_server,
				cred,
				cuid,
				cusername,
				home_create,
				delete_home,
				delete_mbox,
				root_update,
				view
				);
	if (stat != ADM_SUCCESS) {
		USR_RETURN_ERRORF(ecode, ADM_FAILCLEAN, emsg, arg1, arg2);
	}

	if (sp_passwd != NULL) {
		epwp = sp_passwd;
		pkp  = NULL;
		eskp = NULL;
	} else if (passwd != NULL) {
		_usr_encrypt_password(sp_passwd, passwd, epasswd);
		stat = _usr_gen_keys(&ecode,
					pubkey,
					seckey,
					eseckey,
					sp_passwd,
					passwd
					);
		if (stat != ADM_SUCCESS) {
			USR_RETURN_ERRORF(USR_ERR_GENKEY, ADM_FAILCLEAN,
				CL_USER_ERRS(USR_ERR_GENKEY), NULL, ecode);
		}
		epwp = epasswd;
		pkp  = pubkey;
		eskp = eseckey;
	} else {
		epwp = NULL;
		pkp  = NULL;
		eskp = NULL;
	}

	stat = invoke_modify_db(err_code,
				err_clean,
				err_msg,
				r_uid,
				r_home_server,
				r_home_path,
				ns_code,
				ns,
				domain,
				db_server,
				cusername,
				cuid,
				username,
				gcos,
				passwd,
				epwp,
				uid,
				gid,
				groups,
				shell,
				min,
				max,
				warn,
				inactive,
				expire,
				home_server,
				home_path,
				auto_home,
				mail_server,
				cred,
				pkp,
				eskp,
				root_update
				);
	if (stat != ADM_SUCCESS) {
		return(ADM_FAILURE);
	}

	if (home_mode != NULL) {
		if (r_home_path[0] != NULL) {
			stat = invoke_home_dir_modify(err_code,
						err_clean,
						err_msg,
						&merr,
						&metype,
						r_home_server,
						r_home_path,
						r_uid,
						home_mode
						);
			if (stat != ADM_SUCCESS) {
				return(ADM_FAILURE);
			}
		} else {
			USR_RETURN_ERRORF(USR_ERR_NOHOME, ADM_FAILDIRTY,
					CL_USER_ERRS(USR_ERR_NOHOME),
					NULL, 0);
		}
	}

	return(ADM_SUCCESS);
}

/*
 * USR_DELETE_USER:
 *
 *	Delete a user account including the user's system database
 *	entries, (optionally) their home directory, and (optionally)
 *	their mailbox.
 *
 *	ADM_SUCCESS is returned if the operation is successful.  If not
 *	successful, ADM_FAILURE is returned along with an appropriate
 *	error code, message, and failure cleanliness status.
 */

int
usr_delete_user(
	int	*err_code,
	int	*err_clean,
	char	*err_msg,
	char	*ns,
	char	*domain,
	char	*db_server,
	char	*cusername,
	char	*cuid,
	char	*delete_home,
	char	*delete_mbox,
	char	*root_update
	)
{
	int ns_code;
	char r_username[MAXPATHLEN+1];
	char r_uid[MAXPATHLEN+1];
	char r_mail_server[MAXHOSTNAMELEN+1];
	char r_home_server[MAXHOSTNAMELEN+1];
	char r_home_path[MAXPATHLEN+1];
	int merr;
	u_int metype;
	int ecode;
	int eclean;
	char *emsg;
	char *arg1;
	int arg2;
	int stat;
	int stat2;

	char *uid		= NULL;
	char *username		= NULL;
	char *gcos		= NULL;
	char *sp_passwd		= NULL;
	char *passwd		= NULL;
	char *gid		= NULL;
	char *groups		= NULL;
	char *shell		= NULL;
	char *min		= NULL;
	char *max		= NULL;
	char *warn		= NULL;
	char *inactive		= NULL;
	char *expire		= NULL;
	char *home_create	= NULL;
	char *home_server	= NULL;
	char *home_path		= NULL;
	char *home_mode		= NULL;
	char *skel_path		= NULL;
	char *auto_home		= NULL;
	char *mail_server	= NULL;
	char *cred		= NULL;
	char *view		= NULL;

	stat = _usr_validate_input(USR_LSCOPE_REQ | USR_CID_REQ,
				&ecode,
				&emsg,
				&arg1,
				&arg2,
				&ns_code,
				ns,
				domain,
				db_server,
				username,
				gcos,
				sp_passwd,
				passwd,
				uid,
				gid,
				groups,
				shell,
				min,
				max,
				warn,
				inactive,
				expire,
				home_server,
				home_path,
				home_mode,
				skel_path,
				auto_home,
				mail_server,
				cred,
				cuid,
				cusername,
				home_create,
				delete_home,
				delete_mbox,
				root_update,
				view
				);
	if (stat != ADM_SUCCESS) {
		USR_RETURN_ERRORF(ecode, ADM_FAILCLEAN, emsg, arg1, arg2);
	}

	_usr_supply_defaults(ns_code,
				NULL,
				&ns,
				&domain,
				&db_server,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				&cuid,
				&cusername,
				NULL,
				&delete_home,
				&delete_mbox,
				&root_update,
				NULL
				);

	r_username[0]    = NULL;
	r_uid[0]         = NULL;
	r_mail_server[0] = NULL;
	r_home_server[0] = NULL;
	r_home_path[0]   = NULL;
	stat = invoke_delete_db(err_code,
				err_clean,
				err_msg,
				r_username,
				r_uid,
				r_mail_server,
				r_home_server,
				r_home_path,
				ns_code,
				ns,
				domain,
				db_server,
				cusername,
				cuid,
				root_update
				);
	if (stat != ADM_SUCCESS) {
		return(ADM_FAILURE);
	}

	if ((ZSTRCMP(delete_home, USR_VAL_YES) == 0) &&
	    (ZSTRCMP(r_home_path, "") > 0)) {
		stat = invoke_home_dir_removal(err_code,
					err_clean,
					err_msg,
					&merr,
					&metype,
					r_home_server,
					r_home_path,
					r_uid
					);
		if ((stat != ADM_SUCCESS) &&
		    ((merr != DIR_ERR_MISSING) || (metype != ADM_ERR_CLASS))) {
			*err_clean = ADM_FAILDIRTY;
			return(ADM_FAILURE);
		}
	}

	if ((ZSTRCMP(delete_mbox, USR_VAL_YES) == 0) &&
	    (ZSTRCMP(r_mail_server, "") > 0)) {
		stat = invoke_mbox_removal(err_code,
					err_clean,
					err_msg,
					&merr,
					&metype,
					r_username,
					r_uid,
					r_mail_server
					);
		if ((stat != ADM_SUCCESS) &&
		    ((merr != DIR_ERR_MISSING) || (metype != ADM_ERR_CLASS))) {
			*err_clean = ADM_FAILDIRTY;
			return(ADM_FAILURE);
		}
	}

	return(ADM_SUCCESS);

}

/*
 * USR_VIEW_USER:
 *
 *	Retrieve the attributes for the specified user account.  Values
 *	are returned at the specified addresses.  A NULL string is
 *	returned for any missing attributes.
 *
 *	ADM_SUCCESS is returned if the operation is successful.  If not
 *	successful, ADM_FAILURE is returned along with an appropriate
 *	error code, message, and failure cleanliness status.
 */

int
usr_view_user(
	int	*err_code,
	int	*err_clean,
	char	*err_msg,
	char	*ns,
	char	*domain,
	char	*db_server,
	char	*cusername,
	char	*cuid,
	char	*view,
	char	*username,
	char	*gcos,
	char	*sp_passwd,
	char	*epasswd,
	char	*uid,
	char	*gid,
	char	*groups,
	char	*shell,
	char	*min,
	char	*max,
	char	*warn,
	char	*inactive,
	char	*expire,
	char	*home_server,
	char	*home_path,
	char	*home_mode,
	char	*auto_home,
	char	*mail_server,
	char	*cred
	)
{
	int ns_code;
	int merr;
	u_int metype;
	int ecode;
	int eclean;
	char *emsg;
	char *arg1;
	int arg2;
	int stat;
	int stat2;

	stat = _usr_validate_input(USR_FSCOPE_REQ | USR_CID_REQ,
				&ecode,
				&emsg,
				&arg1,
				&arg2,
				&ns_code,
				ns,
				domain,
				db_server,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				cuid,
				cusername,
				NULL,
				NULL,
				NULL,
				NULL,
				view
				);
	if (stat != ADM_SUCCESS) {
		USR_RETURN_ERRORF(ecode, ADM_FAILCLEAN, emsg, arg1, arg2);
	}

	_usr_supply_defaults(ns_code,
				USR_VAL_VIEW_BASIC,
				&ns,
				&domain,
				&db_server,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				&cuid,
				&cusername,
				NULL,
				NULL,
				NULL,
				NULL,
				&view
				);

	*username	= NULL;
	*gcos		= NULL;
	*sp_passwd	= NULL;
	*epasswd	= NULL;
	*uid		= NULL;
	*gid		= NULL;
	*groups		= NULL;
	*shell		= NULL;
	*min		= NULL;
	*max		= NULL;
	*warn		= NULL;
	*inactive	= NULL;
	*expire		= NULL;
	*home_server	= NULL;
	*home_path	= NULL;
	*home_mode	= NULL;
	*auto_home	= NULL;
	*mail_server	= NULL;
	*cred		= NULL;

	stat = invoke_view_db(err_code,
				err_clean,
				err_msg,
				ns_code,
				ns,
				domain,
				db_server,
				cusername,
				cuid,
				view,
				username,
				gcos,
				sp_passwd,
				epasswd,
				uid,
				gid,
				groups,
				shell,
				min,
				max,
				warn,
				inactive,
				expire,
				home_server,
				home_path,
				auto_home,
				mail_server,
				cred
				);
	if (stat != ADM_SUCCESS) {
		return(ADM_FAILURE);
	}

	if (strcmp(home_path, USR_VAL_NONE) != 0) {
		stat = invoke_home_dir_view(err_code,
						err_clean,
						err_msg,
						&merr,
						&metype,
						home_server,
						home_path,
						home_mode
						);
		if ((stat != ADM_SUCCESS) &&
		    (((merr != DIR_ERR_MISSING) || (metype != ADM_ERR_CLASS)) &&
		     ((merr != ADM_ERR_NOAGENT) || (metype != ADM_ERR_SYSTEM)))) {
			return(ADM_FAILURE);
		}
	}

	return(ADM_SUCCESS);
}

/*
 * USR_LIST_USERS:
 *
 *	List the set of existing users and their attributes.  This
 *	routine forms the initialization portion of the list.  The
 *	caller should then invoke the usr_next_user() routine to
 *	retrieve each successive entry in the list.  The attributes
 *	that will be returned by the usr_next_user() routine are
 *	controlled by the "view" parameter, which should have the
 *	same value for both the invocation of this routine and 
 *	usr_next_user().
 *
 *	If successful, ADM_SUCCESS is returned and nitems is set to
 *	the number of entries in the list.  If not successful,
 *	ADM_FAILURE is returned along with an appropriate error code,
 *	message, and failure cleanliness status.
 */

int
usr_list_users(
	int	*err_code,
	int	*err_clean,
	char	*err_msg,
	char	*ns,
	char	*domain,
	char	*db_server,
	char	*view,
	int	*nitems
	)
{
	int ns_code;
	int ecode;
	int eclean;
	char *emsg;
	char *arg1;
	int arg2;
	int stat;
	int stat2;
	Db_error *dbp;

	stat = _usr_validate_input(USR_FSCOPE_REQ,
				&ecode,
				&emsg,
				&arg1,
				&arg2,
				&ns_code,
				ns,
				domain,
				db_server,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL,
				view
				);
	if (stat != ADM_SUCCESS) {
		USR_RETURN_ERRORF(ecode, ADM_FAILCLEAN, emsg, arg1, arg2);
	}

	if (ZSTRCMP(view, USR_VAL_VIEW_ALL) == 0) {
		USR_RETURN_ERRORF(USR_ERR_VIEWNOTIMPL, ADM_FAILCLEAN,
			CL_USER_ERRS(USR_ERR_VIEWNOTIMPL), ZVAL(view), 0);
	}

	stat = list_table(USR_DB_NS_MASK(ns_code),
			db_server,
			domain,
			(ZSTRCMP(view, USR_VAL_VIEW_MINIMAL) == 0 ?
				0 : DB_LIST_SHADOW),
			&dbp,
			USR_DB_TBL(USR_PASSWD_CODE),
			NULL,
			NULL
			);
	if (stat == -1) {
		USR_RETURN_ERRORF(USR_ERR_LISTPASSWD, ADM_FAILCLEAN,
			CL_USER_ERRS(USR_ERR_LISTPASSWD),
			ZVAL(dbp->msg), dbp->errno);
	}
	*nitems = stat;

	return(ADM_SUCCESS);
}

/*
 * USR_NEXT_USER:
 *
 *	Retrieve the next entry from the list of existing users.  This
 *	routine is the companion of usr_list_users() and should be
 *	invoked after that routine in order to retieve the successive
 *	entries in the list.  Pointers to the attribute values for
 *	the retrieved user entry are returned at the specified locations
 *	(or a NULL pointer for any missing attribute).  The set of
 *	attributes that will be returned are controlled by the
 *	"view" parameter, which should have the same value for both
 *	the invocations of this routine and usr_list_users().
 *
 *	ADM_SUCCESS is returned if the operation is successful.  If not
 *	successful, ADM_FAILURE is returned along with an appropriate
 *	error code, message, and failure cleanliness status.
 */

int
usr_next_user(
	int	*err_code,
	int	*err_clean,
	char	*err_msg,
	char	*ns,
	char	*domain,
	char	*db_server,
	char	*view,
	char	**username,
	char	**gcos,
	char	**sp_passwd,
	char	**epasswd,
	char	**uid,
	char	**gid,
	char	**groups,
	char	**shell,
	char	**min,
	char	**max,
	char	**warn,
	char	**inactive,
	char	**expire,
	char	**home_server,
	char	**home_path,
	char	**home_mode,
	char	**auto_home,
	char	**mail_server,
	char	**cred
	)
{
	char *expdays;
	char *pwp;
	Db_error *dbp;
	int arg2;
	int stat;

	static char expdate[MAXPATHLEN+1];

	*username	= NULL;
	*gcos		= NULL;
	*sp_passwd	= NULL;
	*epasswd	= NULL;
	*uid		= NULL;
	*gid		= NULL;
	*groups		= NULL;
	*shell		= NULL;
	*min		= NULL;
	*max		= NULL;
	*warn		= NULL;
	*inactive	= NULL;
	*expire		= NULL;
	*home_server	= NULL;
	*home_path	= NULL;
	*home_mode	= NULL;
	*auto_home	= NULL;
	*mail_server	= NULL;
	*cred		= NULL;

	pwp = NULL;

	stat = get_next_entry(&dbp,
			USR_DB_TBL(USR_PASSWD_CODE),
			username,
			&pwp,
			uid,
			gid,
			gcos,
			NULL,
			shell,
			NULL,
			min,
			max,
			warn,
			inactive,
			&expdays,
			NULL
			);
	if (stat < 0) {
		USR_RETURN_ERRORF(USR_ERR_LISTPASSWD2, ADM_FAILCLEAN,
				CL_USER_ERRS(USR_ERR_LISTPASSWD2),
				ZVAL(dbp->msg), dbp->errno);
	}
	if (stat == 0) {
		USR_RETURN_ERRORF(USR_ERR_NOMOREUSERS, ADM_FAILCLEAN,
				CL_USER_ERRS(USR_ERR_NOMOREUSERS),
				NULL, 0);
	}

	if (expdays != NULL)  {
		if (strcmp(expdays, USR_VAL_NONE) != 0) {
			stat = _usr_days2date(&arg2, expdays, expdate);
			if (stat == -1) {
			    if (arg2 != 0) {
				USR_RETURN_ERRORF(USR_ERR_CONVDAYS, ADM_FAILCLEAN,
					  CL_USER_ERRS(USR_ERR_CONVDAYS),
				          ZVAL(strerror(arg2)), arg2);
			    } else {
				USR_RETURN_ERRORF(USR_ERR_BADDAYS, ADM_FAILCLEAN,
					  CL_USER_ERRS(USR_ERR_BADDAYS),
				          ZVAL(expdays), 0);
			    }
			}
		} else {
			strcpy(expdate, expdays);
		}
		*expire = expdate;
	}

	if ((ZSTRCMP(pwp, USR_VAL_PASSWD_BLANK) == 0) ||
	    (ZSTRCMP(pwp, USR_VAL_PASSWD_NONE) == 0) ||
	    (ZSTRCMP(pwp, USR_VAL_PASSWD_LOCKED) == 0)) {
		*sp_passwd = pwp;
		*epasswd = NULL;
	} else {
		*epasswd = pwp;
		*sp_passwd = NULL;
	}

	return(ADM_SUCCESS);
}

#endif /* !_ADMUSR_C */

