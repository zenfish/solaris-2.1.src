#ident "@(#)sun_osi.c	24.3 90/11/12 LIBSUNEVQ SMI"
/*static char sccsid[] = "@(#)SunOSI.c 24.17 ";*/



/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

/*
 *  Sun operating system interface routines
 */

/*

Copyright 1985, 1986, 1987 by the Massachusetts Institute of Technology

Permission to use, copy, modify, and distribute this
software and its documentation for any purpose and without
fee is hereby granted, provided that the above copyright
notice appear in all copies and that both that copyright
notice and this permission notice appear in supporting
documentation, and that the name of M.I.T. not be used in
advertising or publicity pertaining to distribution of the
software without specific, written prior permission.
M.I.T. makes no representations about the suitability of
this software for any purpose.  It is provided "as is"
without express or implied warranty.

*/

#include <server/server.h>
#include <portable/portable.h>

#if defined(EVQ) || defined(NEWS_ONLY)

#include <sys/types.h>
#include <sys/file.h>
#include <sys/socket.h>
#include <sys/stat.h>
#ifndef NOUNIXSOCKETS 
#include <sys/un.h>
#ifdef SYSV
#include <string.h>
#else
#include <strings.h>
#endif
#endif
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <netdb.h>
#include <sgtty.h>
#include <errno.h>
#include <fcntl.h>
#include <ctype.h>
#include <sys/time.h>
#include <sys/signal.h>
#include <sys/wait.h>
#ifdef SYSV
#include <dirent.h>
#else
#include <sys/dir.h>
#endif
#include <sys/mman.h>	/* pick up _MAP_NEW to test for 4.0 */
#include <X11/dni.h>
#ifndef SYSV
#include <vfork.h>
#endif
#ifdef SYSV
#include <unistd.h>
#include <sys/filio.h>
#endif

#ifdef SYSV
#ifdef _MAP_NEW
extern void     (*sig_IO_cache) ();
#else  _MAP_NEW
extern int      (*sig_IO_cache) ();
#endif _MAP_NEW
#endif /* SYSV */

/* these should be moved after all the system header files
 * There is currently a conflict with input.h declaring
 * event_action as an enumerated type, and sunwindow/win_input.h
 * defining event_action as a macro. Therefore, input.h must
 * be included first.  someday.....
 */
#include <NeWS/PostScript.h>
#include <NeWS/input.h>
#include <NeWS/environ.h>
#include "sungeneric.h"

#include <nucleus/time.h>

#define SIG_ENTER()                                                     \
{                                                                       \
    int errno_tmp = errno;

#define SIG_EXIT()                                                      \
    errno = errno_tmp;                                                  \
}

#define MAX_ENTRIES 10

extern char 	*getenv();
#ifndef SYSV
extern char	*sprintf();
#endif
extern char 	*strncpy();
extern int	input_for_screen();

extern short	in_event_handling;
extern int      interrupt_driven_cursor;

extern fd_set   selectable_readfd_set, selectable_exceptfd_set;
extern          add_selectable_filebit(), remove_selectable_filebit();

#ifdef _MAP_NEW
static void     (*sig_TSTP_cache) ();
static void     (*sig_CONT_cache) ();
#else  _MAP_NEW
static int      (*sig_TSTP_cache) ();
static int      (*sig_CONT_cache) ();
#endif _MAP_NEW

void      	sun_sigio();
static void    	sun_pause();
static void    	sun_resume();
static void     sun_sigvtalrm();
static int	fcntl_OR_flags();
void		make_async();

static char     my_hostname[40];
static struct   hostent *hlist_pntr;

static struct hosts_entry {
  char inet_num[20];
  char name[40];
} hosts_cache[MAX_ENTRIES];

static int 	next = 0;
int	        news_pid;	/* process id of NeWS server */


/*
 * This routine interferrs with load in dload.c.  Load currently blocks
 * SIGCHLD this interaction may need to be fixed someday.
 */
/* ARGSUSED */
static void
reaper(sig, code, scp)
    int             sig, code;
    struct sigcontext *scp;
{
#ifdef SYSVR4
    int stat_loc;
    pid_t pid;
#else
    union wait  status;
    register int pid;
#endif

