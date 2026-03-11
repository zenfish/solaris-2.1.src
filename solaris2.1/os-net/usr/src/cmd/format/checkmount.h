
#ifndef lint
#ident	"@(#)checkmount.h	1.2	91/07/18 SMI"
#endif	lint

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */
#ifndef	_CHECKMOUNT_
#define	_CHECKMOUNT_


/*
 *	Prototypes for ANSI C
 */
int	checkmount(daddr_t start, daddr_t end);
int	check_label_with_mount();

#endif	!_CHECKMOUNT_
