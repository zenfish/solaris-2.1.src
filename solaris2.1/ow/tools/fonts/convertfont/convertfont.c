#pragma ident "@(#)convertfont.c	23.19 92/06/29	SMI"

/*
 * Copyright (c) 1984 by Sun Microsystems, Inc.
 */

/*-
	Program to dump the contents of a font.

	Dumps information about a font, either as a short text description
	or a .vfont file.

 */

#include <config/generic.h>
#include <portable/portable.h>

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <ctype.h>
#include <fcntl.h>
#include <cscript/cs_common.h>
#include <cscript/cs_psfont.h>	/* includes cs_font.h */
#include <sys/types.h>
#include <sys/uio.h>
#include <sys/stat.h>
#include "oldfont.h"

#ifdef SYSV
#define index(a,b) strchr(a,b)
#endif

short       gargc;
char      **gargv;
char       *argcp;
extern      errno;
#ifdef DEBUG
int	    debug = 0;
#endif /* DEBUG */
int	    matrix_encoding = 0;
XFONT_PROP *sproperties = 0;	/* to support arbitrary (string) properties */
char       *stringprops;	/* boolean indicating prop. value is a string */
char	    mem2free = 0;	/* de-allocation of property strings */

#define	SYNSFILENAME	"Synonyms.list"
char       *x_name;

char       *
getstrarg()
{
    register char *ret;

    if (*(ret = argcp) == 0)
	if (--gargc > 0)
	    ret = *++gargv;
	else
	    ret = "";
    argcp = "";
    return ret;
}

char
getcharg()
{
    register char *ret = getstrarg();

    if (*ret)
	argcp = ret + 1;
    return *ret++;
}

static char usage[] = "Usage: convertfont -abcdnstv files\n\
	-a	Write readable text version of file (Adobe ASCII)\n\
	-b	Write a CScript format file (the default)\n\
	-c STR	Set the comment associated with the font.\n\
	-d STR  Set the output destination directory to STR.\n\
	-f N	Set the maximum length of the output filename to N characters\n\
		(default == 8)\n\
	-n	STR Set the name of the font.\n\
	-o	STR Set the output file name.\n\
	-s	STR Set the size of the font.\n\
	-S	Set the size of the font by magic.\n\
	-t	Tell briefly what is in the font.\n\
	-tv	Tell in detail what is in the font.\n\
	-ta	Tell in gory detail what is in the font \n\
	-v	Write a vfont file \n\
	-vf	Write a vfont file, forcing fixed widths \n\
	-x	Write BDF 2.1 format file (for X11)\n\
	-M      Force matrix font encoding (use carefully!).\n\
\n\
Convertfont reads each named font and then writes it out in the specified\n\
format.The output name is derived from the input name by replacing the\n\
extension and possibly substituting a new directory part.\n";

struct rename_table {
    char       *new,
               *old;
}           rename_table[] = {

    "Courier-Bold", "CourierBold",
    "Courier-BoldOblique", "CourierBoldOblique",
    "Courier-Oblique", "CourierOblique",
    "Helvetica-Bold", "HelveticaBold",
    "Helvetica-BoldOblique", "HelveticaBoldOblique",
    "Helvetica-Oblique", "HelveticaOblique",
    "Screen-Bold", "ScreenBold",
    "Times-Bold", "TimesBold",
    "Times-BoldItalic", "TimesBoldItalic",
    "Times-Italic", "TimesItalic",
    "Times-Roman", "TimesRoman",
    "Symbol-Medium", "SymbolMedium",
    "Helvetica-Medium", "HelveticaMedium",
    0, 0,
};


/*
 * cv_readfamily -
 * Returns REF that references a struct fontfamily.
 */
