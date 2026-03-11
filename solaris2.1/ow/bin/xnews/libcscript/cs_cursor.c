#ident "@(#)cs_cursor.c	24.21 92/02/14 LIBCSCRIPT SMI"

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


#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>

/*
 * cursors
 *
 * There is a single active cursor, TheCursor, which is set by
 * cs_cursoris().
 *
 * A cursor object describes the appearance of a cursor.
 *
 * Information about the active cursor is cached.  Elements of the
 * cache are updated when:
 *
 *   The cursor is enabled or disabled.
 *   The cursor image is put in, or taken out.
 *   The cursor moves.
 *   The cursor is recolored.
 *   The cursor moves to a new screen.
 *   A new cursor becomes active.
 *
 * The above list is roughly in order of amount of cache to be updated.
 * Moving the cursor updates less cache than moving the cursor to a
 * new screen.
 */

#include "cv_common.h"
#include <cscript/cscript.h>
#include <cscript/cs_psfont.h>		/* includes cs_font.h */
#include <cscript/cs_canvas.h>
#include <cscript/cs_context.h>
#include <cscript/cs_screene.h>
#include <graphics/sh_scr_dev.h>
#include "textrend.h"

#define RasterCacheSize 6

extern void cv_setfont ();
extern void osi_setinitiallocation();

int	cursor_really_remove; /* Used to tell to HW cursor devices during */
			      /* RemoveCursor calls to REALLY remove the  */
			      /* image */
			      /* REMIND: Add to RemoveCursor calling sequence */

static CURSOR  TheDefaultCursor = NULL; /* Just in case... */
       CURSOR  TheCursor = NULL;	/* The active cursor. */
static RASTER  TheScreen = NULL; 	/* The screen we are roaming on. */
static SCREENINFO  TheScreenInfo = NULL; 	/* The screene we are roaming on. */
static RCANVAS TheCanvas = NULL;
static RCANVAS TheRootCanvas = NULL;

static REF  GrabCursor;
static REF  GrabCanvas;

static int CursorX = 16;	/* Cursor position. */
static int CursorY = 16;
static int CursorW = 0;
static int CursorH = 0;
static int CursorHotX = 0;
static int CursorHotY = 0;

static enum CursorState {
    Enabled, Disabled
} TheState = Disabled;

static enum CursorImageState {
    Is_In, Is_Out, Is_Wanted
} TheImage = Is_Out;

static int cursorNeedsClues = 1;

#define CursorIsEnabled()	(TheState == Enabled)
#define CursorIsDisabled()	(TheState == Disabled)

void cv_setTheCursorColor();


/*
 * createcursor() -- create a basic cursor object.
 *
 * REMIND: this routine should be rewritten to accept only 2 rasters.
 */

