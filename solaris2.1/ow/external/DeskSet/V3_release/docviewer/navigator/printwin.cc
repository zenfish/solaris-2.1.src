#ident "@(#)printwin.cc	1.10 90/11/27 Copyright 1990 Sun Microsystems, Inc."

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <ctype.h>
#include <locale.h>
#include <pwd.h>
#include <stdio.h>
#include <doc/abclient.h>
#include "printwin.h"
#include <doc/notify.h>


#define MAXPRINTERS	44	// printer menu can't display more than this


class	PRINTLIST {

    private:

	int	num_printers;
	int	lp_printer;
	int	env_printer;
	int	default_printer;
	STRING	menu_list[MAXPRINTERS];
	STRING	lpr_list[MAXPRINTERS];
	STRING	env_printer_name;
	STRING	lp_printer_name;

	BOOL	is_inited;

	void	AddPrinter(char *);


    public:

	PRINTLIST();
	~PRINTLIST()			{ }

	STATUS	Init();
	BOOL	IsInited()		{ return(is_inited); }

	int	NumPrinters()		{ return(num_printers); }
	int	DefaultPrinter()	{ return(default_printer); }

	STRING	&MenuName(int i)
		{ return(i < NumPrinters() ? menu_list[i] : NULL_STRING); }
	STRING	&LprName(int i)
		{ return(i < NumPrinters() ? lpr_list[i]  : NULL_STRING); }
};


STATUS	CheckDestFile(STRING &, NOTIFY *);
void	ExpandTilde(STRING &);


/*======================================================================
 * PRINTWIN
 * constructor for the class
 * make sure we aren't inited yet...
 */
PRINTWIN::PRINTWIN()
{
	is_inited = BOOL_FALSE;
	DocChoice = NULL;
	print_frame = NULL;
	print_panel = NULL;
	printlist = NULL;
	prnotify = NULL;

} // PRINTWIN::PRINTWIN


/*======================================================================
 * ~PRINTWIN
 * destructor for class
 */
PRINTWIN::~PRINTWIN()
{
	if (DocChoice != NULL)
		delete(DocChoice);
	if (prnotify != NULL)
		delete(prnotify);
	if (printlist != NULL)
		delete(printlist);
	if (print_frame != NULL)
		xv_destroy_safe(print_frame);
	
} // PRINTWIN::~PRINTWIN


/*======================================================================
 * Init
 * Create all the windows (if not inited) and setup callbacks, etc.
 * return STATUS_OK or STATUS_FAILED when done
 */


