/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _VIEW_DB_ENTRIES_C
#define _VIEW_DB_ENTRIES_C

#pragma	ident	"@(#)view_db_entries.c	1.3	92/08/20 SMI"

/*
 * view_db_entries - method to retrieve the attributes for a user
 *		     account from the system databases.
 *
 * NOTE: This method is an internal USER class method and is not
 *	 intended to be invoked outside of the high level USER
 *	 methods.  As such, it does not perform validation on
 *	 its input.
 */

#include <netdb.h>
#include <admin/adm_fw.h>
#include "cl_user_parms.h"
#include "cl_user_errs.h"
#include "admusr.h"
#include "admusr_impl.h"

/*
 * Macro to conditionally return a formatted argument from the method.
 */

#define USR_CRETURN_ARG(name, vp)					\
									\
      { int _usr_stat;							\
	if (*vp != NULL) {						\
	    _usr_stat = adm_args_set(name, ADM_STRING, strlen(vp), vp);	\
	    if (_usr_stat != ADM_SUCCESS) {				\
		adm_err_setf(ADM_NOCATS, USR_ERR_SETA,			\
			     CL_USER_ERRS(USR_ERR_SETA), name, _usr_stat); \
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);		\
		exit(ADM_FAILURE);					\
	    }								\
	}								\
      }

/*
 * Macro to return a formatted argument from the method.
 */

#define USR_RETURN_ARG(name, vp)					\
									\
      { int _usr_stat;							\
	_usr_stat = adm_args_set(name, ADM_STRING, strlen(vp), vp);	\
	if (_usr_stat != ADM_SUCCESS) {					\
		adm_err_setf(ADM_NOCATS, USR_ERR_SETA,			\
			     CL_USER_ERRS(USR_ERR_SETA), name, _usr_stat); \
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);		\
		exit(ADM_FAILURE);					\
	}								\
      }

main()
{
	int	 err_code;
	int	 err_clean;
	char	*err_msg;
	char	 err_buf[USR_MAX_ERR_SIZE+1];
	char	*arg1;
	int	 arg2;
	char	*ns;
	char	*domain;
	char	*db_server;
	char	*username;
	char	*gcos;
	char	*sp_passwd;
	char	*passwd;
	char	*epasswd;
	char	*uid;
	char	*gid;
	char	*groups;
	char	*shell;
	char	*min;
	char	*max;
	char	*warn;
	char	*inactive;
	char	*expire;
	char	*home_server;
	char	*home_path;
	char	*home_mode;
	char	*skel_path;
	char	*auto_home;
	char	*mail_server;
	char	*cred;
	char	*cuid;
	char	*cusername;
	char	*home_create;
	char	*delete_home;
	char	*delete_mbox;
	char	*root_update;
	char	*view;
	char	*pubkey;
	char	*eseckey;
	char	r_username[MAXPATHLEN+1];
	char	r_gcos[USR_MAXFIELDLEN+1];
	char	r_sp_passwd[MAXPATHLEN+1];
	char	r_epasswd[MAXPATHLEN+1];
	char	r_uid[MAXPATHLEN+1];
	char	r_gid[MAXPATHLEN+1];
	char	r_groups[USR_MAXFIELDLEN+1];
	char	r_shell[MAXPATHLEN+1];
	char	r_min[MAXPATHLEN+1];
	char	r_max[MAXPATHLEN+1];
	char	r_warn[MAXPATHLEN+1];
	char	r_inactive[MAXPATHLEN+1];
	char	r_expire[MAXPATHLEN+1];
	char	r_home_server[MAXHOSTNAMELEN+1];
	char	r_home_path[MAXPATHLEN+1];
	char	r_auto_home[MAXPATHLEN+1];
	char	r_mail_server[MAXHOSTNAMELEN+1];
	char	r_cred[MAXPATHLEN+1];
	int ns_code;
	int stat;

	stat = adm_init();
	if (stat != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS, USR_ERR_FW, CL_USER_ERRS(USR_ERR_FW),
				"adm_init", stat);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	stat = _usr_get_input(&err_code,
				&err_msg,
				&arg1,
				&arg2,
				&ns,
				&domain,
				&db_server,
				&username,
				&gcos,
				&sp_passwd,
				&passwd,
				&epasswd,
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
				&view,
				&pubkey,
				&eseckey
				);
	if (stat != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS, err_code, err_msg, arg1, arg2);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	stat = _usr_ns2code(&err_code,
			&arg1,
			&ns_code,
			ns);
	if (stat != ADM_SUCCESS) {
		adm_err_setf(ADM_NOCATS, err_code, CL_USER_ERRS(err_code),
				arg1, 0);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	stat = usr_view_db_entries(&err_code,
				&err_clean,
				err_buf,
				ns_code,
				ns,
				domain,
				db_server,
				cusername,
				cuid,
				view,
				r_username,
				r_gcos,
				r_sp_passwd,
				r_epasswd,
				r_uid,
				r_gid,
				r_groups,
				r_shell,
				r_min,
				r_max,
				r_warn,
				r_inactive,
				r_expire,
				r_home_server,
				r_home_path,
				r_auto_home,
				r_mail_server,
				r_cred
				);
	if (stat != ADM_SUCCESS) {
		adm_err_set(ADM_NOCATS, err_code, err_buf);
		adm_err_cleanup(ADM_NOCATS, err_clean);
		exit(ADM_FAILURE);
	}

	/*
	 * Return the user attributes.
	 */

	USR_CRETURN_ARG(USR_USERNAME_PAR, r_username);
	USR_CRETURN_ARG(USR_GCOS_PAR, r_gcos);
	if (r_sp_passwd[0] != NULL) {
		USR_RETURN_ARG(USR_SPECIAL_PASSWD_PAR, r_sp_passwd);
	} else if (r_epasswd[0] != NULL) {
		USR_RETURN_ARG(USR_EPASSWD_PAR, r_epasswd);
	} else {
		USR_RETURN_ARG(USR_SPECIAL_PASSWD_PAR, r_sp_passwd);
	}
	USR_CRETURN_ARG(USR_UID_PAR, r_uid);
	USR_CRETURN_ARG(USR_GID_PAR, r_gid);
	USR_CRETURN_ARG(USR_GROUPS_PAR, r_groups);
	USR_CRETURN_ARG(USR_SHELL_PAR, r_shell);
	USR_CRETURN_ARG(USR_MIN_PAR, r_min);
	USR_CRETURN_ARG(USR_MAX_PAR, r_max);
	USR_CRETURN_ARG(USR_WARN_PAR, r_warn);
	USR_CRETURN_ARG(USR_INACTIVE_PAR, r_inactive);
	USR_CRETURN_ARG(USR_EXPIRE_PAR, r_expire);
	USR_CRETURN_ARG(USR_HOME_SERVER_PAR, r_home_server);
	USR_CRETURN_ARG(USR_HOME_PATH_PAR, r_home_path);
	USR_CRETURN_ARG(USR_AUTO_HOME_PAR, r_auto_home);
	USR_CRETURN_ARG(USR_MAIL_SERVER_PAR, r_mail_server);
	USR_CRETURN_ARG(USR_CRED_PAR, r_cred);

	exit(ADM_SUCCESS);
}

#endif /* !_VIEW_DB_ENTRIES_C */

