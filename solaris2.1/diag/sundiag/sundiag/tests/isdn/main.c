#ident   "@(#)main.c 1.15 92/10/15 SMI"

/*
 * Copyright (C) 1992 by Sun Microsystems, Inc.
 */


#include <stdio.h>
#include <signal.h>
#include <sys/isdnio.h>

#include "sdrtns.h"
#include "../../../lib/include/libonline.h"

#include "isdn.h"
#include "globals.h"


main(argc, argv)
	int	argc;
	char	*argv[];
{
	int		i;
	
	versionid = "%I";
	device_name = "isdn0";

	err_flag = FALSE;

	/*
	 * init func_name for sundiag
	 */
	func_name = "main";

	/*
	 * sundiag initialization
	 */
	test_init(argc, argv, process_test_args, routine_usage, (char *)NULL);

	/*
	 * open all devices 
	 */
	open_isdn();

	/*
	 * run activation/deactivation test
	 */
	ad_test();
	
	/*
	 * get shared memory for parent and children
	 */
	init_shmem();

	/*
	 * run local loopback test
	 */
	ll_test();

	/*
	 * run read/write test
	 */
	rw_test();

	/*
	 * close devices and free up memory
	 */
	clean_up();

	if (err_flag)
		exit (1);

	test_end();
}

