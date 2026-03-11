#ident "@(#)sched.c	24.32 92/01/31 LIBNUCLEUS SMI"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */


#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>

#include <sys/types.h>
#include <sys/time.h>
#include <errno.h>
#include <NeWS/PostScript.h>
#include <NeWS/input.h>
#include <NeWS/environ.h>

#ifdef SYSV
#include <unistd.h>
#endif

#define UPDATE_CURRENTTIME

/* Scheduler database */

static struct pq_header
    runnable_set,    /* run next time (runnable_process) */
    running_set,     /* run this time (runnable_process) */
    priority_waitq,  /* waiting on priority (priority_wait) */
    eventdist_waitq, /* waiting on event distribution (eventdist_wait) */
 /* process_waitq, *//* waiting on others procs (process_wait) */
 /* monitor_waitq, *//* waiting on a monitor (monitor_wait) */
   *io_waitq;        /* waiting on io (> 0) */


/* minimum priority for a process to run (see priority_waitq) */
static int      server_run_priority;

/* event that processes are waiting for (see eventdist_waitq) */
REF             eventdist_wait_event;

extern int      selectable_files;

int             damage_inhibited,
                distribution_count,
                io_ready;         /* to be set by SIGIO handler */

struct execution_environment *current_process;
int current_timeout;
REF current_vm;
Pool *current_pool;
struct saveset *current_savelog;

struct object damage_keyword,
              unmapped_keyword,
              unviewable_keyword,
              colormap_keyword,
              gravity_keyword,
              visibility_keyword,
              subunmapped_keyword,
              subunviewable_keyword,
              subgravity_keyword,
	      mappingnotify_keyword,
	      keysymmap_keyword,
	      modifiermap_keyword,
              obscured_keywords[3];

REF             eventq;
struct corpus  *last_event_queued;


REF             last_event_keystate;
TimeStamp       lastEventTime;

fract		lastEventX,
		lastEventY;

unsigned int    event_serial_number;
static int      max_fds;

extern int      screenIsSaved;    /* screen saver */
extern TimeStamp     ScreenSaverTime;
extern TimeStamp     *NextAlarm;
TimeStamp       time_of_last_input;

extern void     SaveScreens();
extern int	osi_statcoredevices();

extern void 	enqueue_runnable();

extern void     enqueue_priority_waiter();
extern void     notify_priority_waiters();
extern void     enqueue_eventdist_waiter();
extern void     notify_eventdist_waiters();
extern void     enqueue_monitor_waiter();
extern void     notify_monitor_waiters();
extern void     enqueue_process_waiter();
extern void     notify_process_waiters();
extern void     enqueue_io_waiter();
extern void     notify_io_waiters();

#define ScreenSaverOn() SaveScreens(SCREEN_SAVER_FORCER, 1)

extern char 	*malloc();
extern void 	add_selectable_inputfile();
extern void 	add_selectable_outputfile();
extern void     osi_lockdevice();
extern void     osi_unlockdevice();
extern void     set_virtual_timer();
extern void     clr_virtual_timer();

#define MAX_events_distributed 10
int             compat_input_queue_lock;    /* input queue locking */

extern int      xnews_input_outstanding;

extern void     run_process();
extern void     timeout_process();


int
scheduler_wants_control()
{
    register TimeStamp *alarmtime;
    register int alarm_expired;

    /* Called from Xinterp to decide if X should yield */

#ifdef UPDATE_CURRENTTIME
    (void) GetCurrentTime();
#endif

    alarmtime = NextAlarm;
    alarm_expired = (alarmtime != NULL)
        && (CompareTimeStamps(alarmtime, &currentTime) != LATER);

    return (io_ready
        || alarm_expired
            || pq_head(runnable_set) != NULL
                || pq_head(running_set) != NULL);
}


int
should_process_pause()
{
    register TimeStamp *alarmtime;
    register int alarm_expired;

    /* Called from pause_prim to decide if ps should yield */

#ifdef UPDATE_CURRENTTIME
    (void) GetCurrentTime();
#endif

    alarmtime = NextAlarm;
    alarm_expired = (alarmtime != NULL)
        && (CompareTimeStamps(alarmtime, &currentTime) != LATER);

    return (io_ready
        || alarm_expired
            || xnews_input_outstanding
                || (!is_ref_zero(eventq))
                    || pq_head(runnable_set) != NULL
                        || pq_head(running_set) != NULL);
}


