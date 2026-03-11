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
#ident "@(#)client.c 1.12 92/08/24"
#endif

#include <string.h>
#include <stdarg.h>
#include <stdlib.h>
#include <sys/param.h>
#include <netdb.h>
#include <netdir.h>
#include <libintl.h>

#include "client.h"
#include "install.h"
#include "environ.h"
#include "software.h"
#include "tty_ui.h"
#include "filesys.h"

#define HOSTSFILE	"/etc/hosts"
#define DOMAINNAMEFILE  "/etc/defaultdomain"

/*
 * CONTINUE	  means re-edit the fields 
 * CANCEL	  means reset all fields
 * SAVE_AND_EXIT  means save & exit form
 */

typedef enum dlstatus
{
    CONTINUE = 0,
    CANCEL = 1,
    SAVE_AND_EXIT = 2
} DLstatus;

/*
 * external functions:
 */
extern char    *inet_ntoa();

/*
 * Exported names:
 * 
 * do_dataless_info() - so that the menu code in menu.c can call us.
 * 
 * do_client_arch() allows user to select different machine architectures for
 * this server to support.
 */
int             do_dataless_info(void);
void            do_diskless_params(void);
void            do_client_arch(void);

/*
 * local definitions:
 */
static int      exit_dataless_info(int *fld);
static char    *name2ipaddr(char *hostname);
static int      server_exports(char *srvr_addr);
static int      fs_is_valid(char *fs, char *srvr_addr);

/*
 * local variables:
 * 
 * dataless_fs_ok remembers if the dataless client file systems are valid
 * (server is reachable, is exporting the file system needed and they are
 * mountable).
 */
static int      dataless_fs_ok;

/*
00000000001111111111222222222233333333334444444444555555555566666666667777777777
01234567890123456789012345678901234567890123456789012345678901234567890123456789
00 
01   Required file system: /usr 
02   File server hostname: rmtc.central.sun.com 
03 File server IP address: 129.129.129.129 
04       File system path: /export/exec/sunos4.1.sun4c 
05 
06   Required file system: /usr/kvm 
07   File server hostname: rmtc.central.sun.com 
08 File server IP address: 129.129.129.129 
09       File system path: /export/exec/sunos4.1.sun4c 
10 
11   Optional file system: 
12   File server hostname: 
13 File server IP address: 
14       File system path: 
15 
16   Optional file system:
17   File server hostname: 
18 File server IP address: 
19       File system path: 
20 
21 Type [a] to edit file system information again 
22   or [Return] to use these file systems
23 Select an option:
00000000001111111111222222222233333333334444444444555555555566666666667777777777
01234567890123456789012345678901234567890123456789012345678901234567890123456789
 */
 
#define 	N_CLIENT_FS	4
#define		N_FLDS_PER_FS	4

static Field    f[N_CLIENT_FS * N_FLDS_PER_FS] = {
    {1, 26, 50, MAXPATHLEN, LSTRING, (char *) 0},
    {2, 26, HN_LEN, HN_LEN, LSTRING, (char *) 0},
    {3, 26, IP_ADDR, IP_ADDR, LSTRING, (char *) 0},
    {4, 26, 50, MAXPATHLEN, LSTRING, (char *) 0},
    {6, 26, 50, MAXPATHLEN, LSTRING, (char *) 0},
    {7, 26, HN_LEN, HN_LEN, LSTRING, (char *) 0},
    {8, 26, IP_ADDR, IP_ADDR, LSTRING, (char *) 0},
    {9, 26, 50, MAXPATHLEN, LSTRING, (char *) 0},
    {11, 26, 50, MAXPATHLEN, LSTRING, (char *) 0},
    {12, 26, HN_LEN, HN_LEN, LSTRING, (char *) 0},
    {13, 26, IP_ADDR, IP_ADDR, LSTRING, (char *) 0},
    {14, 26, 50, MAXPATHLEN, LSTRING, (char *) 0},
    {16, 26, 50, MAXPATHLEN, LSTRING, (char *) 0},
    {17, 26, HN_LEN, HN_LEN, LSTRING, (char *) 0},
    {18, 26, IP_ADDR, IP_ADDR, LSTRING, (char *) 0},
    {19, 26, 50, MAXPATHLEN, LSTRING, (char *) 0},
};

char           *
conv(char from, char to, char *str)
{
    register char  *bp;

    for (bp = str; bp && *bp; ++bp)
	if (*bp == from)
	    *bp = to;

    return (str);
}

