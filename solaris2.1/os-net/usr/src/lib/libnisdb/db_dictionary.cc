/*
 *	db_dictionary.cc
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)db_dictionary.cc	1.7	92/07/14 SMI"

#include "db_headers.h"
#include "db_entry.h"
#include "db_dictionary.h"

#include <stdio.h>
#include <string.h>
#include <malloc.h>
#ifdef TDRPC
#include <sysent.h>
#endif
#include <unistd.h>
#include <syslog.h>
#include <rpc/xdr.h>


/* *************** dictionary version ****************** */

#define DB_MAGIC 0x12340000
#define DB_MAJOR 0
#define DB_MINOR 9
#define DB_CURRENT_VERSION (DB_MAGIC|DB_MAJOR<<8|DB_MINOR)

/* 
 * Checks for valid version.  For now, there is only one.
 * In the future, there might be a range of versions that are acceptable.
 */
static inline bool_t
db_valid_version( u_int vers )
{
	return (vers == DB_CURRENT_VERSION);
}

static char*
db_version_str( u_int vers )
{
	static char vstr[128];
	u_int d_major =  (vers&0x0000ff00)>>8;
	u_int d_minor =  (vers&0x000000ff);
	sprintf( vstr, "SunSoft, SSM, Version %d.%d", d_major, d_minor );
	return( vstr );
}


/* 
 * Special XDR version that checks for a valid version number.
 * If we don't find an acceptable version, exit immediately instead
 * of continuing to xdr rest of dictionary, which might lead to
 * a core dump if the formats between versions are incompatible.
 * In the future, there might be a switch to determine versions
 * and their corresponding XDR routines for the rest of the dictionary.
 */
extern "C" {
bool_t
xdr_db_dict_version(XDR *xdrs, void **objp)
{
	if (xdrs->x_op == XDR_DECODE) {
		if (!xdr_u_int(xdrs, (u_int*) objp) ||
		    !db_valid_version(((u_int) *objp))) {
			syslog(LOG_ERR, 
       "db_dictionary: invalid dictionary format! Expecting %s",
			       db_version_str(DB_CURRENT_VERSION));
			fprintf(stderr,
       "db_dictionary: invalid dictionary format! Expecting %s\n",
			       db_version_str(DB_CURRENT_VERSION));
			exit(1);
		}
	} else if (!xdr_u_int(xdrs, (u_int*) objp))
		return (FALSE);
	return (TRUE);
}

};


/* ******************* dictionary data structures *************** */
/* Delete contents of single db_table_desc pointed to by 'current.' */
static void
delete_table_desc(db_table_desc *current)
{
	if (current->table_name != NULL) delete current->table_name;
	if (current->scheme != NULL) delete current->scheme;
	if (current->database != NULL) delete current->database;
	delete current;
}

/* Delete list of db_table_desc pointed to by 'head.' */
static void
delete_bucket(db_table_desc *head)
{
	db_table_desc * nextone, *current;

	for (current = head; current != NULL;) {
		nextone = current->next;	// remember next
		delete_table_desc(current);
		current = nextone;		// go for next one
	}
}

static void
delete_dictionary(db_dict_desc *dict)
{
	db_table_desc* bucket;
	int i;
	if (dict) {
		if( dict->tables.tables_val ) {
			/* delete each bucket */
			for( i=0; i < dict->tables.tables_len; i++ )
				bucket = dict->tables.tables_val[i];
				if( bucket )
					delete_bucket(bucket);
			/* delete table */
			delete dict->tables.tables_val; 
		}
		/* delete dictionary */
		delete dict;
	}
}

/* Relocate bucket starting with this entry to new hashtable 'new_tab'. */
static void
relocate_bucket(db_table_desc* bucket,
		db_table_desc_p *new_tab, unsigned long hashsize)
{
	db_table_desc_p np, next_np, *hp;

	for (np = bucket; np != NULL; np = next_np) {
		next_np = np->next;
		hp = &new_tab[np->hashval % hashsize];
		np->next = *hp;
		*hp = np;
	}
}

/*
 * Return pointer to entry with same hash value and table_name
 * as those supplied.  Returns NULL if not found.
 */
static db_status
enumerate_bucket(db_table_desc* bucket, db_status(*func)(db_table_desc *))
{
	db_table_desc_p np;
	db_status status;

	for (np = bucket; np != NULL; np = np->next) {
		status = (func)(np);
		if( status != DB_SUCCESS )
			return( status );
	}
	return (DB_SUCCESS);
}