/*
 * see if there are events that need to be distributed at the present time
 * (as defined by 'now').
 * 
 * take heed of the input queue lock.
 */

void
distribute_queued_event(nowtime)
    TimeStamp         nowtime;
{
    register TimeStamp *now = &nowtime;
    REF             ev;
    register struct corpus *e;
    int             events_distributed;

    if (input_queue_lock.count > 0 &&
		CompareTimeStamps(&input_queue_lock.timer, now) == EARLIER) {
        input_queue_lock.count = -input_queue_lock.count;
        osi_server_message(MESSAGE_WARNING, "input queue lock broken!\n");
    }
    ev = eventq;
    e = corpus_of((ev));
    events_distributed = 0;
    while (input_queue_lock.count <= 0
           && !compat_input_queue_lock
           && events_distributed < MAX_events_distributed
           && e != 0
           && CompareTimeStamps(&e->corpus.event.time, now) != LATER) {
        eventq = e->corpus.event.next;
        if (e == last_event_queued)
            last_event_queued = (struct corpus *) 0;
        zero_ref(e->corpus.event.next);
        if (!e->corpus.event.serial)
            e->corpus.event.serial = ++event_serial_number;
        if (CompareTimeStamps(&e->corpus.event.time, &lastEventTime) == LATER)
            lastEventTime = e->corpus.event.time;
        if (raw_keyboard || !e->corpus.event.keyboard_event)
            determine_keystate(e);
        e->corpus.event.is_queued = 0;
        distributeevent(&ev);
        decref(last_event_keystate);
        last_event_keystate = e->corpus.event.kstate;
        incref(last_event_keystate);

        /*
         * Now see if this event is the one that the eventdist
         * waiters are waiting on
         */

        if (equal_ref(ev, eventdist_wait_event)) {
            notify_eventdist_waiters();
            decref(eventdist_wait_event);
            zero_ref(eventdist_wait_event);
        }
        decref(ev);
        ev = eventq;
        e = corpus_of(ev);
        events_distributed++;
    }

    distribution_count = 0;
}


void
RunScheduler()
{
    TimeStamp now, then, t;
    register TimeStamp *alarmtime;
    register int alarm_expired;

    set_virtual_timer(timeout_process, NULL, 1, 0);

    while (TRUE) {
        cs_cursorin();
        cs_overlaysup();

	now = GetCurrentTime();
	alarmtime = NextAlarm;
	alarm_expired = (alarmtime != NULL)
            && (CompareTimeStamps(alarmtime, &now) != LATER);

        if (pq_head(runnable_set) == NULL
            && is_ref_zero(eventq)
            && selectable_files == 0)
            break;    /* no work, so retire */

	/*
	 * Handle pending input
	 */
        if (xnews_input_outstanding) {
            EventsHaveSelected(0);
        }

        /*
         * Give device specific code a chance to release exclusive
         * access rights to the display.  0 SCREENE implies unlock
         * all displays.
         */
        osi_unlockdevice((struct screeninfo *) 0);

        if (io_ready
            || alarm_expired
            || (pq_head(runnable_set) == NULL
                && (is_ref_zero(eventq)
                    || (input_queue_lock.count > 0
                        && CompareTimeStamps(&input_queue_lock.timer, &now)
                            == LATER)
                    || CompareTimeStamps(&corpus_of(eventq)->corpus.event.time,
                        &now) == LATER))) {

            WaitForInput(now, (pq_head(runnable_set) != NULL));
        } else {
            /*
             * Give device specific code a chance to gain
             * exclusive access rights to the display.  0 SCREENE
             * implies lock all displays.
             */
            osi_lockdevice((struct screeninfo *) 0);
        }

        now = currentTime;

        /*
         * ScreenSaverTime was provided in milliseconds We only worry about
         * second resolution
         */
        if (ScreenSaverTime.wsec && screenIsSaved) {
	    t = SubTimeStamps(&now, &time_of_last_input);
	    if (CompareTimeStamps(&t, &ScreenSaverTime) == LATER) {

		/* jw - check so that screensaver won't kick in if we
		 * spend too much time in a SunView window.  Pull this
		 * check when we get rid of SunView binary compatibility.
		 */
		if (osi_statcoredevices(&ScreenSaverTime, &now)) {
                    ScreenSaverOn();
		} else {
    		    time_of_last_input = GetCurrentTime();
		}
	    }
        }

        if (!is_ref_zero(eventq)) {
            distribute_queued_event(now);
        }

        running_set = runnable_set;
        pq_clear(runnable_set);
        while (pq_head(running_set) != NULL) {
            register struct execution_environment *ee;

            cs_cursorin();

            ee = pq_head(running_set);
            pq_remove(running_set, ee, nextq);

            assert(ee != pq_head(running_set));

            run_process(ee);
        }

        compat_input_queue_lock = 0;
    }

    shutdownserver(0);
}


