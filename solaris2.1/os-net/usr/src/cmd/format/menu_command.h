
#ifndef lint
#ident	"@(#)menu_command.h	1.3	91/07/18 SMI"
#endif	lint

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ifndef	_MENU_COMMAND_
#define	_MENU_COMMAND_


/*
 *	Prototypes for ANSI
 */
int	c_disk(void);
int	c_type(void);
int	c_partition(void);
int	c_current(void);
int	c_format(void);
int	c_repair(void);
int	c_show(void);
int	c_label(void);
int	c_analyze(void);
int	c_defect(void);
int	c_backup(void);
int	c_volname(void);
int	c_verify(void);
int	c_inquiry(void);

int	want_xy450_drive_type_change(daddr_t start, daddr_t end);
int	change_xy450_drive_type(void);


extern slist_t	ptag_choices[];
extern slist_t	pflag_choices[];

#endif	MENU_COMMAND
