#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)scroll.c 1.5 90/10/22";
#endif
#endif

/*
 *	(c) Copyright 1989 Sun Microsystems, Inc. Sun design patents 
 *	pending in the U.S. and foreign countries. See LEGAL NOTICE 
 *	file for terms of the license.
 */

/*
 *	scroll.c	- this is a mockup for the purpose
 *			  of having a scrollbar for the 
 *			  creation and debuging of the textsw
 *			  stuff.
 *
 *	Jim Becker	9/25/89
 */

/*	these include the needed X stuff.	*/
#include "txt_int.h"

#define	GLYPH_FONT	"olglyph-12"
#define	BITWIDTH	16
#define	BITHEIGHT	16
#define	SKIP_COUNT	30
#define	SB_ILLEGAL	-123

static	short		firsttime	= TRUE;
static	short		hot_drag_mode	= TRUE;

static	GC		sb_black, sb_white, sb_glyph, sb_normal;
static	int		glyph_length	= 47;
static	int		glyph_breadth	= 20;
static	int		glyph_middle	= 24;
static	int		glyph_chunk	= 16;
static	int		glyph_offset	=  3;
static	int		pointer_offset	=  3;
static	int		cable_offset	=  8;
static	int		cable_width	=  5;

static	int		vert_end_length	=  8;
static	char		vert_end_norm	= (char)(8);
static	char		vert_end_high	= (char)(8); /* change this to 9 to get filled box */

/* 50% gray starting with white pixel -- converted from short to char */
static char     gray_offset_pattern[] = {
    0x54, 0x55, 0xaa, 0xaa, 0x54, 0x55, 0xaa, 0xaa, 0x54, 0x55, 0xaa, 0xaa,
    0x54, 0x55, 0xaa, 0xaa, 0x54, 0x55, 0xaa, 0xaa, 0x54, 0x55, 0xaa, 0xaa,
    0x54, 0x55, 0xaa, 0xaa, 0x54, 0x55, 0xaa, 0xaa
};

/* 50% gray starting with black pixel -- converted from short to char */
static char     gray_normal_pattern[] = {
    0xaa, 0xaa, 0x55, 0x55, 0xaa, 0xaa, 0x55, 0x55, 0xaa, 0xaa, 0x55, 0x55,
    0xaa, 0xaa, 0x55, 0x55, 0xaa, 0xaa, 0x55, 0x55, 0xaa, 0xaa, 0x55, 0x55,
    0xaa, 0xaa, 0x55, 0x55, 0xaa, 0xaa, 0x55, 0x55
};

extern 	void	sbar_render_scrollbar();
extern	void	sb_render_horizontal();
extern	void	sb_render_vertical();
extern	void	sbar_set_values();
static	void	sb_null_proc();

extern	int	sb_han_lineback(),	sb_han_pageback(),
		sb_han_linefore(),	sb_han_pagefore(),
		sb_han_dragmode(),	sb_han_normal(),
		sb_han_to_top(),	sb_han_to_bottom();


/*
 *	this is the guy that initializes the scrollbar and the working 
 *	environment that is needed for the scrollbar operations.
 */
extern	int
sbar_init_scrollbar( sb_ptr, display, win, orientation )
SBar		**sb_ptr;
Display		*display;
Window		win;
Sb_state	orientation;
{
	SBar		*sbar;
	int		X, Y, W, H;

	sbar		= (SBar *)txt_calloc( sizeof(SBar) );

	if( sbar == NULL )
		return TEXT_ERR_NO_MEMORY;

	/* init the structure with what we have */
	sbar->dpy	= display;
	sbar->win	= win;
	sbar->orient	= orientation;
	sbar->state	= Normal;

	/* the connection to an object currently null */
	sbar->object_proc = sb_null_proc;
	
	/* set some dummy values for it */
	sbar_set_values( sbar, 10, 0, 10, 2 );

	/* this will self-calculate the size */
	sb_reset_size( sbar );

	if( firsttime == TRUE ) {
		sb_init_local_structs( sbar );
		firsttime	= FALSE;
	}

	/* this is in case the logic is dense.. */
	sbar->is_initialized	= TRUE;

	/* get the local back to the caller */
	*sb_ptr		= sbar;

	return TEXT_SUCCESS;
}


