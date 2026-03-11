/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)CmapDrawable.cc	1.24	92/10/23 SMI"

#include "xgli/utils.h"
#include "xgli/CmapDrawable.h"
#include "xgli/RasterWin.h"
#include "xgli/Cmap.h"
#include "xgli/XServer.h"

// TODO: we should maintain a list of all windows using this
// CmapDrawable; at the least to do the correct processing with
// xWindow (XSetWindow... XGetWindow...)

XglCmapDrawable::XglCmapDrawable(XglRasterWin* raster_win,
                                   XglCmap*      c_map)
{
    Xgl_X_window         desc;
    XWindowAttributes    wa;

    nUsers        = 0;

    cmap          = NULL;
    pixelMapping  = NULL;
    colormapOwner = XGLI_X_CMAP_NONE;

    // Get the X information
    raster_win->getDescriptor(&desc);
    xDisplay = (Display*)desc.X_display;
    xScreen  = desc.X_screen;
    xWindow  = (Window) desc.X_window;

    xNcells       = 0;
    xNplanes      = 0;
    xNcolors      = 0;
    xColors       = NULL;
    xPlaneMask    = 0;

    dgaToken      = 0;
    dgaCmap       = NULL;
    red = green = blue = NULL;

    if (XglXServer::isXServerMode()) {
        // postpone until we get the colormap from the Server
        xVisual = 0;
        xCmap   = (Colormap)0;
        colormapOwner = XGLI_X_CMAP_APPLIC;
    }
    else {
        XGetWindowAttributes(xDisplay, xWindow, &wa);
        xVisual = wa.visual;
        xCmap = wa.colormap;
        colormapOwner = XGLI_X_CMAP_SHARED;
        grabColormap();
    }

    updateFromCmap(c_map);
}


XglCmapDrawable::~XglCmapDrawable()
{
    // Free allocated memory
    XGLI_DELETE_ARRAY(pixelMapping);
    XGLI_DELETE_ARRAY(xColors);
    XGLI_DELETE_ARRAY(red);

    // Ungrab private ressources
    freeColormap();

    // TODO: should we reset the default colormap on the windows ?
}


void XglCmapDrawable::getPixelMapping(Xgl_usgn32 pixel_mapping[]) const    
{
    if (cmap->getType() != XGL_CMAP_TYPE_INDEX_TO_INDEX &&
        cmap->getType() != XGL_CMAP_TYPE_RGB_TO_INDEX) {
        return;
    }   

    if (cmap && pixel_mapping) {
	Xgl_usgn32 table_size;

        table_size = XGLI_MIN(cmap->getColorTableSize(), 
                              getPixelMappingSize());
    
	for (Xgl_usgn32 i=0; i<table_size; i++) {
	    pixel_mapping[i] = pixelMapping[i];
	}
    }
    else {
        // TODO: error processing (new one?)
    }
}


void XglCmapDrawable::setName(Xgl_usgn32 ws_cmap)
{
    freeColormap();
    colormapOwner = XGLI_X_CMAP_APPLIC;
    if (!XglXServer::isXServerMode()) {
        // Set the colormap window attribute on behalf of the application
        XSetWindowColormap(xDisplay, xWindow, (Colormap)ws_cmap);
    }
    xCmap         = (Colormap)ws_cmap;
    grabColormap();
}


void XglCmapDrawable::updateFromCmap(XglCmap* c_map)
{
    cmap = c_map;

    if (cmap->getType() != XGL_CMAP_TYPE_INDEX_TO_INDEX &&
        cmap->getType() != XGL_CMAP_TYPE_RGB_TO_INDEX) {
        return;
    }

    Xgl_usgn32 num_colors = cmap->getColorTableSize();

    reallocatePixels(num_colors);

    installColors(num_colors);
}


