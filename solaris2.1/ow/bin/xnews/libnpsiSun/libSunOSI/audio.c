#ident "@(#)audio.c	1.14 91/07/07 LIBNPSISUN SMI"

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

/*
** Sun Audio hooks
**
** REMIND: still to do
**
**	- Add volume control
**	- Don't decode file header in this manner - do it like play does.
*/

#include <NeWS/PostScript.h>
#include <nucleus/time.h>

#include <sys/time.h>
#include <sys/types.h>
#include <sys/file.h>
#include <sys/fcntl.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <errno.h>
#include <poll.h>

#ifdef SYSV
#include <sys/kbio.h>
#include <sys/kbd.h>
#else
#include <sundev/kbio.h>
#include <sundev/kbd.h>
#endif
#include <memory.h>

#ifdef AUDIOHOME
#include <multimedia/libaudio.h>
#include <multimedia/audio_device.h>


#define AUDIO_DEVICE	"/dev/audio"
#define AUDIO_BUFSIZE	4		/* in pages */

static Audio_hdr *BellHdr;
static char *MapData, *BellData;
static int MapDataLen, BellDataLen;


/*
 * Load the specified audio file and make it the bell tone.
 *
 * If there is an error, don't mess up the previous state (i.e. the
 * 	previously loaded data).
 * If the file name is null, reset the bell to the default bell.
 */
int
osi_setbellfile(fname, noisy_error)
    char *fname;
    int noisy_error;
{
    Audio_hdr *tmp_hdr;
    int fd, err;
    char *tmp_buf;
    struct stat statbuf;
    int info_field_len;

    /*
     * First check for null file name to see if we are reseting
     * the bell to the default.
     */
    if (!fname) {
	if (MapData) {
	    munmap(MapData, MapDataLen);
	    MapData = (char *) NULL;
	    BellData = (char *) NULL;
	    MapDataLen = 0;
	    BellDataLen = 0;
	    pfree(BellHdr);
	    BellHdr = (Audio_hdr *) NULL;
	}
	return TRUE;
    }

    /*
     * OK, we are really going to try and set the bell to a specific
     * tone.  If there are any failures from now on, don't mess with
     * the current state, and return FALSE.
     */

    if ((fd = open(fname, O_RDONLY, 0)) < 0) {
	if (noisy_error)
	    osi_server_message(MESSAGE_WARNING, "setbellfile: Couldn't open audio file %s", fname);
	return FALSE;
    }

    if ((tmp_hdr = palloc(NO_POOL, sizeof(Audio_hdr))) == NULL) {
	if (noisy_error)
	    osi_server_message(MESSAGE_WARNING, "setbellfile: couldn't allocate memory");
	close(fd);
	return FALSE;
    }

    if (fstat(fd, &statbuf) < 0) {
	osi_server_message(MESSAGE_WARNING, "setbellfile: %m");
	close(fd);
	return FALSE;
    }

    tmp_buf = (char *) mmap((char *) 0, statbuf.st_size,
		PROT_READ, MAP_PRIVATE, fd, 0);
    if ((int) tmp_buf == -1) {
	osi_server_message(MESSAGE_WARNING, "setbellfile: %m");
	close(fd);
	return FALSE;
    }

    err = audio_decode_filehdr(tmp_buf, tmp_hdr, &info_field_len);

    if (err != AUDIO_SUCCESS) {
	if (noisy_error) {
	    osi_server_message(MESSAGE_WARNING, "setbellfile: operand, %s, is not a valid audio file.",
		fname);
	}
	pfree(tmp_hdr);
	munmap(tmp_buf, statbuf.st_size);
	close(fd);
	return FALSE;
    }

    /*
     * OK, we made it without any errors.  Update the state of the
     * globals.
     */
    if (MapData)
	munmap(MapData, MapDataLen);
    MapData = tmp_buf;
    BellData = tmp_buf + info_field_len;
    if (BellHdr)
	pfree(BellHdr);
    BellHdr = tmp_hdr;
    BellDataLen = tmp_hdr->data_size;
    MapDataLen = statbuf.st_size;

    (void) close(fd);
    return TRUE;
}


