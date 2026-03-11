/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _ADD_DB_ENTRIES_C
#define _ADD_DB_ENTRIES_C

#pragma	ident	"@(#)add_db_entries.c	1.2	92/08/20 SMI"

/*
 * add_db_entries - method to setup the attributes for a new user
 *		    account in the system databases.
 *
 * NOTE: This method is an internal USER class method and is not
 *	 intended to be invoked outside of the high level USER
 *	 methods.  As such, it does not perform validation on
 *	 its input.
 */

#include <admin/adm_fw.h>
#include "cl_user_parms.h"
#include "cl_user_errs.h"
#include "admusr.h"
#include "admusr_impl.h"

main()
{
	int	 err_code;
	int	 err_clean;
	char	*err_msg;
	char	err_buf[USR_MAX_ERR_SIZE+1];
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

	stat = usr_add_db_entries(&err_code,
			&err_clean,
			err_buf,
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
		adm_err_set(ADM_NOCATS, err_code, err_buf);
		adm_err_cleanup(ADM_NOCATS, err_clean);
		exit(ADM_FAILURE);
	}

	exit(ADM_SUCCESS);
}

#endif /* !_ADD_DB_ENTRIES_C */

