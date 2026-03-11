/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ifndef _CL_DATABASE_IMPL_H
#define _CL_DATABASE_IMPL_H

#pragma	ident	"@(#)cl_database_impl.h	1.14	92/03/27 SMI"

#include <stddef.h>
#include <netdb.h>
#include <sys/stat.h>
#include <rpcsvc/nis.h>
#include <admin/adm_fw.h>
#include "cl_database_parms.h"
#include "cl_database_errs.h"
#include "db_entry.h"

#ifdef  __cplusplus
extern "C" {
#endif

#define	NS_PAR	DB_NAMESERVICE_PAR

#define	BUCKETS	29
#define	MAXALIAS	(16 * MAXHOSTNAMELEN)
#define	MAX_UFS_LINE	2048

#define	NS_UFS_BIT	1
#define	NS_NIS_BIT	2
#define NS_NIS_PLUS_BIT	4
#define	NS_ALL_BITS	(NS_UFS_BIT | NS_NIS_BIT | NS_NIS_PLUS_BIT)
#define	NS_WRITABLE	(NS_UFS_BIT | NS_NIS_PLUS_BIT)
#define	NS_HASDOMAIN	(NS_NIS_BIT | NS_NIS_PLUS_BIT)

#define	UFS_AUTO_HOME_TABLE	"/etc/auto_home"
#define	UFS_BOOTPARAMS_TABLE	"/etc/bootparams"
#define	UFS_ETHERS_TABLE	"/etc/ethers"
#define	UFS_GROUPS_TABLE	"/etc/group"
#define	UFS_HOSTS_TABLE		"/etc/inet/hosts"
#define	UFS_NETGROUP_TABLE	"/etc/netgroup"
#define	UFS_NETMASKS_TABLE	"/etc/inet/netmasks"
#define	UFS_NETWORKS_TABLE	"/etc/inet/networks"
#define	UFS_PASSWD_TABLE	"/etc/passwd"
#define	UFS_PROTOCOLS_TABLE	"/etc/inet/protocols"
#define	UFS_RPC_TABLE		"/etc/rpc"
#define	UFS_SERVICES_TABLE	"/etc/inet/services"
#define	UFS_SHADOW_TABLE	"/etc/shadow"
#define	UFS_TIMEZONE_TABLE	"/etc/timezone"

#define	UFS_DEFAULT_COLUMN_SEP	"\t "
#define	UFS_DEFAULT_COMMENT_SEP	"#"

#define	UFS_AUTO_HOME_NAME_COL	0
#define	UFS_AUTO_HOME_PATH_COL	1

#define UFS_BOOTPARAMS_NAME_COL	0
#define	UFS_BOOTPARAMS_DATA_COL	1

#define	UFS_ETHERS_ADDR_COL	0
#define	UFS_ETHERS_NAME_COL	1

#define	UFS_GROUPS_NAME_COL	0
#define	UFS_GROUPS_PASSWD_COL	1
#define	UFS_GROUPS_GID_COL	2
#define	UFS_GROUPS_MEMBERS_COL	3

#define	UFS_HOSTS_ADDR_COL	0
#define	UFS_HOSTS_CNAME_COL	1
#define	UFS_HOSTS_ALIASES_COL	2

#define	UFS_NETGROUP_KEY_COL	0
#define	UFS_NETGROUP_DATUM_COL	1

#define UFS_NETMASKS_NETNUM_COL	0
#define	UFS_NETMASKS_MASK_COL	1

#define	UFS_NETWORKS_NAME_COL	0
#define	UFS_NETWORKS_NUM_COL	1
#define	UFS_NETWORKS_ALIASES_COL	2

#define	UFS_PASSWD_NAME_COL	0
#define	UFS_PASSWD_PASSWD_COL	1
#define	UFS_PASSWD_UID_COL	2
#define	UFS_PASSWD_GID_COL	3
#define	UFS_PASSWD_GCOS_COL	4
#define	UFS_PASSWD_PATH_COL	5
#define	UFS_PASSWD_SHELL_COL	6

#define	UFS_PROTOCOLS_NAME_COL	0
#define	UFS_PROTOCOLS_NUM_COL	1
#define	UFS_PROTOCOLS_ALIASES_COL	2

#define	UFS_RPC_NAME_COL	0
#define	UFS_RPC_NUM_COL		1
#define	UFS_RPC_ALIASES_COL	2

#define	UFS_SERVICES_NAME_COL	0
#define	UFS_SERVICES_NUM_COL	1
#define	UFS_SERVICES_ALIASES_COL	2

#define	UFS_SHADOW_NAME_COL	0
#define	UFS_SHADOW_PASSWD_COL	1
#define	UFS_SHADOW_CHANGE_COL	2
#define	UFS_SHADOW_MIN_COL	3
#define	UFS_SHADOW_MAX_COL	4
#define	UFS_SHADOW_WARN_COL	5
#define	UFS_SHADOW_INACTIVE_COL	6
#define	UFS_SHADOW_EXPIRE_COL	7
#define	UFS_SHADOW_FLAG_COL	8

#define	UFS_TIMEZONE_TZ_COL	0
#define	UFS_TIMEZONE_NAME_COL	1

#define	UFS_PASSWD_MODE	(S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH)
#define	UFS_SHADOW_MODE	S_IRUSR

/* 
 * Definitions of NIS table names 
 */

#define	NIS_AUTO_HOME_TABLE	"auto.home"
#define	NIS_BOOTPARAMS_TABLE	"bootparams"
#define	NIS_ETHERS_TABLE	"ethers.byaddr"
#define	NIS_GROUPS_TABLE	"group.bygid"
#define	NIS_HOSTS_TABLE		"hosts.byaddr"
#define	NIS_NETGROUP_TABLE	"netgroup"
#define	NIS_NETMASKS_TABLE	"netmasks.byaddr"
#define	NIS_NETWORKS_TABLE	"networks.byaddr"
#define	NIS_PASSWD_BYNAME	"passwd.byname"
#define	NIS_PASSWD_BYUID	"passwd.byuid"
#define	NIS_PROTOCOLS_TABLE	"protocols.bynumber"
#define	NIS_RPC_TABLE		"rpc.bynumber"
#define	NIS_SERVICES_TABLE	"services.byname"
#define	NIS_TIMEZONE_TABLE	"timezone.byname"

/*
 * Definitions for the default NIS+ tables.  Table names and column names
 * used by the various table manipulation methods
 */

#define	NIS_PLUS_AUTO_HOME_TABLE	"auto_home.org_dir"
#define	NIS_PLUS_BOOTPARAMS_TABLE	"bootparams.org_dir"
#define	NIS_PLUS_ETHERS_TABLE		"ethers.org_dir"
#define	NIS_PLUS_GROUPS_TABLE		"group.org_dir"
#define	NIS_PLUS_HOSTS_TABLE		"hosts.org_dir"
#define	NIS_PLUS_NETGROUPS_TABLE	"netgroup.org_dir"
#define	NIS_PLUS_NETMASKS_TABLE		"netmasks.org_dir"
#define	NIS_PLUS_NETWORKS_TABLE		"networks.org_dir"
#define	NIS_PLUS_PASSWD_TABLE		"passwd.org_dir"
#define	NIS_PLUS_PROTOCOLS_TABLE	"protocols.org_dir"
#define	NIS_PLUS_RPC_TABLE		"rpc.org_dir"
#define	NIS_PLUS_SERVICES_TABLE		"services.org_dir"
#define	NIS_PLUS_TIMEZONE_TABLE		"timezone.org_dir"

#define	ADDR_COL	"addr"
#define	CNAME_COL	"cname"
#define	COMMENT_COL	"comment"
#define	DOMAIN_COL	"domain"
#define	GCOS_COL	"gcos"
#define	GID_COL		"gid"
#define	GROUP_COL	"group"
#define	HOME_COL	"home"
#define	HOST_COL	"host"
#define	KEY_COL		"key"
#define	MASK_COL	"mask"
#define	MEMBERS_COL	"members"
#define	NAME_COL	"name"
#define	NUMBER_COL	"number"
#define	PASSWD_COL	"passwd"
#define	PORT_COL	"port"
#define	PROTO_COL	"proto"
#define	SHADOW_COL	"shadow"
#define	SHELL_COL	"shell"
#define	TIMEZONE_COL	"tzone"
#define	UID_COL		"uid"
#define	USER_COL	"user"
#define	VALUE_COL	"value"

#define	NIS_PLUS_SHADOW_FORMAT	"%s:%s:%s:%s:%s:%s:%s"

int xx;				/* Utility integer for macros */
char *xxp;			/* Utility pointer for macros */
char xxbuf[MAX_UFS_LINE];       /* Utility buffer for macros */
Column *xcp;			/* Utility column pointer for macro use */

/*
 * Macro used to do uniform return policy on values
 */
#define	adm_ret_str(p, s) { \
	if ((s != NULL) && ((xx = strlen(s)) != 0))	\
	        adm_args_set(p, ADM_STRING, xx, s);	\
}

