/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)admdb_mthd.c	1.5	92/08/04 SMI"

#include <stdlib.h>
#include <stdio.h>
#include <sys/types.h>
#include <admin/adm_fw.h>
#include <cl_database_parms.h>
#include <admdb.h>
#include <admdb_impl.h>
#include <admdb_msgs.h>

int
library_call(
	char *method_name)
{
	int action;
	int table_type;
	Db_error *db_err;
	ulong_t ns, flags = 0;
	char *domain;
	Table *tbl;
	struct tbl_trans_data *ttp;
	int i;
	char *iargs[MAX_ARGS], *oargs[MAX_ARGS];
	int (*fn)(ulong_t, char *, char *, ulong_t, Db_error **, Table *, ...);
	Adm_arg *argp;
	int status;
	int srchres = 0, rows;
	int compat_mode = 1;
	
	/* Hook for framework initialization */
	adm_init();
	
	for (table_type = 0; table_type < DB_NUM_TBLS; ++table_type) {
		ttp = adm_tbl_trans[table_type];
		for (action = 0; action < DB_NUM_ACTIONS; ++action) {
			if (!strcmp(method_name, ttp->actions[action].method))
				break;
		}
		if (action != DB_NUM_ACTIONS)
			break;
	}
	if ((tbl = table_of_type(table_type)) == NULL) {
		adm_err_setf(ADM_NOCATS, DB_CODE_AND_MSG(DB_ERR_NO_MEMORY),
		    method_name);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		return (ADM_FAILURE);
	}
	if (adm_args_geti(DB_NAMESERVICE_PAR, ADM_STRING, &argp) == ADM_SUCCESS) {
		if (!strcmp(argp->valuep, DB_VAL_NS_UFS))
			ns = DB_NS_UFS;
		else if (!strcmp(argp->valuep, DB_VAL_NS_NIS))
			ns = DB_NS_NIS;
		else if (!strcmp(argp->valuep, DB_VAL_NS_NIS_PLUS))
			ns = DB_NS_NISPLUS;
		else if (!strcmp(argp->valuep, DB_VAL_NS_ALL))
			ns = DB_NS_ALL;
		else {
			adm_err_setf(ADM_NOCATS, 
			    DB_CODE_AND_MSG(DB_ERR_BAD_NAMESERVICE),
			    method_name, argp->valuep);
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			return (ADM_FAILURE);
		}
	} else {
		adm_err_setf(ADM_NOCATS, DB_CODE_AND_MSG(DB_ERR_REQ_PAR),
		    method_name, DB_NAMESERVICE_PAR);
                adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		return (ADM_FAILURE);
	}
	if (adm_args_geti(DB_DOMAIN_PAR, ADM_STRING, &argp) == ADM_SUCCESS) {
		domain = argp->valuep;
	} else {
		domain = NULL;
	}
	if (adm_args_geti(DB_DISABLE_LOCKING_PAR, ADM_STRING, &argp) == ADM_SUCCESS) {
		flags |= DB_DISABLE_LOCKING;
	}
	if (adm_args_geti(DB_ADDFLAG_PAR, ADM_STRING, &argp) == ADM_SUCCESS) {
		if (!strcmp(argp->valuep, DB_VAL_ADDONLY))
			flags |= DB_ADD;
		else if (!strcmp(argp->valuep, DB_VAL_OVERWRITEONLY))
			flags |= DB_MODIFY;
		else if (!strcmp(argp->valuep, DB_VAL_ADD_OVERWRITE))
			flags |= DB_ADD_MODIFY;
		else {
			adm_err_setf(ADM_NOCATS, 
			    DB_CODE_AND_MSG(DB_ERR_BAD_VAL),
			    method_name, argp->valuep, DB_ADDFLAG_PAR);
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			return(ADM_FAILURE);
		}
	} else {
		flags |= DB_ADD_MODIFY;
	}
	if (adm_args_geti(DB_SORT_LIST_PAR, ADM_STRING, &argp) == ADM_SUCCESS) {
		flags |= DB_SORT_LIST;
	}
	if (adm_args_geti(DB_LIST_SHADOW_PAR, ADM_STRING, &argp) == ADM_SUCCESS) {
		flags |= DB_LIST_SHADOW;
	}
	if (action == DB_GET) {
		flags |= DB_LIST_SINGLE;
	}
	
	for (i = 0; i < ttp->match_args.cnt; ++i) {
		if (adm_args_geti(ttp->match_args.at[i].name, ADM_STRING, &argp)
		    == ADM_SUCCESS) {
			iargs[i] = argp->valuep;
			compat_mode = 0;
		} else {
			iargs[i] = NULL;
		}
	}
	if (compat_mode) {	/* No new-style match arguments found, try old-style */
		for (i = 0; i < ttp->match_args.cnt; ++i) {
			if (adm_args_geti(ttp->match_args.at[i].compat_name, 
			    ADM_STRING, &argp) == ADM_SUCCESS) {
			    	if ((action != DB_SET) || ttp->match_args.at[i].fixed)
					iargs[i] = argp->valuep;
			}
		}
		if ((action == DB_GET) && (tbl->type == DB_PASSWD_TBL))
			flags |= DB_LIST_SHADOW;
	}
	
	for (i = 0; i < ttp->io_args.cnt; ++i) {
		if (adm_args_geti(ttp->io_args.at[i].name, ADM_STRING, &argp)
		    == ADM_SUCCESS) {
		    	oargs[i] = argp->valuep;
		} else {
			oargs[i] = NULL;
		}
	}

	if (action == DB_LIST) {
		status = list_table(ns, NULL, domain, flags, &db_err, tbl);
	} else if ((action == DB_GET) || (action == DB_SET)) {
		if (action == DB_SET) {
			fn = set_table_entry;
		} else {
			fn = list_table;
		}
		switch (table_type) {
		case DB_AUTO_HOME_TBL:
		case DB_BOOTPARAMS_TBL:
			status = (*fn)(ns, NULL, domain, flags, &db_err,
			    tbl, iargs[0], &oargs[0], &oargs[1]);
			break;
		case DB_CRED_TBL:
		case DB_SERVICES_TBL:
			status = (*fn)(ns, NULL, domain, flags, &db_err,
			    tbl, iargs[0], iargs[1], iargs[2], 
			    &oargs[0], &oargs[1], &oargs[2], &oargs[3], &oargs[4]);
			break;
		case DB_ETHERS_TBL:
			status = (*fn)(ns, NULL, domain, flags, &db_err,
			    tbl, iargs[0], iargs[1], &oargs[0], &oargs[1], 
			    &oargs[2]);
			break;
		case DB_MAIL_ALIASES_TBL:
			status = (*fn)(ns, NULL, domain, flags, &db_err,
			    tbl, iargs[0], &oargs[0], &oargs[1], &oargs[2], &oargs[3]);
			break;
		case DB_GROUP_TBL:
		case DB_HOSTS_TBL:
		case DB_NETWORKS_TBL:
		case DB_PROTOCOLS_TBL:
		case DB_RPC_TBL:
			status = (*fn)(ns, NULL, domain, flags, &db_err,
			    tbl, iargs[0], iargs[1], &oargs[0], &oargs[1], 
			    &oargs[2], &oargs[3]);
			break;
		case DB_LOCALE_TBL:
		case DB_NETGROUP_TBL:
		case DB_NETMASKS_TBL:
		case DB_TIMEZONE_TBL:
			status = (*fn)(ns, NULL, domain, flags, &db_err,
			    tbl, iargs[0], &oargs[0], &oargs[1], &oargs[2]);
			break;
		case DB_PASSWD_TBL:
			status = (*fn)(ns, NULL, domain, flags, &db_err,
			    tbl, iargs[0], iargs[1], &oargs[0], &oargs[1], 
			    &oargs[2], &oargs[3], &oargs[4], &oargs[5], &oargs[6], &oargs[7],
			    &oargs[8], &oargs[9], &oargs[10], &oargs[11], &oargs[12], 
			    &oargs[13]);
			break;
		}
	} else if (action == DB_REMOVE) {
		switch (ttp->match_args.cnt) {
		case 1:
			status = remove_table_entry(ns, NULL, domain, flags,
			    &db_err, tbl, iargs[0]);
			break;
		case 2:
			status = remove_table_entry(ns, NULL, domain, flags,
			    &db_err, tbl, iargs[0], iargs[1]);
			break;
		case 3:
			status = remove_table_entry(ns, NULL, domain, flags,
			    &db_err, tbl, iargs[0], iargs[1], 
			    iargs[2]);
			break;
		}
	}
	if (status < 0) {
		if ((action == DB_GET) && (db_err->errno == DB_ERR_NO_ENTRY)) {
			adm_args_set(DB_SRCH_RES_PAR, ADM_STRING,
			    strlen(DB_VAL_SRCH_NOTFOUND), DB_VAL_SRCH_NOTFOUND);
			return (ADM_SUCCESS);
		} else {
			adm_err_setf(ADM_NOCATS, db_err->errno, db_err->msg);
			adm_err_cleanup(ADM_NOCATS, db_err->dirty);
			return (ADM_FAILURE);
		}
	}
	if (action == DB_GET) {
		for (i = 0; i < ttp->io_args.cnt; ++i) {
			if (oargs[i] != NULL) {
				adm_args_set(ttp->io_args.at[i].name, ADM_STRING,
				    strlen(oargs[i]), oargs[i]);
				srchres = 1;
			}
		}
		if (srchres)
			adm_args_set(DB_SRCH_RES_PAR, ADM_STRING,
			    strlen(DB_VAL_SRCH_FOUND), DB_VAL_SRCH_FOUND);
	} else if (action == DB_LIST) {
		for (rows = status; rows > 0; --rows) {
			switch(ttp->io_args.cnt) {
			case 2:
				status = get_next_entry(&db_err, tbl,
				    &oargs[0], &oargs[1]);
				break;
			case 3:
				status = get_next_entry(&db_err, tbl,
				    &oargs[0], &oargs[1], &oargs[2]);
				break;
			case 4:
				status = get_next_entry(&db_err, tbl,
				    &oargs[0], &oargs[1], &oargs[2], &oargs[3]);
				break;
			case 5:
				status = get_next_entry(&db_err, tbl,
				    &oargs[0], &oargs[1], &oargs[2], &oargs[3], 
				    &oargs[4]);
				break;
			case 14:
				status = get_next_entry(&db_err, tbl,
				    &oargs[0], &oargs[1], &oargs[2], &oargs[3], 
				    &oargs[4], &oargs[5], &oargs[6], &oargs[7],
				    &oargs[8], &oargs[9], &oargs[10], &oargs[11],
				    &oargs[12], &oargs[13]);
				break;
			}
			if (status <= 0)
				break;
			for (i = 0; i < ttp->io_args.cnt; ++i) {
				if (oargs[i] != NULL) {
					adm_args_set(ttp->io_args.at[i].name, ADM_STRING,
					    strlen(oargs[i]), oargs[i]);
				}
			}
			adm_args_markr();
		}
	
	}
	return (0);
}
