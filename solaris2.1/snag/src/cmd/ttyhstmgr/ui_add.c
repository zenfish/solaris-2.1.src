#ident "@(#)ui_add.c 1.5 92/08/12 SMI"


/*
 *  Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
 */



/*
 * Routines for displaying screens needing in adding a host configuration.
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
static  Menu_desc       client_type[] = {
        {TAG(STANDALONE),  NULL},
        {TAG(DISKLESS),  NULL},
        {TAG(DATALESS),  NULL},
};

static Field_desc netinfo[] = {
        {TAG(HOST_NAME),  NULL, 32, MAX_HOSTNAME, -1, -1, O_STATIC | O_AUTOSKIP},
        {TAG(ETHER_ADDR),  NULL, MAX_IPADDR+2, MAX_IPADDR+2, -1, -1, O_STATIC | O_AUTOSKIP},
        {TAG(IP_ADDR),  NULL, MAX_IPADDR, MAX_IPADDR, -1, -1, O_STATIC | O_AUTOSKIP},
};

static  Menu_desc       remote_install[] = {
        {TAG(YES),  NULL},
        {TAG(NO),  NULL},
};

static Field_desc remoteinfo[] = {
        {TAG(MEDIA_SERVER),  NULL, 32, MAX_HOSTNAME, -1, -1, O_STATIC | O_AUTOSKIP},
        {TAG(OS_RELEASE),  NULL, 32, MAX_OS_RELEASE, -1, -1, O_STATIC | O_AUTOSKIP},
};

static Field_desc disklessinfo[] = {
        {TAG(FILE_SERVER),  NULL, 32, MAX_HOSTNAME, -1, -1, O_STATIC | O_AUTOSKIP},
        {TAG(OS_RELEASE),  NULL, 32, MAX_OS_RELEASE, -1, -1, O_STATIC | O_AUTOSKIP},
        {TAG(ROOT_PATH),  NULL, 32, MAXPATHLEN, -1, -1, O_STATIC | O_AUTOSKIP},
        {TAG(SWAP_PATH),  NULL, 32, MAXPATHLEN, -1, -1, O_STATIC | O_AUTOSKIP},
        {TAG(SWAP_SIZE),  NULL, 3, MAX_SIZE, -1, -1, O_STATIC | O_AUTOSKIP},
};

static Field_desc more_disklessinfo[] = {
        {TAG(CORE_PATH),  NULL, 32, MAXPATHLEN, -1, -1, O_STATIC | O_AUTOSKIP},
        {TAG(CORE_SIZE),  NULL, 3, MAX_SIZE, -1, -1, O_STATIC | O_AUTOSKIP},
};

static Field_desc fourx_disklessinfo[] = {
        {TAG(TERM_TYPE),  NULL, 10, MAX_TERM, -1, -1, O_STATIC | O_AUTOSKIP},
};

static Field_desc datalessinfo[] = {
        {TAG(FILE_SERVER),  NULL, 32, MAX_HOSTNAME, -1, -1, O_STATIC | O_AUTOSKIP},
        {TAG(OS_RELEASE),  NULL, 32, MAX_OS_RELEASE, -1, -1, O_STATIC | O_AUTOSKIP},
};


/*
 * Local routines
 */

/*
 * Externals referenced.
 */
extern	int	errno;
extern	int	return_to_main;

/*
 * Display first add screen. This requires the user to specify their
 * client type.
 */
int
prompt_client_type(cl_type_selection)
	int	*cl_type_selection;
{
        int clienttype_itemp=0;
        Info_header     header_info;
 
        /* Set up header structure */
        header_info.numstr = 1;
        header_info.substrings[0].msgid = TAG(ENTER_CLIENT_INFO);

        clienttype_itemp = do_menu(TAG(BLANK_LINE), client_type,
                sizeof (client_type) / sizeof (Menu_desc),
                TAG(STANDARD_MENU_INTERACTION),
                clienttype_itemp,
                header_info);

        switch (client_type[clienttype_itemp].msgid) {

        case TAG(STANDALONE):
                *cl_type_selection = STANDALONE;
                break;

        case TAG(DISKLESS):
                *cl_type_selection = DISKLESS;
                break;

        case TAG(DATALESS):
        default :
                *cl_type_selection = DATALESS;
                break;
        }
	if(return_to_main == TRUE)
		return(RETURN_TO_MAIN);
	else
		return(CONTINUE);

}

/*
 * Display second add screen. This deals with getting the host configuration
 * information that is common across all client types.
 */

int
prompt_netinfo(hostname, ip_addr, ether_addr)
        char *hostname, *ether_addr, *ip_addr;
{
	Field_desc      *a = &netinfo[0];
        Info_header     header_info;

	netinfo[0].value = hostname;
	netinfo[1].value = ether_addr;
	netinfo[2].value = ip_addr;
 
        /* Set up header structure */
        header_info.numstr = 1;
        header_info.substrings[0].msgid = TAG(ENTER_NET_INFO);

        do_form(TAG(BLANK_LINE), a,
                sizeof (netinfo) / sizeof (Field_desc),
                TAG(MULTI_FIELD_INTERACTION),
                header_info);

	if(return_to_main == TRUE)
		return(RETURN_TO_MAIN);
	else
		return(CONTINUE);
}


