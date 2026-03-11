static char     sccsid[] = "@(#)get_prp_buf.c 1.2 6/1/92 Copyright 1984 Sun Micro";

#include <stdio.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/fcntl.h>
#include <sys/openpromio.h>

extern int errno ;
extern char *sys_errlist[] ;

#define	FAIL		-1
#define SUCCESS		0

#define MAXPROPSIZE	128
#define INFOBUFSIZE	512
#define BUFSIZE		512

typedef union {
	char	buf[BUFSIZE];
	struct	openpromio opp;
} Oppbuf ;

Oppbuf oppbuf ;
int fd ;

getpropval(opp)
struct openpromio *opp;
{
	int i ;

	if ( (i=ioctl(fd, OPROMGETPROP,opp)) < 0 )
	    return(FAIL);
	return(SUCCESS);
}

unsigned *
get_prp_buf()
{
	struct openpromio *opp = &(oppbuf.opp);
	uint_t *ptr1, *ptr2 ;
	int i ;
	unsigned *pt ;

	if ( (fd = open("/dev/openprom",O_RDONLY)) < 0 ) {
	    printf("Open /dev/openprom failed: %s\n",sys_errlist[errno]);
	    exit(-1);
	}

	opp->oprom_size = INFOBUFSIZE;
	ptr1 = (uint_t *)(opp->oprom_array);
	*ptr1 = 0 ;		/* start with root node */

	if ((i = ioctl(fd,OPROMNEXT, opp)) < 0) {
	    printf("ioctl failed on OPROMNEXT:%s\n",sys_errlist[errno]);
	    exit(-2);
	}

	memset(oppbuf.buf, 0, BUFSIZE);
	opp->oprom_size = INFOBUFSIZE;
	strcpy(opp->oprom_array,"system-report");
	if ( getpropval(opp) == FAIL || (opp->oprom_size == FAIL )) {
	    printf("getpropval failed: %s\n",sys_errlist[errno]);
	    exit(-3);
	}
	pt = (unsigned *)oppbuf.buf;
	pt++;
	return(pt);
}

dump()
{
	unsigned *pt ;
	int i ;

	pt = (unsigned *)&oppbuf ;
	for ( i=0; i<60; i++ ) {
	    printf("%x\n",*pt);
	    pt++;
	}
}