    SIG_ENTER();
#ifdef SYSVR4
    while ((pid = waitpid(-1, &stat_loc, WNOHANG)) > 0)
	if (verbose)
	    (void) fprintf(stderr, "Reaped %d, rv=0%o\n", pid, stat_loc);
#else
    while ((pid = wait3(&status, WNOHANG, (struct rusage *)0)) > 0)
	if (verbose)
	    (void) fprintf(stderr, "Reaped %d, rv=0%o\n", pid, status.w_retcode);
#endif
#ifdef SYSVR4
    signal(SIGCHLD, reaper);
#endif
    SIG_EXIT();
}

static void 
sun_pause(sig, code, scp)
    int         sig,
                code;
    struct sigcontext *scp;
{

    SIG_ENTER();
    if (sig_TSTP_cache != SIG_DFL && sig_TSTP_cache != SIG_IGN)
	(void) sig_TSTP_cache(sig, code, scp);
    else
	if (kill(getpid(), SIGSTOP) < 0)
	    perror("kill: SIGSTOP");
    SIG_EXIT();
}

static void
sun_resume(sig, code, scp)
    int         sig,
                code;
    struct sigcontext *scp;
{

    SIG_ENTER();
    if (sig_CONT_cache != SIG_DFL && sig_CONT_cache != SIG_IGN)
	(void) sig_CONT_cache(sig, code, scp);
    SIG_EXIT();
}


/* ARGSUSED */
void
sun_sigio(sig, code, scp)
    int             sig, code;
    struct sigcontext *scp;
{
    extern int      io_ready;

    SIG_ENTER();
    io_ready = 1;
#ifdef NOTYET
    if (interrupt_driven_cursor && !in_event_handling && input_for_screen()) {
        EventsHaveSelected(1);
    }
#endif
#ifdef SYSVR4
    sig_IO_cache = signal(SIGIO, sun_sigio);
#endif
    SIG_EXIT();
}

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
    if (fcntl_OR_flags(fd, FASYNC | FNDELAY))
        perror("make_async");
    /*
     * we want to ignore the errors on this fcntl.  It doesn't make sense
     * to do this to files that exist on the disk, but we do want to do it
     * devices.  And we can't tell the difference between the two...
     */
    fcntl(fd, F_SETOWN, news_pid);
}

osi_availinputbytes(fd)
    int         fd;
{
    long        bytes;

    if (ioctl(fd, FIONREAD, &bytes))
        bytes = -1;
    return bytes;
}


static void (*vt_proc)();
static caddr_t vt_data;
static struct itimerval vt_saved_timer;

/* ARGSUSED */
static void
sun_sigvtalrm(sig, code, scp)
    int             sig, code;
    struct sigcontext *scp;
{
#ifdef notdef
    extern int      timeout_ticks, timeout_value;

    if (--timeout_ticks == 0) {
        timeout_ticks = timeout_value;
#ifndef	FULLDEBUG
	/* If you turn on full debugging,  things run MUCH slower */
	/* don't let the X interpreter time out */
        if (current_process && !current_process->donttimeout)
            current_process->error_code = timeout_error_code;
#endif
    }

#endif 
    
    if (vt_proc != NULL) {
        (*vt_proc)(vt_data);
    }

#ifdef SYSVR4
    sig_VTALRM_cache = signal(SIGVTALRM, sun_sigvtalrm);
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

int
osi_open_pipe(name, tochild, fromchild)
    char       *name;
    PSFILE    **tochild,
              **fromchild;
{
    int         err = 0;
    int         pid;
    int         rfd[2];         /* read w/r to the child */
    int         wfd[2];         /* write w/r to the child */
    
    disable_virtual_timer();

    *tochild = *fromchild = 0;
    if (pipe(rfd) < 0 || pipe(wfd) < 0) {
	/* BUG: osi_open_pipe loses read pipes when error getting write pipes */
        enable_virtual_timer();
        return -1;
    }

    if ((pid = vfork()) < 0) {
        closepipes(rfd, wfd);
	enable_virtual_timer();
        return -1;              /* out of swap, proc table full */
    }

    if (pid == 0) {
        if (dup2(rfd[READ], 0) < 0 || dup2(wfd[WRITE], 1) < 0) {
            perror("pipeopen");
            exit(1);
        }
        closepipes(rfd, wfd);
        execl("/bin/sh", "sh", "-c", name, 0);
        err = -1;               /* couldn't exec /bin/sh */
        _exit(0252);
    }

    enable_virtual_timer();

    if (err == 0) {
        if (close(rfd[READ]) < 0 || close(wfd[WRITE]) < 0)
            perror("pipeopen");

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
            err = -1;           /* no memory */
        }
    }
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

