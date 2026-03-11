#ident "@(#)pm_view_xv.c	3.7 03 Jul 1991 SMI"

/*
 Copyright (c) 1990, Sun Microsystems, Inc.  RESTRICTED RIGHTS LEGEND:
 Use, duplication, or disclosure by the Government is subject to
 restrictions as set forth in subparagraph (c)(1)(ii) of the Rights in
 Technical Data and Computer Software clause at DFARS 52.227-7013 and
 in similar clauses in the FAR and NASA FAR Supplement.
*/

#include <assert.h>
#include <xview/xview.h>
#include <xview/canvas.h>
#include <xview/icon_load.h>
#include <xview/panel.h>
#include <xview/textsw.h>
#include <xview/scrollbar.h>

#include <pm_private/pm.h>
#include <pm/pm_proto.h>
#include "pm_database.h"
#include "pm_view.h"
#include "pm_ui.h"
#include "pm_globals.h"
#include "pm_messages.h"
#include "pm_view_xv.h"

#include <malloc.h>
#ifdef DEBUG
extern struct mallinfo InitialMallInfo;
#endif

void
pm_ShowProcessView(view, list)
    pm_process_view_t *view;
    Panel_item  list;
{
    int         rows,
                i;
#ifdef DEBUG
    (void) printmalldiff("before show", mallinfo(), InitialMallInfo);
#endif
    rows = xv_get(list, PANEL_LIST_NROWS);

    xv_set(list, XV_SHOW, FALSE, NULL);
    if ((rows != view->pv_n) && (pm_SelectedProcess != -1)) {
	xv_set(pm_BaseWindow->Process_List,
	       PANEL_LIST_SELECT, pm_SelectedProcess, FALSE, NULL);
	pm_SelectedProcess = -1;
    }

    for (i = rows - 1; i >= view->pv_n; i--)
	xv_set(list, PANEL_LIST_DELETE, view->pv_n, NULL);

    xv_set(list, PANEL_LIST_ROW_HEIGHT, 16, NULL);

    for (i = 0; i < view->pv_n; i++)
	xv_set(list,
	       PANEL_LIST_STRING, i, view->pv_pnames[i],
	       PANEL_LIST_CLIENT_DATA, i, i,
	       PANEL_LIST_GLYPH, i, view->pv_glyphs[i],
	       NULL);
    xv_set(list, XV_SHOW, TRUE, NULL);
#ifdef DEBUG
    (void) printmalldiff("after show", mallinfo(), InitialMallInfo);
#endif
}

pm_task_t  *
pm_FindTaskInView(row, view)
    int         row;
    pm_process_view_t *view;
{
    if (row < 0 || row >= view->pv_n) {
	fprintf(stderr, "pm_FindTaskInView: bad row %d\n", row);
	return NULL;
    } else
	return view->pv_tasks[row];
}

void
pm_UpdateProcessItems()
{
    pm_task_t  *task = 0;
    Pm_task_capabilities	cap = 0;
    Menu        messages;

    if ((pm_SelectedProcess != -1) &&
	    (task = pm_FindTaskInView(pm_SelectedProcess, pm_ProcessView)))
	cap = task->task_canFlags;

    setPanelItemActive(pm_BaseWindow->Cancel_Button, cap & TASK_CAN_CANCEL);
    setPanelItemActive(pm_BaseWindow->Suspend_Button, cap & TASK_CAN_SUSPEND);
    setPanelItemActive(pm_BaseWindow->Continue_Button, cap & TASK_CAN_CONTINUE);
    setPanelItemActive(pm_BaseWindow->Restart_Button, cap & TASK_CAN_RESTART);
    setPanelItemActive(pm_BaseWindow->FinishNow_Button, cap & TASK_CAN_FINISH_NOW);

    messages = (Menu) xv_get(pm_BaseWindow->Messages_Button, PANEL_ITEM_MENU);

    /* Stop/Start Logging Messages. */

    if (task) {
	xv_set(xv_get(messages, MENU_NTH_ITEM, 1), MENU_STRING,
	       (task->task_msgFlags & TASK_SHOW_MESSAGES) ?
	       UIGET("Stop Showing Messages") : UIGET("Start Showing Messages"),
	       MENU_INACTIVE, FALSE,
	       NULL);
	xv_set(xv_get(messages, MENU_NTH_ITEM, 2), MENU_STRING,
	       (task->task_msgFlags & TASK_LOG_MESSAGES) ?
	       UIGET("Don't Log Messages") : UIGET("Log Messages"),
	       MENU_INACTIVE, FALSE,
	       NULL);
    } else {
	xv_set(xv_get(messages, MENU_NTH_ITEM, 1), MENU_INACTIVE, TRUE, NULL);
	xv_set(xv_get(messages, MENU_NTH_ITEM, 2), MENU_INACTIVE, TRUE, NULL);
    }
}

int
pm_SelectProcess(row)
    int         row;
{
    if (row != pm_SelectedProcess) {
	if (pm_SelectedProcess == -1)
	    setLeftFooter("");
	pm_SelectedProcess = row;
	pm_UpdateProcessItems();
    }
}

int
pm_ToggleMessages(row)
    int         row;
{
    pm_task_t  *task;

    assert(row != -1);
    if (task = pm_FindTaskInView(row, pm_ProcessView)) {
	if (task->task_msgFlags & TASK_SHOW_MESSAGES)
	    task->task_msgFlags &= ~TASK_SHOW_MESSAGES;
	else
	    task->task_msgFlags |= TASK_SHOW_MESSAGES;
    }
    pm_UpdateProcessItems();

}

int
pm_ToggleLogging(row)
    int         row;
{
    pm_task_t  *task;

    assert(row != -1);
    if (task = pm_FindTaskInView(row, pm_ProcessView)) {
	if (task->task_msgFlags & TASK_LOG_MESSAGES) {
	    task->task_msgFlags &= ~TASK_LOG_MESSAGES;
	} else
	    task->task_msgFlags |= TASK_LOG_MESSAGES;
    }
    pm_UpdateProcessItems();
}

#define MAX_LOG_SIZE 64000

/* AMAZING! */

void
maybePurgeLog(textsw)
    Textsw textsw;
{
    int first, last, size;
    int length;
    char *temp;

    if (xv_get(textsw, TEXTSW_LENGTH) > MAX_LOG_SIZE)
	textsw_reset(textsw, 0, 0);
}

void
setPanelItemActive(item, active)
    Panel_item item;
    int active;
{
    int oldActive = ! xv_get(item, PANEL_INACTIVE);

    /* If new state and old state are the same, return. */

    if ((active && oldActive) || ((! active) && (! oldActive)))
	return;

    xv_set(item, PANEL_INACTIVE, ! active, NULL);
}

/*
 * Handle resizing of the PM base window.
 * For the moment, just make the process list the width of the window.
 * In the future, it would be best to divide the space between the
 * process list and the message window.
 */

void
resizeFrame(frame)
    Frame frame;
{
    int width = xv_get(frame, XV_WIDTH);
    int height = xv_get(frame, XV_HEIGHT);
    Panel_item list = pm_BaseWindow->Process_List;
    Scrollbar sb = xv_get(list, PANEL_LIST_SCROLLBAR);
    int sb_width = xv_get(sb, XV_WIDTH);

    assert(frame == pm_BaseWindow->BaseWindow);
    
    xv_set(list,
	   PANEL_LIST_WIDTH, width - sb_width - xv_get(list, XV_X),
	   NULL);
}
