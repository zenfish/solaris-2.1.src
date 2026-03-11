#ident "@(#)si_fidio.c 1.1 92/03/25"

/*      Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
        Sun considers its source code as an unpublished, proprietary
        trade secret, and it is available only under strict license
        provisions.  This copyright notice is placed here only to protect
        Sun in the event the source is deemed a published work.  Dissassembly,
        decompilation, or other means of reducing the object code to human
        readable form is prohibited by the license agreement under which
        this code is provided to the user or company in possession of this
        copy.

        RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the 
        Government is subject to restrictions as set forth in subparagraph 
        (c)(1)(ii) of the Rights in Technical Data and Computer Software 
        clause at DFARS 52.227-7013 and in similar clauses in the FAR and 
        NASA FAR Supplement.
 */

#include <stdio.h>
#include <limits.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/param.h>
#include <sys/filio.h>
#include <stdlib.h>
#include <unistd.h>

/*
 * fiodio - enable/disable/query asynchronous metadata writes.
 *
 * Arguments:
 *	fs_path - pathname of the filesystem mount point.
 *	set	- action to take on the above pathname
 *		0 = disable asynchronous metadata writes.
 *		1 = enable asynchronous metadata writes.
 *		2 = query the status of the asynchronous metadata writes
 *		    flag.
 *
 * Return values:
 *	-1 = failure
 *	0,1,2 = value of request sent in, or the status of the flag if this is 
 *		a query request.
 *
 * General Overview:
 *	Create a file under the fs_path passed in.
 *	Execute the appropriate ioctl().
 *	Remove the created file.
 */


static char file_path[MAXPATHLEN];

int
fiodio(char *fs_path, u_long set)
{

    int	fd;
    int mypid = getpid();

    if (geteuid()) {
	fprintf(stderr, "fiodio(): Must be root!\n");
	return -1;
    }
    if (strcmp(fs_path,"/") == 0) 
	sprintf(file_path, "%s%s%d", fs_path, "....", mypid);
    else
	sprintf(file_path, "%s/%s%d", fs_path, "....", mypid);

    if ((fd = open(file_path, O_WRONLY | O_CREAT | O_EXCL, 0644)) == -1) {
	fprintf(stderr, "fiodio(): open(%s) failed!\n", fs_path);
	perror("");
	return -1;
    }
    if (set != 2) {
	if (ioctl(fd, _FIOSDIO, &set) == -1) {
	    fprintf(stderr, "fiodio(): ioctl(%s,_FIOSDIO,%d) failed!\n", fs_path,
			    set);
	    perror("");
	    (void)close(fd);
	    (void) unlink(file_path);
	    return -1;
	}
    } else {
	if (ioctl(fd, _FIOGDIO, &set) == -1) {
	    fprintf(stderr, "fiodio(): ioctl(%s,_FIOGDIO,%d) failed!\n", fs_path,
			    set);
	    perror("");
	    (void)close(fd);
	    (void) unlink(file_path);
	    return -1;
	}
    }
    (void) close(fd);
    (void) unlink(file_path);
    return set;
}

