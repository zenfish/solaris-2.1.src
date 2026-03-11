/*
 *	nis_db.cc
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)nis_db.cc	1.7	92/07/14 SMI"

#include "db_headers.h"
#include "db_entry.h"
#include "db.h"
#include "db_dictionary.h"

static db_dictionary Dictionary;
jmp_buf dbenv;

/* Return an empty db_result structure with its status field set to 's'. */
db_result*
empty_result(db_status s)
{
	db_result * res = new db_result;
	if (res != NULL)  {
		res->status = s;
		res->nextinfo.db_next_desc_len = 0;
		res->nextinfo.db_next_desc_val = NULL;
		res->objects.objects_len = 0;
		res->objects.objects_val = NULL;
	} else {
		WARNING("nis_db::empty_result: cannot allocate space");
	}
	return (res);
}

static db_result*
set_result(db_result* res, db_status s)
{
	if (res != NULL)  {
		res->status = s;
	}
	return (res);
}

extern "C" {

/*
 * Initialize system (dictionary) using file 'filename'.  If system cannot
 * be read from file, it is initialized to be empty. Returns TRUE if
 * initialization succeeds, FALSE otherwise.
 * This function must be called before any other.
*/
bool_t
db_initialize(char* filename)
{
	if (setjmp(dbenv) == 0)
		return (Dictionary.init(filename));
	else
		return (FALSE);
}

/*
 * Create new table using given table name and table descriptor.
 * Returns TRUE if successful; FALSE otherwise.
*/
bool_t
db_create_table(char* table_name, table_obj * table_desc)
{
	if (setjmp(dbenv) == 0)
		return (Dictionary.add_table(table_name, table_desc));
	else /* error */
		return (FALSE);
}

/*
 * Destroys table named by 'table_name.'  Returns TRUE if successful,
 * FALSE otherwise.  Note that currently, the removed table is no
 * longer accessible from this interface and all files associated with it
 * are remmoved from stable storage.
*/
bool_t
db_destroy_table(char* table_name)
{
	if (setjmp(dbenv) == 0)
		return (Dictionary.delete_table(table_name));
	else /* error */
		return (FALSE);
}

/*
 * Return a copy of the first entry in the specified table.
 * The returned structure 'db_result' contains the status, the
 * copy of the object, and a 'db_next_desc' to be used for the 'next'
 * operation.
*/
db_result *
db_first_entry_old(char* table_name)
{
	int jmp_status;
	/* allocate one now, in case we run out later */
	db_result * safety = empty_result(DB_SUCCESS);
	if ((jmp_status = setjmp(dbenv)) == 0) {
		db * dbase = Dictionary.find_table(table_name);
		if (dbase != NULL) {
			db_result *res;
			res = dbase->execute(DB_FIRST, NULL, NULL, NULL);
			if (safety) delete safety;
			return (res);
		}
		else
			return (set_result(safety, DB_BADTABLE));
	} else
		return (set_result(safety, (db_status) jmp_status));
}

/*
* Return a copy of the first entry in the specified table, that satisfies
* the given attributes.  The returned structure 'db_result' contains the status,
* the  copy of the object, and a 'db_next_desc' to be used for the 'next'
* operation.
 */
db_result * db_first_entry(char* table_name, int numattrs, nis_attr * attrname)
{
	int jmp_status;
	db_result * safety = empty_result(DB_SUCCESS);

	if ((jmp_status = setjmp(dbenv)) == 0) {
		db_table_desc * tbl = NULL;
		db * dbase = Dictionary.find_table(table_name, &tbl);
		if (tbl == NULL)
			return (set_result(safety, DB_BADTABLE));

		if (dbase != NULL) {
			db_result * res = NULL;
			db_query *query = NULL;

			if (numattrs != 0) {
				query = Dictionary.translate_to_query(tbl,
						numattrs, attrname);
				if (query == NULL)
					return (set_result(safety,
							DB_BADQUERY));
			}
			res = dbase->execute(DB_FIRST, query, NULL, NULL);
			if (query) delete query;
			if (safety) delete safety;
			return (res);
		} else
			return (set_result(safety, DB_BADTABLE));
	} else
		return (set_result(safety, (db_status) jmp_status));
}

/*
 * Return a copy of the next entry in the specified table as specified by
 * the 'next_desc'.  The returned structure 'db_result' contains the status,
 * a copy of the object, and a db_next_desc to be used for a subsequent
 * 'next' operation.
*/
db_result *
db_next_entry(char* table_name, db_next_desc * next_desc)
{
	int jmp_status;
	db_result * safety = empty_result(DB_SUCCESS);

	if ((jmp_status = setjmp(dbenv)) == 0) {
		db * dbase = Dictionary.find_table(table_name);
		if (dbase != NULL) {
			if (safety) delete safety;
			return (dbase->execute(DB_NEXT, NULL, NULL, next_desc));
		} else
			return (set_result(safety, DB_BADTABLE));
	} else
		return (set_result(safety, (db_status) jmp_status));
}

/*
 * Indicate to the system that you are no longer interested in the rest of the
 * results identified by [next_desc].  After executing this operation, the
 * [next_desc] is no longer valid (cannot  be used as an argument for next).
*/

db_result *
db_reset_next_entry(char* table_name, db_next_desc * next_desc)
{
	int jmp_status;
	db_result * safety = empty_result(DB_SUCCESS);

	if ((jmp_status = setjmp(dbenv)) == 0) {
		db * dbase = Dictionary.find_table(table_name);
		if (dbase != NULL) {
			if (safety) delete safety;
			return (dbase->execute(DB_RESET_NEXT,
						NULL, NULL, next_desc));
		} else
			return (set_result(safety, DB_BADTABLE));
	} else
		return (set_result(safety, (db_status) jmp_status));
}

/*
 * Returns copies of entries that satisfy the given attributes from table.
 * Returns the status and entries in a db_result structure.
 * If no attributes are specified, DB_BADQUERY is returned.
*/
db_result *
db_list_entries(char* table_name, int numattrs, nis_attr * attrname)
{
	int jmp_status;
	db_result * safety = empty_result(DB_SUCCESS);

	if ((jmp_status = setjmp(dbenv)) == 0) {
		db_table_desc * tbl = NULL;
		db * dbase = Dictionary.find_table(table_name, &tbl);
		if (tbl == NULL)
			return (set_result(safety, DB_BADTABLE));

		if (dbase != NULL) {
			db_result * res = NULL;
			if (numattrs != 0) {
				db_query *query;
				query = Dictionary.translate_to_query(tbl,
							    numattrs, attrname);
				if (query == NULL)
					return (set_result(safety,
								DB_BADQUERY));
				res = dbase->execute(DB_LOOKUP, query,
								NULL, NULL);
				delete query;
			} else {
				res = dbase->execute(DB_ALL, NULL, NULL, NULL);
			}
			if (safety) delete safety;
			return (res);
		} else
			return (set_result(safety, DB_BADTABLE));
	} else
		return (set_result(safety, (db_status) jmp_status));
}

/*
 * Object identified by given attribute name is added to specified table.
 * If object already exists, it is replaced.  If more than one object
 * matches the given attribute name, DB_NOTUNIQUE is returned.
 */
db_result *
db_add_entry(char* tab, int numattrs, nis_attr* attrname, entry_obj * newobj)
{
	int jmp_status;
	db_result * safety = empty_result(DB_SUCCESS);

	if ((jmp_status = setjmp(dbenv)) == 0) {
		db_table_desc * tbl = NULL;
		db * dbase = Dictionary.find_table(tab, &tbl);
		if (tbl == NULL)
			return (set_result(safety, DB_BADTABLE));

		if (dbase != NULL) {
			db_query *query = Dictionary.translate_to_query(tbl,
							numattrs, attrname);
			if (query == NULL)
				return (set_result(safety, DB_BADQUERY));
			db_result * res = dbase->execute(DB_ADD, query,
					    (entry_object *) newobj, NULL);
			delete query;
			if (safety) delete safety;
			return (res);
		} else
			return (set_result(safety, DB_BADTABLE));
	} else
		return (set_result(safety, (db_status) jmp_status));
}

/*
 * Remove object identified by given attributes from specified table.
 * If no attribute is supplied, all entries in table are removed.
 * If attributes identify more than one object, all objects are removed.
*/

db_result *
db_remove_entry(char* table_name, int num_attrs, nis_attr* attrname)
{
	int jmp_status;
	db_result * safety = empty_result(DB_SUCCESS);

	if ((jmp_status = setjmp(dbenv)) == 0) {
		db_table_desc * tbl = NULL;
		db * dbase = Dictionary.find_table(table_name, &tbl);
		db_result * res;
		if (tbl == NULL)
			return (set_result(safety, DB_BADTABLE));

		if (dbase != NULL) {
			if (num_attrs != 0) {
				db_query *query;
				query = Dictionary.translate_to_query(tbl,
						num_attrs, attrname);
				if (query == NULL)
					return (set_result(safety,
							DB_BADQUERY));
				res = dbase->execute(DB_REMOVE, query,
							NULL, NULL);
				delete query;
			} else {
				res = dbase->execute(DB_REMOVE,
							NULL, NULL, NULL);
			}
			if (safety) delete safety;
			return (res);
		} else
			return (set_result(safety, DB_BADTABLE));
	} else
		return (set_result(safety, (db_status) jmp_status));
}

/* Return a copy of the version of specified table. */
vers *
db_version(char* table_name)
{
	int jmp_status;

	if ((jmp_status = setjmp(dbenv)) == 0) {
		db * dbase = Dictionary.find_table(table_name);
		if (dbase == NULL)
			return (NULL);
		vers* v = new vers(dbase->get_version());
		if (v == NULL)
			WARNING("nis_db::db_version: cannot allocate space");
		return (v);
	} else
		return (NULL);
}

/* Return log entries since (later than) given version 'v' of table. */
db_log_list *
db_log_entries_since(char* table_name, vers * v)
{
	int jmp_status;

	if ((jmp_status = setjmp(dbenv)) == 0) {
		db * dbase = Dictionary.find_table(table_name);
		if (dbase == NULL)
			return (NULL);
		return (dbase->get_log_entries_since(v));
	} else
		return (NULL);
}

/*
 * Apply the given update specified in 'entry' to the specified table.
 * Returns DB_SUCCESS if update was executed.
 * Returns DB_NOTFOUND if update occurs too early to be applied.
*/
db_status
db_apply_log_entry(char* table_name, db_log_entry *entry)
{
	int jmp_status;

	if ((jmp_status = setjmp(dbenv)) == 0) {
		db * dbase = Dictionary.find_table(table_name);
		if (dbase == NULL)
			return (DB_BADTABLE);
		if (dbase->execute_log_entry(entry))
			return (DB_SUCCESS);   /* got executed */
		else
			return (DB_NOTFOUND);  /* not executed */
	} else
		return ((db_status) jmp_status);
}

/*
 * Checkpoint specified table (i.e. incorporate logged updates to main
 * database file).  If table_name is NULL, checkpoint all tables that
 * needs it.
*/
db_status
db_checkpoint(char* table_name)
{
	int jmp_status;

	if ((jmp_status = setjmp(dbenv)) == 0) {
		return(Dictionary.db_checkpoint(table_name));
	} else
		return ((db_status) jmp_status);
}

/* Print names of tables in system. */
void
db_print_table_names()
{
	int i;
	int jmp_status;
	if ((jmp_status = setjmp(dbenv)) == 0) {
		db_table_names * answer = Dictionary.get_table_names();
		if (answer != NULL) {
			for (i = 0; i < answer->db_table_names_len; i++) {
				printf("%s\n", answer->db_table_names_val[i]);
				delete answer->db_table_names_val[i];
			}
			delete answer;
		}
	} else
		return;
}

/* Print statistics of specified table to stdout. */
db_status
db_stats(char* table_name)
{
	int jmp_status;

	if ((jmp_status = setjmp(dbenv)) == 0) {
		db_table_desc * tbl;
		db *dbase = Dictionary.find_table(table_name, &tbl);
		if (tbl == NULL || dbase == NULL || tbl->scheme == NULL)
			return (DB_BADTABLE);

		dbase->print();
		tbl->scheme->print();
		return (DB_SUCCESS);
	} else
		return ((db_status) jmp_status);
}


/* Print statistics of indices of specified table to stdout. */
db_status
db_print_all_indices(char* table_name)
{
	int jmp_status;

	if ((jmp_status = setjmp(dbenv)) == 0) {
		db * dbase = Dictionary.find_table(table_name);
		if (dbase == NULL)
			return (DB_BADTABLE);
		dbase->print_all_indices();
		return (DB_SUCCESS);
	} else
		return ((db_status) jmp_status);
}

/* Print specified index of table to stdout. */
db_status
db_print_index(char* table_name, int which)
{
	int jmp_status;

	if ((jmp_status = setjmp(dbenv)) == 0) {
		db * dbase = Dictionary.find_table(table_name);
		if (dbase == NULL)
			return (DB_BADTABLE);
		dbase->print_index(which);
		return (DB_SUCCESS);
	} else
		return ((db_status) jmp_status);
}

/* close open files */
db_status
db_standby(char* table_name)
{
	return (Dictionary.db_standby(table_name));
}


};  /* extern "C" */
