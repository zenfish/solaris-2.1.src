#ident "@(#)pm_database.c	3.6 02 Jul 1991 SMI"

/*
 Copyright (c) 1990, Sun Microsystems, Inc.  RESTRICTED RIGHTS LEGEND:
 Use, duplication, or disclosure by the Government is subject to
 restrictions as set forth in subparagraph (c)(1)(ii) of the Rights in
 Technical Data and Computer Software clause at DFARS 52.227-7013 and
 in similar clauses in the FAR and NASA FAR Supplement.
*/

#include <string.h>
#include <pm_private/pm.h>
#include "pm_database.h"
#include "pm_messages.h"
#include <assert.h>

static pm_owner_t *Owners = 0;
static int  NOwners = 0;
static int  TaskCount = 0;

#ifdef DEBUG
#include <malloc.h>
extern struct mallinfo InitialMallInfo;
#endif

/* Iterators. */

void
pm_ForAllOwners(func, c)
    void        (*func) ();
    void       *c;
{
    pm_owner_t *o;

    for (o = Owners; o != NULL; o = o->owner_next)
	(*func) (o, c);
}

void
pm_ForAllTasksInList(tasklist, func, c)
    pm_task_t  *tasklist;
    void        (*func) ();
    void       *c;
{
    pm_task_t  *t;

    for (t = tasklist; t != NULL; t = t->task_next)
	(*func) (t, c);
}


void
pm_ForAllTasks(func, c)
    void        (*func) ();
    void       *c;
{
    pm_owner_t *o;
    pm_task_t  *t;

    for (o = Owners; o != NULL; o = o->owner_next)
	for (t = o->owner_tasklist; t != NULL; t = t->task_next)
	    (*func) (t, c);
}

void
pm_ForAllLogEntriesInList(logentries, func, c)
    pm_logentry_t *logentries;
    void        (*func) ();
    void       *c;
{
    pm_logentry_t *l;

    for (l = logentries; l != NULL; l = l->log_next)
	(*func) (l, c);
}

pm_ForAllLogEntries(func, c)
    void        (*func) ();
    void       *c;
{
    pm_owner_t *o;
    pm_task_t  *t;
    pm_logentry_t *l;

    for (o = Owners; o != NULL; o = o->owner_next)
	for (t = o->owner_tasklist; t != NULL; t = t->task_next)
	    for (l = t->task_log; l != NULL; l = l->log_next)
		(*func) (l, c);
}


int
pm_TaskCount()
{
    return TaskCount;
}

/* Log entry operations. */

pm_logentry_t *
pm_CreateLogEntry(task, time, priority, msg)
    pm_task_t  *task;
    struct timeval time;
    unsigned    priority;
    char       *msg;
{
    pm_logentry_t *logentry;
    pm_logentry_t *oldlist;

#ifdef DEBUG
    pm_CheckDataBase();
#endif

    logentry = NEW(pm_logentry_t);
    logentry->log_time = time;
    logentry->log_priority = priority;
    logentry->log_msg = msg;
    logentry->log_task = task;

    oldlist = task->task_log;

    /* logentry->log_prev = NULL; */
    logentry->log_next = oldlist;
    if (oldlist)
	oldlist->log_prev = logentry;

    task->task_log = logentry;

    task->task_nLogEntries++;

#ifdef DEBUG
    pm_CheckDataBase();
#endif	/* DEBUG */
    return logentry;
}

void
pm_DestroyLogEntry(logentry)
    pm_logentry_t *logentry;
{
    if (logentry->log_msg)
	pm_FreeStr(logentry->log_msg);
    pm_Free((char *) logentry, sizeof(pm_logentry_t));
}

void
pm_DeleteLogEntry(logentry)
    pm_logentry_t *logentry;
{
    pm_logentry_t *prev = logentry->log_prev;
    pm_logentry_t *next = logentry->log_next;

#ifdef DEBUG
    pm_CheckDataBase();
#endif
    if (next)
	next->log_prev = prev;

    if (prev)
	prev->log_next = next;
    else {
	assert(logentry->log_task->task_log == logentry);
	logentry->log_task->task_log = next;
    }

    logentry->log_task->task_nLogEntries--;
    pm_DestroyLogEntry(logentry);

#ifdef DEBUG
    pm_CheckDataBase();
#endif
}