static	int
sb_init_local_structs( sbar )
SBar		*sbar;
{
	XGCValues       gcvalues;
	long            gcvaluemask;
	int		screen;
	Pixmap          gray_offset;
	Pixmap          gray_normal;

	/* create stipples for filling the areas */
	gray_offset		= XCreateBitmapFromData( sbar->dpy, sbar->win,
				      gray_offset_pattern, BITWIDTH, BITHEIGHT);

	gray_normal		= XCreateBitmapFromData( sbar->dpy, sbar->win,
				      gray_normal_pattern, BITWIDTH, BITHEIGHT);

	/* get default black and white pixels */
	screen			= DefaultScreen(sbar->dpy);
	sbar->foreground	= BlackPixel(sbar->dpy, screen );
	sbar->background	= WhitePixel(sbar->dpy, screen );

	/* create the gcs that are used for the rendering */
	gcvalues.function	= GXcopy;
	gcvalues.plane_mask	= AllPlanes;
	gcvalues.foreground	= sbar->foreground;
	gcvalues.background	= sbar->background;
	gcvalues.fill_style	= FillOpaqueStippled;
	gcvalues.font		= (Font)XLoadFont( sbar->dpy, GLYPH_FONT );

	if( gcvalues.font == NULL ) {
		txt_dprintf("sb_init_local_structs: no glyph font found! *danger*\n");
		return TEXT_ERR_BAD_FONT;
	}

	gcvaluemask		= GCFunction 	| GCPlaneMask 	|
			  	  GCForeground 	| GCBackground 	|
				  GCFont 	| GCFillStyle 	|
			 	  GCStipple;

	/* gray normal creation */
	gcvalues.stipple	= gray_normal;
	sb_normal		= XCreateGC(sbar->dpy, sbar->win,
					gcvaluemask, &gcvalues);

	/* black areas are filled with this one */
	gcvalues.fill_style	= FillSolid;
	sb_black		= XCreateGC(sbar->dpy, sbar->win,
					gcvaluemask, &gcvalues);

	/* areas are cleared with this one (a little overboard on GCs..) */
	gcvalues.foreground	= sbar->background;
	sb_white		= XCreateGC(sbar->dpy, sbar->win,
					gcvaluemask, &gcvalues);

	/* special color glyph rendering for thumb */
	sb_glyph		= XCreateGC(sbar->dpy, sbar->win,
					gcvaluemask, &gcvalues);


	return TEXT_SUCCESS;
}



/*
 *	this routine is used to set the current values
 *	that are defined for the scrollbar rendering and
 *	behaviour. 
 */
extern	void
sbar_set_values( sbar, num_clicks, cur_clicks, page_clicks, line_clicks )
SBar		*sbar;
int		num_clicks;
int		cur_clicks;
int		page_clicks;
int		line_clicks;
{
	/* allow non-scrollbar setting to return silently */
	if( sbar == NULL )
		return;

	/* If some of the values are incorrect, do nothing */
	if( num_clicks == 0 || page_clicks == 0 || line_clicks == 0 ) {
		txt_dprintf("sbar_set_values: zero value specified!\n");
		return;
	}

	/* determine if there is really something new going on.. */
	sbar->is_changed = (sbar->num_clicks != num_clicks)  ||
			   (sbar->cur_clicks != cur_clicks)  ||
			   (sbar->page_clicks!= page_clicks) ||
		  	   (sbar->line_clicks!= line_clicks);

	/* if there is something to do then get to it */
	if( sbar->is_changed ) {
		sbar->num_clicks	= num_clicks;
		sbar->cur_clicks	= cur_clicks;
		sbar->page_clicks	= page_clicks;
		sbar->line_clicks	= line_clicks;

		/* normalize the current clicks if the caller is in error */
		/* (this is something that should not be needed but is now) */
		if( sbar->cur_clicks > sbar->num_clicks )
			sbar->cur_clicks= sbar->num_clicks;

		sbar_render_scrollbar( sbar );
	}
}

/*
 *	this routine is used to get the current values
 *	that are defined in the scrollbar rendering and
 *	behaviour. these were initially set in the routine
 *	above then have been potentially modified by the
 *	user via interaction with the scrollbar itself.
 */
extern	void
sbar_get_values( sbar, num_clicks, cur_clicks, page_clicks, line_clicks )
SBar		*sbar;
int		*num_clicks;
int		*cur_clicks;
int		*page_clicks;
int		*line_clicks;
{
	/* there is currently no error checking */
	*num_clicks	= sbar->num_clicks;
	*cur_clicks	= sbar->cur_clicks;
	*page_clicks	= sbar->page_clicks;
	*line_clicks	= sbar->line_clicks;
}