int 
do_dataless_info(void)
{
    int             fld = 0, dirty = TRUE;
    int             nflds = N_CLIENT_FS * N_FLDS_PER_FS;
    int             ch, retcode;
    int             row, j0, j1, j2, j3;
    int             first_time = TRUE;
    char           *ipaddr;
    char            usr[MAXPATHLEN], kvm[MAXPATHLEN];
    char            fmt_str[25];
    Product        *prod = get_current_product();

#define REQUIRED_PROMPT gettext("Required file system")
#define OPTIONAL_PROMPT gettext("Optional file system")
#define SERVER_NAME_PROMPT gettext("Server's hostname")
#define IP_ADDR_PROMPT gettext("Server's IP address")
#define FILESYS_PROMPT gettext("Exported path")

    /* show field prompts */
    (void) erase();
    (void) mvprintw(1, 0, "%24.24s:", REQUIRED_PROMPT);
    (void) mvprintw(2, 0, "%24.24s:", SERVER_NAME_PROMPT);
    (void) mvprintw(3, 0, "%24.24s:", IP_ADDR_PROMPT);
    (void) mvprintw(4, 0, "%24.24s:", FILESYS_PROMPT);
    (void) mvprintw(6, 0, "%24.24s:", REQUIRED_PROMPT);
    (void) mvprintw(7, 0, "%24.24s:", SERVER_NAME_PROMPT);
    (void) mvprintw(8, 0, "%24.24s:", IP_ADDR_PROMPT);
    (void) mvprintw(9, 0, "%24.24s:", FILESYS_PROMPT);
    (void) mvprintw(11, 0, "%24.24s:", OPTIONAL_PROMPT);
    (void) mvprintw(12, 0, "%24.24s:", SERVER_NAME_PROMPT);
    (void) mvprintw(13, 0, "%24.24s:", IP_ADDR_PROMPT);
    (void) mvprintw(14, 0, "%24.24s:", FILESYS_PROMPT);
    (void) mvprintw(16, 0, "%24.24s:", OPTIONAL_PROMPT);
    (void) mvprintw(17, 0, "%24.24s:", SERVER_NAME_PROMPT);
    (void) mvprintw(18, 0, "%24.24s:", IP_ADDR_PROMPT);
    (void) mvprintw(19, 0, "%24.24s:", FILESYS_PROMPT);

    /* show values */
    for (row = 0; row < N_CLIENT_FS; row++)
    {
	*(cfs[row].mnt_pt) = '\0';
	*(cfs[row].hostname) = '\0';
	*(cfs[row].ip_addr) = '\0';
	*(cfs[row].export_path) = '\0';

	j0 = row * N_FLDS_PER_FS;
	j1 = j0 + 1;
	j2 = j0 + 2;
	j3 = j0 + 3;

	f[j0].val = cfs[row].mnt_pt;
	f[j1].val = cfs[row].hostname;
	f[j2].val = cfs[row].ip_addr;
	f[j3].val = cfs[row].export_path;
    }

    (void) strcpy(cfs[CLIENT_USR].mnt_pt, "/usr");
    (void) strcpy(cfs[CLIENT_KVM].mnt_pt, "/usr/kvm");

    /*
     * default paths on server:
     * 
     * /usr     --> /export/exec/solaris_2.0_sparc.all/usr /usr/kvm -->
     * /export/exec/kvm/solaris_2.0_sparc.sun4c/usr/kvm
     */
    sprintf(usr, "/export/exec/%s_%s_%s.all/usr",
	    conv(' ', '_', prod->name),
	    conv(' ', '_', prod->version),
	    get_default_inst());

    sprintf(kvm, "/export/exec/kvm/%s_%s_%s.%s/usr/kvm",
	    conv(' ', '_', prod->name),
	    conv(' ', '_', prod->version),
	    get_default_inst(), get_default_impl());

    (void) strcpy(cfs[CLIENT_USR].export_path, usr);
    (void) strcpy(cfs[CLIENT_KVM].export_path, kvm);

    fld = 0;
    for (;;)
    {

#ifdef notdef
	if (dirty)
	{
#endif
	    for (j0 = 0; j0 < nflds; j0++) {
	        sprintf(fmt_str, "%%-%d.%ds%%s", f[j0].len, f[j0].len);
		(void) mvprintw(f[j0].x, f[j0].y, fmt_str, f[j0].val, 
				(((int) strlen(f[j0].val) > f[j0].len)?">":""));
	      }

	    show_nav_prompt(LINES - 3);
	    refresh();
#ifdef notdef
	    dirty = FALSE;
	}
#endif
	if (fld == 0 || fld == 4)
	{
	    /*
	     * skip these mount points (/usr and /usr/kvm)
	     * 
	     * HACK ALERT! (maybe add another flag to Field structure?
	     * edit/no-edit?)
	     */
	    fld++;
	}
	ch = get_field(&f[fld]);

	if (nav_cmd(ch) || ch == RETURN)
	{			/* move forward or backward */

	    if ((fld % N_FLDS_PER_FS) == 1)	/* server name field */
	    {
		int             i = 0;

		if (*(f[fld].val) != NULL)
		{
		    /* try to match against other server names */
		    for (i = 0; i < N_CLIENT_FS; i++)
			if (i != (fld / N_FLDS_PER_FS) &&
			    strcoll(cfs[i].hostname, f[fld].val) == 0)
			{
			    (void) strcpy(f[fld + 1].val, cfs[i].ip_addr);
			    break;
			}
		    if (i == N_CLIENT_FS)	/* no match: new server */
		    {
			clear_nav_prompt(LINES - 3);
			status_msg("Attempting to find IP address for %s ...",
				   f[fld].val);

			(void) strcpy(f[fld + 1].val, name2ipaddr(f[fld].val));

			clear_status_msg();
			dirty = TRUE;
		    }
		    /*
		     * if this is field 1 (*the first server name field*),
		     * copy it as the default into the other server name
		     * fields.
		     */
		    if (fld == 1 && first_time)
		    {
			(void) strcpy(cfs[CLIENT_KVM].hostname, f[1].val);
			(void) strcpy(cfs[CLIENT_OPT1].hostname, f[1].val);
			(void) strcpy(cfs[CLIENT_OPT2].hostname, f[1].val);

			(void) strcpy(cfs[CLIENT_KVM].ip_addr,
				      f[fld + 1].val);
			(void) strcpy(cfs[CLIENT_OPT1].ip_addr,
				      f[fld + 1].val);
			(void) strcpy(cfs[CLIENT_OPT2].ip_addr,
				      f[fld + 1].val);
			first_time = FALSE;
		    }
		}
	    }
	    if (fwd_cmd(ch) || ch == RETURN)
	    {
		fld = ++fld == nflds ? 0 : fld;
	    } else
	    {			/* backwards */
		fld = (fld + nflds) % (nflds + 1);

		/*
		 * hack alert!  skip fields 0 and 4 (mnt points for required
		 * file systems)
		 */
		if (fld == 0)
		    fld = nflds - 1;
		else if (fld == 4)
		    fld = 3;
	    }
	} else if (ch == DONE)
	{
	    clear_nav_prompt(LINES - 3);
	    if ((retcode = exit_dataless_info(&fld)) == CONTINUE)
	    {
		dirty = TRUE;
	    } else		/* CANCEL or OK */
		break;
	}
    }

    clear_nav_prompt(LINES - 3);
    if (retcode == SAVE_AND_EXIT)
      return(1);
    else
      return(0);

}

