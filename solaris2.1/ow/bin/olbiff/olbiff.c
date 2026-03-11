#ident "@(#)olbiff.c	1.6 92/01/15"
/*
 *      Copyright (C) 1990, 1991 Sun Microsystems, Inc
 *                 All rights reserved.
 *       Notice of copyright on this source code 
 *       product does not indicate publication. 
 *
 * RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by 
 * the U.S. Government is subject to restrictions as set forth 
 * in subparagraph (c)(1)(ii) of the Rights in Technical Data
 * and Computer Software Clause at DFARS 252.227-7013 (Oct. 1988) 
 * and FAR 52.227-19 (c) (June 1987).
 * 
 *   Sun Microsystems, Inc., 2550 Garcia Avenue,
 *   Mountain View, California 94043.
 */ 
/*
 *  Name:        olbiff
 *
 *  Module description:
 *
 *      olbiff is an OLIT program which monitors the system for any new mail
 *	messages. When a new mail message arrives, olbiff will display the
 *	author and subject as a listbox item inside a popup notice widget.
 *	There is also an acknowledge button which can be used to dismiss the
 *	popup and clear the listbox.
 *	This program conforms to the OPENLOOK specification.
 *
 *  Author:     John S. Cooper          Sun Microsystems Inc.
 *
 *  Date:       March 8th 1991
 */

#include <X11/Xlib.h>
#include <X11/Intrinsic.h>
#include <X11/StringDefs.h>
#include <Xol/OpenLook.h>
#include <Xol/ControlAre.h>
#include <Xol/OblongButt.h>
#include <Xol/Notice.h>
#include <Xol/ScrollingL.h>
#include <stdio.h>
#include <stdlib.h>
#ifdef SYSV
#include <string.h>
#else
#include <strings.h>
#endif
#include <unistd.h>
#include <pwd.h>
#include <sys/stat.h>

#define BUFSIZE	1000
#define NUMITEMS 20

static void getMailFile(), timer(), popup(), createPopup(), noticeCB();
static void addListItem(), getFromAndSubject(), error(), usage();
static void (*deleteFunc)();
static void (*touchFunc)();
static void (*viewFunc)();
static OlListToken (*addFunc)();
static Boolean checkNewMail();
static String *findWhoFrom();

Widget toplevel, emanate, noticeShell, noticeText, scrollingList;
unsigned long fileSize = 0;
OlListItem *items;
OlListToken *tokens;
int num_items;
int cur_item = 0;


typedef struct {
	String mail_file;
	int interval;
	int show;
	int subject_len;
	int from_len;
	Boolean bell;
	Boolean center;
	Boolean help;
	Boolean history;
} ApplicationData, *ApplicationDataPtr;

static XrmOptionDescRec options[] = {
	{ "-file",	".mailFile",	XrmoptionSepArg,	NULL },
	{ "-interval",	".interval",	XrmoptionSepArg,	NULL },
	{ "-show",	".show",	XrmoptionSepArg,	NULL },
	{ "-sl",	".subjectLen",	XrmoptionSepArg,	NULL },
	{ "-fl",	".fromLen",	XrmoptionSepArg,	NULL },
	{ "-bell",	".bell",	XrmoptionNoArg,		"true" },
	{ "-center",	".center",	XrmoptionNoArg,		"true" },
	{ "-help",	".help",	XrmoptionNoArg,		"true" },
	{ "-history",	".history",	XrmoptionNoArg,		"true" }
};

#define offset(F)	XtOffsetOf(ApplicationData, F)
static XtResource resources[] = {
	{ "mailFile", "MailFile", XtRString, sizeof(String),
	  offset(mail_file), XtRString, (XtPointer)NULL },
	{ "interval", "Interval", XtRInt, sizeof(int),
	  offset(interval), XtRImmediate, (XtPointer) 30},
	{ "show", "Show", XtRInt, sizeof(int),
	  offset(show), XtRImmediate, (XtPointer) 3},
	{ "subjectLen", "SubjectLen", XtRInt, sizeof(int),
	  offset(subject_len), XtRImmediate, (XtPointer) 40},
	{ "fromLen", "FromLen", XtRInt, sizeof(int),
	  offset(from_len), XtRImmediate, (XtPointer) 40},
	{ "bell", "Bell", XtRBoolean, sizeof(Boolean),
	  offset(bell), XtRImmediate, (XtPointer) False},
	{ "center", "Center", XtRBoolean, sizeof(Boolean),
	  offset(center), XtRImmediate, (XtPointer) False},
	{ "help", "Help", XtRBoolean, sizeof(Boolean),
	  offset(help), XtRImmediate, (XtPointer) False},
	{ "history", "History", XtRBoolean, sizeof(Boolean),
	  offset(history), XtRImmediate, (XtPointer) False}
};
#undef offset

