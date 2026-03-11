#ident   "@(#)hdlc_reader.c 1.15 92/10/21 SMI"

/*
 * Copyright (C) 1992 by Sun Microsystems, Inc.
 */

#include <stdio.h>
#include <fcntl.h>
#include <stropts.h>
#include <string.h>
#include <signal.h>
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

extern	void	reader_timeout();

/*
 * This is the reader process for each hdlc reader child which
 * is forked from the parent.  It reads "packet_count" number
 * of hdlc data packets from the corresponding writer process.
 * It communicates with the parent through shared memory.  The
 * parent has an alarm set in case any of these children are
 * hung.
 */
hdlc_reader(i)
	int	i;	/* my process identifier */
{
	int	c, j, k, sec, size;
	char	str[100];

	/*
	 * init func_name for sundiag
	 */
	sprintf(str, "hdlc_reader%d", i);
	func_name = str;

	/*
	 * init child state
	 */
	reader_info[i]->state = RUNNING;

	/*
	 * allocate some memory to hold packets read in
	 */
	packet_read = malloc(global_info[i].packet_size);
	
	/*
	 * allocate some memory for the compare data
	 */
	packet_written = malloc(global_info[i].packet_size);
	
	/*
	 * duplicate packet written for compare.
	 */
	if (loopback)
		/*
		 * in loopback mode, reader reads from same writer
		 */
		fillp(i, packet_written);

	else {
		/*
	 	 * in normal mode writer 0 writes to reader 1... etc
		 */
		j = (i & 1) ? i-1 : i+1;
		fillp(j, packet_written);
	}

	/*
	 * set the STREAMS read mode to message-nondiscard mode
	 */
	if (ioctl(dfd[i], I_SRDOPT, RMSGN) < 0) {
		reader_info[i]->state = FAILED;
		sprintf(reader_info[i]->error_msg, "\nI_SRDOPT ioctl() failed for %s.  (%s)\n", channel_name[i], errmsg(errno));
		exit(1);
	}

	/*
	 * loop until all packets read or error
	 */
	reader_info[i]->packets_read = 0;
	while (reader_info[i]->packets_read < global_info[i].packet_count) {

		/*
		 * read packet in. if hung here, parent will kill me
		 */
		while (read(dfd[i], packet_read, global_info[i].packet_size) < 0) {
			if (errno == EINTR || errno == EAGAIN)  {
				continue;
			}
			reader_info[i]->state = FAILED;
                        sprintf(reader_info[i]->error_msg, "\nread() failed for %s reader.  (%s)\n", channel_name[i], errmsg(errno));
			exit(1);
		}

		/*
		 * check packet id 
		 */
		if (strncmp(packet_read, packet_id, packet_id_size) != 0) {
			reader_info[i]->state = FAILED;
                        sprintf(reader_info[i]->error_msg, "\n%s reader lost %s\n", channel_name[i], packet_id);
			exit(1);
		}

		/*
		 * compare rest of packet
		 */
		compare_data(i);

/*
		send_message(0, VERBOSE, "%s read packet %d", channel_name[i], reader_info[i]->packets_read);
*/

		/*
		 * update for next time
		 */
		sprintf(packet_id, "packet %06d", ++reader_info[i]->packets_read);
	}

	/*
	 * free up memory
	 */
	free(packet_read);
        free(packet_written);
	reader_info[i]->state = PASSED;
}

