/* Copyright (c) 1991 by Sun Microsystems, Inc. */

#ifndef _MULTIMEDIA_ATOOL_DEBUG_H
#define	_MULTIMEDIA_ATOOL_DEBUG_H

#ident	"@(#)atool_debug.h	1.2	91/07/22 SMI"

/* debugging stuff */

#ifdef DEBUG
#ifndef DEBUG_PRINT
# define DEBUG_PRINT
#endif
#endif

/* some different debug levels */
#define D_DND	0x01
#define D_x02	0x02
#define D_x04	0x04
#define D_x08	0x08
#define D_x10	0x10
#define D_x20	0x20
#define D_x40	0x40
#define D_x80	0x80
#define D_ALL	0xff

extern void _dbgprintf(int level, char *format, ...);
extern void set_debug_level(int level);

#ifdef DEBUG_PRINT
#define DBGOUT(args)    (void) _dbgprintf args
#else
#define DBGOUT(args)
#endif /*!DEBUG_PRINT*/

#endif /* !_MULTIMEDIA_ATOOL_DEBUG_H */
