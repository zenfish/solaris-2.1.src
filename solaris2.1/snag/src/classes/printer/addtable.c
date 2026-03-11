/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)addtable.c	1.4	92/08/27 SMI"

/*
 * These routines provide support for accessing nis+ tables
 */

#include <string.h>
#include <rpcsvc/nis.h>
#include "cl_printer_impl.h"
#include "cl_printer_errs.h"
#include "cl_printer_parms.h"
#include <libintl.h>

extern int errno;


static void
build_nis_name(
    char *search,
    char *table,
    char *domain,
    char *buff)
{
    buff[0] = '\0';
    if ((search != NULL) && (strlen(search) != 0)) {
        strcat(buff, search);
        strcat(buff, ",");
    }
    strcat(buff, table);
    if ((domain != NULL) && (strlen(domain) != 0)) {
        strcat(buff, ".");
        if (strcmp(domain, "."))
            strcat(buff, domain);
    }
}
 

nis_object *
create_tbl(
	char *table,
	char *domain,
	char *tabletype,
	int num_columns)
{
	nis_object *zobj;		/* the nis object for the table entry */
	table_obj *to;			/* table object pointer */
	u_long my_default_rights;
	char workbuffer[1024] = "";
	nis_result *existing_resptr;
	nis_object *existing_obj;

	if ((zobj = (nis_object *) malloc(sizeof (nis_object)))
			== (nis_object *) NULL)
		return ((nis_object *) NULL);

	my_default_rights = (NIS_READ_ACC+NIS_MODIFY_ACC+NIS_CREATE_ACC+NIS_DESTROY_ACC)<<8;
	my_default_rights |= WORLD_DEFAULT;
	my_default_rights |= OWNER_DEFAULT;

	zobj->zo_name = strdup(table);
	zobj->zo_domain = strdup(domain);
	zobj->zo_owner = nis_local_principal();
	/*
	 * set default values in case we can't get more specific
	 * local values below
	 */
	zobj->zo_group = nis_local_group();
	zobj->zo_access = DEFAULT_RIGHTS;
	zobj->zo_access = my_default_rights;
	zobj->zo_ttl = 12 * 60 * 60;
	zobj->zo_data.zo_type = TABLE_OBJ;

	/* look up pre-existing object (hosts database) and copy from it */
	build_nis_name(NULL, PRT_NIS_EXISTING_TABLE_NAME,
	    domain, workbuffer);
	existing_resptr = nis_lookup(workbuffer, EXPAND_NAME|FOLLOW_LINKS);
	if ((NIS_RES_STATUS(existing_resptr) == NIS_SUCCESS)
	    || (NIS_RES_STATUS(existing_resptr) == NIS_S_SUCCESS)) {
		existing_obj = NIS_RES_OBJECT(existing_resptr);
#ifdef DEBUG
		printf("lookup of existing object \"%s\" succeeded and returned this object:\n",
		    workbuffer);
		nis_print_object(existing_obj);
#endif
		zobj->zo_group = strdup(existing_obj->zo_group);
		zobj->zo_access = existing_obj->zo_access;
#ifdef DEBUG
	} else {
		printf("lookup of existing object \"%s\" failed with status %d == \"%s\"\n",
		    workbuffer,
		    NIS_RES_STATUS(existing_resptr),
		    nis_sperrno(NIS_RES_STATUS(existing_resptr)));
#endif
	}
	nis_freeresult(existing_resptr);

	to = &(zobj->zo_data.objdata_u.ta_data);
	to->ta_type = tabletype;
	to->ta_path = "";
	to->ta_maxcol = num_columns;
	to->ta_cols.ta_cols_len = to->ta_maxcol;
	to->ta_cols.ta_cols_val = (table_col *) calloc(num_columns, sizeof(table_col));

	if (to->ta_cols.ta_cols_val == (table_col *) NULL) {
		free(zobj);
		return ((nis_object *) NULL);
	}

	return (zobj);
}


u_int
destroytable(nis_object *zobj)
{

	if (zobj->zo_data.objdata_u.ta_data.ta_cols.ta_cols_val
			!= (table_col *) NULL)
		free(zobj->zo_data.objdata_u.ta_data.ta_cols.ta_cols_val);

	free(zobj->zo_name);
	free(zobj->zo_domain);
	free(zobj->zo_owner);
	free(zobj->zo_group);

	free(zobj);

	return (PRT_SUCCESS);
}


int
add_printer_table(char *domainname)
{
	nis_object *zobj;	/* the nis object for the table entry */
	table_obj *to;		/* table object pointer */
	nis_result *zresptr;
	char *tmpptr;
	u_int numcols = 0;
	u_int i, err;
	u_long flags;
	char *table_name;
	char *tabletype;
	char workbuffer[1024] = "";
	char *workptr;

	table_name = PRT_NIS_TABLE_NAME;
	strcpy(workbuffer, table_name);
	workptr = strchr(workbuffer, '.');
	if (workptr) *workptr = '\0';
	tabletype = strdup(workbuffer);
	numcols = PRT_NIS_TABLE_COLUMN_NUMBER;

	zobj = (nis_object *) create_tbl(table_name, domainname, 
					tabletype, numcols);
	if (zobj == (nis_object *) NULL) {
		return (PRT_NO_MEMORY);
	}

	zobj->zo_data.objdata_u.ta_data.ta_sep = PRT_NIS_TABLE_SEPARATOR;

	/* printer name column */
	zobj->TA_data.ta_cols.ta_cols_val[0].tc_name = PRT_PRINTER_NAME_PAR;
	zobj->TA_data.ta_cols.ta_cols_val[0].tc_rights = DEFAULT_RIGHTS;
	zobj->TA_data.ta_cols.ta_cols_val[0].tc_flags = TA_SEARCHABLE;

	/* printer server column */
	zobj->TA_data.ta_cols.ta_cols_val[1].tc_name = PRT_PRINTER_HOST_PAR;
	zobj->TA_data.ta_cols.ta_cols_val[1].tc_rights = DEFAULT_RIGHTS;
	zobj->TA_data.ta_cols.ta_cols_val[1].tc_flags = TA_SEARCHABLE;

	/* printer description column */
	zobj->TA_data.ta_cols.ta_cols_val[2].tc_name = PRT_DESCRIPTION_PAR;
	zobj->TA_data.ta_cols.ta_cols_val[2].tc_rights = DEFAULT_RIGHTS;
	zobj->TA_data.ta_cols.ta_cols_val[2].tc_flags = 0;

	if ((tmpptr = (char *) malloc(strlen(table_name)+strlen(domainname)+2))
		== (char *) NULL) {
		destroytable(zobj);
		return (PRT_NO_MEMORY);
	}
	strcpy(tmpptr, table_name);
	/*
	 * If the domain name is anything but ".", add the "." on now and
	 * then we'll add the domain name. We don't want to add the "."
	 * if the domain name is just "." because we then end up with a
	 * domain name of ".." which is WRONG.
	 */

	if ((strcmp(domainname, ".")) != 0)
		strcat(tmpptr, ".");

	strcat (tmpptr, domainname);

#ifdef DEBUG
	nis_print_object(zobj);
#endif
	zresptr = nis_add((nis_name) tmpptr, zobj);

	free(tmpptr);
	destroytable(zobj);

	err = zresptr->status;
	nis_freeresult(zresptr);

	if (err != NIS_SUCCESS) {
#ifdef DEBUG
		printf("addtable returning nis_add return code %d = \"%s\" to its own invoker\n",
		    err, nis_sperrno(err));
#endif
		return (err);
	}

	return (PRT_SUCCESS);
}
