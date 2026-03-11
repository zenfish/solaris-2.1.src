/*
 * Copyright (c) 1985, 1991 by Sun Microsystems, Inc.
 */

/*
 * This file is a product of Sun Microsystems, Inc. and is provided for
 * unrestricted use provided that this legend is included on all 
 * media and as a part of the software program in whole or part.  Users
 * may copy or modify this file without charge, but are not authorized to
 * license or distribute it to anyone else except as part of a product
 * or program developed by the user.
 * 
 * THIS FILE IS PROVIDED AS IS WITH NO WARRANTIES OF ANY KIND INCLUDING THE
 * WARRANTIES OF DESIGN, MERCHANTIBILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE, OR ARISING FROM A COURSE OF DEALING, USAGE OR TRADE PRACTICE.
 * 
 * This file is provided with no support and without any obligation on the
 * part of Sun Microsystems, Inc. to assist in its use, correction,
 * modification or enhancement.
 * 
 * SUN MICROSYSTEMS, INC. SHALL HAVE NO LIABILITY WITH RESPECT TO THE
 * INFRINGEMENT OF COPYRIGHTS, TRADE SECRETS OR ANY PATENTS BY THIS FILE
 * OR ANY PART THEREOF.
 * 
 * In no event will Sun Microsystems, Inc. be liable for any lost revenue
 * or profits or other special, indirect and consequential damages, even
 * if Sun has been advised of the possibility of such damages.
 * 
 * Sun Microsystems, Inc.
 * 2550 Garcia Avenue
 * Mountain View, California  94043
 */

#ident "@(#)cps.c	23.34 92/05/06 Copyright 1985,1991 Sun Micro"


/*
 **	c->postscript interface constructor
 */

#define ALLOW_NEW_TYPES


#include <config/generic.h>
#include <portable/portable.h>

#include <stdio.h>
#include <ctype.h>
#include <malloc.h>
#ifdef SYSV
#include <string.h>
#else
#include <strings.h>
#endif

#if !defined(CONST)
#    if defined(__STDC__) || defined(__cplusplus) || defined(c_plusplus)
#	define CONST	const
#    else
#	define CONST
#    endif
#endif

#include <NeWS/encoding.h>

#if defined(SYSV)
# define	FORK	fork
# define	CPP	"/usr/ccs/lib/cpp"
# define	rindex(p,c)	strrchr(p,c)
#else
# define	FORK	vfork
# define	CPP	"/lib/cpp"
#endif


#if ! defined(TRUE)
# define	TRUE	(0 == 0)
# define	FALSE	(0 != 0)
#endif

void handle_output_spec();

/*
 *  Set this to the length of the longest string constant that your
 *  C compiler can deal with
 */
#define STRCONSTLIMIT 400

/*
 * Set this to the maximum number of parameters to a single cdef
 * (Includes shifted gettext instances.)
 */
#define MAXPARMS	200


typedef enum p_types {
    t_none,			/* Illegal or unknown */
    t_int,			/* Integer */
    t_float,			/* Single precision floating point */
    t_double,			/* Double precision floating point */
    t_fixed,			/* Fixed point */
    t_string,			/* NULL delimited string of char */
    t_cstring,			/* String of char, plus count */
    t_wstring,			/* NULL delimited string of wchar_t */
    t_cwstring,			/* String of wchar_t, plus count */
    t_postscript,		/* NULL delimited PostScript string */
    t_cpostscript,		/* PostScript string, plus count */
    t_usertoken,		/* An encoded user token */
    t_boolean,			/* A boolean */
    t_image,			/* A binary-encoded raster image */
    t_max			/* Terminal value for loops */
    } pType ;

char	*cTypeName [] = {
    "SNARK",		/* t_none */
    "int",		/* t_int */
    "float",		/* t_float */
    "double",		/* t_double */
    "fixed",		/* t_fixed */
    "char *",		/* t_string */
    "char *",		/* t_cstring */
    "wchar_t *",	/* t_wstring */
    "wchar_t *",	/* t_cwstring */
    "char *",		/* t_postscript */
    "char *",		/* t_cpostscript */
    "int",		/* t_usertoken */
    "char",		/* t_boolean */
    "void *",		/* t_image */
    "Snark",		/* t_max */
} ;

typedef enum {
    emit_prototype,
    emit_names,
    emit_decls
    } parmLocation ;


/*
 * How is a given parameter used?
 * 
 * NOTE:    This is an -ORDERED- type!
 */
typedef enum {
    PU_NOT_USED,	/*  Parameter is not actually used at all */
    PU_IN,		/*  Value of parameter written to wire */
    PU_IN_OUT,		/*  Parameter is written to then read from wire */
    PU_OUT,		/*  Value of parameter is read from wire */
} parmUsage ;

struct token {
    short         len;
    short         kind;
    enum p_types  param:8;
    parmUsage	  usage:8;
    int		  ppos:8;
    int           value;
    struct token *left;
    struct token *right;
    char          token[4];
};


char       *magicnames[] = {
#include <NeWS/systoklst.h>
    0
    };

struct token *root;
char       *token;
int         adddefs = TRUE;
int         compilemode = FALSE;
int         usertokcompilemode = FALSE;
int	    skip_to_percent = FALSE;
int	    localize_literals = FALSE;
int	    convert_wstrings = FALSE;
int         tokenlen;
unsigned    tokensize;
FILE       *input;
FILE       *initfile;
int         seperateinit;

/*
 * REMIND:	The three arrays below should be dynamically extended
 *		when filled.
 */
struct token	 *tokent;
struct token	 *parmlist[MAXPARMS];
struct token	**parmtop;
struct token	 *arglist[MAXPARMS];
struct token	**argtop;
struct token	 *retlist[MAXPARMS];
struct token	**rettop;
struct token	 *thisproc;
struct token	 *packet;
int		  havepacketid;
char		 *filename;
char		 *psbuf;
int		  reusetoken;
unsigned	  psbufsize;
int		  psbufused;
int		  lineno = 1;
int		  inprocdef = 0;
int		  needspace = FALSE;
int		  ppos;
int		  error_seen;
int		  maxstrconst = STRCONSTLIMIT;
int		  printasstring = 0;
int		  ps_next_user_token = 0;
char		 *program;
char	          outfile[100];

char		 *warning =
    "/*\n\
 * DO NOT EDIT THIS FILE.  It contains C->PostScript communication\n\
 * %s that were automatically generated from %s\n\
 */\n" ;


enum {
    style_default,
    style_macros,
    style_const_strings,
    style_old_functions,
    style_portable_functions,
    style_ansi_functions,
    style_cplus_functions,
    style_inline_functions,
} output_style = style_default;

enum {
    file_constant,		/* Use PostScript and PostScriptInput */
    file_wire,			/* Generate wire parameter for connection */
    file_psfile,		/* Generate PSFILE parameter for connection */
} file_selection = file_constant;

char	*fileType	= "";
char	*fileParm	= "";
char	*outFile	= "PostScript";
char	*inFile		= "PostScriptInput";

char       *cpplist[100];
char      **cpptop = cpplist;

char        chartype[257];
#define ct_plist 1
#define ct_str 2
#define ct_single 4
#define ct_ignore 8
#define ct_hexstr 16
#define isa(c,type) ((chartype[(c)+1]&(type))!=0)
int         tokenmask = ct_single;

/*
 * Kinds
 */
#define k_normal	0
#define k_keyword	1
#define k_systok	2
#define k_usertok	3
#define k_string	4
#define k_fract		5
#define k_literal	6		/* literal string to be translated */

/*
 * Values when kind == k_keyword
 */
#define v_cdef		0	/*  cdef  */
#define v_systok	1	/*  systok or systoken  */
#define v_usertok	2	/*  usertok or usertoken  */
#define v_c_only	3	/*  C:  */
#define v_returns	4	/*  =>  */
#define v_gettext	5	/*  gettext  */

struct token *ttab[(int) t_max];
    
    int         sysindex;
    
