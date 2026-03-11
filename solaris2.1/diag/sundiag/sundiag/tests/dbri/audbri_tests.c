#ident   "@(#)audbri_tests.c 1.32 92/10/12 SMI"

/*
 * Copyright (C) 1992 by Sun Microsystems, Inc.
 */

/*
 *  Audio tests for the DBRI/MMCODEC used on 'Campus2' and 
 * 'Synergy' platforms and Sbus 'Batphone' card.
 */

#include <stdio.h>
#include <fcntl.h>
#include <stropts.h>
#include <sys/types.h>
#include <sys/file.h>
#include <sys/ioctl.h>
#include <sys/asynch.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <sys/time.h>
#include <math.h>
#ifdef SVR4
#include <sys/signal.h>
#include <sys/ioccom.h>
#else
#include <signal.h>
#endif SVR4

/* #include <sun/audioio.h> ...not there yet... */
#ifdef SVR4
#include <sys/audioio.h>
#else
#include "audioio.h"
#endif SVR4
#include "audio_filehdr.h" 

#include "sdrtns.h"
#include "../../../lib/include/libonline.h"

#include "audbri.h"
#include "audbri_msg.h"

extern	int	gen_file,no_of_passes;
extern	double	lrms,rrms,loffset,roffset;
FILE	*deb_fp;
char	deb_file[] = "fft.debug";
int	Encoding;

/*
 * Loopback Calibration
 *
 *  Determine the output gain required to deliver a valid input signal
 * when in loopback configuration.  Verify that the audio system delivers
 * adequate power.  Determine reference values to be used in subsequent
 * tests for a given loopback configuration.  A reference gain and RMS 
 * are determined and an FFT is performed on the recorded signal and 
 * the magnitude values are saved in a file.
 */
