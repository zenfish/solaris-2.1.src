#ifndef lint
static char sccsid[] = "@(#)redxblue.c 1.2 90/05/07";
#endif lint

/*-
 * redxblue.c - Converts a RGB (24-bit) format rasterfile to a BGR one or
 * a XRGB (32-bit) format rasterfile to a XBGR one, or vice versa.  It
 * does this by switching the red and blue bytes.
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 * Author: Patrick J. Naughton
 * naughton@wind.sun.com
 *
 * Permission to use, copy, modify, and distribute this software and its
 * documentation for any purpose and without fee is hereby granted,
 * provided that the above copyright notice appear in all copies and that
 * both that copyright notice and this permission notice appear in
 * supporting documentation.
 *
 * This file is provided AS IS with no warranties of any kind.  The author
 * shall have no liability with respect to the infringement of copyrights,
 * trade secrets or any patents by this file or any part thereof.  In no
 * event will the author be liable for any lost revenue or profits or
 * other special, indirect and consequential damages.
 *
 * Comments and additions should be sent to the author:
 *
 *                     Patrick J. Naughton
 *                     Sun Microsystems
 *                     2550 Garcia Ave, MS 14-40
 *                     Mountain View, CA 94043
 *                     (415) 336-1080
 *
 * Revision History:
 * 21-Apr-89: Written.
 *
 * Description:
 *
 */

#include <stdio.h>
#include <ctype.h>
#include <sys/types.h>
#include <pixrect/pixrect_hs.h>

#define True 1
#define False 0

char       *pname;

void
error(s1, s2)
    char       *s1,
               *s2;
{
    fprintf(stderr, s1, pname, s2);
    exit(1);
}

void
usage()
{
    error("usage: %s -[vq] [rasterfile.im24] [rasterfile.im24]\n", NULL);
}

main(argc, argv)
    int         argc;
    char       *argv[];
{
    char       *infname = NULL,
               *outfname = NULL;
    colormap_t  inmap;
    struct pixrect *pr;
    FILE       *fp;
    register int x,
                y;
    unsigned char *pix,
                temp;
    int         verbose = False;

    setbuf(stderr, NULL);
    pname = argv[0];

    while (--argc > 0)
	if ((++argv)[0][0] == '-')
	    switch (argv[0][1]) {
	    case 'v':
		verbose = True;
		break;
	    case 'q':
		usage();
	    case '\0':
		if (infname == NULL)
		    infname = "Standard Input";
		else if (outfname == NULL)
		    outfname = "Standard Output";
		else
		    usage();
		break;
	    default:
		fprintf(stderr, "%s: illegal option -%c.\n",
			pname, argv[0][1]);
		exit(1);
	    }
	else if (infname == NULL)
	    infname = argv[0];
	else if (outfname == NULL)
	    outfname = argv[0];
	else
	    usage();

    if (infname == NULL || strcmp(infname, "Standard Input") == 0) {
	infname = "Standard Input";
	fp = stdin;
    } else if (!(fp = fopen(infname, "r")))
	error("%s: %s not found.\n", infname);

    if (verbose)
	fprintf(stderr, "Reading %s...", infname);

    if (!(pr = pr_load(fp, &inmap)))
	error("\n%s: Error reading %s.\n", infname);

    fclose(fp);

    if (pr->pr_depth != 24 && pr->pr_depth != 32)
	error("\n%s: File %s is not an 24 or 32 bit rasterfile.\n", infname);

    if (verbose)
	fprintf(stderr, "done.\nReversing Red and Blue Channels...");

    for (y = 0; y < pr->pr_height; y++) {
	pix = (u_char *) mprd_addr(mpr_d(pr), 0, y);
	for (x = 0; x < pr->pr_width; x++) {
	    if (pr->pr_depth == 32)
		pix++;
	    temp = pix[0];
	    pix[0] = pix[2];
	    pix[2] = temp;
	    pix += 3;
	}
    }

    if (verbose)
	fprintf(stderr, "done.\n");

    if (outfname == NULL || strcmp(outfname, "Standard Output") == 0) {
	outfname = "Standard Output";
	fp = stdout;
    } else if (!(fp = fopen(outfname, "w")))
	error("\n%s: could not create %s.\n", outfname);

    if (verbose)
	fprintf(stderr, "Writing %s...", outfname);

    pr_dump(pr, fp, 0, RT_STANDARD, 0);
    fclose(fp);

    pr_destroy(pr);

    if (verbose)
	fprintf(stderr, "done.\n");
    exit(0);
}
