/*      Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
        Sun considers its source code as an unpublished, proprietary
        trade secret, and it is available only under strict license
        provisions.  This copyright notice is placed here only to protect
        Sun in the event the source is deemed a published work.  Dissassembly,
        decompilation, or other means of reducing the object code to human
        readable form is prohibited by the license agreement under which
        this code is provided to the user or company in possession of this
        copy.

        RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the 
        Government is subject to restrictions as set forth in subparagraph 
        (c)(1)(ii) of the Rights in Technical Data and Computer Software 
        clause at DFARS 52.227-7013 and in similar clauses in the FAR and 
        NASA FAR Supplement.
 */

#ident   "@(#)field_parse.c 1.4 92/06/11 SMI"


/*
 * field_input, field_parse - routines to read and break down lines in a
 * standard control file
 *
 * The input file is assumed to be of a form:
 *
 *	xxxx;yyyy;zzzz
 *
 * where the ";" can be any delimiter other than newline, single quote,
 * double quote, NULL or "#".
 *
 * A field can contain embedded spaces or tabs. However, both leading and
 * trailing white space in a field is trimmed. If white space is needed at
 * either side of an entry, or a field contains the delimiter,
 * the field must be quoted. No newlines are allowed. Quoting is discussed
 * in more detail below.
 *
 * Consider reading a line from a standard "/etc/passwd" file:
 *
 *	george:qz6.xwVW:992:10:George Foreman:/home/george:/bin/csh
 *
 * This could be processed by:
 *
 *	char		*stringpp[7];
 *	field_parse(buffer, ':', 7, stringpp);
 *
 * On return, stringpp[2] would point to a null-terminated "992", stringpp[6]
 * would point to "/bin/csh".
 *
 * A line beginning with a "#" is treated as a comment.
 *
 * Quoting
 *
 * If a field contains either type of quote mark, it must be enclosed in the
 * other type. For example, with a semicolon delimiter, a field consisting
 * of ;'"; would be encoded as:
 *
 *	...;";'"'";';...
 *
 * After the semicolon, the double quote begins the quoted string,
 * consisting of a semicolon and a quote. The double quote ends the first
 * quoted string. The following quote begins a new quoted string, consisting
 * of the double quote and a semicolon.
 *
 *
 * field_parse
 *
 * field_parse is given a line of input. It processes quote marks and
 * comments and returns an array of pointers to the strings.
 *
 * Call:
 *
 *	field_parse(buffer, delimiter, nfields, stringpp)
 *	  char		*buffer;		/ * Input line * /
 *	  unsigned int	delimiter;		/ * Delimiter character * /
 *	  unsigned int	nfields;		/ * Max number of fields * /
 *	  char		*stringpp[nfields];	/ * Ptrs to result strings * /
 *
 * Return value:
 *
 *	number of fields parsed, or
 *	0 if line was empty or was a comment
 *	-1 on error:
 *		too many fields; or
 *		incorrect quoting; or
 *		line too long
 *
 * The array "stringpp" is filled with pointers to the parsed strings. If
 * there are fewer than the maximum number of strings, the remaining pointers
 * are set pointing to null strings (i.e. not NULL pointer values).
 *
 * On error, stringpp[0] is set to point to the entire input line (including
 * newline), and stringpp[1] points to an error message (no newline).
 *
 * Note that the strings are parsed into a static data area, and that the
 * data is not guaranteed to remain after a second call.
 *
 * Fewer than the requested number of fields is not treated as an error. It
 * is up to the calling routine to detect this condition if it is an error.
 *
 *
 * field_input
 *
 * field_input is a wrapper around field_parse that reads the next line in
 * from an input source, and then hands it off to field_parse. It also
 * silently ignores blank lines or comment lines.
 *
 * Call:
 *	field_input(infile, delimiter, nfields, stringpp)
 *	  FILE		*infile;		/ * Open file descriptor * /
 *	  unsigned int	delimiter;		/ * Delimiter character * /
 *	  unsigned int	nfields;		/ * Max number of fields * /
 *	  char		*stringpp[nfields];	/ * Ptrs to result strings * /
 *
 * Return value:
 *
 *	number of fields parsed, or
 *	0 on end of file
 *	-1 on error:
 *		too many fields; or
 *		incorrect quoting; or
 *		line too long
 *
 *
 * field_lookup
 *
 * field_lookup is an adjunct routine that is given a string and a lookup
 * table. The table is searched for the string. If found, the value field
 * in the lookup table is returned. Otherwise, -1 is returned.
 *
 * Call:
 *	field_lookup(table, stringp, ignore_case)
 *	  struct field_looktb	*table;   / * As defined in field_parse.h * /
 *	  char			*stringp; / * String to search table for * /
 *	  BOOL			ignore_case;	/ * TRUE to ignore case * /
 *
 * Return value:
 *	-1 - string not found
 *	(table->field_value) if found
 *
 *
 * I18N Note - These routines are used to make a library. Since their is one
 *	       domain "install_msgs" for all the methods which use this library
 *	       gettext() is used instead of dgettext. This avoids a warning by 
 *	       xgettext when message files are created.
 */

