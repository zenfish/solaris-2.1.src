
#ifndef lint
#ident	"@(#)menu_scsi.h	1.1	91/07/18 SMI"
#endif	lint

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ifndef	__MENU_SCSI__
#define	__MENU_SCSI__

/*
 *	Prototypes for ANSI
 */
int	c_scsi(void);
int	do_mode_sense(int);
int	do_mode_sense_all(void);
int	do_mode_select(struct chg_list *);
int	do_format(void);
void	do_list(void);
int	do_inquiry(void);

#endif	!__MENU_SCSI__
