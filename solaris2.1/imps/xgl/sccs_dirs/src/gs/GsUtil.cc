/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)GsUtil.cc	1.8	92/10/23 SMI"	/* SOURCE	*/

//
//  GsUtil.cc:
//      Utilities for dealing with the GPSI interface to the GS frame buffer.
//

#include "stdlib.h"
#include <unistd.h>			// required by ioctl()
// #include <sys/types.h>  TODO remove
#include <sys/ioctl.h>

#ifdef _SOLARIS1
#include <sun/gpio.h>
// #include <pixrect/gp1cmds.h>
#else
#include <sys/gpio.h>
// #include <sys/gp1cmds.h>
#endif

#include "xgl/xgl.h"

//
// GP ioctl wrappers
//

int xgli_gs_gpsi_kern_gp_restart(int fd, int flag)
{
	return ioctl(fd, GP1IO_CHK_GP, (caddr_t)&flag);
}

int xgli_gs_gpsi_get_static_block(int fd)
{
	int block = 0;

	if (ioctl(fd, GP1IO_GET_STATIC_BLOCK, (caddr_t)&block) >= 0)
	    return block;
	else
	    return  -1;
}


int xgli_gs_gpsi_free_static_block(int fd, int block)
{
	return ioctl(fd, GP1IO_FREE_STATIC_BLOCK, (caddr_t)&block);
}

int xgli_gs_gpsi_get_restart_count(int fd)
{
	int count = 0;

	if (ioctl(fd, GP1IO_GET_RESTART_COUNT, (caddr_t)&count) >= 0)
	    return count;
	else
	    return  -1;
}


void print_matrix(Xgl_matrix_f3d m)
{
    register   i, j;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++)
	    printf("%3.5f ", m[i][j]);
	putchar('\n');
    }
}
