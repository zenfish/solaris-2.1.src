#ident "@(#)osi_muxio.c	1.45 92/03/25 LIBSUNOSI SMI"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */



#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>

#include <sys/types.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/file.h>
#include <sys/un.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <netdb.h>
#include <sgtty.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/time.h>
#include <sys/resource.h>
#include <sys/signal.h>
#include <sys/wait.h>
#include <values.h>
#include <ctype.h>
#include <sys/mman.h>			/* pick up _MAP_NEW to test for 4.0 */
#include <sys/filio.h>
#ifdef SYSV
#include <dirent.h>
#include <string.h>

#include <sys/fbio.h>
#include <sys/kbd.h>
#include <sys/kbio.h>

#include <unistd.h>
#include <sys/filio.h>
#include <stropts.h>
#else /* SYSV */
#include <sys/dir.h>
#include <strings.h>
#include <vfork.h>

#include <sun/fbio.h>
#include <sundev/kbd.h>
#include <sundev/kbio.h>
#endif /* SYSV */

#ifdef DNETCONN
#include <X11/dni.h>
#endif

#ifdef DNETSVR4
#include <X11/dni8.h>
#include <dlfcn.h>
struct hostent *(*dnet_gethostbyname)();
struct hostent *(*dnet_gethostbyaddr)();
char *(*dnet_ntoa)();
int (*dnet_gethostname)();
#endif

#include <npsiSun/sunosi.h>

/* Needed to pick up the SCR_EXTERN_CURSORset macro */
#include <graphics/shapes.h>
#include <cscript/cscript.h>

#include <cscript/cs_cmapst.h>

#include <nucleus/time.h>
int       doTimeCorrection; 	/* Adjust device events for sysclock setbacks */
TimeStamp timeCorrection;
int	max_error = 5;		/* PFA */

 
#ifdef  OVERSCAN
#include <nucleus/overscan.h>
#endif  OVERSCAN

extern int  news_pid;		/* process id of NeWS server */
extern char	my_hostname[40];
static char	last_hostname[40];
static struct in_addr   last_addr;
extern struct	hostent *hlist_pntr;
extern struct hosts_entry hosts_cache[MAX_ENTRIES];
int host_cache_next = 0;

int errno;
extern int interrupt_driven_cursor;
extern short  in_event_handling;

/*
 * Data and macros dealing with selectable files.
 */

int    selectable_files = 0;	/* Count of r/w selectables */
int    selectable_width = 0;	/* Width of r/w selectables */
fd_set selectable_readfd_set;
fd_set selectable_writefd_set;
fd_set selectable_exceptfd_set;

int maximum_fd;			/* 1 + the highest interesting fd */

union genericaddr {
    struct sockaddr     generic;
    struct sockaddr_in  internet;
    struct sockaddr_un  nuxi;
};

extern void osi_lockdevice();
extern int  input_for_screen();
extern void sun_close_kbd_fd();
extern void sv_ringBell();
extern char *getenv(), *strchr(), *strrchr();
void   sun_sigalrm();

#define SIG_ENTER()				\
{						\
    int errno_tmp = errno;

#define SIG_EXIT()				\
    errno = errno_tmp;				\
}


/*
 * Add a selectable file to the mask of selectable files.
 */

void /* REMIND: static add_selectable_filebit */
add_selectable_filebit(fd, fdset)
    register int fd;
    register fd_set *fdset;
{
    if (fd >= 0 && FD_ISSET(fd, fdset) == 0) {
	++selectable_files;
	FD_SET(fd, fdset);
        if (fd >= selectable_width)
            selectable_width = fd + 1;
    }
    assert(selectable_files >= 0);
}


/*
 * Remove a selectable file from the mask of selectable files.
 */

void /* REMIND: static remove_selectable_filebit */
remove_selectable_filebit(fd, fdset)
    register int fd;
    register fd_set *fdset;
{
    if (fd >= 0 && fd < selectable_width && FD_ISSET(fd, fdset) != 0) {
	--selectable_files;
	FD_CLR(fd, fdset);
    }
    assert(selectable_files >= 0);
}


/*
 * High-level interface to add/remove a selectable fd flag.
 */

void
add_selectable_inputfile(fd)
    register int fd;
{
    add_selectable_filebit(fd, &selectable_readfd_set);
}


void
remove_selectable_inputfile(fd)
    register int fd;
{
    remove_selectable_filebit(fd, &selectable_readfd_set);
}


void
add_selectable_outputfile(fd)
    register int fd;
{
    add_selectable_filebit(fd, &selectable_writefd_set);
}


void
remove_selectable_outputfile(fd)
    register int fd;
{
    remove_selectable_filebit(fd, &selectable_writefd_set);
}


void
add_selectable_exceptfile(fd)
    register int fd;
{
    add_selectable_filebit(fd, &selectable_exceptfd_set);
}


void
remove_selectable_exceptfile(fd)
    register int fd;
{
    remove_selectable_filebit(fd, &selectable_exceptfd_set);
}


/*
 * This routine interferrs with load in dload.c.  Load currently blocks
 * SIGCHLD this interaction may need to be fixed someday.
 */
/* ARGSUSED */
void
reaper(sig)
    int             sig;
{
#ifdef SYSV
    int stat_loc;
    pid_t pid;
#else
    union wait  status;
    register int pid;
#endif
 
    SIG_ENTER();
#ifdef SYSV
    while ((pid = waitpid(-1, &stat_loc, WNOHANG)) > 0)
        if (verbose)
            osi_server_message(MESSAGE_INFO, "Reaped %d, rv=0%o\n", pid, stat_loc);
#else
    while ((pid = wait3(&status, WNOHANG, (struct rusage *)0)) > 0)
        if (verbose)
            osi_server_message(MESSAGE_INFO, "Reaped %d, rv=0%o\n", pid, status.w_retcode);
#endif
#ifdef SYSV
    signal(SIGCHLD, reaper);
#endif
    SIG_EXIT();
}

#ifdef SYSV
void
sun_sigpoll(sig)
    int sig;
{
    extern int      io_ready;
 
    io_ready = 1;
    if (interrupt_driven_cursor && !in_event_handling && input_for_screen()) {
        osi_lockdevice(0);
        EventsHaveSelected(1);
        osi_unlockdevice(0);
        }
}
#else /* SYSV */
/* ARGSUSED */
void
sun_sigio(sig)
    int             sig;
{
    extern int      io_ready;

    SIG_ENTER();

    io_ready = 1;
    if (interrupt_driven_cursor && !in_event_handling && input_for_screen()) {
        osi_lockdevice(0);
	EventsHaveSelected(1);
	osi_unlockdevice(0);
	}

    SIG_EXIT();
}
#endif /* SYSV */