shutdownserver(status)
    register int    status;
{
    cs_disablecursor();
    restore_keyboard();

    psio_flush(psio_stdout);
    psio_flush(psio_stderr);

    fflush(stdout);
    fflush(stderr);

    if (status != 0) {
        osi_server_message(MESSAGE_ERROR,
			"xnews: programming error - please report it.\n");
    }
    exit(status);
}


/*
 * evt is the event to be enqueued.  compress_event specifies whether or not
 * event compression should be applied to this event.
 */
void
add_event_to_queue(evt, collapse_motion)
    REF             evt;
    int             collapse_motion;
{
    register struct corpus *event = corpus_of(evt);
    register struct corpus *q, *qnext;
    register TimeStamp *evtime = &event->corpus.event.time;

    assert(event->type == event_type);
    assert(!event->corpus.event.is_queued);
    assert(evtime->fsec < FSEC_PER_WSEC);

    event->corpus.event.is_interest = 0;
    event->corpus.event.is_exclusive = 0;
    event->corpus.event.serial = 0;
    if (last_event_queued &&
        CompareTimeStamps(
		evtime, &last_event_queued->corpus.event.time) != EARLIER) {
        q = last_event_queued;
        assert(last_event_queued->refcount > 0);
        assert(last_event_queued->corpus.event.is_queued);
    } else {
        q = corpus_of(eventq);
        if (q==0 || CompareTimeStamps(evtime,&q->corpus.event.time)==EARLIER) {
            event->corpus.event.next = eventq;
            eventq = evt;
            last_event_queued = event;
            event->corpus.event.is_queued = 1;
            return;
        }
    }
    while ((qnext = corpus_of(q->corpus.event.next))
    	&& CompareTimeStamps(&qnext->corpus.event.time, evtime) != LATER) { 
        assert(!q->corpus.event.is_interest);
        assert(q->corpus.event.is_queued);
        q = qnext;
    }
    if (collapse_motion && collapsePtrMotion
        && (event->corpus.event.locationnotset == q->corpus.event.locationnotset)
        && equal_object(&event->corpus.event.name, &q->corpus.event.name)
        && equal_object(&event->corpus.event.action, &q->corpus.event.action)) {
        if (event->corpus.event.locationnotset) {
            q->corpus.event.delta_x += event->corpus.event.delta_x;
            q->corpus.event.delta_y += event->corpus.event.delta_y;
        } else {
            q->corpus.event.loc_x = event->corpus.event.loc_x;
            q->corpus.event.loc_y = event->corpus.event.loc_y;
        }
        decref(evt);
    } else {
        event->corpus.event.next = q->corpus.event.next;
        q->corpus.event.next = evt;
        last_event_queued = event;
        event->corpus.event.is_queued = 1;
    }
    return;
}

void
enqueueEvent(evt, collapse_motion)
    REF             evt;
    int             collapse_motion;
{
    /*
     * sort event into queue
     */
    add_event_to_queue(evt, collapse_motion);
    /*
     * now see if there are any events that want to be distributed
     */
    distribute_queued_event(currentTime);
}


