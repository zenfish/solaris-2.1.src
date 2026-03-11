#ident "@(#)bookgen.cc	1.17 91/08/23 Copyright 1990 Sun Microsystems, Inc."

#include "tocfile.h"
#include <doc/book.h>


int	debug = 0;
int	verbose = 0;


STRING		pgmname;
STRING		USAGE = " [-i info_string] [-v] <toc file> <book id> <book path>";

void		Usage();
STATUS		BookGen(STRING &, BOOK *);
BOOK		*CreateBook(STRING &, STRING &, STRING &);


main(int argc, char **argv)
{
	BOOK		*book;
	STRING		tocpath;
	STRING		bookpath;
	STRING		bookid;
	STRING		info = (char *) NULL;
	int		c;
	extern char    *optarg;
	extern int	optind;

	
	if ((pgmname = strrchr(argv[0], '/'))  ==  NULL_STRING)
		pgmname = argv[0];


	while ((c = getopt (argc, argv, "i:vx:")) != EOF) {

		switch (c) {
#ifdef	DEBUG
		case 'x':
			debug = atoi(optarg);
			break;
#endif
		case 'i':
			info = optarg;
			break;

		case 'v':
			verbose = 1;
			break;

		default:
			Usage ();
			exit(1);
		}
	}

	if (optind == argc-3) {
		tocpath  = argv[optind++];
		bookid   = argv[optind++];
		bookpath = argv[optind];
	} else {
		Usage();
		exit(1);
	}


	if ((book = CreateBook(bookid, bookpath, info))  ==  NULL) {
		exit(1);
	}

	if (BookGen(tocpath, book)  !=  STATUS_OK) {
		book->Remove();	// clean up after ourselves
		exit(1);
	}


	book->Close();
	delete(book);

	exit(0);
}

BOOK *
CreateBook(STRING &bookid, STRING &bookpath, STRING &info)
{
	BOOK	*book;


	if ((book = new BOOK(bookpath))  ==  NULL) {
		cerr << pgmname << ": out of memory" << endl;
		return(NULL);
	}


	if (info == NULL_STRING)
		info = "<no book info>";

	if (book->Exists()) {
		cerr << pgmname << ": book already exists: " << bookid << endl;
		return(NULL);
	}

	if (book->Create(bookid, info)  !=  0) {
		cerr << pgmname << ": can't create book: " << bookid << endl;
		return(NULL);
	}

	if (book->Open(O_RDWR) != 0) {
		cerr << pgmname << ": can't open book: " << bookid << endl;
		book->Remove();	// clean up after ourselves
		return(NULL);
	}

	return(book);
}

STATUS
BookGen(STRING &tocpath, BOOK *book)
{
	TOCFILE		*tocfile;


	/*
	 * Create toc file object.
	 */
	if ((tocfile = new TOCFILE(tocpath))  ==  NULL) {	
		cerr << pgmname << ": out of memory" << endl;
		return(STATUS_FAILED);
	}

	if (tocfile->Open() != STATUS_OK) {
		cerr << pgmname << ": can't open TOC file: " << tocpath<< endl;
		return(STATUS_FAILED);
	}


	if (tocfile->Read(book) != STATUS_OK)
		return(STATUS_FAILED);


	tocfile->Close();

	return(STATUS_OK);
}

void
Usage()
{
	cerr << "usage: " << pgmname << USAGE << endl;
}
