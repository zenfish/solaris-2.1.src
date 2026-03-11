static char sccsid[] = "@(#)bookmgr_test.cc	1.7 90/07/21 Copyright 1990 Sun Microsystems, Inc.";

#include <doc/docdb.h>


DOCDB	*docdb;

STRING	clist[] = {
	"foo",
	"bar",
	"zot",
};

int	num_collections = 3;


STRING	idlist[] = {
	"<foo>A",
	"<foo>AA",
	"<foo>AB",
	"<foo>ABC",
	"<foo>AC",
	"<foo>AD",

	"<bar>A",
	"<bar>AA",
	"<bar>AB",
	"<bar>ABC",
	"<bar>AC",
	"<bar>AD",

	"<zot>A",
	"<zot>AA",
	"<zot>AB",
	"<zot>ABC",
	"<zot>AC",
	"<zot>AD",
};

int	num_ids = 18;



main()
{
	void	AddDocs();
	void	FindDocs();
	void	FindAllDocs();
	void	ReplaceDocs();
	void	DeleteDocs();

#ifdef	DEBUG
	extern int	docdb_debug;
	extern int	database_debug;
	extern int	attrlist_debug;
	docdb_debug = 1;
	database_debug = 1;
	attrlist_debug = 1;
#endif	DEBUG


	assert((docdb = new DOCDB())  !=  NULL);
	for (int i = 0; i < num_collections; i++)
		assert(docdb->AddCollection(clist[i], clist[i])  ==  0);


	AddDocs();
	FindDocs();
	FindAllDocs();
	DeleteDocs();
	ReplaceDocs();
}

void
AddDocs()
{
	DOCUMENT	*doc;
	ATTRLIST	docattr;


	assert(docdb->Open(O_RDWR|O_CREAT, 0644)  ==  0);


	for (int i = 0; i < num_ids; i++) {

		docattr[DOC_ID] = idlist[i];
		docattr[DOC_TITLE] = idlist[i] + " Title";

		assert((doc = new DOCUMENT(docattr))  !=  NULL);
		assert(docdb->AddDoc(*doc)  ==  0);

		delete(doc);
	}

	assert(docdb->Close() == 0);
}

void
FindDocs()
{
	DOCUMENT	*doc;


	assert(docdb->Open(O_RDONLY, 0) == 0);

	for (int i = 0; i < num_ids; i++) {

		assert(docdb->DocIsPresent(idlist[i]));
		assert((doc = docdb->GetDocById(idlist[i]))  !=  NULL);
		assert(doc->Id() == idlist[i]);

		delete(doc);
	}

	assert(docdb->Close() == 0);
}

void
FindAllDocs()
{
	DOCUMENT	*doc;
	STRING		id;
	int		num_docs = 0;


	assert(docdb->Open(O_RDONLY, 0) == 0);


	for (doc=docdb->GetFirstDoc(); doc!=NULL; doc=docdb->GetNextDoc()) {

		for (int i = 0; i < num_ids; i++)
			if (doc->Id() == idlist[i])
				break;

		assert(i < num_ids);

		++num_docs;
		delete(doc);
	}

	assert(num_docs = num_ids);

	assert(docdb->Close() == 0);
}

void
ReplaceDocs()
{
	cout << "ReplaceDocs: not yet implemented\n";
}

void
DeleteDocs()
{
	assert(docdb->Open(O_RDWR, 0) == 0);


	for (int i = 0; i < num_ids; i++) {
		assert(docdb->DeleteDoc(idlist[i]) ==  0);
		assert( ! docdb->DocIsPresent(idlist[i]));
	}

	assert(docdb->Close() == 0);
}