int 
audbri_cal()
{
	audio_info_t	ai;
	int	fd;
#ifdef SVR4
	short		*play_sig, *record_sig, *sine_sig=0;
#else
	short		*play_sig, *record_sig, *sine_sig;
#endif SVR4

	int		i, sample_cnt, clipped, pgain, stop;
	int		isclip,retry;
	int		omask;
	double		rms;
	au_data_t	*aup;

	func_name = "audbri_cal";
	TRACE_IN

	if ((fd = open(refname,O_RDONLY)) != -1) { /* File exists */
	    close(fd);
	    TRACE_OUT
	    return(0);
	}
	close(fd);

	omask = enter_critical();
	/*
	 *  Mmap the reference file.
	 */
	map_ref((refname ? refname : ldata[ltype].refname), 
		ldata[ltype].audata);

	/*
	 *  configure audio according to loopback type selection
	 */
	AUDIO_INITINFO(&ai);

	ai.play.port = ldata[ltype].play_port;
	ai.record.port = ldata[ltype].record_port;

	/*
	 *  initialize common audio parameters
	 */

	ai.monitor_gain = AUDIO_MIN_GAIN;
 
	loopback_open(&ai);

	/*
	 *  do calibration for all sample rates
	 */
	for (i = 0; ldata[ltype].audata[i].sample_rate != NULL; i++) {
		aup = &ldata[ltype].audata[i];

		/*
		 *  set sample rate and gain
		 */
		AUDIO_INITINFO(&ai);
		ai.play.channels = aup->channels;
		ai.record.channels = aup->channels;
		ai.play.precision = aup->precision;
		ai.record.precision = aup->precision;
		ai.play.encoding = aup->encoding;
		ai.record.encoding = aup->encoding;
		pgain = aup->cal_pgain_max;
		ai.play.gain = aup->cal_pgain_max;
		ai.record.gain = aup->cal_rgain;	
		ai.play.sample_rate = aup->sample_rate;
		ai.record.sample_rate = aup->sample_rate;
		Encoding = aup->encoding;
		if (ioctl(audiofd, AUDIO_SETINFO, &ai) < 0) {
/*
			free(sine_sig);
*/
			close(audiofd);
			send_message(ERSYS, ERROR, er_ioctl, 
				"AUDIO_SETINFO", SYSMSG);
		}
		if (!aup->lfreq && !aup->rfreq) aup->lfreq = aup->sample_rate/8;
		send_message(0, VERBOSE+DEBUG, au_msg, "calibration", aup->sample_rate,
			aup->lfreq, aup->rfreq, aup->channels, pgain,
			aup->cal_rgain, aup->precision, 
			encodestr[aup->encoding]);
		
		/*
		 *  Create a signal to play based upon the au_data_t
		 * info.
		 */
		if (!(sample_cnt = gensig(aup, &play_sig, duration))) { 
			close(audiofd);
			TRACE_OUT
			return(1);
		}

		/*
		 *  play and record
		 */
		playrecord(play_sig, &record_sig, sample_cnt, duration, aup);
	
		/*
		 *  if the recorded signal isn't clipped then fail
		 * (signal should be clipped at this point because
		 * the gain is at maximum for play and record)
		 */
		if (isclipped(record_sig, sample_cnt, aup) == FALSE) { 
			send_message(ERAUDIO, ERROR, er_notclip);
		}
	
		free(record_sig);

		/*
		 *  determine the optimal play gain setting such that
		 * the recorded signal is just below being clipped
		 */
		 clipped = TRUE;
		 stop = FALSE;
		 do {
			/*
			 *  reduce play gain
			 */
			AUDIO_INITINFO(&ai);
			pgain -= gain_step; 
			ai.play.gain = pgain; 
			send_message(0, DEBUG, pgain_msg, pgain);
			if (ioctl(audiofd, AUDIO_SETINFO, &ai) < 0) {
				send_message(ERSYS, ERROR, er_ioctl, 
						"AUDIO_SETINFO", SYSMSG);
			}
	
			/*
			 *  play and record
			 */
			playrecord(play_sig, &record_sig, sample_cnt, 
				duration, aup);

			if (dump_signals) {
				dump_sig(play_sig, sample_cnt, 
					aufname("cal-play", aup));
				dump_sig(record_sig, sample_cnt, 
					aufname("cal-rec", aup));
			}

			/*
			 *  if the recorded signal is clipped then we're done
			 */
			if (isclipped(record_sig, sample_cnt, aup) == FALSE) {
				/*
				 *  Go one "gain_step" beyond the
				 * unclipped gain so that we'll
				 * have a bit of tolerance.
				 */
				if (!clipped) {
					stop = TRUE;
					if (ai.play.port == AUDIO_SPEAKER)
					    pgain -= (gain_step); 
					else
					    pgain -= (4*gain_step);
				}
				else {
					clipped = FALSE;
				}
			}
			else {
				free(record_sig);
			}
#ifdef SVR4
		if(!clipped) {

                free(record_sig);

		}
#endif SVR4
		/*
		 *  exit if we've gone below the minimum play gain
		 */
		} while ((pgain > aup->cal_pgain_min) && !stop);
	
		/*
		 *  if the signal's still clipped, fail
		 */
		if (clipped) {
			free(record_sig);
			send_message(ERAUDIO, ERROR, er_auclip);
		}
	
		/*
		 * generate and save calibration data
		 *
		 *  Note that we offset the recorded signal to skip 
		 * garbage at the beginning and use a sample size of 
		 * ref_size.
		 */
		genref(&record_sig[calc_offset(aup)], ref_size, pgain, aup, i);
	
		free(play_sig);
		free(record_sig);
	}

	close(audiofd);
	unset_ref();

	exit_critical(omask);
	TRACE_OUT
	return(0);
}


/*
 * Loopback Test
 *
 *  Verify that the specified looback channel can reproduce a 
 * signal of given frequency and amplitude.
 */
