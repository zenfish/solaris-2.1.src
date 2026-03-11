/*	Copyright (c) 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)libmain.c	6.1"
#ident	"@(#)libl:lib/main.c	1.4"
# include "stdio.h"
extern void exit();
main(){
yylex();
exit(0);
/*NOTREACHED*/
}
