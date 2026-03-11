/* @(#)pm.h	1.4 18 Dec 1990 SMI */

#ifdef DEBUGALLOC

#define NEW(t)   ((t *) pm_Calloc(sizeof(t), 1))
#define NEWSTR(s) (pm_Strdup(s))

extern char *pm_Malloc();
extern int pm_Free();
extern char *pm_Realloc();
extern char *pm_Calloc();
extern char *pm_Strdup();

#else

#define NEW(t)   ((t *) calloc(sizeof(t), 1))
#define NEWSTR(s) (strdup(s))

#define pm_Malloc malloc
#define pm_Free(m,s) free(m)
#define pm_FreeStr free
#define pm_Realloc realloc
#define pm_Calloc calloc
#define pm_AdjustAlloc(n) 0
#define pm_AdjustFree(n) 0

#endif
