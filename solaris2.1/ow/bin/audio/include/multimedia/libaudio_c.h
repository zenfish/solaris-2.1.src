/* Copyright (c) 1990 by Sun Microsystems, Inc. */

#ifndef _MULTIMEDIA_LIBAUDIO_C_H
#define	_MULTIMEDIA_LIBAUDIO_C_H

#ident	"@(#)libaudio_c.h	1.1	91/06/13 SMI"


#include <math.h>
#include "libaudio.h"
#include "audio_hdr.h"

#define	AUDIO_UNKNOWN_TIME	(HUGE_VAL)

typedef void*		Audio_Object;
typedef Audio_Object	AudioBuffer;
typedef Audio_Object	AudioFile;
typedef Audio_Object	AudioPipe;
typedef Audio_Object	AudioDevice;
typedef Audio_Object	AudioExtent;
typedef Audio_Object	AudioList;

extern void		Audio_Init();	/* XXX - should not be visible */

extern AudioBuffer	Audio_new_Buffer();
extern AudioFile	Audio_new_File();
extern AudioDevice	Audio_new_Device();
extern AudioExtent	Audio_new_Extent();
extern AudioList	Audio_new_List();

extern void		AudioDevice_SetBlocking();
extern void		AudioDevice_SetSignal();

extern int		Audio_Copy();
extern double		Audio_GetLength();

#endif /* !_MULTIMEDIA_LIBAUDIO_C_H */
