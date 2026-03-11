#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_vget.c 1.6 90/10/30";
#endif
#endif

/*
 *	(c) Copyright 1989 Sun Microsystems, Inc. Sun design patents 
 *	pending in the U.S. and foreign countries. See LEGAL NOTICE 
 *	file for terms of the license.
 */

/*
 *	txt_vget.c     	-- routines for the xv_get() on textsw views
 *
 *	Jim Becker	1/3/90
 */

#include <xview_private/txt2_impl.h>

/*
 *	pass on the view specific stuff to the master routine
 */


extern	Xv_opaque
text_view_get( textsw_view, ret_status, attr, avlist )
Textsw_view		textsw_view;
int			*ret_status;
Textsw_attr		attr;
Attr_avlist		avlist;
{
	Xv_opaque		result;
	static	Xv_textsw_view	*view_obj	= NULL;
	static	Textsw_view	last_view	= NULL;
	static	Textob_view	*textob_view	= NULL;
	static	Textsw		textsw_pub	= NULL;
	static	Textob		*textsw		= NULL;
	int			status;

	/* we have the view information cached here */
	if( textsw_view != last_view ) {

		view_obj	= (Xv_textsw_view*)textsw_view;
		textob_view	= (Textob_view*)view_obj->private_data;
		textsw		= (Textob*)textob_view->parent;

		/* catch object problems first off (magic number check) */
		text_check_object_integrity( textsw, "text_view_get" );

		textsw_pub	= textsw->public_self;
		last_view	= textsw_view;
	}

/*	printf("in text_view_get\n"); */

	textsw->is_view_getset	= TRUE;

	result	= (Xv_opaque)text_xview_get( textsw_pub, ret_status, attr, avlist ); 

	textsw->is_view_getset	= FALSE;

	return result;
}

