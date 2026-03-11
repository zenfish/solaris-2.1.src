#ifndef lint
static	char sccsid[] = "@(#)playctl.c 1.12 91/07/18 Copyr 1990 Sun Micro";
#endif
/* Copyright (c) 1990 by Sun Microsystems, Inc. */


#include <stdio.h>
#include <sys/param.h>
#include <sys/types.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <stropts.h>
#include <multimedia/libaudio.h>
#include <multimedia/audio_device.h>
#include <xview/xview.h>

#include "atool_i18n.h"

#include "playctl_panel_impl.h"

#ifdef MAIN
void
main(int argc, char **argv)
{
	char		*prog;
	ptr_t		panel;
	
	prog = argv[0];

	xv_init(XV_INIT_ARGC_PTR_ARGV, &argc, argv, 
#ifndef OWV2
		XV_USE_LOCALE,	TRUE,
#endif
		0);

	if ((panel = PlayctlPanel_Init(NULL, NULL)) == NULL)
		fprintf(stderr, "%s: %s\n", 
			/* STRING_EXTRACTION atool_labels :
			 * Xview error - could not create the panel
			 */
			MGET("could not create play ctrl panel"), 
			prog);

	PlayctlPanel_Show(panel);

	xv_main_loop(PlayctlPanel_Gethandle(panel));
	fflush(stderr);
	exit(0);
}
#endif


/*
 * Create a Play Control Panel
 */
ptr_t
PlayctlPanel_Init(ptr_t owner, char *device)
{
	struct playctl_panel_data	*dp;

	/* Init the play control panel window */
	if ((dp = (struct playctl_panel_data *)calloc(1, sizeof (*dp)))
	    == NULL)
		return (NULL);
	dp->fd = -1;
	dp->pausefd = -1;
	dp->owner = owner;
	dp->panel = PlayctlPanel_INIT(owner, (ptr_t)dp);
	if (dp->panel == NULL) {
		(void) free((ptr_t)dp);
		return (NULL);
	}

	/* Init local data, open audio device */
	dp->devname = (device == NULL) ? AUDIO_DEVICE : device;

	(void) PlayctlPanel_Setdevice((ptr_t)dp, dp->devname);
	return ((ptr_t) dp);
}

/*
 * Set the device field of the play control panel
 * returns 0 if success; else -1
 */
int
PlayctlPanel_Setdevice(ptr_t idp, char *device)
{
	struct playctl_panel_data	*dp;
	int				newfd;
	char				realdev[256];

	dp = (struct playctl_panel_data *)idp;

	/* XXX - look up name to device mapping in config file? */
	SPRINTF(realdev, "%sctl", device);

	/* XXX - test device to make sure it is an audio control device */
	if ((newfd = open(realdev, O_RDONLY)) < 0) {
		/* XXX - display alert? */
		return (-1);
	}

	/* New device is ok, close the old device */
	if (dp->fd != -1)
		(void) close(dp->fd);
	dp->fd = newfd;
	(void) ioctl(dp->fd, I_SETSIG, S_MSG);		/* enable SIGPOLL */

#ifdef notdef
	/* Set the device name in the frame label */
	SPRINTF(realdev, "%s %s", 
	    /* STRING_EXTRACTION atool_labels :
	     * label for audio device name (example: "/dev/audio")
	     */
	    MGET("Play Control:"),
	    device);
	PlayctlPanel_SETLABEL(dp->panel, realdev);
#endif

	/* Init the state so PlayctlPanel_Update() will set everything */
	AUDIO_INITINFO(&dp->info);
	PlayctlPanel_Update(idp);

	return (0);
}

/* Return the Play Control Panel window handle */
ptr_t
PlayctlPanel_Gethandle(ptr_t idp)
{
	struct playctl_panel_data	*dp;

	dp = (struct playctl_panel_data *)idp;
	return ((ptr_t)dp->panel);
}

/* Pop up the Playctl Panel */
void
PlayctlPanel_Show(ptr_t idp)
{
	struct playctl_panel_data	*dp;

	dp = (struct playctl_panel_data *)idp;

	/* Make sure the panel info is current */
	PlayctlPanel_Update(idp);
	PlayctlPanel_SHOW(dp->panel);
}

