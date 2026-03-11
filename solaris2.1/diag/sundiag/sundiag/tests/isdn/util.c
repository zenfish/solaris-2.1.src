#ident   "@(#)util.c 1.8 92/09/23 SMI"

/*
 * Copyright (C) 1992 by Sun Microsystems, Inc.
 */

#include <stdio.h>
#include <fcntl.h>
#include <stropts.h>
#include <sys/poll.h>
#include <sys/signal.h>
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

extern  void    actv_event(), actv_timeout(int sig);


/*
 * processes test-specific command line aguments
 */
int
process_test_args(argv, argindex)
char *argv[];
int  argindex;
{
	int	i, size, count, device_number;
	char	b1_mode, b2_mode, str[50];


	/*
	 * get packet size
	 */
        if (strncmp(argv[argindex], "S=", 2) == 0) {
		size = atoi(argv[argindex]+2);
/*
 * BUG, sizes bigger than 1024 do not work
 */
		if (size > 1024) 
			size = 1024;

		for (i = 0; i < MAX_WRITERS; ++i) {
			if ((i == TE_D) || (i == NT_D))
                		global_info[i].packet_size = (size >= 1024) ? 256 : size / 4;
			else
                		global_info[i].packet_size = size;
		}
	}

	/*
	 * get packet count
	 */
        else if (strncmp(argv[argindex], "C=", 2) == 0) {
		count = atoi(argv[argindex]+2);
		for (i = 0; i < MAX_WRITERS; ++i)
                	global_info[i].packet_count = count;
	}

	/*
	 * get B1 channel data mode
	 */
        else if (strncmp(argv[argindex], "M1=", 3) == 0) {
		b1_mode = *(argv[argindex]+3);
		if (b1_mode == 'H') {
                	global_info[TE_B1].data_mode = ISDN_MODE_HDLC;
			global_info[NT_B1].data_mode = ISDN_MODE_HDLC;
		}
/*
 * BUG, only HDLC mode working due to fread() problem
 */
		else if (b1_mode == 'T') {
                	global_info[TE_B1].data_mode = ISDN_MODE_HDLC;
			global_info[NT_B1].data_mode = ISDN_MODE_HDLC;
		}
		else
			send_message(BYE, ERROR, "\nInvalid data mode: M1=%c\n", b1_mode);
	}

	/*
	 * get B2 channel data mode
	 */
        else if (strncmp(argv[argindex], "M2=", 3) == 0) {
		b2_mode = *(argv[argindex]+3);
		if (b2_mode == 'H') {
                	global_info[TE_B2].data_mode = ISDN_MODE_HDLC;
			global_info[NT_B2].data_mode = ISDN_MODE_HDLC;
		}
/*
 * BUG, only HDLC mode working due to fread() problem
 */
		else if (b2_mode == 'T') {
                	global_info[TE_B2].data_mode = ISDN_MODE_HDLC;
			global_info[NT_B2].data_mode = ISDN_MODE_HDLC;
		}
		else
			send_message(BYE, ERROR, "\nInvalid data mode: M2=%c\n", b2_mode);
	}

	/*
	 * get device number
	 */
        else if (strncmp(argv[argindex], "D=", 2) == 0) {
		sprintf(str, "%s", argv[argindex]+2);
		if (*str < '0' || *str > '3')
			send_message(BYE, ERROR, "\nInvalid device number: %s\n", str);

		device_number = atoi(str);

		/*
		 * init device driver names using device number
		 */
		for (i = 0; i < MAX_DEVICES; ++i)
			sprintf(dn[i], dn[i], device_number);
		
		/*
		 * init sundiag device name
		 */
		sprintf(device_name, "isdn%d", device_number);

		user_specified_name = TRUE;
        }

        else
                return (FALSE);

	return(TRUE);
}


/*
 * explain the meaning of each test-specific command argument
 */
int
routine_usage()
{
	int	i;

	send_message(0, CONSOLE, "\nisdntest command line args:\n");
	for (i = 0; test_arg[i]; ++i)
		send_message(0, CONSOLE, "\n%s", test_arg[i]);
} 
 
 
/*  
 * set the data mode and open each isdn device driver
 */
