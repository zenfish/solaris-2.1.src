#ident "@(#)viewprint.cc	1.10 22 Apr 1992 Copyright 1990 Sun Microsystems, Inc."

#include "ivprint.h"
#include <doc/console.h>
#include <locale.h>

#define	NEWLINE			(char) 0x0a
#define	SPACE			(char) 0x20

#define	streq(s1,s2)		(strcmp((s1),(s2)) == 0)
#define	strneq(s1,s2,n)		(strncmp((s1),(s2),(n))  ==  0)

// Global variables
ABCLIENT	*answerbook = NULL;
STRING		answerbook_id;
STRING		language;
CONSOLE		console;
STRING		progName;
#ifdef	DEBUG
int		debug = 0;
#endif	DEBUG

// Remove any leading or trailing spaces
void
CleanStr(register char *string)
{
	register char  *ptr = string;

	if (!ptr)
		return;

	while(*ptr && isspace(*ptr++))
		;

	if (*ptr && --ptr != string) {
		(void) strncpy(string, ptr, strlen(ptr) + 1);
	}

	ptr = &string[strlen(string) - 1];

	while(ptr != string && isspace(*ptr--))
		;

	*(ptr + 2) = NULL;
}

void
DelSpaces(register char *string)
{
	register char  *ptr = string;

	if (!ptr)
		return;

	// Remove any leading or trailing spaces
	CleanStr(string);

	while ((ptr = strchr(ptr, SPACE))) {
		(void) strncpy(ptr, ptr + 1, strlen(ptr));
	}

	return;
}

STATUS
GetList(STRING	       &path,
	TOKLST	       *list)
{
	register FILE  *fptr;
	char		cbuf[BUFSIZ];
	STRING		tmp;

	if (!(fptr = fopen(path, "r"))) {
		console.Perror(gettext("can't open file '%s'"), (char *) path);
		*list = NULL_STRING;
		return(STATUS_FAILED);
	}

	while(fgets(cbuf, sizeof(cbuf), fptr)) {
		*(strrchr(cbuf, NEWLINE)) = COMMA;
		tmp += cbuf;
	}

	(void) fclose(fptr);

	*(strrchr(tmp, COMMA)) = (char) NULL;

	*list = tmp;

	return(STATUS_OK);
}

STATUS
InitAnswerBook()
{
	if (answerbook_id == NULL_STRING) {
		console.Message(gettext("must specify AnswerBook id"));
		Usage();
	}

	if ((answerbook = new ABCLIENT())  ==  NULL) {
		console.Message(gettext("out of memory"));
		return(STATUS_FAILED);
	}

	if (answerbook->Init(answerbook_id, language)  !=  STATUS_OK) {
		console.Message(gettext("can't open AnswerBook '%s'"),
			(char *)answerbook_id);
		delete(answerbook);
		return(STATUS_FAILED);
	}

	return(STATUS_OK);
}

void
NewHandler()
{
	console.Message(gettext("out of memory"));
	exit(ENOMEM);
}

