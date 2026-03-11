#pragma ident "@(#)fontnames.c	23.3 92/07/14	SMI"

/*
 * Copyright (c) 1985 by Sun Microsystems, Inc.
 */

/*-
	Routines for computing NeWS font file names
	from from PostScript FontNames

	fontnames.c, Fri Apr 24 15:05:20 1987
 */

#include <stdio.h>
#include <string.h>
#include <ctype.h>

#define islvowel(c) ((c) == 'a' || (c) == 'e' || (c) == 'i' || \
		     (c) == 'o' || (c) == 'u' || (c) == 'y')

struct strmatch {
    char       *old;
    char       *new;
};

struct strmatch suftab[] = {
    "Bold",		"B",
    "Black",		"B",
    "Book",		"Bk",
    "Bright",		"Br",
    "Condensed",	"C",
    "Cursive",		"Cu",
    "Demi",		"Dm",
    "Fixed",		"F",
    "Italic",		"I",
    "Light",		"L",
    "Medium",		"M",
    "Narrow",		"Nrr",
    "Oblique",		"O",
    "Roman",		"R",
    "Sans",		"S",
    "Swash",		"Sw",
    "Typewriter",	"T",
    0, 0
};

struct strmatch roottab[] = {
    "Boston",		"Btn",
    "boston",		"btn",
    "Century",		"Cty",
    "century",		"cty",
    "Courier",		"Crr",
    "courier",		"crr",
    "Charter",		"char",
    "charter",		"char",
    "Cyrillic",		"Crl",
    "cyrillic",		"crl",
    "Helvetica",	"Hlv",
    "helvetica",	"hlv",
    "Icon",		"Icn",
    "Lucida",		"Lcd",
    "lucida",		"lcd",
    "Screen",		"Scn",
    "screen",		"scn",
    "Symbol",		"Smb",
    "symbol",		"smb",
    "Times",		"Tms",
    "times",		"tms",
    "Zapf",		"Zpf",
    "zapf",		"zpf",
    "AvantGarde",	"AvG",
    "avantgarde",	"avg",
    "Bembo",		"Bmb",
    "bembo",		"bmb",
    "Bookman",		"Bkm",
    "bookman",		"bkm",
    "GillSans",		"GilS",
    "gillsans",		"gils",
    "NewCenturySchlbk",	"NwCS",
    "newcenturyschlbk",	"nwcs",
    "Palatino",		"Plt",
    "palatino",		"plt",
    "Rockwell",		"Rkw",
    "rockwell",		"rkw",
    "ZapfChancery",	"ZpC",
    "zapfchancery",	"zpc",
    "ZapfDingbats",	"ZpD",
    "zapfdingbats",	"zpd",
    "Cursor",		"Csr",
    "cursor",		"csr",
    0, 0
};


static int
foldedeq(char *s1, char *s2, int len) {
    while (--len >= 0) {
	if (tolower(*s1) != tolower(*s2)) {
	    return 0;
	}
	s1++;
	s2++;
    }
    return 1;
}


void
CompressFilename(char *name, int max_fn_length) {
    int    length;
    
    if ((max_fn_length <= 0) || (strlen(name) <= max_fn_length)) {
	return;
    }
    {
	struct strmatch	*s;
	char		*pfs;
	int		 len;
	
	for (s = roottab; s->old; s++)
	    if (   (name[0] == s->old[0])
	        && (name[len = strlen(s->old)] < 'a')
	        && (strncmp(name, s->old, len) == 0))
	    {
		(void)sprintf(name, name[len] < 'A' ? "%s%s" : "%s-%s",
			s->new, name + len);
		break;
	    }
	for (pfs = name; *pfs && *pfs != '-'; pfs++);
	if (*pfs == '-') {
	    char *out = pfs;
	    pfs++;
	    while (*pfs) {
		for (s = suftab; s->old; s++)
		    if (   (pfs[0] == s->old[0])
		        && (foldedeq(pfs, s->old, strlen(s->old))))
		    {
			(void)strcpy(out, s->new);
			out += strlen(s->new);
			pfs += strlen(s->old);
			break;
		    }
		if (s->old == 0) {
		    *out++ = *pfs++;
		}
	    }
	    *out++ = 0;
	}
    }
    length = strlen(name);
    while (length > max_fn_length) {
	char	*p,
		*best;
	int	 bestv,
		 n;
	int	distu = 0;
	
	length--;
	bestv = -999;
	p     = best = name;
	for (n = length; --n >= 0;) {
	    int    v;
	    
	    if (islower(*p)) {
		v     = 300 + ++distu + (islvowel(*p)
			? 50
			: 0);
	    } else if (isdigit(*p)) {
		v     = 200;
	    } else if (isupper(*p)) {
		v     = 100;
		distu = 0;
	    } else {
		v     = 400;
	    }
	    if (v >= bestv) {
		bestv = v;
		best  = p;
	    }
	    p++;
	}
	while (best[1]) {
	    best[0] = best[1];
	    best++;
	}
	*best++ = 0;
    }
}