void
dequeueEvent(evt)
    REF evt;
{
    register struct corpus *event;
    register struct corpus *q;

    assert(evt.type == event_type);

    event = corpus_of(evt);
    assert(event->type == event_type);

    if (!event->corpus.event.is_queued)
        return;

    q = corpus_of(eventq);
    assert(q != NULL);

    if (q == event) {
        eventq = event->corpus.event.next;
    } else {
        while (TRUE) {
            register struct corpus *tc;

            tc = corpus_of(q->corpus.event.next);

            if (tc == event) {
                q->corpus.event.next = event->corpus.event.next;
                break;
            }

            q = tc;
            assert(q != NULL);
        }
    }

    event->corpus.event.is_queued = FALSE;
    zero_ref(event->corpus.event.next);

    if (event == last_event_queued)
        last_event_queued = (struct corpus *) NULL;

    decref(evt);
}


enum error_type
run_recursed_process(ee, obj)
    register struct execution_environment *ee;
    register struct object *obj;
{
    register enum error_type err;

    /* assume that ee->estack_ptr points at currently running primitive */

    assert(ee == current_process);

    if (ee->estack_ptr + 3 > ee->estack_limit
            && grow_estack(ee, 3)) {
        return execstackoverflow_error_code;
    }

    adj_estack(1);

    estack_p = superstopped_cont;
    estack_cnt = 1;
    set_integer_object(&estack_ob1, (int) no_error_code);
    adj_estack(1);

    estack_p = object_exec;
    estack_cnt = 1;
    estack_ob1 = *obj;
    object_incref(obj);
    adj_estack(1);
    
    /* run the process until it blocks or reaches the superstopped. */

    while (TRUE) {
        adj_estack(-1);
        if ((*estack_p)(ee)) {
	    /*
	     * The process just executed a STOP.
	     * If the process is not runnable, we have a deadlock
	     * and should execute the interrupt error (below).
	     * If it is still runnable then either it is deciding
	     * to "pause" and we should continue to run it, or it
	     * has reached the "superstopped" context and we should
	     * stop.
	     */
	    if (ee->process_state != runnable_process
		|| estack_p == superstopped_cont) {
		break;
	    }
	    /*
	     * We are going to continue (process must just be pausing).
	     * Call should_process_pause() to update the timeout timers.
	     */
	    (void) should_process_pause();
	}
    }

    if (estack_p == superstopped_cont) {
        assert(estack_cnt == 1);
        assert(estack_ob1.type == integer_type);
        err = (enum error_type) estack_ob1.value.integer;
    } else {
        /* something went wrong */
        trim_estack(ee, ee->estack_base);
        assert(estack_p == superstopped_cont);
        assert(estack_cnt == 1);
        assert(estack_ob1.type == integer_type);
        err = interrupt_error_code;
        ee->process_state = runnable_process;
    }

    adj_estack(-1);
    return err;
}


#define FORK_PROLOGUE "{				\
	clear						\
	/NeWS 3 0 findpackage beginpackage		\
	    newprocessgroup				\
	    clearsendcontexts				\
	    cleardictstack				\
	endpackage					\
	clearpackagestack				\
	%s						\
    } fork pop"

enum error_type
Fork_PostScript_Process(str)
char *str;
{
    char buff[4096];
    struct object obj;
    register enum error_type err;

    assert(current_process->process_state == runnable_process);

    sprintf(buff, FORK_PROLOGUE, str);

    (void) new_composite(current_pool, &obj, string_type, strlen(buff), buff);

    obj.executable = TRUE;

    err = run_recursed_process(current_process, &obj);

    object_decref(&obj);
    return err;
}

#undef FORK_PROLOGUE



