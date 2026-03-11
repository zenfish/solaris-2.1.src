#ident   "@(#)ad_test.c 1.17 92/10/15 SMI"

/*
 * Copyright (C) 1992 by Sun Microsystems, Inc.
 */

#include <stdio.h>
#include <fcntl.h>
#include <signal.h>
#include <stropts.h>
#include <sys/types.h>
#include <sys/errno.h>
#include <sys/file.h>
#include <sys/ioctl.h>
#include <sys/asynch.h>
#include <sys/isdnio.h>

#include "sdrtns.h"
#include "../../../lib/include/libonline.h"

#include "isdn.h"
#include "globals.h"


/*
 * This test checks that "/dev/isdn/#/nt/mgt" can activate and deactivate
 * the ISDN interfaces.  It then checks that "/dev/isdn/#/te/mgt" can
 * activate the ISDN interfaces.  "#" is the unit number of the device.
 */
int
ad_test()
{
	int	i;

	send_message(0, VERBOSE, "\nRunning activation/deactivation test...");

	/*
	 * Make sure that TE and NT are not activated initially
	 */
	initial_state(TE_MGT);
	initial_state(NT_MGT);
/*
*/
	/*
	 * set activation timers (5 seconds)
	 */
	set_timer(TE_MGT, ISDN_PARAM_TE_T103, 5000, "TE T103");
	set_timer(NT_MGT, ISDN_PARAM_NT_T101, 5000, "NT T101");

	/*
	 * try to activate with nt
	do_ad(NT_MGT, "activate", "ISDN_PH_ACTIVATE_REQ", ISDN_PH_ACTIVATE_REQ, ISDN_ACTIVATED);
	 */

	/*
	 * try to deactivate with nt
	do_ad(NT_MGT, "deactivate", "ISDN_MPH_DEACTIVATE_REQ", ISDN_MPH_DEACTIVATE_REQ, ISDN_DEACTIVATED);
	 */

	/*
	 * try to activate with te
	 */
	do_ad(TE_MGT, "activate", "ISDN_PH_ACTIVATE_REQ", ISDN_PH_ACTIVATE_REQ, ISDN_ACTIVATED);
}

