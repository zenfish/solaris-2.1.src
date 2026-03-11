/* Copyright (c) 1991 by Sun Microsystems, Inc. */
#ident	"@(#)atool_ctl.c	1.36	91/10/16 SMI"

#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <sys/signal.h>
#include <sys/types.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <stropts.h>
#include <math.h>

#include <multimedia/libaudio.h>
#include "segment/segment_canvas.h"

#include <libaudio/AudioDetect.h>
#include <libaudio/libaudio.h>
#include <libaudio/audio_device.h>
#include "atool_types.h"
#include "atool_debug.h"
#include "atool_panel_impl.h"
#include "atool_panel.h"
#include "atool_i18n.h"

#include "agc.h"		/* for doing level meter stuff */

extern	char *sys_errlist[];
extern	char *audio_errlist[];	/* XXX - dec'd static in libaudio?!?! */

/* 
 * for level meter - about 1/10th second on either side of current sample. 
 * it's in here so we don't recompile the world when we want to test new values.
 *
 * XXX - these are global so we can tune w/adb.
 */
int meter_buf_size = 400;

/* Flag waiting for audio output device */
unsigned	output_waiting = FALSE;

/* local fcn's */

double confine_pointer(struct atool_panel_data*	ap, double secs);

/*
 * Reset play pointer to beginning, set insertion point to beginning,
 * clear selection.
 */
void
AudPanel_Reset(ptr_t atd)
{
	struct atool_panel_data *ap;

	ap = (struct atool_panel_data *)atd;

	if (ap->empty)
		return;

	AudPanel_Stop(ap);
	AudPanel_Setinsert(ap, 0.0);
	AudPanel_Changestate(ap);
}

/*
 * update the pointer display image, position in seconds, and
 * confine pointer to selection, or if no selection to file length
 */
AudPanel_Setpointer(ptr_t atd, double secs)
	       				    	/* audio tool data */
	      				     	/* time in seconds */
{
	struct atool_panel_data		*ap;	/* audio data pointer */

	ap = (struct atool_panel_data *)atd;

#ifdef notdef			/* this is NOT the right place for this */
	/* XXX - this was (ap->tstate == Unloaded)!? */
	if (ap->tstate != Unloaded)
		AudPanel_POINTERLABEL(ap->panel, 
			MGET("Pointer:"));
#endif
		
	/* update insert value */
	ap->insert = secs;

	/* update pointer image and value */
	SegCanvas_Setpointer(ap->subp.segment, secs);
}

/* given a position, calculate the amplitude of the current sample
 * and set level meter accordingly
 */
void
AudPanel_Setplaylevel(ptr_t atd, double pos)
{
	static Audio_Object		abuf = NULL;   /* audio buffer */
	struct atool_panel_data		*ap;	/* audio data pointer */
	double				ampl;
	double				start;
	double				end;
	

	ap = (struct atool_panel_data *)atd;

	abuf = list_getrange(ap->lp, pos, meter_buf_size, abuf);

	ampl = audio_amplitude(audio_getbufaddr(abuf), meter_buf_size);

	AudPanel_SETLEVEL(ap->panel, ampl);

}

/* given a position, calculate the amplitude of the current sample
 * and set level meter accordingly
 */
void
AudPanel_Setrecordlevel(ptr_t atd, double pos)
{
	static Audio_Object		abuf = NULL;   /* audio buffer */
	struct atool_panel_data		*ap;	/* audio data pointer */
	double				ampl;
	double				start;
	double				end;
	Audio_hdr			hdr;
	
	ap = (struct atool_panel_data *)atd;

	/* XXX - need better way to do this ... */

	if ((end = list_getlength(ap->lp)) == 0.0) { /* nothing yet ... */
		return;
	}
	list_getfilehdr(ap->lp, 0.0, end, &hdr);

	start = pos - audio_bytes_to_secs(&hdr, meter_buf_size);

	/* don't use data before record start position */
	if (start < ap->insert) {
		return;
	}

	abuf = list_getrange(ap->lp, start, meter_buf_size, abuf);

	ampl = audio_amplitude(audio_getbufaddr(abuf), meter_buf_size);

	DBGOUT((2, "record level: lvl = %7.2f, pos = %7.2f, start = %7.2f\n",
		ampl, pos, start));

	AudPanel_SETLEVEL(ap->panel, ampl);
}

