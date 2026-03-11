
# line 17 "gram.y"
#include "tree.h"
#include "allocation.h"
#include "match.h"
#include "print.h"
#include "yylex.h"
# define NUMBER 257
# define IDENT 258
# define STRING 259
# define COMMENT 260
# define TYPE 261
# define STORAGE 262
# define UNIONSTRUCT 263
# define SINGLEQUOTE 264
# define EQ 265
# define LE 266
# define GE 267
# define NE 268
# define ASGPLUS 269
# define ASGMINUS 270
# define ASGTIMES 271
# define ASGDIV 272
# define OROR 273
# define ANDAND 274
# define ASGAND 275
# define ASGOR 276
# define ASGXOR 277
# define ASGMOD 278
# define ASGSHLEFT 279
# define SHLEFT 280
# define ASGSHRIGHT 281
# define SHRIGHT 282
# define ARROW 283
# define PLUSPLUS 284
# define MINUSMINUS 285
# define SIZEOF 286
# define ELSE 287
# define IF 288
# define WHILE 289
# define DO 290
# define FOR 291
# define SWITCH 292
# define CASE 293
# define DEFAULT 294
# define BREAK 295
# define CONTINUE 296
# define RETURN 297
# define GOTO 298
# define ENUM 299
# define REPLACE 300
# define WITH 301
# define PREFIX 302
# define DEFPREFIX 303
# define CAST 304
# define PROCEDURE 305
# define ARGLIST 306
# define PROCSET 307
# define REPLACEAFTER 308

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
yytabelem yyexca[] ={
-1, 1,
	0, -1,
	-2, 137,
-1, 17,
	44, 101,
	59, 101,
	-2, 81,
-1, 76,
	125, 114,
	-2, 0,
-1, 172,
	125, 115,
	-2, 0,
-1, 240,
	125, 114,
	-2, 0,
	};
# define YYNPROD 149
# define YYLAST 969
yytabelem yyact[]={

    44,   173,    15,    14,    12,   187,    74,   179,    24,   268,
   298,    97,   226,    89,   241,    15,   238,   101,    20,   286,
    21,   168,   267,   192,   191,    17,   189,    97,   230,   164,
   147,    82,   171,   101,    91,    15,    14,    12,   157,    76,
    13,    93,    69,    70,   294,   272,    60,    58,   134,   135,
   136,   137,   138,   139,   140,   141,    50,   146,     4,   270,
    50,   153,   102,    55,   247,    52,   158,    55,   161,    53,
    56,   232,    49,    13,     9,   155,   170,     7,   102,   150,
   159,     5,    10,   303,   260,     3,    42,   237,   183,   307,
   304,   300,   151,    68,   186,   158,   275,   180,   158,   253,
    62,   249,   156,   185,   194,   195,   196,   197,   198,   199,
   200,   201,   202,   203,   204,   205,   206,   207,   208,   209,
   210,   211,   212,   213,   214,   215,   216,   217,   218,   219,
   220,   221,   222,   239,   103,   104,    20,    97,    21,   109,
   107,   236,   108,   101,   110,    15,    14,    12,   184,    51,
    26,    96,   148,    51,   244,    78,   153,   114,   115,   113,
   132,    88,    87,   161,    15,    14,    12,    15,    14,    12,
   103,   104,    65,    97,   248,   109,   107,   133,   108,   101,
   110,    61,    59,    13,   255,    75,    18,   243,   102,   256,
   277,   106,    65,   114,   115,   113,   132,   188,   264,   302,
   190,   160,    13,    64,   240,    13,   103,   104,   261,    97,
    65,   109,   107,    67,   108,   101,   110,   182,   264,   288,
    92,   105,    86,    66,   102,   264,   263,   106,   245,   114,
   115,   113,   132,   174,   153,   276,    19,   158,   262,   273,
   266,    65,   166,    66,   231,   278,   264,   258,   234,   265,
   227,   233,   280,   281,   100,   246,   284,   105,   167,   285,
   102,    66,   287,   106,   289,   229,   176,   283,   279,   265,
   100,    98,    99,   274,   161,   271,   265,   290,   296,   291,
    45,    73,    46,    43,    45,    38,    46,    71,   308,   289,
   293,   295,    66,   105,    50,   301,   299,   265,   243,    52,
   305,    55,   252,    53,    56,   292,    49,   259,   257,    54,
   309,    47,    48,    54,   306,    27,    28,    29,    30,    31,
    32,    33,    34,    35,    36,    37,   269,     9,   254,    40,
    41,   251,   250,   235,   103,    10,   228,    97,    95,   109,
   107,   169,   108,   101,   110,    94,    84,    83,    81,    80,
    57,    23,     1,    39,    19,     6,     2,   242,   152,   163,
   172,   143,   116,   117,   118,   119,   128,   129,   130,   131,
   120,   121,   122,   123,   124,   125,   126,   111,   127,   112,
   100,    98,    99,   149,    16,   297,   154,    51,   102,   175,
    22,    77,     0,     0,     0,     0,     0,     0,   116,   117,
   118,   119,   128,   129,   130,   131,   120,   121,   122,   123,
   124,   125,   126,   111,   127,   112,   100,    98,    99,   103,
     0,     0,    97,     0,   109,     0,     0,     0,   101,   110,
     0,    25,     0,     0,   116,   117,   118,   119,   128,   129,
   130,   131,   120,   121,   122,   123,   124,   125,   126,   111,
   127,   112,   100,    98,    99,    72,     0,     0,     0,    11,
     0,     0,     0,     0,    85,     0,     0,     0,    90,     0,
     0,   103,   104,   102,    97,    63,   109,   107,     0,   108,
   101,   110,     0,   103,     0,     0,    97,   145,   109,   107,
     0,   108,   101,   110,   114,     0,   113,   132,    90,     0,
     0,     0,     0,     0,     0,     0,   114,     0,   113,     0,
     0,     0,   177,   178,     0,    90,   181,     0,    45,    73,
    46,     0,    15,    14,    12,   102,     0,     0,   106,     0,
   103,   104,     0,    97,   193,   109,   107,   102,   108,   101,
   110,     0,     0,     0,     0,    47,    48,    54,     0,     0,
     0,     0,     0,   114,     0,   113,     0,     0,   105,     0,
    13,     0,     0,     0,   223,   224,     0,   103,   104,     0,
    97,     0,   109,   107,   145,   108,   101,   110,     0,     0,
   100,    98,    99,     0,   102,     0,     0,   106,   103,   104,
   114,    97,   113,   109,   107,     0,   108,   101,   110,   103,
     0,     0,    97,     0,   109,   107,     0,   108,   101,   110,
     0,   114,     0,   113,     0,     0,     0,   105,     0,     0,
     0,   102,     0,     0,   106,   103,   104,     0,    97,     0,
   109,   107,     0,   108,   101,   110,     0,     0,     0,     0,
     0,     0,   102,     0,     0,   106,     0,     0,   114,     0,
   113,     0,   103,   102,   105,    97,     0,   109,   107,     0,
   108,   101,   110,     0,    50,   100,    98,    99,     0,    52,
     0,    55,     0,    53,    56,   114,    49,   113,     8,   102,
     0,    50,     0,     0,   282,    90,    52,     0,    55,     0,
    53,    56,     0,    49,     0,     0,     0,    90,     0,   116,
   117,   118,   119,     0,     0,    79,   102,   120,   121,     0,
     0,     0,   117,   118,   111,    50,   112,   100,    98,    99,
    52,     0,   142,     0,    53,    56,   111,    49,   112,   100,
    98,    99,    90,     0,   144,     0,     0,     0,     0,     0,
     0,     0,     0,     0,     0,     0,     0,   165,     0,     0,
     0,     0,     0,     0,   162,     0,    79,    51,   116,   117,
   118,   119,     0,     0,     0,     0,     0,   121,     0,     0,
     0,     0,     0,   111,    51,   112,   100,    98,    99,     0,
     0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     0,     0,     0,     0,     0,   116,   117,   118,   119,     0,
     0,     0,     0,     0,     0,     0,     0,     0,    51,     0,
   111,     0,   112,   100,    98,    99,   116,   117,   118,   119,
     0,   225,     0,     0,     0,     0,     0,   165,     0,     0,
     0,   111,     0,   112,   100,    98,    99,     0,     0,     0,
     0,     0,   111,    79,   112,   100,    98,    99,     0,     0,
     0,     0,     0,   116,   117,   118,   119,     0,     0,     0,
     0,     0,     0,     0,     0,     0,     0,     0,   111,     0,
   112,   100,    98,    99,     0,     0,     0,     0,     0,     0,
   116,   117,   118,   119,     0,     0,     0,     0,    45,    73,
    46,     0,     0,     0,     0,   111,     0,   112,   100,    98,
    99,     0,     0,     0,     0,    45,    73,    46,     0,     0,
   165,     0,     0,     0,     0,    47,    48,    54,     0,     0,
     0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     0,     0,    47,    48,    54,     0,     0,     0,     0,    45,
    73,    46,     0,     0,     0,     0,     0,     0,     0,     0,
     0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     0,     0,     0,     0,     0,     0,    47,    48,    54 };
