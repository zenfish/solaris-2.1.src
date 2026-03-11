#ident   "@(#)rw_test.c 1.15 92/10/15 SMI"

/*
 * Copyright (C) 1992 by Sun Microsystems, Inc.
 */


#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <stropts.h>
#include <signal.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/errno.h>
#include <sys/file.h>
#include <sys/ioctl.h>
#include <sys/asynch.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/isdnio.h>

#include "sdrtns.h"
#include "../../../lib/include/libonline.h"

#include "isdn.h"
#include "globals.h"

extern  void    reader_timeout(int sig);

/*
 * This function controls the reading and writing of data across
 * the TE and NT D, B1 and B2 channels.  It is the parent process
 * which forks off a child process for each reader and writer, 
 * then waits until test completion, error or timeout.
 */
rw_test(argc, argv)
        int     argc;
        char    *argv[];
{
        int             i, j, sec;

	/*
         * init func_name for sundiag 
         */ 
        func_name = "rw_test";

	send_message(0, VERBOSE, "\nRunning read/write test...");

	/*
	 * make sure loopback flag is off
	 */
	loopback = FALSE;

        /*
         * start each reader process
         */
        for (i = 0; i < MAX_READERS; ++i) {
                reader_info[i] = rseg_addr + i;
                rpid[i] = fork();
                if (rpid[i] == 0) {
			if (global_info[i].packet_count == 0)
                                exit (0);
			parent = FALSE;
			me = i;
			if (global_info[i].data_mode == ISDN_MODE_HDLC)
                        	hdlc_reader(i);
			else
				tran_reader(i);
			exit(0);
		}
        }

        /*
         * start each writer process
         */
        for (i = 0; i < MAX_WRITERS; ++i) {
                wpid[i] = fork();
                if (wpid[i] == 0) {
			if (global_info[i].packet_count == 0)
                                exit (0);
			parent = FALSE;
                        writer(i);
			exit(0);
		}
        }

        /*
         * wait for readers to finish
         */
	for (j = 0; j < (MAX_READERS + MAX_WRITERS); ++j) {
		dpid[j] = wait(0);

		/*
                 * check reader results.
                 * if error, kill the writer.
                 */   
		for (i = 0; i < MAX_READERS; ++i) {
                        if (dpid[j] == rpid[i]) {
                                if (reader_info[i]->state == FAILED) {
					err_flag = TRUE;
                                        kill(wpid[i], SIGTERM);
                                        send_message(SKIP_ERROR, ERROR, "%s", reader_info[i]->error_msg);
                                }
                                else 
					send_message(0, VERBOSE, "%s read %d packets", channel_name[i], reader_info[i]->packets_read);
                                break;
                        }
                }
        }
}
