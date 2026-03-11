#pragma ident "@(#)print.c	23.7 92/06/28	SMI"

/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */

/*-
	Routines to print objects

	print.c, Fri May 13 14:12:17 1988

		James Gosling,
		Sun Microsystems
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tree.h"
#include "print.h"
#include "yylex.h"

static int		 contcolumn;
static struct node	*lastfile,
			*currentfile;
static int		 lastlineno,
			 thislineno;

struct ifcomment {
    struct node	*comment;
    char	 inverted;
} ifcomment[100];

static short		 nifcomments;
static int		 procset_prefix = -1;
static struct node	*procset_name;

#define TABSIZE 2

int		 print_linenos = 1;

static void	 PrintComma(      struct node *arg, int type);
static void	 PrintDeclare(    struct node *n,   int ind);
static void	 PrintInitializer(struct node *n);

static void
PrintConcat(struct node *n) {
    char	*outstr = 0;
    int		 length = -1;
    char	 strbuf[200];

    if (n == 0) {
	outstr = "NULL";
    } else {
	switch (n->type) {
	case IDENT:
	    outstr = n->u.name.str;
	    length = n->u.name.length;
	    break;
	case INTEGER:
	    sprintf(outstr = strbuf, "%ld", n->u.integer);
	    break;
	case REAL:
	    sprintf(outstr = strbuf, "%g", n->u.real);
	    break;
	case ';':
	case ',':
	case ARGLIST:
	    if (n->u.bin.left)
		PrintConcat(n->u.bin.left);
	    if (n->u.bin.right)
		PrintConcat(n->u.bin.right);
	    break;
	default:
	    error(n, "$concat only accepts names and numbers as parameters");
	    break;
	}
    }
    if (outstr && length < 0)
	length = strlen(outstr);
    column += length;
    while (--length >= 0)
	putchar(*outstr++);
}


static void
newline(char *s) {
    if (s)
	while (*s)
	    putchar(*s++);
    if (ncomments > 0) {
	struct node **cm = comments;
	while (--ncomments >= 0) {
#ifdef SYSV
	    printf("\t%.*s\n", (*cm)->u.name.length,
		   (*cm)->u.name.str);
#else
	    printf("\t%*s\n", (*cm)->u.name.length,
		   (*cm)->u.name.str);
#endif
	    cm++;
	}
	lastlineno = -2;
    }
    else
	putchar('\n');
    ncomments = 0;
    column = 0;
    if (lastlineno > 0)
	lastlineno++;
}


static void
tabin(int ind, char *str) {
    contcolumn = ind > 8 ? 2 : ind + 1;
    if (column > 1)
	newline(0);
    if (column > 0)
	newline(0);
    if (print_linenos > 0 && thislineno > 0)
	if (currentfile != lastfile || thislineno != lastlineno) {
	    if (currentfile == lastfile)
		printf("#line %d\n", thislineno);
	    else
#ifdef SVR4
		printf("#line %d \"%.*s\"\n", thislineno,
		       currentfile->u.name.length, currentfile->u.name.str);
#else
		printf("#line %d \"%*s\"\n", thislineno,
		       currentfile->u.name.length, currentfile->u.name.str);
#endif
	}
    lastfile	= currentfile;
    lastlineno	= thislineno;
    ind	       *= TABSIZE;
    column	= ind;
    if (print_linenos < 0 && ind >= 8 && lastlineno > 0) {
	printf("/*%d*/\t", lastlineno);
	ind -= 8;
    }
    while (ind >= 8) {
	ind -= 8;
	putchar('\t');
    }
    while (--ind >= 0)
	putchar(' ');
    if (str)
	while (*str) {
	    if (*str == '\n' && lastlineno > 0)
		lastlineno++;
	    putchar(*str++);
	    column++;
	}
}


static void
breakline(void) {
    int	t = contcolumn;
    newline(0);
    currentfile = lastfile;
    thislineno  = lastlineno - 1;
    tabin(t, 0);
    contcolumn  = t;
}


static void
PrintExpr(n, pprior)
    struct node	*n;
{
    int		 prior;
    char	*outstr = 0;
    int		 length = 0;
    char	 strbuf[200];

