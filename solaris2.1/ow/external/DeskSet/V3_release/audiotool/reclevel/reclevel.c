/* Copyright (c) 1990 by Sun Microsystems, Inc. */
#ident	"@(#)reclevel.c	1.18	92/02/26 SMI"


#include <stdio.h>
#include <malloc.h>
#include <math.h>
#include <errno.h>
#include <sys/param.h>
#include <sys/types.h>
#include <sys/ioctl.h>
#include <sys/file.h>
#include <fcntl.h>
#include <stropts.h>
#include <multimedia/libaudio.h>
#include <multimedia/audio_device.h>
#include <xview/xview.h>

#include "atool_i18n.h"
#include "agc.h"
#include "reclevel_panel_impl.h"

/* some useful values for analysing the sound */
double  R_HiSignal	= .032;
double	R_LowSignal	= .01;
double	R_NoSignal	= .001;
double	R_HiSigRange	= .035;
double	R_LowSigRange	= .005;

extern int debug_agc;

int reclevel_update_frequency = UPDATE_FREQUENCY;

/* XXX
 * we make the buffer this many times bigger then it needs to be
 * (which is agc->size). this is done to insure we empty the kernel
 * buffer on each read.
 */
#define MULTIPLIER 8

#ifdef MAIN
void
main(int argc, char **argv)
{
	char		*prog;
	ptr_t		panel;

	prog = argv[0];


        xv_init(XV_INIT_ARGC_PTR_ARGV, &argc, argv,
#ifndef OWV2
                XV_USE_LOCALE,  TRUE,
#endif
                0);

	if ((panel = ReclevelPanel_Init(NULL, NULL)) == NULL)
		fprintf(stderr, 
		    /* STRING_EXTRACTION atool_labels : Xview error 
		     * panel creation failed
		     */
		    MGET("%s: could not create record panel\n"), 
		    prog);
	
	ReclevelPanel_Show(panel);

	xv_main_loop(ReclevelPanel_Gethandle(panel));
	fflush(stderr);
	exit(0);
}
#endif

static void
init_agc(ptr_t idp)
{
	struct reclevel_panel_data	*dp;
	Audio_info			ainfo;
	Audio_hdr			ahdr;
	int				bsize;

	dp = (struct reclevel_panel_data *)idp;

	/* If there's an agc struct allocated, chuck it and get a new one */
	if (dp->agc != NULL) {
		audio_agcfree(dp->agc);
		(void) free((char*)dp->buf);
		(void) free((char*)dp->in);
		(void) free((char*)dp->out);
	}

	/*
	 * the update *time* is fixed to reclevel_update_frequency. 
	 * calculate the buffer size by looking at the device
	 * characteristics (sample rate, precision). dp->recfd is set
	 * before entering this routine.
	 */
	audio_getinfo(dp->recfd, &ainfo);
	ahdr.sample_rate = ainfo.record.sample_rate;
	ahdr.bytes_per_unit = (ainfo.record.precision / 8);
	/* XXX - this is not the right way to do this ... */
	ahdr.samples_per_unit = ((ainfo.record.precision < 8) ? 
				 (ainfo.record.precision / 8) : 1);
	ahdr.encoding = ainfo.record.encoding;
	ahdr.channels = ainfo.record.channels;

	/* convert time to bytes to get buffer size */
	bsize = audio_secs_to_bytes(&ahdr,
		    (double)(1.0 / (double)reclevel_update_frequency));
	
	if (debug_agc) {
		fprintf(stderr, "init_agc: bsize=%d bytes, freq=%7.4f secs\n",
		    bsize, (double)(1.0 / (double)reclevel_update_frequency));
	}

	dp->agc = audio_agcinit( bsize ); /* 1024 */

	if (dp->agc == NULL)
		return;

	/* make the buffer twice as big as necessary so we can read ahead */
	dp->buf = (unsigned char *)calloc(MULTIPLIER * dp->agc->size,
					  sizeof (*dp->buf));

	dp->in = (double *)calloc(dp->agc->size, sizeof (*dp->in));
	dp->out = (double *)calloc(dp->agc->size, sizeof (*dp->out));
	if ((dp->buf == NULL) || (dp->in == NULL) || (dp->out == NULL)) {
		audio_agcfree(dp->agc);
		dp->agc = NULL;
		return;
	}

	/* Calculate seconds per period */
	dp->spp = audio_agcspp(dp->agc);
	dp->elapsed = 0.;
	dp->stable = 0.;
	dp->sumavg = 0.;
	dp->savepeaksum = 0.;
	dp->saveavg = 0.;
	dp->avgcnt = 0;
	dp->waslo = 0;

	/* Set record gain to max and adapt downwards */
	dp->gain = 1.;
	(void) audio_set_record_gain(dp->recfd, &dp->gain);
}

