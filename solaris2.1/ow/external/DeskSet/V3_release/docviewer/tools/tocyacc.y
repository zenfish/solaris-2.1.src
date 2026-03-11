%{

#ident	"@(#)tocyacc.y	1.19 92/01/17 Copyright (c) 1990 Sun Microsystems, Inc."

#include "tocfile.h"

/*
 * Special document id designating this TOC entry as
 * root entry for the book - the entry that describes the book as a whole.
 */
#define	BOOK_ENTRY_ID		"BOOK_ENTRY"


extern TOCFILE	*toc;		// TOC file we're parsing
ATTRLIST	docattr;	// document attribute list

%}

%token	ATTRNAME_DOCID
%token	ATTRNAME_TITLE
%token	ATTRNAME_VIEW
%token	ATTRNAME_PRINT
%token	ATTRNAME_RANGE
%token	ATTRNAME_OFFSET
%token	ATTRNAME_BOOK
%token	ATTRNAME_LABEL
%token	ATTRNAME_TOCFILE
%token	ATTRNAME_FILE
%token	ATTRNAME_NODISPLAY
%token	ATTRVAL_PUSH
%token	ATTRVAL_POP
%token	ATTRVAL_DOCKEY
%token	ATTRVAL_BOOKID
%token	ATTRVAL_VIEW_METHOD
%token	ATTRVAL_PAGE_RANGE
%token	ATTRVAL_PRINT_METHOD
%token	ATTRVAL_INTEGER
%token	ATTRVAL_STRING
%token	SYNTAX_ERROR

%start	EntryList


%%


/*
A TOC file, just like a real-life book TOC, is just an in-order dump
of a book's document hierarchy.

So a TOC file is a list of entries, each describing a logical document.
Each entry may contain subentries (that entry's subtree in the doc hierarchy).

Our parser works like this:

	There are a couple of global variable:

		- 'Parent', which is the parent document of the
		  current subtree.  'Parent' starts out as the root document
		  of the entire book.

		- 'Currdoc', which is the current document - the one
		  whose TOC entry we just read.  When a new document
		  is parsed, 'currdoc' is its 'sibling', i.e., the
		  new document's immediate predecessor in the doc hierarchy.

	1) Parse each TOC entry, creating a new document object for the
	   document described by that entry.
	2) Record the new document's place in the document hierarchy
	   by connecting it to its parent and sibling ('currdoc').
	3) Create a bookdb record for 'currdoc', then delete it
	   (we're through with it at this point).
	4) Make the new document 'currdoc'.
	5) If the document has any subentries, make that document
	   the 'parent', then recursively apply steps 1 - 5.
*/


EntryList	:	/* empty */
			    {
				DbgLow("EntryList (empty)" << endl);

				if (toc->LastEntry() != STATUS_OK)
					return(STATUS_FAILED);
			    }
		|	Entry	EntryList
			    {
				DbgLow("EntryList: Entry" << endl);
			    }
		;

Entry		:	AttrDocId AttrList
			    {
				DbgLow("Entry: AttrList" << endl);

				if (docattr[DOC_ID] == BOOK_ENTRY_ID) {
					if (toc->AddBookEntry(docattr)
								!= STATUS_OK)
						return(STATUS_FAILED);
				} else {
					if (toc->AddEntry(docattr) !=STATUS_OK)
						return(STATUS_FAILED);
				}

				docattr.Clear();    // clear list for next doc
			    }

			OptSubEntryList
			    {
				DbgLow("Entry: OptSubEntryList" << endl);
			    }
		;

AttrList	:	/* empty */
		|	AttrList AttrTitle
		|	AttrList AttrView
		|	AttrList AttrRange
		|	AttrList AttrOffset
		|	AttrList AttrPrint
		|	AttrList AttrLabel
		|	AttrList AttrFile
		|	AttrList AttrNoDisplay
		|	AttrList AttrBook
			    {
				DbgLow("AttrList" << endl);
			    }
		;


AttrDocId	:	ATTRNAME_DOCID ATTRVAL_DOCKEY
			    {
				DbgLow("AttrDocId: " << yytext << endl);
				docattr[DOC_ID] = yytext;
			    }
		;

AttrTitle	:	ATTRNAME_TITLE	AttrAlphaNum
			    {
				DbgLow("AttrTitle: " << yytext << endl);
				docattr[DOC_TITLE] = yytext;	
			    }
		;


AttrLabel	:	ATTRNAME_LABEL	AttrAlphaNum
			    {
				DbgLow("Attrlabel: " << yytext << endl);
				docattr[DOC_LABEL] = yytext;	
			    }
		;

AttrAlphaNum	:	ATTRVAL_STRING
		|	ATTRVAL_INTEGER

AttrView	:	ATTRNAME_VIEW	ATTRVAL_VIEW_METHOD
			    {
				DbgLow("AttrView: " << yytext << endl);
				docattr[DOC_VIEW_METHOD] = yytext;
			    }
		;

AttrRange      	:	ATTRNAME_RANGE	ATTRVAL_PAGE_RANGE
			    {
				DbgLow("AttrRange: " << yytext << endl);
				docattr[DOC_PAGE_RANGE] = yytext;
			    }
		;

AttrOffset	:	ATTRNAME_OFFSET	ATTRVAL_INTEGER
			    {
				DbgLow("AttrOffset: " << yytext << endl);
				docattr[DOC_PAGE_OFFSET] = yytext;
			    }
		;

AttrPrint	:	ATTRNAME_PRINT	ATTRVAL_PRINT_METHOD
			    {
				DbgLow("AttrPrint: " << yytext << endl);
				docattr[DOC_PRINT_METHOD] = yytext;
			    }
		;

AttrFile      	:	ATTRNAME_FILE	ATTRVAL_STRING
			    {
				DbgLow("AttrFile: " << yytext << endl);
				docattr[DOC_FILE] = yytext;
			    }
		;

AttrNoDisplay  	:	ATTRNAME_NODISPLAY ATTRVAL_STRING
			    {
				DbgLow("AttrNoDisplay: " << yytext << endl);
				docattr[DOC_NODISPLAY] = yytext;
			    }
		;


AttrBook	:	ATTRNAME_BOOK	ATTRVAL_BOOKID
			    {
				DbgLow("AttrBook: " << yytext << endl);
				docattr[DOC_FIRST_CHILD] = yytext;
			    }
		;


OptSubEntryList	:	/* empty */
		|	ATTRVAL_PUSH
			    {
				DbgLow("OptSubEntryList: push" << endl);

				toc->Push();
			    }

			EntryList

			ATTRVAL_POP
			    {
				DbgLow("OptSubEntryList: pop" << endl);

				toc->Pop();
			    }
		;

%%

#include "lex.yy.c"

