
#ifndef lint
#ident	"@(#)ctlr_id.h	1.3	92/01/16 SMI"
#endif	lint

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ifndef	__CTLR_ID__
#define	__CTLR_ID__


int	id_rdwr(int, int, daddr_t, int, caddr_t, int);
int	id_ck_format(void);
int	id_format(daddr_t, daddr_t, struct defect_list *);
int	id_ex_man(struct defect_list *);
int	id_ex_cur(struct defect_list *);
int	id_repair(daddr_t, int);
int	id_wr_cur(struct defect_list *);
int	idcmd(int, struct hdk_cmd *, int);

#endif	!__CTLR_ID__
