#ident "@(#)psm.c	1.10 09 Jul 1991 SMI"

/*
 Copyright (c) 1990, Sun Microsystems, Inc.  RESTRICTED RIGHTS LEGEND:
 Use, duplication, or disclosure by the Government is subject to
 restrictions as set forth in subparagraph (c)(1)(ii) of the Rights in
 Technical Data and Computer Software clause at DFARS 52.227-7013 and
 in similar clauses in the FAR and NASA FAR Supplement.
*/

#include <sys/time.h>
#include <signal.h>
#include <string.h>
#include <stdio.h>
#include <X11/Xlib.h>
#include <pm/pm_proto.h>
#include <pm/pm_client.h>
#include "psm.h"

#define N_PROCESSES 256

Pm_task_manager *PM;
Process_t  *Procs[N_PROCESSES];
int         NProcs = 0;
int         ProcsSorted = 0;
char        ps_command[256] = "ps";
int         kill_enabled = 0;
int	    debug_enabled = 0;
int	    timeout = 30;

void
TaskFunc(task, command)
    Pm_task    *task;
    char        command;
{
    int         pid;

    if (!kill_enabled)
	return;

    pid = pm_task_id(task);

    switch (command) {
    case TASK_CMD_CANCEL:
	kill(pid, SIGTERM);
	pm_set_task_state(task, TASK_CANCELLED, 0);
	if (debug_enabled)
	    fprintf(stderr, "psm: cancelled process %d\n", pid);
	break;

    case TASK_CMD_SUSPEND:
	kill(pid, SIGSTOP);
	pm_set_task_state(task, TASK_SUSPENDED,
			  TASK_CAN_CANCEL | TASK_CAN_CONTINUE);
	if (debug_enabled)
	    fprintf(stderr, "psm: suspended process %d\n", pid);
	break;

    case TASK_CMD_CONTINUE:
	kill(pid, SIGCONT);
	pm_set_task_state(task, TASK_RUNNING,
			  TASK_CAN_SUSPEND | TASK_CAN_CANCEL);
	if (debug_enabled)
	    fprintf(stderr, "psm: continued process %d\n", pid);
	break;

    case TASK_CMD_RESTART:
	kill(pid, SIGHUP);
	if (debug_enabled)
	    fprintf(stderr, "psm: restarted process %d\n", pid);
	break;

    default:
	break;
    }
}



Process_t  *
NewProcess(pid, name)
    int         pid;
    char       *name;
{
    Process_t  *proc = NEW(Process_t);

    proc->pid = pid;
    proc->name = NEWSTR(name);

    proc->dead = 0;
    proc->changed = 1;
    proc->new = 1;

    proc->task = pm_create_task(PM, pid, name);

    return proc;
}

void
InsertProc(p)
    Process_t  *p;
{
    if (NProcs < N_PROCESSES) {
	Procs[NProcs++] = p;
	ProcsSorted = False;
    }
}

void
FreeProcess(p)
    Process_t  *p;
{
    free(p->name);
    if (p->task)
	pm_destroy_task(p->task);
    free(p);
}


void
RemoveProc(i)
    int         i;
{
    FreeProcess(Procs[i]);
    Procs[i] = Procs[NProcs - 1];
    Procs[NProcs - 1] = 0;
    NProcs--;
    ProcsSorted = False;
}

static int
compareProcess(p1, p2)
    Process_t **p1;
    Process_t **p2;
{
    return (*p1)->pid - (*p2)->pid;
}

Process_t  *
FindProcess(pid)
    int         pid;
{
    Process_t   template;
    Process_t  *tptr = &template;
    template.pid = pid;

    if (ProcsSorted) {
	char       *retval = (char *) bsearch(&tptr, Procs, NProcs,
					sizeof(Process_t *), compareProcess);
	if (retval)
	    return *((Process_t **) retval);
	else
	    return NULL;
    } else {
	int         i;

	for (i = 0; i < NProcs; i++)
	    if (Procs[i]->pid == pid)
		return Procs[i];
    }

    return NULL;
}

void
SortProcessList()
{
    qsort(Procs, NProcs, sizeof(Process_t *), compareProcess);
    ProcsSorted = 1;
}


void
MarkAllProcsDead()
{
    int         i;

    for (i = 0; i < NProcs; i++)
	Procs[i]->dead = 1;
}