/*
 *	determine the correct rendering partitions for the current
 *	status of the scrollbar and render the entire thing with
 *	all the trimmings. first routine does the dispatch.
 */

extern void
sbar_render_scrollbar( sbar )
SBar		*sbar;
{
	if( !sbar->is_mapped )
		return;

	switch( sbar->orient ) {
	case	Horizontal:
		sb_render_horizontal( sbar );
		break;
	case	Vertical:
		sb_render_vertical( sbar );
		break;
	default:
		txt_eprintf("Illegal orientation for scrollbar (%d) !\n",
			sbar->orient );
		break;
	}
}

/*
 *	this is a local data structure that is the calculation of
 *	all the rendering info that is needed for the placement
 *	of portions of the scrollbar that are needed. Within
 *	the calculation routine all that is needed is setup for
 *	the direct rendering of the scrollbar. Note that there is
 *	only one routine that does this calculation, indepentant
 *	of the notion of the horizontal and vertical.
 *
 *	in the notation for these, `lt' denotes the left or top and
 *	`rb' denotes the right or bottom. `bl' denotes the black,
 *	and `pt' denotes the pattern.
 */
#define	Scroll_rinfo	struct	Scroll_render_info

typedef	struct	Scroll_render_info {
	int		lt_numbits,  rb_numbits;
	int		lt_pt_start, lt_pt_size;
	int		lt_bl_start, lt_bl_size;
	int		rb_bl_start, rb_bl_size;
	int		rb_pt_start, rb_pt_size;
	int		g_start;
	int		cursor_pos;
	char		glyph, g_top, g_bottom;
};

Scroll_rinfo	*
sb_calculate_sizes( sbar )
SBar		*sbar;
{
static	Scroll_rinfo		rinfo;
static	SBar			*last_sbar;
	int			total_size;
	int			lt_percent, rb_percent;
	int			bl_percent, gr_percent;
        int			ptr_offset	= SB_ILLEGAL;
	char			gly		= '\0';

	/* determine if there is need to rethink at all */
	if( sbar->is_changed == FALSE && sbar == last_sbar )
		return &rinfo;

	/* default end and thumb renderings */
	rinfo.g_top = rinfo.g_bottom	= vert_end_norm;
	gly	= '\01';
	
	/* for right now the indexes are copied from font.h */
	switch( sbar->state ) {
	case	LineBack:	
		gly 		= '\02';
		ptr_offset	= glyph_chunk / 2;
		break;
	case	LineForward:	
		gly 		= '\04';
		ptr_offset	= glyph_length - glyph_chunk / 2;
		break;
	case	DragMode:	
		gly 		= '\03';
		break;
	case	PageForward:
		ptr_offset	= glyph_length + pointer_offset;
		break;
	case 	PageBack:
		ptr_offset	= - pointer_offset;
		break;	
	case	ToTop:
		rinfo.g_top	= vert_end_high;
		break;
	case	ToBottom:
		rinfo.g_bottom	= vert_end_high;
		break;
	}

	/* what chunk of this are we splitting up? */
	switch( sbar->orient ) {
	case	Horizontal:
		total_size	= sbar->W;
		break;
	case	Vertical:
		total_size	= sbar->H;
		break;
	}

	/* set the correct glyph for the elevator state */
	rinfo.glyph		= gly;

	/* calculations for percent are w/o the glyph */
	total_size	       -= glyph_length + vert_end_length * 2 + 1;

	/* determine half percentages and bitsizes */
	lt_percent		= MIN((sbar->cur_clicks * 100) / 
				      sbar->num_clicks, 100);
	rb_percent		= 100 - lt_percent;

	if( sbar->state != DragMode ) {
		rinfo.lt_numbits	= (lt_percent * total_size) / 100;
		rinfo.rb_numbits	= total_size - rinfo.lt_numbits;
	}
	else {
		rinfo.lt_numbits	= sbar->elevator_start - vert_end_length;
		rinfo.rb_numbits	= total_size - rinfo.lt_numbits;
	}

	/* perform all the messy calculations for placement */
	bl_percent		= MIN((sbar->page_clicks * 100) / 
				      sbar->num_clicks, 100);
	gr_percent		= 100 - bl_percent;

	/** calculate for the portion above/left thumb */
	rinfo.lt_pt_start	= vert_end_length;
	rinfo.lt_pt_size	= (rinfo.lt_numbits * gr_percent) / 100;
	rinfo.lt_bl_start	= rinfo.lt_pt_start + rinfo.lt_pt_size;
	rinfo.lt_bl_size	= rinfo.lt_numbits  - rinfo.lt_pt_size;

	/** this is for the thumb and the pointer */
	rinfo.g_start		= rinfo.lt_numbits + vert_end_length;
        rinfo.cursor_pos	= ptr_offset;

	/** calculate the portion below/right thumb */
	rinfo.rb_bl_start	= rinfo.g_start + glyph_length;
	rinfo.rb_bl_size	= (rinfo.rb_numbits * bl_percent) / 100;
	rinfo.rb_pt_start	= rinfo.rb_bl_start + rinfo.rb_bl_size;
	rinfo.rb_pt_size	= rinfo.rb_numbits  - rinfo.rb_bl_size;

	/* save the current understanding of the last caller */
	last_sbar		= sbar;
	sbar->is_changed	= FALSE;

	/* determine what needs to be changed -- render or logic? */

	if( sbar->state != DragMode )
		sbar->elevator_start	= rinfo.g_start;
	else
		sbar->cur_clicks	= (sbar->num_clicks * 
					   (sbar->elevator_start - vert_end_length)) /
						total_size;
	return	&rinfo;
}


