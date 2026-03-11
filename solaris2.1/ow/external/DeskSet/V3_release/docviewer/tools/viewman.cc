#ident "@(#)viewman.cc	1.5 91/10/23 Copyright 1990 Sun Microsystems, Inc."

#include <doc/book.h>
#include <doc/abclient.h>
#include <doc/dvlink.h>
#include <libc.h>
#include <assert.h>

#define DISPLAY_CMD	"viewopen"

#define	NUMSECTS	8	// number of man page sections
#define	NOSECT		0	// invalid section number
#define	NOSUBSECT	'\0'	// invalid subsection number

#define	mksect(n)	((u_int)(0x1 << n))

char	*subsections[NUMSECTS] = {
	"bcgmprsvw",		// section 1 subsections
	"bvw",			// section 2 subsections
	"bcfjklmnprsvwx",	// section 3 subsections
	"bfmnpsv",		// section 4 subsections
	"bv",			// section 5 subsections
	"",			// section 6 subsections
	"bv",			// section 7 subsections
	"bcvs",			// section 8 subsections
};

typedef struct {
	char	*sectid;	// book id of this man page section
	u_int	sects;		// which man page sections are represented?
} SECTION;

SECTION	sections[] = {
	"REFMAN1",	mksect(1),
	"REFMAN2",	mksect(2),
	"REFMAN3",	mksect(3),
	"REFMAN4",	mksect(4),
	"REFMAN5",	mksect(5),
	"REFMAN6",	mksect(6),
	"REFMAN7",	mksect(7),
	"REFMAN8",	mksect(8),
	"OWV2REFMAN",	mksect(1)|mksect(3)|mksect(5)|mksect(6)|mksect(8),
};

int	numsects = sizeof(sections) / sizeof(SECTION);


int		debug = 0;
char		*pgmname;
ABCLIENT		*answerbook;


STRING		FindManPageId(char *manpage, int sect, char subsect);
STRING		LookInSection(char *manpage, int sect, char subsect);
STATUS		DisplayManPage(STRING &id);
STATUS		PrintManPage(STRING &id);
void		Usage();


main(int argc, char **argv)
{
	STRING		manpage;	// name of man page, e.g. "grep"
	int		sect;		// section, i.e., 1-8
	char		subsect;	// subsection, e.g., 'v', 'm'
	STRING		manpage_id;	// doc id, e.g., "<REFMAN1>grep.1v"
	BOOL		printpage = BOOL_FALSE;
	BOOL		nodisplay = BOOL_FALSE;
	STATUS		status = STATUS_OK;
	STRING		ab_id = "this_is_bogus";	// XXX answerbook id
	int		c;
	extern char    *optarg;
	extern int	optind;

	
	if ((pgmname = strrchr(argv[0], '/'))  !=  NULL)
		++pgmname;
	else
		pgmname = argv[0];


	while ((c = getopt(argc, argv, "npx:")) != EOF) {

		switch (c) {

		case 'n':
			nodisplay = BOOL_TRUE;
			break;

		case 'p':
			printpage = BOOL_TRUE;
			break;
#ifdef	DEBUG
		case 'x':
			debug = atoi(optarg);
			break;
#endif
		default:
			Usage();
			exit(1);
		}
	}

	switch (argc - optind) {

	case 1:
		sect    = NOSECT;
		subsect = NOSUBSECT;
		manpage = argv[optind];
		break;

	case 2:
		sect    = argv[optind][0] - '0';
		subsect = argv[optind][1];
		manpage = argv[++optind];
		if (sect < 0  || sect > NUMSECTS)
			sect = NOSECT;
		break;

	default:
		Usage();
		exit(1);
	}


	if ((answerbook = new ABCLIENT())  ==  NULL) {
		cerr << pgmname << ": out of memory" << endl;
		exit(1);
	}

	if (answerbook->Init(ab_id)  !=  0) {
		cerr << pgmname << ": initialization error" << endl;
		exit(1);
	}

	
	if ((manpage_id =
	     FindManPageId(manpage, sect, subsect)) == NULL_STRING) {

		if (sect)
			cerr	<< "No entry for "
				<< manpage
				<< " in section "
				<< sect
				<< " of the manual."
				<< endl;
		else
			cerr	<< "No manual entry for "
				<< manpage
				<< "."
				<< endl;
		exit(1);
	}

	DbgHigh("viewman: found it: " << manpage_id << endl);


	/*
	 * "NoDisplay" is intended mainly for debugging purposes.
	 * If it is set, don't actually display the man page,
	 * but print its doc id.
	 */
	if (nodisplay) {
		cout	<< manpage_id << endl;
	} else if (printpage) {
		status = PrintManPage(manpage_id);
	} else {
		status = DisplayManPage(manpage_id);
	}


	exit(status == STATUS_OK  ?  0  :  1);
}

