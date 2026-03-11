#ifndef	_BOOKFINDER_H
#define	_BOOKFINDER_H

#ident "@(#)bookfinder.h	1.14 06 Jun 1991 Copyright 1990 Sun Microsystems, Inc."


#include <doc/common.h>


extern STRING	YP_BOOKINFO_MAP;
extern STRING	USERFILE;
extern STRING	SYSFILE;



/*
 * Book information.
 * This is all the info you need to find the components of a book.
 */
class	BOOKINFO {

    private:

	STRING	book_id;	// book id
	STRING	bookpath;	// directory where book db resides
	STRING	docpath;	// directory where book documents reside
	STRING	search_list;	// list of collections to search
	STRING	title;		// book title
#ifdef	MC
	STRING  book_type;	// type of book - "" or "collection" for now
	STRING	bookmark_file;	// name of template for bookmark file
	BOOL	is_collection;	// is this book a collection?
#endif	MC

	STATUS	Expand();	// expand embedded environment variables

    public:

	BOOKINFO()			{}

	STRING	&BookId()	{ return(book_id); }
	STRING	&BookPath()	{ return(bookpath); }
	STRING	&DocPath()	{ return(docpath); }
	STRING	&SearchList()	{ return(search_list); }
	STRING	&Title()	{ return(title); }
#ifdef	MC
	STRING	&BookMarkFile() { return(bookmark_file); }
	BOOL	&IsCollection()	{ return(is_collection); }
#endif	MC

	/*
	 * Convert a string into a BOOKINFO.
	 */
	friend BOOKINFO	*ParseBookInfo(char *);
	friend class BOOKFINDER;

	friend ostream	&operator << (ostream &, BOOKINFO &);
};


/*
 * List of books known to book finder.
 */
class	BOOKLIST {

    private:

	BOOKFINDER	*bookfinder;	// finder to which we belong
	STRING		*booklist;	// list of all books in bookinfo
	int		nextbook;	// index of next book in book list
	int		numbooks;	// # of books in book list

	void		AddBook(STRING &);	// add book to list

	// add books from NIS bookinfo map to booklist
	friend int	YPAddBookToList(int, char *, int, char *, int, char *);

	BOOL		is_inited;	// has 'Init()' been called?

#define MAXBOOKS	1024	// max # of books in book list


    public:

	BOOKLIST(BOOKFINDER *);
	~BOOKLIST();

	STATUS		Init();
	BOOL		IsInited()		{ return(is_inited); }

	/*
	 * Get book id of first, next book in bookinfo.
	 * Returns NULL when no more books.
	 */
	STRING		&GetFirstBook();
	STRING		&GetNextBook();
};


/*
 * Book finder service.
 * Provides personal/local/network book location services.
 */
class	BOOKFINDER {

    private:

	STRING	ypdomain;	// our YP default domain
	FILE	*envfp;		// file handle for $BOOKINFO books
	FILE	*userfp;	// file handle for personal books
	FILE	*sysfp;		// file handle for local (per system) books

	BOOL	is_inited;	// has 'Init()' been called?

	BOOKINFO	*GetYPMatch(STRING &bookname);
	BOOKINFO	*GetFileMatch(STRING &bookname, FILE *ifp);
	BOOKINFO	*GetFileNext(FILE *ifp, BOOL rewind_flag=BOOL_FALSE);
	BOOKINFO	*GetFileFirst(FILE *ifp)
				{ return(GetFileNext(ifp, BOOL_TRUE)); }

	BOOKLIST	*booklist;	// list of all books in bookinfo

	friend class	BOOKLIST;


    public:

	BOOKFINDER();
	~BOOKFINDER();

	STATUS	Init();
	BOOL	IsInited()		{ return(is_inited); }

	BOOKINFO	*GetInfoByName(STRING &bookname);

	/*
	 * Get book id of first, next book in bookinfo.
	 * See BOOKLIST for details.
	 */
	STRING		&GetFirstBook();
	STRING		&GetNextBook();
};

#endif	_BOOKFINDER_H
