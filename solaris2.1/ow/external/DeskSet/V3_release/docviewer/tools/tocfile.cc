#ident "@(#)tocfile.cc	1.13 91/10/23 Copyright 1990 Sun Microsystems, Inc."

#include "tocfile.h"
#include <locale.h>


/*
 * Extern used by yacc parser.
 */
TOCFILE		*toc;	// TOC file we're currently parsing


TOCFILE::TOCFILE(STRING &name)
{
	DbgFunc("TOCFILE::TOCFILE: " << name << "\n");

	assert(name != NULL_STRING);

	tocname  = name;

	root     = NULL;
	parent   = NULL;
	currdoc  = NULL;
	docstack = NULL;
	book     = NULL;
	tocfp    = NULL;

	is_open  = BOOL_FALSE;
}

TOCFILE::~TOCFILE()
{
	DbgFunc("TOCFILE::~TOCFILE: " << tocname << "\n");

	if (IsOpen()) {

		assert(tocfp != NULL);

		fclose(tocfp);
		is_open = BOOL_FALSE;
	}
}

STATUS
TOCFILE::Open()
{
	DbgFunc("TOCFILE Open: " << tocname << "\n");


	assert( ! IsOpen());


	if ((tocfp = fopen(tocname, "r"))  ==  NULL) {
		perror(tocname);
		return(STATUS_FAILED);
	}

	is_open = BOOL_TRUE;		// open for business

	return(STATUS_OK);
}

STATUS
TOCFILE::Close()
{
	DbgFunc("TOCFILE Close: " << tocname << "\n");


	assert(IsOpen());

	(void) fclose(tocfp);
	is_open = BOOL_FALSE;

	return(STATUS_OK);
}

STATUS
TOCFILE::Read(BOOK *b)
{
	STRING		tocfile;
	extern FILE	*yyin;		// lex's input file handle


	assert(IsOpen());
	assert(b != NULL);
	DbgFunc("TOCFILE Read: " << tocname << "\n");

	book = b;


	/*
	 * Create root document for this book.
	 */
	if ((root = CreateRoot(book->BookId()))  ==  NULL)
		return(STATUS_FAILED);


	/*
	 * Create document stack so we can handle recursion
	 * in the parser.
	 */
	if ((docstack = new DOCSTACK())  ==  NULL) {
		cerr << "Out of memory" << endl;
		return(STATUS_FAILED);
	}


	/*
	 * Call 'setlocale()' so that lex will recognize non-ascii
	 * ISO-Latin characters.
	 */
	setlocale(LC_ALL, "");


	/*
	 * The following variables are used by the Yacc parser,
	 * and must be appropriately initialized before calling 'yyparse()'.
	 */
	toc = this;			// the toc file we're parsing
	parent = root;			// the root document for this book
	yyin = tocfp;			// so 'lex' will read toc file


	/*
	 * Invoke yacc parser.
	 */
	if (yyparse()) {
		cerr << "Parse failed.  Giving up." << endl;
		return(STATUS_FAILED);
	}


	/*
	 * Create book record for root document.
	 */
	if (book->AddDoc(root))
		return(STATUS_FAILED);


	return(STATUS_OK);
}

/*
 * Create new document from doc attribute list
 * and add hierarchical relationship info to new doc,
 * it's parent and siblings.
 *
 * Note that the three links created here
 * (from doc to parent, sibling to doc, and parent to first child)
 * are sufficient to completely reproduce the original document hierarchy.
 *
 * NOTE	This routine has intimate knowledge of the implementation
 *	of a document's attribute list.  If that should change,
 *	this routine would probably need to, too.
 *	
 */
DOCUMENT *
TOCFILE::NewDoc(ATTRLIST &attrs, DOCUMENT *parent, DOCUMENT *sibling)
{
	DOCUMENT	*newdoc;
	STRING		dockey;


	assert(attrs[DOC_ID] != NULL_STRING);
	assert(parent != NULL);
	DbgFunc("TOCFILE::NewDoc: parent: " << *parent << endl);


	/*
	 * The contents of the DOC_ID field is actually only
	 * partially complete - it contains the document's unique key,
	 * but lacks the bookid.  So finish assembling the doc id.
	 */
	dockey = attrs[DOC_ID];
	attrs[DOC_ID] = MakeDocId(book->BookId(), dockey);


	/*
	 * Create new document from doc attribute list.
	 */
	if ((newdoc = new DOCUMENT(attrs))  ==  NULL) {
		cerr << "out of memory" << endl;
		return(NULL);
	}

			
	/*
	 * Make link to new doc's parent.
	 */
	newdoc->Attr(DOC_PARENT) = parent->Id();
	DbgMed(newdoc->Id() << ": parent is " << parent->Id() << endl);


	/*
	 * If this parent's 1st child,
	 * make link from parent to new document.
	 */
	if (parent->Attr(DOC_FIRST_CHILD) == NULL_STRING) {
		parent->Attr(DOC_FIRST_CHILD) = newdoc->Id();
		DbgMed(parent->Id() << ": 1st child is " << parent->ChildId()
			<< endl);
	}


	/*
	 * Make link from doc's sibling to doc.
	 */
	if (sibling != NULL) {
		sibling->Attr(DOC_NEXT_SIBLING) = newdoc->Id();
		DbgMed(sibling->Id()
			<< ": next sibling is " << sibling->SiblingId()
			<< endl);
	}


	return(newdoc);
}

