
#ifndef lint
#ident	"@(#)main.h	1.3	91/07/18 SMI"
#endif	lint

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ifndef	__MAIN__
#define	__MAIN__

/*
 *	Prototypes for ANSI C compilers
 */
void	main(int argc, char *argv[]);
int	notify_unix(void);
void	init_globals(struct disk_info *disk);
void	get_disk_characteristics(void);
void	check_xy450_drive_type(void);

#endif	__MAIN__
