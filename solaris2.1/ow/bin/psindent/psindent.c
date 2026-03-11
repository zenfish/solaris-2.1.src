#include <stdio.h>
# define U(x) x
# define NLSTATE yyprevious=YYNEWLINE
# define BEGIN yybgin = yysvec + 1 +
# define INITIAL 0
# define YYLERR yysvec
# define YYSTATE (yyestate-yysvec-1)
# define YYOPTIM 1
# define YYLMAX BUFSIZ
#ifndef __cplusplus
# define output(c) (void)putc(c,yyout)
#else
# define lex_output(c) (void)putc(c,yyout)
#endif

#if defined(__cplusplus) || defined(__STDC__)

#if defined(__cplusplus) && defined(__EXTERN_C__)
extern "C" {
#endif
	int yyback(int *, int);
	int yyinput(void);
	int yylook(void);
	void yyoutput(int);
	int yyracc(int);
	int yyreject(void);
	void yyunput(int);
	int yylex(void);
#ifdef YYLEX_E
	void yywoutput(wchar_t);
	wchar_t yywinput(void);
#endif
#ifndef yyless
	void yyless(int);
#endif
#ifndef yywrap
	int yywrap(void);
#endif
#ifdef LEXDEBUG
	void allprint(char);
	void sprint(char *);
#endif
#if defined(__cplusplus) && defined(__EXTERN_C__)
}
#endif

#ifdef __cplusplus
extern "C" {
#endif
	void exit(int);
#ifdef __cplusplus
}
#endif

#endif
# define unput(c) {yytchar= (c);if(yytchar=='\n')yylineno--;*yysptr++=yytchar;}
# define yymore() (yymorfg=1)
#ifndef __cplusplus
# define input() (((yytchar=yysptr>yysbuf?U(*--yysptr):getc(yyin))==10?(yylineno++,yytchar):yytchar)==EOF?0:yytchar)
#else
# define lex_input() (((yytchar=yysptr>yysbuf?U(*--yysptr):getc(yyin))==10?(yylineno++,yytchar):yytchar)==EOF?0:yytchar)
#endif
#define ECHO fprintf(yyout, "%s",yytext)
# define REJECT { nstr = yyreject(); goto yyfussy;}
int yyleng; extern char yytext[];
int yymorfg;
extern char *yysptr, yysbuf[];
int yytchar;
FILE *yyin = {stdin}, *yyout = {stdout};
extern int yylineno;
struct yysvf { 
	struct yywork *yystoff;
	struct yysvf *yyother;
	int *yystops;};
struct yysvf *yyestate;
extern struct yysvf yysvec[], *yybgin;


# line 5 "psindent.l"
/*
@(#)psindent.l 23.2 91/03/15 SMI
- Name changed to psindent from pspp
- Name changes to pstags from ptags
- Missing rules for keywords: send, store, case, (for, forall, repeat & loop)
- Missing rules to implement NDE Conventions for {}, [], for, ifelse...
  which indent if the statement will not fit on one line.
RA 89/03/06

                    Copyright (c) 1989, Josh Siegel

You may copy the pspp kit in whole or in part as long as you don't try to
make money off it, or pretend that you wrote it.

 Version 0.08
    Fixed another core dump problem with lines that were toooo long.
    Fixed another comment problem.

 Version 0.07
    Fixed two more comment bugs.
    Fixed a core dump when I get a string over BUFSIZ (stdio.h) long.

 Version 0.06
    Fixed comment lines getting stuck together (bug by Dave Yost).

 Version 0.05
    Removed some code that wasn't needed.
    Fixed a "cdef" indentation problem
    Added a manual page
    Added ptags function

 Version 0.04
    Fixed a fix in 0.03
    Made it callable on files and sets of files.

 Version 0.03
    Fixed run away white space problem...
    Fixed (()) matching
    Fixed it turning (\(\)) into (\\(\\))

 Version 0.02
    Added bracstack as well as fixing problems associated with class.ps

 Version 0.01
    initial release
*/

#include <config/generic.h>
#include <portable/portable.h>

#ifdef SYSV
#define index(a,b) strchr(a,b)
#endif

#define FLAG_BA        0x1
#define FLAG_BB        0x2
#define FLAG_BS        0x4
#define FLAG_CBA    0x8
#define FLAG_CBB    0x10
#define FLAG_CEA    0x20
#define FLAG_CEB    0x40
#define FLAG_DA        0x80
#define FLAG_DB        0x100
#define FLAG_DBA    0x200
#define FLAG_DBB    0x400
#define FLAG_DEA    0x800
#define FLAG_DEB    0x1000
#define FLAG_EA        0x2000
#define FLAG_EB        0x4000
#define FLAG_LCA    0x8000
#define FLAG_LCB    0x10000
#define FLAG_RCA    0x20000
#define FLAG_RCB    0x40000
#define FLAG_PN        0x80000
#define FLAG_IB        0x100000
#define FLAG_IA        0x200000
#define FLAG_LBB    0x400000
#define FLAG_LBA    0x800000
#define FLAG_RBB    0x1000000
#define FLAG_RBA    0x2000000
#define FLAG_GSB    0x4000000
#define FLAG_GSA    0x8000000
#define FLAG_GRB    0x10000000
#define FLAG_GRA    0x20000000
#define FLAG_GI        0x40000000
#define FLAG_RA     0x80000000

#define DEFAULT_FLAG (FLAG_BA|FLAG_BB|FLAG_BS|FLAG_CBA|FLAG_CBB|\
        FLAG_CEA|FLAG_CEB|FLAG_DA|FLAG_DBA|FLAG_DBB|FLAG_DEA|\
        FLAG_DEB|FLAG_EA|FLAG_EB|FLAG_LCA|FLAG_RCB| \
        FLAG_PN | FLAG_IA | FLAG_GI)

#define check_flag(x) ((x) & flags)

#define STACK_LEVELS 32

