/*      @(#)pm_client.h	3.5 21 Jun 1991 SMI      */

/*
 *	(c) Copyright 1990 Sun Microsystems, Inc. Sun design patents 
 *	pending in the U.S. and foreign countries. See LEGAL NOTICE 
 *	file for terms of the license.
 */

#ifndef _pm_client_h
#define _pm_client_h

/* Define macros for declaring function prototypes. */
/* This is a duplicate of ../../pm/pm_prototypes.h */

#ifndef _pm_prototypes_h
#define _pm_prototypes_h

#if defined(__STDC__)
#	define _PM_CONST const
#	define _PM_EXTERN(type,name,list) extern type name list
#elif defined(__cplusplus)
#	define _PM_CONST const
#	define _PM_EXTERN(type,name,list) extern "C" { type name list; }
#else
#	define _PM_CONST
#	define _PM_EXTERN(type,name,list) extern type name()
#endif

#endif /* _pm_prototypes_h */

typedef enum {
    PM_ATTEMPTING, PM_CONNECTED, PM_NO_PM, PM_DISCONNECTED, PM_RECONNECT
} Pm_connection_status;

/* Connection flags. */

#define PM_CONNECTION_NONE	(0)
#define PM_CONNECTION_WAIT	(1 << 0)
#define PM_CONNECTION_START	(1 << 1)
#define PM_CONNECTION_QUEUE	(1 << 2)

typedef int Pm_connection_flags;

/* Task states. */

#define TASK_RUNNING		'r'
#define TASK_COMPLETED		'c'
#define TASK_SUSPENDED		's'
#define TASK_CANCELLED		'x'
#define TASK_FAILED		'f'
#define TASK_UNKNOWN		'?'

typedef int Pm_task_state;

#define TASK_CMD_CANCEL		'X'
#define TASK_CMD_SUSPEND	'S'
#define TASK_CMD_FINISH_NOW	'F'
#define TASK_CMD_RESTART	'R'
#define TASK_CMD_CONTINUE	'C'

typedef int Pm_task_command;

#define TASK_CAN_CANCEL		(1 << 0)
#define TASK_CAN_SUSPEND	(1 << 1)
#define TASK_CAN_CONTINUE	(1 << 2)
#define TASK_CAN_FINISH_NOW	(1 << 3)
#define TASK_CAN_RESTART	(1 << 4)

typedef int Pm_task_capabilities;

typedef enum { PM_OK, PM_ERROR } Pm_status;
typedef long Pm_task_id;
typedef void (* Pm_call_back)();

typedef struct _Pm_task Pm_task;
typedef struct _Pm_task_manager Pm_task_manager;

_PM_EXTERN(Pm_task_id, pm_task_id, (Pm_task *task));
_PM_EXTERN(Pm_task_state, pm_task_state, (Pm_task *task));
/* Question: is this next routine an artifact? Where else does it appear? */
_PM_EXTERN(Pm_task_capabilities, pm_task_capabilities, (void)); 
_PM_EXTERN(Pm_connection_status, pm_connection_status, (Pm_task_manager *manager));


_PM_EXTERN(Pm_task_manager *, pm_create_manager, (char *class, char *name,
						Pm_call_back connection_func,
						Pm_call_back task_func,
						Pm_call_back other_func));
_PM_EXTERN(Pm_status, pm_connect_manager, (Pm_task_manager *manager,
					Pm_connection_flags flags));	
_PM_EXTERN(Pm_status, pm_destroy_manager, (Pm_task_manager *manager));


_PM_EXTERN(Pm_task *, pm_create_task, (Pm_task_manager *manager,
					Pm_task_id task_id,
					char *task_name));
_PM_EXTERN(void, pm_set_task_state, (Pm_task *task, Pm_task_state state,
					Pm_task_capabilities capabilities));
_PM_EXTERN(Pm_status, pm_destroy_task, (Pm_task *task));
_PM_EXTERN(Pm_task *, pm_find_task, (Pm_task_manager *manager,
					Pm_task_id task_id));

_PM_EXTERN(int, pm_fd, (Pm_task_manager *manager));
_PM_EXTERN(void, pm_dispatch, (Pm_task_manager *manager));

_PM_EXTERN(void, pm_begin_update, (Pm_task_manager *manager));
_PM_EXTERN(void, pm_end_update, (Pm_task_manager *manager));

#endif /* _pm_client_h */
