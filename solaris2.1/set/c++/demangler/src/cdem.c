#ident	"@(#)cdem.c	1.2	92/01/28 SMI"

#include "rel_common.h"

/*
 * C++ Demangler Source Code
 *
 *    12/04/91 11:10:37
 */

/* Demangle a single command line argument */

int main(argc, argv)
int argc;
char **argv;
{
	int i;
	char *n;
	char out[2048];

	printf("\n");
	for(i = 1;  i < argc;  i++)
	{
		n = argv[i];
		demangle(n, out);
		printf("%s == %s\n", n, out);
	}
	return (0);
}
