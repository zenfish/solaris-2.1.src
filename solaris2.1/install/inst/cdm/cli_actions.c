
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
#include <sys/param.h>
#ifdef SVR4
#include <memory.h>
#endif
#include "cli_defs.h"
#include "cli_strings.h"
#include "instb_defs.h"
#include "instb_types.h"
#include "instb_app.h"
#include "instb_category.h"
#include "instb_extern.h"
#include "instb_errs.h"
#include "instb_info_file.h"

/*
 * Global variables.
 */
extern char cur_app[];
extern char cur_cat[];

/*
 * Functions defined in this module.
 */
int select_app();
int show_app();
int list_app();
int show_text();
int print_text();
int exec_demo();
int install_app();
int list_cat();
int select_cat();
int change_dir();
int show_env();
int noninteract_select_app();

/*
 * These functions work but are currently ifdef'ed out.
 */
int noninteract_list();
int noninteract_install();
int noninteract_show_app();

/*
 * select_app
 *
 * Functionality:
 *	1. Create a list of available applications and pass this to 
 *	   get_menu_item() which will prompt the user to choose one.
 *	2. Execute noninteract_select_app() with the value returned 
 *	   from get_menu_item().
 * Returns:
 *	OK or QUIT
 */

int
select_app() {
	int cnt = 0; 
	char *appname, *item_list[MAX_APPS]; 
	char *get_menu_item();
	APP_INDEX aindex;
	CAT_INDEX cindex;

#ifdef SVR4
	memset(item_list, '\0', sizeof(item_list));
#else
	bzero(item_list, sizeof(item_list));
#endif

	if ((cindex = find_cat(cur_cat)) == INSTB_NOTOK) 
		fatal_error(INSTB_INTERNAL_ERROR, RC_DEAD);

	aindex = Cats[cindex].app;
	while (aindex != INSTB_NOTINUSE) {

		item_list[cnt] = Apps[aindex].name;
		if (++cnt >= MAX_APPS - 1) {
			error_msg(ERR_TOO_MANY_APPS, NULL);
			return(RC_FAIL);
		}
		aindex = find_next_app_in_cat(aindex, cindex);
	}

	if (!cnt) {
		error_msg(ERR_NO_APPS, NULL);
		return(RC_FAIL);
	}

	if ((appname = get_menu_item(item_list, SELECTAPPS)) == NULL)
		return(RC_FAIL);

	noninteract_select_app(appname); 

	printf("\n\"%s\" %s\n", appname, DISP_APP_SELECT);
	return(RC_OK);
}

/*
 * show_app
 *
 * Functionality:
 *	1. Print information about the current application. If no application
 *	   has been selected give an error message.
 *
 * Returns:
 *	OK or FAIL
 */