#define addchar(ch) { \
			  if (tokenlen>=tokensize) \
			      token = (char *) realloc(token, tokensize += 100); \
				  token[tokenlen++] = ch; \
				  }
    
#if  defined(SYSV)  &&  ! defined(SVR4)
    
    rename(source, target)
    char	*source;
    char	*target;
{
    link(source, target);
    unlink(source);
}

#endif /* SYSV */

addpstr(s, n)
    register char *s;
    register    n;
{
    register char *d;
    if (n > 0) {
	if (psbufused + n > psbufsize)
	    psbuf = (char *) realloc(psbuf, psbufsize += n + 1000);
	d = psbuf + psbufused;
	psbufused += n;
	do {
	    *d++ = *s++;
	} while (--n);
    }
}

addppstr(s, n)
    register char *s;
    register    n;
{
    while (--n >= 0) {
	if (psbufused + 2 > psbufsize)
	    psbuf = (char *) realloc(psbuf, psbufsize += 1000);
	if ((*s == '%')  &&  (! compilemode)  &&  (! usertokcompilemode))
	    psbuf[psbufused++] = '%';
	psbuf[psbufused++] = *s++;
    }
}

addpch(c)
    char        c;
{
    addppstr(&c, 1);
}

struct token *
    lookup(str, len)
register char *str;
{
    register struct token *t,
    **from;
    register    flag;

    from = &root;
    while  (t = *from)  {
	if  (
	     ((flag = (str[0] - t->token[0])) == 0)		&&
	     ((flag = strncmp(str, t->token, len)) == 0)	&&
	     ((flag = (len - t->len)) == 0)
	    )
	{
	    /*
	     * If it is a literal string, we don't want to share references
	     * because some of them might need `gettext' processing.
	     */
	    if  (str[0] != '(')		return t;
	}
	
	from = (flag < 0) ? &t->left : &t->right ;
    }
    t = (struct token *) malloc((unsigned) sizeof(struct token) + len + 1
				- sizeof(t->token));
    t->len = len;
    t->kind = 0;
    t->value = 0;
    t->usage = PU_NOT_USED ;
    t->param = t_none;
    t->left = 0;
    t->right = 0;
    memcpy(t->token, str, len);
    t->token[len] = 0;
    *from = t;
    if (isdigit(*str) || *str == '.') {
	register    flag = 0;
	register double v = 0;
	while (--len >= 0)
	    if (isdigit(*str)) {
		if (v > 0x7FFFFFFF / 10)
		    break;
		v = v * 10 + (*str++ - '0');
		if (flag)
		    flag++;
	    }
	    else if (*str == '.')
		str++, flag++;
	    else
		break;
	if (len < 0) {
	    while (flag > 1)
		flag--, v /= 10;
	    if (0.01 < v && v < (1 << 15) || v == 0) {
		t->kind = k_fract;
		t->value = v * (1 << 16) + 0.5;
	    }
	}
    }
    return t;
}

gettoken()
{
    register FILE	*f = input;
    char		 c;
    int			 whitespace = 0;
    static int		 charno = 0;
    
    
    if (reusetoken) {
	reusetoken = 0;
	return 0;
    }
    
    while (isa(c = getc(f), ct_ignore)) {
	charno++ ;
	whitespace = 1;
	
	if  (c == '\n') {
	    lineno++ ;
	    charno = 0 ;
	}
    }
    
    if (c == '%') {
	while ((c = getc(f)) != EOF && c != '\n');
	lineno++;
	charno = 0;
	return gettoken();
    }
    
    tokenlen = 0;
    addchar(c);
    if  (c == EOF)	return -1 ;
    if  (!isa(c, tokenmask))  {
	if  (isa(c, ct_str))  {
	    register    depth = 1, startline = lineno;
	    
	    
	    while  ((c = getc(f)) != EOF)  {
		charno++ ;
		addchar(c) ;
		
		switch (c) {
		case '(':
		    depth++;
		    break;
		case ')':
		    depth--;
		    if (depth <= 0) {
			tokent = lookup(token, tokenlen);
			tokent->kind = k_string;
			return 0;
		    }
		    break;
		case '\\':
		    c = getc(f);
		    tokenlen--;
		    
		    switch (c) {
		    case 'r':
			addchar('\r');
			break;
		    case 'n':
			addchar('\n');
			break;
		    case 't':
			addchar('\t');
			break;
		    case 'f':
			addchar('\f');
			break;
		    case 'b':
			addchar('\b');
			break;
		    case '\n':
			lineno++;
			break;
		    case '0':
		    case '1':
		    case '2':
		    case '3':
		    case '4':
		    case '5':
		    case '6':
		    case '7':
		    {
			register    n = c - '0',
			left = 2;
			while (--left >= 0) {
			    c = getc(f);
			    if (c < '0' || c > '7') {
				ungetc(c, f);
				break;
			    }
			    n = (n << 3) + (c - '0');
			}
			addchar(n);
		    }
			break;
			
			default:
			addchar(c);
			break;
		    }
		    break;
		    
		case '\n':
		    lineno++;
		    break;
		}
	    }
	    if (c == EOF)
	    {
		fprintf (stderr,
			 "End of File encountered in string starting at line #%d\n",
			 startline);
		error_seen++;
		return -1;
	    }
	} else if (isa(c, ct_hexstr)) {
	    register int v = 0, digits = 0, startline = lineno;
	    
	    while ((c = getc(f)) != EOF) {
		switch (c) {
		case '>':
		    if (digits == 1)
			addchar(v << 4);
		    addchar(c);
		    tokent = lookup(token, tokenlen);
		    tokent->kind = k_string;
		    return 0;
		case '\n':
		    lineno++;
		    break;
		    default:
		    if (isxdigit(c)) {
			v = (v << 4) + (isdigit(c)
					? (c - '0')
					: (10 + (c-(isupper(c) ? 'A' : 'a'))));
			digits++ ;
			
			if (digits == 2) {
			    addchar(v);
			    digits = v = 0;
			}
		    } else if (!isspace(c))
			fprintf(stderr,
				"line %d: Bogus character 0x%x in hex string ignored\n",
				lineno, c&0xff);
		    break;
		}
	    }
	    if (c == EOF) {
		fprintf (stderr,
			 "End of File encountered in string starting at line #%d\n",
			 startline);
		error_seen++;
		return -1;
	    }
	}
	else {
	    while (!isa(c = getc(f), tokenmask | ct_str | ct_hexstr | ct_ignore)
		   && (! feof(f))) {
		charno++ ;
		addchar(c);
		
		/*
		 * This crude little hack is to remove the need for
		 * a space after the initial `C:' when specifying
		 * a line which should only go to the `c' file.  This
		 * only works when the C: is in columns 1&2 of the
		 * input line so that postscript tokens elsewhere on
		 * the line may still begin with `C:'.
		 */
		if  ((c == ':') && (charno == 1) && (*token == 'C')) {
		    c = getc(f) ;		/* for the ungetc */
		    break ;
		}
	    }
#if FALSE
	    if  (c == '\n')	lineno++;
#endif
	    ungetc(c, f);
	}
    } else if  (c == '\\')  {
	/* Check for syntactic break \# */
	if  ((c = getc(f)) != '#')	ungetc (c, f) ;
	else if (!whitespace)		needspace = FALSE ;
	
	return gettoken() ;
    }
    
    tokent = lookup(token, tokenlen);
    return 0;
}   /* gettoken() */

clean_params(t)
    register struct token *t;
{
    while (t) {
	clean_params(t->left);
	t->param = t_none;
	t->usage = PU_NOT_USED;
	t = t->right;
    }
}

keyword(str, inx)
    char *str;
{
    register struct token *t = lookup(str, strlen(str));
    t->kind = k_keyword;
    t->value = inx;
}

