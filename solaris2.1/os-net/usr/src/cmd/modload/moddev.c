#ident	"@(#)moddev.c	1.2	91/09/24 SMI"

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#include <sys/types.h>
#include <stdio.h>
#include <sys/modctl.h>
#include <sys/errno.h>


/*
 * Return the last available device major number in the range of major
 * numbers.
 */
main()
{
	extern errno;
	int last_dev;

		if (modctl(MODRESERVED, NULL, &last_dev) < 0) {
			error("can't get reserved device information");
		}
	printf("%d\n", last_dev);
	return (0);
}