/*
 * Move the play pointer by offset secs.
 */
double
AudPanel_Seek(ptr_t atd, double offset)
{
	struct atool_panel_data		*ap;	/* audio data pointer */
	double				cpos;	/* current position */
	double				npos;	/* new position */

	ap = (struct atool_panel_data *)atd;

	/* bad states */
	switch (ap->tstate) {
	case Unloaded:
	case Recording:
		/* DO NOTHING */
		return;
	}

	/* no effect */
	if (ap->empty || (offset == 0.0))
		return;

	/* get the current play position */
	cpos = (ap->tstate == Playing) ? list_playposition(ap->lp) : ap->insert;

	/* move pointer by offset (keep confined to selection) */
	npos = confine_pointer(ap, cpos + offset);
	AudPanel_Setpointer(ap, npos);

	/* if new position comes up short, we ran into the end so stop */
	if (SECS_LT(npos, (cpos + offset)))
		AudPanel_Stop(ap);

	if (ap->tstate == Playing)
		audio_play(ap, ap->insert, ap->Play_speed);

	/* return the actual offset */
	return (npos - cpos);
}


/*
 * Move the play pointer to the next marker.  If forward is true, move
 * the pointer forward, otherwise move it backwards.
 */
AudPanel_Findmarker(ptr_t atd, int forward)
	       				    	/* audio tool data */
	   				         /* search forward if TRUE */
{
	struct atool_panel_data		*ap;	/* audio data pointer */
	double				ppos;	/* play position */
	double				npos;	/* new position */


	ap = (struct atool_panel_data *)atd;

	/* bad states */
	switch (ap->tstate) {
	case Unloaded:
	case Recording:
		/* DO NOTHING */
		return;
	}
	if (ap->empty)
		return;

	/* get the current pointer position */
	ppos = (ap->tstate == Playing) ? list_playposition(ap->lp) : ap->insert;

	/* use current pointer position to find nearest marker */
	npos = SegCanvas_Findsound(ap->subp.segment, ppos, forward);

	/* XXX need a better way to do reverse */
	if (!forward) {
		/* if new value very close to play position */
		if (SECS_LT(ppos - npos, .5)) {
			/* jump back one more */
			npos = SegCanvas_Findsound(ap->subp.segment, 
			    npos, forward);
		}
	}

	/* make sure new value is within selection or file */
	npos = confine_pointer(ap, npos);


	if (ap->tstate == Playing)
		audio_play(ap, npos, ap->Play_speed);
	else
		AudPanel_Setpointer(ap, npos);
}

/*
 * Change the Play speed
 */
void
AudPanel_Playspeed(ptr_t atd, double speed)
	       				    	/* audio tool data */
{
	struct atool_panel_data		*ap;	/* audio data pointer */

	ap = (struct atool_panel_data *)atd;

	ap->Play_speed = speed;

	/* reset speed */
	if (ap->tstate == Playing) {
		audio_play(ap, AUDIO_UNKNOWN_TIME, speed);
	} 
}



/*
 * Start playing audio from the specified position.  If play position is
 * UNKNOWN, use the current play position.
 *	Return -1 if audio is not going to play
 */