int
show_app() {
	
	int i, cnt=0;
	char *arch_ptr, blanks_str[64]; 
	char *translate_arch_code(), *format_os_string(); 

	if (Curapp.select == INSTB_NOTINUSE) {
		error_msg(ERR_NO_APP_SELECT, NULL);
		return(RC_FAIL);
	}

	printf("\n%s:\n\n", CURAPP_STR);
	printf("\t%s%s\n", APPNAME_STR, cur_app);

	if (*Curapp.version) 
		printf("\t%s%s\n",SOFT_VER_STR, Curapp.version);
	if (*Curapp.company) 
		printf("\t%s%s\n", COMPANY_STR, Curapp.company);

	/*
	 *  We format the osrequired string to curtail line wrap around. 
	 */
	if (*Curapp.osrequired) 
		printf("\t%s%s\n", OSREQUIRED_STR, 
			format_os_string(Curapp.osrequired));

	/*
	 *  Arch information is stored as a bit map. 
	 */
	arch_ptr = translate_arch_code(Curapp.arch, ", ");	
	if (*arch_ptr)
		printf("\t%s%s\n", ARCH_STR, arch_ptr);

	/*
	 *  Print up to three text files names and then "etc" if more. 
	 */
	strcpy(blanks_str, "");
	for (i = 0; i < strlen(TEXT_AVAIL_STR); i++)
		strcat(blanks_str, " ");

	printf("\t%s", TEXT_AVAIL_STR);
	for (i = 0; *Curapp.textlist[i].name; i++) {

		/* Skip postscript files. */
		if (Curapp.textlist[i].type == INSTB_PT) continue;

		if (!cnt) 
			printf("%s", Curapp.textlist[i].menuname);
		else 	
			printf(",\n\t%s%s", blanks_str, 
				Curapp.textlist[i].menuname);

		if (++cnt > 2) {
			printf(",\n\t%s%s", blanks_str, DISP_ETC);
			break;
		}
	}
	/*
	 * If there are no text files print "none".
	 */
	if (!cnt) printf("%s\n", DISP_NONE);
	else 	  printf("\n");


	/*
	 *  Print up to three install file names and then "etc" if more.  
	 */
	cnt = 0;
	strcpy(blanks_str, "");
	for (i = 0; i < strlen(TEXT_AVAIL_STR); i++)
		strcat(blanks_str, " ");

	printf("\t%s", INST_AVAIL_STR);
	for (i = 0; *Curapp.instlist[i].name; i++) {

		/* Skip tool ype installations. */
		if (Curapp.instlist[i].useshelltool == INSTB_NS) continue;

		if (!cnt) 
			printf("%s", Curapp.instlist[i].menuname);
		else 	
			printf(",\n\t%s%s", blanks_str, 
				Curapp.instlist[i].menuname);

		if (++cnt > 2) {
			printf(",\n\t%s%s", blanks_str, DISP_ETC);
			break;
		}
	}
	/*
	 * If there are no installation files print "none".
	 */
	if (!cnt) printf("%s\n", DISP_NONE);
	else      printf("\n");
	
	ask_continue();		/* "Press <Return> to continue" prompt. */

	return(RC_OK);
}

/*
 * list_app
 *
 * Functionality:
 *	1. Print a list of applications in the current category. 
 *
 * Notes:
 *	We create an array of character pointers and pass that with a 
 *	list identifier to print_item_list() which takes care of the
 *	the actual display.
 * 
 * Returns:
 *	OK or FAIL
 */

int
list_app() {

	int cnt = 0; 
	char *item_list[MAX_APPS];
	APP_INDEX aindex;
	CAT_INDEX cindex;
	void print_item_list();

#ifdef SVR4
	memset(item_list, '\0', sizeof(item_list));
#else
	bzero(item_list, sizeof(item_list));
#endif

	if ((cindex = find_cat(cur_cat)) == INSTB_NOTOK) 
		fatal_error(INSTB_INTERNAL_ERROR, RC_DEAD);

	aindex = Cats[cindex].app;
	while (aindex != INSTB_NOTINUSE) {

		item_list[cnt++] = Apps[aindex].name;

		if (cnt > MAX_APPS - 1) {
			error_msg(ERR_TOO_MANY_APPS, NULL);
			return(RC_FAIL);
		}

		aindex = find_next_app_in_cat(aindex, cindex);
	}

	(void) print_item_list(item_list, LISTAPPS);

	return(RC_OK);
}

/*
 * show_text
 *
 * Functionality:
 *	1. Execute select_app() if no current application.
 *	2. Scan through the current app's textlist. If we find a regular 
 *	   text file put it on the item list. If we only have one text file 
 *	   then show it. If we have more, create a menu from our item list 
 *	   and prompt the user to choose one. Loop showing text files 
 *	   until the user quits.
 *
 * Returns:
 *	OK, FAIL or QUIT
 */