static REF
createcursor (image, image_x, image_y, mask, mask_x, mask_y, foreground,
	      	background, origImageRas, origMaskRas)
  register GLYPH image, mask;
  register int image_x, image_y, mask_x, mask_y;
  register struct packedcolor* foreground;
  register struct packedcolor* background;
  RASTER origImageRas, origMaskRas;
{
    RASTER imageRas, maskRas;
    REF cursorref;
    register CURSOR cursor;
    int w, h, diffhotx, diffhoty;
    POINT p, q;
    COORD_2D coord;
    static CONTEXT ctx;
    static RASTER tempRaster;
    GLYPH_REF glyphRef[3];
    int hotx, hoty;

    if (ctx == 0) {
	tempRaster = Create_Raster(RAS_MEMORY, 0);

	Set_Raster(tempRaster, RAS_DIM, Coord_2D(&coord, 1, 1));
	Set_Raster(tempRaster, RAS_DEPTH, 1);
	ctx = Create_Context(CTX_GENERIC, tempRaster);
    }

    cursorref = pnew(NO_POOL, cursor_type, 0);
    cursor = (CURSOR)(entity_addr(cursorref));
    errorif(cursor == NULL);

    cursor->image.glyph = image;
    zero_ref(cursor->image.font);
    cursor->image.charindex = 0;
    cursor->image.hotspot_x = image_x;
    cursor->image.hotspot_y = image_y;

    cursor->mask.glyph = mask;
    zero_ref(cursor->mask.font);
    cursor->mask.charindex = 0;
    cursor->mask.hotspot_x = mask_x;
    cursor->mask.hotspot_y = mask_y;

    cursor->foreground = *foreground;
    cursor->background = *background;

    diffhotx = mask_x > image_x ? mask_x - image_x : image_x - mask_x;
    diffhoty = mask_y > image_y ? mask_y - image_y : image_y - mask_y;
    
    w = max(Get_Glyph(image, GLYPH_WIDTH), Get_Glyph(mask, GLYPH_WIDTH))
        + diffhotx;
    h = max(Get_Glyph(image, GLYPH_HEIGHT), Get_Glyph(mask, GLYPH_HEIGHT))
        + diffhoty;

    if (w == 0 || h == 0) /* if the mask or image is empty make it 1x1 */
	w = h = 1;

    cursor->cursor = Create_Cursor();
    imageRas = Create_Raster(RAS_MEMORY, 0);
    Set_Raster(imageRas, RAS_DEPTH, 1);
    Set_Raster(imageRas, RAS_DIM, Coord_2D(&coord, w, h));
    maskRas = Create_Raster(RAS_MEMORY, 0);
    Set_Raster(maskRas, RAS_DEPTH, 1);
    Set_Raster(maskRas, RAS_DIM, Coord_2D(&coord, w, h));
    
    cv_setTheCursorColor();
 
    Set_Context(ctx, CTX_RASTER, imageRas);
    Clear_Context(ctx);
    
    if (origImageRas) {
        Set_Context(ctx, CTX_RASTER_PEN, Point_I2D(&p, 0, 0));
        Display_Raster (origImageRas, ctx, 0);
    } else if (image != &EmptyGlyph) {
	glyphRef[0].gr_glyph = image;
	glyphRef[0].gr_x = image_x > mask_x ? 0 : mask_x - image_x;
	glyphRef[0].gr_y = image_y > mask_y ? 0 : mask_y - image_y;
	Poly_Glyph(ctx, glyphRef, 1, Point_I2D(&p, 0, 0),
	    Point_I2D(&q, w, h), 0);
    }
    
    Set_Context(ctx, CTX_RASTER, maskRas);
    Clear_Context(ctx);
     
    /* Make sure the image shows through ... is this right? REMIND */

    if (origImageRas) {
        Set_Context(ctx, CTX_RASTER_PEN, Point_I2D(&p, 0, 0));
        Display_Raster (origImageRas, ctx, 0);
    } else if (image != &EmptyGlyph) {
	Poly_Glyph(ctx, glyphRef, 1, Point_I2D(&p, 0, 0),
	    Point_I2D(&q, w, h), 0);
    }

    if (origMaskRas) {
        Set_Context(ctx, CTX_RASTER_PEN, Point_I2D(&p, 0, 0));
        Display_Raster (origMaskRas, ctx, 0);
    } else if (mask != &EmptyGlyph) {
	glyphRef[0].gr_glyph = mask;
	glyphRef[0].gr_x = mask_x > image_x ? 0 : image_x - mask_x;
	glyphRef[0].gr_y = mask_y > image_y ? 0 : image_y - mask_y;
	Poly_Glyph(ctx, glyphRef, 1, Point_I2D(&p, 0, 0),
	    Point_I2D(&q, w, h), 0);
    }

    /* Set the hot spot */
    if(cursor->mask.hotspot_x > cursor->image.hotspot_x)
	hotx = cursor->mask.hotspot_x;
    else
	hotx = cursor->image.hotspot_x;
    if (cursor->mask.hotspot_y > cursor->image.hotspot_y)
	hoty = cursor->mask.hotspot_y;
    else
	hoty = cursor->image.hotspot_y;
    Set_Cursor(cursor->cursor, CURS_HOT_SPOT, Coord_2D(&coord, hotx, hoty));
    
    Set_Context(ctx, CTX_RASTER, tempRaster);
    
    Set_Cursor(cursor->cursor, CURS_IMAGE_RASTER, imageRas);
    Set_Cursor(cursor->cursor, CURS_MASK_RASTER, maskRas);
    Set_Cursor(cursor->cursor, CURS_GRAB_PAGE, 0);
    Destroy_Raster(imageRas);
    Destroy_Raster(maskRas);
    
    return(cursorref);
}

/*
 * Build and return a default cursor.
 *
 * REMIND: when createcursor() is fixed, fix this routine as well.
 */

#include "defcursor.h"

