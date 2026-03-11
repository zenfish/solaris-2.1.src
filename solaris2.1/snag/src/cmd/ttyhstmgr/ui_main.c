#ident "@(#)ui_main.c 1.5 92/06/16 SMI"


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
#include <tthostmgr.h>

/*
 * Local variables
 */
static Menu_desc actions[] = {
        {TAG(ADD),  NULL},
        {TAG(VIEW),  NULL},
        {TAG(DELETE),  NULL},
        {TAG(RETURN_TO_WELCOME),  NULL},
        {TAG(EXIT),  NULL},
};

static Menu_desc nis_actions[] = {
        {TAG(VIEW),  NULL},
        {TAG(RETURN_TO_WELCOME),  NULL},
        {TAG(EXIT),  NULL},
};

static Menu_desc name_service_items[] = {
        {TAG(NIS_PLUS),  NULL},
        {TAG(NIS),  NULL},
        {TAG(UFS),  NULL},
        {TAG(EXIT),  NULL},
};

static Field_desc nameserver_info[] = {
        {TAG(NAME_SERVER),  NULL, 32, MAX_HOSTNAME, -1, -1, O_STATIC | O_AUTOSKIP},
};

static Field_desc domain_info[] = {
        {TAG(DOMAIN),  NULL, 32, MAX_DOMAINNAME, -1, -1, O_STATIC | O_AUTOSKIP},
};



/*
 * Local routines
 */

/*
 * Externals referenced.
 */
extern	int	errno;


/*
 * Displays the main selections for ttytool.
 */
int
prompt_whatfunction(function_itemp, name_service)
        int *function_itemp;
	int	name_service;
{
        Info_header     header_info;
	int		tmp;

        /* Set up header structure */
        header_info.numstr = 1;
	header_info.substrings[0].msgid = TAG(SELECT_ACTION);

	if(name_service != NIS) {
        	*function_itemp = do_menu(TAG(MAIN_MENU), actions,
                	sizeof (actions) / sizeof (Menu_desc), 
			TAG(SHORT_MENU_INTERACTION),
			*function_itemp,
			header_info);
        	tmp = actions[*function_itemp].msgid;
	} else {
        	*function_itemp = do_menu(TAG(MAIN_MENU), nis_actions,
                	sizeof (nis_actions) / sizeof (Menu_desc), 
			TAG(SHORT_MENU_INTERACTION),
			*function_itemp,
			header_info);
        	tmp = nis_actions[*function_itemp].msgid;
	}
 
        switch (tmp) {

        case TAG(ADD):
                return (ACTION_ADD);

        case TAG(VIEW):
                return (ACTION_VIEW);

        case TAG(DELETE):
                return (ACTION_DELETE);

        case TAG(RETURN_TO_WELCOME):
                return (ACTION_RETURN);

        case TAG(EXIT):
        default :
                return (ACTION_EXIT);
        }

}

int
prompt_ns(nameservice_itemp)
        int *nameservice_itemp;
{
        Info_header     header_info;

        /* Set up header structure */
        header_info.numstr = 1;
	header_info.substrings[0].msgid = TAG(SELECT_NAME_SERVICE);

        *nameservice_itemp = do_menu(TAG(WELCOME), 
		name_service_items,
                sizeof (name_service_items) / sizeof (Menu_desc), 
		TAG(SHORT_MENU_INTERACTION),
		*nameservice_itemp,
		header_info);
 
        switch (name_service_items[*nameservice_itemp].msgid) {
 

        case TAG(UFS):
                return (UFS);

        case TAG(NIS):
                return (NIS);

        case TAG(NIS_PLUS):
                return (NIS_PLUS);

        case TAG(EXIT):
        default :
                return (NS_EXIT);
        }

}


void
prompt_nameserver(name_server)
        char *name_server;
{
	Field_desc      *a = &nameserver_info[0];
	Info_header     header_info;

	nameserver_info[0].value = name_server;

	 /* Set up header structure */
        header_info.numstr = 1;
        header_info.substrings[0].msgid = TAG(ENTER_NAME_SERVER);

        do_form(TAG(BLANK_LINE), a,
                sizeof (nameserver_info) / sizeof (Field_desc),
                TAG(SHORT_SINGLE_FIELD_INTERACTION),
                header_info);
}


void
prompt_domainname(domainname)
        char *domainname;
{
	Field_desc      *a = &domain_info[0];
	Info_header     header_info;

	domain_info[0].value = domainname;

	 /* Set up header structure */
        header_info.numstr = 1;
        header_info.substrings[0].msgid = TAG(ENTER_DOMAINNAME);

        do_form(TAG(BLANK_LINE), a,
                sizeof (domain_info) / sizeof (Field_desc),
                TAG(SHORT_SINGLE_FIELD_INTERACTION),
                header_info);
}

