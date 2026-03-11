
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
#include <varargs.h>
#include <sys/types.h>
#include <sys/param.h>
#include <sys/termios.h>
#ifdef SVR4
#include <memory.h>
#endif
#include "instb_info_file.h"
#include "instb_errs.h"
#include "instb_defs.h"
#include "cli_defs.h"
#include "cli_strings.h"

extern char *progname;
extern char Cad[];

extern int screen_ht;

/*
 *  Functions local to this module.
 */
int do_demo_exec();
int do_inst_exec();
int check_file_access();
char *add_number_to_line();
char *translate_arch_code();
char *format_os_string();
char *basename();
char *pathname();
void fatal_error();
void error_msg();
int set_menu_info();
void print_item_list();
int set_screen_ht();

/*
 * do_demo_exec
 *
 * Functionality:
 * 	1. Check if we have execute permission for the file.
 *	2. Extract the path of the file and cd there.
 *	3. Build a system command and do it.
 *	4. Cd back to where we were.
 *
 * Input paramters:
 *	fname - Name of file we are to execute.
 *	args  - Arguments we are to pass to it.
 *
 * Returns:
 *	OK or FAIL
 */

int
do_demo_exec(fname, args) 
char *fname;
char *args;
{
	char command[COMMAND_SIZ];
	char *pathname();

	if (!check_file_access(fname, 'E'))
		return (RC_FAIL);
	
	sprintf(command, "%s %s", fname, args);

	if(chdir(pathname(fname)) < 0) {
		error_msg(ERR_CANT_CH_DIR, NULL);
		return(RC_FAIL);
	}
	printf("\n%s\n", DISP_EXEC_DEMO);

	system(command);

	if(chdir(Cad) < 0) {
		error_msg(Cad, ":", ERR_CANT_CH_DIR, NULL);
		return(RC_FAIL);
	}
	return(RC_OK);
}
 
/*
 * do_inst_exec
 *
 * Functionality:
 * 	1. Check if we have execute permission for the file.
 *	2. Extract the path of the file and cd there.
 *	3. Build a system command and do it.
 *	4. Cd back to where we were.
 *
 * Input paramters:
 *	fname   - Name of file we are to execute.
 *	dirname - Path of the application's root directory.
 *
 * Returns:
 *	OK or FAIL
 */

int
do_inst_exec(fname, dirname) 
char *fname;
char *dirname;
{
	char command[COMMAND_SIZ];
	char *pathname();
	int rc;

	if (!check_file_access(fname, 'E'))
		return (RC_FAIL);
	
	/* Build installation command */
	strcpy(command, fname);
	strcat(command, INSTB_MP);
	strcat(command, Cad);
	strcat(command, INSTB_PROD);
	strcat(command, dirname);
	
	if(chdir(pathname(fname)) < 0) {
		error_msg(ERR_CANT_CH_DIR, NULL);
		return(RC_FAIL);
	}
	printf("\n");

	if (getyn(PROMPT_BEGIN_INST)) {
		printf("\n%s\n", DISP_EXEC_INST);
		rc = system(command);
	}

	if(chdir(Cad) < 0) {
		error_msg(Cad, ":", ERR_CANT_CH_DIR, NULL);
		return(RC_FAIL);
	}
	if (rc != 0) return(RC_FAIL);
	return(RC_OK);
}

/*
 * add_number_to_line
 *
 * Functionality:
 *	1. Add a number to the beginning of a string. 
 *	2. Chop as required if the result is too long. 
 *         
 * Input paramters:
 *	number     - The number to be pre-pended.
 *	string_ptr - A pointer to a string.
 *
 * Returns:
 *	A pointer to the resultant string. 
 */

char *
add_number_to_line(number, string_ptr)
int number;
char *string_ptr;
{
	char tbuf[SCREEN_WDTH];
	static char result[SCREEN_WDTH];

#ifdef SVR4
	memset(tbuf, '\0', sizeof(tbuf));
	memset(result, '\0', sizeof(result));
#else
	bzero(tbuf, sizeof(tbuf));
	bzero(result, sizeof(result));
#endif

	strncpy(tbuf, string_ptr, (SCREEN_WDTH-15));

	if (number < 10)
		sprintf(result, "\t%d.  %s\n", number, tbuf);
	else
		sprintf(result, "\t%d. %s\n", number, tbuf);

	return(result);
}
		

