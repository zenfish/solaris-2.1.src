#ident "@(#)pm_mgr.c	3.15 11 Jul 1991 SMI"

/*
 Copyright (c) 1990, Sun Microsystems, Inc.  RESTRICTED RIGHTS LEGEND:
 Use, duplication, or disclosure by the Government is subject to
 restrictions as set forth in subparagraph (c)(1)(ii) of the Rights in
 Technical Data and Computer Software clause at DFARS 52.227-7013 and
 in similar clauses in the FAR and NASA FAR Supplement.
*/

#include <string.h>
#include <assert.h>
#include <stdio.h>
#include <X11/Xlib.h>
#include <tt_c.h>
#include <pm_private/pm.h>
#include <pm/pm_proto.h>
#include "pm_database.h"
#include "pm_mgr.h"
#include "pm_utils.h"
#include "pm_messages.h"

#ifdef __STDC__
int _tt_string_list_decode(const unsigned char *, int, char ***);
#else
extern int _tt_string_list_decode();
#endif

extern Display *pm_Display;

int         pm_LogFileFD;
char       *pm_LogFileName;
int         pm_ActionFlags = DEFAULT_ACTION_FLAGS;

/* Build some tables to map between strings and enums. */

struct string_map {
    char       *key;
    int         value;
};

static struct string_map messageMap[] = {
    SUN_PM_REGISTER, PM_MSG_REGISTER,
    SUN_PM_UNREGISTER, PM_MSG_UNREGISTER,
    SUN_PM_REGISTER_TASK, PM_MSG_REGISTER_TASK,
    SUN_PM_UNREGISTER_TASK, PM_MSG_UNREGISTER_TASK,
    SUN_PM_SET_TASK_ATTRS, PM_MSG_SET_TASK_ATTRS,
    SUN_PM_LOG, PM_MSG_LOG,
    0, PM_MSG_UNKNOWN,
};

static struct string_map ownerAttrMap[] = {
    SUN_PM_MANAGER_ATTR_NAME, OWNER_ATTR_NAME,
    SUN_PM_MANAGER_ATTR_X_WINDOW_ID, OWNER_ATTR_X_WINDOW_ID,
    0, OWNER_ATTR_UNKNOWN
};

static struct string_map taskAttrMap[] = {
    SUN_PM_TASK_ATTR_NAME, TASK_ATTR_NAME,
    SUN_PM_TASK_ATTR_STATE, TASK_ATTR_STATE,
    SUN_PM_TASK_ATTR_OPERATIONS, TASK_ATTR_OPERATIONS,
    0, TASK_ATTR_UNKNOWN
};

static struct string_map taskStateMap[] = {
    SUN_PM_TASK_STATE_RUNNING, TASK_STATE_RUNNING,
    SUN_PM_TASK_STATE_SUSPENDED, TASK_STATE_SUSPENDED,
    SUN_PM_TASK_STATE_UNKNOWN, TASK_STATE_UNKNOWN,
    0, 0
};

static struct string_map taskCapMap[] = {
    SUN_PM_CANCEL_TASK, TASK_CAN_CANCEL,
    SUN_PM_RESTART_TASK, TASK_CAN_RESTART,
    SUN_PM_CONTINUE_TASK, TASK_CAN_CONTINUE,
    SUN_PM_FINISH_TASK, TASK_CAN_FINISH_NOW,
    SUN_PM_SUSPEND_TASK, TASK_CAN_SUSPEND,
    0, 0
};

/* Given a string, search a map for the matching enum. */

int
search_map_by_key(map, key)
    struct string_map *map;
    char       *key;
{
    while (map->key) {
	if (strcmp(map->key, key) == 0)
	    return map->value;
	map++;
    }

    return map->value;
}

Pm_task_capabilities
parse_capabilities(s)
    char *s;
{
    char *p;
    Pm_task_capabilities cap = 0;
    int i;

    p = strtok(s, ":");

    while (p) {
	cap |= search_map_by_key(taskCapMap, p);
	p = strtok(NULL, ":");
    }

    return cap;
}    


/* Some ToolTalk error checking routines. */

