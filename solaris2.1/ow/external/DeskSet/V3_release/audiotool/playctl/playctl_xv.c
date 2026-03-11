#ifndef lint
static	char sccsid[] = "@(#)playctl_xv.c 1.11 91/08/27 Copyr 1990 Sun Micro";
#endif
/* Copyright (c) 1990 by Sun Microsystems, Inc. */


#include <stdio.h>
#include <sys/param.h>
#include <sys/types.h>
#include <sys/time.h>

#include <xview/xview.h>
#include <xview/panel.h>
#include <xview/textsw.h>
#include <xview/xv_xrect.h>

#include <gdd.h>

#include "playctl_ui.h"
#include "playctl_panel_impl.h"

#include "atool_i18n.h"

#include "ds_popup.h"		/* deskset popup position routines */

Attr_attribute	INSTANCE;	/* Devguide global key */
Attr_attribute	PLAYCONTROLKEY;	/* Global key for local storage */

static double	MAX_GAIN;	/* Max slider value */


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

	dp = (ptr_t) xv_get(client, XV_KEY_DATA, PLAYCONTROLKEY);
	PlayctlPanel_Update(dp);
	return (NOTIFY_DONE);
}

/* Create a Play Control Panel */
ptr_t
PlayctlPanel_INIT(ptr_t owner, ptr_t dp)
{
	playctl_PlayctlPanel_objects	*ip;

	/* Init global keys, if necessary */
	if (INSTANCE == 0)
		INSTANCE = xv_unique_key();
	if (PLAYCONTROLKEY == 0)
		PLAYCONTROLKEY = xv_unique_key();

	/* Initialize XView play control panel */
	if ((ip = playctl_PlayctlPanel_objects_initialize(NULL, (Xv_opaque)owner))
	    == NULL)
		return (NULL);

	/* Set the sliders to be fully interactive */
	xv_set(ip->Play_slider, PANEL_NOTIFY_LEVEL, PANEL_ALL, 0);
	xv_set(ip->Monitor_slider, PANEL_NOTIFY_LEVEL, PANEL_ALL, 0);

	/* Get the maximum gain from the interface */
	MAX_GAIN = (double)((unsigned)xv_get(ip->Play_slider, PANEL_MAX_VALUE));

	/* Save the address of local storage */
	xv_set(ip->PlayctlPanel, XV_KEY_DATA, PLAYCONTROLKEY, dp, NULL);
	return ((ptr_t) ip->PlayctlPanel);
}

/* Set the Play Control Panel Label */
void
PlayctlPanel_SETLABEL(ptr_t sp, char *str)
{
	xv_set((Xv_opaque)sp, FRAME_LABEL, str, 0);
}

/* Pop up the Play Control Panel */
void
PlayctlPanel_SHOW(ptr_t sp)
{
	playctl_PlayctlPanel_objects	*ip;
	struct playctl_panel_data	*dp;
	static int 			mapped = FALSE;

	ip = (playctl_PlayctlPanel_objects *)
	    xv_get((Xv_opaque)sp, XV_KEY_DATA, INSTANCE);
	dp = (struct playctl_panel_data *)xv_get(ip->PlayctlPanel,
		XV_KEY_DATA, PLAYCONTROLKEY);

	/* Catch SIGPOLL to detect play control changes */
	notify_set_signal_func((Xv_opaque)sp, sigpoll_handler, SIGPOLL, NOTIFY_SYNC);

	/* position it */
	if (dp->owner && (mapped == FALSE)) {
		ds_position_popup(dp->owner, dp->panel, DS_POPUP_LOR);
		mapped = TRUE;
	}

	xv_set((Xv_opaque)sp, XV_SHOW, TRUE,
	    FRAME_CMD_PUSHPIN_IN, TRUE,
	    0);
}

