#pragma ident "@(#)kanji.c	1.7 92/06/29	SMI"

/* Copyright (c) 1991 by Sun Microsystems, Inc. */

#include <server/server.h>
#include <portable/portable.h>

#include <sys/param.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define	LINE_LENGTH 50

extern void CompressFilename(char *name, int max_fn_length); /* From libxnfont*/

/* Output row information for a composite font */

void
composite(FILE *ofp, char *fontname, char *filename, char *encoding,
	  char *fontdir)
{
    char	*openwinhome = 0;
    char	 ifilename[MAXPATHLEN];
    FILE	*ifp;
    char	 line[LINE_LENGTH];

    /* First try currentfontdir/map to find the encoding map, if that fails
     * then look in OPENWINHOME/lib/fonts/map.
     */
    (void)sprintf(ifilename, "%s/map/.%s", fontdir, encoding);
    if ((ifp = fopen(ifilename,"r")) == NULL) {
	printf("No such file: %s\n", ifilename);
	
	openwinhome = getenv("OPENWINHOME");

#ifdef DEFAULTOPENWINHOME
	/* DEFAULTOPENWINHOME is defined in Makefile */
	/* The ifdef is to make lint happy. */
	/* We aren't passing enough flags to lint. */
	if (openwinhome == NULL) {
	    openwinhome = DEFAULTOPENWINHOME;
    	}
#endif /* DEFAULTOPENWINHOME */

    	(void)sprintf(ifilename, "%s/lib/fonts/map/.%s", openwinhome, encoding);
    	if ((ifp = fopen(ifilename, "r")) == NULL) {
    		(void)fprintf(stderr,
			      "bldfamily: Unable to open %s\n",ifilename);
		return;
    	}
    }

    for(;;) {
        if(fgets(line, LINE_LENGTH, ifp) == (char *)NULL) {
	    break;
	}
	if (line[0] == '#') {		/* Skip comments */
	    continue;
	}
	line[strlen(line) - 1] = '\0';
	(void)fprintf(ofp, "/%s%s\t(/%s)\t_FontDirectoryFAM\n", fontname, line,
		      filename);
    }
}