yytabelem yypact[]={

-10000000,  -226,-10000000,   -22,-10000000,   311,    27,   310,-10000000,-10000000,
-10000000,-10000000,   -76,   -77,  -259,  -246,   144,   152,-10000000,-10000000,
   -22,   -22,   243,   648,  -295,   126,  -259,   309,   308,    27,
   307,   306,   648,   164,   103,   102,   648,  -224,   162,    27,
   305,   298,-10000000,    92,   133,-10000000,-10000000,   648,   648,   648,
   648,   648,   648,   648,   682,   261,   648,  -228,-10000000,   -44,
   648,   -48,-10000000,-10000000,-10000000,   648,   648,   631,   -94,   201,
   170,   -22,   300,-10000000,    27,-10000000,    27,  -259,-10000000,   -22,
   648,   648,  -282,   648,   648,   159,    27,-10000000,-10000000,    89,
-10000000,    44,    27,  -296,   648,  -232,-10000000,   648,-10000000,-10000000,
  -234,  -235,   648,   648,   648,   648,   648,   648,   648,   648,
   648,   648,   648,   648,   648,   648,   648,   648,   648,   648,
   648,   648,   648,   648,   648,   648,   648,   648,   648,   648,
   648,   648,   648,   648,   -29,   -29,   382,   -29,   -29,   615,
   -13,   -29,   261,-10000000,   208,   295,   382,   221,   -97,-10000000,
-10000000,   -54,   207,   169,-10000000,   648,   292,-10000000,    97,    -6,
-10000000,   169,   631,-10000000,  -259,    96,-10000000,-10000000,   152,  -259,
-10000000,   -61,    27,-10000000,-10000000,    42,-10000000,   291,   290,   262,
    40,   287,    27,-10000000,-10000000,-10000000,-10000000,    27,   267,   203,
   266,-10000000,-10000000,    -9,   -13,   615,   551,   588,   382,   382,
   -13,   -13,   297,   297,   562,   562,   169,   446,   562,   562,
   446,   493,   530,   169,   169,   169,   169,   169,   169,   169,
   169,   169,   169,   150,-10000000,   208,   185,   208,-10000000,  -236,
-10000000,  -116,-10000000,   648,   -66,-10000000,   648,-10000000,   -80,   195,
    27,    37,   191,   132,   648,-10000000,   -22,-10000000,-10000000,-10000000,
    27,    27,   648,   648,    27,-10000000,-10000000,    27,  -239,-10000000,
-10000000,   648,   178,   648,   208,   648,   206,   264,-10000000,-10000000,
-10000000,-10000000,-10000000,   631,   -81,-10000000,    96,   648,   169,   170,
  -277,-10000000,   255,    32,-10000000,-10000000,   254,   434,    23,   -29,
   158,   -10,    31,-10000000,-10000000,-10000000,   169,-10000000,    27,-10000000,
   648,    30,-10000000,-10000000,-10000000,-10000000,   247,-10000000,    27,-10000000 };