/* Adapt the gain downwards a notch */
static void
adjust_gain(ptr_t idp)
{
	struct reclevel_panel_data	*dp;
	double				gain;

	dp = (struct reclevel_panel_data *)idp;

	/* Copy the gain value, since the 'set' modifies it */
	if (dp->gain < 0.)
		dp->gain = .02;
	if (dp->gain > 1.)
		dp->gain = 1.;

	gain = dp->gain;
	audio_set_record_gain(dp->recfd, &gain);
	audio_flush_record(dp->recfd);
}

static void
update_agc(ptr_t idp)
{
	struct reclevel_panel_data	*dp;
	int				i;
	double				peak;
	double				val;
	int				left;
	int				len;
	unsigned char			*cp;

	dp = (struct reclevel_panel_data *)idp;

	/*
	 * try reading twice buffer's size (the buffer has 2 * size
	 * malloc'd). we really want size bytes, but this will, in theory,
	 * keep us from falling behind. if the buffer is < size, just discard.
	 */

	len = read(dp->recfd, dp->buf, MULTIPLIER * dp->agc->size);
	if ((len < 0) && (errno != EWOULDBLOCK)) {
		/* real read error - bogus! */
		fprintf(stderr, MGET("update_agc: ERROR - "));
		perror("read");
		return;
	}
	if (len < dp->agc->size) {
		if (debug_agc) {
			fprintf(stderr, "update_agc: read %d, wanted %d\n",
				len, dp->agc->size);
		}
		return;
	}

	if (debug_agc) {
		fprintf(stderr, "update_agc: read %d, using last %d\n",
			len, dp->agc->size);
	}

	/* make cp pt to beginning of buffer */
	cp = (dp->buf + (len - dp->agc->size));

#ifdef DEBUG
	/* XXX - if debugging, run audio_amplitude and see what
	 * values are printed (will print from there) 
	 */
	if (debug_agc) {
		(void) audio_amplitude((unsigned char *)cp, /* dp->buf */
				       dp->agc->size);
	}
#endif

	/* Convert data to floating point */
	for (i = 0; i < dp->agc->size; i++) {
		dp->in[i] = audio_s2d(audio_u2s(cp[i])); /* dp->buf[i] */
	}

	/* Compute sums of squares and average them */
	peak = audio_agcwindow(dp->agc, dp->in, dp->out);

	/* If clipping, lower the volume and reset */
	if (dp->agc->clipcnt > 2) {
		ReclevelPanel_SETMETER(dp->panel, 1., TRUE);
		if (dp->waslo > 0) {
			ReclevelPanel_SETLOWSIGNAL(dp->panel, 1);
			ReclevelPanel_SETLEFTFOOTER(dp->panel,
			    /* STRING_EXTRACTION atool_labels : 
			     * Speak into the mircrophone in a normal
			     * voice.  Do not talk louder than normal
			     * conversation.
			     */
			    MGET("Speak naturally, don't overemphasize"));
			dp->waslo = 0;
		}
		/* Adjust the gain value */
		dp->gain -= .04;
		adjust_gain(idp);

		dp->elapsed = 0.;
		dp->stable = 0.;
		dp->sumavg = 0.;
		dp->avgcnt = 0;

		return;
	}

	for (i = 0; i < dp->agc->size; i++) {
		/* Only average in reasonable levels */
		if (dp->out[i] >= R_NoSignal) {
			dp->sumavg += dp->out[i];
			dp->avgcnt++;
		}
	}
	/* Add increment to time counters */
	dp->elapsed += dp->spp;
	dp->stable += dp->spp;

	/* Update the message once during stabilization */
	if ((dp->stable >= 2.) && ((dp->stable - dp->spp) <= 2.))
		ReclevelPanel_SETLEFTFOOTER(dp->panel,
		    /* STRING_EXTRACTION atool_labels : 
		     * The user should talk until instructed to stop
		     * with at normal voice level
		     */
		    MGET("Continue speaking normally"));

	/* Update the level meter */
	if (dp->avgcnt > 0) {
		val = (dp->sumavg / (double)dp->avgcnt);
		/* XXX - debug */
		if (debug_agc) {
			printf("update_agc: raw value = %7.5f, ", val);
		}
		val -= R_LowSigRange;
		if (val > R_HiSigRange)
			val = 1.;
		else if (val < 0.)
			val = 0.;
		else
			val *= (1. / R_HiSigRange);
	} else {
		val = 0.;
	}

	/* XXX - debug */
	if (debug_agc) {
		printf("adjusted = %7.5f\n", val);
		fflush(stdout);
	}

	ReclevelPanel_SETMETER(dp->panel, 
			       /* val, */
			       audio_amplitude((unsigned char *)cp,  
					       dp->agc->size),
			       (peak == 1.0));
	if ((val > R_LowSignal) && (dp->waslo > 0)) {
		ReclevelPanel_SETLOWSIGNAL(dp->panel, 1);
		ReclevelPanel_SETLEFTFOOTER(dp->panel,
		    /* STRING_EXTRACTION atool_labels : 
		     * speak in a normal voice into a microphone
		     */
		    MGET("Speak at a normal level"));
		dp->waslo = 0;
	}

	/* If 1 second has elapsed (at least) */
	if (dp->elapsed >= 1.) {
		dp->savepeaksum = dp->agc->peaksum;
		dp->agc->peaksum = 0.;
		dp->saveavg = dp->sumavg / (double)dp->avgcnt;

		/*
		 * Calculate expected number of averages.
		 * If actual number is close to this, the signal
		 * was fairly constant (eg, music).  In that case,
		 * weight the signal a bit.
		 */
		val = dp->elapsed / dp->spp * (double)dp->agc->size;
		if ((val - (double)dp->avgcnt) > 10)
			dp->saveavg += R_LowSignal / 2.;

		dp->sumavg = 0.;
		dp->avgcnt = 0;
		dp->elapsed = 0.;

		if (dp->savepeaksum < R_NoSignal) {
			if (dp->waslo++) {
				dp->stable = 0.;
				ReclevelPanel_SETLOWSIGNAL(dp->panel, -1);
				if (dp->gain == 1.) {
					ReclevelPanel_SETLEFTFOOTER(dp->panel,
				    /* STRING_EXTRACTION atool_labels : 
				     * No audio signal was detected. Guess 
				     * problem is microphone is unplugged or
				     * off.
				     */
				    MGET("Is the mic plugged in and switch on?"));
				} else {
					ReclevelPanel_SETLEFTFOOTER(dp->panel,
					/* STRING_EXTRACTION atool_labels : 
					 * continue talking. then hit the
					 * stop button when finished
					 */
					    MGET("Continue speaking or press STOP"));
				}
			}
		} else if (dp->savepeaksum < R_LowSignal) {
			if (dp->waslo++) {
				ReclevelPanel_SETLOWSIGNAL(dp->panel, 0);
				if (dp->gain == 1.) {
					ReclevelPanel_SETLEFTFOOTER(dp->panel,
					    /* STRING_EXTRACTION atool_labels : 
					     * the audio signal is too low.
					     * the user must speak louder, or
					     * speak closer to the microphone
					     */
					    MGET("Speak closer to the microphone"));
				} else if (dp->waslo > 2) {
					dp->gain += .02;
					adjust_gain(idp);
				}
				dp->stable = 0.;
			}
		} else {
			if (dp->waslo > 0) {
				ReclevelPanel_SETLOWSIGNAL(dp->panel, 1);
				ReclevelPanel_SETLEFTFOOTER(dp->panel,
				    /* STRING_EXTRACTION atool_labels : 
				     * speak with a normal voice
				     */
				    MGET("Speak at a normal level"));
			}
			dp->waslo = 0;
			if (dp->saveavg >= R_HiSignal) {
				/* Adjust the gain value */
				dp->gain -= .02;
				adjust_gain(idp);
				dp->stable = 0.;
			}
		}
	}

	/* If the signal has been stable for 5 seconds, we're done */
	if (dp->stable >= 3.0 ) { /* 5.0 is way slow, dude! */
		ReclevelPanel_Stop(idp);
		ReclevelPanel_SETLEFTFOOTER(dp->panel,
		    /* STRING_EXTRACTION atool_labels : 
		     * Automatic record gain adjustment is done
		     */
		    MGET("Auto-adapt finished: Level OK"));

		/* Take down the panel if unpinned */
		ReclevelPanel_DISMISS(dp->panel);
	}

}

