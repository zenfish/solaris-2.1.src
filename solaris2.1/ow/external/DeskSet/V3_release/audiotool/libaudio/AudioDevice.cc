/* Copyright (c) 1990 by Sun Microsystems, Inc. */
#ident	"@(#)AudioDevice.cc	1.17	91/08/16 SMI"

#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <stropts.h>
#include <sys/ioctl.h>
#include <sys/stat.h>		// XXX - SVR4
#ifdef SVR4
#include <sys/ioccom.h>
#include <sys/audioio.h>
#else
#include <sun/audioio.h>
#endif
#include "AudioDevice.h"

// class AudioDevice methods


// class AudioInfo Constructor
AudioInfo::
AudioInfo()
{
	AUDIO_INITINFO(&info);
}


// Initialize default device access mode, used when no mode is supplied
const FileAccess	AudioDevice::defmode = WriteOnly;


// Constructor with optional path and mode arguments
AudioDevice::
AudioDevice(
	const char*		path,		// filename
	const FileAccess	acc):		// access mode
	AudioUnixfile(path, acc)
{
}

// Return TRUE if stream is open
Boolean AudioDevice::
opened() const {

	return (isfdset());
}

// Get the device information structure
AudioError AudioDevice::
GetState(
	AudioInfo&	info) const		// info to set
{
	// Get the device information
	if (ioctl(getfd(), AUDIO_GETINFO, &info) < 0)
		return (Error(AUDIO_UNIXERROR));
	return (AUDIO_SUCCESS);
}

// Set the device information structure
AudioError AudioDevice::
SetState(
	AudioInfo&	info)			// info to set
{
	// Get the device information
	if (ioctl(getfd(), AUDIO_SETINFO, &info) < 0)
		return (Error(AUDIO_UNIXERROR));
	return (AUDIO_SUCCESS);
}

// Enable/disable SIGPOLL for the device
// The normal device receives signals only on i/o conditions
// For state change notification, open the control device
AudioError AudioDevice::
SetSignal(
	Boolean		on)			// True to enable
{
	int		flag;

	// Flag of zero disables SIGPOLL
	flag = 0;
	if (on) {
		// Enable signals for the accessed streams
		if (GetAccess().Readable())
			flag |= S_INPUT;
		if (GetAccess().Writeable())
			flag |= S_OUTPUT;
	}
	// Set the streams flag
	if (ioctl(getfd(), I_SETSIG, flag) < 0)
		return (Error(AUDIO_UNIXERROR));
	return (AUDIO_SUCCESS);
}

// Decode a device info structure into an audio file header
AudioError AudioDevice::
info_to_hdr(
	const AudioPRinfo&	prinfo,		// info structure to decode
	AudioHdr&		h) const	// header to fill in
{
	AudioHdr		hdr;		// local copy of header
	AudioError		err;

	hdr.sample_rate = prinfo.sample_rate;
	hdr.channels = prinfo.channels;

	switch (prinfo.encoding) {
	case AUDIO_ENCODING_ULAW:
		hdr.encoding = ULAW;
		hdr.samples_per_unit = 1;
		hdr.bytes_per_unit = prinfo.precision / 8;
		break;
	case AUDIO_ENCODING_ALAW:
		hdr.encoding = ALAW;
		hdr.samples_per_unit = 1;
		hdr.bytes_per_unit = prinfo.precision / 8;
		break;
#ifdef notyet
	case AUDIO_ENCODING_LINEAR:
		hdr.encoding = LINEAR;
		hdr.samples_per_unit = 1;
		hdr.bytes_per_unit = prinfo.precision / 8;
		break;
#endif
	default:
		return (Error(AUDIO_ERR_ENCODING));
	}

	err = Error(hdr.Validate());
	if (err == AUDIO_SUCCESS)
		h = hdr;
	return (err);
}

