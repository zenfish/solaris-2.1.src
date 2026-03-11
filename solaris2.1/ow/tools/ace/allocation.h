/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */

#ifndef _ALLOCATION_H
#define _ALLOCATION_H

#pragma ident "@(#)allocation.h	1.1 92/06/28	SMI"

extern void resetstorage(void);
extern void markstorage(void);
extern void protectstorage(void);
extern void DumpMemStats(void);

#endif /* _ALLOCATION_H */