STATUS PRINTWIN::Init(Xv_opaque parent)
{
	int	x, y;
	int	x_margin, y_margin;
	int	label_y;
	char	*path;
	STRING	printdest,
		printer,
		file;

	
	if (IsInited() == BOOL_TRUE)
		return STATUS_OK;
	
	// main pop-up frame
	print_frame   = (Frame)xv_create(parent, FRAME_CMD,
		        FRAME_LABEL, PRINTFRAME,
		        FRAME_SHOW_RESIZE_CORNER, FALSE,
		        NULL);

	if (print_frame == NULL)
		return STATUS_FAILED;


	// error message handler
	if ((prnotify = new NOTIFY(print_frame))  ==  NULL)
		return STATUS_FAILED;
	prnotify->Mode(" ");	//XXX hack to make status msgs go away


	// main panel in main pop-up frame
	print_panel   = (Panel)xv_get(print_frame, FRAME_CMD_PANEL);

	xv_set(print_panel,
		        PANEL_LAYOUT,		PANEL_VERTICAL,
			XV_HELP_DATA,		PRINTWIN_HELP,
		        NULL);


	// find margins to use for initial widget
	// don't use column/row zero - bad things happen!
	x_margin = (int)xv_cols(print_panel, 1);
	y_margin = (int)xv_rows(print_panel, 1) >> 1;

	// set up the scrolling list of things to select:
        DocChoice = new DOCLIST();
        DocChoice->Init(print_panel, x_margin, y_margin);
	DocChoice->XvSet(PANEL_LIST_DISPLAY_ROWS, PRINTLISTDISPLAYROWS);
	DocChoice->XvSet(PANEL_LIST_WIDTH,
			 xv_cols(print_panel, PRINTWIDTHLIST));
	DocChoice->XvSet(PANEL_LAYOUT, PANEL_VERTICAL);
	DocChoice->XvHelpData(PRINTWIN_LIST_HELP);
	xv_set(DocChoice->XvHandle(),
			PANEL_LABEL_STRING,	PRINTCHOICES,
			NULL);



	// Register event handler for Doc Choice List "select" events
	// so we can update 'total pages to print' field.
	//
	DocChoice->SetEventHandler(PRINTWIN::DocChoiceEvent, (caddr_t) this);

	xv_set(print_panel, PANEL_LAYOUT, PANEL_VERTICAL, NULL);
	print_copies  = (Panel_item)xv_create(print_panel, PANEL_NUMERIC_TEXT,
		        XV_X, x_margin,
		        PANEL_LAYOUT, PANEL_HORIZONTAL,
		        PANEL_VALUE_DISPLAY_LENGTH, 4,
		        PANEL_VALUE_STORED_LENGTH, 4,
		        PANEL_MIN_VALUE, 1,
		        PANEL_MAX_VALUE, 50,
		        PANEL_VALUE, 1,
		        PANEL_LABEL_STRING, PRINTCOPY,
			PANEL_CLIENT_DATA, (caddr_t)this,
			PANEL_NOTIFY_LEVEL, PANEL_ALL,
			PANEL_NOTIFY_PROC, CopyEvent,
			XV_HELP_DATA,		PRINTWIN_COPIES_HELP,
		        NULL);

	// this widget has to be horizontal to the previous one
	xv_set(print_panel, PANEL_LAYOUT, PANEL_HORIZONTAL, NULL);
	print_totals  = (Panel_item)xv_create(print_panel, PANEL_TEXT,
		        PANEL_LAYOUT, PANEL_HORIZONTAL,
		        PANEL_VALUE_DISPLAY_LENGTH, 5,
		        PANEL_VALUE_STORED_LENGTH, 5,
		        PANEL_READ_ONLY, TRUE,
		        PANEL_LABEL_STRING, PRINTTOTALS,
			XV_HELP_DATA,		PRINTWIN_TOTAL_PAGES_HELP,
		        NULL);

	// blank line, is under vertically from previous two widgets
	xv_set(print_panel, PANEL_LAYOUT, PANEL_VERTICAL, NULL);
	print_separt  = (Panel_item)xv_create(print_panel, PANEL_TEXT,
		        PANEL_LAYOUT, PANEL_VERTICAL,
		        PANEL_VALUE_DISPLAY_LENGTH, 44,
		        PANEL_READ_ONLY, TRUE,
		        NULL);

	xv_set(print_panel, PANEL_LAYOUT, PANEL_VERTICAL, NULL);

	printdest = PRINTDEST;
	printer = gettext("Printer");
	file = gettext("File");
	print_dest    = (Panel_item)xv_create(print_panel, PANEL_CHOICE,
		        PANEL_LAYOUT, PANEL_HORIZONTAL,
		        PANEL_CHOICE_NROWS, 1,
		        PANEL_LABEL_STRING, (char *) printdest,
		 	PANEL_CHOICE_STRINGS,		
				(char *) printer,
				(char *) file,
				NULL,
			PANEL_CLIENT_DATA, (caddr_t)this,
		        PANEL_NOTIFY_PROC, PrintWhere,
			XV_HELP_DATA,		PRINTWIN_DESTINATION_HELP,
		        NULL);

	// move separator line up a smidgeon to center it vertically
	y  = (int) xv_get(print_separt, XV_Y);
	y -= (int) xv_get(print_panel, WIN_ROW_GAP) / 2;
	xv_set(print_separt, XV_Y, y, NULL);

// There is a two layer toggle involved from here on:, 3 items stacked
// vertically and 2 items stacked vertcially.  Both stacks start at the
// same (x,y).  Lay out the 3 stack set first, then base the 2 stack set
// on the first two items of the 3 stack set...  know what I mean Vern?

// layer 1 is dependent on layer 2 for its vertical positioning
	// layer 1 
	xv_set(print_panel, PANEL_LAYOUT, PANEL_VERTICAL, NULL);
	print_print = xv_create(print_panel, PANEL_CHOICE_STACK,
			PANEL_LAYOUT,		PANEL_HORIZONTAL,
			PANEL_CHOICE_NROWS,	1,
			PANEL_LABEL_STRING,	PRINTPRINT,
			XV_HELP_DATA,		PRINTWIN_PRINTER_NAME_HELP,
			NULL);
	

	// layer 1 
	xv_set(print_panel, PANEL_LAYOUT, PANEL_VERTICAL, NULL);
	print_order = xv_create(print_panel, PANEL_CHOICE,
			PANEL_LAYOUT,		PANEL_HORIZONTAL,
			PANEL_CHOICE_NROWS,	1,
			PANEL_LABEL_STRING,	PRINTORDER,
			PANEL_CHOICE_STRINGS,
				PRINTFIRST,
				PRINTLAST,
				NULL,
			XV_HELP_DATA,		PRINTWIN_PAGE_ORDER_HELP,
			NULL);

	// layer 2
	xv_set(print_panel, PANEL_LAYOUT, PANEL_VERTICAL, NULL);
	if ((path = getenv("HOME"))  ==  NULL)
		path = "/tmp";
	print_paths = xv_create(print_panel, PANEL_TEXT,
			PANEL_LAYOUT,		PANEL_HORIZONTAL,
			XV_X,			(int)xv_get(print_print, XV_X),
			XV_Y,			(int)xv_get(print_print, XV_Y),
			PANEL_VALUE_DISPLAY_LENGTH,	30,
			PANEL_VALUE_STORED_LENGTH,	80,
			PANEL_VALUE,		path,
			PANEL_READ_ONLY,	FALSE,
			PANEL_LABEL_STRING,	PRINTPATHS,
			XV_HELP_DATA,		PRINTWIN_PATHNAME_HELP,
			NULL);

	// layer 2
	xv_set(print_panel, PANEL_LAYOUT, PANEL_VERTICAL, NULL);
	print_files = xv_create(print_panel, PANEL_TEXT,
			XV_X,			(int)xv_get(print_order, XV_X),
			XV_Y,			(int)xv_get(print_order, XV_Y),
			PANEL_LAYOUT,		PANEL_HORIZONTAL,
			PANEL_VALUE_DISPLAY_LENGTH,	30,
			PANEL_VALUE_STORED_LENGTH,	80,
			PANEL_READ_ONLY,	FALSE,
			PANEL_LABEL_STRING,	PRINTFILES,
			XV_HELP_DATA,		PRINTWIN_FILENAME_HELP,
			NULL);
// end layers stuff

	/*
	 * Center all the printer/file widgets.
	 */
#define max(a,b)	((a) > (b) ? (a) : (b))
	x  =     (int) xv_get(print_dest,  PANEL_LABEL_WIDTH);
	x  = max((int) xv_get(print_paths, PANEL_LABEL_WIDTH), x);
	x  = max((int) xv_get(print_files, PANEL_LABEL_WIDTH), x);
	x  = max((int) xv_get(print_print, PANEL_LABEL_WIDTH), x);
	x  = max((int) xv_get(print_order, PANEL_LABEL_WIDTH), x);
	x += x_margin;

	xv_set(print_dest,  PANEL_VALUE_X, x, NULL);
	xv_set(print_paths, PANEL_VALUE_X, x, NULL);
	xv_set(print_files, PANEL_VALUE_X, x, NULL);
	xv_set(print_print, PANEL_VALUE_X, x, NULL);
	xv_set(print_order, PANEL_VALUE_X, x, NULL);

	label_y = (int) xv_get(print_print, PANEL_LABEL_Y);
	xv_set(print_paths, PANEL_LABEL_Y, label_y, NULL);
	label_y = (int) xv_get(print_order, PANEL_LABEL_Y);
	xv_set(print_files, PANEL_LABEL_Y, label_y, NULL);

	xv_set(print_paths, XV_SHOW, FALSE, NULL);
	xv_set(print_files, XV_SHOW, FALSE, NULL);
	xv_set(print_print, XV_SHOW, TRUE,  NULL);
	xv_set(print_order, XV_SHOW, TRUE,  NULL);

	// print button
	xv_set(print_panel, PANEL_LAYOUT, PANEL_VERTICAL, NULL);
	print_button  = (Panel_item)xv_create(print_panel, PANEL_BUTTON,
			XV_X, x_margin,
			PANEL_LAYOUT, PANEL_VERTICAL,
			PANEL_LABEL_STRING, PRINTBUTTON,
			PANEL_CLIENT_DATA, (caddr_t)this,
			PANEL_NOTIFY_PROC, PrintEvent,
			XV_HELP_DATA,		PRINTWIN_BUTTON_HELP,
			NULL);
	
	// set this first before computing width of panels for print button
	window_fit(print_panel);
	window_fit(print_frame);

	// find out where the print button should go and set it:
	xv_set(print_button,
	      XV_X, ((int)xv_get(print_panel, XV_WIDTH) -
		     (int)xv_get(print_button, XV_WIDTH)) >> 1,
	      NULL);

	// everything got inited okay
	is_inited = BOOL_TRUE;


	// create printer list
	if ((printlist = new PRINTLIST())  ==  NULL  ||
	     printlist->Init()  !=  STATUS_OK) {
		xv_set(print_print, PANEL_CHOICE_STRING, 0, "(No Printers)",0);
		return(STATUS_OK);
	}

	// Build a choice menu for the user
	for (int i = 0; i < printlist->NumPrinters(); i++) {
		xv_set(print_print,
			PANEL_CHOICE_STRING, i, (char *)printlist->MenuName(i),
			NULL);
	}

	xv_set(print_print,
			PANEL_DEFAULT_VALUE,	printlist->DefaultPrinter(),
			PANEL_VALUE,		printlist->DefaultPrinter(),
			NULL);


	return STATUS_OK;
	
} // PRINTWIN::Init    