int
audio_play(ptr_t atd, double pos, double speed)
	       				    	/* audio tool data */
	       				    	/* speed to play at */
{
	struct atool_panel_data		*ap;	/* audio data pointer */
	int				err;	/* audio error */
	double				start;	/* start of play range */
	double				end;	/* end of play range */

	ap = (struct atool_panel_data *)atd;

	/* there's nothing to play! */
	if ((ap->tstate == Unloaded) || ap->empty)
		return(-1);

	/* set play range  */
	if (SegCanvas_Selection(ap->subp.segment)) {
		start = ap->start;
		end = ap->end;
	} else {
		start = 0.0; 
		end = list_getlength(ap->lp);
	}

#ifdef nodef
	/* verify play position in within play range */
	if (SECS_LT(pos, ap->start) ||
	   SECS_GT(pos, ap->end)) {
		 /* XXX Bug somewhere if we get here!  */
		 pos = ap->start;
	}
#endif
		
	sigio_block(ap);

	/* Play region from start to end */
	ap->Play_speed = speed;
	err = list_playstart(ap->lp, ATOOL_AUDIO_DEV, start, end, 
	    pos, speed);
	DBGOUT((1, "Playstart left = %.2f\tright = %.2f\tpos = %.8f\tspeed = %.2f\n", start, end, (pos == AUDIO_UNKNOWN_TIME) ? -5.0 : pos, speed));

	sigio_unblock(ap);
	switch (err) {
	case AUDIO_ERR_DEVICEBUSY:
		AudPanel_Errormessage(ap, 
		    MGET("Audio Output is busy...waiting..."));
		output_waiting = TRUE;
		(void) audio_set_play_waiting(ap->ctldev, &output_waiting);
							/* fall through */

	case AUDIO_EOF:		/* all data was queued already */
	case 0:			/* play was successfully started */
		return (0);

	case AUDIO_UNIXERROR:
		AudPanel_Errormessage(ap, sys_errlist[errno]);
		break;
	case AUDIO_ERR_BADHDR:
	case AUDIO_ERR_BADFILEHDR:
	case AUDIO_ERR_ENCODING:
		AudPanel_Errormessage(ap, 
		    MGET("Not an audio file."));
		break;
	default:
		AudPanel_Errormessage(ap, MGET(Audio_errmsg(err)));
		break;
	}
	return (-1);
}


/*
 * Play current file, or selection of file.  Reset set pointer to 
 * start if it's at the end of the selection of file.
 */
AudPanel_Play(ptr_t atd)
	       				    	/* audio tool data */
{
	struct atool_panel_data		*ap;	/* audio data pointer */
	int				err;	/* audio error */

	ap = (struct atool_panel_data *)atd;

	switch (ap->tstate) {
	case Recording:
		/* stop recording */
		AudPanel_Stop(ap);

		/* set end of selection to end of recording */
		ap->end = ap->insert;

		/* select previously recorded data */
		SegCanvas_Setselect(ap->subp.segment, ap->start, ap->end);
	break;
	case Playing:
		/* already playing, do nothing */
		return;
	case Unloaded:
		return;
	case Stopped:
	break;
	}

	/* clear any previous messages */
	AudPanel_Message(ap, "");

	/* 
	 * Reset play pointer to start of selection, or file if
	 * it's currently at the end of selection or file.
	 */
	if (SegCanvas_Selection(ap->subp.segment)) {
		if (SECS_LT(ap->insert, ap->start) || 
		    (!SECS_LT(ap->insert, ap->end))) {
			/* 
			 * if play position is outside of or at the end 
			 * of selection, set it to start of selection 
			 */
			 ap->insert = ap->start;
		}
	} else {
		
		/* if pointer >= to end of the file, set it to beginning */
		if (!SECS_LT(ap->insert, list_getlength(ap->lp))) {
			ap->insert = 0.0;
		}
	}

	/* start playing the audio */
	if (audio_play(ap, ap->insert, ap->Play_speed) < 0)
		return;

	/* start animation */
	AudPanel_START_TIMER(ap);

	/* switch to the stop button */
	AudPanel_SETPLAYBUTTON(ap->panel, ap->stop_play_button_image,
			       MGET("Stop")
			       );
	/* change state */
	ap->tstate = Playing;

	AudPanel_Changestate(ap);
}

/*
 * Record into current file at position pointer.  If no current file,
 * record into an unnamed file.
 */
