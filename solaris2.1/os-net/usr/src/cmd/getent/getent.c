#ident	"@(#)getent.c	1.2	92/07/14 SMI"

#include <stdio.h>
#include <string.h>
#include <locale.h>
#include "getent.h"

const char *cmdname;

void
usage(void)
{
	(void)fprintf(stderr,
		      gettext("usage: %s {passwd|group} [ name ... ]\n"), cmdname);
	exit (EXC_SYNTAX);
}

main(int argc, const char **argv)
{
	int rc;

	(void)setlocale(LC_ALL, "");

#if !defined(TEXT_DOMAIN)
#define TEXT_DOMAIN	"SYS_TEXT"
#endif

	cmdname = argv[0];

	if (argc < 2)
		usage();

	if (strcmp(argv[1], "passwd") == 0)
		rc=dogetpw(&argv[2]);
	else if (strcmp(argv[1], "group") == 0)
		rc=dogetgr(&argv[2]);
	else {
		fprintf(stderr, gettext("Unknown database: %s\n"), argv[1]);
		usage();
	}

	exit(rc);
}
		
