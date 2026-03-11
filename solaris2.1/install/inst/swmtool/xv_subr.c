/*
 * Copyright (c) 1992 SunSoft, Inc.  All Rights Reserved
 */

#ident  "@(#)xv_subr.c 1.6 92/08/10"

#include "ui.h"
#include "events.h"
#include <xview/notice.h>
#include <xview/termsw.h>
#include <xview/ttysw.h>
#include "swmtool.h"
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/termios.h>
#ifdef __STDC__
#include <stdarg.h>
#else
#include <varargs.h>
#endif

u_long	Basescreen;
u_long	Loadscreen;
u_long	Adminscreen;
u_long	Hostscreen;
u_long	Termscreen;

int	use_color;

Display	*display;

static	pid_t	tty_is_active;
static	pid_t	mypid;

#ifdef __STDC__
static Notify_value end_cmd(Notify_client, int, int *, struct rusage *);
#else
static Notify_value end_cmd();
#endif

/*
 * msg() -- should write a line of output to where?
 *	command window, popup, or what?
 *	XXX needs work
 */
#ifdef __STDC__
void
msg(Xv_opaque owner, int new, char *fmt, ...)
{
	va_list ap;
	char	buf[BUFSIZ];

	va_start(ap, fmt);
#else
void
msg(va_alist)
	va_dcl
{
	va_list ap;
	Xv_opaque owner;
	int	new;
	char	*fmt;
	char	buf[BUFSIZ];

	va_start(ap);
	owner = va_arg(ap, Xv_opaque);
	new = va_arg(ap, int);
	fmt = va_arg(ap, char *);
#endif
	if (fmt != (char *)0)
		(void) vsprintf(buf, fmt, ap);
	else
		buf[0] = '\0';
	va_end(ap);

	if (owner == (Xv_opaque)0 || xv_get(owner, XV_SHOW) == FALSE)
		owner = Basescreen;

	if (tty_is_active && owner == Termscreen) {
		/*
		 * XXX  Xview bug workaround
		 *
		 * Hack to work around bug in ttysw_output
		 * A single newline doesn't get expanded to
		 * cr-lf, so expand it ourselves.
		 */
		if (strcmp(buf, "\n") == 0)
			(void) strcpy(buf, " \n");
		/*
		 * Send to tty window
		 */
		ttysw_output((Tty)Base_CmdWin->Term, buf, strlen(buf));
	} else if (new) {
		/*
		 * Initialize owner's footer
		 */
		xv_set(owner, FRAME_LEFT_FOOTER, buf, 0);
	} else {
		/*
		 * Add to owner's footer
		 */
		char *footer = (char *)xv_get(owner, FRAME_LEFT_FOOTER);
		int	flen = footer ? strlen(footer) : 0;

		(void) memmove((void *)(buf + flen), (void *)buf,
			strlen(buf) + 1);
		(void) memcpy((void *)buf, (void *)footer, flen);
		xv_set(owner, FRAME_LEFT_FOOTER, buf, 0);
	}
}

static int waitmods;
static u_long who;

void
begin_wait(owner, text1, text2)
	Xv_opaque owner;
	char    *text1, *text2;
{
	if (owner == 0 || xv_get(owner, XV_SHOW) == FALSE)
		owner = Basescreen;
	xv_set(owner, FRAME_LEFT_FOOTER, text1, 0);
	xv_set(owner, FRAME_RIGHT_FOOTER, text2, 0);

	who = owner;

	xv_set(Basescreen, FRAME_BUSY, TRUE, 0);

	xfree(text1);
	xfree(text2);

	waitmods = 0;
}
 
void
#ifdef __STDC__
end_wait(void)
#else
end_wait()
#endif
{
	xv_set(who, FRAME_LEFT_FOOTER, "", 0);
	xv_set(who, FRAME_RIGHT_FOOTER, "", 0);
	xv_set(Basescreen, FRAME_BUSY, FALSE, 0);
}
 
void
#ifdef __STDC__
incr_wait(void)
#else
incr_wait()
#endif
{
	char	buf[256];

	(void) sprintf(buf, gettext("%d modules"), ++waitmods);
	xv_set(who, FRAME_RIGHT_FOOTER, buf, 0);
}

int
#ifdef __STDC__
tty_busy(void)
#else
tty_busy()
#endif
{
	if (tty_is_active) {
		asktoproceed(Termscreen, gettext(
			"You must wait for the currently-\n\
running program to exit before\nyou can execute another."));
		return (-1);
	}

	tty_is_active = mypid;

	xv_set(Base_CmdWin->CmdWin, XV_SHOW, TRUE, NULL);
	xv_set(Base_CmdWin->CmdWin, FRAME_CMD_PUSHPIN_IN, TRUE, NULL);
	xv_set(Base_BaseWin->BaseDoit, PANEL_INACTIVE, TRUE, NULL);

	return (0);
}

void
#ifdef __STDC__
tty_free(void)
#else
tty_free()
#endif
{
	Function	mode = get_mode();
	struct sigaction vec;

	tty_is_active = 0;

	vec.sa_handler = SIG_IGN;
	vec.sa_flags = 0;
	sigemptyset(&vec.sa_mask);
	sigaction(SIGWINCH, &vec, (struct sigaction *) 0);

	if ((mode == INSTALL && notinstalled) ||
	    (mode == REMOVE && notremoved))
		xv_set(Base_BaseWin->BaseDoit, PANEL_INACTIVE, FALSE, NULL);
	else
		xv_set(Base_BaseWin->BaseDoit, PANEL_INACTIVE, TRUE, NULL);
}

/*
 * die() - print an informative message, then exit
 */
/* VARARGS1 */
void
#ifdef __STDC__
die(char *format, ...)
{
	va_list	args;

	va_start(args, format);
#else
die(va_alist)
	va_dcl
{
	va_list	args;
	char	*format;

	va_start(args);
	/*LINTED [alignment ok]*/
	format = va_arg(args, char *);
#endif
	(void) fprintf(stderr, "%s:  ", progname);
	(void) vfprintf(stderr, format, args);
	va_end(args);
	xv_destroy(Base_BaseWin->BaseWin);
	exit(-1);
}

Notify_value
cleanup(client, status)
	Notify_client	client;
	Destroy_status	status;
{
	char	*spooldir = get_spooldir();

	if (status == DESTROY_CLEANUP) {
		(void) rumount_fs(spooldir);
		(void) unshare_fs(spooldir);
		unload_media(CDROM, (char *)0, (char *)0,
			(char *)0, (char *)0, eject_on_exit);
	}
	return (notify_next_destroy_func(client, status));
}

static void
tty_done_proc(Frame frame)
{
	if (xv_get(Basescreen, FRAME_BUSY) == FALSE)
		xv_set(frame, XV_SHOW, FALSE, NULL);
	else
		asktoproceed(Termscreen, gettext(
		    "You cannot dismiss the command I/O window\n\
while you are installing or removing software."));
}

void
#ifdef __STDC__
setup(void)
#else
setup()
#endif
{
	Xv_opaque	base = Base_BaseWin->BaseWin;

	Basescreen = base;
	Loadscreen = FileMenu_LoadWin->LoadWin;
	Adminscreen = BaseMenu_SaveWin->SaveWin;
	Hostscreen = Host_HostWin->HostWin;
	Termscreen = Base_CmdWin->CmdWin;

	display = (Display *)xv_get(base, XV_DISPLAY);
	use_color = ((int) xv_get(base, WIN_DEPTH) > 1) ? 1 : 0;
	mypid = getpid();

	InitModules((caddr_t)Base_BaseWin, base);
	InitLevels((caddr_t)Base_BaseWin, base);

	xv_set(Base_CmdWin->Term,
		WIN_ROWS,	24,
		WIN_COLUMNS,	80,
		NULL);
	xv_set(Base_CmdWin->CmdWin,
		FRAME_DONE_PROC,	tty_done_proc,
		NULL);
	window_fit(Base_CmdWin->CmdWin);

	xv_set(base, XV_SHOW, TRUE, NULL);
	XSync(display, FALSE);
}

/*
 * Called after each fork() to establish the
 * tty window as the new process' controlling
 * terminal.
 */
void
setup_term(interactive)
	int	interactive;
{
	int     fd, pty;
	char    *ptyname, *ptsname();
	struct sigaction vec, ovec;

	vec.sa_handler = SIG_DFL;
	sigemptyset(&vec.sa_mask);
	vec.sa_flags = 0;
	sigaction(SIGWINCH, &vec, (struct sigaction *) 0);

	if (interactive) {
		/*
		 * Become controlling process for the tty
		 * window:  setsid(), and reopen tty.
		 */
		(void) setsid();

		vec.sa_handler = SIG_IGN;
		sigemptyset(&vec.sa_mask);
		vec.sa_flags = 0;
		sigaction(SIGTTOU, &vec, &ovec);

		pty = (int)xv_get(Base_CmdWin->Term, TTY_PTY_FD);
		ptyname = ptsname(pty);
		if (ptyname) {
			fd = open(ptsname(pty), O_RDWR);
			if (fd < 0)
				return;
		}
		(void) close(pty);
		sigaction(SIGTTOU, &ovec, (struct sigaction *) 0);
	}

	/*
	 * restore various signals to their defaults
	 */
	signal(SIGINT, SIG_DFL);
	signal(SIGQUIT, SIG_DFL);
	signal(SIGTERM, SIG_DFL);
}

#ifdef __STDC__
void
asktoproceed(Xv_opaque owner, char *fmt, ...)
{
	va_list		ap;
	char		buf[BUFSIZ];
	Xv_notice	notice;

	va_start(ap, fmt);
#else
void
asktoproceed(va_alist)
	va_dcl
{
	va_list		ap;
	Xv_opaque	owner;
	char		*fmt;
	char		buf[BUFSIZ];
	Xv_notice	notice;

	va_start(ap);
	owner = va_arg(ap, Xv_opaque);
	fmt = va_arg(ap, char *);
#endif

	if (fmt != (char *)0)
		(void) vsprintf(buf, fmt, ap);
	va_end(ap);

	if (owner == (Xv_opaque)0 || xv_get(owner, XV_SHOW) == FALSE)
		owner = Base_BaseWin->BaseWin;

	notice = xv_create(owner, NOTICE,
		NOTICE_MESSAGE_STRING,      buf,
		NOTICE_BUTTON_YES,          gettext("Dismiss Notice"),
		XV_SHOW,                    TRUE,
		NULL);
 
        xv_destroy_safe(notice);
}

#ifdef __STDC__
int
confirm(Xv_opaque owner, char *yes, char *no, char *fmt, ...)
{
	va_list		ap;
	char		buf[BUFSIZ];
	Xv_notice	notice;
	int		status;

	va_start(ap, fmt);
#else
void
confirm(va_alist)
	va_dcl
{
	va_list		ap;
	Xv_opaque	owner;
	char		*yes;
	char		*no;
	char		*fmt;
	char		buf[BUFSIZ];
	Xv_notice	notice;
	int		status;

	va_start(ap);
	yes = va_arg(ap, char *);
	no = va_arg(ap, char *);
	fmt = va_arg(ap, char *);
#endif

	if (fmt != (char *)0)
		(void) vsprintf(buf, fmt, ap);
	va_end(ap);

	if (owner == (Xv_opaque)0 || xv_get(owner, XV_SHOW) == FALSE)
		owner = Base_BaseWin->BaseWin;

	notice = xv_create(owner, NOTICE,
		NOTICE_MESSAGE_STRING,	buf,
		NOTICE_BUTTON_YES,	yes,
		NOTICE_BUTTON_NO,	no,
		NOTICE_STATUS,		&status,
		XV_SHOW,		TRUE,
		NULL);
 
        xv_destroy_safe(notice);

	xfree(yes);
	xfree(no);
	xfree(fmt);

	if (status == NOTICE_YES)
		return (1);
	return (0);
}

void
#ifdef __STDC__
ask_for_mode(void)
#else
ask_for_mode()
#endif
{
	Panel		panel = Base_BaseWin->BaseCtrl;
	Xv_notice	notice;
	int		status;

	show_notice = 0;

	notice = xv_create(panel, NOTICE,
	    NOTICE_MESSAGE_STRING,	gettext(
"You can use this program to either install or\n\
remove software.  What would you like to do?"),
	    NOTICE_BUTTON_YES,  gettext("Install Software..."),
	    NOTICE_BUTTON_NO,   gettext("Remove Software..."),
	    NOTICE_STATUS,      &status,
	    XV_SHOW,	    TRUE,
	    NULL);

	switch (status) {
	case	NOTICE_YES:	/* Install Software */
		set_mode(INSTALL);
		xv_set(FileMenu_LoadWin->LoadWin, XV_SHOW, TRUE, NULL);
		xv_set(Base_BaseWin->BaseMode, PANEL_VALUE, 0, NULL);
		break;
	case	NOTICE_NO:	/* Remove Software */
		set_mode(REMOVE);
		xv_set(Base_BaseWin->BaseMode, PANEL_VALUE, 1, NULL);
		break;
	}
	xv_destroy_safe(notice);
}

/*
 * Prompt user to insert a CD-ROM.  We can specify
 * nothing about the volume, a specific volume, or
 * a volume containing specified pieces of software.
 */
int
ask_for_mount(host, device, volume, contents)
	char	*host;
	char	*device;
	char	*volume;
	char	*contents;
{
	char		prompt[1024];
	Xv_opaque	owner;
	int		fakedlabel = 0;
	u_long		size, time;

	if (volume != (char *)0 && sscanf(volume, "%lu:%lu", &size, &time) == 2)
		fakedlabel = 1;

	if (volume != (char *)0 && volume[0] != '\0' && !fakedlabel) {
		(void) sprintf(prompt, gettext(
		    "Place the disk with label:\n            `%s'\n\
        in a disk caddy and insert the caddy in the CD-ROM drive\n\
        `%s' on host `%s'."),
			volume, device, host);
	} else if (contents != (char *)0 && contents[0] != '\0') {
		(void) sprintf(prompt, gettext(
	    "Place the disk containing `%s'\n\
        in a disk caddy and insert the caddy in the CD-ROM drive\n\
        `%s' on host `%s'."),
			contents, device, host);
	} else {
		(void) sprintf(prompt, gettext(
	    "Place the disk containing the software you wish to install\n\
        in a disk caddy and insert the caddy in the CD-ROM drive\n\
        `%s' on host `%s'."),
			device, host);
	}

	if (xv_get(FileMenu_LoadWin->LoadWin, XV_SHOW) == TRUE)
		owner = FileMenu_LoadWin->LoadWin;
	else
		owner = Base_BaseWin->BaseWin;

	return (confirm(owner,
		xstrdup(gettext("Mount")),
		xstrdup(gettext("Cancel")),
		xstrdup(prompt)));
}

/*ARGSUSED*/
char *
getfilename(val)
	char	*val;
{
	static char filename[MAXPATHLEN];
	char	*fn;

	fn = (char *)xv_get(BaseMenu_SaveWin->SaveText, PANEL_VALUE);
	(void) strcpy(filename, fn);

#ifdef DEMO
	{
		char	*cp;

		cp = strrchr(filename, '/');
		if (cp++ == (char *)0)
			cp = filename;
		if (getuid() && strcmp(cp, ".swmrc")) {
			asktoproceed(Adminscreen, gettext(
	"Sorry, for this demo version you are only allowed to create\n\
configuration files named \".swmrc\" when you run the program as\n\
a non super-user.\n"));
			filename[0] = '\0';
		}
	}
#endif

	return (filename);
}

/*
 * This is sort of like popen/pclose/system, except that it
 * establishes a true bi-directional link between the calling
 * and executed programs.  It returns the exit status of the
 * called program.
 */
int
run_cmd(cmd, call_on_exit, free_tty_on_exit)
	char	*cmd;
	Notify_value (*call_on_exit)();
	int	free_tty_on_exit;
{
	Xv_termsw *term = (Xv_termsw *)Base_CmdWin->Term;
	char	*argv[100], *start, *end, **av;
	char	argbuf[BUFSIZ];
	pid_t	pid;
	int	s;

	start = cmd;
	av = argv;
	while (*start) {
		while (*start && isspace(*start))
			start++;
		end = start;
		if (*end == '"') {
			end++;
			while (*end && *end != '"')
				end++;
			if (*end == '"')
				end++;
		} else
			while (*end && !isspace(*end))
				end++;
		(void) strncpy(argbuf, start, end - start);
		argbuf[end - start] = '\0';
		*av++ = xstrdup(argbuf);
		start = end;
	}
	*av = 0;
	s = xv_set(Base_CmdWin->Term,
		TTY_ARGV,	argv,
		NULL);
	pid = (pid_t)xv_get(Base_CmdWin->Term, TTY_PID);

	if (call_on_exit == 0)
		call_on_exit = end_cmd;

	/*
	 * XXX  There is a race condition in Xview -- if the process
	 * exits before notify_interpose_func can do a kill(0) on
	 * it, the notifier routine is never registered and thus
	 * is never called.  This essentially causes us to hang.
	 * We defend against this by reaping the process and calling
	 * the notifier routine ourselves.
	 */
	if (notify_interpose_wait3_func(
	    term->private_tty, call_on_exit, pid) == NOTIFY_SRCH) {
		s = 0;
		(void) waitpid(pid, &s, WNOHANG);
		/*
		 * XXX reset the tty's idea of current
		 * pid, essentially telling it the process
		 * has exited.  This normally occurs in
		 * the tty's notify_wait3 function.
		 */
		xv_set(Base_CmdWin->Term, TTY_ARGV, TTY_ARGV_DO_NOT_FORK, NULL);
		call_on_exit(term->private_tty, (pid_t)-1, &s, 0);
	}

	if (free_tty_on_exit)
		tty_is_active = pid;

	return (0);
}

/*ARGSUSED*/
Notify_value
end_cmd(client, childpid, statusp, rusage)
	Notify_client client;
	int	childpid;	/* last child to exit */
	int	*statusp;	/* status of last child to exit */
	struct rusage *rusage;	/* not used */
{
	if (childpid > 0)
		notify_next_wait3_func(client, childpid, statusp, rusage);

	if (childpid == tty_is_active)
		tty_free();

	return (NOTIFY_DONE);
}

void
ui_set_mode(newmode)
	Function	newmode;
{
	static Media *lastmedia;

	switch (newmode) {
	case INSTALL:
		set_media(lastmedia);
		xv_set(Base_BaseWin->BaseDoit,
			PANEL_LABEL_STRING, gettext("Begin Installation..."),
			NULL);
		xv_set(Base_BaseWin->BaseMode, PANEL_VALUE, 0, NULL);
		if (lastmedia)
			SetLevel(lastmedia->med_dir, (Module *)0);
		else
			ClearLevels();
		break;
	case REMOVE:
		lastmedia = get_media();
		xv_set(Base_BaseWin->BaseDoit,
			PANEL_LABEL_STRING, gettext("Begin Removal..."),
			NULL);
		xv_set(Base_BaseWin->BaseMode, PANEL_VALUE, 1, NULL);
        	(void) load_media(INSTALLED, thishost,
			(char *)0, (char *)0, (char *)0);
		SetLevel(gettext("Installed"), (Module *)0);
		break;
	case DEFINE:
	default:
		die(gettext("PANIC:  Undefined function to set_mode:  %d\n"),
			newmode);
	}
	ResetModules();
	DisplayModules();
}

void *
icon_load_x11bm(path, errstr)
	char	*path;
	char	*errstr;
{
	Server_image	simage;

	simage = (Server_image) xv_create(NULL, SERVER_IMAGE,
	    SERVER_IMAGE_BITMAP_FILE,	path,
	    NULL);

	if (simage == (Server_image)0 && errstr)
		(void) fprintf(stderr, "icon_load_x11bm:  %s:  %s\n",
			path, errstr);
	return ((void *)simage);
}

int
server_image_xid(image, height, width)  /* Create server image from bitmap */
	u_short	*image;
	int	height;
	int	width;
{
	Server_image si;

	si = (Server_image)xv_create(0, SERVER_IMAGE,
		XV_WIDTH, width,
		XV_HEIGHT, height,
		SERVER_IMAGE_BITS, image,
		0);

	if (si == (Server_image)0)
		die(gettext("Internal Error:  can't create server image"));

	return((int)xv_get(si, XV_XID));
}

Notify_value
DispatchInternalEvent(win, event, arg, type)
	Xv_window win;
	Event *event;
	Notify_arg arg;
	Notify_event_type type;
{
	Client_event *client_event = (Client_event *)event;

	switch (client_event->ce_type) {
	case CLIENT_START_MEDIA:
		return (start_media_event(
			win, (Notify_event)event, arg, type));
	case CLIENT_START_MODULE:
		return (start_module_event(
			win, (Notify_event)event, arg, type));
	case CLIENT_COMPLETE_MODULE:
		return (complete_module_event(
			win, (Notify_event)event, arg, type));
	case CLIENT_START_HOST:
		return (start_host_event(
			win, (Notify_event)event, arg, type));
	case CLIENT_START_SHARE:
		return (start_share_event(
			win, (Notify_event)event, arg, type));
	case CLIENT_START_RMOUNT:
		return (start_rmount_event(
			win, (Notify_event)event, arg, type));
	case CLIENT_START_ADMIN:
		return (start_admin_event(
			win, (Notify_event)event, arg, type));
	case CLIENT_RESET:
		return (reset_event(
			win, (Notify_event)event, arg, type));
	default:
		return (NOTIFY_IGNORED);
	}
	/* NOTREACHED */
}

MediaType
LoadTypeToMediaType(load_type)
	int	load_type;
{
	MediaType type;

	switch (load_type) {
	case 0:
		type = CDROM;
		break;
	case 1:
		type = MOUNTED_FS;
		break;
	default:
		type = ANYTYPE;
		break;
	}
	return (type);
}

/*
 * Many pieces of the toolkit produce extraneous (and
 * sometimes completely bogus) error messages.  Only
 * display output of perror if we're running with non-
 * fatal error messages on (verbose).  This is gross
 * but is the only way to suppress the damn things.
 */
void
#ifdef __STDC__
perror(const char *string)
#else
perror(string)
	char	*string;
#endif
{
	if (verbose) {
		int	saverr = errno;		/* just in case */

		if (string && *string)
			(void) fprintf(stderr, "%s: %s\n",
				string, strerror(errno));
		else
			(void) fprintf(stderr, "%s\n", strerror(errno));
		errno = saverr;
	}
}

int
error_proc(object, avlist)
	Xv_object object;
	Attr_attribute *avlist;
{
	Attr_attribute	*attrs;
	Error_severity severity = ERROR_RECOVERABLE;

	for (attrs = avlist; *attrs; attrs = attr_next(attrs)) {
		switch ((int)attrs[0]) {
		case ERROR_SEVERITY:
			severity = attrs[1];
			break;
		default:
			break;
		}
	}

	if (severity == ERROR_NON_RECOVERABLE || verbose)
        	(void) fprintf(stderr, "%s\n", xv_error_format(object, avlist));
	if (severity == ERROR_NON_RECOVERABLE) {
		if (Base_BaseWin != (Xv_opaque)0)
			xv_destroy(Base_BaseWin->BaseWin);
		exit(1);
	}
        return (XV_OK);
}
