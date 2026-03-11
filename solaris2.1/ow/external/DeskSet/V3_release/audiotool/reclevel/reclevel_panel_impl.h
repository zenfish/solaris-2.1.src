/* Copyright (c) 1990 by Sun Microsystems, Inc. */

#ifndef _MULTIMEDIA_RECLEVEL_PANEL_IMPL_H
#define	_MULTIMEDIA_RECLEVEL_PANEL_IMPL_H

#ident	"@(#)reclevel_panel_impl.h	1.13	92/02/26 SMI"

#include <stropts.h>
#ifdef SVR4
#include <sys/audioio.h>
#else
#include <sun/audioio.h>
#endif

#include "atool_types.h"
#include "atool_i18n.h"

#include "reclevel_panel.h"
#include "agc.h"

#define	STRCPY	(void) strcpy
#define	SPRINTF	(void) sprintf

/* Define default audio device */
#define	AUDIO_DEVICE	"/dev/audio"

/* Define a structure containing local storage */
struct reclevel_panel_data {
	ptr_t			panel;
	ptr_t			owner;

	int			fd;
	int			recfd;
	audio_info_t		info;
	char			*devname;

	Audio_agc		*agc;
	unsigned char		*buf;
	double			*in;
	double			*out;
	double			gain;
	double			spp;
	double			elapsed;
	double			stable;
	double			savepeaksum;
	double			saveavg;
	double			sumavg;
	unsigned		avgcnt;
	int			waslo;
};

/* how many times to update meter, per second (default value) */
#define UPDATE_FREQUENCY	20

extern int reclevel_update_frequency; /* store it so we can poke it w/adb */

/* Define private interfaces */
extern ptr_t	ReclevelPanel_INIT(ptr_t owner, ptr_t dp);
extern void	ReclevelPanel_SETLABEL(ptr_t sp, char *str);
extern void	ReclevelPanel_SETLEFTFOOTER(ptr_t sp, char *str);
extern void	ReclevelPanel_SETSTART(ptr_t sp, int start);
extern void	ReclevelPanel_SETLOWSIGNAL(ptr_t sp, int val);
extern void	ReclevelPanel_SETMETER(ptr_t sp, double val, int clip);
extern void	ReclevelPanel_SHOW(ptr_t sp);
extern void	ReclevelPanel_UNSHOW(ptr_t sp);
extern void	ReclevelPanel_DISMISS(ptr_t sp);
extern void	ReclevelPanel_UPDATE(ptr_t sp, audio_info_t *ap);

extern void	ReclevelPanel_START_TIMER(ptr_t sp);
extern void	ReclevelPanel_STOP_TIMER(ptr_t sp);

extern void	ReclevelPanel_Reclevel(ptr_t idp, double val);
extern void	ReclevelPanel_StartStop(ptr_t idp);

#endif /* !_MULTIMEDIA_RECLEVEL_PANEL_IMPL_H */
