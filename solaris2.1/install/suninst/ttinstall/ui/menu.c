/*      Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
        Sun considers its source code as an unpublished, proprietary
        trade secret, and it is available only under strict license
        provisions.  This copyright notice is placed here only to protect
        Sun in the event the source is deemed a published work.  Dissassembly,
        decompilation, or other means of reducing the object code to human
        readable form is prohibited by the license agreement under which
        this code is provided to the user or company in possession of this
        copy.

        RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the
        Government is subject to restrictions as set forth in subparagraph
        (c)(1)(ii) of the Rights in Technical Data and Computer Software
        clause at DFARS 52.227-7013 and in similar clauses in the FAR and
        NASA FAR Supplement.
*/

#ifndef lint
#ident "@(#)menu.c 1.9 92/06/23"
#endif

#include <libintl.h>
#include <sys/param.h>
#include "install.h"
#include "tty_ui.h"
#include "client.h"
#include "software.h"


/*
 * exported functions
 */
void            install_menu(void);

/*
 * forward declarations of local functions
 */
static void     show_install_menu(void);
static void     show_custom_type(void);
static void     custom_type(void);
static void     show_standalone_options(void);
static void     standalone_options(void);
static void     show_dataless_options(void);
static void     dataless_options(void);
static void     show_server_options(void);
static void     server_options(void);
static void     client_arch_options(void);
static int      confirm_exit(void);

/*
00000000011111111112222222222333333333344444444445555555555666666666677777777778
12345678901234567890123456789012345678901234567890123456789012345678901234567890
00
01         *** Suninstall Main Menu ***
02
03
04
05 Installation choices:
06
07     [a] Standalone Quick Install
08     [b] Dataless Client Quick Install
09     [c] Custom Install
10
11     [d] Abort without installing (Return to shell)
12
13
14
15
16
17
18
19
20
21
22
23 Type any bracketed letter to select that function: __
00000000011111111112222222222333333333344444444445555555555666666666677777777778
12345678901234567890123456789012345678901234567890123456789012345678901234567890
*/

#define SUNINST_MAIN_MENU_TITLE 	gettext("Suninstall Main Menu")
#define SUNINST_MAIN_MENU_INSTALL_CHOICES gettext("Installation choices:")
#define SUNINST_MAIN_MENU_STAND_QUICK gettext("Standalone Quick Install")
#define SUNINST_MAIN_MENU_DC_QUICK 	gettext("Dataless Client Quick Install")
#define SUNINST_MAIN_MENU_CUSTOM 	gettext("Custom Install")
#define SUNINST_MAIN_MENU_ABORT 	gettext("Abort without installing (Return to shell)")
#define SUNINST_MAIN_MENU_PROMPT 	gettext("Type any bracketed letter to select that function: ")
#define STANDALONE_STRING 		gettext("Standalone")
#define DATALESS_CLIENT_STRING 		gettext("Dataless Client")

static void     show_install_menu(void)
{
    erase();
    (void) mvprintw(1, 12, "*** %s ***", SUNINST_MAIN_MENU_TITLE);
    (void) mvprintw(5, 4, "%s", SUNINST_MAIN_MENU_INSTALL_CHOICES);
    (void) mvprintw(7, 8, "[a] %s", SUNINST_MAIN_MENU_STAND_QUICK);
    (void) mvprintw(8, 8, "[b] %s", SUNINST_MAIN_MENU_DC_QUICK);
    (void) mvprintw(9, 8, "[c] %s", SUNINST_MAIN_MENU_CUSTOM);
    (void) mvprintw(11, 8, "[d] %s", SUNINST_MAIN_MENU_ABORT);
    (void) mvprintw(LINES - 3, 4, "%s", SUNINST_MAIN_MENU_PROMPT);
}

void            install_menu(void)
{
    int             ch;

    (void) show_install_menu();

    for (;;)
    {
	ch = Zgetch();

	if (ch == 'a')
	{
	    /* setup quick standalone */
	    set_machinetype(STANDALONE);

	    (void) do_qinstall(STANDALONE_STRING);
	    (void) show_install_menu();
	    continue;
	} else if (ch == 'b')
	{
	    /* setup quick dataless */
	    set_machinetype(DATALESS);

	    if (do_dataless_info())
		(void) do_qinstall(DATALESS_CLIENT_STRING);

	    (void) show_install_menu();
	    continue;
	} else if (ch == 'c')
	{

	    (void) custom_type();
	    (void) show_install_menu();
	    continue;
	} else if (ch == 'd')
	{
	    if (confirm_exit())	/* start shell */
		exec_sh(0);
	    else
		(void) show_install_menu();
	} else
	    beep();
    }

}