AudPanel_Record(ptr_t atd)
	       				    	/* audio tool data */
{
	struct atool_panel_data		*ap;	/* audio data pointer */
	int				err;	
	double				start;	/* start of selection */
	double				end;	/* end of selection */

	ap = (struct atool_panel_data *)atd;

	switch (ap->tstate) {
	case Recording:	
		/* stop playing */
		AudPanel_Stop(ap);
		return;
	case Unloaded:
		/* set start to zero */
		start = 0.0;
		end = 0.0;
		AudPanel_Setpointer(ap, start);
	break;
	case Playing:
		/* stop playing */
		AudPanel_Stop(ap);
		/* FALL THROUGH AND START RECORD */
	case Stopped:
		/* Record starts by cutting the selection */
		if (SegCanvas_Selection(ap->subp.segment)) {
			/* copy selection range */
			start = ap->start;
			end = ap->end;

			/* First, copy cut selection to the shelf */
			AudPanel_Putshelf(ap, start, end);

			/* move insert point to start of selection */
			AudPanel_Setpointer(ap, start);
		} else {
			/* If no selection, record inserts at the current pos */
			start = ap->insert;
			end = start;

			AudPanel_Clearselect(ap);
		}
	break;
	}

	/* clear any previous messages */
	AudPanel_Message(ap, "");

	/* block SIGPOLL */
	sigio_block(ap);

	/* start recording */
	err = list_recordstart(ap->lp, ATOOL_AUDIO_DEV, 
	    ap->recpath, &(ap->rec_hdr), start, end);
	if (err != 0) {
		switch(err) {
		    case AUDIO_UNIXERROR:
			    AudPanel_Errormessage(ap, sys_errlist[errno]);
		    break;
		    case AUDIO_ERR_DEVICEBUSY:
			    AudPanel_Errormessage(ap,
				MGET("Audio Input is busy."));
		    break;
		    default:
			    AudPanel_Errormessage(ap, MGET(Audio_errmsg(err)));
		    break;
		}

		sigio_unblock(ap);

		return;
	}

	/* notify user */
	AudPanel_Message(ap, MGET("Recording..."));

	AudPanel_START_TIMER(ap);

	/* unblock SIGPOLL */
	sigio_unblock(ap);

	/* save start of new recording */
	ap->start = start;

	/* make forward and reverse buttons inactive */
	AudPanel_ACTIVATESEARCH(ap->panel, FALSE);

	/* switch the to the stop button */
	AudPanel_SETRECORDBUTTON(ap->panel, ap->stop_record_button_image,
				 MGET("Stop")
				 );

	/* flag file as modified */
	(void) modify(ap);

	/* change state */
	ap->tstate = Recording;

	AudPanel_Changestate(ap);
}

/*
 * set insert point - this is equivalent to the user picking an
 * insert point with the mouse, which basically means the selection
 * is cleared, and the pointer moved.
 * (But with the precision of a double, instead of a converted pixel)
 */
AudPanel_Setinsert(ptr_t atd, double time)
	       				    	/* audio tool data */
	      				     	/* time to reset pointer to */
{
	struct atool_panel_data		*ap;	/* audio data pointer */

	ap = (struct atool_panel_data *)atd;

	/* move pointer to new position */
	AudPanel_Setpointer(ap, time);

	/* insert clears the selection by definition */
	AudPanel_Clearselect(ap);
}


/*
 * Given time make sure it falls with in selection range, or if no
 * selection make sure it falls within the file range. 
 * Return confined time.
 */
double
confine_pointer(
	struct atool_panel_data*	ap,
	double 				secs)
{
	if (SegCanvas_Selection(ap->subp.segment)) {
		/* if selection, confine new position to be within selection */ 
		if (SECS_LT(secs, ap->start))
			secs = ap->start;
		else if (!SECS_LT(secs, ap->end))
			secs = ap->end;
	} else {
		/* confine pointer to file range */
		if (SECS_LT(secs, 0.0)) {
			secs = 0.0;
		} else if (secs > list_getlength(ap->lp)) {
			secs = list_getlength(ap->lp);
		}
	}
	return(secs);
}

/*
 * Stop any audio activity.
 */
audio_stop(ptr_t atd)
	       				    	/* audio tool data */
{
	struct atool_panel_data		*ap;	/* audio data pointer */

	ap = (struct atool_panel_data *)atd;

	if ((ap->tstate == Unloaded) || (ap->tstate == Stopped))
		/* tool is already deactivated */
		return;

	/* stop the audio output */
	sigio_block(ap);
	if (ap->tstate == Playing)
		list_flush(ap->lp);
	list_stop(ap->lp);
	sigio_unblock(ap);
}


/*
 * Stop current activity
 */