/*======================================================================
 * How to tell if we should init things or not.
 */
BOOL PRINTWIN::IsInited()
{
	return is_inited;

} // PRINTWIN::IsInited


/*======================================================================
 * Show the FRAME_CMD popup
 */
void PRINTWIN::PrintDocument(STRING &docid)
{
	int NumEntries;

	// create an instance of a scrolling list

	if (DocChoice->SetDocument(docid) == STATUS_OK) {
		NumEntries = DocChoice->NumEntries();
		NumEntries = (NumEntries > 0) ? (NumEntries - 1) : (0);
		DocChoice->SetSelection(NumEntries);
		DocSelectEvent();
		xv_set(print_frame, XV_SHOW, TRUE, NULL);
	} else {
		// must be STATUS_FAILED
		// do the bad thing here;
	}		

} // PRINTWIN::PrintDocument


/*======================================================================
 * PrintWhere - PrintWhere - switch between file or printer output.
 * friend
 */
void PrintWhere(Panel_item choice, int choose_value, Event *)
{
	PRINTWIN *PrintWin = (PRINTWIN *)xv_get(choice, PANEL_CLIENT_DATA);
	assert(PrintWin != NULL);

	if (choose_value == OUT_PRINTER) {
		xv_set(PrintWin->print_paths, XV_SHOW, FALSE, NULL);
		xv_set(PrintWin->print_files, XV_SHOW, FALSE, NULL);

		xv_set(PrintWin->print_print, XV_SHOW, TRUE,  NULL);
		xv_set(PrintWin->print_order, XV_SHOW, TRUE,  NULL);
	} else {
	// must be OUT_FILE
		xv_set(PrintWin->print_print, XV_SHOW, FALSE, NULL);
		xv_set(PrintWin->print_order, XV_SHOW, FALSE, NULL);

		xv_set(PrintWin->print_paths, XV_SHOW, TRUE,  NULL);
		xv_set(PrintWin->print_files, XV_SHOW, TRUE,  NULL);
	} //if
	
} // PrintWhere


