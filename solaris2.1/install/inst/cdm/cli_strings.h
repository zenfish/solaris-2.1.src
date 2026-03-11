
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
 * String defines using gettext() for internationalization. 
 */

#ifdef NONINTERACT

#define USAGE gettext("Usage: %s [-d directory] [-l] [-a application name]\n [-i install program]\n")

#else

#define USAGE gettext("Usage: %s [-d directory]\n")

#endif

/*
 *  These are the strings which will be displayed as choices for the main menu.
 *  These are loaded into the global Menu struct along
 *  with corresponding function addresses. This happens in function
 *  init_menu_struct() located in the cli_main module.
 */

#define END_OF_MENU 	""	/* Empty string does not need a translation */
#define SELECT_APP  	gettext("Select Application")
#define SHOW_APP    	gettext("Show Current Application")
#define LIST_APP    	gettext("List Applications")
#define SHOW_TEXT   	gettext("Display Application Text File")
#define PRINT_TEXT 	gettext("Print Application Text File")
#define EXEC_DEMO   	gettext("Execute Application Demo File")
#define INSTALL_APP 	gettext("Install Application" )
#define CHANGE_DIR  	gettext("Change Current Directory")
#define LIST_CAT    	gettext("List Categories")
#define SELECT_CAT  	gettext("Change Current Category")
#define SHOW_ENV    	gettext("Show Program Environment")


#define MAIN_MENU_BANNER   	gettext("\n----->>>>> CDM <<<<<-----\n\n")
#define AVAIL_TEXTS_BANNER 	gettext("\nText files available for display:\n\n")
#define AVAIL_PRINTS_BANNER	gettext("\nText files available for printing:\n\n")
#define AVAIL_DEMOS_BANNER 	gettext("\nDemo files available for this application:\n\n")
#define AVAIL_INSTS_BANNER 	gettext("\nInstallation files available for this application:\n\n")

#define APPS_AVAIL_BANNER 	gettext("Applications available:\n\n")
#define CATS_AVAIL_BANNER 	gettext("Categories available:\n\n")

#define PROMPT_MORE_ITEMS 	gettext("\nPlease enter a number, press <Return> to see more items\nor q for the main menu: ")

#define PROMPT_MORE_LIST       	gettext("\nPress <Return> to see more items or q for the main menu: ")
#define PROMPT_RETURN_FOR_MENU 	gettext("\nor press <Return> for the main menu: ")
#define PROMPT_Q_FOR_MENU 	gettext("\nPlease enter a number or q for the main menu: ")
#define PROMPT_Q_FOR_QUIT 	gettext("\nPlease enter a number or q to quit: ")
#define PROMPT_CONTINUE 	gettext("Press <Return> to continue: ")
#define PROMPT_BEGIN_INST 	gettext("Begin installation now?")
#define PROMPT_ENTER_CAT 	gettext("Please enter a new category name")
#define PROMPT_ENTER_DIR 	gettext("Please enter a new directory name")


#define CURAPP_STR 	gettext("Current Application")
#define APPNAME_STR    	gettext("Application name: ")
#define SOFT_VER_STR 	gettext("Software version: ")
#define COMPANY_STR 	gettext("Company:          ")
#define OSREQUIRED_STR 	gettext("OS Required:      ")
#define ARCH_STR 	gettext("Architectures:    ")
#define TEXT_AVAIL_STR 	gettext("Text files:       ")
#define INST_AVAIL_STR 	gettext("Install programs: ")

#define DISP_READ_INFO  gettext("Reading information ...")
#define DISP_APP_SELECT gettext("selected as new application.")
#define DISP_CAT_SELECT gettext("selected as new category.")
#define DISP_DIR_SELECT gettext("selected as new directory.")
#define DISP_EXEC_DEMO  gettext("Executing demo file ...")
#define DISP_EXEC_INST  gettext("Executing installation file ...")
#define DISP_APPS_AVAIL gettext("Applications available")
#define DISP_CATS_AVAIL gettext("Categories available")
#define DISP_CUR_ENV    gettext("Current program environment")
#define DISP_USE_CURDIR gettext("Using current directory to search for applications ...")
#define DISP_APP        gettext("Application")
#define DISP_CAT        gettext("Category")
#define DISP_DIR        gettext("Directory")
#define DISP_NONE       gettext("none")
#define DISP_ALL        gettext("all")
#define DISP_ETC        gettext("etc")
#define DISP_DONE       gettext("Done")

