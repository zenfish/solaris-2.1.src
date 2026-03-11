/*
 * Copyright (c) 1988, Sun Microsystems, Inc.  All Rights Reserved.
 * Sun considers its source code as an unpublished, proprietary
 * trade secret, and it is available only under strict license
 * provisions.  This copyright notice is placed here only to protect
 * Sun in the event the source is deemed a published work.  Dissassembly,
 * decompilation, or other means of reducing the object code to human
 * readable form is prohibited by the license agreement under which
 * this code is provided to the user or company in possession of this
 * copy.

 * RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the 
 * Government is subject to restrictions as set forth in subparagraph 
 * (c)(1)(ii) of the Rights in Technical Data and Computer Software 
 * clause at DFARS 52.227-7013 and in similar clauses in the FAR and 
 * NASA FAR Supplement.
 */

#include <stdio.h>
#include <sys/types.h>
#include <sys/param.h>
#include "makestate.h"

static	Stritem		hdr;
static	Stritem		*bpatch = &hdr;

/*
 * Keep a linked list of extra files.
 */
void
nse_depinfo_comp_add(file)
	char		*file;
{
	nse_depinfo_add(&bpatch, file);
}

/*
 * Write the list of extra files to the .nse_depinfo file.
 */
void
nse_depinfo_comp_done()
{
	nse_depinfo_done(hdr, "-COMP");
}