/*======================================================================
 * PrintEvent - neat trick for specifying the print method.
 * friend
 */
void PrintEvent(Panel_item button, Event *)
{
	PRINTWIN *PrintWin = (PRINTWIN *)xv_get(button, PANEL_CLIENT_DATA);

	assert(PrintWin != NULL);

	PrintWin->DoPrint();

} // PrintEvent


/*======================================================================
 * Pass info to viewprint utility to print the selection
 */
void PRINTWIN::DoPrint()
{
	STRING	printer;
	STRING	directory;		// value of "Path:" field
	STRING	file;			// value of "File:" field
	STRING	fullpath;		// directory + file
	STRING	copies;			// number of copies to print
	char	*argv[16];		// viewprint argument list
	int	argc=0;			// arg list count
	char	buf[99];
	int	total_pages;		// total pages to print
	OUTMODE	destination;		// printer or file	
	OUTORDER order;			// first page first or first page last
	int	newPid;			// used for new process fork
	BOOL	continue_print;
	STRING	yes_string ,
		no_string;


	/*
	 * If we're printing lots of pages,
	 * ask user to verify to prevent unnecessary tree wastage.
	 */
	DocSelectEvent();	// make sure #copies, total pages up to date

	total_pages = DocChoice->GetPageCount() *
		      (int) xv_get(print_copies, PANEL_VALUE);

	if (total_pages > 25) {
		yes_string = gettext("Yes");
		no_string = gettext("No");

		continue_print =
			prnotify->AlertPrompt((char *) yes_string ,
					      (char *) no_string ,
				gettext("Printing %d pages - continue?"),
				total_pages);

		if ( ! continue_print )
		{
			/*
			 * By setting button's PANEL_NOTIFY_STATUS to XV_ERROR,
			 * we prevent XView from taking down the print window
			 * so that the user can resolve the problem.
			 */
			(void) xv_set(print_button,
					PANEL_NOTIFY_STATUS,	XV_ERROR,
					NULL);

			prnotify->Warning(gettext("Print request cancelled"));
			return;
		}
	}


	/*
	 * Create argument list for print utility 'viewprint'.
	 * viewprint's command line looks like:
	 *	viewprint -a answerbook_id [-l language] -#ofCopies \
	 *		-PprinterName [-R] SectionToPrint
	 * or
	 *	viewprint -a answerbook_id [-l language] -#ofCopies \
	 *		-fFullPathName SectionToPrint
	 */


	/*
	 * The initial program name/cmd.
	 */
	argv[argc++] = PRINTCMD;


	/*
	 * AnswerBook id, language
	 */
	assert(answerbook != NULL);
	assert(answerbook->GetAnswerBookId() != NULL_STRING);
	argv[argc++] = "-a";
	argv[argc++] = answerbook->GetAnswerBookId();
	if (answerbook->GetPrimaryLanguage() != NULL_STRING) {
		argv[argc++] = "-l";
		argv[argc++] = answerbook->GetPrimaryLanguage();
	}


	/*
	 * Get #copies user wants to print.
	 */
	argv[argc++] = "-#";
	sprintf(buf, "%d", (int) xv_get(print_copies, PANEL_VALUE));
	copies = buf;
	argv[argc++] = copies;

	
	/*
	 * Print to printer or file?
	 */
	destination = (OUTMODE) xv_get(print_dest, PANEL_VALUE);
	if (destination == OUT_PRINTER) { // valid for printer and order

		/*
		 * Verify there are some printers.
		 */
		if (printlist == NULL  ||  printlist->NumPrinters() <= 0) {

			prnotify->Alert(gettext(
			   "No printers (contact your System Administrator)"));

			/*
			 * By setting button's PANEL_NOTIFY_STATUS to XV_ERROR,
			 * we prevent XView from taking down the print window
			 * so that the user can resolve the problem.
			 */
			(void) xv_set(print_button,
					PANEL_NOTIFY_STATUS,	XV_ERROR,
					NULL);
			return;
		}

		/*
		 * Send output to printer.
		 * Get printer choice, page order.
		 */
		argv[argc++] = "-P";

		int printer = (int) xv_get(print_print, PANEL_VALUE);
		argv[argc++] = printlist->LprName(printer);

		order = (OUTORDER) xv_get(print_order, PANEL_VALUE);
		if (order == PRINTLASTVAL)	// print last page first
			argv[argc++] = "-R";

	} else {

		/*
		 * Send output to file.
		 * Get path name.
		 */
		directory = (char *) xv_get(print_paths, PANEL_VALUE);
		file      = (char *) xv_get(print_files, PANEL_VALUE);

		/*
		 * Make sure directory is terminated by '/'.
		 */
		if (directory != NULL_STRING	&&
		    directory != ""	&&
		    ((char *)directory)[directory.Length()-1] != '/')
			directory += "/";
		fullpath = directory + file;
		ExpandTilde(fullpath);

		/*
		 * Verify output file is accessible.
		 */
		if (CheckDestFile(fullpath, prnotify)  !=  STATUS_OK) {

			/*
			 * By setting button's PANEL_NOTIFY_STATUS to XV_ERROR,
			 * we prevent XView from taking down the print window
			 * so that the user can resolve the problem.
			 */
			(void) xv_set(print_button,
					PANEL_NOTIFY_STATUS,	XV_ERROR,
					NULL);
			return;
		}


		argv[argc++] = "-f";
		argv[argc++] = fullpath;
	}


	/*
	 * Get document selection.
	 */
	argv[argc++] = DocChoice->GetDocument();

	
	/*
	 * Terminate arg list.
	 */
	argv[argc] = NULL;
	

	DbgMed("PRINTWIN::DoPrint: viewprint args:");
	for (argc = 0; argv[argc] != NULL; argc++)
		DbgMed(" " << argv[argc]);
	DbgMed(endl);


	/*
	 * Set the frame to busy, unset in wait3 routine.
	 */
	prnotify->Busy(gettext("Printing document . . ."));


	/*
	 * Invoke viewprint.
	 */
	switch (newPid = (int) fork()) {    	// on the block
	case -1:
		// had an error, scream
		prnotify->Done();
		prnotify->Alert(gettext("Unable to print document"));
		return;
	case 0:				// this is the child of the fork
		execvp(argv[0], argv);					
		// execlp never returns, so if we get here, SCREAM LOUD
		_exit(2);		// just to make sure it be dead
		break;
	default:
		(void)notify_set_wait3_func(
	            (Notify_client)this, (Notify_func)Wait3Handler, newPid);
		break;
	}

	// parent should return here...

} // PRINTWIN::DoPrint