/*
 * Macro to retrieve the nameservice parameter. 'a' is a bitmask of allowable
 * values, 'na' is a bitmask corresponding to a single disallowed value (e.g.
 * NS_ALL in the list methods).  'f' is the result.
 */
#define	get_ns_par(a, na, f) {							\
	if (adm_args_geti(DB_NAMESERVICE_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {		\
		adm_err_setf(ADM_NOCATS, DB_ERR_REQ_PAR, DB_ERR_REQ_PAR_TXT,	\
		    METHOD_NAME, DB_NAMESERVICE_PAR);				\
                adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);			\
                exit(ADM_FAILURE);						\
	} else {								\
		f = ~NS_ALL_BITS;						\
		if (strcmp(argp->valuep, DB_VAL_NS_ALL) == 0)			\
			f = NS_ALL_BITS;					\
		else if (strcmp(argp->valuep, DB_VAL_NS_UFS) == 0)		\
			f = NS_UFS_BIT;						\
		else if (strcmp(argp->valuep, DB_VAL_NS_NIS) == 0)		\
		        f = NS_NIS_BIT;						\
		else if (strcmp(argp->valuep, DB_VAL_NS_NIS_PLUS) == 0)		\
			f = NS_NIS_PLUS_BIT;					\
		if (!(f & a) || (f == na)) {					\
			adm_err_setf(ADM_NOCATS, DB_ERR_BAD_NAMESERVICE,	\
			    DB_ERR_BAD_NAMESERVICE_TXT, METHOD_NAME, 		\
			    argp->valuep);					\
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);		\
			exit(ADM_FAILURE);					\
		}								\
	}									\
}

