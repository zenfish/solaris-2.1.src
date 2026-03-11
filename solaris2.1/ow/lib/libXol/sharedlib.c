#pragma ident	"@(#)sharedlib.c	1.2	92/02/26 lib/libXol SMI"	/* OLIT	*/

/*
 *	Copyright (C) 1986,1992  Sun Microsystems, Inc
 *			All rights reserved.
 *		Notice of copyright on this source code
 *		product does not indicate publication.
 *
 * RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by
 * the U.S. Government is subject to restrictions as set forth
 * in subparagraph (c)(1)(ii) of the Rights in Technical Data
 * and Computer Software Clause at DFARS 252.227-7013 (Oct. 1988)
 * and FAR 52.227-19 (c) (June 1987).
 *
 *	Sun Microsystems, Inc., 2550 Garcia Avenue,
 *	Mountain View, California 94043.
 *
 */


#include <Xol/OpenLookP.h>

#include <X11/IntrinsicP.h>


/*
 * One of the following routines will be called by every toolkit
 * application, forcing this file to be statically linked.
 */


/* 
 * Prototypes imported from OlCommon.c and RootShell.c, respectively.
 */

extern Widget		_OlInitialize(
	const char*	shell_name,	/* initial shell instance name */
	const char*	classname,	/* application class */
	XrmOptionDescRec* urlist,	/* options list	*/
	Cardinal	num_urs,	/* number of options */
	Cardinal*	argc,		/* pointer to argc */
	char*		argv[]
);

extern void		_OlToolkitInitialize(XtPointer param);


/* needed to pull in libXt.sa */
/* Set but not used! */
static void	(*_OlInherit)(void) = _XtInherit;


Widget
OlInitialize(
	const char*		shell_name,	/* initial shell instance name */
	const char*		classname,	/* application class */
	XrmOptionDescRec*	urlist,
	Cardinal		num_urs,
	Cardinal*		argc,
	char*			argv[])
{

	return (_OlInitialize(shell_name, classname, urlist, num_urs, argc,
		argv));
}


void
OlToolkitInitialize(XtPointer param)
{

	_OlToolkitInitialize(param);
}