static void printTypedParm (f, tok, showType, finalDelim)
    FILE			*f ;
    register struct token	*tok ;
    parmLocation		 showType ;
    int/*bool*/			 finalDelim ;
{
    char	*star;
    char	*Constant ;
    
    
    switch  (output_style) {
    case style_macros:
    case style_const_strings:
	star     = " " ;
	Constant = ((tok->usage >= PU_IN_OUT)	||
		    (showType == emit_names) )
	    ? ""
		: ((showType == emit_prototype)	? "const "  : "CONST ") ;
	break ;
	
    case style_old_functions:
	star     = ((showType == emit_decls) && (tok->usage >= PU_IN_OUT))
	    ?  "* "  :  " " ;
	Constant = "" ;
	break ;
	
    case style_portable_functions:
	star     = ((showType!=emit_names) && (tok->usage >= PU_IN_OUT))
	    ?  "* "  :  " " ;
	Constant = ((tok->usage >= PU_IN_OUT) || (showType == emit_names))
	    ? ""
		: ((showType == emit_prototype)	? "const "  : "CONST ") ;
	break ;
	
    case style_ansi_functions:
    case style_cplus_functions:
    case style_inline_functions:
	star     = (tok->usage >= PU_IN_OUT) ? "* " : " " ;
	Constant = (tok->usage >= PU_IN_OUT) ? ""   : "const " ;
	break ;
	
	default:
	break ;
    }
    
    
    switch  (tok->param) {
    case t_none:	/* SNARK */
    case t_max:		/* SNARK */
	break ;
	
    case t_image:
	/*
	 * `image foo' becomes
	 * `const int [*]length, const int [*]flavor, void *buffer'
	 */
	fprintf (f,
		 "%s L__%d%c ",
		 (showType != emit_names) ? cTypeName[t_int] : "",
		 tok->ppos,
		 (showType == emit_decls) ? ';' : ',') ;
	
	fprintf (f,
		 "%s T__%d%c ",
		 (showType != emit_names) ? cTypeName[t_int] : "",
		 tok->ppos,
		 (showType == emit_decls) ? ';' : ',');
	
	/* Fall into string, etc. */
	
    case t_cstring:
    case t_cwstring:
    case t_cpostscript:	
    case t_string:
    case t_wstring:
    case t_postscript:
	fprintf (f, "%s%s",
		 Constant,
		 (showType != emit_names) ? cTypeName[tok->param] : "") ;
	break ;
	
    case t_boolean:
    case t_usertoken:
    case t_int:
    case t_float:
    case t_double:
    case t_fixed:
	fprintf (f,
		 "%s%s%s",
		 Constant,
		 (showType != emit_names) ? cTypeName[tok->param] : "",
		 star) ;
	break ;
    }
    
    if  ((output_style == style_macros)		||
	 (output_style == style_const_strings)) {
	fprintf (f, "P__%d", tok->ppos) ;
    } else fprintf (f, "%.*s", tok->len, tok->token) ;
    
    if  ((tok->param == t_cstring)	||
	 (tok->param == t_cwstring)	||
	 (tok->param == t_cpostscript))
    {
	/*
	 * It would have been a lot cleaner to have put this in the
	 * switch, then fallen into the t_string/t_postscript cases,
	 * but compatibility with old code requires that the length
	 * parameter come after the text...
	 */
	fprintf (f,
		 "%c %s L__%d",
		 (showType == emit_decls) ? ';' : ',',
		 (showType != emit_names) ? cTypeName[t_int] : "",
		 tok->ppos) ;
    }
    
    if  (finalDelim)
	fprintf (f, "%c ", (showType == emit_decls) ? ';' : ',');
}   /* printTypedParm() */


void printStringDecl ()
{
    char	*s = psbuf ;
    int		 n ;
    
    
    /*
     * Emit the tokenized PostScript string.
     */
    if  (psbufused > 1)  {
	switch  (output_style) {
	case style_const_strings:
	    printf ("extern CONST unsigned char _CPS_%.*s[];\n",
		    thisproc->len, thisproc->token);
	    fprintf (initfile, "CONST ") ;
	    break ;
	    
	case style_macros:
	case style_portable_functions:
	    fprintf (initfile, "static CONST ") ;
	    break ;
	    
	case style_ansi_functions:
	case style_cplus_functions:
	case style_inline_functions:
	    fprintf (initfile, "const ") ;
	    /* Fall into default */
	    
	    default:	fprintf(initfile, "static ") ;
	}
	
	fprintf(initfile, "unsigned char _CPS_%.*s[] = ",
		thisproc->len, thisproc->token);
	
	if  ((psbufused < maxstrconst) || printasstring)  {
	    fputc ('"', initfile) ;
	    for  (n = psbufused  ;  n > 0  ;  --n)  {
		register    c = *s++;
		
		if  ((c < ' ') || (c >= 0177) || (c == '\\') || (c == '"'))
		{
		    putc('\\', initfile) ;
		    
		    switch (c) {
		    case '\n':
			putc('n', initfile);
			break;
			
		    case '\t':
			putc('t', initfile);
			break;
			
			default:
			putc(((c >> 6) & 3) + '0', initfile);
			putc(((c >> 3) & 7) + '0', initfile);
			putc((c & 7) + '0', initfile);
		    }
		} else putc (c, initfile) ;
	    }
	    fputc ('"', initfile) ;
	} else {
	    int          cols = 20 ;
	    char	*s = psbuf ;
	    
	    fprintf(initfile, "{\n");
	    for  (n = psbufused  ;  n >= 0  ;  --n)  {
		if (cols <= 0) {
		    fputc('\n', initfile);
		    cols = 20;
		}
		cols--;
		fprintf(initfile, "%3d,", *s++ & 0xFF);
	    }
	    fprintf(initfile, "\n}");
	}
	fprintf(initfile, ";\n");
    }
}   /* printStringDecl */


