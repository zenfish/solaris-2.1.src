
#ifndef	lint
#ident	"@(#)label.h	1.4	92/01/16 SMI"
#endif	lint

#ifndef	__LABEL__
#define	__LABEL__

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

/*
 *	Prototypes for ANSI C compilers
 */
int	checklabel(struct dk_label *label);
int	checksum(struct dk_label *label, int mode);
int	trim_id(char *id);
int	write_label(void);
int	read_label(int fd, struct dk_label *label);
int	vtoc_to_label(struct dk_label *label, struct vtoc *vtoc,
		struct dk_geom *geom);
int	label_to_vtoc(struct vtoc *vtoc, struct dk_label *label);

#endif	__LABEL__
