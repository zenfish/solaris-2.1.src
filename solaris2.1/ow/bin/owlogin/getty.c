#ident "@(#)getty.c	1.7 91/04/17 OWLOGIN SMI"


#include <errno.h>
#include <fcntl.h>
#include <sys/termios.h>
#include <string.h>

#include <sys/stat.h>

#include "misc.h"


void
DoGettyStuff(tty)
    char *tty;
{
    char ttybuf[32];
    struct termios dc;

    if (tty) {
	(void) setsid();
	(void) close(0); (void) close(1); (void) close(2);

	strcpy(ttybuf, "/dev/");
	strcat(ttybuf, tty);

	/*
	 * Reset the permissions on framebuffer and tty
	 */
	(void) set_fb_attrs(ttybuf, 0, 0);
	chown(ttybuf, 0, 0);
	chmod(ttybuf, 0622);

	if (open(ttybuf, O_RDWR) < 0) {
	    LogWarning("Couldn't open tty device %s (%m)", ttybuf);
	    exit(-1);
	}
	(void) dup2(0, 1); (void) dup2(0, 2);

	/*
	 * gag
	 *
	 * This faithfully reproduces std.9600 terminal setup.
	 *
	 * A better (?) solution would be to incoporate the gettytab
	 * parsing code from getty, and use that to set the terminal.
	 */
	dc.c_iflag = BRKINT|IGNPAR|ISTRIP|ICRNL|IXON|IMAXBEL;
	dc.c_oflag = OPOST|ONLCR|XTABS;
	dc.c_cflag = B9600|CS7|PARENB|HUPCL|CREAD;
	dc.c_lflag = ISIG|IEXTEN|ICANON|ECHO|ECHOE|ECHOK|ECHOCTL|ECHOKE;
	dc.c_line = 0;
	dc.c_cc[VINTR] = CINTR;
	dc.c_cc[VQUIT] = CQUIT;
	dc.c_cc[VERASE] = CERASE;
	dc.c_cc[VKILL] = CKILL;
	dc.c_cc[VEOF] = CEOF;
	dc.c_cc[VEOL] = CEOL;
	dc.c_cc[VEOL2] = CEOL2;
	dc.c_cc[VSWTCH] = CSWTCH;
	dc.c_cc[VSTART] = CSTART;
	dc.c_cc[VSTOP] = CSTOP;
	dc.c_cc[VSUSP] = CSUSP;
	dc.c_cc[VDSUSP] = CDSUSP;
	dc.c_cc[VREPRINT] = CRPRNT;
	dc.c_cc[VDISCARD] = CFLUSH;
	dc.c_cc[VDISCARD] = CFLUSH;
	dc.c_cc[VWERASE] = CWERASE;
	dc.c_cc[VLNEXT] = CLNEXT;

	(void) ioctl(0, TCSETS, &dc);
    }

    return;
}


int
SetNoEcho(fd)
    int fd;
{
    struct termios dc;

    ioctl(fd, TCGETS, &dc);
    dc.c_lflag &= ~(ECHO);
    ioctl(fd, TCSETS, &dc);
    return;
}
