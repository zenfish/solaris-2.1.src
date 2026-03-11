/* @(#)pm_utils.h	3.4 17 Apr 1991 */

#ifndef _pm_utils_h
#define _pm_utils_h

#include "pm_prototypes.h"
#include "pm_database.h"

_PM_EXTERN(void,setPropsFooter,(char *m));
_PM_EXTERN(void,setLeftFooter,(char *m));
_PM_EXTERN(void, setRightFooter, (char *m));
_PM_EXTERN(void, errorNotice, (char *m));
_PM_EXTERN(int, openLogFile, (char *name));
_PM_EXTERN(int, openTaskLog, (pm_task_t *task));
_PM_EXTERN(char *, versionString, (void));
_PM_EXTERN(char *, buildString, (void));

#endif /* _pm_utils_h */

