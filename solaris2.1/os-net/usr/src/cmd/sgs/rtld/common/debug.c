/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

/*
 *	Copyright (c) 1991 by Sun Microsystems, Inc.
 */
#ident	"@(#)debug.c	1.4	92/07/14 SMI"

#include	<signal.h>
#include	<fcntl.h>
#include	<sys/types.h>
#include	"externs.h"

#ifdef	DEBUG
/*
 * Define any common debug message strings.
 */
const char
	* Dbgmsg_pmff = "rtld:   addr=0x%x, 0x%x bytes; prog mapped from %s\n",
	* Dbgmsg_smfo = "rtld:   addr=0x%x, 0x%x bytes; seg mapped from "
			"offset=0x%x\n",
	* Dbgmsg_smfb = "rtld:   addr=0x%x, 0x%x bytes; seg mapped from "
			"%s (.bss)\n";

/*
 * Provide a debugging usage message.
 */
void
usage_debug()
{
	_rtfprintf(2, "debug: 1    display load map initialization\n");
	_rtfprintf(2, "debug: 2    display file search paths\n");
	_rtfprintf(2, "debug: 4    display memory (mmap) allocation\n");
	_rtfprintf(2, "debug: 8    display function binding processing\n");
	_rtfprintf(2, "debug: 16   display relocation processing\n");
	_rtfprintf(2, "debug: 32   display symbol processing\n");
	_rtfprintf(2, "debug: 64   display user interface (dl* calls)\n");
}
#endif

int _rt_no_plt_bind = 0;		/* don't do plt bindings */

/*
 * Print binding information to log file.  As most people don't know this
 * exists silently ignore errors (saves relocating an error message).
 */
void
_rtlogbind(
	char *	name,			/* name being bound */
	caddr_t	pc,			/* site of reference */
	char *	source,			/* object where "site" is */
	char *	destination)		/* object bound to */
{

	if (source == 0)
		source = (char *)_proc_name;
	if (destination == 0)
		destination = (char *)_proc_name;
	if (_rt_print_bindings == -1) {
		_rt_print_bindings =
		    open("./binding_log", (O_RDWR|O_CREAT|O_TRUNC), 0666);
		if (_rt_print_bindings == -1)
			_rt_print_bindings = 0;
	}
	if (_rt_print_bindings > 0)
		if (pc == 0)
			_rtfprintf(_rt_print_bindings, "%s: %s -> %s\n",
			    source, name, destination);
		else
			_rtfprintf(_rt_print_bindings, "%s(0x%x): %s -> %s\n",
			    source, pc, name, destination);
}