static void
run_process(ee)
    register struct execution_environment *ee;
{
    assert(ee->process_state == runnable_process);
    assert(ee->error_code == no_error_code);

    /*
     * If the process doesn't have enough priority to run,
     * enqueue it on the priority_waitq.
     */

    if (ee->priority < server_run_priority) {
        ee->process_state = priority_wait;
        pq_insert_tail(priority_waitq, ee, nextq);
        return;
    }

    if (ee->estack_ptr > ee->estack_base) {
        struct execution_environment *outer_process;
        int outer_timeout;
        REF outer_vm;
        Pool *outer_pool;
        struct saveset *outer_savelog;

        outer_process = current_process;
        outer_timeout = current_timeout;
        outer_vm = current_vm;
        outer_pool = current_pool;
        outer_savelog = current_savelog;

        current_process = ee;
        current_timeout = ee->timeout;
        current_vm = ee->currentvm;
        current_pool = corpus_of(ee->currentvm)->corpus.vm.vm_pool;
        current_savelog = ee->savelog;

        (void) pset_default_pool(current_pool);

        ee->timedout = FALSE;

	if (is_dict(&ee->override_dict)) 
	  setup_bypass(ee);

        while (TRUE) {
            assert(ee->error_code == no_error_code);
            adj_estack(-1);
            if ((*estack_p)(ee))
                break;
        }

        assert(ee->error_code == no_error_code);

	if (is_dict(&ee->override_dict)) 
	  cleanup_bypass(ee);

        current_process = outer_process;
        current_timeout = outer_timeout;
        current_vm = outer_vm;
        current_pool = outer_pool;
        current_savelog = outer_savelog;

        (void) pset_default_pool(current_pool);
    }

    if (ee->estack_ptr <= ee->estack_base) {
        free_process(ee);
    } else {
        switch (ee->process_state) {
        case runnable_process:
            enqueue_runnable(ee, FALSE);
            break;
        case zombie_process:
        case dead_process:
            assert( /* This shouldn't happen */ FALSE);
        case suspended_process:
            /* Nothing to do */
            break;
        case event_wait:
            /* Nothing to do */
            break;
        case priority_wait:
            enqueue_priority_waiter(ee);
            break;
        case eventdist_wait:
            enqueue_eventdist_waiter(ee);
            break;
        case monitor_wait:
            enqueue_monitor_waiter(ee);
            break;
        case process_wait:
            enqueue_process_waiter(ee);
            break;
	case time_wait:
	    /* nothing to do */
	    break;
        default:
            assert(ee->process_state > 0);
            enqueue_io_waiter(ee);
            break;
        }
    }
}


void
timeout_process(data)
    caddr_t data;
{
    if (current_process != NULL && current_timeout > 0 && --current_timeout == 0) {
        current_process->timedout = TRUE;
        current_timeout = current_process->timeout;
    }
}


set_server_run_priority(new_priority)
    register int    new_priority;
{
    register int    old_priority;

    /*
     * notify all processes that are waiting for priority change
     */

    old_priority = server_run_priority;
    server_run_priority = new_priority;

    if (new_priority < old_priority) {
        notify_priority_waiters();
    }
}


void
enqueue_runnable(ee, head)
    register struct execution_environment *ee;
    register int    head;
{
    assert(ee->process_state == runnable_process);

    if (ee->priority < server_run_priority) {
        ee->process_state = priority_wait;
        enqueue_priority_waiter(ee);
        return;
    }
    if (head) {
        pq_insert_head(runnable_set, ee, nextq);
    } else {
        pq_insert_tail(runnable_set, ee, nextq);
    }
}


int 
dequeue_runnable(ee)
    register struct execution_environment *ee;
{
    register struct execution_environment *ne;

    /* REMIND: wert, there's a faster way to do this! */

    /* look for ee on running_set */

    ne = pq_head(running_set);
    while (ne != NULL) {
        if (ne == ee) {
            pq_remove(running_set, ne, nextq);
            return TRUE;
        }
        ne = pq_next(ne, nextq);
    }

    /* look for ee on process_set */

    ne = pq_head(runnable_set);
    while (ne != NULL) {
        if (ne == ee) {
            pq_remove(runnable_set, ne, nextq);
            return TRUE;
        }
        ne = pq_next(ne, nextq);
    }

    /* didn't find it */

    return FALSE;
}


void
enqueue_priority_waiter(ee)
    register struct execution_environment *ee;
{
    assert(ee->process_state == priority_wait);
    pq_insert_tail(priority_waitq, ee, nextq);
}


void
notify_priority_waiters()
{
    register struct execution_environment *ne;

    ne = pq_head(priority_waitq);
    while (ne != NULL) {
	assert(ne->process_state == priority_wait);
        if (ne->priority >= server_run_priority) {
            pq_remove(priority_waitq, ne, nextq);
            ne->process_state = runnable_process;
            enqueue_runnable(ne, TRUE);
        }
        ne = pq_head(priority_waitq);
    }
}


int
dequeue_priority_waiter(ee)
    register struct execution_environment *ee;
{
    assert(ee->process_state == priority_wait);
    pq_remove(priority_waitq, ee, nextq);
    return TRUE;
}