Tt_status
check_status(msg, status)
    char       *msg;
    Tt_status   status;
{
    if (status != TT_OK) {
	fprintf(stderr, "%s: ToolTalk error--%s\n",
		msg,
		tt_status_message(status));
	tt_close();		/* Debugging. */
	exit(1);
    }
    return status;
}

static      Tt_status
check_pointer(msg, s)
    char       *msg;
    char       *s;
{
    return check_status(msg, tt_pointer_error(s));
}

static
check_arg_type(msg, m, arg, type)
    char *msg;
    Tt_message m;
    int arg;
    char *type;
{
    char * mtype;
    int mark;

    mark = tt_mark();
    mtype = tt_message_arg_type(m, arg);
    if (strcmp(mtype, type) != 0) {
	fprintf(stderr, "%s: type mismatch.  Wanted %s, got %s\n",
		msg, type, mtype);
    }
    tt_release(mark);
}

/* Become the Process Manager; need to ensure that only one is running! */

int
pm_BecomeProcessManager()
{
    int         fd;
    char       *s;
    char       *session;

    if (pm_XOwnSelection()) {
	(void) check_pointer("tt_open", s = tt_open());

	(void) check_status("tt_ptype_declare",
			    tt_ptype_declare(SUN_PROCESS_MANAGER));
	(void) check_pointer("tt_default_session", session = tt_default_session());
	(void) check_status("tt_session_join", tt_session_join(session));

	return tt_fd();
    } else {
	errorNotice(EGET("There is already a Process Manager running"));
	/* NOTREACHED */
    }
}

Pm_message
pm_WhichMessage(m)
    Tt_message  m;
{
    Pm_message  retval;
    char       *op;
    int         mark;

    mark = tt_mark();
    op = tt_message_op(m);
    check_pointer("WhichMessage:tt_message_op", op);
    retval = (Pm_message) search_map_by_key(messageMap, op);

    tt_release(mark);

    return retval;
}


Pm_owner_attr
pm_WhichOwnerAttr(attr)
    char       *attr;
{
    return (Pm_owner_attr) search_map_by_key(ownerAttrMap, attr);
}

Pm_task_attr
pm_WhichTaskAttr(attr)
    char       *attr;
{
    return (Pm_task_attr) search_map_by_key(taskAttrMap, attr);
}


int
pm_TaskAttrs(m, namep, statep, capsp, flagsp)
    Tt_message  m;
    char      **namep;
    Pm_task_state      *statep;
    Pm_task_capabilities      *capsp;
    int      *flagsp;
{
    int         mark;
    int         bytes_len;
    unsigned char *bytes;
    char      **strings;
    int         i;

    mark = tt_mark();
    *flagsp = 0;

    check_status("pm_TaskAttrs;attrs arg",
		 tt_message_arg_bval(m, SUN_PM_REGISTER_TASK_ARG_ATTRS,
				     &bytes, &bytes_len));

    _tt_string_list_decode(bytes, bytes_len, &strings);

    i = 0;
    while (strings[i]) {
	char       *attr = strings[i];
	char       *val = strings[i + 1];

	if (!val) {
	    fprintf(stderr, "pm: bad avlist - missing val after '%s'\n",
		    attr);
	    tt_release(mark);
	    return -1;
	}
	switch (pm_WhichTaskAttr(attr)) {
	case TASK_ATTR_NAME:
	    *namep = NEWSTR(val);
	    *flagsp |= TASK_CHANGED_NAME;
	    break;

	case TASK_ATTR_STATE:
	    *statep = search_map_by_key(taskStateMap, val);
	    *flagsp |= TASK_CHANGED_STATE;
	    break;

	case TASK_ATTR_OPERATIONS:
	    *capsp = parse_capabilities(val);
	    *flagsp |= TASK_CHANGED_CAPABILITIES;
	    break;

	default:
	    fprintf(stderr, "pm: unknown attribute %s ignored\n",
		    attr);
	    break;
	}

	i += 2;
    }
    tt_release(mark);
}

