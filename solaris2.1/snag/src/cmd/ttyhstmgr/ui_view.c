#ident "@(#)ui_view.c 1.3 91/12/10 SMI"

/*
 *  Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
 */



/*
 */

#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/param.h>
#include <sys/errno.h>
#include "tthostmgr.h"

/*
 * Local variables
 */

/*
 * Local routines
 */

/*
 * Externals referenced.
 */
extern	int	errno;
extern	int	return_to_main;

static Field_desc viewinfo[] = {
        {TAG(HOST_NAME),  NULL, 32, MAX_HOSTNAME, -1, -1, O_STATIC | O_AUTOSKIP},
};

int
prompt_viewinfo(hostname)
        char	*hostname;
{
	Field_desc      *a = &viewinfo[0];
	Info_header     header_info;

	viewinfo[0].value = hostname;

        /* Set up header structure */
        header_info.numstr = 1;
        header_info.substrings[0].msgid = TAG(ENTER_VIEW_INFO);

        do_form(TAG(BLANK_LINE), a,
                sizeof (viewinfo) / sizeof (Field_desc),
                TAG(SINGLE_FIELD_INTERACTION),
                header_info);

	if(return_to_main == TRUE)
		return(RETURN_TO_MAIN);
	else
		return(CONTINUE);
}

#define START_ROW	0


int
display_hostinfo(hostname,type,ip_addr,ether_addr,tz,install_host,
	file_server,rootdir,swap_path,core_path)
	char *hostname,*type,*ip_addr,*ether_addr,*tz,*install_host;
        char *file_server,*rootdir,*swap_path,*core_path;
{
	int row = 0;
	int	current_line, numlines,j;
	char	tmp[MAXPATHLEN];

	clear();

	/* Print header */
	current_line = START_ROW;
 	j = (COLS - strlen(SMSG(TAG(VIEW_INFO)))) / 2;
	print_message(SMSG(TAG(VIEW_INFO)), current_line, &numlines, j);
	current_line = current_line + numlines;
	print_message(SMSG(TAG(BLANK_LINE)), current_line, &numlines, 0);
	current_line = current_line + numlines;

	if(*hostname != NULL) {

		sprintf(tmp,SMSG(TAG(VIEW_HOST_NAME)),hostname);
		print_message(tmp, current_line, &numlines, 0);
		current_line = current_line + numlines;
	}

	/* Put out a blank line */
	print_message(SMSG(TAG(BLANK_LINE)), current_line, &numlines, 0);
	current_line = current_line + numlines;
	if(*type != NULL) {

		sprintf(tmp,SMSG(TAG(VIEW_CLIENT_TYPE)),type);
		print_message(tmp, current_line, &numlines, 0);
		current_line = current_line + numlines;
	}
	if(*ip_addr != NULL) {

		sprintf(tmp,SMSG(TAG(VIEW_IP_ADDR)),ip_addr);
		print_message(tmp, current_line, &numlines, 0);
		current_line = current_line + numlines;
	}
	if(*ether_addr != NULL) {

		sprintf(tmp,SMSG(TAG(VIEW_ETHER_ADDR)),ether_addr);
		print_message(tmp, current_line, &numlines, 0);
		current_line = current_line + numlines;
	}
	if(*tz != NULL) {

		sprintf(tmp,SMSG(TAG(VIEW_TZ)),tz);
		print_message(tmp, current_line, &numlines, 0);
		current_line = current_line + numlines;
	}
	if(*install_host != NULL) {

		sprintf(tmp,SMSG(TAG(VIEW_MEDIA_SERVER)),install_host);
		print_message(tmp, current_line, &numlines, 0);
		current_line = current_line + numlines;
	}
	if(*file_server != NULL) {

		sprintf(tmp,SMSG(TAG(VIEW_FILE_SERVER)),file_server);
		print_message(tmp, current_line, &numlines, 0);
		current_line = current_line + numlines;
	}
	if(*rootdir != NULL) {

		sprintf(tmp,SMSG(TAG(VIEW_ROOT_PATH)),rootdir);
		print_message(tmp, current_line, &numlines, 0);
		current_line = current_line + numlines;
	}
	if(*swap_path != NULL) {

		sprintf(tmp,SMSG(TAG(VIEW_SWAP_PATH)),swap_path);
		print_message(tmp, current_line, &numlines, 0);
		current_line = current_line + numlines;
	}
	if(*core_path != NULL) {

		sprintf(tmp,SMSG(TAG(VIEW_CORE_PATH)),core_path);
		print_message(tmp, current_line, &numlines, 0);
		current_line = current_line + numlines;
	}
	prompt_error(TAG(BLANK_LINE), &current_line, TAG(BLANK_LINE), NULL);
}