/*
 * Macro to retrieve the locking control parameter.
 */
#define	get_lock_par(l) {							\
	if (adm_args_geti(DB_DISABLE_LOCKING_PAR, ADM_STRING, &argp)		\
	    != ADM_SUCCESS)							\
	        l = 0;								\
	else {									\
		if (strcmp(argp->valuep, DB_VAL_TRUE) == 0)			\
			l = 1;							\
		else if (strcmp(argp->valuep, DB_VAL_FALSE) == 0)		\
			l = 0;							\
		else {								\
			adm_err_setf(ADM_NOCATS, DB_ERR_BAD_VAL,		\
				     DB_ERR_BAD_VAL_TXT, METHOD_NAME,		\
				     argp->valuep, DB_DISABLE_LOCKING_PAR);	\
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);		\
			exit(ADM_FAILURE);					\
		}								\
	}									\
}

/*
 * Macro to retrieve the add/overwrite control parameter.
 */
#define get_add_par(f) {							\
	if (adm_args_geti(DB_ADDFLAG_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {	\
		f = DBE_ADD_OVERWRITE;						\
	} else {								\
	        f = 0;								\
		if (strcmp(argp->valuep, DB_VAL_ADDONLY) == 0)			\
			f = DBE_ADD;						\
		else if (strcmp(argp->valuep, DB_VAL_OVERWRITEONLY) == 0)	\
			f = DBE_OVERWRITE;					\
		else if (strcmp(argp->valuep, DB_VAL_ADD_OVERWRITE) == 0)	\
			f = DBE_ADD_OVERWRITE;					\
		if (!f) {							\
			adm_err_setf(ADM_NOCATS, DB_ERR_BAD_VAL,		\
			    DB_ERR_BAD_VAL_TXT, METHOD_NAME, 			\
			    argp->valuep, DB_ADDFLAG_PAR);			\
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);		\
			exit(ADM_FAILURE);					\
		}								\
	}									\
}

/*
 * Macro to get the domain parameter.
 */
#define	get_domain_par(d) {							\
	if (adm_args_geti(DB_DOMAIN_PAR, ADM_STRING, &argp) != ADM_SUCCESS)	\
		d = NULL;							\
	else									\
		d = argp->valuep;						\
}

/*
 * Macro to get the comment parameter.
 */
#define	get_comment_par(c) {							\
	if (adm_args_geti(DB_COMMENT_PAR, ADM_STRING, &argp) != ADM_SUCCESS)	\
		c = "";								\
	else									\
		c = argp->valuep;						\
}

/*
 * Macro to get the default yp domain.
 */
#define	get_yp_domain(d, yd) {							\
	if (d != NULL)								\
	        yd = d;								\
	else if ((xx = yp_get_default_domain(&yd)) != 0) {			\
		adm_err_setf(ADM_NOCATS, DB_ERR_IN_LIB,				\
			     DB_ERR_IN_LIB_TXT, METHOD_NAME,			\
			     "yp_get_default_domain", yperr_string(xx));	\
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);			\
		exit(ADM_FAILURE);						\
	}									\
}

	

