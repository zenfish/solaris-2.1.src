#ident "@(#)bookcheck.cc	1.13 91/10/23 Copyright 1990-1991 Sun Microsystems, Inc."

#include <doc/abclient.h>
#include <doc/pgrange.h>
#include <doc/common.h>
#include <doc/console.h>
#include <locale.h>
#include <libc.h>


int	debug = 0;
int	verbose = 0;
int	rangecheck = 0;


STRING		pgmname;
ABCLIENT	*answerbook;
CONSOLE		console;

void		Usage();
STATUS		CheckBook(STRING &bookid);
STATUS		CheckDoc(DOCUMENT *);
STATUS		CheckKids(DOCUMENT *);
void		CheckPageRange(DOCUMENT *, DOCUMENT *, DOCUMENT *);


main(int argc, char **argv)
{
	STRING		bookid;
	STRING		answerbook_id;
	STRING		language;
	STATUS		status;
	char		*slash;
	int		c;
	extern char	*optarg;
	extern int	optind;


	if ((slash = strrchr(argv[0], '/'))  !=  NULL)
		pgmname = slash + 1;
	else
		pgmname = argv[0];

	console.Init(pgmname);


	// Set up for localization.
	//
	setlocale(LC_ALL, "");
	textdomain("dvtools");

	
	while ((c = getopt (argc, argv, "a:l:rvx:")) != EOF) {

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
		case 'r':
			rangecheck = 1;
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
	

	if ((answerbook = new ABCLIENT())  ==  NULL) {
		console.Message(gettext("out of memory"));
		exit(1);
	}


	if (answerbook->Init(answerbook_id, language)  !=  0) {
		console.Message(gettext("can't init book manager"));
		exit(1);
	}

	status = CheckBook(bookid);

	delete(answerbook);

	exit(status == STATUS_OK  ?  0  :  1);
}

STATUS
CheckBook(STRING &bookid)
{
	DOCUMENT	*root;
	STATUS		status;


	if ((root = answerbook->GetRoot(bookid))  ==  NULL) {
		console.Message(gettext("error: can't find root document"));
		return(STATUS_FAILED);
	}

	if (answerbook->Expand(root)  !=  0) {
		console.Message(gettext("error: can't expand root document"));
		return(STATUS_FAILED);
	}

	status = CheckKids(root);
	delete(root);
	return(status);
}

STATUS
CheckDoc(DOCUMENT *doc)
{
	DOCUMENT	*parent, *sibling;
	PGRANGE		range;


	if (verbose)
		cout << "checking document: " << *doc << endl;


	/*
	 * All docs probably oughta have a title and a label
	 * (e.g., Chapter, Section, Man Page).
	 * Most docs should probably have a 'view' method.
	 * If they do, they should also have a 'print' method
	 * and a page range.
	 * Docs that are book links should *not* have
	 * 'view' or 'print' methods.
	 * If a document has a view method, it also should have
	 * a page range.
	 */
	if (doc->Title() == NULL_STRING) {
		cout	<< "warning: document has no title: "
			<< doc->Id() << endl;
	}
	if (doc->DocLabel() == NULL_STRING) {
		cout	<< "warning: document has no label: "
			<< doc->Id()
			<< " (" << doc->Title() << ")"
			<< endl;
	}
	if ( doc->IsBookLink()) {
		if (doc->ViewMethod() != NULL_STRING) {
			cout	<< "warning: document is book link and "
				<< "has view method: "
				<< doc->Id()
				<< " (" << doc->Title() << ")"
				<< endl;
		}
	} else if (doc->ViewMethod() == NULL_STRING) {
		cout	<< "warning: document has no view method: "
			<< doc->Id()
			<< " (" << doc->Title() << ")"
			<< endl;
	} else {
		if (doc->PrintMethod() == NULL_STRING) {
			cout	<< "warning: document has no print method: "
				<< doc->Id()
				<< " (" << doc->Title() << ")"
				<< endl;
		}
		range = doc->PageRange();
		if (doc->PageRange() == NULL_STRING) {
			cout	<< "warning: document has no page range: "
				<< doc->Id()
				<< " (" << doc->Title() << ")"
				<< endl;
		} else if ( ! range.IsValid()) {
			cout	<< "warning: document page range invalid: "
				<< doc->Id()
				<< " (" << doc->Title() << ")"
				<< endl;
		}
	}


	/*
	 * Make sure doc's "parent id" matches parent's id.
	 */
	if ((parent = doc->Parent())  !=  NULL) {

		if (parent->Id() != doc->ParentId()) {
			cout << "error: inconsistent parent id: "
				<< parent->Id()		<< " != "
				<< doc->ParentId()	<< endl;
			return(STATUS_FAILED);
		}
	}


	/*
	 * Make sure doc's "sibling id" matches sibling's id.
	 */
	if ((sibling = doc->NextSibling())  !=  NULL) {

		if (sibling->Id() != doc->SiblingId()) {
			cout << "error: inconsistent sibling id: "
				<< sibling->Id()	<< " != "
				<< doc->SiblingId()	<< endl;
			return(STATUS_FAILED);
		}
	}

	if (rangecheck) {
		CheckPageRange(doc, parent, sibling);
	}


	if ( ! doc->IsLeaf()  &&  ! IsRootDocId(doc->ChildId()))
		return(CheckKids(doc));
	else
		return(STATUS_OK);
}

STATUS
CheckKids(DOCUMENT *doc)
{
	if (answerbook->Expand(doc)  !=  0) {
		console.Message(gettext("error: can't expand document '%s'"),
			(char *)doc->Id());
		return(STATUS_FAILED);
	}

	for (doc = doc->FirstChild(); doc != NULL; doc = doc->NextSibling())
		if (CheckDoc(doc) != STATUS_OK)
			return(STATUS_FAILED);
}

void
CheckPageRange(DOCUMENT *doc, DOCUMENT *parent, DOCUMENT *sibling)
{
	PGRANGE		range, prange, srange;


	if (doc->PageRange() == NULL_STRING) {
		cout	<< "warning: document has no page range: "
			<< *doc << endl;
		return;
	}

	range = doc->PageRange();
	if ( ! range.IsValid()) {
		cout	<< "warning: document page range is invalid: "
			<< *doc << endl;
		return;
	}

	if (sibling)
		srange = sibling->PageRange();
	if (parent)
		prange = parent->PageRange();


	if (srange.IsValid()) {
		if (range.FirstPage() > srange.FirstPage()  ||
		    range.LastPage()  > srange.LastPage()) {
			cout	<< "warning: page ranges out of sequence between "
				<< "'"		<< *doc		<< "'"
				<< " ("		<< range	<< ")"
				<< " and '"	<< *sibling	<< "'"
				<< " ("		<< srange	<< ")"
				<< endl;
			return;
		}

		if (srange.FirstPage()  >  range.LastPage() + 1) {
			cout	<< "warning: gap between page ranges: "
				<< "'"		<< *doc		<< "'"
				<< " ("		<< range	<<")"
				<< " and '"	<< *sibling	<< "'"
				<< " ("		<< srange	<< ")"
				<< endl;
			return;
		}
	}

	if (prange.IsValid()) {
		if (! prange.Includes(range.FirstPage())  ||
		    ! prange.Includes(range.LastPage()))  {
			cout	<< "warning: page range for '"	<< *doc
				<< "' ("	<< range	<< ")"
				<< " falls outside of parent's: '" << *parent
				<< "' ("	<< prange	<< ")"
				<< endl;
			return;
		}
	}
}

void
Usage()
{
	console.Message(gettext("usage: %s [-a answerbook_id] [-l language] [-v] [-r] <book id>"), pgmname);
}
