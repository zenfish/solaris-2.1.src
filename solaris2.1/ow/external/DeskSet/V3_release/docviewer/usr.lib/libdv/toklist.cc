#ident "@(#)toklist.cc	1.4 91/05/10 Copyright (c) 1990 Sun Microsystems, Inc."

#include <doc/toklist.h>

/*
 * Find and return the next token in the token list.
 */
STRING &
TOKLIST::Next()
{
	DbgFunc("TOKLIST::Next: " << nexttok << endl);


	/*
	 * No more tokens?
	 */
	if (nexttok == NULL)
		return(token = NULL);


	/*
	 * Find next separator, or end of token list.
	 */
	for (int i = 0 ; nexttok[i] != '\0' && nexttok[i] != separator; i++)
		;


	/*
	 * Extract token from token list.
	 * Remember where next token starts.
	 */
	token = nexttok;

	if (nexttok[i] == '\0') {	// end of token list
		nexttok = NULL;
	} else {			// end of this token
		((char *)token)[i] = '\0';	// mark end of this token
		nexttok = &nexttok[i+1];	// note start of next token
	}


	return(token);
}
