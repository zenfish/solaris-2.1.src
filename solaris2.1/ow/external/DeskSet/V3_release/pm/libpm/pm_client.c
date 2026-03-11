#ident "@(#)pm_client.c	3.16 02 Jul 1991 SMI"

/*
 Copyright (c) 1990, Sun Microsystems, Inc.  RESTRICTED RIGHTS LEGEND:
 Use, duplication, or disclosure by the Government is subject to
 restrictions as set forth in subparagraph (c)(1)(ii) of the Rights in
 Technical Data and Computer Software clause at DFARS 52.227-7013 and
 in similar clauses in the FAR and NASA FAR Supplement.
*/

/*
 * API for Process Manager clients.
 */

#include <sys/time.h>
#include <stdio.h>
#include <assert.h>
#include <locale.h>
#include <string.h>
#include <malloc.h>

#include <tt_c.h>
#include <X11/Xlib.h>
#include <pm_private/pm.h>
#include <pm/pm_proto.h>
#include <pm/pm_client.h>

#include <pm_private/pm_client.h>

#define LS_STRING_LIST_MSG_ARG_TYPE		"string_list"
#ifdef __STDC__
int _tt_string_list_encode(const char **, unsigned char **);
#define _CONST const
#else
extern int _tt_string_list_encode();
#define _CONST
#endif

#define KEY_TASK_MANAGER	1
#define KEY_TASK_ID		2

enum which_attrs {
    ALL_ATTRS, CHANGED_ATTRS
};

struct string_map {
    char       *key;
    int         value;
};

static struct string_map taskStateMap[] = {
    SUN_PM_TASK_STATE_RUNNING, TASK_RUNNING,
    SUN_PM_TASK_STATE_SUSPENDED, TASK_SUSPENDED,
    SUN_PM_TASK_STATE_UNKNOWN, TASK_UNKNOWN,
    0, 0
};

static Bool created = False;

static int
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

static char *
search_map_by_value(map, value)
    struct string_map *map;
    int         value;
{
    while (map->key) {
	if (map->value == value)
	    return map->key;
	map++;
    }

    return map->key;
}

static Pm_task *
find_task(manager, task_id)
    Pm_task_manager *manager;
    Pm_task_id  task_id;
{
    Pm_task    *t;

    for (t = manager->tm_tasks; t != NULL; t = t->task_next)
	if (t->task_id == task_id)
	    return t;
    return NULL;
}

static      Tt_status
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

static char *
task_state_to_string(task)
    Pm_task    *task;
{
    char       *state = search_map_by_value(taskStateMap, task->task_state);

    return state ? state : SUN_PM_TASK_STATE_UNKNOWN;
}

struct capabilities_desc {
    Pm_task_capabilities bit;
    unsigned    length;
    char       *s;
};

#define CAP_DESC(B,S)	{ (B), sizeof(S) - 1, (S) }

static struct capabilities_desc capabilities_table[] = {
    CAP_DESC(TASK_CAN_CANCEL, SUN_PM_CANCEL_TASK),
    CAP_DESC(TASK_CAN_RESTART, SUN_PM_RESTART_TASK),
    CAP_DESC(TASK_CAN_CONTINUE, SUN_PM_CONTINUE_TASK),
    CAP_DESC(TASK_CAN_FINISH_NOW, SUN_PM_FINISH_TASK),
    CAP_DESC(TASK_CAN_SUSPEND, SUN_PM_SUSPEND_TASK)
};

#define CAPABILITIES_TABLE_SIZE \
	(sizeof(capabilities_table) / sizeof(struct capabilities_desc))

static void
write_capabilities(buf, flags)
    char       *buf;
    Pm_task_capabilities flags;
{
    int         i;
    char       *p = buf;

    *p = '\0';

    for (i = 0; i < CAPABILITIES_TABLE_SIZE; i++)
	if (flags & capabilities_table[i].bit) {
	    strcat(p, capabilities_table[i].s);
	    p += capabilities_table[i].length;
	    *p++ = PM_OPERATIONS_SEPARATOR_CHAR;
	    *p = '\0';
	}
    /* If we added something to the buffer, replace the separator */
    /* character with a null. */

    if (p != buf)		/* Added something to string ... */
	p[-1] = '\0';
}

static unsigned
capabilities_size(flags)
    Pm_task_capabilities flags;
{
    int         i;
    unsigned    length = 0;

    for (i = 0; i < CAPABILITIES_TABLE_SIZE; i++)
	if (flags & capabilities_table[i].bit)
	    length += capabilities_table[i].length;

    return length + 1;
}