/*
 * Return pointer to entry with same hash value and table_name
 * as those supplied.  Returns NULL if not found.
 */
static db_table_desc_p
search_bucket(db_table_desc* bucket, unsigned long hval, char *target)
{
	db_table_desc_p np;

	for (np = bucket; np != NULL; np = np->next) {
		if (np->hashval == hval && 
		    strcmp(np->table_name, target) == 0) {
			break;
		}
	}
	return (np);
}


/*
 * Remove entry with the specified hashvalue and target table name.
 * Returns 'TRUE' if successful, FALSE otherwise.
 * If the entry being removed is at the head of the list, then
 * the head is updated to reflect the removal. The storage for the 
 * entry is freed. 
 */
static bool_t
remove_from_bucket(db_table_desc_p bucket,
		   db_table_desc_p *head, unsigned long hval, char *target)
{
	db_table_desc_p np, dp;

	/* Search for it in the bucket */
	for (dp = np = bucket; np != NULL; np = np->next) {
		if (np->hashval == hval && 
		    strcmp(np->table_name, target) == 0) {
			break;
		} else {
			dp = np;
		}
	}

	if (np == NULL) return FALSE;	// cannot delete if it is not there

	if (dp == np) {
		*head = np->next;	// deleting head of bucket
	} else {
		dp->next = np->next;	// deleting interior link
	}
	delete_table_desc( np );

	return (TRUE);
}


/*
 * Add given entry to the bucket pointed to by 'bucket'.
 * If an entry with the same table_name is found, no addition
 * is done.  The entry is added to the head of the bucket.  
 */
static bool_t
add_to_bucket(db_table_desc_p bucket, db_table_desc **head, db_table_desc_p td)
{
	db_table_desc_p curr, prev;
	register char* target_name;
	unsigned long target_hval;
	target_name = td->table_name;
	target_hval = td->hashval;

	/* Search for it in the bucket */
	for (prev = curr = bucket; curr != NULL; curr = curr->next) {
		if (curr->hashval == target_hval && 
		    strcmp(curr->table_name, target_name ) ) {
			break;
		} else {
			prev = curr;
		}
	}

	if(curr != NULL)
		return(FALSE);  /* duplicates not allowed */

	curr = *head;
	*head = td;
	td->next = curr;
	return (TRUE);
}


/* Print bucket starting with this entry. */
static void
print_bucket( db_table_desc *head)
{
	db_table_desc *np;
	for (np = head; np != NULL; np = np->next) {
		printf( "%s: %d\n", np->table_name, np->hashval );
	}
}

static db_status
print_table( db_table_desc *tbl)
{
	if( tbl == NULL )
		return( DB_BADTABLE );
	printf("%s: %d\n", tbl->table_name, tbl->hashval );
	return( DB_SUCCESS );
}


static int hashsizes[] = {		/* hashtable sizes */
	11,
	53,
	113,
	337,
	977,
	2053,
	4073,
	8011,
	16001,
	0
};

#define	CALLOC_LIMIT 536870911

/* Returns the next size to use for the hash table */
static unsigned int
get_next_hashsize(long unsigned oldsize)
{
	long unsigned newsize, n;
	if (oldsize == 0)
		newsize = hashsizes[0];
	else {
		for (n = 0; newsize = hashsizes[n++];)
			if (oldsize == newsize) {
				newsize = hashsizes[n];	/* get next size */
				break;
			}
		if (newsize == 0)
			newsize = oldsize * 2 + 1;	/* just double */
	}
	return (newsize);
}

/* Grow the current hashtable upto the next size.
   The contents of the existing hashtable is copied to the new one and
   relocated according to its hashvalue relative to the new size.
   Old table is deleted after the relocation.
*/
static void
grow_dictionary( db_dict_desc_p dd )
{
	unsigned int oldsize, i, new_size;
	db_table_desc_p * oldtab, *newtab;

	oldsize = dd->tables.tables_len;
	oldtab = dd->tables.tables_val;

	new_size = get_next_hashsize(oldsize);

	if (new_size > CALLOC_LIMIT) {
		FATAL("db_dictionary::grow: table size exceeds calloc limit",
			DB_MEMORY_LIMIT);
	}

	if ((newtab = (db_table_desc_p*)
		calloc((unsigned int) new_size,
			sizeof (db_table_desc_p))) == NULL) {
		FATAL("db_dictionary::grow: cannot allocate space", 
		      DB_MEMORY_LIMIT);
	}

	if (oldtab != NULL) {		// must transfer contents of old to new
		for (i = 0; i < oldsize; i++) {
			relocate_bucket(oldtab[i], newtab, new_size);
		}
		delete oldtab;		// delete old hashtable
	}

	dd->tables.tables_val = newtab;
	dd->tables.tables_len = new_size;
}

