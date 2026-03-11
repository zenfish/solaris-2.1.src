/* Copyright (c) 1990 by Sun Microsystems, Inc. */
#ident	"@(#)undolist_c.cc	1.28	92/03/19 SMI"

#include <stdio.h>
#include <malloc.h>
#include <multimedia/AudioExtent.h>
#include <multimedia/AudioList.h>
#include <multimedia/AudioFile.h>
#include <multimedia/AudioDevice.h>
#include <multimedia/AudioPipe.h>
#include <multimedia/AudioBuffer.h>
#include <multimedia/AudioDetect.h>
#include <multimedia/AudioLib.h>
#include <multimedia/AudioDebug.h>
#include <multimedia/audio_hdr.h>

#include <multimedia/audio_encode.h>

#include "atool_i18n.h"

#include "undolist_c.h"
#include "Undolist.h"

// XXX - tmp - for converting G721 to u-law
#define CVTBUFSIZ	10240

// C wrappers for Undolist and AudioList manipulation routines
extern "C" {
	double audio_bytes_secs(Audio_hdr*, unsigned);
};

// Make these routines callable by the C-side AudioTool source
extern "C" {

// Initialize an audio undo list.
// Returns audio error code or AUDIO_SUCCESS.
int
list_init(
	Undolist*&	ulp)		// returned list object
{
	extern void Audio_Init();	// XXX - this should not be visible
	extern void audio_debug(int);	// XXX - temp

	Audio_Init();			// Init C++ runtime
	audio_debug(1);			// XXX - temp
	ulp = new Undolist;
	if (ulp == NULL)
		return (AUDIO_UNIXERROR);
	return (AUDIO_SUCCESS);
}

// Free an audio undo list.
void
list_destroy(
	Undolist*	ulp)		// list object
{
	delete ulp;
}


// given an audio object which contains G721 compressed data, replace
// with decoded data
int
list_g721_decode(
	Audio*		ap,
	Audio*&		outap)
{
	AudioBuffer*	ibuf, *obuf;
	AudioError	err;
	struct audio_g72x_state	g721_state;
	Double		pos = 0.0, opos = 0.0;
	size_t		len = CVTBUFSIZ;
	int		cnt = 0;
	AudioHdr	hdr;	// for new buffer/tmpfile
	Audio_hdr	ohdr;	// this is the C struct - for the g721 code
	unsigned char*	cp;	// ptr to output buffer

	// init the state ptr for conversion
	g721_init_state(&g721_state);

	// create tmp buffers

	// header to use to create tmp file & output buffer
	// XXX - kludge -- assumes one file type ...
	ohdr.sample_rate = hdr.sample_rate = 8000;
	ohdr.samples_per_unit = hdr.samples_per_unit = 1;
	ohdr.bytes_per_unit = hdr.bytes_per_unit = 1;
	ohdr.channels = hdr.channels = 1;
	ohdr.encoding = hdr.encoding = ULAW;

	// input buffer: enough for a change of CVTBUFSIZ bytes
	if (!(ibuf = new AudioBuffer()))
		return (AUDIO_UNIXERROR);
	if (err = ibuf->SetHeader(ap->GetHeader()))
		return (err);
	ibuf->SetSize(ibuf->GetHeader().Bytes_to_Time(CVTBUFSIZ));

	// output buf: big enough for the whole file ...
	if (!(obuf = new AudioBuffer()))
		return (AUDIO_UNIXERROR);
	if (err = obuf->SetHeader(hdr))
		return (err);
	// XXX - obuf->SetLength(obuf->GetHeader().Bytes_to_Time(CVTOUTBUFSIZ));
	// size is same (in time) as input Audio object

	obuf->SetSize(ap->GetLength());
	obuf->SetLength(ap->GetLength());

	// read a chunk from the file, copy to buffer, decode
	// in to output buffer, write to new file

	for (cnt = 0, cp = (unsigned char *) obuf->GetAddress();
	    ap->ReadData(ibuf->GetAddress(), len, pos) == AUDIO_SUCCESS;
	    cp += cnt) {
		err = g721_decode((unsigned char *)ibuf->GetAddress(), 
		    len, &ohdr, (void*)cp, &cnt, &g721_state);
		if (err != AUDIO_SUCCESS) {
			break;
		}
	}

	// get rid of tmp storage
	delete ibuf;

	outap = obuf;
	return (err);
}

// given an audio object which contains ULAW data, replace with G721
// encoded data
int
list_g721_encode(
	Audio*		ap,
	Audio*&		outap)
{
	AudioBuffer*	ibuf;
	AudioBuffer*	obuf;
	AudioError	err;
	struct audio_g72x_state	g721_state;
	Double		pos = 0.0, opos = 0.0;
	size_t		len = CVTBUFSIZ;
	int		cnt = 0;
	AudioHdr	hdr;	// for new buffer/tmpfile
	Audio_hdr	ihdr;	// C struct of the same for for g721 calls
	unsigned char*	cp;	// ptr to output buffer

	// init the state ptr for conversion
	g721_init_state(&g721_state);

	// create tmp buffers

	// header to use to create tmp file & output buffer
	// XXX - kludge -- assumes one file type ...
	hdr.sample_rate = 8000;
	hdr.samples_per_unit = 2;
	hdr.bytes_per_unit = 1;
	hdr.channels = 1;
	hdr.encoding = G721;

	// this is a copy of the header of the input object (as a C struct
	// to pass to the g721 code).
	ihdr.sample_rate = ap->GetHeader().sample_rate;
	ihdr.samples_per_unit = ap->GetHeader().samples_per_unit;
	ihdr.bytes_per_unit = ap->GetHeader().bytes_per_unit;
	ihdr.channels = ap->GetHeader().channels;
	ihdr.encoding = ap->GetHeader().encoding;

	// input buffer: enough for a change of CVTBUFSIZ bytes
	if (!(ibuf = new AudioBuffer()))
		return (AUDIO_UNIXERROR);
	if (err = ibuf->SetHeader(ap->GetHeader()))
		return (err);
	ibuf->SetSize(ibuf->GetHeader().Bytes_to_Time(CVTBUFSIZ));

	// output buf: big enough for the whole file ...
	if (!(obuf = new AudioBuffer()))
		return (AUDIO_UNIXERROR);
	if (err = obuf->SetHeader(hdr))
		return (err);
	// size is same (in time) as input Audio object
	obuf->SetSize(ap->GetLength());
	obuf->SetLength(ap->GetLength());

	// read a chunk from the file, copy to buffer, decode
	// in to output buffer, write to new file

	for (cnt = 0, cp = (unsigned char *) obuf->GetAddress();
	    ap->ReadData(ibuf->GetAddress(), len, pos) == AUDIO_SUCCESS;
	    cp += cnt) {
		err = g721_encode((void *)ibuf->GetAddress(), 
		    len, &ihdr, cp, &cnt, &g721_state);
		if (err != AUDIO_SUCCESS) {
			break;
		}
	}

	// get rid of tmp storage
	delete ibuf;

	outap = obuf;
	return (err);
}


// Clear the current list, open input file readonly,
// set it up as the first list entry.
// Returns audio error code or AUDIO_SUCCESS.
int
list_newfile(
	Undolist*	ulp,		// list object
	char*		name)		// input filename
{
	Audio*		ap, *cvtbuf;
	AudioError	err;
	AudioList*	lp;

	err = Audio_OpenInputFile(name, ap);
	if (err)
		return (err);

	// if G721, decode in to new buffer ...
	if ((ap->GetHeader().encoding == G721) &&
	    ((err = list_g721_decode(ap, cvtbuf)) == AUDIO_SUCCESS)) {
		// get rid of old object, create new one ... 
		delete ap;
		if (!(lp = new AudioList)) {
			delete cvtbuf;
			return (AUDIO_UNIXERROR);
		}
		lp->Insert(cvtbuf);
		ap = lp;
	}

	if (err) {
		delete ap;
		return (err);
	}

	ulp->clearlist();		// clear current list
	ulp->addentry(ap);		// set file as current entry
	return (AUDIO_SUCCESS);
}

// Convert a libaudio Audio_hdr struct to an AudioHdr class object
AudioError
audio_importhdr(
	Audio_hdr*	ihdr,		// input header
	AudioHdr&	hdr)		// output header to set up
{
	// Set up AudioHdr from old libaudio header
	hdr.sample_rate = ihdr->sample_rate;
	hdr.samples_per_unit = ihdr->samples_per_unit;
	hdr.bytes_per_unit = ihdr->bytes_per_unit;
	hdr.channels = ihdr->channels;
	hdr.encoding = (AudioEncoding) ihdr->encoding;

	return (hdr.Validate());
}


// Open input file readonly.
// Returns audio error code or AUDIO_SUCCESS.
int
audio_openfile(
       char*		name,	// input filename
       Audio*&		ap)	// returned audio object
{
	AudioError	err;

	err = Audio_OpenInputFile(name, ap);
	if (!err)
		ap->Reference();
	return (err);
}


// Reference a given audio object.
void
audio_reference(
	Audio*		ap)	// audio object to dereference
{
	ap->Reference();
}


// Dereference a given audio object.
// The value of the given pointer may become invalid when this routine returns.
void
audio_dereference(
	  Audio*		ap)	// audio object to dereference
{
	ap->Dereference();
}


// Return the current Audio* in the list, or NULL if list is empty.
Audio*
list_getaudio(
      Undolist*	ulp)		// list object
{
	Audio*		ap;

	ap = ulp->currentaudio();
	if (ap != NULL)
		ap->Reference();
	return (ap);
}

// Return the length, in time, of the current list entry.
double
list_getlength(
       Undolist*	ulp)		// list object
{
	Audio*		ap;

	ap = ulp->currentaudio();
	if (ap == NULL)
		return (0.);
	return (ap->GetLength());
}

// Return the length, in time, of the current list entry.
double
audio_getlength(
		Audio*		ap)	// audio object
{
	if (ap == NULL)
		return (0.);
	return (ap->GetLength());
}

// fill in an audio file hdr struct for the given audio object.
int
audio_getfilehdr(
	 Audio*		ap,
	 Audio_hdr*	ohdr)
{
	static AudioHdr	hdr;	// local copy of header
	AudioError	err;

	if (ap == NULL || ohdr == NULL)
		return (AUDIO_ERR_BADARG);

	hdr = ap->GetHeader();

	if (Undefined(ap->GetLength()))
		return(AUDIO_ERR_BADARG);

	ohdr->data_size =(u_int)ap->GetHeader().Time_to_Bytes(ap->GetLength());
	ohdr->sample_rate = hdr.sample_rate;
	ohdr->samples_per_unit = hdr.samples_per_unit;
	ohdr->bytes_per_unit = hdr.bytes_per_unit;
	ohdr->channels = hdr.channels;
	ohdr->encoding = hdr.encoding;

	return(AUDIO_SUCCESS);
}

// fill in an audio file hdr struct for the given audio object.
int
list_getfilehdr(
	Undolist*	ulp,
	double		frompos,
	double		topos,
	Audio_hdr*	ohdr)
{
	Audio*		ap;
	static AudioHdr	hdr;	// local copy of header
	AudioError	err;
	AudioExtent	*asel;

	// XXX - Set up the libaudio hdr
	ap = ulp->currentaudio();
	if (ap == NULL || ohdr == NULL)
		return (AUDIO_ERR_BADARG);

	if (Undefined(frompos) || Undefined(topos))
		return(AUDIO_ERR_BADARG);

	asel = new AudioExtent(ap, frompos, topos);
	if (!asel)
		return (AUDIO_UNIXERROR);

	// XXX - header should be set to type we're sending...
	err = audio_getfilehdr(asel, ohdr);

	delete asel;

	return (err);
}

// create a temp AudioBuffer so we can get the actual bits of a particular
// chunk of audio and stuff it in a char *buffer.
// this is actually pretty lame. since we need to keep track of everything
// in bytes, we need to use an AudioBuffer object. so we convert the bytes
// to time values, create a (sub) AudioExtent from the AudioExtent that's
// passed in, create and AudioBuffer and copy from the AudioExtent to
// the AudioBuffer, then do a ReadData to get it into our char *buffer,
// then delete the (sub) AudioExtent and AudioBuffer. not pretty ...
// the other option is to just hold on to the AudioBuffer 'till we're
// done. the only problem there is that we may have a huge chunk to
// xfer. so while this may be a bit CPU intensive, it's relatively
// memory efficient....

int
audio_getbuffer(
	Audio*		ap,
	unsigned char*	buf,
	unsigned int	pos,
	unsigned int	*blen)
{
	AudioError	err;
	AudioBuffer*	tmpbuf;
	AudioExtent*	aext;
	Double		len;	// length in sec's
	Double		start;	// where to start reading, in sec's
	unsigned int	newblen;

	if (ap == NULL || buf == NULL)
		return (AUDIO_ERR_BADARG);

	// XXX - should make sure len & start are valid ...
	len = ap->GetHeader().Bytes_to_Time(*blen);
	start = ap->GetHeader().Bytes_to_Time(pos);

	aext = new AudioExtent(ap, start, start+len);
	if (!aext) {
		return (AUDIO_UNIXERROR);
	}

	tmpbuf = new AudioBuffer(len, "tmp buffer");
	if (!tmpbuf) {
		return (AUDIO_UNIXERROR);
	}

	tmpbuf->SetHeader(aext->GetHeader());

	err = AudioCopy(aext, tmpbuf); // copy to the audio buffer

	// read the AudioBuffer into the char *buffer.
	newblen = *blen;
	start = 0.0;		// always copying from start to end  
	if (!err)
		err = tmpbuf->ReadData(buf, newblen, start);

	*blen = newblen;
	delete tmpbuf;
	delete aext;

	return(err);
}

// create an AudioBuffer big enough to hold blen bytes of audio
// data using the header info from fhdr.

AudioBuffer *
audio_createbuffer(
	Audio_hdr*	fhdr,
	unsigned int	blen)
{
	AudioError	err;
	AudioHdr	hdr;
	AudioBuffer*	abuf;
	double		len;	// length in sec's

	if (fhdr == NULL || blen == NULL)
		return (NULL);

	// XXX - should make sure len is valid ...
	// len = audio_bytes_to_secs(fhdr, blen);

	// convert from old style hdr
	hdr.sample_rate = fhdr->sample_rate;
	hdr.samples_per_unit = fhdr->samples_per_unit;
	hdr.bytes_per_unit = fhdr->bytes_per_unit;
	hdr.channels = fhdr->channels;
	hdr.encoding = (AudioEncoding) fhdr->encoding;

	if (hdr.Validate() != AUDIO_SUCCESS) {
		return(NULL);
	}

	len = hdr.Bytes_to_Time(blen);

	abuf = new AudioBuffer(len, "tmp buffer");
	if (!abuf) {
		return (NULL);
	}

	abuf->SetHeader(hdr);
	abuf->Reference();

	return(abuf);
}

// write the data in buf to the AudioBuffer abuf.
// adjust the length, blen, apropriately.

int audio_putbuffer(
	AudioBuffer*		abuf,		// AudioBuffer to write to
	unsigned char*		buf,     	// buf to copy from
	unsigned long*		blen,		// length in bytes
	unsigned long*		pos)		// position in bytes
{
	size_t		wlen;			// write length
	AudioError	err;
	Double		start;

	if (abuf == NULL || buf == NULL) {
		return (AUDIO_ERR_BADARG);
	}

	wlen = (size_t) *blen;
	start = abuf->GetHeader().Bytes_to_Time(*pos);

	err = abuf->WriteData(buf, wlen, start);

	*blen = wlen;		// number actually written
	*pos += wlen;		// new start pos in bytes

	return (err);
}

// return an audio buffer which is a copy of the extent starting at "pos"
// of "blen" bytes. if a buffer is passed in, use it....
AudioBuffer *
list_getrange(
	Undolist*	ulp,
	double		pos,
	int		blen,
	AudioBuffer*	abuf)
{
	Audio*		ap;
	AudioError	err;
	AudioExtent*	aext;
	Double		len;	// length in sec's
	Double		start;	// where to start reading, in sec's

	ap = ulp->currentaudio();
	if (ap == NULL)
		return (NULL);

	len = ap->GetHeader().Bytes_to_Time(blen);
	// start = center - (double) (len / (double)2.0);
	start = pos;
	if (start < 0.0)
		start = 0.0;

	aext = new AudioExtent(ap, start, start + len);
	if (!aext) {
		return (NULL);
	}

	// alloc new buffer if this one isn't big enough
	if (abuf && ((int)abuf->GetByteCount() < blen)) {
		abuf->Dereference();
		abuf = NULL;
	}

	if (!abuf) {
		abuf = new AudioBuffer(len, "range buffer");

		// if we get this far and there's no abuf, we're hosed
		if (!abuf) {
			delete aext;
			return (NULL);
		}

		err = abuf->SetHeader(ap->GetHeader(0.0));
		if (!err)
			abuf->Reference();
	}

	if (!err) {
		err = AudioCopy(aext, abuf);
	}

	if (err) {
		abuf->Dereference();
		abuf = NULL;
	}

	delete aext;

	return abuf;
}

unsigned char *
audio_getbufaddr(
	AudioBuffer*		abuf) // better be a buffer
{
	if (!abuf)
		return (NULL);

	return (unsigned char *)abuf->GetAddress();
}

// Returns TRUE if there is an edit left to undo; else returns FALSE.

int
list_canundo(
	Undolist*	ulp)		// list object
{
	return ((int)ulp->canundo());
}

// Returns TRUE if there is an edit left to redo; else returns FALSE.
int
list_canredo(
	Undolist*	ulp)		// list object
{
	return ((int)ulp->canredo());
}

// Undo the previous edit operation.
// Returns TRUE if no-op or at end of Undo list; else returns FALSE.
int
list_undo(
	Undolist*	ulp)		// list object
{
	return ((int)ulp->undo());
}

// Undo all edit operations.
// Returns TRUE if no-op; else returns FALSE.
int
list_undoall(
	Undolist*	ulp)		// list object
{
	return ((int)ulp->undoall());
}

// Redo the previous edit operation.
// Returns TRUE if no-op; else returns FALSE.
int
list_redo(
	Undolist*	ulp)		// list object
{
	return ((int)ulp->redo());
}

// Redo all edit operations.
// Returns TRUE if no-op; else returns FALSE.
int
list_redoall(
	Undolist*	ulp)		// list object
{
	return ((int)ulp->redoall());
}

// Adjust a selection point to the nearest zero-crossing.
// Takes a time, in seconds, of the target point.
// Returns the time, in seconds, of the adjysted target point.
// Calculations are done relative to the current list entry.
// Times within milliseconds of the start (or end) of file are set
// to the start (or end) of the file.
double
list_adjustpt(
	double		pos)	// time, in seconds of target position
{
	// XXX - implement!
	return (pos);
}

// Insert audio data into a list.
// Returns audio error code or AUDIO_SUCCESS.
int
list_insert(
	Undolist*	ulp,		// list object
	Audio*		ap,		// audio list to insert
	double		pos)		// time, in seconds, at which to insert
{
	Audio*		old;
	AudioList*	lp;
	AudioError	err;

	old = ulp->currentaudio();
	if (old == NULL) {
		ulp->addentry(ap);	// this is the first entry
	} else {
		// Duplicate list by making a new list pointing to the old one
		lp = new AudioList;
		if (lp == NULL)
			return (AUDIO_UNIXERROR);
		if ((err = lp->Insert(old)) || (err = lp->Insert(ap, pos))) {
			delete lp;
			return (err);
		}
		// XXX - update cached detection array
		ulp->addentry(lp);
	}
	return (AUDIO_SUCCESS);
}

// Remove a section of audio data from a list.
// Returns audio error code or AUDIO_SUCCESS.
int
list_remove(
	Undolist*	ulp,		// list object
	double		frompos,	// start time of section to cut
	double		topos)		// end time of section to cut
{
	Audio*		old;
	AudioList*	lp;
	Double		oldlen;
	AudioExtent*	start;
	AudioExtent*	end;
	AudioError	err;

	old = ulp->currentaudio();
	if (old == NULL)
		return (AUDIO_ERR_NOEFFECT);

	oldlen = old->GetLength();
	if (Undefined(oldlen))
		return (AUDIO_ERR_BADARG); // indeterminate list length?!

	// Remove data by referencing only what's left
	lp = new AudioList;
	if (lp == NULL)
		return (AUDIO_UNIXERROR);

	// If not cutting start of file, insert beginning extent
	if (frompos > 0.) {
		start = new AudioExtent(old, 0., frompos);
		if (start == NULL)
			return (AUDIO_UNIXERROR);
		err = lp->Insert(start);
		if (err) {
			delete start;
			delete lp;
			return (err);
		}
	}

	// If not cutting end of file, insert end extent
	if (!Undefined(topos) && (topos < oldlen)) {
		end = new AudioExtent(old, topos, AUDIO_UNKNOWN_TIME);
		if (end == NULL)
			return (AUDIO_UNIXERROR);
		err = lp->Append(end);
		if (err) {
			delete end;
			delete lp;
			return (err);
		}
	}
	// XXX - update cached detection array
	ulp->addentry(lp);
	return (AUDIO_SUCCESS);
}

// Get the sound characterization for the current list entry.
// Returns audio error code or AUDIO_SUCCESS.
int
list_getdetect(
	Undolist*	ulp,		// list object
	AudioDetectPts*& vptr)		// address of array pointer
{
	vptr = ulp->currentdetect();

	// If no detection array, calculate one
	if (vptr == NULL) {
		AudioDetect*	state;
		Audio*		ap;
		AudioError	err;

		ap = ulp->currentaudio();
		if (ap == NULL)
			return (AUDIO_ERR_NOEFFECT);
		state = ulp->detectstate();
		err = state->Analyze(vptr, ap);
		if (!err)
			ulp->setcurrentdetect(vptr);
		return (err);
	}
	return (AUDIO_SUCCESS);
}

// Get a configuration parameter for the audio detection code.
// [See AudioDetect::GetParam() for 'type' and 'valp' description.]
// Returns the value.
double
list_getdetectconfig(
	Undolist*		ulp,		// list object
	AudioDetectConfig	type)		// type flag
{
	AudioDetect*	dp;
	Double		val;

	dp = ulp->detectstate();
	(void) dp->GetParam(type, val);
	return ((double)val);
}

// Configure the audio detection code.
// [See AudioDetect::SetParam() for 'type' and 'valp' description.]
// Returns audio error code or AUDIO_SUCCESS.
int
list_configdetect(
	Undolist*		ulp,		// list object
	AudioDetectConfig	type,		// type flag
	double			valp)		// value
{
	AudioDetect*	dp;
	AudioError	err;

	dp = ulp->detectstate();
	err = dp->SetParam(type, valp);
	if (!err) {
		// Clear cached detection arrays
		ulp->cleardetect();
	}

	return (AUDIO_SUCCESS);
}

// Remove silent ends, if any, from the current list entry.
// Returns audio error code or AUDIO_SUCCESS.
// Returns AUDIO_ERR_NOEFFECT if there was no silence to trim.
int
list_trimends(
	Undolist*	ulp)		// list object
{
	Audio*		old;
	AudioList*	lp;
	Double		oldlen;
	AudioExtent*	save;
	AudioDetectPts*	vptr;
	Double		start;
	Double		end;
	AudioError	err;

	old = ulp->currentaudio();
	if (old == NULL)
		return (AUDIO_ERR_NOEFFECT);

	oldlen = old->GetLength();
	if (Undefined(oldlen))
		return (AUDIO_ERR_BADARG); // indeterminate list length?!

	err = list_getdetect(ulp, vptr);
	if (err != AUDIO_SUCCESS)
		return (err);

	// Calculate the new start and end times
	if (vptr[0].type == DETECT_SILENCE) {
		start = vptr[1].pos;
	} else {
		start = 0.0;
	}
	if (vptr[0].type == DETECT_EOF) {
		end = vptr[0].pos;
	} else {
		// Skip to end of list
		while (vptr[1].type != DETECT_EOF)
			vptr++;
		if (vptr[0].type == DETECT_SILENCE) {
			end = vptr[0].pos;
		} else {
			end = vptr[1].pos;
		}
	}
	// If no change, don't make a new undolist entry
	if ((start == 0.0) && (end >= oldlen))
		return (AUDIO_ERR_NOEFFECT);

	// Remove data by referencing only what's wanted
	lp = new AudioList;
	if (lp == NULL)
		return (AUDIO_UNIXERROR);

	// Insert new extent
	save = new AudioExtent(old, start, end);
	if (save == NULL)
		return (AUDIO_UNIXERROR);
	err = lp->Insert(save);
	if (err) {
		delete save;
		delete lp;
		return (err);
	}

	// XXX - update cached detection array
	ulp->addentry(lp);
	return (AUDIO_SUCCESS);
}

// Remove all silent segments, if any, from the current list entry.
// Returns audio error code or AUDIO_SUCCESS.
// Returns AUDIO_ERR_NOEFFECT if there was no silence to trim.
int list_trimsilence(
	Undolist*	ulp)		// list object
{
	Audio*		old;
	AudioList*	lp;
	Double		oldlen;
	AudioDetect*	dp;
	Double		halfsilence;
	Double		start;
	Double		end;
	AudioExtent*	save;
	AudioDetectPts*	vptr;
	AudioError	err;

	old = ulp->currentaudio();
	if (old == NULL)
		return (AUDIO_ERR_NOEFFECT);

	oldlen = old->GetLength();
	if (Undefined(oldlen))
		return (AUDIO_ERR_BADARG); // indeterminate list length?!

	err = list_getdetect(ulp, vptr);
	if (err != AUDIO_SUCCESS)
		return (err);

	// Calculate half of the silence detection minimum silence
	dp = ulp->detectstate();
	(void) dp->GetParam(DETECT_MINIMUM_SILENCE, halfsilence);
	halfsilence = halfsilence / 2.;

	// Remove data by referencing only what's wanted
	lp = new AudioList;
	if (lp == NULL)
		return (AUDIO_UNIXERROR);

	// Loop through all segments, inserting sound
	while (vptr->type != DETECT_EOF) {
		if (vptr->type == DETECT_SOUND) {
			start = vptr->pos - halfsilence;
			if (start < 0.)
				start = 0.;
			end = vptr[1].pos + halfsilence;
			if (end > oldlen)
				end = oldlen;
			save = new AudioExtent(old, start, end);
			if (save == NULL) {
				delete lp;
				return (AUDIO_UNIXERROR);
			}
			err = lp->Append(save);
			if (err) {
				delete save;
				delete lp;
				return (err);
			}
		}
		vptr++;
	}

	// If no change, throw away this new list
	if (oldlen == lp->GetLength()) {
		delete lp;
		return (AUDIO_ERR_NOEFFECT);
	}

	// XXX - update cached detection array
	ulp->addentry(lp);
	return (AUDIO_SUCCESS);
}


// Remove a all but a specified section of audio data from a list.
// Returns audio error code or AUDIO_SUCCESS.
int
list_prune(
	Undolist*	ulp,		// list object
	double		frompos,	// start time of section to leave
	double		topos)		// end time of section to leave
{
	Audio*		old;
	AudioList*	lp;
	Double		oldlen;
	AudioExtent*	save;
	AudioError	err;

	old = ulp->currentaudio();
	if (old == NULL)
		return (AUDIO_ERR_NOEFFECT);

	oldlen = old->GetLength();
	if (Undefined(oldlen))
		return (AUDIO_ERR_BADARG); // indeterminate list length?!

	// Remove data by referencing only what's wanted
	lp = new AudioList;
	if (lp == NULL)
		return (AUDIO_UNIXERROR);

	// If not cutting start of file, insert beginning extent
	save = new AudioExtent(old, frompos, topos);
	if (save == NULL)
		return (AUDIO_UNIXERROR);
	err = lp->Insert(save);
	if (err) {
		delete save;
		delete lp;
		return (err);
	}

	// XXX - update cached detection array
	ulp->addentry(lp);
	return (AUDIO_SUCCESS);
}

// Combined cut/paste operation.
// Replace a region of audio data from a list.
// Returns audio error code or AUDIO_SUCCESS.
int
list_replace(
	Undolist*	ulp,		// list object
	double		frompos,	// start time of section to cut
	double		topos,		// end time of section to cut
	Audio*		ap)		// audio list to insert
{
	Audio*		old, *cvtbuf;
	AudioList*	lp;
	Double		oldlen;
	AudioExtent*	start;
	AudioExtent*	end;
	AudioError	err;

	old = ulp->currentaudio();
	if (old != NULL) {
		oldlen = old->GetLength();
		if (Undefined(oldlen)) {
			// indeterminate list length?!
			return (AUDIO_ERR_BADARG);
		}
	} else {
		// If nothing in list, make sure there's no attempt to cut data
		if ((frompos > 0.) || (topos > 0.))
			return (AUDIO_ERR_BADARG);
		oldlen = 0.;
		old = new AudioList;
		ulp->addentry(old);
	}

	// Remove data by referencing only what's left
	lp = new AudioList;
	if (lp == NULL)
		return (AUDIO_UNIXERROR);

	// If not cutting start of file, insert beginning extent
	if (frompos > 0.) {
		start = new AudioExtent(old, 0., frompos);
		if (start == NULL)
			return (AUDIO_UNIXERROR);
		err = lp->Insert(start);
		if (err) {
			delete start;
			delete lp;
			return (err);
		}
	}

	// Insert new region, if specified
	if (ap != NULL) {
		// check if G721 compressed & decompress
		if ((ap->GetHeader().encoding == G721) &&
		    ((err = list_g721_decode(ap, cvtbuf)) == AUDIO_SUCCESS)) {
			// don't deref the orig buf, caller will do that ...
			ap = cvtbuf;
		}
		if (!err)
			err = lp->Append(ap);
		if (err) {
			delete lp;
			return (err);
		}
	}

	// If not cutting end of file, insert end extent
	if (!Undefined(topos) && (topos < oldlen)) {
		end = new AudioExtent(old, topos, AUDIO_UNKNOWN_TIME);
		if (end == NULL)
			return (AUDIO_UNIXERROR);
		err = lp->Append(end);
		if (err) {
			delete end;
			delete lp;
			return (err);
		}
	}
	// XXX - update cached detection array
	ulp->addentry(lp);
	return (AUDIO_SUCCESS);
}

// Copy a region of the current list entry.
// Returns audio error code or AUDIO_SUCCESS.
int
list_copy(
	Undolist*	ulp,		// list object
	double		frompos,	// start time of section to copy
	double		topos,		// end time of section to copy
	Audio*&		cp)		// returned pointer to audio data
{
	Audio*		obj;
	Audio*		newa;
	AudioError	err;

	obj = ulp->currentaudio();
	if (obj == NULL)
		return (AUDIO_ERR_NOEFFECT);

	// XXX - should reduce to target elements?
	newa = new AudioExtent(obj, frompos, topos);
	if (newa == NULL)
		return (AUDIO_UNIXERROR);
	newa->Reference();
	cp = newa;
	return (AUDIO_SUCCESS);
}

// Write the current list entry to the named file.
// The file is overwritten.  If this is not necessarily desired,
// you must deal with this first (ie, stat the file, put up an alert, etc)
// Returns audio error code or AUDIO_SUCCESS.
int
list_writefile(
	Undolist*	ulp,		// list object
	char*		name,		// output filename
	Audio_hdr*	ohdr)		// output file header
{
	Audio*		input;
	Audio*		output;
	AudioHdr	hdr;
	int		wstat;

	input = ulp->currentaudio();
	if (input == NULL)
		return (AUDIO_ERR_NOEFFECT);

	// check if writing compressed. if so, convert to G721, then
	// write.
	// XXX - input is always assumed to be ULAW because that's
	// all audiotool supports. however, this could change in the future.
	if (ohdr->encoding == AUDIO_ENCODING_G721) {
		if (list_g721_encode(input, output) != AUDIO_SUCCESS) {
			fprintf(stderr, DGET("atool_labels", 
				"Warning: can't compress %s, storing ulaw\n"),
				name);
			output = input;
		}
	} else {
		output = input;
	}

	// ref before, de-ref after so tmp buf is deleted after write....
	output->Reference();

	// XXX - convert old libaudio header
	(void) audio_importhdr(ohdr, hdr);
	wstat = (int)Audio_WriteOutputFile(name, hdr, output);
	output->Dereference();
		
	return (wstat);
}

// Start a 'play' operation for the current list entry.
// This routine queues data to the output device until it blocks.
// The list_async() routine must be called when SIGPOLL is caught
// to keep the device queues full.
// Velocity < 0 means:  play in reverse.
// Returns audio error code or AUDIO_SUCCESS.
int
list_playstart(
	Undolist*	ulp,		// list object
	char*		devname,	// output device name
	double		leftpos,	// left end of region
	double		rightpos,	// right end of region
	double		startpos,	// starting time
	double		velocity)	// play speed (1. is real-time)
{
	PlayRecord*	prp;
	Audio*		ap;
	AudioError	err;

	ap = ulp->currentaudio();
	if (ap == NULL)
		return (AUDIO_ERR_NOEFFECT);

	// Get player object and set up for output
	prp = ulp->getplayrec();

	err = prp->play_init(devname, ap, leftpos, rightpos, startpos,
			     velocity);

	// Kick start
	if (!err)
		err = prp->async();	// XXX - do what if error?
	return (err);
}


// Flush 'play' and 'record' queues..
// Returns audio error code or AUDIO_SUCCESS.
int
list_flush(
	Undolist*	ulp)		// list object
{
	PlayRecord*	prp;

	// Get player object and stop it
	prp = ulp->getplayrec();
	return (prp->flush());
}


// Return TRUE if output to the device has drained.
int
list_eof(
	Undolist*	ulp)		// list object
{
	PlayRecord*	prp;

	// Get player object
	prp = ulp->getplayrec();
	return ((int)prp->eof());
}


// Stop 'play' and 'record' operation.
// Returns audio error code or AUDIO_SUCCESS.
int
list_stop(
	Undolist*	ulp)		// list object
{
	PlayRecord*	prp;

	// Get player object and stop it
	prp = ulp->getplayrec();
	return (prp->stop());
}


// Continue 'play' and 'record' operations.
// Call this routine every time SIGPOLL is caught.
// Returns audio error code or AUDIO_SUCCESS.
int
list_async(
	Undolist*	ulp)		// list object
{
	PlayRecord*	prp;

	// Get player object and kick it
	prp = ulp->getplayrec();
	return (prp->async());
}


// Reset operating parameters for a play in-progress.
// Returns audio error code or AUDIO_SUCCESS.
int
list_playreset(
	Undolist*	ulp,		// list object
	double		frompos,	// new position [or AUDIO_UNKNOWN_TIME]
	double		velocity,	// new play speed
	int		forward)	// TRUE: play forward, FALSE: reverse
{
	return (AUDIO_SUCCESS);
}


// Return current data position for a play in-progress.
// This refers to the position of the data being played, rather than
// the position of the input file currently being queued.
double
list_playposition(
	Undolist*	ulp)		// list object
{
	PlayRecord*	prp;

	// Get player object and stop it
	prp = ulp->getplayrec();
	return (prp->play_position());
}


// Return current audio level for a play in-progress.
AudioLevel
list_playlevel(
	Undolist*	ulp)		// list object
{
	AudioLevel	level;
	PlayRecord*	prp;
	double		pos;

	// Get player object and current play position
	prp = ulp->getplayrec();
	pos = prp->play_position();

	return (level);
}


// Start a 'record' operation for the current list entry.
// The list_async() routine must be called when SIGPOLL is caught
// to keep the device queues empty.
// Returns audio error code or AUDIO_SUCCESS.
int
list_recordstart(
	Undolist*	ulp,		// list object
	char*		devname,	// input device name
	char*		tmpdir,		// temporary file directory (or NULL)
	Audio_hdr*	ohdr,		// output file header
	double		frompos,	// start time of region to cut
	double		topos)		// end time of region to cut
{
	PlayRecord*	prp;
	AudioFile*	ap;
	AudioHdr	hdr;
	AudioError	err;

	// XXX - convert old libaudio header
	if (err = audio_importhdr(ohdr, hdr))
		return (err);

	// Set temporary file directory before creating new file
	if (tmpdir != NULL) {
		err = AudioFile::SetTempPath(tmpdir);
		if (err != AUDIO_SUCCESS)
			return (err);
	}

	// Create new file
	ap = new AudioFile;
	if (ap == NULL)
		return (AUDIO_UNIXERROR);
	ap->Reference();

	// Get player object and set up for input
	prp = ulp->getplayrec();

	// Open output file, cut the marked region, insert this new file,
	// and set up the record device
	if ((err = ap->SetHeader(hdr)) || (err = ap->Create()) ||
	    (err = list_replace(ulp, frompos, topos, ap)) ||
	    (err = prp->record_init(devname, ap, 0., AUDIO_UNKNOWN_TIME))) {
		ap->Dereference();
		return (err);
	}

	// When the list entry is released, the temp file goes away
	ap->Dereference();

	// Kick start
	err = prp->async(); // XXX - do what if error?
	return (err);
}


// Return current data position for a record in-progress.
// This corresponds to the position in the current list, not
// the amount of data actually converted.
double
list_recordposition(
	Undolist*	ulp)		// list object
{
	PlayRecord*	prp;

	// Get player object and stop it
	prp = ulp->getplayrec();
	return (prp->record_position());
}

// Return current data position for a record in-progress.
// This corresponds to the amount of data actually converted.
double
list_recordbufposition(
	Undolist*	ulp)		// list object
{
	PlayRecord*	prp;

	// Get player object and stop it
	prp = ulp->getplayrec();
	return (prp->record_bufposition());
}


// Return current audio level for a record in-progress.
AudioLevel
list_recordlevel(
	Undolist*	ulp)		// list object
{
	AudioLevel	level;
	return (level);
}


// Initialize for a 'scrub' operation for the current list entry.
// Call list_scrub() to actually perform the scrubbing.
// Returns audio error code or AUDIO_SUCCESS.
int
list_scrubstart(
	Undolist*	ulp,		// list object
	char*		devname)	// output device name
{
	return (AUDIO_SUCCESS);
}


// Perform a 'scrub' operation for the current list entry.
// 'Otime' is the desired output time;  that is, the data
// between the given positions will be played in 'otime' seconds.
// Returns audio error code or AUDIO_SUCCESS.
int
list_scrub(
	Undolist*	ulp,		// list object
	double		frompos,	// start time
	double		topos,		// end time (could be backwards)
	double		otime)		// output time
{
	return (AUDIO_SUCCESS);
}


// Return an error message string
char*
audio_errmsg(
	int		e)		// error code
{
	return (((AudioError)e).msg());
}


// write an extent of the current list over a pipe 
int
list_write_pipe(
	Undolist*	ulp,		// list object
	int		fd,
	double		from,
	double		to)
{
	Audio*		ap;
	AudioExtent*	ext;
	AudioPipe*	apipe;
	AudioError	err;

	ap = ulp->currentaudio();
	if (ap == NULL)
		return (AUDIO_ERR_NOEFFECT);
	ext = new AudioExtent(ap, from, to);

	// XXX - this should call audio_write_pipe

	apipe = new AudioPipe(fd, WriteOnly, "audio write pipe");

	// set the length to the size of the extent we're writing
	apipe->SetLength(to - from);
	err = apipe->SetHeader(ap->GetHeader(0.)); // set the header
	if (!err)
		err = apipe->Create(); // writes the header 
	if (!err)
		err = AudioCopy(ext, apipe); // shove it down the pipe
	delete apipe;
	delete ext;
	return (err);
}

// write the given audio object over a pipe
int
audio_write_pipe(
	Audio*		ap,	// list object
	int		fd)
{
	AudioPipe*	apipe;
	AudioError	err;

	if (ap == NULL)
		return (AUDIO_ERR_NOEFFECT);
	apipe = new AudioPipe(fd, WriteOnly, "audio write pipe");

	// set the length to the size of the extent we're writing
	apipe->SetLength(ap->GetLength());
	err = apipe->SetHeader(ap->GetHeader(0.)); // set the header
	if (!err)
		err = apipe->Create(); // writes the header 
	if (!err)
		err = AudioCopy(ap, apipe);	// shove it down the pipe
	delete apipe;
	return (err);
}

// read from a pipe and return an audio buffer
int
list_read_pipe(
	Undolist*	ulp,		// list object
	int		fd,
	Audio*&		dp)
{
	Audio*		ap;
	AudioPipe*	apipe;
	AudioError	err;
	AudioBuffer*	abuf;
	Double		len;

	apipe = new AudioPipe(fd, ReadOnly, "audio read pipe");
	err = apipe->Open();	// open & read header ...?
	len = apipe->GetLength();

	abuf  = new AudioBuffer(len, "temp buffer");

	if (!err) {
		err = abuf->SetHeader(apipe->GetHeader());
	}
	if (!err) {
		err = AudioCopy(apipe, abuf); // scoop in data from pipe
	}
	if (err) {
		delete apipe;
		delete abuf;
		return err;
	}
	abuf->Reference();
	dp = abuf;

	return (AUDIO_SUCCESS);
}

// XXX - temporary routines

// Play an extent of the current list
int
list_play(
	Undolist*	ulp,		// list object
	double		from,
	double		to,
	char*		devname)
{
	Audio*		ap;
	AudioExtent*	ext;
	AudioDevice*	dev;
	AudioError	err;

	ap = ulp->currentaudio();
	if (ap == NULL)
		return (AUDIO_ERR_NOEFFECT);
	ext = new AudioExtent(ap, from, to);
	dev = new AudioDevice(devname, WriteOnly);
	err = dev->SetHeader(ap->GetHeader(0.));
	if (!err)
		err = dev->Create();
	if (!err)
		err = AudioCopy(ext, dev);
	delete dev;
	delete ext;
	return (err);
}

//

// Play the current list in its entirety
int
list_playall(
	Undolist*	ulp)		// list object
{
	// XXX - this code will go away
	return (list_play(ulp, 0., AUDIO_UNKNOWN_TIME, "/dev/audio"));
}

// Set debugging level
// 1 prints most error messages
// 2 prints debugging messages
void
audio_debug(
	int		level)		// debug level
{
	SetDebug(level);
#if !defined(SVR4) && defined(DEBUG)
	if (level > 0)
		malloc_debug(2);
#endif
}

// Print an audio error message
void
audio_perror(
	int		e,		// error code
	char*		umsg)		// user message
{
	AudioError	err;

	err = (AudioError)e;

	if (err == AUDIO_SUCCESS) {
		if (umsg != NULL)
			fprintf(stderr, "%s\n", umsg);
	} else {
		if (umsg == NULL)
			umsg = "";
		fprintf(stderr, "%s: %s\n", umsg, err.msg());
	}
}

// Print out the detection list
void
print_detect(AudioDetectPts*	pts)
{
	char*	str;
	double	from;
	double	to;

	do {
		from = pts->pos;
		switch (pts->type) {
		case DETECT_SOUND:
			str = "Sound"; to = pts[1].pos; break;
		case DETECT_SILENCE:
			str = "Silence"; to = pts[1].pos; break;
		case DETECT_EOF:
			str = "End of file"; to = -1.; break;
		default:
			str = "Unknown type?!"; to = -1.; break;
		}
		fprintf(stderr, "%s: %f", str, from);
		if (to != -1.)
			fprintf(stderr, " - %f\n", to);
		else
			fprintf(stderr, "\n");
	} while (pts++->type != DETECT_EOF);
}

}				//end of extern "C"
