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

#ident	 "@(#)wildcard.c 1.4 92/06/11 SMI"


/*
 * wildcard
 *
 * wildcard is given a pattern and a string. It returns TRUE if the string
 * is a match to the pattern, FALSE otherwise. The pattern may contain any
 * combination of "*" and "?" characters. Pattern matching is intended to be
 * the same as the shell uses for file name wild cards.  For example, the call:
 *
 *	wildcard("*.?", "abc.c")
 *
 * returns TRUE, and
 *
 *	wildcard("*.?", "abc.c.")
 *
 * returns FALSE.
 *
 * Call:
 *	int	wildcard(char *pattern, char *object);
 *
 * Returns:
 *	TRUE (1) if object matches pattern, FALSE (0) otherwise.
 *
 * Limitations:
 *	Pattern is limited to somewhere in the vicinity of 512 characters
 *	Pattern should include other shell constructs, such as [a-z]
 *
 *
 * iswild
 *
 * iswild is given a pattern. If the pattern contains any of the wild card
 * characters understood by wildcard, it returns TRUE; otherwise FALSE.
 *
 * Call:
 *	int	iswild(char *pattern);
 *
 * Returns:
 *	TRUE (1) if pattern contains wild cards, FALSE (0) otherwise.
 */

#include	<stdio.h>
#include	<string.h>
#include	"wildcard.h"


#ifndef		TRUE
#define		TRUE	1
#define		FALSE	0
#endif


#ifdef		TESTPROG
#define		INCLEVEL()	inclevel()
#define		DECLEVEL()	declevel()
#define		RETURN(x)	return (declevel(x))
int		declevel(int);
void		inclevel();
void		printlevel();
#else
#define		INCLEVEL()
#define		DECLEVEL()
#define		RETURN		return
#endif


#define		WILDCARD_MAX	512
#define		WILDCARD_ESC	0x00
#define		WILDCARD_MANY	(-1)
#define		MATCH_MANY	'*'
#define		MATCH_ONE	'?'


/*
 * Prototypes for locally-defined functions
 */
static int	ismatch(char *, int, char *, int);

/*LINTLIBRARY*/


int
wildcard(
	char		*pattern,	/* File name-style pattern (e.g. *.?) */
	char		*object)	/* Object to match against pattern */
{
	char		compiled_pat[WILDCARD_MAX];	/* Compiled pattern */
	register char	*cp;		/* Roving pointer into compiled_pat */
	register char	*patp;		/* Roving pointer to pattern */
	register char	*op;		/* Roving pointer into object */
	int		compiled_len;	/* Length of compiled pattern */
	int		minimum_len;	/* Minimum length of matching string */
	int		maximum_len;	/* Maximum, WILDCARD_MAX => unbounded */
	int		object_len;	/* Length of object */
	int		prev_one, prev_many;	/* Previous character state */

	/*
	 * Steps involved:
	 * 1. Make sure there are some wild card characters; if none, do
	 *    simple comparison
	 * 2. Compile pattern, maintaining minimum and maximum length
	 * 3. Make sure match is possible
	 * 4. If wild characters, recursively call match routine
	 */

	/*
	 * Step 1: Make sure the pattern has some wild characters; if none,
	 *	   do simple comparison
	 */
	
	if (! iswild(pattern)) {
		if (strcoll(pattern, object) == 0)
			return (TRUE);
		else
			return (FALSE);
	}

	/*
	 * Step 2: Compile pattern
	 * Each byte of the compiled pattern either contains a literal value,
	 * such as 'a' or '.', or the ESCAPE character. The escape character
	 * is followed by the number of "don't care" characters that follow.
	 * For example, a pattern of "123*.???" will compile into
	 *
	 *	'1', '2', '3', ESC, 0xff, '.', ESC, 3
	 */

	maximum_len = 0;
	minimum_len = 0;
	prev_one = FALSE;	/* Previous character was '?' */
	prev_many = FALSE;	/* Previous character was '*' */
	cp = &compiled_pat[0];
	patp = pattern;

	while ((cp < &compiled_pat[sizeof (compiled_pat) - 1]) &&
	       (*patp != '\0')) {
		switch (*patp) {
		  case MATCH_MANY:
			if (prev_many) {
				break;		/* "**" same as "*" */
			}
			prev_many = TRUE;
			prev_one = FALSE;
			*cp++ = WILDCARD_ESC;
			*cp++ = WILDCARD_MANY;
			maximum_len = WILDCARD_MAX;
			break;

		  case MATCH_ONE:
			if (prev_one) {
				/*
				 * Two '?' in a row, just increment count
				 */
				--cp;
				if ((*cp + 1) != WILDCARD_MANY)
					*cp = *cp + 1;
				++cp;
			} else {
				prev_many = FALSE;
				prev_one = TRUE;
				*cp++ = WILDCARD_ESC;
				*cp++ = 1;
			}
			minimum_len++;
			maximum_len++;
			break;

		  default:		/* Literal character */
			*cp++ = (char)*patp;
			prev_many = FALSE;
			prev_one = FALSE;
			minimum_len++;
			maximum_len++;
			break;
		}
		patp++;
	}
	if (*patp != '\0') {	/* Compiled pattern overflowed? */
		fprintf(stderr, "wildcard: pattern too long:\n    %s\n",
			pattern);
		return (FALSE);
	}
	compiled_len = cp - &compiled_pat[0];

	/*
	 * Step 3: Make sure match is possible
	 *
	 * The pattern is compiled. Check out some quick failures.
	 */
	object_len = strlen(object);
	if ((object_len > maximum_len) || (object_len < minimum_len))
		return (FALSE);

	cp = &compiled_pat[0];
	op = object;
	if ((*cp != WILDCARD_ESC) && (*cp != *op))
		/*
		 * First character does not match
		 */
		return (FALSE);

	/*
	 * Step 4: If wild characters, recursively call match routine
	 */
	return (ismatch(cp, compiled_len, op, object_len));
}


