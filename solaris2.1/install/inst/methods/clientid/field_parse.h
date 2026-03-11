/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ident	 "@(#)field_parse.h 1.3 91/06/13 SMI"

#ifndef		_field_parse_h
#define		_field_parse_h

/*
 * Defintions and declarations for field_line.c
 */

struct field_looktb {
	char		*field_stringp;
	int		field_value;
};

/*
 * Function prototypes
 */

extern int	field_parse(char *, unsigned int, unsigned int, char **);

extern int	field_input(FILE *, unsigned int, unsigned int, char **);

extern int	field_lookup(struct field_looktb *, char *, int);

extern int	igncase_cmp(char *, char *);

#endif		/* ! _field_parse_h */
