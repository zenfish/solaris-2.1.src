#ident "@(#)canvas.c	24.38 92/07/24 LIBCSCRIPT SMI"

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
 * canvas initialization.
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>

#include <cscript/cscript.h>
#include <cscript/cs_screene.h>
#include <cscript/cs_canvas.h>
#include "cv_common.h"
#include <graphics/sh_class.h>
#include <X11/X.h>
#include <X11server/misc.h>			/* for MAXSCREENS */
#include <X11server/windowstr.h>	        /* for xcs_wid() */
#include <cscript/cs_cmapst.h>
#include <cscript/cs_transform.h>
#ifdef	OVERSCAN
#include <nucleus/overscan.h>
#endif	OVERSCAN
#ifdef NEWSPLATE
#include <graphics/rec_typ.h>
#endif /*NEWSPLATE */
#include <graphics/sh_GLOBAL.h>

int cv_set_colormap();

extern char *snoopcalloc();

extern RCANVAS	GlobalRoot;

extern int cv_addscreen();


/* 
** set by 'defdepth' device modifier.
**
** Causes the the default visual exported by the server to be of the given
** depth.  If there are multiple raster visuals with the same depth,
** the first one in the visual info list is chosen.
**
** NOTE: whether or not a certain depth can be specified as the default
** visual depends on the Shapes implementation, based on the 
** "allowable_default" field of the per-visual info.   Thus, Shapes
** device developers can choose to restrict the set of legal default
** visuals for a device.  One possible reason to do this would be
** to reduce the number of test configurations.
*/
extern int default_depth[];


/* 
** Set by the 'nifp' device modifier.  If true, disables the special
** code which makes top-level NeWS windows to inherit the static colormap,
** rather then their parent.  In other words, this option always forces
** inherit-from-parent.
*/
int news_inherit_from_parent[MAXSCREENS];

/* 
** Set cv's visual and colormap base on parent and whether it's
** an X11 or NeWS canvas.
*/

int
cv_inherit_visual(cv, parcv, xcanvas)
    RCANVAS	cv,
		parcv;
    int		xcanvas;
{
    COLORMAP	cmap;
    SCREENINFO  pScreen = parcv->screeninfo;

    /* 
    ** X11 canvases always inherit the colormap of their parent.
    ** This may cause the plane group of the canvas raster to change.
    **
    ** NeWS canvases also inherit their parent colormap, unless
    ** they are children of the root.  In this case they
    ** are assigned the static colormap.
    **
    ** The same holds true for the visual type.
    **
    ** Note: the 'grayvis' device modifier causes non-top-level NeWS canvases
    ** to inherit a colormap of class StaticGray, regardless of the "grayness"
    ** of the parent.
    */
    if (xcanvas || news_inherit_from_parent[pScreen->myNum] ||
	parcv != rcv_ref(pScreen->canvases)) {
        cmap = parcv->colormap;
    } else {
        /* Inherit the predefined static colormap of the same depth as the canvas */
	cmap = staticmaps_get_default(pScreen, canvas_get_visDepth(cv));
        assert(cmap);
    }

    /* set raster visual index to visual index of the colormap */
    Set_Raster(cv->screenpart, RAS_VISUAL_INDEX, cmap->pVisual->vindex);

    /* bind the visual and colormap */
    cv->pVisual = cmap->pVisual;
    return cv_set_colormap(cv, cmap);
}



/*
 * cv_init_canvas 
 *	Initializes information for a new rooted canvas that isn't
 *	related to depth.  Depth-related fields are set by the
 *	caller.
 */
