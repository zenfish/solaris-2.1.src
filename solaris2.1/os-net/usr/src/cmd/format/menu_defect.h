#ifndef lint
#ident	"@(#)menu_defect.h	1.3	91/07/18 SMI"
#endif	lint

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#ifndef	__MENU_DEFECT__
#define	__MENU_DEFECT__

/*
 *	Prototypes for ANSI C compilers
 */
int	d_restore(void);
int	d_original(void);
int	d_extract(void);
int	d_add(void);
int	d_delete(void);
int	d_print(void);
int	d_dump(void);
int	d_load(void);
int	d_commit(void);
int	do_commit(void);
int	commit_list(void);
int	d_create(void);
int	d_primary(void);
int	d_grown(void);
int	d_both(void);

#endif	!__MENU_DEFECT__
