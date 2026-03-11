/*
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

#ident "@(#)psh.c 23.9 91/12/17"

/*
 * Copyright (c) 1987,1988,1989,1990,1991 by Sun Microsystems, Inc.
 */

/*
 *  PostScript shell -- Used for building applications written
 *                      entirely in PostScript.
 *
 *  Usage: psh [-display display] [-i] [-s string] [{ - | file } ...]
 *
 *  -display display    specify host:display.screen
 *  -i                  send $PSHRC, $HOME/.pshrc or $OPENWINHOME/lib/pshrc
 *                           upon startup
 *  -s                  send arbitrary string upon startup
 *  -                   send stdin (e.g., psh foo.ps -)
 *  file                send file (contents)
 */


#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <poll.h>

#include <errno.h>

#include <NeWS/psio.h>
#include <NeWS/psmacros.h>

#define MAXPATHLEN	256
#define DELAY_MSECS	500		/* 1/2 second */
#define PSH_BUFSIZE	8192
#define NO_MORE_SENDS	1

char		buf[PSH_BUFSIZE];
char		*programname;
char		usage_fmt[] = "Usage: %s [-display display] [-i] [-s \"string\"] [{ - | file } ...]\n";

void		delay_exit(/* int status */);

extern char	*getenv();
extern void	exit();


main(argc, argv)
    int argc;
    char **argv;
{
    int		ifd, i, len, interactive, stat;
    char	*arg, *displayname, *string;
    char	*path, pathbuf[MAXPATHLEN+1];
    PSFILE	*psi, *pso;

    programname = argv[0];

    /* set defaults */
    displayname = NULL;
    string = NULL;
    interactive = 0;

    /* parse command line */
    for (i=1; i < argc; i++) {
	if (argv[i][0] != '-' || argv[i][1] == '\0')
	    break;
	arg = argv[i];
	len = strlen(arg);

	if (strncmp("-display", arg, len) == 0) {
	    displayname = argv[++i];
	} else if (strncmp("-interactive", arg, len) == 0) {
	    interactive = 1;
	} else if (strncmp("-string", arg, len) == 0) {
	    string = argv[++i];
	} else {
	    (void)fprintf(stderr, usage_fmt, programname);
	    exit(1);
	}
    }

    /* open connection to server */
    if (displayname == NULL)
        psi = ps_open_PostScript();
    else
        psi = ps_open_server(displayname);
    if (psi == 0) {
	(void)fprintf(stderr, "%s: Cannot connect to window server\n",
		      programname);
	exit(1);
    }
    pso = psio_getassoc(psi);

    /* optionally send .pshrc file */
    if (interactive) {
	ifd = -1;
	if (ifd == -1) {
	    if (path = getenv("PSHRC")) {
	        (void)strcpy(pathbuf, path);
	        ifd = open(pathbuf, O_RDONLY);
	    }
	}
	if (ifd == -1) {
	    if (path = getenv("HOME")) {
	        (void)sprintf(pathbuf, "%s/.pshrc", path);
	        ifd = open(pathbuf, O_RDONLY);
	    }
	}
	if (ifd == -1) {
	    if (path = getenv("OPENWINHOME")) {
	        (void)sprintf(pathbuf, "%s/lib/pshrc", path);
	        ifd = open(pathbuf, O_RDONLY);
	    }
	}
	if (ifd == -1) {
	    (void)fprintf(stderr, "%s: cannot open %s\n", programname, pathbuf);
	    delay_exit(1);
	}
	stat = processfile(ifd, fileno(stdout), psi, pso);
	(void)close(ifd);
    }

    if (string) {
        psio_fprintf(pso, " %s\n", string);
        psio_flush(pso);
	stat = 0;
    }

    if (i >= argc && ! string) {
	stat = processfile(fileno(stdin), fileno(stdout), psi, pso);
    } else {
	for ( ; i < argc; i++) {
	    arg = argv[i];
	    if (arg[0] == '-') {
	        if (arg[1] == '\0') {
		    stat = processfile(fileno(stdin), fileno(stdout), psi, pso);
		} else {
		    (void)fprintf(stderr, "%s: invalid switch \"%s\"\n",
			          programname, arg);
		    delay_exit(1);
	        }
	    } else {
	        if ((ifd = open(arg, O_RDONLY)) <= 0) {
		    (void)fprintf(stderr, "%s: cannot open %s\n",
				  programname, arg);
		    delay_exit(1);
	        }
		stat = processfile(ifd, fileno(stdout), psi, pso);
		(void)close(ifd);
	    }
	    if (stat < 0)
	        break;
        }

        /*
         * Check once more for server output since input eof may have been
         * reached before the server could respond with, say, a syntax error
         */
        if (stat >= 0)
            stat = processfile(-2, fileno(stdout), psi, pso);
    }

    /*
     * If the server closed the connection, tell the user about it
     */
    if (stat < 0) {
	(void)fprintf(stderr, "%s: NeWS server disconnected\n", programname);
	exit(1);
    }

    /*
     * Tell the server to close the connection -- and wait awhile
     */
    psio_fprintf(pso, "\n%s\n", "quit");
    psio_flush(pso);
    stat = processfile(-2, fileno(stdout), psi, pso);
    if (stat < 0)
        return(0);			/* normal exit */

    /*
     * If the server is waiting for RIGHT_PAREN or RIGHT_BRACE,
     * it won't disconnect since the "quit" (above) will be gobbled up.
     * We need to send and eof to the server so it will deal properly
     * with this case.  Unfortunately, there is a bug in SunOS 4.x such
     * that the reader (server) never gets the eof when shutdown is
     * issued.  The bug will be fixed in SunOS 5.0.
     */

/*
	WARNING!!!:  This is a workaround until shutdown(3N) works
	correctly on SVR4...
*/
#ifndef SVR4
    if ((stat = shutdown(psio_fileno(pso), NO_MORE_SENDS)) < 0)
	fprintf(stderr, "%s: unable to shut down socket\n", programname);
#endif

    /*
     * Now, wait (forever) for the server to disconnect.
     *
     * WE MUST NOT CLOSE THE CONNECTION TO THE SERVER!
     *
     * The major reason to wait forever, as opposed to exiting,
     * is because the client may not be finished with the connection.
     * Consider a client that requests timed (delayed) output...
     * The user can interrupt (e.g., Ctrl-C), if desired.
     */

    (void)processfile(-1, fileno(stdout), psi, pso);

    ps_close_server(psi);

    return(0);
}


