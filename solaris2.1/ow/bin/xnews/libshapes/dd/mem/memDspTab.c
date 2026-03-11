#ident "@(#)memDspTab.c	23.3 91/07/07 LIBSHAPES_DD_MEM SMI"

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


/*
 * Internal frame buffer drawing operation dispatch tables
 * for glyphs, rasters and other memory based objects.
 *
 * Each raster supports a set of low-level graphics operations
 * which are dispatched thru the tables below. Which table is
 * selected depends on the shape of the raster and
 * the rendering attributes of the context.
 *
 */

#include "di/shapes.h"

extern  void    sh_mem_FLGLs___();      /* solid filled glyph */

extern  void    sh_mem_FLGL_132pd();
extern  void    sh_mem_FLGLo8_132pd();
extern  void    sh_mem_FLGLo16_132pd();
extern  void    sh_mem_FLGLo32_132pd();
extern  void    sh_mem_FLGL_132pg();
extern  void    sh_mem_FLGLo8_132pg();
extern  void    sh_mem_FLGLo16_132pg();
extern  void    sh_mem_FLGLo32_132pg();

extern	void	sh_mem_TXGL_188_d();
extern	void	sh_mem_TXGL_188pd();
extern	void	sh_mem_TXGL_188_g();
extern	void	sh_mem_TXGL_188pg();

extern	void	sh_mem_TXGL_13232_d();
extern	void	sh_mem_TXGL_13232pd();
extern	void	sh_mem_TXGL_13232_g();
extern	void	sh_mem_TXGL_13232pg();


/****
 *
 * Solid Glyph Drawing Set Generic Optimization
 * 
 * Dispatches plane enable, ROP
 *
 ****/

static RND_FUNC
mem_flgl_132__[] = {
        sh_mem_FLGL_132pd,
        sh_mem_FLGL_132pd,
        sh_mem_FLGL_132pg,
        sh_mem_FLGL_132pg,
        sh_mem_FLGL_132pg,
        sh_mem_FLGL_132pg,
        sh_mem_FLGL_132pg,
        sh_mem_FLGL_132pg,
        sh_mem_FLGL_132pg,
        sh_mem_FLGL_132pg
};


/****
 *
 * Solid Glyph Drawing Set Generic Optimization
 * 
 * Dispatches Destination Raster Depth
 *
 ****/

RND_FUNC *
sh_mem_FLGL_1____[] = {
        (RND_FUNC *) NULL,      /* depth 1 done elsewhere */
        (RND_FUNC *) NULL,      /* depth 8 done elsewhere */
	mem_flgl_132__,         /* depth 32 still done here, going away soon? */
	(RND_FUNC *) NULL	/* unused dest raster depth bit */
};


/****
 *
 * Solid Glyph Drawing Set Optimized for Glyphs up to 8 pixels wide
 * 
 * Dispatches plane enable, ROP
 *
 ****/

static RND_FUNC
mem_flglo8_132__[] = {
        sh_mem_FLGLo8_132pd,
        sh_mem_FLGLo8_132pd,
        sh_mem_FLGLo8_132pg,
        sh_mem_FLGLo8_132pg,
        sh_mem_FLGLo8_132pg,
        sh_mem_FLGLo8_132pg,
        sh_mem_FLGLo8_132pg,
        sh_mem_FLGLo8_132pg,
        sh_mem_FLGLo8_132pg,
        sh_mem_FLGLo8_132pg
};


/****
 *
 * Solid Glyph Drawing Set Optimized for Glyphs up to 8 pixels wide
 * 
 * Dispatches Destination Raster
 *
 ****/

RND_FUNC *
sh_mem_FLGLo8_1____[] = {
        (RND_FUNC *) NULL,      /* depth 1 done elsewhere */
	(RND_FUNC *) NULL,      /* depth 8 done elsewhere */
        mem_flglo8_132__,       /* depth 32 still done here, going away soon? */
	(RND_FUNC *) NULL	/* unused dest raster depth bit */
};


/****
 *
 * Solid Glyph Drawing Set Optimized for Glyphs between 8 and 16 pixels wide
 * 
 * Dispatches plane enable, ROP
 *
 ****/

static RND_FUNC
mem_flglo16_132__[] = {
        sh_mem_FLGLo16_132pd,
        sh_mem_FLGLo16_132pd,
        sh_mem_FLGLo16_132pg,
        sh_mem_FLGLo16_132pg,
        sh_mem_FLGLo16_132pg,
        sh_mem_FLGLo16_132pg,
        sh_mem_FLGLo16_132pg,
        sh_mem_FLGLo16_132pg,
        sh_mem_FLGLo16_132pg,
        sh_mem_FLGLo16_132pg
};


/****
 *
 * Solid Glyph Drawing Set Optimized for Glyphs between 8 and 16 pixels wide
 * 
 * Dispatches Destination Raster Depth
 *
 ****/

RND_FUNC *
sh_mem_FLGLo16_1____[] = {
        (RND_FUNC *) NULL,      /* depth 1 done elsewhere */
	(RND_FUNC *) NULL,      /* depth 8 done elsewhere */
        mem_flglo16_132__,      /* depth 32 still done here, going away soon? */
	(RND_FUNC *) NULL	/* unused dest raster depth Bit */
};