int neednew,i,level,braclevel,flags,minlevel;
int bracstack[STACK_LEVELS],bracpnt;
char *fname;
# define PSTAGS 2
# define PSINDENT 4
# define NEVER 6
# define YYNEWLINE 10
yylex(){
int nstr; extern int yyprevious;
#ifdef __cplusplus
/* to avoid CC and lint complaining yyfussy not being used ...*/
static int __lex_hack = 0;
if (__lex_hack) goto yyfussy;
#endif
while((nstr = yylook()) >= 0)
yyfussy: switch(nstr){
case 0:
if(yywrap()) return(0); break;
case 1:

# line 107 "psindent.l"
       {
            int pcount;

            pcount=1;
            i = 1;

            while(pcount) {
                yytext[i]=input();
                switch(yytext[i]) {
                    case '\\':
                        i++;
                        yytext[i]=input();
                        break;
                    case '(': 
                        pcount++; 
                        if(check_flag(FLAG_BS)) {
                            yytext[i++]='\\';
                            yytext[i]='(';
                        }
                        break;
                    case ')': 
                        pcount--; 
                        if(pcount) {
                            if(check_flag(FLAG_BS)) {
                                yytext[i++]='\\';
                                yytext[i]=')';
                            }
                        }
                        break;
                    case '\n':
                        yytext[i++]='\\';
                        yytext[i]='n';
                        break;
                    default: break;
                }
                i++;
				if(i >= BUFSIZ-1) {
            		yytext[i]= '\0';
            		newline();
            		fprintf(yyout,"%s",yytext);
					i = 0;
				}
            }
            yytext[i]= '\0';
            newline();
            fprintf(yyout,"%s",yytext);
        }
break;
case 2:

# line 155 "psindent.l"
   { /* Yet another special case */ 
		newline(); 
		fprintf(yyout,yytext); 
	}
break;
case 3:

# line 160 "psindent.l"
   { /* Rule 3 */
                if(check_flag(FLAG_DB))  
                    neednew=1;
                newline(); 
                fprintf(yyout,"%s",yytext);
                if(check_flag(FLAG_DA)) 
                    neednew=1;
        }
break;
case 4:

# line 169 "psindent.l"
   { /* Rule 4 */
        if(check_flag(FLAG_LCB))
            neednew=1;
        newline();
        level++;
        pushbraclevel();
        fprintf(yyout,"%s",yytext);
        if(check_flag(FLAG_LCA))
            neednew=1;
    }
break;
case 5:

# line 180 "psindent.l"
   { /* rule 5 */
    if(check_flag(FLAG_RCB))
        neednew=1;
    level--;
    popbraclevel();
    newline();
    fprintf(yyout,"%s",yytext);
    if(check_flag(FLAG_RCA))
        neednew=1;
    }
break;
case 6:

# line 191 "psindent.l"
   { /* Rule 6 */
                switch(yytext[0]) {
                case 'd':
                    if(check_flag(FLAG_DBB))
                        neednew=1;
                    break;
                case 'b':
                    if(check_flag(FLAG_BB))
                        neednew=1;
                    break;
                case 'c':
                    if(check_flag(FLAG_CBB))
                        neednew=1;
                    break;
                case 'g':
                    if(check_flag(FLAG_GSB))
                        neednew=1;
                    break;
                case '[':
                    if(check_flag(FLAG_LBB))
                        neednew=1;
                    break;
                }
                newline();
            
                fprintf(yyout,"%s",yytext);
                braclevel++;
                switch(yytext[0]) {
                case 'd':
                    if(check_flag(FLAG_DBA))
                        neednew=1;
                    break;
                case 'b':
                    if(check_flag(FLAG_BA))
                        neednew=1;
                    break;
                case 'c':
                    if(check_flag(FLAG_CBA))
                        neednew=1;
                    break;
                case 'g':
                    if(check_flag(FLAG_GSA)) 
                        neednew=1;
                    if(!check_flag(FLAG_GI))
                        braclevel--;
                    break;
                case '[':
                    if(check_flag(FLAG_LBA))
                        neednew=1;
                    break;
                }
            }
break;
case 7:

# line 245 "psindent.l"
    { /* Rule 7 */
                braclevel--;
                switch(yytext[0]) {
                case 'd':
                    if(check_flag(FLAG_DEB))
                        neednew=1;
                    break;
                case 'e':
                    if(check_flag(FLAG_EB))
                        neednew=1;
                    break;
                case 'c':
                    if(check_flag(FLAG_CEB))
                        neednew=1;
                    break;
                case 'g':
                    if(check_flag(FLAG_GRB))
                        neednew=1;
                    if(!check_flag(FLAG_GI))
                        braclevel++;
                    break;
                case ']':
                    if(check_flag(FLAG_RBB)) 
                        neednew=1;
                    break;
                }

                newline();
                fprintf(yyout,"%s",yytext);
                switch(yytext[0]) {
                case 'd':
                    if(check_flag(FLAG_DEA))
                        neednew=1;
                    break;
                case 'e':
                    if(check_flag(FLAG_EA))
                        neednew=1;
                    break;
                case 'c':
                    if(check_flag(FLAG_CEA))
                        neednew=1;
                    break;
                case 'g':
                    if(check_flag(FLAG_GRA))
                        neednew=1;
                    break;
                case ']':
                    if(check_flag(FLAG_RBA))
                        neednew=1;
                    break;
                }
            }
break;
case 8:

# line 298 "psindent.l"
           { /* Rule 8 */

                if(check_flag(FLAG_IB)) 
                    neednew=1;
                newline(); 
                fprintf(yyout,"%s",yytext);
                if(check_flag(FLAG_IA))  
                    neednew=1;
                }
break;
case 9:

# line 307 "psindent.l"
   {
            level=0;
            minlevel=0;
            braclevel=0; /* Reset the bracket level */
            bracpnt=0;  /* Reset the stack */
            newline();
            fprintf(yyout,"%s",yytext);
            level=1; /* Indent one so it looks ncie */
            minlevel=1;
        }
break;
case 10:

# line 317 "psindent.l"
   { /* rule 10 */
                if(neednew) 
                    fprintf(yyout,"\n");
                yytext[yyleng-1]='\0';
                fprintf(yyout,"%s",yytext);
                parseflag(&yytext[3]);
                neednew=1;
            }
break;
case 11:

# line 325 "psindent.l"
   { /* 11 */
           /* yytext[yyleng-1]='\0'; */
            fprintf(yyout,"%s",yytext);
            neednew=1;
		}
break;
case 12:

# line 330 "psindent.l"
   case 13:

# line 331 "psindent.l"
   { /* 13 */
            if(neednew) 
                fprintf(yyout,"\n");
            yytext[yyleng-1]='\0';
            fprintf(yyout,"%s",yytext);
            neednew=1;
        }
break;
case 14:

# line 338 "psindent.l"
{    
                char *p;

                newline();
                yytext[yyleng-1]='\0';
                p = yytext;
                while(*p!='%') p++;
                fprintf(yyout,"%s",p);
                neednew=1;
                }
break;
case 15:

# line 348 "psindent.l"
          neednew=1;
break;
case 16:

# line 349 "psindent.l"
          fprintf(yyout," ");
break;
case 17:

# line 350 "psindent.l"
   { if(check_flag(FLAG_PN)) fprintf(yyout,"\n");}
break;
case 18:

# line 351 "psindent.l"
       neednew=1;
break;
case 19:

# line 353 "psindent.l"
{newline();
            fprintf(yyout,"%s",yytext);
            ; /* Almost everything falls to this */ }
break;
case 20:

# line 356 "psindent.l"
   {
			char buff[255],*p;

			sscanf(yytext,"cdef %s(",buff);
 			p = (char *) index(buff,'(');
			if(p) *p = '\0';

			conv(yytext);
			fprintf(yyout,"%s	%s	/^%s$/\n",buff,fname,yytext);
        }
break;
case 21:

# line 366 "psindent.l"
{
			char *p, buff[255];

			p = (char *) index(yytext,'%');
			p = (char *) index(p,'<');
			strcpy(buff,p+1);
			p = (char *) index(buff,'>');
			*p = '\0';
			conv(yytext);
			fprintf(yyout,"%s	%s	/^%s$/\n",buff,fname,yytext);
		}
break;
case 22:

# line 377 "psindent.l"
;
break;
case 23:

# line 378 "psindent.l"
;
break;
case -1:
break;
default:
(void)fprintf(yyout,"bad switch yylook %d",nstr);
} return(0); }
/* end of yylex */

