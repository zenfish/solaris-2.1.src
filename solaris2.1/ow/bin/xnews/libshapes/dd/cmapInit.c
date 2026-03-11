#ident "@(#)cmapInit.c	23.2 91/07/07 LIBSHAPES/DD SMI"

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


/****
 *
 *	 @@@   @   @   @@@   @@@@           @@@   @   @   @@@   @@@@@  
 *	@      @@ @@  @   @  @   @           @    @@  @    @      @    
 *	@      @ @ @  @@@@@  @@@@            @    @ @ @    @      @    
 *	@      @ @ @  @   @  @               @    @  @@    @      @    
 *	 @@@   @ @ @  @   @  @      @@@@@   @@@   @   @   @@@     @    
 *
 *	Shared colormap synchronization initialization.
 *
 *	Server side
 *
 ****/

/* externs */

extern	int		_cmapgrab_initialized ;

cmap_init()
{
	_cmapgrab_initialized = 0 ;	/* set flag and get out */
}