int
show_text() {
	int  cnt=0, i, rc, choice;
	char *item_list[SMALL_MENU_SIZ], command[COMMAND_SIZ]; 
	int  item_indxs[SMALL_MENU_SIZ];

#ifdef SVR4
	memset(item_list, '\0', sizeof(item_list));
#else
	bzero(item_list, sizeof(item_list));
#endif

	if (Curapp.select == INSTB_NOTINUSE) {
		if ((rc = select_app()) == RC_QUIT) return(RC_QUIT); 
		else if (rc == RC_FAIL) return(RC_FAIL);
	}
	
	/*
	 * Scan through the current apps textlist.
	 */
	for (i = 0; i < NUMTEXT; i++) {
		if (Curapp.textlist[i].name[0] == NULL) break;

		/*
		 * Skip postscript files. 
		 */
		if (Curapp.textlist[i].type == INSTB_PT) 
			continue;

		/*
		 * Add item to our list and save its position in textlist[]. 
		 */
		item_list[cnt] = Curapp.textlist[i].menuname;
		item_indxs[cnt] = i;

		cnt++;
	}

	/*
 	 *  No text files for the current application. Show an error 
	 *  message and return.
 	 */
	if (cnt == 0) {
		error_msg(ERR_NO_TEXTS, NULL);
		ask_continue();
		return(RC_FAIL);
	}

	/*
	 *  One text file available. Make sure we have read permission
	 *  and then show it using "more".
 	 */
	if (cnt == 1) {
		/*  Retrieve the index in textlist[] */ 
		i = item_indxs[0];

		if (!check_file_access(Curapp.textlist[i].name, 'R')) 
			return (RC_FAIL);
		sprintf(command, "more %s", Curapp.textlist[i].name);

		system(command);

		ask_continue();
		return(RC_OK);
	}

	/*
	 *  We have several text files for the user to choose from. 
	 *  Prompt the user for a choice.
	 */
	while (TRUE) {
		if ((choice = get_menu_number(item_list, TEXTLIST)) == RC_QUIT)
			 break;

		/*
		 *  Retrieve the index in textlist[] corresponding 
		 *  to the users choice.
		 */
		i = item_indxs[choice];

		/*
		 *  Make sure we have permission to read the file. 
		 */
		if (!check_file_access(Curapp.textlist[i].name, 'R'))
			return (RC_FAIL);

		printf("\n");
		sprintf(command, "more %s", Curapp.textlist[i].name);

		system(command);

		ask_continue();
	}
		
	return(RC_OK);
}


/*
 * print_text
 *
 * Functionality:
 *	1. Execute select_app() if no current application.
 *	2. Scan through the current app's textlist. If we only have one text file 
 *	   then ask to print it. If we have more, create a menu from our item list 
 *	   and prompt the user to choose one. Loop printing text files 
 *	   until the user quits.
 *
 * Returns:
 *	OK, FAIL or QUIT
 */