void
enqueue_process_waiter(ee)
    register struct execution_environment *ee;
{
    register struct execution_environment *ne;

    assert(ee->process_state == process_wait);
    assert(ee->ostack_ptr > ee->ostack_base);
    assert(ee->ostack_ptr[-1].type == process_type);

    ne = (struct execution_environment *) entity_addr(ee->ostack_ptr[-1]);
    pq_insert_tail(ne->process_waitq, ee, nextq);
}


void
notify_process_waiters(ne)
    register struct execution_environment *ne;
{
    register struct execution_environment *ee;

    while (TRUE) {
        ee = pq_head(ne->process_waitq);

        if (ee == NULL)
            break;

        pq_remove(ne->process_waitq, ee, nextq);

        assert(ee->process_state == process_wait);
        assert(ee->ostack_ptr > ee->ostack_base);
        assert(ee->ostack_ptr[-1].type == process_type);

        ee->process_state = runnable_process;
        enqueue_runnable(ee, TRUE);
    }
}


int 
dequeue_process_waiter(ee)
    register struct execution_environment *ee;
{
    register struct execution_environment *ne;

    assert(ee->process_state == process_wait);
    assert(ee->ostack_ptr > ee->ostack_base);
    assert(ee->ostack_ptr[-1].type == process_type);

    ne = (struct execution_environment *) entity_addr(ee->ostack_ptr[-1]);
    pq_remove(ne->process_waitq, ee, nextq);

    return TRUE;
}


void
enqueue_io_waiter(ee)
    register struct execution_environment *ee;
{
    register int    fd = (ee->process_state & ~event_write_flag) - 1;
    register int    for_read = (ee->process_state & event_write_flag ? 0 : 1);

    assert(ee->process_state > 0);
    assert(fd >= 0 && fd < max_fds);

    if (for_read)
        add_selectable_inputfile(fd);
    else
        add_selectable_outputfile(fd);

    pq_insert_tail(io_waitq[fd], ee, nextq);
}


void
notify_io_waiters(fd, for_read)
    register int    fd;
    register int    for_read;
{
    register int    desired_event;
    register struct execution_environment *ee;

    assert(fd >= 0 && fd < max_fds);

    desired_event = fd + 1 + (for_read ? 0 : event_write_flag);

    ee = pq_head(io_waitq[fd]);
    while (ee != NULL) {
        register struct execution_environment *te;
        te = pq_next(ee, nextq);
        if (ee->process_state == desired_event) {
            pq_remove(io_waitq[fd], ee, nextq);
            ee->process_state = runnable_process;
            enqueue_runnable(ee, TRUE);
        }
        ee = te;
    }
}


int 
dequeue_io_waiter(ee)
    register struct execution_environment *ee;
{
    register int    fd = (ee->process_state & ~event_write_flag) - 1;

    assert(ee->process_state > 0);
    assert(fd >= 0 && fd < max_fds);
    pq_remove(io_waitq[fd], ee, nextq);

    if (pq_head(io_waitq[fd]) == (struct execution_environment *) NULL) {
	if (ee->process_state & event_write_flag)
	    remove_selectable_outputfile(fd);
	else
	    remove_selectable_inputfile(fd);
    }

    return TRUE;
}


void
enqueue_eventdist_waiter(ee)
    register struct execution_environment *ee;
{
    assert(ee->process_state == eventdist_wait);
    pq_insert_tail(eventdist_waitq, ee, nextq);
}


void
notify_eventdist_waiters()
{
    register struct execution_environment *ee;

    while ((ee = pq_head(eventdist_waitq)) != NULL) {
        pq_remove(eventdist_waitq, ee, nextq);
        assert(ee->process_state == eventdist_wait);
        ee->process_state = runnable_process;
        enqueue_runnable(ee, TRUE);
    }
}


int 
dequeue_eventdist_waiter(ee)
    register struct execution_environment *ee;
{
    assert(ee->process_state == eventdist_wait);
    pq_remove(eventdist_waitq, ee, nextq);
    return TRUE;
}


