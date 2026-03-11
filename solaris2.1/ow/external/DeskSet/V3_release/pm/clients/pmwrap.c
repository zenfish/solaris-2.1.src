#ident	"@(#)pmwrap.c	1.7	91/07/02 SMI"

/*
 *************************************************************************
 * Title:	"Wrap" a Process Manager handler around a process
 * File:	pmwrap.c
 *
 * Copyright (c) 1990 Sun Microsystems, Inc.
 *************************************************************************
 */

#include <signal.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <stdio.h>
#include <X11/Xlib.h>
#include <pm/pm_proto.h>
#include <pm/pm_client.h>

/* pmwrap -n "Name" -o "Owner" command args */

static char *ProgramName;
int         TaskState;
int	    NewState = 0;
int	    PID;

void
commandFunc(task, command)
    Pm_task     *task;
    char        command;
{
    if (command == TASK_CMD_CANCEL)
	kill(PID, SIGTERM);
    else if (command == TASK_CMD_SUSPEND)
	kill(PID, SIGSTOP);
    else if (command == TASK_CMD_CONTINUE) {
	kill(PID, SIGCONT);
	TaskState = TASK_RUNNING; /* This appears to be required. */
	NewState = 1;
    }
}

static void
usage()
{
    fprintf(stderr,
	    "Usage: %s: -n \"Name\" -o \"Owner\" command args\n",
	    ProgramName);
}

static void
sigchild(sig)
    int         sig;
{
    int         status;

#ifdef SVR4
    pid_t	pid;

    while ((pid = waitpid((pid_t) -1, &status,
			  WNOHANG|WUNTRACED|WCONTINUED)) > 0) {
#else
    int         pid;

    while ((pid = wait3(&status, WNOHANG|WUNTRACED, (struct rusage *) 0)) > 0) {
#endif
	if (WIFSTOPPED(status)) {
	    TaskState = TASK_SUSPENDED;
	} else if (WIFEXITED(status)) {
	    TaskState = TASK_COMPLETED;
	} else if (WIFSIGNALED(status)) {
	    TaskState = TASK_CANCELLED;
	} else {
	    TaskState = TASK_RUNNING;
	}
	NewState = 1;
    }
}

int
main(argc, argv, envp)
    int         argc;
    char      **argv;
    char      **envp;
{
    char       *taskName = "Sample Task";
    char       *ownerName = "pmwrap";
    int         c;
    extern char *optarg;
    extern int  optind;
    int         writefd[2];	/* Child's stdout. */
    Pm_task_manager *pm;
    Pm_task     *task;
    Display    *dpy;
    Window      w;

    ProgramName = argv[0];

    while ((c = getopt(argc, argv, "n:o:")) != -1) {
	switch (c) {
	case 'n':
	    taskName = optarg;
	    break;
	case 'o':
	    ownerName = optarg;
	    break;
	case '?':
	    usage();
	    exit(1);
	    break;
	}
    }

    if (optind == argc) {
	usage();
	exit(1);
    }
    dpy = XOpenDisplay((char *) 0);

    w = XCreateSimpleWindow(dpy, DefaultRootWindow(dpy),
			    0, 0, 1, 1, 0,
			    BlackPixel(dpy, 0), BlackPixel(dpy, 0));

    XSync(dpy, True);

    pm = pm_create_manager(SUN_BACKGROUND_TASK_MANAGER,
			   ownerName, 0, commandFunc, 0);
    if (!pm)
	exit(1);

    pm_set_manager_x_attrs(pm, dpy, w);
    pm_connect_manager(pm, PM_CONNECTION_WAIT);

    if (pm_connection_status(pm) != PM_CONNECTED) {
	fprintf(stderr, "pmwarp: no Process Manager\n");
	exit(1);
    }

    task = pm_create_task(pm, 42, taskName);
    pm_set_task_state(task, TASK_RUNNING, TASK_CAN_CANCEL|TASK_CAN_SUSPEND);
    TaskState = TASK_RUNNING;

    if (pipe(writefd) < 0) {
	perror("pmwrap: pipe");
	exit(1);
    }
    (void) signal(SIGCHLD, sigchild);

#define READ 0
#define WRITE 1

    PID = fork();

    if (PID == -1) {		/* Error */
	perror("pmwrap: fork");
	exit(1);
    } else if (PID == 0) {	/* Child */
	if ((dup2(writefd[WRITE], 1) < 0) || (dup2(writefd[WRITE], 2) < 0)){
	    perror("pmwrap: dup2");
	    exit(1);
	}
	setpgrp(0, getpid());
	execvp(argv[optind], argv + optind);
	exit(1);
    }

    while (1) {
	struct timeval tv;
	fd_set      fdmask;
	char        buf[BUFSIZ];
	int         n;
	int	    maxfd;
	int  	    pmfd = pm_fd(pm);

	if (NewState) {
	    NewState = 0;
	    if (TaskState == TASK_RUNNING)
		pm_set_task_state(task, TASK_RUNNING,
				 TASK_CAN_CANCEL|TASK_CAN_SUSPEND);
	    else if (TaskState == TASK_SUSPENDED)
		pm_set_task_state(task, TASK_SUSPENDED,
				 TASK_CAN_CANCEL|TASK_CAN_CONTINUE);
	    else if (TaskState == TASK_CANCELLED) {
		pm_set_task_state(task, TASK_CANCELLED, 0);
		break;
	    } else if (TaskState == TASK_COMPLETED) {
		pm_set_task_state(task, TASK_COMPLETED, 0);
		break;
	    } else if (TaskState == TASK_FAILED) {
		pm_set_task_state(task, TASK_FAILED, 0);
		break;
	    }
	}

	FD_ZERO(&fdmask);
	FD_SET(pmfd, &fdmask);
	FD_SET(writefd[READ], &fdmask);
	tv.tv_sec = 5;
	tv.tv_usec = 0;

	maxfd = writefd[READ];
	if (pmfd > maxfd)
	    maxfd = pmfd;

	if (select(maxfd + 1, &fdmask, 0, 0, &tv) > 0) {
	    if (FD_ISSET(writefd[READ], &fdmask)) {
		n = read(writefd[READ], buf, sizeof(buf) - 1);
		if (n >= 0) {
		    buf[n] = '\0';
		    pm_log_entry(task, (struct timeval *) 0, 0, buf);
		}
	    }
	    if (FD_ISSET(pmfd, &fdmask))
		pm_dispatch(pm);
	}
    }

    pm_destroy_task(task);
    pm_destroy_manager(pm);

    exit(0);
}
