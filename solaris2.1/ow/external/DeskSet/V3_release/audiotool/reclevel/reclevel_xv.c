/* Copyright (c) 1990 by Sun Microsystems, Inc. */
#ident	"@(#)reclevel_xv.c	1.18	92/03/25 SMI"


#include <stdio.h>
#include <math.h>
#include <sys/param.h>
#include <sys/types.h>
#include <xview/xview.h>
#include <xview/panel.h>
#include <xview/textsw.h>
#include <xview/xv_xrect.h>
#include <xview/cms.h>

#include <group.h>

#include "reclevel_ui.h"
#include "atool_i18n.h"
#include "ds_popup.h"

#ifndef USE_GAUGE
#include "meter.h"
#endif

Attr_attribute	INSTANCE;	/* Devguide global key */

#include "reclevel_panel_impl.h"
Attr_attribute	RECLEVELKEY;	/* Global key for local storage */

static double	MAX_GAIN;	/* Max slider value */
static double	MAX_LEVEL;	/* Number of level meter steps */

extern int debug_agc;

/*
 * Entered any time there is a change of state of the audio device.
 * The Notifier schedules this routine synchronously, so we don't
 * have to worry about stomping on global data structures.
 */
/*ARGSUSED*/
static Notify_value
sigpoll_handler(Notify_client client, int sig, Notify_signal_mode when)
{
	ptr_t			dp;

	dp = (ptr_t) xv_get(client, XV_KEY_DATA, RECLEVELKEY);
	
	ReclevelPanel_Update(dp);
	return (NOTIFY_DONE);
}

/* used to drive the animation */
/*ARGSUSED*/
static Notify_value
timer_handler(Notify_client client, int which)
{
	ptr_t			dp;

	dp = (ptr_t) client;

	if (debug_agc) {
		fprintf(stderr, "got a timer event\n");
	}

	ReclevelPanel_Update(dp);
	
	return (NOTIFY_DONE);
}

/* Create a Reclevel Panel */
ptr_t
ReclevelPanel_INIT(ptr_t owner, ptr_t dp)
{
	reclevel_ReclevelPanel_objects	*ip;
	Cms cms;
	Panel_item meter;
	
	/* Init global keys, if necessary */
	if (INSTANCE == 0)
		INSTANCE = xv_unique_key();
	if (RECLEVELKEY == 0)
		RECLEVELKEY = xv_unique_key();

	/* Initialize XView reclevel panel */
	if ((ip = reclevel_ReclevelPanel_objects_initialize(NULL, (Xv_opaque)owner))
	    == NULL)
		return (NULL);

	/* Set the slider to be fully interactive */
	xv_set(ip->Record_slider, PANEL_NOTIFY_LEVEL, PANEL_ALL, 0);

	/* Get the maximum gain from the interface */
	MAX_GAIN = (double)((unsigned)xv_get(ip->Record_slider,
	    PANEL_MAX_VALUE));

	/* Get the number of level meter steps from the interface */
	MAX_LEVEL = (double)((unsigned)xv_get(ip->Input_meter,
	    PANEL_MAX_VALUE));

	/* replace gauge item with our new meter item! */

#ifndef USE_GAUGE
	cms = xv_create((Xv_screen) xv_get(ip->meter_controls,
					   XV_SCREEN),
			CMS,
			XV_VISUAL, 
			  (Visual*)xv_get(ip->RecordControls,
					  XV_VISUAL),
			CMS_CONTROL_CMS, TRUE,
			CMS_SIZE, CMS_CONTROL_COLORS + 3,
			CMS_NAMED_COLORS, "green", "red", "black", NULL,
			0);
	xv_set(ip->meter_controls,
	       WIN_CMS, cms,
	       NULL);

	/* save ptr to old one */
	meter = ip->Input_meter;

	ip->Input_meter = (Panel_meter) xv_create(ip->meter_controls, 
			PANEL_METER_ITEM, 
			XV_X, (int)xv_get(meter, XV_X),
			XV_Y, (int)xv_get(meter, XV_Y),
			PANEL_DIRECTION, (int)xv_get(meter, PANEL_DIRECTION),
			PANEL_METER_HEIGHT, (int)xv_get(meter, XV_WIDTH),
			PANEL_METER_WIDTH, 15,
			PANEL_METER_LEDS, 10,
			PANEL_MAX_VALUE, (int)xv_get(meter, PANEL_MAX_VALUE),
			PANEL_METER_LED_COLOR, CMS_CONTROL_COLORS,
			PANEL_METER_OVERLD_COLOR, CMS_CONTROL_COLORS +1,
			NULL);
	xv_destroy(meter);	/* don't need this anymore ... */

	/* make sure layout is set up properly */
	xv_set(ip->meter_group, GROUP_LAYOUT, TRUE, NULL);
	panel_paint(ip->meter_controls, PANEL_NO_CLEAR);
#endif

	/* Turn off low signal messages and meter display */
	ReclevelPanel_SETLOWSIGNAL((ptr_t)ip->ReclevelPanel, 1);
	ReclevelPanel_SETMETER((ptr_t)ip->ReclevelPanel, -1., FALSE);

	/* Save the address of local storage */
	xv_set(ip->ReclevelPanel, XV_KEY_DATA, RECLEVELKEY, dp, NULL);
	return ((ptr_t) ip->ReclevelPanel);
}

