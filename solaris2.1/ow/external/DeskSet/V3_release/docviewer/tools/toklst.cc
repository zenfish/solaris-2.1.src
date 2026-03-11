#ident "@(#)toklst.cc	1.1 11 Mar 1991 Copyright 1990 Sun Microsystems, Inc."

#include "toklst.h"
#include <stdio.h>
#include <stream.h>

STRING &
TOKLST::First()
{
	char		cbuf[BUFSIZ];
	register char  *bufPtr = cbuf;
	register char  *tokPtr;

	prevtok = NULL;
	tokPtr = currtok = toklst;
	Init();

	if (!nexttok)
		return(token = NULL_STRING);

	// Copy token into temporary buffer and assign to retstr
	while (tokPtr != nexttok) {
		*bufPtr++ = *tokPtr++;
	}

	*--bufPtr = '\0';

	if (*(nexttok - 1) == '\0')
		nexttok = NULL;

	return(token = cbuf);
}

void
TOKLST::Init()
{

	if ((nexttok = toklst) == NULL)
		return;

	while (*nexttok != toksep && *nexttok != '\0')
		nexttok++;

	nexttok++;

	return;
}

STRING &
TOKLST::Last()
{
	char cbuf[BUFSIZ];
	register char  *bufPtr = cbuf;
	register char  *tokPtr = strrchr(toklst, toksep);

	if (!tokPtr) {
		return(token = toklst);
	}
		
	currtok = tokPtr + 1;
	token = currtok;
	nexttok = NULL;

	tokPtr--;

	while (*tokPtr != toksep && *tokPtr != '\0')
		tokPtr--;

	if (*tokPtr == toksep) {
		tokPtr++;
		prevtok = tokPtr;
	}
	else {
		prevtok = NULL;
	}
	return(token);
}

STRING &
TOKLST::Next()
{
	// Variables
	char		cbuf[BUFSIZ];
	register char  *bufPtr = cbuf;
	register char  *tokPtr = prevtok;

	if (nexttok == NULL)
		return (token = NULL_STRING);

	prevtok = currtok;
	currtok = nexttok;

	tokPtr = nexttok;

	// Find the new next token while copying
	while (*tokPtr != toksep && *tokPtr != '\0')
		*bufPtr++ = *tokPtr++;

	*bufPtr = '\0';

	// If at the end of the list, nullify nexttok
	if (*(nexttok = tokPtr) == toksep)
		nexttok++;
	else
		nexttok = NULL;

	token = cbuf;

	return (token);
}

STRING &
TOKLST::Prev()
{
	char		cbuf[BUFSIZ];
	register char  *bufPtr = cbuf;
	register char  *tokPtr = currtok;

	if (prevtok == NULL)
		return (token = NULL_STRING);

	// Make bufPtr point to the end of the string
	bufPtr = &cbuf[tokPtr - prevtok - 1];
	*bufPtr-- = '\0';

	// Set nexttok
	tokPtr -= 2;

	// Copy the token into the temporary buffer
	while (tokPtr >= prevtok) {
		*bufPtr-- = *tokPtr--;
	}

	// Create the STRING
	token = cbuf;

	nexttok = currtok;
	currtok = prevtok;

	if (prevtok == toklst) {
		prevtok = NULL;
	}
	else {

		tokPtr = prevtok - 2;

		while (*tokPtr != toksep && tokPtr != toklst)
			tokPtr--;

		if (*(prevtok = tokPtr) == toksep)
			prevtok++;
	}

	return (token);
}