    if (n == 0) {
	outstr = "0/*NULL*/";
    } else {
	if (n->comment && ncomments < sizeof comments / sizeof comments[0])
	    comments[ncomments++] = n->comment;
	prior = priority[n->type];
	switch (n->type) {
	case IDENT:
	case COMMENT:
	case STRING:
	case TYPE:
	case STORAGE:
	    outstr = n->u.name.str;
	    length = n->u.name.length;
	    break;
	case INTEGER:
	    sprintf(outstr = strbuf, "%ld", n->u.integer);
	    break;
	case REAL:
	    sprintf(outstr = strbuf, "%g", n->u.real);
	    break;
	case DECLARE:
	    putchar('(');
	    column++;
	    PrintDeclare(n, 0);
	    putchar(')');
	    column++;
	    break;
	case '(':
	    if (n->u.bin.left == concat_key)
		PrintConcat(n->u.bin.right);
	    else {
		PrintExpr(n->u.bin.left, 999);
		PrintComma(n->u.bin.right, ARGLIST);
	    }
	    break;
	case ';':
	case ',':
	case ARGLIST:
	    if (n->u.bin.right)
		PrintComma(n, n->type);
	    else
		PrintExpr(n->u.bin.left, pprior);
	    break;
	case '{':
	    putchar('{');
	    column++;
	    PrintInitializer(n);
	    putchar('}');
	    column++;
	    break;
	case '[':
	    PrintExpr(n->u.bin.left, 999);
	    putchar('[');
	    column++;
	    if (n->u.bin.right)
		PrintExpr(n->u.bin.right, 0);
	    putchar(']');
	    column++;
	    break;
	default:
	    if (flags[n->type] & OP_BIN) {
		if (n->u.bin.left == 0 || n->u.bin.right == 0)
		    prior = 32;
		if (pprior > prior)
		    putchar('('), column++;
		if (n->u.bin.left)
		    PrintExpr(n->u.bin.left, flags[n->type] & OP_RTOL ? prior + 1 : prior);
		printf("%s", nodenames[n->type]);
		column += strlen(nodenames[n->type]);
		if (n->u.bin.right) {
		    if (column >= 70)
			breakline();
		    PrintExpr(n->u.bin.right, flags[n->type] & OP_RTOL ? prior : prior + 1);
		}
		if (pprior > prior)
		    putchar(')'), column++;
	    }
	    else
		sprintf(outstr = strbuf, "BOGUS:%s", nodenames[n->type]);
	}
    }
    if (outstr && length == 0)
	length = strlen(outstr);
    column += length;
    while (--length >= 0)
	putchar(*outstr++);
}


static void
printfor(struct node *tree, char *s) {
    if (tree)
	PrintExpr(tree, 0);
    if (s)
	while (*s) {
	    if (*s == '\n')
		lastlineno++, column = 0;
	    putchar(*s++);
	    column++;
	}
}