ApplicationData app_data;


main(argc,argv)
int argc;
char **argv;
{

	toplevel = OlInitialize("toplevel", "Olbiff", options,
					XtNumber(options), &argc, argv);

	XtGetApplicationResources(toplevel, &app_data, resources,
				  XtNumber(resources), NULL, 0);

	if (app_data.help || argc > 1) {
	    usage();
	    exit(0);
	}

	getMailFile();

	if (!app_data.center) {
	    Arg args[2];
	    Cardinal ac = 0;

	    XtSetArg(args[ac], XtNwidth, (XtArgVal) 1);			++ac;
	    XtSetArg(args[ac], XtNheight, (XtArgVal) 1);		++ac;
	    emanate = XtCreateManagedWidget("emanate", widgetClass,
						toplevel, args, ac);

	    XtSetMappedWhenManaged(toplevel, False);
	    XtRealizeWidget(toplevel);
	}

        num_items = NUMITEMS;
        items = (OlListItem *) XtMalloc(sizeof(OlListItem) * num_items);
        tokens = (OlListToken *) XtMalloc(sizeof(OlListToken) * num_items);

	XtAddTimeOut(0, timer, (XtPointer)NULL);

	XtMainLoop();
}


static void
getMailFile()
{
	struct passwd *pw;
	extern struct passwd *getpwuid();
	struct stat status;
	char buffer[BUFSIZE];

	if (app_data.mail_file == NULL) {
	    pw = getpwuid(getuid());
	    if (pw == NULL) {
		if ((app_data.mail_file = getenv("MAIL")) == NULL)
		    error("Couldn't find MAIL directory\n\
    Try olbiff -file <mail_file>");
	    }
	    else {
#ifdef SYSV
	        (void) sprintf(buffer, "/var/mail/%s", pw->pw_name);
#else
	        (void) sprintf(buffer, "/usr/spool/mail/%s", pw->pw_name);
#endif /* SYSV */
	        app_data.mail_file = XtNewString(buffer);
	    }
	}

	if (access(app_data.mail_file, R_OK) != 0 ||
		stat(app_data.mail_file, &status) != 0) {
	    error("Couldn't stat mail_file");
	}
}

static void
timer(client_data, id)
XtPointer client_data;
XtIntervalId *id;
{
	if (!checkNewMail()) {
	    XtAddTimeOut(app_data.interval * 1000, timer, (XtPointer)NULL);
	}
}

static Boolean
checkNewMail()
{

	struct stat status;

	if (access(app_data.mail_file, R_OK) != 0 ||
		stat(app_data.mail_file, &status) != 0) {
	    error("checkNewMail - Can't access or stat mail_file");
	}

	if (status.st_size == fileSize ||
			(status.st_size == 0 && app_data.history))
	return False;

	if (status.st_size == 0 && noticeShell && XtIsRealized(noticeShell)) {
	    XtPopdown(noticeShell);
	    return False;
	}

	popup(findWhoFrom());
	fileSize = status.st_size;
	return True;
}