static char *
task_capabilities_to_string(task)
    Pm_task    *task;
{
    char       *buf;

    if (buf = malloc(capabilities_size(task->task_capabilities))) {
	write_capabilities(buf, task->task_capabilities);
	return buf;
    } else
	return NEWSTR("");
}

static void
standard_task_attrs(task, which, list_to_send, len)
    Pm_task    *task;
    enum which_attrs which;
    unsigned char **list_to_send;
    int        *len;
{
    char       *avlist[7];
    char      **avptr;
    char       *val;

    avptr = avlist;

    if (task->task_name && task->task_name[0]) {
	*avptr++ = SUN_PM_TASK_ATTR_NAME;
	*avptr++ = task->task_name;
    }
    if ((val = task_state_to_string(task)) && val[0]) {
	*avptr++ = SUN_PM_TASK_ATTR_STATE;
	*avptr++ = val;
    }
    if ((val = task_capabilities_to_string(task)) && val[0]) {
	*avptr++ = SUN_PM_TASK_ATTR_OPERATIONS;
	*avptr++ = val;
    }
    *avptr++ = 0;

    *len = _tt_string_list_encode((_CONST char**) avlist, list_to_send);
}


static      Tt_callback_action
register_self_callback(message, pattern)
    Tt_message  message;
    Tt_pattern  pattern;
{
    Pm_task_manager *manager;
    char       *op;
    int         mark;

    mark = tt_mark();

    manager = (Pm_task_manager *) tt_message_user(message, KEY_TASK_MANAGER);
    op = tt_message_op(message);

    /* Ensure manager is valid. */

    switch (tt_message_state(message)) {
    case TT_HANDLED:
	manager->tm_connection = PM_CONNECTED;
	if (manager->tm_connection_func)
	    (*manager->tm_connection_func) (manager, PM_CONNECTED);
	break;

    case TT_FAILED:
    case TT_REJECTED:
	manager->tm_connection = PM_NO_PM;
	if (manager->tm_connection_func)
	    (*manager->tm_connection_func) (manager, PM_NO_PM);
	break;

    case TT_SENT:
	break;

    default:
	break;
    }

    tt_release(mark);

    return TT_CALLBACK_PROCESSED;
}

static      Tt_callback_action
register_task_callback(message, pattern)
    Tt_message  message;
    Tt_pattern  pattern;
{
    Pm_task_manager *manager;
    Pm_task_id  task_id;
    Pm_task    *task;
    int         mark;
    char       *op;

    mark = tt_mark();

    op = tt_message_op(message);

    manager = (Pm_task_manager *) tt_message_user(message, KEY_TASK_MANAGER);
    task_id = (Pm_task_id) tt_message_user(message, KEY_TASK_ID);

    task = find_task(manager, task_id);

    if (!task) {
	fprintf(stderr, "register_task_callback: invalid task %d\n", task_id);
	tt_release(mark);
	return TT_CALLBACK_PROCESSED;
    }
    switch (tt_message_state(message)) {
    case TT_HANDLED:
	/* retrieve status argument. */
	task->task_registered = True;
	break;

    case TT_FAILED:
    case TT_REJECTED:
	task->task_registered = False;
	break;

    case TT_SENT:
	break;

    default:
	break;
    }

    tt_release(mark);

    return TT_CALLBACK_PROCESSED;
}

static void
standard_manager_attrs(manager, list_to_send, len)
    Pm_task_manager *manager;
    unsigned char **list_to_send;
    int        *len;
{
    char       *avlist[5];
    char        buf[32];

    avlist[0] = SUN_PM_MANAGER_ATTR_NAME;
    avlist[1] = manager->tm_name;
    if (manager->tm_window) {
	avlist[2] = SUN_PM_MANAGER_ATTR_X_WINDOW_ID;
	sprintf(buf, "%d", manager->tm_window);
	avlist[3] = buf;
	avlist[4] = NULL;
    } else {
	avlist[2] = NULL;
    }
    *len = _tt_string_list_encode((_CONST char **) avlist, list_to_send);
}

