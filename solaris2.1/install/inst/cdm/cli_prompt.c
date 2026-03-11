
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
#include <ctype.h>
#ifdef SVR4
#include <memory.h>
#endif
#include "cli_defs.h"
#include "cli_strings.h"

/*
 *  Functions defined in this module.
 */
int get_response();
int prompt();
int getyn();
char *get_menu_item();
int get_menu_choice();
void ask_continue();

/* 
 * Global variable
 */
extern int screen_ht;		/* Actual screen height minus 10. */


/*
 * get_response
 *
 * Functionality:
 *	1. Get characters from stdin and place them in buf until a
 *	   newline is read.
 *	2. Check for non-printable characters.
 *	3. Check for buffer overflow.
 *
 * Input parameters:
 *	buf - Pointer to a character buffer.
 *
 * Returns:
 *	True or false if an error condition is detected.
 */

int
get_response(buf)
char *buf;
{
	char *cp, c, err_string[LINE_SIZ];
	int error = FALSE;

	cp = buf;
	*cp = '\0';
	while ( (c = (unsigned char) getc(stdin)) != '\n' ) {
		if ((cp - buf) >= (MAX_IN_CHAR - 1 )) {
			strcpy(err_string, ERR_TOO_MUCH_IN);
			cp = buf;
			error = TRUE;
		}
		if (c == EOF) clearerr(stdin);
		if (!isprint(c)) {
			strcpy(err_string, ERR_NON_PRINT);
			error = TRUE;
		}
		*cp++ = c;
	}
	*cp='\0';
	if (error) {
		error_msg(err_string, NULL);
		return (FALSE);
	}
	return(TRUE);
}
	
/*
 * prompt
 *
 * Functionality:
 *	1. Print a message and prompt the user for a response.
 *
 * Input Parameters:
 *	mssg - A pointer to a message which will be printed.
 *	answer - A pointer to an area where the answer will be put.
 *
 * Returns:
 *	OK or QUIT. 
 */
	
int
prompt(mssg, answer)
char *mssg, *answer;
{
	char mssg_buf[BUFSIZ];

	strcpy(mssg_buf, mssg);
	strcat(mssg_buf, PROMPT_RETURN_FOR_MENU);
	printf("\n%s", mssg_buf);

	while (!get_response(answer)) printf("\n%s", mssg_buf);
			
	printf("\n");

	if (*answer == '\0') return (RC_QUIT);

	return (RC_OK);

}
		
/*
 * getyn
 *
 * Functionality:
 *	1. Print a message and prompt the user for a y/n response.
 *
 * Input Parameters:
 *	mssg - A pointer to a message which will be printed.
 *
 * Returns:
 *	TRUE if user answered yes and FALSE if they answered no.
 */

int
getyn(mssg)
char *mssg;
{
	char answer[MAX_IN_CHAR];
		
	while ( TRUE ) {
		printf("%s   ", mssg);
		if (!get_response(answer)) continue;
			
		switch (*answer) {
		case 'y':
		case 'Y':
			return (TRUE);
			break;
		case 'n':
		case 'N':
			return (FALSE);
			break;
		default:
			error_msg (ERR_YN, NULL);
			continue;
		}
	}
}

/*
 * get_menu_item
 *
 * Functionality:
 *	1. Set menu prompts using set_menu_info(). 
 *	2. Create a menu from the item list passed in.
 *	3. Prompt the user for a choice.
 *	4. Verify choice.
 *
 * Input Parameters:
 *	item_list - An array of character pointers. Each string becomes
 *		    a menu choice.
 *	menu_ident - Identifier indicating which menu is being built.
 *		     This is passed to set_menu_info.
 *
 * Notes:
 *	We deal with menu's which need more than one screen to display.
 *	We use the global variable screen_ht which is the actual screen
 *	height minus 10 to allow for the banner, prompt plus a little
 *	breathing room.
 *
 * Returns:
 *	NULL or a pointer to the string they chose.
 */