static CURSOR
createDefaultCursor()
{
    COORD_2D coord;
    int align;
    GLYPH image, mask;
    RASTER imageRas = Create_Raster(RAS_MEMORY, 0);
    RASTER maskRas = Create_Raster(RAS_MEMORY, 0);
    REF cursorref;
    static struct packedcolor blackColor = { 0, 0, 0, 0 };
    static struct packedcolor whiteColor = { 0, 255, 255, 255 };

    if (imageRas == 0 || maskRas == 0)
	return 0;

    Set_Raster(imageRas, RAS_DEPTH, 1);
    Set_Raster(imageRas, RAS_ORG, Coord_2D(&coord, 0, 0));
    Set_Raster(imageRas, RAS_DIM, Coord_2D(&coord,
		DEFAULT_CURSOR_IMAGE_WIDTH,
		DEFAULT_CURSOR_IMAGE_HEIGHT));

    Set_Raster(maskRas, RAS_DEPTH, 1);
    Set_Raster(maskRas, RAS_ORG, Coord_2D(&coord, 0, 0));
    Set_Raster(maskRas, RAS_DIM, Coord_2D(&coord,
		DEFAULT_CURSOR_MASK_WIDTH,
		DEFAULT_CURSOR_MASK_HEIGHT));

    Write_Raster(imageRas, defaultCursorImageData, RAS_DEPTH_1|RAS_ALIGN_16);
    Write_Raster(maskRas, defaultCursorMaskData, RAS_DEPTH_1|RAS_ALIGN_16);

    /* optimize alignment for rendering speed */
    align = max(DEFAULT_CURSOR_IMAGE_WIDTH, DEFAULT_CURSOR_MASK_WIDTH) <= 16 ?
	RAS_ALIGN_16 : RAS_ALIGN_32;
    
    image = Create_Glyph(RAS_DEPTH_1 | align,
			 DEFAULT_CURSOR_IMAGE_WIDTH,
			 DEFAULT_CURSOR_IMAGE_HEIGHT);
    mask = Create_Glyph(RAS_DEPTH_1 | align,
			DEFAULT_CURSOR_MASK_WIDTH,
			DEFAULT_CURSOR_MASK_HEIGHT);

    Set_Glyph(image, GLYPH_RASTER, imageRas);
    Set_Glyph(mask, GLYPH_RASTER, maskRas);

    cursorref = createcursor(image,
			     DEFAULT_CURSOR_IMAGE_X, DEFAULT_CURSOR_IMAGE_Y,
			     mask,
			     DEFAULT_CURSOR_MASK_X, DEFAULT_CURSOR_MASK_Y,
			     &blackColor, &whiteColor,
			     imageRas, maskRas);

    
			    
    if (is_ref_zero(cursorref))
	return 0;
    else
	return (CURSOR) entity_addr(cursorref);
}


/*
** Inform Shapes of the latest client-requested cursor colors.  
** 
** Shapes will approximate the cursor color as best it can 
** depending on the characteristics of the device.
**
** On hardware which provides an indexed color cursor, this might result
** in the cursor being redrawn with a pixel value relative to the
** current raster colormap.  
**
** On hardware which provides direct color cursor, this will simply
** result in the hardware cursor color registers being changed.
**
** On hardware with a bi-level cursor, the requested colors will
** be converted to gray levels using the NTSC conversion formula
** and then threshholded to get a binary pixel value.
*/

void
cv_setTheCursorColor ()

{
    COLOR 		colors[2];

    if (!TheCursor)
	return;

    /* convert requested foreground and background colors to Shapes direct colors */
    Color_RGB_8bit(&colors[0], TheCursor->foreground.red, TheCursor->foreground.green, 
			TheCursor->foreground.blue);
    Color_RGB_8bit(&colors[1], TheCursor->background.red, TheCursor->background.green, 
			TheCursor->background.blue);

    /* set both cursor colors at the same time */
    Set_Cursor(TheCursor->cursor, CURS_COLORS, colors);
}


/*
 * moveCursor()
 *
 * Note the new position of the cursor.  Update the position cache if
 * there is an active cursor.  This allows you to specify the initial
 * position of a cursor.
 */
static void
moveCursor(x, y)
  register int x, y;
{
    CursorX = x;
    CursorY = y;
}

/*
 * REMIND: This routine should be rewritten to build rasters to hand to
 * creatcursor().
 */