static String *
findWhoFrom()
{
	char buffer[BUFSIZE];
	char **string_list, **next_slot;
	static char previousTag[BUFSIZE] = { '\0' };
	FILE *mail = fopen(app_data.mail_file, "r");
	int num_msgs;
	int num_slots;
	static int count = 0;

	++count;
	if (mail == NULL) {
	    error("unknown mail sender");
	}

	fgets(buffer, BUFSIZE, mail);
	if (strcmp(buffer, previousTag) == 0) {
#ifdef DEBUG
	    printf("Assuming mail file has grown!\n");
#endif
	}
	else {
#ifdef DEBUG
	    printf("Ahh - assuming inc + NEW mail!\n");
	    printf("...resetting fileSize to 0\n");
#endif
	    strcpy(previousTag, buffer);
#ifdef DEBUG
	    printf("previousTag: %s\n", previousTag);
#endif
            /* If history not wanted, clear any existing listbox items */
            if (!app_data.history) {
	        noticeCB(NULL, NULL, NULL);
            }
	    fileSize = 0;	/* mail is different, so rescan from start */
	}

	if (fseek(mail, fileSize, 0) == -1) {
	    fclose(mail);
	    error("fseek failed");
	}

	num_msgs = 0;
	num_slots = 5;

	string_list = (char **) XtMalloc(sizeof(char *) * num_slots);
	next_slot = string_list;

#ifdef DEBUG
	printf("fileSize is %d\n", fileSize);
#endif
	while (fgets(buffer, BUFSIZE, mail) != NULL) {
#ifdef DEBUG
	    printf("%s\n", buffer);
#endif
	    if (strncmp(buffer, "From ", strlen("From ")) == 0) {
		getFromAndSubject(buffer, mail, next_slot++);
		++num_msgs;
#ifdef DEBUG
		printf("num_msgs is %d\n", num_msgs);
#endif
		if (num_msgs == num_slots) {
		    string_list = (char **) XtRealloc((char *)string_list,
					sizeof(char *) * num_slots * 2);
		    next_slot = string_list + num_slots;
		    num_slots *= 2;
		}
	    }
	}
#ifdef DEBUG
	fflush(stdout);
#endif
	if (num_msgs == 0) {
	    error("No messages found in findWhoFrom()");
	}

	*next_slot = NULL;
	fclose(mail);
	return (string_list);
}

static void
getFromAndSubject(buffer, mail, msg)
char buffer[];
FILE *mail;
char **msg;
{
    char from[BUFSIZE];
    char subject[BUFSIZE];
    Boolean gotFromLine = False;
    short fromLen = strlen("From: ");
    short subjectLen = strlen("Subject: ");

    subject[0] = '\0';

    for (;;) {
	if (fgets(buffer, BUFSIZE, mail) == NULL) {
	    fclose(mail);
	    error("couldn't find a From line");
	}

	if (buffer[0] == '\n')
	    break;
	
	if (strncmp(buffer, "From: ", fromLen) == 0) {
                buffer[strlen(buffer) - 1] = '\0';      /* Replace \n */
                if ((int)(strlen(buffer) - fromLen) > app_data.from_len)
                    buffer[fromLen + app_data.from_len] = '\0';
                (void) sprintf(from, "%s", &buffer[fromLen]);

		gotFromLine = True;	/* set flag to say we're 'OK' */
	}
	else if (strncmp(buffer, "Subject: ", subjectLen) == 0) {
            buffer[strlen(buffer) - 1] = '\0';
            if ((int)(strlen(buffer) - subjectLen) > app_data.subject_len)
                buffer[subjectLen + app_data.subject_len] = '\0';
            (void) sprintf(subject, " :  %s", &buffer[subjectLen]);
        }
    }

    if (!gotFromLine) {
        fclose(mail);
        error(stderr, "Couldn't get \"From: \" line before \\n");
    }
    *msg = XtMalloc(strlen(from) + strlen(subject) + 1);
    strcpy((char *)*msg, from);
    strcat((char *)*msg, subject);
}


static void
popup(string_list)
String *string_list;
{
    Arg args[10];
    Cardinal ac = 0;
    String *current_ptr = string_list;

    if (noticeShell == NULL) createPopup();

    while (*current_ptr)
        addListItem(*current_ptr++);
    XtFree((char *)string_list);
    XtAddTimeOut(app_data.interval * 1000, timer, (XtPointer)NULL);
    XtPopup(noticeShell, XtGrabNone);
}

