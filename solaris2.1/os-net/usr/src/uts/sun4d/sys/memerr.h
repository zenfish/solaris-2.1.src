/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */

#ifndef	_SYS_MEMERR_H
#define	_SYS_MEMERR_H

#ident	"@(#)memerr.h	1.8	92/09/03 SMI"	/* SunOS-4.1 1.9	*/

#ifdef	__cplusplus
extern "C" {
#endif

/*
 * All sun4d implementations have ECC
 * XXX <insert design overview here>
 */

void memerr_init(void);
void memerr_CE_handler(u_int bus);
void memerr_UE_handler(u_int bus);

#ifdef	__cplusplus
}
#endif

#endif	/* _SYS_MEMERR_H */
