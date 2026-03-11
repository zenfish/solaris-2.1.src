#ident "@(#)pm_funcs.c	3.21 18 Jul 1991 SMI"

/*
 Copyright (c) 1990, Sun Microsystems, Inc.  RESTRICTED RIGHTS LEGEND:
 Use, duplication, or disclosure by the Government is subject to
 restrictions as set forth in subparagraph (c)(1)(ii) of the Rights in
 Technical Data and Computer Software clause at DFARS 52.227-7013 and
 in similar clauses in the FAR and NASA FAR Supplement.
*/

#include <assert.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <string.h>
#include <errno.h>

#ifdef SVR4
#include <sys/filio.h>
#endif

#include <xview/xview.h>
#include <xview/panel.h>
#include <tt_c.h>

#include <pm_private/pm.h>
#include <pm/pm_proto.h>
#include "pm_database.h"
#include "pm_view.h"
#include "pm_ui.h"
#include "pm_mgr.h"
#include "pm_globals.h"
#include "pm_messages.h"

#ifndef SVR4
extern char *sys_errlist[];
#endif

/*	Kludge for SVR4 ahead...watch your step.... */
#ifdef DEBUG

#ifdef SVR4
int
malloc_verify (void)
{
	return 1;
}

#endif /* SVR4 */

#include <malloc.h>

#ifdef SVR4
extern struct mallinfo
mallinfo(void)
{
	struct mallinfo		foo;
	return foo;
}
#endif /* SVR4 */

extern struct mallinfo InitialMallInfo;

struct mallinfo
printmalldiff(s, mi, oldmi)
    char *s;
    struct mallinfo mi;
    struct mallinfo oldmi;
{
    int free = (mi.fsmblks + mi.fordblks) - (oldmi.fsmblks + oldmi.fordblks);
    int allocated = (mi.usmblks + mi.uordblks) - (oldmi.usmblks + oldmi.uordblks);
    printf("%20.20s: Arena=%5d, Allocated=%5d, Free=%5d\n",
	   s, mi.arena - oldmi.arena, allocated, free);
#ifdef DEBUGALLOC
    pm_AllocInfo(s);
#endif
    return mi;
}
#endif

static	struct	itimerval	timer = {{0, 300000}, {0, 300000}};

static void
newProcessView()
{
    pm_process_view_t* newview;

    if (! pm_ProcessView || pm_ProcessView->pv_dirty) {
	newview = pm_BuildProcessView(0);
	pm_ShowProcessView(newview, pm_BaseWindow->Process_List);
	if (pm_ProcessView)
	    pm_DestroyProcessView(pm_ProcessView);
	pm_ProcessView = newview;
	pm_UpdateProcessItems();
    }
}

static void
handleDestroyNotify(xev)
    XEvent	*xev;
{
    XDestroyWindowEvent *destroy = (XDestroyWindowEvent *) xev;
    pm_owner_t * o;
    char buf[512];

#ifdef DEBUG
    (void) printmalldiff("before destroy", mallinfo(), InitialMallInfo);
#endif
    if (o = pm_FindOwnerByWindow(destroy->window)) {
	sprintf(buf, "Owner '%s' disappeared", o->owner_name);
	setLeftFooter(buf);
#ifdef DEBUG
	malloc_verify();
#endif
	pm_DeleteOwner(o);
#ifdef DEBUG
	malloc_verify();
#endif
	if (pm_ProcessView)
	    pm_ProcessView->pv_dirty = TRUE;
#ifdef DEBUG
	malloc_verify();
#endif
    } else {
#ifdef DEBUG
	fprintf(stderr, "DestroyNotify from unknown window 0x%x\n",
		destroy->window);
#endif
    }
#ifdef DEBUG
    (void) printmalldiff("after destroy", mallinfo(), InitialMallInfo);
#endif
}

#define N_FLASHS 9

static int flashCount;

cancelFlash(client)
    Notify_client client;
{
    notify_set_itimer_func(client, NOTIFY_FUNC_NULL,
			   ITIMER_REAL, NULL, NULL);
    flashCount = 0;
}

static Notify_value
flashProc(client, which)
    Notify_client client;
    int which;
{
    if (++flashCount > N_FLASHS) {
	cancelFlash(client);
	useMessageIcon(pm_BaseWindow->BaseWindow);
	flashCount = 0;
    }
    else if (flashCount % 2)
	useMessageIcon(pm_BaseWindow->BaseWindow);
    else
	useInvMessageIcon(pm_BaseWindow->BaseWindow);
    return NOTIFY_OK;
}