static void
addListItem(string)
String string;
{

    items[cur_item].label_type = OL_STRING;
    items[cur_item].label = string;
    items[cur_item].mnemonic = '\0';
    items[cur_item].attr = 0;
    tokens[cur_item] = (*addFunc)(scrollingList, 0, 0, items[cur_item]);

    /* Make this latest addition visible */

    if (XtIsRealized(noticeShell)) {
        XRaiseWindow(XtDisplay(noticeShell), XtWindow(noticeShell));
        (*viewFunc)(scrollingList, tokens[cur_item]);
    }

    if (app_data.bell)
        XBell(XtDisplay(noticeShell), 0);

    ++cur_item;
    if (cur_item == num_items) {
	num_items *= 2;
	items = (OlListItem *) XtRealloc((char *)items,
					sizeof(OlListItem) * num_items);
	tokens = (OlListToken *) XtRealloc((char *)tokens,
					sizeof(OlListToken) * num_items);
#ifdef DEBUG
	printf("addListItem() - realloc'ing items & tokens\n");
#endif
    }
}

static void
createPopup()
{
    Widget noticeBox, widget;
    Arg args[5], noticeArgs[2];
    Cardinal ac;

    noticeShell = XtCreatePopupShell("noticeShell", noticeShellWidgetClass,
					app_data.center ? toplevel : emanate,
					NULL, 0);

    XtSetArg(noticeArgs[0], XtNtextArea, (XtArgVal)&noticeText);
    XtSetArg(noticeArgs[1], XtNcontrolArea, (XtArgVal)&noticeBox);
    XtGetValues(noticeShell, noticeArgs, XtNumber(noticeArgs));

    ac = 0;
    XtSetArg(args[ac], XtNstring, (XtArgVal)"New Mail");		++ac;
    XtSetValues(noticeText, args, ac);

    ac = 0;
    XtSetArg(args[ac], XtNviewHeight, (XtArgVal)app_data.show);		++ac;
    XtSetArg(args[ac], XtNtraversalOn, (XtArgVal)False);		++ac;
    scrollingList = XtCreateManagedWidget("list", scrollingListWidgetClass,
					  noticeBox, args, ac);

    ac = 0;
    XtSetArg(args[ac], XtNapplAddItem, (XtArgVal) &addFunc);		++ac;
    XtSetArg(args[ac], XtNapplDeleteItem, (XtArgVal) &deleteFunc);	++ac;
    XtSetArg(args[ac], XtNapplViewItem, (XtArgVal) &viewFunc);		++ac;
    XtSetArg(args[ac], XtNapplTouchItem, (XtArgVal) &touchFunc);	++ac;
    XtGetValues(scrollingList, args, ac);

    widget = XtCreateManagedWidget("Acknowledge", oblongButtonWidgetClass,
				noticeBox, NULL, 0);
    XtAddCallback(noticeShell, XtNpopdownCallback, noticeCB, NULL);
}

static void
noticeCB(w, client_data, call_data)
Widget w;
XtPointer client_data, call_data;
{
    int i;
    String string;

    for (i = 0; i < cur_item; i++) {
	string = (OlListItemPointer(tokens[i]))->label;
#ifdef TEMP
	(*touchFunc)(scrollingList, tokens[i]);
#endif
	(*deleteFunc)(scrollingList, tokens[i]);
	XtFree(string);
	/* XtFree((OlListItemPointer(tokens[i]))->label); */
    }
    cur_item = 0;
}

static void
error(msg)
String msg;
{
#define APP_PREFIX "Olbiff: "

    fprintf(stderr, "%s%s\n", APP_PREFIX, msg);
    exit(1);
}

static void
usage()
{
#ifdef __STDC__
#define P(STR) fprintf(stderr, #STR);
#else
#define P(STR) fprintf(stderr, "STR");
#endif /* __STDC__ */
    P(usage: olbiff [ -options ... ]\n)
    P(where options include:\n)
    P(\t-show n\t\tDisplay n lines in ListBox\n)
    P(\t-interval n\tCheck mail every n seconds\n)
    P(\t-fl n\t\tDisplay no more than n characters for name\n)
    P(\t-sl n\t\tDisplay no more than n characters in subject\n)
    P(\t-bell\t\tBeep the bell when each new message arrives\n)
    P(\t-help\t\tDisplay this help message\n)
    P(\t-center\t\tCenter the popup on the screen\n)
    P(\t-history\tMaintain the list of items beyond mail incs\n)
    P(\t\t\tuntil acknowledge button is pressed\n)
#undef P
}
