#ident "@(#)pty.c 1.22 92/09/28"

/*
 *
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 *
 *
 * This file is a product of Sun Microsystems, Inc. and is provided for
 * unrestricted use provided that this legend is included on all tape
 * media and as a part of the software program in whole or part.  Users
 * may copy or modify this file without charge, but are not authorized to
 * license or distribute it to anyone else except as part of a product
 * or program developed by the user.
 *
 * THIS FILE IS PROVIDED AS IS WITH NO WARRANTIES OF ANY KIND INCLUDING THE
 * WARRANTIES OF DESIGN, MERCHANTIBILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE, OR ARISING FROM A COURSE OF DEALING, USAGE OR TRADE PRACTICE.
 *
 * This file is provided with no support and without any obligation on the
 * part of Sun Microsystems, Inc. to assist in its use, correction,
 * modification or enhancement.
 *
 * SUN MICROSYSTEMS, INC. SHALL HAVE NO LIABILITY WITH RESPECT TO THE
 * INFRINGEMENT OF COPYRIGHTS, TRADE SECRETS OR ANY PATENTS BY THIS FILE
 * OR ANY PART THEREOF.
 *
 * In no event will Sun Microsystems, Inc. be liable for any lost revenue
 * or profits or other special, indirect and consequential damages, even
 * if Sun has been advised of the possibility of such damages.
 *
 * Sun Microsystems, Inc.
 * 2550 Garcia Avenue
 * Mountain View, California  94043
 */

#include "jet.h"
#include <fcntl.h>
#include <sys/resource.h>
#include <sys/termios.h>
#include <signal.h>
#ifdef SVR4
#include <sys/stream.h>			/* get typedef used in ptem.h */
#include <sys/ptem.h>			/* get struct winsize */
#include <sys/stropts.h>		/* for I_PUSH */
#include <sys/strredir.h>
extern char *ptsname(int);
extern void grantpt(int),unlockpt(int);
#endif SVR4

/* This is the default configuration for the pty port */

static struct termios term_default = {
    (BRKINT | IGNPAR | ICRNL | IXON | IMAXBEL) ,05,0655,
    (ISIG | ICANON | ECHO | ECHOE | ECHOK | IEXTEN | ECHOCTL | ECHOKE)
#ifndef SVR4
    ,0
#endif SVR4
    ,{03,034,0177,025,04,033,00,00,021,023,032,031,022,017,027,026,00}
};


#ifndef SVR4
static char dev_buf[] = "/dev/ptyp1";
char *dev_path = dev_buf;
static char dev_major[] = {"pqrs"};
static char dev_minor[] = {"0123456789abcdef"};
#else
char *dev_path;
#endif

int get_ptys() {
#ifndef SVR4
    int fd,i,j;

    for(i=0;i<sizeof(dev_major);i++) {
	dev_path[8] = dev_major[i];
	for(j=0;j<sizeof(dev_minor); j++) {
	    dev_path[9] = dev_minor[j];
	    fd = open(dev_path, O_RDWR);
	    if (fd>=0) {
		dev_path[5] = 't';
		return(fd);
		}
	    }
	}
    return(-1);
#else SVR4
    return(open ("/dev/ptmx",  O_RDWR));
#endif SVR4
    }

static  struct termios tio;
void load_pty() {
    int fd;

    fd = open("/dev/tty", O_RDONLY);

    if(ioctl(fd, TCGETS, &tio)<0) {
	tio = term_default;
	}

    close(fd);
    }