/*
 * audio_data indices
 */
#define FD		0
#define BYTESLEFT	1

static void
AudioBellCleanup(audio_data)
    int *audio_data;
{
    int fd;
    void RingAudioBell_Cont();

    fd = audio_data[FD];
    remove_selectable_outputfile(fd);
    close(fd);

    RemoveBlockAndWakeupHandlers(0, RingAudioBell_Cont, audio_data);
    audio_data[FD] = -1;
    audio_data[BYTESLEFT] = -1;
    return;
}


static void
RingAudioBell_Cont(audio_data, select_result, pReadmask)
    int *audio_data;
    unsigned long select_result;
    fd_set *pReadmask;
{
    int err;
    int eof;

    assert(audio_data && audio_data[FD] > 0);
    if (select_result <= 0)
	return;

    /*
     * There isn't enough information handed to us in the WakeupHandler
     * to directly determine whether or not we can actually write to
     * the audio device (namely, we didn't get handed the write mask.
     *
     * However, the audio device drains pretty fast, and odds are good
     * that we can write to it at this point, so we will go ahead and
     * try another write.  Worst case, this will just keep the pipeline
     * full.
     */

    if (audio_data[BYTESLEFT] > 0) {
	/* Try another write */
	err = write(audio_data[FD],
		(BellData + BellDataLen - audio_data[BYTESLEFT]),
		audio_data[BYTESLEFT]);

	if (err < 0) {
	    osi_server_message(MESSAGE_WARNING, "audio: write: %m");
	    AudioBellCleanup(audio_data);
	} else {
	    audio_data[BYTESLEFT] -= err;

	    if (audio_data[BYTESLEFT] <= 0) {
		/*
		 * Write an EOF on the audio device so that
		 * the eof counter will be updated when the device
		 * is done playing the data
		 */
		if (audio_play_eof(audio_data[FD]) != AUDIO_SUCCESS) {
		    osi_server_message(MESSAGE_WARNING, "audio: audio_play_eof: %m");
		    AudioBellCleanup(audio_data);
		}
	    }
	}
    } else {
	/*
	 * We have written an EOF on the device, so when it is really
	 * done playing the audio data, it will increment the eof
	 * counter in its status structure.  This will tell us that
	 * we can safely close the device file descriptor.  If we
	 * close it earlier, we end up stuck in a blocking close
	 * waiting for the audio data to play.
	 */
	if ((audio_get_play_eof(audio_data[FD], &eof) != AUDIO_SUCCESS) || eof){
	    AudioBellCleanup(audio_data);
	}
    }
}

/*
 * Ring the bell - audio style.
 *
 * REMIND: volume ignored
 */
static int
RingAudioBell(volume)
    int volume;
{
    static int audio_data[2] = { -1, -1} ;	/* fd, length */
    char *audio_dev;
    int err;

    audio_dev = AUDIO_DEVICE;

    if (audio_data[FD] < 0) {
	/*
	 * This open will fail if this machine doesn't have a
	 * audio device, OR if the audio device is currently
	 * being used by some other, more important task.
	 */
	if ((audio_data[FD] = open(audio_dev, O_WRONLY | O_NDELAY)) < 0) {
	    return FALSE;
	}

	/*
	 * Set up this fd for async handling
	 */
	make_async(audio_data[FD]);
	add_selectable_outputfile(audio_data[FD]);
	if (!RegisterBlockAndWakeupHandlers(0, RingAudioBell_Cont, audio_data)){
	    AudioBellCleanup(audio_data);
	    return FALSE;
	}
    } else {
	/*
	 * If we are in the middle of "playing" a bell, and somebody
	 * wants another one, flush the currently pending data.  This
	 * prevents the user from getting several minuts of pending bell
	 * noise sitting in the buffer.  Also reminds me of Max.
	 */
	audio_flush(audio_data[FD]);
    }

    /*
     * now get the configuration of the audio device, so that
     * we can compare it against the configuration that the audio
     * file requires.  If they don't match, try to configure the
     * device, and failing that, don't play the data.
     */
    if (audio_set_play_config(audio_data[FD], BellHdr) != AUDIO_SUCCESS) {
	osi_server_message(MESSAGE_WARNING, "RingAudioBell: %s is not an audio device", audio_dev);
	AudioBellCleanup(audio_data);
	return FALSE;
    }

    /* Now write audio data */
    audio_data[BYTESLEFT] = BellDataLen;
    err = write(audio_data[FD], BellData, BellDataLen);

    if (err < 0) {
	osi_server_message(MESSAGE_WARNING, "RingAudioBell: %m");
	AudioBellCleanup(audio_data);
	return FALSE;
    } else {
	audio_data[BYTESLEFT] -= err;

	if (audio_data[BYTESLEFT] <= 0) {
	    /*
	     * Write an EOF on the audio device so that
	     * the eof counter will be updated when the device
	     * is done playing the data
	     */
	    if (audio_play_eof(audio_data[FD]) != AUDIO_SUCCESS) {
		osi_server_message(MESSAGE_WARNING, "audio: audio_play_eof: %m");
		AudioBellCleanup(audio_data);
	    }
	}
    }

    return TRUE;
}

