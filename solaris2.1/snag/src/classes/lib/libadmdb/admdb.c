/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)admdb.c	1.22	92/08/31 SMI"

#include <sys/utsname.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <unistd.h>
#include <stdarg.h>
#include <admin/adm_fw.h>
#include <cl_database_parms.h>
#include <admdb.h>
#include <admdb_impl.h>
#include <admdb_msgs.h>

#define	DB_FUNCTION_CALL	0
#define	DB_METHOD_CALL		1

#define	LOCALHOST_ADDR	"127.0.0.1"

/*
 * Predicate function to make method/function call decision.
 */

int 
call_as_method(
	ulong_t ns_mask,	/* Nameservice(s) to use */
	char *host,		/* Host to invoke operation on */
	ulong_t flags,		/* Flags for operation */
	Table *tbl,		/* Table we're interested int */
	char *method_name)	/* Method we'd be calling */
{
        struct utsname un;
	struct hostent *hp;
	static struct {
		char *name;
		char **aliases;
	} thishost = { NULL, NULL }, localhost = { NULL, NULL };
	char **sp;
	ulong_t ina;
	int i;

	/* 
	 * If operation requires set-uid root & we aren't root,
	 * then must invoke as method.  Otherwise continue with
	 * hostname-based criteria.
	 */
	if (((ns_mask & DB_NS_UFS) && (geteuid() != (uid_t)0)) &&
	    (!strncmp(method_name, "set_", 4) || 
	     !strncmp(method_name, "remove_", 7) ||
	     ((tbl->type == DB_PASSWD_TBL) && 
	      ((flags & DB_LIST_SHADOW) || !(flags & DB_DISABLE_LOCKING)))))
		return (DB_METHOD_CALL);

	/* If no hostname specified, assume local */
	if ((host == NULL) || (strlen(host) == 0))
		return (DB_FUNCTION_CALL);

	/* If static name data hasn't been initialized, do so */
	if (thishost.name == NULL) {
		if (uname(&un) == -1)
			return (DB_METHOD_CALL);
		if ((hp = gethostbyname(un.nodename)) == NULL)
			return (DB_METHOD_CALL);
		else {
			thishost.name = strdup(hp->h_name);
			for (i = 0; hp->h_aliases[i] != NULL; ++i) {
				thishost.aliases = (char **) 
				    realloc(thishost.aliases,
				    ((i+1)*sizeof(char *)));
				thishost.aliases[i] = strdup(hp->h_aliases[i]);
			}
			thishost.aliases = (char **)realloc(thishost.aliases,
			    (i * sizeof(char *)));
			thishost.aliases[i] = NULL;
		}
	}
	/*
	 * Now just compare hostname vs. data we retrieved from
	 * nameservice.  If it matches then we can do local.
	 */
	if (!strcmp(host, thishost.name))
		return (DB_FUNCTION_CALL);
	for (sp = thishost.aliases; *sp != NULL; ++sp)
		if (!strcmp(host, *sp))
			return (DB_FUNCTION_CALL);

	/* Repeat the above for loopback interface data */
	if ((localhost.name == NULL)) {
		ina = inet_addr(LOCALHOST_ADDR);
		if ((hp = gethostbyaddr((char *) &ina, sizeof(ina), AF_INET)) 
		    == NULL)
			return (DB_METHOD_CALL);
		else {
			localhost.name = strdup(hp->h_name);
			for (i = 0; hp->h_aliases[i] != NULL; ++i) {
				localhost.aliases = (char **)
				    realloc(localhost.aliases,
				    ((i+1)*sizeof(char *)));
				localhost.aliases[i] = strdup(hp->h_aliases[i]);
			}
			localhost.aliases = (char **)realloc(localhost.aliases,
			    (i * sizeof(char *)));
			localhost.aliases[i] = NULL;
		}
	}
	
	if (!strcmp(host, localhost.name))
		return (DB_FUNCTION_CALL);
	for (sp = localhost.aliases; *sp != NULL; ++sp)
		if (!strcmp(host, *sp))
			return (DB_FUNCTION_CALL);

	/* Nothing indicates we can call it locally, so do it as a method */
	return (DB_METHOD_CALL);
}

#define	adm_input_arg(hp, pn, pv) \
	adm_args_puta(hp, pn, ADM_STRING, strlen(pv), pv)

