#pragma ident "@(#)yylex.c	23.8 92/07/16	SMI"

/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */

/*-
	lexical analyser

	yylex.c, Thu May 12 20:27:07 1988

		James Gosling,
		Sun Microsystems
 */

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tree.h"
#include "allocation.h"
#include "yylex.h"

static char	*linebuf,
		*linebufend;
static char	*linep,
		*linee;
char		*strbuf;
static int	 buflen;

#define SINGELQUOTE	'\''
#define nextc()		(linep < linee ? *linep++ : getnextline())
#define unnextc()	(linep--)

#define roomfor(n)	(buflen <= (n) ? expand_strbuf(n) : (void)0)

static void
expand_strbuf(int n) {
    if (buflen <= n) {
	if (buflen) {
	    strbuf = (char *)realloc(strbuf, buflen = (n * 3) >> 1);
	} else {
	    strbuf = (char *)malloc(buflen = n + 10);
	}
    }
}


static char
getnextline(void) {
    int c;
    lineno++;
    if (linebuf == 0) {
	linebuf    = (char *)malloc(10);
	linebufend = linebuf + 10 - 1;
    }
    linep = linee = linebuf;
    while ((c = getchar()) != EOF) {
	if (linee >= linebufend) {
	    int	n      = linee-linebuf;
	    linebuf    = (char *)realloc(linebuf, n*2);
	    linebufend = linebuf + n*2 - 1;
	    linee      = linebuf + n;
	    linep      = linebuf;
	}
	*linee++ = c;
	if (c == '\n') {
	    break;
	}
    }
    if (linep == linee) {
	*linee++ = EOF;
    }
    *linee = 0;
    if (linebuf[0] == '#') {
	char		*namest;
	struct node	*fname;
	int		 nlineno;
	while (isspace(*++linep));
	nlineno = 0;
	if (!isdigit(*linep)) {
	    goto skipline;
	}
	while (isdigit(*linep)) {
	    nlineno = nlineno * 10 + *linep++ - '0';
	}
	while (isspace(*linep)) {
	    linep++;
	}
	if (*linep != '"') {
	    goto skipline;
	}
	linep++;
	namest = linep;
	while (*linep != '\n' && *linep != '"' && *linep != 0) {
	    linep++;
	}
	if (linep < namest) {
	    goto skipline;
	}
	fname = find_string(namest, linep - namest, IDENT);
	for (c = 0; files[c] && files[c] != fname; c++);
	files[c] = fname;
	thisfile = c;
	lineno   = nlineno - 1;
skipline:
	return getnextline();
    }
    return *linep++;
}


