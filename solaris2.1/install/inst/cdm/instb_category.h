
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

/*
 * instb_category.h
 * This header file is used to define the structures
 * and constants used in manipulating categories within the install browser.
 */

/* The increment in which new CATEGORY_INFO structures are added */
#define CAT_INCR	10

/*
 * One such structure is kept per category
 * An array of structures must be kept, and they must be alphabetized
 * So a linked list won't work too well here
 */
struct category_info {
	char 		name[MAX_CATEGORY_CHAR + 1];
	APP_INDEX	app;		/*
					 * index to first application in
					 * category
					 */
	CAT_INDEX	next;		/* Forward pointer to next category */
	CAT_INDEX	prev;		/* backward pointer to previous cat */
	short		maxlen;		/* Maximum length of app name */
	short		numapps;	/* Number of apps in category */
	
	
};
typedef struct category_info	CATEGORY_INFO;