char           *ptag_file;
char           *progname;

main(argc, argv)
	int             argc;
	char           *argv[];
{
	FILE           *fp, *fopen(), *fpo;
	char            buff[255], *p, *p2;
	int             do_stdin;

	extern int      opterr;
	extern char    *optarg;
 	extern int optind;
	int             c,i;


	do_stdin = 1;
	bracpnt = 0;
	neednew = 0;
	level = 0;
	braclevel = 0;
	minlevel = 0;
	flags = DEFAULT_FLAG;

	p = argv[0];
	p2 = p;

	while (*p2) {
		if (*p2 == '/')
			p = p2 + 1;
		p2++;
	}

	if (!strcmp(p, "pstags")) {
		BEGIN           PSTAGS;

		ptag_file = "tags.ps";

		while ((c = getopt(argc, argv, "f:")) != EOF)
			switch (c) {
			case 'f':
				ptag_file = optarg;
				break;
			case '?':
				usage();
				break;
			}


		argc -= optind;
    	argv += optind;

		i = 0;

		sprintf(buff,"%s.tmp",ptag_file);

		fpo = fopen(buff, "w");

		yyout = fpo;

		while (i!=argc) {
			if(argv[i][0] !='-') {
				do_stdin = 0;
				fp = fopen(argv[i], "r");
				fname = argv[i];
				yyin = fp;
				yylex();
				fclose(fp);
			}
			i++;
		}

		if (do_stdin) {
			yylex();
			fprintf(yyout, "\n");
		}

		fclose(fpo);
		sprintf(buff,"sort < %s.tmp > %s",ptag_file,ptag_file);
		system(buff);
		sprintf(buff,"%s.tmp",ptag_file);
		unlink(buff);
	} else {
		BEGIN           PSINDENT;

		sprintf(buff, "%s/.psindent", getenv("HOME"));

		fp = fopen(buff, "r");

		if (fp != NULL) {
			while (fgets(buff, 255, fp) != NULL)
				parseflag(buff);
			fclose(fp);
		}
		while (--argc) {
			if (argv[argc][0] == '-' || argv[argc][0] == '+')
				parseflag(argv[argc]);
			else {
				do_stdin = 0;

				sprintf(buff, "%s.BAK", argv[argc]);
				unlink(buff);
				if (rename(argv[argc], buff) != 0) {
					perror("rename");
					exit(0);
				}
				fpo = fopen(argv[argc], "w");
				fp = fopen(buff, "r");
				yyin = fp;
				yyout = fpo;
				yylex();
				fprintf(fpo, "\n");
				fclose(fp);
				fclose(fpo);
			}
		}
		if (do_stdin) {
			yylex();
			fprintf(yyout, "\n");
		}
	}

	exit(0);
}
conv(str)
char *str;
{
    char buff[255],*p,*p2;

    p = str;
    p2 = buff;
    while(*p) {
        if(*p=='/')
            *p2++ = '\\';
        *p2++ = *p++;
    }
	*p2='\0';
    strcpy(str,buff);
}
usage()
{
	fprintf(stderr, "Usage: pstags [ -f tagfile ]\n");
	exit(1);
}
newline()
{
	int             cnt;

	if (!neednew)
		return;

	fprintf(yyout, "\n");

	if (level < minlevel)	/* Save ourselves from errors in the
				 * postscript */
		level = minlevel;

	if (bracpnt > 0) {
		if (braclevel < bracstack[bracpnt - 1])
			braclevel = bracstack[bracpnt - 1];
	} else {
		if (braclevel < 0)
			braclevel = 0;
	}

	cnt = level + braclevel;

	while (cnt >= 2) {
		fprintf(yyout, "\t");
		cnt -= 2;
	}
	while (cnt--)
		fprintf(yyout, "    ");

	neednew = 0;
}
parseflag(str)
	char           *str;
{
	char           *p;
	int             effect, the_flag;


	p = str;


	while (*p) {
		while (*p == ' ' || *p == '\t')
			p++;

		effect = 1;	/* Set flag (default) */
		the_flag = 0;

		switch (*p) {
		case '+':
			p++;
			break;
		case '-':
			effect = 0;
			p++;
			break;
		default:
			return;
			break;
		}

		/*
		 * I make no defense of the code below... later I will make a
		 * proper hash table (yes.. yes.. I know there are lots of
		 * incorrect sets )
		 */

		if (effect < 2)
			switch (p[0]) {
			case 'b':
				switch (p[1]) {
				case 'a':
					the_flag = FLAG_BA;
					break;
				case 'b':
					the_flag = FLAG_BB;
					break;
				case 's':
					the_flag = FLAG_BS;
					break;
				default:
					break;
				}
				break;
			case 'c':
				if (p[1] == 'b')
					if (p[2] == 'a')
						the_flag = FLAG_CBA;
					else
						the_flag = FLAG_CBB;
				else if (p[2] == 'a')
					the_flag = FLAG_CEA;
				else
					the_flag = FLAG_CEB;
				break;
			case 'd':
				switch (p[1]) {
				case 'a':
					the_flag = FLAG_DA;
					break;
				case 'b':
					switch (p[2]) {
					case 'a':
						the_flag = FLAG_DBA;
						break;
					case 'b':
						the_flag = FLAG_DBB;
						break;
					default:
						the_flag = FLAG_DB;
						break;
					}
					break;
				case 'e':
					if (p[2] == 'a')
						the_flag = FLAG_DEA;
					else
						the_flag = FLAG_DEB;
					break;
				default:
					break;
				}
				break;
			case 'i':
				if (p[1] == 'a')
					the_flag = FLAG_IA;
				else
					the_flag = FLAG_IB;
				break;
			case 'e':
				if (p[1] == 'a')
					the_flag = FLAG_EA;
				else
					the_flag = FLAG_EB;
				break;
			case 'l':
				if (p[1] == 'c')
					if (p[2] == 'a')
						the_flag = FLAG_LCA;
					else
						the_flag = FLAG_LCB;
				else if (p[2] == 'a')
					the_flag = FLAG_LBA;
				else
					the_flag = FLAG_LBB;
				break;
			case 'g':
				switch (p[1]) {
				case 'i':
					the_flag = FLAG_GI;
					break;
				case 's':
					if (p[2] == 'b')
						the_flag = FLAG_GSB;
					else
						the_flag = FLAG_GSA;
					break;
				case 'r':
					if (p[2] == 'b')
						the_flag = FLAG_GRB;
					else
						the_flag = FLAG_GRA;
					break;
				}
				break;
			case 'r':
				switch (p[1]) {
				case 'c':
					if (p[2] == 'a')
						the_flag = FLAG_RCA;
					else
						the_flag = FLAG_RCB;
					break;
				case 'b':
					if (p[2] == 'a')
						the_flag = FLAG_RBA;
					else
						the_flag = FLAG_RBB;
					break;
				case 'a':
					the_flag = FLAG_RA;
					break;
				default:
					break;
				}
				break;
			case 'p':
				the_flag = FLAG_PN;
				break;
			default:
				break;
			}

		if (the_flag) {
			if (effect)
				flags |= the_flag;
			else
				flags &= ~the_flag;
		}
		p++;

		while (*p >= 'a' && *p <= 'z')
			p++;
	}
}
pushbraclevel()
{
	bracstack[bracpnt] = braclevel;

	if (bracpnt < STACK_LEVELS)
		bracpnt++;
}
popbraclevel()
{
	if (bracpnt > 0)
		bracpnt--;
	else
		return;

	braclevel = bracstack[bracpnt];
}
int yyvstop[] = {
0,

23,
0,

22,
0,

23,
0,

23,
0,

23,
0,

19,
0,

16,
0,

18,
0,

11,
19,
0,

1,
0,

6,
0,

7,
0,

19,
0,

19,
0,

19,
0,

19,
0,

19,
0,

19,
0,

4,
0,

5,
0,

15,
16,
0,

17,
18,
0,

19,
0,

11,
19,
0,

19,
0,

11,
0,

19,
0,

19,
0,

19,
0,

19,
0,

19,
0,

19,
0,

19,
0,

8,
19,
0,

2,
0,

17,
0,

11,
0,

12,
0,

11,
19,
0,

11,
0,

13,
0,

11,
19,
0,

19,
0,

19,
0,

19,
0,

3,
19,
0,

19,
0,

7,
19,
0,

19,
0,

19,
0,

19,
0,

14,
0,

11,
19,
0,

19,
0,

-20,
0,

19,
0,

19,
0,

19,
0,

19,
0,

19,
0,

19,
0,

11,
0,

10,
13,
0,

9,
19,
0,

20,
0,

-20,
0,

6,
19,
0,

19,
0,

19,
0,

19,
0,

19,
0,

19,
0,

-20,
0,

19,
0,

19,
0,

19,
0,

19,
0,

19,
0,

8,
19,
0,

-20,
0,

19,
0,

19,
0,

19,
0,

19,
0,

-20,
0,

19,
0,

19,
0,

-21,
0,

-20,
0,

19,
0,

21,
0,

-21,
0,

-20,
0,

-21,
0,

-20,
0,

-21,
0,

-20,
0,

-21,
0,

-20,
-21,
0,

-20,
0,

-21,
0,

20,
21,
0,

-20,
-21,
0,

-20,
0,

-21,
0,

-20,
-21,
0,

-20,
0,

-20,
-21,
0,

-20,
0,

-20,
-21,
0,

-20,
0,

-20,
-21,
0,

-20,
0,

-20,
-21,
0,
0};
# define YYTYPE unsigned char
struct yywork { YYTYPE verify, advance; } yycrank[] = {
0,0,	0,0,	3,9,	0,0,	
4,11,	51,51,	5,14,	54,54,	
11,34,	38,38,	3,9,	3,10,	
4,11,	4,10,	5,15,	5,16,	
11,34,	11,0,	38,0,	34,0,	
12,35,	13,0,	79,79,	17,17,	
0,0,	6,29,	6,30,	15,15,	
12,35,	12,0,	14,14,	17,38,	
17,0,	59,0,	35,0,	29,29,	
29,49,	0,0,	14,0,	14,0,	
4,12,	3,9,	5,17,	4,11,	
11,35,	5,18,	34,35,	11,34,	
13,35,	27,47,	15,15,	6,31,	
0,0,	6,32,	0,0,	15,38,	
21,14,	0,0,	29,29,	12,35,	
59,35,	14,0,	17,38,	29,50,	
21,0,	21,0,	56,69,	36,0,	
0,0,	14,0,	0,0,	0,0,	
27,47,	31,31,	0,0,	0,0,	
0,0,	58,0,	0,0,	0,0,	
0,0,	31,51,	31,52,	71,0,	
50,50,	0,0,	37,0,	21,0,	
0,0,	116,119,	0,0,	0,0,	
50,50,	50,68,	0,0,	21,0,	
5,19,	140,125,	5,20,	0,0,	
0,0,	0,0,	4,13,	5,21,	
5,22,	5,23,	5,24,	6,19,	
5,25,	6,20,	5,26,	13,37,	
31,51,	37,35,	6,21,	6,33,	
6,23,	6,24,	22,14,	6,25,	
14,0,	6,26,	14,0,	50,50,	
23,14,	59,72,	22,0,	22,0,	
5,27,	24,14,	5,28,	12,36,	
23,0,	23,0,	132,114,	32,53,	
35,36,	24,0,	24,0,	6,27,	
116,92,	6,28,	25,14,	32,54,	
32,55,	99,0,	21,0,	140,126,	
21,0,	22,0,	25,0,	25,0,	
14,0,	26,14,	14,0,	23,0,	
21,39,	22,0,	141,130,	82,0,	
24,0,	26,0,	26,0,	23,0,	
0,0,	27,48,	119,122,	39,14,	
24,0,	36,36,	71,82,	32,56,	
36,58,	25,0,	32,54,	39,0,	
39,0,	37,59,	21,0,	58,36,	
21,0,	25,0,	0,0,	58,71,	
26,0,	71,36,	41,0,	41,0,	
0,0,	0,0,	0,0,	33,14,	
26,0,	91,0,	53,53,	99,105,	
40,14,	100,92,	39,0,	33,0,	
33,0,	100,106,	53,54,	53,55,	
40,0,	40,0,	39,0,	127,132,	
22,0,	41,0,	22,0,	106,111,	
92,92,	0,0,	23,0,	92,100,	
23,0,	41,0,	119,92,	24,0,	
111,116,	24,0,	33,0,	0,0,	
23,41,	22,40,	106,92,	40,0,	
23,42,	111,92,	33,0,	0,0,	
25,0,	53,54,	25,0,	40,0,	
114,114,	0,0,	24,43,	114,117,	
22,0,	42,14,	22,0,	26,0,	
91,99,	26,0,	23,0,	99,36,	
23,0,	42,0,	42,0,	24,0,	
82,91,	24,0,	26,46,	25,44,	
25,45,	39,0,	127,114,	39,0,	
0,0,	82,36,	44,0,	44,0,	
25,0,	43,14,	25,0,	115,0,	
41,0,	39,60,	41,0,	126,125,	
42,0,	43,0,	43,0,	26,0,	
0,0,	26,0,	117,114,	41,62,	
42,0,	33,0,	117,120,	33,0,	
120,123,	44,0,	40,0,	0,0,	
40,0,	39,0,	33,57,	39,0,	
40,61,	44,0,	130,130,	91,36,	
43,0,	130,133,	33,40,	120,114,	
41,0,	135,137,	41,0,	69,69,	
43,0,	123,127,	45,0,	45,0,	
0,0,	46,0,	46,0,	69,79,	
69,80,	33,0,	123,114,	33,0,	
135,130,	60,14,	40,0,	115,109,	
40,0,	126,126,	57,0,	57,0,	
126,131,	60,0,	60,0,	110,0,	
0,0,	45,0,	133,130,	42,0,	
46,0,	42,0,	133,135,	62,0,	
62,0,	45,0,	137,139,	42,63,	
46,0,	61,14,	69,79,	0,0,	
44,0,	57,0,	44,0,	137,130,	
60,0,	61,0,	61,0,	0,0,	
0,0,	57,0,	44,65,	43,0,	
60,0,	43,0,	62,0,	72,72,	
0,0,	64,0,	64,0,	42,0,	
43,64,	42,0,	62,0,	72,72,	
72,83,	115,110,	0,0,	0,0,	
61,0,	115,118,	63,14,	139,141,	
44,0,	0,0,	44,0,	110,109,	
61,0,	0,0,	63,0,	63,0,	
64,0,	65,0,	65,0,	43,0,	
45,0,	43,0,	45,0,	46,0,	
64,0,	46,0,	45,66,	72,84,	
136,125,	0,0,	72,72,	0,0,	
0,0,	46,67,	131,125,	66,14,	
57,0,	63,0,	57,0,	60,0,	
65,0,	60,0,	118,0,	66,0,	
66,0,	63,0,	57,70,	0,0,	
65,0,	62,0,	0,0,	62,0,	
45,0,	60,73,	45,0,	46,0,	
0,0,	46,0,	139,130,	67,0,	
67,0,	110,110,	0,0,	61,0,	
110,115,	61,0,	66,0,	0,0,	
57,0,	136,138,	57,0,	60,0,	
121,0,	60,0,	66,0,	64,0,	
0,0,	64,0,	136,126,	70,0,	
70,0,	62,0,	67,0,	62,0,	
131,126,	73,0,	73,0,	61,74,	
131,134,	0,0,	67,0,	138,140,	
138,125,	0,0,	118,109,	61,0,	
63,0,	61,0,	63,0,	65,0,	
0,0,	65,0,	70,0,	74,0,	
74,0,	0,0,	75,14,	64,0,	
73,0,	64,0,	70,0,	84,84,	
128,0,	0,0,	75,0,	75,0,	
73,0,	0,0,	0,0,	84,84,	
84,83,	63,75,	0,0,	65,76,	
121,109,	66,0,	74,0,	66,0,	
63,0,	118,121,	63,0,	65,0,	
0,0,	65,0,	74,0,	0,0,	
0,0,	75,0,	124,0,	76,0,	
76,0,	67,0,	138,126,	67,0,	
118,110,	75,0,	0,0,	0,0,	
0,0,	0,0,	84,84,	0,0,	
66,77,	77,0,	77,0,	0,0,	
0,0,	66,0,	67,78,	66,0,	
0,0,	70,0,	76,0,	70,0,	
128,109,	121,124,	0,0,	73,0,	
0,0,	73,0,	76,0,	0,0,	
70,81,	67,0,	121,110,	67,0,	
77,0,	78,0,	78,0,	0,0,	
0,0,	81,0,	81,0,	0,0,	
77,0,	74,0,	73,85,	74,0,	
0,0,	124,128,	124,109,	0,0,	
0,0,	70,0,	0,0,	70,0,	
75,0,	0,0,	75,0,	73,0,	
78,0,	73,0,	0,0,	75,87,	
81,0,	0,0,	75,88,	0,0,	
78,0,	74,86,	85,0,	85,0,	
81,0,	0,0,	128,110,	0,0,	
0,0,	74,0,	0,0,	74,0,	
0,0,	76,0,	84,92,	76,0,	
0,0,	86,0,	86,0,	0,0,	
75,0,	0,0,	75,0,	87,0,	
87,0,	85,0,	0,0,	77,0,	
0,0,	77,0,	0,0,	0,0,	
124,110,	85,0,	89,14,	88,0,	
88,0,	77,85,	76,89,	0,0,	
86,0,	0,0,	89,0,	89,0,	
0,0,	76,0,	87,0,	76,0,	
86,0,	0,0,	0,0,	78,0,	
0,0,	78,0,	87,0,	81,0,	
0,0,	81,0,	88,0,	77,0,	
134,125,	77,0,	0,0,	0,0,	
0,0,	89,0,	88,0,	0,0,	
0,0,	0,0,	0,0,	90,0,	
90,0,	89,0,	0,0,	78,90,	
0,0,	93,0,	93,0,	0,0,	
94,0,	94,0,	0,0,	78,0,	
85,0,	78,0,	85,0,	81,0,	
0,0,	81,0,	95,0,	95,0,	
0,0,	0,0,	90,0,	134,136,	
0,0,	0,0,	0,0,	86,0,	
93,0,	86,0,	90,0,	94,0,	
0,0,	87,0,	86,93,	87,0,	
93,0,	86,94,	134,126,	94,0,	
0,0,	95,0,	0,0,	87,95,	
85,0,	88,0,	85,0,	88,0,	
0,0,	95,0,	0,0,	0,0,	
89,0,	0,0,	89,0,	0,0,	
0,0,	96,0,	96,0,	86,0,	
0,0,	86,0,	97,14,	0,0,	
88,96,	87,0,	0,0,	87,0,	
0,0,	0,0,	97,0,	97,0,	
89,97,	98,0,	98,0,	0,0,	
0,0,	88,0,	0,0,	88,0,	
96,0,	90,0,	0,0,	90,0,	
89,0,	0,0,	89,0,	93,0,	
96,0,	93,0,	94,0,	90,98,	
94,0,	97,0,	101,0,	101,0,	
98,0,	93,101,	0,0,	0,0,	
95,0,	97,0,	95,0,	0,0,	
98,0,	0,0,	0,0,	0,0,	
0,0,	94,102,	0,0,	0,0,	
95,103,	90,0,	0,0,	90,0,	
0,0,	101,0,	0,0,	93,0,	
0,0,	93,0,	94,0,	0,0,	
94,0,	101,0,	0,0,	102,0,	
102,0,	0,0,	103,0,	103,0,	
95,0,	0,0,	95,0,	0,0,	
0,0,	104,0,	104,0,	96,0,	
0,0,	96,0,	0,0,	107,0,	
107,0,	0,0,	108,0,	108,0,	
96,64,	0,0,	102,0,	0,0,	
97,0,	103,0,	97,0,	98,0,	
105,105,	98,0,	102,0,	0,0,	
104,0,	103,0,	0,0,	0,0,	
105,105,	105,0,	107,0,	0,0,	
104,0,	108,0,	0,0,	96,0,	
0,0,	96,0,	107,0,	97,104,	
101,0,	108,0,	101,0,	0,0,	
0,0,	0,0,	0,0,	109,109,	
97,0,	0,0,	97,0,	98,0,	
101,107,	98,0,	0,0,	109,109,	
109,113,	0,0,	122,122,	105,105,	
125,125,	0,0,	0,0,	0,0,	
112,0,	112,0,	122,122,	122,83,	
125,125,	125,129,	0,0,	0,0,	
101,0,	102,0,	101,0,	102,0,	
103,0,	0,0,	103,0,	0,0,	
0,0,	105,109,	102,64,	104,0,	
0,0,	104,0,	109,109,	112,0,	
0,0,	107,0,	103,108,	107,0,	
108,0,	104,64,	108,0,	112,0,	
0,0,	122,122,	0,0,	125,125,	
0,0,	0,0,	0,0,	107,112,	
0,0,	102,0,	0,0,	102,0,	
103,0,	0,0,	103,0,	108,85,	
0,0,	0,0,	0,0,	104,0,	
0,0,	104,0,	0,0,	122,125,	
0,0,	107,0,	0,0,	107,0,	
108,0,	0,0,	108,0,	0,0,	
0,0,	0,0,	0,0,	105,110,	
0,0,	0,0,	0,0,	0,0,	
0,0,	0,0,	0,0,	0,0,	
0,0,	0,0,	0,0,	0,0,	
0,0,	0,0,	112,0,	0,0,	
112,0,	0,0,	0,0,	0,0,	
0,0,	0,0,	0,0,	0,0,	
0,0,	0,0,	109,114,	0,0,	
0,0,	0,0,	0,0,	0,0,	
0,0,	112,85,	0,0,	0,0,	
0,0,	122,126,	0,0,	125,130,	
0,0,	0,0,	0,0,	0,0,	
0,0,	0,0,	112,0,	0,0,	
112,0,	0,0,	0,0,	0,0,	
0,0};
struct yysvf yysvec[] = {
0,	0,	0,
yycrank+0,	0,		0,	
yycrank+0,	0,		0,	
yycrank+-1,	0,		0,	
yycrank+-3,	0,		0,	
yycrank+-5,	0,		0,	
yycrank+-16,	yysvec+5,	0,	
yycrank+0,	0,		0,	
yycrank+0,	0,		0,	
yycrank+0,	0,		yyvstop+1,
yycrank+0,	0,		yyvstop+3,
yycrank+-7,	0,		yyvstop+5,
yycrank+-19,	0,		yyvstop+7,
yycrank+-11,	yysvec+11,	yyvstop+9,
yycrank+-29,	0,		yyvstop+11,
yycrank+18,	0,		yyvstop+13,
yycrank+0,	0,		yyvstop+15,
yycrank+-22,	0,		yyvstop+17,
yycrank+0,	0,		yyvstop+20,
yycrank+0,	0,		yyvstop+22,
yycrank+0,	0,		yyvstop+24,
yycrank+-55,	0,		yyvstop+26,
yycrank+-117,	0,		yyvstop+28,
yycrank+-123,	0,		yyvstop+30,
yycrank+-128,	0,		yyvstop+32,
yycrank+-141,	0,		yyvstop+34,
yycrank+-152,	0,		yyvstop+36,
yycrank+40,	0,		yyvstop+38,
yycrank+0,	0,		yyvstop+40,
yycrank+26,	0,		yyvstop+42,
yycrank+0,	0,		yyvstop+45,
yycrank+-72,	0,		yyvstop+48,
yycrank+-134,	0,		yyvstop+50,
yycrank+-190,	0,		yyvstop+53,
yycrank+-9,	yysvec+11,	0,	
yycrank+-24,	yysvec+12,	0,	
yycrank+-57,	yysvec+12,	0,	
yycrank+-76,	yysvec+11,	0,	
yycrank+-8,	yysvec+17,	yyvstop+55,
yycrank+-166,	0,		yyvstop+57,
yycrank+-195,	0,		yyvstop+59,
yycrank+-177,	yysvec+26,	yyvstop+61,
yycrank+-240,	0,		yyvstop+63,
yycrank+-264,	0,		yyvstop+65,
yycrank+-253,	yysvec+21,	yyvstop+67,
yycrank+-297,	yysvec+40,	yyvstop+69,
yycrank+-300,	yysvec+21,	yyvstop+71,
yycrank+0,	yysvec+27,	0,	
yycrank+0,	0,		yyvstop+74,
yycrank+0,	0,		yyvstop+76,
yycrank+-83,	0,		yyvstop+78,
yycrank+-4,	yysvec+31,	0,	
yycrank+0,	0,		yyvstop+80,
yycrank+-193,	0,		yyvstop+82,
yycrank+-6,	yysvec+53,	yyvstop+85,
yycrank+0,	0,		yyvstop+87,
yycrank+-5,	yysvec+53,	yyvstop+89,
yycrank+-313,	yysvec+21,	yyvstop+92,
yycrank+-67,	yysvec+12,	0,	
yycrank+-23,	yysvec+11,	0,	
yycrank+-316,	0,		yyvstop+94,
yycrank+-340,	0,		yyvstop+96,
yycrank+-326,	yysvec+14,	yyvstop+98,
yycrank+-373,	0,		yyvstop+101,
yycrank+-352,	yysvec+14,	yyvstop+103,
yycrank+-376,	yysvec+61,	yyvstop+106,
yycrank+-402,	0,		yyvstop+108,
yycrank+-418,	yysvec+22,	yyvstop+110,
yycrank+0,	0,		yyvstop+112,
yycrank+-302,	0,		yyvstop+114,
yycrank+-438,	yysvec+26,	yyvstop+117,
yycrank+-73,	yysvec+12,	0,	
yycrank+-358,	0,		yyvstop+119,
yycrank+-444,	yysvec+24,	yyvstop+121,
yycrank+-462,	yysvec+61,	yyvstop+123,
yycrank+-473,	0,		yyvstop+125,
yycrank+-498,	yysvec+63,	yyvstop+127,
yycrank+-512,	yysvec+21,	yyvstop+129,
yycrank+-536,	yysvec+61,	yyvstop+131,
yycrank+-21,	yysvec+69,	yyvstop+133,
yycrank+0,	0,		yyvstop+135,
yycrank+-540,	yysvec+14,	yyvstop+138,
yycrank+-149,	yysvec+12,	0,	
yycrank+0,	0,		yyvstop+141,
yycrank+-478,	0,		yyvstop+143,
yycrank+-569,	yysvec+14,	yyvstop+145,
yycrank+-584,	yysvec+75,	yyvstop+148,
yycrank+-590,	yysvec+21,	yyvstop+150,
yycrank+-602,	yysvec+24,	yyvstop+152,
yycrank+-609,	0,		yyvstop+154,
yycrank+-638,	yysvec+21,	yyvstop+156,
yycrank+-183,	yysvec+12,	0,	
yycrank+-100,	yysvec+84,	yyvstop+158,
yycrank+-644,	yysvec+21,	yyvstop+160,
yycrank+-647,	yysvec+24,	yyvstop+162,
yycrank+-657,	yysvec+39,	yyvstop+164,
yycrank+-696,	yysvec+43,	yyvstop+166,
yycrank+-709,	0,		yyvstop+168,
yycrank+-712,	yysvec+14,	yyvstop+170,
yycrank+-135,	yysvec+12,	0,	
yycrank+-85,	yysvec+84,	yyvstop+173,
yycrank+-733,	yysvec+39,	yyvstop+175,
yycrank+-766,	yysvec+43,	yyvstop+177,
yycrank+-769,	yysvec+60,	yyvstop+179,
yycrank+-776,	yysvec+21,	yyvstop+181,
yycrank+-803,	0,		0,	
yycrank+-114,	yysvec+84,	yyvstop+183,
yycrank+-782,	yysvec+60,	yyvstop+185,
yycrank+-785,	yysvec+24,	yyvstop+187,
yycrank+-830,	0,		yyvstop+189,
yycrank+-317,	yysvec+105,	0,	
yycrank+-117,	yysvec+84,	yyvstop+191,
yycrank+-839,	yysvec+24,	yyvstop+193,
yycrank+0,	0,		yyvstop+195,
yycrank+-124,	yysvec+109,	yyvstop+197,
yycrank+-257,	yysvec+105,	0,	
yycrank+-28,	yysvec+84,	yyvstop+199,
yycrank+-166,	yysvec+109,	yyvstop+201,
yycrank+-400,	yysvec+105,	0,	
yycrank+-106,	yysvec+84,	yyvstop+203,
yycrank+-187,	yysvec+109,	yyvstop+205,
yycrank+-430,	yysvec+105,	0,	
yycrank+-841,	0,		yyvstop+207,
yycrank+-202,	yysvec+109,	yyvstop+209,
yycrank+-496,	yysvec+105,	0,	
yycrank+-843,	0,		yyvstop+211,
yycrank+-209,	yysvec+122,	yyvstop+214,
yycrank+-146,	yysvec+109,	yyvstop+216,
yycrank+-470,	yysvec+105,	0,	
yycrank+0,	0,		yyvstop+218,
yycrank+-182,	yysvec+125,	yyvstop+221,
yycrank+-340,	yysvec+122,	yyvstop+224,
yycrank+-22,	yysvec+109,	yyvstop+226,
yycrank+-218,	yysvec+125,	yyvstop+228,
yycrank+-574,	yysvec+122,	yyvstop+231,
yycrank+-204,	yysvec+125,	yyvstop+233,
yycrank+-334,	yysvec+122,	yyvstop+236,
yycrank+-235,	yysvec+125,	yyvstop+238,
yycrank+-398,	yysvec+122,	yyvstop+241,
yycrank+-314,	yysvec+125,	yyvstop+243,
yycrank+-35,	yysvec+122,	yyvstop+246,
yycrank+-46,	yysvec+125,	yyvstop+248,
0,	0,	0};
struct yywork *yytop = yycrank+964;
struct yysvf *yybgin = yysvec+1;
char yymatch[] = {
  0,   1,   1,   1,   1,   1,   1,   1, 
  1,   9,  10,   1,   1,   1,   1,   1, 
  1,   1,   1,   1,   1,   1,   1,   1, 
  1,   1,   1,   1,   1,   1,   1,   1, 
  9,   1,   1,   1,   1,   1,   1,   1, 
 40,   1,   1,   1,   1,   1,   1,   1, 
  1,   1,   1,   1,   1,   1,   1,   1, 
  1,   1,   1,   1,   1,   1,   1,   1, 
  1,   1,   1,   1,   1,   1,   1,   1, 
  1,   1,   1,   1,   1,   1,   1,   1, 
  1,   1,   1,   1,   1,   1,   1,   1, 
  1,   1,   1,  40,   1,  40,   1,   1, 
  1,   1,   1,   1,   1,   1,   1,   1, 
  1,   1,   1,   1,   1,   1,   1,   1, 
  1,   1,   1,   1,   1,   1,   1,   1, 
  1,   1,   1,  40,   1,  40,   1,   1, 
  1,   1,   1,   1,   1,   1,   1,   1, 
  1,   1,   1,   1,   1,   1,   1,   1, 
  1,   1,   1,   1,   1,   1,   1,   1, 
  1,   1,   1,   1,   1,   1,   1,   1, 
  1,   1,   1,   1,   1,   1,   1,   1, 
  1,   1,   1,   1,   1,   1,   1,   1, 
  1,   1,   1,   1,   1,   1,   1,   1, 
  1,   1,   1,   1,   1,   1,   1,   1, 
  1,   1,   1,   1,   1,   1,   1,   1, 
  1,   1,   1,   1,   1,   1,   1,   1, 
  1,   1,   1,   1,   1,   1,   1,   1, 
  1,   1,   1,   1,   1,   1,   1,   1, 
  1,   1,   1,   1,   1,   1,   1,   1, 
  1,   1,   1,   1,   1,   1,   1,   1, 
  1,   1,   1,   1,   1,   1,   1,   1, 
  1,   1,   1,   1,   1,   1,   1,   1, 
0};
char yyextra[] = {
0,0,0,0,0,0,0,0,
0,0,0,0,0,0,0,0,
0,0,0,0,1,1,0,0,
0};
/*	Copyright (c) 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)RELEASE VERSION SC2.0 15 May 1992"

int yylineno =1;
# define YYU(x) x
# define NLSTATE yyprevious=YYNEWLINE
char yytext[YYLMAX];
struct yysvf *yylstate [YYLMAX], **yylsp, **yyolsp;
char yysbuf[YYLMAX];
char *yysptr = yysbuf;
int *yyfnd;
extern struct yysvf *yyestate;
int yyprevious = YYNEWLINE;
#if defined(__cplusplus) || defined(__STDC__)
int yylook(void)
#else
yylook()
#endif
{
	register struct yysvf *yystate, **lsp;
	register struct yywork *yyt;
	struct yysvf *yyz;
	int yych, yyfirst;
	struct yywork *yyr;
# ifdef LEXDEBUG
	int debug;
# endif
	char *yylastch;
	/* start off machines */