static void
PrintDeclare(struct node *n, int ind) {
    if (n == 0) {
	printf(" ");
	return;
    }
    if (n->comment && ncomments < sizeof comments / sizeof comments[0])
	comments[ncomments++] = n->comment;
    switch (n->type) {
    case IDENT:
	if (procset_prefix >= 0) {
	    printf("_%d_", procset_prefix);
	    procset_name = n;
	    procset_prefix = -1;
	}
    default:
	PrintExpr(n, 0);
	break;
    case DECLARE:
    case ' ':
	PrintDeclare(n->u.bin.left, ind);
	if (n->u.bin.right) {
	    putchar(' ');
	    column++;
	    PrintDeclare(n->u.bin.right, ind);
	}
	break;
    case ',':
	PrintDeclare(n->u.bin.left, ind);
	putchar(',');
	column++;
	if (column < 70)
	    putchar(' '), column++;
	else
	    breakline();
	PrintDeclare(n->u.bin.right, ind);
	break;
    case 'I':
	putchar('*');
	column++;
	PrintDeclare(n->u.bin.right, ind);
	break;
    case '[':
	if (n->u.bin.left && n->u.bin.left->type == 'I') {
	    putchar('(');
	    column++;
	    PrintDeclare(n->u.bin.left, ind);
	    putchar(')');
	    column++;
	}
	else
	    PrintDeclare(n->u.bin.left, ind);
	putchar('[');
	column++;
	if (n->u.bin.right)
	    PrintExpr(n->u.bin.right, 0);
	putchar(']');
	column++;
	break;
    case UNIONSTRUCT:
	printf((n->flags & 0xFF) == T_STRUCT ? "struct" : "union");
	if (n->u.bin.left) {
	    putchar(' ');
	    column++;
	    PrintExpr(n->u.bin.left, 0);
	}
	if (n->u.bin.right) {
	    newline(" {");
	    n = n->u.bin.right;
	    while (n->type == ';') {
		tabin(ind + 1, 0);
		PrintDeclare(n->u.bin.left, ind + 1);
		newline(";");
		n = n->u.bin.right;
	    }
	    tabin(ind + 1, 0);
	    PrintDeclare(n, ind + 1);
	    newline(";");
	    tabin(ind, "}");
	}
	break;
    case ENUM:
	printf("enum");
	if (n->u.bin.left) {
	    putchar(' ');
	    column++;
	    PrintExpr(n->u.bin.left, 0);
	}
	if (n->u.bin.right) {
	    newline(" {");
	    n = n->u.bin.right;
	    while (n->type == ',') {
		tabin(ind + 1, 0);
		PrintExpr(n->u.bin.left, 0);
		newline(",");
		n = n->u.bin.right;
	    }
	    tabin(ind + 1, 0);
	    PrintExpr(n, 0);
	    newline(0);
	    tabin(ind, "}");
	}
	break;
    case '(':
	if (n->u.bin.left && n->u.bin.left->type == 'I') {
	    putchar('(');
	    column++;
	    PrintDeclare(n->u.bin.left, ind);
	    putchar(')');
	    column++;
	}
	else
	    PrintDeclare(n->u.bin.left, ind);
	putchar('(');
	column++;
	n = n->u.bin.right;
	if (n) {
	    while (n->type == ARGLIST) {
		PrintDeclare(n->u.bin.left, 0);
		n = n->u.bin.right;
		printf(", ");
	    }
	    PrintDeclare(n, 0);
	}
	putchar(')');
	column++;
	break;
    }
}


static void
printifcomment(void) {
    if (nifcomments > 0 && print_ifcomments) {
	int    n;
	printf(" /* ");
	for (n = nifcomments; --n >= 0;) {
	    if (ifcomment[n].inverted) {
		putchar('!');
		PrintExpr(ifcomment[n].comment, priority['!'] + 1);
	    } else {
		PrintExpr(ifcomment[n].comment, priority[ANDAND] + 1);
	    }
	    if (n == 0) {
		printf(" */\n");
	    } else {
		printf(" && ");
	    }
	}
	column = 0;
    }
}


static void
NEWLINE(char *s) {
    if (s) {
	while (*s) {
	    putchar(*s++);
	}
    }
}


static int
if_head(struct node *n) {
    switch (n->type) {
    case '?':
	return 1;
    default:
	return 0;
    case FOR:
	return if_head(n->u.bin.right->u.bin.right);
    case 'L':
    case WHILE:
	return if_head(n->u.bin.right);
    }
}
	

static void
PrintBody(struct node *n, int ind, int braces) {
    if (braces) {
	if (column < ind * TABSIZE) {
	    tabin(ind, "");
	}
	printf(" {");
	column += 2;
    }
    if (n) {
	while (n->type == ';' && n->u.bin.left->type == DECLARE) {
	    PrintStatement(n->u.bin.left, ind + 1);
	    n = n->u.bin.right;
	};
	while (n->type == ';' && n->u.bin.left->type != DECLARE) {
	    PrintStatement(n->u.bin.left, ind + 1);
	    n = n->u.bin.right;
	}
	PrintStatement(n, ind + 1);
    }
    if (braces) {
	printf(" }");
	column += 2;
    }
}


