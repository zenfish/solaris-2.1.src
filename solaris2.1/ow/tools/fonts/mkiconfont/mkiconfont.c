#ifndef lint
static char sccsid[] = "@(#)mkiconfont.c 23.1 90/03/22 Copyright 1985 Sun Micro";
#endif

/*
 * Copyright (c) 1985 by Sun Microsystems, Inc. 
 */

/*-
	Read a specification file and generate an ascii
	font that represents the named fonts.
  
	mkiconfont.c, Thu Jun 12 16:15:38 1986
 */

#include <stdio.h>
#include <ctype.h>

int         debug;

char        buf[200];
char       *bufp;
char       *start;

char       *
token()
{
    while (isspace(*bufp))
	bufp++;
    if (*bufp == 0)
	start = 0;
    else {
	start = bufp;
	while (*bufp && !isspace(*bufp) && *bufp != ',')
	    bufp++;
	if (*bufp)
	    *bufp++ = 0;
    }
    return start;
}

int         value;

narg(s)
    char       *s;
{
    register    l = strlen(s);
    if (start[l] != '=' || !isdigit(start[l + 1])
	|| strncmp(start, s, l) != 0)
	return 0;
    value = atoi(start + l + 1);
    return 1;
}

dtoi(s)
    register char *s;
{
    register    n = 0;
    register short b = 10;
    if (*s == '0') {
	s++;
	if (*s == 'x' || *s == 'X') {
	    b = 16;
	    s++;
	}
	else
	    b = 8;
    }
    while (isxdigit(*s))
	n = n * b + (isdigit(*s) ? *s++ - '0' : ((*s++ & 7) + 9));
    return n;
}

main(argc, argv)
    char      **argv;
{
    char       *programname = argv[0];
    char       *fn = 0;
    char       *fontname = "Icons";
    int         index = 0;
    FILE       *input = stdin;
    while (--argc > 0)
	if ((++argv)[0][0] == '-')
	    switch (argv[0][1]) {
	    case 'D':
		debug++;
		break;
	    default:
		fprintf(stderr, "%s: Illegal switch \"%s\"\n", programname, argv[0]);
		exit(0);
	    }
	else if (fn)
	    fontname = argv[0];
	else
	    fn = argv[0];
    if (fn && (input = fopen(fn, "r")) == 0) {
	fprintf(stderr, "Can't open %s\n");
	exit(0);
    }
    printf("STARTFONT 1.4a\nCOMMENT Generated from Sun icon files\nFONT %s\n",
	   fontname);
    printf("SIZE 12 75 75\n");
    while (fgets(buf, sizeof buf, input)) {
	char       *filename, *charname, *indexname;
	FILE       *image;
	char        cnbuf[100], imbuf[200];
	short       pixelbuf[128 * 128 / 16];
	short      *putpix = pixelbuf;
	int         width = 0, height = 0, cwidth, wwidth;
	int         started = 0, incomment = 0, indeclare = 0;
	int	    x_origin = 0, y_origin = 0;
	bufp = buf;
	filename = token();
	if (filename == 0 || filename[0] == '%' || filename[0] == '#')
	    continue;
	charname = token();
	indexname = token();
	if ((image = fopen(filename, "r")) == 0) {
	    fprintf(stderr, "Can't open %s\n", filename);
	    continue;
	}
	if (charname && isdigit(charname[0]))
	    indexname = charname, charname = 0;
	if (indexname)
	    index = atoi(indexname);
	if (charname == 0) {
	    register char *s, *d;
	    s = filename;
	    d = s;
	    while (*d)
		if (*d++ == '/')
		    s = d;
	    d = cnbuf;
	    while (*s && *s != '.')
		*d++ = *s++;
	    *d++ = 0;
	    charname = cnbuf;
	}
	while (fgets(imbuf, sizeof imbuf, image)) {
	    bufp = imbuf;
	    while (token())
		switch (start[0]) {
		case '*':
		    if (!incomment)
			goto syntax;
		    if (start[1] == '/')
			incomment = 0;
		    break;
		case '/':
		    if (!incomment && start[1] != '*')
			goto syntax;
		    incomment = 1;
		    break;
		case 'D':
		    if (narg("Depth") && value != 1)
			goto syntax;
		    if (strncmp(start, "DeclareBitmap", 13) == 0)
			indeclare = 1;
		    break;
		case '1':
		case '2':
		case '3':
		case '4':
		case '5':
		case '6':
		case '7':
		case '8':
		case '9':
		    if (indeclare && !incomment && !started)
			if (width == 0)
			    width = atoi(start);
			else
			    height = atoi(start);
		    break;
		case 'F':
		    if (narg("Format_version") && value != 1)
			break;
		    break;
		case 'H':
		    if (narg("Height"))
			height = value;
		    break;
		case 'V':
		    if (narg("Valid_bits_per_item") && value != 16)
			goto syntax;;
		    break;
		case 'W':
		    if (narg("Width"))
			width = value;
		    break;
		case 'X':
		    if (narg("XOrigin"))
			x_origin = value;
		    break;
		case 'Y':
		    if (narg("YOrigin"))
			y_origin = value;
		    break;
		case '0':
		    if (!started) {
			started = 1;
		    }
		    *putpix++ = dtoi(start);
		    break;
		default:
		    if (!incomment && !indeclare) {
		syntax:
			fprintf(stderr, "Syntax error in %s at %s\n",
				filename, start);
			goto closeout;
		    }
		    break;
		}
	}
	if (width == 0 || height == 0)
	    goto syntax;
	while (putpix[-1] == 0 && putpix > pixelbuf)
	    putpix--;
	wwidth = (width + 15) >> 4;
	height = ((putpix - pixelbuf) + wwidth - 1) / wwidth;
	printf("STARTCHAR %s\nENCODING %d\nDWIDTH %d 0\nBBX %d %d %d %d\nBITMAP\n",
	       charname, index, width, width, height, -x_origin, -y_origin);
	putpix = pixelbuf;
	while (--height >= 0) {
	    for (cwidth = wwidth; --cwidth >= 0;)
		printf("%04x", 0xFFFF & *putpix++);
	    putchar('\n');
	}
	printf("ENDCHAR\n");
closeout:
	fclose(image);
	index++;
    }
    exit(0);
}
