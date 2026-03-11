#ifndef _LG_RENDER

/****
 *
 * LG_RENDER.H - LEGO rendering context
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 * @(#)lg_render.h 23.6 90/04/27 Copyright 1988 Sun Micro
 *
 ****/

#include "tec.h"
#include "fbc.h"
#include "dac.h"
#include "hwc.h"

/*
 * sh_lg_gc
 * LEGO framebuffer rendering context.
 */
typedef struct
  {
   unsigned int ras_ofs_on:1;   /* indicates raster offset enabled */
   Unsgn8	fast_fill;	/* pattern register can be used for fills */   
   Sgn16	*clip;		/* -> current clip shape rectangle */
   Sgn32	status;		/* latest TEC status */
   PATH		path;		/* path being rendered */
   Unsgn32	*trans_x;	/* pointer for reading transformed X in TEC */
   Unsgn32	*trans_y;	/* pointer for reading transformed Y in TEC */
   Unsgn32	*trans_z;	/* pointer for reading transformed Z in TEC */
   Unsgn32	*trans_w;	/* pointer for reading transformed W in TEC */
  } LGREND;

extern	LGREND	sh_lg_gc;

/****
 *
 * Access macros
 *
 ****/
#define	LG_status	(sh_lg_gc.status)
#define	LG_ras_ofs_on	(sh_lg_gc.ras_ofs_on)
#define	LG_path		(sh_lg_gc.path)
#define	LG_clip		(sh_lg_gc.clip)
#define	LG_trans_x	(sh_lg_gc.trans_x)
#define	LG_trans_y	(sh_lg_gc.trans_y)
#define	LG_trans_z	(sh_lg_gc.trans_z)
#define	LG_trans_w	(sh_lg_gc.trans_w)
#define	LG_fast_fill	(sh_lg_gc.fast_fill)
#define _LG_RENDER
#endif
