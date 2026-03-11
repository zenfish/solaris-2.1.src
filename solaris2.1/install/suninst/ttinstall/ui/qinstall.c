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
#ident "@(#)qinstall.c 1.11 92/07/20"
#endif

#include <curses.h>
#include <sys/param.h>
#include <libintl.h>
#include "client.h"
#include "disk.h"
#include "disk_ui.h"
#include "environ.h"
#include "install.h"
#include "software.h"
#include "tty_ui.h"

/*
 * exported functions
 */

void     do_qinstall(char *type);
int      do_auto_partitioning(int machinetype, int *row);
void     undo_all_disks(void);
int      get_has_auto_partitioning(void);
int      set_has_auto_partitioning(int val);

/*
 * try to configure a quick install based on the type they selected...
 * 
 * 1.	get the default software selection (assume it is End User) 
 * 2.   configure disk(s) 
 * 3.	show user the default config we've arrive at 
 * 4.	if they accept it, start install, 
 *      if not, return them to the top level install menu.
 * 
 */
#define QINST_SCREEN_TITLE 	gettext("Quick Install")

#define QINST_ENDUSER_SW_MSG 	gettext("Selecting the End-User Cluster software configuration...")

#define SELECT_OPTION_PROMPT 	gettext("Select an option:")
#define RETURN_TO_CONTINUE_PROMPT 	gettext("  or [Return] to continue")

#define A_TO_CANCEL_QINSTALL_PROMPT 	gettext("Type [a] to cancel the quick install")
#define READY_TO_INSTALL_PROMPT 	gettext("Ready to quick install... ")

#define A_TO_ABORT_QINSTALL_PROMPT 	gettext("Type [a] to abort the quick install")
#define RETURN_TO_START_PROMPT 	gettext("  or [Return] to start the installation")

#define QINST_REQD_SW_MSG 	gettext("Selecting required system software...")

#define QINST_NOMETA_MSG 	gettext("qinstall - can't find %s cluster...")

#define QINST_NO_DISK_MSG 	gettext("quick install found no disk(s) attached to this machine. Local installation of software cannot proceed without at least one disk.")

#define QINST_NO_SPACE_MSG 	gettext("There is insufficient disk space for the quick install default partitioning. A customized installation is required for this machine.")

#define QINST_STANDALONE_MSG 	gettext("The standalone quick install option loads a typical End-User software configuration. This requires approximately 200 Mbytes of local disk space. Default file systems will be configured on one or more of the local disks to provide space for the installation. If the automatic disk configuration succeeds, you are shown the results and have the opportunity to review the configuration before beginning the installation.")

#define QINST_DATALESS_MSG 	gettext("The dataless client quick install option loads the required system files on a local disk. This requires approximately 50 Mbytes of local disk space to automatically configure the client's / file system and swap partition.  If the automatic disk configuration succeeds, you are shown the results and have the opportunity to review the configuration before beginning the installation.")

#define QINST_CONFIG_DISK_MSG 	gettext("Allocating file systems and partitions:")

#define QINST_DISK_BEING_CONFIGED_MSG 	gettext("on disk %s:")

