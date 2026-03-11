#pragma ident "@(#)bldfamily.c	23.2292/07/16	Sun Microsystems"

/*
 * Copyright (c) 1985 by Sun Microsystems, Inc.
 */

/*-
	Build a font family table

	bldfamily.c, Mon Dec  2 15:41:41 1985

 */

#include <server/server.h>
#include <portable/portable.h>

#include <sys/types.h>
#include <sys/uio.h>
#include <sys/param.h>
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <math.h>

#ifdef SYSV
#include <dirent.h>
#else
#include <sys/dir.h>
#endif

#include <ctype.h>
#include <cscript/cs_common.h>
#include <cscript/cs_psfont.h>	/* includes cs_font.h */

#include "kanji.h"

#define	FNAMELEN	50


extern void CompressFilename(char *name, int max_fn_length); /* From libxnfont */

void dumpfamilies(void);
void floatfr_array(fract *frmat, int len);
void fractf_array( float *flmat, int len);


struct famfile {
    char		*familyname;
    struct famfile	*next;
    struct fontfamily	 fam;
    enum FontEncoding	 binencoding;
    struct cachedfont	*fonts[1000];
    char		fprior[1000];
    int			nfonts;
    int			erred;
}          *famroot;

int         error;
int         max_fn_length = 32;
char       *outname       =  0;
int         nstrings      =  0;
char       *strings[100];
short       lens[100];
int         specific_files;
int         verbose;
char       *fontdir;
char       *outdir;

struct font thisfont;

struct foliofont {
    struct foliofont *next;
    char        FamilyName[FNAMELEN];
    char        name[FNAMELEN];
    char        Encoding[FNAMELEN];
}          *folioroot = 0;

struct foliohdr {
    int         magic;
    int         offset;
    char        lf;
    char        name[10000];
}           foliohdr;

struct type3font {
    struct type3font *next;
    char	fontname[FNAMELEN];
    char	filename[FNAMELEN];
}	*type3root = 0;
#define T3  3

struct type1font {
    struct type1font *next;
    char	fontname[FNAMELEN];
    char	filename[FNAMELEN];
}	*type1root = 0;
#define T1  1


void
PrintFormat(int ftype)
{
  if (ftype == T1) {
    fprintf(stderr,"FontType1-<Spec Version>: <FontName> <FontVersion> or,\n");
    fprintf(stderr,"PS-AbodeFont-1.0: <FontName> <FontVersion>\n");
  }
}


