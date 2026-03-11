/*	@(#)playctl_panel_impl.h 1.10 91/07/18 SMI	*/
/* Copyright (c) 1990 by Sun Microsystems, Inc. */

#ifndef playctl_panel_impl_h
#define	playctl_panel_impl_h

#include <atool_types.h>

#include <stropts.h>
#ifdef SVR4
#include <sys/audioio.h>
#else
#include <sun/audioio.h>
#endif
#include "playctl_panel.h"

#define	STRCPY	(void) strcpy
#define	SPRINTF	(void) sprintf

#include "atool_i18n.h"

/* Define default audio device */
/* STRING_EXTRACTION atool_labels :
 * file path name of audio device
 */
#define	AUDIO_DEVICE	"/dev/audio"

/* Define a structure containing local storage */
struct playctl_panel_data {
	ptr_t			panel;
	ptr_t			owner;

	int			fd;
	int			pausefd;
	audio_info_t		info;
	char			*devname;
};

/* Define private interfaces */
extern ptr_t	PlayctlPanel_INIT(ptr_t owner, ptr_t dp);
extern void	PlayctlPanel_SETLABEL(ptr_t sp, char *str);
extern void	PlayctlPanel_SHOW(ptr_t sp);
extern void	PlayctlPanel_UNSHOW(ptr_t sp);
extern void	PlayctlPanel_UPDATE(ptr_t sp, audio_info_t *ap);

extern void	PlayctlPanel_Playvol(ptr_t idp, double val);
extern void	PlayctlPanel_Monvol(ptr_t idp, double val);
extern void	PlayctlPanel_Playport(ptr_t idp, unsigned int val);
extern void	PlayctlPanel_Playpause(ptr_t idp);

#endif /*!playctl_panel_impl_h*/
