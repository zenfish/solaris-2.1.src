/*
 *	boundary.h
 *
 *	Copyright (c) 1988-1992 Sun Microsystems Inc
 *	All Rights Reserved.
 */

#pragma ident	"@(#)boundary.h	1.3	92/07/14 SMI"

#include <nsswitch.h>
#include <rpcsvc/nis.h>

#ifdef	__STDC__
int	table_error_to_switch(nis_error);
#else	!__STDC__
int	table_error_to_switch();
#endif	__STDC__
