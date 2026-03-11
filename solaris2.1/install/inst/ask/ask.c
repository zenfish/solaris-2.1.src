#ifndef lint
#ident   "@(#)ask.c 1.2 92/07/17 SMI"
#endif				/* lint */
/*
 * Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved. Sun
 * considers its source code as an unpublished, proprietary trade secret, and
 * it is available only under strict license provisions.  This copyright
 * notice is placed here only to protect Sun in the event the source is
 * deemed a published work.  Dissassembly, decompilation, or other means of
 * reducing the object code to human readable form is prohibited by the
 * license agreement under which this code is provided to the user or company
 * in possession of this copy.
 * 
 * RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the Government
 * is subject to restrictions as set forth in subparagraph (c)(1)(ii) of the
 * Rights in Technical Data and Computer Software clause at DFARS 52.227-7013
 * and in similar clauses in the FAR and NASA FAR Supplement.
 */

#include <stdio.h>
#include <ctype.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <signal.h>

void expire();

/*
 * used to read input from the user with a timeout
 * args 1. # of seconds to wait
 *
 * exit 1 if timeout
 *      0 if response
 *
 * print the response the entered
 */
main(int argc, char ** argv)
{
	char buff[128];

	if (argc < 2)
		exit(0);

	signal(SIGALRM, expire);
	alarm(atoi(argv[1]));

	gets(buff);
	alarm(0);
	puts(buff);

	exit(0);
}

void expire()
{
	exit(1);
}
