#ident "@(#)image.c	24.8 91/07/07 LIBNUCLEUS SMI"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */


#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <sys/types.h>
#include <sys/errno.h>
#include <signal.h>
#include <NeWS/PostScript.h>

#define cs_getorphanraster(CV) (cs_get_retainedpart(CV))

/* Open a possibly compressed file for reading */
int
open_read(fn)
    char       *fn;
{
    register	fd;
    int		pid;
    int		pipefd[2];
    char       *buf = (char *) malloc(strlen(fn) + 3);

    if ((fd = open(fn, 0)) >= 0)
	return fd;		/* found the uncompressed file. */
    sprintf(buf, "%s.Z", fn);	/* look again with .Z appended */
    if ((fd = open(buf, 0)) < 0) {
	free(buf);
	return -1;		/* Really can't find the file. */
    }
    free(buf);
    if (pipe(pipefd) < 0 || (pid = vfork()) < 0) {
	close(fd);
	return -2;		/* resource exhaustion */
    }
    if (pid == 0) {
	extern int  errno;
	/* SIGVTALRM is a SunOS feature */
	signal(SIGVTALRM, SIG_IGN);	/* ignore virtual time alarms */
	close(pipefd[0]);
	dup2(pipefd[1], 1);
	dup2(fd, 0);
	if (fd > 1)
	    close(fd);
	if (pipefd[1] > 1)
	    close(pipefd[1]);
	execlp("zcat", "zcat", 0);
	write(2, "readcanvas: ", 13);
	switch (errno) {
	case ENOMEM:
	    write(2, "not enough memory\n", 19);
	    break;
	case ENOENT:
	    write(2, "can't find zcat\n", 17);
	    break;
	}
	exit(1);
    }
    close(pipefd[1]);
    close(fd);
    return pipefd[0];
}