closeproc()
{
    register struct token	**p, **p2;
    register char		 *s;
    register int		  n;
    int /*bool*/		  doingMacros;
    int /*bool*/		  last;
    static CONST char		 *Eol = "\n";
    FILE			 *bodyFile;
    
    
    
    if  (!inprocdef)				return ;
    if  (needspace)				addpstr (" ", 1) ;
    
    doingMacros = FALSE ;
    
    /*
     * Write the Function header(s) or macro prototype.
     */
    p = parmlist ;
    switch (output_style) {
    case style_macros:
    case style_const_strings:
	doingMacros = TRUE ;
	bodyFile = stdout ;
	Eol = "\\\n" ;
	printStringDecl () ;
	fprintf (stdout, "#define %.*s(", thisproc->len, thisproc->token) ;
	
	if  (file_selection != file_constant) {
	    fprintf (stdout, "%s", fileParm) ;
	    if  (p < parmtop)	fprintf (stdout, ", ") ;
	}
	
	while  (p < parmtop)  {
	    p2 = p++;
	    printTypedParm (stdout, *p2, emit_names, p < parmtop) ;
	}
	fprintf (stdout, ")\t") ;
	break ;
	
    case style_old_functions:
	bodyFile = initfile ;
	
	fprintf (stdout,   "\nvoid %.*s ();", thisproc->len, thisproc->token) ;
	fprintf (initfile, "\nvoid %.*s (",   thisproc->len, thisproc->token) ;
	
	if  (file_selection != file_constant) {
	    fprintf (initfile, fileParm) ;
	    if  (p < parmtop)	fprintf (initfile, ", ") ;
	}
	
	while  (p < parmtop)  {
	    p2 = p++;
	    printTypedParm (initfile, *p2, emit_names, p < parmtop) ;
	}
	fprintf (initfile, ")") ;
	
	if  (file_selection != file_constant) {
	    fprintf (initfile, "\n\t%s%s;", fileType, fileParm) ;
	}
	
	p = parmlist ;
	while  (p < parmtop)  {
	    p2 = p++;
	    fprintf (initfile, "\n\t") ;
	    printTypedParm (initfile, *p2, emit_decls, TRUE) ;
	}
	fprintf (initfile, "\n{\n    ") ;
	fprintf (stdout, Eol) ;
	break ;
	
    case style_portable_functions:
	bodyFile = initfile ;
	
	fprintf (stdout,
		 "\nEXTERN_FUNCTION (void %.*s, (",
		 thisproc->len,
		 thisproc->token) ;
	fprintf (initfile, "\nvoid %.*s (", thisproc->len, thisproc->token) ;
	
	if  (file_selection != file_constant) {
	    fprintf (stdout,   "%s%s", fileType, fileParm) ;
	    fprintf (initfile, "%s", fileParm) ;
	    if  (p < parmtop)	{
		fprintf (stdout,   ", ") ;
		fprintf (initfile, ", ") ;
	    }
	} else if  (p == parmtop)	fprintf (stdout, "_VOID_") ;
	
	while  (p < parmtop)  {
	    p2 = p++;
	    printTypedParm (stdout,   *p2, emit_prototype, p < parmtop) ;
	    printTypedParm (initfile, *p2, emit_names,	   p < parmtop) ;
	}
	fprintf (stdout, "));") ;
	fprintf (initfile, ")") ;
	
	if  (file_selection != file_constant) {
	    fprintf (initfile, "\n\t%s%s;", fileType, fileParm) ;
	}
	
	p = parmlist ;
	while  (p < parmtop)  {
	    p2 = p++;
	    fprintf (initfile, "\n\t") ;
	    printTypedParm (initfile, *p2, emit_decls, TRUE) ;
	}
	fprintf (initfile, "\n{\n    ") ;
	fprintf (stdout, Eol) ;
	
	break ;
	
    case style_ansi_functions:
    case style_cplus_functions:
	bodyFile = initfile ;
	
	fprintf (stdout,   "\nvoid %.*s (", thisproc->len, thisproc->token) ;
	fprintf (initfile, "\nvoid %.*s (", thisproc->len, thisproc->token) ; 
	if  (file_selection != file_constant) {
	    fprintf (stdout,   "%s%s", fileType, fileParm) ;
	    fprintf (initfile, "%s%s", fileType, fileParm) ;
	    if  (p < parmtop)	{
		fprintf (stdout,   ", ") ;
		fprintf (initfile, ", ") ;
	    }
	} else if  (p == parmtop) {
	    fprintf (stdout,   "void") ;
	    fprintf (initfile, "_VOID_") ;
	}
	
	while  (p < parmtop)  {
	    p2 = p++;
	    printTypedParm (stdout, *p2, emit_prototype, p < parmtop);
	    printTypedParm (initfile, *p2, emit_prototype, p < parmtop) ;
	}
	fprintf (stdout, ");") ;
	fprintf (initfile, ")\n{\n    ") ;
	fprintf (stdout, Eol) ;
	
	break ;
	
    case style_inline_functions:
	bodyFile = initfile ;
	
	fprintf (initfile,
		 "\nstatic inline void %.*s (",
		 thisproc->len,
		 thisproc->token) ;
	
	if  (file_selection != file_constant) {
	    fprintf (initfile, "%s%s", fileType, fileParm) ;
	    if  (p < parmtop)	fprintf (initfile, ", ") ;
	} else if  (p == parmtop)	fprintf (initfile,   "void") ;
	
	while  (p < parmtop)  {
	    p2 = p++;
	    printTypedParm (initfile, *p2, emit_prototype, p < parmtop) ;
	}
	fprintf (initfile, ");\n{\n    ") ;
	
	break ;
    }
    
    
    if  (! doingMacros) {
	printStringDecl () ;
	fprintf (initfile, "\n    ") ;
    }
    else if  ((rettop != retlist) || havepacketid)	printf ("(") ;
    
    /*
     * Emit the code which spits PostScript out the wire.
     */
    if  (psbufused > 0)  {
	if  ((psbufused == 1)  &&  (argtop == arglist)) {
	    fprintf(bodyFile,
		    "psio_putc('\\%o', %s)",
		    psbuf[0] & 0xff,
		    outFile);
	} else {
	    n = psbufused;
	    s = psbuf;
	    fprintf(bodyFile, "pprintf (%s, _CPS_%.*s, %d",
		    outFile,
		    thisproc->len, thisproc->token,
		    psbufused) ;
	    for (p = arglist; p < argtop; p++) {
		if  (((*p)->param == t_cstring)		||
		     ((*p)->param == t_cwstring)	||
		     ((*p)->param == t_cpostscript)  )
		    fprintf (bodyFile, ", L__%d", (*p)->ppos);
		
		if  ((*p)->usage >= PU_IN_OUT)
		    fprintf (bodyFile, ",%s\t*", Eol) ;
		else
		    fprintf (bodyFile, ",%s\t", Eol) ;
		
		if  ((*p)->kind == k_usertok) {
		    fprintf (bodyFile, "%.*s_token", (*p)->len, (*p)->token);
		} else if  ((*p)->kind == k_literal) {
		    fprintf (bodyFile,
			     "gettext(\"%.*s\")",
			     (*p)->len - 2,
			     (*p)->token + 1) ;
		} else if  (doingMacros)  {
		    fprintf (bodyFile, "P__%d", (*p)->ppos);
		} else fprintf (bodyFile, "%.*s", (*p)->len, (*p)->token);
	    }
	    fprintf (bodyFile, ")");
	}
	if  (doingMacros) {
	    if  ((rettop != retlist) || havepacketid)
		fprintf (bodyFile, ",%s", Eol) ;
	} else fprintf (bodyFile, ";\n") ;
    }
    
    
    /*
     * Emit the code which waits for the tag to come back
     */
    if (havepacketid) {
	if  (! doingMacros) {
	    if  (rettop == retlist)	fprintf (bodyFile, "    (void)") ;
	    else			fprintf (bodyFile, "    if  (") ;
	} else if  (rettop != retlist)	fprintf (bodyFile, "((") ;
	else				fprintf (bodyFile, "(") ;
	
	if  (psbufused > 0) {
	    fprintf (bodyFile,
		     "ps_checkfor (%s, PSIO_WAIT_TAG, ",
		     inFile) ;
	} else fprintf (bodyFile, "ps_lookingat (%s, ", inFile) ;
	
	if (packet->kind == k_fract)	{
	    fprintf (bodyFile, "%d", packet->value >> 16) ;
	} else if (doingMacros) {
	    fprintf (bodyFile, "P__%d", packet->ppos) ;
	} else fprintf (bodyFile, "%.*s", packet->len, packet->token) ;
	
	if  (doingMacros || (rettop != retlist)) {
	    fprintf (bodyFile, ") > 0)%s", Eol) ;
	} else fprintf (bodyFile, ");%s", Eol) ;
    }
    
    /*
     * Emit the code which reads the results from the wire.
     */
    if (rettop != retlist) {
	if  (havepacketid && doingMacros)	fprintf (bodyFile, " && (") ;
	else					fprintf (bodyFile, "\t") ;
	
	fprintf (bodyFile, "pscanf (%s, ", inFile);
	/*
	 * Bypass some c++ (and acc) brain damage:
	 * 	literal strings are -signed- char *
	 */
	switch (output_style) {
	case style_macros:
	case style_portable_functions:
	case style_const_strings:
	    fprintf (bodyFile, "(CONST unsigned char *)") ;
	    break ;
	    
	case style_ansi_functions:
	case style_cplus_functions:
	case style_inline_functions:
	    fprintf (bodyFile, "(const unsigned char *)") ;
	    break ;
	    
	    default:
	    fprintf (bodyFile, "(unsigned char *)") ;
	}
	
	fputc ('"', bodyFile) ;
	for  (p = retlist; p < rettop; p++) {
	    switch ((*p)->param) {
	    case t_boolean:
		fprintf (bodyFile, "b");
		break;
	    case t_int:
		fprintf (bodyFile, "d");
		break;
	    case t_fixed:
		fprintf (bodyFile, "e");
		break;
	    case t_float:
		fprintf (bodyFile, "f");
		break;
	    case t_double:
		fprintf (bodyFile, "F");
		break;
	    case t_image:
		fprintf (bodyFile, "i");
		break;
	    case t_string:
		fprintf (bodyFile, "s");
		break;
	    case t_cstring:
		fprintf (bodyFile, "*s");
		break;
	    case t_wstring:
		fprintf (bodyFile, "w");
		break;
	    case t_cwstring:
		fprintf (bodyFile, "*w");
		break;
	    case t_postscript:
		fprintf (bodyFile, "p");
		break;
	    case t_cpostscript:
		fprintf (bodyFile, "*p");
		break;
		default:
		fprintf(stderr, "Error: CPS can not currently return %.*s\n",
			(*p)->len, (*p)->token);
		error_seen = TRUE ;
	    }
	}
	fprintf (bodyFile, "\"");
	
	for (p = retlist; p < rettop; p++) {
	    if  (((*p)->param == t_cstring)	||
		 ((*p)->param == t_cwstring)	||
		 ((*p)->param == t_cpostscript))
	    {
		fprintf (bodyFile, ", L__%d", (*p)->ppos) ;
	    }
	    if  (doingMacros)	fprintf (bodyFile, ", P__%d", (*p)->ppos);
	    else fprintf (bodyFile, ", %.*s",  (*p)->len, (*p)->token) ;
	}
	fprintf (bodyFile, ")") ;
	if  (doingMacros) {
	    if  (havepacketid)	fprintf (bodyFile, ", 1)") ;
	} else fprintf (bodyFile, ";\n") ;
    }
    
    if  (doingMacros) {
	if  (rettop != retlist) fprintf (bodyFile, ")") ;
	if  (havepacketid)	fprintf (bodyFile, ")") ;
    }
    if  (! doingMacros)	fprintf (bodyFile, "}\n") ;
    else		fprintf (bodyFile, "\n\n") ;
    
    needspace	 = FALSE ;
    inprocdef	 = FALSE ;
    psbufused	 = 0 ;
    havepacketid = 0 ;
    clean_params (root) ;
}   /* closeproc() */