# ifdef LEXDEBUG
	debug = 0;
# endif
	yyfirst=1;
	if (!yymorfg)
		yylastch = yytext;
	else {
		yymorfg=0;
		yylastch = yytext+yyleng;
		}
	for(;;){
		lsp = yylstate;
		yyestate = yystate = yybgin;
		if (yyprevious==YYNEWLINE) yystate++;
		for (;;){
# ifdef LEXDEBUG
			if(debug)fprintf(yyout,"state %d\n",yystate-yysvec-1);
# endif
			yyt = yystate->yystoff;
			if(yyt == yycrank && !yyfirst){  /* may not be any transitions */
				yyz = yystate->yyother;
				if(yyz == 0)break;
				if(yyz->yystoff == yycrank)break;
				}
#ifndef __cplusplus
			*yylastch++ = yych = input();
#else
			*yylastch++ = yych = lex_input();
#endif
			if(yylastch > &yytext[YYLMAX]) {
				fprintf(yyout,"Input string too long, limit %d\n",YYLMAX);
				exit(1);
			}
			yyfirst=0;
		tryagain:
# ifdef LEXDEBUG
			if(debug){
				fprintf(yyout,"char ");
				allprint(yych);
				putchar('\n');
				}
# endif
			yyr = yyt;
			if ( (int)yyt > (int)yycrank){
				yyt = yyr + yych;
				if (yyt <= yytop && yyt->verify+yysvec == yystate){
					if(yyt->advance+yysvec == YYLERR)	/* error transitions */
						{unput(*--yylastch);break;}
					*lsp++ = yystate = yyt->advance+yysvec;
					if(lsp > &yylstate[YYLMAX]) {
						fprintf(yyout,"Input string too long, limit %d\n",YYLMAX);
						exit(1);
					}
					goto contin;
					}
				}
# ifdef YYOPTIM
			else if((int)yyt < (int)yycrank) {		/* r < yycrank */
				yyt = yyr = yycrank+(yycrank-yyt);
# ifdef LEXDEBUG
				if(debug)fprintf(yyout,"compressed state\n");
# endif
				yyt = yyt + yych;
				if(yyt <= yytop && yyt->verify+yysvec == yystate){
					if(yyt->advance+yysvec == YYLERR)	/* error transitions */
						{unput(*--yylastch);break;}
					*lsp++ = yystate = yyt->advance+yysvec;
					if(lsp > &yylstate[YYLMAX]) {
						fprintf(yyout,"Input string too long, limit %d\n",YYLMAX);
						exit(1);
					}
					goto contin;
					}
				yyt = yyr + YYU(yymatch[yych]);
# ifdef LEXDEBUG
				if(debug){
					fprintf(yyout,"try fall back character ");
					allprint(YYU(yymatch[yych]));
					putchar('\n');
					}
# endif
				if(yyt <= yytop && yyt->verify+yysvec == yystate){
					if(yyt->advance+yysvec == YYLERR)	/* error transition */
						{unput(*--yylastch);break;}
					*lsp++ = yystate = yyt->advance+yysvec;
					if(lsp > &yylstate[YYLMAX]) {
						fprintf(yyout,"Input string too long, limit %d\n",YYLMAX);
						exit(1);
					}
					goto contin;
					}
				}
			if ((yystate = yystate->yyother) && (yyt= yystate->yystoff) != yycrank){
# ifdef LEXDEBUG
				if(debug)fprintf(yyout,"fall back to state %d\n",yystate-yysvec-1);
# endif
				goto tryagain;
				}
# endif
			else
				{unput(*--yylastch);break;}
		contin:
# ifdef LEXDEBUG
			if(debug){
				fprintf(yyout,"state %d char ",yystate-yysvec-1);
				allprint(yych);
				putchar('\n');
				}
# endif
			;
			}
# ifdef LEXDEBUG
		if(debug){
			fprintf(yyout,"stopped at %d with ",*(lsp-1)-yysvec-1);
			allprint(yych);
			putchar('\n');
			}
# endif
		while (lsp-- > yylstate){
			*yylastch-- = 0;
			if (*lsp != 0 && (yyfnd= (*lsp)->yystops) && *yyfnd > 0){
				yyolsp = lsp;
				if(yyextra[*yyfnd]){		/* must backup */
					while(yyback((*lsp)->yystops,-*yyfnd) != 1 && lsp > yylstate){
						lsp--;
						unput(*yylastch--);
						}
					}
				yyprevious = YYU(*yylastch);
				yylsp = lsp;
				yyleng = yylastch-yytext+1;
				yytext[yyleng] = 0;
# ifdef LEXDEBUG
				if(debug){
					fprintf(yyout,"\nmatch ");
					sprint(yytext);
					fprintf(yyout," action %d\n",*yyfnd);
					}
# endif
				return(*yyfnd++);
				}
			unput(*yylastch);
			}
		if (yytext[0] == 0  /* && feof(yyin) */)
			{
			yysptr=yysbuf;
			return(0);
			}
#ifndef __cplusplus
		yyprevious = yytext[0] = input();
		if (yyprevious>0)
			output(yyprevious);
#else
		yyprevious = yytext[0] = lex_input();
		if (yyprevious>0)
			lex_output(yyprevious);
#endif
		yylastch=yytext;
# ifdef LEXDEBUG
		if(debug)putchar('\n');
# endif
		}
	}
#if defined(__cplusplus) || defined(__STDC__)
int yyback(int *p, int m)
#else
yyback(p, m)
	int *p;
#endif
{
	if (p==0) return(0);
	while (*p) {
		if (*p++ == m)
			return(1);
	}
	return(0);
}
	/* the following are only used in the lex library */
#if defined(__cplusplus) || defined(__STDC__)
int yyinput(void)
#else
yyinput()
#endif
{
#ifndef __cplusplus
	return(input());
#else
	return(lex_input());
#endif
	}
#if defined(__cplusplus) || defined(__STDC__)
void yyoutput(int c)
#else
yyoutput(c)
  int c; 
#endif
{
#ifndef __cplusplus
	output(c);
#else
	lex_output(c);
#endif
	}
#if defined(__cplusplus) || defined(__STDC__)
void yyunput(int c)
#else
yyunput(c)
   int c; 
#endif
{
	unput(c);
	}
