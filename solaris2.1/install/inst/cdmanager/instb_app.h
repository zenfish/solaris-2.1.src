
/*      Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
        Sun considers its source code as an unpublished, proprietary
        trade secret, and it is available only under strict license
        provisions.  This copyright notice is placed here only to protect
        Sun in the event the source is deemed a published work.  Dissassembly,
        decompilation, or other means of reducing the object code to human
        readable form is prohibited by the license agreement under which
        this code is provided to the user or company in possession of this
        copy.

        RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the 
        Government is subject to restrictions as set forth in subparagraph 
        (c)(1)(ii) of the Rights in Technical Data and Computer Software 
        clause at DFARS 52.227-7013 and in similar clauses in the FAR and 
        NASA FAR Supplement.
 */

#ifdef XVIEW
#include <X11/X.h>
#include <xview/svrimage.h>
#endif
/*
 * instb_appl.h
 * This header file is used to define the structures
 * and constants used in manipulating applications within the install browser.
 */

/* The maximum number of categories an application can be listed in */
#define MAX_CATS_PERAPPL	21

/* The increment  in which new APP_INFO structures will be added */
#define APP_INCR		10


#define MAXENTS			3	/* Max number of text,
					 * install, or executable entries
					 * per appl
					 */
#define MAXCOLORMAPSIZE         255

/*
 * Structure pointing to the next and previous applications
 * in a linked list for a particular category.
 * We keep the category index here to allow a particular application to belong
 * to more than one category
 */
struct app_ptr {
	CAT_INDEX	cat_index;	/*
					 * Index of category corresponding to
					 * this list of applications
					 */
	APP_INDEX	next;	   /* Index of next application on this list */
	APP_INDEX	prev;	   /* Index of previous application in list */
};
typedef struct app_ptr	APP_PTR;


/* One structure of this type is kept for each application */
struct app_info {
	char	dirname[MAXPATHLEN + 1];  /*
					   * The directory name where the
					   * application is located
					   */
	/* The actual name of the application */
	char 		name[MAXCHAR + 1];
#ifdef XVIEW
	Server_image	simage;
	Drawable	xid_simage;
#endif XVIEW
	APP_PTR		catlist[MAX_CATS_PERAPPL];
	APP_INDEX 	uselist;
	char		icon[MAXPATHLEN + 1];
	char		icontype;
	short		width;
};
typedef struct app_info	APP_INFO;



/*
 * This structure lists the names of files within the text directory
 * to be displayed as text
 */
struct textentry {
	char name[MAXPATHLEN + 1];		/* Where is this defined */
	char menuname[MENUNAMELENGTH + 1];	/* Name to be displayed */
	char type;			/* Indicates postscript or normal */
};
typedef struct textentry	TEXTENTRY;

/*
 * This structure lists the names of files within the install directory
 * to be used as installation scripts
 */
struct installentry {
	char name[MAXPATHLEN + 1];		/* Where is this defined */
	char menuname[MENUNAMELENGTH + 1];	/* Name to be displayed */
	char useshelltool;				/*
						 * Identifies whether this
						 * installation script
						 * requires a shelltool or
						 * not
						 */
};
typedef struct installentry	INSTALLENTRY;

/*
 * This structure lists the paths of files that are executable
 */
struct runentry {
	char rollingdemo;		/*
					 * Identifies if this file is to be
					 * used for a rolling demo
					 */
	char name[MAXPATHLEN + 1];		/* Where is this defined */
	char menuname[MENUNAMELENGTH + 1];	/* Name to be displayed */
	char commandargs[COMMANDARGLEN + 1];
};
typedef struct runentry	RUNENTRY;


/* The number of each type of file that an application can have */

#define NUMRUN		10
#define NUMINSTALL	20
#define NUMTEXT		20

/*
 * The following structure will be kept for the current application only.
 * It will therefore be necessary to update it each time the user SELECTS
 * a new application
 * This will necessitate reading the information file
 */
struct curapp {
	char		select;	/*
				 * Indicates whether the current applicatio
				 * listed is currently selected.
				 */
	APP_INDEX	index;	/* Index into the application list */
	RUNENTRY	runlist[NUMRUN];
	INSTALLENTRY	instlist[NUMINSTALL];
	TEXTENTRY	textlist[NUMTEXT];
	char		version[MAX_VS_CHAR + 1];
	char		company[MAX_CO_CHAR + 1];
	char		osrequired[MAX_OS_CHAR + 1];
	char		arch;
	char		curtext;	/* Current text file */
	short		row;	/* row position of current application */
	short		col;	/* column position of current application */
};
typedef struct curapp	CURAPP;