void
cv_init_canvas(cv, parent, width, height, bw, xcanvas)
    RCANVAS    	cv,
		parent;
    int         width,
                height,
		bw,
		xcanvas;
{
    extern void cv_init_Xcanvas_transform();

    assert(parent);
    assert(width > 0);
    assert(height > 0);

    cv->width      = width;
    cv->height     = height;
    assign_ref(cv->opaqueparent, cv);
    cv->visibility = Totally_Obscured;
    cv->bitGravity = ForgetGravity;
    cv->winGravity = NorthWestGravity;
    cv->screeninfo = parent->screeninfo;

    Static_Shape(&cv->outerclip, SHAPE_GENERIC, 0);
    Box_Shape(&cv->outerclip, 0, 0, width, height);

    if (bw)
	cv->innerclip = Box_Shape(Create_Shape(SHAPE_GENERIC, 0),
		bw, bw, width - 2 * bw, height - 2 * bw);
    Static_Shape(&cv->visible, SHAPE_GENERIC, 0);
    if (xcanvas)
	cv_init_Xcanvas_transform(canvas_get_transform(cv), width,
	    height, bw);
    else
	cv_init_canvas_transform(canvas_get_transform(cv), width, height);

    {
	COORD_2D coord;
	RASTER r = Create_Raster(RAS_CHILD, (unsigned char *)
				 cv->screeninfo->display);
    	Set_Raster(r, RAS_DIM, Coord_2D(&coord, width, height));
	canvas_set_screenpart(cv, r);
	Set_Raster(r, RAS_CURSOR_OVERLAP, ~0);
    }
}


/*
 * cs_init_screen_canvas(cvref, device)
 *		Returns 1 for success; 0 for failure.
 */
