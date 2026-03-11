#ifndef lint
static char sccsid[] = "@(#)makeafb.c 23.20 92/06/17 Copyright 1989 Sun Micro";
#endif

/*
 * Copyright (c) 1989 by Sun Microsystems, Inc.
 */

/*-
 *	Make bitmap font files from outlines
 */

#include <stdio.h>
#include <ctype.h>
#include <folio/cdefs.h>
#include <folio/gdefs.h>
#include <folio/typesclr.h>
#include <math.h>

#ifdef LITTLEENDIAN
unsigned char ReverseBitsInByte[256] =
{
    0x00, 0x80, 0x40, 0xc0, 0x20, 0xa0, 0x60, 0xe0, 0x10, 0x90, 0x50, 0xd0,
    0x30, 0xb0, 0x70, 0xf0, 0x08, 0x88, 0x48, 0xc8, 0x28, 0xa8, 0x68, 0xe8,
    0x18, 0x98, 0x58, 0xd8, 0x38, 0xb8, 0x78, 0xf8, 0x04, 0x84, 0x44, 0xc4,
    0x24, 0xa4, 0x64, 0xe4, 0x14, 0x94, 0x54, 0xd4, 0x34, 0xb4, 0x74, 0xf4,
    0x0c, 0x8c, 0x4c, 0xcc, 0x2c, 0xac, 0x6c, 0xec, 0x1c, 0x9c, 0x5c, 0xdc,
    0x3c, 0xbc, 0x7c, 0xfc, 0x02, 0x82, 0x42, 0xc2, 0x22, 0xa2, 0x62, 0xe2,
    0x12, 0x92, 0x52, 0xd2, 0x32, 0xb2, 0x72, 0xf2, 0x0a, 0x8a, 0x4a, 0xca,
    0x2a, 0xaa, 0x6a, 0xea, 0x1a, 0x9a, 0x5a, 0xda, 0x3a, 0xba, 0x7a, 0xfa,
    0x06, 0x86, 0x46, 0xc6, 0x26, 0xa6, 0x66, 0xe6, 0x16, 0x96, 0x56, 0xd6,
    0x36, 0xb6, 0x76, 0xf6, 0x0e, 0x8e, 0x4e, 0xce, 0x2e, 0xae, 0x6e, 0xee,
    0x1e, 0x9e, 0x5e, 0xde, 0x3e, 0xbe, 0x7e, 0xfe, 0x01, 0x81, 0x41, 0xc1,
    0x21, 0xa1, 0x61, 0xe1, 0x11, 0x91, 0x51, 0xd1, 0x31, 0xb1, 0x71, 0xf1,
    0x09, 0x89, 0x49, 0xc9, 0x29, 0xa9, 0x69, 0xe9, 0x19, 0x99, 0x59, 0xd9,
    0x39, 0xb9, 0x79, 0xf9, 0x05, 0x85, 0x45, 0xc5, 0x25, 0xa5, 0x65, 0xe5,
    0x15, 0x95, 0x55, 0xd5, 0x35, 0xb5, 0x75, 0xf5, 0x0d, 0x8d, 0x4d, 0xcd,
    0x2d, 0xad, 0x6d, 0xed, 0x1d, 0x9d, 0x5d, 0xdd, 0x3d, 0xbd, 0x7d, 0xfd,
    0x03, 0x83, 0x43, 0xc3, 0x23, 0xa3, 0x63, 0xe3, 0x13, 0x93, 0x53, 0xd3,
    0x33, 0xb3, 0x73, 0xf3, 0x0b, 0x8b, 0x4b, 0xcb, 0x2b, 0xab, 0x6b, 0xeb,
    0x1b, 0x9b, 0x5b, 0xdb, 0x3b, 0xbb, 0x7b, 0xfb, 0x07, 0x87, 0x47, 0xc7,
    0x27, 0xa7, 0x67, 0xe7, 0x17, 0x97, 0x57, 0xd7, 0x37, 0xb7, 0x77, 0xf7,
    0x0f, 0x8f, 0x4f, 0xcf, 0x2f, 0xaf, 0x6f, 0xef, 0x1f, 0x9f, 0x5f, 0xdf,
    0x3f, 0xbf, 0x7f, 0xff,
};
#define REV ReverseBitsInByte
#endif

#define R(f)	((int)((f)+0.5))

#define	LARGEST_SIZE	23

