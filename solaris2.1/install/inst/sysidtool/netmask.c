
/*
 *  Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
 */

/*
 *	File:		netmask.c
 *
 *	Description:	This file contains the routines needed to prompt
 *			the user as to whether or not the system being
 *			installed is standalone or connected to a network,
 *			and if networked, subnet information.
 */

#pragma	ident	"@(#)netmask.c	1.11	92/02/26 SMI"

#include <menu.h>
#include <form.h>
#include <ctype.h>
#include <string.h>
#include <malloc.h>
#include <sys/types.h>
#include "sysidtool.h"


/*
 * valid_ip_netmask:
 *
 *	ETI validation routine for checking the validity of an IP netmask.
 *	This routine is based on the one found in the libadmutil library
 *	of the administrative class hierarchy.
 */

#define valid_ip_fmt(ia, a, ap) (sscanf(ia, "%d.%d.%d.%d%n", &a[0], &a[1], &a[2], &a[3], ap) == 4)

static
int 
#ifdef __STDC__

valid_ip_netmask(FIELD *f, char *arg)

#else

valid_ip_netmask(f, arg)
	FIELD *f;
	char *arg;

#endif
{
	char *netmask;
	char *mask_buf;
	int aa[4];
	int nbytes;
	char *cp;
	int i;

	/*
	 * Get the field value and remove leading and trailing spaces.
	 */

	mask_buf = strdup(field_buffer(f, 0));
	for (netmask = mask_buf; *netmask != NULL; netmask++) {
		if (!isspace( (int) *netmask )) {
			break;
		}
	}
	for (cp = (char *) (netmask + strlen(netmask) ); cp > netmask; cp--) {
		if (!isspace( (int) *(char *)(cp - 1) )) {
			break;
		}
	}
	*cp = NULL;

	/*
	 * Validate the netmask.
	 */

	if ((!valid_ip_fmt(netmask, aa, &nbytes)) || (nbytes != strlen(netmask))) {
		DISPLAY_ERR(MSG(FOUR_PART_NETMASK));
		free(mask_buf);
		return (FALSE);
	} else {
		for (i = 0; i < 4; i++)
			if (aa[i] > 255) {
				DISPLAY_ERR(MSG(MAX_NETMASK_PART));
				free(mask_buf);
				return (FALSE);
			}
		free(mask_buf);
		return (TRUE);
	}
}



/*
 * prompt_isit_subnet:
 *
 *	This routine is the client interface routine used for
 *	asking the user whether or not the network the system
 *	is being installed into is a subnetwork.
 *
 *	Input:  Address of integer holding the default menu item
 *		number.  This integer is updated to the user's
 *		actual selection.
 *
 *	Returns: 1 if it is a subnet, otherwise 0.
 */

static	Menu_desc	subnets[] = {
	{TAG(NO_THERE_ARE_NO_SUBNETS),	NULL},
	{TAG(YES_THERE_ARE_SUBNETS),	NULL},
};

int
#ifdef __STDC__
prompt_isit_subnet(int *subnet_itemp)
#else
prompt_isit_subnet(subnet_itemp)
	int *subnet_itemp;
#endif
{
	*subnet_itemp = do_menu(TAG(IS_THE_NETWORK_SUBNETTED), subnets,
		sizeof (subnets) / sizeof (Menu_desc), *subnet_itemp);

	switch (subnets[*subnet_itemp].msgid) {

	case TAG(YES_THERE_ARE_SUBNETS):
		return (1);

	case TAG(NO_THERE_ARE_NO_SUBNETS):
	default :
		return (0);
	}

}




/*
 * prompt_netmask:
 *
 *	This routine is the client interface routine used for
 *	retrieving the subnet mask from the user.
 *
 *	Input:  pointer to character buffer in which to place
 *		the subnet mask.
 */

static	Field_desc netmasks[] = {
	{TAG(NETMASK), NULL, 16,  MAX_NETMASK, -1, -1, O_AUTOSKIP | O_NULLOK | O_PASSOK, valid_ip_netmask}
};

void
#ifdef __STDC__

prompt_netmask(
	char	*netmask)

#else

prompt_netmask(netmask)
	char	*netmask;

#endif
{
	netmasks[0].value = netmask;
	(void) do_form(TAG(PLEASE_ENTER_THE_SUBNET_MASK), netmasks,
		sizeof (netmasks) / sizeof (Field_desc), 0, NULL);

}





/*
 * prompt_isit_standalone:
 *
 *	This routine is the client interface routine used for
 *	asking the user whether or not the system is being setup
 *	standalone or connected to a network.
 *
 *	Input:  Address of integer containing the default item to
 *		select in this menu.  This integer will be updated
 *		to the actual item selected by the user.
 *
 *	Returns: 1 if it is standalone, otherwise 0.
 */

static	Menu_desc	question[] = {
	{TAG(SYSTEM_IS_STANDALONE),	NULL},
	{TAG(SYSTEM_IS_NETWORKED),	NULL},
};

int
#ifdef __STDC__
prompt_isit_standalone(int *net_itemp)
#else
prompt_isit_standalone(net_itemp)
	int *net_itemp;
#endif
{
	*net_itemp = do_menu(TAG(IS_THE_SYSTEM_STANDALONE), question,
		sizeof (question) / sizeof (Menu_desc), *net_itemp);

	switch (question[*net_itemp].msgid) {

	case TAG(SYSTEM_IS_STANDALONE):
		return (1);

	case TAG(SYSTEM_IS_NETWORKED):
	default :
		return (0);
	}

}