static int
fcntl_OR_flags(fd, new_flags)
    int fd;
    int new_flags;
{
    int flags;

    if (flags = fcntl(fd, F_GETFL, 0) == -1)
	return -1;
    flags |= new_flags;
    if (fcntl(fd, F_SETFL, flags) == -1)
	return -1;
    return 0;
}

void
make_async(fd)
    int             fd;
{
#ifdef SYSV
    fcntl_OR_flags(fd, FASYNC | FNONBLOCK );
    ioctl(fd, I_SETSIG, S_INPUT | S_OUTPUT);
#else
    if (fcntl_OR_flags(fd, FASYNC | FNDELAY))
	osi_server_message(MESSAGE_WARNING, "make_async: %m");
#endif
    /*
     * we want to ignore the errors on this fcntl.  It doesn't make sense
     * to do this to files that exist on the disk, but we do want to do it
     * devices.  And we can't tell the difference between the two...
     */
    fcntl(fd, F_SETOWN, news_pid);
}


osi_bytes_remaining(fd)
    int		fd;
{
    int         retval;
    long        bytes;
    struct stat statbuf;

    /*
     * fd could be associated with a file, pipe, socket or stdin
     * if fd is associated with a regular file
     *     return the number of bytes remaining in the file
     * else
     *     return 0
     */

    bytes = 0;
    if ((retval=fstat(fd, &statbuf)) >= 0) {
        if (S_ISREG(statbuf.st_mode)) {
            if ((retval = lseek(fd, 0, SEEK_CUR)) >= 0) {
                bytes = statbuf.st_size - retval;
            }
        }
    }

    if (retval < 0)
        bytes = -1;

    return(bytes);
}


osi_file_position(fd)
    int		fd;
{
    int         retval;
    long        bytes;
    struct stat statbuf;

    /*
     * fd could be associated with a file, pipe, socket or stdin
     * if fd is associated with a regular file
     *     return the number of bytes remaining in the file
     * else
     *     return 0
     */

    bytes = 0;
    if ((retval=fstat(fd, &statbuf)) >= 0) {
        if (S_ISREG(statbuf.st_mode)) {
            bytes = lseek(fd, 0, SEEK_CUR);
        }
    }

    if (retval < 0)
        bytes = -1;

    return(bytes);
}


static void (*vt_proc)();
static caddr_t vt_data;
static struct itimerval vt_saved_timer;
static struct itimerval rt_saved_timer;


/* ARGSUSED */
void
sun_sigvtalrm(sig)
    int sig;
{
    if (vt_proc != NULL) {
        (*vt_proc)(vt_data);
    }
#ifdef SYSV
    signal(SIGVTALRM, sun_sigvtalrm);
#endif
}


void
set_virtual_timer(proc, data, sec, usec)
    void (*proc)();
    caddr_t data;
    int sec;
    int usec;
{
    struct itimerval new_t;
    register int ret;

    assert(vt_proc == NULL);
    assert(vt_data == NULL);

    vt_proc = proc;
    vt_data = data;

    (void) signal(SIGVTALRM, sun_sigvtalrm);

    new_t.it_value.tv_sec = sec;
    new_t.it_value.tv_usec = usec;
    new_t.it_interval.tv_sec = sec;
    new_t.it_interval.tv_usec = usec;
    ret = setitimer(ITIMER_VIRTUAL, &new_t, NULL);
    assert(ret == 0);
}


void
clr_virtual_timer(proc, data)
    void (*proc)();
    caddr_t data;
{
    struct itimerval new_t;
    register int ret;

    vt_proc = NULL;
    vt_data = NULL;

    (void) signal(SIGVTALRM, SIG_IGN);

    timerclear(&new_t.it_value);
    timerclear(&new_t.it_interval);
    ret = setitimer(ITIMER_VIRTUAL, &new_t, NULL);
    assert(ret == 0);
}


void
disable_virtual_timer()
{
    struct itimerval new_t;
    register int ret;

    (void) signal(SIGVTALRM, SIG_IGN);

    timerclear(&new_t.it_value);
    timerclear(&new_t.it_interval);
    ret = setitimer(ITIMER_VIRTUAL, &new_t, &vt_saved_timer);
    assert(ret == 0);
}


void
enable_virtual_timer()
{
    register int ret;

    (void) signal(SIGVTALRM, sun_sigvtalrm);

    ret = setitimer(ITIMER_VIRTUAL, &vt_saved_timer, NULL);
    assert(ret == 0);
}


static void
disable_device_alarm()
{
    struct itimerval new_t;
    register int ret;

    (void) signal(SIGALRM, SIG_IGN);

    timerclear(&new_t.it_value);
    timerclear(&new_t.it_interval);
    ret = setitimer(ITIMER_REAL, &new_t, NULL);
    assert(ret == 0);
}


static void
enable_device_alarm()
{
    register int ret;
    struct itimerval new_t;

    (void) signal(SIGALRM, sun_sigalrm);

    new_t.it_value.tv_sec = CHECK_DEVICE_TIME;
    new_t.it_value.tv_usec = 0;
    new_t.it_interval.tv_sec = CHECK_DEVICE_TIME;
    new_t.it_interval.tv_usec = 0;

    ret = setitimer(ITIMER_REAL, &new_t, NULL);
    assert(ret == 0);
}


/* ARGSUSED */
void
sun_sigalrm(sig)
  int sig;
{
  extern TimeStamp     ScreenSaverTime;
  TimeStamp   now;
  extern void SaveScreens();

    now = GetCurrentTime();

    /* check core devices */
    if (!osi_statcoredevices(&ScreenSaverTime, &now)) {
	SaveScreens(SCREEN_SAVER_FORCER, 0);
    }

#ifdef SYSV
    signal(SIGALRM, sun_sigalrm);
#endif
}