/*
 * Function to call a method and translate vs. library interface.
 */
int
call_method(
	ulong_t ns_mask,	/* Nameservice(s) to use */
	char *host,		/* Host to invoke operation on */
	char *domain,		/* Nameservice domain */
	ulong_t flags,		/* Flag values */
	Db_error **db_err,	/* Error return structure */
	Table *tbl,		/* Table to act on */
	char *iargs[],		/* Input argument array */
	char **oargs[],		/* Output argument array */
	struct tbl_trans_data *ttp, /* Translation table pointer */
	ulong_t action)		/* Which action we're calling */
{
	Adm_data *ihp, *ohp;
	Adm_error *errp;
	Adm_arg *argp;
	Row *rp;
	char *sp;
	ulong_t i, j;
	char *version;
	int status;
	int rows = 0;
	char *ma;
	
	/*
	 * Build up input arguments for method.
	 */
	ihp = adm_args_newh();

	if (ns_mask == DB_NS_ALL)
		sp = DB_VAL_NS_ALL;
	else if (ns_mask == DB_NS_UFS)
		sp = DB_VAL_NS_UFS;
	else if (ns_mask == DB_NS_NIS)
		sp = DB_VAL_NS_NIS;
	else if (ns_mask == DB_NS_NISPLUS)
		sp = DB_VAL_NS_NIS_PLUS;
	else {
		db_err_set(db_err, DB_ERR_BAD_NAMESERVICE, ADM_FAILCLEAN);
		return (-1);
	}
	adm_input_arg(ihp, DB_NAMESERVICE_PAR, sp);

	if ((domain != NULL) && (strlen(domain) != 0))
		adm_input_arg(ihp, DB_DOMAIN_PAR, domain);

	if ((flags & DB_DISABLE_LOCKING))
		adm_input_arg(ihp, DB_DISABLE_LOCKING_PAR, DB_VAL_TRUE);

	switch ((flags & DB_ADD_MODIFY)) {
		case DB_ADD:
			sp = DB_VAL_ADDONLY;
			break;
		case DB_MODIFY:
			sp = DB_VAL_OVERWRITEONLY;
			break;
		default:
			sp = DB_VAL_ADD_OVERWRITE;
	}
	adm_input_arg(ihp, DB_ADDFLAG_PAR, sp);

	if ((flags & DB_SORT_LIST))
		adm_input_arg(ihp, DB_SORT_LIST_PAR, DB_VAL_TRUE);

	if ((flags & DB_LIST_SHADOW))
		adm_input_arg(ihp, DB_LIST_SHADOW_PAR, DB_VAL_TRUE);

	for (i = 0; i < ttp->match_args.cnt; ++i)
		if (iargs[i] != NULL)
			adm_input_arg(ihp, ttp->match_args.at[i].name, iargs[i]);
	if (action == DB_SET) {
		for (i = 0; i < ttp->io_args.cnt; ++i)
			if ((oargs[i] != NULL) && (*oargs[i] != NULL))
				adm_input_arg(ihp, ttp->io_args.at[i].name, *oargs[i]);
	}

	version = DB_CURR_CLASS_VERS;
	
apm:	status = adm_perf_method(ttp->actions[action].method, ihp, &ohp, &errp, 
	    ADM_CLASS, DB_CLASS, ADM_CLASS_VERS, version, ADM_HOST, host, 
	    ADM_ENDOPTS);


	/*
	 * If we failed because didn't have new version available, do the
	 * compatibility stuff; any other failure is fatal.
	 */
	if (status != ADM_SUCCESS) {
		if ((errp->type == ADM_ERR_SYSTEM) &&
		    (errp->code == ADM_ERR_NOCLASS) && 
		    (version != ADM_DEFAULT_VERS)) {
			/*
			 * Provide as much compatibility with version 1 as is 
			 * reasonable.  We'll use the compatibility args instead,
			 * though if it's a modify and the old & new values of the 
			 * primary key don't match, we'll make 'em do a remove then
			 * add.  Also, if they requested sorted or shadow lists, have
			 * to tell them that's trouble, too.
			 */
			 switch (action) {
			 case DB_LIST:
			 	if ((flags & DB_LIST_SHADOW)) {
			 		db_err_set(db_err, DB_ERR_NO_SHADOW, 
			 		    ADM_FAILCLEAN, host);
					adm_args_freeh(ihp);
					adm_err_freeh(errp);
					return (-1);
				} else if ((flags & DB_SORT_LIST)) {
					db_err_set(db_err, DB_ERR_NO_SORT,
					    ADM_FAILCLEAN, host);
					adm_args_freeh(ihp);
					adm_err_freeh(errp);
					return (-1);
				} else {
					adm_err_freeh(errp);
					version = ADM_DEFAULT_VERS;
					goto apm;
				}
				break;
			case DB_GET:
			case DB_REMOVE:
				for (i = 0; i < ttp->match_args.cnt; ++i) {
					if (iargs[i] != NULL) {
						adm_args_dela(ihp, 
						    ttp->match_args.at[i].name);
						adm_input_arg(ihp, 
						    ttp->match_args.at[i].compat_name,
						    iargs[i]);
					}
				}
				version = ADM_DEFAULT_VERS;
				adm_err_freeh(errp);
				goto apm;
				break;
			case DB_SET:
				for (i = 0; i < ttp->match_args.cnt; ++i) {
					if (iargs[i] != NULL) {
						ma = ttp->match_args.at[i].compat_name;
						for (j = 0; j < ttp->io_args.cnt; ++j) {
							if (!strcmp(ma, 
							    ttp->io_args.at[j].name)) {
								if (ttp->match_args.at[i].fixed &&
								    ((oargs[j] == NULL) ||
								    (*oargs[j] == NULL) ||
								    strcmp(*oargs[j], 
								    iargs[i]))) {
									db_err_set(
									    db_err,
									    DB_ERR_NO_MODIFY,
									    ADM_FAILCLEAN,
									    "call_method",
									    host,
									    ma);
									adm_args_freeh(ihp);
									adm_err_freeh(errp);
									return(-1);
								} else {
									adm_args_dela(
									    ihp, ttp->match_args.at[i].name);
								}
							}
						}
					}
				}
				version = ADM_DEFAULT_VERS;
				adm_err_freeh(errp);
				goto apm;
				break;
			}
		} else {
		        if (errp->type == ADM_ERR_SYSTEM)
				db_err_set(db_err, DB_ERR_IN_FMWK, errp->cleanup, 
				    "call_method", errp->code, errp->message);
			else
			        db_err_set(db_err, DB_ERR_IN_MTHD, errp->cleanup,
			            "call_method", ttp->actions[action].method, 
			            errp->message);
			adm_args_freeh(ihp);
			return (-1);
		}
	}

	/*
	 * For those actions which return output, process method output into
	 * function-call form before returning.
	 */
	if (action == DB_LIST) {
		free_tdh(tbl);
		for (status = 0; status == 0; status = adm_args_nextr(ohp)) {
			if ((rp = new_row()) == NULL) {
				db_err_set(db_err, DB_ERR_NO_MEMORY, ADM_FAILCLEAN,
					   "call_method");
				free_tdh(tbl);
				return (-1);
			}
			for (i = 0; i < ttp->io_args.cnt; ++i)
				if (adm_args_geta(ohp, ttp->io_args.at[i].name,
				    ADM_STRING, &argp) == ADM_SUCCESS)
					if (set_out_val(rp, ttp->io_args.at[i].name,
					    argp->valuep) != 0) {
						db_err_set(db_err, DB_ERR_NO_MEMORY, 
						    ADM_FAILCLEAN, "call_method");
						free_tdh(tbl);
						return (-1);
					}
			if (append_row(tbl, rp) != 0) {
				db_err_set(db_err, DB_ERR_NO_MEMORY, ADM_FAILCLEAN,
					   "call_method");
				free_tdh(tbl);
				return (-1);
			}
			++rows;
		}
	} else if (action == DB_GET) {
		for (i = 0; i < ttp->io_args.cnt; ++i)
			if ((oargs[i] != NULL) &&
			    (adm_args_geta(ohp, ttp->io_args.at[i].name, 
			    ADM_STRING, &argp) == ADM_SUCCESS)) {
				*oargs[i] = strdup(argp->valuep);
			}
	}

	adm_args_freeh(ihp);
	adm_args_freeh(ohp);
	adm_err_freeh(errp);

	return (rows);
}