AudPanel_Stop(ptr_t atd)
	       				    	/* audio tool data */
{
	struct atool_panel_data		*ap;	/* audio data pointer */
	Atool_state			state;	/* state before stopping */
	double				start;	/* start of selection */

	ap = (struct atool_panel_data *)atd;
	/* check for a no-op */
	if ((ap->tstate == Unloaded) || (ap->tstate == Stopped))
		return;

	/* save the state, since audio_stop will clobber it */
	state = ap->tstate;

	/* clear any previous messages */
	AudPanel_Message(ap, "");

	/* stop animation */
	AudPanel_STOP_TIMER(ap);

	/* stop the audio output */
	audio_stop(ap);

	switch (state) {
	case Playing:
		if (output_waiting) {
			output_waiting = FALSE;
		} else {
			/* make sure pointer is exactly at current position */
			AudPanel_Setpointer(ap, list_playposition(ap->lp));
		}

		/* switch stop to the play button */
		AudPanel_SETPLAYBUTTON(ap->panel, ap->play_button_image,
				       MGET("Play")
				       );
	break;
	case Recording:
		/* make forward and reverse buttons active */
		AudPanel_ACTIVATESEARCH(ap->panel, TRUE);

		/* switch the to the record button */
		AudPanel_SETRECORDBUTTON(ap->panel, ap->record_button_image,
					 MGET("Rec")
					 );

		/* update insert position to end of recording */
		ap->insert += list_recordposition(ap->lp);

		ap->empty = FALSE;

		/* save start of selection, but clear the selection */
		start = ap->start;
		AudPanel_Clearselect(ap);	/* ap->start = ap->insert */
		ap->start = start;

		/* Update display to reflect changes */
		update_graph(ap, 0.0, AUDIO_UNKNOWN_TIME);
	break;
	default:
		fprintf(stderr,MGET("Internal error: bad tool state\n"));
	break;
	}

	/* changed state */
	ap->tstate = Stopped;

	/* reset level meter to 0 */
	AudPanel_Changestate(ap);
}


/*
 * Update the pointer time value of audiotool
 */
update_pointer_time(ptr_t atd, double secs)
	       				    	/* audio tool data */
	      				     	/* time in seconds */
{
	struct atool_panel_data		*ap;	/* audio data pointer */
	char				time_str[AUDIO_MAX_TIMEVAL];

	ap = (struct atool_panel_data *)atd;

	/* convert time to string */
	(void) audio_secs_to_str(secs, time_str, 1);

	/* update time display */
	AudPanel_POINTERTIME(ap->panel, time_str);
}

/*
 * Called from the Audio Display Canvas whenever the pointer position
 * changes
 */
pointer_proc(ptr_t spd)
	                                        /* segment data handle */
{
	struct atool_panel_data		*ap;	/* audio tool panel data  */

	ap = AudPanel_KEYDATA(SegCanvas_Getowner(spd));

	/* update pointer value and display */
	update_pointer_time(ap, SegCanvas_Getpointer(spd));
}

/*
 * Update the cursor time value of audiotool
 */
update_cursor_time(ptr_t atd, double secs)
	       				    	/* audio tool data */
	      				     	/* time in seconds */
{
	struct atool_panel_data		*ap;	/* audio data pointer */
	char				time_str[AUDIO_MAX_TIMEVAL];

	ap = (struct atool_panel_data *)atd;

	/* convert time to string */
	(void) audio_secs_to_str(secs, time_str, 1);

	/* update time display */
	AudPanel_CURSORTIME(ap->panel, time_str);
}


/*
 * Called from the Audio Display Canvas whenever the cursor position
 * changes
 */
cursor_proc(ptr_t spd)
	                        	/* segment data handle */
{
	struct atool_panel_data		*ap;	/* audio tool panel data  */

	ap = AudPanel_KEYDATA(SegCanvas_Getowner(spd));

	/* update time value label */
	update_cursor_time(ap, SegCanvas_Getcursor(spd));
}

/*
 * Called from the Audio Display Canvas whenever the mouse enters
 * the audio canvas
 */