static      REF
cv_readfamily(name)
    char       *name;
{
    int         fd = open(name, 0);
    struct stat st;
    register FONTFAMILY fam;
    static REF  NULLREF;
    REF         ret;
    register    i;
    register struct cachedfont *f;
    char        dir[200];
    char       *s;

    (void) strcpy(dir, name);

    if (s = strrchr(dir, '/'))
	*s = 0;
    else
	(void) strcpy(dir, ".");
    if (fd < 0)
	return NULLREF;
    if (fstat(fd, &st) < 0) {
	if (close(fd) < 0)
	    perror("close: cv_readfamily");
	return NULLREF;
    }
    fam = (FONTFAMILY) falloc(st.st_size + strlen(dir) + 1);
    if (read(fd, (char *) fam, (int) st.st_size) < 0)
	perror("read: cv_readfamily");
    if (close(fd) < 0)
	perror("close: cv_readfamily");
    if (fam->m.magic != FONTFAMILYMAGIC)
	return NULLREF;
#define fixup(p) ((p) ? *(int *) &(p) += (int) fam : 0)
    fixup(fam->FamilyName);
    if (fam->printermatched) {
	fixup(fam->printermatched);
	fixup(fam->printermatched->name);
    }
    fam->directory = ((char *) fam) + st.st_size;
    (void) strcpy(fam->directory, dir);
    for (i = 0; i < FONTTABLESIZE; i++)
	fixup(fam->table[i]);
    for (i = 0; i < FONTHASHSIZE; i++) {
	fixup(fam->hash[i]);
	for (f = fam->hash[i]; f; f = f->next) {
	    fixup(f->next);
	    fixup(f->name);
	}
    }

    /*
     * Since we don't use the new() processing because of size calculation
     * here, we must initialize the entity fields ourselves.
     */
    fam->type = cs_fontfamily_type;
    assign_ref(ret, fam);
/*  init_entity(ret); */
    fam->access = full_access;
    fam->refcount = 1;

    return (ret);
}


