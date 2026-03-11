
# line 2 "tocyacc.y"

#ident	"@(#)tocyacc.y	1.19 92/01/17 Copyright (c) 1990 Sun Microsystems, Inc."

#include "tocfile.h"

/*
 * Special document id designating this TOC entry as
 * root entry for the book - the entry that describes the book as a whole.
 */
#define	BOOK_ENTRY_ID		"BOOK_ENTRY"


extern TOCFILE	*toc;		// TOC file we're parsing
ATTRLIST	docattr;	// document attribute list

# define ATTRNAME_DOCID 257
# define ATTRNAME_TITLE 258
# define ATTRNAME_VIEW 259
# define ATTRNAME_PRINT 260
# define ATTRNAME_RANGE 261
# define ATTRNAME_OFFSET 262
# define ATTRNAME_BOOK 263
# define ATTRNAME_LABEL 264
# define ATTRNAME_TOCFILE 265
# define ATTRNAME_FILE 266
# define ATTRNAME_NODISPLAY 267
# define ATTRVAL_PUSH 268
# define ATTRVAL_POP 269
# define ATTRVAL_DOCKEY 270
# define ATTRVAL_BOOKID 271
# define ATTRVAL_VIEW_METHOD 272
# define ATTRVAL_PAGE_RANGE 273
# define ATTRVAL_PRINT_METHOD 274
# define ATTRVAL_INTEGER 275
# define ATTRVAL_STRING 276
# define SYNTAX_ERROR 277

#include <malloc.h>
#include <memory.h>
#include <values.h>

#ifdef __cplusplus

#ifndef yyerror
	void yyerror(const char *);
#endif

#ifndef yylex
#ifdef __EXTERN_C__
	extern "C" { int yylex(void); }
#else
	int yylex(void);
#endif
#endif
	int yyparse(void);

#endif
#define yyclearin yychar = -1
#define yyerrok yyerrflag = 0
extern int yychar;
extern int yyerrflag;
#ifndef YYSTYPE
#define YYSTYPE int
#endif
YYSTYPE yylval;
YYSTYPE yyval;
typedef int yytabelem;
#ifndef YYMAXDEPTH
#define YYMAXDEPTH 150
#endif
#if YYMAXDEPTH > 0
int yy_yys[YYMAXDEPTH], *yys = yy_yys;
YYSTYPE yy_yyv[YYMAXDEPTH], *yyv = yy_yyv;
#else	/* user does initial allocation */
int *yys;
YYSTYPE *yyv;
#endif
static int yymaxdepth = YYMAXDEPTH;
# define YYERRCODE 256

# line 224 "tocyacc.y"


#include "lex.yy.c"

yytabelem yyexca[] ={
-1, 1,
	0, -1,
	-2, 0,
	};
# define YYNPROD 30
# define YYLAST 64
yytabelem yyact[]={

    31,    30,    38,    37,    34,    18,    19,    22,    20,    21,
    26,    23,    35,    24,    25,    33,    32,    39,     7,    42,
    28,     4,     1,    29,    40,     5,    17,    16,    15,    14,
    13,    12,    11,    10,     9,    27,     8,     6,     3,     2,
     0,     0,     0,     0,     0,     0,     0,    36,     0,     0,
     0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     0,     0,     0,    41 };
yytabelem yypact[]={

  -236,-10000000,  -236,-10000000,  -252,-10000000,  -253,-10000000,  -248,-10000000,
-10000000,-10000000,-10000000,-10000000,-10000000,-10000000,-10000000,-10000000,  -275,  -256,
  -258,  -271,  -262,  -275,  -273,  -274,  -254,-10000000,-10000000,-10000000,
-10000000,-10000000,-10000000,-10000000,-10000000,-10000000,-10000000,-10000000,-10000000,-10000000,
  -236,  -250,-10000000 };
yytabelem yypgo[]={

     0,    22,    39,    38,    37,    36,    35,    34,    33,    32,
    31,    30,    29,    28,    27,    26,    23,    24 };
