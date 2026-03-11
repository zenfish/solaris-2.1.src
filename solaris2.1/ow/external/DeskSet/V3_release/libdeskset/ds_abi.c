#ifndef lint
static  char sccsid[] = "@(#)ds_abi.c 1.1 90/02/02 Copyr 1987 Sun Micro";
#endif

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
	sbuf = seln_ask(&holder, SELN_REQ_CONTENTS_ASCII, 0, 0);
	strcpy(buf, sbuf->data+sizeof(Seln_attribute));

	Load_proc(buf);

	return(NOTIFY_DONE);
}


fv_init(frame, win, fn)		/* Register with File Manager */
	Frame frame;
	char *win;
	ROUTINE fn;		/* Call back procedure */
{
	int fd;
	char *b_p;
	char buf[20];
	void read_request();
	struct stat fstatus;

	/* Remember passed parameters */

	Load_proc = fn;
	strcpy(Win, win);
	App_frame = frame;


	/* Find out fileview's process and window ids */

	if ((fd = open("/tmp/.fv_dev", O_RDONLY)) != -1)
	{
		read(fd, buf, 20);
		close(fd);

		/* Process id */

		Fv_pid = atoi(buf);
		b_p=buf;
		while (*b_p >= '0' && *b_p <= '9')
			b_p++;


		/* Watch for 'Load file' signals from fileview */

		notify_set_signal_func(frame, catch_signal, SIGUSR1, NOTIFY_SYNC);
		/* Send fileview my process id and window id */

		if ((fd = open("/tmp/.fv_in", O_WRONLY|O_CREAT|O_TRUNC, 00644)) != -1)
		{
#ifdef SV1
			Win_id = (int)window_get(win, WIN_DEVICE_NUMBER);
#else
			Win_id = 1;
#endif
			sprintf(buf, "%d %d", getpid(), Win_id);
			write(fd, buf, strlen(buf));
			close(fd);
		}
		else
			fprintf(stderr, "Couldn't open /tmp/.fv_in: %d", errno);

		if (kill(Fv_pid, SIGUSR1) == -1)
			return(-1);

		/* Save file's time stamp */

		if (fstat(fd, &fstatus) == 0)
			Time_stamp = fstatus.st_mtime;
		return(0);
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
		if (fv_init(App_frame, Win, Load_proc) == -1)
			return(-1);

	/* This should use selection service... */

	if ((fd = open("/tmp/.fv_in", O_WRONLY|O_CREAT|O_TRUNC, 00644)) != -1)
	{
		sprintf(buf, "%d%s", Win_id, path);
		write(fd, buf, strlen(buf));
		close(fd);
	}
	if (kill(Fv_pid, SIGUSR2) == -1)
		return(-1);

	return(0);
}