main(argc, argv)
    char      **argv;
{
    register 	FONT	f;
    int         level = 1;
    int         make_vfont = -2;
    int         fixed_width = 0;
    char       *extension;
    char       *new_comment = 0;
    char       *new_name = 0;
    char       *new_size = 0;
    char       *outfile_name = NULL;
    int         auto_size = 0;
    int         max_fn_length = 32;
    FONT	cst_readfont();

    char       *dst_dir = getenv("FONTDIR");

    gargc = argc;
    gargv = argv;
    if (argc <= 1) {
	write(2, usage, sizeof usage - 1);
	exit(1);
    }
    while (--gargc > 0)
	if (**++gargv == '-') {
	    argcp = *gargv + 1;
	    while (*argcp)
		switch (*argcp++) {
		case 'a':
		    make_vfont = -1;
		    if (*argcp == 'v') {
			extern      VerboseASCII;

			VerboseASCII = 1;
			argcp++;
		    }
		    break;
		case 'x':
		    make_vfont = -3;
		    if (*argcp == 'v') {
			extern      VerboseASCII;

			VerboseASCII = 1;
			argcp++;
		    }
		    break;
		case 'b':
		    make_vfont = -2;
		    break;
		case 'c':
		    new_comment = getstrarg();
		    break;
		case 'd':
		    dst_dir = getstrarg();
		    break;
#ifdef DEBUG
		case 'D':
		    debug = 1;
		    fprintf(stderr, "convertfont: debugging enabled\n");
		    break;
#endif /* DEBUG */
		case 'e':
		    if (parsemap(getstrarg()) == 0) {
			fprintf(stderr, "convertfont: error parsing encoding map %s\n", *gargv);
			exit(1);
		    }
		    break;
		case 'M':
		    matrix_encoding = 1;
		    break;
		case 'F':
		    fixed_width = 1;
		    break;
		case 'f':
		    if (gargc > 1 && isdigit(gargv[1][0]))
			max_fn_length = atoi(getstrarg());
		    break;
		case 'n':
		    new_name = getstrarg();
		    break;
		case 'o':
		    outfile_name = getstrarg();
		    break;
		case 'S':
		    auto_size = 1;
		    break;
		case 's':
		    new_size = getstrarg();
		    break;
		case 't':
		    make_vfont = 0;
		    if (*argcp == 'v')
			argcp++, level = 2;
		    else if (*argcp == 'a')
			argcp++, level = 4;
		    else
			level = 1;
		    break;
		case 'v':
		    make_vfont = 1;
		    if (*argcp == 'f')
			argcp++, fixed_width = 1;
		    else
			fixed_width = 0;
		    break;
		default:
		    printf("Bad flag: %s\n", gargv[0]);
		    write(2, usage, sizeof usage - 1);
		    exit(0);
		}
	} else if (make_vfont) {
	    ffreeall();
	    errno = 0;
	    f = (FONT) cst_readfont(*gargv);
	    if (f == 0) {
		if (errno)
		    perror(*gargv);
		else
		    fprintf(stderr, "%s: not a valid font.\n", *gargv);
		continue;
	    }
	    remove_empties(f);
	    switch (make_vfont) {
	    case -1:
		extension = ".afb";	/* acsii font bits */
		break;
	    case -2:
		extension = ".fb";	/* font bits */
		break;
	    case 1:
		extension = ".vft";	/* vfont */
		break;
	    case -3:
		extension = ".bdf";	/* MIT X11 BDF */
		break;
	    default:
		extension = ".?";
		break;
	    }
	    if (new_comment)
		f->comment.owner = new_comment;
	    if (new_name)
		f->fam.name = new_name;
	    /*
	     * if we have no name, but *do* have an x_name, then its probably
	     * an X LFD font with no Adobe name.  so set the font name to be
	     * the x_name, and null the x_name so we don't bother to make a
	     * synonym for it.
	     */
	    if (f->fam.name == 0) {
		if (x_name != NULL) {
		    f->fam.name = x_name;
		    x_name = NULL;
		} else {
		    f->fam.name = "NULL";
		}
	    } {
		register struct rename_table *rt;

		for (rt = rename_table; rt->old; rt++)
		    if (f->fam.name[0] == rt->old[0]
			    && f->fam.name[0] == rt->old[0]
			    && f->fam.name[5] == rt->old[5]
			    && f->fam.name[8] == rt->old[8]
			    && strcmp(f->fam.name, rt->old) == 0) {
			f->fam.name = rt->new;
			break;
		    }
	    }
	    if (new_size) {
		f->matrix[0][0] = atoi(new_size);
		f->matrix[0][1] = 0;
		f->matrix[1][0] = 0;
		f->matrix[1][1] = f->matrix[0][0];
	    }
	    if (auto_size && f->nglyphs >= 'y') {
		register GLYPH g;
		register    t = 0;

		g = f->glyphs['y'].glyph;
		if (g)
		    t = g->gl_HEIGHT - f->glyphs['y'].origin.y;
		g = f->glyphs['Y'].glyph;
		if (g)
		    t += g->gl_HEIGHT;
		if (t) {
		    f->matrix[0][0] = t;
		    f->matrix[0][1] = 0;
		    f->matrix[1][0] = 0;
		    f->matrix[1][1] = f->matrix[0][0];
		}
	    }
	    if (f->nglyphs >= 'n'
		    && f->glyphs[' '].width.x == 0
		    && f->glyphs[' '].width.y == 0) {
		f->glyphs[' '].width.x = f->glyphs['n'].width.x;
		f->glyphs[' '].width.y = f->glyphs['n'].width.y;
	    }
	    if (fixed_width) {
		register    i;
		register    j;
		int	    enc;
		char	    *FontCharacterName();

		j = f->nglyphs;
		while (--j) {
		    (void)FontCharacterName(f, j, &enc);
		    if (enc == (int)'M')
			break;
		}
		f->size.x = f->glyphs[j].glyph->gl_WIDTH;
		f->origin.x = 0;
		for (i = 0; i < (int)f->nglyphs; i++) {
		    register struct wglyph *wg = &f->glyphs[i];

		    wg->width = f->glyphs[j].width;
		    if (wg->glyph)
			wg->origin.x = -(f->size.x - (short)wg->glyph->gl_WIDTH) >> 1;
		}
	    } {
		char        new_name[500];
		char        name_root[100];
		int         err = -1;

		if (f->ftype == PrinterWidthFont)
		    if (make_vfont == -1)
			extension = ".afm";	/* ascii font metrics */
		    else if (make_vfont == -2)
			extension = ".fm";	/* font metrics */
		if (dst_dir == 0)
		    dst_dir = ".";
		if (outfile_name) {

		    /*
		     * assume they know what they're doing if they have a
		     * leading '/'
		     */
		    if (*outfile_name == '/')
			sprintf(new_name, "%s%s", outfile_name, extension);
		    else
			sprintf(new_name, "%s/%s%s", dst_dir, outfile_name, extension);
		} else {
		    if (f->matrix[0][0] == f->matrix[1][1] &&
			    f->matrix[0][1] == 0 && f->matrix[1][0] == 0)
			if (f->matrix[0][0] == 0)
			    strcpy(name_root, f->fam.name);
			else
			    sprintf(name_root, "%s%g", f->fam.name,
				    f->matrix[0][0]);
		    else
			sprintf(name_root, "%s%g,%g,%g,%g%s",
				f->fam.name,
				f->matrix[0][0], 
				f->matrix[0][1],
				f->matrix[1][0], 
				f->matrix[1][1]);
		    if (f->matrix[2][0] != 0 || f->matrix[2][1])
			sprintf(name_root + strlen(name_root), "@%g,%g",
				f->matrix[2][0], 
				f->matrix[2][1]);
		    CompressFilename(name_root, max_fn_length);
		    sprintf(new_name, "%s/%s%s", dst_dir, name_root, extension);
		}
		if (make_vfont == -1) {
		    err = writeafont(f, new_name);
		} else if (make_vfont == -3) {
		    err = writebdffont(f, new_name);
		} else if (make_vfont == -2) {
		    err = writebfont(f, new_name);
		    {
			static FILE *syns = NULL;

			if (syns == NULL) {
			    char        synsname[512];

			    sprintf(synsname, "%s/%s", dst_dir, SYNSFILENAME);
			    if ((syns = fopen(synsname, "a")) == NULL)
				fprintf(stderr,
				  "Warning can't append to synonyms file\n");
			}
			if (syns && x_name)
			    fprintf(syns, index(x_name, ' ') != 0
				    ? "(%s)	/%s	_FontDirectorySYN\n"
				    : "/%s	/%s	_FontDirectorySYN\n",
				    x_name, f->fam.name);

			x_name = NULL;
		    }
		} else if (make_vfont > 0)
		    err = writevfont(f, new_name);
		if (err < 0)
		    printf("Couldn't write %s\n", new_name);
		else
		    printf("%s->%s\n", *gargv, new_name);
	    }
	} else {
	    printf("%s: ", *gargv);
	    if (strcmp(*gargv - 3 + strlen(*gargv), ".ff") == 0) {
		register FONTFAMILY ff;
		REF         tmpref;

		errno = 0;
		tmpref = cv_readfamily(*gargv);
		ff = (FONTFAMILY) (entity_addr(tmpref));
		if (ff == 0) {
		    if (errno)
			perror(*gargv);
		    else
			fprintf(stderr, "%s: not a valid font family.\n", *gargv);
		    continue;
		}
		printfamily(ff, level);
	    } else {
		errno = 0;
		f = (FONT) cst_readfont(*gargv);
		if (f == 0) {
		    if (errno)
			perror(*gargv);
		    else
			fprintf(stderr, "%s: not a valid font.\n", *gargv);
		    continue;
		}
		print_font(f, level);
	    }
	}
    exit(0);
}


remove_empties(f)
    register FONT f;
{
    register    i;
    register struct wglyph *wg;

    if (f == 0)
	return;
    wg = f->glyphs;
    for (i = f->nglyphs; --i >= 0; wg++)
	if (wg->glyph && (wg->glyph->gl_WIDTH == 0 ||
			  wg->glyph->gl_HEIGHT == 0))
	    wg->glyph = 0;
    wg = &f->glyphs[f->nglyphs - 1];
    while (f->nglyphs > 0 && wg->glyph == 0 &&
	    wg->width.x == 0 && wg->width.y == 0) {
	f->nglyphs--;
	wg--;
    }
}