yytabelem yyr1[]={

     0,     1,     1,     5,     2,     4,     4,     4,     4,     4,
     4,     4,     4,     4,     4,     3,     7,    12,    16,    16,
     8,     9,    10,    11,    13,    14,    15,     6,    17,     6 };
yytabelem yyr2[]={

     0,     1,     5,     1,     9,     0,     4,     4,     4,     4,
     4,     4,     4,     4,     5,     5,     5,     5,     2,     2,
     5,     5,     5,     5,     5,     5,     5,     0,     1,     9 };
yytabelem yychk[]={

-10000000,    -1,    -2,    -3,   257,    -1,    -4,   270,    -5,    -7,
    -8,    -9,   -10,   -11,   -12,   -13,   -14,   -15,   258,   259,
   261,   262,   260,   264,   266,   267,   263,    -6,   268,   -16,
   276,   275,   272,   273,   275,   274,   -16,   276,   276,   271,
   -17,    -1,   269 };
yytabelem yydef[]={

     1,    -2,     1,     5,     0,     2,     3,    15,    27,     6,
     7,     8,     9,    10,    11,    12,    13,    14,     0,     0,
     0,     0,     0,     0,     0,     0,     0,     4,    28,    16,
    18,    19,    20,    21,    22,    23,    17,    24,    25,    26,
     1,     0,    29 };
typedef struct
#ifdef __cplusplus
	yytoktype
#endif
{ char *t_name; int t_val; } yytoktype;
#ifndef YYDEBUG
#	define YYDEBUG	0	/* don't allow debugging */
#endif

#if YYDEBUG

yytoktype yytoks[] =
{
	"ATTRNAME_DOCID",	257,
	"ATTRNAME_TITLE",	258,
	"ATTRNAME_VIEW",	259,
	"ATTRNAME_PRINT",	260,
	"ATTRNAME_RANGE",	261,
	"ATTRNAME_OFFSET",	262,
	"ATTRNAME_BOOK",	263,
	"ATTRNAME_LABEL",	264,
	"ATTRNAME_TOCFILE",	265,
	"ATTRNAME_FILE",	266,
	"ATTRNAME_NODISPLAY",	267,
	"ATTRVAL_PUSH",	268,
	"ATTRVAL_POP",	269,
	"ATTRVAL_DOCKEY",	270,
	"ATTRVAL_BOOKID",	271,
	"ATTRVAL_VIEW_METHOD",	272,
	"ATTRVAL_PAGE_RANGE",	273,
	"ATTRVAL_PRINT_METHOD",	274,
	"ATTRVAL_INTEGER",	275,
	"ATTRVAL_STRING",	276,
	"SYNTAX_ERROR",	277,
	"-unknown-",	-1	/* ends search */
};