/*
 * translate_arch_code
 *
 * Functionality:
 * 	1. Create a string of architectures associated with the arch code.
 *	   This information is stored as a bit map.
 *         
 * Input paramters:
 *	arch_code - A char size bit map. 
 *	seperator - A char string used to seperate each arch value.
 *
 * Returns:
 *	 A pointer to a static NULL terminated string of valid architectures.
 */

char *
translate_arch_code(arch_code, seperator) 
char arch_code;
char *seperator;
{
	static char arch_string[LINE_SIZ];

	arch_string[0] = '\0';
	if (arch_code & 1) {
		strcat(arch_string, INSTB_SUN3_ARCH);
		strcat(arch_string, seperator);
	}
	if (arch_code & 2) {
		strcat(arch_string, INSTB_SUN3X_ARCH);
		strcat(arch_string, seperator);
	}
	if (arch_code & 4) {
		strcat(arch_string, INSTB_SUN4_ARCH);
		strcat(arch_string, seperator);
	}
	if (arch_code & 8) {
		strcat(arch_string, INSTB_SUN4C_ARCH);
		strcat(arch_string, seperator);
	}
	if (arch_code & 16) {
		strcat(arch_string, INSTB_SUN4M_ARCH);
		strcat(arch_string, seperator);
	}
	/* Strip off last seperator */
	arch_string[strlen(arch_string) - strlen(seperator)] = '\0';

	return(arch_string);
}

/*
 * format_os_string
 *
 * Functionality:
 * 	1. This function is used with show_app() in cli_actions.c to format 
 *	   the string of os types. The main conscern is to prevent line
 *	   line wrap around. 
 *         
 * Input paramters:
 *	sptr - A char string of comma seperated os types or descriptions.
 *
 * Returns:
 *	 A pointer to a static string of formatted os types.
 */

char * 
format_os_string(sptr) 
char *sptr;
{
	static char buf[BUFSIZ];
	char *cptr, *str_array[MAX_OS_TYPES], blanks_str[64], tmp_buf[BUFSIZ];
	int i=0, cnt=28;

#ifdef SVR4
	memset(str_array, '\0', sizeof(str_array)); 
	memset(buf, '\0', sizeof(buf)); 
#else
	bzero(str_array, sizeof(str_array));
	bzero(buf, sizeof(buf));
#endif

	if ((sptr == NULL) || (*sptr == '\0')) return(buf);

	strcpy(tmp_buf, sptr);

	str_array[i] = tmp_buf;

	cptr = tmp_buf;
	while ((cptr = (char *)strchr(cptr, ',')) != NULL) {
		*cptr = '\0';

		/* Skip blank spaces */
		while (*(++cptr) == ' ');

		/* Create an array of pointers to each os type. */
		str_array[++i] = cptr;
	}
	
	strcpy(blanks_str, "");
	for (i = 0; i < strlen(OSREQUIRED_STR); i++)
		strcat(blanks_str, " ");
	i=0;
	while(TRUE) {
		cnt += strlen(str_array[i]) + 2;

		strcat(buf, str_array[i]);

		if (!str_array[++i]) break;
		strcat(buf, ", ");
		if (cnt + strlen(str_array[i]) > SCREEN_WDTH) {
			strcat(buf, "\n\t");
			strcat(buf, blanks_str);
			/* 28 is where the left margin begins. */
			cnt = 28;
		}
	}
	return(buf);
}
		

/*
 * check_file_access
 *
 * Functionality:
 *	1. Check if we have permission to read or execute a file.
 *	   Use functions defined in instb_util.c
 *	2. Print an error message if we do not.
 *
 * Input parameters:
 *	fname - Name of the file we are to check.
 *	type - Single character indicating if we are to test read or execute.
 *
 * Returns:
 * 	True or false
 */

int
check_file_access(fname, type) 
char *fname;
char type;
{
	extern uid_t Uid;
	extern gid_t Gid;

	Uid = geteuid();
	Gid = getegid();

	switch (type) {
	case 'E':
		if (check_exec(fname) == INSTB_NOTOK) {
			error_msg(ERR_CANT_EXEC, fname, NULL);
			return(RC_FAIL);
		}
		break;
	case 'R':
		if (check_read(fname) == INSTB_NOTOK) {
			error_msg(ERR_CANT_READ, fname, NULL);
			return(RC_FAIL);
		}
	}
	return(RC_OK);
}

