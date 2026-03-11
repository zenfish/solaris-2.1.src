#ifndef	_PRINTWIN_H
#define	_PRINTWIN_H
#ident "@(#)printwin.h	1.20 10 Sep 1991 Copyright 1989, 1990 Sun Microsystems, Inc."

#include "common.h"
#include "xview.h"
#include "doclist.h"

#include <string.h>
#include <search.h>
#include <xview/notify.h>
#include <sys/wait.h>
#include <sys/time.h>
#include <sys/resource.h>


/*
 * Forward class references.
 */
class	NOTIFY;


#define PRINTFRAME     gettext("Print")
#define PRINTCHOICES   gettext("Print Choices:")
#define PRINTCOPY      gettext("Copies:")
#define PRINTTOTALS    gettext("Total pages to print:")
#define PRINTDEST      gettext("Destination:")

#define PRINTPRINT     gettext("Printer:")
#define PRINTORDER     gettext("Print Order:")
#define PRINTFIRST     gettext("First Page First")
#define PRINTFIRSTVAL  0
#define PRINTLAST      gettext("Last Page First")
#define PRINTLASTVAL   1

#define PRINTPATHS     gettext("Directory:")
#define PRINTFILES     gettext("File:")

#define PRINTBUTTON    gettext("Print")

#define PRINTCMD       gettext("viewprint")

#define NOPRINTERSTR	gettext("no printers found")


typedef enum {
	OUT_PRINTER=0,
	OUT_FILE=1
} OUTMODE;


typedef enum {
	ORDER_FIRST=0,
	ORDER_LAST=1
} OUTORDER;


#ifdef SVR4
Notify_value Wait3Handler(Notify_client, int, int *, struct rusage *);
#else
Notify_value Wait3Handler(Notify_client, int, union wait *, struct rusage *);
#endif

class	PRINTLIST;	// forward reference

/*
 * PRINTWIN - Navigator printing window object.
 *
 * PRINTWIN displays the printing command window,
 * manages the printing dialog, and initiates the actual printing operation.
 */
class	PRINTWIN {

    private:
//        int x;
	BOOL is_inited;

	Frame print_frame;
	Panel print_panel;

//	Panel_item print_choices;		// visible panel items
	DOCLIST *DocChoice;

	Panel_item print_copies;
	Panel_item print_totals;
	Panel_item print_separt;
	
	Xv_opaque glyph_printer_srvr;		// "where to" pix
	Xv_opaque glyph_file_srvr;

	Panel_item print_dest;			// layer 1
	Panel_item print_print;
	Panel_item print_order;
	
	Panel_item print_msg;			// layer 2
	Panel_item print_paths;
	Panel_item print_files;

	Panel_item print_button;

	PRINTLIST	*printlist;		// list of printers 
	NOTIFY	*prnotify;			// error message handler

	// Handle Doc Choice selection events.
	//
	static void	DocChoiceEvent(WINLIST_EVENT event, WINLIST *winlist,
							caddr_t arg);
	

    public:

	/*
	 * PRINTWIN constructor only initializes instance variables.
	 * Does not actually create XView widgets - this is done in 'Init()'.
	 */
	PRINTWIN();
	~PRINTWIN();

	/*
	 * Create XView widgets to implement printing command window.
	 * XV_SHOW is false initially.
	 */
	STATUS	Init(Xv_opaque parent);

	/*
	 * How to tell if we should init things or not.
	 */
	BOOL	IsInited();

	/*
	 * Print document referenced by 'docid'.
	 * Display print command window if it's not already.
	 * Initialize 'Print Choices' scrolling list.
	 */
	void	PrintDocument(STRING &docid);

	/*
	 * PrintEvent - neat trick for specifying the print method.
	 */
	friend void	PrintEvent(Panel_item, Event *);

	/*
	 * CopyEvent - update the 'total pages to print' field
	 */
	friend Panel_setting	CopyEvent(Panel_item, Event *);

	/*
	 * PrintWhere - switch between file or printer output
	 */
	friend void	PrintWhere(Panel_item, int, Event *);

	/*
	 * DoPrint - Print the selected item
	 */
	void	DoPrint();

	/*
	 * DoPrintWait3Handler - Handle the Wait3 event after printing
	 */
#ifdef	SVR4
	void 	DoPrintWait3Handler(int *, struct rusage *);
#else	SVR4
	void 	DoPrintWait3Handler(union wait *, struct rusage *);
#endif	SVR4
	/*
	 * DocSelectEvent - update 'total pages to print' field.
	 */
	void 	DocSelectEvent();

};

#endif	_PRINTWIN_H
