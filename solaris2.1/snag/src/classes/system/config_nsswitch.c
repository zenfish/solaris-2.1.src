
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma	ident	"@(#)config_nsswitch.c	1.2	92/05/27 SMI"

#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/uio.h>
#include <errno.h>
#include <admin/adm_fw.h>
#include <libintl.h>
#include "cl_system_parms.h"
#include "cl_system_errs.h"
#include "db_entry.h"

#define	NSSWITCH		"/etc/nsswitch.conf"
#define	TEMPLATE_FILES		"/etc/nsswitch.files"
#define	TEMPLATE_NIS		"/etc/nsswitch.nis"
#define	TEMPLATE_NIS_PLUS	"/etc/nsswitch.nisplus"

#define BUFSIZE			512

#define METHOD_NAME		SYS_CONFIG_NSSWITCH_MTHD

/*
 * Follow links to the switch file and set up a temporary file name.
 */

static
void
trav_switch_files(char *switch_file, char *work)
{
	char *path;

	/* Find the real switch file */

	path = switch_file;
	if (trav_link(&path) == -1) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_TRAV_LINK),
		    METHOD_NAME, switch_file,
			errno, strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	strcpy(switch_file, path);

	/* Set up a temporary work file */

	strcpy(work, path);
	remove_component(work);
	if (strlen(work) == 0) {
		strcat(work, ".");
	}
	path = tempfile(work);
	if (path == NULL) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_WORK_FILE),
		    METHOD_NAME, work,
			errno, strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	strcpy(work, path);

	return;
}

/*
 * Open the template nsswitch.conf file and the temporary work
 * file, using the real nsswitch.conf file to set the permissions
 * on the temporary work file.
 */

static
void
open_switch_files(char *switch_file,
		  char *template,
		  int *tfdp,
		  char *work,
		  int *wfdp)
{
	struct stat sb;

	/* Get the real nsswitch file permissions and owner */

	if (stat(switch_file, &sb) != 0) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_SWITCH_STAT),
		    METHOD_NAME, switch_file,
			errno, strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	/* Open the template nsswitch.conf file for reading */

	*tfdp = open(template, O_RDONLY);
	if (*tfdp == -1) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_TEMP_OPEN),
		    METHOD_NAME, template,
			errno, strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	/* Create the temporary work file */

	*wfdp = open(work, O_RDWR | O_CREAT | O_TRUNC, 0644);
	if (*wfdp == -1) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_WORK_OPEN),
		    METHOD_NAME, work,
			errno, strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		close (*tfdp);
		exit(ADM_FAILURE);
	}

	/* Set permissions and ownership on the work file */

	if (fchmod(*wfdp, sb.st_mode) == -1) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_WORK_PERMISSIONS),
		    METHOD_NAME, work,
			errno, strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		close(*tfdp);
		close(*wfdp);
		unlink(work);
		exit(ADM_FAILURE);
	}
	if (fchown(*wfdp, sb.st_uid, sb.st_gid) == -1) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_WORK_OWNER),
		    METHOD_NAME, work,
			errno, strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		close(*tfdp);
		close(*wfdp);
		unlink(work);
		exit(ADM_FAILURE);
	}

	return;
}

/*
 * Copy the template nsswitch.cnof file into the work file.
 */

static
void
copy_file(char *infile,
	  int ifd,
	  char *outfile,
	  int ofd)
{
	int nbytes;
	char buf[BUFSIZE];

	while (B_TRUE) {
		nbytes = read(ifd, buf, (size_t) BUFSIZE);
		if (nbytes == 0) {
			break;
		}
		if (nbytes == -1) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_SWITCH_READ),
			    METHOD_NAME, infile,
				errno, strerror(errno));
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			close(ifd);
			close(ofd);
			unlink(outfile);
			exit(ADM_FAILURE);
		}
		if (write(ofd, buf, (size_t) nbytes) == -1) {
			adm_err_setf(ADM_NOCATS,
			    SYS_CODE_AND_MSG(SYS_ERR_SWITCH_WRITE),
			    METHOD_NAME, outfile,
				errno, strerror(errno));
			adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
			close(ifd);
			close(ofd);
			unlink(outfile);
			exit(ADM_FAILURE);
		}
	}

	return;
}

/*
 * Close the open files and move the work file over top of the
 * real nsswitch.conf file.
 */

static
void
move_switch_file(char *switch_file,
		 char *template,
		 int tfd,
		 char *work,
		 int wfd)
{
	close(tfd);
	close(wfd);
	if (rename(work, switch_file) == -1) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_WORK_RENAME),
		    METHOD_NAME, switch_file, work,
			errno, strerror(errno));
		adm_err_cleanup(ADM_NOCATS, ADM_FAILDIRTY);
		unlink(work);
		exit(ADM_FAILURE);
	}

	return;
}

main()
{
	Adm_arg *argp;
	char switch_file[MAXPATHLEN+1];
	char work_file[MAXPATHLEN+1];
	char *template;
	int tfd;
	int wfd;
	int status;

	adm_init();	/* give framework a hook */

	/*
	 * Determine the template nsswitch.conf file to use.
	 */
	if ((adm_args_geti(SYS_NAMESERVICE_PAR, ADM_STRING,
			  &argp) != ADM_SUCCESS) ||
	    (argp->valuep == NULL)) {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_REQ_PAR),
		    METHOD_NAME, SYS_NAMESERVICE_PAR);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}
	if (strcmp(argp->valuep, SYS_VAL_NS_NIS_PLUS) == 0) {
		template = TEMPLATE_NIS_PLUS;
	} else if (strcmp(argp->valuep, SYS_VAL_NS_NIS) == 0) {
		template = TEMPLATE_NIS;
	} else if (strcmp(argp->valuep, SYS_VAL_NS_UFS) == 0) {
		template = TEMPLATE_FILES;
	} else {
		adm_err_setf(ADM_NOCATS,
		    SYS_CODE_AND_MSG(SYS_ERR_BAD_NAMESERVICE),
		    METHOD_NAME,
			    argp->valuep);
		adm_err_cleanup(ADM_NOCATS, ADM_FAILCLEAN);
		exit(ADM_FAILURE);
	}

	/*
	 * Set up the real files to work with.
	 */

	strcpy(switch_file, NSSWITCH);
	trav_switch_files(switch_file, work_file);
	open_switch_files(switch_file, template, &tfd, work_file, &wfd);

	/*
	 * Create the new nsswitch.conf file.
	 */

	copy_file(template, tfd, work_file, wfd);
	move_switch_file(switch_file, template, tfd, work_file, wfd);
	sync();
	sync();

	exit(ADM_SUCCESS);
}
