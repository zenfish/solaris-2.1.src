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
#ident "@(#)install.c 1.13 92/07/16"
#endif

#include <unistd.h>
#include <sys/errno.h>
#include <sys/param.h>
#include <libintl.h>
#include "tty_ui.h"
#include "disk.h"
#include "filesys.h"
#include "software.h"
#include "install.h"

/*
 * auto-partitioning stuff from qinstall.c
 */

extern int      do_auto_partitioning(int machinetype, int *row);
extern void     undo_all_disks(void);
extern int      get_has_auto_partitioning(void);

/*
 * exported functions
 */
int             do_install(int chk);
int             perform_install(void);

char           *get_progname(void);
void            set_progname(char *str);
int             get_machinetype(void);
void            set_machinetype(int type);
int             is_heterogeneous_server(void);
void            set_heterogeneous_server(void);

/*
 * local functions:
 */
static int      check_config(void);
static int      do_reboot(void);
static int      print_depend_pkgs(int *row);

static char    *progname;
static char   **environ;	/* for exec's */
static int      machinetype = STANDALONE;
static int      heterogeneous_arches = FALSE;

int
is_heterogeneous_server(void)
{
    return (heterogeneous_arches);
}

void
set_heterogeneous_server(void)
{
    register Arch           *ap;
    register int 	    status = FALSE;
    char           *my_arch = (char *)get_default_arch();

    /*
     * look at all arches, if any arch in addition to
     * ours is selected, then we're heterogenous
     */
    for (ap = get_all_arches(); ap; ap = ap->next)
	if (strcmp(my_arch, ap->arch))
	{
	    if (status = (ap->selected ? TRUE : FALSE))
		break;
	}

    heterogeneous_arches = status;
}

char           *
get_progname(void)
{
    return (progname);
}

void
set_progname(char *str)
{
    progname = str;
}

int
get_machinetype(void)
{
    return (machinetype);
}

void
set_machinetype(int type)
{
    machinetype = type;
}


int
do_reboot(void)
{
    int             ch;

    beep();

#define REBOOT_AFTER_INSTALL	gettext("Reboot after installation? (y|n) [y]")
    mvprintw(2, 0, "%s: ", REBOOT_AFTER_INSTALL);
    ch = Zgetch();

    if (ch == 'y' || ch == RETURN)
	return (1);
    else
	return (0);
}

int
do_install(int chk)
{
    int             status = DO_INSTALL;
    Product        *prod = get_current_product();
    int             npkgs = walklist(prod->packages, package_selected);
    int             reboot = 0;

    float           t_per_pkg = 1.35;
    /*
     * 1.35 minutes: EndUser cluster has 43 packages, and takes about 37
     * minutes.
     *
     * can I do this a better way?  get two numbers, time for largest and
     * smallest packages, and then do size->time interpolation for each
     * selected package?
     * Still a lot of variables which can affect the time estimate.  Where
     * are the packages coming from?  CD or net?  How loaded is the NFS
     * server?  How loaded is the Net?  The CD estimate should be the worst
     * case.
     */
    float           ttime = ((float) npkgs) * t_per_pkg;
    int             hrs = ttime / 60.0;
    int             min = ((int) ttime) % 60;

    (void) erase();
    (void) refresh();

    if (chk)
    {

	status = check_config();

	(void) erase();
	(void) refresh();
    }
    
    if (status == DO_INSTALL)
    {
	reboot = do_reboot();

	(void) cleanup();
	(void) setvbuf(stdout, NULL, _IOLBF, 0);

#define STARTING_INSTALL 	gettext("Starting install... done in approximately ")
#define HRS_MINS_FMT_STRING 	gettext("%-d hour%c and %-d minutes...\n")
#define MINS_FMT_STRING 	gettext("%-d minutes...\n")
#define DONE_REBOOTING 		gettext("\n\nInstallation successful... rebooting.\n\n")
#define DONE_SHELL 		gettext("\n\nInstallation successful... \n\n")

	(void) fprintf(stdout, STARTING_INSTALL);
	if (hrs > 0)
	    (void) fprintf(stdout, HRS_MINS_FMT_STRING, hrs,
			   (hrs > 1 ? 's' : '\0'), min);
	else
	    (void) fprintf(stdout, MINS_FMT_STRING, min);

	(void) fflush(stdout);

#ifdef REALLY_DO_INSTALL
	si_installation();

	if (reboot)
	{
	    (void) fprintf(stderr, DONE_REBOOTING);
	    exec_reboot();
	} else
	{
	    (void) fprintf(stderr, DONE_SHELL);
	    exec_sh(0);
	}
	/* NOTREACHED */
#else
	dump_metaclst_defs("/tmp/test.iff");
	sleep(2);

	(void) fprintf(stderr,
		       "\n\nDumped metacluster defs to /tmp/test.iff...\nexiting to shell.\n\n");

	exec_sh(0);
	/* NOTREACHED */
#endif
    } else {
    
    	/*
    	 * check to see if auto-partitioning has happened,
    	 * if so, undo all the disks
    	 */
    	if (get_has_auto_partitioning() == TRUE)
    	    undo_all_disks();
    	   
	return (DONT_INSTALL);
    }
}