STATUS
PrintDoc(BOOL		toFile,
	 STRING	       &oname,
	 STRING	       &ncopies,
	 BOOL		revPages,
	 STRING	       &cookie)
{
	DOCUMENT       *doc = NULL;
	STRING		docid;
	STRING		docpath = NULL_STRING;
	TOKLST		fileLst(COMMA);
	DVLINK		link(cookie);
	OUTFILE	       *ofile = NULL;
	int		offset = 0;
	STRING		prMethod;
	STRING		title = NULL_STRING;
	STRING		tmpStr = NULL_STRING;
	StreamType	stype = (toFile) ? FILE_STREAM : PIPE_STREAM;
	STATUS		status = STATUS_OK;

	DbgFunc("PrintDoc: entered" << endl);

	// Make sure it is valid
	if (!link.IsValid())
		return (STATUS_FAILED);

	/*
	 * If there is an offset, get it.
	 * 
	 * XXX - This has some *MAJOR* limitations. offset must be within the
	 * first file for a list of files. It should calculate the offset
	 * given a list of files.
	 */

	if (strchr((char *) cookie, COLON)) {
		offset = link.ViewPage();
	}

	// If the link is a file, print it and return
	if (link.LinkType() == DVLINK_VIEWFILE) {
		DbgMed("PrintDoc: \"" << link.ViewObject() <<
		       "\" is a valid path" << endl);

		// Create the output file
		ofile = new OUTFILE(stype, ncopies, oname, link.ViewObject());

		if ((status = ofile->Init()) == STATUS_OK) {
			fileLst = link.ViewFile();
			status = PrintList(fileLst, docpath, offset,
					   revPages, *ofile);
		}
		delete(ofile);
		return (status);
	}


	if (InitAnswerBook() != STATUS_OK)
		return (STATUS_FAILED);

	assert(answerbook != NULL);

	docid = link.ViewObject();

	if ((doc = answerbook->GetDocById(docid)) != NULL) {

		if (doc->book) {
			docpath = doc->book->DocPath();
			DbgMed("PrintDoc: doc->book is not null ... "
			       << "and docpath\t = " << docpath << endl);
		}

		if (docpath == NULL_STRING) {
			DbgHigh("PrintDoc: docpath is null"
				<< endl);
			console.Message(gettext(
			 "internal error: could not find docpath for '%s'"),
					(char *) docid);
			status = STATUS_FAILED;
		}
	}
	else {
		console.Message(gettext("could not find document id '%s'"),
				(char *) docid);
		status = STATUS_FAILED;
	}

	if (status == STATUS_FAILED) {
		return (status);
	}

	title = doc->Title();

	DbgMed("PrintDoc: Title\t= " << title << endl);

	// Create the output file
	ofile = new OUTFILE(stype, ncopies, oname, title);

	if ((status = ofile->Init()) != STATUS_OK) {
		delete(ofile);
		return (status);
	}

	// Get the first char after the "print:"
	prMethod = doc->PrintMethod();

	DbgMed("PrintDoc: prMethod\t= " << prMethod << endl);

	if (strneq(prMethod, "printfile:", 10)) {
		DbgMed("PrintDoc: getting list from file " <<
		       "(calling GetList())" << endl);
		prMethod = strchr(prMethod, COLON) + 1;
		prMethod = docpath + "/" + prMethod;
		status = GetList(prMethod, &fileLst);
	}
	else if (strneq(prMethod, "print", 5)) {
		DbgMed("PrintDoc: getting list directly from LDA" << endl);
		fileLst = strchr(prMethod, COLON) + 1;
	}
	else {
		console.Message(
		   gettext("internal error: unknown print method for '%s'"),
				(char *) docid);
		status = STATUS_FAILED;
	}

	if (status == STATUS_OK) {
		DbgMed("PrintDoc: fileLst = \"" << fileLst <<
		       "\"" << endl);
		status = PrintList(fileLst, docpath, offset, revPages, *ofile);
	}

	delete(ofile);

	return (status);
}

int
PrintFile(TOKLST &item, STRING &dir, int offset, BOOL rev, FILE *ofptr)
{
	int		begPage;
	int		endPage;
	STRING		filename;
	int		cnt;
	PGRANGE		pgrange;
	PSDOC	       *psdoc;
	STATUS		status = STATUS_OK;
	/*
	 * The TOKLST item looks like:
	 *
	 * <name>:<#> - <#>
	 * 
	 * where <name> is the file name and the <#>s represent a page range
	 *
	 * Get the filename (the first elemement) from a COLON seperated list.
	 */
	filename = item.First();

	// Get rid of any leading, or trailing SPACES
	CleanStr(filename);

	psdoc = new PSDOC(filename, dir);

	if ((status = psdoc->Open()) != STATUS_OK) {
		delete(psdoc);
		console.Message(gettext("can't open file '%s'"),
				(char*)filename);
		return (status);
	}

	/*
	 * Get the page range (the second element) from the COLON seperated
	 * list
	 */
	pgrange = item.Next();

	DbgLow("PrintFile: filename\t= " << filename
	       << " page range\t= " << pgrange << endl);

	if (pgrange.IsValid()) {
		begPage	= pgrange.FirstPage();
		endPage	= pgrange.LastPage();
		cnt	= endPage - begPage + 1;
	}
	else {	// Assume that the whole file needs to be printed
		begPage	= 1;
		cnt	= endPage = psdoc->NumPages();
	}

	if (offset > 0) {
		if ((begPage += (offset - 1)) > endPage) {
			console.Message(gettext("page '%d' not in file '%s'"),
					begPage + offset, (char *)filename);
			status = STATUS_FAILED;
		}
		else {
			endPage = begPage;
			cnt = 1;
		}
	}

	if (status == STATUS_OK)
		status = PrintPages(*psdoc, begPage, endPage, rev, ofptr);

	if (status != STATUS_OK) {
		cnt = -1;
	}

	return(cnt);
}

