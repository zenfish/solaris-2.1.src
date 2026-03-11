#ident "@(#)bookcopy.cc	1.8 91/08/23 Copyright 1990 Sun Microsystems, Inc."

#include <doc/book.h>
#include <doc/document.h>
#include <libc.h>


//
// Copy book database
//
// Usage:	bookcopy [-v] <from_book> <to_book>
//

STRING	USAGE = " [-v] <from_book> <to_book>";
STRING	pgmname;


int	debug = 0;
int	verbose = 0;


void		Usage();
STATUS		BookCopy(BOOK *from, BOOK *to);


main(int argc, char **argv)
{
	BOOK		*from, *to;
	STRING		frompath, topath;
	STATUS		status;
	char		*s;
	int		c;
	extern char    *optarg;
	extern int	optind;


	if ((s = strrchr(argv[0], '/'))  ==  NULL)
		pgmname = argv[0];
	else
		pgmname = ++s;


	while ((c = getopt (argc, argv, "dvx:")) != EOF) {

		switch (c) {
#ifdef	DEBUG
		case 'x':
			debug = atoi(optarg);
			break;
#endif
		case 'v':
			verbose = 1;
			break;

		default:
			Usage ();
			exit(1);
		}
	}

	if (optind == argc-2) {
		frompath = argv[optind++];
		topath   = argv[optind];
	} else {
		Usage();
		exit(1);
	}


	if ((from = new BOOK(frompath))  ==  NULL) {
		cerr << pgmname << ": out of memory" << endl;
		exit(1);
	}

	if (from->Init()) {
		cerr	<< pgmname
			<< ": can't initialize book: "
			<< frompath
			<< endl;
		exit(1);
	}

	if (from->Open(O_RDONLY)) {
		cerr	<< pgmname
			<< ": can't open book: "
			<< frompath
			<< endl;
		exit(1);
	}


	/*
	 * Create new book.
	 */
	if ((to = new BOOK(topath))  ==  NULL) {
		cerr << pgmname << ": out of memory" << endl;
		exit(1);
	}

	if (to->Exists()) {
		cerr	<< pgmname
			<< ": book already exists: "
			<< topath
			<< endl;
		exit(1);
	}

	if (to->Create(from->BookId(), from->Info())) {
		cerr	<< pgmname
			<< ": can't create book: "
			<< topath
			<< endl;
		exit(1);
	}

	if (to->Open(O_RDWR|O_CREAT, 0644)) {
		cerr	<< pgmname
			<< ": can't open book: "
			<< topath
			<< endl;
		exit(1);
	}

	status = BookCopy(from, to);

	from->Close();
	to->Close();

	delete(from);
	delete(to);

	exit(status == STATUS_OK  ?  0  :  1);
}

STATUS
BookCopy(BOOK *from, BOOK *to)
{
	DOCUMENT	*doc;

	for (doc =  from->GetFirstDoc();
	     doc != NULL;
	     doc =  from->GetNextDoc()) {

		/*
		 * Don't copy book info doc.
		 * This is created uniquely for each book.
		 */
		if (doc->Id() == BOOK_INFO_KEY)
			continue;

		if (to->AddDoc(doc)) {
			cerr	<< pgmname
				<< ": can't add document: "
				<< *doc << endl;
			return(STATUS_FAILED);
		}

		delete(doc);
	}

	return(STATUS_OK);
}

void
Usage()
{
	cerr << "usage: " << pgmname << USAGE << endl;
}
