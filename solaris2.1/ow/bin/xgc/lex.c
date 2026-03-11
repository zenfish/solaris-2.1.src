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

# line 2 "lex.l"
/*
** lex file for xgc syntax
*/

# line 6 "lex.l"
/* Lots of stuff stolen from gwm's wool.lex */

#include <X11/X.h>
#include "gram.h"
#include "constants.h"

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

# line 24 "lex.l"
			{ return (RUN); }
break;
case 2:

# line 26 "lex.l"
		{ return (FUNCTION); }
break;
case 3:

# line 27 "lex.l"
		{ yylval.num = GXclear;
				  return (FUNCTIONTYPE); }
break;
case 4:

# line 29 "lex.l"
			{ yylval.num = GXand;
				  return (FUNCTIONTYPE); }
break;
case 5:

# line 31 "lex.l"
		{ yylval.num = GXandReverse;
				  return (FUNCTIONTYPE); }
break;
case 6:

# line 33 "lex.l"
			{ yylval.num = GXcopy;
				  return (FUNCTIONTYPE); }
break;
case 7:

# line 35 "lex.l"
		{ yylval.num = GXandInverted;
				  return (FUNCTIONTYPE); }
break;
case 8:

# line 37 "lex.l"
			{ yylval.num = GXnoop;
				  return (FUNCTIONTYPE); }
break;
case 9:

# line 39 "lex.l"
			{ yylval.num = GXxor;
				  return (FUNCTIONTYPE); }
break;
case 10:

# line 41 "lex.l"
			{ yylval.num = GXor;
				  return (FUNCTIONTYPE); }
break;
case 11:

# line 43 "lex.l"
			{ yylval.num = GXnor;
				  return (FUNCTIONTYPE); }
break;
case 12:

# line 45 "lex.l"
		{ yylval.num = GXequiv;
				  return (FUNCTIONTYPE); }
break;
case 13:

# line 47 "lex.l"
		{ yylval.num = GXinvert;
				  return (FUNCTIONTYPE); }
break;
case 14:

# line 49 "lex.l"
		{ yylval.num = GXorReverse;
				  return (FUNCTIONTYPE); }
break;
case 15:

# line 51 "lex.l"
		{ yylval.num = GXcopyInverted;
				  return (FUNCTIONTYPE); }
break;
case 16:

# line 53 "lex.l"
		{ yylval.num = GXorInverted;
				  return (FUNCTIONTYPE); }
break;
case 17:

# line 55 "lex.l"
			{ yylval.num = GXnand;
				  return (FUNCTIONTYPE); }
break;
case 18:

# line 57 "lex.l"
			{ yylval.num = GXset;
				  return (FUNCTIONTYPE); }
break;
case 19:

# line 60 "lex.l"
			{ return (TEST); }
break;
case 20:

# line 61 "lex.l"
		{ yylval.num = CopyArea;
				  return (TESTTYPE); }
break;
case 21:

# line 63 "lex.l"
		{ yylval.num = CopyPlane;
				  return (TESTTYPE); }
break;
case 22:

# line 65 "lex.l"
		{ yylval.num = PolyPoint;
				  return (TESTTYPE); }
break;
case 23:

# line 67 "lex.l"
		{ yylval.num = PolyLine;
				  return (TESTTYPE); }
break;
case 24:

# line 69 "lex.l"
		{ yylval.num = PolySegment;
				  return (TESTTYPE); }
break;
case 25:

# line 71 "lex.l"
		{ yylval.num = PolyRectangle;
				  return (TESTTYPE); }
break;
case 26:

# line 73 "lex.l"
			{ yylval.num = PolyArc;
				  return (TESTTYPE); }
break;
case 27:

# line 75 "lex.l"
		{ yylval.num = FillPolygon;
				  return (TESTTYPE); }
break;
case 28:

# line 77 "lex.l"
		{ yylval.num = PolyFillRect;
				  return (TESTTYPE); }
break;
case 29:

# line 79 "lex.l"
		{ yylval.num = PolyFillArc;
				  return (TESTTYPE); }
break;
case 30:

# line 81 "lex.l"
		{ yylval.num = PutImage;
				  return (TESTTYPE); }
break;
case 31:

# line 83 "lex.l"
		{ yylval.num = GetImage;
				  return (TESTTYPE); }
break;
case 32:

# line 85 "lex.l"
		{ yylval.num = PolyText8;
				  return (TESTTYPE); }
break;
case 33:

# line 87 "lex.l"
		{ yylval.num = ImageText8;
				  return (TESTTYPE); }
break;
case 34:

# line 89 "lex.l"
		{ yylval.num = PolyText16;
				  return (TESTTYPE); }
break;
case 35:

# line 91 "lex.l"
		{ yylval.num = ImageText16;
				  return (TESTTYPE); }
break;
case 36:

# line 94 "lex.l"
		{ return (LINESTYLE); }
break;
case 37:

# line 95 "lex.l"
		{ yylval.num = LineOnOffDash;
				  return (LINESTYLETYPE); }
break;
case 38:

# line 97 "lex.l"
		{ yylval.num = LineDoubleDash;
				  return (LINESTYLETYPE); }
break;
case 39:

# line 100 "lex.l"
		{ return (CAPSTYLE); }
break;
case 40:

# line 101 "lex.l"
			{ yylval.num = CapNotLast;
				  return (CAPSTYLETYPE); }
break;
case 41:

# line 103 "lex.l"
			{ yylval.num = CapButt;
				  return (CAPSTYLETYPE); }
break;
case 42:

# line 105 "lex.l"
		{ yylval.num = CapProjecting;
				  return (CAPSTYLETYPE); }
break;
case 43:

# line 108 "lex.l"
		{ return (JOINSTYLE); }
break;
case 44:

# line 109 "lex.l"
			{ yylval.num = JoinMiter;
				  return (JOINSTYLETYPE); }
break;
case 45:

# line 111 "lex.l"
			{ yylval.num = JoinBevel;
				  return (JOINSTYLETYPE); }
break;
case 46:

# line 114 "lex.l"
			{ return (ROUND); }
break;
case 47:

# line 116 "lex.l"
		{ return (FILLSTYLE); }
break;
case 48:

# line 117 "lex.l"
			{ yylval.num = FillTiled;
				  return (FILLSTYLETYPE); }
break;
case 49:

# line 119 "lex.l"
		{ yylval.num = FillStippled;
				  return (FILLSTYLETYPE); }
break;
case 50:

# line 121 "lex.l"
		{ yylval.num = FillOpaqueStippled;
				  return (FILLSTYLETYPE); }
break;
case 51:

# line 124 "lex.l"
			{ return (SOLID); }
break;
case 52:

# line 126 "lex.l"
		{ return (FILLRULE); }
break;
case 53:

# line 127 "lex.l"
			{ yylval.num = EvenOddRule;
				  return (FILLRULETYPE); }
break;
case 54:

# line 129 "lex.l"
			{ yylval.num = WindingRule;
				  return (FILLRULETYPE); }
break;
case 55:

# line 132 "lex.l"
		{ return (ARCMODE); }
break;
case 56:

# line 133 "lex.l"
			{ yylval.num = ArcChord;
				  return (ARCMODETYPE); }
break;
case 57:

# line 135 "lex.l"
		{ yylval.num = ArcPieSlice;
				  return (ARCMODETYPE); }
break;
case 58:

# line 138 "lex.l"
		{ return (FOREGROUND); }
break;
case 59:

# line 139 "lex.l"
		{ return (BACKGROUND); }
break;
case 60:

# line 140 "lex.l"
		{ return (LINEWIDTH); }
break;
case 61:

# line 141 "lex.l"
		{ return (PLANEMASK); }
break;
case 62:

# line 142 "lex.l"
		{ return (DASHLIST); }
break;
case 63:

# line 143 "lex.l"
			{ return (FONT); }
break;
case 64:

# line 144 "lex.l"
		{ return (PERCENT); }
break;
case 65:

# line 146 "lex.l"
		{ (void) sscanf (yytext, "%d", &yylval.num);
				  return (NUMBER); }
break;
case 66:

# line 148 "lex.l"
		{ yylval.ptr = (char *) yytext;
				  return (STRING); }
break;
case 67:

# line 150 "lex.l"
		{ ; }
break;
case 68:

# line 151 "lex.l"
			{ ; }
break;
case 69:

# line 152 "lex.l"
			{ return ('\n'); }
break;
case 70:

# line 154 "lex.l"
			{ yylval.ptr = (char *) yytext;
				  return (STRING); }
break;
case 71:

# line 157 "lex.l"
			{ fprintf(stderr,
					"xgc: bad character `%s', line %d\n",
					yytext, yylineno); }
break;
case -1:
break;
default:
(void)fprintf(yyout,"bad switch yylook %d",nstr);
} return(0); }
/* end of yylex */