STATUS
PrintList(TOKLST &list, STRING &dir, int offset, BOOL rev, OUTFILE &ofile)
{
	TOKLST		item(COLON);
	register int	pgcnt	= 0;
	register FILE  *fptr	= NULL;
	STATUS		status	= STATUS_OK;
	register int	npages	= 0;

	DbgFunc("PrintList: entered" << endl);

	/*
	 * The list looks like:
	 * 
	 * file1:1 - 4,file2:72 - 101,file3:24 - 24 ... etc.
	 * 
	 * or
	 * file
	 */

	fptr = ofile.Fptr();

	DbgHigh("PrintList:list\t= \"" << list << "\"" << endl);

	// Make sure the first line is "%!"
	(void) fputs("%!PS-Adobe-2.1\n%%Creator: SunSoft viewprint\n", fptr);

	if (offset > 0 ) {
		item = list.First();
		npages = PrintFile(item, dir, offset, rev, fptr);

		if (npages < 0)
			status = STATUS_FAILED;
		else
			pgcnt += npages;
	}
	else if (rev) {
		item = list.Last();

		do {
			DbgHigh("PrintList:item\t= \"" << item << "\""
				<< endl);

			npages = PrintFile(item, dir, offset, rev, fptr);

			if (npages < 0) {
				status = STATUS_FAILED;
			}
			pgcnt += npages;
			item = list.Prev();
		} while (status == STATUS_OK && item.First() != NULL_STRING);
	}
	else {

		// Get the first item from the COMMA seperated list
		item = list.First();

		do {
			DbgHigh("PrintList:item\t= \"" << item << "\""
				<< endl);

			npages = PrintFile(item, dir, offset, rev, fptr);

			if (npages < 0) {
				status = STATUS_FAILED;
			}
			pgcnt += npages;
			item = list.Next();
		} while (status == STATUS_OK && item.First() != NULL_STRING);
	}

	if (status == STATUS_OK) {
		(void) fprintf(fptr, "%%%%Pages: %d\n%%%%EOF\n", pgcnt);
		DbgHigh("PrintList: finished" << endl);
	}
	else {
		DbgHigh("PrintList: failed" << endl);
	}

	return (status);
}

STATUS
PrintPages(PSDOC	       &psdoc,
	   int			begPage,
	   int			endPage,
	   BOOL			reverse,
	   register FILE       *ofptr)
{
	register int	cntr;
	register int	end;
	STATUS		status;

	DbgFunc("PrintPages:\t" << begPage << " -> " << endPage << endl);

	// If it is *NOT* the whole document or if it's reverse
	if (reverse || (endPage != psdoc.NumPages() || begPage == endPage)) {

		// Send the prolog down the wire
		(void) SendPage(psdoc, 0, ofptr);

		if (reverse) {
			cntr = endPage;
			end = begPage;

			// Write out the pages from end to beg (inclusive)
			for (; cntr >= end; cntr--) {
				status = SendPage(psdoc, cntr, ofptr);
				if (status == STATUS_FAILED) {
					break;
				}
			}
		}
		else {
			cntr = begPage;
			end = endPage;

			// Write out the pages from beg to end (inclusive)
			for (; cntr <= end; cntr++) {
				status = SendPage(psdoc, cntr, ofptr);
				if (status == STATUS_FAILED) {
					break;
				}
			}
		}

		if (status == STATUS_OK) {
			(void) fputs("%%Trailer\nend %PROLOGUE\n", ofptr);
			(void) fflush(ofptr);
		}
	}
	else {
		status = SendDoc(psdoc, ofptr);
	}
	return (status);
}

STATUS
SendDoc(PSDOC &psdoc, register FILE *ofptr)
{
	caddr_t		docBeg;
	register int	cnt;
	int		nb = NULL;
	STATUS		status;

	/*
	 * Surround the document with a save restore pair. Some printers run
	 * out of memory if this not done.
	 */

	(void) fprintf(ofptr, "%%\n%s %s\n%%\n%s\n\n",
		       "% some printers run out of memory",
		       "without save/restore pairs around each file",
		       "save");

	if ((status = psdoc.GetDocSize(&docBeg, &nb)) != STATUS_OK) {
		return (status);
	}

	// Write it out
	if ((cnt = fwrite(docBeg, (u_int) 1, (u_int) nb, ofptr)) != nb) {
		status = STATUS_FAILED;
	}

	(void) fputs("\nrestore\n", ofptr);

	return (status);
}

STATUS
SendPage(PSDOC &psdoc, int page, register FILE *fptr)
{
	caddr_t		begOfPage = (caddr_t) 0;
	int		lenOfPage;
	STATUS		status;

	if (page > 0)
		status = psdoc.GetPage(page, &begOfPage, &lenOfPage);
	else if (page == 0)
		status = psdoc.GetProlog(&begOfPage, &lenOfPage);
	else
		status = STATUS_FAILED;

	if (status == STATUS_FAILED) {
		DbgHigh("SendPS: \"" << page
			<< "\" no such page" << endl);
	}
	else {
		DbgLow("SendPS: sending page:\t"
		       << page << " to the printer" << endl);
		(void) fwrite(begOfPage, (u_int) lenOfPage, 1, fptr);
		(void) fflush(fptr);
	}

	return(status);
}

