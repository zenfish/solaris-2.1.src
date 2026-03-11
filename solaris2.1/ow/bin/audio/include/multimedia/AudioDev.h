/*	@(#)AudioDev.h 1.2 90/08/24 SMI	*/
/* Copyright (c) 1990 by Sun Microsystems, Inc. */

#ifndef _multimedia_AudioDev_h
#define _multimedia_AudioDev_h

#include "AudioUnixfile.h"

class AudioDev : public AudioUnixFile {
    InternalOpen();

public:
    Pause();
    Resume();
    Flush();
    Drain();
};

#endif /*!_multimedia_AudioDev_h*/