#define REALLY_EXIT_INSTALL gettext("Really exit install (y/n)? [y]:")

static int
                confirm_exit()
{
    int             ch;

    (void) beep();
    (void) move(LINES - 3, 0);
    (void) clrtoeol();
    (void) mvprintw(LINES - 3, 4, REALLY_EXIT_INSTALL);

    (void) move(LINES-3, 4+ strlen(REALLY_EXIT_INSTALL)+1);
    ch = Zgetch();

    if (ch == 'y' || ch == RETURN)
	return (1);
    else
	return (0);
}

/*
00000000011111111112222222222333333333344444444445555555555666666666677777777778
12345678901234567890123456789012345678901234567890123456789012345678901234567890
00
01         *** Custom Install - System Type Menu ***
02
03
04
05 System type choices:
06
07     [a] Standalone - required OS software on local disk
08     [b] Dataless - required OS software on remote disk
09     [c] Server - support for diskless and dataless clients
10
11     [d] Return to Suninstall Main Menu
12
13
14
15
16
17
18
19
20
21
22
23 Type any bracketed letter to select that function: __
00000000011111111112222222222333333333344444444445555555555666666666677777777778
12345678901234567890123456789012345678901234567890123456789012345678901234567890
 */

#define CUSTOM_MENU_TITLE 	gettext("Custom Install - System Type Menu")
#define SYSTEM_CHOICES		gettext("System type choices:")
#define CUSTOM_STND	gettext("Standalone - required OS software on local disk")
#define CUSTOM_DCLIENT	gettext("Dataless - required OS software on remote disk")
#define CUSTOM_SERVER	gettext("Server - support for diskless and dataless clients")
#define RETURN_TO_MAIN_MENU	gettext("Return to Suninstall Main Menu")
#define MENU_PROMPT		gettext("Type any bracketed letter to select that function: ")

static void     show_custom_type(void)
{
    (void) erase();
    (void) mvprintw(1, 12, "*** %s ***", CUSTOM_MENU_TITLE);
    (void) mvprintw(5, 4, "%s", SYSTEM_CHOICES);
    (void) mvprintw(7, 8, "[a] %s", CUSTOM_STND);
    (void) mvprintw(8, 8, "[b] %s", CUSTOM_DCLIENT);
    (void) mvprintw(9, 8, "[c] %s", CUSTOM_SERVER);
    (void) mvprintw(11, 8, "[d] %s", RETURN_TO_MAIN_MENU);
    (void) mvprintw(LINES - 3, 4, "%s", MENU_PROMPT);
}

static void     custom_type(void)
{

    int             ch;

    (void) show_custom_type();

    for (;;)
    {
	ch = Zgetch();

	/*
	 * if they chose to modify one machine configuration and then attempt
	 * to change machine types, should they be permitted?  warned? (lries
	 * says that software and disk libraries can only be initialized
	 * once.)
	 */
	if (ch == 'a')
	{
	    set_machinetype(STANDALONE);
	    (void) standalone_options();
	    (void) show_custom_type();
	    continue;
	} else if (ch == 'b')
	{
	    set_machinetype(DATALESS);
	    (void) dataless_options();
	    (void) show_custom_type();
	    continue;
	} else if (ch == 'c')
	{
	    set_machinetype(SERVER);
	    (void) server_options();
	    (void) show_custom_type();
	    continue;
	} else if (ch == 'd')
	    break;
	else
	    (void) beep();
    }

}

/*
00000000011111111112222222222333333333344444444445555555555666666666677777777778
12345678901234567890123456789012345678901234567890123456789012345678901234567890
00
01         *** Standalone Customization Menu ***
02
03
04
05 Customization choices:
06
07     [a] Localization Selection
08     [b] Software Selection
09     [c] Disk Configuration
10     [d] Start Install
11
12     [e] Return to system type menu
13
14
15
16
17
18
19
20
21
22
23 Type any bracketed letter to select that function: __
00000000011111111112222222222333333333344444444445555555555666666666677777777778
12345678901234567890123456789012345678901234567890123456789012345678901234567890
 */
 