int	
list_table(
	ulong_t ns_mask,	/* Nameservice(s) to use */
	char *host,		/* Host to invoke operation on */
	char *domain,		/* Nameservice domain */
	ulong_t flags,		/* Flag values */
	Db_error **db_err,	/* Error return structure */
	Table *tbl,		/* Table to list from */
	...)
{
	va_list ap;
	char **iargs, ***oargs;
	ulong_t argno;
	struct tbl_trans_data *ttp;
	ulong_t action;
	int null_match = 1;
	int status;
	u_int auth_type, auth_flavor;
	uid_t uid, *uidp = NULL;
	Adm_cpn *cpnp;

	ttp = adm_tbl_trans[tbl->type];
	if (ttp->type != tbl->type) {
		db_err_set(db_err, DB_ERR_STRUCT_MISMATCH, ADM_FAILCLEAN, "list_table");
		return (-1);
	}

	iargs = (char **) calloc(ttp->match_args.cnt, sizeof(char *));
	if (iargs == NULL) {
		db_err_set(db_err, DB_ERR_NO_MEMORY, ADM_FAILCLEAN, "list_table");
		return (-1);
	}

	oargs = (char ***) calloc(ttp->io_args.cnt, sizeof(char **));
	if (oargs == NULL) {
		db_err_set(db_err, DB_ERR_NO_MEMORY, ADM_FAILCLEAN,
		    "list_table");
		free(iargs);
		return (-1);
	}
	if ((flags & DB_LIST_SINGLE)) {
		action = DB_GET;
	} else {
		action = DB_LIST;
	}

	if (action == DB_GET) {
		va_start(ap, tbl);
		for (argno = 0; argno < ttp->match_args.cnt; ++argno) {
			iargs[argno] = va_arg(ap, char *);
			if ((iargs[argno] != NULL) && strlen(iargs[argno]))
				null_match = 0;
		}
		if (null_match) {
			db_err_set(db_err, DB_ERR_MATCH_CRITERIA, ADM_FAILCLEAN, 
			    "list_table");
			free(iargs);
			free(oargs);
			return (-1);
		}
		for (argno = 0; argno < ttp->io_args.cnt; 
		    ++argno) {
			oargs[argno] = va_arg(ap, char **);
			if (oargs[argno] != NULL)
				*oargs[argno] = NULL;
		}
		va_end(ap);
	}

	if (adm_auth_client(&auth_type, &auth_flavor, &uid, &cpnp) == 0) {
		uidp = &uid;
		adm_cpn_free(cpnp);
	}

	if (call_as_method(ns_mask, host, flags, tbl, ttp->actions[action].method)) {
		status = call_method(ns_mask, host, domain, flags, db_err, tbl,
		    iargs, oargs, ttp, action);
		free(iargs);
		free(oargs);
		return (status);
	} else {
		status = (*ttp->actions[action].func)(ns_mask, host, domain, 
		    flags, db_err, tbl, iargs, oargs, ttp, action, uidp);
		free(iargs);
		free(oargs);
		return (status);
	}
}