void
ScanProcs()
{
    int         i;
    int         capabilities;

    for (i = 0; i < NProcs; i++)
	if (Procs[i]->new || Procs[i]->changed) {
	    Procs[i]->new = Procs[i]->changed = 0;
	    if (kill_enabled)
		capabilities = Procs[i]->state == TASK_SUSPENDED ?
		    TASK_CAN_CONTINUE | TASK_CAN_CANCEL :
		    TASK_CAN_SUSPEND | TASK_CAN_CANCEL;
	    else
		capabilities = 0;
	    pm_set_task_state(Procs[i]->task, Procs[i]->state, capabilities);
	} else if (Procs[i]->dead) {
	    if (debug_enabled)
		fprintf(stderr, "psm: process died -- %s\n", Procs[i]->name);
	    pm_destroy_task(Procs[i]->task);
	    Procs[i]->task = 0;
	    RemoveProc(i--);
	}
}

char       *
MakeName(command, pid)
    char       *command;
    int         pid;
{
    static char buf[BUFSIZ];

    sprintf(buf, "PID %5d -- %s", pid, command);
    return buf;
}

void
UpdateProcesses()
{
    FILE       *psPipe = popen(ps_command, "r");
    char        line[BUFSIZ];
    char        state[5];
    int         pid;
    int         n;
    Process_t  *p;
    int         taskState;

    /* Throw away first line. */

    (void) fgets(line, sizeof(line), psPipe);

    MarkAllProcsDead();
    state[4] = '\0';
    while (fgets(line, sizeof(line), psPipe))
	if (sscanf(line, "%5d%*4c%4c%*7c%n", &pid, state, &n) == 2) {
	    line[strlen(line) - 1] = '\0';	/* chop off newline. */

	    if (strchr(state, 'T'))
		taskState = TASK_SUSPENDED;
	    else
		taskState = TASK_RUNNING;

	    if (p = FindProcess(pid)) {
		p->dead = 0;	/* Alive! */
		if (taskState != p->state) {
		    p->changed = 1;
		}
	    } else {
		p = NewProcess(pid, MakeName(line + n, pid));
		if (debug_enabled)
		    fprintf(stderr, "psm: new process -- %s\n", p->name);
		InsertProc(p);
	    }
	    p->state = taskState;
	}
    pclose(psPipe);

    SortProcessList();
    ScanProcs();
    SortProcessList();
}

main(argc, argv)
    int         argc;
    char      **argv;
{
    Display    *dpy;
    Window      w;
    int         c;
    extern char *optarg;
    extern int  optind;

    while ((c = getopt(argc, argv, "Dkt:")) != -1)
	switch (c) {
	case 'D':
	    debug_enabled = 1;
	    break;

	case 'k':
	    kill_enabled = 1;
	    break;

	case 't':
	    timeout = atoi(optarg);
	    break;
	    
	case '?':
/*	    usage(); */
	    break;
	}

    dpy = XOpenDisplay((char *) 0);
    w = XCreateSimpleWindow(dpy, DefaultRootWindow(dpy),
			    0, 0, 1, 1, 0,
			    BlackPixel(dpy, 0),
			    BlackPixel(dpy, 0));

    XSync(dpy, True);

    /* Open connection to Process Manager	 */
    if ((PM = pm_create_manager(SUN_UNIX_TASK_MANAGER, "Unix",
				0, TaskFunc, 0)) == NULL) {
	fprintf(stderr, "psm: pm_create_manager failed\n");
	exit(1);
    }
    pm_set_manager_x_attrs(PM, dpy, w);

    pm_connect_manager(PM, PM_CONNECTION_WAIT);
    if (pm_connection_status(PM) != PM_CONNECTED) {
	fprintf(stderr, "psm: no Process Manager!\n");
	exit(1);
    }
    UpdateProcesses();

    while (pm_connection_status(PM) == PM_CONNECTED) {
	struct timeval tv;
	fd_set      fdmask;

	FD_ZERO(&fdmask);
	FD_SET(pm_fd(PM), &fdmask);

	tv.tv_sec = timeout;
	tv.tv_usec = 0;

	switch (select(pm_fd(PM) + 1, &fdmask, 0, 0, &tv)) {
	case 1:
	    pm_dispatch(PM);
	    break;

	case -1:
	    perror("psm: select ");
	    break;

	case 0:
	    UpdateProcesses();
	    break;

	default:
	    break;
	}
    }
}