int
print_text() {
	int  cnt=0, i, rc, choice;
	char *item_list[SMALL_MENU_SIZ], command[COMMAND_SIZ]; 
	void print_item_list();

#ifdef SVR4
	memset(item_list, '\0', sizeof(item_list));
#else
	bzero(item_list, sizeof(item_list));
#endif

	if (Curapp.select == INSTB_NOTINUSE) {
		if ((rc = select_app()) == RC_QUIT) return(RC_QUIT); 
		else if (rc == RC_FAIL) return(RC_FAIL);
	}
	
	/*
	 * Scan through the current apps textlist.
	 */
	for (i = 0; i < NUMTEXT; i++) {
		if (Curapp.textlist[i].name[0] == NULL) break;

		/*
		 * Add item to our list and save its position in textlist[]. 
		 */
		item_list[i] = Curapp.textlist[i].menuname;
	}
	cnt = i;

	/*
 	 *  No text files for the current application. Show an error 
	 *  message and return.
 	 */
	if (cnt == 0) {
		error_msg(ERR_NO_TEXTS, NULL);
		ask_continue();
		return(RC_FAIL);
	}

	/*
	 *  One text file available. Make sure we have read permission
	 *  and then ask to print it.
 	 */
	if (cnt == 1) {

		if (!check_file_access(Curapp.textlist[0].name, 'R')) 
			return (RC_FAIL);

		print_item_list(item_list, PRINT_1_TEXT);

		/*
		 *  Don't use pr command with postscript files.
		 */
		if (Curapp.textlist[0].type == INSTB_PT) {
			strcpy(command, PS_PRINT_COMMAND);
                	strcat(command, Curapp.textlist[0].name);
		}
		else {

                	strcpy(command, INSTB_PRINT_COMMAND);
                	strcat(command, Curapp.textlist[0].name);
                	strcat(command, INSTB_TO_LPR);
		}

		if (system(command) != 0) {
                        display_error(INSTB_PRINT_ERROR);
			return(RC_FAIL);
		}

		printf("\n%s\n", DISP_DONE);

		return(RC_OK);
	}

	/*
	 *  We have several text files for the user to choose from. 
	 *  Prompt the user for a choice.
	 */
	while (TRUE) {
		if ((choice = get_menu_number(item_list, PRINTTEXT)) == RC_QUIT)
			 break;

		/*
		 *  Make sure we have permission to read the file. 
		 */
		if (!check_file_access(Curapp.textlist[choice].name, 'R'))
			return (RC_FAIL);

		/*
		 *  Don't use pr command with postscript files.
		 */
		if (Curapp.textlist[choice].type == INSTB_PT) {
			strcpy(command, PS_PRINT_COMMAND);
                	strcat(command, Curapp.textlist[choice].name);
		}
		else {

                	strcpy(command, INSTB_PRINT_COMMAND);
                	strcat(command, Curapp.textlist[choice].name);
                	strcat(command, INSTB_TO_LPR);
		}

		if (system(command) != 0) {
                        display_error(INSTB_PRINT_ERROR);
			return(RC_FAIL);
		}

		printf("\n%s\n", DISP_DONE);
	}
		
	return(RC_OK);
}


/*
 * exec_demo
 *
 * Functionality:
 *	1. Execute select_app() if no current application.
 *	2. Scan through the current app's runlist. If we find a non-
 *	   rolling demo file put it on the item list. If we only have 
 *	   one demo then show it. If we have more, create a menu 
 *	   from our item list and prompt the user to choose one. Loop 
 *	   executing demo files until the user quits.
 *
 * Returns:
 *	OK, FAIL or QUIT
 */

int
exec_demo() {

	int  cnt=0, i, rc, choice;
	char *item_list[SMALL_MENU_SIZ];
	int  item_indxs[SMALL_MENU_SIZ];

#ifdef SVR4
	memset(item_list, '\0', sizeof(item_list));
#else
	bzero(item_list, sizeof(item_list));
#endif

	if (Curapp.select == INSTB_NOTINUSE) {
		if ((rc = select_app()) == RC_QUIT) return(RC_QUIT); 
		else if (rc == RC_FAIL) return(RC_FAIL);
	}
	
	/* Build a list of "non rolling demo" run files. */
	for (i = 0; i < NUMRUN; i++) {

		if (Curapp.runlist[i].name[0] == NULL) break;

		/*
		 * Skip rolling demo files. 
		 */
		if (Curapp.runlist[i].rollingdemo != INSTB_AD) continue;

		/*
		 * Add item to our list and save its position in runlist[]. 
		 */
		item_list[cnt] = Curapp.runlist[i].menuname;
		item_indxs[cnt] = i;

		cnt++;		/* Count of how many regular demo's */
	}

	/*
 	 *  No regular demo files for this application. Show an error 
 	 *  message and return.
	 */
	if (cnt == 0) {
		error_msg(ERR_NO_DEMOS, NULL);
		ask_continue();
		return(RC_FAIL);
	}

	/*
	 *  We have one demo file. Check for execute permission and run
	 *  the demo with its parameters.
	 */
	if (cnt == 1) {
		/*  Retrieve the index in runlist[]. */ 
		i = item_indxs[0];

		if (!do_demo_exec(Curapp.runlist[i].name, 
			Curapp.runlist[i].commandargs)) return(RC_FAIL); 
		return(RC_OK);
	}

	/*
	 *  We have several demo files for the user to choose from. 
	 *  Build a menu and prompt the user. 
	 */
	while (TRUE) {
		if ((choice = get_menu_number(item_list, RUNLIST)) == RC_QUIT) 
			break;
		/*
		 *  Retrieve the index in runlist[] corresponding 
		 *  to the users choice.
		 */
		i = item_indxs[choice];

		if (!do_demo_exec(Curapp.runlist[i].name, 
			Curapp.runlist[i].commandargs)) return(RC_FAIL);
	}
	return(RC_OK);
}

