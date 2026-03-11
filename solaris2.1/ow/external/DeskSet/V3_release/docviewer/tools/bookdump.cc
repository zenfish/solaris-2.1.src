#ident "@(#)bookdump.cc	1.9 91/10/23 Copyright 1990 Sun Microsystems, Inc."

#include <doc/book.h>
#include <doc/abclient.h>
#include <doc/bookfinder.h>
#include <doc/console.h>
#include <locale.h>
#include <libc.h>


int	debug = 0;
int	verbose = 0;


STRING	pgmname;
CONSOLE	console;

void	Usage();
void	BookDump(BOOK *);


main(int argc, char **argv)
{
	BOOK		*book;
	ABCLIENT	*answerbook;
	BOOKINFO	*info;
	STRING		answerbook_id;
	STRING		language;
	STRING		bookid;
	int		c;
	char		*slash;
	extern char    *optarg;
	extern int	optind;

	
	if ((slash = strrchr(argv[0], '/'))  ==  NULL)
		pgmname = argv[0];
	else
		pgmname = slash + 1;

	console.Init(pgmname);


	// Set up for localization.
	//
	setlocale(LC_ALL, "");
	textdomain("dvtools");


	while ((c = getopt (argc, argv, "a:l:vx:")) != EOF) {

		switch (c) {
#ifdef	DEBUG
		case 'x':
			debug = atoi(optarg);
			break;
#endif
		case 'a':
			answerbook_id = optarg;
			break;
		case 'l':
			language = optarg;
			break;
		case 'v':
			verbose = 1;
			break;
		default:
			Usage ();
			exit(1);
		}
	}

	if (answerbook_id == NULL_STRING) {
		Usage();
		exit(1);
	}

	if (optind == argc-1) {
		bookid   = argv[optind];
	} else {
		Usage();
		exit(1);
	}

	if ((answerbook = new ABCLIENT())  ==  NULL ||
	     answerbook->Init(answerbook_id, language) != STATUS_OK) {
		exit(1);
	}


	if ((info = answerbook->GetBookConfigInfo(bookid))  ==  NULL) {
		console.Message(gettext("can't find %s (check $BOOKINFO)"),
			(char *)bookid);
		exit(1);
	}


	if ((book = new BOOK(info))  ==  NULL) {
		console.Message(gettext("out of memory"));
		exit(1);
	}

	if (book->Init()  !=  0) {
		console.Message(gettext("can't init book %s"),
			(char *)bookid);
		exit(1);
	}

	if (book->Open(O_RDONLY) != 0) {
		console.Message(gettext("can't open book %s"),
			(char *)bookid);
		exit(1);
	}

	BookDump(book);

	book->Close();

	delete(book);

	exit(0);
}

void
BookDump(BOOK *book)
{
	DOCUMENT	*doc;
	
	for (doc = book->GetFirstDoc(); doc != NULL; doc = book->GetNextDoc()){

		/*
		 * BOOK_INFO is a special record in the book database.
		 * Skip it.
		 */
		if (doc->Id() == BOOK_INFO_KEY)
			continue;


		if ( ! verbose) {
			cout << doc->Id()	<< endl;
		} else {
			cout << "id	= " << doc->Id()	<< endl;
			cout << "title	= " << doc->Title()	<< endl;
			cout << "view	= " << doc->ViewMethod() << endl;
			cout << "print	= " << doc->PrintMethod() << endl;
			cout << "range	= " << doc->PageRange()	<< endl;
			cout << "offset	= " << doc->PageOffset() << endl;
			cout << "parent	= " << doc->ParentId()	<< endl;
			cout << "child	= " << doc->ChildId()	<< endl;
			cout << "siblng	= " << doc->SiblingId()	<< endl;
			cout << "file	= " << doc->DocFile()	<< endl;
			cout << "\n";
		}

		delete(doc);
	}
}

void
Usage()
{
	console.Message(gettext("usage: %s [-a answerbook_id] [-l language] [-v] <book id>"), pgmname);
}
