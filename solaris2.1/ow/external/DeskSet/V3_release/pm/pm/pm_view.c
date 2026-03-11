#ident "@(#)pm_view.c	3.8 18 Jun 1991 SMI"

/*
 Copyright (c) 1990, Sun Microsystems, Inc.  RESTRICTED RIGHTS LEGEND:
 Use, duplication, or disclosure by the Government is subject to
 restrictions as set forth in subparagraph (c)(1)(ii) of the Rights in
 Technical Data and Computer Software clause at DFARS 52.227-7013 and
 in similar clauses in the FAR and NASA FAR Supplement.
*/

#include <assert.h>
#include <string.h>
#include <stdio.h>
#include <X11/Xlib.h>

#include <xview/xview.h>
#include <xview/panel.h>
#include <xview/textsw.h>
#include <xview/xv_xrect.h>

#include <pm/pm_proto.h>
#include <pm_private/pm.h>

#include "pm_ui.h"
#include "pm_database.h"
#include "pm_view.h"

#include "pm_globals.h"
#include "pm_messages.h"

static int view_I = 0;
static pm_task_t **view_Tasks = 0;
static Server_image *view_Glyphs;
static char ** view_PNames;

#define running_width 16
#define running_height 16
static unsigned short running_bits[] = {
#include "RunGlyph.icon"
};

#define stopped_width 16
#define stopped_height 15
static unsigned short stopped_bits[] = {
#include "StopGlyph.icon"
};

#define cancelled_width 16
#define cancelled_height 16
static unsigned short cancelled_bits[] = {
#include "CancelGlyph.icon"
};

static Server_image running_image;
static Server_image stopped_image;
static Server_image cancelled_image;

pm_InitView()
{
    running_image =
	(Server_image) xv_create(NULL, SERVER_IMAGE,
				 XV_WIDTH, running_width,
				 XV_HEIGHT, running_height,
				 SERVER_IMAGE_BITS, running_bits,
				 NULL);
    stopped_image =
	(Server_image) xv_create(NULL, SERVER_IMAGE,
				 XV_WIDTH, stopped_width,
				 XV_HEIGHT, stopped_height,
				 SERVER_IMAGE_BITS, stopped_bits,
				 NULL);
    cancelled_image =
	(Server_image) xv_create(NULL, SERVER_IMAGE,
				 XV_WIDTH, cancelled_width,
				 XV_HEIGHT, cancelled_height,
				 SERVER_IMAGE_BITS, cancelled_bits,
				 NULL);
}

static Server_image
stateGlyph(state)
    Pm_task_state state;
{
    switch (state) {
      case TASK_STATE_RUNNING:
	return running_image;
        break;

      case TASK_STATE_SUSPENDED:
	return stopped_image;
	break;

      default:
	return cancelled_image;
	break;
    }
/*NOTREACHED*/
}
    


static char *
stateName(state)
    Pm_task_state state;
{
    switch (state) {
      case TASK_STATE_RUNNING:
	return UIGET("is running");
        break;
      case TASK_STATE_SUSPENDED:
	return UIGET("is suspended");
	break;
      default:
	return UIGET("is an an unknown state");
	break;
    }
    /*NOTREACHED*/
}

static char *
taskPName(t)
    pm_task_t *t;
{
    char *s;
    char buf[512];

    sprintf(buf, "%s: %s", t->task_owner->owner_name, t->task_name);

    s = NEWSTR(buf);
    return s;
}

/*ARGSUSED*/
static void
addTaskView(t, c)
    pm_task_t *t;
    void *c;
{
    int i = view_I++;

#ifdef DEBUG
    malloc_verify();
#endif
    view_Tasks[i] = t;
    view_Glyphs[i] = stateGlyph(t->task_state);
    view_PNames[i] = taskPName(t);
#ifdef DEBUG
    malloc_verify();
#endif
}

