static char     version[] = "Version 3.24";
static char     sccsid[] = "@(#)recon.c 3.24 92/08/27 Copyright(c) 1987, Sun Microsystems, Inc.";
/*
 * recon.c
 * 
 * Copyright(c) 1987, Sun Microsystems, Inc.
 */

#include <stdio.h>
#include <signal.h>
#include <ctype.h>
#include <sys/types.h>
#include <sys/file.h>
#include <sys/ioctl.h>
#include <sys/mtio.h>
#ifdef SVR4
#include <sys/stat.h>
#include <fcntl.h>
#include <dirent.h>
#else SVR4
#include <sys/dir.h>
#endif SVR4
#include <sys/time.h>
#include <errno.h>
#include "sdrtns.h"		/* sundiag standard header file */
#include "tapetest.h"
#include "tapetest_msg.h"

void sig_st_done(), fromchild();
#ifdef SVR4
#define    DEVFS_PREFIX    "/devices"
char *strrchr(), *strstr();
char *alloc_string();
char *get_driver_name();
char *get_physical_path();
void *zalloc();
#endif SVR4

extern char 	*device;	/* /dev/<tape_dev> defined in tapetest.c*/

static char 	sd_buf[512 + 2], /* Buffer to store SCSI disk reads */
		sd_name[12];	/*  /dev/<SCSI dev name> */

static int      st_done=0,	/* SCSI retension done flag */
		pf_flag=0,	/* Child returned status flag */
		ppid=0,		/* Parent (st) process id */
		sd_fd=0;	/* File descriptor to SCSI disk */

static struct 	mtop mtop_arg = {MTRETEN, 1};    /* retension command */
int     oldmask = 0 ;

/*
 * Main routine that invokes the test
 * and retries for MAX_RETRIES number
 * of times in order to provide for
 * scheduling delays. Persistent delays
 * ie., > MAX_RETRIES is flagged off as
 * an error and SCSI Reconnect/Disconnect
 * failed message is displayed.
 */
recon()
{
    send_message(0, VERBOSE, recon_start_msg);
    nice(-40);    /* set the max. priority, in order to minimize delays */
    send_message(0, VERBOSE, tape_name_msg, device);

    while (rec_test() == TRY_AGAIN)
        ;	/* if child sleep too much */

    send_message(0, VERBOSE, recon_stop_msg);
}

/*************************************************************************/

/*
 * Signal handler in child.
 * Traps the SIGUSR1 signal 
 * received FROM the parent.
 * On receiving this signal
 * the child process proceeds
 * with the SCSI read.
 */
void
sig_st_done(s)
int s;
{			       /* to catch the "retension  done signal */
	st_done = 1;
}

/*
 * Signal handler in parent.
 * Traps various signals from the child
 * depending on success or failure and
 * sets the pf_flag.
 */

void
fromchild(sig)			/* to catch signals from  child(sd) process */
int sig;
{
    switch(sig) {
    	case SIGUSR1:		/* Sent from child on success */
		pf_flag = 1;
		break;
    	case SIGUSR2:		/* Sent from child on failure */
		pf_flag = 2;
		break;
    	case SIGVTALRM:		/* time to do the retry */
		pf_flag = 4;
		break;
    	case SIGALRM:
		pf_flag = -READDISK_ERROR;
		break;
    	default:		/* spurious signals */
		pf_flag = 3;
    }
#ifdef SVR4
    (void)signal(sig, fromchild);
#endif SVR4
}