yytabelem yypgo[]={

     0,    12,    58,   431,   155,   391,    21,     0,   390,   186,
   389,   386,   133,    16,   102,    38,   385,   384,    39,    13,
   383,   361,     1,   360,    32,   359,   358,    92,    93,   357,
    14,   459,   678,   356,    85,   353,   352 };
yytabelem yyr1[]={

     0,    36,    36,     7,     7,     7,     7,     7,     7,     7,
     7,     7,     7,     7,     7,     7,     7,     7,     7,     7,
     7,     7,     7,     7,     7,     7,     7,     7,     7,     7,
     7,     7,     7,     7,     7,     7,     7,     7,     7,     7,
     7,     7,     7,     7,     7,     7,     7,     7,     7,     7,
     7,     7,     7,    21,    21,     3,     3,    15,    15,    14,
    14,    32,    32,    32,    32,    32,    32,    31,    31,     1,
     1,     1,     1,    20,    20,    11,    11,    27,    27,    26,
    26,    28,    28,    25,    30,    30,    29,    29,    29,     6,
     6,     6,     6,     6,    19,    19,     4,    10,    10,     9,
     9,     8,     8,    12,    12,    12,    13,    13,     5,     5,
    18,    18,    23,    23,    24,    24,    16,    16,    22,    22,
    22,    22,    22,    22,    22,    22,    22,    22,    22,    22,
    22,    22,    22,    22,    22,    22,    22,    34,    34,    17,
    17,    33,    33,    33,    33,    33,    35,    35,     2 };
yytabelem yyr2[]={

     0,     0,     5,     2,     2,     2,     9,     5,     5,     5,
     5,     5,     5,     5,     5,     5,     5,    11,     5,     5,
     7,     7,     9,     7,     7,     7,     7,     7,     7,     7,
     7,     7,     7,     7,     7,     7,     7,     7,     7,     7,
     7,     7,     7,     7,     7,     7,     7,     7,     7,     7,
     7,     7,    11,     9,     5,     3,     7,     2,     7,     1,
     2,     2,     9,     7,     9,     7,     5,     2,     5,     1,
     9,     5,     9,     1,     7,     1,     7,     2,     7,     1,
     2,     1,     5,     7,     2,     7,     2,     7,     5,     2,
     7,     5,     9,     9,     1,     2,     7,     1,     2,     2,
     7,     2,     7,     1,     2,     7,     2,     7,     2,     5,
     1,     2,     2,     5,     1,     2,     1,     5,     4,     9,
    13,    11,    13,    19,    11,     9,     7,     5,     5,     7,
     7,     7,     9,    11,    15,     3,     5,     1,     2,     1,
     2,     7,     2,    11,     9,    15,     3,     3,    15 };
yytabelem yychk[]={

-10000000,   -36,   -33,   -34,    -2,   307,   -35,   303,   -32,   300,
   308,   -31,   263,   299,   262,   261,   -17,    -6,    -9,   258,
    40,    42,    -8,    40,   -22,    -3,   123,   288,   289,   290,
   291,   292,   293,   294,   295,   296,   297,   298,   258,   -35,
   302,   303,    59,   256,    -7,   257,   259,   284,   285,    45,
    33,   126,    38,    42,   286,    40,    43,    40,   123,   258,
   123,   258,   -34,   -31,    59,    40,    91,    61,   -28,    -6,
    -6,    44,    -3,   258,   301,    59,   -18,    -5,    -4,   -32,
    40,    40,   -22,    40,    40,    -3,    58,    59,    59,   -19,
    -3,   258,    58,   -22,    40,    40,    59,    40,   284,   285,
   283,    46,    91,    37,    38,   124,    94,    43,    45,    42,
    47,   280,   282,    62,    60,    61,   265,   266,   267,   268,
   273,   274,   275,   276,   277,   278,   279,   281,   269,   270,
   271,   272,    63,    44,    -7,    -7,    -7,    -7,    -7,    -7,
    -7,    -7,    40,   -21,   -32,    -3,    -7,   258,   -28,   -20,
   123,   -27,   -26,    -7,   -11,   123,   -14,   -15,    -7,   -19,
   -12,    -7,   123,   -25,   123,   -32,    41,    -9,    -6,    41,
   -22,   -24,   -23,   -22,    -4,   -10,    -9,    -3,    -3,   289,
   -19,    -3,    58,   -22,    59,    59,   -22,   301,   -14,   258,
   -14,   258,   258,    -3,    -7,    -7,    -7,    -7,    -7,    -7,
    -7,    -7,    -7,    -7,    -7,    -7,    -7,    -7,    -7,    -7,
    -7,    -7,    -7,    -7,    -7,    -7,    -7,    -7,    -7,    -7,
    -7,    -7,    -7,    -3,    -3,   -32,    -1,    42,    41,    44,
   125,   -28,   125,    44,   -27,    41,    44,    93,   -13,   -12,
   -18,   -30,   -29,    -6,    58,    -2,   -34,   125,   -22,    59,
    41,    41,    40,    59,    41,   -22,   -22,    41,    44,    41,
    93,    58,    -1,    41,    40,    91,    -1,   258,   125,   -27,
   125,   -15,   125,    44,   -24,    59,    44,    58,    -7,    -6,
   -22,   -22,    -3,   -19,   -22,   -22,   258,    -7,    41,    -7,
    -1,   -19,    41,   -13,   125,   -30,    -7,   -16,   287,    41,
    59,    41,    41,    93,    59,   -22,   -19,    59,    41,   -22 };