print_syntax(msg)
    char       *msg;
{
    fprintf(stderr, "Syntax error at line %d, found by %s\n", lineno, msg);
    tokenmask = ct_single;
    error_seen++;
}

print_syntax_at(n)
{
    fprintf(stderr, "Syntax error at line %d, found by %d\n", lineno, n);
    tokenmask = ct_single;
    error_seen++;
}

check_C_name(t)
    register struct token *t;
{
    register char *s = t->token;
    register    n = t->len;
    if (isalpha(*s))
	while ((isalnum(*s) || (*s == '_')) && (--n > 0));
    if (n != 0) {
	fprintf(stderr, "\"%.*s\" isn't a legal C identifier, at line %d\n",
		t->len, t->token, lineno);
	error_seen++;
    }
}


static void
    enc_fract (n)
register n;
{
    register    an;
    register    fractbytes = 2 << 2;
    
    
    if  ((n & 0377) == 0)  {
	n >>= 8 ;
	fractbytes -= 1 << 2 ;
    }
    
    if  ((n & 0377) == 0)  {
	n >>= 8 ;
	fractbytes -= 1 << 2 ;
    }
    
    an = n;
    if  (an < 0)	an = -an ;
    
    if  (an < 128)  {
	addpch (enc_int + fractbytes) ;
    } else {
	if  (an < (1 << 15))  {
	    addpch(enc_int + fractbytes + 1);
	} else {
	    if  (an < (1 << 23))  {
		addpch(enc_int + fractbytes + 2);
	    } else {
		addpch(enc_int + fractbytes + 3);
		addpch(n >> 24);
	    }
	    
	    addpch(n >> 16);
	}
	addpch(n >> 8);
    }
    addpch(n);
}   /* enc_fract() */


static void
    emit_sys_token (name)
char	*name;
{
    register struct token	*tok;
    
    
    tok = lookup (name, strlen(name)) ;
    /* fprintf (stderr, "<%s> = %#o\n", name, tok->value) ; */
    
    if  (tok->value < 32)  {
	addpch (tok->value + enc_syscommon) ;
    } else {
	addpch (enc_syscommon2) ;
	addpch (tok->value - 32) ;
    }
}   /* emit_sys_token() */



struct token *
    read_usertoken()
{
    struct token	*t ;
    
    
    if (gettoken() >= 0) {
	t = lookup(token, tokenlen);
	
	switch  (t->kind)  {
	case k_fract:
	    enc_fract(t->value);
	    break;
	    
	case k_normal:
	case k_systok:
	    if  (t->token[0] == '/')  {
		addppstr(token, tokenlen);
		addpch(' ');
	    } else {
		addpch('/');
		addppstr(token, tokenlen);
		addpch(' ');
		emit_sys_token ("cvx") ;
	    }
	    break;
	    
	case k_usertok:
	    fprintf(stderr,
		    "Duplicate usertoken: \"%.*s\" at line %d\n",
		    tokenlen, token, lineno) ;
	    error_seen = TRUE ;
	    return NULL ;
	    
	case k_string:
	case k_keyword:
	    fprintf(stderr,
		    "Illegal usertoken: \"%.*s\" at line %d\n",
		    tokenlen, token, lineno) ;
	    error_seen = TRUE ;
	    return NULL ;
	}
	
	return t ;
    }
    
    return NULL ;
}   /* read_usertoken() */



void
    readfile (thisin)