#ifndef	SVR4
extern "C" {
	char	*sys_errlist[];
}
#endif	SVR4

STATUS
CheckDestFile(STRING &file, NOTIFY *notify)
{
	int		fd;


	/*
	 * Make sure file name is non-null.
	 */
	if (file == NULL_STRING  ||  file == "") {
		notify->Alert(gettext("Please specify the directory and file to which to print."));
		return(STATUS_FAILED);
	}


	/*
	 * Check access permissions.
	 */
	if ((fd = open(file, O_RDWR|O_CREAT, 0644))  <  0) {

		switch (errno) {

		case EISDIR:
			notify->Alert(gettext("\"%s\" is a directory.  Please specify the name of a file within that directory."),
				(char *)file);
			break;
		case ENOENT:
			notify->Alert(gettext("Non-existent directory path for %s.  Please verify that the directory exists, or specifiy another directory."),
				(char *)file);
			break;
		case EACCES:
			notify->Alert(gettext("Permission denied for file \"%s\".  Please check permissions or specify another destination."),
				(char *)file);
			break;
		default:
			notify->Alert(gettext("Unable to print to file \"%s\" because: %s."),
				(char *)file,
#ifdef	SVR4
				      strerror (errno));
#else	SVR4
				sys_errlist[errno]);
#endif	SVR4
			break;
		}

		return(STATUS_FAILED);
	}

	close(fd);
	return(STATUS_OK);
}