void
ReclevelPanel_START_TIMER(ptr_t dp)
{
	struct itimerval	timer;

	timer.it_value.tv_usec = (1000000/reclevel_update_frequency);
	timer.it_value.tv_sec = 0;
	timer.it_interval.tv_usec = (1000000/reclevel_update_frequency);
	timer.it_interval.tv_sec = 0;
	(void) notify_set_itimer_func((Xv_opaque)dp,
	    timer_handler, ITIMER_REAL,
	    &timer, ((struct itimerval *)0));

	if (debug_agc) {
		fprintf(stderr, "START_TIMER: update every %d u-sec\n",
			(1000000/reclevel_update_frequency));
	}
}

void
ReclevelPanel_STOP_TIMER(ptr_t dp)
{
	struct itimerval	timer;

	timer.it_value.tv_usec = 0;
	timer.it_value.tv_sec = 0;
	timer.it_interval.tv_usec = 0;
	timer.it_interval.tv_sec = 0;
	notify_set_itimer_func((Xv_opaque)dp, NOTIFY_FUNC_NULL, ITIMER_REAL,
			NULL, NULL);

	if (debug_agc) {
		fprintf(stderr, "STOP_TIMER\n");
	}
}

/* Set the Reclevel Panel Label */
void
ReclevelPanel_SETLABEL(ptr_t sp, char *str)
{
	xv_set((Xv_opaque)sp, FRAME_LABEL, str, 0);
}

/* Set the Reclevel Panel Left Footer */
void
ReclevelPanel_SETLEFTFOOTER(ptr_t sp, char *str)
{
	xv_set((Xv_opaque)sp, FRAME_LEFT_FOOTER, str, 0);
}

/* Pop up the Reclevel Panel */
void
ReclevelPanel_SHOW(ptr_t sp)
{
	reclevel_ReclevelPanel_objects	*ip;
	struct reclevel_panel_data 	*dp;
	static int			mapped = FALSE;

	ip = (reclevel_ReclevelPanel_objects *)
		xv_get((Xv_opaque)sp, XV_KEY_DATA, INSTANCE);
	dp = (struct reclevel_panel_data *) xv_get(ip->ReclevelPanel,
		XV_KEY_DATA, RECLEVELKEY);

	/* Catch SIGPOLL to detect device state changes */
	notify_set_signal_func((Xv_opaque)sp, sigpoll_handler, SIGPOLL, NOTIFY_SYNC);

	/* position it */
	if (dp->owner && (mapped == FALSE)) {
		ds_position_popup(dp->owner, dp->panel, DS_POPUP_LOR);
		mapped = TRUE;
	}

	/* Pop up panel with pin out.  Panel goes away when auto-adapt done. */
	xv_set((Xv_opaque)sp, XV_SHOW, TRUE,
	    FRAME_CMD_PUSHPIN_IN, FALSE,
	    0);
}