/*
 * install_app
 *
 * Functionality:
 *	1. Execute select_app() if no current application.
 *	2. Scan through the list of install files putting them on
 *	   an item list. If we have only one install file confirm
 *	   installation and do it. If we have more, create a menu from
 *	   the item list and prompt the user to choose one.
 *	3. Skip "tool" type installations.
 * Returns:
 *	OK, FAIL or QUIT
 */

int
install_app() {

	int  cnt=0, i, rc, choice;
	char *item_list[SMALL_MENU_SIZ];
	int  item_indxs[SMALL_MENU_SIZ];

#ifdef SVR4
	memset(item_list, '\0', sizeof(item_list));
#else
	bzero(item_list, sizeof(item_list));
#endif

	if (Curapp.select == INSTB_NOTINUSE) {
		if ((rc = select_app()) == RC_QUIT) return(RC_QUIT); 
		else if (rc == RC_FAIL) return(RC_FAIL);
	}
	
	/*
	 *  Build a a list of installation files. 
	 */
	for (i = 0; i < NUMINSTALL; i++) {
		if (Curapp.instlist[i].name[0] == NULL) break;

		/*
		 * Ignore tool type installations. 
		 */
		if (Curapp.instlist[i].useshelltool == INSTB_NS) continue;

		/*
		 * Add item to our list and save it's position in instlist[].
		 */
		item_list[cnt] = Curapp.instlist[i].menuname;
		item_indxs[cnt] = i;

		cnt++;	/* Count how many non-tool type installations we have. */
	}
	
	/*
	 *  We have no installation files.
	 */
	if (cnt == 0) {
		error_msg(ERR_NO_INSTS, NULL);
		ask_continue();
		return(RC_FAIL);
	}

	/*
	 * We have one installation file. 
	 */
	if (cnt == 1) {
		/* Retrieve the index in instlist[]. */
		i = item_indxs[0];

		if (!do_inst_exec(Curapp.instlist[i].name, 
				Apps[Curapp.index].dirname)) 
			return(RC_FAIL);
		return(RC_OK);
	}

	/*
	 *  We have several installation files for the user to choose from. 
	 *  Prompt the user for a choice.
	 */
	while (TRUE) {
		if ((choice = get_menu_number(item_list, INSTLIST)) == RC_QUIT) 
			break;
		/*
		 * Retrieve the index in instlist[] corresponding to the 
		 * users choice.
		 */
		i = item_indxs[choice];

		if (!do_inst_exec(Curapp.instlist[i].name,
				Apps[Curapp.index].dirname)) return(RC_FAIL);
	}
	return(RC_OK);
}

/*
 * list_cat
 *
 * Functionality:
 *
 * 1. Print a numbered list of categories available.
 *
 * Notes:
 *	We create an array of character pointers and pass that with a 
 *	list identifier to print_item_list() which takes care of the
 *	the actual display.
 *	Cats[] is never empty since we always have the category "all".
 * 
 *
 * Returns:
 *	OK
 */

int
list_cat() {
	CAT_INDEX nextcat;
	int cnt = 0, pg_cnt = 0;
	char *item_list[MAX_CATS];
	void print_item_list();

#ifdef SVR4
	memset(item_list, '\0', sizeof(item_list));
#else
	bzero(item_list, sizeof(item_list));
#endif

	nextcat = Catused;
	while (nextcat != INSTB_NOTINUSE) {

		item_list[cnt++] = Cats[nextcat].name;

		if (cnt > MAX_CATS - 1) {
			error_msg(ERR_TOO_MANY_CATS, NULL);
			return(RC_FAIL);
		}
		nextcat = Cats[nextcat].next;
	}

	(void) print_item_list(item_list, LISTCATS);

	return(RC_OK);
}

