#pragma ident "@(#)parsemap.c	23.8 92/08/11	SMI"

/*
 * Copyright (c) 1989 by Sun Microsystems, Inc.
 */

/*-
 *	Parse a character code map file
 *	parsemap.c, Fri Jun  2 11:33:17 1989
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <fontutil/NameMap.h>

#define	MAPLINELEN	1000

static int
pcompare(const void *p1, const void *p2) {
    return ((struct NameMap *)p1)->index - ((struct NameMap *)p2)->index;
}

struct map_list *
parsemap(char *filename) {
    char		*src,
    			*dst;
    FILE		*in = fopen(filename, "r");
    char		 line[MAPLINELEN],
    			 mapname[100];
    struct NameMap	*pairs;
    int         	 npairs,
                	 pairsize = 10;
    struct map_list	*ret;
    short		alternatessize;

    mapname[0] = 0;
    if (in == NULL) {
	(void)fprintf(stderr, "Cannot open %s\n", filename);
	return NULL;
    }
    pairs  = (struct NameMap *)malloc(pairsize * sizeof *pairs + sizeof *pairs);
    npairs = 0;

    /* Get optional encoding map name */
    while (fgets(line, sizeof line, in) != NULL) {
	struct NameMap *this;
	src = line;
	if (!isdigit(*src)) {
	    if (isalpha(*src) && (mapname[0] == 0)) {
		dst = mapname;
		do *dst++ = *src++;
		while (isalnum(*src) || (*src == '_'));
	    } else {
		continue;
	    }
	    *dst++ = 0;
	    continue;
	}
	if (npairs >= pairsize) {
	    pairsize = npairs * 2;
	    pairs    = (struct NameMap *)
	    	       realloc(pairs, pairsize * sizeof *pairs + sizeof *pairs);
	}
	this                   = &pairs[npairs];
	this->index            = *src - '0';
	this->PostScript_index = -1;

	/* Get native encoding index */
	while (isdigit(*++src)) {
	    this->index = this->index * 10 + *src - '0';
	}
	while (isspace(*src)) {
	    src++;
	}
	dst = src;

	/* Get character name */
	while (isalnum(*src) || (*src == '_') || (*src == '-')) {
	    src++;
	}
	if (src <= dst) {
	    continue;
	}
	this->namesize             = src - dst;
	this->name                 = (char *)malloc(this->namesize + 1);
	(void)strncpy(this->name, dst, this->namesize);
	this->name[this->namesize] = 0;
	while (isspace(*src)) {
	    src++;
	}
	
	/* Get optional PostScript encoding index */
	if (isdigit(*src)) {
	    this->PostScript_index = *src - '0';
	    while (isdigit(*++src)) {
	      this->PostScript_index = this->PostScript_index * 10 + *src - '0';
	    }
	}

	/* Get optional list of alternate PostScript encodings uninterpreted */
	dst = src;
	while (*src != '\n') {
	    src++;
	}
	alternatessize                   = src - dst;
	this->alternates                 = (char *)malloc(alternatessize + 1);
	(void)strncpy(this->alternates, dst, alternatessize);
	this->alternates[alternatessize] = 0;
	npairs++;
    }
    if (npairs == 0) {
	return NULL;
    }
    if (mapname[0] == 0) {
	src = filename;
	dst = mapname;
	while (*src) {
	    switch (*src) {
	    case '/':
		src++;
		dst = mapname;
		break;
	    case '.':
		*dst++ = 0;
		src++;
	    default:
		*dst++ = *src++;
	    }
	}
	*dst++ = 0;
    }
    for (src = mapname; *src; src++) {
	if (isupper(*src)) {
	    *src = tolower(*src);
	}
    }
    pairs[npairs].name     = 0;
    pairs[npairs].namesize = 0;
    pairs[npairs].index    = 0;
    qsort(pairs, npairs, sizeof *pairs, pcompare);
    ret            = (struct map_list *)
    		     malloc(sizeof *ret + strlen(mapname) + 1);
    ret->name      = (char *)(ret+1);
    (void)strcpy(ret->name, mapname);
    ret->map       = pairs;
    ret->next      = map_list_root;
    map_list_root  = ret;
    ret->maplength = npairs;
    return ret;
}