/*
 * Function to return the next entry from a previous list operation.
 */
int
get_next_entry(
	Db_error **db_err,
	Table *tbl,
	...)
{
	va_list ap;
	int i, argno;
	Column *cp;
	struct tbl_trans_data *ttp;
	char ***oargs;
	
	ttp = adm_tbl_trans[tbl->type];
	if (ttp->type != tbl->type) {
		db_err_set(db_err, DB_ERR_STRUCT_MISMATCH, ADM_FAILCLEAN, "list_table");
		return (-1);
	}
	va_start(ap, tbl);
	oargs = (char ***) calloc(ttp->io_args.cnt, sizeof(char **));
	if (oargs == NULL) {
		db_err_set(db_err, DB_ERR_NO_MEMORY, ADM_FAILCLEAN, "list_table");
		return (-1);
	}
	for (argno = 0; argno < ttp->io_args.cnt; ++argno) {
		oargs[argno] = va_arg(ap, char **);
		if (oargs[argno] != NULL)
			*oargs[argno] = NULL;
	}
	va_end(ap);
	if ((tbl->tdh == NULL) || (tbl->tdh->current == NULL)) {
		free(oargs);
	        return (0);
	}
	for (cp = tbl->tdh->current->start; cp != NULL; cp = cp->next)
		for (i = 0; i < argno; ++i)
			if (!strcmp(cp->name, ttp->io_args.at[i].name))
				if (oargs[i] != NULL)
					*oargs[i] = cp->val;
	tbl->tdh->current = tbl->tdh->current->next;
	free(oargs);
	return (1);
}