static int 
exit_dataless_info(int *fld)
{
    int             ch;
    int             retcode;
    int             i, j;
    int             row = LINES - 1;

#define NO_IP_ADDR_ERRMSG gettext("No IP address for server %s is available.  You must provide an IP address for this server or clear all fields to exit...")
#define SERVER_NOTAVAIL_ERRMSG  gettext("Server %s is not available.  You must specify an available server or clear all fields to exit...")
#define SERVER_EXPORTS_MSG  gettext("Verifying server %s is exporting file systems...")
#define SERVER_NOEXPORTS_ERRMSG gettext("Server %s is not exporting any file systems.  You must specify a valid server or clear all fields to exit...")
#define SERVER_FS_NOT_EXPORTED_ERRMSG  gettext("File system %s is not exported by server %s.  You must specify a mountable file system or clear all fields to exit...")
#define TEST_MOUNT_FILESYS_MSG gettext("Test mounting %s and %s file systems...")
#define TEST_MOUNT_FAILED_ERRMSG gettext("Test mount of %s from %s failed.  You must specify a mountable %s file system or clear all fields to exit...")

#define SELECT_AN_OPTION gettext("Select an option:")
#define RETURN_TO_USE  gettext("or [Return] to use these file systems")
#define A_TO_EDIT_AGAIN  gettext("Type [a] to edit file system information again")

    (void) mvprintw(row--, 2, SELECT_AN_OPTION);
    (void) mvprintw(row--, 4, RETURN_TO_USE);
    (void) mvprintw(row--, 2, A_TO_EDIT_AGAIN);
    (void) move(LINES - 1, strlen(SELECT_AN_OPTION)+3);

    dataless_fs_ok = FALSE;

    for (;;)
    {
	ch = Zgetch();

	if (ch == 'a')		/* continue editing */
	    return (CONTINUE);
	else if (ch == RETURN)
	{			/* done, exit this screen */
	    clear_nav_prompt(LINES - 3);
	    /*
	     * save all fields back into file system structures
	     */
	    for (i = 0; i < N_CLIENT_FS; i++)
	    {
		j = i * N_FLDS_PER_FS;
		strcpy(cfs[i].mnt_pt, f[j].val);
		strcpy(cfs[i].hostname, f[j + 1].val);
		strcpy(cfs[i].ip_addr, f[j + 2].val);
		strcpy(cfs[i].export_path, f[j + 3].val);
	    }

	    retcode = SAVE_AND_EXIT;
	    for (i = 0; i < N_CLIENT_FS; i++)
	    {
		/* what about when no server is given? */
		if (cfs[i].hostname[0] != '\0' && cfs[i].mnt_pt[0] != '\0')
		{
		    int             j;
		    int             svr_chkd = FALSE;

		    if (i != 0)
		    {
			svr_chkd = FALSE;
			for (j = i - 1; j >= 0; j--)
			    if (strcoll(cfs[j].hostname, cfs[i].hostname) ==0)
			    {
				svr_chkd = TRUE;
				break;
			    }
		    }
		    /* check server validity if we've not already done so */
		    if (!svr_chkd)
		    {
			status_msg(SERVER_EXPORTS_MSG, cfs[i].hostname);

			/* can we get to the server they specified? */
			if (cfs[i].ip_addr[0] == '\0')
			{
			    clear_status_msg();
			    overlay_error(NO_IP_ADDR_ERRMSG, cfs[i].hostname,
					  (char *) NULL);
			    retcode = CONTINUE;
			    *fld = (i * N_FLDS_PER_FS) + 2;
			    break;	/* re-prompt for server info */
			}
			/* is server up and on the net? */
			if (!server_is_valid(cfs[i].ip_addr))
			{
			    clear_status_msg();
			    overlay_error(SERVER_NOTAVAIL_ERRMSG,
					  cfs[i].hostname, (char *) NULL);
			    retcode = CONTINUE;
			    *fld = (i * N_FLDS_PER_FS) + 1;
			    break;	/* re-prompt for server info */
			}
			/* is server exporting anything? */
			if (!server_exports(cfs[i].ip_addr))
			{
			    clear_status_msg();
			    overlay_error(SERVER_NOEXPORTS_ERRMSG,
					  cfs[i].hostname, (char *) NULL);
			    retcode = CONTINUE;
			    *fld = (i * N_FLDS_PER_FS) + 1;
			    break;	/* re-prompt for server info */
			}
		    }
#ifdef notdef
		    /*
		     * this testing fails due to inconsistencies in what is
		     * shared by the server and what is actually exported.
		     * (see bugid: 1086545
		     */

		    /* is server exporting the file system we want to mount? */
		    if (!fs_is_valid(cfs[i].export_path, cfs[i].ip_addr))
		    {
			clear_status_msg();
			overlay_error(SERVER_FS_NOT_EXPORTED_ERRMSG,
				      cfs[i].export_path, cfs[i].hostname,
				      (char *) NULL);
			retcode = CONTINUE;
			*fld = (i * N_FLDS_PER_FS) + 3;
			break;	/* re-prompt for server info */
		    }
#endif

		    clear_status_msg();
		} else if (i == 0 || i == 1)
		    /*
		     * if both /usr and /usr/kvm have no server, we allow
		     * them to exit...
		     */
		    retcode = CANCEL;
	    }

	    if (retcode != CONTINUE && retcode != CANCEL)
	    {
		/* can the file system be mounted? */
		status_msg(TEST_MOUNT_FILESYS_MSG,
			   cfs[CLIENT_USR].mnt_pt,
			   cfs[CLIENT_KVM].mnt_pt);

		if ((retcode = si_get_usr_pathnames(cfs)) < 0)
		{
		    switch (retcode)
		    {
		    case -1:
			clear_status_msg();
			overlay_error(TEST_MOUNT_FAILED_ERRMSG,
				      cfs[CLIENT_USR].export_path,
				      cfs[CLIENT_USR].hostname,
				      cfs[CLIENT_USR].mnt_pt);
			/* cfs[CLIENT_USR].export_path[0] = '\0'; */
			*fld = (CLIENT_USR * N_FLDS_PER_FS);
			retcode = CONTINUE;
			break;
		    case -2:
			clear_status_msg();
			overlay_error(TEST_MOUNT_FAILED_ERRMSG,
				      cfs[CLIENT_KVM].export_path,
				      cfs[CLIENT_KVM].hostname,
				      cfs[CLIENT_KVM].mnt_pt);
			/* cfs[CLIENT_KVM].export_path[0] = '\0'; */
			*fld = (CLIENT_KVM * N_FLDS_PER_FS);
			retcode = CONTINUE;
			break;
		    case -3:
			clear_status_msg();
			overlay_error(TEST_MOUNT_FAILED_ERRMSG,
				      cfs[CLIENT_OPT1].export_path,
				      cfs[CLIENT_OPT1].hostname,
				      cfs[CLIENT_OPT1].mnt_pt);
			/* cfs[CLIENT_KVM].export_path[0] = '\0'; */
			*fld = (CLIENT_KVM * N_FLDS_PER_FS);
			retcode = CONTINUE;
			break;
		    case -4:
			clear_status_msg();
			overlay_error(TEST_MOUNT_FAILED_ERRMSG,
				      cfs[CLIENT_OPT2].export_path,
				      cfs[CLIENT_OPT2].hostname,
				      cfs[CLIENT_OPT2].mnt_pt);
			/* cfs[CLIENT_KVM].export_path[0] = '\0'; */
			*fld = (CLIENT_KVM * N_FLDS_PER_FS);
			retcode = CONTINUE;
			break;
		    default:
			break;
		    }

		    break;	/* re-prompt for user info */
		} else
		{
		    /*
		     * only path to here is that everything is ok for the
		     * dataless client, set flag for dataless_ok() predicate
		     */
		    retcode = SAVE_AND_EXIT;
		    dataless_fs_ok = TRUE;
		}
	    }
	    break;
	} else
	    (void) beep();
    }
    return (retcode);
}