/*
 * 
 * file system space is main thing of interest here.  Require that / and swap be
 * configured, no exceptions. Any file system we put software into must be at
 * least 1.15 times larger than the software.  If it is smaller, it is a
 * fatal error. The default file system sizing puts in the 15%.
 * 
 */

static int
check_config(void)
{
    int             fatal = FALSE;
    int             row = 1, ch;
    int             ret;
    int             machinetype = get_machinetype();

#define INST_CHECK_CONFIG_MSG 	 gettext("Checking installation configuration...")

    (void) mvprintw(row++, 2, INST_CHECK_CONFIG_MSG);
    row++;

    if (!(fatal = check_fs(&row)))
    {
	if (machinetype == DATALESS)
	    fatal = check_dataless(&row);
	else if (machinetype == SERVER || machinetype == STANDALONE)
	{
	    check_sw(&row);
	    fatal = check_part(&row);
	}
    }
    
#define CONFIG_OK 	gettext("Installation can begin")
#define A_TO_ABORT 	gettext("Type [a] to abort the install")
#define RETURN_TO_START gettext("or [Return] to begin the installation")
#define SELECT_AN_OPTION gettext("Select an option")
#define INST_FIX_ERRORS_MSG 	gettext("Errors must be corrected before starting the installation.")

    if (fatal == FALSE)
    {
	(void) mvprintw(LINES - 6, 2, "%s...", CONFIG_OK);
	(void) mvprintw(LINES - 4, 2, A_TO_ABORT);
	(void) mvprintw(LINES - 3, 4, RETURN_TO_START);
	(void) mvprintw(LINES - 2, 2, "%s: ", SELECT_AN_OPTION);

	(void) move(LINES - 2, strlen(SELECT_AN_OPTION) + 5);
	ch = Zgetch();

	while (ch != 'a' && ch != RETURN)
	{
	    (void) beep();
	    ch = Zgetch();
	}

	if (ch == RETURN)
	    ret = DO_INSTALL;
	else
	    ret = DONT_INSTALL;
    } else
    {
	(void) beep();
	(void) mvprintw(LINES - 4, 2, INST_FIX_ERRORS_MSG);

#define ANY_KEY_TO_RETURN_FMT gettext("Press any key to return to the %s Customization Menu... ")
#define SERVER_STR	gettext("Server")
#define STANDALONE_STR 	gettext("Dataless Client")
#define DATALESS_STR 	gettext("Standalone")

	(void) mvprintw(LINES - 2, 2, ANY_KEY_TO_RETURN_FMT,
			(machinetype == SERVER) ? SERVER_STR :
			(machinetype == DATALESS) ? DATALESS_STR :
			STANDALONE_STR);
	(void) zgetch();
	ret = DONT_INSTALL;
    }

    return (ret);

}

#define INST_DEFAULT_PARTITIONING_MSG gettext("Using default partitioning and file systems...")
#define INST_NO_DISK_MSG 	gettext("SunInstall found no disk(s) attached to this machine. Local installation of software cannot proceed without at least one disk.")
  
#define INST_NO_SPACE_MSG 	gettext("There is insufficient disk space to install the currently selected software.")

check_fs(int *row)
{
    int             fatal = 0;

    /*
     * if no file systems have been configured, they`ve not done any disk
     * configuration, we try to do the default disk partitioning in this
     * case.
     */
    if (any_filesys() == FALSE)
    {
	(void) mvprintw((*row)++, 2, INST_DEFAULT_PARTITIONING_MSG);
	refresh();

	switch (do_auto_partitioning(machinetype, row))
	{
	case -2:		/* no disks at all */
	    overlay_error(INST_NO_DISK_MSG);
	    printw("FAILED");
	    fatal = TRUE;
	    break;

	case -1:		/* not enough space: s/w won't fit */
	    overlay_error(INST_NO_SPACE_MSG);
	    printw("FAILED");
	    fatal = TRUE;
	    break;

	case 0:		/* everything fit */
	    fatal = FALSE;
	    break;
	}
    }
    return (fatal);

}