/*======================================================================
 * Wait3Handler - Handle the event; let the method do the work.
 */
Notify_value Wait3Handler(Notify_client myThis,
					int,
#ifdef	SVR4
					int *status,
#else	SVR4
					union wait *status,
#endif	SVR4
					struct rusage *stuff)
{
	PRINTWIN *PrintWin = (PRINTWIN *)myThis;
	PrintWin->DoPrintWait3Handler(status, stuff);

	return NOTIFY_DONE;

} // Wait3Handler


/*======================================================================
 * DoPrintWait3Handler - 
 */
#ifdef	SVR4
void PRINTWIN::DoPrintWait3Handler(int *status, struct rusage *)
#else	SVR4
void PRINTWIN::DoPrintWait3Handler(union wait *status, struct rusage *)
#endif	SVR4
{
	prnotify->Done();

	if (WIFEXITED(*status)  &&  WEXITSTATUS(*status) != 0) {
		DbgHigh("PRINTWIN::DoPrintWait3Handler::exit code = %d"
			<< (int)WEXITSTATUS(*status) << endl);
		prnotify->Alert(gettext("Unable to print document"));
	}

} // PRINTWIN::DoPrintWait3Handler

// Handle Doc Choice selection events.
//
void
PRINTWIN::DocChoiceEvent(WINLIST_EVENT event, WINLIST *winlist, caddr_t arg)
{
	PRINTWIN	*printwin = (PRINTWIN *)arg;

	assert(printwin != NULL  &&  printwin->IsInited());
	assert(winlist != NULL);
	DbgFunc("PRINTWIN::DocChoiceEvent: " << event << endl);


	switch (event) {

	case WINLIST_SELECT_EVENT:
		printwin->DocSelectEvent();
		break;
	case WINLIST_EXECUTE_EVENT:
		// ignore - we're not interested
		break;
	default:
		assert(0);
	}
}

/*======================================================================
 * DocSelectEvent - update 'total pages to print' field.
 */
void
PRINTWIN::DocSelectEvent()
{
	int	num_copies;
	int	min_copies, max_copies;
	char	total_buf[10];
	

	// Get number of copies user wants to print.
	// Make sure they're not exceeding the maximum number.
	//
	num_copies = (int) xv_get(print_copies, PANEL_VALUE);
	min_copies = (int) xv_get(print_copies, PANEL_MIN_VALUE);
	max_copies = (int) xv_get(print_copies, PANEL_MAX_VALUE);

	if (num_copies < min_copies)
		num_copies = min_copies;
	else if (num_copies > max_copies)
		num_copies = max_copies;

	xv_set(print_copies, PANEL_VALUE, num_copies, NULL);


	// Update the "Total Pages to Print" field.
	//
	sprintf(total_buf, "%d", num_copies * DocChoice->GetPageCount());
	xv_set(print_totals, PANEL_VALUE, total_buf, NULL);
}


/*======================================================================
 * CopyEvent - update the 'total pages to print' field
 */