void
coredevtimer(enable)
  int enable;
{
  static char timeron = 0;
  SCREENINFO *screens;
  extern DisplayInfo displayInfo;
  register int i;

    /* if (enable) and the cursor is in the sv window, then turn on a
     * timer to check the core devices every X seconds... else kill
     * the timer if the timer was on.
     */  

    if (enable) {
	screens = displayInfo.screens;
	for (i = 0; i < displayInfo.numScreens; i++) {
	    if (osprivate(screens[i])->sun_ms_focus)
		return;
        }
	enable_device_alarm();
	timeron = 1;

    } else {
	if (timeron) {
	    disable_device_alarm();
	    timeron = 0;
	}
    }

}


#define READ 0
#define WRITE 1

static void
closepipes(p1, p2)
    register int *p1, *p2;
{
    close(p1[READ]);
    close(p1[WRITE]);
    close(p2[READ]);
    close(p2[WRITE]);
}

void
set_err(err_str)
    char    **err_str;
{
    if (err_str) {
	extern char *sys_errlist[];
	extern int  sys_nerr;

	if (errno > 0 && errno < sys_nerr) {
	    *err_str = sys_errlist[errno];
	} else {
	    *err_str = 0;
	}
    }
}


int
osi_open_pipe(name, tochild, fromchild, err_str)
    char       *name;
    PSFILE    **tochild,
              **fromchild;
    char      **err_str;
{
    int		err = 0;
    int         pid;
    int         rfd[2];		/* read w/r to the child */
    int		wfd[2];		/* write w/r to the child */

    disable_virtual_timer();

    *tochild = *fromchild = 0;
    if (pipe(rfd) < 0 || pipe(wfd) < 0) {
	set_err(err_str);
	closepipes(rfd, wfd);
        enable_virtual_timer();
	return -1;
    }

    if ((pid = vfork()) < 0) {
	set_err(err_str);
	closepipes(rfd, wfd);
        enable_virtual_timer();
	return -1;
    }

    if (pid == 0) {	/* child */
        if (dup2(rfd[READ], 0) < 0 || dup2(wfd[WRITE], 1) < 0) {
	    /*REMIND: shouldn't we set err=-1 here, too? */
	    osi_server_message(MESSAGE_ERROR, "dup2(): %m");
	    osi_server_shutdown(SHUTDOWN_FATAL, "out of file descriptors",
						"osi_muxio.c:osi_open_pipe()");
	}
	closepipes(rfd, wfd);
	execl("/bin/sh", "sh", "-c", name, 0);
	err = -1;		/* couldn't exec /bin/sh */
	/* NOTE:
	**   We rely on the side effects of vfork() to make sure
	**   that our parent sees the new value of err
        */
	_exit(0252);
    }

    enable_virtual_timer();

    if (err == 0) {
	if (close(rfd[READ]) < 0 || close(wfd[WRITE]) < 0)
	    osi_server_message(MESSAGE_ERROR, "close(pipefds): %m");

	make_async(wfd[READ]);
	fcntl(wfd[READ], F_SETFD, 1);
	*fromchild = psio_fdopen(wfd[READ], "r");

	make_async(rfd[WRITE]);
	fcntl(rfd[WRITE], F_SETFD, 1);
	*tochild = psio_fdopen(rfd[WRITE], "w");

	if (*fromchild == 0 || *tochild == 0) {
	    psio_close(*fromchild);
	    psio_close(*tochild);
	    closepipes(rfd, wfd);
	    err = -1;		/* no memory */
	}
    }

    set_err(err_str);
    return err;
}

#define PATHLIMIT       1000

