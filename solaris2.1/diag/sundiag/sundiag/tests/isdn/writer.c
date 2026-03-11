#ident   "@(#)writer.c 1.17 92/10/20 SMI"

/*
 * Copyright (C) 1992 by Sun Microsystems, Inc.
 */

#include <stdio.h>
#include <fcntl.h>
#include <stropts.h>
#include <malloc.h>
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
 * This is the writer process for each writer child which is
 * forked from the parent.  It writes "packet_count" number of
 * packets to the corresponding reader process.  The parent does
 * not communicate with the writers, it gets all the information
 * it needs from the readers.
 */
writer(i)
	int	i;	/* my process identifier */
{
	int	j;
	char	str[100];

	/*
         * init func_name for sundiag 
         */ 
        sprintf(str, "writer%d", i); 
        func_name = str;

	/* 
         * check if this channel is to be tested   
         */ 
        if (global_info[i].packet_count == 0)
                exit(0); 

	/*
	 * allocate some memory for the write packet
	 */
	write_packet = malloc(global_info[i].packet_size);
	
	/*
	 * fill packet with data pattern
	 */
	fillp(i, write_packet);

	/*
	 * loop until all packets written
	 */
	for (j = 0; j < global_info[i].packet_count; ) {
		if (write(dfd[i], write_packet, global_info[i].packet_size) < 0) {
			send_message(BYE, ERROR, "\n%s write failed.", channel_name[i]);
		}

		/*
		 * BUG, have to delay for reader 
		 */
		my_sleep(1);

		/*
		 * increment packet id number 
		 */
		sprintf(write_packet, "packet %06d", ++j);
	}

	free(write_packet);
}

