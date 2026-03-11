#ifndef lint
static char sccsid[]="@(#)fm.abi.c	4.1 8/13/91 Copyright 1987-1990 Sun Microsystem, Inc.";
#endif

/*
 *  Copyright (c) 1987-1990 Sun Microsystems, Inc.
 *  All Rights Reserved.
 *
 *  Sun considers its source code as an unpublished, proprietary
 *  trade secret, and it is available only under strict license
 *  provisions.  This copyright notice is placed here only to protect
 *  Sun in the event the source is deemed a published work.  Dissassembly,
 *  decompilation, or other means of reducing the object code to human
 *  readable form is prohibited by the license agreement under which
 *  this code is provided to the user or company in possession of this
 *  copy.
 *
 *  RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by the
 *  Government is subject to restrictions as set forth in subparagraph
 *  (c)(1)(ii) of the Rights in Technical Data and Computer Software
 *  clause at DFARS 52.227-7013 and in similar clauses in the FAR and
 *  NASA FAR Supplement.
 */ 

#include <stdio.h>
#include <ctype.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#ifdef SV1
#include <suntool/sunview.h>
#include <suntool/seln.h>
#else
#include <xview/xview.h>
#include <xview/seln.h>
#endif

static int Fv_pid;		/* File manager's process id */
static int Win_id;		/* Application window number */
static long Time_stamp;		/* File manager file's create time */
static char Win[8];		/* Application window string */
static Frame App_frame;		/* Application's frame */
typedef int (*ROUTINE)();
static ROUTINE Load_proc;	/* Application's load file routine */
extern int errno;

static Notify_value
catch_signal()			/* Catch requests to load files */
{
	char buf[2046];
	Seln_holder holder;
	Seln_request *sbuf;

	/* Fileview places filename on shelf */ 

	holder = seln_inquire(SELN_SHELF);
	if (holder.state == SELN_NONE)
		(void) fprintf(stderr, "No selection\n");
	else
	{
		sbuf = seln_ask(&holder, SELN_REQ_CONTENTS_ASCII, 0, 0);
		(void)strcpy(buf, sbuf->data+sizeof(Seln_attribute));
		Load_proc(buf);
	}

	return(NOTIFY_DONE);
}


fv_init(frame, win, fn)		/* Register with File Manager */
	Frame frame;
	char *win;
	ROUTINE fn;		/* Call back procedure */
{
	int fd;
	char buf[10];
	/* Remember passed parameters */

	Load_proc = fn;
	App_frame = frame;


	/* Write out pid */
	if (open_fileview() != -1)
	if ((fd = open("/tmp/.fv_in", O_CREAT|O_WRONLY|O_TRUNC)) != -1)
	{
		(void)sprintf(buf, "%d", getpid());
		(void)write(fd, buf, strlen(buf));
		(void)fchmod(fd, 00666);
		close(fd);
		if (kill(Fv_pid, SIGUSR1) == -1)
			return(-1);

		/* Watch for 'Load file' signals from fileview */

		notify_set_signal_func(frame, catch_signal, SIGIO, NOTIFY_SYNC);
	}
	else
		return(-1);
}


fv_browse(path, filter)		/* Browse File Manager */
	char *path;
	char *filter;
{
	int fd;
	char buf[1024];
	struct stat fstatus;

	/* Check that the file manager is running and hasn't been
	 * restarted since we registered.  If so, then reregister.
	 */

	if (stat("/tmp/.fv_dev", &fstatus) == -1)
		return(-1);
	if (fstatus.st_mtime > Time_stamp)
		if (open_fileview() == -1)
			return(-1);

	/* Send my win id & path. This should use selection service... */

	if ((fd = open("/tmp/.fv_in", O_WRONLY|O_CREAT|O_TRUNC, 00644)) != -1)
	{
		(void)sprintf(buf, "%d%s", Win_id, path);
		(void)write(fd, buf, strlen(buf));
		(void)close(fd);
	}
	if (kill(Fv_pid, SIGUSR2) == -1)
		return(-1);

	return(0);
}


static
open_fileview()	/* Register with File Manager */
{
	int fd;
	char buf[20];
	void read_request();
	struct stat fstatus;


	/* Find out fileview's process id */

	if ((fd = open("/tmp/.fv_dev", O_RDONLY)) != -1)
	{
		read(fd, buf, 20);
		(void)close(fd);

		/* Process id */

		Fv_pid = atoi(buf);

		/* Save file's time stamp */

		if (fstat(fd, &fstatus) == 0)
			Time_stamp = fstatus.st_mtime;
		return(0);
	}
	else
		return(-1);
}