#define	HASHSHIFT	3
#define	HASHMASK	0x1f

static u_int
get_hashval(char* value)
{
	int i, len;
	u_int hval = 0;

	len = strlen(value);
	for (i = 0; i < len; i++) {
		hval = ((hval<<HASHSHIFT)^hval);
		hval += (value[i] & HASHMASK);
	}

	return (hval);
}

static db_status
enumerate_dictionary(db_dict_desc *dd, db_status (*func) (db_table_desc*))
{
	int i;
	db_table_desc *bucket;
	db_status status;

	if (dd == NULL )
		return (DB_SUCCESS);

	for( i=0; i < dd->tables.tables_len; i++ ) {
		bucket = dd->tables.tables_val[i];
		if( bucket ) {
			status = enumerate_bucket( bucket, func );
			if( status != DB_SUCCESS )
				return status;
		}
	}

	return( DB_SUCCESS );
}


/*
 * Look up target table_name in hashtable and return its db_table_desc.
 * Return NULL if not found.
 */
static db_table_desc *
search_dictionary(db_dict_desc *dd, char* target)
{
	register unsigned long hval;
	unsigned long bucket;

	if (target == NULL || dd == NULL || dd->tables.tables_len == 0 )
		return (NULL);

	hval = get_hashval(target);
	bucket = hval % dd->tables.tables_len;

	db_table_desc_p fst = dd->tables.tables_val[bucket];

	if (fst != NULL)
		return (search_bucket(fst, hval, target));
	else
		return (NULL);
}

/*
 * Remove the entry with the target table_name from the dictionary.
 * If successful, return DB_SUCCESS; otherwise DB_NOTUNIQUE if target
 * is null; DB_NOTFOUND if entry is not found.
 * If successful, decrement count of number of entries in hash table.
 */
static db_status
remove_from_dictionary(db_dict_desc* dd, char* target)
{
	register unsigned long hval;
	unsigned long bucket;
	register db_table_desc *fst;

	if (target == NULL)
		return (DB_NOTUNIQUE);
	if (dd == NULL || dd->tables.tables_len == 0)
		return (DB_NOTFOUND);
	hval = get_hashval(target);
	bucket = hval % dd->tables.tables_len;
	fst = dd->tables.tables_val[bucket];
	if (fst == NULL)
		return (DB_NOTFOUND);
	if (remove_from_bucket( fst, &dd->tables.tables_val[bucket], 
			       hval, target)) {
		--(dd->count);
		return (DB_SUCCESS);
	} else
		return (DB_NOTFOUND);
}

/*
 * Add a new db_table_desc to the dictionary.
 * Return DB_NOTUNIQUE, if entry with identical table_name
 * already exists.  If entry is added, return DB_SUCCESS.
 * Increment count of number of entries in index table and grow table
 * if number of entries equals size of table.
 */
static db_status
add_to_dictionary(db_dict_desc_p dd, db_table_desc *td)
{
	register unsigned long hval;
	char* target;

	if (dd == NULL)
		return(DB_NOTFOUND);

	if( td == NULL )
		return(DB_NOTFOUND);
	target = td->table_name;
	if (target == NULL)
		return (DB_NOTUNIQUE);

	hval = get_hashval(target);

	if (dd->tables.tables_val == NULL) 
		grow_dictionary( dd );

	db_table_desc_p fst;
	unsigned long bucket;
	bucket = hval % dd->tables.tables_len;
	fst = dd->tables.tables_val[bucket];
	td->hashval = hval;
	if (fst == NULL)  { /* Empty bucket */
		dd->tables.tables_val[bucket] = td;
	} else if (add_to_bucket(fst, &dd->tables.tables_val[bucket], td)) {
		;  /* do nothing */
	} else return (DB_NOTUNIQUE);

	/* increase hash table size if number of entries equals table size */
	if (++(dd->count) > dd->tables.tables_len)
		grow_dictionary( dd );

	return (DB_SUCCESS);
}