REF
cs_createglyphcursor (gcref, image_psfont, mask_psfont, image_char, mask_char,
		      foreground, background)
  REF 	gcref, image_psfont, mask_psfont;
  register unsigned short image_char, 
			  mask_char;
  register struct packedcolor* foreground;
  register struct packedcolor* background;
{
    struct wglyph* image_wglyph;
    struct wglyph* mask_wglyph;
    REF 	   cursorref,
    		   image_font, 			/* cs_font types */
		   mask_font;
    CURSOR	   cursor;
    CALC_INFO      ci;
    int		   image_x, image_y;
    int		   mask_x, mask_y;
    PSFONT         psf;
    FONTFAMILY     ff;
    GRAPHICS_CONTEXT gc = (GRAPHICS_CONTEXT) (entity_addr(gcref));
    extern int		cachelimit;
    int			oldcachelimit = cachelimit;
    POINT_F2D	transpt;


    /* 
     * Get the image font and glyph
     */
    psf = (PSFONT) (entity_addr(image_psfont));
    ff = (FONTFAMILY) (entity_addr(psf->family));
    image_font = fontfamily_concretefont(ff, psf, gc, (COMPFONT) 0);

    if (psf->remap && image_char > 255)
	return NULLREF;

    ci.rootfont = psf;
    ci.curfont = ci.rootfont;

    cachelimit = 0x7fffffff;
    font_get_mapped_wglyph(image_wglyph, ((FONT)(entity_addr(image_font))),
			   &ci, image_char, psf->remap, 0, 0, 0,
			   BC_WIDTH_AND_SIZE_ONLY);
    cachelimit = oldcachelimit;

    if (image_wglyph == &cv_EmptyWGlyph ||
	image_wglyph->glyph == 0)
	return(NULLREF);

    image_x = image_wglyph->origin.x;
    image_y = image_wglyph->origin.y;

    if (gc && !psf->simplescale) {
	transpt.t = PT_MOVEREL_F2D;
	transpt.x = psf->matrix[2][0];
	transpt.y = psf->matrix[2][1];
	Point_Transform(gc_get_transform(gc), &transpt);
	image_x -= irint(transpt.x);
	image_y += irint(transpt.y);
    }

    /* 
     * Get the mask font and glyph
     */
    psf = (PSFONT) (entity_addr(mask_psfont));
    ff = (FONTFAMILY) (entity_addr(psf->family));
    mask_font = fontfamily_concretefont(ff, psf, gc, (COMPFONT) 0);

    if (psf->remap && mask_char > 255)
	return NULLREF;

    ci.rootfont = psf;
    ci.curfont = ci.rootfont;

    cachelimit = 0x7fffffff;
    font_get_mapped_wglyph(mask_wglyph, ((FONT)(entity_addr(mask_font))),
			   &ci, mask_char, psf->remap, 0, 0, 0,
			   BC_WIDTH_AND_SIZE_ONLY);
    cachelimit = oldcachelimit;

    if (mask_wglyph == &cv_EmptyWGlyph ||
	mask_wglyph->glyph == 0)
	return(NULLREF);


    mask_x = mask_wglyph->origin.x;
    mask_y = mask_wglyph->origin.y;

    if (gc && !psf->simplescale) {
	transpt.t = PT_MOVEREL_F2D;
	transpt.x = psf->matrix[2][0];
	transpt.y = psf->matrix[2][1];
	Point_Transform(gc_get_transform(gc), &transpt);
	mask_x -= irint(transpt.x);
	mask_y += irint(transpt.y);
    }

    /*
     * Make the cursor 
     */
    cursorref = createcursor (image_wglyph->glyph, image_x, image_y,
			      mask_wglyph->glyph, mask_x, mask_y,
			      foreground, background, (RASTER)0, (RASTER)0);

    errorif (is_ref_zero(cursorref));
    cursor = (CURSOR)(entity_addr(cursorref));

    incref (image_psfont);
    incref (image_font);
    incref (mask_psfont);
    incref (mask_font);

    cursor->image.psfont    = image_psfont;
    cursor->image.font      = image_font;
    cursor->image.charindex = image_char;

    cursor->mask.psfont    = mask_psfont;
    cursor->mask.font      = mask_font;
    cursor->mask.charindex = mask_char;

    return cursorref;
}

#ifndef NEWS_ONLY
/*
 * REMIND: this routine should be rewritten to not create glyphs (!) but
 * to simply call createcursor().
 */

