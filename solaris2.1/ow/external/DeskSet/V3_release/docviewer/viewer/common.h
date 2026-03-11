#ifndef	_COMMON_H_
#define	_COMMON_H_

#ident "@(#)common.h	1.53 91/11/15 Copyright 1989 Sun Microsystems, Inc."

#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <doc/common.h>
#include <doc/console.h>
#include <sys/time.h>
#include "spothelp.h"

#ifdef SVR4
#include <locale.h>
#endif

// Forward class declarations
class	NOTIFY;
class	ABCLIENT;

// Typedefs

typedef	unsigned int	GROK;

typedef enum {
	FULL_PAGE = 0,
	PART_PAGE = 1,
} ViewMode;

typedef struct timeval	TimeVal;

// Some defined constants
#define	PTS_PER_INCH		72

// Common char values
#define	NEWLINE		(char) 0x0a
#define	SLASH		(char) 0x2f

// Common macros
#define	ABS(x)			(((x) >= 0) ? (x) : -(x))
#define	Bell(Frame)		window_bell(Frame)
#define	InchesToPts(in)		((in) * (float) PTS_PER_INCH)
#define	PtsToInches(pt)		((float) (pt) / (float) PTS_PER_INCH)
#define	streq(s1,s2)		(strcmp((s1),(s2)) == 0)
#define	strneq(s1,s2,n)		(strncmp((s1),(s2),(n))  ==  0)

// UnCommon macros
#define	DocHght(b)		((b)->ur_y-(b)->ll_y)
#define	DocWdth(b)		((b)->ur_x-(b)->ll_x)

// External variables
extern NOTIFY	*notify;
extern char	*ab_version;
extern ABCLIENT	*answerbook;
extern CONSOLE	console;
#endif	/* _COMMON_H_ */
