#ifndef lint
#ifdef sccs
static char     sccsid[] = "@(#)txt2_error.c 1.6 90/10/30";
#endif
#endif

/*
 *	(c) Copyright 1989 Sun Microsystems, Inc. Sun design patents 
 *	pending in the U.S. and foreign countries. See LEGAL NOTICE 
 *	file for terms of the license.
 */

/*
 *	txt_error.c	-- error handling logic is here
 *
 *	This where all the error handling logic is focused to
 * 	end up. Currently there is no overall error stack or
 *	handler that is used throughout the XView package, so 
 *	this is used within the scope of the text package to
 *	funnel all the error stuff that may happen here.
 *
 *	currently the output goes down the same place as debugging 
 *	info, although there is now a second connection to this stream.
 *	
 *	Jim Becker
 *
 *	(mighty simple at this point....)
 */

#include	<xview_private/txt2_int.h>

static	short		error_inited	= FALSE;

/*
 *	initialize the error message output stream
 */

static	void
text_error_init()
{
	txt_error_fd	= fopen( DEF_ERR_OUTPUT, "a" );

	if( txt_error_fd == NULL )
		txt_error_fd	= fopen( DEF_ERR_OUTPUT2, "a" );

	error_inited	= TRUE;
}

/*
 *	General routine that is used to format an
 *	error message and output it to the error_fd
 */
void
txt_eprintf( string, a, b, c, d, e, f, g, h, i )
char		*string;
int		a,b,c,d,e,f,g,h,i;
{
	/* self initialization if there is an error */
	if( txt_error_fd == NULL && error_inited == FALSE )
		text_error_init();

	if( txt_error_fd != NULL ) {
		fprintf( txt_error_fd, string, a, b, c, d, e, f, g, h, i );
		fflush(  txt_error_fd );
		fprintf( stderr, string, a, b, c, d, e, f, g, h, i );
		fflush(  stderr );
	}
}

txt_error( error_code )
int		error_code;
{
	char		*p;

	switch( error_code ) {
	case	TEXT_ERR_NO_MEMORY:	p = "no memory for operation";
		break;
	case	TEXT_ERR_BAD_FONT:	p = "specified font not found";
		break;
	case	TEXT_ERR_LOAD_FILE:	p = "cannot access file for load";
		break;
	case	TEXT_ERR_SAVE_FILE:	p = "cannot access file for save";
		break;
	default:			p = "illegal code for error";
		break;
	}

	txt_dprintf( "txt_error(%4d) %s\n",error_code, p );
}



