#ident "@(#)cs_color.c	24.16 91/07/06 LIBCSCRIPT SMI"

/*
 *   ----------------------------------------------------------------- 
 *          Copyright (C) 1986,1991  Sun Microsystems, Inc
 *                      All rights reserved. 
 *            Notice of copyright on this source code 
 *            product does not indicate publication. 
 *   
 *                    RESTRICTED RIGHTS LEGEND: 
 *   Use, duplication, or disclosure by the Government is subject 
 *   to restrictions as set forth in subparagraph (c)(1)(ii) of 
 *   the Rights in Technical Data and Computer Software clause at 
 *   DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
 *   FAR Supplement. 
 *   ----------------------------------------------------------------- 
 */


/*
 * NeWS color operators
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>  

#include <X11/X.h>
#include <X11/Xproto.h>
#include "cv_common.h"
#include <cscript/cscript.h>
#include <cscript/cs_context.h>
#include <cscript/cs_screene.h>
#include "colortbl.inc"

#include <cscript/cs_cmapst.h>
#include <cscript/cs_canvas.h>

/* -  P U B L I C  - */


void        cv_setrgbcolor();
void        cs_setrgbcolor();

void        cs_sethsbcolor();

void        cs_setgray();

struct packedcolor cs_currentcolor();
double      cs_currentgray();

void        cs_currentrgbcolor();
void        cs_currenthsbcolor();


/*
 * Returns true if 'color' will be different than the current color
 * when it is displayed using the current graphics context.   The
 * test takes into account the characteristics o the current device
 * and graphics state values.  The standard PostScript boolean operator
 * eq can be used to compare colors without accounting for the
 * current device or graphics state.
 *
 * This routine simply finds the current 'actual color' by looking
 * up the gc foreground pixel in the colormap of the current canvas.
 * It then compares the actual color against the argument color for
 * equality.
 */

int
cs_contrastswithcurrent(gcref, color)
    REF gcref;
    struct packedcolor color;
{
    register GRAPHICS_CONTEXT gc = (GRAPHICS_CONTEXT) entity_addr(gcref);
    register OCANVAS cv = ocanvas_of(gc_get_canvas(gc));
    register COLORMAP 	cmap = cv->colormap;
    Pixel actualpix = gc_get_fgpixel(gc);
    xrgb actualcolor;

    QueryColors(cmap, 1, &actualpix, &actualcolor);

    assert(color.type == 0);

    return color_16to8(actualcolor.red)   != color.red
        || color_16to8(actualcolor.green) != color.green
            || color_16to8(actualcolor.blue)  != color.blue;
}


/* 
** The next two routines directly update the context frgd/bkgd pixels.
** They essentially do an "end around" setcolor.   To keep things
** consistent, the current frgd/bkgd colors are also updated with the
** color value that is currently in the current colormap (i.e. the colormap
** of the current canvas).   If there is no current colormap, the current
** frgd/bkgd colors remain unchanged.
*/

void
cs_setfgpixel (gcref, value)
REF	 	gcref;
unsigned long	value;

{
	GRAPHICS_CONTEXT gc = gc_ref(gcref);
    	OCANVAS 	 cv = ocanvas_of(gc_get_canvas(gc));
    	COLORMAP         cmap = cv ? cv->colormap : NULL;

	gc_set_fgpixel(gc, value);

	/* sync the current color */
	if (cmap) {
	    xrgb    rgb;

	    QueryColors(cmap, 1, &value, &rgb);
	    gc->fgcolor.red   = color_16to8(rgb.red);
            gc->fgcolor.green = color_16to8(rgb.green);
            gc->fgcolor.blue  = color_16to8(rgb.blue);
	}
}

void
cs_setbgpixel (gcref, value)
REF	 	gcref;
unsigned long	value;

{
	GRAPHICS_CONTEXT gc = gc_ref(gcref);
    	OCANVAS 	 cv = ocanvas_of(gc_get_canvas(gc));
    	COLORMAP         cmap = cv ? cv->colormap : NULL;

	gc_set_bgpixel(gc, value);

	/* sync the current color */
	if (cmap) {
	    xrgb    rgb;

	    QueryColors(cmap, 1, &value, &rgb);
	    gc->bgcolor.red   = color_16to8(rgb.red);
            gc->bgcolor.green = color_16to8(rgb.green);
            gc->bgcolor.blue  = color_16to8(rgb.blue);
	}
}