int	
processfile(ifd, ofd, psi, pso)
    int ifd, ofd;
    PSFILE *psi, *pso;
{
    int         	psifd;
    unsigned long      	nfds;
    struct pollfd	readfds[2];
    int         	first = 1;

    psifd = psio_fileno(psi);

    readfds[0].fd = psifd;
    readfds[0].events = POLLIN;
    nfds = 1;

    if (ifd >= 0) {
        readfds[nfds].fd = ifd;
        readfds[nfds].events = POLLIN;
        nfds++;
    }

    while (1) {
	register    n;

	psio_flush(pso);
	if (ifd == -2) {
	    if (poll(readfds, nfds, DELAY_MSECS) < 0) {
	        perror(programname);
	        exit(1);
	    }
	    if (! readfds[0].revents)
		return 0;
	} else {
	    if (poll(readfds, nfds, -1) < 0) {
	        perror(programname);
	        exit(1);
	    }
	}

	if (readfds[0].revents) {
	    if (! (readfds[0].revents & POLLIN)) {
                /* 
                 * On SVR4, a POLLERR occurs when the server disconnects
		 * Is this a bug???
                 */
	        if ((readfds[0].revents & POLLERR)) 
		   return(-1);
		perror(programname);
		exit(1);
	    }
	    n = read(psifd, buf, sizeof(buf));
	    if (n < 0) {
		perror(programname);
		exit(1);
	    }
	    if (n == 0) {			/* server disconnected */
		return -1;
	    }
	    (void)write(ofd, buf, n);
	} else if (ifd >= 0 && readfds[1].revents) {
	    register char *p;
	    if (! (readfds[1].revents & POLLIN)) {
		/* 
		 * On SVR4, a POLLHUP occurs when the input file is
		 * disconnected (such as when it is a pipe).
		 */
		if ((readfds[1].revents & POLLHUP)) 
		   return(0);
		perror(programname);
		exit(1);
	    }
	    n = read(ifd, buf, sizeof(buf));
	    if (n < 0) {
		perror(programname);
		exit(1);
	    }
	    if (n == 0)	{			/* end of user input */
		return 0;
	    }
	    if (buf[0] == '#' && first)		/* for psh scripts */
		buf[0] = '%';
	    for (p = buf; --n >= 0; p++) {
		psio_putc(*p, pso);
	    }
	    first = 0;
	} else {
	    (void)fprintf(stderr, "%s: event on unknown file descriptor\n",
		          programname);
	    exit(1);
	}
    }
}



void
delay_exit(status)
    int status;
{
    unsigned long      	nfds;
    struct pollfd	readfds[1];

    /*
     * avoid "NeWS cannot resolve hostname" race on early termination
     * replace this poll stuff with usleep (when usleep gets implemented)
     */

    nfds = 0;
    if (poll(readfds, nfds, DELAY_MSECS) < 0)
        perror(programname);

    exit(status);
}
