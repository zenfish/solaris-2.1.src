#ifndef lint
static char sccsid[] = "@(#)mkcircfont.c 23.2 91/02/26 Copyright 1989 Sun Micro";
#endif

/*
 * Copyright (c) 1989 by Sun Microsystems, Inc.
 */

/*-
 *	Make a circle font
 *	mkcircfont.c, Sun Sep 10 21:41:26 1989
 */

#include <stdio.h>
#include <math.h>

char        chosen[128];
char        buf[128][128];

main(argc, argv)
    char      **argv;
{
    int         diameter,
                max;
    while (--argc > 0)
	switch (sscanf(*++argv, "%d-%d", &diameter, &max)) {
	case 1:
	    max = diameter;
	case 2:
	    if (max >= 128)
		max = 127;
	    if (diameter < 0)
		diameter = 0;
	    while (diameter <= max)
		chosen[diameter++] = 1;
	    break;
	default:
	    fprintf(stderr, "mkcircfont: Illegal argument: %s\n", *argv);
	    exit(1);
	}
    printf("StartFont 1.4\nFont Circles\nComment encoding unknown\n");
    for (diameter = 0; diameter < 128; diameter++)
	if (chosen[diameter]){
	int         solid;
	register float xmax,
	            r,
	            rsq;
	register float x,
	            y;
	r = diameter / 2.0;
#define RFUDGE 0.45
	rsq = (r - RFUDGE) * (r - RFUDGE);
	memset(buf, 0, sizeof buf);
	xmax = diameter / (M_SQRT2 * 2);
	for (x = ((diameter+1) & 1) / 2.0; x <= xmax; x += 1.0) {
	    y = sqrt(rsq - x * x);
	    buf[(int)(r - y)][(int)(r - x)] = 1;
	    buf[(int)(r - y)][(int)(r + x)] = 1;
	    buf[(int)(r - x)][(int)(r - y)] = 1;
	    buf[(int)(r - x)][(int)(r + y)] = 1;
	    buf[(int)(r + y)][(int)(r - x)] = 1;
	    buf[(int)(r + y)][(int)(r + x)] = 1;
	    buf[(int)(r + x)][(int)(r - y)] = 1;
	    buf[(int)(r + x)][(int)(r + y)] = 1;
	}
	for (solid = 0; solid <= 1; solid++) {
	    register    i,
	                j;
	    printf("StartChar <unknown>\nEncoding %d\n", diameter+(solid<<7));
	    printf("DWidth %d 0\nBBX %d %d 0 0\nBitMap\n",
		   diameter, diameter, diameter);
	    for (i = 0; i < diameter; i++) {
		register    nseen = 0;
		for (j = 0; j < diameter; j++)
		    if (buf[i][j])
			putchar('*'), nseen |= 2;
		    else {
			putchar(' ');
			buf[i][j] |= nseen;
		    }
		putchar('\n');
		for (j = diameter; --j>=0 && buf[i][j] == 2; )
		    buf[i][j] = 0;
	    }
	    printf("EndChar\n");
	}
    }
    return 0;
}