/*
 * Create a Record Level Control Panel
 */
ptr_t
ReclevelPanel_Init(ptr_t owner, char *device)
{
	struct reclevel_panel_data	*dp;

	/* Init the play control panel window */
	if ((dp = (struct reclevel_panel_data *)calloc(1, sizeof (*dp)))
	    == NULL)
		return (NULL);
	dp->fd = -1;
	dp->recfd = -1;
	dp->agc = NULL;
	dp->owner = owner;
	dp->panel = ReclevelPanel_INIT(owner, (ptr_t)dp);
	if (dp->panel == NULL) {
		(void) free((ptr_t)dp);
		return (NULL);
	}

	/* Init local data, open audio device */
	dp->devname = (device == NULL) ? AUDIO_DEVICE : device;

	(void) ReclevelPanel_Setdevice((ptr_t)dp, dp->devname);
	return ((ptr_t) dp);
}

/* Start an auto-adapt sequence */
void
ReclevelPanel_Start(ptr_t idp)
{
	struct reclevel_panel_data	*dp;
	int				flag;

	dp = (struct reclevel_panel_data *)idp;

	/* Make sure an unpinned frame doesn't dismiss */
	ReclevelPanel_SETSTART(dp->panel, TRUE);

	/* If not already adapting, open the audio device for input */
	if (dp->recfd < 0) {
		dp->recfd = open(dp->devname, O_RDONLY | O_NDELAY);
		if (dp->recfd < 0) {
			if (errno == EBUSY) {
				ReclevelPanel_SETLEFTFOOTER(dp->panel,
				    /* STRING_EXTRACTION atool_labels : 
				     * audio device is already being used
				     */
				    MGET("The audio input device is busy"));
			} else {
				ReclevelPanel_SETLEFTFOOTER(dp->panel,
				    /* STRING_EXTRACTION atool_labels : 
				     * attempt to open audio device failed
				     */
				    MGET("Cannot open the audio input device"));
			}
			return;
		}

		/* Set up for SIGPOLL on input ready, and non-blocking input */
#ifdef notdef
		(void) ioctl(dp->recfd, I_SETSIG, S_INPUT);
#endif

		flag = fcntl(dp->recfd, F_GETFL, 0);
		flag |= FNDELAY;
		(void) fcntl(dp->recfd, F_SETFL, flag);
	}

	/* Initialize adaptive gain routine */
	init_agc(dp);
	if (dp->agc == NULL) {
		ReclevelPanel_SETLEFTFOOTER(dp->panel,
		    /* STRING_EXTRACTION atool_labels : 
		     * could not initialize structures for auto-adapt
		     */
		    MGET("Cannot initialize for auto-adapt"));
		return;
	}

	/* Set the button label to 'Stop', turn on meter, write footer msg */
	ReclevelPanel_SETSTART(dp->panel, FALSE);
	ReclevelPanel_SETMETER(dp->panel, 2., FALSE);
	/* STRING_EXTRACTION atool_labels : 
	 * speak with a normal voice
	 */
	ReclevelPanel_SETLEFTFOOTER(dp->panel, MGET("Speak at a normal level"));
	ReclevelPanel_START_TIMER(dp);
}

