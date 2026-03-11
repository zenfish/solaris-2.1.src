static char     sccsid[] = "@(#)test.c 1.2 5/26/92 Copyright 1984 Sun Micro";

#include "brd_dscp.h"

extern BIT_DESCRIPTION board[];
extern BIT_DESCRIPTION drg_group[], scp_group[];
extern BIT_DESCRIPTION badpage[];

main(argc,argv)
int argc;
char *argv[];
{
	unsigned mask, memgrp, page ;

	if ( argc < 2 ) {
	    printf("Usage: prp board_maskm [bad_group_mask] [bad_page_mask]\n");
	    exit();
	}

	sscanf(argv[1],"%x",&mask);
	printf("CPU borad POST result:\n");
	if ( report(mask,board) < 0 ) return ;

	if ( argc < 3 ) 
	    exit();
	sscanf(argv[2],"%x",&memgrp);
	printf("\n\tMemory test result:\n");
	if ( isdragon(mask) )
	    report(memgrp,drg_group);
	else
	    report(memgrp,scp_group);

	if ( argc < 4 )
	   exit();

	sscanf(argv[3],"%x",&page);
	report(page,badpage);
}