#include	<stdio.h>
#include	<ctype.h>
#include	<string.h>
#include 	<locale.h>
#include	"field_parse.h"


#ifndef		TRUE
#define		TRUE	1
#define		FALSE	0
#endif

/*
 * Prototypes for locally defined functions
 */
static void	field_error(char *, char *, int, char **);


/*LINTLIBRARY*/


#define	FLDBUFSZ	500

int
field_input(
	FILE		*infile,	/* Open file descriptor */
	unsigned int	delimiter,	/* Delimiter character */
	unsigned int	nfields,	/* Number of fields in input */
	char		*stringpp[])	/* Ptrs to null-terminated strings */
{
	register char		*ip;
	register unsigned int	nparsed;
	char			inbuf[FLDBUFSZ];

	do {
		inbuf[FLDBUFSZ - 1] = '\0';
		ip = fgets(inbuf, FLDBUFSZ - 2, infile);
		if (ip == NULL)	{	/* EOF? */
			for (nparsed = 0; nparsed < nfields; nparsed++)
				stringpp[nparsed] = "";
			return (0);
		}
		nparsed = field_parse(inbuf, delimiter, nfields, stringpp);
	} while (nparsed == 0);

	return (nparsed);
}



static char		fieldbuf[FLDBUFSZ];


int
field_parse(
	char		*linep,		/* Line of text to be parsed */
	unsigned int	delimiter,	/* Delimiter character */
	unsigned int	nfields,	/* Number of fields in input */
	char		*stringpp[])	/* Ptrs to null-terminated strings */
{
	register char		*ip;	/* Moving pointer into linep */
	register char		*op;	/* Moving pointer into fieldbuf */
	register unsigned int	nparsed;/* Number of fields found in input */
	register unsigned int	i;
	char			ch;
	char			quote;	/* Non-zero in middle of quotation */

	op = fieldbuf;
	ip = linep;
	while ((*ip == ' ') || (*ip == '\t'))
		ip++;

	/*
	 * Notice comment lines and empty lines right away
	 */
	if ((*ip == '#') || (*ip == '\n') || (*ip == '\0')) {
		for (nparsed = 0; nparsed < nfields; nparsed++)
			stringpp[nparsed] = "";
		return (0);
	}

	op = fieldbuf;
	for (nparsed = 0; nparsed < nfields; nparsed++) {
		stringpp[nparsed] = op;
		for (quote = 0; ; ) {
			ch = *ip++;
			if ((unsigned int)ch == delimiter) {
				/*
				 * Field separator; if in middle of quote, treat
				 * as regular character; else advance
				 */
				if (quote != 0) {
					*op++ = ch;
					continue;
				}
				while (op > stringpp[nparsed]) {
					ch = *(op - 1);
					if ((ch != ' ') && (ch != '\t'))
						break;
					op--;	/* Trim trailing white space */
				}
				*op++ = '\0';
				break;
			}
			switch (ch) {
			  case '\0':
				nparsed++;
				break;

			  case '\n':
				continue;

			  case '"':
			  case '\'':
				if (quote == 0)
					quote = ch;
				else if (quote != ch)
					*op++ = ch;
				else
					quote = 0;
				continue;

			  case ' ':
			  case '\t':
				if ((quote == 0) && (stringpp[nparsed] == op))
					continue; /* Skip leading white vvvv */
			  default:			/* Fell through ^^^^ */
				*op++ = ch;
				continue;
			}
			break;
		}
		if (ch == '\0')
			break;
	}
	if (ch != '\0') {
		field_error(gettext("Too many fields"), 
			linep, nfields, stringpp);
		return (-1);
	}

	if (nparsed != 0) {
		while (op > stringpp[nparsed - 1]) {
			ch = *(op - 1);
			if ((ch == ' ') || (ch == '\t'))
				op--;	/* Trim white space */
			else
				break;
		}
	}
	*op = '\0';
	if (quote != 0) {
		field_error(gettext("Mismatched quotes"), 
			linep, nfields, stringpp);
		return (-1);
	}
	i = nparsed;
	while (i < nfields)
		stringpp[i++] = "";
	return (nparsed);
}



int
field_lookup(
	struct field_looktb	*altbpp,	/* Array of lookup entries */
	char			*stringp,	/* Entry to look up */
	int			ignore_case)	/* TRUE ignores case */
{
	struct field_looktb	*ltbpp;		/* Array of lookup entries */
	int			val;		/* Value field to return */
	unsigned int		ch;
	register char		*tp;		/* Ptr to string in table */
	
	ltbpp = altbpp;			/* Roving pointer */
	ch = *stringp;
	if (ch == '\0')			/* Search for NULL string? */
		return (-1);
	if (ignore_case)
		ch = tolower(ch);

	while ((ltbpp != NULL) && (ltbpp->field_stringp != NULL)) {
		tp = ltbpp->field_stringp;
		val = ltbpp->field_value;
		ltbpp++;
		if (ignore_case) {
			if (ch != tolower(*tp))
				continue;
			if (igncase_cmp(tp, stringp) == 0) {
				return (val);
			}
		} else {
			if (ch != *tp)
				continue;
			if (strcoll(tp, stringp) == 0) {		/* Match */
				return (val);
			}
		}
	}
	return (-1);
}