static void
handleMessage(m)
    Tt_message m;
{
    pm_owner_t *owner;
    pm_task_t  *task;
    pm_logentry_t *log;
    int mark;

#ifdef DEBUG
    fprintf(stderr,"handleMessage: message=0x%x, state=%d\n",
	    m, tt_message_state(m));
    (void) printmalldiff("before message", mallinfo(), InitialMallInfo);
#endif

    if (tt_message_state(m) != TT_SENT)
	return;

    switch (pm_WhichMessage(m)) {
      case PM_MSG_REGISTER_TASK:
	if ((task = pm_RegisterTaskMsg(m)) && pm_ProcessView)
	    pm_ProcessView->pv_dirty = TRUE;
#ifdef DEBUG
    (void) printmalldiff("after RegisterTask", mallinfo(), InitialMallInfo);
#endif
	break;

      case PM_MSG_SET_TASK_ATTRS:
	if ((task = pm_SetTaskAttrsMsg(m)) && pm_ProcessView)
	    pm_ProcessView->pv_dirty = TRUE;
#ifdef DEBUG
    (void) printmalldiff("after SetTaskAttrs", mallinfo(), InitialMallInfo);
#endif
	break;

    case PM_MSG_UNREGISTER_TASK:
	if (pm_UnregisterTaskMsg(m) == 0 && pm_ProcessView)
	    pm_ProcessView->pv_dirty = TRUE;
#ifdef DEBUG
    (void) printmalldiff("before UnregisterTask", mallinfo(), InitialMallInfo);
#endif
	break;

    case PM_MSG_REGISTER:
	if ((owner = pm_RegisterMsg(m)) == 0 && pm_ProcessView)
	    pm_ProcessView->pv_dirty = TRUE;
#ifdef DEBUG
    (void) printmalldiff("after Register", mallinfo(), InitialMallInfo);
#endif
	break;

    case PM_MSG_UNREGISTER:
	if (pm_UnregisterMsg(m) == 0 && pm_ProcessView)
	    pm_ProcessView->pv_dirty = TRUE;
#ifdef DEBUG
    (void) printmalldiff("after Unregister", mallinfo(), InitialMallInfo);
#endif
	break;

    case PM_MSG_LOG:
	log = pm_LogEntryMsg(m);

	if (log) {
	    pm_AddLogEntry(log);
	    useMessageIcon(pm_BaseWindow->BaseWindow);
	    if (pm_ActionFlags & PM_ACTION_BEEP)
		XBell(pm_Display, 0);
	    if (pm_ActionFlags & PM_ACTION_OPEN) {
		if (xv_get(pm_BaseWindow->BaseWindow, FRAME_CLOSED))
		    xv_set(pm_BaseWindow->BaseWindow, FRAME_CLOSED, FALSE, NULL);
	    } else if (pm_ActionFlags & PM_ACTION_FLASH) {
		if (flashCount == 0) {
		    notify_set_itimer_func(pm_BaseWindow->BaseWindow,
					   flashProc, ITIMER_REAL, &timer, NULL);
		}
	    }
#ifdef DEBUG
	(void) printmalldiff("after Log", mallinfo(), InitialMallInfo);
#endif /* DEBUG */
	}
	break;

    default:
	break;
    }

    newProcessView();
}


Notify_value
pm_tt_input_func(client, fd)
    Notify_client client;
    int fd;
{
    Tt_message m;
    int count = 0;

    while (m = tt_message_receive()) {
        if (tt_pointer_error(m) == TT_ERR_NOMP) {    
	    errorNotice(EGET("ToolTalk server died"));
	    /* NOTREACHED */
	    notify_set_input_func(client, NOTIFY_FUNC_NULL, tt_fd());
	}
	handleMessage(m);
	count++;
	tt_message_destroy(m);
    }

#ifdef DEBUG
    if (count > 1)
	fprintf(stderr, "pm: pm_tt_input_func -- batched %d messages\n", count);
#   endif /* DEBUG */

    return NOTIFY_DONE;
}

/*
 * Input function for the PM window.
 */

Notify_value
pm_x_input_func(client, fd)
    Notify_client client;
    int         fd;
{
    long        bytes;
    Display    *dpy = (Display *) client;
    int cmds = 0;

    assert(fd == XConnectionNumber(pm_Display));
    assert(dpy == pm_Display);
#ifdef undef /* Keep this section of code around for its historical
		value, but it's actually unecessary.	*/
#ifdef DEBUGALLOC
    malloc_verify();
    (void) printmalldiff("pm_input_func", mallinfo(), InitialMallInfo);
#endif

    if (ioctl(fd, FIONREAD, &bytes) == -1 || (bytes == 0)) {
#ifdef DEBUG
	/* Analyze error. */
	if (bytes == 0)
	    errorNotice(EGET("FIONREAD returned 0.\n"));
	else
#ifdef SVR4
	    errorNotice(strerror(errno));
#else
	    errorNotice(sys_errlist[errno]);
#endif

#else	
	errorNotice(EGET("Connection to X11 server failed"));

	/* NOTREACHED */
/*	notify_set_input_func(client, NOTIFY_FUNC_NULL, fd);
	return NOTIFY_DONE; */
#endif
    }
#endif /* undef */ 

    while (XPending(dpy)) {
	XEvent      xev;

	XNextEvent(dpy, &xev);

	switch (xev.type) {
	  case DestroyNotify:
	    handleDestroyNotify(&xev);
	    cmds++;
	    break;
	  default:
	    break;
	}
    }
#ifdef DEBUG
    fprintf(stderr, "Processed %d commands.\n", cmds);
#endif
    newProcessView();

    return NOTIFY_DONE;
}

extern void resizeFrame();

Notify_value
BaseWindowNotify(frame, event, arg, type)
    Frame       frame;
    Event      *event;
    Notify_arg  arg;
    Notify_event_type type;
{
    Notify_value val;
    static Rect old_pos;
    Rect new_pos;

    switch(event_action(event)) {
      case ACTION_CLOSE:
	useProcessIcon(frame);
	break;

      case ACTION_OPEN:
	cancelFlash(pm_BaseWindow->BaseWindow);
	break;
    }

    val = notify_next_event_func(frame, (Notify_event) event, arg, type);

    switch(event_action(event)) {
      case WIN_RESIZE:
	frame_get_rect(frame, &new_pos);
	if (new_pos.r_width != old_pos.r_width ||
	    new_pos.r_height != old_pos.r_height) {
	    resizeFrame(frame);
	    old_pos = new_pos;
	}
    }

    return val;
}

Notify_value
BaseWindowDestroy(client, status)
    Notify_client client;
    Destroy_status status;
{
#ifdef DEBUG
    malloc_verify();
#endif

    if (status == DESTROY_CHECKING) {
	textsw_reset(pm_BaseWindow->Messages_TextPane, 0, 0);
#ifdef DEBUG
	malloc_verify();
#endif
    }
    return notify_next_destroy_func(client, status);
}