#include <fontutil/NameMap.h>

struct map_list *thismap;

struct f3_properties {
    char *name;
    int   len;
    char  type;
};

static struct f3_properties f3_props[]= {
    "FONTNAME_REGISTRY", 17, 'S',
    "FOUNDRY", 7, 'S',
    "FAMILY_NAME", 11, 'S',
    "WEIGHT_NAME", 11, 'S',
    "SLANT", 5, 'S',
    "SETWIDTH_NAME", 13, 'S',
    "ADD_STYLE_NAME", 14, 'S',
    "SPACING", 7, 'S',
    "CHARSET_REGISTRY", 16, 'S',
    "CHARSET_ENCODING", 16, 'S',
    "DEFAULT_CHAR", 12, 'I'
};
#define	PROP_COUNT		(sizeof f3_props/sizeof f3_props[0])

#define	FONTNAME_REGISTRY	0 
#define	FOUNDRY			1
#define	FAMILY_NAME		2
#define	WEIGHT_NAME		3
#define	SLANT			4
#define	SETWIDTH_NAME		5
#define	ADD_STYLE_NAME		6
#define	SPACING			7
#define	CHARSET_REGISTRY	8
#define	CHARSET_ENCODING	9

int pcomp(p1, p2)
struct NameMap *p1, *p2;
{
    return (p1->index - p2->index);
}

char       *
FontCharacterName(c)
{
    register struct NameMap *n;
    register    limit;
    struct NameMap key, *found;

    n = thismap->map;
    limit = thismap->maplength;
    key.index = c;
    found = (struct NameMap *)bsearch((char *)&key, (char *)n, limit, sizeof(key),
					pcomp);
    return ((found != NULL) ? found->name : 0);
}

FontUserEncoding(c)
{
    register struct NameMap *n;
    register    limit;
    struct NameMap key, *found;

    n = thismap->map;
    limit = thismap->maplength;
    key.index = c;
    found = (struct NameMap *)bsearch((char *)&key, (char *)n, limit, sizeof(key),
					pcomp);
    return ((found != NULL) ? found->PostScript_index : -1);

}

char        usage[] = "Usage: makeafb [ -aefmMpPsvVx ] [ -sizes ] files.f3b\n\
\n\
Makeafb takes a list of Scalable F3 Font Format outlines (.f3b files)\n\
and generates Adobe ASCII format bitmap fonts (.afb or .bdf files) and Adobe\n\
ASCII format metric files (.afm files).  The options are:\n\
\n\
 -a	Produce font metric (.afm) files only.\n\
 -e filename	Specify an encoding map file to be loaded along with\n\
		the font.\n\
 -fN	Force the width of the base part of the output filename to\n\
	be at most N characters.  N defaults to 8.  Some systems are\n\
	deficient in that they have a limit on the number of characters\n\
	in a filename.  Makeafb constructs file names and uses some\n\
	heuristics to compress them to a usable length.\n\
 -m	Enable generation of .afm files (the default)\n\
 -M	Disable generation of .afm files\n\
 -p	Preserve existing files.\n\
 -P	Don't preserve existing files (the default).  If -p is selected\n\
	then just before makeafb writes a file it will check to see if\n\
	it already exists.  If it does, then the file will be skipped.\n\
	This is useful in situations where you have some handbuilt .afb\n\
	and .afm files, and just want to fill in the missing ones.\n\
 -s	Produce a synthetic encoding map file in <encodingname>.map.\n\
 -v	Verbose: print messages indicating what's going on (the default)\n\
 -V	Work silently.\n\
 -x     Create bitmap fonts in BDF 2.1 format (for X11).\n\
	Bitmap font file suffix will be \".bdf\".\n\
 -sizes	A list of pixel sizes for which .afb files should be generated.\n\
	\"6,8,10,12,14,16,18\" is the default.\n\
\n\
Examples:\n\
	makeafb *.f3b\n\
	makeafb -p -4,5,6,7,8,9,10,11,12,14,16,18,20,24 *.f3b\n";