int 
audbri_loop()
{
	ref_data_t	*refp;
	audio_info_t	ai;
	short		*play_sig, *record_sig;
	int		i, sample_cnt, fftsize, rdsize;
	au_data_t	*aup;
	double	lfreq,rfreq,sample,snr,sep,channels;
	char	mode[8];

	func_name = "audbri_loop";
	TRACE_IN

	/*
	 *  configure audio 
	 */
	AUDIO_INITINFO(&ai);
	ai.play.port = ldata[ltype].play_port;
	ai.record.port = ldata[ltype].record_port;

	ai.monitor_gain = AUDIO_MIN_GAIN;
#ifdef	SVR4
	ai.output_muted = FALSE;
#else
	ai.speaker_muted = FALSE;
#endif
 
	/*
	 *  open audio device and set parameters
	 */
	loopback_open(&ai);

	/*
	 *  do loopback test for all sample rates
	 */
	for (i = 0; ldata[ltype].audata[i].sample_rate != NULL; i++) {
		aup = &ldata[ltype].audata[i];

		if (!aup->lfreq && !aup->rfreq) continue;


		/*
		 *  Get pointer to reference data.  There's actually 
		 * reference data for left and right channels (for MONO
		 * only the left is used) but the reference play and 
		 * records gains are the same for both channels.
		 */
		fftsize = ref_size/2 + 1;
		rdsize = fftsize * sizeof(double) + sizeof(ref_data_t);
		refp = (ref_data_t *) ((caddr_t) refptr + (rdsize * 2 * i));

		AUDIO_INITINFO(&ai);
		ai.play.gain = refp->play_gain;
		ai.record.gain = refp->record_gain;
		ai.play.channels = aup->channels;
		ai.record.channels = aup->channels;
		ai.play.precision = aup->precision;
		ai.record.precision = aup->precision;
		ai.play.encoding = aup->encoding;
		ai.record.encoding = aup->encoding;
		ai.play.sample_rate = aup->sample_rate;
		ai.record.sample_rate = aup->sample_rate;
		if (ioctl(audiofd, AUDIO_SETINFO, &ai) < 0) {
			send_message(ERSYS, ERROR, er_ioctl, 
				"AUDIO_SETINFO", SYSMSG);
		}

		send_message(0, VERBOSE+DEBUG, au_msg, "loopback", aup->sample_rate,
			aup->lfreq, aup->rfreq, aup->channels, refp->play_gain,
			refp->record_gain, aup->precision, 
			encodestr[aup->encoding]);

		/*
		 *  generate sine wave signal for both channels
		 */
		if (!(sample_cnt = gensig(aup, &play_sig, duration))) {
			close(audiofd);
			TRACE_OUT
			return(1);
		}

		/*
		 *  play and record
		 */
		playrecord(play_sig, &record_sig, sample_cnt, duration, aup);

		if (dump_signals) {
			dump_sig(play_sig, sample_cnt, 
				aufname("loop-play", aup));
			dump_sig(record_sig, sample_cnt, 
				aufname("loop-rec", aup));
		}

		/*
		 *  verify frequency response and RMS of recorded signal
		 *
		 *  Note that we offset the recorded signal to skip 
		 * garbage at the beginning and use a sample size of 
		 * ref_size.
		 */

		if (sig_valid(refp, &record_sig[calc_offset(aup)], 
				ref_size, aup) == FALSE) {
			send_message(ERAUDIO, ERROR, er_notvalid);
		}

		sig_valid(refp, &record_sig[calc_offset(aup)],ref_size, aup);
		free(record_sig);
		free(play_sig);
	}

	close(audiofd);

	TRACE_OUT
	return(0);
}


/*
 * Crystal Test
 *
 *  Verify that the timing of the audio channel is correct at 
 * each of the sample rates.
 */

int 
audbri_crystal()
{
	audio_info_t	ai;
	short		*play_sig;
	int		i, size, duration_usec, tolerance;
	int		upper_limit, lower_limit;
	int		time;

	func_name = "audbri_crystal";
	TRACE_IN

	/*
	 *  calculate upper and lower limits for timing
	 */
	duration_usec = (duration * 1000000);
	tolerance = nint(aucrystal_tol * (double) duration_usec);
	upper_limit = duration_usec + tolerance;
	lower_limit = duration_usec - tolerance;

	/*
	 * initialize  audio parameters
	 */
	AUDIO_INITINFO(&ai);
	ai.play.port = AUDIO_SPEAKER;
	ai.monitor_gain = AUDIO_MIN_GAIN;

	/*
	 *  open audio device and set parameters
	 */
	play_open(&ai);
 

	/*
	 *  test timing for each frequency
	 */
	for (i = 0; crystal_audata[i].sample_rate != NULL; i++) {
		send_message(0, DEBUG, sr_msg, crystal_audata[i].sample_rate);

		/*
		 *  generate a signal to play
		 */
		if (!(size = gensig(&crystal_audata[i], &play_sig, duration))) {
			close(audiofd);
			TRACE_OUT
			return(1);
		}

		/*
		 * set play audio parameters
		 */
		AUDIO_INITINFO(&ai);
		ai.play.sample_rate = crystal_audata[i].sample_rate;
		ai.play.channels = crystal_audata[i].channels;
		ai.play.precision = crystal_audata[i].precision;
		ai.play.encoding = crystal_audata[i].encoding;
		ai.play.gain = crystal_audata[i].cal_pgain_max;
		if (ioctl(audiofd, AUDIO_SETINFO, &ai) < 0) {
			send_message(ERSYS, ERROR, er_ioctl, 
				"AUDIO_SETINFO", SYSMSG);
		}	

		/*
		 *  play a signal and time it
		 */
		time = play(play_sig, size, crystal_audata[i].precision);
		free(play_sig);		/* all done with the signal */

		/*
		 * verify crystal tolerance
		 */
		if (time < lower_limit || time > upper_limit) {
			close(audiofd);
			TRACE_OUT
			send_message(ERAUDIO, ERROR, er_aucrystal, 
				crystal_audata[i].sample_rate, time);
		}
		else {
			send_message(0, VERBOSE+DEBUG, crystal_msg, 
				crystal_audata[i].sample_rate, time);
		}
	}
	close(audiofd);
	TRACE_OUT
	return(0);
}