int
osi_open_rasterfile(fn, mode)
    register char *fn;
    register char *mode;
{
    register int fd;
    int         pid;
    int         pipefd[2];
    extern int  errno;
    char *absfn;

    absfn = (char *)ALLOCATE_LOCAL(PATHLIMIT);
    if (absfn == NULL)
        return -2;

    abspath(fn, absfn);

    switch (*mode) {
    case 'r':
        if (!strcmp(absfn + strlen(absfn)-2, ".Z"))
	    goto try_compressed;
        if ((fd = open(absfn, O_RDONLY)) >= 0)
            goto done;
        break;
    case 'w':
        fd = open(absfn, O_WRONLY | O_TRUNC | O_CREAT, 0644);
        goto done;
    default:
        fd = -1;
        goto done;
    }

    if ((int)strlen(absfn) > PATHLIMIT - 3) {
        fd = -2;
        goto done;
    }

    strcat(absfn, ".Z");

try_compressed:
    if ((fd = open(absfn, 0)) < 0) {
        fd = -1;
        goto done;
    }

    /* in SYSV vfork crashes the server */

#ifdef SYSV
    if (pipe(pipefd) < 0 || (pid = fork()) < 0) {
#else
    if (pipe(pipefd) < 0 || (pid = vfork()) < 0) {
#endif
        close(fd);
        fd = -2;                /* resource exhaustion */
        goto done;
    }

    if (pid == 0) {
        signal(SIGVTALRM, SIG_IGN);
        close(pipefd[0]);
        dup2(pipefd[1], 1);
        dup2(fd, 0);
	if (fd > 1)
            close(fd);
        if (pipefd[1] > 1)
            close(pipefd[1]);
#ifdef SYSV
        execlp("/usr/bin/zcat", "zcat", 0);
#else
	execlp("/usr/ucb/zcat", "zcat", 0);
#endif 
        write(2, "readcanvas: ", 13);
        switch (errno) {
        case ENOMEM:
            write(2, "not enough memory\n", 19);
            break;
        case ENOENT:
#ifdef SYSV
            write(2, "can't find /usr/bin/zcat\n", 17);
#else
            write(2, "can't find /usr/ucb/zcat\n", 17);
#endif
            break;
        }
#ifdef SYSV
        exit(1);
#else
        _exit(1);
#endif
    }

    close(pipefd[1]);
    close(fd);
    fd = pipefd[0];

done:
    DEALLOCATE_LOCAL(absfn);
    return fd;
}


#define NARGS 100


int
osi_spawn_process(sp, len)
    register char *sp;
    register int len;
{
    register char *combuf;
    char *args[NARGS];
    register char *dp;
    register char **ap;
    register int cnt;
    int err;
    register int need_shell;

    if (len <= 0)    /* Don't fork null process */
      return TRUE;

    cs_cursorin();

    need_shell = FALSE;
    for (dp = sp, cnt = len; cnt > 0; dp++,cnt--) {
	switch (*dp) {
	  case '!':
	  case '"':
	  case '$':
	  case '&':
	  case '(':
	  case ')':
	  case '*':
	  case ';':
	  case '<':
	  case '>':
	  case '?':
	  case '[':
	  case '\'':
	  case '\\':
	  case ']':
	  case '`':
	  case '{':
	  case '|':
	  case '}':
	  case '~':
	    need_shell = TRUE;
            break;
	}
    }

    combuf = (char *) ALLOCATE_LOCAL(len+1);
    if (combuf == NULL) {
        return TRUE;
    }

    ap = args;
    if (need_shell) {
	static char *shell;

	if (shell == NULL && (shell = (char *) getenv("SHELL")) == NULL)
	    shell = "/bin/sh";

	(void) strncpy(combuf, sp, len);
	combuf[len] = 0;

	*ap++ = shell;
	*ap++ = "-c";
	*ap++ = combuf;
    } else {
	dp = combuf;
        cnt = len;

	while (cnt > 0) {
            assert((ap - args) < NARGS);
            if ((ap - args) >= NARGS) {
                DEALLOCATE_LOCAL(combuf);
                return TRUE;
            }
	    *ap++ = dp;

	    while (*sp > ' ' && cnt > 0) {
                assert((dp - combuf) < (len + 1));
		*dp++ = *sp++;
                cnt--;
            }

            assert((dp - combuf) < (len + 1));
	    *dp++ = 0;

	    while (*sp <= ' ' && cnt > 0) {
		sp++;
                cnt--;
            }
	}
    }

    *ap++ = 0;

    err = FALSE;

    disable_virtual_timer();

    if (vfork() == 0) {
#ifdef SYSV
        if (setpgrp() < 0)
#else
        if (setpgrp(0, getpid()) < 0)
#endif
	    osi_server_message(MESSAGE_WARNING, "setpgrp: %m"); 
	if (close(0) < 0)
	    osi_server_message(MESSAGE_WARNING, "close: %m");
	if (open("/dev/null", O_RDWR, 0) < 0)
	    osi_server_message(MESSAGE_WARNING, "open: %m");
	if ((int) signal(SIGPIPE, SIG_DFL) < 0)
	    osi_server_message(MESSAGE_WARNING, "signal: SIGPIPE %m");
	if ((int) signal(SIGFPE, SIG_DFL) < 0)
	    osi_server_message(MESSAGE_WARNING, "signal: SIGFPE %m");
	execvp(args[0], args);
	/*
	 * Beware: I'm depending on vfork semantics to propagate the error
	 * code.
	 */
	err = TRUE;
	_exit(0252);
    }

    enable_virtual_timer();

    DEALLOCATE_LOCAL(combuf);

    return err;
}


void
open_socket(name, inf, outf)
    char       *name;
    PSFILE	**inf, **outf;
{
    register char *p = name;
    int         con = 0;
    int         lis = 0;
    register    fd = -1;

    if (*p == 'l')
	lis++, p++;
    else if (*p == 'c')
	con++, p++;
    if (*p == '/') {
	/* This is a Unix domain socket */
	struct sockaddr_un unsock;
	int         oldUmask;
	int         namelen = strlen(p);

	unsock.sun_family = AF_UNIX;
	/*
	 * Alas,  the length of the pathname for a Unix domain socket is
	 * limited by the fact that it must fit into the generic struct
	 * sockaddr........
	 */
	if (namelen >= sizeof(unsock.sun_path))
	    goto bad_socket;
	(void) strcpy(unsock.sun_path, p);
	if ((fd = socket(AF_UNIX, SOCK_STREAM, 0)) < 0) {
	    goto bad_socket;
	}
	if (con) {
	    if (connect(fd, (struct sockaddr *) & unsock, namelen + 2))
		goto bad_socket;
	    if (fcntl(fd, F_SETFL, FNDELAY) == -1) {
				/* XXX - this is a BUG! */
		osi_server_message(MESSAGE_WARNING, "socket fcntl: %m");
	    }
	    *inf = psio_fdopen(fd, "r");
	    *outf = psio_fdopen(fd, "w");
	}
	else {
	    /* Create a Unix domain listener */
	    register char *q = strrchr(p, '/');

	    /* HACK ALERT */
	    /*
	     * the following is a hack to get around a bug in bind(2)
	     * for AF_UNIX sockets.  since bind(2) returns EADDRINUSE
	     * if the rendevous file exists, *not* if its actually
	     * in use, we try to find out here whether its really
	     * in use or not
	     */
	    if (access(p, F_OK) == 0) {
		int	err, sock;
		char	foo[1];

#ifdef SYSV
                sock = socket(AF_UNIX, SOCK_DGRAM, 0);
                if (errno == EMFILE) {
                  /* we ran out of fds. The listener is trying to save
                     itself. Let us help it. */
                  (void) unlink(unsock.sun_path);
                  (void) close(sock);
                } else {
                  if (!connect(sock,(struct sockaddr *)&unsock,namelen+2)) {
                    errno = EADDRINUSE;
                    goto bad_socket;
                  }
                  (void) unlink(unsock.sun_path);
                  (void) close(sock);
                }
#else
		sock = socket(AF_UNIX, SOCK_DGRAM, 0);
		if (errno == EMFILE) {
		  /* we ran out of fds. The listener is trying to save
		     itself. Let us help it. */
		  (void) unlink(unsock.sun_path);
		  (void) close(sock);
		} else {
		  err = sendto(sock, foo, 1, 0, &unsock, 
			       sizeof(struct sockaddr_un));
		  if (err)	{
		    switch(errno)	{
		    case	ECONNREFUSED:
		        /* Unlink any old left-over socket */
		        (void) unlink(unsock.sun_path);
			(void) close(sock);
		        break;
		    case	EPROTOTYPE:
		    default:
			(void) close(sock);
			/* fake error to look like what we want */
			errno = EADDRINUSE;
			goto bad_socket;
		    }
		  }
		}
#endif /* SYSV */
	    }
  
  	    if (q) {
  		/* Try to make each directory along the path */
  		register char *r = strchr(p + 1, '/');
  
  		oldUmask = umask(0);
  		while (r && r <= q) {
  		    *q = '\0';
  		    *r = '\0';
		    (void) mkdir(p, 0777);
  		    *r = '/';
  		    *q = '/';
  		    r = strchr(r + 1, '/');
  		}
  		(void) umask(oldUmask);
  	    }
  	    /* Bind the socket into the file system */
  	    if (bind(fd, (struct sockaddr *) & unsock, namelen + 2)) {
			osi_server_message(MESSAGE_ERROR,"Cannot bind socket into file system: %m");
			goto bad_socket;
		}
  	    if (listen(fd, 100))
			goto bad_socket;
  	    *inf = psio_fdopen(fd, "r");
	}

    }
#ifdef DNETCONN
	else if (*p == 'X') {	/* this is a DNI logical link */
	
		struct ses_io_type sesopts;
		register char *q = strchr(p, 'X');
		
		/* open logical link device */
		if ((fd = open("/dev/dni", O_RDWR)) < 0) 
			goto bad_socket;
			
		if (ioctl(fd, SES_GET_LINK, 0)) 
			goto bad_socket;

		
		/* set nonblocking here since dni ignores fcntls */
		/* set asyncronous to avoid blocking on SES_GET_AI */
		sesopts.io_flags = SES_IO_NBIO + SES_IO_ASYNCH_MODE;
		sesopts.io_io_signal = SIGIO;
		sesopts.io_int_signal = 0;
		
		if (ioctl(fd, SES_IO_TYPE, &sesopts) < 0) 
			goto bad_socket;
			
		/* register as server */
		if (ioctl(fd, SES_NAME_SERVER, q) < 0) 
			goto bad_socket;
			
        	add_selectable_filebit(fd, &selectable_exceptfd_set);
			
		*inf = psio_fdopen(fd, "r");
		psio_setdnimode(*inf);
	}
#endif /* DNETCONN */

#ifdef DNETSVR4
    else if (*p == 'X') {       /* DECnet connection */
        struct sockaddr_dn sdnn, *sdn;
        register char *q = strchr(p, 'X');
        struct hostent *hp;
        char hostname[6];
        short initialize_libdni();
 
        /* load libdni.so */
        if (!initialize_libdni()) {
                fprintf(stderr,"Failed to open libdni.so\n");
                goto bad_socket;
        }
        sdn = &sdnn;
        if ((fd = socket(AF_DECnet, SOCK_STREAM, 0)) < 0)
                goto bad_socket;
        if (!((*dnet_gethostname)(hostname))) {
                fprintf(stderr,"Can't get DECnet localhost name\n");
                goto bad_socket;
        }
        if (!(hp = (struct hostent *)(*dnet_gethostbyname)(hostname)))
                goto bad_socket;
 
        sdn->sdn_family =  AF_DECnet;
        sdn->sdn_format = DNADDR_FMT1;
        sdn->sdn_port = 0;
        strcpy((char *)sdn->sdn_name, (char *)q);
        sdn->sdn_namelen = strlen((char *)sdn->sdn_name);
        sdn->sdn_addr = *(u_short *)hp->h_addr_list[0];
        if (bind(fd, (struct sockaddr *)sdn, sizeof(struct sockaddr_dn)) < 0            || listen(fd, 100) < 0)
            goto bad_socket;
        *inf = psio_fdopen(fd, "r");
	psio_setdnimode(*inf);
}
#endif

    else if (*p && (fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP)) > 0) {
	struct sockaddr_in addr;
	char       *hostname;
	long        strtol();
	int mi = 1;
	extern int io_buf_size;

	/* Must be a TCP port */
	bzero((char *) &addr, sizeof(addr));
	addr.sin_family = AF_INET;
	if ((addr.sin_port = htons((unsigned short) strtol(p, &hostname, 10))) != 0) {
	    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &mi, sizeof(int)) < 0)
		osi_server_message(MESSAGE_WARNING, "setsockopt: %m");

	    if (io_buf_size > 0) {
		int buf_size;

		buf_size = io_buf_size * 1024;
		/*
		 * We don't care about errors - many kernels will return
		 * an error if they don't allow bigger buffers, etc.
		 */
		setsockopt(fd,SOL_SOCKET,SO_SNDBUF, &buf_size, sizeof(int));
		setsockopt(fd,SOL_SOCKET,SO_RCVBUF, &buf_size, sizeof(int));
	    }

#ifdef TCPNODELAY
	      if (setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &mi, sizeof(int)))