void
enqueue_monitor_waiter(ee)
    register struct execution_environment *ee;
{
    register struct object *monitor;
    register struct corpus *c;
 
    assert(ee->process_state == monitor_wait);

    monitor = ee->ostack_ptr-2;

    assert(monitor->type == monitor_type);

    c = corpus_of(*monitor);

    pq_insert_tail(c->corpus.monitor.monitor_waitq, ee, nextq);
}


void
notify_monitor_waiters(monitor)
    register struct object *monitor;
{
    register struct corpus *c;

    c = corpus_of(*monitor);

    c->corpus.monitor.reentry_depth--;
    assert(c->corpus.monitor.reentry_depth >= 0);

    if (c->corpus.monitor.reentry_depth == 0) {
        while (TRUE) {
            register struct execution_environment *ne;
            ne = pq_head(c->corpus.monitor.monitor_waitq);
            if (ne == NULL)
                break;
            pq_remove(c->corpus.monitor.monitor_waitq, ne, nextq);
            ne->process_state = runnable_process;
            enqueue_runnable(ne, TRUE);
        }

        c->corpus.monitor.holder = NULL;
    }
}


int 
dequeue_monitor_waiter(ee)
    register struct execution_environment *ee;
{
    register struct object *mon;
    register struct corpus *c;

    assert(ee->process_state == monitor_wait);
    assert(ee->ostack_ptr - 2 >= ee->ostack_base);

    mon = ee->ostack_ptr - 2;

    assert(mon->type == monitor_type);

    c = corpus_of(*mon);

    pq_remove(c->corpus.monitor.monitor_waitq, ee, nextq);

    return TRUE;
}


unhook_process(ee)
    register struct execution_environment *ee;
{
    switch (ee->process_state) {
    case runnable_process:
        if (ee != current_process)
            dequeue_runnable(ee);
        break;
    case zombie_process:
    case dead_process:
        assert(/* this shouldn't happen */ FALSE);
        break;
    case suspended_process:
        /* nothing to do */
        break;
    case event_wait:
        /* nothing to do */
        break;
    case priority_wait:
        dequeue_priority_waiter(ee);
        break;
    case eventdist_wait:
        dequeue_eventdist_waiter(ee);
        break;
    case monitor_wait:
        dequeue_monitor_waiter(ee);
        break;
    case process_wait:
        dequeue_process_waiter(ee);
        break;
    case time_wait:
	timer_interupted(ee);
	break;
    default:
        assert(ee->process_state > 0);
        dequeue_io_waiter(ee);
        break;
    }
}


void
initialize_scheduler()
{
    extern void     DeleteWindowFromAnyEvents();

    io_ready = TRUE;
    server_run_priority = user_priority;

    damage_keyword = new_name_from_str("Damaged");
    unmapped_keyword = new_name_from_str("UnmapNotify");
    gravity_keyword = new_name_from_str("GravityNotify");
    colormap_keyword = new_name_from_str("ColormapNotify");
    subunmapped_keyword = new_name_from_str("SubUnmapNotify");
    unviewable_keyword = new_name_from_str("UnviewableNotify");
    subunviewable_keyword = new_name_from_str("SubUnviewableNotify");
    visibility_keyword = new_name_from_str("VisibilityNotify");
    subgravity_keyword = new_name_from_str("SubGravityNotify");
    mappingnotify_keyword = new_name_from_str("KBMappingNotify");
    keysymmap_keyword = new_name_from_str("KeySymMap");
    modifiermap_keyword = new_name_from_str("ModifierMap");
    obscured_keywords[0] = new_name_from_str("Unobscured");
    obscured_keywords[1] = new_name_from_str("PartiallyObscured");
    obscured_keywords[2] = new_name_from_str("TotallyObscured");

#ifdef SYSV
    max_fds = sysconf(_SC_OPEN_MAX);
#else
    max_fds = getdtablesize();
#endif
    io_waitq = (struct pq_header *)
        malloc(max_fds * sizeof(struct pq_header));
    memset((char *) io_waitq, 0,
          max_fds * sizeof(struct pq_header));

    time_of_last_input = GetCurrentTime();

    cs_initEvents(enqueueDamageEvent,
              enqueueUnmapEvent,
              enqueueGravityEvent,
              enqueueVisibilityEvent,
              enqueueColormapEvent,
              DeleteWindowFromAnyEvents);
}