char * yyreds[] =
{
	"-no such reduction-",
	"EntryList : /* empty */",
	"EntryList : Entry EntryList",
	"Entry : AttrDocId AttrList",
	"Entry : AttrDocId AttrList OptSubEntryList",
	"AttrList : /* empty */",
	"AttrList : AttrList AttrTitle",
	"AttrList : AttrList AttrView",
	"AttrList : AttrList AttrRange",
	"AttrList : AttrList AttrOffset",
	"AttrList : AttrList AttrPrint",
	"AttrList : AttrList AttrLabel",
	"AttrList : AttrList AttrFile",
	"AttrList : AttrList AttrNoDisplay",
	"AttrList : AttrList AttrBook",
	"AttrDocId : ATTRNAME_DOCID ATTRVAL_DOCKEY",
	"AttrTitle : ATTRNAME_TITLE AttrAlphaNum",
	"AttrLabel : ATTRNAME_LABEL AttrAlphaNum",
	"AttrAlphaNum : ATTRVAL_STRING",
	"AttrAlphaNum : ATTRVAL_INTEGER",
	"AttrView : ATTRNAME_VIEW ATTRVAL_VIEW_METHOD",
	"AttrRange : ATTRNAME_RANGE ATTRVAL_PAGE_RANGE",
	"AttrOffset : ATTRNAME_OFFSET ATTRVAL_INTEGER",
	"AttrPrint : ATTRNAME_PRINT ATTRVAL_PRINT_METHOD",
	"AttrFile : ATTRNAME_FILE ATTRVAL_STRING",
	"AttrNoDisplay : ATTRNAME_NODISPLAY ATTRVAL_STRING",
	"AttrBook : ATTRNAME_BOOK ATTRVAL_BOOKID",
	"OptSubEntryList : /* empty */",
	"OptSubEntryList : ATTRVAL_PUSH",
	"OptSubEntryList : ATTRVAL_PUSH EntryList ATTRVAL_POP",
};
#endif /* YYDEBUG */
#if !defined(lint) && !defined(__cplusplus)
static  char __yaccpar_sccsid1[] = "@(#) 14 May 1992 yaccpar 6.10 Copyr 1991 Sun Micro";
static  char __yaccpar_sccsid2[] = "@(#)RELEASE VERSION SC2.0 14 May 1992";
#endif

/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

/*
** Skeleton parser driver for yacc output
*/

/*
** yacc user known macros and defines
*/
#define YYERROR		goto yyerrlab
#define YYACCEPT	return(0)
#define YYABORT		return(1)
#define YYBACKUP( newtoken, newvalue )\
{\
	if ( yychar >= 0 || ( yyr2[ yytmp ] >> 1 ) != 1 )\
	{\
		yyerror( "syntax error - cannot backup" );\
		goto yyerrlab;\
	}\
	yychar = newtoken;\
	yystate = *yyps;\
	yylval = newvalue;\
	goto yynewstate;\
}
#define YYRECOVERING()	(!!yyerrflag)
#define YYNEW(type)	malloc(sizeof(type) * yynewmax)
#define YYCOPY(to, from, type) \
	(type *) memcpy(to, (char *) from, yynewmax * sizeof(type))
#define YYENLARGE( from, type) \
	(type *) realloc((char *) from, yynewmax * sizeof(type))
#ifndef YYDEBUG
#	define YYDEBUG	1	/* make debugging available */
#endif

/*
** user known globals
*/
int yydebug;			/* set to 1 to get debugging */

/*
** driver internal defines
*/
#define YYFLAG		(-10000000)

/*
** global variables used by the parser
*/
YYSTYPE *yypv;			/* top of value stack */
int *yyps;			/* top of state stack */

int yystate;			/* current state */
int yytmp;			/* extra var (lasts between blocks) */

int yynerrs;			/* number of errors */
int yyerrflag;			/* error recovery flag */
int yychar;			/* current input token number */



#ifdef YYNMBCHARS
#define YYLEX()		yycvtok(yylex())
/*
** yycvtok - return a token if i is a wchar_t value that exceeds 255.
**	If i<255, i itself is the token.  If i>255 but the neither 
**	of the 30th or 31st bit is on, i is already a token.
*/
#if defined(__STDC__) || defined(__cplusplus)
int yycvtok(int i)
#else
int yycvtok(i) int i;
#endif
{
	int first = 0;
	int last = YYNMBCHARS - 1;
	int mid;
	wchar_t j;

	if(i&0x60000000){/*Must convert to a token. */
		if( yymbchars[last].character < i ){
			return i;/*Giving up*/
		}
		while ((last>=first)&&(first>=0)) {/*Binary search loop*/
			mid = (first+last)/2;
			j = yymbchars[mid].character;
			if( j==i ){/*Found*/ 
				return yymbchars[mid].tvalue;
			}else if( j<i ){
				first = mid + 1;
			}else{
				last = mid -1;
			}
		}
		/*No entry in the table.*/
		return i;/* Giving up.*/
	}else{/* i is already a token. */
		return i;
	}
}
#else/*!YYNMBCHARS*/
#define YYLEX()		yylex()
#endif/*!YYNMBCHARS*/