REF
cs_createrastercursor(image_rastref, mask_rastref, fg, bg, hot_x, hot_y, 
    width, height)
	REF			image_rastref, mask_rastref;
	register struct packedcolor	*fg;
	register struct packedcolor	*bg;
	register int			hot_x, hot_y, width, height;
{
	REF	cursor;
	FAST GLYPH	image, mask;
	FAST int	align;

	/* optimize alignment for rendering speed */
	align = width <= 16 ? RAS_ALIGN_16 : RAS_ALIGN_32;

	image = Create_Glyph(RAS_DEPTH_1 | align, width, height);
	mask = Create_Glyph(RAS_DEPTH_1 | align, width, height);

	Set_Glyph(image, GLYPH_RASTER, 
		canvas_get_retainedpart(ocanvas_of(image_rastref)));
	Set_Glyph(mask, GLYPH_RASTER, 
		canvas_get_retainedpart(ocanvas_of(mask_rastref)));

	cursor = createcursor (image, hot_x, hot_y, mask, hot_x, hot_y,
		 fg, bg,
		 canvas_get_retainedpart(ocanvas_of(image_rastref)),
		 canvas_get_retainedpart(ocanvas_of(mask_rastref)));

	return cursor;
}
#endif

void
cv_cursorin ()
{
    COORD_2D coord;
    int x, y;

    if (TheRootCanvas) {
    	x = CursorX - canvas_get_x(TheRootCanvas);
    	y = CursorY - canvas_get_y(TheRootCanvas);
    } else {
    	x = CursorX;
    	y = CursorY;
    }

    if (CursorIsDisabled () || TheCursor == NULL) {
	TheImage = Is_Wanted;
	return;
    }
    cv_overlaysup ();
    Set_Cursor (TheCursor->cursor, CURS_ORG,
        Coord_2D(&coord, x - CursorHotX, y - CursorHotY));
    TheImage = Is_In;
}

void
cv_cursorout ()
{
    if (TheCursor) {
        cv_overlaysdown();
        Set_Cursor(TheCursor->cursor, CURS_RASTER, 0);
        Set_Cursor(TheCursor->cursor, CURS_RASTER, TheScreen);
    }
    TheImage = Is_Out;
}

static void
setTheCanvas (canvas)
  register RCANVAS canvas;
{
    TheCanvas = canvas;

    if (canvas != NULL) {
	register SCREENINFO screen;

	screen = canvas->screeninfo;
	assert(screen);
	TheScreen = screen->display;
	TheScreenInfo = screen;
	TheRootCanvas = rcanvas_of(screen->canvases);
    }
}


static void
setTheCursor (cursor)
  register CURSOR cursor;
{
    REF cref;
    enum CursorState oldState = TheState;

    if (cursor != NULL) {
        assign_ref(cref, (ENTITY *)cursor);
	incref(cref);
    }

    /* remember the signal handlers!!! */

    TheState = Disabled;

    if (TheCursor != NULL) {
        cv_overlaysdown();
	Set_Cursor(TheCursor->cursor, CURS_RASTER, 0);
	TheImage = Is_Out;
  	assign_ref(cref, (ENTITY *)TheCursor);
        TheCursor = NULL;
	decref(cref);
    }

    assert(TheState == Disabled && TheCursor == NULL);

    if (cursor != NULL) {
        int diffhotx;
        int diffhoty;

        TheCursor = cursor;
        cv_overlaysdown();
        cv_setTheCursorColor();
        Set_Cursor(TheCursor->cursor, CURS_RASTER, TheScreen);

	diffhotx = cursor->mask.hotspot_x > cursor->image.hotspot_x ?
	    cursor->mask.hotspot_x - cursor->image.hotspot_x :
	    cursor->image.hotspot_x - cursor->mask.hotspot_x;
	diffhoty = cursor->mask.hotspot_y > cursor->image.hotspot_y ?
	    cursor->mask.hotspot_y - cursor->image.hotspot_y :
	    cursor->image.hotspot_y - cursor->mask.hotspot_y;

        CursorW = max(Get_Glyph(cursor->image.glyph, GLYPH_WIDTH),
                      Get_Glyph(cursor->mask.glyph, GLYPH_WIDTH))
                  + diffhotx;
        CursorH = max(Get_Glyph(cursor->image.glyph, GLYPH_HEIGHT),
                      Get_Glyph(cursor->mask.glyph, GLYPH_HEIGHT))
                  + diffhoty;

	if (cursor->mask.hotspot_x > cursor->image.hotspot_x)
	    CursorHotX = cursor->mask.hotspot_x;
	else
	    CursorHotX = cursor->image.hotspot_x;

	if (cursor->mask.hotspot_y > cursor->image.hotspot_y)
	    CursorHotY = cursor->mask.hotspot_y;
	else
	    CursorHotY = cursor->image.hotspot_y;

        cursorNeedsClues = Get_Cursor(cursor->cursor, CURS_NEEDS_CUES);
    }

    TheState = oldState;
    cv_cursorin();
}

