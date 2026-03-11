/* @(#)NameMap.h 23.2 91/05/13 */

/*
 * Copyright (c) 1984 by Sun Microsystems, Inc.
 */

/*-
	character name->index mapping tables

	NameMap.c, Wed Jun  5 09:18:46 1985
 */


struct NameMap {
    char       *name;			/* character name */
    short       namesize;		/* length of name */
    short       index;			/* Native Encoding index */
    short	PostScript_index;	/* PostScript Encoding index */
    char       *alternates;		/* Alternate PostScript encodings */
};

struct map_list {
    char       *name;
    struct NameMap *map;
    struct map_list *next;
    long maplength;
};

extern struct map_list *map_list_root;
extern struct map_list *parsemap(), *find_map();
