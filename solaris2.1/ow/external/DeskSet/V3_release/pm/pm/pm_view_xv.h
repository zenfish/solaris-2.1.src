/* @(#)pm_view_xv.h	1.1 17 Apr 1991 */

#ifndef _pm_view_xv_h
#define _pm_view_xv_h

#include "pm_prototypes.h"

_PM_EXTERN(void, pm_ShowProcessView, (pm_process_view_t *, Panel_item));
_PM_EXTERN(pm_task_t *, pm_FindTaskInView, (int row, pm_process_view_t *));
_PM_EXTERN(void, pm_UpdateProcessItems, (void));
_PM_EXTERN(int, pm_SelectProcess, (int row));
_PM_EXTERN(int, pm_ToggleMessages, (int row));
_PM_EXTERN(int, pm_ToggleLogging, (int row));
_PM_EXTERN(void, maybePurgeLog, (Textsw));
_PM_EXTERN(void, setPanelItemActive, (Panel_item item, int active));

#endif /* _pm_view_xv_h */
