
/*
 *  Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
 */

#pragma	ident	"@(#)ws_is_cons.c	1.6	92/02/26 SMI"

#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include <sys/openpromio.h>

/*
 * Uses new openprom ioctl + macro definition which directly gives us the opposite of
 * the answer we're looking for.  So do a != on return to invert the sense.
 */

int
ws_is_cons()
{

	int fd;
	struct openpromio op;
	
	if ((fd = open("/dev/openprom", O_RDONLY)) < 0)
	        return (0);
	memset(&op, 0, sizeof (op));
	op.oprom_size = sizeof (char);
	if (ioctl(fd, OPROMGETCONS, &op) < 0) {
		close(fd);
		return (0);
	} else {
		close(fd);
		return (((op.oprom_array[0] & OPROMCONS_STDIN_IS_KBD)
			&& (op.oprom_array[0] & OPROMCONS_STDOUT_IS_FB)));
	}
}