#define STND_MENU_TITLE 		gettext("Standalone Customization Menu")
#define CUSTOMIZATION_CHOICES		gettext("Customization choices:")
#define STND_L10N_SELECTION 		gettext("Localization Selection")
#define STND_SOFTWARE_SELECTION 	gettext("Software Selection")
#define STND_DISK_CONFIGURATION		gettext("Disk Configuration")
#define STND_START_INSTALL		gettext("Start Installation")
#define STND_RETURN_TO_MAIN_MENU	gettext("Return to System Type Menu")

static void     show_standalone_options(void)
{
    (void) erase();
    (void) mvprintw(1, 12, "*** %s ***", STND_MENU_TITLE);
    (void) mvprintw(5, 4, "%s", CUSTOMIZATION_CHOICES);
    (void) mvprintw(7, 8, "[a] %s", STND_L10N_SELECTION);
    (void) mvprintw(8, 8, "[b] %s", STND_SOFTWARE_SELECTION);
    (void) mvprintw(9, 8, "[c] %s", STND_DISK_CONFIGURATION);
    (void) mvprintw(10, 8, "[d] %s", STND_START_INSTALL);
    (void) mvprintw(12, 8, "[e] %s", STND_RETURN_TO_MAIN_MENU);
    (void) mvprintw(LINES - 3, 4, "%s", MENU_PROMPT);
}

static void     standalone_options(void)
{

    int             ch;

    (void) show_standalone_options();

    for (;;)
    {
	ch = Zgetch();

	if (ch == 'a')
	{
	    (void) do_locale();
	    (void) show_standalone_options();
	    continue;
	} else if (ch == 'b')
	{
	    (void) do_software();
	    (void) show_standalone_options();
	    continue;
	} else if (ch == 'c')
	{
	    (void) do_disks();
	    (void) show_standalone_options();
	    continue;
	} else if (ch == 'd')
	{
	    if (do_install(CHECK_CONFIG) == DONT_INSTALL)
	    {
		(void) show_standalone_options();
		continue;
	    } else
		break;
	} else if (ch == 'e')
	    break;
	else
	    (void) beep();
    }

}

/*
00000000011111111112222222222333333333344444444445555555555666666666677777777778
12345678901234567890123456789012345678901234567890123456789012345678901234567890
00
01         *** Dataless Client Customization Menu ***
02
03
04
05 Customization choices:
06
07     [a] Localization Selection
08     [b] File Server Information
09     [c] Local Disk Configuration
10     [d] Start Installation
11
12     [e] Return to system type menu
13
14
15
16
17
18
19
20
21
22
23 Type any bracketed letter to select that function: __
00000000011111111112222222222333333333344444444445555555555666666666677777777778
12345678901234567890123456789012345678901234567890123456789012345678901234567890
 */
 
#define DC_MENU_TITLE 		gettext("Dataless Client Customization Menu")
#define DC_L10N_SELECTION 	gettext("Localization Selection")
#define DC_FILE_SERVER_CONFIG 	gettext("File Server Information")
#define DC_DISK_CONFIG		gettext("Local Disk Configuration")
#define DC_START_INSTALL	gettext("Start Installation")
#define DC_RETURN_TO_MAIN_MENU	gettext("Return to System Type Menu")


static void     show_dataless_options()
{
    (void) erase();
    (void) mvprintw(1, 12, "*** %s ***", DC_MENU_TITLE);
    (void) mvprintw(5, 4, "%s", CUSTOMIZATION_CHOICES);
    (void) mvprintw(7, 8, "[a] %s", DC_L10N_SELECTION);
    (void) mvprintw(8, 8, "[b] %s", DC_FILE_SERVER_CONFIG);
    (void) mvprintw(9, 8, "[c] %s", DC_DISK_CONFIG);
    (void) mvprintw(10, 8, "[d] %s", DC_START_INSTALL);
    (void) mvprintw(12, 8, "[e] %s", DC_RETURN_TO_MAIN_MENU);
    (void) mvprintw(LINES - 3, 4, "%s", MENU_PROMPT);
}

