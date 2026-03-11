/* Copyright (c) 1990 by Sun Microsystems, Inc. */

#ifndef _MULTIMEDIA_ATOOL_PANEL_H
#define	_MULTIMEDIA_ATOOL_PANEL_H

#ident	"@(#)atool_panel.h	1.2	90/10/09 SMI"

#include "atool_types.h"

/*
 * XXX
 * this floating point comparision stuff should be supported by
 * the API.  Right now, I just assume ulaw.  To support CD quality,
 * the model for supporting diffent sampling rates needs to be 
 * clarified and implemented.  
 */
#define XXX_TIME_GRANULARITY_ULAW	.000125
#define XXX_TIME_GRANULARITY_PCM	.0000227

/* THESE ARE INTENDED FOR ULAW ONLY */
#define SECS_EQUAL(s1, s2)	(fabs(s1 - s2) < XXX_TIME_GRANULARITY_ULAW)
#define SECS_GT(s1, s2)		(!SECS_EQUAL(s1,s2) && (s1 > s2))
#define SECS_LT(s1, s2)		(!SECS_EQUAL(s1,s2) && (s1 < s2))

#include "undolist_c.h"

/* Define public interfaces */
extern ptr_t	AudPanel_Init(ptr_t owner, int *argcp, char **argv);
extern ptr_t	AudPanel_Gethandle(ptr_t atd);
extern void	AudPanel_Show(ptr_t atd);
extern void	AudPanel_Unshow(ptr_t atd);
extern double	AudPanel_Seek(ptr_t atd, double offset);
extern void	AudPanel_Playspeed(ptr_t atd, double speed);
extern void	AudPanel_Playspeed(ptr_t atd, double speed);
extern int	AudPanel_Loadfile(ptr_t atd, char *path, int pflag);
extern int	AudPanel_Unloadfile(ptr_t atd, int force);
extern ptr_t	AudPanel_Getowner (ptr_t atd);
extern void	AudPanel_Errorbell (ptr_t atd);
extern void	AudPanel_Errormessage (ptr_t atd, char *msg);
extern void	AudPanel_Displaysize (ptr_t atd);
extern void	AudPanel_Sizemsg (ptr_t atd, double flength, double slength);
extern void	AudPanel_Selectall (ptr_t atd);
extern int	AudPanel_Setpointer (ptr_t atd, double secs);
extern int	AudPanel_Ismodified(ptr_t atd);
extern int	AudPanel_Isicon(ptr_t atd);
extern void	AudPanel_Reset (ptr_t atd);
extern void	AudPanel_Quit (ptr_t atd);
extern void	AudPanel_Hide (ptr_t atd);
extern void	AudPanel_Setlink(ptr_t atd, char *name, int cflag);
extern void	AudPanel_Breaklink(ptr_t atd);
extern Audio_Object AudPanel_Getshelf(ptr_t atd);
extern int	update_pointer_time (ptr_t atd, double secs);
extern int	update_cursor_time (ptr_t atd, double secs);
extern int	enter_audio_canvas (ptr_t spd);
extern int	exit_audio_canvas (ptr_t spd);
extern int	Print_detect (ptr_t atd);

#endif /* !_MULTIMEDIA_ATOOL_PANEL_H */