int
pm_OwnerAttrs(m, namep, windowp)
    Tt_message  m;
    char      **namep;
    Window     *windowp;
{
    int         mark;
    int         bytes_len;
    unsigned char *bytes;
    char      **strings;
    int         i;

    mark = tt_mark();

    tt_message_arg_bval(m, SUN_PM_REGISTER_ARG_ATTRS, &bytes, &bytes_len);
    _tt_string_list_decode(bytes, bytes_len, &strings);

    i = 0;
    while (strings[i]) {
	char       *attr = strings[i];
	char       *val = strings[i + 1];

	if (!val) {
	    fprintf(stderr, "pm: received bad avlist\n");
	    tt_release(mark);
	    return -1;
	}
	switch (pm_WhichOwnerAttr(attr)) {
	case OWNER_ATTR_NAME:
	    *namep = NEWSTR(val);
	    break;

	case OWNER_ATTR_X_WINDOW_ID:
	    *windowp = atoi(val);
	    break;

	default:
	    fprintf(stderr, "pm: unknown attribute %s ignored\n",
		    attr);
	    break;
	}

	i += 2;
    }

    tt_release(mark);
    return 0;
}

pm_task_t  *
pm_RegisterTaskMsg(m)
    Tt_message  m;
{
    OwnerID_t   ownerID;
    int         taskID;
    Pm_task_state taskState;
    Pm_task_capabilities taskFlags;
    char       *taskName;
    pm_task_t  *task;
    pm_owner_t *owner;
    int         mark;
    int 	specified;

    mark = tt_mark();
    ownerID = (OwnerID_t) tt_message_sender(m);

    check_pointer("RegisterTaskMsg:tt_message_sender", ownerID);

    if ((owner = pm_FindOwner(ownerID)) == NULL) {
	fprintf(stderr, "pm: RegisterTask; owner '%s' not registered!\n", ownerID);
	tt_message_arg_ival_set(m, SUN_PM_REGISTER_TASK_ARG_STATUS,
			    SUN_PM_STATUS_NOT_REGISTERED);
	check_status("RegisterTaskMsg:reply-not registered", tt_message_reply(m));
	tt_release(mark);
	return NULL;
    }

    check_status("RegisterTaskMsg:tt_message_arg_ival",
		 tt_message_arg_ival(m, SUN_PM_REGISTER_TASK_ARG_TASKID, &taskID));

    pm_TaskAttrs(m, &taskName, &taskState, &taskFlags, &specified);

    if (task = pm_FindTask(owner, taskID)) {
#	ifdef DEBUG
	fprintf(stderr, "pm: RegisterTask; failed--task id %d already exists\n",
		taskID);
#	endif /* DEBUG */
	check_status("RegisterTaskMsg: status=id in use",
		     tt_message_arg_ival_set(m, SUN_PM_REGISTER_TASK_ARG_STATUS,
					     SUN_PM_STATUS_TASK_ID_IN_USE));
    } else {
	task = pm_CreateTask(owner, taskID);
	pm_DefaultTaskAttrs(owner, task);
	pm_ChangeTask(task, taskName, taskState, taskFlags, specified);

	task->task_msgFlags = TASK_SHOW_MESSAGES;
	task->task_logFileFD = pm_LogFileFD;

	check_status("RegisterTaskMsg: status=OK",
		     tt_message_arg_ival_set(m, SUN_PM_REGISTER_TASK_ARG_STATUS,
					     SUN_PM_STATUS_OK));

#	ifdef DEBUG
	fprintf(stderr, "pm: RegisterTask; created--task id %d(%s)\n",
		taskID, task->task_name);
#	endif /* DEBUG */
    }

    check_status("RegisterTaskMsg:reply", tt_message_reply(m));
    tt_release(mark);
    return task;
}


