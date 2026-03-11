/* @(#)pm_database.h	3.8 21 Jun 1991 */

#ifndef _pm_database_h
#define _pm_database_h

#include <sys/time.h>
#include <stdio.h>

#include "pm_prototypes.h"

#define TASK_SHOW_MESSAGES (1 << 0)
#define TASK_LOG_MESSAGES (1 << 1)

#define TASK_CHANGED_STATE	(1 << 0)
#define TASK_CHANGED_NAME	(1 << 1)
#define TASK_CHANGED_CAPABILITIES (1 << 2)

#define TASK_CHANGED_ALL	(~0)

#define TASK_DIRTY_STATE (1 << 0)
#define TASK_DIRTY_LOG (1 << 1)

typedef char * OwnerID_t;

typedef enum {
    TASK_STATE_UNKNOWN = 0,
    TASK_STATE_RUNNING,
    TASK_STATE_SUSPENDED
} Pm_task_state;

typedef int Pm_task_capabilities;

#define TASK_CAN_CANCEL	(1 << 0)
#define TASK_CAN_SUSPEND (1 << 1)
#define TASK_CAN_CONTINUE (1 << 2)
#define TASK_CAN_RESTART (1 << 3)
#define TASK_CAN_FINISH_NOW (1 << 4)

struct pm_task {
    int         task_id;
    Pm_task_capabilities task_canFlags;
    char        task_msgFlags;
    char        task_dirty;
    int		task_changed;
    Pm_task_state        task_state;
    char       *task_name;
    char       *task_logFileName;
    int         task_logFileFD;
    struct timeval task_time;
    struct pm_owner *task_owner;
    int         task_nLogEntries;
    struct pm_logentry *task_log;
    struct pm_task *task_next;
    struct pm_task *task_prev;
};

typedef struct pm_task pm_task_t;

struct pm_owner {
    OwnerID_t   owner_id;
    int		owner_window;	/* Sigh. */
    char       *owner_name;
    char       *owner_class;
    int         owner_ntasks;
    pm_task_t  *owner_tasklist;
    struct pm_owner *owner_next;
};

typedef struct pm_owner pm_owner_t;

struct pm_logentry {
    struct timeval log_time;
    unsigned log_priority;
    char       *log_msg;
    pm_task_t  *log_task;
    struct pm_logentry *log_next;
    struct pm_logentry *log_prev;
};

typedef struct pm_logentry pm_logentry_t;

pm_owner_t *pm_CreateOwner();
pm_owner_t *pm_FindOwner();
pm_owner_t *pm_FindOwnerByWindow();

void        pm_DeleteOwner();

pm_task_t  *pm_CreateTask();
pm_task_t  *pm_FindTask();
void        pm_DeleteTask();
void	    pm_ChangeTask();

pm_logentry_t *pm_CreateLogEntry();
void        pm_DeleteLogEntry();

#endif