/*
 * for the check right before install starts. if both the /usr and /usr/kvm
 * NFS mounts are ok, then the static variable dataless_fs_ok is set to true.
 * 
 * currently, this predicate returns the opposite truth value due to a logic
 * problem in the check_config() code.
 */
int 
dataless_ok(void)
{
    if (dataless_fs_ok)
	return (0);
    else
	return (1);
}

/*
00000000001111111111222222222233333333334444444444555555555566666666667777777777
01234567890123456789012345678901234567890123456789012345678901234567890123456789 00 
01          *** Client Architecture Support *** 
02 
03Available client architecture types: 
04 
05      [a] sparc.sun4c                 [f] sparc.sun4c 
06      [b] sparc.sun4m                 [g] sparc.sun4c 
07      [c] sparc.sun4                  [h] sparc.sun4c 
08      [d] sparc.sun4                  [i] sparc.sun4c 
09    * [e] sparc.sun4                  [j] sparc.sun4c 
10
11 
12 
13 
14 
15 
16 
17 
18- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -
19                         * = selected (architecture support will be included) 
20Select an option: 
21Type [a-?] to include support for an architecture 
22  or [Return] to return to the server configuration menu 
23
00000000001111111111222222222233333333334444444444555555555566666666667777777777
01234567890123456789012345678901234567890123456789012345678901234567890123456789
 */