    if (strlen(absfn) > PATHLIMIT - 3) {
        fd = -2;
        goto done;
    }

    strcat(absfn, ".Z");
    if ((fd = open(absfn, 0)) < 0) {
        fd = -1;
        goto done;
    }

    if (pipe(pipefd) < 0 || (pid = vfork()) < 0) {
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
        execlp("zcat", "zcat", 0);
        write(2, "readcanvas: ", 13);
        switch (errno) {
        case ENOMEM:
            write(2, "not enough memory\n", 19);
            break;
        case ENOENT:
            write(2, "can't find zcat\n", 17);
            break;
        }
        exit(1);
    }

    close(pipefd[1]);
    close(fd);
    fd = pipefd[0];

done:
    DEALLOCATE_LOCAL(absfn);
    return fd;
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
#ifndef NOUNIXSOCKETS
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
	    if (fcntl(fd, F_SETFL, FNDELAY) == -1)
		perror("socket fcntl");	/* XXX - this is a BUG! */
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
                int     err, sock;
                char    foo[1];

                sock = socket(AF_UNIX, SOCK_DGRAM, 0);
		if (errno == EMFILE) {
                  /* we ran out of fds. The listener is trying to save
                     itself. Let us help it. */
                  (void) unlink(unsock.sun_path);
                  (void) close(sock);
                } else {
                  err = sendto(sock, foo, 1, 0, &unsock,
                               sizeof(struct sockaddr_un));
                  if (err)      {
                    switch(errno)       {
                    case        ECONNREFUSED:
                        /* Unlink any old left-over socket */
                        (void) unlink(unsock.sun_path);
                        (void) close(sock);
                        break;
                    case        EPROTOTYPE:
                    default:
                        (void) close(sock);
                        /* fake error to look like what we want */
                        errno = EADDRINUSE;
                        goto bad_socket;
                    }
		  }
                }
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
  	    if (bind(fd, (struct sockaddr *) & unsock, namelen + 2))
  		goto bad_socket;
  	    if (listen(fd, 100))
  		goto bad_socket;
  	    *inf = psio_fdopen(fd, "r");
	}

    }
    else 
#endif
    if (*p == 'X') {   /* this is a DNI logical link */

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

    else if (*p && (fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP)) > 0) {
	struct sockaddr_in addr;
	char       *hostname;
	long        strtol();
	int mi = 1;

	/* Must be a TCP port */
	memset((char *) &addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	if ((addr.sin_port = htons((unsigned short) strtol(p, &hostname, 10))) != 0) {
	    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, (char *)0, 0) < 0)
		perror("setsockopt");

#ifdef TCPNODELAY
              if (setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &mi, sizeof(int)))            
                perror("setsockopt: NO-DELAY");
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
		memcpy((char *) &addr.sin_addr, (char *) hp->h_addr, (int) hp->h_length);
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

union genericaddr {
    struct sockaddr	generic;
    struct sockaddr_in	internet;
#ifndef NOUNIXSOCKETS
    struct sockaddr_un	nuxi;
#endif
};

