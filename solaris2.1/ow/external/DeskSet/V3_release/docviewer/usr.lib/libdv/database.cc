#ident "@(#)database.cc	1.14 92/01/10 Copyright 1989 Sun Microsystems, Inc."

#include <doc/database.h>
#include <unistd.h>


/*
 * Debugging support.
 */
#ifdef	DEBUG
static int _dbm_status(char *);
#define	DbmStatus(x)	_dbm_status(x)
#else
#define	DbmStatus(x)	dbm_error(handle)
#endif	DEBUG


DATABASE::DATABASE(STRING &path)
{
	DbgFunc("DATABASE constructor: " << path << "\n");

	assert(path != NULL_STRING);
	
	pathname = path;
	handle = NULL;
}

DATABASE::~DATABASE()
{
	DbgFunc("DATABASE destructor: " << pathname << "\n");
	
	if (IsOpen())
		dbm_close(handle);
}

int
DATABASE::Open(int flags, int mode)
{
	assert( ! IsOpen());

	DbgFunc("DATABASE open: " << pathname << "\n");
	
	if ((handle = dbm_open(pathname, flags, mode))  ==  NULL) {
		DbgHigh("DATABASE open failed: " << pathname << "\n");
		return(-1);	
	}

	return(0);
}

int
DATABASE::Close()
{
	DbgFunc("DATABASE Close: " << pathname << "\n");


	if (IsOpen())
		dbm_close(handle);
	handle = NULL;

	return(0);
}

/*
 * See if database exists.
 * Check for presence of '.dir' and '.pag' files.
 *
 * Returns non-zero if database exists, otherwise returns 0.
 */
int
DATABASE::Exists()
{
	STRING	dbfile;

	dbfile = pathname + ".dir";
	if (access(dbfile, F_OK)  !=  0)
		return(0);

	dbfile = pathname + ".pag";
	if (access(dbfile, F_OK)  !=  0)
		return(0);

	return(1);
}

/*
 * Static version of the above.  Useful if you just want to see if
 * a database exists, but don't want to actually create a DATABASE object.
 * This version should probably replace the one above.
 */
int
DATABASE::Exists(STRING &pathname)
{
	STRING	dbfile;

	dbfile = pathname + ".dir";
	if (access(dbfile, F_OK)  !=  0)
		return(0);

	dbfile = pathname + ".pag";
	if (access(dbfile, F_OK)  !=  0)
		return(0);

	return(1);
}

/*
 * Remove database.  Delete all files associated with this database (.dir, .pag).
 *
 * Returns zero if database is successfully removed, otherwise returns non-zero.
 */
int
DATABASE::Remove()
{
	STRING	dirfile, pagfile;	// files comprising database

	dirfile = pathname + ".dir";
	pagfile = pathname + ".pag";

	if (unlink(dirfile) == 0  &&  unlink(pagfile) == 0)
		return(0);
	else
		return(-1);
}

int
DATABASE::Insert(datum key, datum record)
{
	assert(IsOpen());
	
	dbm_store(handle, key, record, DBM_INSERT);

	return(DbmStatus("Insert"));
}

int
DATABASE::Replace(datum key, datum record)
{
	assert(IsOpen());
	
	dbm_store(handle, key, record, DBM_REPLACE);

	return(DbmStatus("Replace"));
}

int
DATABASE::Delete(datum key)
{
	assert(IsOpen());

	dbm_delete(handle, key);

	return(DbmStatus("Delete"));
}

datum
DATABASE::Find(datum key)
{
	datum	rec;

	assert(IsOpen());
	
	rec = dbm_fetch(handle, key);

	(void) DbmStatus("Find");
	return(rec);
}

datum
DATABASE::FirstKey()
{
	datum	key;

	assert(IsOpen());
	
	key = dbm_firstkey(handle);

	(void) DbmStatus("FirstKey");
	return(key);
}

datum
DATABASE::NextKey()
{
	datum	key;

	assert(IsOpen());
	
	key = dbm_nextkey(handle);

	(void) DbmStatus("NextKey");
	return(key);
}

#ifdef	DEBUG
int
DATABASE::_dbm_status(char *s)
{
	int	status;

	if ((status = dbm_error(handle))  ==  0)
		DbgLow("DATABASE " << s << ": " << pathname << "\n");
	else
		DbgHigh("DATABASE " << s << " ERROR: " << pathname << "\n");

	return(status);
}
#endif	DEBUG