static void     dataless_options(void)
{

    int             ch;

    /*
     * select the software for a dataless client
     * 
     * this must succeed... ??? maybe not, since the core software is already
     * selected, and will get installed by default... hmmmm.
     */
    if (mark_metacluster(ALL_METACLUSTER, SELECTED) == FAILURE)
	die("qinstall - can't find %s cluster...", ALL_METACLUSTER);

    (void) show_dataless_options();

    for (;;)
    {
	ch = Zgetch();

	if (ch == 'a')
	{
	    (void) do_locale();
	    (void) show_dataless_options();
	    continue;
	} else if (ch == 'b')
	{
	    (void) do_dataless_info();
	    (void) show_dataless_options();
	    continue;
	} else if (ch == 'c')
	{
	    (void) do_disks();
	    (void) show_dataless_options();
	    continue;
	} else if (ch == 'd')
	{
	    if (do_install(CHECK_CONFIG) == DONT_INSTALL)
	    {
		(void) show_dataless_options();
		continue;
	    } else
		break;
	} else if (ch == 'e')
	    break;
	else
	    (void) beep();
    }
    /*
     * unselect the software for a dataless client
     */
    if (mark_metacluster(ALL_METACLUSTER, UNSELECTED) == FAILURE)
	die("qinstall - can't find %s cluster...", ALL_METACLUSTER);
}

/*
00000000011111111112222222222333333333344444444445555555555666666666677777777778
12345678901234567890123456789012345678901234567890123456789012345678901234567890
00
01         *** Server Customization Menu ***
02
03
04
05 Customization choices:
06
07     [a] Localization Selection
08     [b] Client Architecture Support
09     [c] Diskless Client Parameters
10     [d] Software Selection
11     [e] Disk Configuration
12     [f] Start Installation
13
14     [g] Return to System Type Menu
15
16
17
18
19
20
21
22
23 Type any bracketed letter to select that function: __
00000000011111111112222222222333333333344444444445555555555666666666677777777778
12345678901234567890123456789012345678901234567890123456789012345678901234567890
 */

#define SRVR_MENU_TITLE 		gettext("Server Customization Menu")
#define SRVR_L10N_SELECTION 		gettext("Localization Selection")
#define SRVR_CLIENT_ARCH	 	gettext("Client Architecture Support")
#define SRVR_CLIENT_PARAMS   	        gettext("Diskless Client Parameters")
#define SRVR_SOFTWARE_SELECTION 	gettext("Software Selection")
#define SRVR_DISK_CONFIG		gettext("Disk Configuration")
#define SRVR_START_INSTALL		gettext("Start Installation")
#define SRVR_RETURN_TO_MAIN_MENU	gettext("Return to System Type Menu")

static void     show_server_options(void)
{
    (void) erase();
    (void) mvprintw(1, 12, "*** %s ***", SRVR_MENU_TITLE);
    (void) mvprintw(5, 4, "%s", CUSTOMIZATION_CHOICES);
    (void) mvprintw(7, 8, "[a] %s", SRVR_L10N_SELECTION);
    (void) mvprintw(8, 8, "[b] %s", SRVR_CLIENT_ARCH);
    (void) mvprintw(9, 8, "[c] %s", SRVR_CLIENT_PARAMS);
    (void) mvprintw(10, 8, "[d] %s", SRVR_SOFTWARE_SELECTION);
    (void) mvprintw(11, 8, "[e] %s", SRVR_DISK_CONFIG);
    (void) mvprintw(12, 8, "[f] %s", SRVR_START_INSTALL);
    (void) mvprintw(14, 8, "[g] %s", SRVR_RETURN_TO_MAIN_MENU);
    (void) mvprintw(LINES - 3, 4, "%s", MENU_PROMPT);
}

static void     server_options(void)
{

    int             ch;

    (void) show_server_options();

    for (;;)
    {
	ch = Zgetch();

	if (ch == 'a')
	{
	    (void) do_locale();
	    (void) show_server_options();
	    continue;
	} else if (ch == 'b')
	{
	    (void) do_client_arch();
	    (void) show_server_options();
	    continue;
	} 
	else if (ch == 'c')
	{
	    (void) do_diskless_params();
	    (void) show_server_options();
	    continue;
	} else if (ch == 'd')
	{
	    (void) do_software();
	    (void) show_server_options();
	    continue;
	} else if (ch == 'e')
	{
	    (void) do_disks();
	    (void) show_server_options();
	    continue;
	} else if (ch == 'f')
	{
	    if (do_install(CHECK_CONFIG) == DONT_INSTALL)
	    {
		(void) show_server_options();
		continue;
	    } else
		break;
	} else if (ch == 'g')
	    break;

	else
	    (void) beep();
    }

}
