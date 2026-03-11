/* @(#)pm_mgr.h	3.4 19 Dec 1990 */

#define DEFAULT_LOG_FILE "/tmp/pm.log"

#define PM_ACTION_BEEP	(1 << 0)
#define PM_ACTION_FLASH	(1 << 1)
#define PM_ACTION_OPEN	(1 << 2)

#define DEFAULT_ACTION_FLAGS 0

typedef enum { 
    PM_MSG_UNKNOWN = 0,
    PM_MSG_REGISTER, PM_MSG_UNREGISTER,
    PM_MSG_REGISTER_TASK, PM_MSG_UNREGISTER_TASK,
    PM_MSG_SET_TASK_ATTRS, PM_MSG_LOG,
    PM_MSG_REGISTER_OLD, PM_MSG_REGISTER_TASK_OLD,
    PM_MSG_SET_TASK_ATTRS_OLD
} Pm_message;

typedef enum {
    OWNER_ATTR_UNKNOWN = 0,
    OWNER_ATTR_NAME, OWNER_ATTR_X_WINDOW_ID
} Pm_owner_attr;

typedef enum {
    TASK_ATTR_UNKNOWN = 0,
    TASK_ATTR_NAME, TASK_ATTR_STATE, TASK_ATTR_OPERATIONS
} Pm_task_attr;

extern int pm_BecomeProcessManager();
extern Pm_message pm_WhichMessage();
extern pm_owner_t *pm_RegisterMsg();
extern pm_task_t *pm_SetTaskAttrsMsg();
extern pm_task_t *pm_RegisterTaskMsg();
extern pm_logentry_t *pm_LogEntryMsg();