void
open_isdn() 
{ 
	int	i;
	char	ndn[100];

	/*
         * init func_name for sundiag 
         */ 
        func_name = "open_isdn";

	/*
	 * if no user specified device name, use unit 0 devices 
	 */
	if (user_specified_name == FALSE)
		for (i = 0; i < MAX_DEVICES; ++i)
			sprintf(dn[i], dn[i], 0);

	/*
	 * init handler for activation event
	 */
	sigset(SIGPOLL, actv_event);

	/*
	 * open management devices
	 */
        for (i = TE_MGT; i < MAX_DEVICES; ++i) { 
		if ((dfd[i] = open(dn[i], O_RDWR | O_NONBLOCK)) == -1) 
			send_message(BYE, ERROR, "\nopen() failed for %s. (%s)\n", dn[i], errmsg(errno));

		/*
		 * enable event notification
		 */
		ioctl(dfd[i], I_SETSIG, S_INPUT);
 
		send_message(0, VERBOSE, "%s opened.", dn[i]);
	}

	/*
	 * open channel devices
	 */
        for (i = 0; i < MAX_CHANNELS; ++i) { 

		if (global_info[i].data_mode == ISDN_MODE_TRANSPARENT) {

			/*
			 * add a "t" onto the end of device name for transparent mode
			 */
			sprintf(ndn, "%st", dn[i]);
			if ((dfd[i] = open(ndn, O_RDWR)) == -1) {
				send_message(BYE, ERROR, "\nopen() failed for %s. (%s)\n", ndn, errmsg(errno));
			}
	
			/*
		 	 * open transparent devices for file access also
			 */
			if ((dfp[i] = fdopen(dfd[i], "r+")) == NULL) {
				send_message(BYE, ERROR, "\nfdopen() failed for %s. (%s)\n", ndn, errmsg(errno));  
			}

			send_message(0, VERBOSE, "%s opened.", ndn);
		}

                else {
			if ((dfd[i] = open(dn[i], O_RDWR)) == -1)
				send_message(BYE, ERROR, "\nopen() failed for %s. (%s)\n", dn[i], errmsg(errno));
			send_message(0, VERBOSE, "%s opened.", dn[i]);
		}
        }
} 
 
 
/*
 * close all devices
 */
void
close_isdn()
{
	close(dfd[NT_B1]);
	close(dfd[TE_B1]);
	close(dfd[NT_B2]);
	close(dfd[TE_B2]);
	close(dfd[NT_D]);
	close(dfd[TE_D]);
	close(dfd[NT_MGT]);
	close(dfd[TE_MGT]);
}


/*
 * check the initial activation state
 */
void
initial_state(i) 
        int    i; 
{ 
        isdn_activation_status_t        astat;
 
        astat.type = ISDN_TYPE_SELF;
        if (ioctl(dfd[i], ISDN_ACTIVATION_STATUS, &astat) < 0) 
                send_message(BYE, ERROR, "\nioctl ISDN_ACTIVATION_STATUS failed for %s. (%s)\n", dn[i], errmsg(errno));
 
        switch (astat.activation) {

		/* 
		 * good initial state 
	 	 */ 
                case ISDN_OFF:    
                case ISDN_UNPLUGGED:
                case ISDN_DEACTIVATE_REQ:
                case ISDN_DEACTIVATED:
                case ISDN_ACTIVATE_REQ:
                        break;
 
		/*
		 * bad initial state 
		 */ 
                case ISDN_ACTIVATED:
                        send_message(0, ERROR, "\nInitial state of %s is ISDN_ACTIVATED\n", dn[i]); 
                        break; 

		/*
		 * unknown initial state
		 */
                default: 
			send_message(BYE, ERROR, "\nInitial state of %s is unknown: %d\n", channel_name[i], astat.activation);
                        break;
        }
}
 

/*
 * set activation timers
 */
void
set_timer(i, ptag, tm, str)
	int	i;	/* file descriptor index */
	int	ptag;	/* parameter tag */
	u_int	tm;	/* timer value in milliseconds */
	char	*str;	/* string pointer for error */
{
	isdn_param_t    ip;

	ip.tag = ptag;
	ip.value.ms = tm;
	if (ioctl(dfd[i], ISDN_PARAM_SET, &ip) < 0)
		send_message(BYE, ERROR, "\nISDN_PARAM_SET ioctl() %s failed for %s. (%s)\n", str, dn[i], errmsg(errno));
}
 

/*
 * get activation state
 */
void
get_state()
{
	te_state.type = ISDN_TYPE_TE;
	nt_state.type = ISDN_TYPE_NT;
	if (ioctl(dfd[TE_MGT], ISDN_ACTIVATION_STATUS, &te_state) < 0)
		send_message(BYE, ERROR, "\nISDN_ACTIVATION_STATUS ioctl() failed for %s. (%s)\n", dn[TE_MGT], errmsg(errno));
	if (ioctl(dfd[NT_MGT], ISDN_ACTIVATION_STATUS, &nt_state) < 0)
		send_message(BYE, ERROR, "\nISDN_ACTIVATION_STATUS ioctl() failed for %s. (%s)\n", dn[NT_MGT], errmsg(errno));
}


/*
 * activation event handler
 */
