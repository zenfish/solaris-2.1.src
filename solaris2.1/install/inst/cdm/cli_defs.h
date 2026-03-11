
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
 *	Program return code definitions.
 */
#define RC_DONE		0
#define RC_DEAD		1
#define RC_SIG		2

/*
 *	Function return definitions.
 */
#define RC_QUIT		-1
#define	RC_FAIL		0
#define RC_OK		1

#define TRUE	1
#define FALSE	0

/*
 * Tags identifying different menu's used in this program.
 */
#define TEXTLIST 	1
#define PRINTTEXT	2
#define PRINT_1_TEXT	3
#define RUNLIST 	4
#define INSTLIST 	5
#define SELECTAPPS 	6
#define SELECTCATS 	7
#define MAIN_MENU 	8
#define LISTAPPS	9
#define LISTCATS	10

/*
 * Define some sizes
 */
#define MAX_CUR_APP_SIZ 128		/* Max strlen of app name. */
#define MAX_CUR_CAT_SIZ 128		/* Max strlen of cat name. */

#define SMALL_MENU_SIZ 	50		/* Number of items on a menu list.  */

#define MAX_APPS 	1024		/* Max num of apps within a category. */
#define MAX_CATS 	1024		/* Max number of categories. */
#define MAX_OS_TYPES 	100		/* Max number of OS types. */

#define DEF_SCREEN_HT 	24		/* Number of lines for small screen. */
#define SCREEN_WDTH 	80		/* Screen line width. */

#define LINE_SIZ 	128		/* Character buffer sizes. */
#define MENU_SIZ 	1024
#define COMMAND_SIZ 	512
#define MAX_IN_CHAR 	1024
#define MAX_VAR_ARGS	5		/* Number of var args allowed  */
					/* in function error_msg().    */
#define TEXT_FILE "cdm.text"

#define PS_PRINT_COMMAND "lpr "