static      Tt_status
send_register_self_msg(manager)
    Pm_task_manager *manager;
{
    Tt_message  m;
    unsigned char       *list_to_send;
    int         len;
    char        buf[20];
    int         mark;

    mark = tt_mark();

    m = tt_prequest_create(TT_SESSION, SUN_PM_REGISTER);

    /* Add attributes. */

    standard_manager_attrs(manager, &list_to_send, &len);
    tt_message_arg_add(m, TT_IN, LS_STRING_LIST_MSG_ARG_TYPE, NULL);
    tt_message_arg_bval_set(m, SUN_PM_REGISTER_ARG_ATTRS, list_to_send, len);
    tt_message_iarg_add(m, TT_OUT, TT_INT_MSG_ARG_TYPE, 0);

    tt_message_callback_add(m, register_self_callback);
    tt_message_user_set(m, KEY_TASK_MANAGER, (void *) manager);

    tt_message_send(m);

    tt_release(mark);

    return TT_OK;		/* REMIND: fix this */
}

static      Tt_status
send_unregister_self_msg(manager)
    Pm_task_manager *manager;
{
    Tt_message  m;

    m = tt_prequest_create(TT_SESSION, SUN_PM_UNREGISTER);
    tt_message_send(m);
    if (tt_message_destroy(m) == TT_OK)
	return PM_OK;
    else
	return PM_ERROR;	/* REMIND: don't care about reply? */
}


static      Tt_status
send_unregister_task_msg(task)
    Pm_task    *task;
{
    Tt_message  m;

    m = tt_prequest_create(TT_SESSION, SUN_PM_UNREGISTER_TASK);
    tt_message_iarg_add(m, TT_IN, TT_INT_MSG_ARG_TYPE, task->task_id);
    tt_message_send(m);
    if (tt_message_destroy(m) == TT_OK)
	return PM_OK;
    else
	return PM_ERROR;
}

static      Tt_status
send_set_task_state_msg(task)
    Pm_task    *task;
{
    Tt_message  m;
    unsigned char       *list_to_send;
    int         len;
    int         mark;
    char       *operations;

    mark = tt_mark();

    m = tt_pnotice_create(TT_SESSION, SUN_PM_SET_TASK_ATTRS);
    tt_message_iarg_add(m, TT_IN, TT_INT_MSG_ARG_TYPE, task->task_id);
    standard_task_attrs(task, CHANGED_ATTRS, &list_to_send, &len);
    tt_message_arg_add(m, TT_IN, LS_STRING_LIST_MSG_ARG_TYPE, NULL);
    tt_message_arg_bval_set(m, SUN_PM_REGISTER_TASK_ARG_ATTRS, list_to_send, len);
    check_status("send_set_task_state_msg:tt_message_send",
		 tt_message_send(m));
    tt_message_destroy(m);

    tt_release(mark);
}

static void
unlink_task(task)
    Pm_task    *task;
{
    Pm_task_manager *manager = task->task_manager;
    Pm_task    *t;

    /* Head of list? */
    if (task == manager->tm_tasks) {
	manager->tm_tasks = task->task_next;
	return;
    }
    for (t = manager->tm_tasks; t != NULL; t = t->task_next)
	if (t->task_next == task) {
	    t->task_next = task->task_next;
	    return;
	}
    assert("unlink_task: task not found!");
}


static void
destroy_task(task)
    Pm_task    *task;
{
    Pm_task_manager *manager = task->task_manager;

    free(task);
}

static void
destroy_task_list(tl)
    Pm_task    *tl;
{
    Pm_task    *next;

    for (; tl != NULL; tl = next) {
	next = tl->task_next;
	destroy_task(tl);
    }
}

static void
destroy_task_manager(manager)
    Pm_task_manager *manager;
{
    destroy_task_list(manager->tm_tasks);
}

static void
for_all_tasks(manager, func, c)
    Pm_task_manager *manager;
    Pm_call_back func;
    void       *c;
{
    Pm_task    *t;

    for (t = manager->tm_tasks; t != NULL; t = t->task_next)
	(*func) (t, c);
}

static void
dispatch_please_register(manager, m)
    Pm_task_manager *manager;
    Tt_message  m;
{
    /* Already registered? */

    if (manager->tm_connection == PM_CONNECTED)
	return;

    if (manager->tm_connection_func)
	(*manager->tm_connection_func) (manager, PM_RECONNECT);
}

static void
dispatch_please_update(manager, m)
    Pm_task_manager *manager;
    Tt_message  m;
{
    return;			/* REMIND: not yet implemented */
}

static void
dispatch_good_bye(manager, m)
    Pm_task_manager *manager;
    Tt_message  m;
{
    manager->tm_connection = PM_DISCONNECTED;
    if (manager->tm_connection_func)
	(*manager->tm_connection_func) (manager, PM_DISCONNECTED);
}

