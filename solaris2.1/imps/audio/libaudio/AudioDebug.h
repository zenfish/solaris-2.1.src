/* Copyright (c) 1990 by Sun Microsystems, Inc. */

#ifndef _MULTIMEDIA_AUDIODEBUG_H
#define	_MULTIMEDIA_AUDIODEBUG_H

#ident	"@(#)AudioDebug.h	1.3	92/04/16 SMI"

#include "audio_types.h"
#include "Audio.h"


// Declare default message printing routine
EXTERN_FUNCTION( Boolean AudioStderrMsg,
    (const Audio*, AudioError, AudioSeverity, char*) );

EXTERN_FUNCTION( void SetDebug, (int) );
EXTERN_FUNCTION( int GetDebug, (_VOID_) );

#endif /* !_MULTIMEDIA_AUDIODEBUG_H */
