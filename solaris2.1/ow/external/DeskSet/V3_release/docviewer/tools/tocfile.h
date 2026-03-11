
#include <doc/common.h>
#include <doc/document.h>
#include <doc/book.h>


class	DOCSTACK {

    private:

	DOCUMENT	*first_doc;


    public:

	DOCSTACK()	{ first_doc = NULL; }

	void		Push(DOCUMENT *);
	DOCUMENT	*Pop();
};


/*
 *
 */
class	TOCFILE {

    private:

	STRING		tocname;
	FILE		*tocfp;

	BOOL		is_open;

	BOOK		*book;		// LDA book we're creating
	DOCSTACK	*docstack;	// doc stack - for recursive parsing

	DOCUMENT	*root;		// root document for this book
	DOCUMENT	*currdoc;	// current document
	DOCUMENT	*parent;	// parent doc of current tree/subtree

	DOCUMENT	*CreateRoot(STRING &bookid);
	DOCUMENT	*NewDoc(ATTRLIST &, DOCUMENT *parent, DOCUMENT *sib);

	/*
	 * These methods are used by our friend, yyparse().
	 */
	STATUS		AddEntry(ATTRLIST &);
	STATUS		AddBookEntry(ATTRLIST &);
	STATUS		LastEntry();
	void		Push();
	void		Pop();

	friend int	yyparse();	// Yacc-based TOC file parser
	friend void	yyerror(char *);


    public:
	
	TOCFILE(STRING &);
	~TOCFILE();

	STATUS		Open();
	STATUS		Close();
	BOOL		IsOpen()	{ return(is_open); }

	STATUS		Read(BOOK *);
};