void
Usage()
{
	console.Message(gettext("usage: %s -a answerbook_id [-P<printer> | -f<file>] -#<copies> [-R] <docid> | <docid>[:<page offset>]"),
		(char *)progName);
	exit(1);
}


main(int argc, char **argv)
{
	STRING		cookie;
	DOCUMENT       *doc = NULL;
	BOOL		toFile		= BOOL_FALSE;
	STRING		ncopies		= "1";
	char		*slash;
	STRING		name		= NULL_STRING;
	BOOL		revPages	= BOOL_FALSE;
	STATUS		status;
	int		c;
	extern char    *optarg;
	extern int	optind;


	// Set up for localization.
	//
	setlocale(LC_ALL, "");
	textdomain("viewprint");


	// What's the name of this binary?
	//
	if ((slash = strrchr(argv[0], '/')) != NULL)
		progName = slash + 1;
	else
		progName = argv[0];

	console.Init(progName);


	while ((c = getopt(argc, argv, "a:l:#:P:Rf:")) != EOF) {

		switch (c) {

		case '#':
			ncopies = optarg;
			break;

		case 'P':
			if (toFile) {
				console.Message(
				    gettext("use either '-P' or '-f'"));
				Usage();
			}

			name = optarg;
			break;

		case 'R':
			revPages = BOOL_TRUE;
			break;

		case 'f':
			if (name != NULL_STRING) {
				console.Message(
				    gettext("use either '-P' or '-f'"));
				Usage();
			}

			toFile = BOOL_TRUE;
			name = optarg;
			break;

		case 'a':		// AnswerBook id
			answerbook_id = optarg;
			break;

		case 'l':		// Preferred language
			language = optarg;
			break;
#ifdef	DEBUG
		case 'x':
			debug = atoi(optarg);
			debug = (debug >= 0) ? debug : 0;
			break;
#endif	DEBUG
		default:
			Usage();
			break;
		}
	}

	// If there are no docids print usage and exit
	if (optind >= argc)
		Usage();

	// Set the error handler for the "new" operator
	set_new_handler(NewHandler);

	cookie = argv[optind];

	status = PrintDoc(toFile, name, ncopies, revPages, cookie);

	exit(status == STATUS_OK ? 0 : 1);
}

OUTFILE::OUTFILE(StreamType stype, STRING &num, STRING &name, STRING &title)
{
	fptr		= NULL;
	type		= NULL_STREAM;
	jobTitle	= title;
	oname		= name;
	ncopies		= num;
	type		= stype;
}

STATUS
OUTFILE::Init()
{
	STRING	cmdBuf;

	// If fptr is already open, close it
	if (fptr) {
		if (type == FILE_STREAM)
			(void) fclose(fptr);
		else {
			(void) pclose(fptr);
			(void) signal(SIGPIPE, saveSig);
		}
		fptr = NULL;
	}

	// Open up the file descriptor
	switch (type) {

	case FILE_STREAM:
		// If prToFile, then oname is a file ...

		if (oname) {
			if (!(fptr = fopen(oname, "w"))) {
				console.Perror(gettext("can't open file '%s'"),
					(char *)oname);
			}
		}
		else
			fptr = stdout;
		break;

	case PIPE_STREAM:
		// ... else, oname is a printer

		// Save the signal status
		if ((saveSig = signal(SIGPIPE, SIG_IGN)) == SIG_ERR) {
			console.Perror(gettext("internal error (signal)"));
			exit(1);
		}

		// Build the command line
#ifdef SVR4
		cmdBuf = "lp";
#else
		cmdBuf = "lpr";
#endif

		if (oname != NULL_STRING) {
#ifdef SVR4
			cmdBuf += " -d";
#else
			cmdBuf += " -P";
#endif
			cmdBuf += oname;
		}

#ifdef	SVR4
		cmdBuf += " -Tpostscript";
#endif	/* SVR4 */

#ifdef SVR4
		cmdBuf += " -n ";
#else
		cmdBuf += " -#";
#endif

		cmdBuf += ncopies;

#ifdef SVR4
		cmdBuf += " -t \"";
#else
		cmdBuf += " -J\"";
#endif

		cmdBuf += jobTitle;
		cmdBuf += "\"";

		// Open the pipe to lpr/lp
		if (!(fptr = popen(cmdBuf, "w"))) {
			console.Perror(
				gettext("can't starting printer daemon '%s'"),
#ifdef SVR4
				"lp");
#else
				"lpr");
#endif
		}
		break;

	default:
		assert(0);
	}

	return((fptr) ? STATUS_OK : STATUS_FAILED);
}

OUTFILE::~OUTFILE()
{
	if (fptr) {
		if (type == FILE_STREAM)
			(void) fclose(fptr);
		else {
			(void) pclose(fptr);
			(void) signal(SIGPIPE, saveSig);
		}
	}
}