/*
 *  SIGPOLL handler used by audbri_controls()
 */
#ifdef SVR4
sigpollhandler()
#else
sigpollhandler(sig, code, scp, addr)
int                     sig, code;
struct sigcontext       *scp;
char                    *addr;
#endif SVR4
{
	audio_info_t	ai;

	func_name = "sigpollhandler";
	TRACE_IN

	/*
	 *  get audio state
	 */
	if (ioctl(audioctlfd, AUDIO_GETINFO, &ai) < 0) {
		send_message(ERSYS, ERROR, er_ioctl, 
				"AUDIO_GETINFO", SYSMSG);
	}

	switch (dc_flag) {

	  case 0:
		/*
		 *  If volume went up, tell the user to press volume down
		 */
		 if (ai.play.gain > audio_info.play.gain) {
			audio_info = ai;
			dc_flag = 1;
			send_message(0, DEBUG+VERBOSE, vdown_msg);
		}
		break;

	  case 1:
		/*
		 *  If volume went down, tell the user to press mute
		 */
		 if (ai.play.gain < audio_info.play.gain) {
			audio_info = ai;
			dc_flag = 2;
			send_message(0, DEBUG+VERBOSE, mute_msg);
		}
		break;

	  case 2:
		/*
		 *  If mute is on, tell user to press it "unmute"
		 */
#ifdef SVR4
                if (ai.output_muted) {
                        audio_info = ai;
                        dc_flag = 3;
                        send_message(0, DEBUG+VERBOSE, unmute_msg);
                }
#else
                if (ai.speaker_muted) {
                        audio_info = ai;
                        dc_flag = 3;
                        send_message(0, DEBUG+VERBOSE, unmute_msg);
                }
#endif SVR4
		break;

	  case 3:
		/*
		 *  If mute is off, control test passed
		 */
#ifdef SVR4
                if (!ai.output_muted) {
                        audio_info = ai;
                        dc_flag = 4;
                        send_message(0, DEBUG+VERBOSE, ctlpass_msg);
                }
#else  
                if (!ai.speaker_muted) {
                        audio_info = ai;
                        dc_flag = 4;
                        send_message(0, DEBUG+VERBOSE, ctlpass_msg);
                }
#endif SVR4
		break;
	}

#ifdef SVR4
	signal(SIGPOLL, sigpollhandler);
#endif SVR4

	TRACE_OUT
}


/*
 * Controls Test
 *
 *  Determine 
 */
