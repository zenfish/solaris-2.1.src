#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)sb_ext.h 1.5 90/10/22";
#endif
#endif

/*
 *	(c) Copyright 1989 Sun Microsystems, Inc. Sun design patents 
 *	pending in the U.S. and foreign countries. See LEGAL NOTICE 
 *	file for terms of the license.
 */

/*
 *	sb_ext.h	- scrollbar definition file
 */

#ifndef xview_sbar_ext_DEFINED
#define xview_sbar_ext_DEFINED

#include <xview_private/txt2_sys.h>

#define	SBar		struct	ScrollBar

typedef	enum	{
	Horizontal,
	Vertical
} Sb_orient;

typedef	enum	{
	LineBack,
	PageBack,
	LineForward,
	PageForward,
	DragMode,
	ToTop,
	ToBottom,
	Normal
} Sb_state;


typedef	struct	ScrollBar	{
  	int		obj_type;	/* these are shared by all objs */
	int		obj_flags;	/* resizing and other info	*/
	int		X, Y, W, H;	/* location in parent and size  */
	Display	       *dpy;		/* display connection 		*/
	Window		win;		/* window for the object 	*/
	
	void	      (*object_proc)();	/* routine that handles scroll	*/
	void	       *object_data;	/* object that scrolls		*/

	Sb_orient	orient;		/* horizontal or vertical	*/
	Sb_state	state;		/* dragging thumb render state	*/
	short		is_mapped;	/* true if window is mapped	*/
	short		is_changed;	/* true if recalculation needed	*/
	short		is_initialized;	/* true after first set call	*/
	int		elevator_start;	/* pixel offset of the thumb	*/
	int		num_clicks;	/* number of divisions of sbar	*/
	int		cur_clicks;	/* number of divisions offset	*/
	int		page_clicks;	/* number of divisions in a page*/
	int		line_clicks;	/* number of divisions in a line*/
	int		foreground;	/* foreground color		*/
	int		background;	/* background color		*/
	int		border;		/* border color			*/
	int		thumb;		/* thumb  color			*/
	XEvent 	       *xevent;		/* last xevent that was dispatch*/
/*	Event	       *nevent;		/* event from the notifier	*/
};	

#endif xview_text_ext_DEFINED