/* Dismiss the Reclevel Panel */
void
ReclevelPanel_UNSHOW(ptr_t sp)
{
	xv_set((Xv_opaque)sp, FRAME_CMD_PUSHPIN_IN, FALSE, XV_SHOW, FALSE, 0);

	/* Quit catching SIGPOLL */
	notify_set_signal_func((Xv_opaque)sp, NOTIFY_FUNC_NULL, SIGPOLL, NOTIFY_SYNC);
}

/* Dismiss the Reclevel Panel only if unpinned */
void
ReclevelPanel_DISMISS(ptr_t sp)
{
	ptr_t			dp;

	dp = (ptr_t) xv_get((Xv_opaque)sp, XV_KEY_DATA, RECLEVELKEY);

	if (xv_get((Xv_opaque)sp, FRAME_CMD_PUSHPIN_IN) == FALSE)
		ReclevelPanel_Unshow(dp);
}

/*
 * Set the low signal indicator.
 * 'val' == -1 no signal detected
 * 'val' ==  0 low signal level
 * 'val' ==  1 normal signal level
 */
void
ReclevelPanel_SETLOWSIGNAL(ptr_t sp, int val)
{
	reclevel_ReclevelPanel_objects	*ip;

	ip = (reclevel_ReclevelPanel_objects *)
	    xv_get((Xv_opaque)sp, XV_KEY_DATA, INSTANCE);

	switch (val) {
	case -1:		/* no signal */
		xv_set(ip->Low_signal, PANEL_SHOW_ITEM, FALSE, 0);
		xv_set(ip->No_signal, PANEL_SHOW_ITEM, TRUE, 0);
		break;
	case 0:			/* low signal */
		xv_set(ip->No_signal, PANEL_SHOW_ITEM, FALSE, 0);
		xv_set(ip->Low_signal, PANEL_SHOW_ITEM, TRUE, 0);
		break;
	default:		/* signal ok */
		xv_set(ip->No_signal, PANEL_SHOW_ITEM, FALSE, 0);
		xv_set(ip->Low_signal, PANEL_SHOW_ITEM, FALSE, 0);
		break;
	}
}

/*
 * Set the signal level meter.
 * If 'val' < 0, turn off the level meter.
 * If 'val' > 1, turn on the level meter with no siganl displayed.
 * Otherwise, 'val' is a number from 0. - 1.
 */
void
ReclevelPanel_SETMETER(ptr_t sp, double val, int clip)
{
	reclevel_ReclevelPanel_objects	*ip;

	ip = (reclevel_ReclevelPanel_objects *)
	    xv_get((Xv_opaque)sp, XV_KEY_DATA, INSTANCE);

	if (val < 0.) {
		/* If val < 0, turn off meter */
#ifdef notdef
		xv_set(ip->Input_meter, PANEL_SHOW_ITEM, FALSE, 0);
#endif
		xv_set(ip->Input_meter, PANEL_VALUE, 0, 0);
	} else if (val > 1.) {
		/* If val > 1, turn on meter */
#ifdef notdef
		xv_set(ip->Input_meter, PANEL_SHOW_ITEM, TRUE, 0);
#endif
		xv_set(ip->Input_meter, PANEL_VALUE, 0, 0);
	} else {
		/* Otherwise, map the value to a level */
		xv_set(ip->Input_meter, PANEL_VALUE, irint(MAX_LEVEL * val), 0);
	}

	/* If clip is TRUE, display 'peak' indicator */
	if (clip)
		xv_set(ip->Clipping, PANEL_SHOW_ITEM, TRUE, 0);
	else
		xv_set(ip->Clipping, PANEL_SHOW_ITEM, FALSE, 0);
}

/*
 * Set the Start/Stop button label
 * The 'start' arg is TRUE to set the button to "Auto-adapt" FALSE -> "Stop"
 * The 'dismiss' arg is normally FALSE; TRUE on normal completion of auto-adapt
 */