/*
 * Stop an auto-adapt sequence
 * If 'normal' is TRUE, dismiss the panel if unpinned.
 */
void
ReclevelPanel_Stop(ptr_t idp)
{
	struct reclevel_panel_data	*dp;

	dp = (struct reclevel_panel_data *)idp;

	/* If adapting, stop it now */
	if (dp->recfd >= 0) {
		(void) close(dp->recfd);
		dp->recfd = -1;

		/* Set the button label to 'Start' */
		ReclevelPanel_SETSTART(dp->panel, TRUE);

		/* Turn off the meter and special messages */
		ReclevelPanel_SETLOWSIGNAL(dp->panel, 1);
		ReclevelPanel_SETMETER(dp->panel, -1., FALSE);

		ReclevelPanel_SETLEFTFOOTER(dp->panel,
		    /* STRING_EXTRACTION atool_labels : 
		     * Auto-adapt was stopped 
		     */
		    MGET("Auto-adapt terminated"));
	}

	/* Throw away the agc struct and buffers */
	if (dp->agc != NULL) {
		audio_agcfree(dp->agc);
		(void) free((char*)dp->buf);
		(void) free((char*)dp->in);
		(void) free((char*)dp->out);
		dp->agc = NULL;
	}
	ReclevelPanel_STOP_TIMER(dp);
}

