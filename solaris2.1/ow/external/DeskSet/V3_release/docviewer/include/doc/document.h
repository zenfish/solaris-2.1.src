#ifndef	_DOCUMENT_H
#define	_DOCUMENT_H

#ident "@(#)document.h	1.33 91/10/01 Copyright 1989 Sun Microsystems, Inc."


#include <doc/common.h>
#include <doc/list.h>
#include <doc/attrlist.h>
#include <doc/docid.h>

/*
 * Define forward references
 */
class	BOOK;

/*
 * Documents are implemented as lists of attributes (ATTRLIST).
 * By convention, a document contains some or all of the following
 * attributes, and possibly others according to the needs of the
 * application.
 */

/*
 * The following attributes are REQUIRED for all documents
 */
extern STRING	DOC_ID;		// unique id - so we can look it up
extern STRING	DOC_TITLE;	// title - for display purposes

/*
 * DOC_LABEL is an informational tag for display purposes.
 * Its intent is to augment the document title when there is no other
 * context information available.  It is an optional field.
 */
extern STRING	DOC_LABEL;

/*
 * The following attributes describe hierarchical relationships
 * among documents.  They are necessary if you want to do things
 * like table-of-contents browsing, but optional otherwise.
 */
extern STRING	DOC_PARENT;
extern STRING	DOC_FIRST_CHILD;
extern STRING	DOC_NEXT_SIBLING;

/*
 * The following attributes are necessary for viewing and printing,
 * but otherwise are optional.
 */
extern STRING	DOC_VIEW_METHOD;
extern STRING	DOC_PRINT_METHOD;

/*
 * The following attributes are used in viewing to implement 'where am I?'
 * (i.e., which document resides on the current page of the file),
 * but otherwise are optional.
 */
extern STRING	DOC_PAGE_RANGE;
extern STRING	DOC_PAGE_OFFSET;

/*
 * DOC_FILE is a hack.  It is used by the Viewer (see 'docfinder.cc'),
 * but only because I couldn't think of any other way to implement
 * GetNextFile() and GetPrevFile().
 */
extern STRING	DOC_FILE;

/*
 * DOC_NODISPLAY is a boolean flag that tells the navigator
 * whether to display this entry in the table of contents.
 * If the value of this attribute is "true", the entry is not displayed.
 * The Docudisc folks find this feature useful for certain
 * arcane things they want to do.
 */
extern STRING	DOC_NODISPLAY;


class	DOCUMENT : public LIST {

    private:

	ATTRLIST	attr;

	STRING		id;		// doc's unique id
	STRING		title;		// title

	DOCUMENT	*parent;	// doc's parent in the TOC hierarchy
	DOCUMENT	*first_child;	// doc's 1st child in the TOC hierarchy
	BOOL		has_parent;	// 
	BOOL		has_sibling;	// 
	BOOL		is_leaf;	// 
	
	void	AddChild(DOCUMENT *);	// add child to doc



    public:
	
	DOCUMENT();
	DOCUMENT(ATTRLIST &);
	~DOCUMENT();

	DOCUMENT	*Parent()	{ return(parent); }
	DOCUMENT	*FirstChild()	{ return(first_child); }
	DOCUMENT	*NextSibling()	{ return((DOCUMENT *)Next()); }

	STATUS		Collapse();

	/*
	 * Acquire the attributes of another document.
	 * Kinda like a brain transplant.
	 * ABCLIENT needs this to resolve book links cleanly.
	 */
	void		Transplant(DOCUMENT *donor);


	/*
	 * Access document attributes.
	 */
	STRING		&Id()		{ return(id); }
	STRING		&Title()	{ return(title); }
	STRING		&Attr(STRING &name) { return(attr[name]); }
#define	ViewMethod()	Attr(DOC_VIEW_METHOD)
#define	PrintMethod()	Attr(DOC_PRINT_METHOD)
#define	ParentId()	Attr(DOC_PARENT)
#define	ChildId()	Attr(DOC_FIRST_CHILD)
#define	SiblingId()	Attr(DOC_NEXT_SIBLING)
#define	PageRange()	Attr(DOC_PAGE_RANGE)
#define	PageOffset()	Attr(DOC_PAGE_OFFSET)
#define	DocLabel()	Attr(DOC_LABEL)
#define	DocFile()	Attr(DOC_FILE)
#define	NoDisplay()	Attr(DOC_NODISPLAY)

	BOOL		IsExpanded()	{ return (BOOL)(first_child != NULL); }
	BOOL		IsRoot()	{ return((BOOL)(parent == NULL)); }
	BOOL		HasParent()	{ return(has_parent); }
	BOOL		HasSibling()	{ return(has_sibling); }
	BOOL		IsLeaf()	{ return(is_leaf); }

	/*
	 * Is this document a reference to a book?
	 */
	BOOL		IsBookLink()	{ return(IsRootDocId(ChildId())); }

	/*
	 * Book to which this document belongs.
	 */
	BOOK		*book;


	/*
	 * Are two document equivalent?
	 * Returns 'BOOL_TRUE' if they have the same attributes and values,
	 * otherwise returns 'BOOL_FALSE'.
	 */
	BOOL		Equal(DOCUMENT *);


	/*
	 * Print document title.
	 */
	friend ostream	&operator << (ostream &out, DOCUMENT &doc)
		{ return(out << doc.Title()); }
	friend ostream	&operator << (ostream &out, DOCUMENT *doc)
		{ if (doc) out << doc->Title(); return(out); }

	/*
	 * Make these guys our friends.
	 * Necessary for conversion between in-core and on-disk
	 * representations of DOCUMENT.
	 */
	friend class	BOOK;
	friend class	ABCLIENT;
	friend class	TOCFILE;
};

#endif	_DOCUMENT_H