Panel_setting
CopyEvent(Panel_item copies_widget, Event *event)
{
	PRINTWIN	*printwin;
	int		num_copies;
	int		min_copies, max_copies;
	char		total_buf[10];
	Panel_setting	setting;


	printwin = (PRINTWIN *) xv_get(copies_widget, PANEL_CLIENT_DATA);
	assert(printwin != NULL);
	assert(printwin->print_copies == copies_widget);


	// "Down" events appear to be extraneous, so we'll ignore them.
	//
	if (event_is_down(event))
		return(PANEL_INSERT);


	num_copies = (int) xv_get(copies_widget, PANEL_VALUE);
	min_copies = (int) xv_get(copies_widget, PANEL_MIN_VALUE);
	max_copies = (int) xv_get(copies_widget, PANEL_MAX_VALUE);


	if ( ! event_is_ascii(event)) {

		// User clicked increment/decrement button.
		//
		setting = PANEL_INSERT;

	} else if (num_copies >= min_copies  &&  num_copies <= max_copies) {

		// User typed an ascii digit, current value is within range.
		//
		setting = PANEL_INSERT;

	} else {

		// User typed an ascii digit, current value is out of range.
		// Adjust current value to within range, and throw away
		// the digit.
		//
		if (num_copies > max_copies)
			num_copies = max_copies;
		else
			num_copies = min_copies;
		xv_set(copies_widget,       PANEL_VALUE, num_copies, NULL);
		setting = PANEL_NONE;
	}


	// Update the "Total Pages to Print" field.
	//
	sprintf(total_buf, "%d",
		num_copies * printwin->DocChoice->GetPageCount());
	xv_set(printwin->print_totals, PANEL_VALUE, total_buf, NULL);

	return(setting);
}

/*
 * Do csh-style tilde expansion for path names:
 *	~/foobar	==>	$HOME/foobar
 *	~joe/foobar	==>	<Joe's $HOME>/foobar
 */
void
ExpandTilde(STRING &path)
{
	STRING		user;		// user name
	STRING		home;		// user's home directory
	STRING		rest_of_path;	// rest of path after tilde component
	struct passwd	*pw;		// user's password file entry
	char		*slash;


	DbgFunc("ExpandTilde: " << path << endl);


	/*
	 * Does path begin with a tilde?
	 */
	if (path == NULL_STRING  ||  ((char *)path)[0] != '~')
		return;


	/*
	 * Skip over tilde.
	 */
	user = (char *)path + 1;	// this makes a copy of 'path'


	/*
	 * The first tilde separates the user name from the
	 * rest of the path.
	 */
	if ((slash = strchr(user, '/'))  !=  NULL) {
		*slash = '\0';
		rest_of_path = slash + 1;
	}


	if (((char *)user)[0] == '\0') {
		/*
		 * Resolve "~".
		 */
		if ((home = getenv("HOME"))  ==  NULL_STRING)
			return;
	} else {
		/*
		 * Resolve "~joe".
		 */
		if ((pw = getpwnam(user))  ==  NULL)
			return;
		if ((home = pw->pw_dir)  ==  NULL_STRING)
			return;
	}


	path = home;
	if (slash)
		path += "/" + rest_of_path;

	DbgMed("ExpandTilde: expanded to " << path << endl);
}

PRINTLIST::PRINTLIST()
{
	num_printers = 0;
	default_printer = -1;
	lp_printer      = -1;
	env_printer     = -1;

	is_inited = BOOL_FALSE;
}

#ifdef 	SVR4 
STATUS
PRINTLIST::Init() 
{ 	
	DIR *dirp; 	
	struct dirent *dp;
	FILE	*ptr; 	
	char	buf[BUFSIZ]; 	
	char	*cmd =	"lpstat -d";
	char	*tmp;
	int	len;
	STRING	printer;
	
	DbgFunc("PRINTLIST::Init" << endl);


	if (IsInited()) 		
		return(STATUS_OK);

	env_printer_name = getenv ("PRINTER");
	// find the default printer name (if any)
	lp_printer_name = NULL;
	if ((ptr = popen(cmd, "r")) != NULL) 		
		if (fgets(buf, BUFSIZ, ptr) != NULL)	{
			// default printer name is 2 chars after the colon
			if ((tmp = strrchr (buf, ':')) != NULL)	{
				len = strlen (buf);
				// get rid of the '\n'
				buf [len - 1] = '\0';
				lp_printer_name = &tmp [2];
			}
		}
	

	// open directory /etc/lp/printers to read printers name from it 
	if ((dirp = opendir("/etc/lp/printers")) == NULL)
	{
		DbgFunc ("PRINTLIST::Init: /etc/lp/printers does not exist"
			 << endl);
		return (STATUS_FAILED);
	}

	// read printers names from /etc/lp/printers directory 
	for (dp = readdir(dirp); dp != NULL; dp = readdir(dirp))
	{
		// skip the . and .. directories 
		if ((strcmp(dp->d_name, ".")) != NULL && 
		    (strcmp(dp->d_name, "..") != NULL))
		{
			printer = dp->d_name;

			// check if this printer is $PRINTER or the
			// system default printer
			if (printer == env_printer_name)
				env_printer = num_printers;
			if (printer == lp_printer_name)
				lp_printer = num_printers;

			lpr_list[num_printers]  = printer;
			menu_list[num_printers] = printer;
			++num_printers;
		}
	}
	(void)closedir(dirp);

	if (env_printer >= 0)
		default_printer = env_printer;
	else if (lp_printer >= 0)
		default_printer = lp_printer;
	else
		default_printer = 0;

	DbgMed("PRINTLIST::Init: "
		<< NumPrinters() << " printers"
		<< ", default is " << MenuName(DefaultPrinter())
		<< endl);

	is_inited = BOOL_TRUE;

	return(NumPrinters() > 0 ? STATUS_OK : STATUS_FAILED);

}
#else	SVR4	
STATUS
PRINTLIST::Init()
{
	FILE	*pfp;		// file handle for /etc/printcap
	char	namebuf[200];
	char	*colon;


	DbgFunc("PRINTLIST::Init" << endl);


	if (IsInited())
		return(STATUS_OK);


	/*
	 * Open the printcap file.
	 */
	STRING	printcap;
#ifdef	HELIOS
	if ((printcap = getenv("PRINTCAP"))  ==  NULL_STRING)
		printcap = "/etc/printcap";
#else	HELIOS
	printcap = "/etc/printcap";
#endif	HELIOS
	if ((pfp = fopen(printcap, "r"))  ==  NULL) {
		DbgHigh("PRINTLIST::Init: can't open " << printcap << endl);
		return(STATUS_FAILED);
	}


	env_printer_name = getenv("PRINTER");
	lp_printer_name  = "lp";

	while (fgets(namebuf, sizeof(namebuf), pfp)) {
		if (*namebuf == '#' || isspace(*namebuf))
			continue;
		if ((colon = strchr(namebuf, ':'))  !=  NULL)
			*colon = '\0';
		AddPrinter(namebuf);
	}


	if (env_printer >= 0)
		default_printer = env_printer;
	else if (lp_printer >= 0)
		default_printer = lp_printer;
	else
		default_printer = 0;


	DbgMed("PRINTLIST::Init: "
		<< NumPrinters() << " printers"
		<< ", default is " << MenuName(DefaultPrinter())
		<< endl);


	is_inited = BOOL_TRUE;

	return(NumPrinters() > 0 ? STATUS_OK : STATUS_FAILED);
}