get_scsi_disk()
{
    DIR		*dirfp;
#ifdef SVR4
    char	disk_path[MAXPATHLEN];
    struct dirent 	*dp;
#else SVR4
    struct direct 	*dp;
#endif SVR4


#ifndef SVR4
    dirfp = opendir("/dev");
    for (dp = readdir(dirfp); dp != NULL; dp = readdir(dirfp))
    {	/* Read through the directory structure for raw SCSI device */
	if (dp->d_namlen == 5) { /* Only if namelength matched our device */
	    if (!strncmp(dp->d_name,"rsd",3) && 
	    ((dp->d_name[dp->d_namlen-1] == 'a') || 
	    (dp->d_name[dp->d_namlen-1] == 'g'))) /* Partition 'a' or 'g' */
		{	/* Look only for /dev/rsd?a OR /dev/rsd?g */
    			strcpy(sd_name, "/dev/");
			strcat(sd_name,dp->d_name);
			send_message(0, VERBOSE, disk_name_msg, sd_name);
			enter_critical(); /* enter critical code area */
			if ((sd_fd = open(sd_name, O_RDONLY)) > 0) { 
				if ( read(sd_fd, sd_buf, 512) == 512 )
					break;	/* The partition exists ! */
				else { /* the search continues.. */
					close_dev(sd_fd);
					sd_fd = 0;
				}
			}
			exit_critical(); /* exit critical code area */
		}
	}
    }
#else SVR4
    dirfp = opendir("/dev/rdsk");
    for (dp = readdir(dirfp); dp != NULL; dp = readdir(dirfp))
    {	/* Read through the directory structure for raw SCSI device */
	if (strcmp(dp->d_name, ".") == 0 || strcmp(dp->d_name, "..") == 0)
            continue;
	strcpy(disk_path, "/dev/rdsk/");
	strcat(disk_path, dp->d_name);
	if (!strncmp(get_driver_name(disk_path), "sd", 2) && 
	    ((dp->d_name[7] == '0') || 
	    (dp->d_name[7] == '6'))) /* Partition '0' or '6' */
		{	/* Look only for /dev/rdsk/cNtNdNs0 OR /dev/rdsk/cNtNdNs6*/
		   if ( cmp_ctrlr_path(device, disk_path) == 0 ) { /*cntrlr check*/
    			strcpy(sd_name, disk_path);
			send_message(0, VERBOSE, disk_name_msg, sd_name);
			enter_critical(); /* enter critical code area */
			if ((sd_fd = open(sd_name, O_RDONLY)) > 0) { 
				if ( read(sd_fd, sd_buf, 512) == 512 )
					break;	/* The partition exists ! */
				else { /* the search continues.. */
					close_dev(sd_fd);
					sd_fd = 0;
				}
			}
			exit_critical(); /* exit critical code area */
		   }
	}
    }
#endif SVR4
    closedir(dirfp); /* Finished looking for  raw SCSI disk device */
    return(sd_fd);
}

/*
 * This is the actual test.
 * We fork a process.
 * The parent does the tape retension.
 * The child does the SCSI disk read.
 * Communication between parent (st) and child (sd) processes is via 
 * kill() system call.
 * sleep system call is used for syncronizing the processes.
 * In case sleep takes too much time due to scheduling delays, we
 * retry five times.
 */

rec_test()
{
    int  
	pid,	/* child process id */
	st_fd,	/* File descriptor to SCSI tape dev */
	trycounter=0,	/* Stores the number of retries */
	log_time;	/* Stores time in secs since 1970 */
    	struct timeval 	tv;

    get_scsi_disk();		/* Search for an appropriate SCSI disk device to test */
    if (sd_fd < 0) /* Did not find it, FATAL ERROR */
	send_message(-OPENDISK_ERROR, ERROR, device_err_msg);

    if (sd_name[0] == NULL || device[0] == NULL)
	send_message(-ENVIRON_ERROR, ERROR, environ_err_msg);

    pf_flag = 0;
    (void)signal(SIGUSR1, fromchild);		/* so that parent is always ready */
    pid = fork();			       /* create the child(sd)
						* process */

    if (pid == 0) {			        /* child(sd) process */
	st_done = 0;
	(void)signal(SIGUSR1, sig_st_done);     /* setup to catch the signal */

	ppid = getppid();	     /* get the pid of parent(st process) */

	gettimeofday(&tv, (struct timezone *)NULL);
	log_time = tv.tv_sec;

	kill(ppid, SIGUSR1);		       /* notify the parent to get
						* started */

	while (st_done == 0)
	    sleep(1);			       /* wait until parent(st
						* process)  is about to start */

	st_done = 0;
	sleep(1);			       /* make sure parent(st
						* process) has started */
	gettimeofday(&tv, (struct timezone *)NULL);
	if ( (tv.tv_sec - log_time) >= MAX_TIME )
	{	/* if it takes ages to wakeup */
		kill(ppid, SIGVTALRM); 
		exit(0);
	}
	else /* If alls well, do the read */
		rdsk();
	sleep(1);   
	/* do the raw SCSI disk access again */
	rdsk();


	sleep(1);			       /* to synchronize */

	if (st_done == 0) {      /* Parent is still busy retensioning.. */
	    kill(ppid, SIGUSR1); /* ..so just let it know child is done.. */
	}
	else {/* failed */
	    kill(ppid, SIGUSR2);
	}

	while (!st_done)			/* ..and sleep until st is done. */
	  sleep(1);

	exit(0);			       /* ..exit quietly !!! */

    } else {				       /* parent(st) process */

    	(void)signal(SIGVTALRM, fromchild);	/* setup to catch the signal */
	(void)signal(SIGUSR2, fromchild);
	(void)signal(SIGALRM, fromchild);
	/* used to simulate spurious signal error */

	enter_critical();
        if ((st_fd = open(device, O_RDONLY)) == -1) 
		send_message(-OPENTAPE_ERROR, ERROR,open_err_msg,device,errmsg(errno));

	exit_critical();
	while (pf_flag == 0)
	    sleep(1);			       /* wait until child is ready */

	pf_flag = 0;
	kill(pid, SIGUSR1);		       /* notify the child to get
						* started */

	if (ioctl(st_fd, MTIOCTOP, &mtop_arg) == -1) {	/* retension tape */
	    kill(pid, SIGINT);
	    send_message(-RETEN_ERROR, ERROR, reten_err_msg, device);
	}
	kill(pid, SIGUSR1);		       /* notify the child that we are done. */

	close_dev(st_fd);
	close_dev(sd_fd);

	while (pf_flag == 0)	  /* wait until sd process(child) is done */
	  sleep(1);

	switch(pf_flag) {	/* Check status and take appropriate action */
	case  1:	/* SIGUSR1, all fine */
		send_message(0, VERBOSE,"recon : Passed.");
		break;			/* Passed recon test */
	case -READDISK_ERROR:
		send_message(-READDISK_ERROR, ERROR, file_err_msg, sd_name);
		break;
	case  4:	/* Retry signal */
		if (trycounter++ <= MAX_RETRIES) {	
			send_message(0, INFO, retry_msg);
			return(TRY_AGAIN);
		}
	case  2:	/* SIGUSR2, Fail signal */
	    send_message(-FAIL_ERROR, ERROR, connect_err_msg);
	    break;
	default:
	    send_message(-BADSIG_ERROR, ERROR, spurious_msg);
	}
    } /* end of if parent */

    return(0);
}

