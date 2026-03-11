/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)method.c	1.1	92/06/18 SMI"

/*
 * This program is not really a method itself.  It serves merely as a 
 * target of a set of symlinks for all the methods in the database class.
 * The library_call function in libadmdb looks at argv[0] and compares it
 * to the list of methods it knows about to figure out what to do.
 */

#include <admdb.h>
#include <admdb_impl.h>

main(
	int argc,
	char **argv)
{
	int status;

	status = library_call(argv[0]);
	exit(status);
}