/* Make sure Shapes context reflects desired pixel value. */

void
cv_setcurfgpixel(gc, value)
    register GRAPHICS_CONTEXT gc;
    register long value;
{
    register CONTEXT ctx = gc_get_context(gc);
    COLOR       color;

    Set_Context(ctx, CTX_COLOR, Color_Index(&color, value));
}

void
cv_setcurbgpixel(gc, value)
    register GRAPHICS_CONTEXT gc;
    register long value;
{
    register CONTEXT ctx = gc_get_context(gc);
    COLOR       color;

    Set_Context(ctx, CTX_BACK_COLOR, Color_Index(&color, value));
}


/*
** Recalculates the current foreground or background pixel in
** the given graphics context based on the colormap of the
** current canvas.  It finds the closest matching color in this colormap
** to the color stored in the graphics context.
**
** The colors stored in the gc are the values BEFORE the transfer functions 
** have been applied.   The transfer function must be applied in the color 
** rendering step so it is applied in this routine just prior to updating the 
** pixel value.
**
** If 'frgd' is 1, the foreground pixel is recalculated, otherwise
** the background pixel is recalculated.
*/

void
cs_gc_update_pixel (gc, frgd)
GRAPHICS_CONTEXT gc;
int 		 frgd;	

{
    register int     red, green, blue;
    register OCANVAS cv;
    register Pixel   pixel;
    COLORMAP         cmap;

    if (frgd) {
        red   = gc->fgcolor.red;
        green = gc->fgcolor.green;
        blue  = gc->fgcolor.blue;
    } else {
        red   = gc->bgcolor.red;
        green = gc->bgcolor.green;
        blue  = gc->bgcolor.blue;
    }

    cv = ocanvas_of(gc_get_canvas(gc));
    cmap = cv ? cv->colormap : NULL;

    /* apply correct transfer function(s) */
    if (!is_ref_zero(gc->transfers) && cmap) {
	TRANSFERS   t = (TRANSFERS) entity_addr(gc->transfers);
        if (gray_visual(cmap->pVisual)) {
            /* note: NTSCgray(r,g,b) == r for achromatic colors */		
	    red = (red == green && green == blue) 
			? red
			: NTSCgray(red, green, blue);
	    red = t->gray[red];
	    green = blue = red;
        } else {
	    red   = t->red[red];
	    green = t->green[green];
	    blue  = t->blue[blue];
	}
    }

    pixel = cs_cmap_color_to_pixel(cmap, red, green, blue);

    if (frgd)
	gc_set_fgpixel(gc, pixel);
    else
	gc_set_bgpixel(gc, pixel);
}

#define SET_FRGD	0
#define SET_BKGD	1

/*
** Sets the current foreground or background color in the gc and updates 
** the appropriate pixel value depending on the current graphics context.
**
** The colors stored in the gc are the values BEFORE the transfer functions 
** have been applied.   The transfer function must be applied in the color 
** rendering step so it is applied in cs_gc_update_pixel just prior to 
** updating the pixel value.
**
** If the class of the visual of current canvas is static, this function
** resets the drawing function of the gc to DRAW.
*/

void
cv_setrgb8color(gc, red, green, blue, set_back)
    register GRAPHICS_CONTEXT gc;
    register int red,
                green,
                blue;
    register int set_back;	/* which color to set */
{
    /* restrict input color values to the valid range */
    if (red > 255)
	red = 255;
    if (red < 0)
	red = 0;
    if (green > 255)
	green = 255;
    if (green < 0)
	green = 0;
    if (blue > 255)
	blue = 255;
    if (blue < 0)
	blue = 0;

    /* store argument color values in graphics context */
    if (set_back) { 
        gc->bgcolor.red   = red;
        gc->bgcolor.green = green;
        gc->bgcolor.blue  = blue;
    } else {
        gc->fgcolor.red   = red;
        gc->fgcolor.green = green;
        gc->fgcolor.blue  = blue;
    }

    /* recalculate appropriate pixel value */
    cs_gc_update_pixel(gc, !set_back);

    /* 
    ** The use of setcolor cancels anything done with setrasteropcode.
    ** So here we set up the rop function to be compatible with normal 
    ** PostScript drawing.
    */
    { OCANVAS  cv = ocanvas_of(gc_get_canvas(gc));
      COLORMAP cmap = cv ? cv->colormap : NULL;

      if (cmap && static_visual(cmap->pVisual))
	  Set_Context(gc_get_context(gc), CTX_ROP, CTX_ROP_DRAW);
    }
}


