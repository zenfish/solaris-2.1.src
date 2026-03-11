#ident "@(#)document.cc	1.26 92/02/26 Copyright 1990 Sun Microsystems, Inc."


#include <doc/document.h>


STRING	DOC_ID("ID");
STRING	DOC_TITLE("TI");
STRING	DOC_LABEL("LB");
STRING	DOC_PARENT("PD");
STRING	DOC_FIRST_CHILD("FC");
STRING	DOC_NEXT_SIBLING("NC");
STRING	DOC_VIEW_METHOD("VI");
STRING	DOC_PRINT_METHOD("PR");
STRING	DOC_PAGE_RANGE("RG");
STRING	DOC_PAGE_OFFSET("OF");
STRING	DOC_FILE("DF");
STRING	DOC_NODISPLAY("ND");


DOCUMENT::DOCUMENT(ATTRLIST &list)
{
	attr = list;

	id    = attr[DOC_ID];
	title = attr[DOC_TITLE];
			   
	is_leaf     = (BOOL) (attr[DOC_FIRST_CHILD]  == NULL_STRING);
	has_sibling = (BOOL) (attr[DOC_NEXT_SIBLING] != NULL_STRING);
	has_parent  = (BOOL) (attr[DOC_PARENT]       != NULL_STRING);

	parent = first_child = NULL;

	DbgFunc("DOCUMENT constructor: " << *this << "\n");
}

DOCUMENT::~DOCUMENT()
{
	DbgFunc("DOCUMENT destructor: " << *this << "\n");

	if (IsExpanded())
		Collapse();
}

/*
 * Collapse a toc entry - delete all it's children.
 */
STATUS
DOCUMENT::Collapse()
{
	DbgFunc("DOCUMENT::Collapse: " << *this << "\n");

	if ( ! IsExpanded())
		return(STATUS_OK);

	assert(first_child != NULL);


	/*
	 * Children are kept in a linked list.
	 * We can clear the contents of this list
	 * in the following manner because of the semantics
	 * of the LIST destructor.
	 */
	while (first_child->NextSibling() != NULL)
		delete(first_child->NextSibling());
	delete(first_child);
		
	first_child = NULL;

	return(STATUS_OK);
}

void
DOCUMENT::Transplant(DOCUMENT *donor)
{
	assert(donor != NULL);
	assert( ! IsExpanded());
	DbgFunc("DOCUMENT::Transplant: " << donor << " into " << this << endl);

	attr = donor->attr;	// use ATTRLIST assign operator

	id    = attr[DOC_ID];
	title = attr[DOC_TITLE];
			   
	is_leaf     = (BOOL) (attr[DOC_FIRST_CHILD]  == NULL_STRING);

	//NOTE: don't muck with 'parent', sibling pointers
}

void
DOCUMENT::AddChild(DOCUMENT *child)
{
	assert(child != NULL);
	DbgFunc("DOCUMENT::AddChild: " << *child << " to " << *this << "\n");


	if (first_child == NULL) {
		first_child = child;
	} else {
		first_child->InsertAtEnd(child);
	}

	child->parent = this;
}

/*
 * See if two documents are equivalent (have the same attributes
 * and attribute values).
 */
BOOL
DOCUMENT::Equal(DOCUMENT *doc)
{
	//XXX - ideally there should be an '==' operator for ATTRLIST
	return (BOOL) (
		attr[DOC_ID]		== doc->attr[DOC_ID]		&&
		attr[DOC_TITLE]		== doc->attr[DOC_TITLE]		&&
		attr[DOC_PARENT]	== doc->attr[DOC_PARENT]	&&
		attr[DOC_FIRST_CHILD]	== doc->attr[DOC_FIRST_CHILD]	&&
		attr[DOC_NEXT_SIBLING]	== doc->attr[DOC_NEXT_SIBLING]	&&
		attr[DOC_VIEW_METHOD]	== doc->attr[DOC_VIEW_METHOD]	&&
		attr[DOC_PRINT_METHOD]	== doc->attr[DOC_PRINT_METHOD]	&&
		attr[DOC_PAGE_RANGE]	== doc->attr[DOC_PAGE_RANGE]	&&
		attr[DOC_PAGE_OFFSET]	== doc->attr[DOC_PAGE_OFFSET]
	);
}