/*
 * Add a printer to the printer list.
 * Extract the appropriate name(s) from 'namebuf'.
 * Watch for printers named "lp", or whose names match $PRINTER.
 */
void
PRINTLIST::AddPrinter(char *namebuf)
{
	char	names[5][50];
	char	lprbuf[100], menubuf[100];
	int	i, n;


	DbgFunc("PRINTLIST::AddPrinter: " << namebuf << endl);


	if (NumPrinters() > MAXPRINTERS)
		return;


	/*
	 * The printcap name field consists of one or more
	 * names separated by '|'.
	 */
	n = sscanf(namebuf, "%[^|]|%[^|]|%[^|]|%[^|]|%[^|]",
			names[0], names[1], names[2], names[3], names[4]);

	if (n < 1) {
		DbgHigh("PRINTLIST::AddPrinter: reject: " << namebuf << endl);
		return;
	}


	/*
	 * Check if this is the $PRINTER printer or "lp".
	 */
	for (i = 0; i < n; i++) {
		if (names[i] == env_printer_name)
			env_printer = num_printers;
		if (names[i] == lp_printer_name)
			lp_printer = num_printers;
	}


	/*
	 * This is kinda sneaky.
	 * The printcap(5) man page describes a convention for the use of
	 * the "name" field for a printcap entry:
	 *	"The first name is conventionally a number.  The second name
	 *	 given is the most common abbreviation for the printer, and
	 *	 the last name given should be a long name fully identifying
	 *	 the printer.  The second name should contain not blanks;
	 *	 the last name may well contain blanks for readability."
	 * Well, that's all fine and good, but most sys admins have never
	 * studied this man page.  So we try to be flexible.
	 * Probably the most important thing is not to use the last name
	 * as the one passed to lpr.  This name could have spaces in it,
	 * which would probably confuse 'lpr' (see bugs #1051842, #1055356).
	 */
	switch (n) {
	case 1:
		sprintf(lprbuf,  "%s", names[0]);
		sprintf(menubuf, "%s", names[0]);
		break;
	case 2:
		sprintf(lprbuf,  "%s", names[0]);
		sprintf(menubuf, "%s (%s)", names[0], names[1]);
		break;
	case 3:
	default:
		sprintf(lprbuf,  "%s", names[1]);
		sprintf(menubuf, "%s (%s)", names[1], names[n-1]);
		break;
	}


	DbgMed("PRINTLIST::AddPrinter:"
		<< " lpr="  << lprbuf
		<< " menu=" << menubuf
		<< endl);

	lpr_list[num_printers]  = lprbuf;
	menu_list[num_printers] = menubuf;

	++num_printers;
}
#endif	SVR4