static	void
sb_render_horizontal( sbar )
SBar		*sbar;
{
	Scroll_rinfo		*rinfo	= sb_calculate_sizes( sbar );

	/* leave this until we get the vertical straightened out */
}


static	void
sb_render_vertical( sbar )
SBar		*sbar;
{
	Scroll_rinfo		*rinfo	= sb_calculate_sizes( sbar );
	Display			*dpy	= sbar->dpy;
	Window			 win	= sbar->win;
	int			 right	= cable_offset + cable_width;
	int			 rwid	= sbar->W - right;

	/* render the top handle */
	XDrawString( dpy, win, sb_black,
				glyph_offset, 0,
				&rinfo->g_top, 1 );

	/* render the left/top part */
	if( rinfo->lt_numbits > 0 ) {

		/* clear the entire area first */
		XFillRectangle( dpy, win, sb_white,
				0, rinfo->lt_pt_start,
				cable_offset,  rinfo->lt_numbits );

		XFillRectangle( dpy, win, sb_white,
				right, rinfo->lt_pt_start,
				rwid,  rinfo->lt_numbits );

		if( rinfo->lt_pt_size > 0 )
			XFillRectangle( dpy, win, sb_normal,
					cable_offset, rinfo->lt_pt_start,
					cable_width,  rinfo->lt_pt_size );

		if( rinfo->lt_bl_size > 0 )
			XFillRectangle( dpy, win, sb_black,
					cable_offset, rinfo->lt_bl_start,
					cable_width,  rinfo->lt_bl_size );
	}

	/* render the thumb (elevator) */
	XDrawImageString( dpy, win, sb_glyph,
				glyph_offset, rinfo->g_start,
				&rinfo->glyph, 1 );

	/* render the right/bottom stuff now */
	if( rinfo->rb_numbits > 0 ) {

		/* clear the entire area first */
		XFillRectangle( dpy, win, sb_white,
				0, rinfo->rb_bl_start,
				cable_offset,  rinfo->rb_numbits );

		XFillRectangle( dpy, win, sb_white,
				right, rinfo->rb_bl_start,
				rwid,  rinfo->rb_numbits );

		if( rinfo->rb_bl_size > 0 )
			XFillRectangle( dpy, win, sb_black,
					cable_offset, rinfo->rb_bl_start,
					cable_width,  rinfo->rb_bl_size );

		if( rinfo->rb_pt_size > 0 )
			XFillRectangle( dpy, win, sb_normal,
					cable_offset, rinfo->rb_pt_start,
					cable_width,  rinfo->rb_pt_size );
	}

	/* render the bottom handle */
	XDrawString( dpy, win, sb_black,
				glyph_offset, sbar->H - vert_end_length,
				&rinfo->g_bottom, 1 );

	/* since it is defined in the OL specification that we 
	 * warp the pointer now is the time that we are to do it.
	 */ 
	if( rinfo->cursor_pos != SB_ILLEGAL ) {
/*	this broke as of 5/1/90.....
		XWarpPointer( dpy, win, win, 0, 0, sbar->W, sbar->H,
			     sbar->W / 2, rinfo->g_start + rinfo->cursor_pos );
*/
		XWarpPointer( dpy, None, win, 0, 0, 0, 0,
			     sbar->W / 2, rinfo->g_start + rinfo->cursor_pos );
	}
}


