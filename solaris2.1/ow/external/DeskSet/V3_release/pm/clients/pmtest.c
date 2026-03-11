#ifndef lint
static char sccsid[] = "@(#)pmtest.c	1.3 1/25/91 SMI";
#endif /* lint */

/*
 *************************************************************************
 * Title:	
 * File:	pmtest.c
 * Date:	Thu Dec 13 16:34:17 1990
 * Author:	Tom Wood
 * SCCS:	@(#)pmtest.c	1.3 1/25/91 16:14:09
 * State:	Under development--your mileage may vary
 *
 * Copyright (c) 1990 Sun Microsystems, Inc.
 *************************************************************************
 */

#include <stdio.h>
#include <sys/time.h>
#include <X11/Xlib.h>
#include <pm/pm_proto.h>
#include <pm/pm_client.h>

int Running = 1;
int Counter = 0;

void
commandFunc(task, command)
    Pm_task *task;
    char command;
{
    if (command == TASK_CMD_CANCEL) {
	pm_set_task_state(task, TASK_CANCELLED, 0);
	pm_destroy_task(task);
	Running = 0;
    } else if (command == TASK_CMD_SUSPEND) {
	pm_set_task_state(task, TASK_SUSPENDED, 
			  TASK_CAN_CONTINUE|TASK_CAN_CANCEL);
    } else if (command == TASK_CMD_CONTINUE) {
	pm_set_task_state(task, TASK_RUNNING,
			 TASK_CAN_SUSPEND|TASK_CAN_CANCEL|TASK_CAN_RESTART);
    } else if (command == TASK_CMD_RESTART) {
	Counter = 0;
	pm_set_task_state(task, TASK_RUNNING,
			 TASK_CAN_SUSPEND|TASK_CAN_CANCEL|TASK_CAN_RESTART);
    }
}

void
connectionFunc(manager, status)
    Pm_task_manager *manager;
    Pm_connection_status status;
{
    fprintf(stderr, "pmtest: connection status = %d\n", status);
}

main (argc, argv)
    int argc;
    char **argv;
{
    Pm_task_manager *tm;
    Pm_task *task;
    int i = 0;

    tm = pm_create_manager(SUN_BACKGROUND_TASK_MANAGER, "pmtest",
			   connectionFunc, commandFunc, (Pm_call_back) 0);
    if (!tm)
	exit(1);

    pm_connect_manager(tm, PM_CONNECTION_WAIT);

    if (pm_connection_status(tm) != PM_CONNECTED) {
	fprintf(stderr, "pmtest: no Process Manager\n");
	exit(1);
    }

    task = pm_create_task(tm, 42, "Simple Task");
    pm_set_task_state(task, TASK_RUNNING,
		      TASK_CAN_CANCEL|TASK_CAN_SUSPEND|TASK_CAN_RESTART);
    pm_log_entry(task, (struct timeval *) 0, 0, "Welcome from task 42");

    while (Running) {
	struct timeval tv;
	fd_set      fdmask;

	char	buf[256];

	if (! Running)
	    break;

	FD_ZERO(&fdmask);
	FD_SET(pm_fd(tm), &fdmask);
	
	tv.tv_sec = 5;
	tv.tv_usec = 0;

	switch (select(pm_fd(tm) + 1, &fdmask, 0, 0, &tv)) {

	case 1:
	    pm_dispatch(tm);
	    break;

	case -1:
	    perror("select");
	    break;

	case 0:
	    if (pm_task_state(task) == TASK_RUNNING) {
		sprintf(buf, "Hello ..... %d", Counter);
		pm_log_entry(task, (struct timeval *) 0, 0, buf);
		if (Counter++ > 5) {
		    pm_set_task_state(task, TASK_COMPLETED, 0);
		    pm_destroy_task(task);
		    Running = 0;
		}
	    }
	    break;

	default:
	    break;
	}
    }

    pm_destroy_manager(tm);
}
