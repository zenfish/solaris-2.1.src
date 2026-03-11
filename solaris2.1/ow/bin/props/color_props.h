/*
 * Copyright (c) 1990 by Sun Microsystems, Inc.
 */

#ifndef _COLOR_PROPS_H
#define _COLOR_PROPS_H

#pragma ident "@(#)color_props.h	1.1 92/06/12	SMI"

#include <xview/cms.h>

extern void apply_colors(void);
extern void reset_colors(void);
extern void create_color_panel(void);
extern Cms  create_palette(void);

#endif /* _COLOR_PROPS_H */