/*
 *	the following routines are used for the handling the interactive
 *	nature of the scrollbar usage. this stuff is called when the
 *	scrollbar is manipulated by the user.
 */

sbar_handle_interaction( sbar )
SBar		*sbar;
{
	/* determine which type of scrollbar we are dealing with */
	switch( sbar->orient ) {
	case	Horizontal:
		sb_handle_horizontal( sbar );
		break;
	case	Vertical:
		sb_handle_vertical( sbar );
		break;
	default:
		txt_eprintf("Illegal orientation for scrollbar (%d) !\n",
			sbar->orient );
		break;
	}
}

Sb_state
sb_determine_where( sbar, loc, max )
SBar		*sbar;
int		loc;
int		max;
{
	Sb_state	state		= Normal;
	int		g_start 	= sbar->elevator_start;

	if( loc < vert_end_length )
		state	= ToTop;
	else		
	if( loc < g_start )
		state	= PageBack;
	else
	if( loc < (g_start += glyph_chunk) )
		state	= LineBack;
	else
	if( loc < (g_start += glyph_chunk) )
		state	= DragMode;
	else
	if( loc < (g_start += glyph_chunk) )
		state	= LineForward;
	else
	if( loc < (max - vert_end_length) )
		state	= PageForward;
	else
	if( loc < max )
		state	= ToBottom;

	return state;
}



sb_handle_horizontal( sbar )
SBar		*sbar;
{
	/* not yet implemented */
}


sb_handle_vertical( sbar )
SBar		*sbar;
{
	Display		*dpy	= sbar->dpy;
	Window		win	= sbar->win;
	int		X, Y	= sbar->xevent->xbutton.y;
	int		action	= ACTION_NULL;
	int		(*r)()	= NULL;
	int		skip_cnt= 1;		/* supress lots of repaints */
	int		count	= 0;
	short		repeat	= TRUE;

	/* determine where in the scrollbar we are at */
	sbar->state	= sb_determine_where( sbar, Y, sbar->H );

	/* determien what the actions needed are */
	switch( sbar->state ) {
	case 	LineBack:
		r 	= sb_han_lineback;
		action	= ACTION_SCROLL_LINE_DOWN;
		skip_cnt= SKIP_COUNT;
		break;
	case	PageBack:
		r 	= sb_han_pageback;
		action	= ACTION_SCROLL_PAGE_DOWN;
		break;
	case	LineForward:
		r 	= sb_han_linefore;
		action	= ACTION_SCROLL_LINE_UP;
		skip_cnt= SKIP_COUNT;
		break;
	case	PageForward:
		r 	= sb_han_pagefore;
		action	= ACTION_SCROLL_PAGE_UP;
		break;
	case	DragMode:
		r 	= sb_han_dragmode;
		action	= ACTION_SCROLL_ABSOLUTE;
		break;
	case	Normal:	
		r 	= sb_han_normal;
		action	= ACTION_NULL;
		break;
	case	ToTop:
		r	= sb_han_to_top;
		action	= ACTION_SCROLL_TO_TOP;
		repeat	= FALSE;
		break;
	case	ToBottom:
		r	= sb_han_to_bottom;
		action	= ACTION_SCROLL_TO_BOTTOM;
		repeat	= FALSE;
		break;
	}

	/* did we actually find something? */
	if( r != NULL && sbar->state != DragMode ) {

		/* initial feedback of selection render */
		sbar->is_changed = TRUE;
		sbar_render_scrollbar( sbar );

		/* normal page/line action */

		/* dispatch the routine defined for where on scrollbar */
		do {
			/* do the scrollbar action, true if change happens */
			if( (*r)( sbar ) == TRUE && ++count == skip_cnt ) {

				sbar->is_changed = TRUE;
				sbar_render_scrollbar( sbar );
				count	= 0;
			}

			/* dispatch the routine for the object of sbar */
			(*sbar->object_proc)( sbar->object_data, NULL, action );
		}
		while( sb_button1_down( dpy, win, &X, &Y ) && repeat );

		/* back to normal now! */
		sbar->state	= Normal;
		sbar->is_changed = TRUE;
		sbar_render_scrollbar( sbar );
	}
	else
	if( r != NULL && sbar->state == DragMode ) {

		/* initial feedback of selection render */
		sbar->is_changed = TRUE;
		sbar_render_scrollbar( sbar );

		/* *hot* dragmode of the scrollbar */
		do {
			/* do the scrollbar action, true if change happens */
			if( (*r)( sbar, Y, sbar->H ) == TRUE &&
			    ++count == skip_cnt ) {
				sbar->is_changed = TRUE;
				sbar_render_scrollbar( sbar );

				count	= 0;
			}

			/* if there is hot update going on */
			if( hot_drag_mode ) {
				/* dispatch the routine for the object of sbar */
				text_set_obj_data( sbar->object_data, sbar->cur_clicks );
				(*sbar->object_proc)( sbar->object_data, NULL, action );
			}
		}
		while( sb_button1_down( dpy, win, &X, &Y ) && repeat );

		/* this is somewhat of a cheat.. */
		text_set_obj_data( sbar->object_data, sbar->cur_clicks );

		/* dispatch the routine for the object of sbar */
		(*sbar->object_proc)( sbar->object_data, NULL, action );

		/* back to normal now! */
		sbar->state	= Normal;
		sbar->is_changed = TRUE;
		sbar_render_scrollbar( sbar );
	}
}