/* 
 * Read the SCSI disk.
 */
static
rdsk()
{
	if (read(sd_fd, sd_buf, 512) != 512) {	/* get host out of the loop */
		kill(ppid, SIGALRM);	
		send_message(-READDISK_ERROR, ERROR, file_err_msg, sd_name);
	}
}

#ifdef SVR4
/*
 * Follow the link from the logical device
 * name and find the driver name attached
 * to the OBP name and return THAT string.
 */
char *
get_driver_name(path)
        char    *path;
{
        char	*p, *bufp;
        char	buf[MAXPATHLEN];

	bufp = &buf[0];
	bufp = get_physical_path(path);
	if ((p = strrchr(bufp, '/')) != NULL)
		return(p+1);
}

/*
 * Accept the full pathname of the logical
 * device name and return the physical
 * device path attached to it.
 */
char *
get_physical_path(logical)
        char    *logical;
{
        int     i;
        char    physical_path[MAXPATHLEN];

	i = readlink(logical, physical_path, sizeof (physical_path));
	if (i == -1) {
		printf("%s: readlink() failed - %s\n",
			logical, errmsg(errno));
		return(NULL);
	}
	physical_path[i] = 0;
	return(physical_path);
}

cmp_ctrlr_path(tape, disk)
char *tape;
char *disk;
{
char	d_p[MAXPATHLEN], *d_pp;
char	t_p[MAXPATHLEN], *t_pp;
	d_pp = get_physical_path(disk);
	t_pp = get_physical_path(tape);
	if ( d_pp == NULL || t_pp == NULL )
		return(-1);
	strcpy(d_p, d_pp);
	strcpy(t_p, t_pp);
	if ((d_pp = strrchr(d_p, '/')) == NULL)
		return(-1);
	else *d_pp = '\0';
	if ((t_pp = strrchr(t_p, '/')) == NULL)
		return(-1);
	else *t_pp = '\0';
	if ( strcmp(d_p, t_p) == 0 )
		return(0);
	return(-1);
}
#endif SVR4

/*
 * This function is called just before executing
 * some critical part of the code. The SIGINT
 * signal when/if received while executing this
 * part of the code will be temporarily blocked
 * and serviced at a later stage(in exit_critical()).
 */
enter_critical()
{
#       ifdef SVR4
        oldmask = sighold(SIGINT);
#       else
        oldmask = sigblock(sigmask(SIGINT));
#       endif
}
 
/*
 * This function is called just after executing
 * some critical part of the code. The SIGINT
 * signal will be  unblocked and the old signal
 * mask will be restored, so that the interrupts
 * may be serviced as originally intended.
 */
exit_critical()
{
#       ifdef SVR4
        sigrelse(SIGINT);
#       else
        (void) sigsetmask(oldmask);
#       endif
}