enter_audio_canvas(ptr_t spd)
	                        	/* segment data handle */
{
	struct atool_panel_data		*ap;	/* audio tool panel data  */

	ap = AudPanel_KEYDATA(SegCanvas_Getowner(spd));

	AudPanel_CURSORLABEL(ap->panel, MGET("Cursor:"));
	update_cursor_time(ap, SegCanvas_Getcursor(spd));
}

/*
 * Called from the Audio Display Canvas whenever the mouse exits
 * the audio canvas
 */
exit_audio_canvas(ptr_t spd)
	                        	/* segment data handle */
{
	struct atool_panel_data		*ap;	/* audio tool panel data  */

	ap = AudPanel_KEYDATA(SegCanvas_Getowner(spd));

	/* blank out time cursor display */
	AudPanel_CURSORLABEL(ap->panel, "");
	AudPanel_CURSORTIME(ap->panel, "");
}


/* Lock out SIGIO async handler */
sigio_block(struct atool_panel_data *ap)
	                       		    	/* audio tool panel data  */
{

        if (ap->Async == 0)
#ifdef SVR4
                ap->Save_sigmask = sighold(SIGIO);
#else
                ap->Save_sigmask = sigblock(sigmask(SIGIO));
#endif

        /* Increment Async in case of multiple calls */
        ap->Async++;
}

/* Unblock SIGIO async handler */
sigio_unblock(struct atool_panel_data *ap)
	                       		    	/* audio tool panel data  */
{
        if (--(ap->Async) == 0)
#ifdef SVR4
                (void) sigprocmask(SIG_SETMASK,
				   (const sigset_t*)&(ap->Save_sigmask),
				   NULL);
#else
                (void) sigsetmask(ap->Save_sigmask);
#endif
}


/*
 * Signal handler entered asynchronously (!) when packets arrive.
 * Return:  TRUE, if a synchronous event should be scheduled.
 */
async_handler(ptr_t atd)
	       				    	/* audio tool data */
{
	struct atool_panel_data		*ap;	/* audio data pointer */
	int				sched;	/* schedule sync handler */

	ap = (struct atool_panel_data *)atd;
	sched = FALSE;

	/* by definition SIGIO is blocked, so bump sigio_block() counter */
	ap->Async++;

	switch (ap->tstate) {
	    case Playing:
	    case Recording:
		/* get/send more data to/from device */
		if (!output_waiting)
			list_async(ap->lp);

		/* always call sync handler in case itimer fails */
		sched = TRUE;
	    break;
	    case Unloaded:
	    case Stopped:
		/* Ignore signal */
		DBGOUT((3,"got async event in stopped/unloaded state\n"));
	    break;
	    default:
		fprintf(stderr,MGET("Internal error: bad tool state\n"));
	    break;
	}

	ap->Async--;
	return (sched);
}


/*
 * Synchronous SIGIO handler.  Does things that would interfere with X server.
 */
sync_handler(ptr_t atd)
	       				    	/* audio tool data */
{
	struct atool_panel_data		*ap;	/* audio data pointer */
	double				pos;	/* pointer position */

	ap = (struct atool_panel_data *)atd;

	switch (ap->tstate) {
	case Playing:
		/* if waiting for output device */
		if (output_waiting) {
			unsigned	flag;

			/* if the device is still busy, do nothing */
			(void) audio_get_play_open(ap->ctldev, &flag);
			if (flag)
				break;

			/* try to open the device again */
			output_waiting = FALSE;
			audio_play(ap, ap->insert, ap->Play_speed);
			if (output_waiting)
				break;
			AudPanel_Message(ap, "");
		}

		/* if play ran out, reset button, state, and close device */
		if (list_eof(ap->lp) == TRUE) {
			AudPanel_Stop(atd);
			break;
		}

		pos = list_playposition(ap->lp);

		/* animate pointer */
		AudPanel_Setpointer(ap, pos);

		/* update LED's */
		AudPanel_Setplaylevel(ap, pos);

		break;
	case Recording:
		pos = list_recordposition(ap->lp);
		/* update_pointer_time(ap, pos); */
		blink_pointer(ap, ap->insert);

		/* animate pointer */
#ifdef nodef
		AudPanel_Setpointer(ap, list_recordposition(ap->lp));
#endif
		/* set level meter */
		AudPanel_Setrecordlevel(ap,
			ap->insert + list_recordbufposition(ap->lp));

		/* update file size & recorded length */
		AudPanel_Sizemsg(ap, list_getlength(ap->lp), pos);

		break;
	case Unloaded:
	case Stopped:
		/* Ignore signal */
		break;
	default:
		fprintf(stderr,MGET("Internal error: bad tool state\n"));
		break;
	}
}