FILE       *thisin;
{
#define syntax() {print_syntax_at(__LINE__);goto restart;}
    
    if  (thisin == (FILE *)NULL)	return;
    
    input = thisin ;
    
    restart:
    while (gettoken() >= 0) {
	register struct token *t = tokent;
	if  (t->param)  {
	    switch (t->param) {
	    case t_boolean:	addpstr("%b",  2); 	break;
	    case t_image:	addpstr("%c",  2); 	break;
	    case t_int:		addpstr("%d",  2); 	break;
	    case t_fixed:	addpstr("%e",  2);	break;
	    case t_float:	addpstr("%f",  2);	break;
	    case t_double:	addpstr("%F",  2);	break;
	    case t_usertoken:	addpstr("%u",  2);	break;
	    case t_string:	addpstr("%s",  2);	break;
	    case t_cstring:	addpstr("%*s", 3);	break;
	    case t_wstring:	addpstr("%w",  2);	break;
	    case t_cwstring:	addpstr("%*w", 3);	break;
	    case t_cpostscript:
		if  (needspace)	 addpstr(" ", 1) ;
		addpstr("%*p", 3);
		break;
	    case t_postscript:
		if  (needspace)	 addpstr(" ", 1) ;
		addpstr ("%p", 2) ;
		break ;
	    }
	    
	    *argtop++ = t;
	    needspace =  ((t->param == t_postscript)  ||
			  (t->param == t_cpostscript)) ;
	} else {
	    switch (t->kind)
	    {
	    case k_normal:
		if  (!inprocdef)	syntax  () ;
		if  (needspace)		addpstr (" ", 1) ;
		addppstr (token, tokenlen) ;
		needspace = TRUE ;
		break ;
		
	    case k_keyword:
		switch  (t->value)  {
		case v_cdef:		/* cdef */
		    closeproc();
		    tokenmask = ct_single | ct_plist;
		    rettop = retlist;
		    ppos = 0;
		    if  (gettoken() < 0)		syntax () ;
		    
		    argtop = arglist;
		    parmtop = parmlist;
		    t = tokent;
		    check_C_name(t);
		    thisproc = t;
		    if  ((gettoken() < 0) || (token[0] != '('))	syntax();
		    if  (gettoken() < 0)			syntax();
		    if  (token[0] != ')')  {
			while  (1)  {
			    register pType	type;
			    
			    for  (type = t_int ;
				  (int) type < (int) t_max ;
				  type++ )
			    {
				if  (ttab[(int) type] == tokent)	break;
			    }
			    
			    if  (type == t_max)		type = t_int ;
			    else if  (gettoken() < 0)	syntax() ;
			    
			    tokent->param = type ;
			    tokent->ppos = ppos++ ;
			    *parmtop++ = tokent ;
			    check_C_name(tokent) ;
			    if  (gettoken() < 0)	syntax() ;
			    if  (token[0] == ')')	break ;
			    if  (token[0] != ',')	syntax() ;
			    if  (gettoken() < 0)	syntax() ;
			}
		    }
		    inprocdef = 1;
		    
		    tokenmask = ct_single;
		    break;
		case v_systok:	/* systok */
		    closeproc();
		    if (gettoken() >= 0) {
			t = lookup(token, tokenlen);
			t->kind = k_systok;
			t->value = sysindex++;
		    }
		    break;
		case v_usertok:	/* usertok */
		    if (usertokcompilemode) {
			if  (t = read_usertoken())  {
			    t->kind = k_usertok ;
			    t->value = ps_next_user_token++ ;
			    enc_fract (t->value << 16) ;    /* usertoken # */
			    emit_sys_token ("setfileinputtoken") ;
			    needspace = FALSE ;
			}
		    } else {
			closeproc();
			if (gettoken() >= 0) {
			    t = lookup(token, tokenlen);
			    check_C_name(t);
			    t->kind = k_usertok;
			    
			    /*
			     * Write the variable declaration for the
			     * user token to the .h file.  This is
			     * identical for all output modes which
			     * recognize usertokens; except for
			     * usertokcompilemode (-C), handled above.
			     */
			    printf("int %.*s_token;\n", tokenlen, token);
			}
		    }
		    break;
		    
		case v_c_only:	/* C: */
		    closeproc();
		{
		    register    c;
		    register FILE *f = input;
		    while ((c = getc(f)) <= ' ');
		    while (c != '\n' && c != EOF) {
			putchar(c);
			c = getc(f);
		    }
		    putchar('\n');
		    lineno++;
		}
		    break;
		    
		case v_returns:	/* => */
		    handle_output_spec();
		    break ;

		case v_gettext:	/* gettext */
		    /*
		     * Since it didn't occur directly after a literal
		     * string, just pass it on through.
		     */
		    addpstr ("gettext", 7) ;
		    needspace = TRUE ;
		    break ;
		    
		}   /* switch (t->value) */
		break;
		
	    case k_systok:
		if (t->value < 32)
		    addpch(t->value + enc_syscommon);
		else {
		    addpch(enc_syscommon2);
		    addpch(t->value - 32);
		}
		needspace = FALSE;
		break;
		
	    case k_usertok:
		if (usertokcompilemode) {
		    if (t->value < 32)
			addpch(t->value + enc_usercommon);
		    else {
			addpch(enc_lusercommon + (((t->value - 32) >> 8) & 3));
			addpch((t->value - 32) & 0xff);
		    }
		}
		else {
		    addpstr("%u", 2);
		    *argtop++ = t;
		}
		needspace = FALSE;
		break;
		
	    case k_string:
	    {
		int	 stringLen = tokenlen ;
		char	*stringToken = (char *) malloc (tokenlen);
		
		memcpy (stringToken, token, tokenlen) ;
		if  ((! localize_literals)		||
		     (gettoken() < 0)			||
		     (tokent->kind != k_keyword)	||
		     (tokent->value != v_gettext) )
		{
		    /*
		     * Output the string and re-examine the following token.
		     */
		    reusetoken = localize_literals ;
		    
		    if (stringLen < 16 + 2)
			addpch(enc_short_string + stringLen - 2);
		    else {
			if (stringLen >= (1 << 8) + 2) {
			    if (stringLen >= (1 << 16) + 2) {
				addpch(enc_string + 3);
				addpch((stringLen - 2) >> 24);
				addpch((stringLen - 2) >> 16);
			    }
			    else
				addpch(enc_string + 1);
			    addpch((stringLen - 2) >> 8);
			}
			else
			    addpch(enc_string);
			addpch(stringLen - 2);
		    }
		    addppstr(stringToken + 1, stringLen - 2);
		    needspace = FALSE;
		    
		    free (stringToken) ;
		    stringToken = (char *) NULL ;
		} else {
		    /* output gettext() form */
		    addpstr ("%s", 2) ;
		    t->kind = k_literal ;
		    *argtop++ = t ;
		}
	    }
		break;
		
	    case k_fract:
		enc_fract(t->value);
		break;
		
	    }	/* switch  (t->kind) */
	}   /* if  (t->param) */
    }   /* while (...) */
#undef syntax
}   /* readfile() */


/*
 * Read and tokenize a normal NeWS/PostScript file, and write the output
 * to stdout.  This is a simplified form of readfile() which does not
 * handle cdefs, and which writes it's output immediatly.
 */
void
do_compile (thisin)
    FILE       *thisin;
{
    if  (thisin == (FILE *)NULL)	return;
    
    input = thisin ;

restart:    		/* Used by syntax() macro */
    while  (gettoken() >= 0)  {
	register struct token	*t = tokent;
	
	switch  (t->kind)  {
	case k_normal:
	    if  (needspace)	addpstr (" ", 1) ;
	    addppstr (token, tokenlen) ;
	    needspace = TRUE ;
	    break ;
	    
	case k_keyword:
	    switch  (t->value)  {
	    case 1:	/* systok */
		closeproc();
		if (gettoken() >= 0) {
		    t = lookup(token, tokenlen);
		    t->kind = k_systok;
		    t->value = sysindex++;
		}
		break;
	    case 2:	/* usertok */
		if  (t = read_usertoken())  {
		    t->kind = k_usertok ;
		    t->value = ps_next_user_token++ ;
		    enc_fract (t->value << 16) ;	/* usertoken # */
		    emit_sys_token ("setfileinputtoken") ;
		    needspace = FALSE ;
		}
		
		break;
	    }
	    
	    break;
	    
	case k_systok:
	    if  (t->value < 32)  {
		addpch(t->value + enc_syscommon);
	    } else {
		addpch(enc_syscommon2);
		addpch(t->value - 32);
	    }
	    needspace = FALSE;
	    break;
	    
	case k_usertok:
	    if  (t->value < 32)  {
		addpch (t->value + enc_usercommon) ;
	    } else {
		addpch (enc_lusercommon + (((t->value - 32) >> 8) & 3)) ;
		addpch ((t->value - 32) & 0xff) ;
	    }

	    needspace = FALSE;
	    break;
	    
	case k_string:
	    if  (tokenlen < 16 + 2)  {
		addpch(enc_short_string + tokenlen - 2);
	    } else {
		if  (tokenlen >= (1 << 8) + 2)  {
		    if  (tokenlen >= (1 << 16) + 2)  {
			addpch (enc_string + 3) ;
			addpch ((tokenlen - 2) >> 24) ;
			addpch ((tokenlen - 2) >> 16) ;
		    } else addpch (enc_string + 1) ;
		    
		    addpch ((tokenlen - 2) >> 8) ;
		} else addpch (enc_string) ;
		
		addpch (tokenlen - 2) ;
	    }
	    
	    addppstr (token + 1, tokenlen - 2) ;
	    needspace = FALSE ;
	    break ;
	    
	case k_fract:
	    enc_fract (t->value) ;
	    break ;
	}

	if  (psbufused > 0)  {
	    fwrite (psbuf, psbufused, 1, stdout) ;
	    psbufused = 0 ;
	}
    }
}   /* do_compile() */


void
handle_output_spec()
{
    tokenmask = ct_single | ct_plist;
    
    if  (gettoken() < 0)  {
Syntax: print_syntax("=>");
	return;
    };
    
    if  ((tokent->kind == k_fract)  ||  (tokent->param == t_int))  {
	packet = tokent;
	havepacketid = 1;
	if (gettoken() < 0)
	    return;
    }
    
    if  (tokent->kind == k_keyword) {
	reusetoken++;
	return;
    }
    
    if  (token[0] != '(')	goto Syntax;
    
    while  (TRUE)  {
	if (gettoken() < 0)	goto Syntax;
	if (token[0] == ')')	break;
	
	*rettop++ = tokent;
	if (!tokent->param) {
	    fprintf(stderr,
		    "Return value '%.*s' should be declared as a parameter at line %d\n",
		    tokenlen, token, lineno);
	    error_seen++;
	}
	
	switch  (tokent->usage) {
	case PU_NOT_USED:	tokent->usage = PU_OUT ;	break ;
	case PU_IN:		tokent->usage = PU_IN_OUT ;	break ;
	Default:		break ;
	}
	
	if  (gettoken() < 0)	goto Syntax;
	if  (token[0] == ')')	break;
	if  (token[0] != ',')	goto Syntax;
    }
    
    tokenmask = ct_single;
}   /* handle_output_spec() */