pm_owner_t *
pm_RegisterMsg(m)
    Tt_message  m;
{
    OwnerID_t   ownerID;
    char       *name = 0;
    pm_owner_t *owner;
    int         mark;
    Window      ownerWindow;

    mark = tt_mark();

    ownerID = (OwnerID_t) tt_message_sender(m);
    check_pointer("RegisterMsg:tt_message_sender", ownerID);
    ownerID = NEWSTR(ownerID);

    pm_OwnerAttrs(m, &name, &ownerWindow);
    if (ownerWindow)
	pm_XAddOwnerInterests(ownerWindow);

    owner = pm_CreateOwner(ownerID, name ? name : "Anonymous Owner");
    owner->owner_window = ownerWindow;

    if (owner) {
	tt_message_reply(m);
#       ifdef DEBUG
	fprintf(stderr, "pm: Register; registered owner %s(%s)\n",
		ownerID, owner->owner_name);
#	endif DEBUG
    } else {
	tt_message_fail(m);
#       ifdef DEBUG
	fprintf(stderr, "pm: Register; failed to register owner %s\n",
		ownerID);
#	endif DEBUG
    }

    if (name)
	pm_FreeStr(name);

    tt_release(mark);

    return owner;
}

pm_logentry_t *
pm_LogEntryMsg(m)
    Tt_message  m;
{
    OwnerID_t   ownerID;
    pm_logentry_t *log = 0;
    pm_task_t  *task;
    pm_owner_t *owner;
    int        taskID;
    struct timeval time;
    int         priority;
    char       *msg;
    int         timeSec;
    int         mark;

#ifdef DEBUG
    malloc_verify();
#endif

    mark = tt_mark();

    /* REMIND: needs some error checking!  Crack open message. */

    ownerID = (OwnerID_t) tt_message_sender(m);
    check_pointer("LogEntryMsg: tt_message_sender", ownerID);

    check_arg_type("LogEntryMsg: taskid",
		   m, SUN_PM_LOG_ARG_TASKID, TT_INT_MSG_ARG_TYPE);
    tt_message_arg_ival(m, SUN_PM_LOG_ARG_TASKID, &taskID);
    tt_message_arg_ival(m, SUN_PM_LOG_ARG_PRIORITY, &priority);
    check_status("LogEntryMsg: time argument",
		 tt_message_arg_ival(m, SUN_PM_LOG_ARG_TIME, &timeSec));

    check_arg_type("LogEntryMsg: message",
		   m, SUN_PM_LOG_ARG_MESSAGE, TT_STRING_MSG_ARG_TYPE);

    msg = tt_message_arg_val(m, SUN_PM_LOG_ARG_MESSAGE);

    if (tt_pointer_error(msg)) {
#	ifdef DEBUG
	fprintf(stderr, "pm: TT error -- %s\n",
		tt_status_message(tt_pointer_error(msg)));
#	endif /* DEBUG */
	msg = NEWSTR(EGET("<Bad log message>"));
    } else {
	msg = NEWSTR(msg);
    }

    if (owner = pm_FindOwner(ownerID)) {
	if (task = pm_FindTask(owner, taskID)) {
	    time.tv_sec = timeSec;
	    time.tv_usec = 0;

	    log = pm_CreateLogEntry(task, time, priority, msg);
	} else {
#	    ifdef DEBUG
	    fprintf(stderr, "pm: received log message for unregistered task\n");
#	    endif /* DEBUG */
	}
    } else {
#	ifdef DEBUG
	fprintf(stderr, "pm: received log message for unregistered owner\n");
#	endif /* DEBUG */
    }

#ifdef DEBUG
    malloc_verify();
#endif

    tt_release(mark);
    return log;
}

void
pm_SendTask(task, command)
    pm_task_t  *task;
    char *command;
{
    Tt_message m;
    int mark;
    pm_owner_t *owner;

#ifdef DEBUG
    malloc_verify();
#endif /* DEBUG */

    mark = tt_mark();

    owner = task->task_owner;
    m = tt_message_create();

    tt_message_class_set(m, TT_REQUEST);
    tt_message_address_set(m, TT_HANDLER);
    tt_message_handler_set(m, owner->owner_id);
    tt_message_op_set(m, command);
    tt_message_scope_set(m, TT_SESSION);
    tt_message_sender_ptype_set(m, SUN_PROCESS_MANAGER);
    tt_message_iarg_add(m, TT_IN, TT_INT_MSG_ARG_TYPE, task->task_id);

    tt_message_send(m);

    tt_message_destroy(m);	/* REMIND: what about reply? */
	
    tt_release(mark);

#ifdef DEBUG
    malloc_verify();
#endif
}