/*
 * Blink the pointer. If it's on turn if off, and visa versa
 */
blink_pointer(ptr_t atd, double pos)
	       				    	/* audio tool data */
	      				    
{
	struct atool_panel_data		*ap;	/* audio data pointer */

	ap = (struct atool_panel_data *)atd;

	if (!ap->pointer_cleared) {
		SegCanvas_Clearpointer(ap->subp.segment);
		ap->pointer_cleared = TRUE;
	} else {
		SegCanvas_Setpointer(ap->subp.segment, pos);
		ap->pointer_cleared = FALSE;
	}
}

/*
 * Print the detection list to stdout
 */
Print_detect(ptr_t atd)
	       				    	/* audio tool data */
{
	struct atool_panel_data		*ap;	/* audio data pointer */

	ap = (struct atool_panel_data *)atd;

	print_detect(ap->dp); 
}

/*
 * Update the diplay list of the bar graph, then redisplay it.
 */
update_graph(ptr_t atd, double st, double end)
	       				    	/* audio tool data */
	      				   	/* start of damage area */
	      				    	/* end of damage area */
{
	struct atool_panel_data		*ap;	/* audio data pointer */
	int				err;	/* audio error */
	AudioDetectPts		onesound[2]; /* detect points  */

	ap = (struct atool_panel_data *)atd;

	/* is silence detection turned on? */
	if (ap->Detect_silence) {
		AudPanel_Message(ap, MGET("Detecting Silence..."));
		/* busy... */
		AudPanel_Busy(ap);

		/* find silent sections XXX what kind of errors happen here? */
		if (list_getdetect(ap->lp, &(ap->dp)) == AUDIO_SUCCESS) {
			/*
			Print_detect(ap); 
			*/
		} 

		AudPanel_Unbusy(ap);
	} else {
		/* create detect points for one sound segment */
		onesound[0].pos = 0.0;
		onesound[0].type = DETECT_SOUND;
		onesound[1].pos = list_getlength(ap->lp);
		onesound[1].type = DETECT_EOF;
		ap->dp = onesound;
	}

	/* update display list*/
	SegCanvas_Updatelist(ap->subp.segment, ap->dp);

	/* update the pointer display */
	SegCanvas_Setpointer(ap->subp.segment, ap->insert);

	/* Display bar graph */
	draw_graph(ap);

	/* XXX - set config panel sliders in case threshold's have changed */
	/* AudPanel_ConfigPanel_SetThresholdSliders(ap); */

	/* clear message footer && unbusy */
	AudPanel_Message(ap, "");
	AudPanel_Unbusy(ap);
}

/*
 * draw the the bar graph using current display list
 */
draw_graph(ptr_t atd)
	       				    	/* audio tool data */
{
	struct atool_panel_data		*ap;	/* audio data pointer */

	ap = (struct atool_panel_data *)atd;

	/* Display bar graph */
	SegCanvas_Displayfile(ap->subp.segment);

	/* update the file size */
	AudPanel_Displaysize(ap);
}


/*
 * Clear the the bar graph and pointer display
 */
clear_graph(ptr_t atd)
	       				    	/* audio tool data */
{
	struct atool_panel_data		*ap;	/* audio data pointer */

	ap = (struct atool_panel_data *)atd;

	/* clear file size footer */
	AudPanel_Sizemsg(ap, 0.0, 0.0);

	/* clear the pointer time display */
	AudPanel_POINTERLABEL(ap->panel, "");
	AudPanel_POINTERTIME(ap->panel, "");

	/* clear message */
	AudPanel_Message(ap, "");

	/* clear bar graph */
	SegCanvas_Clearfile(ap->subp.segment);
}