int 
audbri_controls()
{
	audio_info_t	ai;
	short		*play_sig;
	struct itimerval	time;
	int		fd, precision;
	struct stat	statbuf;
	Audio_filehdr	*ah;

	func_name = "audbri_controls";
	TRACE_IN

	/*
	 *	open the music file, get it's size and map it
	 */
	if ((fd = open(music_file, O_RDONLY)) == -1 ) {
		send_message(ERSYS, ERROR, er_open, music_file, SYSMSG);
	}

	if (fstat(fd, &statbuf) == -1) {
		send_message(ERSYS, ERROR, er_stat, SYSMSG);
	}

	if ((ah = (Audio_filehdr *)mmap((caddr_t) 0, statbuf.st_size, 
			PROT_READ, MAP_SHARED, 
			fd, (off_t) 0)) == (Audio_filehdr *) -1) {
		send_message(ERSYS, ERROR, er_mmap, SYSMSG);
	}
	close(fd);

	/*
	 *  Make sure it's a valid audio file.
	 */
	if (ah->magic != AUDIO_FILE_MAGIC) {
		send_message(ERAUDIO, ERROR, er_afile);
	}

	/*
	 * set play and monitor gain, open audio device
	 */
	AUDIO_INITINFO(&ai);
	ai.play.channels = ah->channels;

	switch(ah->encoding) {
	  case AUDIO_FILE_ENCODING_MULAW_8:
		ai.play.precision = 8;
		ai.play.encoding = AUDIO_ENCODING_ULAW;
		break;

	  case AUDIO_FILE_ENCODING_LINEAR_16:
		ai.play.precision = 16;
		ai.play.encoding = AUDIO_ENCODING_LINEAR;
		break;

	  default:
		send_message(ERAUDIO, ERROR, er_afile);
		break;
	}
	precision = ai.play.precision;
	ai.play.gain = music_gain;
	ai.play.port = AUDIO_SPEAKER;
	ai.play.sample_rate = ah->sample_rate;
	ai.monitor_gain = AUDIO_MIN_GAIN;
	play_open(&ai);

	/*
	 *  get current audio state
	 */
	if (ioctl(audioctlfd, AUDIO_GETINFO, &audio_info) < 0) {
		send_message(ERSYS, ERROR, er_ioctl, 
				"AUDIO_GETINFO", SYSMSG);
	}

	/*
	 *  initialize controls test "state" flag
	 */
	dc_flag = 0;

	/*
	 *  set up to catch volume change and mute
	 */
	signal(SIGPOLL, sigpollhandler);
	if (ioctl(audioctlfd, I_SETSIG, S_MSG) < 0) {
		send_message(ERSYS, ERROR, er_ioctl, "I_SETSIG", SYSMSG);
	}
 
	/*
	 *  Print test name
	 */
	send_message(0, DEBUG+VERBOSE, controls_test_msg);

	/*
	 *  tell user to press volume up
	 */

	send_message(0, DEBUG+VERBOSE, vup_msg);
	/*
	 *  play the file's data
	 */
	play_sig = (short *) ((caddr_t) ah + ah->hdr_size);
	(void) play(play_sig, ah->data_size, precision);

	/*
	 *  unmap
	 */
#ifdef SVR4
        (void) munmap((caddr_t)ah, statbuf.st_size);
#else
        (void) munmap(ah, statbuf.st_size);
#endif SVR4

	close(audiofd);
	close(audioctlfd);

	if (dc_flag == 4) {
		TRACE_OUT
		return(0);
	}
	else {
		TRACE_OUT
		return(1);
	}
}

/*
 * Music Test
 *
 */
int 
audbri_music()
{
audio_info_t	ai;
short		*play_sig;
struct itimerval	time;
int		fd, precision,pass;
struct stat	statbuf;
Audio_filehdr	*ah;

	func_name = "audbri_music";
	TRACE_IN

	/*
	 *	open the music file, get it's size and map it
	 */
	if ((fd = open(music_file, O_RDONLY)) == -1 ) {
		send_message(ERSYS, ERROR, er_open, music_file, SYSMSG);
	}

	if (fstat(fd, &statbuf) == -1) {
		send_message(ERSYS, ERROR, er_stat, SYSMSG);
	}

	if ((ah = (Audio_filehdr *)mmap((caddr_t) 0, statbuf.st_size, 
			PROT_READ, MAP_SHARED, 
			fd, (off_t) 0)) == (Audio_filehdr *) -1) {
		send_message(ERSYS, ERROR, er_mmap, SYSMSG);
	}
	close(fd);

	/*
	 *  Make sure it's a valid audio file.
	 */
	if (ah->magic != AUDIO_FILE_MAGIC) {
		send_message(ERAUDIO, ERROR, er_afile);
	}

	/*
	 *  Print test name
	 */
	send_message(0, DEBUG+VERBOSE, music_test_msg);

    for (pass = 1; pass <= no_of_passes; pass++) {

	if (no_of_passes > 1) {
	    send_message(0,VERBOSE," %s,Pass=%d",music_test_msg, pass);
	}

	/*
	 * set play and monitor gain, open audio device
	 */
	AUDIO_INITINFO(&ai);
	ai.play.channels = ah->channels;

	switch(ah->encoding) {
	  case AUDIO_FILE_ENCODING_MULAW_8:
		ai.play.precision = 8;
		ai.play.encoding = AUDIO_ENCODING_ULAW;
		break;

	  case AUDIO_FILE_ENCODING_LINEAR_16:
		ai.play.precision = 16;
		ai.play.encoding = AUDIO_ENCODING_LINEAR;
		break;

	  default:
		send_message(ERAUDIO, ERROR, er_afile);
		break;
	}
	precision = ai.play.precision;
	ai.play.gain = music_gain;
	ai.play.port = AUDIO_SPEAKER;
	ai.play.sample_rate = ah->sample_rate;
	ai.monitor_gain = AUDIO_MIN_GAIN;
	play_open(&ai);

	/*
	 *  play the file's data
	 */
	play_sig = (short *) ((caddr_t) ah + ah->hdr_size);
	(void) play(play_sig, ah->data_size, precision);

	close(audiofd);
    }

	/*
	 *  unmap
	 */
#ifdef SVR4
        (void) munmap((caddr_t)ah, statbuf.st_size);
#else
        (void) munmap(ah, statbuf.st_size);
#endif SVR4

	TRACE_OUT
	return(0);

}


