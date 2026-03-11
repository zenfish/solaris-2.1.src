
#ifndef lint
#ident	"@(#)modify_partition.h	1.2	91/07/18 SMI"
#endif	lint

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */
#ifndef	__MODIFY_PARTITION__
#define	__MODIFY_PARTITION__


/*
 *	Prototypes for ANSI C compilers
 */
int	p_modify(void);
void	adj_cyl_offset(struct dk_map *map);
int	check_map(struct dk_map *map);
void	get_user_map(struct dk_map *map, int float_part);

#endif	__MODIFY_PARTITION__