static void
parse_args (argc, argv)
    int		  argc;
    char	**argv;
{
    program = argv[0] ;
    
    while  (--argc > 0)  {
	if  (**++argv == '-')  {
	    switch  (argv[0][1])  {
	    case 'c':		/* Tokenize a pure PostScript file */
		compilemode++ ;
		skip_to_percent = (argv[0][2] == '%') ;

		/*
		 * We should probably issue a message; but it isn't worth
		 * the overhead to keep track of whether the localize_literals
		 * flag was set explicitly, or defaulted to TRUE.
		 */
		localize_literals = FALSE ;

		break ;
		
	    case 'C':		/* Tokenize pure PS file with usertokens */
		usertokcompilemode++ ;
		skip_to_percent = (argv[0][2] == '%') ;

		/*
		 * We should probably issue a message; but it isn't worth
		 * the overhead to keep track of whether the localize_literals
		 * flag was set explicitly, or defaulted to TRUE.
		 */
		localize_literals = FALSE ;

		break ;
		
	    case 'I':		/* Add include directory to cpp search path */
	    case 'D':		/* Add cpp macro definition */
		*cpptop++ = argv[0];
		break;
		
	    case 'i':		/* Generate .c file with char arrays */
		if  (output_style != style_default) {
		    fprintf (stderr,
			     "Multiple output styles specified\n") ;
		    exit (1) ;
		}
		output_style = style_const_strings ;
		seperateinit = 1;

		break;

	    case 'f':		/* Specify connection file method */
		argv++;
		argc--;

		if  (file_selection != file_constant) {
		    fprintf (stderr,
			     "Multiple file specification parameters\n") ;
		    exit (1) ;
		}

		if  (strcoll (*argv, "current") == 0) {
		    file_selection = file_constant ;
		    fileType	   = "" ;
		    fileParm	   = "" ;
		    outFile	   = "PostScript" ;
		    inFile	   = "PostScriptInput" ;
		} else if  (strcoll (*argv, "wire") == 0) {
		    file_selection = file_wire ;
		    fileType	   = "wire_Wire " ;
		    fileParm	   = "The__Wire" ;
		    outFile	   = "wire_PSoutput (The__Wire)" ;
		    inFile	   = "wire_PSinput (The__Wire)" ;
		} else if  (strcoll (*argv, "psfile") == 0) {
		    file_selection = file_psfile ;
		    fileType	   = "PSFILE *" ;
		    fileParm	   = "The__File" ;
		    outFile	   = "psio_getassoc(The__File)" ;
		    inFile	   = "The__File" ;
		} else {
		    fprintf (stderr,
			     "Unrecognized file specification `%s'\n",
			     *argv) ;
		    exit (1) ;
		}
		     
		break ;

	    case 'l':		/* Optimize `(literal) gettext' sequences */
	    {
		int	newVal = TRUE ;
		
		if  (argv[0][2] != (char) NULL) {
		    if  ((argv[0][2] != 'o')	||
			 ((argv[0][3] != 'n') && (argv[0][3] != 'f')))
		    {
			fprintf (stderr,
				 "Unrecognized -l modifier (%s)\n",
				 *argv) ;
		    } else newVal = argv[0][3] == 'n' ;
		}
		
		if  (newVal  &&  (compilemode || usertokcompilemode)) {
		    fprintf (stderr,
			     "Warning: Incompatable parameters: -c or -C overrides -l\n");
		} else localize_literals = newVal ;
	    }
		break ;


	    case 'm':		/* Multi-byte-char <=> wide-char conversion */
		convert_wstrings = TRUE;
		break ;

	    case 'n':		/* Do not generate include for psmacros.h */
		adddefs = 0;
		break;

	    case 'o':		/* Select output style */
		argv++;
		argc--;
		
		if  (output_style != style_default) {
		    fprintf (stderr,
			     "Multiple output styles specified.\n",
			     *argv) ;
		    exit (1) ;
		}
		
		if  (strcoll (*argv, "macros") == 0)  {
		    output_style = style_macros;
		} else if (strcoll (*argv, "conststr") == 0)  {
		    output_style = style_const_strings;
		} else if (strcoll (*argv, "ansi") == 0)  {
		    output_style = style_ansi_functions;
		} else if (strcoll (*argv, "c++") == 0)  {
		    output_style = style_cplus_functions;
		} else if (strcoll (*argv, "inline") == 0)  {
		    output_style = style_inline_functions;
		} else if (strcoll (*argv, "functions") == 0)  {
		    output_style = style_old_functions;
		} else if (strcoll (*argv, "portable") == 0)  {
		    output_style = style_portable_functions;
		} else {
		    fprintf (stderr,
			     "Unrecognized output style `%s'\n",
			     *argv) ;
		    exit (1) ;
		}
		break ;
		
	    case 'p':		/* Ignore obsolete parameter and arg word */
		argv++;
		argc--;
		break;
		
	    case 's':		/* Specify char.vs.decimal array threshold */
		if (argv[0][2] == '\0') {
		    printasstring++;
		    break;
		}
		else if (isdigit(argv[0][2])) {
		    maxstrconst = atoi(argv[0] + 2);
		    printasstring = 0;
		    break;
		}
		/* NO BREAK:  -s must be alone or followed by a number */
	    default:
		fprintf(stderr, "%s: bad switch: %s\n", program, *argv);
		error_seen = TRUE;
		break;
	    }
	} else if (filename != 0) {
	    fprintf(stderr, "%s: only one input file allowed; %s ignored\n",
		    program, argv[0]);
	    error_seen = TRUE;
	} else
	    filename = argv[0];
    }

    if  (output_style == style_default)		output_style = style_macros ;

    if  ((! filename) &&
	 ((output_style == style_const_strings)		||
	  (output_style == style_ansi_functions)	||
	  (output_style == style_old_functions)		||
	  (output_style == style_portable_functions)	||
	  (output_style == style_cplus_functions)) )
    {
	fprintf (stderr, "Selected output style requires a filename.\n") ;
	exit (1) ;
    }
}   /* parse_args() */


static void
fork_cpp (mainin)
    FILE	**mainin;
{
    int         cppfd[2];
    int		child;



    *cpptop = 0;

    if (filename && (*mainin = fopen(filename, "r")) == 0) {
	fprintf(stderr, "%s: Can't read %s\n", program, filename);
	exit(1);
    }
    if (pipe(cppfd) < 0) {
	fprintf(stderr, "%s: Can't create pipe.\n", program);
	exit(1);
    }
    
    child = FORK ();
    if (child == 0) {
	dup2(fileno(*mainin), 0);
	dup2(cppfd[1], 1);
	close(cppfd[0]);
	close(cppfd[1]);
	execv(CPP, cpplist);
	write(2, "Can't exec /lib/cpp.\n", 21);
	_exit(1);
    } else if (child == -1) {
	fprintf(stderr, "%s: Can't fork.\n", program);
	exit(1);
    }

    dup2(cppfd[0], fileno(*mainin));
    close(cppfd[1]);
    close(cppfd[0]);
}   /* fork_cpp() */


