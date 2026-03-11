/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _DELETE_DB_ENTRIES_C
#define _DELETE_DB_ENTRIES_C

#pragma	ident	"@(#)delete_db_entries.c	1.3	92/08/20 SMI"

/*
 * delete_db_entries - method to delete the attributes for a user
 *		       account from the system databases.
 *
 * NOTE: This method is an internal USER class method and is not
 *	 intended to be invoked outside of the high level USER
 *	 methods.  As such, it does not perform validation on
 *	 its input.
 */

#include <netdb.h>
#include <string.h>
#include <admin/adm_fw.h>
#include "cl_user_parms.h"
#include "cl_user_errs.h"
#include "admusr.h"
#include "admusr_impl.h"

/*
 * Macro to return a formatted argument from the method.
 */

#define USR_RETURN_ARG(name, vp, clean)					\
									\
      { int _usr_stat;							\
	_usr_stat = adm_args_set(name, ADM_STRING, strlen(vp), vp);	\
	if (_usr_stat != ADM_SUCCESS) {					\
		adm_err_setf(ADM_NOCATS, USR_ERR_SETA,			\
			     CL_USER_ERRS(USR_ERR_SETA), name, _usr_stat); \
		adm_err_cleanup(ADM_NOCATS, clean);			\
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
	char r_username[MAXPATHLEN+1];
	char r_uid[MAXPATHLEN+1];
	char r_mail_server[MAXHOSTNAMELEN+1];
	char r_home_server[MAXHOSTNAMELEN+1];
	char r_home_path[MAXPATHLEN+1];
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

	stat = usr_delete_db_entries(&err_code,
			&err_clean,
			err_buf,
			r_username,
			r_uid,
			r_mail_server,
			r_home_server,
			r_home_path,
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
		adm_err_set(ADM_NOCATS, err_code, err_buf);
		adm_err_cleanup(ADM_NOCATS, err_clean);
		exit(ADM_FAILURE);
	}

	if (r_username[0] != NULL) {
		USR_RETURN_ARG(USR_USERNAME_PAR, r_username, ADM_FAILDIRTY);
	}
	if (r_uid[0] != NULL) {
		USR_RETURN_ARG(USR_UID_PAR, r_uid, ADM_FAILDIRTY);
	}
	if (r_home_server[0] != NULL) {
		USR_RETURN_ARG(USR_HOME_SERVER_PAR, r_home_server,
				ADM_FAILDIRTY);
	}
	if (r_home_path[0] != NULL) {
		USR_RETURN_ARG(USR_HOME_PATH_PAR, r_home_path,
				ADM_FAILDIRTY);
	}
	if (r_mail_server[0] != NULL) {
		USR_RETURN_ARG(USR_MAIL_SERVER_PAR, r_mail_server,
				ADM_FAILDIRTY);
	}

	exit(ADM_SUCCESS);
}

#endif /* !_DELETE_DB_ENTRIES_C */