void
do_qinstall(char *type)
{
    Product        *prod;
    Locale         *lp;
    char           *def_locale;

    int             row = 3;
    int             ch;
    char           *copy, *cp, *cp1, *strchr();
    int             machinetype = get_machinetype();

    erase();

    mvprintw(1, 12, "*** %s %s ***", QINST_SCREEN_TITLE, type);

    /*
     * tell them what is going to happen.
     */
    if (machinetype == STANDALONE)
	cp = copy = xstrdup(QINST_STANDALONE_MSG);
    else
	cp = copy = xstrdup(QINST_DATALESS_MSG);

    for (; (int) strlen(cp) > 75; row++)
    {
	/* find a space, break line there */
	for (cp1 = cp + 75; cp1 && (*cp1 != ' '); cp1--);

	*cp1 = '\0';
	(void) mvprintw(row, 2, "%s", cp);
	*cp1 = ' ';
	cp = ++cp1;
    }
    if (cp && *cp)
	(void) mvprintw(row++, 2, "%s", cp);
    ++row;
    free(copy);

    (void) mvprintw(LINES - 2, 2, SELECT_OPTION_PROMPT);
    (void) mvprintw(LINES - 4, 2, RETURN_TO_CONTINUE_PROMPT);
    (void) mvprintw(LINES - 5, 2, A_TO_CANCEL_QINSTALL_PROMPT);

    move(LINES - 2, strlen(SELECT_OPTION_PROMPT) + 3);
    ch = Zgetch();

    while (ch != 'a' && ch != RETURN)
    {
	beep();
	ch = Zgetch();
    }

    if (ch == 'a')
    {
	erase();
	return;
    }

    /*
     * they want to continue with quickinstall so, select software
     */
    row = 3;
    move(row, 0);
    clrtobot();

    if (machinetype == STANDALONE)
    {
	mvprintw(row++, 2, QINST_ENDUSER_SW_MSG);
	if (mark_metacluster(ENDUSER_METACLUSTER, SELECTED) == FAILURE)
	    die(QINST_NOMETA_MSG, ENDUSER_METACLUSTER);
    } else
    {
	mvprintw(row++, 2, QINST_REQD_SW_MSG);
	if (mark_metacluster(ALL_METACLUSTER, SELECTED) == FAILURE)
	    die(QINST_NOMETA_MSG, ALL_METACLUSTER);
    }

    refresh();

    /*
     * go select the locale we're running in as the default
     * locale to install
     */
    prod=get_current_product();
    def_locale = get_current_locale();

    for (lp = prod->locale; lp; lp = lp->next)
      if (strcmp(lp->locale, def_locale) == 0)
	lp->selected = SELECTED;
    
    /*
     * go select the localization packages for this default
     * locale, do this before partitioning so that space is
     * accounted for.
     */
    update_l10n_package_status();

    mvprintw(row++, 2, QINST_CONFIG_DISK_MSG);
    refresh();

    /*
     * try to do partitioning and file systems
     */
    switch (do_auto_partitioning(machinetype, &row))
    {
    case -2:			/* no disks at all */
	overlay_error(QINST_NO_DISK_MSG);
	break;

    case -1:			/* not enough space: s/w won't fit */
	overlay_error(QINST_NO_SPACE_MSG);
	break;

    case 0:			/* everything fit */
	/*
	 * at this point, everything is set to do the quick install, see if
	 * they want to...
	 */
	mvprintw(LINES - 5, 2, READY_TO_INSTALL_PROMPT);
	mvprintw(LINES - 4, 2, A_TO_ABORT_QINSTALL_PROMPT);
	mvprintw(LINES - 3, 2, RETURN_TO_START_PROMPT);
	mvprintw(LINES - 1, 2, SELECT_OPTION_PROMPT);

	move(LINES - 1, strlen(SELECT_OPTION_PROMPT) + 3);
	ch = Zgetch();

	while (ch != 'a' && ch != RETURN)
	{
	    beep();
	    ch = Zgetch();
	}
	if (ch == RETURN)
	    (void) do_install(DONT_CHECK_CONFIG);

	break;
    }

    /*
     * only get down here if there's an error in the disk partitioning
     * 
     * undo any software selections
     */
    if (machinetype == DATALESS)
    {
	if (mark_metacluster(ALL_METACLUSTER, UNSELECTED) == FAILURE)
	    die(QINST_NOMETA_MSG, ALL_METACLUSTER);
	if (mark_metacluster(ENDUSER_METACLUSTER, SELECTED) == FAILURE)
	    die(QINST_NOMETA_MSG, ENDUSER_METACLUSTER);
    }

    undo_all_disks();
}

/*
 * stuff to remember if default disk partitioning has been done.
 */
static   int auto_partitioning=FALSE;

int get_has_auto_partitioning(void)
{
	return(auto_partitioning);
}

int set_has_auto_partitioning(int val)
{
	auto_partitioning=val;
}

/*
 * want to undo all disks so that if they go do a custom install,
 * everything is clean.
 */
void undo_all_disks(void)
{
  struct disk *disk = init_disk_list();

  while (disk)
    {
      undo_disk(disk);
      disk = next_disk(disk);
    }

  set_has_auto_partitioning(FALSE);
}

/*
 * does default disk partitioning based on selected software and machine
 * type.
 * 
 * passing in a negative row number turns off the status mesg display 
 * of what's being done.
 */
int 
do_auto_partitioning(int machinetype, int *row)
{
    struct disk    *disk;
    int             i, j;
    int             fs_errs = FALSE;

    if ((disk = init_disk_list()) != (struct disk *) NULL)
    {
	set_type(machinetype);

	for (i = 0;
	     disk && disk_name(disk) != (char *) NULL && i < 26;
	     disk = next_disk(disk), i++)
	{
	    if (*row > 0)
	    {
		mvprintw((*row)++, 8, QINST_DISK_BEING_CONFIGED_MSG, disk_name(disk));
		refresh();
	    }
	    /*
	     * setup file systems and partition sizes using the default
	     * partitioning provided by disk code.
	     */
	    init_disk(disk, D_DEFAULT);

	    /*
	     * show what was put on this disk... only print partitions with
	     * filesystems
	     */
	    if (*row)
	    {
		set_units(D_MBYTE);
		for (j = 0; j < 8; j++)
		    if ((mount(disk, j))[0] != '\0')
			mvprintw((*row)++, 12, "%-15s (%4ld Mbytes)",
			  mount(disk, j), blocks2size(disk, size(disk, j)));
	    }

	    /*
	     * did s/w fit, or do we need another disk? 
	     * filesys_ok() returns zero if things are ok...
	     */
	    if (filesys_ok()) {
		if (next_disk(disk) == (struct disk *) NULL)
		  return (-1);  /* no more disks, s/w won't fit */
	      }
	    else
	    {
	      set_has_auto_partitioning(TRUE);
	      return (0);	/* everything fit */
	    }
	  }

      } else
	  return (-2);		/* no disks at all */
}
