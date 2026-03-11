/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_LI3STRUCTS_H
#define _XGLI_LI3STRUCTS_H

#pragma ident	"@(#)Li3Structs.h	1.5	92/10/23 SMI"	/* SOURCE	*/
// LI-3
//
// The lowest level of the XGL interface hierarchy is composed
// of control functions and primitive functions. Rather than
// multiplex LI-3 primitives on XGL API attributes (spans, for example
// can be used to draw wide lines, wide edges, or surfaces), the control
// functions are used to set the "attributes" for LI-3 primitives.
//
// Notes:
//	A current problem with the control function concept is that
//	there is no means to tell if the control function has been
//	changed since you last set it. This means the SWP could set
//	it and the DP could set it to something else.
//	
//

//
// Data structures for both 2d and 3d LI-3 interfaces; other data
// are in Li3Structs{3d,2d}.
//


class XglLinePattern;
class XglRasterMem;


typedef struct {
    Xgl_line_style		line_style;	// style for vector
    const XglLinePattern*	pattern;	// pattern to use for PATTERNED
                                                // or ALT_PATTERNED style
    const Xgl_color*		alt_color;	// ALT_PATTERNED color
} Xgli_line_style_info;


typedef struct {
    Xgl_surf_fill_style		fill_style;
    const XglRasterMem*		fill_raster;
    Xgl_pt_i2d			offset;		/* DC coord offset for realizing
						   Fpat position attribute.
						 */
    
} Xgli_fill_style_info;


#endif  /* _XGLI_LI3STRUCTS_H */