int
accept_connect(ps, fname)
PSFILE *ps;
char *fname;
{
    union genericaddr addr;
    int         namelen = sizeof addr;
    int         fd;
    int         s = ps->file;

    if (psio_dnimode(ps)) {                     /* is this a DNI connection */
	struct ses_io_type sesopts;
	static SessionData sd= {0, {0, ""}};     /* client acceptance data unnecessary */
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
    else {
    	memset((char *) &addr, 0, sizeof addr);
    	fd = accept(s, (struct sockaddr *)&addr, &namelen);
    	if (fd < 0) {
	    perror("X11/NeWS:");
            return(-1);
    	} else switch (addr.generic.sa_family) {
#ifndef NOUNIXSOCKETS
	    case AF_UNSPEC:
	    case AF_UNIX:
	    if (verbose)
	    	(void) fprintf(stderr,
		"accept(%d, 0x%x, %d) => fd %d len %d [%d,%s]\n",
		s, &addr, sizeof addr, fd, namelen, addr.nuxi.sun_family,
		addr.nuxi.sun_path);
	    break;
#endif
	    case AF_INET:
	    break;
	    default:
	    (void) fprintf(stderr,
		"Bad address family %d\n", addr.generic.sa_family);
	    break;
    	}
    	if (fd >= maximum_fd)
            maximum_fd = fd + 1;
    
    	if (fcntl(fd, F_SETFD, 1) < 0)
	    perror("fcntl: accept_connect setfd");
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
    register unsigned long x;
    TimeStamp	ret;
    TimeStamp	t;
    static TimeStamp  correction;
    static int doCorrection;

    /* TimeStamp and timeval structs have identical widths on Suns OS. */
    if (gettimeofday((struct timeval *)&ret, 0) < 0)
        perror("gettimeofday");

    /* ret.wsec = ret.wsec; */
    ret.fsec /= USEC_PER_FSEC;

    if (doCorrection)
        ret = AddTimeStamps(&ret, &correction);

    /*
     * If time goes backward, the server will freeze. If this happens,
     * capture a new correction value. 
     */
    if (CompareTimeStamps(&ret, &currentTime) == EARLIER) {
	++doCorrection;		     /* Increment useful for debug counting? */
	t = SubTimeStamps(&currentTime, &ret);		/* Distance back */
	correction = AddTimeStamps(&correction, &t);	/* New correction */
	ret = AddTimeStamps(&ret, &correction);		/* Do correction */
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


#ifndef NOUNIXSOCKETS
#ifndef X_UNIX_PATH
#define X_UNIX_PATH "/tmp/.X11-unix/X"
#endif /* X_UNIX_PATH */
#endif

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

    memset((char *) &addr, 0, sizeof(addr));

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

#ifndef NOUNIXSOCKETS
    case AF_UNSPEC:
    case AF_UNIX:
        return addr.nuxi.sun_path;
#endif

    default:
        return NULL;
    }
#else
#ifndef NOUNIXSOCKETS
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
    } else
#endif
    {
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

    if (psio_dnimode(ps_file)) {
        OpenBlock opblk;

        /* shouldn't block.  asyncronous i/o was set for this reason */

        if (ioctl(fd, SES_GET_AI, &opblk) < 0)
            return NULL;

        return opblk.op_node_name;
    } else {
        union genericaddr addr;
        int namelen;
        register struct hostent *h;
        char inetaddr[30];

        namelen = sizeof addr;

        memset((char *) &addr, 0, sizeof(addr));

        if (getpeername(fd, (struct sockaddr *) &addr, &namelen) < 0)
            return NULL;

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

            return h->h_name;

#ifndef NOUNIXSOCKETS
        case AF_UNSPEC:
        case AF_UNIX:
            /*
             * The next line might give more useful semantics!
	     * return addr.nuxi.sun_path;
             */
            return my_hostname;
#endif

        default:
            return NULL;
        }
#else
#ifndef NOUNIXSOCKETS
        if (addr.generic.sa_family == 0
                || addr.generic.sa_family == AF_UNIX) {
            /*
             * This is horrible.  We cannot get the path from the socket,  so
             * the best we can do is to return what we think the answer
             * should be to support X11.  We assume that this primitive is
             * used only to support authentication......
             */
            return my_hostname;
        } else 
#endif
        {
            int i;
            char *h_name = 0;

            strcpy(inetaddr, inet_ntoa(addr.internet.sin_addr));
            for (i = 0; (i < next && i < MAX_ENTRIES); i++) {
                if (strcmp(hosts_cache[i].inet_num, inetaddr) == 0) {
                    h_name = hosts_cache[i].name;
                    break;
                }
            }
            if (!h_name) {
                if ((h = gethostbyaddr((char *) &addr.internet.sin_addr,
                                       sizeof addr.internet.sin_addr,
                                       addr.internet.sin_family)) == 0)
                    return NULL;

                strcpy(hosts_cache[next].inet_num, inetaddr);
                strcpy(hosts_cache[next].name, h->h_name);

                if (next < (MAX_ENTRIES - 1)) {
                    next++;
                } else {
                    for (i = 0; i < next; i++) {
                        memcpy((char *) &(hosts_cache[i]),
                              (char *) &(hosts_cache[i + 1]),
                              sizeof(struct hosts_entry));
                    }
                }

                h_name = h->h_name;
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
        return hlist_pntr->h_name;
    } else if (index > 0) {
        return hlist_pntr->h_aliases[index-1];
    } else {
        return NULL;
    }
}


int
osi_spawn_process(sp, len)
    register char  *sp;
{
    char            combuf[400];
    char           *args[100];
    register char  *dp;
    register char **ap;
    register        cnt;
    int             err = 0;

    if (len <= 0)    /* Don't fork null process */
      return 1;

    cs_cursorin ();
    for (dp = sp, cnt = len; --cnt >= 0; dp++)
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
	    cnt = -1;
	}

    ap = args;
    if (cnt == -1) {		/* no special characters, don't invoke the
				 * shell */
	dp = combuf;
	while (len > 0 && ap < &args[sizeof args / sizeof args[0] - 1]) {
	    *ap++ = dp;
	    while (dp < combuf + sizeof combuf - 1 && *sp > ' ' && --len >= 0)
		*dp++ = *sp++;
	    *dp++ = 0;
	    while (*sp <= ' ' && --len >= 0)
		sp++;
	}
    } else {
	static char    *shell;

	(void) strncpy(combuf, sp, len);
	combuf[len] = 0;
	if (shell == 0 && (shell = (char *) getenv("SHELL")) == 0)
	    shell = "/bin/sh";
	*ap++ = shell;
	*ap++ = "-c";
	*ap++ = combuf;
    }

    *ap++ = 0;

    disable_virtual_timer();

    if (vfork() == 0) {
#ifdef SYSV
	if (setpgrp() < 0)
#else
	if (setpgrp(0, getpid()) < 0)
#endif
	    perror("setpgrp"); 
	if (close(0) < 0)
	    perror("close");
	if (open("/dev/null", O_RDWR, 0) < 0)
	    perror("open");
	if ((int) signal(SIGPIPE, SIG_DFL) < 0)
            perror("signal: SIGPIPE");
        if ((int) signal(SIGFPE, SIG_DFL) < 0)
            perror("signal: SIGFPE");
	execvp(args[0], args); 
	/*
	 * Beware: I'm depending on vfork semantics to propagate the error
	 * code.
	 */
	err = 1;
	_exit(0252);
    }

    enable_virtual_timer();

    return err;
}


int
osi_svenv_get (screen, str, length)
SCREENINFO      screen;
char            **str;
int             *length;
{
	*str = NULL;
        return 1;
}


void
osi_svenv_setserver (envdata)
char    *envdata;
{
}

#ifdef notdef
extern char **environ;

/*
 * Enumerate all the directories in the font path and push the names of all
 * font family files onto the PostScript stack.  Font family files are
 * identified by their extension: .ffam, .ffa or .ff
 */
static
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
		register int n = strlen(ent->d_name);
		register int l = n;
		char fullname[300];
		register char *ffs;

		d = &ent->d_name[n];
		while (--n >= 0 && *--d != '.');
		if (n < 0 || l - n < 3 || l - n > 5)
		    continue;
		for (ffs = ".ffam"; n < l; n++)
		    if (*d++ != *ffs++)
			break;
		if (n != l)
		    continue;
		if (ee->optop >= ee->overflow && grow_stack(ee, 1) < 0) {
		    ee->error_code = stackoverflow_error_code;
		    closedir(dir);
		    return;
		}
		(void) sprintf(fullname, "%s/%.*s", buf, l, ent->d_name);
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
 
#ifdef SYSVR4
    pagesize = sysconf(_SC_PAGESIZE);
#else
    pagesize = getpagesize();
#endif
    memlen = pagesize * ((memlen + pagesize -1) / pagesize);
 
    if ((fd = open(absfn, O_RDWR, 0666)) <0)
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
 
#ifdef SYSVR4
    pagesize = sysconf(_SC_PAGESIZE);
#else
    pagesize = getpagesize();
#endif
    memlen = pagesize * ((memlen + pagesize - 1) / pagesize);
 
    if (msync(buf, memlen, MS_INVALIDATE) < 0)
        return(-1);
    if (munmap(buf, memlen) < 0)
        return(-1);
 
    return(0);
}

#ifndef DEBUG
/* ARGSUSED */
static void
CatastrophicSignalHandler(sig, code, scp)
	int sig;
	int code;
	struct sigcontext *scp;
{

    /*
     * REMIND: string in this function really should be in read-only text.
     */
    char *errmsg1 = "\nXNeWS:  internal error detected (";
    char *errmsg2 = ").\n\tReport this problem to a knowledgeable person.\n";

    restore_keyboard();

    write(2, errmsg1, strlen(errmsg1));
    switch (sig) {
    case SIGBUS: write(2, "SIGBUS ", 6); break;
    case SIGSEGV: write(2, "SIGSEGV ", 7); break;
    }
    write(2, errmsg2, strlen(errmsg2));

    abort();
    exit(1);
}

#endif

/* ARGSUSED */
static void
SIGTERMHandler(sig, code, scp)
        int sig;
        int code;
        struct sigcontext *scp;
{
    restore_keyboard();
    exit(0);
}

/* ARGSUSED */
static void
SIGHUPHandler(sig, code, scp)
        int sig;
        int code;
        struct sigcontext *scp;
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

initialize_sunOSI()
{
    initialize_sundev();
    news_pid = getpid();

    if ((int) signal(SIGCHLD, reaper) < 0)
	perror("signal: SIGCHLD");
    if ((int) signal(SIGPIPE, SIG_IGN) < 0)
	perror("signal: SIGPIPE");
    if ((int) signal(SIGFPE, SIG_IGN) < 0)
	perror("signal: SIGFPE");

#ifndef DEBUG
    if ((int) signal(SIGBUS, CatastrophicSignalHandler) < 0)
	perror("signal: SIGBUS");
    if ((int) signal(SIGSEGV, CatastrophicSignalHandler) < 0)
	perror("signal: SIGSEGV");
#endif

    if ((int) signal(SIGTERM, SIGTERMHandler) < 0)
        perror("signal: SIGTERM");

    if ((int) signal(SIGHUP, SIGHUPHandler) < 0)
        perror("signal: SIGHUP");

    if (gethostname(my_hostname, sizeof my_hostname) < 0)
	perror("gethostname");
    my_hostname[sizeof my_hostname - 1] = 0;

    /* fill hosts <-> inet addr cache */
    {
      struct sockaddr_in addr;

      hlist_pntr = gethostbyname("localhost");
      if (hlist_pntr != NULL) {
        memcpy((char *)&addr.sin_addr, (char *) hlist_pntr->h_addr, 
            (int)hlist_pntr->h_length);
        strcpy(hosts_cache[next].inet_num,inet_ntoa(addr.sin_addr));
        strcpy(hosts_cache[next++].name, hlist_pntr->h_name);
      }

      hlist_pntr = gethostbyname(my_hostname);
      if (hlist_pntr != NULL) {
        memcpy((char *)&addr.sin_addr, (char *) hlist_pntr->h_addr,
            (int)hlist_pntr->h_length);
        strcpy(hosts_cache[next].inet_num,inet_ntoa(addr.sin_addr));
        strcpy(hosts_cache[next++].name, hlist_pntr->h_name);
      }
    }
}

#endif /* EVQ|NEWS_ONLY */



