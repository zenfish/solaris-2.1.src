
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

#include <stdio.h>
#include <signal.h>
#include <sys/param.h>
#ifdef I18N
#include <locale.h>		/* Internationalization */
#endif
#include <unistd.h>
#include "instb_types.h"
#include "instb_defs.h"
#include "cli_menu.h"
#include "cli_defs.h"
#include "cli_strings.h"
#include "instb_app.h"
#include "instb_category.h"
#include "instb_extern.h"

/*
 * Global variables.
 */
char *progname;
struct menu_element Menu[SMALL_MENU_SIZ];
char cur_app[MAX_CUR_APP_SIZ]; 
char cur_cat[MAX_CUR_CAT_SIZ];
int screen_ht = DEF_SCREEN_HT;
int Forcenotoc = 0;

/*
 * Command line argument flags. 
 */
int dflag;		/* Directory value. */
int lflag; 		/* Non-interactive list applications */
int aflag;		/* Non-interactive show application info */
int iflag;		/* Non-interactive install */

/*
 * Local functions. 
 */
void 	sig_trap();
void 	init_structs();	 
void	init_cur_dir();
void 	init_menu_struct();
void	initialize_nl();
int 	is_interactive();
int	get_menu_index();


main(argc,argv)
int argc;
char *argv[];
{

	int menu_index, interactive, errflag = 0;
	char *arg_directory   = NULL, *arg_appname = NULL, 
	     *arg_installfile = NULL;

	/*
	 *  These are for dealing with command-line options.
	 */
	extern char *optarg;
	extern int optind;
	char opt;
	
  	signal(SIGINT,sig_trap);

	progname = argv[0];
	/* 
	 *  Set up internationalization. 
	 */
	initialize_nl();

	strcpy(cur_app, DISP_NONE);
	strcpy(cur_cat, DISP_ALL);

	/*
	 *  Process command line arguments
	 */
#ifdef NONINTERACT
	while ((opt = getopt(argc, argv, "d:la:iP")) != -1) {
#else
	while ((opt = getopt(argc, argv, "d:P")) != -1) {
#endif
		switch (opt) {
		case 'd':
			arg_directory = optarg;
			dflag++;
			break;
		case 'l':
			lflag++;
			break;
		case 'a':
			arg_appname = optarg;
			aflag++;
			break;
		case 'i':
			iflag++;
			if (argv[optind] != NULL) {
				if (*argv[optind] != '-') {
					arg_installfile = argv[optind];
					optind++;
				}
			}
			break;
		case 'P':
			Forcenotoc++;
			break;
 		case '?':
                default:
                        errflag++;
                        break;
		}
	}

	/*
	 *   Any leftover arguments are a mistake.
	 */
	if (optind != argc) errflag++;

	if (errflag) {
		fprintf(stderr, (char *) USAGE, progname);
		exit(RC_DEAD);
	}

	/*
	 *  Determine if we are in interactive mode.
	 */
	interactive = is_interactive();

	Init_done = 0;
	setbuf(stdout, 0);
	fprintf(stdout, "%s %s ", argv[0], INITIALIZE_START);
        /*
         *  Allocate and initialize the application and category arrays.
	 *  Initialize the main Menu struct.
         */
        init_structs();

	/*
	 *  Initialize the current directory value and chdir if necessary.
	 */
	init_cur_dir(arg_directory);
         
	/*
	 *  If we're non-interactive take care of it here and exit.
	 */
	if (!interactive) {
		if (lflag) {
			if (!noninteract_list()) errflag++;
		}
		else if (iflag) {
			if (!noninteract_install(arg_appname,arg_installfile))
				errflag++;
		}
		else if (!noninteract_show_app(arg_appname)) errflag++;

		if (errflag) exit(RC_DEAD);

		exit (RC_DONE);
	}

	Init_done = 1;

	fprintf(stdout, "%s\n", INITIALIZE_DONE);

	/*
	 *  We are in interactive mode. 
	 *
	 *  Show them the program environment.
	 */ 
	show_env();

	/*
	 *  Keep showing the main menu and executing functions until they quit.
	 */
	while ((menu_index = get_menu_index()) != RC_QUIT) {
		Menu[menu_index].func_ptr(); 
	}

	exit(RC_DONE);
}

/*
 * init_structs
 *
 * Functionality:
 * 	1. Assigns menu option strings defined in menu.h and function addresses
 *    	   to the global Menu structure.
 * 	2. Allocate and initialize the application and category arrays.
 *	3. Set the global variable screen_ht. 
 */

void
init_structs()
{
	init_menu_struct();
        init_app_array();
        init_cat_array();
        init_curapp();
	set_screen_ht();
}

/* 
 * init_cur_dir
 *
 * Functionality:
 * 	1. Determine the current directory value. This is done 
 *	   in the following order:
 *	   a) If dflag is set then use the directory argument passed in. 
 *	   b) If INSTALLAPPDIR is set in the environment use that.
 *	   c) Use the current working directory value.
 *
 * 	2. Set this value using change_cad.
 *
 * Notes:
 *	If the directory argument passed in as a parameter or the environment
 *	variable is bogus use the current directory.
 * 
 * Input parameters:
 *	installappdir - The command line argument corresponding with 
 *	                the -d option. This may be NULL if !dflag.
 */

void
init_cur_dir(installappdir) 
char *installappdir;
{
	char Startdir[MAXPATHLEN];

	/* 
	 *  Use command arg for installappdir if passed. Otherwise, check the 
	 *  environment and default on the current. Set value using change_cad()
	 */
#ifdef SVR4
	if(getcwd(Startdir, MAXPATHLEN) == NULL) {
#else
        if(getwd(Startdir) == 0) {
#endif
                perror((char *)ERR_CANT_GET_WD);
                exit(RC_DEAD);
        }
	if (!dflag)
        	if ((installappdir = (char *) getenv(INSTALLAPPDIR)) == NULL) 
			installappdir = Startdir;

	/*
	 * jdk removed and replaced with INITIALIZE_START message
	 */
	/* printf("\n%s\n", DISP_READ_INFO); */

        if (change_cad(installappdir) != INSTB_OK) {
		error_msg(installappdir, ":", ERR_INVALID_DIR, NULL);
		ask_continue();
		printf("\n%s\n", DISP_USE_CURDIR);
		installappdir = Startdir;
		if (change_cad(installappdir) != INSTB_OK) 
			fatal_error(ERR_CANT_SET_CUR_DIR, RC_DEAD);
	}
}


/*
 * get_menu_index
 *
 * Functionality:
 * 	1. Create an item_list[] for the main menu the first time through.
 *	2. Call get_menu_number() to prompt the user for a choice.
 *
 * Returns:
 * 	Index in Menu[] corresponding to the users choice.
 */

int
get_menu_index() {
	int i, choice, firstime = TRUE;
	static char *item_list[SMALL_MENU_SIZ];

	if (firstime) {
		for (i = 0; *Menu[i].menu_line; i++) 
			item_list[i] = Menu[i].menu_line;
		firstime = FALSE;
	}
		
	if ((choice = get_menu_number(item_list, MAIN_MENU)) == RC_QUIT) 
		return(RC_QUIT);

	return(choice);
}


/*
 * is_interactive
 *
 * Functionality:
 * 	1. Determine if the program is in interactive mode.
 *	2. Validate command line option combinations.
 *
 * Returns:
 *	True or false. 
 */

int 
is_interactive() 
{
	int interactive = TRUE;

	/*
	 *  If any of these flags are set it implies non-interactive. 
	 */
	if (lflag || aflag || iflag) interactive = FALSE;

	if (interactive) return(TRUE);

	/*
	 *  Noninteractive listing of apps is only valid by itself. 
	 */
	if (lflag && (aflag || iflag)) 
		fatal_error(ERR_L_OPTION, RC_DEAD);

	/*
	 *  If they want to install we need at least an app name. 
	 */
	if (iflag && !aflag) 
		fatal_error(ERR_I_OPTION, RC_DEAD);

	return(FALSE);
}

/*
 * init_menu_struct
 *
 * Functionality:
 * 	1. Initialize Menu structure with option strings defined in menu.h
 *	2. Initialize the Menu structure with function addresses.
 */

void
init_menu_struct() {
	extern int select_app();
	extern int show_app();
	extern int list_app();
	extern int show_text();
	extern int print_text();
	extern int exec_demo();
	extern int install_app();
	extern int change_dir();
	extern int list_cat();
	extern int select_cat();
	extern int show_env();

	Menu[0].menu_line = (char *) strdup(SELECT_APP);
	Menu[0].func_ptr  = select_app;

	Menu[1].menu_line = (char *) strdup(SHOW_APP);
	Menu[1].func_ptr  = show_app;

	Menu[2].menu_line = (char *) strdup(INSTALL_APP);
	Menu[2].func_ptr  = install_app;

	Menu[3].menu_line = (char *) strdup(SHOW_TEXT);
	Menu[3].func_ptr  = show_text;

	Menu[4].menu_line = (char *) strdup(PRINT_TEXT);
	Menu[4].func_ptr  = print_text;

	/*
	 * Demo files are not supported at this time.
	 *
	 *  Menu[5].menu_line = (char *) strdup(EXEC_DEMO);
	 *  Menu[5].func_ptr  = exec_demo;
	 */

	Menu[5].menu_line = (char *) strdup(LIST_APP);
	Menu[5].func_ptr  = list_app;

	Menu[6].menu_line = (char *) strdup(LIST_CAT);
	Menu[6].func_ptr  = list_cat;

	Menu[7].menu_line = (char *) strdup(SELECT_CAT);
	Menu[7].func_ptr  = select_cat;

	Menu[8].menu_line = (char *) strdup(CHANGE_DIR);
	Menu[8].func_ptr  = change_dir;

	Menu[9].menu_line = (char *) strdup(SHOW_ENV);
	Menu[9].func_ptr  = show_env;

	Menu[10].menu_line = (char *) strdup(END_OF_MENU);
	Menu[10].func_ptr  = NULL;
}

/*
 * initialize_nl
 *
 * Functionality:
 *	1. Set the international environment.
 *	2. Determine the current message locale and check to see if we have
 *	   a localization relative to our cwd (on the cdrom). If true then set NLSPATH.
 *	3. Use textdomain to set our message domain. 
 *
 *	Notes:
 *	 - If a message domain doesn't get set then we default to english.
 *	 - Setlocale(LC_ALL, "") will fail if any category has a problem.
 *	   For robustness we redundently set the categories LC_MESSAGES 
 *	   and LC_CTYPE since they are the most important to us.
 *	 - There are several hacks to overcome 4.1.1 bugs. These are noted.
 */
void
initialize_nl() {

#ifdef I18N

	char *mssg_locale, cur_dir[MAXPATHLEN], path_buf[MAXPATHLEN+MAXDOMAIN];

	/*
	 *  Set the locale for all categories.
	 */
	setlocale(LC_ALL, ""); 

	/* 
	 *  Try to set LC_CTYPE and LC_MESSAGES in particular again. 
	 */
	setlocale(LC_CTYPE, "");

	/*
	 *  Save the value of the current message domain. If we cannot
	 *  determine this value we're hosed as far as translated messages go.
	 *  In this case return without error.
	 */ 
	if ((mssg_locale = setlocale(LC_MESSAGES, "")) == NULL)  {
		error_msg("Unable to determine locale for LC_MESSAGES.", NULL);
		return;
	}

#ifdef SVR4
	if(getcwd(cur_dir, MAXPATHLEN) == NULL) {
#else
        if(getwd(cur_dir) == 0) {
#endif
               	perror(ERR_CANT_GET_WD);
               	exit(RC_DEAD);
        }

	/*
	 *  Check if we have a message file relative to our working directory.
	 */
	sprintf(path_buf, "%s/locale/%s/LC_MESSAGES/%s", 
		cur_dir, mssg_locale, TEXT_FILE);

	if (access(path_buf, F_OK) == 0) { 
		/*
		 *  We have a localization on cdrom. Let's use it by setting NLSPATH
		 *  in our environment.
		 */ 
		sprintf(path_buf, 
			"NLSPATH=%s/locale/%s/LC_MESSAGES", cur_dir, mssg_locale);
		if (putenv(path_buf)) 
			error_msg(ERR_NLSPATH, NULL);
	}


	/*
	 *  BUG 1044910: This is a hack to overcome a library bug. 
	 */
	gettext("");

	/*
	 *  Bind the translated message archive file with our program. 
	 *  If textdomain fails we default to english messages.
	 *  BUG 1045495: Second argument is not mentioned in the doco.
	 */
	textdomain(TEXT_FILE, "");
#endif
}

/*
 * sig_trap
 *
 * Functionality:
 *	1. Catch user generated control C signals and exit.
 */

void 
sig_trap() {
	fatal_error(ERR_SIGNAL, RC_SIG);
}