void
actv_event(int sig)
{
	int	i, rval;
	int	flags = 0;
	struct pollfd   pollfds[MAX_MANAGERS];
	struct strbuf   cmsg;
	isdn_message_t  imsg;


        pollfds[0].fd = dfd[TE_MGT];
        pollfds[0].events = POLLIN;
        pollfds[0].revents = 0;

        pollfds[1].fd = dfd[NT_MGT];
        pollfds[1].events = POLLIN;
        pollfds[1].revents = 0;

	if (poll(pollfds, MAX_MANAGERS, 0) < 0)
		send_message(BYE, ERROR, "\npoll() failed. (%s)\n", errmsg(errno));
	
	for (i = 0; i < MAX_MANAGERS; ++i) {

		/*
		 * continue if no input
		 */
		if ((pollfds[i].revents & POLLIN) == 0)
                        continue;

		cmsg.maxlen = sizeof(imsg);
                cmsg.len = 0; 
                cmsg.buf = (char *)&imsg;

		/*
		 * loop until all messages in
		 */
		while (1) {
			rval = getmsg(pollfds[i].fd, &cmsg, (struct strbuf *)0, &flags);
			if (rval < 0 && errno != EAGAIN)
				send_message(BYE, ERROR, "\ngetmsg() failed. (%s)\n", errmsg(errno));

			if (rval < 0 && errno == EAGAIN)
				break;

			/*
			 * check for valid message
			 */
			if ((cmsg.len != sizeof(imsg)) || (imsg.magic != ISDN_PROTO_MAGIC))
				send_message(BYE, ERROR, "\nInvalid message returned from getmsg()\n");
			
			/*
			 * get activation state
			 */
			get_state();

			/*
			 * alert all manager events
			 */
			send_message(0, VERBOSE, "Event message for %s: %s", dn[i+6], event_msg[imsg.message]);

		} 
	}
}


/*
 * Do the actual activation or deactivation here
 */ 
void
do_ad(di, ew, iw, ia, ir)
	int	di;	/* device name index */
	char	*ew;	/* error word */
	char	*iw;	/* ioctl word */
	int	ia;	/* ioctl action */
	int	ir;	/* ioctl result */
{

	/*
	 * init expected result
	 */
	req_state = ir;

	/*
	 * init error message
	 */
	sprintf(err_msg, "Unable to %s with %s", ew, dn[di]);

	/*
	 * do ioctl action
	 */
	if (ioctl(dfd[di], ia, 0) < 0)
		send_message(BYE, ERROR, "\n%s ioctl() failed for %s.\n(%s)\n", iw, dn[di], errmsg(errno));

	/*
	 * wait up to 5 seconds
	 */
	sleep(5);

	/*
	 * check activation state
	 */
	if ((te_state.activation != req_state) || (nt_state.activation != req_state)) {

		/*
		 * close all devices
		 */
		close_isdn();

		/*
		 * open all devices
		 */
		open_isdn();

		/*
		 * do ioctl action again
		 */
		if (ioctl(dfd[di], ia, 0) < 0)
			send_message(BYE, ERROR, "\n%s ioctl() failed for %s.\n(%s)\n", iw, dn[di], errmsg(errno));

		/*
		 * wait up to 5 seconds
		 */
		sleep(5);

		/*
		 * if result still not correct, error
		 */
		if ((te_state.activation != req_state) || (nt_state.activation != req_state))
			send_message(BYE, ERROR, "\n%s.\nTE state = %s\tNT state = %s\n", err_msg, state_msg[te_state.activation], state_msg[nt_state.activation]);
	}
}


/*
 * get shared memory segment for parent and children
 */
init_shmem()
{
	/*
         * get shared memory segments for readers
         */
        seg_size = sizeof(reader_info_t) * MAX_READERS;
        if ((rseg_id = shmget(IPC_PRIVATE, seg_size, 0600)) == -1)
                send_message(BYE, ERROR, "\nshmget() failed.  Aborting.\n(%s)\n", errmsg(errno));
 
        /*
         * attach shared memory
         */
        rseg_addr = (reader_info_t *)shmat(rseg_id, 0, 0);
}


/*
 * fill packet with specified data pattern
 */