#define INST_DATALESS_SERVER_MSG gettext("Checking file server information...")
#define INST_DATALESS_NO_FS_MSG  gettext("No file server specified for /usr and /usr/kvm file systems.")
#define INST_DATALESS_LOCALFS_MSG gettext("Checking partition sizes for local file systems...")
#define INST_NOROOT_MSG 	 gettext("No / file system has been configured.")
#define INST_NOSWAP_MSG 	 gettext("No swap partition has been configured.")
#define INST_CHECK_DEPEND_MSG 	gettext("Checking software dependencies...")

check_dataless(int *row)
{
    int ret;
    int fs_errs;
    
    (void) mvprintw((*row)++, 2, INST_DATALESS_SERVER_MSG);
    if (dataless_ok())
    {
	mvprintw((*row)++, 6, INST_DATALESS_NO_FS_MSG);
	(*row)++;

	ret = TRUE;
    } else
	(void) printw("OK");

    (void) mvprintw((*row)++, 2, INST_DATALESS_LOCALFS_MSG);

    if (fs_errs = filesys_ok())
    {
	if (fs_errs & NO_ROOT)
	    mvprintw((*row)++, 6, INST_NOROOT_MSG);

	if (fs_errs & NO_SWAP)
	    mvprintw((*row)++, 6, INST_NOSWAP_MSG);

	ret = TRUE;
	(*row)++;
    } else
	printw("OK");
	
	return(ret);
}

check_sw(int *row)
{

    (void) mvprintw((*row)++, 2, INST_CHECK_DEPEND_MSG);

    if (check_sw_depends())
	print_depend_pkgs(row);
    else
	printw("OK");

}

check_part(int *row)
{
    struct mnt_pnt  mpinfo;
    int i;
    int fs_errs;
    char            buf[BUFSIZ];
    int ret=FALSE;

#define INST_CHECK_PARTS_MSG 	gettext("Checking partition sizes...")
#define INST_PARTS_TOOSMALL_MSG gettext("Some partitions are too small:")
#define INST_PARTS_HDR1 	gettext("   Disk/    Current    Required   File system")
#define INST_PARTS_HDR2 	gettext("   slice     size        size     mount point")
#define INST_PARTS_HDR3  "----------------------------------------------------------------"

    (void) mvprintw((*row)++, 2, INST_CHECK_PARTS_MSG);

    if (fs_errs = filesys_ok())
    {
	if (fs_errs & NO_ROOT)
	{
	    (void) mvprintw((*row)++, 6, INST_NOROOT_MSG);
	    ret = TRUE;
	}
	if (fs_errs & NO_SWAP)
	{
	    (void) mvprintw((*row)++, 6, INST_NOSWAP_MSG);
	    ret = TRUE;
	}
	if (fs_errs && ret == FALSE)
	{
	    /*
	     * for each file system if file system's error bit is set in
	     * fs_errs print warning
	     * 
	     */
	    (void) mvprintw((*row)++, 6, INST_PARTS_TOOSMALL_MSG);
	    (*row)++;
	    (void) mvprintw((*row)++, 6, INST_PARTS_HDR1);
	    (void) mvprintw((*row)++, 6, INST_PARTS_HDR2);
	    (void) mvprintw((*row)++, 6, INST_PARTS_HDR3);

	    for (i = 0; i < N_LOCAL_FS; i++)
		if (fs_errs & lfs[i].err)
		{
		    if (find_mnt_pnt(lfs[i].mnt_pt, &mpinfo))
			sprintf(buf, "%ss%d", mpinfo.dp->name,
				mpinfo.slice);
		    else
			strcpy(buf, "(unknown)");

		    mvprintw((*row)++, 6, " %8s %7.2f MB %7.2f MB  %-35.35s%s",
			     buf,
			     (float) lfs[i].configed / (float) KBYTE,
			     (float) lfs[i].needed / (float) KBYTE,
			     lfs[i].mnt_pt,
			     strlen(lfs[i].mnt_pt) > 35? ">" : "");
		    ret = TRUE;
		}
	}
	*row += 2;
    } else
	printw("OK");
	
    return (ret);
}

static int
print_depend_pkgs(int *row)
{
    Depend *dpnd = get_depend_pkgs();
    Product *prod = get_current_product();
    Node *np;
    
    mvprintw((*row)++, 6, "%s\n", gettext("Warning: these packages should be selected to resolve dependencies:"));

    while(dpnd)
    {
        np = findnode(prod->packages, dpnd->pkgid);
        mvprintw((*row)++, 10, "(%s) %-55s\n", ((Modinfo *)np->data)->pkgid,
				            ((Modinfo *)np->data)->name);

        dpnd=dpnd->next;
    }
    
    *row += 2;
}
