/*	@(#)libaudio_api_c.h 1.1 91/06/13 SMI	*/
/* Copyright (c) 1990 by Sun Microsystems, Inc. */

#ifndef _multimedia_libaudio_api_c_h
#define	_multimedia_libaudio_api_c_h

#include "libaudio.h"
#include "audio_hdr.h"

typedef void		*Audio_Object;
typedef Audio_Object	AudioFile;
typedef Audio_Object	AudioDev;
typedef Audio_Object	AudioExtent;
typedef Audio_Object	AudioList;

extern void		Stdio_Init();	/* XXX - should not be visible */
extern int		Audio_SetPathname();
extern void		Audio_SetMode();
extern void		Audio_SetPosition();
extern void		Audio_SetHeader();
extern Audio_hdr	*Audio_GetHeader();
extern int		Audio_Close();
extern double		Audio_GetLength();
extern void		Audio_PrintList();
extern void		Audio_SetExtent();
extern int		Audio_DupList();
extern int		Audio_DupList_Fast();
extern int		Audio_InsertAfter();
extern int		Audio_StreamCopy();

extern Audio_Object	Audio_new_File();
extern Audio_Object	Audio_new_Dev();
extern Audio_Object	Audio_new_Extent();
extern Audio_Object	Audio_new_List();

#endif /*!_multimedia_libaudio_api_c_h*/
