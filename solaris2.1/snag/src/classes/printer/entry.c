/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)entry.c	1.3	92/06/09 SMI"

/*
 * These subroutines do all manipulation on nisplus table entries
 */

#include <string.h>
#include <rpcsvc/nis.h>
#include "cl_printer_parms.h"
#include "cl_printer_impl.h"
#include <libintl.h>

extern int errno;

int 
get_nis_table_object(	char *table,
			char *domain,
			nis_object **nobj)
{
	char *tmpptr;
	nis_result *zresptr;

	if ((tmpptr = (char *) malloc(strlen(table)+strlen(domain)+2))
			== (char *) NULL)
		return (PRT_NO_MEMORY);

	strcpy(tmpptr, table);
	if ((strcmp(domain, DOTDOMAIN)) != 0)
		strcat(tmpptr, DOTDOMAIN);
	strcat(tmpptr, domain);

	zresptr = nis_lookup(tmpptr, FOLLOW_LINKS|EXPAND_NAME);

	free(tmpptr);

	if (zresptr->status != NIS_SUCCESS)
		return (zresptr->status);

	*nobj = nis_clone_object(zresptr->objects.objects_val,
			(nis_object *) NULL);
	nis_freeresult(zresptr);

	return (PRT_SUCCESS);
}

int
createentry(	char *table,
		char *domainname,
		nis_object *tblobj,
		nis_object **retptr)
{
	nis_object *entobj;
	entry_obj *eo;		/* entry object pointer */
	nis_result *zresptr;
	char *tmpptr;
	entry_col *entptr;

	if ((entobj = (nis_object *) malloc (sizeof (nis_object)))
			== (nis_object *) NULL) {
		return (PRT_NO_MEMORY);
	}

	entobj->zo_name = tblobj->zo_name;
	entobj->zo_owner = nis_local_principal();
	entobj->zo_group = nis_local_group();
	entobj->zo_domain = tblobj->zo_domain;
	entobj->zo_access = tblobj->zo_access;
	entobj->zo_ttl = tblobj->zo_ttl;
	entobj->zo_data.zo_type = ENTRY_OBJ;
	eo = &(entobj->zo_data.objdata_u.en_data);
	eo->en_type = tblobj->TA_data.ta_type;
	eo->en_cols.en_cols_len = tblobj->TA_data.ta_maxcol;
	eo->en_cols.en_cols_val = (entry_col *) calloc(tblobj->TA_data.ta_maxcol, sizeof(entry_col));

	if (eo->en_cols.en_cols_val == (entry_col *) NULL) {
		free(entobj);
		return (PRT_NO_MEMORY);
	}

	*retptr = entobj;
	return (PRT_SUCCESS);
}

u_int
destroyentry(zobj)
nis_object *zobj;
{

	if (zobj->zo_data.objdata_u.en_data.en_cols.en_cols_val
			!= (entry_col *) NULL)
		free(zobj->zo_data.objdata_u.en_data.en_cols.en_cols_val);

	free(zobj);

	return (PRT_SUCCESS);
}