/*
 * basename
 *
 * Functionality:
 *	1. Return the basename of a file.
 *
 * Input parameters:
 *	fname - Full path name of a file. 
 *
 * Returns:
 * 	A pointer to the file's basename.
 */

char *
basename(fname) 
char *fname;
{
	char *cp;

	cp = fname + strlen(fname);

	while (cp > fname) {
		if (*cp == '/') return(++cp);
		cp--;
	}
	return(fname);
}

/*
 * pathname
 *
 * Functionality:
 *	1. Return a files path.
 *
 * Input parameters:
 *	fname - Full path name of a file. 
 *
 * Returns:
 * 	A pointer to the file's path.
 */

char *
pathname(fname) 
char *fname;
{
	char *cp;
	static char *dot = ".", path[MAXPATHLEN]; 

	strcpy(path, fname);
	cp = (char *)strrchr(path, '/'); 

	if (cp == NULL) return(dot);

	*cp = '\0';
	return(path);
}

/*
 * fatal_error
 *
 * Functionality:
 *	1. Used to print an error message and exit.
 *
 * Input parameters:
 *	mssg - Error message.
 *	code - Exit code.
 *
 */

void
fatal_error(mssg, code)
char *mssg;
int code;
{
	fprintf(stderr, "\n%s: %s\n\n", progname, mssg);
	exit(code);
}

/*
 * error_msg
 *
 * Functionality:
 *	1. Used to print error messages with a variable number of arguments.
 *
 * Notes:
 *	All arguments must be strings.
 *
 * Input parameters:
 *	va_alist - Variable argument list.
 *
 */

void
error_msg(va_alist)
va_dcl
{
	va_list ap;
	char *args[MAX_VAR_ARGS+1];
	int i=0;

	va_start(ap);

	while ((args[i++] = va_arg(ap, char *)) != (char *)0);

	va_end(ap);

	switch (i) {
	case 2:
		fprintf(stderr, "\n%s\n\n", args[0]);
		break;
	case 3:
		fprintf(stderr, "\n%s %s\n\n", args[0], args[1]);
		break;
	case 4:
		fprintf(stderr, "\n%s %s %s\n\n", args[0], args[1], args[2]);
		break;
	case 5:
		fprintf(stderr, "\n%s %s %s %s\n\n", 
			args[0], args[1], args[2], args[3]);
		break;
	case 6:
		fprintf(stderr, "\n%s %s %s %s %s\n\n", 
			args[0], args[1], args[2], args[3], args[4]);
		break;
	}
}

/*
 * set_menu_info
 *
 * Functionality:
 *	1. Used to set menu banner and prompt strings.
 *
 * Input parameters:
 *	banner - A pointer to where th banner string will be put.
 *	prompt_more_items - A pointer to the prompt indicating there are
 *			    still more menu items to choose from.
 *	prompt - A pointer to the last menu prompt.
 *	menu_ident - A tag indicating which menu is being created.
 *
 * Returns:
 *	OK
 */

int
set_menu_info(banner, prompt_more_items, prompt, menu_ident)
char *banner;
char *prompt_more_items;
char *prompt;
int menu_ident; 
{
	switch (menu_ident) {
	case TEXTLIST:
		strcpy(banner, AVAIL_TEXTS_BANNER);
		strcpy(prompt_more_items, PROMPT_MORE_ITEMS);
		strcpy(prompt, PROMPT_Q_FOR_MENU);
		break;
	case PRINTTEXT:
		strcpy(banner, AVAIL_PRINTS_BANNER);
		strcpy(prompt_more_items, PROMPT_MORE_ITEMS);
		strcpy(prompt, PROMPT_Q_FOR_MENU);
		break;
	case PRINT_1_TEXT:
		strcpy(banner, AVAIL_PRINTS_BANNER);
		strcpy(prompt_more_items, "");
		strcpy(prompt, "");
		break;
	case RUNLIST:
		strcpy(banner, AVAIL_DEMOS_BANNER);
		strcpy(prompt_more_items, PROMPT_MORE_ITEMS);
		strcpy(prompt, PROMPT_Q_FOR_MENU);
		break;
	case INSTLIST:
		strcpy(banner, AVAIL_INSTS_BANNER);
		strcpy(prompt_more_items, PROMPT_MORE_ITEMS);
		strcpy(prompt, PROMPT_Q_FOR_MENU);
		break;
	case SELECTAPPS:
		strcpy(banner, APPS_AVAIL_BANNER);
		strcpy(prompt_more_items, PROMPT_MORE_ITEMS);
		strcpy(prompt, PROMPT_Q_FOR_MENU);
		break;
	case SELECTCATS:
		strcpy(banner, CATS_AVAIL_BANNER);
		strcpy(prompt_more_items, PROMPT_MORE_ITEMS);
		strcpy(prompt, PROMPT_Q_FOR_MENU);
		break;
	case MAIN_MENU:
		strcpy(banner, MAIN_MENU_BANNER);
		strcpy(prompt_more_items , PROMPT_MORE_ITEMS);
		strcpy(prompt, PROMPT_Q_FOR_QUIT);
		break;
	case LISTAPPS:
		strcpy(banner, APPS_AVAIL_BANNER);
		strcpy(prompt_more_items , PROMPT_MORE_LIST);
		strcpy(prompt, "\n");
		strcat(prompt, PROMPT_CONTINUE);
		break;
	case LISTCATS:
		strcpy(banner, CATS_AVAIL_BANNER);
		strcpy(prompt_more_items , PROMPT_MORE_LIST);
		strcpy(prompt, "\n");
		strcat(prompt, PROMPT_CONTINUE);
		break;
	}
	return(RC_OK);
}