#define		ROW1	5
#define		ROWN	11	/* 5 rows total */

#define		COL1	6
#define		COL2	38

static char    *arch_ids = "abcdefghijklmnopqrstuvwxyz";

void
do_client_arch()
{
    Arch           *ap, *last_arch, *all_arches = get_all_arches();
    char           *cp;
    int             row, col, narches, lastmenuline, ch, n;
    char           *my_arch = get_default_arch();
    
    row = LINES - 1;

#define ARCH_MENU_TITLE  gettext("Client Architecture Support")
#define AVAIL_ARCHES     gettext("Available client architecture types:")
#define RETURN_TO_RETURN gettext("or [Return] to return to Server Configuration Menu")
#define LEGEND 		 gettext("Legend:  * = selected")

    (void) erase();
    (void) mvprintw(1, 12, "*** %s ***", ARCH_MENU_TITLE);
    (void) mvprintw(3, 2, AVAIL_ARCHES);
    (void) mvprintw(row--, 2, SELECT_AN_OPTION);
    
    --row;
    (void) mvprintw(row--, 4, RETURN_TO_RETURN);
    row -= 2;
    (void) mvprintw(row--, 2, LEGEND);

    lastmenuline = row;

    for (;;)
    {
	/*
	 * show all arches other than the current machine's
	 */
	narches = 0;
	col = COL1;
	for (row = ROW1, ap = all_arches;
	     ap;
	     ap = ap->next, narches++, row++)
	{
	    if (row == lastmenuline)
	    {
		row = ROW1;
		col = COL2;
	    }
	    (void) mvprintw(row, col, "%c[%c] %s",
			    (ap->selected || (strcoll(my_arch, ap->arch)==0))
			    ? '*' : ' ',
			    arch_ids[narches], ap->arch);
	}

#define S_SELECT_ARCH_PROMPT gettext("Type [a] to include support for %s clients")
#define M_SELECT_ARCH_PROMPT gettext("Type [a-%c] to include support for an architecture")

	/* fix prompt */
	if (narches == 1)
	{
	    (void) mvprintw(LINES - 4, 2, S_SELECT_ARCH_PROMPT, 
	    		    all_arches->arch);
	} else
	    (void) mvprintw(LINES - 4, 2, M_SELECT_ARCH_PROMPT, 
	    	            'a' + narches - 1);

	(void) move(LINES - 1, strlen(SELECT_AN_OPTION)+3);
	ch = Zgetch();

	if ((cp = strchr(arch_ids, ch)) != 0)
	{			/* selection */
	    if ((n = (cp - arch_ids)) >= 0 && n < narches)
	    {
		for (ap = all_arches; n; --n, ap = ap->next);

		if (strcmp(my_arch, ap->arch))
		{
		    /* toggle: include/don't include */
		    ap->selected = !(ap->selected);
		}
	    } else
		beep();
	} else if (ch == RETURN || ch == DONE)
	    break;
	else
	    (void) beep();
    }
    
   /*
    * go figure out if we're a homo- or hetero-genous server
    * based on which architectures are to be installed
    * 
    * fixed for bugid: 1099918
    */ 	
    set_heterogeneous_server();
}

