#ident   "@(#)ll_test.c 1.1 92/10/05 SMI"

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
#include <sys/wait.h>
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
 * This test sets the TE and NT interfaces in local loopback mode.
 * It then forks 12 child processes, 6 to write the data from host 
 * memory onto the D, B1 and B2 channels and 6 to read the data back 
 * into host memory from the same 6 channels. Data is then verified.
 * Each child must finish before the alarm timeout.
 */
ll_test(argc, argv)
        int     argc;
        char    *argv[];
{
        int             	i, j, sec;
	isdn_loopback_request_t	lr;

	/*
         * init func_name for sundiag 
         */ 
        func_name = "ll_test";

	send_message(0, VERBOSE, "\nRunning local loopback test...");

	/*
	 * init loopback request
	 */
	lr.type = ISDN_LOOPBACK_LOCAL;
	lr.channels = ISDN_LOOPBACK_D | ISDN_LOOPBACK_B1 | ISDN_LOOPBACK_B2;

	/*
	 * set local loopback mode
	 */
	if (ioctl(dfd[TE_D], ISDN_SET_LOOPBACK, &lr) < 0)
                send_message(BYE, ERROR, "\nISDN_SET_LOOPBACK ioctl failed for %s.\n(%s)", dn[TE_MGT], errmsg(errno));
	if (ioctl(dfd[NT_D], ISDN_SET_LOOPBACK, &lr) < 0)
                send_message(BYE, ERROR, "\nISDN_SET_LOOPBACK ioctl failed for %s.\n(%s)", dn[NT_MGT], errmsg(errno));

	/*
	 * set loopback flag for data compare
	 */
	loopback = TRUE;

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
         * wait for writers and readers to finish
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
					kill(wpid[i], SIGTERM);
					err_flag = TRUE;
					send_message(SKIP_ERROR, ERROR, "%s", reader_info[i]->error_msg);
				}
				else
					send_message(0, VERBOSE, "%s read %d packets", channel_name[i], reader_info[i]->packets_read);
				break;
			}
		}
	}

	/*
	 * reset local loopback mode
	 */
	if (ioctl(dfd[TE_D], ISDN_RESET_LOOPBACK, &lr) < 0)
                send_message(BYE, ERROR, "\nISDN_RESET_LOOPBACK ioctl failed for %s.\n(%s)", dn[TE_MGT], errmsg(errno));
	if (ioctl(dfd[NT_D], ISDN_RESET_LOOPBACK, &lr) < 0)
                send_message(BYE, ERROR, "\nISDN_RESET_LOOPBACK ioctl failed for %s.\n(%s)", dn[NT_MGT], errmsg(errno));

	/*
	 * reset loopback flag
	 */
	loopback = FALSE;

}