void XglCmapDrawable::updateFromRaster(XglRasterWin*      raster_win,
                                       const Xgl_usgn32*  pixel_mapping)
{
    if (cmap->getType() != XGL_CMAP_TYPE_INDEX_TO_INDEX &&
        cmap->getType() != XGL_CMAP_TYPE_RGB_TO_INDEX) {
        return;
    }

    // Setting the pixel mapping ?
    if (pixel_mapping) {
        if (colormapOwner != XGLI_X_CMAP_APPLIC) {
            // TODO: error processing
            // "setting pixel mapping before setting cmap name"
        }
        else {
            Xgl_usgn32 num_colors = cmap->getColorTableSize();

            if (num_colors != xNcells) {
                // Release the old pixel mapping array
                XGLI_DELETE_ARRAY(pixelMapping);

                // Allocate the new pixel mapping array
                xNcells = (unsigned int)num_colors;
                pixelMapping = new Xgl_usgn32[xNcells];
            }

            for (unsigned int index = 0; index < num_colors; index++) {
                pixelMapping[index] = pixel_mapping[index];
            }
        }
        return;
    }

    if (XglXServer::isXServerMode()) {
        return;
    }

    // If it is not the pixel mapping, it is the setCmap() code
    // which means we now might have to consolidate 2 window rasters
    // on the same cmapDrawable.

    // Get the X information
    Xgl_X_window         desc;

    raster_win->getDescriptor(&desc);
    if ( xDisplay != (Display*)desc.X_display || xScreen != desc.X_screen) {
        // TODO: error if this cmap is still currently associated with 
        //       many window rasters with different xDisplay or xScreen
        return;
    }

    switch (colormapOwner) {
        case XGLI_X_CMAP_SHARED:
        case XGLI_X_CMAP_PRIVATE:
        {
            XWindowAttributes    wa;

            XGetWindowAttributes(xDisplay, xWindow, &wa);

            if (xVisual != wa.visual) {
                // TODO: error if this cmap is still currently associated
                // with one or many window rasters with different xVisual
                return;
            }

            // If different colormaps, we set ours to the new window
            if (xCmap != wa.colormap) {
                XSetWindowColormap(xDisplay, xWindow, xCmap);
            }
            break;
        }
        default:
            break;
    }
}


void XglCmapDrawable::freeColormap() {

    if (!XglXServer::isXServerMode()) {
        // Ungrab private ressources
        if (dgaCmap != NULL) {
            dga_cm_ungrab(dgaCmap, 1);
            dgaCmap = NULL;
        }
        if (dgaToken) {
            XDgaUnGrabColormap(xDisplay, xCmap);
            dgaToken = 0;
        }
        if (colormapOwner == XGLI_X_CMAP_PRIVATE) {
            XFreeColormap(xDisplay, xCmap);
            xCmap = (Colormap)NULL;
            xNplanes = 0;
            colormapOwner = XGLI_X_CMAP_NONE;
        }
// Here, if the cmap is shared, there can be cases where it has already bee
// freed. In those casess, xNplanes should be set to 0. We use this to
// avoid freeing the shared cmap more than once, as this causes fatal X errors.
        else if (colormapOwner == XGLI_X_CMAP_SHARED && xNplanes > 0) {
            unsigned int   index;
            unsigned long  planes = 0x0;

            for (index=0; index < xNplanes; index++) {
                planes |= (1 << index);
            }
            XFreeColors(xDisplay, xCmap, &pixelMapping[0], 1, planes);
            xNplanes = 0;
        }
    }
}


void XglCmapDrawable::grabColormap() {

    if (!XglXServer::isXServerMode()) {
        if (xVisual->c_class != PseudoColor) return;
 
        // Try to get the Colormap Grabber
        dgaToken = XDgaGrabColormap(xDisplay, xCmap);
        if (dgaToken) {
            // Note: it seems OK to use -1
            dgaCmap = dga_cm_grab(-1, dgaToken);
            if (dgaCmap == NULL) {
                XDgaUnGrabColormap(xDisplay, xCmap);
                dgaToken = 0;
            }
        }
    }
}


