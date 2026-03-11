#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_init.c 1.16 92/03/03";
#endif
#endif

/*
 * (c) Copyright 1989 Sun Microsystems, Inc. Sun design patents pending in
 * the U.S. and foreign countries. See LEGAL NOTICE file for terms of the
 * license.
 */

/*
 * txt2_init.c	-- routines to create and destroy the textsw.
 * 
 */


/* include files			 */
#include <xview_private/txt2_impl.h>
#include <xview/font.h>
#include <xview_private/draw_impl.h>

#define	GLYPH_FONT	"olglyph-12"
#define	WIDTH(finfo)	(finfo->max_bounds.width)
#define	HEIGHT(finfo)	(finfo->max_bounds.ascent+finfo->max_bounds.descent)

static short    active_count = 0;	/* number of active textsws */

static void	txt2_create_local_structs();
static void	txt2_destroy_local_structs();

Xv_private void win_grab_quick_sel_keys();


/*
 * This is a major routine. It creates and initializes the textsw editting
 * needs. Currently this accepts the defined font and then mocks up all that
 * it needs from the window XID and the font. A pointer to the freshly minted
 * textsw is returned.
 */
Pkg_private int
txt2_init_textsw(textsw)
    Textob         *textsw;
{
    Xv_Drawable_info *info;
    int		    line_spacing;	/* # of pixels between lines */
    int		    percent;		/* Text.LineSpacing, in percent of
					 * maximum character height */
    Textsw2	    textsw_public = TEXTSW_PUBLIC(textsw);
    Xv_Font         window_font;

    DRAWABLE_INFO_MACRO(textsw_public, info);
    textsw->dpy = xv_display(info);
    textsw->parent_win = xv_xid(info);
    textsw->foreground = xv_fg(info);
    textsw->background = xv_bg(info);
    textsw->border = xv_fg(info);
    textsw->pointer = xv_fg(info);

    textsw->frame = (Xv_opaque) xv_get(textsw_public, WIN_FRAME);
    textsw->screen = (Xv_opaque) xv_get(textsw->frame, XV_SCREEN);
    textsw->server = (Xv_opaque) XV_SERVER_FROM_WINDOW(textsw_public);
    textsw->view = xv_get(textsw_public, OPENWIN_NTH_VIEW, 0);
    textsw->win = (Window) xv_get(textsw->view, XV_XID);

    if (active_count++ == 0) {
	txt2_create_local_structs(textsw);

	txt2_load_defaults(textsw);
    }

    /* Insure that we're using a fixed width font.  Get the FONT_INFO. */
    window_font = xv_get(textsw_public, WIN_FONT);
    if (window_font == NULL)
	return TEXT_ERR_BAD_FONT;
    textsw->font_info = (XFontStruct *) xv_get(window_font, FONT_INFO);
    if (textsw->font_info == NULL)
	return TEXT_ERR_BAD_FONT;
    if (textsw->font_info->min_bounds.width !=
	textsw->font_info->max_bounds.width) {
	/*
	 * Window font is a variable width font:
	 * use the default fixed width font of the same size.
	 */
	window_font = xv_find(textsw_public, FONT,
	    FONT_FAMILY, FONT_FAMILY_DEFAULT_FIXEDWIDTH,
	    FONT_SIZE, xv_get(window_font, FONT_SIZE),
	    0);
	textsw->font_info = (XFontStruct *) xv_get(window_font, FONT_INFO);
	if (textsw->font_info == NULL)
	    return TEXT_ERR_BAD_FONT;
    }

    /* calculate info pertaining to the font that is neccessary */
    textsw->char_width = WIDTH(textsw->font_info);
    textsw->char_height = HEIGHT(textsw->font_info);
    percent = defaults_get_integer("text.lineSpacing", "Text.LineSpacing", 0);
    if (percent > 0) {
	line_spacing = textsw->char_height * percent / 100;
	if ((textsw->char_height * percent) % 100 > 0 || line_spacing == 0)
	    line_spacing++;   /* round up, or enforce a minimum of 1 pixel */
    } else
	line_spacing = 0;
    textsw->line_height = textsw->char_height + line_spacing;
    xv_set(textsw_public, WIN_ROW_HEIGHT, textsw->line_height, 0);
    textsw->fid = textsw->font_info->fid;
    textsw->ascent = textsw->font_info->ascent;

    /* Create the first line and connect the buffer pointers.
     *
     * A line is defined to be one row of characters.
     * A line is *not* defined by the presence of a NEWLINE character.
     *
     * Note:  The following variables are *always* valid TLine pointers.
     * ----   If there is no text (e.g., like right now), then these pointers
     *        point to a TLine structure that contains an empty text buffer.
     *	      Put another way, although there may be no text, there is always
     *	      at least one line (although an empty one).
     */
    textsw->current = txt2_create_line(textsw, NULL);
    textsw->first_line = textsw->current;
    textsw->last_line = textsw->current;
    textsw->first_vis = textsw->current;
    textsw->last_vis = textsw->current;

    textsw->click_timeout = 100 *
	defaults_get_integer_check("openWindows.multiClickTimeout",
				   "OpenWindows.MultiClickTimeout",
				   4, 2, 10);
    textsw->click_level = TEXT_SEL_NONE;

    /* set the font in the graphics context */
    textsw->gc = txt2_gct;

    XSetFont(textsw->dpy, textsw->gc, textsw->fid);

    /*
     * Cache the selections atoms
     */
    textsw->atom.delete = (Atom) xv_get(textsw->server, SERVER_ATOM, "DELETE");
    textsw->atom.length = (Atom) xv_get(textsw->server, SERVER_ATOM, "LENGTH");
    textsw->atom.null = (Atom) xv_get(textsw->server, SERVER_ATOM, "NULL");
    textsw->atom.secondary = (Atom) xv_get(textsw->server, SERVER_ATOM,
					   "SECONDARY");
    textsw->atom.selection_end = (Atom) xv_get(textsw->server, SERVER_ATOM,
					       "_SUN_SELECTION_END");
    textsw->atom.seln_yield = (Atom) xv_get(textsw->server, SERVER_ATOM,
					    "_SUN_SELN_YIELD");

    /*
     * Create the XView Selection objects
     */
    textsw->sel_owner[TSEL_PRIMARY] =
	xv_create(textsw_public, SELECTION_OWNER,
		  SEL_LOSE_PROC, txt2_lose_proc,
		  XV_KEY_DATA, TEXTSW2, textsw_public,
		  0);
    textsw->sel_item[TSEL_PRIMARY] =
	xv_create(textsw->sel_owner[TSEL_PRIMARY], SELECTION_ITEM, 0);

    textsw->sel_owner[TSEL_SECONDARY] =
	xv_create(textsw_public, SELECTION_OWNER,
		  SEL_CONVERT_PROC, txt2_convert_proc,
		  SEL_LOSE_PROC, txt2_lose_proc,
		  SEL_RANK_NAME, "SECONDARY",
		  XV_KEY_DATA, TEXTSW2, textsw_public,
		  0);
    textsw->sel_item[TSEL_SECONDARY] =
	xv_create(textsw->sel_owner[TSEL_SECONDARY], SELECTION_ITEM, 0);

    textsw->clipbd_owner =
	xv_create(textsw_public, SELECTION_OWNER,
		  SEL_RANK_NAME, "CLIPBOARD",
		  XV_KEY_DATA, TEXTSW2, textsw_public,
		  0);
    textsw->clipbd_item = xv_create(textsw->clipbd_owner, SELECTION_ITEM, 0);

    textsw->sel_req = xv_create(textsw_public, SELECTION_REQUESTOR, 0);

    /*
     * Grab the Quick Selection keys (i.e., Cut and Paste)
     */
    win_grab_quick_sel_keys(textsw->view);

    /* in the XView world we don't get the initial map (??? - Mitch) */
    textsw->is_mapped = TRUE;

    /* initialize all the menu stuff now too.. here we go! */
    txt2_menu_init(textsw);
    tty2_menu_init(textsw);

    /* finally mark the object as being valid for internal use */
    textsw->is_initialized = TRUE;

    /* load up the rc translation file */
    text_load_rc_file(textsw);

    return TEXT_SUCCESS;
}