int
yylex(void) {
    int	c;
    while (isspace(c = nextc()));
    yylval.lineno = lineno;
    if (isalpha(c) || c == '$' || c == '_') {
	char		*namest = linep - 1;
	struct node	*n;
	while (isalnum(c = *linep) || c == '_' || c == '$')
	    linep++;
	n = find_string(namest, linep - namest, IDENT);
	if (debug > 1)
	    if (nodenames[n->type])
		printf("%s: %.*s  0x%X\n", nodenames[n->type],
		       linep - namest, namest, n->flags);
	    else
		abort();
	if (n->type == PREFIX) {
	    yylval.node = n->u.name.prefixproc;
	    return PREFIX;
	}
	if ((n->flags & FL_KEYWORD) == 0)
	    yylval.node = n;
	return n->type;
    }
    if (isdigit(c) || c == '.' && isdigit(*linep)) {
	char	*numst = linep - 1;
	int	 dot   = c == '.';
	int	 base  = 10;
	int	 n     = digval[c];
	if (c == '0')
	    if (*linep == 'x' || *linep == 'X') {
		linep++;
		base = 16;
	    }
	    else
		base = 8;
	while (digval[(unsigned char) (c = *linep)] < base || c == '.' && !dot) {
	    if (c == '.')
		dot = 1;
	    else
		n = n * base + digval[c];
	    linep++;
	}
	if (*linep == 'e' || *linep == 'E') {
	    linep++;
	    dot = 1;
	    if (*linep == '+')
		linep++;
	    else if (*linep == '-')
		linep++;
	    while (isdigit(*linep))
		linep++;
	}
	if (dot)
	    yylval.node = find_real(atof(numst));
	else
	    yylval.node = find_integer(n);
	return NUMBER;
    }
    if (c == '"' || c == '\'') {
	char	quote  = c;
	int	strlen = 0;
	while (1) {
	    if (buflen <= strlen + 8)
		if (buflen)
		    strbuf = (char *)realloc(strbuf, buflen = (buflen * 3) >> 1);
		else
		    strbuf = (char *)malloc(buflen = 10);
	    strbuf[strlen++] = c;
	    c = nextc();
	    if (c == quote || c == EOF) {
		strbuf[strlen++] = c;
		break;
	    }
	    if (c == '\\') {
		strbuf[strlen++] = c;
		c = nextc();
		if ('0' <= c && c <= '7' &&
			'0' <= *linep && *linep <= '7') {
		    strbuf[strlen++] = c;
		    c = nextc();
		    if ('0' <= *linep && *linep <= '7') {
			strbuf[strlen++] = c;
			c = nextc();
		    }
		}
	    }
	}
	yylval.node = find_string(strbuf, strlen, STRING);
	return STRING;
    }
#define CP(a,b) (((a)<<8) | b)
    switch ((c << 8) | *linep++) {
    case CP('/', '*'):{
	    int	strlen = 0;
	    roomfor(2);
	    strbuf[strlen++] = '/';
	    strbuf[strlen++] = '*';
	    while (1) {
		roomfor(strlen + 3);
		c = nextc();
		if (c == EOF)
		    break;
		strbuf[strlen++] = c;
		if (c == '*' && *linep == '/') {
		    strbuf[strlen++] = '/';
		    linep++;
		    break;
		}
	    }
	    if (lastcomment == 0)
		lastcomment = find_string(strbuf, strlen, COMMENT);
	    return yylex();
	}
    case CP('-', '>'):
	return ARROW;
    case CP('=', '='):
	return EQ;
    case CP('<', '='):
	return LE;
    case CP('>', '='):
	return GE;
    case CP('!', '='):
	return NE;
    case CP('+', '='):
	return ASGPLUS;
    case CP('-', '='):
	return ASGMINUS;
    case CP('*', '='):
	return ASGTIMES;
    case CP('/', '='):
	return ASGDIV;
    case CP('|', '|'):
	return OROR;
    case CP('&', '&'):
	return ANDAND;
    case CP('&', '='):
	return ASGAND;
    case CP('|', '='):
	return ASGOR;
    case CP('^', '='):
	return ASGXOR;
    case CP('%', '='):
	return ASGMOD;
    case CP('+', '+'):
	return PLUSPLUS;
    case CP('-', '-'):
	return MINUSMINUS;
    case CP('<', '<'):
	if (*linep == '=') {
	    linep++;
	    return ASGSHLEFT;
	}
	return SHLEFT;
    case CP('>', '>'):
	if (*linep == '=') {
	    linep++;
	    return ASGSHRIGHT;
	}
	return SHRIGHT;
    }
    linep--;
    if (c == '{') {
	markstorage();
    }
    return c;
}


void
yyerror(const char *msg) {
    struct node	*n = files[thisfile];
    int		 col;
    char	*s;
    char	 lnbuf[200];
    if (n) {
#ifdef SVR4
	sprintf(lnbuf, "\"%.*s\", line %d:", n->u.name.length, n->u.name.str,
		lineno);
#else
	sprintf(lnbuf, "\"%*s\",  line %d:", n->u.name.length, n->u.name.str,
		lineno);
#endif
    } else {
	sprintf(lnbuf, "%d:", lineno);
    }
    fprintf(stderr, "%s", lnbuf);
    col = strlen(lnbuf);
    s   = linebuf;
    while (s < linep && (*s == ' ' || *s == '\t')) {
	s++;
    }
    if ( (col + (int)strlen(s)) >= 75) {
	putc('\n', stderr);
	col = 0;
    }
    while (col & 7) {
	col++, putc(' ', stderr);
    }
    fprintf(stderr, "%s", s);
    while (col >= 8) {
	putc('\t', stderr), col -= 8;
    }
    while (col >= 1) {
	putc(' ', stderr), col--;
    }
    while (s < linep) {
	putc(*s++ == '\t' ? '\t' : ' ', stderr);
    }
    fprintf(stderr, "^ %s\n", msg);
    errcnt++;
}


void
error(struct node *enode, const char *msg) {
    char        lnbuf[200];

    if (enode) {
	struct node *n = files[enode->file];
	if (n) {
#ifdef SVR4
	    sprintf(lnbuf, "\"%.*s\", line %d:", n->u.name.length,
	    	n->u.name.str, enode->line);
#else
	    sprintf(lnbuf, "\"%*s\",  line %d:", n->u.name.length,
	    	n->u.name.str, enode->line);
#endif
	} else {
	    sprintf(lnbuf, "%d:", enode->line);
	}
	fprintf(stderr, "%s", lnbuf);
    }
    fprintf(stderr, "%s\n", msg);
    errcnt++;
}