/*
 * Ask the user if they want to set for remote install
 */
int
prompt_netinstall(net_install_selection)
	int *net_install_selection;
{
        int netinstall_itemp=0;
        Info_header     header_info;

        /* Set up header structure */
        header_info.numstr = 1;
        header_info.substrings[0].msgid = TAG(ENTER_REMOTE_INFO);

        netinstall_itemp = do_menu(TAG(BLANK_LINE), remote_install,
                sizeof (remote_install) / sizeof (Menu_desc),
                TAG(STANDARD_MENU_INTERACTION),
                netinstall_itemp,
                header_info);

        switch (remote_install[netinstall_itemp].msgid) {

        case TAG(YES):
                *net_install_selection = INSTALL_REMOTE;
		break;

        case TAG(NO):
        default :
                *net_install_selection = INSTALL_LOCAL;
		break;

        }

	if(return_to_main == TRUE)
		return(RETURN_TO_MAIN);
	else
		return(CONTINUE);

}

int
prompt_remoteinfo(media_server, os_release)
        char *media_server, *os_release;
{
	Field_desc      *a = &remoteinfo[0];
        Info_header     header_info;

	remoteinfo[0].value = media_server;
	remoteinfo[1].value = os_release;

        /* Set up header structure */
        header_info.numstr = 1;
        header_info.substrings[0].msgid = TAG(ENTER_INSTALL_HOST);

        do_form(TAG(BLANK_LINE), a,
                sizeof (remoteinfo) / sizeof (Field_desc),
                TAG(MULTI_FIELD_INTERACTION),
                header_info);

	if(return_to_main == TRUE)
		return(RETURN_TO_MAIN);
	else
		return(CONTINUE);
}


int
prompt_diskless(file_server, os_release, root_path,
		swap_path, swap_size)
        char *file_server, *os_release, *root_path;
	char *swap_path, *swap_size;
{
	Field_desc      *a = &disklessinfo[0];
        Info_header     header_info;

	disklessinfo[0].value = file_server;
	disklessinfo[1].value = os_release;
	disklessinfo[2].value = root_path;
	disklessinfo[3].value = swap_path;
	disklessinfo[4].value = swap_size;

        /* Set up header structure */
        header_info.numstr = 1;
        header_info.substrings[0].msgid = TAG(ENTER_DISKLESS);
 
        do_form(TAG(BLANK_LINE), a,
                sizeof (disklessinfo) / sizeof (Field_desc),
                TAG(MULTI_FIELD_INTERACTION),
                header_info);

	if(return_to_main == TRUE)
		return(RETURN_TO_MAIN);
	else
		return(CONTINUE);
}

/*
 * Following subroutine is unused.  5.0 always writes
 * core files into "swap" space.  It's not useful or
 * even meaningful to set up a separate place for dumps
 * or to point at it with the dump= keyword in bootparams.
 *
 * The code is still here and still enabled simply because
 * it's too much work to remove it and all the data it
 * refers to and be sure not to break anything else.  
 */
int
prompt_morediskless(core_path, core_size)
        char *core_path, *core_size;
{
	Field_desc      *a = &more_disklessinfo[0];
        Info_header     header_info; 
 
	more_disklessinfo[0].value = core_path;
	more_disklessinfo[1].value = core_size;
 
        /* Set up header structure */ 
        header_info.numstr = 1; 
        header_info.substrings[0].msgid = TAG(ENTER_MORE_DISKLESS);
  
        do_form(TAG(BLANK_LINE), a, 
                sizeof (more_disklessinfo) / sizeof (Field_desc), 
                TAG(MULTI_FIELD_INTERACTION), 
                header_info);

	if(return_to_main == TRUE)
		return(RETURN_TO_MAIN);
	else
		return(CONTINUE);
}


int
prompt_termtype(term_type)
        char *term_type;
{
	Field_desc      *a = &fourx_disklessinfo[0];
        Info_header     header_info;  

	fourx_disklessinfo[0].value = term_type;
 
        /* Set up header structure */  
        header_info.numstr = 1;  
        header_info.substrings[0].msgid = TAG(ENTER_MORE_DISKLESS);
   
        do_form(TAG(BLANK_LINE), a,  
                sizeof (fourx_disklessinfo) / sizeof (Field_desc), 
                TAG(MULTI_FIELD_INTERACTION),  
                header_info);

	if(return_to_main == TRUE)
		return(RETURN_TO_MAIN);
	else
		return(CONTINUE);
}



int
prompt_dataless(file_server, os_release)
        char *file_server, *os_release;
{
	Field_desc      *a = &datalessinfo[0];
        Info_header     header_info;   
 
	datalessinfo[0].value = file_server;
	datalessinfo[1].value = os_release;
  
        /* Set up header structure */   
        header_info.numstr = 1;   
        header_info.substrings[0].msgid = TAG(ENTER_DATALESS);
    
        do_form(TAG(BLANK_LINE), a,   
                sizeof (datalessinfo) / sizeof (Field_desc),  
                TAG(MULTI_FIELD_INTERACTION),  
                header_info); 

	if(return_to_main == TRUE)
		return(RETURN_TO_MAIN);
	else
		return(CONTINUE);
}