main(argc, argv)
    char      **argv;
{
    bbox_iBBox  bbox;
    pair_dXY    pair,
                disp;
    type_memory mem;
    static int  sizes[30] = {6, 8, 10, 12, 14, 16, 18};
    int		wantbitmaps = 1;
    int         metrics = 1;
    int         makemap = 0;
    int         preserve = 0;
    int         max_fn_length = 32;
    int         verbose = 1;
    int         seensizes = 0;
    trans_dTrans trans;
    bbox_dBBox  dbbox;
    int         charcode;
    char       *charname;
    struct	map_list	*newmaplist;
    char        encodingname[200];
    int		encodingspecified = 0;
    int		bdfstyle = 0;
    char       *props[PROP_COUNT];
    int		numprops;

    if (argc <= 1) {
	write(2, usage, sizeof usage - 1);
	exit(1);
    }
    type_BootInit();
    type_SetPixelRatio(1.0);
    type_SetSize(1.0);
    while (--argc > 0)
	if (**++argv == '-') {
	    register char *p = &argv[0][1];
	    while (*p)
		switch (*p++) {
		case 'f':
		    max_fn_length = 0;
		    while (isdigit(*p))
			max_fn_length = max_fn_length * 10 + *p++ - '0';
		    if (max_fn_length <= 0)
			max_fn_length = 32;
		    break;
		case 'e':
		    if (*p == 0) {
			if (--argc <= 0) {
			    fprintf(stderr, "makeafb: missing parameter after -e\n");
			    exit(1);
			}
			p = *++argv;
		    }
		    if ((newmaplist = parsemap(p)) == 0) {
			fprintf(stderr, "makeafb: error parsing encoding map %s\n", p);
			exit(1);
		    }
		    sprintf(encodingname, "%s", newmaplist->name);
		    encodingspecified = 1;
		    p = "";
		    break;
		case 'a':
		    wantbitmaps = 0;
		    break;
		case 'm':
		    metrics = 1;
		    break;
		case 'M':
		    metrics = 0;
		    break;
		case 'p':
		    preserve = 1;
		    break;
		case 'P':
		    preserve = 0;
		    break;
		case 'q':
		case 's':
		    makemap = 1;
		    break;
		case 'v':
		    verbose = 1;
		    break;
		case 'V':
		    verbose = 0;
		    break;
		case 'x':
		    bdfstyle = 1;
		    break;
		case ',':
		    break;
		default:
		    if (isdigit(*--p)) {
			register    n = *p++ - '0';
			register    nn;
			while (isdigit(*p))
			    n = n * 10 + *p++ - '0';
			if (!seensizes)
			    memset(sizes, 0, sizeof sizes);
			seensizes = 1;
			for (nn = 0; nn < sizeof sizes / sizeof sizes[0]; nn++)
			    if (sizes[nn] == n)
				break;
			    else if (sizes[nn] == 0) {
				sizes[nn] = n;
				break;
			    }
		    } else {
			fprintf(stderr, "Unknown option: %s\n", argv[0]);
			exit(-1);
		    }
		    break;
		}
	} else {
	    register    i;
	    int		j;
	    register char *fs;
	    char	*start;
	    int		len;
	    FILE       *out;
	    char        outname[200];
	    char        basefilename[200];
	    char       *comment;
	    struct foliohdr {
		int         magic;
		int         offset;
		char        lf;
		char        name[5000];
	    }           foliohdr;
	    int         ncodes;
	    long        codes[32768];
	    int		opened = 1;
	    int		isprotected = 0;
	    int		codecount;
	    FLOAT	totalwidth;

	    if ((i = open(argv[0], 0)) < 0) {
                fprintf(stderr, "Can't open %s\n", argv[0]);
                continue;
	    }
	    /* If a font has any type of protection, i.e. any of SCREEN,
	    ** PRINTER or PATHFORALL, we will refuse to make bitmaps larger
	    ** than LARGEST_SIZE.  Only SCREEN protection is checked,
	    ** however, for sizes less than or equal to LARGEST_SIZE.
	    */
            type_SetDevice("PRINTER", "ANY");
            if (!type_SetFont(argv[0])) {
		isprotected = 1;
	    }
            type_SetDevice("PATHFORALL", "ANY");
            if (!type_SetFont(argv[0])) {
		isprotected = 1;
	    }
	    /* Once made, we cannot protect bitmaps, so pass in "ANY" as the
	    ** device to prevent making them even if the license is valid.
	    */
            type_SetDevice("SCREEN", "ANY");
            if (!type_SetFont(argv[0])) {
                opened = 0;
                fprintf(stderr, "%s:  ", argv[0]);
                switch (type_Error()) {
                case type_OPENERR:
                    fprintf(stderr, ".f3b font file not found\n");
                    break;
                case type_INVALIDERR:
                    fprintf(stderr, "corrupted .f3b font file\n");
                    break;
                case type_DENIEDERR:
		    isprotected = 1;
                    fprintf(stderr, "access denied (no license)\n");
                    break;
                case type_MEMERR:
                    fprintf(stderr, "out of memory\n");
                    break;
                default:
                    fprintf(stderr, "unable to access\n");
                    break;
                }
	    }
	    j = read(i, &foliohdr, sizeof foliohdr - 1);
	    close(i);
	    if (j <= 0) {
	        fprintf(stderr,"unable to read F3 header information\n");
		exit(2);
	    }
	    ((char *) &foliohdr)[j] = 0;
	    if (opened) {
		if (!encodingspecified) {
		    encodingname[0] = 0;
		    for (fs = foliohdr.name; *fs; fs++) {
		        if (*fs == '\n' && strncmp(fs + 1,"ENCODING", 8) == 0) {
			    register char *dfs = encodingname;
			    fs = fs + 9;
			    while (*fs == ' ' || *fs == '\t')
			        fs++;
			    while (*fs > ' ')
			        *dfs++ = isupper(*fs) ? tolower(*fs++) : *fs++;
			    *dfs++ = 0;
			    if (strcmp(encodingname, "latin") == 0
				    || strcmp(encodingname, "roman") == 0)
			        encodingname[0] = 0;
			    break;
		        }
		    }
		}

    		/* REMIND:  The following code to parse property information 
		** from the F3 file should be replaced by a generalized call
		** to TypeScaler.
     		*/
		if (bdfstyle) {
		    numprops = 0;
		    for (fs = foliohdr.name; *fs; fs++) {
			if (*fs != '\n')
			    continue; 
			fs++;
		        for (j = 0; j < PROP_COUNT; j++) {
			    if (strncmp(fs, f3_props[j].name,
			  	        f3_props[j].len) == 0) {
				numprops++;
			        fs += f3_props[j].len;
			        while ((*fs == ' ') || (*fs == '\t')) 
				    fs++;

			        /* Empty property */
			        if (*fs == '\n' || !*fs) {
				    props[j] = "";
			        } else {
				    start = fs;
				    do {
				        fs++;
				    } while (*fs && *fs != '\n');
				    len = fs - start;
				    props[j] = (char *)malloc(len + 1);
				    if (props[j] == NULL) {
				        fprintf(stderr,"out of memory.\n");
					exit(3);
				    }
				    strncpy(props[j], start, len);
				    props[j][len] = '\0';
			        }
			        if (*fs == '\n')
				    fs--;
			    }
			}
		    }    
		}

	        ncodes = type_GetSymbolCodes(codes, 
					     sizeof codes/sizeof codes[0]);

	        /*
	         *	Write out the encoding map file.
	         */

	        if (makemap) {
		    sprintf(outname, "%s.map", encodingname);
		    if (preserve && exists(outname)) {
		        if (verbose)
			    fprintf(stderr, " Skipping %s\n", outname);
		    } else {
		        if (verbose)
			    fprintf(stderr, "Creating %s\n", outname);
		        out = fopen(outname, "w");
		        if (out == 0)
			    fprintf(stderr, "Can't create %s\n", outname);
		        else {
			    fprintf(out, "# Synthetic map from %s\n", argv[0]);
			    fprintf(out, "%s\n", encodingname);
			    for (i = 0; i<ncodes; i++)
			        fprintf(out, "%d\tA%d\t%d\n", codes[i], i, i+32);
			    fclose(out);
		        }
		    }
		    parsemap(outname);
	        }
	        if (encodingname[0] == 0)
		    strcpy(encodingname, "latin");
	        if ((thismap = find_map(encodingname)) == 0) {
		    fprintf(stderr, "Cannot find %s encoding map\n", encodingname);
		    continue;
	        } {
		    register char *s,
		               *d;
		    register    seenspace = 0;
		    s = d = foliohdr.name;
		    while (*s && *s != '\n')
		        if (*s != ' ')
			    *d++ = *s++;
		        else {
			    if (!seenspace)
			        *d++ = '-', seenspace++;
			    s++;
		        }
		    if (*s == '\n')
		        comment = s + 1;
		    else
		        comment = 0;
		    *d = 0;
	        }
	    }
    
	    /*
	     *	Write out the font bitmap file(s).
	     */

	    if (wantbitmaps && opened) {
	        for (i = 0; sizes[i] != 0; i++) {
		    unsigned long bitmap[4000];
		    sprintf(basefilename, "%s%d", foliohdr.name, sizes[i]);
		    if (max_fn_length < 99)
		        CompressFilename(basefilename, max_fn_length);
		    if (bdfstyle) {
		        sprintf(outname, "%s.bdf", basefilename);
		    } else {
		        sprintf(outname, "%s.afb", basefilename);
		    }
		    if (isprotected && (sizes[i] > LARGEST_SIZE)) {
		        fprintf(stderr,"Unable to create %s.  Access to protected outlines denied.\n", outname);
			continue;
		    }
		    if (preserve && exists(outname)) {
		        if (verbose)
			    fprintf(stderr, " Skipping %s\n", outname);
		        continue;
		    }
		    if (verbose)
		        fprintf(stderr, "Creating %s\n", outname);
		    out = fopen(outname, "w");
		    if (out == 0) {
		        fprintf(stderr, "Can't create %s\n", outname);
		        continue;
		    }

		    trans.a = trans.d = sizes[i];
		    trans.b = trans.c = 0;
		    trans.dx = 0;
		    trans.dy = 0;
		    type_SetTrans(&trans);

		    /* Count characters for CHARS line later on. */
		    /* Compute Average Width for XLFD font name. */
		    codecount = 0;
		    totalwidth = 0.0;
		    if (bdfstyle) {
		        for (charcode = 0; charcode < ncodes; charcode++) {
		            if (charname = FontCharacterName(codes[charcode])) {
		     	        codecount++;
		        	type_SetCode(codes[charcode]);
		          	if (!type_InitAccess()) 
			            continue;
				type_GetAdvance(&pair);
				totalwidth += pair.x;
			    }
		        }
		    } else {
		        for (charcode = 0; charcode < ncodes; charcode++) {
		            if (charname = FontCharacterName(codes[charcode]))
		     	        codecount++;
		        }
		    }
		    if (bdfstyle) {
		        fprintf(out, "STARTFONT 2.1\n");
			fprintf(out, "FONT ");
			if (props[FAMILY_NAME] == "") {
		            fprintf(out, "%s\n", foliohdr.name);
			} else {
			    fprintf(out, "%s%s-%s-%s-%s-%s-%s-%d-%d-72-72-%s-%d-%s-%s\n",
				    props[FONTNAME_REGISTRY],
				    props[FOUNDRY],
				    props[FAMILY_NAME],
				    props[WEIGHT_NAME],
				    props[SLANT],
				    props[SETWIDTH_NAME],
				    props[ADD_STYLE_NAME],
				    sizes[i],
				    10*sizes[i],
				    props[SPACING],
				    R(10.0*totalwidth/(FLOAT)codecount),
				    props[CHARSET_REGISTRY],
				    props[CHARSET_ENCODING]);
			}

			fprintf(out, "SIZE %d 72 72\n", sizes[i]);
		    } else {
		        fprintf(out, "StartFont 2.1\nFont %s\nSize %d 72 72\n",
			        foliohdr.name, sizes[i]);
		    }
		    if (comment) {
		        register char *cmp = comment;
			if (bdfstyle) {
		            fprintf(out, "COMMENT ");
			} else {
		            fprintf(out, "Comment ");
			}
		        do
			    putc(*cmp, out);
		        while (*cmp++ >= ' ');
		    } {
		        register char *name0 = argv[0],
		                   *namep;
		        for (namep = name0; *namep; namep++)
			    if (namep[0] == '/' && namep[1] != 0)
			        name0 = namep + 1;
			if (bdfstyle) {
		            fprintf(out, "COMMENT Generated from F3 file %s\n",
			            name0);
			} else {
		            fprintf(out, "Comment Generated from F3 file %s\n",
			            name0);
			}
		    }
		    if (!type_GetFontBBox(&trans, &dbbox)) {
		        fprintf(stderr, "GetFontBBox failed\n");
		        exit(1);
		    }

		    /*
		     * The F3 fill code may paint outside of the font bounding
		     * box by one pixel . . .
		     */

		    if (bdfstyle) {
		        fprintf(out, "FONTBOUNDINGBOX %d %d %d %d\n",
			    math_Ceiling(dbbox.hix) - math_Floor(dbbox.lox) + 1,
			    math_Ceiling(dbbox.hiy) - math_Floor(dbbox.loy) + 1,
		            math_Floor(dbbox.lox) - 1,
			    math_Floor(dbbox.loy) - 1);

			/* The "computed" properties are
			 *	PIXEL_SIZE
			 *	POINT_SIZE
			 *	RESOLUTION_X
			 *	RESOLUTION_Y
			 *	AVERAGE_WIDTH
			 *	FONT_ASCENT
			 *	FONT_DESCENT
			 *	FULL_NAME (needed for F3 name matching)
			 * the number of which is added to numprops.
			 */
			fprintf(out, "STARTPROPERTIES %d\n", numprops + 8);
			for (j = 0; j < PROP_COUNT; j++) {
			    if ((f3_props[j].type == 'S') &&
			        (props[j][0] != '\"')) {
			        fprintf(out, "%s\t\"%s\"\n", f3_props[j].name,
					     props[j]);
			    } else {
			        fprintf(out, "%s\t%s\n", f3_props[j].name,
					     props[j]);
			    }
			}
			fprintf(out, "PIXEL_SIZE\t%d\n",sizes[i]);
			fprintf(out, "POINT_SIZE\t%d\n",10*sizes[i]);
			fprintf(out, "RESOLUTION_X\t%d\n",72);
			fprintf(out, "RESOLUTION_Y\t%d\n",72);
			fprintf(out, "AVERAGE_WIDTH\t%d\n",
				R(10.0*totalwidth/(FLOAT)codecount));
		        fprintf(out, "FONT_ASCENT %d\nFONT_DESCENT %d\n",
			        strcmp(encodingname, "latin") == 0 ?
				(int) floor(dbbox.hiy) : (int) ceil(dbbox.hiy),
			        (int) ceil(-dbbox.loy));
			fprintf(out, "FULL_NAME \"%s\"\n", foliohdr.name);
			fprintf(out, "ENDPROPERTIES\n");
		    } else {
		        fprintf(out, "FontBoundingBox %d %d %d %d\n",
			    math_Ceiling(dbbox.hix) - math_Floor(dbbox.lox) + 1,
			    math_Ceiling(dbbox.hiy) - math_Floor(dbbox.loy) + 1,
		            math_Floor(dbbox.lox) - 1,
			    math_Floor(dbbox.loy) - 1);
		        fprintf(out, "FontAscent %d\nFontDescent %d\n",
			        strcmp(encodingname, "latin") == 0 ?
				(int) floor(dbbox.hiy) : (int) ceil(dbbox.hiy),
			        (int) ceil(-dbbox.loy));
		    }

		    if (bdfstyle) {
		        fprintf(out, "CHARS %d\n", codecount);
		        fprintf(out, "COMMENT Encoding %s\n", encodingname);
		    } else {
		        fprintf(out, "Chars %d\n", codecount);
		        fprintf(out, "Comment Encoding %s\n", encodingname);
		    }
		    for (charcode = 0; charcode < ncodes; charcode++) {
		        register    x,
		                    y;
		        register    linebytes;
		        int         y0 = 0;
			int	    userenc;

		        if (!(charname = FontCharacterName(codes[charcode])))
			    continue;
		        type_SetCode(codes[charcode]);
		        if (!type_InitAccess()) {
			    fprintf(stderr, "  missing %d\n", codes[charcode]);
			    continue;
		        }
			userenc = FontUserEncoding(codes[charcode]);
			if (bdfstyle) {
		            fprintf(out, "STARTCHAR %s\nENCODING %d\n",
			            charname, userenc);
			} else {
		            fprintf(out, "StartChar %s\nEncoding %d\n",
			            charname, userenc);
			}
		        type_GetBBox(&bbox);
		        mem.origin.x = bbox.lox;
		        mem.origin.y = bbox.loy;
		        mem.height = bbox.hiy - bbox.loy;
		        mem.width = (bbox.hix - bbox.lox + 31) & ~31;
		        mem.bitmap = bitmap;
		        linebytes = mem.width >> 3;
		        memset(mem.bitmap, 0, (mem.width >> 3) * mem.height);
		        type_MakeBitmap(&mem, FALSE);
#ifdef LITTLEENDIAN
		        {
			    unsigned register long *p = (unsigned long *) mem.bitmap;
			    register    cnt = mem.height * (mem.width >> 5);
			    while (--cnt >= 0) {
			        register unsigned long w = *p;
			        *p = (REV[w >> 24])
				    | (REV[(w >> 16) & 0xFF] << 8)
				    | (REV[(w >> 8) & 0xFF] << 16)
				    | (REV[w & 0xFF] << 24);
			        p++;
			    }
		        }
#endif

			if (bdfstyle) {
			    trans.a = trans.d = 1000;
		            type_SetTrans(&trans);
			    type_InitAccess();
		            type_GetAdvance(&pair);
		            fprintf(out, "SWIDTH %d %d\n", R(pair.x), 0);
			}

			trans.a = trans.d = sizes[i];
		        type_SetTrans(&trans);
			type_InitAccess();
		        type_GetAdvance(&pair);
			if (bdfstyle) {
		            fprintf(out, "DWIDTH %d %d\n",
			            R(pair.x), R(pair.y));
			} else {
		            fprintf(out, "DWidth %d %d\n",
			            R(pair.x), R(pair.y));
			}

		        type_GetDisplacement(&disp);

		        /*
		         * Trim the bitmap: text renders faster if the bitmap is
		         * as small as possible. The F3 routines tend to leave
		         * a 1 pixel wide border around each character
		         */
		        while (bbox.loy < bbox.hiy &&
			        is_zero(mem.bitmap, mem.height - 1, linebytes))
			    bbox.loy++, mem.height--;
		        bbox.lox += nzcol(mem.bitmap, linebytes, mem.height, 1);
			bbox.hix = mem.origin.x + mem.width
			    - nzcol(mem.bitmap, linebytes, mem.height, 0);
		        while (y0 < mem.height && is_zero(mem.bitmap, y0, linebytes))
			    y0++;
    
		        if (bbox.hix <= bbox.lox
			        || bbox.hiy - y0 <= bbox.loy) {
			    bbox.hix = bbox.lox = 0;
			    bbox.hiy = bbox.loy = y0 = 0;
			    disp.x = disp.y = 0;
		        }
		        if (y0 >= mem.height) {
			    fprintf(out, "BBX 1 1 0 0\n");
		        } else {
			    fprintf(out, "BBX %d %d %d %d\n",
				    bbox.hix - bbox.lox,
				    bbox.hiy - bbox.loy - y0,
				    bbox.lox + R(disp.x),
				    bbox.loy + R(disp.y));
		        }

			if (bdfstyle)
			    fprintf(out, "BITMAP\n");
			else
			    fprintf(out, "Bitmap\n");
		        /* give bitmap for 'empty' chars to make bdftosnf happy */
		        if (y0 >= mem.height)
			    fputs("00\n", out);
		        for (y = y0; y < mem.height; y++) {
			    for (x = bbox.lox - mem.origin.x; x < bbox.hix - mem.origin.x; x += 16) {
			        register unsigned long *p = &bitmap[y * (mem.width >> 5) + (x >> 5)];
#ifdef	LITTLEENDIAN
			        register unsigned short w = 0;
			        register long tp = *p;
    
			        tp = (REV[((tp) & 0xff)] << 24) |
				    (REV[((tp >> 8) & 0xff)] << 16) |
				    (REV[((tp >> 16) & 0xff)] << 8) |
				    (REV[((tp >> 24) & 0xff)]);
			        w = tp << (x & 31) >> 16;
			        if ((x & 31) > 16)
				    w |= (tp >> 16) >> (32 - (x & 15));
#else
			        register unsigned short w = p[0] << (x & 31) >> 16;
			        if ((x & 31) > 16)
				    w |= p[1] >> (32 - (x & 15));
#endif
				if (bdfstyle) {
			            fprintf(out, "%04X", w);
				} else {
			            fprintf(out, "%04x", w);
				}
			        }
			    putc('\n', out);
		        }
			if (bdfstyle) {
		            fprintf(out, "ENDCHAR\n");
			} else {
		            fprintf(out, "EndChar\n");
			}
		    }
		    if (bdfstyle) {
		        fprintf(out, "ENDFONT\n");
		    } else {
		        fprintf(out, "EndFont\n");
		    }
		    fclose(out);
	        }
	    }

	    /*
	     *	Write out the font metric file.
	     */

	    if (metrics) {
		if (!opened) {
	    	    type_SetDevice("NONE", "");
            	    if (!type_SetFont(argv[0])) {
			/* We should have already generated a message above */
	    	        continue;
		    }
		}
		strcpy(basefilename, foliohdr.name);
		if (max_fn_length < 99)
		    CompressFilename(basefilename, max_fn_length);
		sprintf(outname, "%s.afm", basefilename);
		if (preserve && exists(outname)) {
		    if (verbose)
			fprintf(stderr, " Skipping %s\n", outname);
		    continue;
		}
		if (verbose)
		    fprintf(stderr, "Creating %s\n", outname);
		out = fopen(outname, "w");
		if (out == 0) {
		    fprintf(stderr, "Can't create %s\n", outname);
		    continue;
		}
		fprintf(out, "StartFontMetrics 3.0\nFontName %s\n",
			foliohdr.name);
		if (comment) {
		    register char *cmp = comment;
		    fprintf(out, "Comment ");
		    do
			putc(*cmp, out);
		    while (*cmp++ >= ' ');
		}
		fprintf(out, "Comment Generated from F3 file %s\n", argv[0]);
		trans.a = trans.d = 1000;
		trans.b = trans.c = 0;
		trans.dx = 0;
		trans.dy = 0;
		type_SetTrans(&trans);
		if (!type_GetFontBBox(&trans, &dbbox)) {
		    fprintf(stderr, "GetFontBBox failed\n");
		    exit(1);
		}
		fprintf(out, "FontBBox %d %d %d %d\n",
			R(dbbox.lox), R(dbbox.loy),
			R(dbbox.hix), R(dbbox.hiy));
		fprintf(out, "Comment Encoding %s\n", encodingname);
		codecount = 0;
		for (charcode = 0; charcode < ncodes; charcode++) {
		    if ((charname = FontCharacterName(codes[charcode])))
		     	codecount++;
		}
		fprintf(out, "StartCharMetrics %d\n", codecount);
		for (charcode = 0; charcode < ncodes; charcode++) {
		    int userenc;

		    if (!(charname = FontCharacterName(codes[charcode])))
			continue;
		    type_SetCode(codes[charcode]);
		    if (!type_InitAccess()) {
			fprintf(stderr, "  missing %d\n", codes[charcode]);
			continue;
		    }
		    userenc = FontUserEncoding(codes[charcode]);
		    type_GetAdvance(&pair);
		    fprintf(out, "C %d ; WX %d ; N %s",
			    userenc,
			    R(pair.x),
			    charname);
                    type_GetBBox(&bbox);
                    type_GetDisplacement(&disp);
                    fprintf(out, " ; B %d %d %d %d ;\n",
                            bbox.lox + R(disp.x), bbox.loy + R(disp.y),
                            bbox.hix + R(disp.x), bbox.hiy + R(disp.y));
		}
		fprintf(out, "EndCharMetrics\nEndFontMetrics\n");
		fclose(out);
	    }
	}
    exit(0);
}