#define iround(x) ((int)((x) + 0.5))

void
cs_setrgbcolor(gcref, red, green, blue)
    REF         gcref;
    double      red,
                green,
                blue;
{
    cv_setrgb8color((GRAPHICS_CONTEXT) (entity_addr(gcref)), 
		    iround(red * 255.0), iround(green * 255.0), 
		    iround(blue * 255.0), 0);
}


void
cs_sethsbcolor(gcref, hue, saturation, brightness)
    REF         gcref;
    double      hue,
                saturation,
                brightness;
{
    register GRAPHICS_CONTEXT gc;
    unsigned char red,
                green,
                blue;

    gc = (GRAPHICS_CONTEXT) (entity_addr(gcref));
    cv_frhsbtorgb8(fractf(hue), fractf(saturation), fractf(brightness),
							&red, &green, &blue);
    cv_setrgb8color(gc, (int) red, (int) green, (int) blue, SET_FRGD);
}

void
cs_setgray(gcref, level)
    REF         gcref;
    double      level;
{
    register GRAPHICS_CONTEXT gc;
    register int t;

    gc = (GRAPHICS_CONTEXT) (entity_addr(gcref));
    t = iround(level * 255.0);

    cv_setrgb8color(gc, t, t, t, SET_FRGD);
}


/*
 * Returns the current color as set by setcolor, setrgbcolor, or sethsbcolor.
 */

struct packedcolor
cs_currentcolor(gcref, isback)
    REF         gcref;
    int         isback;
{
    register GRAPHICS_CONTEXT gc;

    gc = (GRAPHICS_CONTEXT) (entity_addr(gcref));
    return (isback ? gc->bgcolor : gc->fgcolor);
}


/*
 * cs_currentrgbcolor -
 * 	NOTE that the colormap is an orphan field
 */
void
cs_currentrgbcolor(gcref, red, green, blue)
    REF         gcref;
    float      *red;
    float      *green;
    float      *blue;
{
    struct packedcolor color;

    color = cs_currentcolor(gcref, 0);
    assert(color.type == 0);
    *red = (int)color.red / 255.0;
    *green = (int)color.green / 255.0;
    *blue = (int)color.blue / 255.0;
}

/*
 * cs_currenthsbcolor -
 *	NOTE that the colormap is an orphan field
 */
void
cs_currenthsbcolor(gcref, hue, saturation, brightness)
    REF         gcref;
    float      *hue;
    float      *saturation;
    float      *brightness;
{
    struct packedcolor color;
    fract	frhue,
		frsaturation,
		frbrightness;

    color = cs_currentcolor(gcref, 0);
    assert(color.type == 0);
    cv_rgb8tofrhsb(color.red, color.green, color.blue,
		   &frhue, &frsaturation, &frbrightness);
    *hue = floatfr(frhue);
    *saturation = floatfr(frsaturation);
    *brightness = floatfr(frbrightness);
}

/*
 * cs_currentgray -
 *	NOTE that the colormap is an orphan field
 */
double
cs_currentgray(gcref)
    REF         gcref;
{
    struct packedcolor color;

    color = cs_currentcolor(gcref, 0);
    assert(color.type == 0);
    return(NTSCgray(color.red, color.green, color.blue) / 255.0);
}


struct packedcolor
cs_rgbcolor(red, green, blue)
    double      red,
                green,
                blue;
{
    struct packedcolor c;
    register int t;

    c.type = 0;
    t = iround(red * 255.0);
    if (t > 255)
	t = 255;
    if (t < 0)
	t = 0;
    c.red = t;
    t = iround(green * 255.0);
    if (t > 255)
	t = 255;
    if (t < 0)
	t = 0;
    c.green = t;
    t = iround(blue * 255.0);
    if (t > 255)
	t = 255;
    if (t < 0)
	t = 0;
    c.blue = t;
    return c;
}

struct packedcolor
cs_hsbcolor(hue, saturation, brightness)
    double      hue,
                saturation,
                brightness;
{
    struct packedcolor c;

    c.type = 0;
    cv_frhsbtorgb8(fractf(hue), fractf(saturation), fractf(brightness),
						    &c.red, &c.green, &c.blue);
    return c;
}