#ifdef SYSV
		;
#else
		osi_server_message(MESSAGE_WARNING, "setsockopt NO-DELAY: %m");
#endif
#endif
	    if (con) {
		struct hostent *hp;

		if (*hostname == '\0')
		    hostname = "localhost";
		if (!isalpha(*hostname))	/* skip separator
						 * character */
		    hostname++;
		hp = gethostbyname(hostname);
		if (hp == NULL)
		    goto bad_socket;
		xnewscopy((char *) &addr.sin_addr, (char *) hp->h_addr, (int) hp->h_length);
		if (addr.sin_port == 0 || connect(fd, (struct sockaddr *) &addr, sizeof addr))
		    goto bad_socket;
		*inf = psio_fdopen(fd, "r");
		*outf = psio_fdopen(fd, "w");
	    }
	    else {
		addr.sin_addr.s_addr = INADDR_ANY;
		if (bind(fd, (struct sockaddr *) &addr, sizeof addr) < 0
		    || lis && listen(fd, 100) < 0)
		    goto bad_socket;
		*inf = psio_fdopen(fd, "r");
	    }
	}
	else {
	    goto bad_socket;
	}
    }
    else {
bad_socket:
	if (fd >= 0)
	    (void) close(fd);
    }
}


int
accept_connect(ps, fname)
PSFILE *ps;
char *fname;
{
    union genericaddr addr;
    int         namelen = sizeof addr;
    int         fd;
    int		s = ps->file;
    int		err = 0;

#ifdef DNETCONN
    if (psio_dnimode(ps)) {			/* is this a DNI connection */
       struct ses_io_type sesopts;
       static SessionData sd= {0, {0, ""}};	/* client acceptance data unnecessary */
       char *dniname = strchr(fname, 'X');
       
       if (ioctl(s, SES_ACCEPT, &sd) < 0) {
           return(-1);
       }
	/* remove select bit from exception mask */
	remove_selectable_filebit(s, &selectable_exceptfd_set);
       
       /* increase maximum_fd so we'll be sure to check all the rd/wt masks */
       if (s >= maximum_fd)
	   maximum_fd = s + 1;
	   
	/* unlike sockets, dni consumes the fd on which it was listening */
	/* in order to accept new logical link requests using the same name */
	/* we must re-open the logical link device and re-supply the */
	/* appropriate access control information */
	   
	/* open logical link device */
	if ((fd = open("/dev/dni", O_RDWR)) < 0) 
		return(-1);
			
	if (ioctl(fd, SES_GET_LINK, 0)) 
		return(-1);
			
	/* set nonblocking here since dni ignores fcntls */
	sesopts.io_flags = SES_IO_NBIO + SES_IO_ASYNCH_MODE;
	sesopts.io_io_signal = SIGIO;
	sesopts.io_int_signal = 0;
		
	if (ioctl(fd, SES_IO_TYPE, &sesopts) < 0) 
		return(-1);
		
	/* register as server */
	if (ioctl(fd, SES_NAME_SERVER, dniname) < 0) 
		return(-1);
	
	/* increase maximum_fd so we'll be sure to check the except mask */
	if (fd >= maximum_fd)
	   maximum_fd = fd + 1;
	
	/* time to change select exception mask to reflect new link */
	add_selectable_filebit(fd, &selectable_exceptfd_set);
	
	/* save fd for next accept */
	ps->file = fd;
	
	/* change mapping to reflect new fd and old execution environment */
	/* process_io_waiters[fd] = process_io_waiters[s]; */
	/* process_io_waiters[s] = (char *) 0; */
	
	return(s);
    }
    else 
#endif /* DNETCONN */
    {
retry:
       errno = 0;
       bzero((char *) &addr, sizeof addr);
       fd = accept(s, (struct sockaddr *)&addr, &namelen);
       if (fd < 0) {
	   if (err++ < max_error) {
		sleep(1);
		goto retry;
	   }
	   osi_server_message(MESSAGE_WARNING, "accept: %m");
	   return(-1);
       } else switch (addr.generic.sa_family) {
	   case AF_UNSPEC:
	   case AF_UNIX:
	   if (verbose)
	       osi_server_message(MESSAGE_INFO, "accept(%d, 0x%x, %d) => fd %d len %d [%d,%s]\n",
		   s, &addr, sizeof addr, fd, namelen, addr.nuxi.sun_family,
		   addr.nuxi.sun_path);
	   break;
	   case AF_INET:
	   case AF_DECnet:
	   break;
	   default:
	   osi_server_message(MESSAGE_INFO, "Bad address family %d\n", addr.generic.sa_family);
	   break;
       }
       if (fd >= maximum_fd)
	   maximum_fd = fd + 1;
       
       if (fcntl(fd, F_SETFD, 1) < 0)
	  osi_server_message(MESSAGE_WARNING,"fcntl: accept_connect setfd: %m");
       make_async(fd);
       return(fd);
    }
}