static void
open_files()
{
    char        	 backup[100];
    int			 len;
    int /*bool*/	 needInclude = FALSE ;
    register char	*s, *st;


    st = rindex (filename, '/') ;
    if  (st == NULL)	st = filename ;
    else st++ ;			/* Point past the '/' */

    s = rindex (st, '.') ;
    if  (s == NULL)  {
	len = strlen (st) ;
	s = st + len ;
    } else len = s - st ;

    /*
     * We really should dynamically allocate outfile and backup to
     * make sure that we have enough room, but let's take the lazy route.
     */
    if  (len > (sizeof(outfile) - 10))  {
	fprintf (stderr, "Filename too long. <%s>\n", st) ;
	exit (1) ;
    }

    strncpy (outfile, st, len) ;
    s = &outfile[len] ;
    *s++ = '.' ;
    st = s ;

    /*
     * Open the .c or .cc file on initfile, if necessary.
     */
    switch  (output_style) {
    case style_cplus_functions:
	*st++ = 'c' ;
	/* Fall into ansi/conststr mode processing */
	
    case style_const_strings:
    case style_old_functions:
    case style_portable_functions:
    case style_ansi_functions:
	*st++ = 'c' ;
	*st = (char) NULL ;
	
	(void) sprintf (backup, "%s.BAK", outfile);
	rename (outfile, backup);
	
	if  ((initfile = fopen(outfile, "w")) == 0) {
	    fprintf (stderr, "%s: Can't create %s\n", program, outfile) ;
	    exit (1) ;
	}
	
	fprintf (initfile,
		 warning,
		 (output_style == style_const_strings)
		 	? "initializations"
		 	: "functions",
		 filename);

	if  (adddefs) {
	    fputs("#ifndef PSMACROS_H\n", initfile) ;
	    fputs("#include <NeWS/psmacros.h>\t\t/* standard cdef macros */\n",
		  initfile) ;
	    fputs("#endif\n\n", initfile) ;
	}
	needInclude = (output_style != style_const_strings) ;
	
	break ;
	
    case style_macros:
    case style_inline_functions:
	/* No second output file */
	break ;
	
    default:
	fprintf (stderr, "SNARK in open_files()\n") ;
	exit (1) ;
    }

    /*
     * Now open the .h file on stdout.
     */
    *s++ = 'h';
    *s++ = 0;
    (void) sprintf (backup, "%s.BAK", outfile);
    rename (outfile, backup);
    if  (freopen(outfile, "w", stdout) == 0)  {
	fprintf (stderr, "%s: Can't create %s\n", program, outfile) ;
	exit (1) ;
    }
    
#ifndef NOHEADER
    printf (warning, "definitions", filename) ;
#endif

    if  (output_style == style_portable_functions)
	puts ("#include <portable/c_varieties.h>\n") ;

    switch (output_style) {
    case  style_const_strings:
    case  style_portable_functions:
	fprintf (initfile, "\n#if !defined(CONST)\n") ;
	fprintf (initfile, "#    if defined(__cplusplus) || defined(c_plusplus) || defined(__STDC__)\n");
	fprintf (initfile, "#\tdefine CONST\tconst\n");
	fprintf (initfile, "#    else\n#\tdefine CONST\n#    endif\n") ;
	fprintf (initfile, "#endif\n\n") ;

	/* Fall into style_macros */

    case  style_macros:
	puts ("\n#if !defined(CONST)");
	puts ("#    if defined(__cplusplus) || defined(c_plusplus) || defined(__STDC__)");
	puts ("#\tdefine CONST\tconst");
	puts ("#    else\n#\tdefine CONST\n#    endif\n#endif\n") ;
	
	break;

    default:
	break;
    }

    if  (file_selection == file_wire) {
	if  ((output_style != style_macros)		&&
	     (output_style != style_const_strings) )
	{
	    fprintf (initfile, "#include <wire/wire.h>\n\n") ;
	}
	puts ("#include <wire/wire.h>\n\n") ;
    }

	
    if  (needInclude)	fprintf (initfile, "#include \"%s\"\n\n", outfile) ;
}   /* open_files() */


main(argc, argv)
    char      **argv;
{
    FILE       *mainin = stdin;

    
    psbuf = (char *) malloc(psbufsize = 10);
    psbufused = 0;
    *cpptop++ = "cpp";
    *cpptop++ = "-C";
    *cpptop++ = "-P";
#ifndef PORTABLE
    *cpptop++ = "-undef";
#else
    /*
     * tacky way to get rid of prior definitions to cpp, but, this will work;
     * people PORTING cps may want to add other pre-defined names
     */
# ifdef unix
    *cpptop++ = "-Uunix";
# endif
# ifdef i386
    *cpptop++ = "-Ui386";
# endif
#endif /* PORTABLE */

    parse_args (argc, argv) ;
    
    initfile = stdout;
    fork_cpp (&mainin) ;

    if (filename)	open_files () ;
    
    token = (char *) malloc(tokensize = 100);
    {
	register char *p;
#define setype(str,type) for(p = str; *p; p++) chartype[*p + 1] |= type;
	setype("(", ct_str);
	setype("<", ct_hexstr);
	setype("[]{}%\\", ct_single);
	setype("(,)", ct_plist);
	setype(" \t\n\b\r\f", ct_ignore);
    }
#define settype(type,str) ttab[(int) type] = lookup(str, sizeof(str) - 1);
    settype (t_int,	    "int") ;
    settype (t_float,	    "float") ;
    settype (t_double,	    "double") ;
    settype (t_string,	    "string") ;
    settype (t_cstring,     "cstring") ;
    settype (t_wstring,     "wstring") ;
    settype (t_cwstring,    "cwstring") ;
    settype (t_postscript,  "postscript") ;
    settype (t_cpostscript, "cpostscript") ;
    settype (t_fixed,	    "fixed") ;
    settype (t_usertoken,   "token") ;
#if defined(ALLOW_NEW_TYPES)
    settype (t_boolean,	    "bool") ;
    settype (t_image,	    "image") ;
#endif
#undef settype
    
    if (compilemode || usertokcompilemode) {
	register    c;


	if  (skip_to_percent) {
	    /*
	     * Leave the first part of the file (up to the first comment
	     * line) intact for direct invocation from a shell.  This
	     * allows arbitrary direct invocation mechanisms including
	     * the classic csh `#!' hack.
	     */
	    while (((c = getchar()) != '%')  &&  (!feof(stdin))) {
		do
		    putchar (c) ;
		while  (((c = getchar()) != '\n')  &&  (c != EOF)) ;
		putchar (c) ;
	    }

	    /*
	     * Go ahead and eat the comment.
	     */
	    while  ((!feof(stdin))  &&  (getchar() != '\n')) ;
	} else {
	    /*
	     * If file starts with an octothorp, assume that it is the
	     * `#!/bin/psh' mechanism to allow direct invocation from the
	     * shell.  Keep the first line intact for the shell.
	     */
	    if ((c = getchar()) == '#') {
		do
		    putchar(c);
		while  (((c = getchar()) != '\n')  &&  (c != EOF));
		putchar(c);
	    } else ungetc (c, stdin) ;
	}
	
	if (usertokcompilemode) {
	    keyword("usertok", 2);
	    keyword("usertoken", 2);
	}
    } else {
	keyword("cdef", 0);
	keyword("systok", 1);
	keyword("systoken", 1);
	keyword("usertok", 2);
	keyword("usertoken", 2);
	keyword("C:", 3);
	keyword("=>", 4);
	keyword("gettext", 5);
    }
    
    {
	register char **p;
	for (p = magicnames; *p; p++) {
	    register struct token *t = lookup(*p, strlen(*p));
	    t->kind = k_systok;
	    t->value = sysindex++;
	}
    }
    
    if (compilemode || usertokcompilemode) {
	do_compile (mainin) ;
	if  (psbufused)		fwrite (psbuf, psbufused, 1, stdout) ;
	putchar ('\n') ;
    } else {
	if (adddefs) {
	    puts("\n") ;
	    puts("#ifndef PSMACROS_H") ;
	    puts("#include <NeWS/psmacros.h>\t\t/* standard cdef macros */");
	    puts("#endif") ;
	}

	readfile  (mainin) ;
	closeproc () ;
	
	if  ((output_style != style_macros)		&&
	     (output_style != style_inline_functions)	)
	{
	    fclose (initfile) ;
	}
    }

    exit (error_seen ? 1 : 0) ;
}   /* main() */