char *
get_menu_item(item_list, menu_ident) 
char *item_list[];
int menu_ident;
{
	int choice, i, pg_cnt = 0, num_menu_items, more_menu = TRUE;
	char *cptr, menu_buf[MENU_SIZ], answer[MAX_IN_CHAR], cbuf[MAX_IN_CHAR];
	char banner[LINE_SIZ], prompt_more_items[LINE_SIZ], prompt[LINE_SIZ];
	char *add_number_to_line();

	/*
   	 *  Set menu prompt information.
	 */
	set_menu_info(banner, prompt_more_items, prompt, menu_ident);

	/*
	 *  Count how many items we have.
	 */
	for(i = 0; item_list[i]; i++);
	num_menu_items = i;

	if (num_menu_items == 0) return(NULL);

	i = 0;
	while (more_menu) {

		if (pg_cnt == 0) strcpy(menu_buf, banner);

		cptr = menu_buf + strlen(menu_buf);
		strcat(cptr, add_number_to_line((i+1), item_list[i]));

		pg_cnt++; i++;
			
		if (i >= num_menu_items) more_menu = FALSE;
		else if (pg_cnt <= screen_ht) continue;

		if (more_menu)
			strcat(menu_buf, prompt_more_items);
		else
			strcat(menu_buf, prompt);

		while (TRUE) {
#ifdef SVR4
			memset(answer, '\0', sizeof(answer));
#else
			bzero(answer, sizeof(answer));
#endif

			printf("\n%s", menu_buf);

			if (!get_response(answer)) continue;
			
			if ((*answer == 'q') || (*answer == 'Q')) return(NULL);

			/*
			 *  User hit <Return>.
			 */
			if (*answer == '\0') {
				if (more_menu) break;
				else continue;
			}
			/*
			 *  Validate choice and return if ok.
			 */
			if (( sscanf(answer, "%u %s", &choice, cbuf) == 1) && 
				(choice <= num_menu_items) && (choice > 0)) {
				return (item_list[--choice]);
			}
			printf("\n%s: %s\n", answer, ERR_INVALID_CHOICE);
		}

		/*
		 *  We have more menu choices to show.
		 */
		pg_cnt = 0;
#ifdef SVR4
		memset(menu_buf, '\0', sizeof(menu_buf));
#else
		bzero(menu_buf, sizeof(menu_buf));
#endif
        }
}


/*
 * get_menu_number
 *
 * Functionality:
 *	1. Set menu prompts using set_menu_info(). 
 *	2. Create a menu from the item list passed in.
 *	3. Prompt the user for a choice.
 *	4. Verify choice.
 *
 * Input Parameters:
 *	item_list - An array of character pointers. Each string becomes
 *		    a menu choice.
 *	menu_ident - Identifier indicating which menu is being built.
 *		     This is passed to set_menu_info.
 *
 * Notes:
 *	We deal with menu's which need more than one screen to display.
 *	We use the global variable screen_ht which is the actual screen
 *	height minus 10 to allow for the banner, prompt plus a little
 *	breathing room.
 *
 * Returns:
 *	QUIT or the index in item_list[] corresponding to their choice.
 */

int
get_menu_number(item_list, menu_ident) 
char *item_list[];
int menu_ident;
{
	int choice, i, pg_cnt = 0, num_menu_items, more_menu = TRUE;
	char menu_buf[MENU_SIZ], answer[MAX_IN_CHAR], cbuf[MAX_IN_CHAR], *cptr;
	char banner[LINE_SIZ], prompt_more_items[LINE_SIZ], prompt[LINE_SIZ];
	char *add_number_to_line();


	set_menu_info(banner, prompt_more_items, prompt, menu_ident);

	for(i = 0; item_list[i]; i++);
	num_menu_items = i;

	if (num_menu_items == 0) return(RC_FAIL);

	i = 0;
	while (more_menu) {

		if (pg_cnt == 0) strcpy(menu_buf, banner);

		cptr = menu_buf + strlen(menu_buf);
		strcat(cptr, add_number_to_line((i+1), item_list[i]));

		pg_cnt++; i++;
			
		if (i >= num_menu_items) more_menu = FALSE;
		else if (pg_cnt <= screen_ht) continue;

		if (more_menu)
			strcat(menu_buf, prompt_more_items);
		else
			strcat(menu_buf, prompt);

		while (TRUE) {
#ifdef SVR4
			memset(answer, '\0', sizeof(answer));
#else
			bzero(answer, sizeof(answer));
#endif

			printf("\n%s", menu_buf);

			if (!get_response(answer)) continue;
			
			if ((*answer == 'q') || (*answer == 'Q')) 
				return(RC_QUIT);

			/*
			 *  User hit <Return>.
			 */
			if (*answer == '\0') {
				if (more_menu) break;
				else continue;
			}

			/*
			 * Validate user's choice and return if ok.
			 */
			if (( sscanf(answer, "%u %s", &choice, cbuf) == 1) && 
				(choice <= num_menu_items) && (choice > 0)) {
				return (--choice);
			}
			printf("\n%s: %s\n", answer, ERR_INVALID_CHOICE);
		}

		/*
		 *  We have more menu to show.
		 */
		pg_cnt = 0;
#ifdef SVR4
		memset(menu_buf, '\0', sizeof(menu_buf));
#else
		bzero(menu_buf, sizeof(menu_buf));
#endif
        }
}

/*
 * ask_continue
 *
 * Functionality:
 *	1. Ask the user to enter any key to continue. 
 */

void
ask_continue() {
	char c[MAX_IN_CHAR];

	printf("\n%s", PROMPT_CONTINUE);
	get_response(c);
	
	printf("\n");
}