/*
 * Server's view of time. Provide potential correction in case 
 * the system clock has been set back to a previous time while
 * the server is running.
 */
TimeStamp
GetCurrentTime()
{
    TimeStamp	ret;
    struct timeval tval;

    /* TimeStamp and timeval structs have identical widths on Suns OS. */
    if (gettimeofday(&tval, 0) < 0)
        osi_server_message(MESSAGE_WARNING, "gettimeofday: %m");

    ret = *((TimeStamp *)&tval);

    if (doTimeCorrection)
        ret = AddTimeStamps(&ret, &timeCorrection);   /* Add correction value */

    /*
     * If time goes backward, the server will freeze. If this happens,
     * calculate a correction value.
     * timercmp should be faster than CompareTimeStamps and safe here.
     */
    if (timercmp((struct timeval *)&ret, (struct timeval *)&currentTime, <)) {
	++doTimeCorrection;	     /* Increment useful for debug counting? */
	timeCorrection = SubTimeStamps(&currentTime, (TimeStamp *)&tval);
	ret = AddTimeStamps((TimeStamp *)&tval, &timeCorrection);
    }

    currentTime = ret;

    return (ret);
}


char *
osi_getenv(name)
    register char *name;
{
    char        *result;

    result = getenv(name);

    return result;
}


int
osi_putenv(name, value)
    register char *name;
    register char *value;
{
    register char *buf;

    buf = (char *) palloc(server_pool, (strlen(name) + strlen(value) + 2));
    if (buf == NULL)
        return 1;

    (void) sprintf(buf, "%s=%s", name, value);

    if (putenv(buf) != 0) {
        pfree(buf);
        return 1;
    }

    return 0;
}


#ifndef X_UNIX_PATH
#define X_UNIX_PATH "/tmp/.X11-unix/X"
#endif /* X_UNIX_PATH */


char *
osi_getsocketlocaladdress(psfile, fname, buf)
    PSFILE *psfile;
    char *fname;
    char *buf;
{
    register int fd;
    union genericaddr addr;
    int namelen;

    if (psfile == 0)
        return NULL;

    fd = psio_fileno(psfile);

    bzero((char *) &addr, sizeof addr);

    namelen = sizeof addr;

    if (getsockname(fd, (struct sockaddr *) &addr, &namelen) < 0)
        return NULL;

#ifdef  notdef
    /*
     * XXX in SunOS4.0 and previous,  there are bugs in getsockname().
     * When Bug ID 1010414 is fixed,  enable this code.  Until then this
     * doesn't really work on Unix domain sockets.
     */
    switch (addr.generic.sa_family) {
    case AF_INET:
        if (hlist_pntr) {
            (void) sprintf(buf, "%u.%u;%s",
                    *(int *) hlist_pntr->h_addr,
                    addr.sin_port,
                    hlist_pntr->h_name);
        } else {
            (void) sprintf(buf, "%u.%u;localhost",
                  addr.internet.sin_addr.s_addr, addr.internet.sin_port);
        }
        return buf;

    case AF_UNSPEC:
    case AF_UNIX:
        return addr.nuxi.sun_path;

    default:
        return NULL;
    }
#else
    if (addr.generic.sa_family == 0 || addr.generic.sa_family == AF_UNIX) {
        /*
         * This is horrible.  We cannot get the path from the socket,  so
         * the best we can do is to return what we think the answer should
         * be to support X11.  We assume DISPLAY is "unix:0".
	 */
        int i;
        int n;

        n = strlen(fname) - 8;

        if (n < 0)
            n = 0;

        for (i=0; i<=n; i++) {
            buf[i] = fname[i+8];
        }

        return buf;
    } else {
        if (hlist_pntr) {
            (void) sprintf(buf, "%u.%u;%s",
                    ntohl(*(unsigned long *)hlist_pntr->h_addr),
                    ntohs(addr.internet.sin_port),
                    hlist_pntr->h_name);
        } else {
            (void) sprintf(buf, "%u.%u;localhost",
                    ntohl(addr.internet.sin_addr.s_addr),
                    ntohs(addr.internet.sin_port));
        }

        return buf;
    }
#endif
}