/*ARGSUSED*/
pm_process_view_t *
pm_BuildProcessView(sort)
    pv_sort_t sort;
{
    pm_process_view_t *view;
    int n;

    view = NEW(pm_process_view_t);
    n = pm_TaskCount();

    if (view->pv_n = n) {
	view_Tasks = view->pv_tasks =
	    (pm_task_t **) pm_Calloc(sizeof(pm_task_t *), n);
	view_Glyphs = view->pv_glyphs =
	    (Server_image *) pm_Calloc(sizeof(Server_image), n);
	view_PNames = view->pv_pnames = (char **) pm_Calloc(sizeof(char *), n);

	view_I = 0;
	pm_ForAllTasks(addTaskView, 0);
    }

    /* sort ... */

    return view;
}
    
void
pm_DestroyProcessView(view)
    pm_process_view_t *view;
{
    int i;

    if (view->pv_n) {
	for (i = 0; i < view->pv_n; i++)
	    pm_FreeStr(view->pv_pnames[i]);
	pm_Free(view->pv_tasks, view->pv_n * sizeof(pm_task_t *));
	pm_Free(view->pv_glyphs, view->pv_n * sizeof(Server_image));
	pm_Free(view->pv_pnames, view->pv_n * sizeof(char *));
    }

    pm_Free(view, sizeof(pm_process_view_t));
}

char *
timeStamp(timePtr)
    struct timeval *timePtr;
{
    struct tm *tm;
    time_t time;
    char buf[512];

    if (timePtr)
	time = timePtr->tv_sec;
    else {
	struct timeval timeval;
	gettimeofday(&timeval, (struct timezone *) NULL);
	time = timeval.tv_sec;
    }

    tm = localtime(&time);

    if (strftime(buf, 256, "%c", tm))
	return buf;
    else
	return "Unknown time";
}


void
logLogEntry(logentry, writeToLog)
    pm_logentry_t *logentry;
    Bool writeToLog;		/* If true, write to log file. */
{
    char stamp[BUFSIZ];
    char msg[BUFSIZ];
    Textsw      textsw = pm_BaseWindow->Messages_TextPane;
    pm_task_t *task = logentry->log_task;

    if (task->task_msgFlags & (TASK_SHOW_MESSAGES|TASK_LOG_MESSAGES)) {
	sprintf(stamp, "-- %s %s[%d]: %s --\n",
		timeStamp(&logentry->log_time),
		task->task_owner->owner_name, task->task_id,
		task->task_name ? task->task_name : "Anonymous");

	sprintf(msg, "   %s\n", logentry->log_msg);

	if (task->task_msgFlags & TASK_SHOW_MESSAGES) {
	    maybePurgeLog(textsw);
	    textsw_insert(textsw, stamp, strlen(stamp));
	    textsw_insert(textsw, msg, strlen(msg));    
	}

	if (writeToLog && (task->task_msgFlags & TASK_LOG_MESSAGES)) {
	    if (pm_LogFileFD >= 0) {
		write(task->task_logFileFD, stamp, strlen(stamp));
		write(task->task_logFileFD, msg, strlen(msg));
	    }
	}
    }
}
    

static void
normalizeMessages()
{
    Textsw      textsw = pm_BaseWindow->Messages_TextPane;
    textsw_possibly_normalize(textsw,
			      (Textsw_index) xv_get(textsw,
						    TEXTSW_INSERTION_POINT));
}


static void
logCount (t, count)
    pm_task_t *t;
    void *count;
{
    int * iptr = (int *) count;
    *iptr += t->task_nLogEntries;
}

static int
countLogEntries()
{
    int count = 0;

    pm_ForAllTasks(logCount, (void *) &count);

    return count;
}

struct log_closure {
    pm_logentry_t ** entry;
};

static void
logAdd(e, c)
    pm_logentry_t *e;
    struct log_closure *c;
{
    *(c->entry++) = e;
}

static void
buildLogTable(table, n)
    pm_logentry_t *table[];
    int n;
{
    struct log_closure c;

    c.entry = table;
    pm_ForAllLogEntries(logAdd, (void *) &c);
}

static int
logCompare(va, vb)
#ifdef __STDC__
    const void *va;
    const void *vb;
#else
    void *va;
    void *vb;
#endif
{
    pm_logentry_t **a = (pm_logentry_t **) va;
    pm_logentry_t **b = (pm_logentry_t **) vb;

    if ((*a)->log_time.tv_sec < (*b)->log_time.tv_sec)
	return -1;
    else if ((*a)->log_time.tv_sec > (*b)->log_time.tv_sec)
	return 1;
    return 0;
}

