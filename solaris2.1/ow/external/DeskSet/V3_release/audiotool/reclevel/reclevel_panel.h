/* Copyright (c) 1990 by Sun Microsystems, Inc. */

#ifndef _MULTIMEDIA_RECLEVEL_PANEL_H
#define	_MULTIMEDIA_RECLEVEL_PANEL_H

#ident	"@(#)reclevel_panel.h	1.4	91/06/07 SMI"

#include "atool_types.h"

/* Define public interfaces */
extern ptr_t	ReclevelPanel_Init(ptr_t owner, char *device);
extern ptr_t	ReclevelPanel_Gethandle(ptr_t idp);
extern void	ReclevelPanel_Show(ptr_t idp);
extern void	ReclevelPanel_Unshow(ptr_t idp);
extern int	ReclevelPanel_Setdevice(ptr_t idp, char *device);
extern void	ReclevelPanel_Update(ptr_t idp);
extern void	ReclevelPanel_Start(ptr_t idp);
extern void	ReclevelPanel_Stop(ptr_t idp);

#endif /* !_MULTIMEDIA_RECLEVEL_PANEL_H */
