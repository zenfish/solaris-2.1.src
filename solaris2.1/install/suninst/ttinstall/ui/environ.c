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
#ident "@(#)environ.c 1.9 92/07/07"
#endif

#include <unistd.h>
#include <sys/param.h>
#include <stdio.h>
#include <limits.h>
#include <sys/systeminfo.h>
#include <sys/reboot.h>
#include <rpcsvc/nis.h>
#include <sys/errno.h>
#include <libintl.h>

#include	"environ.h"

extern char	**environ;		/* for exec's */

/*
 * "get_default_arch" returns a pointer to a static string containing the
 * default system architecture. This has the form "xxx.yyy" where "xxx" is
 * the instruction set architecture, and "yyy" is the implementation
 * architecture.
 * 
 * "get_default_impl" returns a pointer to the null-terminated architecture
 * implementation string. "get_default_inst" returns a pointer to the
 * null-terminated architecture instruction set string.
 */
#define ARCH_LENGTH	10
#define NODENAME_LENGTH	50

static char     default_impl[ARCH_LENGTH];
static char     default_inst[ARCH_LENGTH];
static char     default_nodename[NODENAME_LENGTH];
static char     default_architecture[(2 * ARCH_LENGTH + 1)] = "";
static char     current_locale[BUFSIZ] = "";
static char    *default_locale = "C";

char           *get_default_arch(void);
char           *get_default_impl(void);
char           *get_default_inst(void);
char           *get_nodename(void);
char           *get_current_locale(void);
char           *get_default_locale(void);
void            exec_sh(int sig);
void            exec_reboot(void);
void            set_current_locale(char *loc);
int             ns_configured(void);
int             path_is_executable(char *fn);
int             path_is_readable(char *fn);
int             path_is_writeable(char *fn);

void set_current_locale(char *loc)
{
   strcpy(current_locale, loc);
}

char *get_current_locale(void)
{
   if (current_locale[0] == '\0')
       return("C");
   else 
       return(current_locale);
}

char *get_default_locale(void)
{
   return(default_locale);
}

int 
path_is_executable(char *fn)
{
    return ((access(fn, X_OK) == 0) ? 1 : 0);
}

int 
path_is_readable(char *fn)
{
    return ((access(fn, R_OK) == 0) ? 1 : 0);
}

int 
path_is_writeable(char *fn)
{
    return ((access(fn, W_OK) == 0) ? 1 : 0);
}

#define ARCH_TOO_LONG gettext("Program error - architecture string too long\n")
#define NAME_TOO_LONG gettext("Program error - hostname string too long\n")

char           *
get_default_arch(void)
{
    int             i, j, k;

    if (default_architecture[0] == '\0')
    {
	i = sysinfo(SI_MACHINE, default_impl, ARCH_LENGTH);
	j = sysinfo(SI_ARCHITECTURE, default_inst, ARCH_LENGTH);
	k = sysinfo(SI_HOSTNAME, default_nodename, NODENAME_LENGTH - 1);
	if ((i > ARCH_LENGTH) || (j > ARCH_LENGTH))
	{
	    die(ARCH_TOO_LONG, 1);
	    /* NOTREACHED */
	}
	if (k > NODENAME_LENGTH)
	{
	    die(NAME_TOO_LONG, 1);
	    /* NOTREACHED */
	}
	sprintf(default_architecture, "%s.%s",
		default_inst, default_impl);
    }
    return (default_architecture);
}


char           *
get_default_impl(void)
{
    if (default_architecture[0] == '\0')
    {
	(void) get_default_arch();
    }
    return (default_impl);
}


char           *
get_default_inst(void)
{
    if (default_architecture[0] == '\0')
    {
	(void) get_default_arch();
    }
    return (default_inst);
}


char           *
get_nodename(void)
{
    if (default_architecture[0] == '\0')
    {
	(void) get_default_arch();
    }
    return (default_nodename);
}