void
pm_DeleteLog(loglist)
    pm_logentry_t *loglist;
{
    pm_logentry_t *e;

#ifdef DEBUG
    pm_CheckDataBase();
#endif
    while (loglist) {
	e = loglist->log_next;
	pm_DestroyLogEntry(loglist);
	loglist = e;
    }

#ifdef DEBUG
    pm_CheckDataBase();
#endif
}

/* Task operations. */

pm_task_t  *
pm_CreateTask(owner, task_id)
    pm_owner_t *owner;
    long        task_id;
{
    pm_task_t  *task;
    pm_task_t  *oldlist;

#ifdef DEBUG
    pm_CheckDataBase();
#endif
    assert(owner);
    task = NEW(pm_task_t);

    task->task_id = task_id;
    task->task_owner = owner;

    oldlist = owner->owner_tasklist;

    /* task->task_prev = NULL; */
    task->task_next = oldlist;
    if (oldlist)
	oldlist->task_prev = task;

    owner->owner_tasklist = task;
    owner->owner_ntasks++;

    TaskCount++;
#ifdef DEBUG
    pm_CheckDataBase();
#endif
    return task;
}

void
pm_DefaultTaskAttrs(owner, task)
    pm_owner_t *owner;
    pm_task_t *task;
{
    task->task_name = NEWSTR(UIGET("Unknown Task Name"));
    task->task_state = TASK_STATE_UNKNOWN;
    task->task_canFlags = 0;
}

void
pm_ChangeTask(task, name, state, cap, change)
    pm_task_t *task;
    char *name;
    Pm_task_state state;
    Pm_task_capabilities cap;
    int change;
{
    if (change & TASK_CHANGED_NAME) {
	if (task->task_name)
	    free(task->task_name);
	task->task_name = name;
    }

    if (change & TASK_CHANGED_STATE)
	task->task_state = state;

    if (change & TASK_CHANGED_CAPABILITIES)
	task->task_canFlags = cap;
}

pm_task_t  *
pm_FindTask(owner, task_id)
    pm_owner_t *owner;
    long        task_id;
{
    pm_task_t  *task;

    assert(owner);

    for (task = owner->owner_tasklist; task != NULL; task = task->task_next)
	if (task->task_id == task_id)
	    return task;

    return NULL;
}

void
pm_DestroyTask(task)
    pm_task_t  *task;
{
    if (task->task_name)
	pm_FreeStr(task->task_name);
    if (task->task_log)
	pm_DeleteLog(task->task_log);
    pm_Free((char *) task, sizeof(pm_task_t));
}

void
pm_DeleteTask(task)
    pm_task_t  *task;
{
    pm_task_t  *prev = task->task_prev;
    pm_task_t  *next = task->task_next;

#ifdef DEBUG
    pm_CheckDataBase();
#endif

    if (next)
	next->task_prev = prev;

    if (prev)
	prev->task_next = next;
    else {
	assert(task->task_owner->owner_tasklist == task);
	task->task_owner->owner_tasklist = next;
    }

    pm_DestroyTask(task);
    task->task_owner->owner_ntasks--;
    TaskCount--;

#ifdef DEBUG
    pm_CheckDataBase();
#endif
}




/* Owner operations. */

pm_owner_t *
pm_CreateOwner(owner_id, name)
    OwnerID_t   owner_id;
    char       *name;
{
    pm_owner_t *owner;

#ifdef DEBUG
    pm_CheckDataBase();
#endif
    owner = NEW(pm_owner_t);

    owner->owner_id = NEWSTR(owner_id);
    owner->owner_tasklist = NULL;
    owner->owner_next = Owners;
    owner->owner_name = NEWSTR(name);
    Owners = owner;
    NOwners++;

#ifdef DEBUG
    pm_CheckDataBase();
#endif

    return owner;
}

pm_owner_t *
pm_FindOwner(owner_id)
    OwnerID_t   owner_id;
{
    pm_owner_t *owner;

    for (owner = Owners; owner != NULL; owner = owner->owner_next)
	if (strcmp(owner->owner_id, owner_id) == 0)
	    return owner;

    return NULL;
}