yywrap() { return (1); }
int yyvstop[] = {
0,

70,
71,
0,

68,
71,
0,

69,
0,

70,
71,
0,

70,
71,
0,

65,
70,
71,
0,

70,
71,
0,

70,
71,
0,

70,
71,
0,

70,
71,
0,

70,
71,
0,

70,
71,
0,

70,
71,
0,

70,
71,
0,

70,
71,
0,

70,
71,
0,

70,
71,
0,

70,
71,
0,

70,
71,
0,

70,
71,
0,

70,
71,
0,

70,
71,
0,

70,
71,
0,

70,
71,
0,

70,
71,
0,

70,
71,
0,

70,
71,
0,

70,
71,
0,

70,
71,
0,

70,
71,
0,

70,
71,
0,

70,
71,
0,

70,
71,
0,

70,
71,
0,

70,
71,
0,

70,
71,
0,

70,
71,
0,

70,
0,

70,
0,

66,
70,
0,

70,
0,

70,
0,

67,
0,

65,
70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

10,
70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

66,
0,

66,
70,
0,

4,
70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

11,
70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

1,
70,
0,

18,
70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

9,
70,
0,

70,
0,

70,
0,

66,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

41,
70,
0,

70,
0,

70,
0,

70,
0,

6,
70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

63,
70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

17,
70,
0,

8,
70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

19,
70,
0,

70,
0,

70,
0,

6,
70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

45,
70,
0,

70,
0,

56,
70,
0,

3,
70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

12,
70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

44,
70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

46,
70,
0,

51,
70,
0,

70,
0,

48,
70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

13,
70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

55,
70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

53,
70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

40,
70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

64,
70,
0,

70,
0,

70,
0,

26,
70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

54,
70,
0,

70,
0,

70,
0,

70,
0,

39,
70,
0,

20,
70,
0,

70,
0,

70,
0,

62,
70,
0,

70,
0,

70,
0,

52,
70,
0,

70,
0,

70,
0,

2,
70,
0,

31,
70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

57,
70,
0,

70,
0,

70,
0,

23,
70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

30,
70,
0,

49,
70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

21,
70,
0,

70,
0,

70,
0,

47,
70,
0,

70,
0,

70,
0,

43,
70,
0,

36,
70,
0,

60,
70,
0,

37,
70,
0,

70,
0,

70,
0,

14,
70,
0,

61,
70,
0,

70,
0,

70,
0,

22,
70,
0,

70,
0,

70,
0,

70,
0,

32,
70,
0,

70,
0,

70,
0,

5,
70,
0,

59,
70,
0,

70,
0,

38,
70,
0,

70,
0,

58,
70,
0,

70,
0,

33,
70,
0,

70,
0,

16,
70,
0,

70,
0,

70,
0,

70,
0,

70,
0,

34,
70,
0,

42,
70,
0,

7,
70,
0,

70,
0,

27,
70,
0,

35,
70,
0,

70,
0,

29,
70,
0,

70,
0,

70,
0,

24,
70,
0,

15,
70,
0,

70,
0,

28,
70,
0,

70,
0,

70,
0,

25,
70,
0,

50,
70,
0,
0};
# define YYTYPE int
struct yywork { YYTYPE verify, advance; } yycrank[] = {
0,0,	0,0,	1,3,	0,0,	
0,0,	0,0,	0,0,	0,0,	
0,0,	0,0,	1,4,	1,5,	
0,0,	0,0,	8,0,	8,0,	
15,0,	15,0,	18,0,	18,0,	
0,0,	12,0,	12,0,	9,0,	
9,0,	33,0,	33,0,	0,0,	
0,0,	40,0,	40,0,	37,0,	
37,0,	31,0,	31,0,	1,6,	
1,7,	8,0,	0,0,	15,0,	
0,0,	18,0,	17,0,	17,0,	
12,0,	0,0,	9,0,	0,0,	
33,0,	1,8,	11,0,	11,0,	
40,0,	8,48,	37,0,	2,7,	
31,0,	0,0,	0,0,	10,0,	
10,0,	0,0,	0,0,	38,0,	
38,0,	17,0,	1,9,	1,10,	
1,11,	1,12,	1,13,	1,14,	
1,15,	11,0,	1,16,	1,17,	
0,0,	1,18,	1,19,	1,20,	
1,21,	1,22,	10,0,	1,23,	
1,24,	1,25,	38,0,	0,0,	
1,26,	1,27,	44,96,	2,15,	
0,0,	0,0,	0,0,	0,0,	
3,40,	2,19,	0,0,	1,28,	
1,29,	1,30,	1,31,	1,32,	
3,0,	3,0,	1,33,	2,26,	
15,65,	12,58,	41,44,	1,34,	
1,35,	1,36,	18,69,	1,37,	
1,38,	1,39,	2,28,	2,29,	
2,30,	2,31,	2,32,	12,59,	
9,49,	2,33,	33,67,	3,0,	
9,50,	3,40,	2,34,	2,35,	
2,36,	6,41,	2,37,	2,38,	
2,39,	31,60,	11,54,	37,83,	
96,44,	6,42,	6,42,	3,40,	
17,68,	11,55,	0,0,	10,51,	
44,44,	11,56,	0,0,	10,52,	
11,57,	0,0,	0,0,	38,84,	
0,0,	0,0,	13,0,	13,0,	
3,40,	3,40,	3,40,	3,40,	
3,40,	3,40,	6,43,	10,53,	
3,40,	3,40,	0,0,	3,40,	
0,0,	3,40,	3,40,	3,40,	
7,45,	3,40,	3,40,	3,40,	
6,41,	13,0,	0,0,	3,40,	
7,46,	7,47,	0,0,	0,0,	
0,0,	0,0,	14,0,	14,0,	
0,0,	0,0,	16,0,	16,0,	
0,0,	6,41,	6,41,	6,41,	
6,41,	6,41,	6,41,	19,0,	
19,0,	6,41,	6,41,	0,0,	
6,41,	7,45,	6,41,	6,41,	
6,41,	14,0,	6,41,	6,41,	
6,41,	16,0,	0,0,	0,0,	
6,41,	0,0,	0,0,	7,45,	
6,44,	0,0,	19,0,	20,0,	
20,0,	21,0,	21,0,	0,0,	
0,0,	23,0,	23,0,	0,0,	
0,0,	0,0,	0,0,	0,0,	
7,45,	7,45,	7,45,	7,45,	
7,45,	7,45,	22,0,	22,0,	
7,45,	7,45,	20,0,	7,45,	
21,0,	7,45,	7,45,	7,45,	
23,0,	7,45,	7,45,	7,45,	
24,0,	24,0,	13,60,	7,45,	
25,0,	25,0,	0,0,	13,61,	
0,0,	22,0,	26,0,	26,0,	
0,0,	27,0,	27,0,	0,0,	
0,0,	28,0,	28,0,	0,0,	
29,0,	29,0,	0,0,	24,0,	
30,0,	30,0,	14,62,	25,0,	
32,0,	32,0,	34,0,	34,0,	
14,63,	26,0,	16,66,	16,67,	
27,0,	0,0,	14,64,	19,70,	
28,0,	35,0,	35,0,	29,0,	
0,0,	36,0,	36,0,	30,0,	
39,0,	39,0,	0,0,	32,0,	
0,0,	34,0,	0,0,	20,71,	
43,0,	43,0,	0,0,	0,0,	
48,0,	48,0,	0,0,	0,0,	
35,0,	0,0,	53,0,	53,0,	
36,0,	20,72,	21,73,	39,0,	
21,74,	0,0,	21,75,	23,82,	
0,0,	0,0,	22,76,	43,0,	
0,0,	23,83,	22,77,	48,0,	
42,42,	22,78,	49,0,	49,0,	
22,79,	53,0,	0,0,	22,80,	
24,84,	0,0,	22,81,	0,0,	
25,87,	52,0,	52,0,	48,48,	
25,88,	0,0,	24,85,	55,0,	
55,0,	28,51,	26,89,	24,86,	
29,54,	49,0,	54,0,	54,0,	
30,58,	0,0,	0,0,	27,90,	
0,0,	42,94,	34,71,	29,56,	
52,0,	46,46,	29,91,	0,0,	
32,92,	0,0,	55,0,	0,0,	
0,0,	0,0,	32,63,	42,42,	
34,93,	54,0,	0,0,	0,0,	
32,64,	36,76,	0,0,	0,0,	
39,87,	50,0,	50,0,	0,0,	
36,78,	0,0,	35,75,	0,0,	
42,42,	42,42,	42,42,	42,42,	
42,42,	42,42,	46,46,	0,0,	
42,42,	42,42,	0,0,	42,42,	
0,0,	42,42,	42,42,	42,42,	
50,0,	42,42,	42,42,	42,42,	
46,46,	51,0,	51,0,	42,42,	
0,0,	53,101,	0,0,	42,95,	
0,0,	49,97,	56,0,	56,0,	
0,0,	0,0,	0,0,	0,0,	
0,0,	46,46,	46,46,	46,46,	
46,46,	46,46,	46,46,	0,0,	
51,0,	46,46,	46,46,	0,0,	
46,46,	0,0,	46,46,	46,46,	
46,46,	56,0,	46,46,	46,46,	
46,46,	55,103,	52,100,	0,0,	
46,46,	57,0,	57,0,	58,0,	
58,0,	54,102,	59,0,	59,0,	
60,0,	60,0,	61,0,	61,0,	
62,0,	62,0,	63,0,	63,0,	
64,0,	64,0,	65,0,	65,0,	
66,0,	66,0,	0,0,	50,98,	
57,0,	0,0,	58,0,	67,0,	
67,0,	59,0,	0,0,	60,0,	
0,0,	61,0,	0,0,	62,0,	
0,0,	63,0,	0,0,	64,0,	
0,0,	65,0,	0,0,	66,0,	
68,0,	68,0,	69,0,	69,0,	
70,0,	70,0,	67,0,	51,99,	
71,0,	71,0,	72,0,	72,0,	
73,0,	73,0,	74,0,	74,0,	
76,0,	76,0,	56,104,	0,0,	
75,0,	75,0,	0,0,	68,0,	
0,0,	69,0,	0,0,	70,0,	
77,0,	77,0,	0,0,	71,0,	
0,0,	72,0,	0,0,	73,0,	
0,0,	74,0,	0,0,	76,0,	
78,0,	78,0,	0,0,	75,0,	
0,0,	79,0,	79,0,	0,0,	
0,0,	0,0,	0,0,	77,0,	
0,0,	80,0,	80,0,	81,0,	
81,0,	0,0,	61,109,	0,0,	
57,105,	0,0,	0,0,	78,0,	
66,115,	58,106,	0,0,	62,110,	
79,0,	0,0,	59,107,	63,111,	
60,108,	64,113,	0,0,	63,112,	
80,0,	0,0,	81,0,	0,0,	
0,0,	65,114,	73,124,	0,0,	
75,126,	82,0,	82,0,	83,0,	
83,0,	0,0,	84,0,	84,0,	
67,116,	75,127,	0,0,	0,0,	
68,117,	0,0,	0,0,	85,0,	
85,0,	0,0,	74,125,	69,118,	
86,0,	86,0,	87,0,	87,0,	
82,0,	71,120,	83,0,	70,119,	
72,121,	84,0,	73,40,	72,122,	
75,40,	72,123,	88,0,	88,0,	
77,129,	76,128,	85,0,	89,0,	
89,0,	75,40,	0,0,	86,0,	
78,130,	87,0,	90,0,	90,0,	
0,0,	91,0,	91,0,	92,0,	
92,0,	93,0,	93,0,	0,0,	
0,0,	88,0,	0,0,	0,0,	
79,131,	0,0,	89,0,	0,0,	
100,0,	100,0,	98,0,	98,0,	
0,0,	90,0,	0,0,	80,132,	
91,0,	0,0,	92,0,	0,0,	
93,0,	0,0,	81,133,	0,0,	
97,0,	97,0,	99,0,	99,0,	
101,0,	101,0,	0,0,	100,0,	
0,0,	98,0,	0,0,	0,0,	
102,0,	102,0,	103,0,	103,0,	
95,42,	0,0,	104,0,	104,0,	
105,0,	105,0,	0,0,	97,0,	
83,135,	99,0,	0,0,	101,0,	
0,0,	82,134,	0,0,	106,0,	
106,0,	84,136,	85,137,	102,0,	
86,138,	103,0,	107,0,	107,0,	
0,0,	104,0,	0,0,	105,0,	
108,0,	108,0,	109,0,	109,0,	
87,139,	95,145,	0,0,	110,0,	
110,0,	88,140,	106,0,	0,0,	
111,0,	111,0,	0,0,	0,0,	
89,141,	107,0,	0,0,	95,42,	
97,146,	0,0,	0,0,	108,0,	
0,0,	109,0,	92,144,	90,142,	
91,143,	97,147,	110,0,	93,121,	
100,150,	0,0,	93,122,	111,0,	
95,42,	95,42,	95,42,	95,42,	
95,42,	95,42,	98,148,	0,0,	
95,42,	95,42,	0,0,	95,42,	
0,0,	95,42,	95,42,	95,42,	
97,40,	95,42,	95,42,	95,42,	
99,149,	112,0,	112,0,	95,42,	
0,0,	97,40,	104,154,	95,95,	
113,0,	113,0,	0,0,	101,151,	
114,0,	114,0,	0,0,	115,0,	
115,0,	0,0,	102,152,	103,153,	
116,0,	116,0,	117,0,	117,0,	
112,0,	0,0,	106,156,	107,157,	
118,0,	118,0,	0,0,	113,0,	
105,155,	119,0,	119,0,	114,0,	
120,0,	120,0,	115,0,	0,0,	
108,158,	121,0,	121,0,	116,0,	
0,0,	117,0,	0,0,	109,159,	
122,0,	122,0,	110,160,	118,0,	
123,0,	123,0,	124,0,	124,0,	
119,0,	125,0,	125,0,	120,0,	
0,0,	126,0,	126,0,	111,161,	
121,0,	127,0,	127,0,	0,0,	
128,0,	128,0,	0,0,	122,0,	
129,0,	129,0,	0,0,	123,0,	
114,164,	124,0,	130,0,	130,0,	
125,0,	131,0,	131,0,	0,0,	
126,0,	0,0,	0,0,	0,0,	
127,0,	0,0,	0,0,	128,0,	
0,0,	112,162,	0,0,	129,0,	
0,0,	0,0,	113,163,	132,0,	
132,0,	130,0,	0,0,	0,0,	
131,0,	133,0,	133,0,	0,0,	
114,40,	115,165,	134,0,	134,0,	
116,166,	135,0,	135,0,	136,0,	
136,0,	137,0,	137,0,	123,172,	
118,168,	0,0,	132,0,	117,167,	
0,0,	119,169,	0,0,	120,170,	
133,0,	138,0,	138,0,	139,0,	
139,0,	134,0,	0,0,	0,0,	
135,0,	0,0,	136,0,	0,0,	
137,0,	140,0,	140,0,	0,0,	
121,171,	0,0,	129,178,	124,173,	
141,0,	141,0,	0,0,	123,40,	
138,0,	0,0,	139,0,	0,0,	
0,0,	127,176,	128,177,	142,0,	
142,0,	125,174,	126,175,	0,0,	
140,0,	143,0,	143,0,	144,0,	
144,0,	133,182,	0,0,	141,0,	
146,0,	146,0,	148,0,	148,0,	
145,42,	0,0,	129,40,	130,179,	
147,0,	147,0,	142,0,	0,0,	
149,0,	149,0,	0,0,	0,0,	
143,0,	0,0,	144,0,	150,0,	
150,0,	131,180,	0,0,	146,0,	
132,181,	148,0,	151,0,	151,0,	
0,0,	133,40,	0,0,	147,0,	
152,0,	152,0,	0,0,	149,0,	
0,0,	145,94,	0,0,	134,183,	
0,0,	137,184,	150,0,	0,0,	
0,0,	0,0,	0,0,	0,0,	
0,0,	151,0,	0,0,	145,42,	
153,0,	153,0,	0,0,	152,0,	
0,0,	154,0,	154,0,	0,0,	
138,185,	140,187,	0,0,	0,0,	
0,0,	0,0,	139,186,	141,188,	
145,42,	145,42,	145,42,	145,42,	
145,42,	145,42,	0,0,	153,0,	
145,42,	145,42,	0,0,	145,42,	
154,0,	145,42,	145,42,	145,42,	
0,0,	145,42,	145,42,	145,42,	
155,0,	155,0,	0,0,	145,42,	
158,0,	158,0,	144,190,	145,95,	
156,0,	156,0,	157,0,	157,0,	
147,192,	146,191,	159,0,	159,0,	
148,193,	143,189,	149,194,	160,0,	
160,0,	161,0,	161,0,	155,0,	
162,0,	162,0,	0,0,	158,0,	
0,0,	0,0,	150,195,	156,0,	
0,0,	157,0,	163,0,	163,0,	
0,0,	159,0,	164,0,	164,0,	
165,0,	165,0,	160,0,	0,0,	
161,0,	166,0,	166,0,	162,0,	
0,0,	167,0,	167,0,	152,196,	
168,0,	168,0,	0,0,	153,197,	
155,199,	163,0,	169,0,	169,0,	
0,0,	164,0,	0,0,	165,0,	
155,200,	0,0,	170,0,	170,0,	
166,0,	171,0,	171,0,	155,201,	
167,0,	0,0,	154,198,	168,0,	
172,0,	172,0,	173,0,	173,0,	
0,0,	169,0,	174,0,	174,0,	
159,205,	175,0,	175,0,	0,0,	
155,40,	170,0,	160,206,	0,0,	
171,0,	0,0,	176,0,	176,0,	
155,40,	177,0,	177,0,	172,0,	
0,0,	173,0,	0,0,	155,40,	
0,0,	174,0,	0,0,	156,202,	
175,0,	157,203,	178,0,	178,0,	
0,0,	158,204,	179,0,	179,0,	
159,40,	176,0,	162,209,	0,0,	
177,0,	0,0,	160,40,	0,0,	
160,207,	160,208,	180,0,	180,0,	
181,0,	181,0,	182,0,	182,0,	
165,212,	178,0,	185,0,	185,0,	
0,0,	179,0,	164,211,	0,0,	
0,0,	163,210,	0,0,	183,0,	
183,0,	184,0,	184,0,	186,0,	
186,0,	180,0,	166,213,	181,0,	
0,0,	182,0,	0,0,	167,214,	
0,0,	185,0,	168,215,	0,0,	
187,0,	187,0,	168,216,	169,217,	
172,218,	0,0,	183,0,	0,0,	
184,0,	0,0,	186,0,	173,219,	
188,0,	188,0,	0,0,	189,0,	
189,0,	0,0,	0,0,	190,0,	
190,0,	0,0,	180,226,	187,0,	
191,0,	191,0,	0,0,	180,227,	
0,0,	177,223,	174,220,	0,0,	
0,0,	180,228,	175,221,	188,0,	
0,0,	180,229,	189,0,	180,230,	
180,231,	180,232,	190,0,	176,222,	
192,0,	192,0,	179,225,	191,0,	
0,0,	178,224,	0,0,	0,0,	
193,0,	193,0,	180,40,	194,0,	
194,0,	195,0,	195,0,	180,40,	
181,233,	196,0,	196,0,	197,0,	
197,0,	180,40,	0,0,	192,0,	
0,0,	180,40,	182,234,	180,40,	
180,40,	180,40,	183,235,	193,0,	
184,236,	185,237,	194,0,	189,200,	
195,0,	198,0,	198,0,	0,0,	
196,0,	0,0,	197,0,	199,0,	
199,0,	200,0,	200,0,	187,238,	
201,0,	201,0,	203,0,	203,0,	
0,0,	202,0,	202,0,	204,0,	
204,0,	0,0,	0,0,	0,0,	
198,0,	205,0,	205,0,	0,0,	
188,239,	0,0,	199,0,	189,40,	
200,0,	206,0,	206,0,	201,0,	
0,0,	203,0,	207,0,	207,0,	
202,0,	0,0,	204,0,	0,0,	
190,207,	190,208,	208,0,	208,0,	
205,0,	209,0,	209,0,	210,0,	
210,0,	191,240,	211,0,	211,0,	
206,0,	0,0,	212,0,	212,0,	
0,0,	207,0,	0,0,	193,242,	
213,0,	213,0,	214,0,	214,0,	
0,0,	208,0,	0,0,	0,0,	
209,0,	192,241,	210,0,	215,0,	
215,0,	211,0,	216,0,	216,0,	
194,243,	212,0,	217,0,	217,0,	
218,0,	218,0,	0,0,	213,0,	
0,0,	214,0,	0,0,	220,0,	
220,0,	196,244,	221,0,	221,0,	
219,0,	219,0,	215,0,	222,0,	
222,0,	216,0,	223,0,	223,0,	
0,0,	217,0,	203,249,	218,0,	
224,0,	224,0,	200,246,	201,247,	
199,245,	202,248,	220,0,	0,0,	
205,250,	221,0,	0,0,	219,0,	
225,0,	225,0,	222,0,	0,0,	
0,0,	223,0,	226,0,	226,0,	
227,0,	227,0,	0,0,	224,0,	
0,0,	212,257,	0,0,	206,251,	
228,0,	228,0,	229,0,	229,0,	
0,0,	0,0,	211,256,	225,0,	
230,0,	230,0,	207,252,	210,255,	
0,0,	226,0,	0,0,	227,0,	
0,0,	208,253,	209,254,	219,263,	
231,0,	231,0,	0,0,	228,0,	
0,0,	229,0,	232,0,	232,0,	
0,0,	212,40,	0,0,	230,0,	
0,0,	233,0,	233,0,	213,258,	
0,0,	214,259,	216,261,	234,0,	
234,0,	235,0,	235,0,	231,0,	
0,0,	0,0,	215,260,	220,264,	
0,0,	232,0,	221,265,	219,40,	
236,0,	236,0,	218,262,	222,266,	
233,0,	237,0,	237,0,	238,0,	
238,0,	0,0,	234,0,	0,0,	
235,0,	0,0,	0,0,	223,267,	
224,268,	239,0,	239,0,	240,0,	
240,0,	0,0,	0,0,	236,0,	
241,0,	241,0,	243,0,	243,0,	
237,0,	0,0,	238,0,	0,0,	
225,269,	242,0,	242,0,	0,0,	
227,271,	0,0,	244,0,	244,0,	
239,0,	0,0,	240,0,	226,270,	
228,272,	246,0,	246,0,	241,0,	
230,274,	243,0,	245,0,	245,0,	
229,273,	247,0,	247,0,	0,0,	
242,0,	248,0,	248,0,	0,0,	
231,275,	244,0,	249,0,	249,0,	
250,0,	250,0,	232,276,	0,0,	
246,0,	251,0,	251,0,	233,277,	
0,0,	245,0,	0,0,	234,278,	
247,0,	252,0,	252,0,	0,0,	
248,0,	0,0,	253,0,	253,0,	
0,0,	249,0,	0,0,	250,0,	
0,0,	254,0,	254,0,	0,0,	
251,0,	0,0,	255,0,	255,0,	
256,0,	256,0,	0,0,	0,0,	
252,0,	257,0,	257,0,	0,0,	
237,279,	253,0,	258,0,	258,0,	
259,0,	259,0,	0,0,	240,281,	
254,0,	260,0,	260,0,	0,0,	
241,282,	255,0,	239,280,	256,0,	
0,0,	249,290,	261,0,	261,0,	
257,0,	242,283,	262,0,	262,0,	
243,284,	258,0,	0,0,	259,0,	
0,0,	263,0,	263,0,	0,0,	
260,0,	244,285,	264,0,	264,0,	
0,0,	247,288,	245,286,	265,0,	
265,0,	261,0,	266,0,	266,0,	
0,0,	262,0,	267,0,	267,0,	
0,0,	249,40,	246,287,	250,291,	
263,0,	268,0,	268,0,	270,0,	
270,0,	264,0,	0,0,	248,289,	
269,0,	269,0,	265,0,	0,0,	
251,292,	266,0,	0,0,	0,0,	
0,0,	267,0,	271,0,	271,0,	
252,293,	272,0,	272,0,	0,0,	
268,0,	0,0,	270,0,	273,0,	
273,0,	274,0,	274,0,	269,0,	
275,0,	275,0,	256,297,	254,295,	
0,0,	257,298,	253,294,	0,0,	
255,296,	271,0,	0,0,	0,0,	
272,0,	276,0,	276,0,	277,0,	
277,0,	0,0,	273,0,	0,0,	
274,0,	278,0,	278,0,	275,0,	
264,304,	261,301,	279,0,	279,0,	
0,0,	280,0,	280,0,	0,0,	
259,299,	263,303,	281,0,	281,0,	
276,0,	260,300,	277,0,	282,0,	
282,0,	0,0,	283,0,	283,0,	
278,0,	262,302,	0,0,	284,0,	
284,0,	279,0,	285,0,	285,0,	
280,0,	286,0,	286,0,	0,0,	
264,40,	281,0,	0,0,	268,308,	
265,305,	270,310,	282,0,	266,306,	
269,309,	283,0,	287,0,	287,0,	
0,0,	267,307,	284,0,	0,0,	
0,0,	285,0,	288,0,	288,0,	
286,0,	289,0,	289,0,	290,0,	
290,0,	291,0,	291,0,	292,0,	
292,0,	271,311,	0,0,	274,314,	
0,0,	287,0,	272,312,	273,313,	
0,0,	0,0,	275,315,	0,0,	
0,0,	288,0,	293,0,	293,0,	
289,0,	0,0,	290,0,	0,0,	
291,0,	0,0,	292,0,	294,0,	
294,0,	295,0,	295,0,	296,0,	
296,0,	297,0,	297,0,	278,318,	
0,0,	0,0,	279,319,	0,0,	
0,0,	293,0,	277,317,	280,320,	
276,316,	298,0,	298,0,	299,0,	
299,0,	0,0,	294,0,	0,0,	
295,0,	0,0,	296,0,	0,0,	
297,0,	302,0,	302,0,	281,321,	
0,0,	286,325,	285,324,	0,0,	
282,322,	300,0,	300,0,	0,0,	
298,0,	0,0,	299,0,	301,0,	
301,0,	303,0,	303,0,	284,323,	
304,0,	304,0,	287,326,	0,0,	
302,0,	0,0,	305,0,	305,0,	
306,0,	306,0,	0,0,	290,329,	
300,0,	307,0,	307,0,	309,0,	
309,0,	0,0,	301,0,	288,327,	
303,0,	310,0,	310,0,	304,0,	
308,0,	308,0,	0,0,	0,0,	
289,328,	305,0,	0,0,	306,0,	
311,0,	311,0,	293,331,	0,0,	
307,0,	0,0,	309,0,	292,330,	
312,0,	312,0,	313,0,	313,0,	
310,0,	314,0,	314,0,	308,0,	
0,0,	297,335,	294,332,	315,0,	
315,0,	316,0,	316,0,	311,0,	
296,334,	0,0,	317,0,	317,0,	
0,0,	295,333,	0,0,	312,0,	
0,0,	313,0,	318,0,	318,0,	
314,0,	0,0,	299,337,	319,0,	
319,0,	0,0,	315,0,	0,0,	
316,0,	320,0,	320,0,	0,0,	
298,336,	317,0,	321,0,	321,0,	
0,0,	322,0,	322,0,	0,0,	
300,338,	318,0,	0,0,	0,0,	
323,0,	323,0,	319,0,	324,0,	
324,0,	325,0,	325,0,	0,0,	
320,0,	0,0,	301,339,	303,340,	
0,0,	321,0,	0,0,	304,341,	
322,0,	0,0,	326,0,	326,0,	
0,0,	305,342,	306,343,	323,0,	
308,344,	0,0,	324,0,	0,0,	
325,0,	309,345,	327,0,	327,0,	
328,0,	328,0,	329,0,	329,0,	
0,0,	0,0,	0,0,	311,346,	
312,347,	326,0,	330,0,	330,0,	
331,0,	331,0,	332,0,	332,0,	
333,0,	333,0,	0,0,	313,348,	
0,0,	327,0,	0,0,	328,0,	
0,0,	329,0,	0,0,	315,350,	
314,349,	0,0,	317,352,	334,0,	
334,0,	330,0,	318,353,	331,0,	
316,351,	332,0,	319,354,	333,0,	
335,0,	335,0,	0,0,	336,0,	
336,0,	337,0,	337,0,	338,0,	
338,0,	339,0,	339,0,	340,0,	
340,0,	0,0,	334,0,	341,0,	
341,0,	342,0,	342,0,	0,0,	
343,0,	343,0,	0,0,	335,0,	
0,0,	321,355,	336,0,	322,356,	
337,0,	323,357,	338,0,	0,0,	
339,0,	0,0,	340,0,	344,0,	
344,0,	0,0,	341,0,	0,0,	
342,0,	0,0,	0,0,	343,0,	
345,0,	345,0,	346,0,	346,0,	
347,0,	347,0,	327,359,	326,358,	
348,0,	348,0,	0,0,	349,0,	
349,0,	0,0,	344,0,	0,0,	
350,0,	350,0,	352,0,	352,0,	
330,361,	0,0,	332,362,	345,0,	
329,360,	346,0,	0,0,	347,0,	
0,0,	351,0,	351,0,	348,0,	
0,0,	333,363,	349,0,	0,0,	
353,0,	353,0,	0,0,	350,0,	
0,0,	352,0,	0,0,	0,0,	
0,0,	0,0,	0,0,	354,0,	
354,0,	355,0,	355,0,	0,0,	
351,0,	337,365,	0,0,	338,366,	
356,0,	356,0,	346,373,	353,0,	
339,367,	0,0,	340,368,	357,0,	
357,0,	342,370,	336,364,	341,369,	
343,371,	351,378,	354,0,	0,0,	
355,0,	358,0,	358,0,	346,374,	
351,379,	359,0,	359,0,	356,0,	
360,0,	360,0,	361,0,	361,0,	
0,0,	0,0,	357,0,	362,0,	
362,0,	0,0,	346,40,	363,0,	
363,0,	364,0,	364,0,	0,0,	
358,0,	0,0,	345,372,	349,376,	
359,0,	365,0,	365,0,	360,0,	
0,0,	361,0,	0,0,	346,40,	
350,377,	0,0,	362,0,	366,0,	
366,0,	0,0,	363,0,	348,375,	
364,0,	0,0,	0,0,	352,380,	
367,0,	367,0,	368,0,	368,0,	
365,0,	0,0,	369,0,	369,0,	
370,0,	370,0,	371,0,	371,0,	
0,0,	364,388,	366,0,	372,0,	
372,0,	373,0,	373,0,	0,0,	
364,389,	355,381,	0,0,	367,0,	
0,0,	368,0,	374,0,	374,0,	
356,382,	369,0,	0,0,	370,0,	
0,0,	371,0,	357,383,	375,0,	
375,0,	0,0,	372,0,	0,0,	
373,0,	0,0,	376,0,	376,0,	
377,0,	377,0,	378,0,	378,0,	
0,0,	374,0,	379,0,	379,0,	
380,0,	380,0,	0,0,	360,385,	
381,0,	381,0,	375,0,	0,0,	
358,384,	0,0,	363,387,	0,0,	
361,386,	376,0,	0,0,	377,0,	
0,0,	378,0,	382,0,	382,0,	
0,0,	379,0,	0,0,	380,0,	
0,0,	383,0,	383,0,	381,0,	
384,0,	384,0,	385,0,	385,0,	
386,0,	386,0,	0,0,	387,0,	
387,0,	388,0,	388,0,	378,396,	
0,0,	382,0,	389,0,	389,0,	
390,0,	390,0,	0,0,	370,391,	
383,0,	391,0,	391,0,	384,0,	
0,0,	385,0,	0,0,	386,0,	
0,0,	369,390,	387,0,	0,0,	
388,0,	392,0,	392,0,	393,0,	
393,0,	389,0,	374,393,	390,0,	
0,0,	0,0,	373,392,	0,0,	
391,0,	394,0,	394,0,	395,0,	
395,0,	396,0,	396,0,	397,0,	
397,0,	0,0,	388,401,	0,0,	
392,0,	0,0,	393,0,	398,0,	
398,0,	399,0,	399,0,	376,394,	
0,0,	377,395,	380,397,	381,398,	
394,0,	0,0,	395,0,	0,0,	
396,0,	0,0,	397,0,	400,0,	
400,0,	401,0,	401,0,	402,0,	
402,0,	0,0,	398,0,	0,0,	
399,0,	403,0,	403,0,	404,0,	
404,0,	405,0,	405,0,	0,0,	
384,399,	406,0,	406,0,	407,0,	
407,0,	0,0,	400,0,	0,0,	
401,0,	0,0,	402,0,	408,0,	
408,0,	386,400,	409,0,	409,0,	
403,0,	0,0,	404,0,	0,0,	
405,0,	410,0,	410,0,	0,0,	
406,0,	0,0,	407,0,	390,402,	
411,0,	411,0,	0,0,	392,403,	
0,0,	393,404,	408,0,	412,0,	
412,0,	409,0,	413,0,	413,0,	
0,0,	0,0,	0,0,	0,0,	
410,0,	0,0,	0,0,	394,405,	
0,0,	0,0,	0,0,	411,0,	
0,0,	0,0,	0,0,	0,0,	
0,0,	0,0,	412,0,	0,0,	
399,407,	413,0,	395,406,	0,0,	
0,0,	0,0,	0,0,	0,0,	
0,0,	0,0,	0,0,	0,0,	
0,0,	0,0,	0,0,	0,0,	
0,0,	0,0,	0,0,	0,0,	
0,0,	0,0,	0,0,	0,0,	
0,0,	0,0,	402,408,	0,0,	
0,0,	0,0,	0,0,	0,0,	
0,0,	0,0,	0,0,	0,0,	
405,410,	0,0,	0,0,	0,0,	
0,0,	0,0,	404,409,	408,411,	
0,0,	0,0,	0,0,	0,0,	
0,0,	0,0,	0,0,	0,0,	
0,0,	410,412,	0,0,	0,0,	
0,0,	0,0,	0,0,	411,413,	
0,0};
struct yysvf yysvec[] = {
0,	0,	0,
yycrank+-1,	0,		0,	
yycrank+-20,	yysvec+1,	0,	
yycrank+-95,	0,		yyvstop+1,
yycrank+0,	0,		yyvstop+4,
yycrank+0,	0,		yyvstop+7,
yycrank+-132,	0,		yyvstop+9,
yycrank+-175,	0,		yyvstop+12,
yycrank+-5,	yysvec+3,	yyvstop+15,
yycrank+-14,	yysvec+3,	yyvstop+19,
yycrank+-50,	yysvec+3,	yyvstop+22,
yycrank+-41,	yysvec+3,	yyvstop+25,
yycrank+-12,	yysvec+3,	yyvstop+28,
yycrank+-149,	yysvec+3,	yyvstop+31,
yycrank+-181,	yysvec+3,	yyvstop+34,
yycrank+-7,	yysvec+3,	yyvstop+37,
yycrank+-185,	yysvec+3,	yyvstop+40,
yycrank+-33,	yysvec+3,	yyvstop+43,
yycrank+-9,	yysvec+3,	yyvstop+46,
yycrank+-194,	yysvec+3,	yyvstop+49,
yycrank+-218,	yysvec+3,	yyvstop+52,
yycrank+-220,	yysvec+3,	yyvstop+55,
yycrank+-237,	yysvec+3,	yyvstop+58,
yycrank+-224,	yysvec+3,	yyvstop+61,
yycrank+-251,	yysvec+3,	yyvstop+64,
yycrank+-255,	yysvec+3,	yyvstop+67,
yycrank+-261,	yysvec+3,	yyvstop+70,
yycrank+-264,	yysvec+3,	yyvstop+73,
yycrank+-268,	yysvec+3,	yyvstop+76,
yycrank+-271,	yysvec+3,	yyvstop+79,
yycrank+-275,	yysvec+3,	yyvstop+82,
yycrank+-24,	yysvec+3,	yyvstop+85,
yycrank+-279,	yysvec+3,	yyvstop+88,
yycrank+-16,	yysvec+3,	yyvstop+91,
yycrank+-281,	yysvec+3,	yyvstop+94,
yycrank+-292,	yysvec+3,	yyvstop+97,
yycrank+-296,	yysvec+3,	yyvstop+100,
yycrank+-22,	yysvec+3,	yyvstop+103,
yycrank+-54,	yysvec+3,	yyvstop+106,
yycrank+-299,	yysvec+3,	yyvstop+109,
yycrank+-20,	yysvec+3,	yyvstop+112,
yycrank+-18,	yysvec+6,	yyvstop+114,
yycrank+-343,	yysvec+6,	0,	
yycrank+-307,	yysvec+3,	yyvstop+116,
yycrank+-56,	yysvec+6,	yyvstop+119,
yycrank+0,	yysvec+7,	yyvstop+121,
yycrank+-380,	yysvec+7,	0,	
yycrank+0,	0,		yyvstop+123,
yycrank+-311,	yysvec+3,	yyvstop+125,
yycrank+-337,	yysvec+3,	yyvstop+128,
yycrank+-392,	yysvec+3,	yyvstop+130,
yycrank+-420,	yysvec+3,	yyvstop+132,
yycrank+-348,	yysvec+3,	yyvstop+134,
yycrank+-317,	yysvec+3,	yyvstop+136,
yycrank+-361,	yysvec+3,	yyvstop+138,
yycrank+-354,	yysvec+3,	yyvstop+140,
yycrank+-429,	yysvec+3,	yyvstop+142,
yycrank+-460,	yysvec+3,	yyvstop+144,
yycrank+-462,	yysvec+3,	yyvstop+146,
yycrank+-465,	yysvec+3,	yyvstop+148,
yycrank+-467,	yysvec+3,	yyvstop+150,
yycrank+-469,	yysvec+3,	yyvstop+152,
yycrank+-471,	yysvec+3,	yyvstop+154,
yycrank+-473,	yysvec+3,	yyvstop+156,
yycrank+-475,	yysvec+3,	yyvstop+158,
yycrank+-477,	yysvec+3,	yyvstop+160,
yycrank+-479,	yysvec+3,	yyvstop+162,
yycrank+-486,	yysvec+3,	yyvstop+164,
yycrank+-503,	yysvec+3,	yyvstop+166,
yycrank+-505,	yysvec+3,	yyvstop+168,
yycrank+-507,	yysvec+3,	yyvstop+170,
yycrank+-511,	yysvec+3,	yyvstop+172,
yycrank+-513,	yysvec+3,	yyvstop+174,
yycrank+-515,	yysvec+3,	yyvstop+176,
yycrank+-517,	yysvec+3,	yyvstop+178,
yycrank+-523,	yysvec+3,	yyvstop+180,
yycrank+-519,	yysvec+3,	yyvstop+183,
yycrank+-531,	yysvec+3,	yyvstop+185,
yycrank+-543,	yysvec+3,	yyvstop+187,
yycrank+-548,	yysvec+3,	yyvstop+189,
yycrank+-556,	yysvec+3,	yyvstop+191,
yycrank+-558,	yysvec+3,	yyvstop+193,
yycrank+-588,	yysvec+3,	yyvstop+195,
yycrank+-590,	yysvec+3,	yyvstop+197,
yycrank+-593,	yysvec+3,	yyvstop+199,
yycrank+-602,	yysvec+3,	yyvstop+201,
yycrank+-607,	yysvec+3,	yyvstop+203,
yycrank+-609,	yysvec+3,	yyvstop+205,
yycrank+-621,	yysvec+3,	yyvstop+207,
yycrank+-626,	yysvec+3,	yyvstop+209,
yycrank+-633,	yysvec+3,	yyvstop+211,
yycrank+-636,	yysvec+3,	yyvstop+213,
yycrank+-638,	yysvec+3,	yyvstop+215,
yycrank+-640,	yysvec+3,	yyvstop+217,
yycrank+0,	0,		yyvstop+219,
yycrank+-691,	yysvec+6,	0,	
yycrank+-48,	yysvec+6,	yyvstop+221,
yycrank+-667,	yysvec+3,	yyvstop+224,
yycrank+-653,	yysvec+3,	yyvstop+227,
yycrank+-669,	yysvec+3,	yyvstop+229,
yycrank+-651,	yysvec+3,	yyvstop+231,
yycrank+-671,	yysvec+3,	yyvstop+233,
yycrank+-679,	yysvec+3,	yyvstop+235,
yycrank+-681,	yysvec+3,	yyvstop+237,
yycrank+-685,	yysvec+3,	yyvstop+239,
yycrank+-687,	yysvec+3,	yyvstop+241,
yycrank+-698,	yysvec+3,	yyvstop+243,
yycrank+-705,	yysvec+3,	yyvstop+245,
yycrank+-711,	yysvec+3,	yyvstop+247,
yycrank+-713,	yysvec+3,	yyvstop+249,
yycrank+-718,	yysvec+3,	yyvstop+251,
yycrank+-723,	yysvec+3,	yyvstop+253,
yycrank+-768,	yysvec+3,	yyvstop+255,
yycrank+-775,	yysvec+3,	yyvstop+257,
yycrank+-779,	yysvec+3,	yyvstop+259,
yycrank+-782,	yysvec+3,	yyvstop+261,
yycrank+-787,	yysvec+3,	yyvstop+263,
yycrank+-789,	yysvec+3,	yyvstop+265,
yycrank+-795,	yysvec+3,	yyvstop+267,
yycrank+-800,	yysvec+3,	yyvstop+269,
yycrank+-803,	yysvec+3,	yyvstop+271,
yycrank+-808,	yysvec+3,	yyvstop+273,
yycrank+-815,	yysvec+3,	yyvstop+275,
yycrank+-819,	yysvec+3,	yyvstop+278,
yycrank+-821,	yysvec+3,	yyvstop+280,
yycrank+-824,	yysvec+3,	yyvstop+282,
yycrank+-828,	yysvec+3,	yyvstop+284,
yycrank+-832,	yysvec+3,	yyvstop+286,
yycrank+-835,	yysvec+3,	yyvstop+288,
yycrank+-839,	yysvec+3,	yyvstop+290,
yycrank+-845,	yysvec+3,	yyvstop+292,
yycrank+-848,	yysvec+3,	yyvstop+294,
yycrank+-866,	yysvec+3,	yyvstop+296,
yycrank+-872,	yysvec+3,	yyvstop+298,
yycrank+-877,	yysvec+3,	yyvstop+300,
yycrank+-880,	yysvec+3,	yyvstop+302,
yycrank+-882,	yysvec+3,	yyvstop+305,
yycrank+-884,	yysvec+3,	yyvstop+308,
yycrank+-896,	yysvec+3,	yyvstop+310,
yycrank+-898,	yysvec+3,	yyvstop+312,
yycrank+-908,	yysvec+3,	yyvstop+314,
yycrank+-915,	yysvec+3,	yyvstop+316,
yycrank+-926,	yysvec+3,	yyvstop+318,
yycrank+-932,	yysvec+3,	yyvstop+321,
yycrank+-934,	yysvec+3,	yyvstop+323,
yycrank+-951,	yysvec+6,	yyvstop+325,
yycrank+-939,	yysvec+3,	yyvstop+327,
yycrank+-947,	yysvec+3,	yyvstop+329,
yycrank+-941,	yysvec+3,	yyvstop+331,
yycrank+-951,	yysvec+3,	yyvstop+333,
yycrank+-958,	yysvec+3,	yyvstop+335,
yycrank+-965,	yysvec+3,	yyvstop+337,
yycrank+-971,	yysvec+3,	yyvstop+340,
yycrank+-991,	yysvec+3,	yyvstop+342,
yycrank+-996,	yysvec+3,	yyvstop+344,
yycrank+-1027,	yysvec+3,	yyvstop+346,
yycrank+-1035,	yysvec+3,	yyvstop+349,
yycrank+-1037,	yysvec+3,	yyvstop+351,
yycrank+-1031,	yysvec+3,	yyvstop+353,
yycrank+-1041,	yysvec+3,	yyvstop+355,
yycrank+-1046,	yysvec+3,	yyvstop+357,
yycrank+-1048,	yysvec+3,	yyvstop+359,
yycrank+-1051,	yysvec+3,	yyvstop+362,
yycrank+-1061,	yysvec+3,	yyvstop+364,
yycrank+-1065,	yysvec+3,	yyvstop+366,
yycrank+-1067,	yysvec+3,	yyvstop+368,
yycrank+-1072,	yysvec+3,	yyvstop+370,
yycrank+-1076,	yysvec+3,	yyvstop+372,
yycrank+-1079,	yysvec+3,	yyvstop+374,
yycrank+-1085,	yysvec+3,	yyvstop+376,
yycrank+-1093,	yysvec+3,	yyvstop+378,
yycrank+-1096,	yysvec+3,	yyvstop+381,
yycrank+-1103,	yysvec+3,	yyvstop+384,
yycrank+-1105,	yysvec+3,	yyvstop+386,
yycrank+-1109,	yysvec+3,	yyvstop+388,
yycrank+-1112,	yysvec+3,	yyvstop+390,
yycrank+-1121,	yysvec+3,	yyvstop+392,
yycrank+-1124,	yysvec+3,	yyvstop+394,
yycrank+-1137,	yysvec+3,	yyvstop+396,
yycrank+-1141,	yysvec+3,	yyvstop+398,
yycrank+-1153,	yysvec+3,	yyvstop+400,
yycrank+-1155,	yysvec+3,	yyvstop+402,
yycrank+-1157,	yysvec+3,	yyvstop+404,
yycrank+-1170,	yysvec+3,	yyvstop+406,
yycrank+-1172,	yysvec+3,	yyvstop+408,
yycrank+-1161,	yysvec+3,	yyvstop+410,
yycrank+-1174,	yysvec+3,	yyvstop+412,
yycrank+-1187,	yysvec+3,	yyvstop+415,
yycrank+-1199,	yysvec+3,	yyvstop+417,
yycrank+-1202,	yysvec+3,	yyvstop+419,
yycrank+-1206,	yysvec+3,	yyvstop+422,
yycrank+-1211,	yysvec+3,	yyvstop+424,
yycrank+-1231,	yysvec+3,	yyvstop+426,
yycrank+-1239,	yysvec+3,	yyvstop+428,
yycrank+-1242,	yysvec+3,	yyvstop+430,
yycrank+-1244,	yysvec+3,	yyvstop+432,
yycrank+-1248,	yysvec+3,	yyvstop+435,
yycrank+-1250,	yysvec+3,	yyvstop+437,
yycrank+-1268,	yysvec+3,	yyvstop+440,
yycrank+-1274,	yysvec+3,	yyvstop+443,
yycrank+-1276,	yysvec+3,	yyvstop+445,
yycrank+-1279,	yysvec+3,	yyvstop+447,
yycrank+-1284,	yysvec+3,	yyvstop+449,
yycrank+-1281,	yysvec+3,	yyvstop+451,
yycrank+-1286,	yysvec+3,	yyvstop+453,
yycrank+-1292,	yysvec+3,	yyvstop+456,
yycrank+-1300,	yysvec+3,	yyvstop+458,
yycrank+-1305,	yysvec+3,	yyvstop+460,
yycrank+-1313,	yysvec+3,	yyvstop+462,
yycrank+-1316,	yysvec+3,	yyvstop+464,
yycrank+-1318,	yysvec+3,	yyvstop+466,
yycrank+-1321,	yysvec+3,	yyvstop+468,
yycrank+-1325,	yysvec+3,	yyvstop+470,
yycrank+-1331,	yysvec+3,	yyvstop+472,
yycrank+-1333,	yysvec+3,	yyvstop+474,
yycrank+-1342,	yysvec+3,	yyvstop+476,
yycrank+-1345,	yysvec+3,	yyvstop+478,
yycrank+-1349,	yysvec+3,	yyvstop+480,
yycrank+-1351,	yysvec+3,	yyvstop+483,
yycrank+-1363,	yysvec+3,	yyvstop+485,
yycrank+-1358,	yysvec+3,	yyvstop+487,
yycrank+-1361,	yysvec+3,	yyvstop+489,
yycrank+-1366,	yysvec+3,	yyvstop+491,
yycrank+-1369,	yysvec+3,	yyvstop+493,
yycrank+-1375,	yysvec+3,	yyvstop+495,
yycrank+-1387,	yysvec+3,	yyvstop+497,
yycrank+-1393,	yysvec+3,	yyvstop+499,
yycrank+-1395,	yysvec+3,	yyvstop+501,
yycrank+-1403,	yysvec+3,	yyvstop+503,
yycrank+-1405,	yysvec+3,	yyvstop+505,
yycrank+-1411,	yysvec+3,	yyvstop+507,
yycrank+-1423,	yysvec+3,	yyvstop+509,
yycrank+-1429,	yysvec+3,	yyvstop+511,
yycrank+-1436,	yysvec+3,	yyvstop+513,
yycrank+-1442,	yysvec+3,	yyvstop+515,
yycrank+-1444,	yysvec+3,	yyvstop+517,
yycrank+-1455,	yysvec+3,	yyvstop+520,
yycrank+-1460,	yysvec+3,	yyvstop+523,
yycrank+-1462,	yysvec+3,	yyvstop+525,
yycrank+-1472,	yysvec+3,	yyvstop+528,
yycrank+-1474,	yysvec+3,	yyvstop+530,
yycrank+-1479,	yysvec+3,	yyvstop+532,
yycrank+-1488,	yysvec+3,	yyvstop+534,
yycrank+-1481,	yysvec+3,	yyvstop+536,
yycrank+-1493,	yysvec+3,	yyvstop+538,
yycrank+-1505,	yysvec+3,	yyvstop+540,
yycrank+-1500,	yysvec+3,	yyvstop+542,
yycrank+-1508,	yysvec+3,	yyvstop+544,
yycrank+-1512,	yysvec+3,	yyvstop+546,
yycrank+-1517,	yysvec+3,	yyvstop+548,
yycrank+-1519,	yysvec+3,	yyvstop+550,
yycrank+-1524,	yysvec+3,	yyvstop+552,
yycrank+-1532,	yysvec+3,	yyvstop+554,
yycrank+-1537,	yysvec+3,	yyvstop+556,
yycrank+-1544,	yysvec+3,	yyvstop+558,
yycrank+-1549,	yysvec+3,	yyvstop+560,
yycrank+-1551,	yysvec+3,	yyvstop+562,
yycrank+-1556,	yysvec+3,	yyvstop+564,
yycrank+-1561,	yysvec+3,	yyvstop+566,
yycrank+-1563,	yysvec+3,	yyvstop+569,
yycrank+-1568,	yysvec+3,	yyvstop+571,
yycrank+-1577,	yysvec+3,	yyvstop+573,
yycrank+-1581,	yysvec+3,	yyvstop+575,
yycrank+-1588,	yysvec+3,	yyvstop+577,
yycrank+-1593,	yysvec+3,	yyvstop+579,
yycrank+-1598,	yysvec+3,	yyvstop+581,
yycrank+-1601,	yysvec+3,	yyvstop+583,
yycrank+-1605,	yysvec+3,	yyvstop+585,
yycrank+-1612,	yysvec+3,	yyvstop+587,
yycrank+-1619,	yysvec+3,	yyvstop+589,
yycrank+-1614,	yysvec+3,	yyvstop+591,
yycrank+-1629,	yysvec+3,	yyvstop+593,
yycrank+-1632,	yysvec+3,	yyvstop+595,
yycrank+-1638,	yysvec+3,	yyvstop+597,
yycrank+-1640,	yysvec+3,	yyvstop+599,
yycrank+-1643,	yysvec+3,	yyvstop+601,
yycrank+-1656,	yysvec+3,	yyvstop+603,
yycrank+-1658,	yysvec+3,	yyvstop+605,
yycrank+-1664,	yysvec+3,	yyvstop+607,
yycrank+-1669,	yysvec+3,	yyvstop+609,
yycrank+-1672,	yysvec+3,	yyvstop+611,
yycrank+-1677,	yysvec+3,	yyvstop+613,
yycrank+-1682,	yysvec+3,	yyvstop+615,
yycrank+-1685,	yysvec+3,	yyvstop+617,
yycrank+-1690,	yysvec+3,	yyvstop+620,
yycrank+-1693,	yysvec+3,	yyvstop+622,
yycrank+-1696,	yysvec+3,	yyvstop+624,
yycrank+-1709,	yysvec+3,	yyvstop+626,
yycrank+-1717,	yysvec+3,	yyvstop+628,
yycrank+-1720,	yysvec+3,	yyvstop+630,
yycrank+-1722,	yysvec+3,	yyvstop+632,
yycrank+-1724,	yysvec+3,	yyvstop+634,
yycrank+-1726,	yysvec+3,	yyvstop+637,
yycrank+-1741,	yysvec+3,	yyvstop+639,
yycrank+-1750,	yysvec+3,	yyvstop+641,
yycrank+-1752,	yysvec+3,	yyvstop+643,
yycrank+-1754,	yysvec+3,	yyvstop+645,
yycrank+-1756,	yysvec+3,	yyvstop+647,
yycrank+-1768,	yysvec+3,	yyvstop+649,
yycrank+-1770,	yysvec+3,	yyvstop+651,
yycrank+-1788,	yysvec+3,	yyvstop+653,
yycrank+-1794,	yysvec+3,	yyvstop+655,
yycrank+-1780,	yysvec+3,	yyvstop+657,
yycrank+-1796,	yysvec+3,	yyvstop+660,
yycrank+-1799,	yysvec+3,	yyvstop+662,
yycrank+-1805,	yysvec+3,	yyvstop+664,
yycrank+-1807,	yysvec+3,	yyvstop+666,
yycrank+-1812,	yysvec+3,	yyvstop+668,
yycrank+-1823,	yysvec+3,	yyvstop+671,
yycrank+-1814,	yysvec+3,	yyvstop+673,
yycrank+-1820,	yysvec+3,	yyvstop+675,
yycrank+-1831,	yysvec+3,	yyvstop+678,
yycrank+-1839,	yysvec+3,	yyvstop+680,
yycrank+-1841,	yysvec+3,	yyvstop+682,
yycrank+-1844,	yysvec+3,	yyvstop+684,
yycrank+-1850,	yysvec+3,	yyvstop+686,
yycrank+-1852,	yysvec+3,	yyvstop+688,
yycrank+-1857,	yysvec+3,	yyvstop+690,
yycrank+-1865,	yysvec+3,	yyvstop+692,
yycrank+-1870,	yysvec+3,	yyvstop+694,
yycrank+-1876,	yysvec+3,	yyvstop+696,
yycrank+-1881,	yysvec+3,	yyvstop+699,
yycrank+-1884,	yysvec+3,	yyvstop+701,
yycrank+-1891,	yysvec+3,	yyvstop+703,
yycrank+-1894,	yysvec+3,	yyvstop+705,
yycrank+-1896,	yysvec+3,	yyvstop+708,
yycrank+-1909,	yysvec+3,	yyvstop+711,
yycrank+-1921,	yysvec+3,	yyvstop+713,
yycrank+-1923,	yysvec+3,	yyvstop+715,
yycrank+-1925,	yysvec+3,	yyvstop+718,
yycrank+-1933,	yysvec+3,	yyvstop+720,
yycrank+-1935,	yysvec+3,	yyvstop+722,
yycrank+-1937,	yysvec+3,	yyvstop+725,
yycrank+-1939,	yysvec+3,	yyvstop+727,
yycrank+-1954,	yysvec+3,	yyvstop+729,
yycrank+-1963,	yysvec+3,	yyvstop+732,
yycrank+-1966,	yysvec+3,	yyvstop+735,
yycrank+-1968,	yysvec+3,	yyvstop+737,
yycrank+-1970,	yysvec+3,	yyvstop+739,
yycrank+-1972,	yysvec+3,	yyvstop+741,
yycrank+-1974,	yysvec+3,	yyvstop+743,
yycrank+-1978,	yysvec+3,	yyvstop+745,
yycrank+-1980,	yysvec+3,	yyvstop+747,
yycrank+-1983,	yysvec+3,	yyvstop+749,
yycrank+-1998,	yysvec+3,	yyvstop+751,
yycrank+-2007,	yysvec+3,	yyvstop+754,
yycrank+-2009,	yysvec+3,	yyvstop+756,
yycrank+-2011,	yysvec+3,	yyvstop+758,
yycrank+-2015,	yysvec+3,	yyvstop+761,
yycrank+-2018,	yysvec+3,	yyvstop+763,
yycrank+-2023,	yysvec+3,	yyvstop+765,
yycrank+-2036,	yysvec+3,	yyvstop+767,
yycrank+-2025,	yysvec+3,	yyvstop+769,
yycrank+-2043,	yysvec+3,	yyvstop+771,
yycrank+-2054,	yysvec+3,	yyvstop+774,
yycrank+-2056,	yysvec+3,	yyvstop+777,
yycrank+-2063,	yysvec+3,	yyvstop+779,
yycrank+-2070,	yysvec+3,	yyvstop+781,
yycrank+-2080,	yysvec+3,	yyvstop+783,
yycrank+-2084,	yysvec+3,	yyvstop+785,
yycrank+-2087,	yysvec+3,	yyvstop+788,
yycrank+-2089,	yysvec+3,	yyvstop+790,
yycrank+-2094,	yysvec+3,	yyvstop+792,
yycrank+-2098,	yysvec+3,	yyvstop+795,
yycrank+-2100,	yysvec+3,	yyvstop+797,
yycrank+-2108,	yysvec+3,	yyvstop+799,
yycrank+-2118,	yysvec+3,	yyvstop+802,
yycrank+-2127,	yysvec+3,	yyvstop+805,
yycrank+-2129,	yysvec+3,	yyvstop+808,
yycrank+-2133,	yysvec+3,	yyvstop+811,
yycrank+-2135,	yysvec+3,	yyvstop+813,
yycrank+-2137,	yysvec+3,	yyvstop+815,
yycrank+-2142,	yysvec+3,	yyvstop+818,
yycrank+-2144,	yysvec+3,	yyvstop+821,
yycrank+-2153,	yysvec+3,	yyvstop+823,
yycrank+-2162,	yysvec+3,	yyvstop+825,
yycrank+-2169,	yysvec+3,	yyvstop+828,
yycrank+-2171,	yysvec+3,	yyvstop+830,
yycrank+-2173,	yysvec+3,	yyvstop+832,
yycrank+-2177,	yysvec+3,	yyvstop+834,
yycrank+-2179,	yysvec+3,	yyvstop+837,
yycrank+-2183,	yysvec+3,	yyvstop+839,
yycrank+-2197,	yysvec+3,	yyvstop+841,
yycrank+-2204,	yysvec+3,	yyvstop+844,
yycrank+-2207,	yysvec+3,	yyvstop+847,
yycrank+-2209,	yysvec+3,	yyvstop+849,
yycrank+-2211,	yysvec+3,	yyvstop+852,
yycrank+-2214,	yysvec+3,	yyvstop+854,
yycrank+-2216,	yysvec+3,	yyvstop+857,
yycrank+-2221,	yysvec+3,	yyvstop+859,
yycrank+-2223,	yysvec+3,	yyvstop+862,
yycrank+-2228,	yysvec+3,	yyvstop+864,
yycrank+-2240,	yysvec+3,	yyvstop+867,
yycrank+-2242,	yysvec+3,	yyvstop+869,
yycrank+-2252,	yysvec+3,	yyvstop+871,
yycrank+-2254,	yysvec+3,	yyvstop+873,
yycrank+-2256,	yysvec+3,	yyvstop+875,
yycrank+-2258,	yysvec+3,	yyvstop+878,
yycrank+-2266,	yysvec+3,	yyvstop+881,
yycrank+-2268,	yysvec+3,	yyvstop+884,
yycrank+-2282,	yysvec+3,	yyvstop+886,
yycrank+-2284,	yysvec+3,	yyvstop+889,
yycrank+-2286,	yysvec+3,	yyvstop+892,
yycrank+-2292,	yysvec+3,	yyvstop+894,
yycrank+-2294,	yysvec+3,	yyvstop+897,
yycrank+-2296,	yysvec+3,	yyvstop+899,
yycrank+-2300,	yysvec+3,	yyvstop+901,
yycrank+-2302,	yysvec+3,	yyvstop+904,
yycrank+-2310,	yysvec+3,	yyvstop+907,
yycrank+-2313,	yysvec+3,	yyvstop+909,
yycrank+-2320,	yysvec+3,	yyvstop+912,
yycrank+-2327,	yysvec+3,	yyvstop+914,
yycrank+-2334,	yysvec+3,	yyvstop+916,
yycrank+-2337,	yysvec+3,	yyvstop+919,
0,	0,	0};
struct yywork *yytop = yycrank+2427;
struct yysvf *yybgin = yysvec+1;
char yymatch[] = {
  0,   1,   1,   1,   1,   1,   1,   1, 
  1,   9,  10,   1,   1,   1,   1,   1, 
  1,   1,   1,   1,   1,   1,   1,   1, 
  1,   1,   1,   1,   1,   1,   1,   1, 
  9,   1,  34,   1,   1,   1,   1,   1, 
  1,   1,   1,   1,   1,   1,   1,   1, 
 48,  48,  48,  48,  48,  48,  48,  48, 
 48,  48,   1,   1,   1,   1,   1,   1, 
  1,  65,  66,  67,  68,  69,  70,   1, 
  1,  73,  74,   1,  76,   1,  78,  79, 
 80,   1,  82,  83,  84,   1,   1,   1, 
 88,   1,   1,   1,   1,   1,   1,   1, 
  1,  65,  66,  67,  68,  69,  70,   1, 
  1,  73,  74,   1,  76,   1,  78,  79, 
 80,   1,  82,  83,  84,   1,   1,   1, 
 88,   1,   1,   1,   1,   1,   1,   1, 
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
0,0,0,0,0,0,0,0,
0,0,0,0,0,0,0,0,
0,0,0,0,0,0,0,0,
0,0,0,0,0,0,0,0,
0,0,0,0,0,0,0,0,
0,0,0,0,0,0,0,0,
0,0,0,0,0,0,0,0,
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
