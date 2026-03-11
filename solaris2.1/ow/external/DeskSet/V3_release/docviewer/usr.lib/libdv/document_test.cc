static char sccsid[] = "@(#)document_test.cc	1.5 90/07/09 Copyright 1990 Sun Microsystems, Inc.";

#include <doc/document.h>
#include <doc/docdb.h>


STRING	fooid("fooid");
STRING	barid("barid");
STRING	zotid("zotid");


main()
{
	DOCUMENT	*root;
	DOCUMENT	*doc;
	DOCDB		*docdb;
	STRING		dbname("sampledb");
#ifdef	DEBUG
	extern int	document_debug;
	extern int	docdb_debug;
	extern int	attrlist_debug;
	document_debug = 1;
	docdb_debug = 1;
	attrlist_debug = 1;
#endif

	assert((docdb = new DOCDB(dbname))  !=  NULL);
	assert(docdb->Open(O_RDONLY, 0) == 0);

	assert((root = docdb->GetRootDoc())  !=  NULL);

	assert(root->Expand(docdb) == 0);
	delete(root);

	assert(docdb->Close() == 0);
}
