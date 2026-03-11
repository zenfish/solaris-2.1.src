
#ifndef lint
#ident	"@(#)add_definition.h	1.2	91/07/18 SMI"
#endif	lint

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ifndef	_ADD_DEFINITION_
#define	_ADD_DEFINITION_


/*
 *	Prototypes for ANSI C compilers
 */
int	add_definition(void);
void	add_disktype(FILE *fd, struct disk_info *disk_info);
void	add_partition(FILE *fd, struct disk_info *,
		struct partition_info *);
int	add_entry(int col, FILE *fd, char *format, ...);

#endif	_ADD_DEFINITION_