void
PrintStatement(struct node *n, int ind) {
    if (n == 0) {
	tabin(ind, " /* empty */;");
	return;
    }
    if (n->comment) {
	tabin(ind, 0);
#ifdef SYSV
	printf("\t%.*s\n", n->comment->u.name.length,
	       n->comment->u.name.str);
#else
	printf("\t%*s\n", n->comment->u.name.length,
	       n->comment->u.name.str);
#endif
	lastlineno = -1;
    }
    currentfile = files[n->file];
    thislineno  = n->line;
    switch (n->type) {
    default:
	tabin(ind, 0);
	PrintExpr(n, 0);
	NEWLINE(";");
	break;
    case ';':
	PrintBody(n, ind, 1);
	break;
    case DECLARE:
	tabin(ind, 0);
	PrintDeclare(n, ind);
	NEWLINE(";");
	break;
    case PROCEDURE:
	newline(0);
	tabin(ind, 0);
	PrintDeclare(n->u.bin.left, ind);
	newline(0);
	PrintBody(n->u.bin.right->u.bin.left, ind, 0);
	PrintBody(n->u.bin.right->u.bin.right, ind, 1);
	newline(0);
	break;
    case '?':
	{
	    struct node *then_cl,
	                *else_cl;
	    tabin(ind, "if (");
	    PrintExpr(n->u.bin.left, 0);
	    NEWLINE(")");
	    printifcomment();
	    ifcomment[nifcomments].comment = n->u.bin.left;
	    ifcomment[nifcomments].inverted = 0;
	    nifcomments++;
	    then_cl = n->u.bin.right->u.bin.left;
	    else_cl = n->u.bin.right->u.bin.right;
	    if (else_cl != 0 && then_cl != 0 && if_head(then_cl)) {
		printf(" {");
		PrintStatement(then_cl, ind + 1);
		printf(" }");
	    }
	    else
		PrintStatement(then_cl, ind + 1);
	    ifcomment[nifcomments - 1].inverted = 1;
	    if (else_cl) {
		tabin(ind, "else");
		printifcomment();
		PrintStatement(else_cl, ind + 1);
	    }
	    nifcomments--;
	}
	break;
    case WHILE:
	tabin(ind, "while (");
	PrintExpr(n->u.bin.left, 0);
	NEWLINE(")");
	PrintStatement(n->u.bin.right, ind + 1);
	break;
    case DO:
	tabin(ind, "do");
	PrintStatement(n->u.bin.right, ind + 1);
	tabin(ind, "while (");
	PrintExpr(n->u.bin.left, 0);
	newline(");");
	break;
    case SWITCH:
	tabin(ind, "switch (");
	PrintExpr(n->u.bin.left, 0);
	NEWLINE(")");
	PrintStatement(n->u.bin.right, ind);
	break;
    case DEFAULT:
	tabin(ind - 1, "default:\n");
	PrintStatement(n->u.bin.right, ind);
	break;
    case CASE:
	tabin(ind - 1, "case ");
	PrintExpr(n->u.bin.left, 0);
	NEWLINE(":");
	PrintStatement(n->u.bin.right, ind);
	break;
    case BREAK:
	tabin(ind, "break;\n");
	break;
    case CONTINUE:
	tabin(ind, "continue;\n");
	break;
    case 'L':
	tabin(ind - 1, 0);
	PrintExpr(n->u.bin.left, 0);
	NEWLINE(":");
	PrintStatement(n->u.bin.right, ind);
	break;
    case GOTO:
	tabin(ind, "goto ");
	PrintExpr(n->u.bin.right, 0);
	NEWLINE(";");
	break;
    case FOR:
	tabin(ind, "for (");
	printfor(n->u.bin.left->u.bin.left, "; ");
	printfor(n->u.bin.left->u.bin.right, "; ");
	printfor(n->u.bin.right->u.bin.left, ")");
	PrintStatement(n->u.bin.right->u.bin.right, ind + 1);
	break;
    }
}


static void
PrintComma(struct node *arg, int type) {
    putchar('(');
    column++;
    while (arg && arg->type == type) {
	PrintExpr(arg->u.bin.left, 3);
	if (arg = arg->u.bin.right) {
	    putchar(','), column++;
	    if (column < 70) {
		putchar(' '), column++;
	    } else {
		breakline();
	    }
	}
    }
    if (arg) {
	PrintExpr(arg, 3);
    }
    putchar(')');
    column++;
}