sb_han_lineback( sbar )
SBar		*sbar;
{
	if( sbar->cur_clicks > 0 ) {
		sbar->cur_clicks--;
		return TRUE;
	}
	else
		return FALSE;
}

sb_han_pageback( sbar )
SBar		*sbar;
{
	if( sbar->cur_clicks > 0 ) {
		sbar->cur_clicks -= sbar->page_clicks;

		if( sbar->cur_clicks < 0 )
			sbar->cur_clicks = 0;

		return TRUE;
	}
	else
		return FALSE;

}

sb_han_linefore( sbar )
SBar		*sbar;
{
	if( sbar->cur_clicks < sbar->num_clicks ) {
		sbar->cur_clicks++;
		return TRUE;
	}
	else
		return FALSE;
}

sb_han_pagefore( sbar )
SBar		*sbar;
{
	if( sbar->cur_clicks < sbar->num_clicks ) {
		sbar->cur_clicks += sbar->page_clicks;

		if( sbar->cur_clicks > sbar->num_clicks )
			sbar->cur_clicks = sbar->num_clicks;

		return TRUE;
	}
	else
		return FALSE;
}

sb_han_dragmode( sbar, newloc, max )
SBar		*sbar;
int		newloc;
int		max;
{
	int		min_top	= vert_end_length;
	int		max_bot	= max - glyph_length - vert_end_length - 1;
static	int		lastloc;

	/* normalize to inside the scrollbar */
	newloc	-= glyph_middle;

	if( newloc < min_top )
		newloc = min_top;
	else
 	if( newloc > max_bot )
		newloc = max_bot;

	/* determine if there is something to do */
	if( newloc != lastloc ) {
		sbar->elevator_start	= newloc;
		lastloc			= newloc;
		return TRUE;
	}
	else
		return FALSE;		
}

sb_han_normal( sbar )
SBar		*sbar;
{
	return FALSE;
}

sb_han_to_top( sbar )
SBar		*sbar;
{
	if( sbar->cur_clicks!= 0 ) {
		sbar->cur_clicks= 0;
		return TRUE;
	}
	else
		return FALSE;
}

sb_han_to_bottom( sbar )
SBar		*sbar;
{
	if( sbar->cur_clicks!= sbar->num_clicks ) {
		sbar->cur_clicks= sbar->num_clicks;
		return TRUE;
	}
	else
		return FALSE;
}



/*
 *	this is the routine that determines the correct size and
 *	orientation of the scrollbar window.
 */
sb_reset_size( sbar )
SBar		*sbar;
{
	XWindowAttributes	wattr;

	/* ok to call this before the window is created.. */
	if( sbar->win != NULL ) {

		XGetWindowAttributes( sbar->dpy, sbar->win, 
				      &wattr );

		sbar->X	= wattr.x;
		sbar->Y	= wattr.y;
		sbar->W	= wattr.width;
		sbar->H	= wattr.height;

		sbar->is_changed = TRUE;

		/* clear it out.. incase rerender is next */
		XClearWindow( sbar->dpy, sbar->win );
	}
}