/*
 * select_cat
 *
 * Functionality:
 *	1. List categories using list_cat(). 
 *	2. Prompt user for a category name.
 *	3. Verify category using find_cat().
 *	4. Set the Curcat pointer to the new choice and update the global
 *	   variables cur_app and cur_cat.
 *	5. Clear the current application using clear_curapp().
 *
 * Returns:
 *	OK or QUIT
 */

int
select_cat() {
	int cnt = 0;
	char *catname, *item_list[MAX_CATS];
	char *get_menu_item();
	CAT_INDEX newcat, nextcat;

	nextcat = Catused;
#ifdef SVR4
	memset(item_list, '\0', sizeof(item_list));
#else
	bzero(item_list, sizeof(item_list));
#endif

	while (nextcat != INSTB_NOTINUSE) {
		item_list[cnt] = Cats[nextcat].name;

		if (++cnt >= MAX_CATS - 1) {
			error_msg(ERR_TOO_MANY_CATS, NULL);
			return(RC_FAIL);
		}
		nextcat = Cats[nextcat].next;
	}
	if (cnt == 1) {
		printf("\n\"%s\" %s\n", item_list[0], ERR_ONLY_ONE_CAT);
		ask_continue();
		return(RC_FAIL);
	}

	if ((catname = get_menu_item(item_list, SELECTCATS)) == NULL)
		return(RC_QUIT);

	if ((newcat = find_cat(catname)) != INSTB_NOTINUSE) {
		Curcat = newcat;
		strcpy(cur_cat, catname);
	}
	else {
		error_msg(catname, ":", ERR_CAT_NOT_FOUND, NULL);
		return(RC_FAIL);
	}

	clear_curapp();
	strcpy(cur_app, DISP_NONE);	/* Set cur_app = "none" */
	
	printf("\n\"%s\" %s\n", catname, DISP_CAT_SELECT);

	return(RC_OK);
}

/*
 * change_dir
 *
 * Functionality:
 *	1. Prompt user for a directory name.
 *	2. Verify and set new directory using change_cad().
 *	3. Clear the current application using clear_curapp().
 *	4. Reset global variables cur_app and cur_cat.
 *
 * Returns:
 *	OK or QUIT
 */

int
change_dir() {
	char buf[MAX_IN_CHAR];

	while (TRUE) {
		if (prompt(PROMPT_ENTER_DIR, buf) == RC_QUIT) return(RC_QUIT);

		printf("%s\n", DISP_READ_INFO);
		if (change_cad(buf) != INSTB_OK) 
			error_msg(buf, ":", ERR_INVALID_DIR, NULL);
		else break;
	}
	clear_curapp();

	strcpy(cur_app, DISP_NONE);	/* Set cur_app = "none" */
	strcpy(cur_cat, DISP_ALL);	/* Set cur_cat = "all"  */

	printf("\n%s %s\n", Cad, DISP_DIR_SELECT);

	return(RC_OK);
}

/*
 * show_env
 *
 * Functionality:
 *	1. Display global variables cur_app, cur_cat and Cad.
 *
 * Returns:
 *	OK
 */

int
show_env() {
	static int firstime = TRUE;

	printf("\n%s:\n\n", DISP_CUR_ENV);
	printf("\t%-12s: %s\n", DISP_APP, cur_app);
	printf("\t%-12s: %s\n", DISP_CAT, cur_cat);
	printf("\t%-12s: %s\n", DISP_DIR, Cad);

	if (!firstime) ask_continue();
	else firstime = FALSE;

	return (RC_OK);
}

/*
 * noninteract_select_app
 *
 * Functionality:
 *	1. Check validity of appname. 
 *	2. Clear current application using clear_curapp().
 *	3. Set new application information using parse_info_curapp().
 *	4. Set global variable cur_app to new value.
 *	
 * Input Paramters:
 *	appname - Character pointer to the name of an application.
 *
 * Returns:
 *	OK or FAIL
 */

