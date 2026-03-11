#ident "@(#)pathUtil.c	23.5 91/09/16 LIBSHAPES/DI SMI"  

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
 *	@@@@    @@@   @@@@@  @   @  @   @ @@@@@  @@@  @
 *	@   @  @   @    @    @   @  @   @   @     @   @
 *	@@@@   @@@@@    @    @@@@@  @   @   @     @   @
 *	@      @   @    @    @   @  @   @   @     @   @
 *	@      @   @    @    @   @  @@@@@   @    @@@  @@@@@
 *
 *	Path to Area Construction Functions
 *
 ****/
#include "di/shapes.h"
#include "sh_TRANS.h"
#include "sh_RAS.h"
#include "sh_PATH.h"
#include "sh_CURSOR.h"
#include "di/fb_render.h"
#include "di/sh_SCR.h"
#include "di/path.h"
#include "di/fb_ctx.h"
#include "di/pt_uns.h"

/****
 *
 * Path Traversal Function Table
 *
 * Since we do not support render time transforms, each pipeline
 * has only one path traversal function.
 *
 ****/
extern	PATH_POINT *sh_fb_vec_pipe_b2d();
extern	PATH_POINT *sh_fb_hol_pipe_b2d();
extern	PATH_POINT *sh_fb_area_pipe_b2d();

static        PATH_POINT      *((*sh_fb_path_fun[])()) = {
	sh_fb_vec_pipe_b2d, 	/* vector */
	sh_fb_area_pipe_b2d,	/* area */
	sh_fb_hol_pipe_b2d, 	/* hollow */
	};