int
pm_UnregisterMsg(m)
    Tt_message  m;
{
    OwnerID_t      ownerID;
    pm_owner_t *o;
    int mark;
    
    mark = tt_mark();

    ownerID = (OwnerID_t) tt_message_sender(m);

    if (o = pm_FindOwner(ownerID)) {
#       ifdef  DEBUG
	fprintf(stderr, "pm: Unregister; deleting owner %s\n", ownerID);
#       endif /* DEBUG */

	pm_DeleteOwner(o);
	tt_release(mark);

	return 0;
    } else {
#       ifdef DEBUG
	fprintf(stderr, "pm: Unregister; owner %s not registered\n", ownerID);
#	endif /* DEBUG */

	tt_release(mark);

	return -1;
    }
}

pm_task_t *
pm_SetTaskAttrsMsg(m)
    Tt_message  m;
{
    OwnerID_t   ownerID;
    int         taskID;
    Pm_task_state       taskState;
    Pm_task_capabilities taskCap;
    char       *taskName;
    pm_task_t  *task = 0;
    pm_owner_t *owner;
    int         mark;
    int	changed;

    mark = tt_mark();
    ownerID = (OwnerID_t) tt_message_sender(m);

    check_pointer("SetTaskAttrsMsg:tt_message_sender", ownerID);
    if (owner = pm_FindOwner(ownerID)) {
	tt_message_arg_ival(m, SUN_PM_SET_TASK_ATTRS_ARG_TASKID, &taskID);
	if (task = pm_FindTask(owner, taskID)) {
	    pm_TaskAttrs(m, &taskName, &taskState, &taskCap, &changed);
	    pm_ChangeTask(task, taskName, taskState, taskCap, changed);
	} else {
	    fprintf(stderr, "pm: SetTaskAttrs -- task %d not registered\n",
		    taskID);
	}
    } else {
	fprintf(stderr, "pm: SetTaskAttrs -- owner %s not registered\n", ownerID);
    }

    tt_release(mark);

    return task;
}

int
pm_UnregisterTaskMsg(m)
    Tt_message  m;
{
    OwnerID_t owner_id;
    pm_owner_t *o;
    pm_task_t *task;
    int task_id;
    int mark;

    mark = tt_mark();

    owner_id = (OwnerID_t) tt_message_sender(m);
    tt_message_arg_ival(m, SUN_PM_UNREGISTER_TASK_ARG_TASKID, &task_id);
    
    if (o = pm_FindOwner(owner_id)) {
	if (task = pm_FindTask(o, task_id)) {
#	    ifdef DEBUG
	    fprintf(stderr, "pm: UnregisterTask: deleting task %d\n", task_id);
#	    endif /* DEBUG */
	    pm_DeleteTask(task);
	} else {
#	    ifdef DEBUG	
	    fprintf(stderr, "pm: UnregisterTask: unknown task id %d\n", task_id);
#	    endif /* DEBUG */
	}
    } else {
#	ifdef DEBUG	
	fprintf(stderr, "pm: UnregisterTask: unknown owner %s\n", owner_id);
#	endif /* DEBUG */
    }

    tt_release(mark);

    return 0;
}

int
pm_SendGoodBye()
{
    Tt_message m;
    int mark;

    mark = tt_mark();

    m = tt_pnotice_create(TT_SESSION, SUN_PM_GOOD_BYE);
    check_status("pm_SendGoodBye", tt_message_send(m));
    tt_message_destroy(m);

    tt_release(mark);
}


int
pm_Disconnect()
{
    tt_session_quit(tt_initial_session());
    tt_close();
}

int
pm_InitLog()
{
    pm_LogFileFD = openLogFile(DEFAULT_LOG_FILE);
    pm_LogFileName = NEWSTR(DEFAULT_LOG_FILE);

    return pm_LogFileFD;
}

int
pm_ChangeLog(name)
    char       *name;
{
    int         fd = openLogFile(name);

    if (fd > 0) {
	if (pm_LogFileName)
	    pm_FreeStr(pm_LogFileName);
	pm_LogFileName = NEWSTR(name);
	if (pm_LogFileFD >= 0)
	    close(pm_LogFileFD);
	pm_LogFileFD = fd;
    }
    return fd;
}
