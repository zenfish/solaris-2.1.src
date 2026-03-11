#ifndef lint
#define lint
static char sccsid [] = "@(#)npmess.h 1.1 91/05/23 Sun Microsystems, Inc.";
#endif

#define getmessage(a)	messages[(a)]

#define  LICENCE_INVALID          0
#define  LICENCE_EXPIRED          1
#define  LICENCE_NOFILE           2
#define  LICENCE_PASSWD_MACHINE   3
#define  LICENCE_NO_PASSWD        4
#define  LICENCE_PANIC            5
#define  LICENCE_REPORT           6
#define  LICENCE_ERROR            7

extern	char *messages[];
