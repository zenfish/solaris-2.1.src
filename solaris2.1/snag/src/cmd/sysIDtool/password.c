
/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*	Copyright (c) 1987, 1988 Microsoft Corporation	*/
/*	  All Rights Reserved	*/

/*	This Module contains Proprietary Information of Microsoft  */
/*	Corporation and should be treated as Confidential.	   */

/*
 *  Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
 */


/*
 *	File:		password.c
 *
 *	Description:	This file contains the routines needed to prompt
 *			the user for the root password.  It returns both
 *			the clear-text password, and the encrypted password.
 */

#pragma	ident	"@(#)password.c	1.19	92/02/26 SMI"

#include <time.h>
#include <crypt.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <errno.h>
#include <ctype.h>
#include "sysidtool.h"

static	int	get_pw();

static	int		dialog_row;
static	int		prompt_row;
static	int		prompt_col;




/*
 * prompt_password:
 *
 *	This routine is the client interface routine used for
 *	retrieving the root password from the user.
 *
 *	Display a prompt that asks for a password.  Re-prompt to verify
 *	the password.  If the passwords do not match, start all over
 *	again.
 *
 *	Output: If successful, this routine returns a status of 0, copies
 *		the password to the string pointed to by passwd, and copies
 *		the encrypted password to the string pointed to by
 *		e_passwd.  If an error occurs, this routine returns -1.
 */

int
prompt_password(passwd, e_passwd)
char *passwd;
char *e_passwd;
{
	boolean_t done = B_FALSE;
	boolean_t needs_instructions = B_TRUE;
	char pw[MAX_PASSWORD+2];
	char pw2[MAX_PASSWORD+2];
	char *e_pw;
	time_t salt;
	char saltc[2];
	char *p;
	int i, n, m;

	*passwd = NULL;
	*e_passwd = NULL;

	/* Make sure libcurses has been initialized */
	(void) start_curses();

	/*
	 * Prompt for the root password, and re-prompt to verify that
	 * the password is correct.  Repeat the sequence until the
	 * password is correctly entered and verified.
	 */

	while (!done) {

		/* Do we need to display instructions? */
		if (needs_instructions) {
			clear();
			refresh();
			(void) print_message(MSG(PASSWORD_INSTRUCTION), 0, 0, &n);
			dialog_row = n;
			prompt_row = dialog_row;
			(void) print_message(MSG(PASSWORD_PROMPT),
				dialog_row, 0, &n);
			dialog_row += (n + 2);
			print_message(SYSID_MSGS(SYSID_SINGLE_FIELD_INTERACTION),
				dialog_row, 0, NULL);
			needs_instructions = B_FALSE;
		}

		/* Get the password - first try */
		p = MSG(PASSWORD_PROMPT);
		prompt_col = strlen(p);
		move(prompt_row, prompt_col);
		refresh();
		if (get_pw(pw) == -1) {
			clear();
			refresh();
			prompt_error(SYSID_PW_TOO_LONG);
			needs_instructions = B_TRUE;
			continue;
		}

		/* Get the password - second try */
		move(dialog_row, 0);
		clrtobot();
		print_message(SYSID_MSGS(SYSID_PW_REENTER), dialog_row, 0, NULL);
		print_message(SYSID_MSGS(SYSID_SINGLE_FIELD_INTERACTION),
				dialog_row + 3, 0, NULL);
		move(prompt_row, prompt_col);
		refresh();
		if ((get_pw(pw2) == -1) || (strcmp(pw, pw2) != 0)) {
			clear();
			refresh();
			prompt_error(SYSID_PW_MISMATCH);
			needs_instructions = B_TRUE;
			continue;
		}
	
		done = B_TRUE;
	}
	clear();
	refresh();

	strcpy(passwd, pw);

	/* Encrypt the password */
	if (*passwd != NULL) {
		time((time_t *)&salt);
		salt += (long)getpid();
		saltc[0] = salt & 077;
		saltc[1] = (salt >> 6) & 077;
		for (i = 0; i < 2; i++) {
			m = saltc[i] + '.';
			if (m > '9') m += 7;
			if (m > 'Z') m += 6;
			saltc[i] = m;
		}
		e_pw = crypt(pw, saltc);
		strcpy(e_passwd, e_pw);
	}

	return(0);
}



/*
 * get_pw
 *
 *	Read in the root password without echoing it.  Return the
 *	password at the location pointed to by passwd.  If successful,
 *	this routine returns 0.  If the password is too long, return -1.
 *
 *	passwd should point to a buffer at least MAX_PASSWORD+1 bytes long.
 */

static int
get_pw(passwd)
char *passwd;
{
	int	  i;
	char	  *cp;
	char	  c;

	i = 0;
	cp = passwd;

	/*
	 * Read characters up to a newline.
	 */

	while (B_TRUE) {

		c = (char)getch();

		/* Newline indicates end of password */
		if ((c == '\n') || (c == '\r')) {
			break;
		}

		/* Delete or backspace -- remove a character */
		if ((c == '\b') || (c == '\177')) {
			if (i > 0) {
				i--;
				cp--;
			}
			continue;
		}

		/* Control-U -- delete entire line */
		if (c == 0x15) {
			i = 0;
			cp = passwd;
			continue;
		}

		/* Password too long? */
		if (i == MAX_PASSWORD) {
			return(-1);
		}

		/* Add the character to the password buffer */
		*cp++ = c;
		i++;
	}

	*cp = NULL;
	return(0);
}