static void
PrintInitializer(struct node *n) {
    if (n)
	if (n->type == '{') {
	    PrintInitializer(n->u.bin.left);
	    putchar(',');
	    column++;
	    PrintInitializer(n->u.bin.right);
	} else {
	    PrintExpr(n, 3);
	}
}


#define MAXTESTS 5

static struct node	 *tests[MAXTESTS];
static short		 *proctable;
static struct node	**uniqprocs;
static struct node	**proccomment;
static int		  ntests;
static int		  nprocs;

static void
fillinproctbl(struct node *n, int value, int mask, struct node *comment) {
    int    i;
    if (n->type == '?') {
	for (i = ntests; --i >= 0 && tests[i] != n->u.bin.left;);
	if (i < 0) {
	    error(n->u.bin.left, "Bogus test in $procset");
	    return;
	}
	i = 1 << i;
	mask &= ~i;
	fillinproctbl(n->u.bin.right->u.bin.right, value,     mask,
		argappend(newbin('!', 0, n->u.bin.left, 0), comment, ANDAND));
	fillinproctbl(n->u.bin.right->u.bin.left,  value | i, mask,
		argappend(n->u.bin.left, comment, ANDAND));
    } else {
	int         inc  = mask & ~(mask - 1);
	int         prev = -1;
	int         pnum;
	for (i = nprocs; --i >= 0 && n != uniqprocs[i];);
	if (i < 0) {
	    i = nprocs++;
	    uniqprocs[i] = n;
	}
	proccomment[i] = argappend(proccomment[i], comment, OROR);
	pnum = i;
	if (inc != 0)
	    for (i = inc; i <= mask; i += inc)
		if ((i & mask) != prev) {
		    prev = i & mask;
		    proctable[value | prev] = pnum;
		}
	proctable[value] = pnum;
    }
}


void
PrintExtern(struct node *n) {
    struct node	*procs;
    int		 i;
    n = do_tradeoffs(n);
    if (n->type != '(' || n->u.bin.left != buildtblproc_key || n->u.bin.right==0
	|| n->u.bin.right->type != ARGLIST) {
	PrintStatement(n, 0);
	return;
    }
    /* table procedure */
    procs = n->u.bin.right->u.bin.right;
    n = n->u.bin.right->u.bin.left;
    for (ntests = 0; ntests<MAXTESTS-1 && n->type == ','; n = n->u.bin.right, ntests++)
	tests[ntests] = n->u.bin.left;
    if (n->type == ',') {
	error(n, "too many tests in $procset");
	return;
    }
    tests[ntests++] = n;
    i = (1<<ntests)*sizeof proctable[0];
    proctable = (short *) malloc(i);
    memset(proctable, 0, i);
    i = (1<<ntests)*sizeof uniqprocs[0];
    uniqprocs = (struct node **) malloc(i);
    proccomment = (struct node **) malloc(i);
    memset(proccomment, 0, i);
    nprocs = 0;
    fillinproctbl(procs,0,(1<<ntests)-1,0);
    printf("\n\n/*-Table Procedure:\n");
    for (i = 0; i<ntests; i++) {
	printf(" *\t");
	column = 0;
	PrintExpr(tests[i]);
	putchar('\n');
    }
    printf(" */\n");
    for (i = 0; i<nprocs; i++) {
	printf ("\n/* ");
	column = 0;
	PrintExpr(do_tradeoffs(proccomment[i]), 0);
	printf (" */\n");
	procset_prefix = i;
	PrintStatement(uniqprocs[i], 0);
    }
    printf("\n_table_");
    PrintExpr(procset_name,0);
    printf("[%d]={\n", 1<<ntests);
    for (i = 0; i<(1<<ntests); i++) {
	printf("    _%d_", proctable[i]);
	PrintExpr(procset_name, 0);
	printf(",\n");
    }
    printf("};\n\n#define ");
    PrintExpr(procset_name, 0);
    for (i = 0; i<ntests; i++)
	printf("%cT%d", i==0 ? '(' : ',', i);
    printf(") _table_");
    PrintExpr(procset_name, 0);
    for (i = 0; i<ntests; i++)
	printf("%c(T%d ? %d : 0)", i==0 ? '[' : '|', i, 1<<i);
    printf("]\n");
}
