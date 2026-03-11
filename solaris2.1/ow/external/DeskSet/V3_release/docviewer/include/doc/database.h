#ifndef	_DATABASE_H
#define	_DATABASE_H

#ident "@(#)database.h	1.13 92/01/10 Copyright 1989 Sun Microsystems, Inc."


#include <doc/common.h>
#include <ndbm.h>
#include <fcntl.h>



#define	DB_MAXRECSZ	4096	// max size of record - imposed by ndbm


class	DATABASE {

    private:

	DBM		*handle;	// database handle
	STRING		pathname;	//
	int		_dbm_status(char *);


    public:

	DATABASE(STRING &);
	~DATABASE();

	/*
	 * Open, close database.
	 * Open parameters are 'flags, mode' as per the open(2) system call.
	 */
	int		Open(int flags, int mode = 0);
	int		Close();
	int		IsOpen()	{ return(handle != NULL); }

	/*
	 * Determine if database exists.
	 * Provided in two forms - the first can be used independently of
	 * a DATABASE object since it is a static method.
	 * Returns non-zero if database exists, otherwise returns 0.
	 */
	static int	Exists(STRING &pathname);
	int		Exists();

	/*
	 * Delete database.
	 */
	int		Remove();
	
	/*
	 * Find record given a key.
	 * Returns datum.
	 * Datum.dptr will be NULL if record is not found.
	 * Data pointers returned by Find(), FirstKey(), and NextKey()
	 * point to static data that is overwritten in subsequent calls.
	 */
	datum		Find(datum);

	/*
	 * Cycle through each key in database.
	 * Datum.dptr will be NULL if no more keys.
	 * Keys are returned in no particular order.
	 */
	datum		FirstKey();		// get "first" key in db
	datum		NextKey();		// get "next" key in db

	/*
	 * Insert record into database.
	 * Replace() will overwrite an existing record with the same key,
	 * whereas Insert() will fail in that case.
	 * [XXX - THIS DOESN'T SEEM TO BE THE CASE - CHECK IT OUT]
	 */
	int		Insert(datum, datum);
	int		Replace(datum, datum);

	/*
	 * Delete record from database.
	 */
	int		Delete(datum);
};

#endif	_DATABASE_H
