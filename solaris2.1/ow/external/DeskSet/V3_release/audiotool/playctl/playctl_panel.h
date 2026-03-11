/*	@(#)playctl_panel.h 1.3 91/06/01 SMI	*/
/* Copyright (c) 1990 by Sun Microsystems, Inc. */

#ifndef playctl_panel_h
#define	playctl_panel_h

#include <atool_types.h>

/* Define public interfaces */
extern ptr_t	PlayctlPanel_Init(ptr_t owner, char *device);
extern ptr_t	PlayctlPanel_Gethandle(ptr_t idp);
extern void	PlayctlPanel_Show(ptr_t idp);
extern void	PlayctlPanel_Unshow(ptr_t idp);
extern int	PlayctlPanel_Setdevice(ptr_t idp, char *device);
extern void	PlayctlPanel_Update(ptr_t idp);

#endif /*!playctl_panel_h*/
