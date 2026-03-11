#ident "@(#)util.c 1.2 92/06/22"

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

#include <stdio.h>
#include <limits.h>
#include <stdlib.h>
#include <errno.h>
#include <stdarg.h>
#include <dirent.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/systeminfo.h>
#include <sys/stat.h>
#include <sys/param.h>
#include <sys/mman.h>
#include <sys/filio.h>
#include <locale.h>
#include "software.h"
#include "install.h"

extern char	**environ;		/* for exec's */

/*
 * create_dir()
 * 
 * create all the directories in the path, setting the modes, owners and
 * groups along the way.  This is a recursive function.
 *
 * Returns errno or FAIL (-1) on error, NOERR (0) otherwise
 */
int
create_dir(char *pathname)
{
	int err;
	char *slash;

        if(access(pathname,X_OK) == NOERR) {
		return (NOERR);
	}

	slash = strrchr(pathname, '/');
	if (slash != NULL) {
		*slash = '\0';
		err = create_dir(pathname);
		*slash = '/';
		if (err)
			return (err);
	}

	if (mkdir(pathname, 0775) == NOERR) {
		return (NOERR);
	}

	if (errno != EEXIST)
		return (errno);

	return (NOERR);

}


/*
 * fiodio - enable/disable/query asynchronous metadata writes.
 *
 * Arguments:
 *	fs_path - pathname of the filesystem mount point.
 *	set	- action to take on the above pathname
 *		0 = disable asynchronous metadata writes.
 *		1 = enable asynchronous metadata writes.
 *		2 = query the status of the asynchronous metadata writes
 *		    flag.
 *
 * Return values:
 *	-1 = failure
 *	0,1,2 = value of request sent in, or the status of the flag if this is 
 *		a query request.
 *
 * General Overview:
 *	Create a file under the fs_path passed in.
 *	Execute the appropriate ioctl().
 *	Remove the created file.
 */


static char file_path[MAXPATHLEN];

int
fiodio(char *fs_path, u_long set)
{

    int	fd;
    int mypid = getpid();

    if (geteuid()) {
	fprintf(stderr, gettext("fiodio(): Must be root!\n"));
	return -1;
    }
    if (strcmp(fs_path,"/") == 0) 
	sprintf(file_path, "%s%s%d", fs_path, "....", mypid);
    else
	sprintf(file_path, "%s/%s%d", fs_path, "....", mypid);

    if ((fd = open(file_path, O_WRONLY | O_CREAT | O_EXCL, 0644)) == -1) {
	fprintf(stderr, gettext("fiodio(): open(%s) failed!\n"), fs_path);
	perror("");
	return -1;
    }
    if (set != 2) {
	if (ioctl(fd, _FIOSDIO, &set) == -1) {
	    fprintf(stderr, 
		gettext("fiodio(): ioctl(%s,_FIOSDIO,%d) failed!\n"), 
		fs_path, set);
	    perror("");
	    (void)close(fd);
	    (void) unlink(file_path);
	    return -1;
	}
    } else {
	if (ioctl(fd, _FIOGDIO, &set) == -1) {
	    fprintf(stderr, 
		gettext("fiodio(): ioctl(%s,_FIOGDIO,%d) failed!\n"), 
			fs_path, set);
	    perror("");
	    (void)close(fd);
	    (void) unlink(file_path);
	    return -1;
	}
    }
    (void) close(fd);
    (void) unlink(file_path);
    return set;
}

#define N_PROG_LOCKS	10

/*
 * Lock the program specified by program into memory.  This function
 * can be called up to 10 times to lock N_PROG_LOCKS (ie. 10) programs
 * into memory.
 */

int
lock_prog(char *program)
{
    static	caddr_t	*pa = NULL;
    static	int	locked_programs = 0;
    struct	stat	sb;
    int			program_fd = -1;
    int			i;

    if (pa == NULL) {
	if ((pa = (char **) malloc(N_PROG_LOCKS * sizeof(caddr_t))) == NULL) {
	    return (-1);
	}
	for (i = 0; i < N_PROG_LOCKS; i++)
	    pa[i] = NULL;
    }

    if (locked_programs < N_PROG_LOCKS) {
	/*
	 * Open file descriptor to file program.
	 */
	if ((program_fd = open(program, O_RDONLY, 0)) == -1) {
	    return (-1);
	}
	/*
	 * Get the file size using fstat();
	 */
	if (fstat(program_fd, &sb) == -1) {
	    return (-1);
	}
	/*
	 * Map it in.
	 */
	if ((pa[locked_programs] = mmap((caddr_t) 0, sb.st_size, PROT_READ, 
			MAP_SHARED, program_fd, (off_t) 0)) == (caddr_t) -1) {
	    return (-1);
	}
	/*
	 * Close the file descriptor.
	 */
	if (close(program_fd) == -1) {
	    return (-1);
	}
	/*
	 * Lock the pages into memory.
	 */
	if (mlock(pa[locked_programs], sb.st_size) == -1) {
	    return (-1);
	}
	locked_programs++;

	} else {
	fprintf(stderr, 
	      gettext("lock_prog(): Max number of locked_programs = %d\n"),
		N_PROG_LOCKS);
	return (-1);
	}
}


/*
 * exit_to_sh()
 *
 * This function spawns a shell forcing an exit from ttinstall.
 */
void
exit_to_sh()
{
	if (execle("/sbin/sh", "/sbin/sh", (char *) NULL, environ))
	{
		perror("exec of /sbin/sh failed: ");
	}
	exit(-1);
}


int get_arch(char machine[], char arch[])
{
	long sys_stat;

	/* get machine impl arch */
	sys_stat = sysinfo(SI_MACHINE, machine, 257);
	if (sys_stat == -1) {
		return(ERROR);
	}
	
	/* get machine instr arch */
	sys_stat = sysinfo(SI_ARCHITECTURE, arch, 257);
	if (sys_stat == -1) {
		return(ERROR);
	}

	return(NOERR);
}

int arch_cmp(Package_def * pkg, char * machine_arch, char * machine_impl)
{
	char   arch_mach[MAXPATHLEN];
	char   arch_all[MAXPATHLEN];
	char   *cur_arch;
	char   *cp;

	sprintf(arch_mach, "%s.%s", machine_impl, machine_arch);
	sprintf(arch_all, "%s.all", machine_impl);

	/* support for multiple architectures here */
	for(cur_arch = pkg->info->arch; cur_arch != NULL; cur_arch = cp) {

		/* truncate cur_arch to contain a single architecture */
		if(cp = strchr(cur_arch,','))
			*cp = '\0';

		/* exact match of architectures */
		if(strcmp(cur_arch, arch_mach) == 0) {
			if(cp)
				*cp = ',';
			return(TRUE);
		}

		/* all.all or just all */  
		if((strcmp(cur_arch, "all.all") == 0) ||
				(strcmp(cur_arch, "all") == 0)) {
			if(cp)
				*cp = ',';
			return(TRUE);
		}

		/* arch.all or just arch */
		if((strcmp(cur_arch, arch_all) == 0) ||
				(strcmp(cur_arch, machine_impl) == 0)) {
			if(cp)
				*cp = ',';
			return(TRUE);
		}

		/* no architecture specified, all assumed */
		if(strcmp(cur_arch, " ") == 0) {
			if(cp)
				*cp = ',';
			return(TRUE);
		}

		/* Put architecture string back to original value */
		if(cp) {
			*cp = ',';
			cp++;
		}
	
	}
	return(FALSE);

}


