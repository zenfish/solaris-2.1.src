/*      @(#)pm_client.h	1.3 05 Feb 1991 SMI      */

/*
 *	(c) Copyright 1990 Sun Microsystems, Inc. Sun design patents 
 *	pending in the U.S. and foreign countries. See LEGAL NOTICE 
 *	file for terms of the license.
 */

/*
 * Private definitions for the PM client side.
 */

struct _Pm_task_manager {
    char * tm_name;
    char * tm_class;
    char * tm_proc_id;		/* My proc id. */
    char * tm_session;		/* ToolTalk session. */
    int tm_fd;			/* ToolTalk file descriptor. */
    Tt_message tm_register_msg;	/* Outgoing register message; */
    struct _Pm_task * tm_tasks;		/* List of tasks. */
    Display * tm_display;	/* X11 display. */
    Window tm_window;		/* Unmapped window used for destroy 
				   notification */
    Pm_connection_status tm_connection;
    Pm_call_back tm_task_func;
    Pm_call_back tm_connection_func;
    Pm_call_back tm_other_msg_func;
};

struct _Pm_task {
    Pm_task_id task_id;
    Pm_task_state task_state;
    Pm_task_capabilities task_capabilities;
    char * task_name;
    Pm_task_manager * task_manager;
    struct _Pm_task_private * task_private;
    Bool task_registered;
    struct _Pm_task * task_next;
};
