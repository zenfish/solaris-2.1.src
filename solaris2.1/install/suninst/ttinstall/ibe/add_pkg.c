/*      Copyright (c) 1991 Sun Microsystems, Inc.  All Rights Reserved.
        Sun considers its source code as an unpublished, proprietary
        trade secret, and it is available only under strict license
        provisions.  This copyright notice is placed here only to protect
        Sun in the event the source is deemed a published work.  Dissassembly,
        decompilation, or other means of reducing the object code to human        readable form is prohibited by the license agreement under which
        this code is provided to the user or company in possession of this        copy.

        RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the
        Government is subject to restrictions as set forth in subparagraph
        (c)(1)(ii) of the Rights in Technical Data and Computer Software
        clause at DFARS 52.227-7013 and in similar clauses in the FAR and
        NASA FAR Supplement.
 */

#ident	"@(#)add_pkg.c 1.2 92/06/22"

#include	<stdio.h>
#include	<sys/param.h>
#include	<sys/wait.h>
#include	<sys/ulimit.h>
#include	<errno.h>
#include	"software.h"

extern FILE	* status_file;


int
add_pkg (Package_def * cur_pkg, REQ_PROPS * pkg_params, char * pkgdir)
{
	int pid;
	u_int status_loc = 0;
	int options = WNOHANG;
	int n;
	int sel_stat;
	pid_t waitstat;
	int fildes[2];
	int fildes1[2];
	char buffer[MAXPATHLEN];
	int size;
	int nfds;
	struct timeval timeout;
	fd_set readfds, writefds, execptfds;
	long fds_limit;
	int return_stat = NOERR;
	char	* cmdline[20];

	/* set up pipes to collect output from pkgadd */

	if(pipe(fildes)== -1) {
		write_status(gettext("Error creating pipe"), (char *)NULL);
		return(ERROR);
	}
	if(pipe(fildes1)== -1) {
		write_status(gettext("Error creating pipe"), (char *)NULL); 
		return(ERROR);
	}

	if((pid = fork()) == 0) {
		/* set stderr and stderr to pipes */ 
		fclose(stderr);
		dup(fildes[1]);
               	close(fildes[1]);
               	close(fildes[0]);

               	fclose(stdout); 
               	dup(fildes1[1]);
               	close(fildes1[1]);
               	close(fildes1[0]);

		if((fds_limit = ulimit(UL_GDESLIM)) <= 0) {
			write_status(gettext("Error calling ulimit"), 
							(char *)NULL); 
			return(ERROR);
		}

		/* close all file descriptors in child */
		for (n = 3; n < fds_limit; n++)
			close(n);

		/* build args for pkgadd command line */
		n = 0;
		cmdline[n++] = "/usr/sbin/pkgadd";

		/* use pkg_params to set command line */
		if(pkg_params != NULL) {
			if(pkg_params->silent == 1)
				cmdline[n++] = "-S"; 
			if(pkg_params->checksum == 1)
				cmdline[n++] = "-C";

			if(pkg_params->basedir != NULL) {
				cmdline[n++] = "-R";
				cmdline[n++] = pkg_params->basedir;
			}

			if(pkg_params->spool != NULL) {
				cmdline[n++] = "-s";
				cmdline[n++] = pkg_params->spool;

			} else {

				if(admin_file(NULL) != NULL) {
					cmdline[n++] = "-a";
					cmdline[n++] = (char*)admin_file(NULL);
				}
				if(pkg_params->interactive ==1)
					cmdline[n++] = "-n";
			}

		} else {
			if(admin_file(NULL) != NULL) {
				cmdline[n++] = "-a";
				cmdline[n++] = (char*)admin_file(NULL);
			}
		}


		if(pkgdir != NULL) {
			cmdline[n++] = "-d";
			cmdline[n++] = pkgdir;
		}

		cmdline[n++] = cur_pkg->info->pkg_dir;
		cmdline[n++] = (char*) 0; 
		
		execv("/usr/sbin/pkgadd", cmdline);

		/* i shouldn't be here, but ... */
		write_status(gettext("Fail on exec of pkgadd"), 
							(char*) NULL);
		_exit (-1);

	}
	else if (pid == -1) {
		write_status(gettext("Fail on fork of pkgadd"), 
							(char*) NULL);
		return(ERROR);
	}

	else {

        	nfds = (fildes[0] > fildes1[0]) ? fildes[0] : fildes1[0];
		nfds++;

               	timeout.tv_sec = 1;
               	timeout.tv_usec = 0;


               	do {
               		FD_ZERO(&execptfds);
               		FD_ZERO(&writefds);
               		FD_ZERO(&readfds);

                       	FD_SET(fildes[0], &readfds);
                       	FD_SET(fildes1[0], &readfds);
 
                       	sel_stat = select (nfds, &readfds, &writefds, 
							&execptfds, &timeout);
 
                       	if (FD_ISSET(fildes[0], &readfds)) {
 
                        	size = read(fildes[0], buffer, sizeof(buffer));
                        	buffer[size] = '\0';
                        	fprintf(stderr, buffer);
                        	fflush(stderr);
                        	fprintf(status_file, buffer);
                        	fflush(status_file);
                        }
 
                        if (FD_ISSET(fildes1[0], &readfds)) {
 
                                size = read(fildes1[0], buffer, sizeof(buffer));
                                buffer[size] = '\0';
                                fprintf(stdout, buffer);
                                fflush(stdout);
                                fprintf(status_file, buffer);
                                fflush(status_file);
                        }

		 
                     	waitstat = waitpid(pid, (int*)&status_loc, options);

                } while ( (!WIFEXITED(status_loc) && !WIFSIGNALED(status_loc)) 
							|| (waitstat == 0));

		close(fildes[0]);
		close(fildes[1]);
		close(fildes1[0]);
		close(fildes1[1]);

		return(WEXITSTATUS(status_loc));
	}
}