/*
 *	routines that are used to handle the various xevents that 
 *	are dispatched from the mail program.
 */
sb_event_config( sbar )
SBar		*sbar;
{
	sb_reset_size( sbar );
}

sb_event_unmap( sbar )
SBar		*sbar;
{
	sbar->is_mapped	= FALSE;
}

sb_event_map( sbar )
SBar		*sbar;
{
	sbar->is_mapped	= TRUE;
}

sb_event_expose( sbar )
SBar		*sbar;
{
	XExposeEvent	*xevent	= &sbar->xevent->xexpose;

	/* skip those renderings that are prior to last in set */
	if( xevent->count == 0 )
		sbar_render_scrollbar( sbar );
}

sb_event_button( sbar )
SBar		*sbar;
{
	XButtonEvent	*xevent	= &sbar->xevent->xbutton;
	int		button	= xevent->button;

	if( button == Button1 ) 
		sbar_handle_interaction( sbar );
	else
	if( button == Button2 ) 
		{}
	else
	if( button == Button3 ) 
		{}
}

/*
 *	the following routine is used to decode and process the 
 *	XEvents that are passed to it. from this routine we 
 *	intend to handle all the things that can be done with
 *	the scrollbar event stuff.
 */

sbar_handle_event( sbar, xevent )
SBar		*sbar;
XEvent		*xevent;
{
	int 		(*r)()	= NULL;

	/* dispatch correct routine depending on the event type */
	switch( xevent->xany.type ) {
	case ConfigureNotify:	r = sb_event_config;
		break;
	case UnmapNotify:	r = sb_event_unmap;
		break;
	case MapNotify:		r = sb_event_map;
		break;
	case Expose:		r = sb_event_expose;
		break;
	case KeyPress:
		break;
	case ButtonPress:	r = sb_event_button;
		break;
	case EnterNotify:
		break;
	case LeaveNotify:
		break;
	default:
		break;
	}

	if( r != NULL ) {

		/* the content of the event in the bowels of the sbar obj */
		sbar->xevent	= xevent;

		/* dispatch the correct routine */
		(*r)( sbar );
	}

	return FALSE;
}



/*
 *	this is for misc routines that are used for the scrollbar stuff.
 */

/*
 *	this returns TRUE while left button down (ugh!)
 */
sb_button1_down( dpy, win, pX, pY )
Display		*dpy;
Window		win;
int		*pX, *pY;
{
	Window		root, child;
	int		rootX, rootY;
	int		state;

	/* for right now there is no status that comes back */
	(void)XQueryPointer( dpy, win, &root, &child,
			     &rootX, &rootY, pX, pY, &state );	

	return ((state & Button1Mask) != 0);
}

/*
 *	this is so there is some default place to go
 *	for the scrollbar object.
 */
static	void
sb_null_proc()
{
}

/*
 *	this is used to change the colors of the scrollbar on the fly
 */
extern	void
sbar_set_colors( sbar, foreground, background, border, thumb )
SBar		*sbar;
int		foreground;
int		background;
int		border;
int		thumb;
{
	/* change all as needed */
	sbar->foreground	= foreground;
	sbar->background	= background;
	sbar->border		= border;
	sbar->thumb		= thumb;
	
	/* more GCs than one can believe!! */
	XSetForeground( sbar->dpy, sb_glyph,  thumb );
	XSetForeground( sbar->dpy, sb_normal, foreground );
	XSetForeground( sbar->dpy, sb_black,  foreground );
	XSetForeground( sbar->dpy, sb_white,  background );
	
	XSetBackground( sbar->dpy, sb_glyph,  background );
	XSetBackground( sbar->dpy, sb_normal, background );
	XSetBackground( sbar->dpy, sb_black,  background );
	XSetBackground( sbar->dpy, sb_white,  background );
	
	XSetWindowBackground( sbar->dpy, sbar->win, background );
	XSetWindowBorder(     sbar->dpy, sbar->win, border     );
}

/*
 *	another piddly routine to change the hot drag mode 
 */
extern	void
sbar_set_hot_drag( flag )
short	flag;
{
	hot_drag_mode	= flag;
}
