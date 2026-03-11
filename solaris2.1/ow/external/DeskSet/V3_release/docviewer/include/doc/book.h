#ifndef	_BOOK_H
#define	_BOOK_H

#ident "@(#)book.h	1.14 92/01/10 Copyright 1990 Sun Microsystems, Inc."


#include <doc/common.h>
#include <doc/database.h>
#include <doc/list.h>

// Forward references
class	BOOKINFO;
class	DOCUMENT;


extern const float	BOOK_VERSION;
extern STRING		BOOK_INFO_KEY;


/*
 * A BOOK is a named database containing document records.
 * Books are (typically) linked together in a list.
 */
class	BOOK : public LIST {

    private:

	DATABASE	*db;		// book database
	STRING		bookid;		// book id
	STRING		bookpath;	// path name of book database
	STRING		docpath;	// directory containing docs
	STRING		info;		// book info
	float		version;	// book version


	/*
	 * Database record conversion routines.
	 * Records are stored in a machine-independent format.
	 */
	DOCUMENT	*CvtRecToDoc(datum);
	datum		CvtStringToKey(STRING &);
	datum		CvtDocToRec(DOCUMENT *);


	/*
	 * Buffers required by record conversion routines.
	 * NOTICE: these buffers are shared among *all* books.
	 */
#ifdef	SVR4
	// XXX - Initialize these pointers in the program
	// See Section 9.4 of the C++ Reference Manual
	static char    *keybuf;
	static char    *recbuf;
#else
	static char	keybuf[DB_MAXRECSZ];
	static char	recbuf[DB_MAXRECSZ];
#endif	/* SVR4 */

	BOOL		is_inited;	// was 'Init()' called successfully?


    public:

	BOOK(BOOKINFO *, STRING &langinfo=NULL_STRING);
	BOOK(STRING &path);
	~BOOK()			{}

	int		Init();
	BOOL		IsInited()	{ return(is_inited); }

	int		Create(STRING &bookid, STRING &info);
	int		Open(int flags, int mode = 0)
					{ return(db->Open(flags, mode)); }
	int		Close()		{ return(db->Close()); }
	int		IsOpen()	{ return(db->IsOpen()); }
	int		IsValid();

	int		Exists()	{ return(db->Exists()); }
	static int	Exists(BOOKINFO *, STRING &language=NULL_STRING);
	int		Remove()	{ return(db->Remove()); }

	STRING		&BookId()	{ return(bookid); }
	STRING		&BookPath()	{ return(bookpath); }
	STRING		&DocPath()	{ return(docpath); }
	STRING		&Info()		{ return(info); }
	float		Version()	{ return(version); }


	BOOK	*Next()
		{ return((BOOK *)this->LIST::Next()); }

	/*
	 * Retrieve document by object id
	 * Returns new DOCUMENT (caller is responsible for deallocation),
	 * or NULL if object id doesn't match.
	 */
	DOCUMENT	*GetDocById(STRING &);

	/*
	 * Cycle through all documents in book (in no particular order)
	 * Returns new DOCUMENT (caller is responsible for deallocation),
	 * or NULL if there are no more documents.
	 */
	DOCUMENT	*GetFirstDoc();
	DOCUMENT	*GetNextDoc();

	/*
	 * Add new document to book.
	 * Assumes doc's id is unique (i.e., doc not already in book).
	 */
	int		AddDoc(DOCUMENT *);

	/*
	 * If doc is present in book, replace it.
	 * Otherwise, add doc to book.
	 */
	int		ReplaceDoc(DOCUMENT *);

	/*
	 * If doc is present in book, delete it.
	 */
	int		DeleteDoc(STRING &);

	/*
	 * Given object id, determine if that doc is present in book.
	 */
	int		DocIsPresent(STRING &);


	/*
	 * Print book info.
	 */
	friend ostream	&operator << (ostream &, BOOK &);

	/*
	 * XXX - timestamp field for AnswerBook book caching implementation.
	 * XXX   This does not really belong here.
	 */
	int	timestamp;
};

#endif	_BOOK_H