void
fillp(i, packet)
	int	i;		/* my process identifier */
	char	*packet;	/* address of packet to fill */
{
	int 		j, k;
	shifter_t	shifter;	/* shifter for random number generator */

	/*
         * init func_name for sundiag 
         */ 
        func_name = "fillp";

	/*
	 * each channel gets unique data pattern
	 */
	switch(i) {
		case 0:
			/*
			 * TE D transmitter (AA pattern)
			 */
			for (j = 0; j < global_info[i].packet_size; ++j)
				packet[j] = 0xAA;
			break;
		case 1: 
			/*
			 * NT D transmitter (55 pattern)
			 */
                        for (j = 0; j < global_info[i].packet_size; ++j) 
                                packet[j] = 0x55; 
                        break;
		case 2:
			/*
			 * TE B1 transmitter (random pattern, 511 byte cycle)
			 */
			shifter.word32 = 0;
			for (j = 0; j < global_info[i].packet_size; ++j) {
				for (k = 0; k < 8; ++k) {
					shifter.word32 <<= 1;
					shifter.word32 |= ~(shifter.bit.eight ^ shifter.bit.three) & 1;
				}
				packet[j] = (char)shifter.word32;
			}
			break;
		case 3: 
                        /*
                         * NT B1 transmitter (~random pattern, 511 byte cycle)
                         */
                        shifter.word32 = 0;
                        for (j = 0; j < global_info[i].packet_size; ++j) {
                                for (k = 0; k < 8; ++k) {
                                        shifter.word32 <<= 1;
                                        shifter.word32 |= ~(shifter.bit.eight ^ shifter.bit.three) & 1;
                                }
                                packet[j] = ~(char)shifter.word32;
                        }
			break;
		case 4:
			/*
                         * TE B2 transmitter (rotating groug of five 1's)
                         */
			for (j = 0, k = 0xF8; j < global_info[i].packet_size; ++j) {
				packet[j] = k;
				if (k & 0x80)
					k = (k << 1) + 1;
				else
					k = k << 1;
			}
			break;
		case 5:
			/*
                         * NT B2 transmitter (rotating groug of five 0's)
                         */
			for (j = 0, k = 0xF8; j < global_info[i].packet_size; ++j) {
				packet[j] = ~k;
				if (k & 0x80)
					k = (k << 1) + 1;
				else
					k = k << 1;
			}
			break;
	}

	/*
	 * add packet id to start of packet (includes trailing \0)
	 */
	sprintf(packet, "%s", packet_id);
} 



/*
 * reader timeout handler
 */
void
reader_timeout(int sig)
{
	reader_info[me]->state = FAILED;
	sprintf(reader_info[me]->error_msg, "\n%s reader is hung.\n", channel_name[me]);
	exit(1);
}


/*
 * compare data packets
 */
void
compare_data(i)
	int	i;		/* reader index */
{
	int	j, ri, wi, rd, wd, size;

	/*
         * init func_name for sundiag 
         */ 
        func_name = "compare_data";

	/*
	 * HDLC data compare
	 */
	if (global_info[i].data_mode == ISDN_MODE_HDLC) { 
		for (j = packet_id_size; j < global_info[i].packet_size; ++j) {
			rd = packet_read[j] & 0xFF;
			wd = packet_written[j] & 0xFF;
			if (rd != wd) {
				reader_info[i]->state = FAILED;
				sprintf(reader_info[i]->error_msg, "\nData miscompare for %s reader.\nOffset %02X contains %02X, should be %02X\n", channel_name[i], j, rd, wd);
				exit(1);
			}
		}
	}

	/*
	 * transparent data compare
	 */
	else {
		size = global_info[i].packet_size - packet_id_size;
		for (wi = packet_id_size, ri = 0; ri < size; ++ri, ++wi) {
			rd = packet_read[ri] & 0xFF;
			wd = packet_written[wi] & 0xFF;
			if (rd != wd ) {
				reader_info[i]->state = FAILED;
				sprintf(reader_info[i]->error_msg, "\nData miscompare for %s reader.\nOffset %02X contains %02X, should be %02X\n", channel_name[i], wi, rd, wd);
				exit(1);
			}
		}
	}
}


/*
 * used with my_sleep() below
 */
void
nothing(int sig)
{
}


/*
 * had to write my own sleep function since the standard one hangs
 */
void 
my_sleep(secs)
	int	secs;	
{
	sigset(SIGALRM, nothing);
	alarm(secs);
	pause();
}


/*
 * clean up before exit
 */
void
clean_up()
{
	int			j;
	struct	shmid_ds	id_ds;

	/*
	 * only parent should perform clean_up()
	 */
	if (!parent)
		return;

	/*
         * init func_name for sundiag 
         */ 
        func_name = "clean_up";

	/* 
	 * free up allocated memory
	 *
	free(packet_read);
	free(packet_written);
	free(write_packet);

	/*
	 * kill any leftover writers 
	 */
        for (j = 0; wpid[j] != 0 && j < MAX_WRITERS; ++j)
		kill(wpid[j], SIGTERM);

	/*
	 * kill any leftover readers 
	 */
        for (j = 0; rpid[j] != 0 && j < MAX_READERS; ++j)
		kill(rpid[j], SIGTERM);

	/*
	 * close all open devices (in reverse order from open)
	 */
	close_isdn();

	/*
	 * remove shared memory
	 */
	if (rseg_addr)
		if (shmctl(rseg_id, IPC_RMID, &id_ds) == -1)
			send_message(0, WARNING, "\nshmctl() failed. (%s)\n", errmsg(errno));

	/*
	 * clear shared memory variables
	 */
	rseg_id = 0;
	rseg_addr = 0;
}