/* Dismiss the Playctl Panel */
void
PlayctlPanel_Unshow(ptr_t idp)
{
	struct playctl_panel_data	*dp;

	dp = (struct playctl_panel_data *)idp;
	PlayctlPanel_UNSHOW(dp->panel);

	/* Init state so next PlayctlPanel_Update() will set everything */
	AUDIO_INITINFO(&dp->info);
}


/*
 * Get the latest device state and update the panels appropriately.
 */
void
PlayctlPanel_Update(ptr_t idp)
{
	struct playctl_panel_data	*dp;
	audio_info_t			new;
	audio_info_t			change;
	int				flag;

#define	Modify(X)	if (new.X != dp->info.X) { change.X = new.X; flag = 1; }

	dp = (struct playctl_panel_data *)idp;

	/* Get the current device state */
	audio_getinfo(dp->fd, &new);

	/* Only change settings that changed, to avoid flashing */
	AUDIO_INITINFO(&change);
	flag = 0;
	Modify(play.gain);
	Modify(play.port);
	Modify(monitor_gain);

	/*
	 * Pause is tricky, since we may be holding the device open.
	 * If 'resume', then release the device, if held.
	 */
	if (!new.play.pause && (dp->pausefd >= 0)) {
		(void) close(dp->pausefd);
		dp->pausefd = -1;
	}
	Modify(play.pause);

	/* If something changed */
	if (flag != 0) {
		PlayctlPanel_UPDATE(dp->panel, &change);
		dp->info = new;		/* save latest values */
	}
}

/*
 * Set a new play volume
 */
void
PlayctlPanel_Playvol(ptr_t idp, double val)
{
	struct playctl_panel_data	*dp;

	dp = (struct playctl_panel_data *)idp;

	/*
	 * Setting the new gain will result in a SIGPOLL, causing
	 * the update routine to be entered.
	 * By resetting the cached gain value here, we guarantee that the
	 * value is updated in the slider.  In this way, the slider
	 * motion is always constrained to real values.
	 */
	dp->info.play.gain = ~0;	/* XXX - assumes init value */
	(void) audio_set_play_gain(dp->fd, &val);
}

/*
 * Set a new monitor volume
 */
void
PlayctlPanel_Monvol(ptr_t idp, double val)
{
	struct playctl_panel_data	*dp;

	dp = (struct playctl_panel_data *)idp;

	dp->info.monitor_gain = ~0;	/* XXX - assumes init value */
	(void) audio_set_monitor_gain(dp->fd, &val);
}

/*
 * Set output port
 */
void
PlayctlPanel_Playport(ptr_t idp, unsigned int val)
{
	struct playctl_panel_data	*dp;

	dp = (struct playctl_panel_data *)idp;

	(void) audio_set_play_port(dp->fd, &val);
}

/*
 * Entered when the Pause button is pressed.
 *
 * The Pause button only affects output.
 * When pushed, it changes to a Resume button.
 *
 * Setting the pause bit on a device that is not open has no effect.
 * If the button is pressed when the play stream of the audio device is closed,
 * we open the device here in order to make sure no output occurs.
 *
 * If the resume button is pressed or any other process sets 'play.resume',
 * we let go of the device in PlayctlPanel_Update().
 *
 * Since device open/close signals a state change, PlayctlPanel_Update()
 * will take care of switching the button label.
 */
void
PlayctlPanel_Playpause(ptr_t idp)
{
	struct playctl_panel_data	*dp;
	int				paused;

	dp = (struct playctl_panel_data *)idp;

	/* If trying to pause, try to open the audio device first */
	paused = dp->info.play.pause;
	if (!paused && (dp->pausefd < 0)) {
		dp->pausefd = open(dp->devname, O_WRONLY | O_NDELAY);
	}

	if (paused)
		(void) audio_resume_play(dp->fd);
	else
		(void) audio_pause_play(dp->fd);
}
