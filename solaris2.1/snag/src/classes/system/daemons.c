#ident "@(#)daemons.c 1.12 92/05/27 SMI"

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */


#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <dirent.h>
#include <sys/dirent.h>
#include <fcntl.h>
#include <sys/procfs.h>
#include "system_impl.h"


#define PROC_DIR "/proc"


static void 
remove_component(char *path)
{
	char *p;

	p = strrchr(path, '/'); 		/* find last '/' 	*/
	if (p == NULL) {
		*path = '\0';			/* set path to null str	*/
	} else {
		*p = '\0';			/* zap it 		*/
	}
}

int
check_daemon(char *daemon, int *pid)
{
	DIR *dirptr;
	dirent_t *direntptr;
	prpsinfo_t proc_info;
	int proc_fd;
	int retval;
	char buf[SYS_MINSTR];
	int zombie_process_found = 0;

	/* 
	 * Check to see if daemon passed as input is running
	 */
#ifdef DEBUG
	fflush(stdout);
	printf("checking for daemon %s\n", daemon);
	fflush(stdout);
#endif DEBUG

	dirptr = opendir(PROC_DIR);
	if (dirptr == (DIR *) NULL) {
		return (SYS_RET_PROC_DIROPEN_FAIL);
	}
	while ((direntptr = readdir(dirptr)) != NULL) {
		sprintf(buf, PROC_DIR"/%s", direntptr->d_name);
		if ((proc_fd = open(buf, O_RDONLY)) < 0) {
			continue;	/* skip this one */
		}
		retval = ioctl(proc_fd, PIOCPSINFO, &proc_info);
		if (retval != 0) {
			close(proc_fd);
			continue;	/* skip this one also */
		}

		/*
		 * We look for a match of the process name to
		 * what gets passed in. If we find a match,
		 * we save the pid and exit with proper status.
		 * If we find a match, and that process is in
		 * the zombie, we save the pid and keep looking
		 * just in case there is another version there
		 * that is not a zombie. If there is, that one
		 * gets returned. If there isn't the zombie
		 * gets returned with the proper return code.
		 */

		if (strstr(proc_info.pr_psargs, daemon)
			!= (char *) NULL) {
#ifdef DEBUG
fflush(stdout);
printf("\"%s\" matches \"%s\", pid = %d, zomb = %d\n",
    daemon, proc_info.pr_psargs, proc_info.pr_pid, proc_info.pr_zomb);
fflush(stdout);
#endif
			if (proc_info.pr_zomb == 0) {
				if (pid != (int *) NULL)
					*pid = proc_info.pr_pid;
				close(proc_fd);
				closedir(dirptr);
				return (SYS_RET_DAEMONFOUND);
			} else {
				if (pid != (int *) NULL)
					*pid = proc_info.pr_pid;
				zombie_process_found++;	/* keep looking */
			}
		}
		close(proc_fd);
	}
	closedir(dirptr);
	return ((zombie_process_found == 0)
		? SYS_RET_NODAEMON : SYS_RET_DAEMONFOUND_BUT_ZOMBIE);
}


int
start_daemon(char *daemon, char *arg)
{
	int dm_pid;
	int err;
	char tmpstr[SYS_MAXLINELEN];

	/*
	 * Start the daemon
	 */
#ifdef DEBUG
	fflush(stdout);
	printf("going to start daemon %s\n", daemon);
	fflush(stdout);
#endif DEBUG
	switch (dm_pid = fork()) {
	case -1:
		return (-1);
	case 0:
		/*
		 * This is the child - starts daemon
		 */
		if (strstr(daemon, SYS_RARP) != (char *) NULL) {
			/*
			 * the rarp daemon has a couple
			 * of args, we need to do some
			 * parsing first:
			 * We get in the network interface
			 * name. We need to split this
			 * into device and unit # and
			 * precede it by "-d"
			 *
			 * But for now, we are just
			 * going to start it for every
			 * network interface via "-a".
			 * This is how it gets started
			 * out of the init scripts anyway.
			 */
			err = execl(daemon, daemon, "-a", (char *) NULL);
			if (err) exit(1);
		} else {
			/*
			 * It is not the rarp daemon. It may or may not
			 * have legitimate arguments to pass in, so
			 * pass them to the daemon
			 */
			if (arg == (char *) NULL) {
				err = execl(daemon, daemon, (char *) NULL);
				if (err) exit (1);
			} else {
				sprintf(tmpstr, "%s %s &", daemon, arg);
				system(tmpstr);
			}
		}
		exit(0);
	default:
#ifdef DEBUG
		fflush(stdout);
		printf("parent: daemon_pid = %d\n",dm_pid);
		fflush(stdout);
#endif DEBUG
		break;
	}
	return (0);
}



int
check_rarpd(char *netif)
{
	DIR *dirptr;
	dirent_t *direntptr;
	prpsinfo_t proc_info;
	int proc_fd;
	int retval;
	char buf[SYS_MINSTR];
	int zombie_rarp_found = 0;

	/* 
	 * Check to see if rarpd is running
	 */
#ifdef DEBUG
	fflush(stdout);
	printf("checking for rarp daemon on interface %s\n", netif);
	fflush(stdout);
#endif DEBUG
	dirptr = opendir(PROC_DIR);
	if (dirptr == (DIR *) NULL) {
		return (SYS_RET_PROC_DIROPEN_FAIL);
	}
	while ((direntptr = readdir(dirptr)) != NULL) {
		sprintf(buf, PROC_DIR"/%s", direntptr->d_name);
		if ((proc_fd = open(buf, O_RDONLY)) < 0) {
			continue;	/* skip this one */
		}
		retval = ioctl(proc_fd, PIOCPSINFO, &proc_info);
		if (retval != 0) {
			close(proc_fd);
			continue;	/* skip this one also */
		}
		/*
		 * find a rarp daemon that was started with
		 * either "-a" or the proper network interface
		 * (passed as input), that is *not* a zombie
		 * Anything that meets that criteria gets returned
		 */
		if ((strcmp(SYS_RARP, proc_info.pr_fname) == 0) &&
			((strstr(proc_info.pr_psargs, "-a") != (char *) NULL) ||
			(strstr(proc_info.pr_psargs, netif) != (char *) NULL))) {
			if (proc_info.pr_zomb == 0) {
				close(proc_fd);
				closedir(dirptr);
				return (SYS_RET_DAEMONFOUND);
			} else {
				zombie_rarp_found++;	/* keep looking */
			}
		}
		close(proc_fd);
	}
	closedir(dirptr);
	return ((zombie_rarp_found == 0)
		? SYS_RET_NODAEMON : SYS_RET_DAEMONFOUND_BUT_ZOMBIE);
}
