#ifndef lint 
static char sccsid[] = "@(#)lights.c 23.4 91/03/21 Copyright 1988 Sun Micro";
#endif
/****
 *
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 *
 *	@      @@@  @@@@@  @   @  @@@@@   @@@ 
 *	@       @   @      @   @    @    @
 *	@       @   @  @@  @@@@@    @     @@@
 *	@       @   @   @  @   @    @        @
 *	@@@@@  @@@  @@@@@  @   @    @     @@@
 *
 *	LIGHT - LIGHT Data Structure Model
 *
 ****/
#include "di/shapes.h"
#include "sh_CTX.h"
#include "sh_CMAP.h"
#include "sh_RAS.h"
#include "sh_TRANS.h"
#include "sh_LIGHTS.h"
#include <math.h>


/*
 * sh_Ops_Light - light group function dispatch table
 */
static not_impl() { eprintf("LIGHT object not implemented\n"); }

	CLASS_OPER sh_Ops_Light[LIGHT_OPERS] = {
	(CLASS_OPER) not_impl,
	(CLASS_OPER) not_impl,
	(CLASS_OPER) not_impl,
	(CLASS_OPER) not_impl,
	(CLASS_OPER) not_impl,
	(CLASS_OPER) not_impl,
	(CLASS_OPER) not_impl,
	(CLASS_OPER) not_impl,
	(CLASS_OPER) not_impl,
	};