/*
 * Macro to build NIS+ search criteria.
 */
#define	add_srch_attr(p, col, val) {	\
	if ((xx = strlen(p)) == 0)	\
		strcpy(p, "[");		\
	else				\
		p[(xx - 1)] = ',';	\
	strcat(p, col);			\
	strcat(p, "=");			\
	strcat(p, val);			\
	strcat(p, "]");			\
}

/*
 * Macro to build up an NIS+ name from search criteria, table name, domain name.
 */
#define	build_nis_name(s, t, d, n) {		\
	strcpy(n, "");				\
	if ((s != NULL) && (strlen(s) != 0)) {	\
		strcat(n, s);			\
		strcat(n, ",");			\
	}					\
	strcat(n, t);				\
	if (d != NULL) {			\
		strcat(n, ".");			\
		if (strcmp(d, "."))		\
			strcat(n, d);		\
	}					\
}

/*
 * Macro to retrieve the value of an NIS+ table column.
 */
#define	get_col_val(t, e, col, val) {							\
	val = NULL;									\
	for (xx = 0; xx < e->EN_data.en_cols.en_cols_len; ++xx) 			\
		if (!strcmp(t->TA_data.ta_cols.ta_cols_val[xx].tc_name, col))		\
			val = e->EN_data.en_cols.en_cols_val[xx].ec_value.ec_value_val; \
}

/*
 * Macro to set the value of an NIS+ table column.
 */
#define	set_col_val(t, e, col, val) {							\
	for (xx = 0; xx < e->EN_data.en_cols.en_cols_len; ++xx)				\
		if (!strcmp(t->TA_data.ta_cols.ta_cols_val[xx].tc_name, col)) {		\
			e->EN_data.en_cols.en_cols_val[xx].ec_value.ec_value_val = val;	\
			e->EN_data.en_cols.en_cols_val[xx].ec_value.ec_value_len =	\
			    strlen(val) + 1;						\
		}									\
}

/*
 * Macro to create and mostly initialize an NIS+ entry object.
 */
#define	create_ent_obj(t, e) {							\
	e = (nis_object *) malloc(sizeof(nis_object));				\
	e->zo_owner = nis_local_principal();					\
	e->zo_group = nis_local_group();					\
	e->zo_domain = t->zo_domain;						\
	e->zo_access = t->zo_access;						\
	e->zo_ttl = t->zo_ttl;							\
	e->zo_data.zo_type = ENTRY_OBJ;						\
	e->EN_data.en_type = t->TA_data.ta_type;				\
	e->EN_data.en_cols.en_cols_val = 					\
	    (entry_col *)calloc(t->TA_data.ta_maxcol, sizeof(entry_col));	\
	e->EN_data.en_cols.en_cols_len = t->TA_data.ta_maxcol;			\
}

/*
 * Macro to free an NIS+ entry object created with create_ent_obj.
 */
#define	free_ent_obj(e) {							\
	free(e->EN_data.en_cols.en_cols_val);					\
	free(e);								\
}

int (*NULL_FUN)() = NULL;	/* Used to avoid warnings calling nis_list() */

/*
 * Macro to add a column to a column list for ufs ops.
 */

#define	add_new_column(lp, cn, ms, me, mv, rv, cf) {				\
	if (new_column(lp, cn, ms, me, mv, rv, cf) != 0) {			\
		adm_err_setf(ADM_NOCATS, DB_ERR_NO_MEMORY, 			\
		    DB_ERR_NO_MEMORY_TXT, METHOD_NAME);				\
		free_col_list(&lp);						\
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);			\
		exit(ADM_FAILURE);						\
	}									\
}

/*
 * Macro to create a new column list & handle the error case.
 */
#define	do_new_col_list(lp, cp) {						\
	if (new_col_list(lp, COLUMN_SEP, COMMENT_SEP, cp) != 0) {		\
		adm_err_setf(ADM_NOCATS, DB_ERR_NO_MEMORY, 			\
		    DB_ERR_NO_MEMORY_TXT, METHOD_NAME);				\
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);			\
		exit(ADM_FAILURE);						\
	}									\
}

/*
 * Macro to do a setuid to client before NIS+ write ops.  We ignore errors.
 */
#define	su_to_client {								\
	u_int	xxat, xxaf;							\
	uid_t	xxid;								\
	Adm_cpn	*xxcpn;								\
	if (adm_auth_client(&xxat, &xxaf, &xxid, &xxcpn) == 0)			\
	        setuid(xxid);							\
}

#ifdef  __cplusplus
}
#endif

#endif	/* !_CL_DATABASE_IMPL_H */
