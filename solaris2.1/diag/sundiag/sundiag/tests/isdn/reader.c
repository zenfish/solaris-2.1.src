#ident   "@(#)reader.c 1.3 92/09/10 SMI"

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
 * This is the reader process for each reader child which is
 * forked from the parent.  It reads "packet_count" number of
 * packets from the corresponding writer process.  It communicates
 * with the parent through shared memory.  The parent polls
 * "reader_info[i]->packets_read" to make sure it's not hung.
 */
reader(i)
	int	i;	/* my process identifier */
{
	int	c, j, size;
	int     correct_packet_id_number = 0; 
	int     current_packet_id_number = 0; 
	int     total_packets = 0; 
	char	str[100];

	/*
	 * init func_name for sundiag
	 */
	sprintf(str, "reader%d", i);
	func_name = str;

	/*
	 * check if this channel is to be tested
	 */
	if (global_info[i].packet_count == 0) {
		reader_info[i]->state = NOT_USED;
		exit(0);
	}

	/*
	 * let parent know I'm alive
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
	 * duplicate packet written for compare
	 */
	fillp(i, packet_written);

	/*
	 * loop until all packets read or fatal error
	 */
	while (total_packets < global_info[i].packet_count) {

		/*
		 * search for packet id name. 
		 */
		for (c = j = 0; j < packet_id_name_size; c = fgetc(dfp[i]))
			j = ((c & 0xFF) == packet_id_name[j]) ? ++j : 0;

		/*
		 * compare packet id number
		 */
		fread(str, 1, packet_id_number_size, dfp[i]);
		current_packet_id_number = atoi(str);
		while (current_packet_id_number != correct_packet_id_number) {

			/*
			 * update "packets_lost" file
			 */
			send_message(0, VERBOSE, "Reader %d lost packet %d", i, correct_packet_id_number);

			++reader_info[i]->packets_lost;
			++correct_packet_id_number;
		}

		/*
		 * update for next time
		 */
		++correct_packet_id_number;

		/*
		 * read the rest of the packet in
		 */
		size = global_info[i].packet_size - packet_id_size;
		if (fread(packet_read, 1, size, dfp[i]) != size) {
                        reader_info[i]->state = FAILED;
			send_message(0, ERROR, "Can't fread rest of %s.  %s reader aborting\n\t(%s)", dn[i], channel_name[i], errmsg(errno));
		}

		compare_data(i, size, packet_written + packet_id_size, packet_read);

		++reader_info[i]->packets_read;
		total_packets = reader_info[i]->packets_read + reader_info[i]->packets_lost;
	}

	send_message(0, VERBOSE, "Reader %d done", i);

	/*
	 * made it through
	 */
	reader_info[i]->state = PASSED;
	exit(0);
}

