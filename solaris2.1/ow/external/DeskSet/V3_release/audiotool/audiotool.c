/* Copyright (c) 1990 by Sun Microsystems, Inc. */
#ident	"@(#)audiotool.c	1.7	91/07/17 SMI"


#include <sys/param.h>
#include <sys/file.h>
#include <sys/time.h>
#include <sys/ioctl.h>
#include <stropts.h>
#include <stdio.h>
#include <sys/types.h>

#include <xview/xview.h>

#include "atool_panel_impl.h"
#include "atool_panel.h"
#include <atool_i18n.h>

main(argc, argv)
	int		argc;
	char		**argv;
{
	caddr_t		pdata;	/* panel data */
	char		*Prog;	/* name of program */

	Prog = argv[0];

	/* Initialize the panel */
	if ((pdata = AudPanel_Init(NULL, &argc, argv)) == NULL)
		fprintf(stderr, 
		    DGET("atool_labels", "%s: could not create audio panel\n"), 
		    Prog);

#ifdef notdef			/* XXX - what if iconic?! */
	AudPanel_Show(pdata);
#endif

	/* Turn control over to XView. */
	xv_main_loop((Xv_opaque)AudPanel_Gethandle(pdata));
	fflush(stderr);
	exit(0);
}
