#ident "@(#)docinfo.cc	1.10 91/10/23 Copyright 1990 Sun Microsystems, Inc."

#include <doc/book.h>
#include <doc/abclient.h>
#include <doc/console.h>
#include <locale.h>
#include <libc.h>


int	debug = 0;
int	verbose = 0;

STRING	pgmname;
CONSOLE	console;

void	Usage();
void	DocInfo(DOCUMENT *, STRING &field);


main(int argc, char **argv)
{
	ABCLIENT	*answerbook;
	DOCUMENT	*doc;
	STRING		answerbook_id;
	STRING		language;
	STRING		docid;
	STRING		field;
	int		status;
	char		*slash;
	int		c;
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


	while ((c = getopt (argc, argv, "a:f:l:vx:")) != EOF) {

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
		case 'f':
			field = optarg;
			break;
		case 'v':
			verbose = 1;
			break;
		default:
			Usage();
			exit(1);
		}
	}


	if (answerbook_id == NULL_STRING  ||  optind >= argc) {
		Usage();
		exit(1);
	}
	

	if ((answerbook = new ABCLIENT())  ==  NULL) {
		console.Message(gettext("out of memory"));
		exit(1);
	} else if (answerbook->Init(answerbook_id, language) != STATUS_OK) {
		exit(1);
	}

	
	status = 0;
	for ( ; optind < argc; optind++) {

		docid = argv[optind];

		/*
		 * Get document.
		 */
		if ((doc = answerbook->GetDocById(docid))  ==  NULL) {
			if (verbose) {
				console.Message(
					gettext("can't find document %s"),
					(char *)docid);
			}
			status = 1;
			continue;
		}

		/*
		 * Do the Right Thing.
		 */
		DocInfo(doc, field);
		delete(doc);
	}

	exit(status);
}

void
DocInfo(DOCUMENT *doc, STRING &field)
{
	if (field == "all"  ||  field == "id")
		cout << doc->Id() << endl;
	if (field == "all"  ||  field == "title")
		cout << doc->Title() << endl;
	if (field == "all"  ||  field == "view")
		cout << doc->ViewMethod() << endl;
	if (field == "all"  ||  field == "range")
		cout << doc->PageRange() << endl;
	if (field == "all"  ||  field == "print")
		cout << doc->PrintMethod() << endl;
	if (field == "all"  ||  field == "file")
		cout << doc->DocFile() << endl;
	if (field == "all"  ||  field == "label")
		cout << doc->DocLabel() << endl;
	if (field == "all"  ||  field == "parent")
		cout << doc->ParentId() << endl;
	if (field == "all"  ||  field == "child")
		cout << doc->ChildId() << endl;
	if (field == "all"  ||  field == "sibling")
		cout << doc->SiblingId() << endl;
}

void
Usage()
{
	console.Message(gettext("usage: %s [-a answerbook_id] [-l language] [-f field] <docid>"), pgmname);
}