#ifdef __SDTC__
static char    *
name2ipaddr(char *hostname)
#else
static char    *
name2ipaddr(hostname)
    char           *hostname;
#endif
{
    FILE           *fp;
    char            buf[BUFSIZ + 1];
    char           *cp;
    static char     ipaddr[IP_ADDR];
    struct hostent *hostinfo;
    char           *hostaddr;

    /*
     * if name service is running, use hostinfo = gethostbyname(hostname)
     * hostaddr = inet_ntoa(*hostinfo->h_addr_list))
     * 
     * if no name service, check /etc/hosts
     */

    memset(ipaddr, '\0', IP_ADDR);
    if ((fp = fopen(DOMAINNAMEFILE, "r")) != (FILE *) NULL)
    {
	/* name service is possible */
	if (fgets(buf, BUFSIZ, fp))
	    /* is there a 'real' domainname? */
	    if (!strstr(buf, "none") && !strstr(buf, "noname"))
		/* is the host name obtainable from the name service? */
		if (hostinfo = gethostbyname(hostname))
		    /* can we get the ip addr of the host? */
		    if (hostaddr = inet_ntoa(*hostinfo->h_addr_list))
			strcpy(ipaddr, hostaddr);

	fclose(fp);
    }
    if (*ipaddr == '\0')
    {
	if ((fp = fopen(HOSTSFILE, "r")) == (FILE *) NULL)
	{
	    die("can't open %s", HOSTSFILE);
	}
	cp = '\0';
	while (fgets(buf, BUFSIZ, fp) != (char *) NULL)
	{
	    /* does this line have 'hostname' in it? */
	    if (strstr(buf, hostname))
	    {
		/* chop the line at first space or tab after ip addr */
		for (cp = buf;
		     cp && *cp && *cp != ' ' && *cp != '\t';
		     ++cp)
		    ;

		if (cp && *cp)
		    *cp = '\0';

		strcpy(ipaddr, buf);
		break;
	    }
	}

	fclose(fp);
    }
    return (ipaddr);

}

