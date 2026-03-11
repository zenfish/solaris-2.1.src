#pragma ident	"@(#)strlen.c	1.3	92/07/21 SMI"
	  /* from UCB 4.1 80/12/21 */

/*
 * Returns the number of
 * non-NULL bytes in string argument.
 */

strlen(s)
	register char *s;
{
	register int n;

	n = 0;
	while (*s++)
		n++;
	return (n);
}