/* Dismiss the Play Control Panel */
void
PlayctlPanel_UNSHOW(ptr_t sp)
{
	xv_set((Xv_opaque)sp, FRAME_CMD_PUSHPIN_IN, FALSE, XV_SHOW, FALSE, 0);

	/* Quit catching SIGPOLL */
	notify_set_signal_func((Xv_opaque)sp, NOTIFY_FUNC_NULL, SIGPOLL, NOTIFY_SYNC);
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


/* Update the Play Control Panel according to the given values */
void
PlayctlPanel_UPDATE(ptr_t sp, audio_info_t *ap)
{
	playctl_PlayctlPanel_objects	*ip;
	
/* XXX - Assumes audio state init value of ~0 is correct */
#define	UC_INIT			((unsigned char)(~0))
#define	SET_VAL(I, X)		xv_set(ip->I, PANEL_VALUE, X, 0)
#define	SET_STRING(I, BUF)	xv_set(ip->I, PANEL_LABEL_STRING, BUF, 0)
#define	NEWGAIN(I, X)		if (ap->X != ~0) {			\
				    SET_VAL(I, unscale_gain(ap->X));	\
				}

	ip = (playctl_PlayctlPanel_objects *)
	    xv_get((Xv_opaque)sp, XV_KEY_DATA, INSTANCE);

	/* Update gain sliders */
	NEWGAIN(Play_slider, play.gain);
	NEWGAIN(Monitor_slider, monitor_gain);

	/* Update output port */
	if (ap->play.port != ~0)
	SET_VAL(Output_switch, (ap->play.port == AUDIO_SPEAKER ? 0 : 1));

	/* Update pause button */
	if (ap->play.pause != UC_INIT) {
		if (ap->play.pause) {
			SET_STRING(Pause_button, 
			    /* STRING_EXTRACTION atool_labels :
			     * start playing after a pause
			     */
			    MGET("Resume Play"));
		} else {
			SET_STRING(Pause_button, 
			    /* STRING_EXTRACTION atool_labels :
			     * Pause play of ANY audio currently playing
			     */
			    MGET("Pause Play"));
		}
	}
}

/*
 * Notify callback function for `Play_slider'.
 */
void
PlayctlPanel_playvolume_proc(Panel_item item, int value, Event *event)
{
	playctl_PlayctlPanel_objects	*ip;
	ptr_t		dp;
	
	ip = (playctl_PlayctlPanel_objects *)
	    xv_get(item, XV_KEY_DATA, INSTANCE);
	dp = (ptr_t)xv_get(ip->PlayctlPanel, XV_KEY_DATA, PLAYCONTROLKEY);

	/* Call the notify routine to set the device gain */
	PlayctlPanel_Playvol(dp, scale_gain(value));
}

/*
 * Notify callback function for `Monitor_slider'.
 */
void
PlayctlPanel_monitorvolume_proc(Panel_item item, int value, Event *event)
{
	playctl_PlayctlPanel_objects	*ip;
	ptr_t		dp;
	
	ip = (playctl_PlayctlPanel_objects *)
	    xv_get(item, XV_KEY_DATA, INSTANCE);
	dp = (ptr_t)xv_get(ip->PlayctlPanel, XV_KEY_DATA, PLAYCONTROLKEY);

	/* Call the notify routine to set the device gain */
	PlayctlPanel_Monvol(dp, scale_gain(value));
}

/*
 * Notify callback function for `Output_switch'.
 */
void
PlayctlPanel_output_proc(Panel_item item, int value, Event *event)
{
	playctl_PlayctlPanel_objects	*ip;
	ptr_t		dp;
	
	ip = (playctl_PlayctlPanel_objects *)
	    xv_get(item, XV_KEY_DATA, INSTANCE);
	dp = (ptr_t)xv_get(ip->PlayctlPanel, XV_KEY_DATA, PLAYCONTROLKEY);

	/* Call the notify routine to set the device port */
	PlayctlPanel_Playport(dp,
	    (value == 0 ? AUDIO_SPEAKER : AUDIO_HEADPHONE));
}

/*
 * Notify callback function for `Pause_button'.
 */
void
PlayctlPanel_pause_proc(Panel_item item, Event *event)
{
	playctl_PlayctlPanel_objects	*ip;
	ptr_t		dp;
	
	ip = (playctl_PlayctlPanel_objects *)
	    xv_get(item, XV_KEY_DATA, INSTANCE);
	dp = (ptr_t)xv_get(ip->PlayctlPanel, XV_KEY_DATA, PLAYCONTROLKEY);

	/* Call the notify routine to pause/resume */
	PlayctlPanel_Playpause(dp);
}

/* Done callback function for `PlayctlPanel' */
void
PlayctlPanel_done_proc(Frame frame)
{
	ptr_t			dp;

	dp = (ptr_t) xv_get(frame, XV_KEY_DATA, PLAYCONTROLKEY);
	PlayctlPanel_Unshow(dp);
}