/*
 * figure out if this machine is running a name service.
 * 
 * If the file /etc/defaultdomain exists, then they've explicitly configured a
 * name service.
 * 
 * If it does not, then they may still be running a name service, since
 * net-booting figures this out and sets the domainname.
 * 
 * I think the best test is to see if /etc/defaultdomain exists. it is only
 * written when the user explicitly sets up to use a name service.
 * 
 */

int 
ns_configured(void)
{
    char            ns_name[BUFSIZ];
    char           *ns_namep = (char *) NULL;
    int             status = FALSE;
    int             fd;
    extern int      errno;

    if ((fd = open("/etc/defaultdomain", O_RDONLY)) == 0)
    {
	close(fd);
	status = TRUE;
    } else if (fd == -1 && errno == ENOENT)
    {
	status = FALSE;
    } else if (getdomainname(ns_name, sizeof(ns_name) - 1) == 0)
    {
      if ((strcoll(ns_name, "none") ==0)|| (strcoll(ns_name, "noname")==0) ||
	    (strcoll(ns_name, "")==0))
	    status = FALSE;
    } else if ((ns_namep = nis_local_directory()) != (char *) NULL)
	status = TRUE;

    return (status);
}


#define ABORTED_BY_SIGNAL_FMT "%s aborting (caught signal %d)\n"

void 
exec_sh(int sig)
{
    cleanup();

    if (sig)
	fprintf(stderr, ABORTED_BY_SIGNAL_FMT, get_progname(), sig);

#ifdef REALLY_DO_INSTALL
    /* only exec shell if we're really a true ttinstall... */
    if (execle("/sbin/sh", "/sbin/sh", (char *) NULL, environ))
    {
	perror("exec of /sbin/sh failed: ");
	exit(0);
    }
#else
    exit(0);
#endif

    /* NOTREACHED */
}

/*
 * A variety of mechanisms to reboot with:
 * 
 * 1. /usr/sbin/reboot: seems to just be a command wrapper around reboot(3b)
 * 
 * 2. #include <sys/reboot.h> reboot(int howto, ...)
 * 
 * 3. rc6 - run commands performed to stop and reboot the operating system shuts
 * the system down cleanly, then calls: uadmin 2 1
 * 
 * using rc6 requires that we modify the eeprom to point at the correct boot
 * device.
 * 
 * using reboot(3b) means we can issue a reboot with the correct arguments,
 * thereby avoiding modification of the eeprom.
 * 
 * not sure we should muck with eeprom settings ...
 * 
 * it will get very hard to determine what boot parameters to issue to the
 * reboot command.  Esp, in the case of a machine with multiple drive types
 * (e.g, a galaxy with scsi and ipi drives).
 * 
 * sd, xy, xd, ie, le, b(c,u,p)fn
 * 
 * eeprom(1) tells us: 2.x bootprom:	boot-device=/sbus/esp/sd@0,0	(SS2)
 * boot-device=disk		(Galaxy) boot-device=disk
 * s-2) "/sbus/esp@0,800000/sd@TARGET,0:PART /kernel/unix" 1.x bootprom:
 * boot-from=sd(0,0,0) "sd(0,TARGET,PART)/kernel/unix" NET  DISK  TAPE  sd()
 * fd()  le()
 * 
 * Sun4 EEPROM:		bootdev=ie(0,0,0)
 * 
 */

void 
exec_reboot(void)
{

    cleanup();

#ifdef notdef
    /*
     * reboot(3b) appears to be a binary compatibility feature?
     */
    sync();
    sync();
    reboot(RB_AUTOBOOT, (char *) NULL);
    perror("can't reboot");
    exec_sh(0);
#endif

#define REBOOT_FAILED gettext("Reboot failed: ")

    if (execl("/usr/sbin/reboot", "/usr/sbin/reboot", (char *) NULL))
    {
	perror(REBOOT_FAILED);
	exec_sh(0);
    }
}