/* 
 * Return non-zero if cv is descended from parent. 
 */
static int
descendedfrom (cv, parent)
  register RCANVAS cv,
  		   parent;
{
    while (cv)
	if (rcanvas_of(canvas_get_parent(cv)) == parent)
	    return 1;
	else
	    cv = rcanvas_of(canvas_get_parent(cv));

    return 0;
}

static CURSOR
cursorforcanvas (cv)
  register RCANVAS cv;
{
    CURSOR cvCursor = NULL;

    /* Find a cursor.  Ask parents for help. */
    while (cv && !cvCursor) {
	cvCursor = (CURSOR)(entity_addr(canvas_get_cursor(cv)));
	cv = rcanvas_of(canvas_get_parent(cv));
    }
    if (cvCursor)
	return cvCursor;
    else if (TheDefaultCursor)
	return TheDefaultCursor;
    else
	return (TheDefaultCursor = createDefaultCursor());
}


void
cursorisincanvas (newCanvas)
  register RCANVAS newCanvas;
{
    register CURSOR newCursor;
    register RCANVAS grabCanvas;

    if (!is_ref_zero(GrabCursor))
	newCursor = (CURSOR) entity_addr(GrabCursor);
    else if (!is_ref_zero(GrabCanvas)) {
	grabCanvas = (RCANVAS) entity_addr(GrabCanvas);
	if (newCanvas == grabCanvas || descendedfrom (newCanvas, grabCanvas))
	    newCursor = cursorforcanvas(newCanvas);
	else
	    newCursor = cursorforcanvas(grabCanvas);
    } else
	newCursor = cursorforcanvas(newCanvas);

    if (newCanvas != TheCanvas)
	setTheCanvas (newCanvas);

    if (newCursor != TheCursor)
	setTheCursor (newCursor);

    cs_enablecursor();
}	

/*
 * REMIND: horrible, horrible, hack.
 */

void
cs_setinitialcursorpos(x, y)
    register int x, y;
{
    osi_setinitiallocation(x, y);
    moveCursor(x, y);
    cv_cursorin();
}

void
cs_movecursor (x, y)
  register int x, y;
{
    if (x == CursorX && y == CursorY)
        return;
    moveCursor (x, y);
    cv_cursorin();
}

cs_updatecursor(x, y)
  register int x, y;
{
    x += CursorX;
    y += CursorY;

    moveCursor (x, y);
    cv_cursorin();
}


/*
 * This routine is used by the sigio handler to move the cursor during
 * interrupt.  Set_Cursor is called w/ CURS_UPDATE, instead of CURS_ORG.
 * The main difference between the two operators is that CURS_UPDATE
 * requires that the cursor arguement passed is a visible cursor, so
 * Shapes doesn't have to worry about allocating memory for it. During
 * interrupt routine, allocating memory may cause problems if the
 * memory allocator is not reentrant.
 */
int
cs_movecursor_in_interrupt(x,y)
int	x,y;
{
    COORD_2D	coord;
    int		x_physical, y_physical; /* SEVANS */

    if (x == CursorX && y == CursorY || CursorIsDisabled() || TheCursor == NULL)
        return 0;
    moveCursor (x, y); 
    if (TheRootCanvas) {
    	x_physical = CursorX - canvas_get_x(TheRootCanvas);
    	y_physical = CursorY - canvas_get_y(TheRootCanvas);
    } else {
    	x_physical = CursorX;
    	y_physical = CursorY;
    }
    Get_Error();		/* clear */
    Set_Cursor (TheCursor->cursor, CURS_UPDATE,
        Coord_2D(&coord, x_physical - CursorHotX, y_physical - CursorHotY));
    TheImage = Is_In; 
    if (Get_Error() > 0) {
	return -1;
    } else {
	return 0;
    }
}

void
cs_disablecursor ()
{
    if (TheCursor) {
        cv_overlaysdown();
	cursor_really_remove = 1;	/* See comment at definition above */
	Set_Cursor(TheCursor->cursor, CURS_RASTER, 0);
	cursor_really_remove = 0;
    }
    TheImage = Is_Out;
    TheState = Disabled;
}