void
addfile(char *dir, char *name, int priority)
{
    int			 i;
    FILE		*fp;
    int			 fd;
    struct famfile	*ff;
    struct cachedfont	*f;
    struct type3font	*t3f;
    struct type1font	*t1f;
    char		 fname[MAXPATHLEN];
    char		 familyname[300];
    char		 line[512];
    char		*s;

    if (dir == 0 || dir[0] == 0) {
	strcpy(fname, name);
    } else {
	sprintf(fname, "%s/%s", dir, name);
    }
    fp = fopen(fname, "r");
    if (fp == (FILE *)NULL) {
	fprintf(stderr, "bldfamily: Cannot open %s\n", fname);
	return;
    }
    fd = fileno(fp);
    i  = strlen(name);
    if (   name[i - 4] == '.'
	&& name[i - 3] == 'f'
	&& name[i - 2] == '3'
	&& name[i - 1] == 'b' )
    {
	struct foliofont *flf;
	char *fs;

	flf       = (struct foliofont *)malloc(sizeof *flf);
	flf->next = folioroot;
	folioroot = flf;
	strcpy(flf->name, name);
	read(fd, &foliohdr, sizeof foliohdr);
	foliohdr.name[sizeof foliohdr.name - 1] = 0;
	strncpy(flf->FamilyName, foliohdr.name, sizeof flf->FamilyName);
	for (fs = flf->FamilyName; *fs && *fs != '\n'; fs++);
	*fs = 0;
	flf->Encoding[0] = 0;
	for (fs = foliohdr.name; *fs; fs++) {
	    if (*fs == '\n' && strncmp(fs + 1, "ENCODING", 8) == 0) {
		char *dfs = flf->Encoding;
		fs = fs + 9;
		while ( (*fs == ' ') || (*fs == '\t') ) {
		    fs++;
		}
		while (*fs > ' ') {
		    *dfs++ = isupper(*fs)
		    ? tolower(*fs++)
		    : *fs++;
		}
		*dfs++ = 0;
		if (   strcmp(flf->Encoding, "latin") == 0
		    || strcmp(flf->Encoding, "roman") == 0)
		{
		    flf->Encoding[0] = 0;
		}
		break;
	    }
	}
	/*
	 * REMIND: Terrible Hack to get around not having Adobe names in the
	 * f3 header.  This will only work for the fonts listed.
	 */
	{
	    struct strmatch {
		char       *old;
		char       *new;
	    };
	    static struct strmatch names[] = {
		"Helvetica Roman", "Helvetica",
		0, 0
	    };
	    struct strmatch *s;

	    for (s = names; s->old; s++) {
		if (strcmp(flf->FamilyName, s->old) == 0) {
		    strcpy(flf->FamilyName, s->new);
		    break;
		}
	    }
	    if (s->old == 0) {	/* not in table, try heuristic */
		char       *hsrc = flf->FamilyName;
		char       *hdst = flf->FamilyName;
		int         spaceseen = 0;
		/* turn the first space into a '-', delete the others */
		while (*hdst++ = *hsrc++) {
		    if (hdst[-1] == ' ') {
			if (spaceseen) {
			    hdst--;
			} else {
			    hdst[-1] = '-', spaceseen = 1;
			}
		    }
		}
	    }
	}
	fclose(fp);
	return;
    }

    read(fd, &thisfont, sizeof thisfont);

    if (thisfont.u.magic == FONT_MAGIC) { /* X11/NeWS font binary file */
        /*
         * The font matrix read in from a file is in fract format;
         * It is stored internally as a float matrix.
         * REMIND: This depends on sizeof(float) == sizeof(fract).
         */
        floatfr_array(thisfont.matrix, sizeof(thisfont.matrix)/sizeof(float));
        f = (struct cachedfont *)malloc(sizeof *f);
        memset(f, 0, sizeof *f);
        lseek(fd, (int) thisfont.fam.name, 0);
        read(fd, familyname, sizeof familyname);
        familyname[sizeof familyname - 1] = 0;
        fclose(fp);
        ff = famroot;
        if (!specific_files) {
	    while (   ff
		   && (   (ff->familyname[0] != familyname[0])
		       || (strcmp(ff->familyname, familyname) != 0)
		      )
		  )
	    {
	        ff = ff->next;
	    } 
	}
        if (ff == 0) {
	    ff              = (struct famfile *)malloc(sizeof(struct famfile));
	    memset(ff, 0, sizeof *ff);
	    ff->next        = famroot;
	    ff->familyname  = (char *)malloc(strlen(familyname) + 1);
	    strcpy(ff->familyname, familyname);
	    ff->binencoding = (enum FontEncoding) - 1;
	    famroot         = ff;
        }
        if (outname == 0) {
	    outname = (char *)malloc(strlen(familyname) + 1);
	    strcpy(outname, familyname);
        } {
	    struct cachedfont *p;
	    f->hash = HASHFONT(thisfont.matrix);
	    for (i = 0; i < ff->nfonts; i++) {
	        if ((p = ff->fonts[i])->hash == f->hash       &&
		     p->matrix[0][0] == thisfont.matrix[0][0] &&
		     p->matrix[0][1] == thisfont.matrix[0][1] &&
		     p->matrix[1][0] == thisfont.matrix[1][0] &&
		     p->matrix[0][0] == thisfont.matrix[0][0]
		   )
		{
		    break;
		}
	    }
	    if (i >= ff->nfonts || priority < ff->fprior[i]) {
	        if (verbose) {
		    printf("%15s += %s\n", ff->familyname, name);
		}
	        f->name = (Sgn8	*)malloc(strlen(name) + 1);
	        strcpy(f->name, name);
	        assert(sizeof thisfont.matrix == sizeof f->matrix);
	        memcpy(f->matrix, thisfont.matrix, sizeof thisfont.matrix);
	        f->pad = i;
	        if (    ff->binencoding != thisfont.encoding
		    &&  ff->binencoding != (enum FontEncoding) - 1
		    && !ff->erred
		   )
		{
		    printf("%s: inconsistent encoding\n", ff->familyname);
		    ff->erred = 1;
	        }
	        ff->binencoding = thisfont.encoding;
	        f->printermatched = thisfont.printermatched;
	        if (i >= ff->nfonts) {
		    ff->nfonts++;
		}
	        ff->fonts[i] = f;
	        ff->fprior[i] = priority;
	        if (thisfont.ftype == PrinterWidthFont) {
		    ff->fam.printermatched = f;
		}
	    } else if (verbose) {
	        printf("%s ignored in favor of prior file\n", fname);
	    }
        }
    } else {		/* May be Adobe Type 3 PostScript font */
	lseek(fd, 0, SEEK_SET);
	line[0] = 0;
	fgets(line, 512, fp);
	if ((line[0] != '%') || (line[1] != '!')) {
	    fclose(fp);
	    return;
	}

	/* Check if this is a Type1 font */

	s = &line[2];
	if (   (strncmp(s,"FontType1-",10)      == 0)
	    || (strncmp(s, "PS-AdobeFont-1",14) == 0)
	   ) /* Type 1 font */
	{
	  char *p;
	  char fontname[FNAMELEN];
	  int parsingerror=0;
	  int vers1, vers2, n;

	  if ((p = (char *)strchr(s,(int)':')) != NULL) {
	    p++;
	    i=0;
	    /* skip optional white space between ':' and fontname */
	    while(*p && isspace(*p)) {
	      p++;
	    }
	    /* get fontname */
	    while (*p && !isspace(*p) && (i < FNAMELEN)) {
	      fontname[i] = *p;
	      i++, p++;
	    }
	    /* skip optional white space between fontname and version num */
	    while(*p && isspace(*p)) {
	      p++;
	    }
	    /* get version number, we don't do anything with this yet. */
	    n = sscanf(p, "%d.%d",&vers1, &vers2);
	    if (n <= 0) {
	      fprintf(stderr,"Missing version number in file: %s\n",name );
	      parsingerror=1;
	    }
	    /* If missing fontname error, else process */
	    if (i>0) {
	      fontname[i] = '\0';
	      t1f = (struct type1font *)malloc(sizeof *t1f);
	      t1f->next = type1root;
	      type1root = t1f;
	      strcpy(t1f->fontname, fontname);
	      strcpy(t1f->filename, name);
	    } else {
	      fprintf(stderr,"Header in %s missing font name.\n", name);
	      parsingerror=1;
	    }
	  } else {
	    fprintf(stderr, "Format error parsing %s\n", name);
	    parsingerror=1;
	  }
	  fclose(fp);
	  if (parsingerror) {
	    PrintFormat(T1);
	  }
	} else {
	  for(;;) {
	    s = (char *)0;
	    fgets(line, 512, fp);
	    if (strncmp(line, "%%BeginResource:", 16) == 0) {
		s = strchr(line, ':');
		s++;
		while(isspace(*s)) {
		    s++;
		}
		if (strncmp(s, "font", 4) != 0) {
		    continue;
		}
		s += 4;
		while(isspace(*s)) {
		    s++;
		}
	    } else if (strncmp(line, "%%BeginFont:", 12) == 0) {
		s = strchr(line, ':');
		s++;
		while(isspace(*s)) {
		    s++;
		}
	    }
	    if (s) {
		t3f = (struct type3font *)malloc(sizeof *t3f);
		t3f->next = type3root;
		type3root = t3f;
		i=0;
		while(*s && !isspace(*s) && (i < FNAMELEN)) {
		    t3f->fontname[i] = *s;
		    i++, s++;
		}
		t3f->fontname[i] = '\0';
		strcpy(t3f->filename, name);
	    }
	    if(feof(fp)) {
	        break;
	    }
	}
	fclose(fp);
      } /* else */
    }
}


