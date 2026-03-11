/*	Copyright (c) 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)allprint.c	6.1"
#ident	"@(#)libl:lib/allprint.c	1.4"
# include <stdio.h>

# include <stdlib.h>
# include <sys/euc.h>
# include <ctype.h>
# include <widec.h>
# include <wctype.h>
# include "rel_common.h"

# ifndef JLSLEX
# define CHR    char
# define YYTEXT yytext
# define YYLENG yyleng
# define YYINPUT yyinput
# define YYUNPUT yyunput
# define YYOUTPUT yyoutput
# endif

allprint(c)
  CHR c; {
	extern FILE *yyout;
	switch(c){
		case '\n':
			fprintf(yyout,"\\n");
			break;
		case '\t':
			fprintf(yyout,"\\t");
			break;
		case '\b':
			fprintf(yyout,"\\b");
			break;
		case ' ':
			fprintf(yyout,"\\_");
			break;
		default:
                if(!iswprint(c))
                    fprintf(yyout,"\\x%-2x",c);
                else
                    putwc(c,yyout);
			break;
		}
	return;
	}
sprint(s)
  CHR *s; {
	while(*s)
		allprint(*s++);
	return;
	}