void
cs_enablecursor ()
{
    TheState = Enabled;
    if (TheCursor) {
        cv_overlaysdown();
	cv_setTheCursorColor();
	Set_Cursor(TheCursor->cursor, CURS_RASTER, TheScreen);
    }
    cv_cursorin ();
}

void
cs_getcursorpos (x, y)
  register int* x;
  register int* y;
{
    *x = CursorX;
    *y = CursorY;
}

void
cs_setcanvascursor (canvas, cursor)
  REF canvas;
  REF cursor;
{
    register RCANVAS cv;

    assert (!is_ref_zero(canvas));

    cv = rcanvas_of(canvas);

    if (!is_ref_zero(cursor))
	incref (cursor);
    if (!is_ref_zero(canvas_get_cursor(cv)))
	decref(canvas_get_cursor(cv));
    canvas_set_cursor(cv, cursor);

    /* If this canvas is the current canvas, or the current canvas is */
    /* descended from this canvas, we may need a new cursor image. */

    if (cv == TheCanvas || descendedfrom (TheCanvas, cv))
	cursorisincanvas (TheCanvas);
    return;
}

void
cs_recolorcursor (cursor, foreground, background)
  REF		       cursor;
  register struct packedcolor* foreground;
  register struct packedcolor* background;
{
    register CURSOR c;

    assert(!is_ref_zero(cursor));
    c = (CURSOR)(entity_addr(cursor));

    c->foreground = *foreground;
    c->background = *background;
    if (TheCursor == c) 
	cv_setTheCursorColor();
}


REF
cs_getcanvascursor (cvref)
  REF cvref;
{
    assert (!is_ref_zero(cvref));

    return canvas_get_cursor(rcanvas_of(cvref));
}

void
cs_grabcursor (cursor, cv)
  REF cursor, cv;
{

    /*
     * Note: grabcursor may be called repeatedly
     *       without calling releasecursor
     */


    if (!is_ref_zero(cursor))
	incref(cursor);
    if (!is_ref_zero(GrabCursor)) {
	decref(GrabCursor);		/* fix refcount of replaced cursor */
	zero_ref(GrabCursor);
    }
    GrabCursor = cursor;

    if (!is_ref_zero(cv))
	incref(cv);
    if (!is_ref_zero(GrabCanvas)) {
	decref(GrabCanvas);		/* fix refcount of replaced canvas */
	zero_ref(GrabCanvas);
    }
    GrabCanvas = cv;

    cursorisincanvas (TheCanvas);
}

void
cs_releasecursor ()
{
    if (!is_ref_zero(GrabCursor)) {
	decref(GrabCursor);
	zero_ref(GrabCursor);
    }

    if (!is_ref_zero(GrabCanvas)) {
	decref(GrabCanvas);
	zero_ref(GrabCanvas);
    }

    cursorisincanvas(TheCanvas);
}


/*
 * cs_getcursorinfo()
 *
 * 	Return information about a cursor object.
 *	Does not add references to any of the cursor's components.
 */
void
cs_getcursorinfo (cursor, imagepsfont, imagechar, maskpsfont, maskchar)
  REF 	  cursor;
  register REF 	  *imagepsfont;
  register unsigned short  *imagechar;
  register REF 	  *maskpsfont;
  register unsigned short  *maskchar;
{
    register CURSOR c;

    assert(!is_ref_zero(cursor));

    c = (CURSOR)(entity_addr(cursor));

    *imagepsfont = c->image.psfont;
    *imagechar   = c->image.charindex;

    *maskpsfont  = c->mask.psfont;
    *maskchar    = c->mask.charindex;
}

/*
 * cs_getcursorcolors()
 *
 *	Return a cursor's image and mask colors.
 */
void
cs_getcursorcolors (cursor, imagecolor, maskcolor)
  REF 		       cursor;
  register struct packedcolor* imagecolor;
  register struct packedcolor* maskcolor;
{
    assert(!is_ref_zero(cursor));

    *imagecolor = ((CURSOR)(entity_addr(cursor)))->foreground;
    *maskcolor  = ((CURSOR)(entity_addr(cursor)))->background;
}

int
cs_cursor_is_around()
{
    if (TheCursor == NULL)
	return 0;
    else
	return 1;
}

initialize_cs_cursor()
{

}
