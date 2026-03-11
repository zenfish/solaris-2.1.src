/* Copyright (c) 1990 by Sun Microsystems, Inc. */
#ident	"@(#)Audio.cc	1.13	91/05/22 SMI"

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "Audio.h"
#include "AudioDebug.h"

// class Audio methods


// Initialize monotonically increasing id counter
int
Audio::idctr = 0;

// Constructor
Audio::
Audio(
	const char*	str):				// name
	name(new char[strlen(str) + 1]), id(++idctr),
	refcnt(0), readpos(0.), writepos(0.), errorfunc(0)
{
	(void) strcpy(name, str);
	if (GetDebug() > 0)
		errorfunc = AudioStderrMsg;
	PrintMsg("create", InitMessage);
}

// Destructor
Audio::
~Audio()
{
	// If there are outstanding references, there is a programming error
	if (refcnt < 0) {
		PrintMsg("Audio object multiple destroy", InitFatal);
	} else if (refcnt > 0) {
		PrintMsg("Referenced Audio object destroyed", InitFatal);
	} else {
		refcnt = -1;
		PrintMsg("destroy", InitMessage);
	}
	delete name;
}

// Raise error code
AudioError Audio::
Error(
	AudioError	code,			// error code
	AudioSeverity	sev,			// error severity
	char*		msg) const		// additional message
{
	if (code == AUDIO_SUCCESS)
		return (code);

	if (errorfunc != 0) {
		// XXX - Userfunc return value ignored for now
		(void) (*errorfunc)(this, code, sev, msg);
	}
	if ((sev == Fatal) || (sev == InitFatal))
		abort();
	return (code);
}

// Raise error message
void Audio::
PrintMsg(
	char*		msg,			// error message
	AudioSeverity	sev) const		// error severity
{
	if (errorfunc != 0) {
		// XXX - Userfunc return value ignored for now
		(void) (*errorfunc)(this, AUDIO_NOERROR, sev, msg);
	}
	
	if ((sev == Fatal) || (sev == InitFatal)) {
		fprintf(stderr, "** Fatal Error: %s\n", msg);
		abort();
	}
}

// Increment reference count
void Audio::
Reference()
{
	if (refcnt < 0) {
		PrintMsg("Reference to destroyed Audio object", Fatal);
	} else {
		refcnt++;
	}
}

// Decrement reference count
void Audio::
Dereference()
{
	if (refcnt < 0) {
		PrintMsg("Dereference of destroyed Audio object", Fatal);
	} else if (refcnt == 0) {
		PrintMsg("Audio object dereference underflow", Fatal);
	} else if (--refcnt == 0) {	// If this was the last reference,
		delete this;		//  blow the object away
	}
}

// Set the current read/write position pointer
Double Audio::
setpos(
	Double&	pos,			// field to update
	Double	newpos,			// new position
	Whence	w)			// Absolute || Relative || Relative_eof
{
	if (w == Relative)			// offset from current position
		newpos += pos;
	else if (w == Relative_eof) {		// offset from end-of-file
		if (!Undefined(GetLength()))
			newpos += GetLength();
		else
			return (AUDIO_UNKNOWN_TIME);
	}

	// If seek before start of file, set to start of file
	if (newpos < 0.)
		newpos = 0.;
	pos = newpos;
	return (pos);
}

// Set a new read position
Double Audio::
SetReadPosition(
	Double		pos,		// new position or offset
	Whence		w)		// Absolute | Relative
{
	return (setpos(readpos, pos, w));
}

// Set a new write position
Double Audio::
SetWritePosition(
	Double		pos,		// new position or offset
	Whence		w)		// Absolute | Relative
{
	return (setpos(writepos, pos, w));
}

// Default read routine reads from the current position
AudioError Audio::
Read(
	void*		buf,			// buffer address
	size_t&		len)			// buffer length (updated)
{
	// ReadData updates the position argument
	return (ReadData(buf, len, readpos));
}

// Default write routine reads from the current position
AudioError Audio::
Write(
	void*		buf,			// buffer address
	size_t&		len)			// buffer length (updated)
{
	// ReadData updates the position argument
	return (WriteData(buf, len, writepos));
}