/*
 * ismatch is a recursive routine that returns TRUE if the string and pattern
 * are a complete match. The recusrsion comes into play when processing a
 * pattern containing a '*' or '?'.
 */
static int
ismatch(
	char		*compiled_pat,	/* Compiled pattern */
	int		pattern_len,	/* Length of remaining compiled pat */
	char		*object,	/* Remaining object string */
	int		object_len)	/* Length of remaining object */
{
	int		pattern_used;	/* # of characters of pattern used */
	int		object_used;	/* # of characters of ibject used */
	int		i;

#define	RECURSE()	ismatch( \
				&compiled_pat[pattern_used], \
				pattern_len - pattern_used, \
				&object[object_used], \
				object_len - object_used)

	INCLEVEL();

	pattern_used = 0;
	object_used = 0;

	while (object_used < object_len) {	/* Till object is consumed */
		if (compiled_pat[pattern_used] == WILDCARD_ESC) {
			/*
			 * The WILDCARD_ESC is followed either by a value that
			 * represents the number of single wild characters
			 * expected, or a -1 (WILDCARD_MANY) indicating any
			 * number are allowed
			 */
			pattern_used++;
			if ((i = compiled_pat[pattern_used]) == WILDCARD_MANY) {
				pattern_used++;
				/*
				 * If the last thing in the pattern is a '*',
				 * we have a match
				 */
				if (pattern_used >= pattern_len)
					RETURN (TRUE);	
				while (object_used <= object_len) {
					/*
					 * Recurse repeatedly, each time
					 * matching one more character to the
					 * "*" than previous time. If the
					 * remaining pattern is a match, we
					 * are done. E.g. if pattern is "*.c",
					 * and the object is "abc.c", we first
					 * try matching "*" to "", then "a",
					 * then "ab", "abc" and finally "abc.",
					 * where we finally get success
					 */
					if (RECURSE())
						RETURN (TRUE);
					object_used++;
				}
				RETURN (FALSE);
			} else {
				/*
				 * We had one or more "?". Skip over that many
				 * characters in the object and try and match
				 * the remaining object. If there are not that
				 * many characters remaining, fail.
				 */
				pattern_used++;
				object_used += i;
				if (object_used > object_len)
					RETURN (FALSE);
			}
		} else {	/* Must be a literal character */
			if (compiled_pat[pattern_used] != object[object_used])
				RETURN (FALSE);
			pattern_used++;
			object_used++;
		}
	}
	/*
	 * When we get here, the object has been consumed. That means we
	 * have a match if the pattern has been consumed as well. Take care
	 * of one end condition and return. There may be a trailing "*"
	 * remaining on the pattern that we have not consumed yet.
	 */
	while (pattern_used < pattern_len) {
		if ((compiled_pat[pattern_used] != WILDCARD_ESC) ||
		    (compiled_pat[pattern_used + 1] != WILDCARD_MANY))
			RETURN (FALSE);
		pattern_used += 2;
	}
	RETURN (TRUE);	/* Pshew */
}



int
iswild(char *pattern)
{
	register char	*patp;

	for (patp = pattern; *patp != '\0'; patp++) {
		if ((*patp == MATCH_MANY) || (*patp == MATCH_ONE))
			return (TRUE);
	}
	return (FALSE);
}


#ifdef	TESTPROG

/*
 * In order to unit test these routines, compile:
 *
 *	cc -o wildcard -DTESTPROG wildcard.c
 *
 * With no arguments, the program runs through a series of compiled-in
 * test cases. Alternatively, putting two arguments on the command line
 * treats the first as a pattern and the second as an object.
 */
char	*canned[] = {
	"abc", "abc",
	"abc", "abd",
	"abc", "bbc",
	"abc", "abcd",
	"?", "a",
	"?????", "abcde",
	"?????", "abcdef",
	"*.?", "abc.c",
	"*.?", "abc.cc",
	"*.?", "abc.c.",
	"*.??*", "abc.abcde",
	"*.??*", "abc.ab",
	"*.??*", "abc.a",
	"*.??*", ".aa",
	"*.??", "a.a..aa",
	"*.??", "a.a..a",
	"", "ab",
	"ab", "",
	"*", "",
	"*", "aaaaaaaaaaaaaaaaaaaaaaaaa",
	"?.?.*.a", "a.a..ab",
	"?.?.*.a", "a.a.bb.ab",
	"?.?.*.a", "a.a.bb.a",
	NULL
};

static int		curlevel, maxlevel, call_count;


main(int argc, char *argv[])
{
	int		i;
	void		try(char *, char *);

	if (argc != 3) {
		i = 0;
		while (canned[i] != NULL) {
			try(canned[i], canned[i + 1]);
			i += 2;
		}
	}
	else {
		try(argv[1], argv[2]);
	}
}

static void
try(char *pat, char *obj)
{
	printf("wildcard(\"%s\", \"%s\") -> %s\n", pat, obj,
		wildcard(pat, obj) ? "TRUE" : "FALSE");
	printlevel();
}



/*
** Some statistics to satisfy my curiosity
*/
static void
inclevel()
{
	call_count++;
	curlevel++;
	if (curlevel > maxlevel)
		maxlevel = curlevel;
}


static int
declevel(int rval)
{
	curlevel--;
	return (rval);
}


static void
printlevel()
{
	printf("\tNest depth: %d  Calls: %d\n", maxlevel, call_count);
	maxlevel = 0;
	call_count = 0;
}
#endif