/* ******************* pickling routines for dictionary ******************* */


/* Does the actual writing to/from file specific for db_dict_desc structure. */
static bool_t
transfer_aux(XDR* x, pptr tbl)
{
	return (xdr_db_dict_desc_p(x, (db_dict_desc_p *) tbl));
}

class pickle_dict_desc: public pickle_file {
    public:
	pickle_dict_desc(char* f, pickle_mode m) : pickle_file(f, m) {}

	/* Transfers db_dict_desc structure pointed to by dp to/from file. */
	int transfer(db_dict_desc_p * dp)
		{ return (pickle_file::transfer((pptr) dp, &transfer_aux)); }
};

/* ************************ dictionary methods *************************** */

/*
 * Initialize dictionary from contents in 'file'.
 * If there is already information in this dictionary, it is removed.
 * Therefore, regardless of whether the load from the file succeeds,
 * the contents of this dictionary will be altered.  Returns
 * whether table has been initialized successfully.
 */
bool_t
db_dictionary::init(char* file)
{
	int status;

	db_shutdown();

	pickle_dict_desc f(file, PICKLE_READ);
	filename = strdup(file);
	if (filename == NULL)
		FATAL("db_dictionary::init: could not allocate space",
			DB_MEMORY_LIMIT);

	int len = strlen(filename);
	tmpfilename = new char[len+5];
	if (tmpfilename == NULL)
		FATAL("db_dictionary::init: could not allocate space",
			DB_MEMORY_LIMIT);
	sprintf(tmpfilename, "%s.tmp", filename);

	dictionary = NULL;

	/* load dictionary */
	if( (status=f.transfer(&dictionary)) < 0) {
		initialized = FALSE;
	} else if( status == 1 ) {  /* no dictionary exists, create one */
		dictionary = new db_dict_desc;
		if( dictionary == NULL )
			FATAL("db_dictionary::init: could not allocate space",
			      DB_MEMORY_LIMIT);
		dictionary->tables.tables_len = 0;
		dictionary->tables.tables_val = NULL;
		dictionary->count = 0;
		dictionary->vers = DB_CURRENT_VERSION;
		initialized = TRUE;
	} else  /* dictionary loaded successfully */
		initialized = TRUE;

	return (initialized);
}

/* Frees memory of filename and tables.  Does not affect on disk storage. */
db_status
db_dictionary::db_shutdown()
{
	if( !initialized )
		return( DB_SUCCESS ); /* DB_NOTFOUND? */

	if (filename) {
		delete filename;
		filename = NULL;
	}
	if (tmpfilename) {
		delete tmpfilename;
		tmpfilename = NULL;
	}
	if (dictionary) {
		delete_dictionary(dictionary);
		dictionary = NULL;
	}
	initialized = FALSE;

	return( DB_SUCCESS );
}

/*
 * Dump contents of this dictionary (minus the database representations)
 * to its file. Returns 0 if operation succeeds, -1 otherwise.
 */
int
db_dictionary::dump()
{
	int status;

	if (!initialized) return (-1);

	unlink(tmpfilename);  /* get rid of partial dumps */
	pickle_dict_desc f(tmpfilename, PICKLE_WRITE);

	status = f.transfer(&dictionary); 	/* dump table descs */
	if( status != 0 ) {
		WARNING("db_dictionary::dump: could not write out dictionary");
	} else if (rename(tmpfilename, filename) < 0){
		perror(tmpfilename);
		WARNING("db_dictionary::dump: could not rename temp file");
		status = -1;
	}

	return( status );
}

static db_status
db_standby_aux( db_table_desc* tbl )
{
	if( tbl == NULL )
		return( DB_BADTABLE);
	if(tbl->database != NULL)
		tbl->database->close_log();
	return( DB_SUCCESS);
}

/* closes any open log files for all tables in dictionary or 'tab'.
	    "tab" is an optional argument.
 */
db_status
db_dictionary::db_standby(char* tab)
{
	db_table_desc *tbl;

	if (!initialized) return (DB_BADTABLE);  /* DB_BADDICTIONARY? */

	if( tab == NULL )
		return( enumerate_dictionary(dictionary, &db_standby_aux));

	if( (tbl = find_table_desc(tab)) == NULL)
		return(DB_BADTABLE);

	return( db_standby_aux( tbl ) );
}