int
addentry(	char *domainname,
		char *printername,
		char *printerhost,
		char *description)
{
	nis_object *entobj;	/* the nis object for the table entry */
	nis_object *tblobj;	/* and a pointer to a nis table object */
	nis_result *zresptr;
	char *tmpptr;
	u_int numcols = 0;
	u_int i;
	char *tablename;
	char *column, *nextcol;
	entry_col *entcol;
	int err;

	tablename = PRT_NIS_TABLE_NAME;

	err = get_nis_table_object(tablename, domainname, &tblobj);
	if (err != PRT_SUCCESS) {
		return (err);
	}

	/*
	 * Now that we have been able to successfully retrieve the
	 * table from NIS+, we will use the domain name found in the
	 * table object as the proper domain name...(name service
	 * lookups can expand names properly while information database
	 * services do not; operations on table entries are considered
	 * information database services.)
	 * and we will use the table name provided as the name of the
	 * object.
	 */

	tablename = tblobj->zo_name;
	domainname = tblobj->zo_domain;

	err = createentry(tablename, domainname, tblobj, &entobj);
	if (err != PRT_SUCCESS) {
		return (err);
	}

	entcol = entobj->zo_data.objdata_u.en_data.en_cols.en_cols_val;
	entcol[0].ec_flags = 0;
	entcol[0].ec_value.ec_value_len = strlen(printername)+1;
	entcol[0].ec_value.ec_value_val = printername;

	entcol[1].ec_flags = 0;
	entcol[1].ec_value.ec_value_len = strlen(printerhost)+1;
	entcol[1].ec_value.ec_value_val = printerhost;

	entcol[2].ec_flags = 0;
	entcol[2].ec_value.ec_value_len = strlen(description)+1;
	entcol[2].ec_value.ec_value_val = description;

	if ((tmpptr = (char *) malloc(strlen(tablename) + strlen(domainname) +2))
			== (char *) NULL) {
		destroyentry(entobj);
		return (PRT_NO_MEMORY);
	}

	strcpy (tmpptr, tablename);
	if ((strcmp (domainname, DOTDOMAIN)) != 0)
		strcat(tmpptr, DOTDOMAIN);
	strcat(tmpptr, domainname);

#ifdef DEBUG
	nis_print_object(entobj);
#endif
	zresptr = nis_add_entry((nis_name)tmpptr, entobj, 0);

	err = zresptr->status;
	nis_freeresult(zresptr);

	if (err != NIS_SUCCESS) {
		destroyentry(entobj);
		nis_destroy_object(tblobj);	/* free cloned table object */
		return (err);
	}

	nis_destroy_object(tblobj);	/* free cloned table object */
	free(tmpptr);
	destroyentry(entobj);

	return (PRT_SUCCESS);
}


int
delete_entry(	char *domainname,
		char *printername,
		char *printerhost)
{
	nis_object *tblobj;	/* the nis object for the table object */
	nis_result *zresptr;
	table_col *tblcolptr;
	char *tablename;
	char *tmpptr, *number;
	u_int numcols, i;
	u_int criterion = FALSE;
	int err;

	tablename = PRT_NIS_TABLE_NAME;

	err = get_nis_table_object(tablename, domainname, &tblobj);
	if (err != PRT_SUCCESS) {
		return (err);
	}

	domainname = tblobj->zo_domain;
	tablename = tblobj->zo_name;

	numcols = tblobj->zo_data.objdata_u.ta_data.ta_maxcol;

	if ((tmpptr = (char *) malloc(NIS_MAXATTRVAL)) == (char *) NULL) {
		return (PRT_NO_MEMORY);
	}

	sprintf(tmpptr, "[%s=%s,%s=%s],%s",
			PRT_PRINTER_NAME_PAR, printername,
			PRT_PRINTER_HOST_PAR, printerhost,
			tablename);

	if ((strcmp(domainname, DOTDOMAIN)) != 0)
		strcat(tmpptr, DOTDOMAIN);

	strcat (tmpptr, domainname);

	zresptr = nis_remove_entry(tmpptr, NULL, 0);

	if (zresptr->status != NIS_SUCCESS) {
		return (zresptr->status);
	}

	/*
	 * free object cloned in get_nis_table
	 */
	nis_destroy_object(tblobj);
	return (PRT_SUCCESS);
}


