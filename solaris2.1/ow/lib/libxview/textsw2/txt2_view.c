#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_view.c 1.9 90/12/11";
#endif
#endif

/*
 *	(c) Copyright 1989 Sun Microsystems, Inc. Sun design patents 
 *	pending in the U.S. and foreign countries. See LEGAL NOTICE 
 *	file for terms of the license.
 */

/*
 *	txt_view.c	-- routines to interface with xviews view splits.
 *
 *	Jim Becker 	1/3/90
 */

#include <xview_private/txt2_impl.h>

extern	int	text_notify_view_event();

extern	int
text_view_create( textsw_pub, textsw_view_public, avlist )
Textsw			textsw_pub;
Textsw_view		textsw_view_public;
Attr_attribute 		avlist;
{
	Xv_textsw		*xv_textsw 	= (Xv_textsw *)textsw_pub;
	Textob			*textsw		= (Textob *)xv_textsw->private_data;
	Textob_view		*text_view	= NULL;
	Xv_textsw_view		*view_obj	= (Xv_textsw_view *)textsw_view_public;
	Rect			rect;
	Textsw_attr		attr;
	int			status		= XV_OK;

/*	printf("in text_view_create\n"); */
	
	/* catch object problems first off (magic number check) */
	text_check_object_integrity( textsw, "text_view_create" );

	/* have to generate a new view object and link it into the world */
	text_view	= (Textob_view*)txt_calloc( sizeof(Textob_view) );

	if( text_view == NULL )
		return XV_ERROR;

	view_obj->private_data	= (Xv_opaque)text_view;

	text_view->public_self	= textsw_view_public;
	text_view->ViewMagic	= TEXTSW_MAGIC_NUMBER;
	text_view->parent	= textsw;
/*	text_view->win_fd	= (Xv_opaque)xv_get( text_view->public_self, WIN_FD ); */

	/* get and store the size of the view */
	win_getsize( text_view->public_self, &rect );

	text_view->W		= rect.r_width;
	text_view->H		= rect.r_height;

	/* set the even handlers */
	xv_set(textsw_view_public,
	       WIN_NOTIFY_SAFE_EVENT_PROC, 		text_notify_view_event,
	       WIN_NOTIFY_IMMEDIATE_EVENT_PROC, 	text_notify_view_event,
	       XV_HELP_DATA, "textsw:textsw",
	       0);

	/* this is the linkin to the textsw of the view subwindow */
	textsw->f_view		= text_view;
	textsw->c_view		= text_view;
	textsw->l_view		= text_view;

/*	printf(" returning from view create\n"); */
	return XV_OK;
}

extern	int
text_view_destroy( textview_pub, status )
Textsw_view		textview_pub;
Destroy_status		status;
{
/*	Xv_textsw		*xv_textsw 	= (Xv_textsw *)textsw_pub;
	Textob			*textsw		= (Textob *)xv_textsw->private_data;
	Textob_view		*text_view	= NULL;
	Xv_textsw_view		*view_obj	= (Xv_textsw_view *)textsw_view_public;
*/
/*	printf("in text_view_destroy\n"); */

	/* catch object problems first off (magic number check) */
/*	text_check_object_integrity( textsw, "text_view_destroy" ); */

	return XV_OK;
}


