/* @(#)tooltalk.h	1.1 1/24/91 Copyright Sun Microsystems, Inc. 1987-1991 */

#ifndef	tooltalk_h
#define	tooltalk_h

#ifndef	FM_ULOCK
#define	FM_ULOCK	0
#define	FM_LOCK		1
#define	FM_NOTIFY	2
#endif

#define	DS_REQ_UNLOCK	"rulock"
#define	DS_REQ_TLOCK	"tlock"

typedef	enum {
	HS_REJECT,
	HS_REPLY,
	HS_FAIL,
	HS_NO_REPLY,
} Handler_status;

#endif	tooltalk_h