int
noninteract_select_app(appname) 
char *appname;
{
	int okchoice = FALSE;
	APP_INDEX aindex;
	CAT_INDEX cindex;

	if ((cindex = find_cat(cur_cat)) == INSTB_NOTOK) 
		fatal_error(INSTB_INTERNAL_ERROR, RC_DEAD);

	aindex = Cats[cindex].app;
	while (aindex != INSTB_NOTINUSE) {
		if (strcoll(appname, Apps[aindex].name) == 0) {
			okchoice = TRUE;
			break;
		}
		aindex = find_next_app_in_cat(aindex, cindex);
	}
	if (!okchoice) return(RC_FAIL);

	clear_curapp();
	Curapp.select = INSTB_INUSE;
	Curapp.index = aindex;
	parse_info_curapp(&Curapp);
	strcpy(cur_app, appname);

	return(RC_OK);
}

/*
 * noninteract_list
 *
 * Functionality:
 *	1. Display applications available in the current directory. 
 *
 * Notes:
 *	The output is not formatted into columns. The thinking was this output
 *	might be used in a shell script.
 *
 * Returns:
 *	OK or exits DEAD
 */

int
noninteract_list() {

#ifdef NONINTERACT

	APP_INDEX aindex;
	CAT_INDEX cindex;

	printf("\n");
	if ((cindex = find_cat(cur_cat)) == INSTB_NOTOK) 
		fatal_error(INSTB_INTERNAL_ERROR, RC_DEAD);

	aindex = Cats[cindex].app;
	while (aindex != INSTB_NOTINUSE) {
		printf("%s\n", Apps[aindex].name);
		aindex = find_next_app_in_cat(aindex, cindex);
	}
	return(RC_OK);
#endif
}

/*
 * noninteract_install
 *
 * Functionality:
 *	1. Non - interactively install the named application. 
 *
 * Input parameters:
 *	appname - A pointer to an application name.
 *	installfile - A pointer to the name of the installation file.
 *	              It is valid for this pointer to be NULL.
 *
 * Notes:
 *	Appname must exist. However, installfile is optional if a product
 *	only has one installation file. In this case installfile == NULL.
 *	We use basename(internal name) to compare against the installfile
 *	parameter.
 *
 * Returns:
 *	OK or FAIL
 */