/*
 * the function provided by the SI code (is_valid_server()) assumes a name
 * service is running.   This really isn't robust or flexible enough...
 * 
 * decided to roll my own using showmount since I can give it either a hostname
 * or an IP address.  The new client code discovers the IP address where
 * possible and saves it off into a the cfs[] data structures (if no IP
 * address is in structure, return an error)
 */

/*
 * testing mounts: is server valid - is it ping-able is server exporting file
 * systems? (can mountd be contacted?) is file sys valid - can the requested
 * file system be mounted?
 */

static int
server_is_valid(srvr_addr)
    char           *srvr_addr;
{
    char           *cmd = "/usr/sbin/ping";
    char            cmdbuf[BUFSIZ], buf[BUFSIZ];
    FILE           *pp;
    int             status = TRUE;

    /* is server alive? */
    sprintf(cmdbuf, "%s %s 2>& 1", cmd, srvr_addr);
    if ((pp = popen(cmdbuf, "r")) != NULL)
    {
	if (fgets(buf, BUFSIZ, pp) != NULL)
	{
	    /*
	     * ping says ``<host> is alive'' if there's a response or
	     * ``no answer from <host>'' if not. systems are exported
	     */
	    if (strstr(buf, "no answer"))
		status = FALSE;
	    else
		status = TRUE;
	}
	fclose(pp);
    } else
	die("server_is_valid: pipe failed");

    return (status);
}

static int 
server_exports(char *srvr_addr)
{
    char           *cmd = "/usr/sbin/showmount";
    char            cmdbuf[BUFSIZ], buf[BUFSIZ];
    FILE           *pp;
    int             status = TRUE;

    /* is server exporting file systems? */
    sprintf(cmdbuf, "%s %s 2>& 1", cmd, srvr_addr);
    if ((pp = popen(cmdbuf, "r")) != NULL)
    {
	if (fgets(buf, BUFSIZ, pp) != NULL)
	{
	    /*
	     * showmount says ``... Program not registered'' if no file
	     * systems are exported
	     */
	    if (strstr(buf, "Program not registered"))
		status = FALSE;
	    else
		status = TRUE;
	}
	fclose(pp);
    } else
	die("server_exports: pipe failed");

    return (status);
}

/*
 * checks to see if fs is exported by server assumes srvr_addr is a valid
 * host address
 */
static int 
fs_is_valid(char *fs, char *srvr_addr)
{
    char           *cmd = "/usr/sbin/showmount -e";
    char            cmdbuf[BUFSIZ], buf[BUFSIZ];
    char           *cp;
    FILE           *pp;
    int             status = FALSE;

    /* which file systems is server exporting? */
    sprintf(cmdbuf, "%s %s 2>& 1", cmd, srvr_addr);
    if ((pp = popen(cmdbuf, "r")) != NULL)
    {
	while ((fgets(buf, BUFSIZ, pp) != NULL) && status == FALSE)
	{
	    /*
	     * first line of showmount -e command is: `export list for ...:'
	     * -- skip it
	     */
	    if (strstr(buf, "export list"))
		continue;

	    /*
	     * trim trailing junk off of exported filesystem junk in SVR4
	     * looks like: /fsname  (host, ...)
	     * 
	     * junk in 4.x looks like: /fsname  host, netgroup...
	     */
	    if ((cp = strrchr(buf, '(')) || (cp = strrchr(buf, ' ')))
	    {
		*cp-- = '\0';
		while (*cp == ' ')
		    *cp-- = '\0';
	    }
	    /*
	     * see if a subdirectory of the one we're interested in is
	     * exported (like we want /usr and /usr/openwin is exported.
	     * 
	     * next, see if the exported filesystem is one of our parents (like
	     * we want /usr/openwin and /usr is exported)
	     */
	    if (!strncmp(fs, buf, strlen(fs)))
		status = TRUE;
	    else if (!strncmp(fs, buf, strlen(buf)))
		status = TRUE;
	}
	fclose(pp);
    } else
	die("fs_is_valid: pipe failed");

    return (status);
}


/*
00000000001111111111222222222233333333334444444444555555555566666666667777777777
01234567890123456789012345678901234567890123456789012345678901234567890123456789 
00 
01          *** Diskless Client Parameters *** 
02 
03These parameters are used during default disk partitioning to size
04partitions for the /export and /export/swap file systems.
05 
06  Number of diskless clients:     xxx 
07
08  Client swap file size (Mbytes): xxx
09
10
11 
12 
13 
14 
15 
16 
17 
18
19
20Select an option: 
21Type [a-?] to include support for an architecture 
22  or [Return] to return to the server configuration menu 
23
00000000001111111111222222222233333333334444444444555555555566666666667777777777
01234567890123456789012345678901234567890123456789012345678901234567890123456789
 */