yytabelem yydef[]={

     1,    -2,     2,   139,   142,     0,     0,     0,   138,   146,
   147,    61,     0,     0,   137,    67,     0,    -2,   140,    89,
     0,     0,    99,     0,     0,     0,   110,     0,     0,     0,
     0,     0,     0,     0,     0,     0,    94,     0,     3,     0,
     0,     0,   135,     0,    55,     4,     5,     0,     0,     0,
     0,     0,     0,     0,     0,     0,     0,     0,    81,    73,
    79,    75,    66,    68,   141,    59,    94,   103,     0,     0,
    91,     0,     0,     3,     0,   118,    -2,   111,   108,    97,
     0,     0,     0,    94,     0,     0,     0,   127,   128,     0,
    95,     0,     0,     0,    59,     0,   136,    59,     8,    10,
     0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     0,     0,     0,     0,     7,     9,    11,    12,    13,    14,
    15,    16,     0,    18,    69,     0,    19,     0,     0,    63,
    81,     0,    77,    80,    65,    79,     0,    60,    57,     0,
   102,   104,   103,    82,   110,     0,    90,   100,   101,   137,
   144,     0,    -2,   112,   109,     0,    98,     0,     0,     0,
     0,     0,     0,   126,   129,   130,   131,     0,     0,     0,
     0,    20,    21,     0,    23,    24,    25,    26,    27,    28,
    29,    30,    31,    32,    33,    34,    35,    36,    37,    38,
    39,    40,    41,    42,    43,    44,    45,    46,    47,    48,
    49,    50,    51,     0,    56,    69,     0,    69,    54,     0,
    62,     0,    64,    79,     0,    92,     0,    93,     0,   106,
    -2,     0,    84,    86,     0,   143,     0,   119,   113,    96,
     0,     0,     0,    94,     0,   125,   132,     0,     0,     6,
    22,     0,     0,     0,    69,    94,    71,     0,    74,    78,
    76,    58,   105,   103,     0,    83,     0,     0,    88,    81,
   116,   121,     0,     0,   124,   133,     0,    52,    17,    53,
     0,     0,     0,   107,   148,    85,    87,   120,     0,   122,
    94,     0,    70,    72,   145,   117,     0,   134,     0,   123 };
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
	"NUMBER",	257,
	"IDENT",	258,
	"STRING",	259,
	"COMMENT",	260,
	"TYPE",	261,
	"STORAGE",	262,
	"UNIONSTRUCT",	263,
	"SINGLEQUOTE",	264,
	"EQ",	265,
	"LE",	266,
	"GE",	267,
	"NE",	268,
	"ASGPLUS",	269,
	"ASGMINUS",	270,
	"ASGTIMES",	271,
	"ASGDIV",	272,
	"OROR",	273,
	"ANDAND",	274,
	"ASGAND",	275,
	"ASGOR",	276,
	"ASGXOR",	277,
	"ASGMOD",	278,
	"ASGSHLEFT",	279,
	"SHLEFT",	280,
	"ASGSHRIGHT",	281,
	"SHRIGHT",	282,
	"ARROW",	283,
	"PLUSPLUS",	284,
	"MINUSMINUS",	285,
	"SIZEOF",	286,
	"ELSE",	287,
	"IF",	288,
	"WHILE",	289,
	"DO",	290,
	"FOR",	291,
	"SWITCH",	292,
	"CASE",	293,
	"DEFAULT",	294,
	"BREAK",	295,
	"CONTINUE",	296,
	"RETURN",	297,
	"GOTO",	298,
	"ENUM",	299,
	"REPLACE",	300,
	"WITH",	301,
	"PREFIX",	302,
	"DEFPREFIX",	303,
	"CAST",	304,
	"PROCEDURE",	305,
	"ARGLIST",	306,
	"PROCSET",	307,
	"REPLACEAFTER",	308,
	",",	44,
	"=",	61,
	"?",	63,
	":",	58,
	"|",	124,
	"^",	94,
	"&",	38,
	"<",	60,
	">",	62,
	"+",	43,
	"-",	45,
	"*",	42,
	"/",	47,
	"",	37,
	"!",	33,
	"~",	126,
	".",	46,
	"[",	91,
	"(",	40,
	")",	41,
	"{",	123,
	";",	59,
	"-unknown-",	-1	/* ends search */
};