int
cs_init_screen_canvas(cvref, device)
    REF		cvref;
    char       *device;
{

    SCREENINFO	screen;
    RCANVAS	cv;
    RASTER      deviceRaster,
                rootRaster;
    COORD_2D	coord;
    CONTEXT     scratch;
    COLOR	color;
    int         width,
                height;
    int		n;
    char	*fbname;
    int		null_fb = 0;
#ifdef NEWSPLATE
    int		record_fb = 0;
#endif /* NEWSPLATE */

    screen = (SCREENINFO) palloc(NO_POOL, sizeof *screen);
    memset((char *)screen, 0, sizeof(struct screeninfo));

    fbname = (char *)snoopcalloc("cs_init_screen_canvas", 1, strlen(device)+1);
    screen->fbname = fbname;

#ifndef	OVERSCAN
    /* device may be
     * "<fbname> [<left> <top> <width> <height>] [<screenpos>]"
     * the first screen is always the center.
     * if screenpos is not specified, the first available
     * position is used: left, right, top, bottom.
     * can't handle more than this for now, due to sunWindows
     * limitations.
     */
    n = sscanf(device, "%s %hD %hD %hD %hD %s", fbname,
	          &(screen->scrLeft), &(screen->scrTop),
		  &(screen->scrWidth), &(screen->scrHeight));

    if (n < 6)
#endif	OVERSCAN
	(void) sscanf(device, "%s", fbname);

    if (!strncmp(fbname, "nullframebuffer", sizeof("nullframebuffer")))
	null_fb++;
#ifdef NEWSPLATE
    if (!strncmp(fbname, "recordframebuffer", sizeof("recordframebuffer")))
        record_fb++;
#endif /* NEWSPLATE */

    if (!null_fb) {
    	VISUAL_INFO 	vinfo;
	PER_VISUAL_INFO	pvi;
	int		i;

	/*
   	** REMIND: use of displayInfo here is somewhat kludgey.
	** I wish I could think of a better way to do this...
	*/
	extern DisplayInfo displayInfo;
	int defdepth = default_depth[displayInfo.numScreens];

#ifdef NEWSPLATE
	if (record_fb) {
	    deviceRaster = Create_Raster(RAS_RECORD,
				    (unsigned char *)screen->fbname);
	    Set_Raster(deviceRaster, RAS_DEPTH, 1);
	    screen->scrHeight = screen->scrWidth = 1;
	} else {
#endif /*NEWSPLATE*/

            deviceRaster = Create_Raster(RAS_SCREEN,
				 (unsigned char *)screen->fbname);

            if (deviceRaster == NULL)
        	return(0);

            /* 
	    ** If depth of factory default visual was overridden on the command 
	    ** line, select first allowed default visual with requested depth and
	    ** make it the system default visual.
	    */
	    vinfo = (VISUAL_INFO)Get_Raster(deviceRaster, RAS_VISUAL_INFO);
	    screen->default_vindex = vinfo->preferred_visual;
            if (defdepth != DEFDEPTH_UNSPECIFIED) {
                if (vinfo->vinfo[vinfo->preferred_visual].visual_depth == defdepth)
		    osi_server_message(MESSAGE_WARNING,"default depth was already %d for device %s", 
			    defdepth, screen->fbname);
	        else {
		    int	found = 0;

		    for (i=0, pvi = vinfo->vinfo; i < (int)vinfo->nvinfo; i++, pvi++) {
		        if (pvi->allowable_default && 
			    pvi->visual_depth == defdepth) {
			        screen->default_vindex = i;
			        /* remember to change default visual index of
				    display raster */
			        Set_Raster(deviceRaster, RAS_VISUAL_INDEX, i);
			        found = 1;
				break;
		        }
		    }

		    if (!found) {
		        osi_server_message(MESSAGE_ERROR, "Cannot provide a default visual with depth %d for device %s",
				defdepth, screen->fbname);
			osi_server_shutdown(SHUTDOWN_FATAL,
				"A default visual could not be provided",
				"canvas.c:cs_init_screen_canvas()");
		    }
	        }
	    }

#ifdef NEWSPLATE
        }
#endif /*NEWSPLATE*/

    } else {
	    deviceRaster = Create_Raster(RAS_MEMORY, (unsigned char *) 0);
	    Set_Raster(deviceRaster, RAS_DEPTH, 1);
	    screen->scrHeight = screen->scrWidth = 1;
    }

    if (deviceRaster == NULL)
	return(0);
    Set_Raster(deviceRaster, RAS_CURSOR_OVERLAP, ~0);

    /*
     * reset all plane groups, clear screen to black
     */
    if (! Init_Device_Raster(deviceRaster, 1)) {
	Destroy_Raster(deviceRaster);
	return 0;
    }
	

#ifndef	OVERSCAN
    if (screen->scrWidth > 0 && screen->scrHeight > 0) {
	Set_Raster(deviceRaster, RAS_ORG,
		   Coord_2D(&coord, screen->scrLeft, screen->scrTop));
	Set_Raster(deviceRaster, RAS_DIM,
		   Coord_2D(&coord, screen->scrWidth, screen->scrHeight));
    }
#endif	OVERSCAN

    cv = rcanvas_of(cvref);
#ifdef	OVERSCAN
    screen->scrWidth = Get_Raster(deviceRaster, RAS_WIDTH);
    screen->scrHeight = Get_Raster(deviceRaster, RAS_HEIGHT);
    screen->scrLeft = Get_Raster(deviceRaster, RAS_XORG);
    screen->scrTop = Get_Raster(deviceRaster, RAS_YORG);
    if (oscan_size)
      {
#ifdef	NON_4PIX_ALIGNED	/* Plain old shrink job */
	  screen->scrWidth = (screen->scrWidth * (100 - oscan_size)) / 100;
	  screen->scrHeight = (screen->scrHeight * (100 - oscan_size)) / 100; 
	  screen->scrLeft = (Get_Raster(deviceRaster, RAS_WIDTH) - 
			     screen->scrWidth) / 2;
	  screen->scrTop = (Get_Raster(deviceRaster, RAS_HEIGHT) - 
			     screen->scrHeight) / 2;
#else	/* Align origin on 4 pixel bound but keep centered */
	  screen->scrLeft = (screen->scrWidth * oscan_size) / (2 * 100);
	  if (screen->scrLeft % 4 >= 2) screen->scrLeft += 3;
	  screen->scrLeft -= (screen->scrLeft % 4);
	  screen->scrTop = (screen->scrHeight * oscan_size) / (2 * 100);
	  if (screen->scrTop % 4 >= 2) screen->scrTop += 3;
	  screen->scrTop -= (screen->scrTop % 4);
	  screen->scrWidth = screen->scrWidth - (2 * screen->scrLeft);
	  screen->scrHeight = screen->scrHeight - (2 * screen->scrTop);
#endif	NON_4PIX_ALIGNED
        }
    if ((oscan_rect.rLeft > 0) && (oscan_rect.rHeight > 0))
      /*
       * Explicit size given, over-ride percent shrinkage
       */
      {
	  screen->scrWidth = oscan_rect.rWidth;
	  screen->scrHeight = oscan_rect.rHeight;
	  screen->scrLeft = oscan_rect.rLeft;
	  screen->scrTop = oscan_rect.rTop;
      }
    oscan_rect.rWidth = screen->scrWidth;
    oscan_rect.rHeight = screen->scrHeight;
    oscan_rect.rLeft = screen->scrLeft;
    oscan_rect.rTop = screen->scrTop;

    canvas_set_width(cv, screen->scrWidth);
    canvas_set_height(cv, screen->scrHeight);
    canvas_set_screenposx(cv, screen->scrLeft);
    canvas_set_screenposy(cv, screen->scrTop);
#else
    canvas_set_width(cv, Get_Raster(deviceRaster, RAS_WIDTH));
    canvas_set_height(cv, Get_Raster(deviceRaster, RAS_HEIGHT));
#endif	OVERSCAN
    canvas_set_depth(cv, Get_Raster(deviceRaster, RAS_DEPTH));
    assign_ref(cv->opaqueparent, (ENTITY *)cv);

    if (!null_fb) {
        canvas_set_mapped(cv, 1);
        canvas_set_maprequested(cv, 1);
    }
    canvas_set_visibility(cv, Unobscured);
    cv->winGravity = NorthWestGravity;	/* for completeness */
    cv->bitGravity = NorthWestGravity;

    cv->screeninfo = screen;
#ifdef NEWSPLATE
    screen->display = (RASTER)deviceRaster;
#else
    screen->display = deviceRaster;
#endif /* NEWSPLATE */
    scratch = Create_Context(CTX_GENERIC, deviceRaster);
    screen->scratchgc = scratch;

    Set_Context(scratch, CTX_COLOR, Color_Index(&color, 0));
    Set_Context(scratch, CTX_BACK_COLOR, &color);
    width = canvas_get_width(cv);
    height = canvas_get_height(cv);

    /* Set initial cursor position to middle of the screen */
    {
    int		x, y;

#ifdef	OVERSCAN
    x = screen->scrLeft + (width / 2);
    y = screen->scrTop + (height / 2);
#else
    x = width / 2;
    y = height / 2;
#endif	OVERSCAN

    x += canvas_get_x((RCANVAS) entity_addr(cvref));
    y += canvas_get_y((RCANVAS) entity_addr(cvref));
    /* REMIND: Need to contrain to canvas? */
    cs_setinitialcursorpos(x, y);
    }

    Static_Shape(&cv->outerclip, SHAPE_GENERIC, 0);
    Box_Shape(&cv->outerclip, 0, 0, width, height);

    Box_Shape(screen->maxShape = Create_Shape(SHAPE_GENERIC, 0),
	0, 0, width, height);

    Static_Shape(&cv->visible, SHAPE_GENERIC, 0);
    Box_Shape(&cv->visible, 0, 0, width, height);
    cv->visibleValid = 1;

    screen->canvases = cvref;

    cv_init_canvas_transform(canvas_get_transform(cv), width, height);

    cv_insert(cvref, GlobalRoot->opaqueparent);

#ifdef NEWSPLATE
    if (record_fb) {
	/* bypass cv_addscreen which added this pseudo-device to displayList */
	cv_screeninit(0,cv->screeninfo,(OCANVAS)cv);
    } else
#endif /*NEWSPLATE*/
      (void)cv_addscreen(cv);
    osi_initscreen(screen);

#ifdef NEWSPLATE
    if (!record_fb) {
#endif /*NEWSPLATE */
	rootRaster = Create_Raster(RAS_CHILD, (unsigned char *)deviceRaster);
	Set_Raster(rootRaster, RAS_CURSOR_OVERLAP, ~0);
#ifdef	OVERSCAN
    Set_Raster(rootRaster, RAS_ORG, 
	       Coord_2D(&coord, screen->scrLeft, screen->scrTop));
#endif	OVERSCAN
    canvas_set_screenpart(cv, rootRaster);
    /* make sure the root raster gets the same visual index as the parent raster */
    { MPG mpg;
      if (mpg = Get_Raster(deviceRaster, RAS_MPG))
          Set_Raster(rootRaster, RAS_VISUAL_INDEX, mpg->visual_index);
    }
    Set_Raster(rootRaster, RAS_CLIP_AREA, &cv->outerclip);
#ifdef NEWSPLATE
    } else {
	canvas_set_screenpart(cv, (RASTER)deviceRaster);
	Set_Raster(deviceRaster, RAS_CLIP_AREA, &cv->outerclip);
    }
#endif /*NEWSPLATE */

#ifdef	OVERSCAN
    Set_Raster(canvas_get_screenpart(cv), RAS_ORG, 
	       Coord_2D(&coord, screen->scrLeft, screen->scrTop));
    Set_Raster(canvas_get_screenpart(cv), RAS_DIM, 
	       Coord_2D(&coord, screen->scrWidth, screen->scrHeight));
#endif	OVERSCAN

    /* Note: must call AFTER setting the cv screenpart */
    cv->colormap = NULL;
    if (!cv_set_colormap(cv, screen->defaultmap))
	return(0);
    cv->pVisual = screen->defaultmap->pVisual;

    /* set the depth that the client sees */
    canvas_set_visDepth(cv, cv->pVisual->visDepth);

    incref(cvref); /* so the root canvas will never be destroyed */

#ifdef NEWSPLATE
    if ((!null_fb) && (!record_fb)){
#else
    if (!null_fb) {
#endif /* NEWSPLATE */
	if (sun_add_screen(screen) == 0)
	    return(0);
    }
    return(1);
}

#ifdef	OVERSCAN

/*
 * FLOOD_BORDER -
 *	Flood the outer border of an overscan monitor with the X background
 *
 * REMIND - Use win to figure out which screen and then use that instead 
 *	of oscan_rect 
 */

flood_border(win, bpix, bmap)
    REF			win;
    unsigned long	bpix;
    REF			bmap;
{
    RASTER      deviceRaster;
    CONTEXT	ctx, scratchctx;
    PATH	path, clippath;
    COLOR	c;
    SHAPE	cliparea;
    extern char	*framebuffer;

    if (oscan_size)
      {
	  deviceRaster = Create_Raster(RAS_SCREEN,
				       (unsigned char *)framebuffer);
	  ctx = Create_Context(CTX_GENERIC, deviceRaster);

	  clippath = Create_Path (PATH_GENERIC, 0);
	  scratchctx = Create_Context (CTX_GENERIC, deviceRaster);
	  Set_Context (scratchctx, CTX_PATH, clippath);
	  /* Outer rect */
	  Draw_I2D(scratchctx, PT_MOVE, 0, 0);
	  Draw_I2D(scratchctx, PT_LINEREL,
		   Get_Raster(deviceRaster, RAS_WIDTH), 0);
	  Draw_I2D(scratchctx, PT_LINEREL, 0,
		   Get_Raster(deviceRaster, RAS_HEIGHT));
	  Draw_I2D(scratchctx, PT_LINEREL,
		   -(Get_Raster(deviceRaster, RAS_WIDTH)),0);
	  Draw_I2D(scratchctx, PT_LINEREL, 0,
		   -(Get_Raster(deviceRaster, RAS_HEIGHT)));
	  /* Inner rect */
	  Draw_I2D(scratchctx, PT_MOVE, oscan_rect.rLeft, oscan_rect.rTop);
	  Draw_I2D(scratchctx, PT_LINEREL, 0, oscan_rect.rHeight);
	  Draw_I2D(scratchctx, PT_LINEREL, oscan_rect.rWidth, 0);
	  Draw_I2D(scratchctx, PT_LINEREL, 0, -(oscan_rect.rHeight));
	  Draw_I2D(scratchctx, PT_LINEREL, -(oscan_rect.rWidth), 0);
	  Close(scratchctx);
	  cliparea = Create_Shape(SHAPE_GENERIC, NULL);
	  cliparea = Path_Shape(cliparea, clippath, CTX_FILL_NONZERO);

	  if (is_ref_zero(bmap))
	    {
		Set_Context(ctx, CTX_FILL_STYLE, CTX_FILL_SOLID);
		Set_Context(ctx, CTX_COLOR, Color_Index(&c, bpix));
	    }
	  else
	    {
		REF fillcanvas;
		POINT p;
		RASTER fillraster;

		fillcanvas = bmap;
		fillraster = canvas_get_retainedpart(ocanvas_of(fillcanvas));
		Set_Context(ctx, CTX_FILL_STYLE, CTX_FILL_TEXTURED);
		Set_Context(ctx, CTX_FILL_RASTER, fillraster);
		/* adjust fill pattern for window's border */
		/* Set_Context(ctx, CTX_FILL_ORG, Point_I2D (&p, bw, bw)); */
	    }
	  Display_Shape(cliparea, ctx, 0);
	  Destroy_Context(ctx);
	  Destroy_Path(clippath);
	  Destroy_Context(scratchctx);
	  Destroy_Raster(deviceRaster);
      }
}
#endif	OVERSCAN

int
cs_init_globalroot(cvref)
    REF               cvref;
{
    RCANVAS   cv;
    int         width, height;
    int         x, y;

    width = height = 32767;

    cv = rcanvas_of(cvref);

    canvas_set_width(cv, width);
    canvas_set_height(cv, height);
    canvas_set_depth(cv, 0);  /* Special for Global Root */
    assign_ref(cv->opaqueparent, (ENTITY *)cv);
    canvas_set_mapped(cv, 1);
    canvas_set_maprequested(cv, 1);
    canvas_set_transparent(cv, 1);
    canvas_set_visibility(cv, Totally_Obscured);
    cv->winGravity = NorthWestGravity;        /* for completeness */
    cv->bitGravity = NorthWestGravity;

    Static_Shape(&cv->outerclip, SHAPE_GENERIC, 0);
    Box_Shape(&cv->outerclip, 0, 0, width, height);
    Static_Shape(&cv->visible, SHAPE_GENERIC, 0);
    canvas_get_transform(cv)[0][0] = 1;
    canvas_get_transform(cv)[0][1] = 0;
    canvas_get_transform(cv)[1][0] = 0;
    canvas_get_transform(cv)[1][1] = 1;
    canvas_get_transform(cv)[2][0] = 16383;
    canvas_get_transform(cv)[2][1] = 16383;

    return 1;
}


cv_rootisreshaped (cv) /* cv_sunviewcanvasesareup */
    RCANVAS cv;
{
    RCANVAS root;
    static Static_Obj(rootshape, static struct class_SHAPE);
    static init;

    if (init == 0) {
	Static_Shape(&rootshape, SHAPE_GENERIC, 0);
	init = 1;
    }
    root = rcanvas_of(cv->screeninfo->canvases);
    Copy_Shape(&root->outerclip, &rootshape, -canvas_get_x(root),
	-canvas_get_y(root));
    if (IsRectEqual_Shape(&rootshape, cv->screeninfo->maxShape))
	return 0;
    return 1;
}


/*
** Associates a colormap with a canvas.  It is assumed that the
** visuals of the colormap and the canvas are compatible.
**
** If cv's previous colormap has a non-null colormap, the cv
** raster is unbound fro the CT of the previous colormap.
**
** If the new colormap is non-null, the cv raster is bound to
** the new colormap.  This may result in the canvas WID buffer 
** being reprepared within the visible region of the canvas.
**
** The visual is always inherited from the new colormap.  It
** is the clients responsibility to ensure that this new visual
** is appropriate for the canvas.
**
** Note: the rasters for orphan canvases are not bound to
** CTs because they exist in memory only and do not need to
** be prepared.
*/

int
cv_set_colormap (cv, cmap) 
OCANVAS		cv;
COLORMAP	cmap;

{
    RASTER 	ras;
    CT		ct, oldct;
    COLORMAP	oldcmap;
    REF		ref;

    if (cv->colormap == cmap)
        return(1);

    if (cv->type == xn_canvas_type)
	ras = canvas_get_screenpart((RCANVAS)cv);
    else
	ras = 0;

    /* 
    ** MHC rooted canvases only: disassociate this canvas from the CT of 
    ** its old colormap.
    */
    if (cv->colormap && ras) {
        oldct = cs_cmap_ct(cv->colormap);
	if (oldct && Get_Ct(oldct, CT_RAS_NEEDS_BINDING)) {
	    OCANVAS    oldcv;
	    oldcv = Unbind_Raster_Ct(oldct, ras);
	}
    }

    oldcmap = cv->colormap;
    cv->colormap = cmap;

    /* 
    ** MHC rooted canvases only: associate this canvas with the CT of its 
    ** new colormap.
    */
    if (cmap && ras) {
        ct = cs_cmap_ct(cmap);
	if (ct && Get_Ct(ct, CT_RAS_NEEDS_BINDING))
    	    if (!Bind_Raster_Ct(ct, ras, cv)) {
		/*
		** bind failed because it couldn't allocate a WID.
		** we should be able to rebind back to the old colormap
		** here without failing (because it already has a valid
		** wid for this raster flavor).   But it doesn't really matter 
		** if the rebind fails, because we're returning an error anyway.
		*/
		if (oldct && Get_Ct(oldct, CT_RAS_NEEDS_BINDING))
		    (void)Bind_Raster_Ct(oldct, ras, cv);
    		cv->colormap = oldcmap;
		
		return 0;
	    }
    }

    /*
    ** Add reference to current; lose reference to old. 
    */
    if (cmap) {
        assign_ref(ref, cmap);
        incref(ref);
    }    
    if (oldcmap) {
        assign_ref(ref, oldcmap);
        decref(ref);      
    }

    return 1;
}


void
initialize_cs_canvas ()

{
	extern void mpg_prepare_canvas();

	Set_Global(GLOBAL_RAS_MPG_PREP, mpg_prepare_canvas);
}




int
cs_antialiased(win, setfg, value)
    REF         win;
    int		setfg, value;
    
{
/*
 * make shapes calls to set/get RASTER's RAS_ANTI_ALIAS attribute.
 */
	RASTER r;
	RCANVAS     cv;

	cv = rcanvas_of(win);
	r = canvas_get_screenpart(cv);
	if (setfg)
	   Set_Raster(r, RAS_ANTI_ALIAS, value);
	else
	   return Get_Raster(r, RAS_ANTI_ALIAS);
	return 0;
}


int
cs_antialiasedscale(win)
    REF         win;
{
/*
 * make shapes calls to get RASTER's RAS_ANTI_ALIAS_SCALE attribute.
 */
	RASTER r;
	RCANVAS     cv;

	cv = rcanvas_of(win);
	r = canvas_get_screenpart(cv);
	return Get_Raster(r, RAS_ANTI_ALIAS_SCALE);
}


int
cs_offscreencache(win, value)
    REF         win;
    int		value;
    
{
/*
 * make shapes calls to turn on(non-0) or off(0) offscreen cache.
 */
	RCANVAS     cv;

	cv = rcanvas_of(win);
	if (value != -1)
	    Set_Raster(canvas_get_screenpart(cv), RAS_CACHE_CONTROL, value);
	return 0;
}


int
cs_externaldb(win, value)
    REF         win;
    int		value;
    
{
/*
 * make shapes calls change double buffering mode for external access
 */
	RCANVAS     cv;

	cv = rcanvas_of(win);
	if (value != -1)
	    Set_Raster(canvas_get_screenpart(cv), RAS_EXTERN_DB, value);
	return 0;
}


int
cs_sharedretained(win, value)
    REF         win;
    int		value;
    
{
/*
 * make shapes calls to change retained raster to shared with client
 */
	RCANVAS     cv;

	cv = rcanvas_of(win);
	if (canvas_get_retainedpart(cv)) {
	    if (value) {
		Set_Raster(canvas_get_retainedpart(cv),
			RAS_SHARED_RETAINED, xcs_wid(win));
		Set_Raster(canvas_get_retainedpart(cv),
		        RAS_SHARED_RETAINED_SCR_RAS,canvas_get_screenpart(cv));
	        return(Get_Raster(canvas_get_retainedpart(cv),
			RAS_SHARED_RETAINED));
	    } else {
		Set_Raster(canvas_get_retainedpart(cv),
			RAS_SHARED_RETAINED, 0);
	        return(1);
	    }
     	}
        else return(0);
}

int
cs_sharedpixmap(d, value)
    REF         d;
    int		value;
    
{
/*
 * make shapes calls to change pixmap raster to shared with client
 * Note that the extern variable sh_wg_shpx_client_id must be set before
 * making the following Shapes calls. 
 */
	OCANVAS     cv;

	cv = ocanvas_of(d);
	if (canvas_get_retainedpart(cv)) {
	    if (value) {
		Set_Raster(canvas_get_retainedpart(cv),
			RAS_SHARED_PIXMAP, xcs_wid(d));
	        return(Get_Raster(canvas_get_retainedpart(cv),
			RAS_SHARED_PIXMAP));
	    } else {
		Set_Raster(canvas_get_retainedpart(cv),
			RAS_SHARED_PIXMAP, 0);
	        return(1);
	    }
     	}
        else return(0);
}

