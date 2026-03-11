
#ifndef lint
#ident	"@(#)ctlr_xy450.h	1.3	91/07/30 SMI"
#endif	lint

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ifndef	__CTLR_XY450__
#define	__CTLR_XY450__

/*
 *	Local prototypes for ANSI C compilers
 */
int	xy_rdwr(int, int, daddr_t, int, caddr_t, int);
int	xy_ck_format(void);
int	xy_format(daddr_t, daddr_t, struct defect_list *);
int	xy_ex_man(struct defect_list *);
int	xy_ex_cur(struct defect_list *);
int	xy_repair(daddr_t, int);
int	xy_fixblk(daddr_t, int, int hdr_cnt, void *header_buf, int);
int	xy_isbad(int cyl, int, int);
int	xy_addbad(daddr_t, daddr_t *);
struct xyerror *xy_finderr(u_int errno);
void	xy_printerr(u_int severity, u_int type, char *msg, u_int cmd, daddr_t);
int	xycmd(int, struct hdk_cmd *cmdblk, int);
u_int	xy_match(u_int hdr);
int	xy_index2ls(int, u_int *);
int	xy_ls2index(int ls, u_int *);
int	xy_check_skew(int, void *);
int	xy_readhdr(daddr_t, int, char *);
int	xy_writehdr(daddr_t, int, void *);
void	xy_getbad(daddr_t, int, void *, struct defect_list *);
int	xy_getdefs(int cyl, int, struct defect_list *);
void	xy_reverse(u_char *, int);

#endif	__CTLR_XY450__