int
remove_table_entry(
	ulong_t ns_mask,	/* Nameservice(s) to use */
	char *host,		/* Host to invoke operation on */
	char *domain,		/* Nameservice domain */
	ulong_t flags,		/* Flag values */
	Db_error **db_err,	/* Error return structure */
	Table *tbl,		/* Table to list from */
	...)
{

	va_list ap;
	char **iargs, ***oargs = NULL;
	ulong_t argno;
	struct tbl_trans_data *ttp;
	ulong_t action;
	u_int auth_type, auth_flavor;
	uid_t uid, *uidp = NULL;
	Adm_cpn *cpnp;
	int status;
	
	ttp = adm_tbl_trans[tbl->type];
	if (ttp->type != tbl->type) {
		db_err_set(db_err, DB_ERR_STRUCT_MISMATCH, ADM_FAILCLEAN, 
		    "remove_table_entry");
		return (-1);
	}

	iargs = (char **) calloc(ttp->match_args.cnt, sizeof(char *));
	if (iargs == NULL) {
		db_err_set(db_err, DB_ERR_NO_MEMORY, ADM_FAILCLEAN, 
		    "remove_table_entry");
		return (-1);
	}

	va_start(ap, tbl);
	for (argno = 0; argno < ttp->match_args.cnt; ++argno)
		iargs[argno] = va_arg(ap, char *);
	for (argno = 0; argno < ttp->match_args.cnt; ++argno)
		if ((iargs[argno] != NULL) && strlen(iargs[argno]))
			break;
	if (argno == ttp->match_args.cnt) {
		db_err_set(db_err, DB_ERR_MATCH_CRITERIA, ADM_FAILCLEAN, 
		    "remove_table_entry");
		free(iargs);
		return (-1);
	}
	va_end(ap);

	if (adm_auth_client(&auth_type, &auth_flavor, &uid, &cpnp) == 0) {
		uidp = &uid;
		adm_cpn_free(cpnp);
	}

	if (call_as_method(ns_mask, host, flags, tbl, ttp->actions[DB_REMOVE].method)) {
		status = call_method(ns_mask, host, domain, flags, db_err, tbl,
		    iargs, oargs, ttp, DB_REMOVE);
		free(iargs);
		return (status);
	} else {
		status = (*ttp->actions[DB_REMOVE].func)(ns_mask, host, domain, 
		    flags, db_err, tbl, iargs, oargs, ttp, DB_REMOVE, uidp);
		free(iargs);
		return (status);
	}
}