int
noninteract_install(appname, installfile) 
char *appname;
char *installfile;
{

#ifdef NONINTERACT

	int i, rc, num_files = 0, found = FALSE;
	char command[COMMAND_SIZ], *fname;
	char *basename();

	/*
	 *  Select the application passed in as a parameter.
	 */
	if (!noninteract_select_app(appname)) {
		error_msg(appname, ":", ERR_APP_NOT_FOUND, NULL);
		return(RC_FAIL);
	}

	/*
	 *  Count how many install files we have. 
	 */
	for (i = 0; i < NUMINSTALL; i++) {
		if (Curapp.instlist[i].name[0] == NULL) break;
		num_files++;
	}

	/*
	 *  There are no install files for this application.
	 */
	if (num_files == 0) {
		error_msg(ERR_NO_INST_FOR_APP, cur_app, NULL);
		return(RC_FAIL);
	}


	/*
	 *  No install file name was passed in. We can do the installation
	 *  only if there is one install file.
	 */
	if (installfile == NULL) {
		/*
		 *  We have one install file. Check for execute permission
		 *  and do it.
		 */
		if (num_files == 1) {
			fname = Curapp.instlist[i].name;

        		if (!check_file_access(fname, 'E'))
                		return (RC_FAIL);
         
			strcpy(command, fname);
			strcat(command, INSTB_MP);
			strcat(command, Cad);
			strcat(command, INSTB_PROD);
			strcat(command, Apps[Curapp.index].dirname); 
		 
        		if(chdir(pathname(fname)) < 0) {
                		error_msg(ERR_CANT_CH_DIR, NULL);
                		return(RC_FAIL);
        		}
 
			rc = system(command);

        		if(chdir(Cad) < 0) {
                		error_msg(Cad, ":", ERR_CANT_CH_DIR, NULL);
                		return(RC_FAIL);
        		}
        		if (rc != 0) return(RC_FAIL); 
		}

		/*
		 *  More than one install file. Bad luck. 
		 */
		else {
			error_msg(cur_app, ":",  ERR_TOO_MANY_INSTS, NULL);
			return(RC_FAIL);
		}

		return (RC_OK);
	}


	/*
	 *  An installation file name was passed in as an argument. 
	 *
	 *  Look for the name in the application's instlist. 
	 *  Either the menu name or the basename of it's full path will do.	
	 */
	for (i = 0; i < NUMINSTALL; i++) {
		if (Curapp.instlist[i].name[0] == NULL) break;

		if ((strcoll(installfile, Curapp.instlist[i].menuname) == 0) ||
		    	(strcoll(installfile, 
				basename(Curapp.instlist[i].name)) == 0)) {
			found = TRUE;
			break;
		}
	}

	/*
	 * We found a match. Check for execute permission and do it.
	 */
	if (found) {
		fname = Curapp.instlist[i].name;

        	if (!check_file_access(fname, 'E'))
                	return (RC_FAIL);
         
		strcpy(command, fname);
		strcat(command, INSTB_MP);
		strcat(command, Cad);
		strcat(command, INSTB_PROD);
		strcat(command, Apps[Curapp.index].dirname); 
	 
        	if(chdir(pathname(fname)) < 0) {
                	error_msg(ERR_CANT_CH_DIR, NULL);
                	return(RC_FAIL);
        	}
 
		rc = system(command);

        	if(chdir(Cad) < 0) {
                	error_msg(Cad, ":", ERR_CANT_CH_DIR, NULL);
                	return(RC_FAIL);
        	}
        	if (rc != 0) return(RC_FAIL); 
	}
	/*
	 * Couldn't find it.
	 */
	else {
		error_msg(installfile, ":", ERR_INST_NOT_FOUND, NULL);
		return(RC_FAIL);
	}

	return(RC_OK);	
#endif
}

/*
 * noninteract_show_app
 *
 * Functionality:
 *	1. Non - interactively show current app info. 
 *
 * Notes:
 *	This differs from it's interactive counterpart by showing
 *	the installation files available for the application.
 *	The basename of the path is displayed since this could possibly
 *	be used as the input to a noninteractive installation and the 
 *	menu name could be more than one word.
 *
 * Returns:
 *	OK or FAIL
 */

int
noninteract_show_app(appname) 
char *appname;
{

#ifdef NONINTERACT

	int i;
	char *arch_ptr;

	if (!noninteract_select_app(appname)) {
		error_msg(appname, ":", ERR_APP_NOT_FOUND, NULL);
		return(RC_FAIL);
	}

	printf("\n");
	if (*Curapp.version) 
		printf("\t%s\t%s\n", SOFT_VER_STR, Curapp.version);
	if (*Curapp.company) 
		printf("\t%s\t%s\n", COMPANY_STR, Curapp.company);
	if (*Curapp.osrequired) 
		printf("\t%s\t%s\n", OSREQUIRED_STR, Curapp.osrequired);

	/*
	 * Architecture information is stored as a bit map.
	 */
	arch_ptr = translate_arch_code(Curapp.arch, ", ");	
	if (*arch_ptr)
		printf("\t%s\t%s\n", ARCH_STR, arch_ptr);

	/*
	 * Print installation files on one line seperated by commas.
	 */
	for (i = 0; i < NUMINSTALL; i++) {
		if (Curapp.instlist[i].name[0] == NULL) break;

		if (i ==  0) 
			printf("\t%s\t%s", INST_AVAIL_STR, 
				basename(Curapp.instlist[i].name));
		else
			printf(", %s", basename(Curapp.instlist[i].name));
	}
	if (i > 0) printf("\n");
	return(RC_OK);
#endif
}

