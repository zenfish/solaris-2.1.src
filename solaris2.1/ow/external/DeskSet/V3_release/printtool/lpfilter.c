/*	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/

#ident	"@(#)lpfilter.c	1.3	90/03/01 SMI"	/* SVr4.0 1.14	*/

#include "stdio.h"
#include "errno.h"
#include "string.h"
#include <locale.h>

#include "lp.h"
#include "filters.h"

#include <X11/X.h>
#include <xview/xview.h>
#include <xview/panel.h>
#include <xview/font.h>
#include "../ce/ce.h"
#include "../ce/ce_err.h"

#include "printtool.h"



extern char		*strerror();
#ifndef SVR4
extern char		*malloc();
#endif

extern int		sys_nerr;

typedef struct Printtool_Struct *PTO;
extern PTO pto;


set_filters (item, printer_name)

Panel_item	item;
char		*printer_name;

{
	register FILTER		*pf;

	char			*nl;
	char			**pt;
	int			choice_num = 1;
	int			matched;


	xv_set(item, PANEL_CHOICE_STRINGS, MGET("None"), 0, 0);

	while ((pf = getfilter(NAME_ALL))) {
		matched = FALSE;
		pt = pf->printers;
		while (*pt && !matched) {
			if ((!strcmp(*pt, printer_name)) || (!strcmp(*pt, MGET("any"))))
			{
				xv_set(item,
					PANEL_CHOICE_STRING, choice_num++, pf->name, 
					0);
				matched = TRUE;
			}
			pt++;
		}
	}

	xv_set(item,
		PANEL_CHOICE_STRING, choice_num, MGET("other:"), 
		0);

	pto->other_value = choice_num;

}
