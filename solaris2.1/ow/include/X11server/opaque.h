/* @(#)opaque.h 24.2 91/01/11 */

/*
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 */

/*
 * opaque.h
 */

#ifndef _opaque_h
#define _opaque_h

extern char *defaultTextFont;
extern char *defaultCursorFont;
extern long MaxClients;
extern int isItTimeToYield;

extern void FreeResource();
extern REF REFLookupIDByType();
extern REF REFLookupIDByClass();
#ifdef XONLY_EVENTS
extern int	TimeOutValue;
#endif
extern int argcGlobal;
extern char **argvGlobal;

#endif /* _opaque_h */