/****
 *
 * Solid Glyph Drawing Set Optimized for Glyphs between 16 and 32 pixels wide
 * 
 * Dispatches plane enable, ROP
 *
 ****/

static RND_FUNC
mem_flglo32_132__[] = {
        sh_mem_FLGLo32_132pd,
        sh_mem_FLGLo32_132pd,
        sh_mem_FLGLo32_132pg,
        sh_mem_FLGLo32_132pg,
        sh_mem_FLGLo32_132pg,
        sh_mem_FLGLo32_132pg,
        sh_mem_FLGLo32_132pg,
        sh_mem_FLGLo32_132pg,
        sh_mem_FLGLo32_132pg,
        sh_mem_FLGLo32_132pg
};


/****
 *
 * Solid Glyph Drawing Set Optimized for Glyphs between 16 and 32 pixels wide
 * 
 * Dispatches Destination Raster Depth
 *
 ****/

RND_FUNC *
sh_mem_FLGLo32_1____[] = {
        (RND_FUNC *) NULL,      /* depth 1 done elsewhere */
	(RND_FUNC *) NULL,      /* depth 8 done elsewhere */
	mem_flglo32_132__,      /* depth 32 still done here, going away soon? */
	(RND_FUNC *) NULL	/* unused dest raster depth bit */
};


/****
 *
 * Textured Glyph Drawing Set
 * 
 * Dispatches plane enable, ROP
 *
 ****/
static RND_FUNC
mem_txgl_188__[] = {
	sh_mem_TXGL_188_d,
	sh_mem_TXGL_188pd,
	sh_mem_TXGL_188_g,
	sh_mem_TXGL_188pg,
	sh_mem_TXGL_188_g,
	sh_mem_TXGL_188pg,
	sh_mem_TXGL_188_g,
	sh_mem_TXGL_188pg,
	sh_mem_TXGL_188_g,
	sh_mem_TXGL_188pg
};

static RND_FUNC
mem_txgl_13232__[] = {
	sh_mem_TXGL_13232_d,
	sh_mem_TXGL_13232pd,
	sh_mem_TXGL_13232_g,
	sh_mem_TXGL_13232pg,
	sh_mem_TXGL_13232_g,
	sh_mem_TXGL_13232pg,
	sh_mem_TXGL_13232_g,
	sh_mem_TXGL_13232pg,
	sh_mem_TXGL_13232_g,
	sh_mem_TXGL_13232pg
};



/****
 *
 * Textured Glyph Drawing Set
 * 
 * Dispatches Destination Raster Depth, Fill Raster Depth
 *
 ****/

RND_FUNC *
sh_mem_TXGL_1____[] = {
	(RND_FUNC *) NULL,
	(RND_FUNC *) NULL,
	(RND_FUNC *) NULL,
	(RND_FUNC *) NULL,	/* unused dest raster depth bit */

	(RND_FUNC *) NULL,	/* unsupported fill/dest raster depth 81 */
	mem_txgl_188__,
	(RND_FUNC *) NULL,	/* unsprtd fill/dest raster depth 832 */
	(RND_FUNC *) NULL,	/* unused dest raster depth bit */

	(RND_FUNC *) NULL,	/* unsprtd glyph/fill/dest raster depth 1321 */
	(RND_FUNC *) NULL,	/* unsprtd glyph/fill/dest raster depth 1328 */
	mem_txgl_13232__,
	(RND_FUNC *) NULL,	/* unused dest raster depth bit */

	(RND_FUNC *) NULL,	/* unused dest raster depth bit */
	(RND_FUNC *) NULL,	/* unused dest raster depth bit */
	(RND_FUNC *) NULL,	/* unused dest raster depth bit */
	(RND_FUNC *) NULL	/* unused dest raster depth bit */
};

/****
 *
 * Optimized Textured Glyph Drawing Set
 * 
 * Dispatches Destination Raster Depth, Fill Raster Depth
 *
 ****/

RND_FUNC *
sh_mem_TXGLo1____[] = {
	(RND_FUNC *) NULL,
	(RND_FUNC *) NULL,
	(RND_FUNC *) NULL,
	(RND_FUNC *) NULL,	/* unused dest raster depth bit */

	(RND_FUNC *) NULL,	/* unsupported fill/dest raster depth 81 */
	mem_txgl_188__,
	(RND_FUNC *) NULL,	/* unsprtd fill/dest raster depth 832 */
	(RND_FUNC *) NULL,	/* unused dest raster depth bit */

	(RND_FUNC *) NULL,	/* unsprtd glyph/fill/dest raster depth 1321 */
	(RND_FUNC *) NULL,	/* unsprtd glyph/fill/dest raster depth 1328 */
	mem_txgl_13232__,
	(RND_FUNC *) NULL,	/* unused dest raster depth bit */

	(RND_FUNC *) NULL,	/* unused dest raster depth bit */
	(RND_FUNC *) NULL,	/* unused dest raster depth bit */
	(RND_FUNC *) NULL,	/* unused dest raster depth bit */
	(RND_FUNC *) NULL	/* unused dest raster depth bit */
};