/*
 * Create root document for book.
 */
DOCUMENT *
TOCFILE::CreateRoot(STRING &bookid)
{
	ATTRLIST	rootattr;

	DbgFunc("TOCFILE::CreateRoot\n");


	rootattr[DOC_ID]    = MakeDocId(bookid, NULL_STRING);

	if ((root = new DOCUMENT(rootattr))  ==  NULL) {
		cerr << "Out of memory" << endl;
		return(NULL);
	}

	return(root);
}

STATUS
TOCFILE::AddEntry(ATTRLIST &attrs)
{
	DOCUMENT	*newdoc;


	assert(parent != NULL);
	DbgFunc("TOCFILE::AddEntry\n");


	newdoc = NewDoc(attrs, parent, currdoc);
	if (newdoc == NULL)
		return(STATUS_FAILED);


	if (currdoc) {
		assert(book != NULL);
		if (book->AddDoc(currdoc))
			return(STATUS_FAILED);
		delete(currdoc);
	}

	currdoc = newdoc;

	return(STATUS_OK);
}

STATUS
TOCFILE::AddBookEntry(ATTRLIST &attrs)
{
	assert(root != NULL);
	DbgFunc("TOCFILE::AddBookEntry\n");


	/*
	 * Save root's old document id.
	 */
	attrs[DOC_ID]          = root->Attr(DOC_ID);
	attrs[DOC_FIRST_CHILD] = root->Attr(DOC_FIRST_CHILD);

	root->attr = attrs;
	root->id   = attrs[DOC_ID];


	return(STATUS_OK);
}

/*
 * Create bookdb record for the last document
 * in the list (currdoc).
 */
STATUS
TOCFILE::LastEntry()
{
	DbgFunc("TOCFILE::LastEntry\n");


	/*
	 * Flush the document pipeline.
	 */
	if (currdoc != NULL) {

		if (book->AddDoc(currdoc))
			return(STATUS_FAILED);
		delete(currdoc);
		currdoc = NULL;
	}

	return(STATUS_OK);
}

void
TOCFILE::Push()
{
	assert(currdoc != NULL);
	assert(parent  != NULL);
	assert(docstack  != NULL);
	DbgFunc("TOCFILE::Push\n");

	docstack->Push(parent);
	parent = currdoc;

	/*
	 * At the start of an entry list, set 'currdoc'
	 * to NULL (since there are no preceding
	 * documents in this subtree).
	 * And there had better be a parent document.
	 */
	currdoc = NULL;
}

void
TOCFILE::Pop()
{
	DbgFunc("TOCFILE::Pop\n");

	currdoc = parent;
	parent = docstack->Pop();

	assert(currdoc != NULL);
	assert(parent  != NULL);
}

void
yyerror(char *errmsg)
{
	extern int	yylineno;
	extern char	yytext[];

	DbgFunc("yyerror\n");

	cerr	<< "parser error at line " << yylineno
		<< " (" << errmsg << ") yytext: " << yytext << endl;
}

/*
 * XXX - We only need this because there is currently no
 * C++ version of the Lex library (libl.a).  Otherwise, this function
 * would come from there.
 */
int
yywrap()
{
	DbgFunc("yywrap\n");
	return(1);
}

void
DOCSTACK::Push(DOCUMENT *doc)
{
	assert(doc != NULL);
	DbgFunc("DOCSTACK::Push: " << *doc << endl);

	if (first_doc)
		first_doc->InsertBefore(doc);
	first_doc = doc;
}

DOCUMENT *
DOCSTACK::Pop()
{
	DOCUMENT	*doc;

	DbgFunc("DOCSTACK::Pop\n");


	if (first_doc == NULL)
		return(NULL);

	doc = first_doc;
	first_doc = (DOCUMENT *)doc->LIST::Next();
	doc->Remove();

	return(doc);
}