void
main(int argc, char *argv[])
{
    int    i;

    assert((sizeof(struct font)       & 3) == 0);
    assert((sizeof(struct wglyph)     & 3) == 0);
    assert((sizeof(struct cachedfont) & 3) == 0);
    assert((sizeof(struct fontfamily) & 3) == 0);

    fontdir = getenv("FONTDIR");
    if (fontdir == 0) {
	fontdir = ".";
    }
    while (--argc > 0) {
	if ((++argv)[0][0] == '-') {
	    switch (argv[0][1]) {
	    case 'd':
		fontdir = &argv[0][2];
		if (*fontdir == 0) {
		    fontdir = *++argv, argc--;
		}
		break;
	    case 'D':
		outdir = &argv[0][2];
		if (*outdir == 0) {
		    outdir = *++argv, argc--;
		}
		break;
	    case 'o':
		outname = &argv[0][2];
		if (*outname == 0) {
		    outname = *++argv, argc--;
		}
		break;
	    case 'f':
		if (argv[0][2] == 0 && argc > 1) {
		    if (isdigit(argv[1][0])) {
			max_fn_length = atoi(*++argv), argc--;
		    }
		} else {
		    max_fn_length = atoi(&argv[0][2]);
		}
		break;
	    case 'v':
		verbose++;
		break;
	    default:
		fprintf(stderr, "bldfamily: %s illegal argument\n", *argv);
		error++;
		break;
	    }
	} else if (argv[0][0] == '/') {
	    addfile(NULL, *argv, -1);
	} else {
	    lens[nstrings] = strlen(*argv);
	    strings[nstrings++] = *argv;
	}
    }
    if (error) {
	exit(1);
    }
    if (outdir == 0) {
	outdir = fontdir;
    }
    specific_files = nstrings != 0;
    {
	DIR *dirp;

#ifdef SYSV
	struct dirent *dp;
#else
	struct direct *dp;
#endif

	dirp = opendir(fontdir);
	if (dirp == 0) {
	    fprintf(stderr, "Can't open directory %s\n", fontdir);
	    exit(1);
	}
	while (dp = readdir(dirp)) {
	    if (specific_files) {
		for (i = 0; i < nstrings; i++) {
		    if (strncmp(dp->d_name, strings[i], lens[i]) == 0
			    && (isdigit(dp->d_name[lens[i]])
			      || strcmp(&dp->d_name[lens[i]], ".fm") == 0)) {
			addfile(fontdir, dp->d_name, i);
			break;
		    }
		}
	    } else {
		addfile(fontdir, dp->d_name, -1);
	    }
	}
	closedir(dirp);
    }
    dumpfamilies();
    exit(0);
}