static void
dispatch_other(manager, m)
    Pm_task_manager *manager;
    Tt_message  m;
{
    int         mark;
    char       *op;
    char        command = 0;

    mark = tt_mark();

    op = tt_message_op(m);

    if (strcmp(op, SUN_PM_CANCEL_TASK) == 0)
	command = TASK_CMD_CANCEL;
    else if (strcmp(op, SUN_PM_RESTART_TASK) == 0)
	command = TASK_CMD_RESTART;
    else if (strcmp(op, SUN_PM_CONTINUE_TASK) == 0)
	command = TASK_CMD_CONTINUE;
    else if (strcmp(op, SUN_PM_SUSPEND_TASK) == 0)
	command = TASK_CMD_SUSPEND;
    else if (strcmp(op, SUN_PM_FINISH_TASK) == 0)
	command = TASK_CMD_FINISH_NOW;

    if (command) {
	Pm_task_id  task_id;
	Pm_task    *task;

	check_status("tt_message_arg_ival",
		     tt_message_arg_ival(m, 0, (int *) &task_id));
	task = find_task(manager, task_id);
	if (task)
	    (*manager->tm_task_func) (task, command);
    } else if (manager->tm_other_msg_func)
	(*manager->tm_other_msg_func) (manager, m);

    tt_release(mark);
}

static void
dispatch_message(manager, m)
    Pm_task_manager *manager;
    Tt_message  m;
{
    int         mark;
    char       *op;

    mark = tt_mark();

    op = tt_message_op(m);

    if (strcmp(op, SUN_PM_PLEASE_REGISTER) == 0)
	dispatch_please_register(manager, m);
    else if (strcmp(op, SUN_PM_PLEASE_UPDATE) == 0)
	dispatch_please_update(manager, m);
    else if (strcmp(op, SUN_PM_GOOD_BYE) == 0)
	dispatch_good_bye(manager, m);
    else
	dispatch_other(manager, m);

    tt_release(mark);
}


static void
send_register_task_msg(task)
    Pm_task    *task;
{
    Pm_task_manager *manager = task->task_manager;
    Tt_message  m;
    unsigned char       *list_to_send;
    int         len;

    /* Create message */

    m = tt_prequest_create(TT_SESSION, SUN_PM_REGISTER_TASK);
    /* First arg: task id */

    tt_message_iarg_add(m, TT_IN, TT_INT_MSG_ARG_TYPE,
			task->task_id);

    /* Second arg: task attrs. */

    standard_task_attrs(task, ALL_ATTRS, &list_to_send, &len);
    tt_message_arg_add(m, TT_IN, LS_STRING_LIST_MSG_ARG_TYPE, NULL);
    tt_message_arg_bval_set(m, SUN_PM_REGISTER_TASK_ARG_ATTRS, list_to_send, len);

    /* Third arg: out status. */
    tt_message_iarg_add(m, TT_OUT, TT_INT_MSG_ARG_TYPE, 0);

    /* Call back info. */

    tt_message_callback_add(m, register_task_callback);
    tt_message_user_set(m, KEY_TASK_MANAGER, (void *) manager);
    tt_message_user_set(m, KEY_TASK_ID, (void *) task->task_id);

    /* Send message. */

    check_status("tt_message_send", tt_message_send(m));
}




/* PUBLIC */

/*
 * Create a task manager.
 */

Pm_task_manager *
pm_create_manager(class, name, connection_func, task_func, other_func)
    char       *class;
    char       *name;
    Pm_call_back connection_func;
    Pm_call_back task_func;
    Pm_call_back other_func;
{
    Pm_task_manager *manager;
    char       *s;
    char       *session;

    if (created) {
	fprintf(stderr, "pm_create_manager: only one PM connection allowed.\n");
	return NULL;
    }
    created = True;

    manager = NEW(Pm_task_manager);

    manager->tm_class = NEWSTR(class);
    manager->tm_name = NEWSTR(name);

    /* Open ToolTalk connection. */

    (void) check_pointer("tt_open", s = tt_open());

    manager->tm_proc_id = s;

    (void) check_status("tt_ptype_declare", tt_ptype_declare(class));
    (void) check_pointer("tt_default_session", session = tt_default_session());
    (void) check_status("tt_session_join", tt_session_join(session));

    manager->tm_fd = tt_fd();
    manager->tm_session = session;

    manager->tm_connection_func = connection_func;
    manager->tm_task_func = task_func;

    return manager;
}

void
pm_set_manager_x_attrs(manager, display, window)
    Pm_task_manager *manager;
    Display    *display;
    Window      window;
{
    manager->tm_display = display;
    manager->tm_window = window;
}

