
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
 * instb_strings.h
 *
 * String definitions
 */

#define TOOL_TITLE	"CDmanager"
/* Menu item strings */
#define CURAPP_PROP	"Current Application..."
#define GENAPP_PROP	"General..."
#define CNVSAPP_PROP	"Properties..."

/* INSTALLATION WINDOW STRINGS */
#define INSTALLATION_SESSION_TITLE	"APPLICATION INSTALLATION"
#define INSTALLATION_SESSION_ICON_LABEL	"INSTALL"
#define LASTSTRING	""

/* Information related to CAD display message */
#define DEFAULTCADSTRING	"CURRENT DIRECTORY: "

/* For displaying the current category message */
#define DEFAULTCURCATMSG	"CURRENT CATEGORY:  "

/* For displaying number of applications */
#define DEFAULTAPPMSG	"APPLICATIONS:"

/* Name of the application menu */
#define APP_MENU_TITLE	"APPLICATION OPTIONS"

/* Current Application Properties Window  Messages */
#define CURAPP_PROP_TITLE	"APPLICATION PROPERTIES"
#define DEMO_TEXT	"DEMO:"
#define OS_TEXT		"OS REQUIRED:"
#define ARCH_TEXT	"ARCHITECTURE:"
#define CO_TEXT		"COMPANY:"
#define VERSION_TEXT	"VERSION:"
#define NAME_TEXT	"NAME:"

/* Name of Text popup window */
#define APPLICATION_TEXT	"APPLICATION TEXT"

/* General Properties Window Messages */

#define GENPROP_TITLE	"CDmanager PROPERTIES"

#define TEXT_ITEM	"Read About"

#define RUN_ITEM	"Run"

#define INSTALL_ITEM	"Install"

#define CAT_POPUP_TITLE	"Select Application Categories"

#define CATEGORY_ITEM	"Categories:"

#define APPLY_BT	"Apply"

#define PRINT_BT	"Print"

#define OPTIONS_BT	"Options"
#define PROP_BT		"Properties"

#define CATEGORY_BT	"Categories..."

#define GOTO_BT		"Goto"

#define DIRECTORY_FIELD	"Directory:"


/* Error message strings */

#define INSTB_NOERROR		""	/* Clear error from footer */
#define INSTB_BAD_ICON_FILE	"BAD_ICON_FILE"
#define INSTB_INVALID_DIR	"Invalid Directory"
#define INSTB_NOPOSTSCRIPT	"Can't Access Postscript Viewer"
#define INSTB_SHELLTOOL_ERR	"Can't Access Shelltool"
#define INSTB_FILE_ERROR	"Can't Access File"
#define INSTB_BAD_RD_TOOL	"Can't Access Rolling Demo Tool"
#define INSTB_NOAPPSPACE	"Can't Add More Applications"
#define INSTB_INTERNAL_ERROR	"INTERNAL ERROR"
#define INSTB_APP_IN_CATS	"Application In Too Many Categories"
#define INSTB_NOCATSPACE	"Can't Add More Categories"
#define INSTB_ACCESS_DIR	"Can't Access Directory"
#define INSTB_CHANGE_DIR	"Can't Change Directory"
#define MSG1			"USAGE: cdmanager [-d directory]"
#define INSTB_NO_OPENWINDOWS	"Cannot Execute Tool - Not Running Openwindows. DISPLAY Variable Not Set\n"
#define INSTB_TOO_MANY_APPS	"Too Many Applications in Category - Not All Will Be Displayed"

#define INSTB_INIT_DIR_INVALID	"Cannot change to directory as requested. Attempting to use Current Working Directory"

#define INSTB_CWD_INVALID	"Cannot use CWD for initial directory. Exiting"
#define INSTB_PRINT_ERROR	"Cannot Print File"
#define	INSTB_SEQ_INST		"Another Installation Is Already In Progress"


/* FOOTER STRINGS to INDICATE OTHER PROCESSES BEING STARTED */

#define INSTB_POSTSCRIPT_DISPLAY	"Displaying Postscript text..."
#define INSTB_DEMO_DISPLAY	"Starting demo..."
#define INSTB_APP_DISPLAY	"Starting application..."
#define INSTB_INST_DISPLAY	"Starting installation..."

#define INITIALIZE_START	"Initializing"
#define INITIALIZE_DONE		"Done"

#define INSTB_COPYRIGHT		"Copyright (c) 1991, Sun Microsystems, Inc."