void
dumpfamilies(void)
{
    struct famfile *ff;
    struct foliofont *flf,
               *pflf;
    struct type3font *t3f;
    struct type1font *t1f;
    int    i;
    int         nomatch = 0;
    FILE *famset = 0;
    struct   stat statbuf;

    if (!specific_files) {
	char	 flbuf[200];
	char	 synbuf[BUFSIZ];
	FILE	*syns;

	sprintf(flbuf, "%s/Families.list", fontdir);
	famset = fopen(flbuf, "w");
	if (famset) {
	    fprintf(famset,
		"%%! Families.list: This file is an automatically generated\n");
	    fprintf(famset,
	       "%%                 list of the font families in this directory.\n");
	    fprintf(famset, "%%                 It was generated by bldfamily.\n");
	    fprintf(famset, "%%                 You shouldn't edit it.\n");

	    /* copy in the local Synonyms.list file */
	    sprintf(synbuf, "sort -u %s/Synonyms.list", fontdir);
	    syns = popen(synbuf, "r");
	    if (syns) {
		while (fgets(synbuf, BUFSIZ, syns) != NULL) {
		    fprintf(famset, "%s", synbuf);
		}
		pclose(syns);
	    }
	} else {
	    fprintf(stderr, "bldfamily: Can't create %s\n", flbuf);
	}
    }
    for (ff = famroot; ff; ff = ff->next) {
	char       *folioname = 0;
	char       *encoding = 0;
	if (ff->nfonts == 0) {
	    fprintf(stderr, "No entries for %s\n", ff->familyname);
	    continue;
	}
	for (i = 0; i < ff->nfonts; i++) {
	    struct cachedfont *f = ff->fonts[i];
	    struct cachedfont **r;
	    int j;

	    if (f != ff->fam.printermatched) {
		r = &ff->fam.hash[((unsigned short) ((f->hash >> 16) ^ f->hash)) % FONTHASHSIZE];
		f->next = *r;
		*r = f;
		if (f->matrix[0][0] == f->matrix[1][1]
			&& f->matrix[1][0] == 0
			&& f->matrix[0][1] == 0)
		{

		    /* j = floor(f->matrix[0][0]) */
		    j = f->matrix[0][0];
		    if (j >= FONTTABLESIZE) {
			j = FONTTABLESIZE - 1;
			if (ff->fam.table[j]
				&& ff->fam.table[j]->matrix[0][0] < j)
			{
			    j = -1;
			}
		    }
		    if (j >= 0) {
			ff->fam.table[j] = f;
		    }
		}
	    }
	}
	for (i = 1; i < FONTTABLESIZE; i++) {
	    if (ff->fam.table[i] == 0) {
		ff->fam.table[i] = ff->fam.table[i - 1];
	    }
	}
#ifdef BALANCE_SIZES
	for (i = FONTTABLESIZE - 1; --i >= 0;) {
	    if (ff->fam.table[i] == 0 || ff->fam.table[i - 1] != 0 &&
		    floor(ff->fam.table[i + 1]->matrix[0][0]) - i
		    < i - floor(ff->fam.table[i - 1]->matrix[0][0]))
	    {
		ff->fam.table[i] = ff->fam.table[i + 1];
	    }
	}
#else
	for (i = FONTTABLESIZE - 1; --i >= 0;) {
	    if (ff->fam.table[i] == 0) {
		ff->fam.table[i] = ff->fam.table[i + 1];
	    }
	}
#endif

	ff->fam.directory = fontdir;
	ff->fam.m.magic = FONTFAMILYMAGIC;
	nstrings = 1;
	strings[0] = ff->familyname;
	lens[0] = sizeof ff->fam + ff->nfonts * sizeof *ff->fonts[0];
	ff->fam.FamilyName = (char *) lens[0];
	if (ff->binencoding == (enum FontEncoding) - 1) {
	    ff->binencoding = AdobeEncoding;
	}
	switch (ff->binencoding) {
	case AdobeEncoding:
	    ff->fam.encoding.name = "latin";
	    break;
	case AdobeSymbolEncoding:
	    ff->fam.encoding.name = "symbol";
	    break;
	case DingbatsEncoding:
	    ff->fam.encoding.name = "dingbats";
	    break;
	case JISC6226Encoding:
	    ff->fam.encoding.name = "jisc6226";
	    break;
	default:
	    ff->fam.encoding.name = "unknown";
	    break;
	}
	for (flf = folioroot; flf; pflf = flf, flf = flf->next) {
	    if (strcmp(ff->familyname, flf->FamilyName) == 0) {
		strings[nstrings] = flf->name;
		folioname = flf->name;
		lens[nstrings] = lens[nstrings - 1]
		    + strlen(strings[nstrings - 1]) + 1;
		ff->fam.FolioName = (char *) lens[nstrings++];
		if (flf->Encoding[0]) {
		    ff->fam.encoding.name = flf->Encoding;
		}
		if ((strcmp(flf->Encoding, "kanji")       == 0) ||
		    (strcmp(flf->Encoding, "chinese-t")   == 0) ||
		    (strcmp(flf->Encoding, "chinese-t2")  == 0) ||
		    (strcmp(flf->Encoding, "chinese-t14") == 0) ||
		    (strcmp(flf->Encoding, "chinese-s")   == 0) ||
		    (strcmp(flf->Encoding, "korean")      == 0))
		{
		   char *filename;
		   filename = (char *)malloc(strlen(flf->FamilyName) + 3);
		   sprintf(filename,"%s.ff", flf->FamilyName);
		   composite(famset, flf->FamilyName, filename,
				flf->Encoding, fontdir);
		   free(filename);
		}
		if (flf != folioroot) {
		    pflf->next = flf->next;
		} else {
		    folioroot = flf->next;
		}
		break;
	    }
	}
	if (ff->fam.encoding.name) {
	    strings[nstrings] = encoding = ff->fam.encoding.name;
	    lens[nstrings] = lens[nstrings - 1]
		+ strlen(strings[nstrings - 1]) + 1;
	    ff->fam.encoding.name = (char *) lens[nstrings++];
	}
	for (i = 0; i < ff->nfonts; i++) {
	    struct cachedfont *f = ff->fonts[i];

	    strings[nstrings] = f->name;
	    lens[nstrings] = lens[nstrings - 1] + strlen(strings[nstrings - 1]) + 1;
	    f->name = (char *) lens[nstrings++];
	}
	/*
	 * NOTE that fixoff() assumes p to be pointer to struct cachedfont;
	 * should that assumption prove false, this will not work.
	 */
#define fixoff(p) (p ? (p) = (struct cachedfont *) (sizeof ff->fam + (p)->pad * sizeof *ff->fonts[0]) : 0)
	for (i = 0; i < FONTTABLESIZE; i++) {
	    fixoff(ff->fam.table[i]);
	}
	for (i = 0; i < FONTHASHSIZE; i++) {
	    fixoff(ff->fam.hash[i]);
	}
	for (i = 0; i < ff->nfonts; i++) {
	    fixoff(ff->fonts[i]->next);
	}
	fixoff(ff->fam.printermatched);
	{
	    char        fname[300],
	                compressed[300];
	    FILE       *out;

	    if (!specific_files) {
		outname = ff->familyname;
	    }
	    strcpy(compressed, outname);
	    CompressFilename(compressed, max_fn_length);
	    sprintf(fname, "%s/%s.ff", outdir, compressed);
	    if (famset) {
		int    UCexists = 0;
		int    SPexists = strchr(ff->familyname, ' ');
		fprintf(famset, SPexists
			? "(%s)	(/%s.ff)	_FontDirectoryFAM\n"
			: "/%s	(/%s.ff)	_FontDirectoryFAM\n",
			ff->familyname, compressed);
		for (i = 0; ff->familyname[i]; i++) {
		    if (isupper(ff->familyname[i])) {
			compressed[i] = tolower(ff->familyname[i]);
			UCexists++;
		    } else {
			compressed[i] = ff->familyname[i];
		    }
		}
		if (UCexists) {
		    fprintf(famset, SPexists
			    ? "(%s)	(%s)    _FontDirectorySYN\n"
			    : "/%s	/%s	_FontDirectorySYN\n",
			    compressed, ff->familyname);
		}
	    }
	    if (verbose) {
		if (stat(fname, &statbuf) == 0 && (statbuf.st_size > 0)) {
		    fprintf(stderr, "warning overwriting %s\n", fname);
		}
	    }
	    out = fopen(fname, "w");
	    if (out == 0) {
		fprintf(stderr, "bldfamily: Can't create %s\n", fname);
		continue;
	    }
	    fwrite(&ff->fam, sizeof ff->fam, 1, out);
	    for (i = 0; i < ff->nfonts; i++) {
		ff->fonts[i]->pad = 0;
		/*
		 * Convert internal float matrix to external fract
		 * matrix representation.
		 * REMIND: assumes sizeof(float) == sizeof(fract).
		 */
		fractf_array(ff->fonts[i]->matrix,
				    sizeof(ff->fonts[0]->matrix)/sizeof(float));
		fwrite(ff->fonts[i], sizeof *ff->fonts[0], 1, out);
	    }
	    for (i = 0; i < nstrings; i++) {
		fwrite(strings[i], strlen(strings[i]) + 1, 1, out);
	    }
	    fclose(out);
	    printf("%c %-20s %s",
		   ff->fam.printermatched == 0 ? '*' : ' ',
		   ff->familyname, fname);
	    if (folioname) {
		printf(" (Folio: %s)", folioname);
	    }
	    if (encoding) {
		printf(" (Encoding: %s)", encoding);
	    }
	    printf("\n");
	}
    }
    if (famset) {
	/* F3 scalable fonts */
	for (flf = folioroot; flf; flf = flf->next) {
	    int		UCexists = 0;
	    char	lcversion[200];
	    printf("%15s: %s (Folio)\n", flf->FamilyName, flf->name);
	    if ((strcmp(flf->Encoding, "kanji")       == 0) ||
	        (strcmp(flf->Encoding, "chinese-t")   == 0) ||
	        (strcmp(flf->Encoding, "chinese-t2")  == 0) ||
	        (strcmp(flf->Encoding, "chinese-t14") == 0) ||
	        (strcmp(flf->Encoding, "chinese-s")   == 0) ||
	        (strcmp(flf->Encoding, "korean")      == 0))
	    {
		composite(famset, flf->FamilyName, flf->name,flf->Encoding,fontdir);
		continue;
	    }
	    fprintf(famset, "/%s	(/%s)	_FontDirectoryFAM\n",
		    flf->FamilyName, flf->name);
	    for (i = 0; flf->FamilyName[i]; i++) {
		if (isupper(flf->FamilyName[i])) {
		    lcversion[i] = tolower(flf->FamilyName[i]);
		    UCexists++;
		} else {
		    lcversion[i] = flf->FamilyName[i];
		}
	    }
	    lcversion[i] = 0;
	    if (UCexists) {
		fprintf(famset, "/%s	/%s	_FontDirectorySYN\n",
			lcversion, flf->FamilyName);
	    }
	}

	/* Type 3 PostScript fonts */
	for (t3f = type3root; t3f; t3f = t3f->next) {
	    printf("%15s:  %s (Type 3)\n", t3f->fontname, t3f->filename);
	    fprintf(famset, "/%s	(/%s)	_FontDirectoryFAM\n",
		    t3f->fontname, t3f->filename);
	}

	/* Type 1  fonts */
	for (t1f = type1root; t1f; t1f = t1f->next) {
	  int	UCexists = 0;
	  char	lcversion[200];
	  printf("%15s:  %s (Type 1)\n", t1f->fontname, t1f->filename);
	  fprintf(famset, "/%s        (/%s)   _FontDirectoryFAM\n",
		  t1f->fontname, t1f->filename);
	  for (i = 0; t1f->fontname[i]; i++) {
	    if (isupper(t1f->fontname[i])) {
	      lcversion[i] = tolower(t1f->fontname[i]);
	      UCexists++;
	    } else {
	      lcversion[i] = t1f->fontname[i];
	    }
	  }
	  lcversion[i] = 0;
	  if (UCexists) {
	    fprintf(famset, "/%s    /%s     _FontDirectorySYN\n",
		    lcversion, t1f->fontname);
	  }
	}

	/* copy in the local Compat.list file */
	{
	    char         synbuf[BUFSIZ];
	    FILE	*syns;

	    sprintf(synbuf, "cat %s/Compat.list", fontdir);
	    syns = popen(synbuf, "r");
	    if (syns) {
		while (fgets(synbuf, BUFSIZ, syns) != NULL) {
		    fprintf(famset, "%s", synbuf);
		}
		pclose(syns);
	    }
	}
	fclose(famset);
    }
    if (nomatch) {
	printf("\t* No printer metric information available for these fonts\n");
    }
}


