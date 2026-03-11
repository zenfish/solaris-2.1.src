#ident "@(#)rangecheck.cc	1.5 91/10/23 Copyright 1990 Sun Microsystems, Inc."

#include <doc/abclient.h>
#include <doc/pgrange.h>
#include <doc/common.h>
#include <doc/console.h>
#include <locale.h>
#include <libc.h>


int	debug = 0;
int	verbose = 0;


STRING		pgmname;
CONSOLE		console;
ABCLIENT	*answerbook;
DOCUMENT	*root;

void		Usage();
STATUS		CheckDoc(DOCUMENT *);
void		CheckPageRange(DOCUMENT *);


main(int argc, char **argv)
{
	STRING		bookid;
	STRING		answerbook_id;
	STRING		language;
	STATUS		status;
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

	if (optind == argc-1) {
		bookid   = argv[optind];
	} else {
		Usage();
		exit(1);
	}
	


	if ((answerbook = new ABCLIENT())  ==  NULL) {
		console.Message(gettext("out of memory"));
		exit(1);
	} else if (answerbook->Init(answerbook_id, language) != STATUS_OK) {
		exit(1);
	}

	if ((root = answerbook->GetRoot(bookid))  ==  NULL) {
		console.Message(gettext("can't find root document"));
		return(STATUS_FAILED);
	}

	status = CheckDoc(root);

	delete(root);
	delete(answerbook);

	exit(status == STATUS_OK  ?  0  :  1);
}

STATUS
CheckDoc(DOCUMENT *doc)
{
	if (verbose)
		cout << "checking " << *doc << endl;

	CheckPageRange(doc);


	/*
	 * If this doc is a leaf (i.e., has no children)
	 * or is a book reference, we can stop here.
	 */
	if (doc->IsLeaf()  ||  doc->IsBookLink())
		return(STATUS_OK);

	/*
	 * Otherwise, recursively check this doc's children.
	 */
	if (answerbook->Expand(doc)  !=  0) {
		console.Message(gettext("can't expand document: %s"),
					(char *)doc->Id());
		return(STATUS_FAILED);
	}

	for (doc = doc->FirstChild(); doc != NULL; doc = doc->NextSibling())
		if (CheckDoc(doc) != STATUS_OK)
			return(STATUS_FAILED);
}

void
CheckPageRange(DOCUMENT *doc)
{
	DOCUMENT	*parent, *sibling;
	PGRANGE		range, prange, srange;


	/*
	 * Make sure document has a valid page range.
	 */
	if (doc->ViewMethod() == NULL_STRING)
		return;


	range = doc->PageRange();
	if (doc->PageRange() == NULL_STRING) {
		cout	<< "warning: document has no page range: "
			<< doc->Id()
			<< " (" << doc->Title() << ")"
			<< endl;
		return;
	} else if ( ! range.IsValid()) {
		cout	<< "warning: document page range invalid: "
			<< doc->Id()
			<< " (" << doc->Title() << ")"
			<< endl;
		return;
	}


	/*
	 * Get page ranges of doc's parent and next sibling
	 * for comparison purposes.
	 */
	parent  = doc->Parent();
	sibling = doc->NextSibling();
	if (parent)
		prange = parent->PageRange();
	if (sibling)
		srange = sibling->PageRange();


	/*
	 * Make sure sibling's page range picks up where
	 * doc's leaves off.  It's ok for sibling's first page
	 * and doc's last page to be the same.
	 */
	if (srange.IsValid()) {
		if (range.LastPage() > srange.FirstPage()) {
			cout	<< "warning: page ranges out of sequence for "
				<< doc->Id()
				<< " ("		<< range	<< ")"
				<< " and "	<< sibling->Id()
				<< " ("		<< srange	<< ")"
				<< endl;
			return;
		}

		if (range.LastPage()  <  srange.FirstPage() - 1) {
			cout	<< "warning: gap between page ranges: "
				<< doc->Id()
				<< " ("		<< range	<<")"
				<< " and "	<< sibling->Id()
				<< " ("		<< srange	<< ")"
				<< endl;
			return;
		}
	}


	/*
	 * Make sure doc's page range is a subset of parent's.
	 */
	if (prange.IsValid()) {
		if (! prange.Includes(range.FirstPage())  ||
		    ! prange.Includes(range.LastPage()))  {
			cout	<< "warning: page range for '"
				<< doc->Id()
				<< " ("	<< range	<< ")"
				<< " falls outside of parent's: "
				<< parent->Id()
				<< " ("	<< prange	<< ")"
				<< endl;
			return;
		}
	}
}

void
Usage()
{
	console.Message(gettext("usage: %s [-a answerbook_id] [-l language] [-v] <book id>"), pgmname);
}