static Field cf[2] = {
    {6, 37, 5, 5, RSTRING, (char *) 0},
    {8, 37, 5, 5, RSTRING, (char *) 0},
};

#define NCLIENTS_PROMPT gettext("Number of diskless clients")
#define SWAPSIZE_PROMPT gettext("Client swap file size (Mbytes)")
#define CLIENT_PARAM_INFO1 gettext("These parameters are used during default disk partitioning to size")
#define CLIENT_PARAM_INFO2 gettext("the partitions for the /export and /export/swap file systems.")

void
do_diskless_params()
{
  int fld=0;
  char fmt_str[25];
  int ch;

  char nclients[10];
  char swapsize[10];
 
  /* 
   * set default values for now
   */
   sprintf(swapsize, "%-d", get_client_swap());
   sprintf(nclients, "%-d", get_clients());
   
   cf[0].val = (char *) nclients;
   cf[1].val = (char *) swapsize;

#define CLIENT_PARAM_MENU_TITLE  gettext("Diskless Client Parameters")
#define RETURN_TO_RETURN gettext("or [Return] to return to Server Configuration Menu")

    (void) erase();
    (void) mvprintw(1, 12, "*** %s ***", CLIENT_PARAM_MENU_TITLE);
    (void) mvprintw(3, 2, CLIENT_PARAM_INFO1);
    (void) mvprintw(4, 2, CLIENT_PARAM_INFO2);

    /* show field prompts */
    (void) mvprintw(6, 0, "%35.35s:", NCLIENTS_PROMPT);
    (void) mvprintw(8, 0, "%35.35s:", SWAPSIZE_PROMPT);

    for (;;)
    {

        sprintf(fmt_str, "%%%-d.%ds%%s", cf[0].len, cf[0].len);
	(void) mvprintw(cf[0].x, cf[0].y, fmt_str, cf[0].val, 
			(((int) strlen(cf[0].val) > cf[0].len)?">":""));

        sprintf(fmt_str, "%%%-d.%ds%%s", cf[1].len, cf[1].len);
	(void) mvprintw(cf[1].x, cf[1].y, fmt_str, cf[1].val, 
			(((int) strlen(cf[1].val) > cf[1].len)?">":""));

	show_nav_prompt(LINES - 3);
	refresh();

	ch = get_field(&cf[fld]);

        if (verify_field_input(cf[fld], NUMERIC, 0, 0) == FAILURE) 
        {        
		/* hack to make fields with `bad' input 0 */
	        strcpy(cf[fld].val, "0");
	}
 
	if (nav_cmd(ch) || ch == RETURN)
	{
	    fld = (fld+1) % 2;
	} else if (ch == DONE)
	{
	    clear_nav_prompt(LINES - 3);
	    if (exit_client_param() == SAVE_AND_EXIT)
	    {
	    	set_clients(atoi(cf[0].val));
	    	set_client_swap(atoi(cf[1].val));
	        break;
	    }
	}
	else
	    (void) beep();
    }

    clear_nav_prompt(LINES - 3);

}

static int 
exit_client_param()
{
    int             ch;
    int             retcode;
    int             i, j;
    int             row = LINES - 1;

#define SELECT_AN_OPTION gettext("Select an option:")
#define CLIENT_RETURN_TO_USE  gettext("or [Return] to use these parameters")
#define CLIENT_A_TO_EDIT_AGAIN  gettext("Type [a] to edit parameters again")

    (void) mvprintw(row--, 2, SELECT_AN_OPTION);
    (void) mvprintw(row--, 4, CLIENT_RETURN_TO_USE);
    (void) mvprintw(row--, 2, CLIENT_A_TO_EDIT_AGAIN);
    (void) move(LINES - 1, strlen(SELECT_AN_OPTION)+3);

    retcode=SAVE_AND_EXIT;
    for (;;)
    {
	ch = Zgetch();

	if (ch == 'a')		/* continue editing */
	    return (CONTINUE);
	else if (ch == RETURN)
	{			/* done, exit this screen */
	    clear_nav_prompt(LINES - 3);
	    break;
	} else
	    (void) beep();
    }
    return (retcode);
}