/*
 * igncase_cmp returns 0 if the two strings match, ignoring differences in
 * alphabetic case. If the strings differ, the routine returns 1. Note that
 * this routine is similar to strcmp in that it returns 0 if the objects are
 * equal, but it is different in that it does not distinguish whether one
 * string is lexically greater or less than the other. It just returns non-zero
 * if they differ.
 */
int
igncase_cmp(char *s1, char *s2)
{
	register char		*s1p, *s2p;	/* Moving pointers to strings */

	s1p = s1;
	s2p = s2;
	while (*s1p != '\0') {
		if (tolower(*s1p) != tolower(*s2p))
			break;
		s1p++;
		s2p++;
	}
	if ((*s1p == '\0') && (*s2p == '\0')) {	/* Match */
		return (0);
	} else {
		if (*s1p > *s2p) {
			return (1);
		} else {
			return (-1);
		}
	}
}



/*
 * This routine handles error messages. The string array passed into either
 * field_input or field_parse is fileed with two pointers: one to the text
 * of the error message, the other to the text of the original input line.
 * "nf" must be 2 or greater, or the text of the error message is not returned.
 */

static void
field_error(
	char		*msg,		/* Text of error message */
	char		*inline,	/* Text of line error referes to */
	int		nf,		/* Number of fields expected */
	char		*stringpp[])	/* String pointer array */
{
	int	i;

	stringpp[0] = &fieldbuf[0];
	sprintf(fieldbuf, "%s", inline);
	if (nf > 1)
		stringpp[1] = msg;
	for (i = 2; i < nf; i++)
		stringpp[i] = "";	/* Null out remaining strings */
}



#ifdef		TESTPROG
/*
 * If this module is compiled with the "TESTPROG" symbol defined, it compiles
 * into a simple test program. There are two modes. When run with no command
 * line arguments, it runs several compiled-in strings through field_parse
 * and field_lookup, printing out the results. If run with a command line
 * argument, that argument is taken to be the name of an existing file.
 * This file is used as input to field_input. The correct format of the input
 * file must be lines of three-field entries, separated by semi-colons.
 */

int
main(int argc, char **argv)
{
	if (argc == 1)
		exit(canned_test());
	else
		exit(input_test(argv[1]));
}

static struct	field_looktb	tbl[] = {
	 "name", 1,
	 "rank", 2,
	 "serial number", 3,
	 NULL, 0
};

static int
canned_test(void)
{
	char		*results[10];
	int		i;
	int		try();

	(void) try("name=Joe\n", NULL, '=', 2, results, FALSE);
	(void) try("Name=Frank\n", NULL, '=', 2, results, TRUE);
	(void) try("Name=Mary Jo", NULL, '=', 2, results, FALSE);
	(void) try("serial number   =    12345    = 456", NULL,
		'=', 4, results, FALSE);
	(void) try("serial number   =    12345    = 456", NULL,
		'=', 2, results, FALSE);
	(void) try("# serial number   =    12345    = 456", NULL,
		'=', 4, results, FALSE);
	(void) try("", NULL, '=', 4, results, FALSE);
	(void) try("\n", NULL, '=', 4, results, FALSE);
	(void) try("1='=='=2", NULL, '=', 3, results, FALSE);
	(void) try("1='===2", NULL, '=', 3, results, FALSE);
	return (0);
}


static int
input_test(char *fn)
{
	FILE		*fp;
	int		res;
	int		try();
	char		*results[10];

	fp = fopen(fn, "r");
	if (fp == NULL) {
		fprintf(stderr, "Cannot open %s\n", fn);
		return (1);
	}
	do {
		res = try(NULL, fp, ';', 3, results, TRUE);
	} while (res != 0);
	return (0);
}


int
try(char *s, FILE *fp, int delim, int nfields, char **stringpp, int ignore_case)
{
	int		fres, res, i;

	if (s == NULL) {
		fres = field_input(fp, delim, nfields, stringpp);
		printf("\nfield_input(fp, '%c', %d) returns %d\n",
			delim, nfields, fres);
	} else {
		fres = field_parse(s, delim, nfields, stringpp);
		printf("\nfield_parse(\"%s\", '%c', %d) returns %d\n",
			s, delim, nfields, fres);
	}
	for (i = 0; i < nfields; i++) {
		printf("   result string[%d] = \"%s\"\n", i,
			stringpp[i]);
	}
	if (fres > 0) {
		res = field_lookup(&tbl[0], stringpp[0], ignore_case);
		printf("field_lookup(tbl, \"%s\", %s) returns %d\n",
			stringpp[0], ignore_case ? "TRUE" : "FALSE", res);
	} else if (fres == 0) {
		printf("Comment line\n");
	} else {
		printf("Badly formed line\n");
	}
	return (fres);
}
#endif