#define ERR_CANT_SET_CUR_DIR 	gettext("Cannot set current directory.")
#define ERR_CANT_CH_DIR 	gettext("Cannot change directory")
#define ERR_CANT_GET_WD 	gettext("Cannot get working directory.")
#define ERR_L_OPTION    	gettext(" -l option only valid alone.")
#define ERR_I_OPTION    	gettext(" -i option requires an application be specified.")
#define ERR_SIGNAL      	gettext("Signal received")

#define ERR_INVALID_CHOICE 	gettext("Invalid choice")
#define ERR_TOO_MUCH_IN 	gettext("Too many input characters.")
#define ERR_NON_PRINT   	gettext("Non-printable character encountered.")
#define ERR_YN          	gettext("Please enter y or n")

#define ERR_CANT_EXEC   	gettext("Unable to execute: ")
#define ERR_CANT_READ   	gettext("Unable to read: ")

#define ERR_INVALID_DIR 	gettext("Invalid directory")
#define ERR_NO_APP_SELECT 	gettext("No application currently selected. Please choose one.")
#define ERR_NO_APPS     	gettext("No applications to select from.")
#define ERR_ONLY_ONE_CAT 	gettext("is the only category available.")
#define ERR_NO_TEXTS    	gettext("No text files available for this application.")
#define ERR_NO_DEMOS    	gettext("No demo files available for this application.")
#define ERR_NO_INSTS    	gettext("No installation files available for this application.")
#define ERR_APP_NOT_FOUND	gettext("Application not found.")
#define ERR_CAT_NOT_FOUND 	gettext("Category not found.")
#define ERR_NO_INST_FOR_APP 	gettext("No installation files for application")
#define ERR_INST_NOT_FOUND 	gettext("Install file not found.")
#define ERR_TOO_MANY_CATS 	gettext("Sorry, too many categories.")
#define ERR_TOO_MANY_INSTS 	gettext("Application has more than one install file.")
#define ERR_TOO_MANY_APPS 	gettext("Too many applications. Please choose a more restrictive category.")
#define ERR_NLSPATH		gettext("Unable to malloc memory to set NLSPATH in environment")


/* Architecture NAMES */
#define INSTB_SUN3_ARCH		gettext("sun3")
#define INSTB_SUN3X_ARCH	gettext("sun3x")
#define INSTB_SUN4_ARCH		gettext("sun4")
#define INSTB_SUN4C_ARCH	gettext("sun4c")
#define INSTB_SUN4M_ARCH	gettext("sun4m")

/* Name of directory "all" */
#define INSTB_ALL		gettext("all")


/* Error message strings */

#define INSTB_BAD_ICON_FILE	gettext("BAD_ICON_FILE")
#define INSTB_INVALID_DIR	gettext("Invalid Directory")
#define INSTB_NOPOSTSCRIPT	gettext("Can't Access Postscript Viewer")
#define INSTB_FILE_ERROR	gettext("Can't Access File")
#define INSTB_BAD_RD_TOOL	gettext("Can't Access Rolling Demo Tool")
#define INSTB_NOAPPSPACE	gettext("Can't Add More Applications")
#define INSTB_INTERNAL_ERROR	gettext("INTERNAL ERROR")
#define INSTB_APP_IN_CATS	gettext("Application In Too Many Categories")
#define INSTB_NOCATSPACE	gettext("Can't Add More Categories")
#define INSTB_ACCESS_DIR	gettext("Can't Access Directory")
#define INSTB_CHANGE_DIR	gettext("Can't Change Directory")
#define INSTB_TOO_MANY_APPS	gettext("Too Many Applications in Category - Not All Will Be Displayed")

#define INSTB_INIT_DIR_INVALID	gettext("Cannot change to directory as requested. Attempting to use Current Working Directory")

#define INSTB_CWD_INVALID	gettext("Cannot use CWD for initial directory. Exiting")
#define INSTB_PRINT_ERROR	gettext("Cannot Print File")
#define	INSTB_SEQ_INST		gettext("Another Installation Is Already In Progress")

#define INITIALIZE_START	gettext("Initializing")
#define INITIALIZE_DONE		gettext("Done")
