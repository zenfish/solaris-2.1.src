#pragma ident	"@(#)map2ps.c	23.6	92/10/04 SMI"

/*
 * Copyright (c) 1989 by Sun Microsystems, Inc.
 */

/*-
 *	Compile map files
 */

#include <config/generic.h>
#include <portable/portable.h>

#include <stdio.h>
#include <ctype.h>
#include <fontutil/NameMap.h>

FILE       *hout,
           *psout;
char       *hname = 0,
           *psname = "fontmaps.ps";

struct map_list *map_list_root;

#define LINEWIDTH 78

main(int argc, char *argv[]) {
    int         filesopened = 0;
    register    cols = 0;
    register    i,
                j;
    register struct map_list *map;
    char       *prevmap = 0;
    short	altindex;
    char       *src;

    while (--argc > 0)
	if ((++argv)[0][0] == '-')
	    switch (argv[0][1]) {
	    case 'h':
		if (argv[0][2])
		    hname = &argv[0][2];
		else
		    hname = "fontmaps.h";
		break;
	    case 'p':
		if (argv[0][2])
		    psname = &argv[0][2];
		else
		    psname = 0;
		break;
	    default:
		fprintf(stderr, "Illegal option: %s\n", argv[0]);
		exit(1);
	    }
	else if (parsemap(argv[0]) == 0) {
	    fprintf(stderr, "Error in %s\n", argv[0]);
	    exit(1);
	}
    if (hname)
	if ((hout = fopen(hname, "w")) == 0) {
	    fprintf(stderr, "Can't create %s\n", hname);
	    exit(1);
	} else
	    fprintf(stderr, "\tWriting %s\n", hname);
    if (psname)
	if ((psout = fopen(psname, "w")) == 0) {
	    fprintf(stderr, "Can't create %s\n", psname);
	    exit(1);
	} else
	    fprintf(stderr, "\tWriting %s\n", psname);
    for (map = map_list_root; map; map = map->next) {
	struct NameMap *names[256];
	memset(names, 0, sizeof names);
	if (psout)
	    fprintf(psout, "ExternalEncodingDirectory /%s [\n", map->name);
	if (hout)
	    fprintf(hout, "static struct NameMap e_%s[] = {\n", map->name);

	/* Undocumented feature:  if no PostScript index, fill in w/ native. */
	for (i = 0; map->map[i].name; i++) {
	    if ((map->map[i].PostScript_index < 0
		 || map->map[i].PostScript_index > 255)
		    && map->map[i].index >= 0
		    && map->map[i].index <= 255)
		map->map[i].PostScript_index = map->map[i].index;

	    /* Map character names to PostScript index positions. */
	    if (map->map[i].PostScript_index >= 0
		    && map->map[i].PostScript_index <= 255)
		names[map->map[i].PostScript_index] = &map->map[i];

	    /* Perform same mapping for alternate PostScript indices. */
	    src = map->map[i].alternates;
	    for(;;) {
		while (isspace(*src)) 
		    src++;
		if (!isdigit(*src)) 
		    break;
		altindex = *src - '0'; 
		while (isdigit(*++src))
		    altindex = altindex * 10 +  *src - '0';
	        if (altindex >= 0 && altindex <= 255)
		    names[altindex] = &map->map[i];
	    }
	}
	cols = 0;
	for (i = 0, j = 0; map->map[i].name; i++, j++) {
	    if (map->map[i].index != j) {
		cols += 5;
		if (cols > LINEWIDTH)
		    if (psout)
			fprintf(psout, "\n"), cols = 5;
		j = map->map[i].index;
		if (psout)
		    fprintf(psout, "%d ", j);
	    }
	    cols += 2 + map->map[i].namesize;
	    if (cols > LINEWIDTH)
		if (psout)
		    fprintf(psout, "\n"), cols = map->map[i].namesize + 2;
	    if (psout)
		fprintf(psout, "/%s ", map->map[i].name);
	    if (hout) {
		fprintf(hout, "\t\"%s\", %d, %d, %d, \"%s\",\n",
			map->map[i].name, map->map[i].namesize,
			map->map[i].index, map->map[i].PostScript_index,
			map->map[i].alternates);
	    }
	}
	if (psout)
	    fprintf(psout, "] readonly put\n\n");
	if (hout) {
	    fprintf(hout, "    0, 0, 0\n};\n\n");
	    fprintf(hout, "static struct map_list h_%s = { \"%s\", e_%s, ", map->name, map->name, map->name);
	    if (prevmap == 0)
		fprintf(hout, "0");
	    else
		fprintf(hout, "&h_%s", prevmap);
	    prevmap = map->name;
	    fprintf(hout, ", %d };\n\n", map->maplength);
	}
	if (psout) {
	    fprintf(psout, "EncodingDirectory /%s [\n", map->name);
	    cols = 0;
	    for (i = 0; i < 256; i++) {
		register char *s;
		register    len;
		if (names[i])
		    s = names[i]->name, len = names[i]->namesize;
		else
		    s = ".notdef", len = 7;
		cols += 2 + len;
		if (cols > LINEWIDTH)
		    fprintf(psout, "\n"), cols = len + 2;
		fprintf(psout, "/%s ", s);
	    }
	    fprintf(psout, "] readonly put\n\n");
	}
    }
    if (hout) {
	if (prevmap)
	    fprintf(hout, "struct map_list *map_list_root = &h_%s;\n", prevmap);
	fclose(hout);
    }
    if (psout)
	fclose(psout);
    exit(0);
}