#endif


/**********************************************
 * Code to ring the standard Sun keyboard bell
 * in an asynchronous manner 
 *********************************************/

static int
sun_open_kbd()
{
    char *kb, *keyboard_name;
    int kbd_fd;

    kb = (char *) getenv("KEYBOARD");
    keyboard_name = kb ? kb : "/dev/kbd";

    if ((kbd_fd = open(keyboard_name, O_RDWR, 0)) == -1)
	osi_server_message(MESSAGE_WARNING, "open: kbd: %m");
    return(kbd_fd);
}



/*
 * Ring the default Sun keyboard bell.  This is used if we can't find
 * an Audio device, or if the user hasn't asked for any special sound.
 */
static void
RingStandardBell(volume, pitch, duration)
  int volume;		/* percentage of max [0-100] */
  int pitch;		/* Hz - ignored */
  int duration;		/* milliseconds */
{
    int command;
    int kbd;

    if (volume <= 0 || duration <= 0)
	return;

    kbd = sun_open_kbd();

    command = KBD_CMD_BELL;
    if (ioctl(kbd, KIOCCMD, &command)) {
	osi_server_message(MESSAGE_WARNING, "RingStandardBell: %m");
	command = KBD_CMD_NOBELL;
	ioctl(kbd, KIOCCMD, &command);
	close(kbd);
    }

    osi_msleep(duration);

    command = KBD_CMD_NOBELL;
    if (ioctl(kbd, KIOCCMD, &command))
	osi_server_message(MESSAGE_WARNING, "bellDone: %m");

    (void) close(kbd);
    return;
}


/***********************************************
 * The public interface to ringing the bell
 ***********************************************/
void
osi_bell(volume, pitch, duration)
  int volume;		/* percentage of max [0-100] */
  int pitch;		/* Hz */
  int duration;		/* milliseconds */
{
#ifdef AUDIOHOME
    if (!BellHdr || !RingAudioBell(volume)) {
	RingStandardBell(volume, pitch, duration);
    }
#else
    RingStandardBell(volume, pitch, duration);
#endif
    return;
}

osi_msleep(msecs)
    int msecs;    
{
    TimeStamp		now, wait, then;
    unsigned long	nfds;
    struct pollfd	readfds[1];

    if (msecs < 0)
	return;

    readfds[0].fd = 0;
    readfds[0].events = POLLIN;
    nfds = 0;

    now = GetCurrentTime();
    wait = NormalizeTimeStamp(0, msecs * 1000);
    then = AddTimeStamps(&now, &wait);

    while (CompareTimeStamps(&now, &then) == EARLIER) {
	wait = SubTimeStamps(&then, &now);
        msecs = TSTOMILLI(wait);
        if (poll(readfds, nfds, msecs) < 0) {
	    if (errno != EINTR)
	        osi_server_message(MESSAGE_WARNING, "osi_sleep: poll failed");
        }
	now = GetCurrentTime();
    }
}
