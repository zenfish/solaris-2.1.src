#ident "@(#)ui_delete.c 1.3 91/12/10 SMI"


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

static Field_desc deleteinfo[] = {
        {TAG(HOST_NAME),  NULL, 32, MAX_HOSTNAME, -1, -1, O_STATIC | O_AUTOSKIP},
};

static  Menu_desc       confirm_delete[] = {
        {TAG(YES),  NULL},
        {TAG(NO),  NULL},
};


int
prompt_deleteinfo(hostname)
        char	*hostname;
{
	Field_desc      *a = &deleteinfo[0];
	Info_header     header_info;

	deleteinfo[0].value = hostname;

        /* Set up header structure */
        header_info.numstr = 1;
        header_info.substrings[0].msgid = TAG(ENTER_DELETE_INFO);

        do_form(TAG(BLANK_LINE), a,
                sizeof (deleteinfo) / sizeof (Field_desc),
                TAG(MULTI_FIELD_INTERACTION),
                header_info);

	if(return_to_main == TRUE)
		return(RETURN_TO_MAIN);
	else
		return(CONTINUE);
}



int
prompt_reallydelete(really_delete_selection)
        int *really_delete_selection;
{
        int delete_itemp = 0;
        Info_header     header_info;

        /* Set up header structure */
        header_info.numstr = 1;
        header_info.substrings[0].msgid = TAG(CONFIRM_DELETE);

        delete_itemp = do_menu(TAG(BLANK_LINE), confirm_delete,
                sizeof (confirm_delete) / sizeof (Menu_desc),
                TAG(STANDARD_MENU_INTERACTION),
                delete_itemp,
                header_info);   

        switch (confirm_delete[delete_itemp].msgid) {

        case TAG(YES):
                *really_delete_selection = TRUE;
                break;

        case TAG(NO):
        default :   
                *really_delete_selection = FALSE;
                break;
 
        }
 
        if(return_to_main == TRUE)
                return(RETURN_TO_MAIN);
        else
                return(CONTINUE);
}