is_zero(ptr, row, width)
    register char *ptr;
    register    width;
{
    ptr += row * width;
    while (--width)
	if (*ptr++)
	    return 0;
    return 1;
}

nzcol(ptr, width, rows, left)
    register long *ptr;
    register    width,
                rows;
{
    register long w = 0;
    if (!left)
	ptr = (long *) ((char *) ptr + width - sizeof(long));
    while (--rows >= 0) {
	w |= *ptr;
	ptr = (long *) ((char *) ptr + width);
    }
#ifdef LITTLEENDIAN
    w = (REV[((w) & 0xff)] << 24) |
	(REV[((w >> 8) & 0xff)] << 16) |
	(REV[((w >> 16) & 0xff)] << 8) |
	(REV[((w >> 24) & 0xff)]);
#endif
    width = 0;
    if (w == 0)
	return 32;
    if (left)
	while (w > 0)
	    w <<= 1, width++;
    else
	while ((w & 1) == 0)
	    w >>= 1, width++;
    return width;
}

static
exists(fn)
    register char *fn;
{
    char        fn2[1000];
    register    len;
    if (access(fn, 0) >= 0)
	return 1;
    strcpy(fn2, fn);
    len = strlen(fn2);
    if (fn2[len - 4] == '.' && fn2[len - 3] == 'a'
	    && fn2[len - 2] == 'f') {	/* *.af? */
	fn2[len - 3] = 'f';
	fn2[len - 2] = fn2[len - 1];
	fn2[len - 1] = 0;
	if (access(fn2, 0) >= 0)
	    return 1;
    }
    return 0;
}
