/*
 * ttmv.cc - Link Service/ToolTalk wrapper for mv(1).
 *
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 *
 */

#include <stdlib.h>
#include <locale.h>
#include <util/copyright.h>
#include "mover.h"

TT_INSERT_COPYRIGHT

#ifdef OPT_PATCH
static char PatchID[] = "Patch Id: 100626_03.";
static int Patch_ID100626_03;
#endif

/*
 * main()
 */
void
main(int argc, char **argv)
{
	Tt_status	tterr = TT_OK;
	mover	       *ttmv = new mover( argv[0] );

	setlocale( LC_ALL , "" );
	ttmv->parse_args( argc, argv );
	tterr = ttmv->open_tt();

	if (ttmv->tt_opened()) {
		tterr = ttmv->do_ttmv();
	}
	if (    ttmv->should_mv()
	        /*
		 * I take the -f option pretty seriously, so I'll move
		 * the actual files even though the ttmv failed.
		 */
	     && ((tterr <= TT_WRN_LAST) || ttmv->force()))
	{
		int err = ttmv->do_mv();
		if (err != 0) {
			(void)ttmv->close_tt();
			exit( err );
		}
	}

	(void)ttmv->close_tt();

	if ((tterr > TT_WRN_LAST) && (! ttmv->force())) {
		exit(1);
	} else {
		exit(0);
	}
}
