#ifndef lint
static char sccsid[] = "@(#) miscOS.c 24.4 90/10/22";
#endif

/*-
 *	miscOS.c: utilities to support ddx code... Should go away...
 *	mostly stolen from X11/os/4.2bds/utils.c (@(#)utils.c 13.5 88/06/02)
 *
 *	Copyright (c) 1988 by Sun Microsystems, Inc. 
 */


#include <stdio.h>
#include <sys/time.h>
#include <dirent.h>
#include <string.h>

#include <server/server.h>
#include <portable/portable.h>

/* VARARGS */
void
ErrorF( f, s0, s1, s2, s3, s4, s5, s6, s7, s8, s9) /* limit of ten args */
    char *f;
    char *s0, *s1, *s2, *s3, *s4, *s5, *s6, *s7, *s8, *s9;
{
    fprintf(stderr, f, s0, s1, s2, s3, s4, s5, s6, s7, s8, s9);
}

#ifdef DEFDEPTH
/*
** Prints an error message on stderr and aborts the program.
*/

/* VARARGS */
void
ErrorF_Quit( f, s0, s1, s2, s3, s4, s5, s6, s7, s8, s9) /* limit of ten args */
    char *f;
    char *s0, *s1, *s2, *s3, *s4, *s5, *s6, *s7, *s8, *s9;
{
    fprintf(stderr, f, s0, s1, s2, s3, s4, s5, s6, s7, s8, s9);
    fflush(stderr);
    restore_keyboard();
    exit(1);
}
#endif /*DEFDEPTH*/

void
AbortServer()
{
    abort();
}

int
Error(str)
    char *str;
{
    perror(str);
}

int
GetTimeInMillis()
{
    struct timeval  tp;

    (void) gettimeofday(&tp, (struct timezone *)0);
    return((tp.tv_sec * 1000) + (tp.tv_usec / 1000));
}

#ifdef	OVERSCAN

#include <sys/types.h>
#include <sys/param.h>

#ifdef	SYS_4_1	/* HACK ALERT - REMOVE THIS ONCE 4.0 GOES AWAY */
#include <sundev/openpromio.h>
#else
/*
 * @(#)openpromio.h 1.2 89/05/04 SMI
 */

/*
 * Copyright 1989, Sun Microsystems, Inc.
 */

#ifndef sundev_openpromio_h
#define sundev_openpromio_h

#include <sys/ioccom.h>

struct openpromio {
        u_int   oprom_size;             /* real size of following array */
        char    oprom_array[1];         /* For property names and values */
                                        /* NB: Adjacent, Null terminated */
    };
#define OPROMMAXPARAM   1024            /* max size of array */

#ifdef SYSV
#define OPROMGETOPT     _IO('O',1)
#define OPROMSETOPT     _IO('O',2)
#define OPROMNXTOPT     _IO('O',3)
#else
#define OPROMGETOPT     _IO(O,1)
#define OPROMSETOPT     _IO(O,2)
#define OPROMNXTOPT     _IO(O,3)
#endif

#endif  /* sundev_openpromio_h */
#endif	/* SYS_4_1 */

#include <stdio.h>
#include <fcntl.h>
#include <string.h>

/*
 * 64 is the size of the largest (currently) property name
 * 512 is the size of the largest (currently) property value, viz. oem-message
 * the sizeof(u_int) is from struct openpromio
 */

#define MAXPROPSIZE     64
#define MAXVALSIZE      512
#define BUFSIZE         (MAXPROPSIZE + MAXVALSIZE + sizeof(u_int))
typedef union {
    char buf[BUFSIZE];
    struct openpromio opp;
} Oppbuf;

static int prom_fd;
static char *promdev = "/dev/openprom";

getNVpropval(pname, retstr)
    char        *pname;
    char        *retstr;
{
    Oppbuf  oppbuf;
    register struct openpromio *opp = &(oppbuf.opp);
    int prom_fd;

    /* If unable to open /dev/openprom must be older system */
    if ((prom_fd = open(promdev, O_RDONLY)) < 0)
      { return(0); }

    /* Look for the property we're looking for. */
    (void)strcpy(opp->oprom_array, pname);
    opp->oprom_size = MAXVALSIZE;
    if (ioctl(prom_fd, OPROMGETOPT, opp) < 0)
      { perror("OPROMGETOPT"); close(prom_fd); return(0); }

    /* Now close up and figure out what to return */
    close(prom_fd);
    if (opp->oprom_size <= 0)
      return(0);
    else
      { (void)strcpy(retstr, opp->oprom_array); return(1); }
}

#endif	OVERSCAN




/*
 * Scan the suspect directories looking for the best possible
 * package file to open. Package files have names like:
 *     foo.ps.1.0
 * We will try to find a package file with a major number that
 * matches. If we find more than one package file with the same
 * major number then choose the one with the highest minor number.
 *
 * The directories searched for now are:
 *	./NeWS/packages
 *	$OPENWINHOME/etc/NeWS/packages
 *
 * Return 0 for failure, 1 for success.
 */
int
osi_find_package(buf, namelen, name, majorversion, minorversion)
    char buf[];
    int namelen;
    char *name;
    int majorversion;
    int minorversion;
{
    extern char *openwinhome;
    int i;
    int protominor = -1;
    char tmp[1024];
    char tmp2[1024];
    char *dirname;
    DIR *dir;
    struct dirent *dirp;
    int n;
    int pmajor, pminor;
    char *dot1;

    /*
     * Paranoia. Don't allow names that contain "/".
     */
    if (strchr(name, '/'))
	return 0;

    for(i=0; i<2; i++) {
	/*
	 * REMINDJDN
	 * Should also check in the user's home directory?
	 */
	switch (i) {
	case 0:
	    dirname = "NeWS/packages";
	    break;

	case 1:
	    sprintf(tmp, "%s/etc/NeWS/packages", openwinhome);
	    dirname = tmp;
	    break;
	}

	dir = opendir(dirname);
	if (!dir)
	    break;

	while(dirp = readdir(dir)) {
	    /*
	     * Break the file name up into it's component parts.
	     */
	    dot1 = strchr(dirp->d_name, '.');
	    if (!dot1)
		continue;
	    if (dot1 - dirp->d_name != namelen)
		continue;
	    if (memcmp(dirp->d_name, name, namelen))
		continue;
	    /*
	     * Ok, we think we have the right name. Now pick out the
	     * major and minor version numbers.
	     */
	    n = sscanf(dot1, ".ps.%d.%d", &pmajor, &pminor);
	    if (n != 2)
		continue;

	    if (pmajor != majorversion || pminor < protominor)
		continue;

	    /*
	     * We're almost certain that we have a good candidate.
	     * Now do one last check to make sure that there aren't
	     * any trailing characters or other weirdness.
	     */
	    sprintf(tmp2, "%s.ps.%d.%d", name, pmajor, pminor);
	    if (strcmp(tmp2, dirp->d_name))
		continue;

	    /*
	     * We got one! Remember the particulars and then keep searching
	     * for another match with a higher minor number.
	     */
	    protominor = pminor;
	    sprintf(buf, "%s/%s", dirname, dirp->d_name);
	}
    }

    return protominor != -1;
}





