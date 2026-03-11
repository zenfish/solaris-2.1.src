/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_CMAPDRAWABLE_H
#define _XGLI_CMAPDRAWABLE_H

#pragma ident	"@(#)CmapDrawable.h	1.12	92/10/23 SMI"	/* SOURCE	*/

#include <X11/Xlib.h>
#include <xgl/xgl.h>
#include "dga.h"
#include "xgli/DbgObject.h"

enum Xgli_x_cmap_owner {
    XGLI_X_CMAP_NONE,
    XGLI_X_CMAP_SHARED,
    XGLI_X_CMAP_PRIVATE,
    XGLI_X_CMAP_APPLIC
};

class XglCmap;
class XglRasterWin;


class XglCmapDrawable : public XglDbgObject {
public:
    XglCmapDrawable(XglRasterWin*, XglCmap*);
    void         addUser();
    void         removeUser();
    Xgl_usgn32   getName() const;
    void         getPixelMapping(Xgl_usgn32 pixel_mapping[]) const;    
    Xgl_usgn32*  getPixelMapping() const { return pixelMapping;}
    Xgl_usgn32   getPixelMappingSize() const { return xNcells;}
    Xgl_usgn32   getPlaneMask() const {return xPlaneMask;}
    Visual*      getXVisual() const { return xVisual;}
    void         setName(Xgl_usgn32);
    void         updateFromCmap(XglCmap*);
    void         updateFromRaster(XglRasterWin*, const Xgl_usgn32* = NULL);

private:
    // Private functions

    ~XglCmapDrawable();
    void                 grabColormap();
    void                 freeColormap();
    void                 reallocatePixels(Xgl_usgn32 num_colors);
    void                 installColors(Xgl_usgn32 num_colors);

    // Data

    Xgl_usgn32           nUsers;

    XglCmap*             cmap;
    Xgl_usgn32*          pixelMapping; // build from X or from the application
    Xgli_x_cmap_owner    colormapOwner; // tells what kind of colormap it is

    // This is the X cached information
    Display*             xDisplay;
    int                  xScreen;
    Window               xWindow;
    Visual*              xVisual;  // X Visual info */
    Colormap             xCmap;    // X colormap */
    unsigned int         xNcells;  // number of allocated cells
    unsigned int         xNplanes; // number of planes
    Xgl_usgn32           xNcolors;
    XColor*              xColors;
    Xgl_usgn32           xPlaneMask;

    // This is the DGA information
    Dga_token            dgaToken;
    Dga_cmap             dgaCmap;
    unsigned char        *red, *green, *blue;
};


inline void XglCmapDrawable::addUser()
{
    nUsers ++;
}


inline void XglCmapDrawable::removeUser()
{
    if (nUsers-- == 0) delete this;
}


inline Xgl_usgn32 XglCmapDrawable::getName() const
{
    return xCmap;
}


#endif  /* _XGLI_CMAPDRAWABLE_H */