/*
 * close down the textsw, and the optional ttysw
 */
Pkg_private void
txt2_destroy_textsw(textsw)
    Textob         *textsw;
{
    /* destroy the ttysw if there is one */
    if (textsw->is_tty_inited)
	txt2_tty_terminate(textsw);

    /* if this is the last active textsw, delete local structs */
    if (--active_count == 0)
	txt2_destroy_local_structs(textsw);

    xv_free(textsw);
}


/*
 * this is called once at initialization time, and is used to create any local
 * data structures that are needed for this package
 */
static void
txt2_create_local_structs(textsw)
    Textob         *textsw;
{
    Font            glyph_fid;
    XGCValues       gcvalues;
    int             gcvaluemask;
    XSetWindowAttributes attr;
    int             attrmask;

    /* open the glyph font for rendering carets */
    glyph_fid = (Font) XLoadFont(textsw->dpy, GLYPH_FONT);

    if (glyph_fid == NULL) {
	printf("Error finding the glyph font %s\n", GLYPH_FONT);
	exit(1);
    }
    /* create the GCs that are used as a base for the operations */

    gcvalues.foreground = textsw->foreground;
    gcvalues.background = textsw->background;
    gcvalues.function = GXcopy;
    gcvalues.font = glyph_fid;
    gcvalues.graphics_exposures
	= False;

    gcvaluemask = GCForeground | GCBackground |
	GCFunction | GCFont |
	GCGraphicsExposures;

    /* create normal render gc */
    txt2_gct = XCreateGC(textsw->dpy, textsw->win, gcvaluemask, &gcvalues);

    if (txt2_gct == NULL) {
	printf("Error allocating text graphics context!\n");
	exit(1);
    }
    /* used for standard caret rendering */
    txt2_gcx = XCreateGC(textsw->dpy, textsw->win, gcvaluemask, &gcvalues);

    if (txt2_gcx == NULL) {
	printf("Error allocating gcx graphics context!\n");
	exit(1);
    }
    /* basic graphics blitting (movement) gc */
    gcvalues.graphics_exposures = True;

    txt2_gcb = XCreateGC(textsw->dpy, textsw->win, gcvaluemask, &gcvalues);

    if (txt2_gcb == NULL) {
	printf("Error allocating gcb graphics context!\n");
	exit(1);
    }
    /* gc that is used for the caret inversion rendering */
    gcvalues.function = GXxor;
    gcvalues.foreground = textsw->background ^ textsw->foreground;
    gcvalues.graphics_exposures
	= False;
    txt2_gci = XCreateGC(textsw->dpy, textsw->win, gcvaluemask, &gcvalues);

    if (txt2_gci == NULL) {
	printf("Error allocating gci graphics context!\n");
	exit(1);
    }
    /* create the gc that is used for clearing parts of display */
    gcvalues.foreground = textsw->background;
    gcvalues.function = GXcopy;

    txt2_gcc = XCreateGC(textsw->dpy, textsw->win, gcvaluemask, &gcvalues);

    if (txt2_gcc == NULL) {
	printf("Error allocating gcc graphics context!\n");
	exit(1);
    }
    /* set gravity state of the canvas to be forgetful for XView */
    /* (this is because it is not the default and we need it!)   */
    attr.bit_gravity = ForgetGravity;
    attrmask = CWBitGravity;

    XChangeWindowAttributes(textsw->dpy, textsw->win, attrmask, &attr);
}