void
ReclevelPanel_SETSTART(ptr_t sp, int start)
{
	reclevel_ReclevelPanel_objects	*ip;
	
	ip = (reclevel_ReclevelPanel_objects *)
	    xv_get((Xv_opaque)sp, XV_KEY_DATA, INSTANCE);

	/* If 'start' is TRUE, set button label to "Auto-Adapt", else "Stop" */
	if (start) {
		xv_set(ip->Start_button, PANEL_LABEL_STRING, 
		    /* STRING_EXTRACTION atool_labels : 
		     * button label for auto-adapt button
		     */
		    MGET("Auto-adjust Record Volume"), 0);
	} else {
		xv_set(ip->Start_button, PANEL_LABEL_STRING, 
		    /* STRING_EXTRACTION atool_labels : 
		     * button label for Stop button
		     */
		    MGET("Stop"), 0);
	}

	/* re-position things ... */
	xv_set(ip->button_slider_group, GROUP_LAYOUT, TRUE, NULL);
	panel_paint(ip->RecordControls, PANEL_NO_CLEAR);

	/*
	 * PANEL_NOTIFY_STATUS is used to make sure that an unpinned panel
	 * is not dismissed until auto-adapt completes normally.
	 */
	xv_set(ip->Start_button, PANEL_NOTIFY_STATUS, XV_ERROR, 0);
}


/* Convert local gain to double value 0.-1. */
static double
scale_gain(int g)
{
	return ((double)g / MAX_GAIN);
}

/* Convert device gain into the local scaling factor */
static int
unscale_gain(unsigned int g)
{
	return (irint(MAX_GAIN *
	    (((double)(g - AUDIO_MIN_GAIN)) /
	    (double)(AUDIO_MAX_GAIN - AUDIO_MIN_GAIN))));
}


/* Update the Reclevel Panel according to the given values */
void
ReclevelPanel_UPDATE(ptr_t sp, audio_info_t *ap)
{
	reclevel_ReclevelPanel_objects	*ip;
	
/* XXX - Assumes audio state init value of ~0 is correct */
#define	SET_VAL(I, X)		xv_set(ip->I, PANEL_VALUE, X, 0)
#define	NEWGAIN(I, X)		if (ap->X != ~0) {			\
				    SET_VAL(I, unscale_gain(ap->X));	\
				}

	ip = (reclevel_ReclevelPanel_objects *)
	    xv_get((Xv_opaque)sp, XV_KEY_DATA, INSTANCE);

	/* Update gain slider */
	NEWGAIN(Record_slider, record.gain);
}

/*
 * Notify callback function for `Record_slider'.
 */
void
ReclevelPanel_recordgain_proc(Panel_item item, int value, Event *event)
{
	reclevel_ReclevelPanel_objects	*ip;
	ptr_t		dp;

	ip = (reclevel_ReclevelPanel_objects *)
	    xv_get(item, XV_KEY_DATA, INSTANCE);
	dp = (ptr_t) xv_get(ip->ReclevelPanel, XV_KEY_DATA, RECLEVELKEY);
	
	ReclevelPanel_Reclevel(dp, scale_gain(value));
}

/*
 * Notify callback function for `Start_button'.
 */
void
ReclevelPanel_start_proc(Panel_item item, Event *event)
{
	reclevel_ReclevelPanel_objects	*ip;
	ptr_t			dp;

	ip = (reclevel_ReclevelPanel_objects *)
	    xv_get(item, XV_KEY_DATA, INSTANCE);
	dp = (ptr_t) xv_get(ip->ReclevelPanel, XV_KEY_DATA, RECLEVELKEY);
	
	/* Call the notify routine to start/stop */
	ReclevelPanel_StartStop(dp);
}

/* Done callback function for `ReclevelPanel' */
void
ReclevelPanel_done_proc(Frame frame)
{
	ptr_t			dp;

	dp = (ptr_t) xv_get(frame, XV_KEY_DATA, RECLEVELKEY);
	ReclevelPanel_Unshow(dp);
}