int spawn_shell(char *cmd, int is_console, int is_login) {
    int width,i, tty, pid;
    int child_pid;
    char buff[64];
    char *shell, *shcmd, *p;

    child_pid = vfork();

    if (child_pid == 0) {
	struct rlimit rlp;

	tty = open("/dev/tty", O_RDWR);

	if (getrlimit(RLIMIT_NOFILE,&rlp) < 0) {
	    perror("getrlimit");
	    exit(-1);
	    }

	width = rlp.rlim_cur - 1;

#ifdef SVR4
	setpgrp();
	grantpt (master_fd);
	unlockpt (master_fd);

	dev_path = ptsname(master_fd);
#endif SVR4

	for(i=0; i < width; i++)
	    close(i);

	open(dev_path, O_RDWR); /* fd 0 */
	open(dev_path, O_RDWR); /* fd 1 */
	open(dev_path, O_RDWR); /* fd 2 */

#ifdef SVR4
	if (ioctl (0, I_PUSH, "ptem") < 0) {
	    perror("ioctl:ptem");
	    exit(0);
	    }
	if (ioctl (0, I_PUSH, "ldterm") < 0) {
	    perror("ioctl:ldterm");
	    exit(0);
	    }
	if (ioctl (0, I_PUSH, "ttcompat") < 0) {
	    perror("ioctl:ttcompat");
	    exit(0);
	    }
#endif SVR4

	for(i=0;i < NCCS; i++)
	    term_default.c_cc[i] = tio.c_cc[i];

	term_default.c_cflag &= ~(CS8);
	term_default.c_cflag |= (CSIZE|PARENB);

	if(ioctl(0, TCSETS, & term_default) < 0) {
	    perror("ioctl");
	    exit(0);
	    }

	pid = getpid();

#ifdef TIOCSCTTY
	setsid();
	ioctl(0, TIOCSCTTY, 0);
#endif
	ioctl(0, TIOCSPGRP, (char *)&pid);

#ifndef SVR4
	setpgrp(0,0);
	close(open(dev_path, O_WRONLY, 0));
#endif SVR4

#ifdef SVR4
	if (is_console) {
	    int cons;

	    cons = open("/dev/console", O_RDONLY);
	    if (cons >= 0) {
		ioctl(cons, SRIOCSREDIR, 0);
		close (cons);
		}
	    }
#else
	if (is_console)
	    ioctl(0, TIOCCONS, 1);
#endif

#ifndef SVR4
	sigsetmask(0);
#endif SVR4

	putenv("TERM=vt100");
	putenv("EMULATOR=jet");

	shell = (char *) getenv("SHELL");

	if (shell==NULL)
	    shell = "/bin/sh";

	shcmd = p = shell;
	while (*p) {
	    if (*p == '/')
		shcmd = p + 1;
	    p++;
	    }

	if (is_login) {
	    sprintf(buff, "-%s", shcmd);
	    shcmd = buff;
	    }

	if (cmd != NULL)
	    execl(shell, shcmd, "-ce", cmd, NULL);
	else
	    execl(shell, shcmd, NULL);

	exit(1);
	}

    return (child_pid);
    }

static int utmp_slot;

void fill_out_utmp() {
#ifdef SVR4
#ifdef nodef
    struct passwd *pw;
    struct utmp utmp;
    char *ptyname;
    int s;

    s = setutent ();
    /* set up entry to search for */
    ptyname = ptsname(master_fd);
    (void) strncpy(utmp.ut_id,ptyname + strlen(ptyname)- 2,
		   sizeof (utmp.ut_id));
    utmp.ut_type = DEAD_PROCESS;

    /* position to entry in utmp file */
    s = getutid(&utmp);

    /* set up the new entry */
    utmp.ut_type = USER_PROCESS;
    utmp.ut_exit.e_exit = 2;
    (void) strncpy(utmp.ut_user,
		   (pw && pw->pw_name) ? pw->pw_name : "????",
		   sizeof(utmp.ut_user));

    (void)strncpy(utmp.ut_id, ptyname + strlen(ptyname) - 2,
		  sizeof(utmp.ut_id));
    (void) strncpy (utmp.ut_line,
		    ptyname + strlen("/dev/"), sizeof (utmp.ut_line));

    (void) strncpy(utmp.ut_name, pw->pw_name,  sizeof(utmp.ut_name));

    utmp.ut_pid = getpid();
    utmp.ut_time = time ((long *) 0);

    (void) pututline(&utmp);
#endif
#else
    int fd;
    struct utmp utmp;
    struct passwd *p;

    fd = open("/etc/utmp", O_WRONLY);
    if (fd < 0)
	return;

    close(0);
    dup2(open(dev_path, O_RDWR), 0);

    utmp_slot = ttyslot();
    p = getpwuid(getuid());

    strcpy(utmp.ut_line, dev_path + 5);
    strcpy(utmp.ut_name,p->pw_name);
    utmp.ut_host[0] = '\0';
    utmp.ut_time = time(0);

    if (lseek(fd, utmp_slot * sizeof (struct utmp), SEEK_SET) == -1) {
	close(fd);
	return;
	}

    write(fd, (char *) &utmp, sizeof(utmp));
    close(fd);
#endif SVR4
    }

void clear_utmp() {
#ifndef SVR4
    struct utmp utmp;
    int fd;

    fd = open("/etc/utmp", O_WRONLY);
    if (fd < 0)
	return;

    bzero((char *) &utmp, sizeof(utmp));

    if (lseek(fd, utmp_slot * sizeof (struct utmp), SEEK_SET) == -1) {
	close(fd);
	return;
	}
    write(fd, (char *) &utmp, sizeof(utmp));
    close(fd);
#endif SVR4
    }

void pty_set_size(int fd, int x, int y) {
    struct winsize w;

    w.ws_row = y;
    w.ws_col = x;
    w.ws_xpixel = w.ws_ypixel = 0;
    (void) ioctl(fd, TIOCSWINSZ, &w);

#ifndef SVR4
    killpg (tcgetpgrp(fd), SIGWINCH);
#else SVR4
    kill (0 - tcgetpgrp(fd), SIGWINCH);
#endif SVR4
    }