void
floatfr_array(fract *frmat, int len)
{
    float *flmat = (float *) frmat;
    int i;

    for (i=0; i<len; i++, flmat++, frmat++) {
        *flmat = (floatfr(*frmat));
    }
}


void
fractf_array(float *flmat, int len)
{
    fract *frmat = (fract *) flmat;
    int i;

    for (i=0; i<len; i++, frmat++, flmat++) {
        *frmat = (fractf(*flmat));
    }
}

/* Server has its own assert functions which are expected by Core/defs.h,
 * so bldfamily maintains private versions here.
 */

#ifdef DEBUG

/*
 * Supports server-specific assert functions (see assert_defs.h):
 *
 * assert(expr)		: abort if expr not true 
 * errorif(expr)	: abort if expr true
 * badarg(expr)		: abort if expr true
 * warningif(expr)	: warning if expr true
 */

/*
 * assert and abort
 */

int
assert_abort(int type, int x, char *exprstring, char *filename, int lineno)
{
    char buf[1024];

    if (!x) {
        char *typestring;

	switch (type) {
	    default:
	    case ASSERT_FAILED:  typestring = "Assertion failed"; break;
	    case ASSERT_ERRORIF: typestring = "Error";            break;
	    case ASSERT_BADARG:  typestring = "Bad argument";     break;
	}

        (void)sprintf(buf, "%s: \"%s\" [file %s, line %d]",
		      typestring, exprstring, filename, lineno);
	(void)fprintf(stderr, buf);
    }
    return 0;
}


/*
 * assert and continue
 */

int
assert_cont(int type, int x, char *exprstring, char *filename, int lineno)
{
    char buf[1024];

    if (!x) {
        char *typestring;

	switch (type) {
	    default:
	    case ASSERT_WARNINGIF: typestring = "Warning"; break;
	}

        (void)sprintf(buf, "%s: \"%s\" [file %s, line %d]",
		      typestring, exprstring, filename, lineno);
	(void)fprintf(stderr, buf);
    }
    return 0;
}

#endif /* DEBUG */