/*
 * Set the device field of the record level control panel
 * returns 0 if success; else -1
 */
int
ReclevelPanel_Setdevice(ptr_t idp, char *device)
{
	struct reclevel_panel_data	*dp;
	int				newfd;
	char				realdev[256];

	dp = (struct reclevel_panel_data *)idp;

	/* If auto-adapt in progress, stop it */
	ReclevelPanel_Stop(idp);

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

	/* Init the state so ReclevelPanel_Update() will set everything */
	AUDIO_INITINFO(&dp->info);
	ReclevelPanel_Update(idp);

	return (0);
}

/* Return the Reclevel Panel window handle */
ptr_t
ReclevelPanel_Gethandle(ptr_t idp)
{
	struct reclevel_panel_data	*dp;

	dp = (struct reclevel_panel_data *)idp;
	return ((ptr_t)dp->panel);
}

/* Pop up the Reclevel Panel */
void
ReclevelPanel_Show(ptr_t idp)
{
	struct reclevel_panel_data	*dp;

	/* Stop auto-adapt, if in-progress */
	ReclevelPanel_Stop(idp);

	dp = (struct reclevel_panel_data *)idp;

	/* Make sure the panel info is current */
	ReclevelPanel_Update(idp);
	ReclevelPanel_SHOW(dp->panel);
}

/* Dismiss the Reclevel Panel */
void
ReclevelPanel_Unshow(ptr_t idp)
{
	struct reclevel_panel_data	*dp;

	/* Stop auto-adapt, if in-progress */
	ReclevelPanel_Stop(idp);

	dp = (struct reclevel_panel_data *)idp;
	ReclevelPanel_UNSHOW(dp->panel);

	/* Init state so next ReclevelPanel_Update() will set everything */
	AUDIO_INITINFO(&dp->info);
}


/*
 * Get the latest device state and update the panel controls appropriately.
 * If auto-adapt in-progress, read and process data.
 */
void
ReclevelPanel_Update(ptr_t idp)
{
	struct reclevel_panel_data	*dp;
	audio_info_t			new;
	audio_info_t			change;
	int				flag;
	double				gain;

#define	Modify(X)	if (new.X != dp->info.X) { change.X = new.X; flag = 1; }

	dp = (struct reclevel_panel_data *)idp;

	/* If auto-adapt in-progress... */
	if (dp->recfd >= 0) {
		/*
		 * If auto-adapt, and gain had been manually adjusted,
		 * sync up with current level
		 */
		audio_get_record_gain(dp->recfd, &gain);
		if (abs(gain - dp->gain) >= .08) {
			dp->gain = gain;
		}
		update_agc(idp);
	}

	/* Get the current device state */
	audio_getinfo(dp->fd, &new);

	/* Only change settings that changed, to avoid flashing */
	AUDIO_INITINFO(&change);
	flag = 0;
	Modify(record.gain);

	/* If something changed */
	if (flag != 0) {
		ReclevelPanel_UPDATE(dp->panel, &change);
		dp->info = new;		/* save latest values */
	}
}

/*
 * Set a new record volume
 */
void
ReclevelPanel_Reclevel(ptr_t idp, double val)
{
	struct reclevel_panel_data	*dp;

	dp = (struct reclevel_panel_data *)idp;

	/*
	 * Setting the new gain will result in a SIGPOLL, causing
	 * the update routine to be entered.
	 * By resetting the cached gain value here, we guarantee that the
	 * value is updated in the slider.  In this way, the slider
	 * motion is always constrained to real values.
	 */
	dp->info.record.gain = ~0;	/* XXX - assumes init value */
	(void) audio_set_record_gain(dp->fd, &val);
}

/*
 * Entered when the Start (Stop) button is pressed.
 *
 * The Start button causes auto-adaptation to begin.
 * When pushed, it changes to a Stop button.
 * Ordinarily, auto-adapt continues until the level is deemed stabilized.
 * The Stop button causes auto-adaptation to stop immediately.
 */
void
ReclevelPanel_StartStop(ptr_t idp)
{
	struct reclevel_panel_data	*dp;
	int				started;

	dp = (struct reclevel_panel_data *)idp;

	/* If not adapting, start */
	if (dp->recfd < 0) {
		ReclevelPanel_Start(idp);
	} else {
		/* If adapting, stop (prematurely) */
		ReclevelPanel_Stop(idp);
	}
}