/*
 * print_item_list
 *
 * Functionality:
 *	1. Print a numbered list of items using a mechanism similiar to 
 *	   "more" if necessary. 
 *
 * Input parameters:
 *	item_list  - An array of character pointers to item's we'll print.
 *	list_ident - A tag indicating which list is being printed.
 *
 * Notes:
 *	We use the global variable screen_ht which is the actual 
 *	screen height minus 10 to allow for the banner, prompt plus
 *	some breathing room.
 */

void
print_item_list(item_list, list_ident) 
char *item_list[];
int list_ident;
{
	int i, pg_cnt = 0, num_list_items, more_list = TRUE;
	char list_buf[MENU_SIZ], answer[MAX_IN_CHAR], *cptr;
	char banner[LINE_SIZ], prompt_more_items[LINE_SIZ], prompt[LINE_SIZ];
	char *add_number_to_line();


	set_menu_info(banner, prompt_more_items, prompt, list_ident);

	for(i = 0; item_list[i]; i++);
	num_list_items = i;

	if (num_list_items == 0) {
		printf("\n\t%s\n", DISP_NONE);
		return;
	}

	i = 0;
	while (more_list) {

		if (pg_cnt == 0) strcpy(list_buf, banner);

		cptr = list_buf + strlen(list_buf);
		strcat(cptr, add_number_to_line((i+1), item_list[i]));

		pg_cnt++; i++;
			
		if (i >= num_list_items) more_list = FALSE;
		else if (pg_cnt <= screen_ht ) continue;

		if (more_list) 	strcat(list_buf, prompt_more_items);
		else 		strcat(list_buf, prompt);

#ifdef SVR4
		memset(answer, '\0', sizeof(answer));
#else
		bzero(answer, sizeof(answer));
#endif

		printf("\n%s", list_buf);

		if (prompt[0] == '\0') return;
		if (!get_response(answer)) continue;
		if ((*answer == 'q') || (*answer == 'Q')) return;

		/*
		 *  We have more list to show.
		 */
		pg_cnt = 0;
#ifdef SVR4
		memset(list_buf, '\0', sizeof(list_buf));
#else
		bzero(list_buf, sizeof(list_buf));
#endif
        }
}

/*
 * set_screen_ht
 *
 * Functionality:
 *	1. Set the global variable screen_ht to the actual height minus 10.
 *
 * Notes:
 *	The global screen_ht refers to the number of choices we display
 *	when presenting a menu. We subtract 10 from the actual screen
 *	height to deal with menu headers and prompts plus a little 
 *	breathing room.
 *	If we cannot get the actual window height or it is a tiny window
 *	then just return since screen_ht was initialized with a default value
 *	in cli_main().
 *
 * Returns:
 *	OK
 */

int
set_screen_ht() {

#ifndef DONT_USE_STTY

	struct winsize size;
	int i;

	if ((i = open("/dev/tty", 0)) < 0)   return(RC_OK);
	if (ioctl(i, TIOCGWINSZ, &size) < 0) return(RC_OK);

	/*
	 * No negative screen ht's
  	 */
	if (size.ws_row > 10) screen_ht = size.ws_row - 10;
#endif

	return(RC_OK);
}