pm_owner_t *
pm_FindOwnerByWindow(window_id)
    long   window_id;
{
    pm_owner_t *owner;

    for (owner = Owners; owner != NULL; owner = owner->owner_next)
	if (owner->owner_window == window_id)
	    return owner;

    return NULL;
}

void
pm_DestroyOwner(owner)
    pm_owner_t *owner;
{
    pm_ForAllTasksInList(owner->owner_tasklist, pm_DestroyTask, (void *) 0);
    TaskCount -= owner->owner_ntasks;
    
    if (owner->owner_name)
	pm_FreeStr(owner->owner_name);

    if (owner->owner_class)
	pm_FreeStr(owner->owner_class);

    pm_Free((char *) owner, sizeof(pm_owner_t));
}

void
pm_DeleteOwner(owner)
    pm_owner_t *owner;
{
    pm_owner_t *owner_i;

#ifdef DEBUG
    pm_CheckDataBase();
#endif

    for (owner_i = Owners; owner_i != NULL; owner_i = owner_i->owner_next)
	if (owner == owner_i->owner_next) {
	    owner_i->owner_next = owner->owner_next;
	    pm_DestroyOwner(owner);
	    NOwners--;
#ifdef DEBUG
	    pm_CheckDataBase();
#endif
	    return;
	}
    assert(owner == Owners);

    if (owner == Owners) {
	Owners = owner->owner_next;
	pm_DestroyOwner(owner);
	NOwners--;
#ifdef DEBUG
	pm_CheckDataBase();
#endif
	return;
    }
#ifdef DEBUG
    pm_CheckDataBase();
#endif
}




/* Printers. */

#ifdef DEBUG

void        pm_PrintTaskList();

void
pm_PrintOwner(owner)
    pm_owner_t *owner;
{
    printf("#<owner 0x%x, tasklist=0x%x, next=0x%x>\n",
	   owner, owner->owner_tasklist, owner->owner_next);
    pm_PrintTaskList(owner->owner_tasklist, 0);
}

void
pm_PrintOwnerList()
{
    pm_ForAllOwners(pm_PrintOwner, 0);
}

void        pm_PrintLogEntries();

void
pm_PrintTask(task)
    pm_task_t  *task;
{
    printf("   #<task 0x%x, owner=0x%x, log=0x%x, next=0x%x, prev=0x%x\n",
	   task, task->task_owner, task->task_log, task->task_next,
	   task->task_prev);
    printf("     id = 0x%x>\n", task->task_id);
    pm_PrintLogEntries(task->task_log);
}

void
pm_PrintTaskList(tasklist)
    pm_task_t  *tasklist;
{
    pm_ForAllTasksInList(tasklist, pm_PrintTask, 0);
}


void
pm_PrintLogEntry(log)
    pm_logentry_t *log;
{
    printf("\t#<logentry 0x%x, task=0x%x, next=0x%x, prev=0x%x\n",
	   log, log->log_task, log->log_next, log->log_prev);
    printf("\t  msg='%s'>\n", log->log_msg);
}

void
pm_PrintLogEntries(logentries)
    pm_logentry_t *logentries;
{
    pm_ForAllLogEntriesInList(logentries, pm_PrintLogEntry, 0);
}


void
pm_CheckTask(task)
    pm_task_t  *task;
{
    if (task->task_prev)
	assert(task->task_prev->task_next == task);
    if (task->task_next)
	assert(task->task_next->task_prev == task);
    assert(task->task_owner);
    assert(task->task_id);
}

void
pm_CheckOwner(owner)
    pm_owner_t *owner;
{
    assert(owner->owner_id != 0);
    if (owner->owner_tasklist)
	assert(owner->owner_tasklist->task_owner == owner);

    pm_ForAllTasksInList(owner->owner_tasklist, pm_CheckTask);
}

int
pm_CheckDataBase()
{
    if (malloc_verify() == 0)
	abort(0);
    pm_ForAllOwners(pm_CheckOwner);
}
#endif				/* DEBUG */