// Decode an audio file header into a device info structure
AudioError AudioDevice::
hdr_to_info(
	const AudioHdr&		h,		// header to decode
	AudioPRinfo&		prinfo) const	// info structure to fill in
{
	AudioInfo		info;		// local copy of info
	AudioError		err;

	// Validate header before converting
	err = Error(h.Validate());
	if (err != AUDIO_SUCCESS)
		return (err);

	info->play.sample_rate = h.sample_rate;
	info->play.channels = h.channels;

	switch (h.encoding) {
	case ULAW:
		info->play.encoding = AUDIO_ENCODING_ULAW;
		info->play.precision = h.bytes_per_unit * 8;
		break;
	case ALAW:
		info->play.encoding = AUDIO_ENCODING_ALAW;
		info->play.precision = h.bytes_per_unit * 8;
		break;
#ifdef notyet
	// XXX - enable this
	case LINEAR:
		info->play.encoding = AUDIO_ENCODING_LINEAR;
		info->play.precision = h.bytes_per_unit * 8;
		break;
#endif
	default:
		return (Error(AUDIO_ERR_ENCODING));
	}

	prinfo = info->play;
	return (AUDIO_SUCCESS);
}

// Set input encoding
AudioError AudioDevice::
SetReadHeader(
	AudioHdr&		h)	// header (updated)
{
	AudioInfo		info;
	AudioError		err;

	// Convert header to encoding fields
	err = hdr_to_info(h, info->record);
	if (err == AUDIO_SUCCESS) {
		// Set the device encoding
		err = SetState(info);
		if (err == AUDIO_SUCCESS) {
			// Save (and return) the new encoding
			err = info_to_hdr(info->record, h);
			if (!err)
				readhdr = h;
		}
	}
	return (err);
}

// Set output encoding
AudioError AudioDevice::
SetWriteHeader(
	AudioHdr&		h)	// header (updated)
{
	AudioInfo		info;
	AudioError		err;

	// Convert header to encoding fields
	err = hdr_to_info(h, info->play);
	if (err == AUDIO_SUCCESS) {
		// Set the device encoding
		err = SetState(info);
		if (err == AUDIO_SUCCESS) {
			// Save (and return) the new encoding
			err = info_to_hdr(info->play, h);
			if (!err)
				(void) AudioStream::updateheader(h);
		}
	}
	return (err);
}

// Get input encoding
AudioHdr AudioDevice::
GetReadHeader()
{
	AudioInfo		info;
	AudioHdr		h;

	// If the cached header is valid, use it.
	// XXX - If a state change determines the encoding changed, we had
	// XXX - better invalidate the cache and call this routine again.
	if (readhdr.Validate() == AUDIO_SUCCESS)
		return (readhdr);

	// Get the device state
	if (GetState(info) == AUDIO_SUCCESS) {
		(void) info_to_hdr(info->record, h);
		readhdr = h;
	}
	return (h);
}

// Get output encoding
AudioHdr AudioDevice::
GetWriteHeader()
{
	AudioInfo		info;
	AudioHdr		h;

	// Get the device state
	if (GetState(info) == AUDIO_SUCCESS) {
		(void) info_to_hdr(info->play, h);
		(void) AudioStream::updateheader(h);
	}
	return (h);
}

// SetHeader function sets the output encoding
AudioError AudioDevice::
SetHeader(
	const AudioHdr&	h)		// header
{
	AudioError	err;

	// Set the output header in the cached structure
	err = AudioStream::updateheader(h);
	if (!opened() || (err != AUDIO_SUCCESS))
		return (err);

	// If the device is open, set the output header
	return (SetWriteHeader(AudioStream::GetHeader()));
}

// GetHeader returns the cached input encoding
AudioHdr AudioDevice::
GetHeader()
{
	return (GetReadHeader());
}

// Open an audio device for output
// Open the device and set the output encoding
AudioError AudioDevice::
Create()
{
	AudioError	err;

	if (!hdrset())
		return (Error(AUDIO_ERR_BADHDR));
	err = Open();
	if (err == AUDIO_SUCCESS)
		err = SetWriteHeader(AudioStream::GetHeader());
	return (err);
}