// Note: we assume num_colors != 0
void XglCmapDrawable::reallocatePixels(Xgl_usgn32 num_colors)
{
    // Process XGLI_X_CMAP_APPLIC
    // --------------------------
    if (colormapOwner == XGLI_X_CMAP_APPLIC) {
        // The pixel mapping will be set by the application;
        // we just have to allocate our local one

        if (xNcells == num_colors) return;

        // Release the old pixel mapping array
        XGLI_DELETE_ARRAY(pixelMapping);

        // Allocate the new pixel mapping array
        xNcells = (unsigned int)num_colors;
        pixelMapping = new Xgl_usgn32[xNcells];

        return;
    }

    // Process XGLI_X_CMAP_SHARED and XGLI_X_CMAP_PRIVATE
    // --------------------------------------------------

    // number of planes necessary to store num_colors
    unsigned int   new_num_planes = 0;
    unsigned int   index;
    unsigned long  planes = 0x0;
    unsigned long  pixel;

    // Calculate the number of planes needed
    {
	index = (unsigned int) num_colors;

	while (index >>= 1) {
	    new_num_planes++;
	}

	if ((1 << new_num_planes) < num_colors) {
	    new_num_planes++;
	}
    }

    // This is where colormap double buffering should return
    if (new_num_planes == xNplanes) return;

    // Note: in the future, we might want to only free some cells if ...
    // (new_num_planes < xNplanes && colormapOwner == XGLI_X_CMAP_SHARED)

    // Free the previously allocated cells and potentially Colormap
    if (xNplanes != 0) {
        if (colormapOwner == XGLI_X_CMAP_PRIVATE) {
            freeColormap();
            xCmap = DefaultColormap(xDisplay, xScreen);
            // Set the colormap window attribute
            XSetWindowColormap(xDisplay, xWindow, xCmap);
            colormapOwner = XGLI_X_CMAP_SHARED;
        }
        else {  // XGLI_X_CMAP_SHARED
            // Only free the colorcells: we want to keep the cmap grab
            for (index=0; index < xNplanes; index++) {
                planes |= (1 << index);
            }
            XFreeColors(xDisplay, xCmap, &pixelMapping[0], 1, planes);
            xNplanes = 0;
        }
    }

    // So now we are XGLI_X_CMAP_SHARED only with the colormap of the
    // window (either default or original, probably the same anyway)
    // grabbed or not

    // Get the new cells

    //  Note: Should we try first shared cells in case the application
    //        has already done the job? In this case, we should require:
    //         o exact match of rgb
    //         o first pixel value = n * (1<<new_num_planes) (n=0,1,...)
    //         o pixel values increasing by 1

    unsigned long* plane_masks = new unsigned long[new_num_planes];
    Xgl_boolean    create_private = FALSE;

    // Try first  the colormap of the window
    if (!XAllocColorCells(xDisplay, xCmap, True, plane_masks, new_num_planes,
                          &pixel, 1)) {
        create_private = TRUE;
    }
    // Note: here we assume X gives us an ordered list from 0x1 to 0x10...0
    else if (plane_masks[0] != 0x1) { // we don't have the LSB
        planes = 0x0;

        // Build the Or of all allocated planes
        for (index=0; index < new_num_planes; index++) {
            planes |= plane_masks[index];
        }
        XFreeColors(xDisplay, xCmap, &pixel, 1, planes);
        create_private = TRUE;
    }

    if (create_private) {
        if (dgaToken !=0) {
            freeColormap();
        }
        // Second try: create a private X Colormap
        xCmap = XCreateColormap(xDisplay, xWindow, xVisual, AllocNone);
        if (xCmap == DefaultColormap(xDisplay, xScreen)) {
            // TODO: if we can't get a private colormap: error processing?
            //       or live with shared colorcells in DefaultColormap?
            colormapOwner = XGLI_X_CMAP_SHARED;
        } else {
            colormapOwner = XGLI_X_CMAP_PRIVATE;
        }

        // TODO: Get the highest entries: this is a trick to minimize
        // color flashing

        if (!XAllocColorCells(xDisplay, xCmap, True, plane_masks, 
                              new_num_planes, &pixel, 1)) {
            // TODO: if we can't get the private colorCells: error processing?
            //       or live with shared colorcells in DefaultColormap?
        }
        // Note: here we assume X gives us an ordered list from 0x1 to 0x10...0
        else if (plane_masks[0] != 0x1) { // we don't have the LSB

            // Free the useless cells
            planes = 0x0;
 
            // Build the Or of all allocated planes
            for (index=0; index < new_num_planes; index++) {
                planes |= plane_masks[index];
            }   
            XFreeColors(xDisplay, xCmap, &pixel, 1, planes);

            // TODO: what if we can't get the lowest planes: error processing?
            //       or live with shared colorcells in DefaultColormap?
        }   

        // Set the colormap window attribute
        XSetWindowColormap(xDisplay, xWindow, xCmap);
    }
    else {
            colormapOwner = XGLI_X_CMAP_SHARED;
    }

    xNplanes = new_num_planes;

    // Grab the colormap
    if (dgaToken == 0) grabColormap();

    // Release the old pixel mapping array
    XGLI_DELETE_ARRAY(pixelMapping);

    xNcells  = 1<<new_num_planes;
    // Allocate and set the new pixel mapping array
    pixelMapping = new Xgl_usgn32[xNcells];
    for (index = 0; index < xNcells; index++) {
        pixelMapping[index] = pixel++;
    }

    // Copy the plane mask 
    xPlaneMask = 0x0;
    for (index = 0; index < new_num_planes; index++) 
        xPlaneMask |= plane_masks[index];

    delete [] plane_masks;
}