STRING
FindManPageId(char *manpage, int sect, char subsect)
{
	STRING	id;
	char	*ssp;		// pointer to subsection ids for given section
	int	i;


	assert(sect == NOSECT  ||  (sect >= 1  &&  sect <= NUMSECTS));


	/*
	 * If no section specified, search all sections.
	 */
	if (sect == NOSECT) {

		for (i = 1; i <= NUMSECTS; i++)
			if ((id = FindManPageId(manpage, i, NOSUBSECT)) !=
			    NULL_STRING)
				return(id);

		return(NULL_STRING);
	}


	/*
	 * If no subsection specified, search all subsections
	 * in specified section.
	 */
	if (subsect == NOSUBSECT) {

		/*
		 * First try the main section (i.e., no subsection).
		 */
		if ((id =
		     LookInSection(manpage, sect, NOSUBSECT)) != NULL_STRING)
			return(id);

		ssp = subsections[sect-1];
		assert(ssp != NULL);

		for ( ; *ssp; ssp++) {
			if ((id = LookInSection(manpage, sect, *ssp)) !=
			    NULL_STRING)
				return(id);
		}

		return(NULL_STRING);
	}


	/*
	 * Otherwise, look in the specified section and subsection.
	 */
	if ((id = LookInSection(manpage, sect, subsect))  !=  NULL_STRING)
		return(id);


	return(NULL_STRING);
}

STRING
LookInSection(char *manpage, int sect, char subsect)
{
	STRING		id;			// man page id
	char		idbuf[256];
	DOCUMENT	*doc;
	BOOL		found_it = BOOL_FALSE;


	for (int i = 0; i < numsects && !found_it; i++) {

		if ((sections[i].sects & mksect(sect))  ==  0)
			continue;

		if (subsect == NOSUBSECT) {
			sprintf(idbuf, "<%s>%s.%d",
				sections[i].sectid,
				manpage,
				sect);
		} else {
			sprintf(idbuf, "<%s>%s.%d%c",
				sections[i].sectid,
				manpage,
				sect,
				subsect);
		}

		id = idbuf;

		DbgMed("viewman: looking for: " << id << endl);

		if ((doc = answerbook->GetDocById(id))  !=  NULL) {
			delete(doc);
			found_it = BOOL_TRUE;
			break;
		}
	}

	if (found_it)
		return(id);
	else
		return(NULL_STRING);
}

STATUS
DisplayManPage(STRING &id)
{
	STRING	syscmd;


	syscmd  = DISPLAY_CMD;
	syscmd += " '" + id + "'";
	DbgHigh("viewman: system call: " << syscmd << endl);


	switch (system(syscmd)) {
	case 0:
		return(STATUS_OK);
	case 127:
		cerr << pgmname << ": can't execute " << DISPLAY_CMD << endl;
		return(STATUS_FAILED);
	default:
		cerr << pgmname << ": can't display man page" << endl;
		return(STATUS_FAILED);
	}
}

STATUS
PrintManPage(STRING &id)
{
	DOCUMENT	*mandoc;	// man page document
	DVLINK		link;		// doc's view link containing file name
	STRING		psfile;		// name of man page's postscript file
	STRING		pspath;		// directory path to postscript file
	STRING		syscmd;		// buffer for 'cat' system call


	/*
	 * Retrieve man page's document object.
	 */
	if ((mandoc = answerbook->GetDocById(id))  ==  NULL) {
		DbgHigh("viewman PrintManPage: lookup failed: " << id << endl);
		cerr << pgmname << ": can't print man page" << endl;
		return(STATUS_FAILED);
	}


	/*
	 * Extract PS file name from doc's "view" link.
	 * Make sure link is valid, it's a "view file" link,
	 * and the file argument is non-null.
	 */
	link.SetCookie(mandoc->ViewMethod());
	if ( ! link.IsValid()				||
	       link.LinkType() != DVLINK_VIEWFILE	||
	      (psfile = link.ViewFile())  ==  NULL_STRING)
	{
		DbgHigh("viewman PrintManPage: bad link: "
			<< mandoc->ViewMethod()
			<< endl);
		cerr << pgmname << ": can't print man page" << endl;
		return(STATUS_FAILED);
	}


	/*
	 * Get path name to PS file.
	 */
	if (mandoc->book == NULL  ||  mandoc->book->DocPath() == NULL_STRING) {
		DbgHigh("viewman PrintManPage: null book or DocPath" << endl);
		cerr << pgmname << ": can't print man page" << endl;
		return(STATUS_FAILED);
	}


	/*
	 * Construct full path name of PostScript file.
	 */
	pspath = mandoc->book->DocPath() + "/" + psfile;
	DbgMed("viewman PrintManPage: pspath = " << pspath << endl);


	/*
	 * 'cat' the PostScript file.
	 */
	syscmd = "cat " + pspath;
	return(system(syscmd) == 0  ?  STATUS_OK  :  STATUS_FAILED);
}

void
Usage()
{
	cerr << "Usage:\t" << pgmname << " [-p] [section] name" << endl;
}