// Open an audio device
AudioError AudioDevice::
Open()
{
	struct stat	st;
	int		openmode;
	int		desc;
	AudioInfo	info;
	AudioError	err;

	// Convert the open mode to an int argument for open()
	openmode = GetAccess();

	// Can't open if already opened or if mode or name not set
	if ((openmode == -1) || opened() || (strlen(GetName()) == 0))
		return (Error(AUDIO_ERR_NOEFFECT));

	// If non-blocking set, this counts for open(), too
	if (!GetBlocking())
		openmode |= O_NDELAY;

	// XXX - convert name to device name, using audio config file

	// Check the file.  If non-existent, give up.
	if (stat(GetName(), &st) < 0) {
		return (Error(AUDIO_UNIXERROR));
	}

	// If not a character file, stop right there
	if (!S_ISCHR(st.st_mode))
		return (Error(AUDIO_ERR_NOTDEVICE));

	// Open the file and check that it's an audio file
	desc = open(GetName(), openmode);
	if (desc < 0) {
		if (errno == EBUSY)
			return (AUDIO_ERR_DEVICEBUSY);
		else
			return (Error(AUDIO_UNIXERROR));
	}

	// Set the file descriptor (this marks the file open)
	setfd(desc);

	err = GetState(info);
	if (err != AUDIO_SUCCESS) {
		(void) close(desc);
		setfd(-1);
		return (err);
	}

	// Set up the cached versions of the current encoding format
	if (GetAccess().Writeable())
		(void) GetWriteHeader();
	if (GetAccess().Readable())
		(void) GetReadHeader();

	// Set the appropriate blocking/non-blocking mode
	SetBlocking(GetBlocking());
	return (AUDIO_SUCCESS);
}

// Read data from device into specified buffer.
// No data format translation takes place.
// Since there's no going back, the object's read position pointer is updated.
AudioError AudioDevice::
ReadData(
	void*		buf,		// destination buffer address
	size_t&		len,		// buffer length (updated)
	Double&		pos)		// start position (updated)
{
	AudioError	err;

	// Call the real routine
	err = AudioUnixfile::ReadData(buf, len, pos);

	// Update the object's read position
	if (err == AUDIO_SUCCESS)
		(void) SetReadPosition(pos, Absolute);
	return (err);
}

// Write data to device from specified buffer.
// No data format translation takes place.
// Since there's no going back, the object's write position pointer is updated.
AudioError AudioDevice::
WriteData(
	void*		buf,		// source buffer address
	size_t&		len,		// buffer length (updated)
	Double&		pos)		// start position (updated)
{
	AudioError	err;

	// Call the real routine
	err = AudioUnixfile::WriteData(buf, len, pos);

	// Update the object's write position
	if (err == AUDIO_SUCCESS)
		(void) SetWritePosition(pos, Absolute);
	return (err);
}

// Write eof sync flag
AudioError AudioDevice::
WriteEof()
{
	// A zero-length write represents an EOF marker
	if (write(getfd(), NULL, 0) < 0) {
		// Is this a failed non-blocking request?
		if ((errno == EWOULDBLOCK) || (errno == EAGAIN)) {
			return (AUDIO_ERR_NOEFFECT);
		}
		return (Error(AUDIO_UNIXERROR));
	}
	return (AUDIO_SUCCESS);
}

// Set the input/output pause flags on the device
AudioError AudioDevice::
Pause(
	const FileAccess	which)
{
	AudioInfo		info;

	if (which.Writeable())
		info->play.pause = TRUE;
	if (which.Readable())
		info->record.pause = TRUE;
	return (SetState(info));
}

// Resume input/output on the device
AudioError AudioDevice::
Resume(
	const FileAccess	which)
{
	AudioInfo		info;

	if (which.Writeable())
		info->play.pause = FALSE;
	if (which.Readable())
		info->record.pause = FALSE;
	return (SetState(info));
}

// Flush all queued input and output
AudioError AudioDevice::
Flush(
	const FileAccess	which)
{
	int			flag;
	AudioInfo		info;
	Double			pos;

	flag = 0;
	if (which.Writeable())
		flag |= FLUSHW;
	if (which.Readable())
		flag |= FLUSHR;

	if (ioctl(getfd(), I_FLUSH, flag) < 0)
		return (Error(AUDIO_UNIXERROR));

	if (which.Writeable()) {
		// Back up the object's write position
		if (!GetState(info)) {
			pos = GetWriteHeader().Bytes_to_Time(
			    info->play.samples);
			(void) SetWritePosition(pos, Absolute);
		}
	}
	return (AUDIO_SUCCESS);
}

// Wait for output to drain
AudioError AudioDevice::
DrainOutput()
{
	if (ioctl(getfd(), AUDIO_DRAIN, 0) < 0)
		return (Error(AUDIO_UNIXERROR));
	return (AUDIO_SUCCESS);
}