/*
 * Returns db_table_desc of table name 'tab'.  'prev', if supplied,
 * is set to the entry located ahead of 'tab's entry in the dictionary.
 */
db_table_desc*
db_dictionary::find_table_desc(char* tab)
{
	if (!initialized) return (NULL);

	return(search_dictionary( dictionary, tab ));
}

/*
 * Return database structure of table named by 'tab'.
 * If 'where' is set, set it to the table_desc of 'tab.'
 * If the database is loaded in from stable store if it has not been loaded.
 * If it cannot be loaded, it is initialized using the scheme stored in
 * the table_desc.  NULL is returned if the initialization fails.
 */
db *
db_dictionary::find_table(char* tab, db_table_desc **where)
{
	if (!initialized) return (NULL);

	db_table_desc* tbl = find_table_desc(tab);
	if (where) *where = tbl;
	db *dbase = NULL;

	if (tbl == NULL) return (NULL);		// not found

	if (tbl->database != NULL) return (tbl->database);  // return handle

	dbase = tbl->database = new db(tab); 	// need to load in/init database

	if (dbase == NULL) {
		FATAL("db_dictionary::find_table: could not allocate space",
			DB_MEMORY_LIMIT);
	}

	if (dbase->load())			// try to load in database
		return (dbase);

	WARNING("db_dictionary::find_table: could not load database");
	delete dbase;
	tbl->database = NULL;
	return (NULL);
}

/*
 * Add table with given name 'tab' and description 'zdesc' to dictionary.
 * Returns FALSE if table already exists, or if no memory can be found
 * to store the descriptor, or if dictionary has not been intialized.
 * Dictionary is updated to stable store if addition is successful.
 * Fatal error occurs if dictionary cannot be saved.
 * Returns TRUE if dictionary has been updated successfully.
*/
bool_t
db_dictionary::add_table(char* tab, table_obj* zdesc)
{
	if (!initialized) return FALSE;

	if (find_table_desc(tab) != NULL)
		return (FALSE);			// table already exists

	db_table_desc *newhead;
	if ((newhead = new db_table_desc) == NULL) {
		FATAL("db_dictionary::add_table: could not allocate space for new table", DB_MEMORY_LIMIT);
	}

	newhead->scheme = NULL;
	newhead->database = NULL;
	newhead->table_name = NULL;
	newhead->next = NULL;

	if ((newhead->scheme = new db_scheme(zdesc)) == NULL) {
		delete_table_desc( newhead );
		FATAL("db_dictionary::add_table: could not allocate space for scheme", DB_MEMORY_LIMIT);
	}

	if (newhead->scheme->numkeys() == 0) {
		WARNING("db_dictionary::add_table: could not translate table_obj to scheme");
		delete_table_desc( newhead );
		return (FALSE);
	}

	if ((newhead->table_name = strdup(tab)) == NULL) {
		delete_table_desc( newhead );
		FATAL("db_dictionary::add_table: could not allocate space for table name", DB_MEMORY_LIMIT);
	}

	/* initialize table */
	newhead->database = new db(tab);
	if (newhead->database == NULL) {
		FATAL("db_dictionary::add_table: could not allocate space for db",
			DB_MEMORY_LIMIT);
	}
	if (newhead->database->init(newhead->scheme) == 0 ) {
		WARNING("db_dictionary::add_table: could not initialize database from scheme");
	        newhead->database->remove_files();
		delete_table_desc( newhead );
		return (FALSE);
	}

	add_to_dictionary( dictionary, newhead );

	// must do after structure has been updated 
	if (dump() != 0) {
		syslog(LOG_ERR,
		"db_dictionary::add_table: could not update dictionary");
		/* back up */
	        newhead->database->remove_files();
		remove_from_dictionary( dictionary, newhead->table_name );
		return (FALSE);
	}

	return (TRUE);
}

