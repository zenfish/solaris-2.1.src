/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */

/*-
	Definitions having to do with the program tree

	tree.h, Thu May 12 20:09:14 1988

		James Gosling,
		Sun Microsystems
 */

#ifndef _TREE_H
#define _TREE_H

#pragma ident "@(#)tree.h	23.6 92/06/28	SMI"

struct node {
    short		 type;
    unsigned char	 file;
    unsigned char	 reused;
    short		 line;
    short		 flags;
    long		 hash;
    struct node		*next;
    struct node		*comment;
    union {
	struct {
	    struct template	*templates;
	    struct node		*prefixproc;
	    short		 length;
	    char		 str[1];
	} name;

	struct {
	    struct node	*left,
			*right;
	} bin;

	long        integer;
	double      real;
    } u;
};

#define FL_KEYWORD	0x8000
#define FL_CONST	0x4000
#define FL_TYPEDEF	0x2000
#define FL_METAVAR	0x1000
#define FL_SEFF		0x0800
#define FL_PROB		0x0400

typedef union {
    struct node	*node;
    int          lineno;
} YYSTYPE;

extern YYSTYPE yylval;

#define REAL		254
#define INTEGER		255
#define DECLARE		256

#define NUMBER		257
#define IDENT		258
#define STRING		259
#define COMMENT		260
#define TYPE		261
#define STORAGE		262
#define UNIONSTRUCT	263
#define SINGLEQUOTE	264
#define EQ		265
#define LE		266
#define GE		267
#define NE		268
#define ASGPLUS		269
#define ASGMINUS	270
#define ASGTIMES	271
#define ASGDIV		272
#define OROR		273
#define ANDAND		274
#define ASGAND		275
#define ASGOR		276
#define ASGXOR		277
#define ASGMOD		278
#define ASGSHLEFT	279
#define SHLEFT		280
#define ASGSHRIGHT	281
#define SHRIGHT		282
#define ARROW		283
#define PLUSPLUS	284
#define MINUSMINUS	285
#define SIZEOF		286
#define ELSE		287
#define IF		288
#define WHILE		289
#define DO		290
#define FOR		291
#define SWITCH		292
#define CASE		293
#define DEFAULT		294
#define BREAK		295
#define CONTINUE	296
#define RETURN		297
#define GOTO		298
#define ENUM		299
#define REPLACE		300
#define WITH		301
#define PREFIX		302
#define DEFPREFIX	303
#define CAST		304
#define PROCEDURE	305
#define ARGLIST		306
#define PROCSET		307
#define REPLACEAFTER	308

#define T_AUTO		 0
#define T_STATIC	 1
#define T_EXTERN	 2
#define T_REGISTER	 3
#define T_TYPEDEF	 4
#define T_CHAR		 5
#define T_SHORT		 6
#define T_INT		 7
#define T_LONG		 8
#define T_UNSIGNED	 9
#define T_STRUCT	10
#define T_UNION		11
#define T_PTR		12
#define T_FUNC		13
#define T_ARRAY		14
#define T_ENUM		15
#define T_FLOAT		16
#define T_DOUBLE	17
#define T_VOID		18

extern struct node *find_integer(int i);
extern struct node *find_real(double r);
extern struct node *find_string(char *string, int length, int type);
extern struct node *NEWBIN(int		type,
			   struct node *left,
			   struct node *right,
			   int		lineno);
extern struct node *argappend(struct node *arglist,
			      struct node *newarg,
			      int          joiner);
extern struct node *switch_extract(int value, struct node *tree);
extern struct node *do_tradeoffs(struct node *n);
#define newbin(t, a, b, l) NEWBIN(t, a, b, (l)*1)

#define N_OPS 512

char 	       *nodenames[N_OPS];
short		flags[    N_OPS];
char		priority[ N_OPS];
struct node    *files[100];
unsigned char	tcost[    N_OPS];
unsigned char	scost[    N_OPS];
char		invertop[ N_OPS];
int		column;

#ifdef STATS
int		n_tests[   N_OPS];
int		n_failures[N_OPS];
int		n_maxlen[  N_OPS];
#endif


#define OP_BIN		0x001	/* u.bin case of a struct node */
#define OP_STRING	0x002
#define OP_COLLAPSE	0x004	/* collapsable expression */
#define OP_COLLAPSE1	0x008	/* collapsable statement */
#define OP_SEFF		0x010	/* side effect free */
#define OP_RTOL		0x020	/* groups right-to-left */

int		lineno;
int		print_linenos;
int		print_ifcomments;
int		thisfile;
int		debug;
int		verbose;
char	       *fname;
double		pthresh;
double		mingain;

struct node    *int_key;
struct node    *let_key;
struct node    *prob_key;
struct node    *tradeoff_key;
struct node    *trips_key;
struct node    *typedef_key;
struct node    *concat_key;
struct node    *procexpand_key;
struct node    *buildtblproc_key;

struct node    *lastcomment;
struct node    *comments[10];
char		digval[256];
int		ncomments;
int		errcnt;

#define BLOCKSIZE (1<<13)

struct pool {
    struct pool *next;
    char         space[BLOCKSIZE];
};

extern void *palloc(int size);

#endif /* _TREE_H */
