
#ifndef lint
#ident	"@(#)ctlr_md21.h	1.9	91/07/30 SMI"
#endif	lint

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ifndef	__CTLR_MD21__
#define	__CTLR_MD21__


/*
 * Hardwired mode sense/mode select parameters
 */
#define	READ_RETRIES		16		/* default read retries */
#define	BUS_INACTIVITY_LIMIT	40		/* bus inactivity limit */


/*
 *	Prototypes for ANSI C compilers
 */
int	md_rdwr(int, int, daddr_t, int, caddr_t, int);
int	md_ck_format(void);
int	md_format(int, int, struct defect_list *);
int	md_ex_man(struct defect_list *);
int	md_ex_cur(struct defect_list *);
int	md_repair(int, int);
void	convert_old_list_to_new(struct defect_list *,
		struct scsi_format_params *);

#endif	!__CTLR_MD21__