static void
sortLogTable(table, n)
    pm_logentry_t *table[];
    int n;
{
    qsort(table, n, sizeof(pm_logentry_t *), logCompare);
}
	
	     
static void
insertLogTable(table, n)
    pm_logentry_t *table[];
    int n;
{
    int i;

    for (i = 0; i < n; i++) {
	logLogEntry(table[i], False);
    }
}

static void
rebuildMessages()
{
    int n = countLogEntries();
    pm_logentry_t **table;

    table = (pm_logentry_t **) pm_Calloc(sizeof(pm_logentry_t *), n);
    buildLogTable(table, n);
    sortLogTable(table, n);
    insertLogTable(table, n);
    pm_Free(table, sizeof(pm_logentry_t *) * n);
}

void
pm_CleanUpMessages()
{
    textsw_reset(pm_BaseWindow->Messages_TextPane, 0, 0);
    rebuildMessages();
    normalizeMessages();
}



void
pm_AddLogEntry(logentry)
    pm_logentry_t *logentry;
{
    logLogEntry(logentry, True);
    normalizeMessages();
}

void
pm_LogTermination(task)
    pm_task_t *task;
{
    pm_logentry_t *log;
    struct timeval timeval;
    char *msg;

#ifdef notyet
    switch(task->task_state) {
      case TASK_COMPLETED:
	msg = UIGET("Process completed.");
	break;
      case TASK_CANCELLED:
	msg = UIGET("Process cancelled.");
	break;
      case TASK_FAILED:
	msg = UIGET("Process failed.");
	break;
      default:
	msg = UIGET("Process still running?");
	break;
    }
#endif

    msg = UIGET("Process completed");

    gettimeofday(&timeval, (struct timezone *) NULL);
    log = pm_CreateLogEntry(task, timeval, PM_TASK_LOG_PRI_NOTICE, NEWSTR(msg));
    if (log)
	pm_AddLogEntry(log);
}


#ifdef undef
void
logTaskUpdate(task)
    pm_task_t *task;
{
    char        buf[512];
    Textsw      textsw = pm_BaseWindow->Messages_TextPane;
    char	*stamp;
    stamp = timeStamp(buf, (struct timeval *) NULL);
    textsw_insert(textsw, stamp, strlen(stamp));

/* REMIND: I18N */
    sprintf(buf, "  Process '%s'[%d] %s\n",
	    task->task_name ? task->task_name : "Anonymous",
	    task->task_id,
	    stateName(task->task_state));

    textsw_insert(textsw, buf, strlen(buf));

    textsw_possibly_normalize(textsw,
		      (Textsw_index) xv_get(textsw, TEXTSW_INSERTION_POINT));
}

void
logNewOwner(owner)
    pm_owner_t *owner;
{
    char        buf[512];
    Textsw      textsw = pm_BaseWindow->Messages_TextPane;
    char	*stamp;

    stamp = timeStamp(buf, (struct timeval *) NULL);
    textsw_insert(textsw, stamp, strlen(buf));

/* REMIND: I18N */
    sprintf(buf, "  '%s' has registered with the Process Manager.\n",
	    owner->owner_name);

    textsw_insert(textsw, buf, strlen(buf));
    textsw_possibly_normalize(textsw,
		      (Textsw_index) xv_get(textsw, TEXTSW_INSERTION_POINT));
}

void
logOwnerWithdrawal(owner)
    pm_owner_t *owner;
{
    char        buf[512];
    Textsw      textsw = pm_BaseWindow->Messages_TextPane;

    timeStamp(buf, (struct timeval *) NULL);
    textsw_insert(textsw, buf, strlen(buf));

/* REMIND: I18N */
    sprintf(buf, "  '%s' withdrew from the Process Manager\n",
	    owner->owner_name);

    textsw_insert(textsw, buf, strlen(buf));
    textsw_possibly_normalize(textsw,
		      (Textsw_index) xv_get(textsw, TEXTSW_INSERTION_POINT));
}

#endif /* undef */