modify_entry(	char *domainname,
		char *printername,
		char *printerhost,
		char *description)
{
	nis_object *zobj;	/* the nis object for the table entry */
	nis_object *tblobj;
	table_col *tblcolptr;
	nis_result *zresptr;
	char *tmpptr;
	char *tmpptr2;
	entry_col *entptr;
	u_int criterion = FALSE;
	u_int numcols = 0;
	u_int i;
	char *tablename;
	nis_object *modobject;
	int err;

	tablename = PRT_NIS_TABLE_NAME;

	err = get_nis_table_object(tablename, domainname, &tblobj);
	if (err != PRT_SUCCESS) {
		return (err);
	}

	domainname = tblobj->zo_domain;
	tablename = tblobj->zo_name;

	numcols = tblobj->zo_data.objdata_u.ta_data.ta_maxcol;

	if ((tmpptr = (char *) malloc(NIS_MAXATTRVAL)) == (char *) NULL) {
		return (PRT_NO_MEMORY);
	}

	sprintf(tmpptr, "[%s=%s,%s=%s],%s",
			PRT_PRINTER_NAME_PAR, printername,
			PRT_PRINTER_HOST_PAR, printerhost,
			tablename);

	if ((strcmp (domainname, DOTDOMAIN)) != 0)
		strcat(tmpptr, DOTDOMAIN);
	strcat(tmpptr, domainname);

	tmpptr2 = strdup(tmpptr);

	zresptr = nis_list((nis_name)tmpptr, FOLLOW_LINKS|EXPAND_NAME,
			NULL, NULL);

	if (zresptr->status != NIS_SUCCESS) {
		return (zresptr->status);
	}

	/*
	 * we can only modify the third column which
	 * contains the printer description
	 */
	modobject = zresptr->objects.objects_val;
	modobject->zo_data.objdata_u.en_data.en_cols.en_cols_val[2].ec_value.ec_value_val = description;
	modobject->zo_data.objdata_u.en_data.en_cols.en_cols_val[2].ec_value.ec_value_len = strlen(description)+1;
	modobject->zo_data.objdata_u.en_data.en_cols.en_cols_val[2].ec_flags |= EN_MODIFIED;

#ifdef DEBUG
	nis_print_object(modobject);
#endif

	zresptr = nis_modify_entry((nis_name)tmpptr2, modobject, 0);

	nis_destroy_object(modobject);
	free(tmpptr);
	free(tmpptr2);

	if (zresptr->status != NIS_SUCCESS) {
		return (zresptr->status);
	}

	nis_destroy_object(tblobj);	/* free obj returned from get_table */
	return (PRT_SUCCESS);
}


int
get_entry(	char *domainname,
		char *printername,
		char *printerhost,
		char **description)
{
	nis_object *tblobj;
	nis_object *entobj;
	table_col *tblcolptr;
	nis_result *zresptr;
	char *tmpptr;
	u_int numcols = 0;
	u_int i, j;
	u_int criterion;
	char *tablename;
	char *name, *value;
	int err;

	tablename = PRT_NIS_TABLE_NAME;

	err = get_nis_table_object(tablename, domainname, &tblobj);
	if (err != PRT_SUCCESS) {
		return (err);
	}

	domainname = tblobj->zo_domain;
	tablename = tblobj->zo_name;

	numcols = tblobj->zo_data.objdata_u.ta_data.ta_maxcol;

	if ((tmpptr = (char *) malloc(NIS_MAXATTRVAL)) == (char *) NULL) {
		return (PRT_NO_MEMORY);
	}

	sprintf(tmpptr, "[%s=%s,%s=%s],%s",
			PRT_PRINTER_NAME_PAR, printername,
			PRT_PRINTER_HOST_PAR, printerhost,
			tablename);

	if ((strcmp(domainname, DOTDOMAIN)) != 0)
		strcat(tmpptr, DOTDOMAIN);

	strcat (tmpptr, domainname);

	zresptr = nis_list(tmpptr, FOLLOW_LINKS|EXPAND_NAME,
			NULL, NULL);

	if (zresptr->status != NIS_SUCCESS) {
		return (zresptr->status);
	}

	entobj = zresptr->objects.objects_val;

	*description = strdup(entobj->zo_data.objdata_u.en_data.en_cols.en_cols_val[2].ec_value.ec_value_val);

	return (PRT_SUCCESS);
}