char *
osi_getsocketpeername(ps_file)
    PSFILE *ps_file;
{
    register int fd;

    if (ps_file == 0)
        return NULL;

    fd = psio_fileno(ps_file);

#ifdef DNETCONN
    if (psio_dnimode(ps_file)) {
	OpenBlock opblk;
        char *getnodebyname();
        static char *nodeaddr;
        int dniaddr;
        unsigned char b1,b2;

        /* shouldn't block.  asyncronous i/o was set for this reason */

        if (ioctl(fd, SES_GET_AI, &opblk) < 0)
            return NULL;
        nodeaddr = getnodebyname(opblk.op_node_name);
	if ((nodeaddr = getnodebyname(opblk.op_node_name)) == 0) {
                                osi_server_message(MESSAGE_WARNING, "Could not get DECnet node name");
                return NULL;
        }
        else
                return (char *)dnet_ntoa(nodeaddr);

    } else 
#endif /* DNETCONN */

#ifdef DNETSVR4
    if (psio_dnimode(ps_file)) {
       struct sockaddr_dn sdn;
       int len;
       char *node;
        
       len = sizeof(sdn);
       if (getpeername(fd, (struct sockaddr_dn *) &sdn, &len) < 0)
{       
	    if (errno == ENOTCONN)
		    osi_server_message(MESSAGE_WARNING,
			     "Client closed connection: %m");
            return NULL;
        }
        node = (char *)malloc(6);
        sprintf(node,"%d",sdn.sdn_addr);
        return(node);
      } 
        
#endif

    {
        union genericaddr addr;
        int namelen;
        register struct hostent *h;
        char inetaddr[30];

        namelen = sizeof addr;

        bzero((char *) &addr, sizeof addr);

        if (getpeername(fd, (struct sockaddr *) &addr, &namelen) < 0) {
			if (errno == ENOTCONN)
				osi_server_message(MESSAGE_WARNING, "Client closed connection: %m");
			return NULL;
		}

#ifdef  notdef
        /*
         * XXX in SunOS4.0 and previous,  there are bugs in getpeername().
         * When Bug ID 1010414 is fixed,  enable this code.  Until then this
         * doesn't really work on Unix domain sockets.
         */
        switch (addr.generic.sa_family) {
        case AF_INET:
            h = gethostbyaddr(&addr.internet.sin_addr,
                sizeof addr.internet.sin_addr,
                addr.internet.sin_family);

            if (h == NULL)
                return NULL;

            return (char *)(inet_ntoa(*((struct in_addr*)h->h_addr_list[0])));

        case AF_UNSPEC:
        case AF_UNIX:
	    /*
             * The next line might give more useful semantics!
             * return addr.nuxi.sun_path;
             */
	if ((h = gethostbyname(my_hostname)) == NULL)
                return(0);
        else
                return (char *)(inet_ntoa(*((struct in_addr*)h->h_addr_list[0])));

        default:
            return NULL;
        }
#else
        if (addr.generic.sa_family == 0
                || addr.generic.sa_family == AF_UNIX) {
            /*
             * This is horrible.  We cannot get the path from the socket,  so
             * the best we can do is to return what we think the answer
             * should be to support X11.  We assume that this primitive is
             * used only to support authentication......
             */

	    /* jw - if same hostname as last time, just return last inet addr */
	    if (strcmp(my_hostname, last_hostname) == 0) {
                return (char *)(inet_ntoa(last_addr));
	    }

	    if ((h = gethostbyname(my_hostname)) == NULL)
                return(0);
            else {
		strcpy (last_hostname, my_hostname);
		last_addr = *(struct in_addr *)h->h_addr_list[0];
                return (char *)(inet_ntoa(*((struct in_addr*)h->h_addr_list[0])));
	    }

        } else {
            int i;
            char *h_name = 0;

            strcpy(inetaddr, (char *)inet_ntoa(addr.internet.sin_addr));
            for (i = 0; i < MAX_ENTRIES; i++) {
		/* entries are null if not used */
                if (strcmp(hosts_cache[i].inet_num, inetaddr) == 0) {
                    h_name = hosts_cache[i].inet_num;
                    break;
                }
            }
	    if (!h_name) {
                if ((h = gethostbyaddr((char *) &addr.internet.sin_addr,
                                       sizeof addr.internet.sin_addr,
                                       addr.internet.sin_family)) == 0)
                    return NULL;

                strcpy(hosts_cache[host_cache_next].name, h->h_name);
                h_name = hosts_cache[host_cache_next].inet_num;
                strcpy(hosts_cache[host_cache_next].inet_num, inetaddr);

                if (host_cache_next < (MAX_ENTRIES - 1)) {
                    host_cache_next++;
                } else {
		    host_cache_next = 0;
                }
            }
            return h_name;
        }
#endif
    }
}


char *
osi_getlocalhostname(index)
    int index;
{
	if (index == 0) {
		if ((hlist_pntr = gethostbyname(my_hostname)) != NULL)
			return hlist_pntr->h_name;
		else return my_hostname;
	} else if (index > 0) {
		return ((hlist_pntr ? hlist_pntr->h_aliases[index-1] : NULL));
	} else {
		return NULL;
	}
}


#ifdef notdef
extern char **environ;


/*
 * Enumerate all the directories in the font path and push the names of all
 * font family files onto the PostScript stack.  Font family files are
 * identified by their extension: .ffam, .ffa or .ff
 */
