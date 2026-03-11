#ifndef _LOCKTYPES_
#define _LOCKTYPES_
#include <sys/machlock.h>

typedef unsigned char simplelock_t;

/*
 * this type is global to all synchronization primitives. it enables
 * interprocess synchronization between threads.
 */
#define USYNC_THREAD	0
#define	USYNC_PROCESS	1
#define TRACE_TYPE	2

/*
 * Mutexes
 */
typedef struct {
	char		type:7;
	char		wanted:1;
	simplelock_t 	lock;
#ifdef TRACE
	char		*name;
#endif
} mutex_t;

/*
 * Condition variables
 */
typedef struct {
	char type:7;
	char wanted:1;
#ifdef TRACE
	char		*name;
#endif
} cond_t;

/*
 * Tests on lock states.
 */
#define MUTEX_HELD(x)		(LOCK_HELD(&(x)->lock))
#endif _LOCKTYPES_