#define	FAIL1	0x01
#define	FAIL2	0x02
#define	FAIL3	0x04
#define	FAIL4	0x08
#define	FAIL5	0x10
#define	FAIL6	0x20
#define	FAIL7	0x40

/*
 * Quality Test
 *
 *  This test calculates the various audio parameters and decides if
 *  the speaker box meets all the criterias.
 */
int 
audbri_quality()
{
ref_data_t	*refp;
ref_data_t ref_data;
audio_info_t	ai;
short		*play_sig, *record_sig;
int		i, sample_cnt, fftsize, rdsize;
au_data_t	*aup;
double	lfreq,rfreq,sample,snr,sep,channels;
double	lsnr,rsnr;
char	mode[8];
extern	double	calc_snr(),calc_sep();
extern	int	cont_on_error;
extern	int	Play_Gain[],Record_Gain[];
FILE	*fpq;
int	d = 0;
int	retry,failed,pass,total_retries;
int	ex_opt,errors;

	func_name = "audbri_quality";
	TRACE_IN

	/* Set up exit option */
	if (cont_on_error) ex_opt = 0;
	else		   ex_opt = ERSYS;
	errors = 0;

	fpq = fopen("audbri.tol","r");	/* Check if tolerance file is present */
	if (fpq) {
	    set_tolerance(fpq); 		/* Set the tolerance according to file */
	    fclose(fpq);
	}

	if (gen_file) {
	    deb_fp = fopen(deb_file,"w");
	    if (deb_fp == NULL) {
		send_message(ERSYS,ERROR,aq_emsg10,deb_file);
	    }
	}

	/*
	 *  configure audio 
	 */
	AUDIO_INITINFO(&ai);
	ai.play.port = ldata[ltype].play_port;
	ai.record.port = ldata[ltype].record_port;

	ai.monitor_gain = AUDIO_MIN_GAIN;
#ifdef	SVR4
	ai.output_muted = FALSE;
#else	
	ai.speaker_muted = FALSE;
#endif
 
	/*
	 *  open audio device and set parameters
	 */
	loopback_open(&ai);

        total_retries = 0;

	if (ltype > 0) {
	    send_message(0,VERBOSE,aq_vmsg13,Play_Gain[ltype],Record_Gain[ltype]);
	}

    for (pass = 1; pass <= no_of_passes; pass++) {

	retry = 0;

	if (no_of_passes > 1) {
	    send_message(0,VERBOSE,aq_vmsg10,pass);
	}

	/*
	 *  do loopback test for all sample rates
	 */
	for (i = 0; ldata[ltype].audata[i].sample_rate != NULL; i++) {
		aup = &ldata[ltype].audata[i];

		failed = 0;

		/*
		 *  Get pointer to reference data.  There's actually 
		 * reference data for left and right channels (for MONO
		 * only the left is used) but the reference play and 
		 * records gains are the same for both channels.
		 */
		fftsize = ref_size/2 + 1;
		rdsize = fftsize * sizeof(double) + sizeof(ref_data_t);
		refp = (ref_data_t *) ((caddr_t) refptr + (rdsize * 2 * i));  

		AUDIO_INITINFO(&ai);

		/* Use Pre-set values for Loli and hdli tests */
		if (ltype != 0) {
		    ai.play.gain   = Play_Gain[ltype];
		    ai.record.gain = Record_Gain[ltype];
		}
		else { /* Use Calibration results for sbmic test */
		    if (Play_Gain[ltype] < 0) {  /* check for override */
		        ai.play.gain = refp->play_gain;
		    }
		    else {
		        ai.play.gain = Play_Gain[ltype];
		    }
		    if (Record_Gain[ltype] < 0) {  /* check for override */
		        ai.record.gain = refp->record_gain;
		    }
		    else {
		        ai.record.gain = Record_Gain[ltype];
		    }
		    send_message(0,VERBOSE,aq_vmsg13,ai.play.gain,ai.record.gain);
		}

		ai.play.channels = aup->channels;
		ai.record.channels = aup->channels;
		ai.play.precision = aup->precision;
		ai.record.precision = aup->precision;
		ai.play.encoding = aup->encoding;
		ai.record.encoding = aup->encoding;
		ai.play.sample_rate = aup->sample_rate;
		ai.record.sample_rate = aup->sample_rate;
		if (ioctl(audiofd, AUDIO_SETINFO, &ai) < 0) {
		    send_message(ex_opt,ERROR,er_ioctl,"AUDIO_SETINFO",SYSMSG);
		}

		sample = aup->sample_rate;
		lfreq = aup->lfreq;
		rfreq = aup->rfreq;
		channels = aup->channels;
		Encoding = aup->encoding;

		if (gen_file) {
		    if (channels == MONO) {
		        fprintf(deb_fp,aq_vmsg1,sample,lfreq,encodestr[aup->encoding]);
		    }
		    else {
		        fprintf(deb_fp,aq_vmsg3,sample,lfreq,rfreq);
		    }
		    fprintf(deb_fp,"\n");
		}

		if (channels == MONO) {
		    send_message(0,VERBOSE,aq_vmsg1,sample,lfreq,encodestr[aup->encoding]);
		}
		else {
		    send_message(0,VERBOSE,aq_vmsg3,sample,lfreq,rfreq);
		}

		send_message(0,DEBUG, au_msg, "quality", aup->sample_rate,
			aup->lfreq, aup->rfreq, aup->channels, ai.play.gain,
			ai.record.gain, aup->precision, 
			encodestr[aup->encoding]);

		/*
		 *  generate sine wave signal for both channels
		 */
		if (!(sample_cnt = gensig(aup, &play_sig, duration))) {
			close(audiofd);
			TRACE_OUT
			return(1);
		}

		/*
		 *  play and record
		 */
		playrecord(play_sig, &record_sig, sample_cnt, duration, aup);

		sig_valid(refp, &record_sig[calc_offset(aup)],ref_size, aup); 

		free(record_sig);
		free(play_sig);

		if (channels == MONO) {
		    snr = calc_snr(LEFT,lfreq);

		    send_message(0,VERBOSE,aq_vmsg2,snr);

		    if (gen_file) {
		        fprintf(deb_fp,aq_vmsg2,snr);
			fprintf(deb_fp,"\n\n");
		    }

		    tol_snr_mono = tol_snr[ltype]/2;

		    if (snr < tol_snr_mono) {
			failed |= FAIL1;
		    }
		}
		else {
		    lsnr = calc_snr(LEFT,lfreq);
		    rsnr = calc_snr(RIGHT,rfreq);

		    sep = 0;
		    if (lfreq && !rfreq) {
			sep = calc_sep(LEFT);
		    }
		    if (!lfreq && rfreq) {
			sep = calc_sep(RIGHT);
		    }

		    if ((lfreq && !rfreq) || (!lfreq && rfreq)) {
			if (lfreq)
		            send_message(0,VERBOSE,aq_vmsg5,lsnr,lrms,sep);
			else
		            send_message(0,VERBOSE,aq_vmsg6,rsnr,rrms,sep);
		    }

		    if (lfreq && rfreq) {
		        send_message(0,VERBOSE,aq_vmsg8,lsnr,lrms);
		        send_message(0,VERBOSE,aq_vmsg9,rsnr,rrms);
		    }

		    if (gen_file) {
		        fprintf(deb_fp,aq_vmsg5,lsnr,lrms,sep);
			fprintf(deb_fp,"\n");
		        fprintf(deb_fp,aq_vmsg6,rsnr,rrms,sep);
			fprintf(deb_fp,"\n\n");
		    }

		    if (!lfreq && !rfreq) {
			send_message(0,VERBOSE,aq_vmsg12,loffset,roffset);
		    }

		    if (lfreq) {
			if (lsnr < tol_snr[ltype]) {
			    failed |= FAIL3;
			}
		        if ((lrms < tol_rms_min[ltype]) || (lrms > tol_rms_max[ltype])) {
			    failed |= FAIL4;
		        }
		    }

		    if (rfreq) {
			if (rsnr < tol_snr[ltype]) {
			    failed |= FAIL5;
			}
		        if ((rrms < tol_rms_min[ltype]) || (rrms > tol_rms_max[ltype])) {
			    failed |= FAIL6;
		        }
		    }

		    if ((lfreq && !rfreq) || (!lfreq && rfreq)) {
			if (sep < tol_sep[ltype]) {
			    failed |= FAIL7;
			}
		    }
		}

		if (failed) {
		    retry++;
		    if (retry >= max_retry) {
			errors++;
			send_message(0,ERROR,aq_emsg9,sample,lfreq,rfreq,encodestr[aup->encoding]);
			if (failed & FAIL1) {
			    send_message(ex_opt,ERROR,aq_emsg1,snr,tol_snr_mono);
			}
			if (failed & FAIL2) {
			    send_message(ex_opt,ERROR,aq_emsg4,lrms,tol_rms_min[ltype],tol_rms_max[ltype]);
			}
			if (failed & FAIL3) {
			    send_message(ex_opt,ERROR,aq_emsg1,lsnr,tol_snr[ltype]);
			}
			if (failed & FAIL4) {
			    send_message(ex_opt,ERROR,aq_emsg5,lrms,tol_rms_min[ltype],tol_rms_max[ltype]);
			}
			if (failed & FAIL5) {
			    send_message(ex_opt,ERROR,aq_emsg1,rsnr,tol_snr[ltype]);
			}
			if (failed & FAIL6) {
			    send_message(ex_opt,ERROR,aq_emsg6,rrms,tol_rms_min[ltype],tol_rms_max[ltype]);
			}
			if (failed & FAIL7) {
			        send_message(ex_opt,ERROR,aq_emsg3,sep,tol_sep[ltype]);
			}
			retry = 0;
		    }
		    else {
		        send_message(0,VERBOSE,aq_vmsg7,retry);
		        i--;
		    }
		    total_retries++;
		}
	    }

	    if (retry > 1) {
		send_message(0,VERBOSE,aq_vmsg11,retry-1,total_retries);
	    }
    }

	close(audiofd);

	if (gen_file) {
	    fclose(deb_fp);
	}

	if (!errors) {
	    if (total_retries == 0) {
	        send_message(0,INFO,aq_imsg1);
	    }
	    else {
	        if (total_retries == 1) {
	            send_message(0,INFO,aq_imsg2);
	        }
	        else {
	            send_message(0,INFO,aq_imsg3,total_retries);
	        }
	    }
	}
	else {
	    send_message(ERSYS,ERROR,aq_emsg8,errors);
	}

	TRACE_OUT
	return(0);
}

/*
 * This function is called just before executing
 * some critical part of the code. The SIGINT
 * signal when/if received while executing this
 * part of the code will be temporarily blocked
 * and serviced at a later stage(in exit_critical()).
 */
enter_critical()
{
        int oldmask=0;
#       ifdef SVR4
        oldmask = sighold(SIGINT);
#       else
        oldmask = sigblock(sigmask(SIGINT));
#       endif
        return(oldmask);
}

/*
 * This function is called just after executing
 * some critical part of the code. The SIGINT
 * signal will be  unblocked and the old signal
 * mask will be restored, so that the interrupts
 * may be serviced as originally intended.
 */
exit_critical(omask)
int omask;
{
#       ifdef SVR4
        sigrelse(SIGINT);
#       else
        (void) sigsetmask(omask);
#       endif
}