/*
 * this is the matching routine of the above, and undoes it.
 */
static void
txt2_destroy_local_structs(textsw)
    Textob         *textsw;
{
    if (txt2_gcb != NULL) {
	XFreeGC(textsw->dpy, txt2_gcb);
	txt2_gcb = NULL;
    }
    if (txt2_gct != NULL) {
	XFreeGC(textsw->dpy, txt2_gct);
	txt2_gct = NULL;
    }
    if (txt2_gcx != NULL) {
	XFreeGC(textsw->dpy, txt2_gcx);
	txt2_gcx = NULL;
    }
    if (txt2_gci != NULL) {
	XFreeGC(textsw->dpy, txt2_gci);
	txt2_gci = NULL;
    }
    if (txt2_gcc != NULL) {
	XFreeGC(textsw->dpy, txt2_gcc);
	txt2_gcc = NULL;
    }
}


#ifdef NOTUSED
/*
 * change the colors that are used in the object and the GCs
 */
void
text_set_colors(textsw, foreground, background, border, pointer)
    Textob         *textsw;
    int             foreground;
    int             background;
    int             border;
    int             pointer;
{
    /* change the entries in the textsw and the associated GCs */
    textsw->foreground = foreground;
    textsw->background = background;
    textsw->border = border;
    textsw->pointer = pointer;

    /* there sure are a lot of GCs! */
    XSetForeground(textsw->dpy, txt2_gct, foreground);
    XSetForeground(textsw->dpy, txt2_gcb, foreground);
    XSetForeground(textsw->dpy, txt2_gcc, background);
    XSetForeground(textsw->dpy, txt2_gcx, pointer);
    XSetForeground(textsw->dpy, txt2_gci, pointer ^ background);

    XSetBackground(textsw->dpy, txt2_gct, background);
    XSetBackground(textsw->dpy, txt2_gcb, background);
    XSetBackground(textsw->dpy, txt2_gcc, background);
    XSetBackground(textsw->dpy, txt2_gcx, background);
    XSetBackground(textsw->dpy, txt2_gci, background);

    XSetWindowBackground(textsw->dpy, textsw->win, background);
    XSetWindowBorder(textsw->dpy, textsw->win, border);
}
#endif /* NOTUSED */