char * yyreds[] =
{
	"-no such reduction-",
	"program : /* empty */",
	"program : program external_definition",
	"e : IDENT",
	"e : NUMBER",
	"e : STRING",
	"e : e '(' funcargs ')'",
	"e : PLUSPLUS e",
	"e : e PLUSPLUS",
	"e : MINUSMINUS e",
	"e : e MINUSMINUS",
	"e : '-' e",
	"e : '!' e",
	"e : '~' e",
	"e : '&' e",
	"e : '*' e",
	"e : SIZEOF e",
	"e : SIZEOF '(' type_specifier abstract_declarator ')'",
	"e : '(' paren_follow",
	"e : '+' e",
	"e : e ARROW IDENT",
	"e : e '.' IDENT",
	"e : e '[' cme ']'",
	"e : e '' e",
	"e : e '&' e",
	"e : e '|' e",
	"e : e '^' e",
	"e : e '+' e",
	"e : e '-' e",
	"e : e '*' e",
	"e : e '/' e",
	"e : e SHLEFT e",
	"e : e SHRIGHT e",
	"e : e '>' e",
	"e : e '<' e",
	"e : e '=' e",
	"e : e EQ e",
	"e : e LE e",
	"e : e GE e",
	"e : e NE e",
	"e : e OROR e",
	"e : e ANDAND e",
	"e : e ASGAND e",
	"e : e ASGOR e",
	"e : e ASGXOR e",
	"e : e ASGMOD e",
	"e : e ASGSHLEFT e",
	"e : e ASGSHRIGHT e",
	"e : e ASGPLUS e",
	"e : e ASGMINUS e",
	"e : e ASGTIMES e",
	"e : e ASGDIV e",
	"e : e '?' cme ':' e",
	"paren_follow : type_specifier abstract_declarator ')' e",
	"paren_follow : cme ')'",
	"cme : e",
	"cme : e ',' cme",
	"funcarglist : e",
	"funcarglist : e ',' funcarglist",
	"funcargs : /* empty */",
	"funcargs : funcarglist",
	"type_specifier : type_list",
	"type_specifier : UNIONSTRUCT '{' struct_decl_list '}'",
	"type_specifier : UNIONSTRUCT IDENT optstruct_decl_list",
	"type_specifier : ENUM '{' enum_decl_list '}'",
	"type_specifier : ENUM IDENT optenum_decl_list",
	"type_specifier : STORAGE opt_type",
	"type_list : TYPE",
	"type_list : TYPE type_list",
	"abstract_declarator : /* empty */",
	"abstract_declarator : abstract_declarator '(' abstract_declarator ')'",
	"abstract_declarator : '*' abstract_declarator",
	"abstract_declarator : abstract_declarator '[' opte ']'",
	"optstruct_decl_list : /* empty */",
	"optstruct_decl_list : '{' struct_decl_list '}'",
	"optenum_decl_list : /* empty */",
	"optenum_decl_list : '{' enum_decl_list '}'",
	"enum_decl_list : enumerator",
	"enum_decl_list : enumerator ',' enum_decl_list",
	"enumerator : /* empty */",
	"enumerator : e",
	"struct_decl_list : /* empty */",
	"struct_decl_list : struct_decl_list struct_decl",
	"struct_decl : type_specifier struct_declarator_list ';'",
	"struct_declarator_list : struct_declarator",
	"struct_declarator_list : struct_declarator ',' struct_declarator_list",
	"struct_declarator : declarator",
	"struct_declarator : declarator ':' e",
	"struct_declarator : ':' e",
	"declarator : IDENT",
	"declarator : '(' declarator ')'",
	"declarator : '*' declarator",
	"declarator : declarator '(' funcargs ')'",
	"declarator : declarator '[' opte ']'",
	"opte : /* empty */",
	"opte : cme",
	"declaration : type_specifier init_declarator_list_opt ';'",
	"init_declarator_list_opt : /* empty */",
	"init_declarator_list_opt : init_declarator_list",
	"init_declarator_list : init_declarator",
	"init_declarator_list : init_declarator ',' init_declarator_list",
	"init_declarator : declarator",
	"init_declarator : declarator '=' initializer",
	"initializer : /* empty */",
	"initializer : e",
	"initializer : '{' initializer_list '}'",
	"initializer_list : initializer",
	"initializer_list : initializer ',' initializer_list",
	"declaration_list : declaration",
	"declaration_list : declaration_list declaration",
	"opt_declaration_list : /* empty */",
	"opt_declaration_list : declaration_list",
	"statement_list : statement",
	"statement_list : statement_list statement",
	"opt_statement_list : /* empty */",
	"opt_statement_list : statement_list",
	"optelse : /* empty */",
	"optelse : ELSE statement",
	"statement : cme ';'",
	"statement : '{' opt_declaration_list opt_statement_list '}'",
	"statement : IF '(' cme ')' statement optelse",
	"statement : WHILE '(' cme ')' statement",
	"statement : DO statement WHILE '(' cme ')'",
	"statement : FOR '(' opte ';' opte ';' opte ')' statement",
	"statement : SWITCH '(' cme ')' statement",
	"statement : CASE cme ':' statement",
	"statement : DEFAULT ':' statement",
	"statement : BREAK ';'",
	"statement : CONTINUE ';'",
	"statement : RETURN opte ';'",
	"statement : GOTO IDENT ';'",
	"statement : IDENT ':' statement",
	"statement : replace_key statement WITH statement",
	"statement : PREFIX '(' funcargs ')' statement",
	"statement : DEFPREFIX '(' IDENT ',' IDENT ')' ';'",
	"statement : ';'",
	"statement : error ';'",
	"opt_type : /* empty */",
	"opt_type : type_specifier",
	"opt_init_declarator_list : /* empty */",
	"opt_init_declarator_list : init_declarator_list",
	"external_definition : opt_type opt_init_declarator_list ';'",
	"external_definition : procdecl",
	"external_definition : PROCSET '(' cme ')' procdecl",
	"external_definition : replace_key statement WITH statement",
	"external_definition : DEFPREFIX '(' IDENT ',' IDENT ')' ';'",
	"replace_key : REPLACE",
	"replace_key : REPLACEAFTER",
	"procdecl : opt_type declarator struct_decl_list '{' opt_declaration_list opt_statement_list '}'",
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
		
case 2:
# line 60 "gram.y"
{ if (yypvt[-0].node && !errcnt)
				    PrintExtern(yypvt[-0].node);
				  resetstorage(); } break;
case 6:
# line 67 "gram.y"
{ yyval.node = newbin('(', yypvt[-3].node, yypvt[-1].node, yypvt[-2].lineno); } break;
case 7:
# line 68 "gram.y"
{ yyval.node = newbin(PLUSPLUS, 0, yypvt[-0].node, yypvt[-1].lineno); } break;
case 8:
# line 69 "gram.y"
{ yyval.node = newbin(PLUSPLUS, yypvt[-1].node, 0, yypvt[-0].lineno); } break;
case 9:
# line 70 "gram.y"
{ yyval.node = newbin(MINUSMINUS, 0, yypvt[-0].node, yypvt[-1].lineno); } break;
case 10:
# line 71 "gram.y"
{ yyval.node = newbin(MINUSMINUS, yypvt[-1].node, 0, yypvt[-0].lineno); } break;
case 11:
# line 72 "gram.y"
{ yyval.node = newbin('-', 0, yypvt[-0].node, yypvt[-1].lineno); } break;
case 12:
# line 73 "gram.y"
{ yyval.node = newbin('!', 0, yypvt[-0].node, yypvt[-1].lineno); } break;
case 13:
# line 74 "gram.y"
{ yyval.node = newbin('~', 0, yypvt[-0].node, yypvt[-1].lineno); } break;
case 14:
# line 75 "gram.y"
{ yyval.node = newbin('&', 0, yypvt[-0].node, yypvt[-1].lineno); } break;
case 15:
# line 76 "gram.y"
{ yyval.node = newbin('I', 0, yypvt[-0].node, yypvt[-1].lineno); } break;
case 16:
# line 77 "gram.y"
{ yyval.node = newbin(SIZEOF, 0, yypvt[-0].node, yypvt[-1].lineno); } break;
case 17:
# line 79 "gram.y"
{ yyval.node = newbin(SIZEOF, 0, newbin(DECLARE, yypvt[-2].node, yypvt[-1].node, yypvt[-4].lineno), yypvt[-4].lineno); } break;
case 18:
# line 80 "gram.y"
{ yyval.node = yypvt[-0].node; } break;
case 19:
# line 81 "gram.y"
{ yyval.node = yypvt[-0].node; } break;
case 20:
# line 82 "gram.y"
{ yyval.node = newbin(ARROW, yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 21:
# line 83 "gram.y"
{ yyval.node = newbin('.', yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 22:
# line 84 "gram.y"
{ yyval.node = newbin('[', yypvt[-3].node, yypvt[-1].node, yypvt[-2].lineno); } break;
case 23:
# line 85 "gram.y"
{ yyval.node = newbin('%', yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 24:
# line 86 "gram.y"
{ yyval.node = newbin('&', yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 25:
# line 87 "gram.y"
{ yyval.node = newbin('|', yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 26:
# line 88 "gram.y"
{ yyval.node = newbin('^', yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 27:
# line 89 "gram.y"
{ yyval.node = newbin('+', yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 28:
# line 90 "gram.y"
{ yyval.node = newbin('-', yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 29:
# line 91 "gram.y"
{ yyval.node = newbin('*', yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 30:
# line 92 "gram.y"
{ yyval.node = newbin('/', yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 31:
# line 93 "gram.y"
{ yyval.node = newbin(SHLEFT, yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 32:
# line 94 "gram.y"
{ yyval.node = newbin(SHRIGHT, yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 33:
# line 95 "gram.y"
{ yyval.node = newbin('>', yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 34:
# line 96 "gram.y"
{ yyval.node = newbin('<', yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 35:
# line 97 "gram.y"
{ yyval.node = newbin('=', yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 36:
# line 98 "gram.y"
{ yyval.node = newbin(EQ, yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 37:
# line 99 "gram.y"
{ yyval.node = newbin(LE, yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 38:
# line 100 "gram.y"
{ yyval.node = newbin(GE, yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 39:
# line 101 "gram.y"
{ yyval.node = newbin(NE, yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 40:
# line 102 "gram.y"
{ yyval.node = newbin(OROR, yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 41:
# line 103 "gram.y"
{ yyval.node = newbin(ANDAND, yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 42:
# line 104 "gram.y"
{ yyval.node = newbin(ASGAND, yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 43:
# line 105 "gram.y"
{ yyval.node = newbin(ASGOR, yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 44:
# line 106 "gram.y"
{ yyval.node = newbin(ASGXOR, yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 45:
# line 107 "gram.y"
{ yyval.node = newbin(ASGMOD, yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 46:
# line 108 "gram.y"
{ yyval.node = newbin(ASGSHLEFT, yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 47:
# line 109 "gram.y"
{ yyval.node = newbin(ASGSHRIGHT, yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 48:
# line 110 "gram.y"
{ yyval.node = newbin(ASGPLUS, yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 49:
# line 111 "gram.y"
{ yyval.node = newbin(ASGMINUS, yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 50:
# line 112 "gram.y"
{ yyval.node = newbin(ASGTIMES, yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 51:
# line 113 "gram.y"
{ yyval.node = newbin(ASGDIV, yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 52:
# line 114 "gram.y"
{ yyval.node = newbin('?', yypvt[-4].node, newbin(':', yypvt[-2].node, yypvt[-0].node, yypvt[-3].lineno), yypvt[-3].lineno); } break;
case 53:
# line 116 "gram.y"
{ yyval.node = newbin(CAST, newbin(DECLARE, yypvt[-3].node, yypvt[-2].node, yypvt[-1].lineno), yypvt[-0].node, yypvt[-1].lineno); } break;
case 54:
# line 117 "gram.y"
{ yyval.node = yypvt[-1].node; } break;
case 55:
# line 118 "gram.y"
{ yyval.node = yypvt[-0].node && yypvt[-0].node->type == ',' ? newbin(',', yypvt[-0].node, 0, yypvt[-0].node->line) : yypvt[-0].node; } break;
case 56:
# line 119 "gram.y"
{ yyval.node = newbin(',', yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 58:
# line 121 "gram.y"
{ yyval.node = newbin(ARGLIST, yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 59:
# line 122 "gram.y"
{ yyval.node = 0; } break;
case 62:
# line 126 "gram.y"
{ yyval.node = newbin(yypvt[-3].node->type, 0, yypvt[-1].node, yypvt[-2].lineno);
				  yyval.node->flags = yypvt[-3].node->flags; } break;
case 63:
# line 129 "gram.y"
{ yyval.node = newbin(yypvt[-2].node->type, yypvt[-1].node, yypvt[-0].node, yypvt[-0].node ? yypvt[-0].node->line : -1);
				  yyval.node->flags = yypvt[-2].node->flags; } break;
case 64:
# line 131 "gram.y"
{ yyval.node = newbin(ENUM, 0, yypvt[-1].node, yypvt[-2].lineno); } break;
case 65:
# line 133 "gram.y"
{ yyval.node = newbin(ENUM, yypvt[-1].node, yypvt[-0].node, yypvt[-2].lineno); } break;
case 66:
# line 134 "gram.y"
{ yyval.node = yypvt[-1].node == 0 ? yypvt[-0].node : yypvt[-0].node == 0 ? yypvt[-1].node
					: newbin(' ', yypvt[-1].node, yypvt[-0].node, -1); } break;
case 68:
# line 137 "gram.y"
{ yyval.node = newbin(' ', yypvt[-1].node, yypvt[-0].node, -1); } break;
case 69:
# line 138 "gram.y"
{ yyval.node = 0; } break;
case 70:
# line 140 "gram.y"
{ if (yypvt[-1].node == 0 || yypvt[-3].node != 0) yyval.node = newbin('(', yypvt[-3].node, yypvt[-1].node, yypvt[-2].lineno);
				  else yyval.node = yypvt[-1].node; } break;
case 71:
# line 142 "gram.y"
{ yyval.node = newbin('I', 0, yypvt[-0].node, yypvt[-1].lineno); } break;
case 72:
# line 143 "gram.y"
{ yyval.node = newbin('[', yypvt[-3].node, yypvt[-1].node, yypvt[-2].lineno); } break;
case 73:
# line 144 "gram.y"
{ yyval.node = 0; } break;
case 74:
# line 145 "gram.y"
{ yyval.node = yypvt[-1].node; } break;
case 75:
# line 146 "gram.y"
{ yyval.node = 0; } break;
case 76:
# line 147 "gram.y"
{ yyval.node = yypvt[-1].node; } break;
case 78:
# line 150 "gram.y"
{ yyval.node = yypvt[-2].node==0 ? yypvt[-0].node : yypvt[-0].node == 0 ? yypvt[-2].node : newbin(',', yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 79:
# line 151 "gram.y"
{ yyval.node = 0; } break;
case 81:
# line 154 "gram.y"
{ yyval.node = 0; } break;
case 82:
# line 155 "gram.y"
{ yyval.node = argappend(yypvt[-1].node, yypvt[-0].node, ';'); } break;
case 83:
# line 157 "gram.y"
{ yyval.node = newbin(DECLARE, yypvt[-2].node, yypvt[-1].node, yypvt[-0].lineno); } break;
case 85:
# line 159 "gram.y"
{ yyval.node = newbin(',', yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 87:
# line 162 "gram.y"
{ yyval.node = newbin(':', yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 88:
# line 163 "gram.y"
{ yyval.node = newbin(':', 0, yypvt[-0].node, yypvt[-1].lineno); } break;
case 90:
# line 165 "gram.y"
{ yyval.node = yypvt[-1].node; } break;
case 91:
# line 166 "gram.y"
{ yyval.node = newbin('I', 0, yypvt[-0].node, yypvt[-1].lineno); } break;
case 92:
# line 167 "gram.y"
{ yyval.node = newbin('(', yypvt[-3].node, yypvt[-1].node, yypvt[-2].lineno); } break;
case 93:
# line 168 "gram.y"
{ yyval.node = newbin('[', yypvt[-3].node, yypvt[-1].node, yypvt[-2].lineno); } break;
case 94:
# line 169 "gram.y"
{ yyval.node = 0; } break;
case 96:
# line 172 "gram.y"
{ yyval.node = newbin(DECLARE, yypvt[-2].node, yypvt[-1].node, yypvt[-0].lineno); } break;
case 97:
# line 173 "gram.y"
{ yyval.node = 0; } break;
case 100:
# line 178 "gram.y"
{ yyval.node = newbin(',', yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 102:
# line 180 "gram.y"
{ yyval.node = newbin('=', yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 103:
# line 181 "gram.y"
{ yyval.node = 0; } break;
case 105:
# line 183 "gram.y"
{ yyval.node = yypvt[-1].node; } break;
case 107:
# line 185 "gram.y"
{ yyval.node = newbin('{', yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 109:
# line 187 "gram.y"
{ yyval.node = argappend(yypvt[-1].node, yypvt[-0].node, ';'); } break;
case 110:
# line 188 "gram.y"
{ yyval.node = 0; } break;
case 113:
# line 192 "gram.y"
{ yyval.node = argappend(yypvt[-1].node, yypvt[-0].node, ';'); } break;
case 114:
# line 193 "gram.y"
{ yyval.node = 0; } break;
case 116:
# line 195 "gram.y"
{ yyval.node = 0; } break;
case 117:
# line 196 "gram.y"
{ yyval.node = yypvt[-0].node; } break;
case 119:
# line 199 "gram.y"
{ yyval.node = argappend(yypvt[-2].node, yypvt[-1].node, ';'); } break;
case 120:
# line 201 "gram.y"
{ yyval.node = newbin('?', yypvt[-3].node, newbin(':', yypvt[-1].node, yypvt[-0].node, yypvt[-4].lineno), yypvt[-4].lineno); } break;
case 121:
# line 203 "gram.y"
{ yyval.node = newbin(WHILE, yypvt[-2].node, yypvt[-0].node, yypvt[-3].lineno); } break;
case 122:
# line 205 "gram.y"
{ yyval.node = newbin(DO, yypvt[-1].node, yypvt[-4].node, yypvt[-5].lineno); } break;
case 123:
# line 207 "gram.y"
{ yyval.node = newbin(FOR, newbin(ARGLIST, yypvt[-6].node, yypvt[-4].node, yypvt[-7].lineno),
					      newbin(ARGLIST, yypvt[-2].node, yypvt[-0].node, yypvt[-7].lineno), yypvt[-7].lineno); } break;
case 124:
# line 210 "gram.y"
{ yyval.node = newbin(SWITCH, yypvt[-2].node, yypvt[-0].node, yypvt[-3].lineno); } break;
case 125:
# line 212 "gram.y"
{ yyval.node = newbin(CASE, yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 126:
# line 214 "gram.y"
{ yyval.node = newbin(DEFAULT, 0, yypvt[-0].node, yypvt[-1].lineno); } break;
case 127:
# line 215 "gram.y"
{ yyval.node = newbin(BREAK, 0, 0, yypvt[-0].lineno); } break;
case 128:
# line 216 "gram.y"
{ yyval.node = newbin(CONTINUE, 0, 0, yypvt[-0].lineno); } break;
case 129:
# line 217 "gram.y"
{ yyval.node = newbin(RETURN, 0, yypvt[-1].node, yypvt[-2].lineno); } break;
case 130:
# line 218 "gram.y"
{ yyval.node = newbin(GOTO, 0, yypvt[-1].node, yypvt[-2].lineno); } break;
case 131:
# line 220 "gram.y"
{ yyval.node = newbin('L', yypvt[-2].node, yypvt[-0].node, yypvt[-1].lineno); } break;
case 132:
# line 222 "gram.y"
{ yyval.node = 0; addrule(yypvt[-2].node, yypvt[-0].node, yypvt[-3].lineno);
				  protectstorage(); } break;
case 133:
# line 225 "gram.y"
{ yyval.node = newbin('(', yypvt[-4].node, argappend(yypvt[-2].node, yypvt[-0].node, ARGLIST), yypvt[-3].lineno); } break;
case 134:
# line 227 "gram.y"
{ yyval.node = 0; defprefix(yypvt[-4].node, yypvt[-2].node); } break;
case 135:
# line 228 "gram.y"
{ yyval.node = 0; } break;
case 136:
# line 229 "gram.y"
{ yyval.node = 0; } break;
case 137:
# line 230 "gram.y"
{ yyval.node = 0; } break;
case 139:
# line 232 "gram.y"
{ yyval.node = 0; } break;
case 141:
# line 235 "gram.y"
{ yyval.node = yypvt[-2].node || yypvt[-1].node ? newbin(DECLARE, yypvt[-2].node ? yypvt[-2].node : int_key, yypvt[-1].node, yypvt[-0].lineno) : 0; } break;
case 143:
# line 238 "gram.y"
{ yyval.node = newbin('(', procexpand_key, newbin(ARGLIST, yypvt[-2].node, yypvt[-0].node, yypvt[-3].lineno), yypvt[-3].lineno); } break;
case 144:
# line 240 "gram.y"
{ yyval.node = 0; addrule(yypvt[-2].node, yypvt[-0].node, yypvt[-3].lineno); } break;
case 145:
# line 242 "gram.y"
{ yyval.node = 0; defprefix(yypvt[-4].node, yypvt[-2].node); } break;
case 146:
# line 243 "gram.y"
{ yyval.lineno = 0; } break;
case 147:
# line 244 "gram.y"
{ yyval.lineno = 1; } break;
case 148:
# line 247 "gram.y"
{ yyval.node = newbin(PROCEDURE, newbin(DECLARE, yypvt[-6].node ? yypvt[-6].node : int_key, yypvt[-5].node, yypvt[-3].lineno),
					newbin(',', yypvt[-4].node, argappend(yypvt[-2].node, yypvt[-1].node, ';'), yypvt[-3].lineno), yypvt[-3].lineno); } break;
	}
	goto yystack;		/* reset registers in driver code */
}