enumeratefontdicts(ee)
    register struct execution_environment *ee;
{
    extern char *cs_fontpath();
    register char *p,
               *s,
               *d;
    for (s = cs_fontpath(); *s; s = p + 1) {
	char        buf[300];
	DIR        *dir;
	register struct direct *ent;
	d = buf;
	p = s;
	while (*p != ':' && *p)
	    *d++ = *p++;
	if (d == buf)
	    *d++ = '.';
	*d++ = 0;
	if (dir = opendir(buf)) {
	    while (ent = readdir(dir)) {
		register    n = ent->d_namlen;
		char        fullname[300];
		register char *ffs;
		d = &ent->d_name[n];
		while (--n >= 0 && *--d != '.');
		if (n < 0 || ent->d_namlen - n < 3 || ent->d_namlen - n > 5)
		    continue;
		for (ffs = ".ffam"; n < ent->d_namlen; n++)
		    if (*d++ != *ffs++)
			break;
		if (n != ent->d_namlen)
		    continue;
		if (ee->optop >= ee->overflow && grow_stack(ee, 1) < 0) {
		    ee->error_code = stackoverflow_error_code;
		    closedir(dir);
		    return;
		}
		(void) sprintf(fullname, "%s/%.*s", buf, ent->d_namlen, ent->d_name);
		new_composite(current_pool, ee->optop++,
			      string_type, strlen(fullname), fullname, nulldict);
	    }
	    closedir(dir);
	}
	if (*p == 0)
	    return;
    }
}
#endif


/*
 * mmap_sharedfile - mmap the given absolute filename for memlen number
 * of bytes rounded to page boundary.  File will be mapped R/W.
 * Caller should check for validity of returned pointer.
 */

char *
mmap_sharedfile(absfn, memlen)
    char *absfn;
    int memlen;
{    
    struct stat statbuf;
    char *buf;
    register int wtemp, fd; 
    register int pagesize;
    static char ar[] = {0x0};
 
#ifdef SYSV
    pagesize = sysconf(_SC_PAGESIZE);
#else
    pagesize = getpagesize();
#endif
    memlen = pagesize * ((memlen + pagesize - 1) / pagesize);
 
    if ((fd = open(absfn, O_RDWR, 0666)) < 0)
        return((char *)-1);
    /* check out the filesize, extend if needed */
    if (stat(absfn, &statbuf))
        return((char *)-1);
    if (statbuf.st_size < memlen) {
        wtemp = lseek(fd, (off_t)(memlen-1), L_SET);
        if (wtemp == -1) {
            close(fd);
            return((char *)-1);
        }
        if (write(fd, ar, 1) != 1) {
            close(fd);
            return((char *)-1);
        }
    }
 
    /* Map the file pages */
    buf = (char *)mmap((caddr_t)0, memlen, PROT_READ|PROT_WRITE,
            MAP_SHARED, fd, (off_t)0);
    close(fd);
    return(buf);
}


/*
 * unmap_sharedfile - munmap the given pointer for memlen number of
 * bytes rounded to page boundary.  Caller should check for return
 * value.
 */

int
unmap_sharedfile(buf, memlen)
    caddr_t buf;
    int memlen;
{
    register int pagesize;

#ifdef SYSV
    pagesize = sysconf(_SC_PAGESIZE);
#else
    pagesize = getpagesize();
#endif/
    memlen = pagesize * ((memlen + pagesize - 1) / pagesize);
 
    if (msync(buf, memlen, MS_INVALIDATE) < 0)
        return(-1);
    if (munmap(buf, memlen) < 0)
        return(-1);

    return(0);
}


#ifndef DEBUG
/* ARGSUSED */
void
CatastrophicSignalHandler(sig)
	int sig;
{
    const char *errmsg1 = "\nXNeWS:  internal error detected (";
    const char *errmsg2 = ").\n\tThe OpenWindows server has died due to an internal error.\n\tIf you are able to reproduce this error, please report\n\tthis to your system administrator or Sun support person.\n";

    in_event_handling = 1;
	cs_disablecursor();
    restore_keyboard();

    write(2, errmsg1, strlen(errmsg1));
    switch (sig) {
    case SIGBUS: write(2, "SIGBUS", 6); break;
    case SIGSEGV: write(2, "SIGSEGV", 7); break;
    }
    write(2, errmsg2, strlen(errmsg2));

    abort();
    exit(1);
}
#endif


/* ARGSUSED */
void
SIGTERMHandler(sig)
	int sig;
{
    in_event_handling = 1;
	cs_disablecursor();
    restore_keyboard();
    exit(0);
}


/* ARGSUSED */
void
SIGHUPHandler(sig)
	int sig;
{
#ifdef DEBUG
	write(2, "XNeWS: SIGHUP signal received\n", 30);
#endif
/*
 * REMIND - xdm(1) requires that upon receipt of this signal the server
 * reset itself, by killing all clients and freeing all client allocated
 * server side objects.
 * This needs to be done before xdm will be truely useful.
 */
	ResetAuth();
	if (!LoadAuthorization())
		LoadHosts();

}


/*
 * this is used by xdm(1) to know that the server is ready for clients
 * to connect.  There is a systemdict operator called 'signalready' which
 * is used to call this.
 */
void
osi_signal_ready_for_connections()
{
    /*
     * If SIGUSR1 was set to SIG_IGN when the server started,
     * assume that either, the parent process is ignoring SIGUSR1
     * or the parent process is expecting a SIGUSR1 when the server
     * is ready to accept connections.
     * In the first case, the signal will be harmless,
     * in the second case, the signal will be quite useful. (xdm)
     */
    int ParentProcess = getppid();
    void (*oldsig)() = signal(SIGUSR1, SIG_IGN);

    if (oldsig == SIG_IGN)
	if (ParentProcess > 0)
	    kill(ParentProcess, SIGUSR1);
}

#ifdef DNETSVR4
short  
initialize_libdni()
{
	void *handle;
	char *path;
	char *home;
 
	if (!(handle = (void *)osi_dlopen("libdni.so",RTLD_NOW))) {
		if ((home = (char *)getenv("DNI_X_ENABLE")) == NULL)
			return(0);
		path = (char *)malloc(strlen(home) + 12);
		sprintf(path, "%s%s",home, "/libdni.so");
		if (!(handle = dlopen(path,RTLD_NOW))) {
			free(path);
			return(0);
		}
		free(path);
        }
	if (!(dnet_gethostbyname = (struct hostent *(*)())osi_dlsym(handle,"dni_gethostbyname")))
		return(0);
	if (!(dnet_gethostbyaddr = (struct hostent *(*)())osi_dlsym(handle,"dni_gethostbyaddr")))
		return(0);
	if (!(dnet_ntoa = (char *(*)())osi_dlsym(handle,"dni_ntoa")))
		return(0);
	if (!(dnet_gethostname = (int (*)())osi_dlsym(handle,"dni_gethostname")))
		return(0);
	return(1);
}
#endif