//
// This routine is intended to install the colors in the hardware CLUT.
//
void XglCmapDrawable::installColors(Xgl_usgn32 num_colors)
{
    Xgl_usgn32                i;
    XglCmap::Xgli_rgb_ushort* rgb_ushort;

    if (XglXServer::isXServerMode()) {
        return;
    }

    // TODO: if we want to optimize and avoid the loading of the rgb
    //       values, then cmap must own both red/green/blue and xColors ...

    switch (xVisual->c_class) {
    case PseudoColor:
        rgb_ushort = cmap->getRgb();

        // If grabbed
        if (dgaCmap) {
            if (num_colors != xNcolors) {
                XGLI_DELETE_ARRAY(red);
                xNcolors = num_colors;
                red = new unsigned char[3 * xNcolors];
                if (red == NULL) {
                    // TODO: error processing
                    return;
                }
                green   = &red[xNcolors];
                blue    = &red[2 * xNcolors];
            }

            // Fill in the colors
	    for (i = 0; i < xNcolors; i++) {
	        red[i]   = (char)(rgb_ushort[i].red>>8);
	        green[i] = (char)(rgb_ushort[i].green>>8);
	        blue[i]  = (char)(rgb_ushort[i].blue>>8);
            }
            dga_cm_put(dgaCmap, (int)pixelMapping[0], (int)xNcolors,
                       red, green, blue);
        }
        else if (colormapOwner != XGLI_X_CMAP_APPLIC) { // use Xlib
            // Reallocate xColors array if size is different
            if (num_colors != xNcolors) {
                XGLI_DELETE_ARRAY(xColors);
                xNcolors = num_colors;
                xColors = new XColor[xNcolors];
                if (xColors == NULL) {
                    // TODO: error processing
                    return;
                }
            }

            // Fill in the colors
	    for (i = 0; i < xNcolors; i++) {
	        xColors[i].pixel = pixelMapping[i];
	        xColors[i].red   = rgb_ushort[i].red;
	        xColors[i].green = rgb_ushort[i].green;
	        xColors[i].blue  = rgb_ushort[i].blue;
	        xColors[i].flags = DoRed | DoGreen | DoBlue;
	    }
	    XStoreColors(xDisplay, xCmap, xColors, (int)xNcolors);
	    XSync(xDisplay, 0); // we can't just flush ...
        }
        break;
    case StaticColor:
        break;
    default:
        break;
    }
}