Pm_status
pm_connect_manager(manager, flags)
    Pm_task_manager *manager;
    Pm_connection_flags flags;
{
    send_register_self_msg(manager);

    manager->tm_connection = PM_ATTEMPTING;

    if (flags & PM_CONNECTION_WAIT)
	while (manager->tm_connection == PM_ATTEMPTING) {
	    fd_set      readmask;
	    int         width = manager->tm_fd + 1;

	    FD_SET(manager->tm_fd, &readmask);

	    select(width, &readmask, NULL, NULL, NULL);

	    pm_dispatch(manager);
	}

    if ((flags & PM_CONNECTION_WAIT) && (manager->tm_connection != PM_CONNECTED))
	return PM_ERROR;
    else
	return PM_OK;
}


/* PUBLIC */

Pm_status
pm_disconnect_manager(manager, flags)
    Pm_task_manager *manager;
    Pm_connection_flags flags;
{
    send_unregister_self_msg(manager);	/* should propagate flags arg. */
}

Pm_status
pm_destroy_manager(manager)
    Pm_task_manager *manager;
{
    Pm_task    *t,
               *tn;

    pm_disconnect_manager(manager, PM_CONNECTION_NONE);

    tt_session_quit(manager->tm_session);
    tt_close();
}

/* PUBLIC */

Pm_task    *
pm_create_task(manager, task_id, task_name)
    Pm_task_manager *manager;
    Pm_task_id  task_id;
    char       *task_name;
{
    Pm_task    *task;

    if (task_id == 0) {
	fprintf(stderr, "pm_create_task: bad task_id\n");
	return NULL;
    }
    task = NEW(Pm_task);

    task->task_manager = manager;
    task->task_id = task_id;
    task->task_name = NEWSTR(task_name);
    task->task_next = manager->tm_tasks;
    manager->tm_tasks = task;

    send_register_task_msg(task);

    return task;
}

/* PUBLIC */
void
pm_set_task_state(task, state, capabilities)
    Pm_task    *task;
    Pm_task_state	state;
    Pm_task_capabilities	capabilities;
{
    if (state == task->task_state && capabilities == task->task_capabilities)
	return;
    task->task_state = state;
    task->task_capabilities = capabilities;

    send_set_task_state_msg(task);
}

/* PUBLIC */
Pm_status
pm_destroy_task(task)
    Pm_task    *task;
{
    send_unregister_task_msg(task);
    unlink_task(task);
    destroy_task(task);
}

/* PUBLIC */

void
pm_dispatch(manager)
    Pm_task_manager *manager;
{
    Pm_task    *task;
    Tt_message  m;

    while (m = tt_message_receive()) {
	/* REMIND: should return an error, but for now, don't spin. */

	if (tt_pointer_error(m))
	    return;

	dispatch_message(manager, m);
	tt_message_destroy(m);
    }
}

int
pm_fd(manager)
    Pm_task_manager *manager;
{
    return manager->tm_fd;
}

void
pm_log_entry(task, timep, priority, msg)
    Pm_task    *task;
    struct timeval *timep;
    unsigned short priority;
    char *msg;
{
    struct timeval time;
    Pm_task_manager *manager = task->task_manager;
    Tt_message  m;

    if (timep == 0) {
	gettimeofday(&time, (struct timezone *) NULL);
	timep = &time;
    }
    m = tt_pnotice_create(TT_SESSION, SUN_PM_LOG);
    tt_message_iarg_add(m, TT_IN, TT_INT_MSG_ARG_TYPE, task->task_id);
    tt_message_iarg_add(m, TT_IN, TT_INT_MSG_ARG_TYPE, timep->tv_sec);
    tt_message_iarg_add(m, TT_IN, TT_INT_MSG_ARG_TYPE, (int) priority);
    tt_message_arg_add(m, TT_IN, TT_STRING_MSG_ARG_TYPE, msg);

    tt_message_send(m);
    tt_message_destroy(m);
}

Pm_task    *
pm_find_task(manager, task_id)
    Pm_task_manager *manager;
    Pm_task_id  task_id;
{
    return find_task(manager, task_id);
}

void
pm_begin_update(manager)
    Pm_task_manager *manager;
{
}

void
pm_end_update(manager)
    Pm_task_manager *manager;
{
}

Pm_task_state
pm_task_state(task)
    Pm_task    *task;
{
    return task->task_state;
}

Pm_connection_status
pm_connection_status(manager)
    Pm_task_manager *manager;
{
    return manager->tm_connection;
}

Pm_task_id
pm_task_id(task)
    Pm_task    *task;
{
    return task->task_id;
}