/*
 * Delete table with given name 'tab' from dictionary.
 * Returns FALSE if table does not exist or if dictionary has not been
 * initialized.   Dictionary is updated to stable store if deletion is
 * successful.  Fatal error occurs if dictionary cannot be saved.
 * Returns TRUE if dictionary has been updated successfully.
 * Note that the files associated with the table are also removed.
*/
bool_t
db_dictionary::delete_table(char* tab)
{
	if (!initialized) return FALSE;

	db_table_desc *tbl;
	int need_free = 0;

	if ((tbl = find_table_desc(tab)) == NULL)  // table not found
		return (FALSE);

	db *dbase = tbl->database;

	if (dbase == NULL) {		// need to get desc to access files
		dbase = new db(tab);
		need_free = 1;
	}

	if (dbase == NULL) {
		WARNING("db_dictionary::delete_table: could not create db structure");
		return (FALSE);
	}

	dbase->remove_files();		// remove physical files
	if( need_free )
		delete dbase;
	remove_from_dictionary( dictionary, tab );

	// must do this after structure has been updated.
	if (dump() != 0) {
		syslog(LOG_ERR,
		"db_dictionary::delete_table: could not update dictionary");
		/* back out procedure?  none.  Table entry will show up
		   next time server restarts (reads in dictionary),
		   but that is not as bad as leaving the table around just
		   because we couldn't update the dictionary.
                   XXX Should inform user to re-try deletion after server
                       restarts, just to clean up dictionary.
                 */
		return (FALSE);
	}

	return (TRUE);
}

/*
 * Translate given NIS attribute list to a db_query structure.
 * Return FALSE if dictionary has not been initialized, or
 * table does not have a scheme (which should be a fatal error?).
 */
db_query*
db_dictionary::translate_to_query(db_table_desc* tbl, int numattrs,
				nis_attr* attrlist)
{
	if (!initialized ||
		tbl->scheme == NULL || numattrs == 0 || attrlist == NULL)
		return (NULL);

	db_query *q = new db_query(tbl->scheme, numattrs, attrlist);
	if (q == NULL) {
		FATAL("db_dictionary::translate: could not allocate space",
			DB_MEMORY_LIMIT);
	}

	if (q->size() == 0) {
		delete q;
		return (NULL);
	}
	return (q);
}

static db_table_names gt_answer;
static int gt_posn;

static db_status
get_table_name( db_table_desc* tbl )
{
	if( tbl )
		return (DB_BADTABLE);

	if( gt_posn < gt_answer.db_table_names_len ) 
		gt_answer.db_table_names_val[gt_posn++] = 
			strdup(tbl->table_name);
	else
		return(DB_BADTABLE);

	return DB_SUCCESS;
}

/* Return the names of tables in this dictionary.
 * XXX This routine is used only for testing only;
 *     if to be used for real, need to free memory sensibly, or
 *     caller of get_table_names should have freed them.
 */
db_table_names*
db_dictionary::get_table_names()
{
	gt_answer.db_table_names_len = dictionary->count;
	gt_answer.db_table_names_val = new db_table_namep[dictionary->count];
	gt_posn = 0;
	if ((gt_answer.db_table_names_val) == NULL) {
		FATAL("db_dictionary::get_table_names: could not allocate space for names", DB_MEMORY_LIMIT);
	}

	enumerate_dictionary( dictionary, &get_table_name );
	return (&gt_answer);
}

static db_status
db_checkpoint_aux( db_table_desc *current )
{
	db *dbase;
	int status;

	if( current == NULL )
		return(DB_BADTABLE);

	if (current->database == NULL) {  /* need to load it in */
		dbase = new db(current->table_name); 
		if (dbase == NULL) {
			FATAL("db_dictionary::db_checkpoint: could not allocate space",
			      DB_MEMORY_LIMIT);
		}
		if (dbase->load() == 0) {
			WARNING("db_dictionary::db_checkpoint: could not load database");
			delete dbase;
			return(DB_BADTABLE);
		}
		current->database = dbase;
	}
	status = current->database->checkpoint();
	if(status == 0)
		return(DB_STORAGE_LIMIT);
	return(DB_SUCCESS);
}

db_status
db_dictionary::db_checkpoint(char* tab)
{
	db_table_desc *tbl;

	if (!initialized) return (DB_BADTABLE);  /* DB_BADDICTIONARY? */

	if( tab == NULL )
		return( enumerate_dictionary(dictionary, &db_checkpoint_aux));

	if ((tbl = find_table_desc(tab)) == NULL)
		return (DB_BADTABLE);

	return( db_checkpoint_aux( tbl ) );
}

