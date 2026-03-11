
/*
 * Copyright (c) 1987 by Sun Microsystems, Inc.
 */

#ident	"@(#)rect_data.c	1.4	92/07/14 SMI"
/* From: SunOS4.1.2 "@(#)rect_data.c 15.4 89/09/05"; */

/*
 * rect_data.c: fix for shared libraries in SunOS4.0.  Code was isolated
 *		  from rectlist.c and rect.c 
 */


#include <sys/rect.h>
#include <sys/rectlist.h>

/*
 * rectlist constants
 */
struct	rectlist rl_null = {0, 0, 0, 0, 0, 0, 0, 0};

struct	rect rect_null   = {0, 0, 0, 0};
