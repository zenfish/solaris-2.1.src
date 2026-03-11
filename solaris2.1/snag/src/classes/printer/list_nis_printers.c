/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)list_nis_printers.c	1.3	92/08/28 SMI"


/*
 * This command lists out the printers in the nis+ printer table
 */

#include <admin/adm_fw.h>
#include <rpcsvc/nis.h>
#include "cl_printer_parms.h"
#include "cl_printer_errs.h"
#include "cl_printer_impl.h"
#include <libintl.h>


#define	METHOD_NAME PRT_LIST_NIS_PRINTERS_MTHD

main(u_int argc, char *argv[])
{
	nis_result *zentres;
	nis_result *ztblres;
	char *tablename;
	char *domainname;
	nis_object *ztblobj;
	nis_object *zentobj;
	u_int i, j, numcols;
	table_col *tblptr;
	char *tmpptr;
	Adm_arg *argp;
	char *name, *value;

	/* give the framework a hook into the method process: */
	adm_init();

	/* check our environment before proceeding */
	check_lp_daemons(METHOD_NAME);

	/* parse parameters from command line */

	/* Get the name of the table to list */

	tablename = PRT_NIS_TABLE_NAME;

	/* Get the name of the domain in which this table exists */

	if (adm_args_geti(PRT_DOMAIN_PAR, ADM_STRING, &argp) != ADM_SUCCESS) {
		domainname = nis_local_directory();
	} else {
		domainname = argp->valuep;
	}

	if ((tmpptr = (char *) malloc(strlen(tablename)+strlen(domainname)+2))
			== (char *) NULL) {
		adm_err_setf(ADM_NOCATS,
		    PRT_CODE_AND_MSG(PRT_ERR_NOMEMORY),
		    METHOD_NAME);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	strcpy(tmpptr, tablename);

	if ((strcmp(domainname, PRT_DOTDOMAIN)) != 0)
		strcat(tmpptr, PRT_DOTDOMAIN);

	strcat (tmpptr, domainname);

	zentres = nis_list(tmpptr, FOLLOW_LINKS|EXPAND_NAME, 0, 0);

	if (zentres->status != NIS_SUCCESS) {
		if (zentres->status != NIS_NOTFOUND) {
			adm_err_setf(ADM_NOCATS,
			    PRT_CODE_AND_MSG(PRT_ERR_NISLIST_FAILED),
			    METHOD_NAME, nis_sperrno(zentres->status));
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		} else {
			adm_err_setf(ADM_NOCATS,
			    PRT_CODE_AND_MSG(PRT_ERR_NISTABLE_NOT_THERE),
			    METHOD_NAME, domainname);
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			exit(ADM_FAILURE);
		}
	}

	ztblres = nis_lookup(tmpptr, FOLLOW_LINKS|EXPAND_NAME);

	if (ztblres->status != NIS_SUCCESS) {
		adm_err_setf(ADM_NOCATS,
		    PRT_CODE_AND_MSG(PRT_ERR_NISTABLE_ACCESS),
		    METHOD_NAME, tablename,
		    nis_sperrno(ztblres->status));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	ztblobj = ztblres->objects.objects_val;

	for (i = 0; i < zentres->objects.objects_len; i++) {
		zentobj = zentres->objects.objects_val++;
		numcols = zentobj->zo_data.objdata_u.en_data.en_cols.en_cols_len;
		for (j=0; j<numcols; j++) {
			name = ztblobj->zo_data.objdata_u.ta_data.ta_cols.ta_cols_val[j].tc_name;
			value = zentobj->zo_data.objdata_u.en_data.en_cols.en_cols_val[j].ec_value.ec_value_val;
			adm_args_set(name, ADM_STRING, 
				(value != (char *) NULL ? strlen(value) : 0),
				value);
		}
		adm_args_markr();
	}
	exit(ADM_SUCCESS);
}
