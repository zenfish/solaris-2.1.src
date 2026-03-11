#ident   "@(#)tran_reader.c 1.15 92/10/21 SMI"

/*
 * Copyright (C) 1992 by Sun Microsystems, Inc.
 */

#include <stdio.h>
#include <fcntl.h>
#include <stropts.h>
#include <string.h>
#include <malloc.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/errno.h>
#include <sys/file.h>
#include <sys/ioctl.h>
#include <sys/asynch.h>
#include <sys/isdnio.h>
#include <time.h>

#include "sdrtns.h"
#include "../../../lib/include/libonline.h"

#include "isdn.h"
#include "globals.h"

extern	void	reader_timeout();

/*
 * This is the reader process for each transparent reader child 
 * which is forked from the parent.  It reads "packet_count" number 
 * of transparent data packets from the corresponding writer process.  
 * It communicates with the parent through shared memory.  The parent 
 * parent has an alarm set in case any of these children are hung.
 */
tran_reader(i)
	int	i;	/* my process identifier */
{
	int	c, j, k, sec, size;
	char	*p, str[100];

/*
printf("\n%s in transparent mode", channel_name[i]);
*/
	/*
	 * init func_name for sundiag
	 */
	sprintf(str, "tran_reader%d", i);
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
         * set the STREAMS read mode to byte-stream mode
         */
        if (ioctl(dfd[i], I_SRDOPT, RNORM) < 0) {
		reader_info[i]->state = FAILED;
		sprintf(reader_info[i]->error_msg, "\nI_SRDOPT ioctl() failed for %s. (%s)\n", channel_name[i], errmsg(errno));
                exit(1);
        }

	/*
	 * loop until all packets read or fatal error
	 */
	reader_info[i]->packets_read = 0;
	while (reader_info[i]->packets_read < global_info[i].packet_count) {

		/*
		 * search for packet id. if hung here, parent will kill me 
		 */

		for (j = 0; j < packet_id_size; ) {
			c = fgetc(dfp[i]);
			j = (c == packet_id[j]) ? ++j : 0;
		}

		/*
		 * read rest of packet 
		 */
		size = global_info[i].packet_size - packet_id_size;
		while (fread(packet_read, size, 1, dfp[i]) != 1) {
			if (errno == EINTR || errno == EAGAIN) 
				continue;
			reader_info[i]->state = FAILED;
			sprintf(reader_info[i]->error_msg, "\nfread() failed for %s reader.  (%s)", channel_name[i], errmsg(errno));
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
	        ++reader_info[i]->packets_read;
	        sprintf(packet_id, "packet %06d", reader_info[i]->packets_read);
	}

	/*
         * free up memory
         */
        free(packet_read);
        free(packet_written);

        reader_info[i]->state = PASSED;
}

/* for debugging */
/*
for (k = 0; k < 32; k+=4)
printf("\n%02X %02X %02X %02X\t%02X %02X %02X %02X", packet_written[k]&0xFF, packet_written[k+1]&0xFF, packet_written[k+2]&0xFF, packet_written[k+3]&0xFF, packet_read[k]&0xFF, packet_read[k+1]&0xFF, packet_read[k+2]&0xFF, packet_read[k+3]&0xFF);
printf("\n");
exit(0);


display(tag, buffer, bytes)
	char	*tag;
	char	*buffer;
	int	bytes;
{
	int	index;

	for( index = 0; index < bytes; index += 16 )
	{
		int j;
		int row = index/16;

		printf("%s", tag);
		for( j = index; j < index + 16 && j < bytes; j++ )
			printf("%2.2x ", 0xff & buffer[j]);
		for( j = index; j < index + 16 && j < bytes; j++ )
		{
			if( isgraph( 0xff & buffer[j]) )
				putchar( 0xff & buffer[j]);
			else
				putchar('.');
		}
		putchar('\n');
	}
	fflush(stdout);
}
*/