int
set_table_entry(
	ulong_t ns_mask,	/* Nameservice(s) to use */
	char *host,		/* Host to invoke operation on */
	char *domain,		/* Nameservice domain */
	ulong_t flags,		/* Flag values */
	Db_error **db_err,	/* Error return structure */
	Table *tbl,		/* Table to list from */
	...)
{
	va_list ap;
	char **iargs, ***oargs;
	ulong_t argno;
	struct tbl_trans_data *ttp;
	ulong_t action;
	u_int auth_type, auth_flavor;
	uid_t uid, *uidp = NULL;
	Adm_cpn *cpnp;
	int (*NULL_FUN)() = NULL;
	int status;
	
	ttp = adm_tbl_trans[tbl->type];
	if (ttp->type != tbl->type) {
		db_err_set(db_err, DB_ERR_STRUCT_MISMATCH, ADM_FAILCLEAN, 
		    "set_table_entry");
		return (-1);
	}

	iargs = (char **) calloc(ttp->match_args.cnt, sizeof(char *));
	if (iargs == NULL) {
		db_err_set(db_err, DB_ERR_NO_MEMORY, ADM_FAILCLEAN, 
		    "set_table_entry");
		return (-1);
	}

	oargs = (char ***) calloc(ttp->io_args.cnt, sizeof(char **));
	if (oargs == NULL) {
		db_err_set(db_err, DB_ERR_NO_MEMORY, ADM_FAILCLEAN, 
		    "set_table_entry");
		free(iargs);
		return (-1);
	}

	va_start(ap, tbl);
	for (argno = 0; argno < ttp->match_args.cnt; ++argno)
		iargs[argno] = va_arg(ap, char *);
	for (argno = 0; argno < ttp->match_args.cnt; ++argno)
		if ((iargs[argno] != NULL) && strlen(iargs[argno]))
			break;
	if (argno == ttp->match_args.cnt) {
		db_err_set(db_err, DB_ERR_MATCH_CRITERIA, ADM_FAILCLEAN, 
		    "set_table_entry");
		free(iargs);
		free(oargs);
		return (-1);
	}
	for (argno = 0; argno < ttp->io_args.cnt; ++argno) {
		oargs[argno] = va_arg(ap, char **);
		if ((oargs[argno] != NULL) && (*oargs[argno] != NULL) &&
		    (ttp->io_args.at[argno].valid != NULL_FUN) &&
		    !((*ttp->io_args.at[argno].valid)(*oargs[argno]))) {
			db_err_set(db_err, ttp->io_args.at[argno].valid_err_index,
			    ADM_FAILCLEAN, "set_table_entry", *oargs[argno]);
			free(iargs);
			free(oargs);
			return (-1);
		}
	}
	va_end(ap);

	if (adm_auth_client(&auth_type, &auth_flavor, &uid, &cpnp) == 0) {
		uidp = &uid;
		adm_cpn_free(cpnp);
	}

	if (call_as_method(ns_mask, host, flags, tbl, ttp->actions[DB_SET].method)) {
		status = call_method(ns_mask, host, domain, flags, db_err, tbl,
		    iargs, oargs, ttp, DB_SET);
		free(iargs);
		free(oargs);
		return (status);
	} else {
		status = (*ttp->actions[DB_SET].func)(ns_mask, host, domain, 
		    flags, db_err, tbl, iargs, oargs, ttp, DB_SET, uidp);
		free(iargs);
		free(oargs);
		return (status);
	}
}


int
set_user_groups(
	ulong_t ns_mask,	/* Nameservice(s) to use */
	char *domain,		/* Nameservice domain */
	Db_error **db_err,	/* Error return structure */
	char *uname,	 	/* Name of user */
	char *group_list,	/* List of group names or gids to make a member of */
	char *gid_list)		/* List of gids we put user in */
{
	struct tbl_trans_data *ttp = adm_tbl_trans[DB_GROUP_TBL];
	
	if (ns_mask == DB_NS_UFS)
		return (_set_groups_ufs(db_err, uname, group_list, gid_list, 
		    ttp));
	else
		return (_user_groups_nis(domain, db_err, uname, group_list, 
		    gid_list, ttp, DB_SET));
}

int
remove_user_groups(
	ulong_t ns_mask,        /* Nameservice(s) to use */
	char *domain,           /* Nameservice domain */
	Db_error **db_err,      /* Error return structure */
	char *uname)            /* Name of user */
{
	struct tbl_trans_data *ttp = adm_tbl_trans[DB_GROUP_TBL];
	
	if (ns_mask == DB_NS_UFS)
		return (_set_groups_ufs(db_err, uname, NULL, 
		    NULL, ttp));
	else
		return (_user_groups_nis(domain, db_err, uname, NULL, 
		    NULL, ttp, DB_REMOVE));
}

int
list_user_groups(
	ulong_t ns_mask,        /* Nameservice(s) to use */
	char *domain,           /* Nameservice domain */
	Db_error **db_err,      /* Error return structure */
	char *uname,            /* Name of user */
	char *group_list,       /* List of group names user is in */
	char *gid_list)         /* List of gids user is in */
{
	struct tbl_trans_data *ttp = adm_tbl_trans[DB_GROUP_TBL];
	
	if (ns_mask == DB_NS_UFS)
		return (_list_groups_ufs(db_err, uname, group_list, gid_list, 
		    ttp));
	else if (ns_mask == DB_NS_NISPLUS)
		return (_user_groups_nis(domain, db_err, uname, group_list, 
		    gid_list, ttp, DB_LIST));
	else if (ns_mask == DB_NS_NIS)
		return (_list_groups_yp(domain, db_err, uname, group_list,
		    gid_list, ttp));
	else
		return (-1);
}

void
db_err_free(Db_error **db_err)
{
	if (*db_err != NULL)
		free((*db_err)->msg);
	free(*db_err);
	*db_err = NULL;
}
