/*
 * Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved. Sun
 * considers its source code as an unpublished, proprietary trade secret, and
 * it is available only under strict license provisions.  This copyright
 * notice is placed here only to protect Sun in the event the source is
 * deemed a published work.  Dissassembly, decompilation, or other means of
 * reducing the object code to human readable form is prohibited by the
 * license agreement under which this code is provided to the user or company
 * in possession of this copy.
 * 
 * RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the Government
 * is subject to restrictions as set forth in subparagraph (c)(1)(ii) of the
 * Rights in Technical Data and Computer Software clause at DFARS 52.227-7013
 * and in similar clauses in the FAR and NASA FAR Supplement.
 */

#ifndef lint
#ident "@(#)sw_locale.c 1.4 92/06/19"
#endif

#include <string.h>
#include <sys/param.h>
#include <libintl.h>

#include "install.h"
#include "software.h"
#include "tty_ui.h"

/*
00000000001111111111222222222233333333334444444444555555555566666666667777777777
01234567890123456789012345678901234567890123456789012345678901234567890123456789
00
01          *** Localizations to Install *** 
02 
03Available localizations: 
04 
05      [a] Swiss German 
06      [b] Italian 
07      [c]
08      [d] 
09    * [e] 
10 
11 
12 
13 
14 
15 
16 
17 
18- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - 
19                         * = selected (localizations will be included) 
20Select an option: 
21Type [a-?] to include a localization 
22  or [Return] to return 
23
 */

#define		ROW1	5
#define		ROWN	17	/* 12 rows total */

#define		COL1	6
#define		COL2	38

static char    *loc_ids = "abcdefghijklmnopqrstuvwxyz";

#define LOCALE_MENU_TITLE 	gettext("Localizations to Install")
#define AVAILABLE_LOCALES 	gettext("Available Localizations:")
#define SELECT_OPTION 		gettext("Select an option:")
#define RETURN_TO_CUSTOM_MENU	gettext("or [Return] to return to the %s Customization Menu")
#define LOCALE_LEGEND 		gettext("Legend:  * = selected")
#define SERVER_STRING		gettext("Server")
#define STANDALONE_STRING	gettext("Standalone")
#define DATALESS_STRING   	gettext("Dataless Client")
#define NO_LOCALES_ERROR_MESSAGE  gettext("There are no localization choices available for installation.")

void
do_locale()
{
    Locale         *lp, *last_loc, *all_locales = get_all_locales();
    char           *cp;
    int             row, col, nlocales, lastmenuline, ch, n;
    int             machinetype = get_machinetype();
    row = LINES - 1;

    if (all_locales == (Locale *) NULL) {
      overlay_error(NO_LOCALES_ERROR_MESSAGE);
      return;
    }

    (void) erase();
    (void) mvprintw(1, 12, "*** %s ***", LOCALE_MENU_TITLE);
    (void) mvprintw(3, 2, AVAILABLE_LOCALES);
    (void) mvprintw(row--, 2, SELECT_OPTION);
    --row;
    (void) mvprintw(row--, 4, RETURN_TO_CUSTOM_MENU,
		    (machinetype == SERVER) ? SERVER_STRING :
		    (machinetype == DATALESS) ? DATALESS_STRING :
		    STANDALONE_STRING);
    row -= 2;
    (void) mvprintw(row--, 2, LOCALE_LEGEND);

    lastmenuline = row;

    for (;;)
    {
	nlocales = 0;
	col = COL1;
	for (row = ROW1, lp = all_locales;
	     lp;
	     lp = lp->next, nlocales++, row++)
	{
	    if (row == lastmenuline)
	    {
		row = ROW1;
		col = COL2;
	    }
	    (void) mvprintw(row, col, "%c[%c] %s",
			    (lp->selected) ? '*' : ' ',
			    loc_ids[nlocales], lp->language);
	}

#define S_HOTKEY_FMT_STRING gettext("Type [a] to include %s localization")
#define M_HOTKEY_FMT_STRING gettext("Type [a-%c] to include that localization")

	/* fix prompt */
	if (nlocales == 1)
	{
	    (void) mvprintw(LINES - 4, 2, S_HOTKEY_FMT_STRING,
			    all_locales->language);
	} else
	    (void) mvprintw(LINES - 4, 2, M_HOTKEY_FMT_STRING,
			    'a' + nlocales - 1);

	(void) move(LINES - 1, strlen(SELECT_OPTION)+3);
	ch = Zgetch();

	if ((cp = strchr(loc_ids, ch)) != 0)
	{			/* selection */
	    if ((n = (cp - loc_ids)) >= 0 && n < nlocales)
	    {
		for (lp = all_locales; n; --n, lp = lp->next);

		lp->selected = !(lp->selected);
	    } else
		beep();
	} else if (ch == RETURN || ch == DONE)
	    break;
	else
	    (void) beep();
    }

    /*
     * Locales to install have changed, update the localization packages'
     * status to reflect the changes
     */
    update_l10n_package_status();
}