/*
** yyparse - return 0 if worked, 1 if syntax error not recovered from
*/
#if defined(__STDC__) || defined(__cplusplus)
int yyparse(void)
#else
int yyparse()
#endif
{
	register YYSTYPE *yypvt;	/* top of value stack for $vars */

#if defined(__cplusplus) || defined(lint)
/*
	hacks to please C++ and lint - goto's inside switch should never be
	executed; yypvt is set to 0 to avoid "used before set" warning.
*/
	static int __yaccpar_lint_hack__ = 0;
	switch (__yaccpar_lint_hack__)
	{
		case 1: goto yyerrlab;
		case 2: goto yynewstate;
	}
	yypvt = 0;
#endif

	/*
	** Initialize externals - yyparse may be called more than once
	*/
	yypv = &yyv[-1];
	yyps = &yys[-1];
	yystate = 0;
	yytmp = 0;
	yynerrs = 0;
	yyerrflag = 0;
	yychar = -1;

#if YYMAXDEPTH <= 0
	if (yymaxdepth <= 0)
	{
		if ((yymaxdepth = YYEXPAND(0)) <= 0)
		{
			yyerror("yacc initialization error");
			YYABORT;
		}
	}
#endif

	{
		register YYSTYPE *yy_pv;	/* top of value stack */
		register int *yy_ps;		/* top of state stack */
		register int yy_state;		/* current state */
		register int  yy_n;		/* internal state number info */
	goto yystack;	/* moved from 6 lines above to here to please C++ */

		/*
		** get globals into registers.
		** branch to here only if YYBACKUP was called.
		*/
	yynewstate:
		yy_pv = yypv;
		yy_ps = yyps;
		yy_state = yystate;
		goto yy_newstate;

		/*
		** get globals into registers.
		** either we just started, or we just finished a reduction
		*/
	yystack:
		yy_pv = yypv;
		yy_ps = yyps;
		yy_state = yystate;

		/*
		** top of for (;;) loop while no reductions done
		*/
	yy_stack:
		/*
		** put a state and value onto the stacks
		*/
#if YYDEBUG
		/*
		** if debugging, look up token value in list of value vs.
		** name pairs.  0 and negative (-1) are special values.
		** Note: linear search is used since time is not a real
		** consideration while debugging.
		*/
		if ( yydebug )
		{
			register int yy_i;

			printf( "State %d, token ", yy_state );
			if ( yychar == 0 )
				printf( "end-of-file\n" );
			else if ( yychar < 0 )
				printf( "-none-\n" );
			else
			{
				for ( yy_i = 0; yytoks[yy_i].t_val >= 0;
					yy_i++ )
				{
					if ( yytoks[yy_i].t_val == yychar )
						break;
				}
				printf( "%s\n", yytoks[yy_i].t_name );
			}
		}
#endif /* YYDEBUG */
		if ( ++yy_ps >= &yys[ yymaxdepth ] )	/* room on stack? */
		{
			/*
			** reallocate and recover.  Note that pointers
			** have to be reset, or bad things will happen
			*/
			int yyps_index = (yy_ps - yys);
			int yypv_index = (yy_pv - yyv);
			int yypvt_index = (yypvt - yyv);
			int yynewmax;
#ifdef YYEXPAND
			yynewmax = YYEXPAND(yymaxdepth);
#else
			yynewmax = 2 * yymaxdepth;	/* double table size */
			if (yymaxdepth == YYMAXDEPTH)	/* first time growth */
			{
				char *newyys = (char *)YYNEW(int);
				char *newyyv = (char *)YYNEW(YYSTYPE);
				if (newyys != 0 && newyyv != 0)
				{
					yys = YYCOPY(newyys, yys, int);
					yyv = YYCOPY(newyyv, yyv, YYSTYPE);
				}
				else
					yynewmax = 0;	/* failed */
			}
			else				/* not first time */
			{
				yys = YYENLARGE(yys, int);
				yyv = YYENLARGE(yyv, YYSTYPE);
				if (yys == 0 || yyv == 0)
					yynewmax = 0;	/* failed */
			}
#endif
			if (yynewmax <= yymaxdepth)	/* tables not expanded */
			{
				yyerror( "yacc stack overflow" );
				YYABORT;
			}
			yymaxdepth = yynewmax;

			yy_ps = yys + yyps_index;
			yy_pv = yyv + yypv_index;
			yypvt = yyv + yypvt_index;
		}
		*yy_ps = yy_state;
		*++yy_pv = yyval;

		/*
		** we have a new state - find out what to do
		*/
	yy_newstate:
		if ( ( yy_n = yypact[ yy_state ] ) <= YYFLAG )
			goto yydefault;		/* simple state */
#if YYDEBUG
		/*
		** if debugging, need to mark whether new token grabbed
		*/
		yytmp = yychar < 0;
#endif
		if ( ( yychar < 0 ) && ( ( yychar = YYLEX() ) < 0 ) )
			yychar = 0;		/* reached EOF */
#if YYDEBUG
		if ( yydebug && yytmp )
		{
			register int yy_i;

			printf( "Received token " );
			if ( yychar == 0 )
				printf( "end-of-file\n" );
			else if ( yychar < 0 )
				printf( "-none-\n" );
			else
			{
				for ( yy_i = 0; yytoks[yy_i].t_val >= 0;
					yy_i++ )
				{
					if ( yytoks[yy_i].t_val == yychar )
						break;
				}
				printf( "%s\n", yytoks[yy_i].t_name );
			}
		}
#endif /* YYDEBUG */
		if ( ( ( yy_n += yychar ) < 0 ) || ( yy_n >= YYLAST ) )
			goto yydefault;
		if ( yychk[ yy_n = yyact[ yy_n ] ] == yychar )	/*valid shift*/
		{
			yychar = -1;
			yyval = yylval;
			yy_state = yy_n;
			if ( yyerrflag > 0 )
				yyerrflag--;
			goto yy_stack;
		}

	yydefault:
		if ( ( yy_n = yydef[ yy_state ] ) == -2 )
		{
#if YYDEBUG
			yytmp = yychar < 0;
#endif
			if ( ( yychar < 0 ) && ( ( yychar = YYLEX() ) < 0 ) )
				yychar = 0;		/* reached EOF */
#if YYDEBUG
			if ( yydebug && yytmp )
			{
				register int yy_i;

				printf( "Received token " );
				if ( yychar == 0 )
					printf( "end-of-file\n" );
				else if ( yychar < 0 )
					printf( "-none-\n" );
				else
				{
					for ( yy_i = 0;
						yytoks[yy_i].t_val >= 0;
						yy_i++ )
					{
						if ( yytoks[yy_i].t_val
							== yychar )
						{
							break;
						}
					}
					printf( "%s\n", yytoks[yy_i].t_name );
				}
			}
#endif /* YYDEBUG */
			/*
			** look through exception table
			*/
			{
				register int *yyxi = yyexca;

				while ( ( *yyxi != -1 ) ||
					( yyxi[1] != yy_state ) )
				{
					yyxi += 2;
				}
				while ( ( *(yyxi += 2) >= 0 ) &&
					( *yyxi != yychar ) )
					;
				if ( ( yy_n = yyxi[1] ) < 0 )
					YYACCEPT;
			}
		}

		/*
		** check for syntax error
		*/
		if ( yy_n == 0 )	/* have an error */
		{
			/* no worry about speed here! */
			switch ( yyerrflag )
			{
			case 0:		/* new error */
				yyerror( "syntax error" );
				goto skip_init;
			yyerrlab:
				/*
				** get globals into registers.
				** we have a user generated syntax type error
				*/
				yy_pv = yypv;
				yy_ps = yyps;
				yy_state = yystate;
			skip_init:
				yynerrs++;
				/* FALLTHRU */
			case 1:
			case 2:		/* incompletely recovered error */
					/* try again... */
				yyerrflag = 3;
				/*
				** find state where "error" is a legal
				** shift action
				*/
				while ( yy_ps >= yys )
				{
					yy_n = yypact[ *yy_ps ] + YYERRCODE;
					if ( yy_n >= 0 && yy_n < YYLAST &&
						yychk[yyact[yy_n]] == YYERRCODE)					{
						/*
						** simulate shift of "error"
						*/
						yy_state = yyact[ yy_n ];
						goto yy_stack;
					}
					/*
					** current state has no shift on
					** "error", pop stack
					*/
#if YYDEBUG
#	define _POP_ "Error recovery pops state %d, uncovers state %d\n"
					if ( yydebug )
						printf( _POP_, *yy_ps,
							yy_ps[-1] );
#	undef _POP_
#endif
					yy_ps--;
					yy_pv--;
				}
				/*
				** there is no state on stack with "error" as
				** a valid shift.  give up.
				*/
				YYABORT;
			case 3:		/* no shift yet; eat a token */
#if YYDEBUG
				/*
				** if debugging, look up token in list of
				** pairs.  0 and negative shouldn't occur,
				** but since timing doesn't matter when
				** debugging, it doesn't hurt to leave the
				** tests here.
				*/
				if ( yydebug )
				{
					register int yy_i;

					printf( "Error recovery discards " );
					if ( yychar == 0 )
						printf( "token end-of-file\n" );
					else if ( yychar < 0 )
						printf( "token -none-\n" );
					else
					{
						for ( yy_i = 0;
							yytoks[yy_i].t_val >= 0;
							yy_i++ )
						{
							if ( yytoks[yy_i].t_val
								== yychar )
							{
								break;
							}
						}
						printf( "token %s\n",
							yytoks[yy_i].t_name );
					}
				}
#endif /* YYDEBUG */
				if ( yychar == 0 )	/* reached EOF. quit */
					YYABORT;
				yychar = -1;
				goto yy_newstate;
			}
		}/* end if ( yy_n == 0 ) */
		/*
		** reduction by production yy_n
		** put stack tops, etc. so things right after switch
		*/
#if YYDEBUG
		/*
		** if debugging, print the string that is the user's
		** specification of the reduction which is just about
		** to be done.
		*/
		if ( yydebug )
			printf( "Reduce by (%d) \"%s\"\n",
				yy_n, yyreds[ yy_n ] );
#endif
		yytmp = yy_n;			/* value to switch over */
		yypvt = yy_pv;			/* $vars top of value stack */
		/*
		** Look in goto table for next state
		** Sorry about using yy_state here as temporary
		** register variable, but why not, if it works...
		** If yyr2[ yy_n ] doesn't have the low order bit
		** set, then there is no action to be done for
		** this reduction.  So, no saving & unsaving of
		** registers done.  The only difference between the
		** code just after the if and the body of the if is
		** the goto yy_stack in the body.  This way the test
		** can be made before the choice of what to do is needed.
		*/
		{
			/* length of production doubled with extra bit */
			register int yy_len = yyr2[ yy_n ];

			if ( !( yy_len & 01 ) )
			{
				yy_len >>= 1;
				yyval = ( yy_pv -= yy_len )[1];	/* $$ = $1 */
				yy_state = yypgo[ yy_n = yyr1[ yy_n ] ] +
					*( yy_ps -= yy_len ) + 1;
				if ( yy_state >= YYLAST ||
					yychk[ yy_state =
					yyact[ yy_state ] ] != -yy_n )
				{
					yy_state = yyact[ yypgo[ yy_n ] ];
				}
				goto yy_stack;
			}
			yy_len >>= 1;
			yyval = ( yy_pv -= yy_len )[1];	/* $$ = $1 */
			yy_state = yypgo[ yy_n = yyr1[ yy_n ] ] +
				*( yy_ps -= yy_len ) + 1;
			if ( yy_state >= YYLAST ||
				yychk[ yy_state = yyact[ yy_state ] ] != -yy_n )
			{
				yy_state = yyact[ yypgo[ yy_n ] ];
			}
		}
					/* save until reenter driver code */
		yystate = yy_state;
		yyps = yy_ps;
		yypv = yy_pv;
	}
	/*
	** code supplied by user is placed in this switch
	*/
	switch( yytmp )
	{
		
case 1:
# line 80 "tocyacc.y"
{
				DbgLow("EntryList (empty)" << endl);

				if (toc->LastEntry() != STATUS_OK)
					return(STATUS_FAILED);
			    } break;
case 2:
# line 87 "tocyacc.y"
{
				DbgLow("EntryList: Entry" << endl);
			    } break;
case 3:
# line 93 "tocyacc.y"
{
				DbgLow("Entry: AttrList" << endl);

				if (docattr[DOC_ID] == BOOK_ENTRY_ID) {
					if (toc->AddBookEntry(docattr)
								!= STATUS_OK)
						return(STATUS_FAILED);
				} else {
					if (toc->AddEntry(docattr) !=STATUS_OK)
						return(STATUS_FAILED);
				}

				docattr.Clear();    // clear list for next doc
			    } break;
case 4:
# line 109 "tocyacc.y"
{
				DbgLow("Entry: OptSubEntryList" << endl);
			    } break;
case 14:
# line 124 "tocyacc.y"
{
				DbgLow("AttrList" << endl);
			    } break;
case 15:
# line 131 "tocyacc.y"
{
				DbgLow("AttrDocId: " << yytext << endl);
				docattr[DOC_ID] = yytext;
			    } break;
case 16:
# line 138 "tocyacc.y"
{
				DbgLow("AttrTitle: " << yytext << endl);
				docattr[DOC_TITLE] = yytext;	
			    } break;
case 17:
# line 146 "tocyacc.y"
{
				DbgLow("Attrlabel: " << yytext << endl);
				docattr[DOC_LABEL] = yytext;	
			    } break;
case 20:
# line 156 "tocyacc.y"
{
				DbgLow("AttrView: " << yytext << endl);
				docattr[DOC_VIEW_METHOD] = yytext;
			    } break;
case 21:
# line 163 "tocyacc.y"
{
				DbgLow("AttrRange: " << yytext << endl);
				docattr[DOC_PAGE_RANGE] = yytext;
			    } break;
case 22:
# line 170 "tocyacc.y"
{
				DbgLow("AttrOffset: " << yytext << endl);
				docattr[DOC_PAGE_OFFSET] = yytext;
			    } break;
case 23:
# line 177 "tocyacc.y"
{
				DbgLow("AttrPrint: " << yytext << endl);
				docattr[DOC_PRINT_METHOD] = yytext;
			    } break;
case 24:
# line 184 "tocyacc.y"
{
				DbgLow("AttrFile: " << yytext << endl);
				docattr[DOC_FILE] = yytext;
			    } break;
case 25:
# line 191 "tocyacc.y"
{
				DbgLow("AttrNoDisplay: " << yytext << endl);
				docattr[DOC_NODISPLAY] = yytext;
			    } break;
case 26:
# line 199 "tocyacc.y"
{
				DbgLow("AttrBook: " << yytext << endl);
				docattr[DOC_FIRST_CHILD] = yytext;
			    } break;
case 28:
# line 208 "tocyacc.y"
{
				DbgLow("OptSubEntryList: push" << endl);

				toc->Push();
			    } break;
case 29:
# line 217 "tocyacc.y"
{
				DbgLow("OptSubEntryList: pop" << endl);

				toc->Pop();
			    } break;
	}
	goto yystack;		/* reset registers in driver code */
}

