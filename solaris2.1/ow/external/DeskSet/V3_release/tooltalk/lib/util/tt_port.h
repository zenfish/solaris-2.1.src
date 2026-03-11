/*
 *
 * tt_port.h
 *
 * Routines for centralizing portability problems.
 *
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#if !defined(_TT_PORT_H)
#define _TT_PORT_H

extern int	_tt_gethostname(char *name, int len);
extern int	_tt_getdtablesize(void);
extern long	_tt_gethostid(void);

#endif
