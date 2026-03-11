#ident "@(#)shapes.h	23.3 91/07/07 LIBSHAPES/INCLUDE/DI SMI"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */


/*
 * SH_INT.H - Shapes internal header
 * Included in all internal Shapes code
 */

#ifndef	_SH_INT

#include "sh_main.h"
#include "sh_error.h"
#include "sh_class.h"
#include "sh_SHAPE.h"	 /* Since SHAPE is now an embedded object */
			 /* CTX, RASTER, CURSOR, all need this */

typedef void    (*RND_FUNC)();
typedef PATH_POINT *(*PATH_FUNC)();

#ifdef	DEBUG
#include <stdio.h>
extern	Unsgn8	sh_dbg;
#define	FAST	
#define assert(x) (!(x) ? fprintf(stderr, \
	"Assertion failed \"x\" [file %s, line %d]\n", __FILE__, __LINE__), \
	fflush(stderr) : 0)

#else	/* DEBUG */
#define	FAST	register
#define	assert(x)
#endif	/* DEBUG */

#ifndef	NULL
#define	NULL	0
#endif	/* NULL */

#define	EOS	'\0'
#define	YES	1
#define	NO	0
#define	ERR	(-1)
#define	local	extern

#define	FOREVER	for(;;)
#define	BYTEMSK	0XFF

#define abs(x) (((x) > 0) ? (x) : -(x))
#define	eprintf	printf
#define	errexit(s,a,b) {eprintf(s,a);exit(b);}
#define error(s,a,b) {eprintf(s,a);return(b);}

#define	_SH_INT
#endif	/* _SH_INT */
