#ident "@(#)gly_mac.h	23.8 92/09/03 SHAPES/CG6 SMI"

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
 *	gly_mac.h
 *
 *	This file contains macros that setup the data structures specific
 *	to CG6 glyph rendering for the Shapes library.
 */

/*
 * Define private cg6 glyph setup structure and source all necessary
 * data from destination raster.
 */
#define Begin_Filled_Glyph_Raster(dst_ras)				\
    {									\
FAST 	FBC_PTR	fbc = SCR_FBC(dst_ras->ras_screen);			\
FAST	Unsgn32	*fbc_font = (Unsgn32 *) &fbc->fbc_FONT;			\
	POINT_B2D 	o_aa, d_aa;					\
	Sgn32		x_aa, y_aa;					\
	Unsgn32		gulx, guly, glrx;				\
	Unsgn32		gbbulx, gbbuly, gbblrx, gbblry;			\
	Unsgn32		gshulx, gshuly, gshlrx, gshlry;			\
	extern Unsgn32 sh_fbc_18_stipple_rop[];				\
	extern Unsgn32 sh_fbc_linear_rop[];				\
        FBC_WAIT_WHILE_BUSY (fbc);                                	\
	FBC_DEFAULT_CLIP(fbc, dst_ras);					\
        FBC_ST_PLANE_MASK(fbc, (attrs)->plane_enable);			\
	FBC_ST_FCOLOR(fbc, (attrs)->col);				\
	FBC_ST_BCOLOR(fbc, (attrs)->bcol);


/*
 * Initialize cg6 fbc registers and compute screen space coords of
 * glyph string bounding box.
 */
#define Begin_Solid_Glyph_Raster(dst_ras)				\
	Begin_Filled_Glyph_Raster(dst_ras);				\
	FBC_ST (fbc, fbc_MISC, FBC_MISC_COLOR1);			\
	FBC_ST_ROP (fbc, sh_fbc_18_stipple_rop [			\
            (Unsgn32) (attrs)->rop] | FBC_ROP_REG_OVERLAP);		\
        FBC_SELECT_BUFFER(fbc, dst_ras);				\
	gbblrx = (gbbulx = (o.x - dst_base_x)) + d.x - 1;		\
	gbblry = (gbbuly = (o.y - dst_base_y)) + d.y - 1;


/*
 *
 */
#define	Select_Solid_Glyph_Func(dst_ras) {


#define	Setup_Solid_Glyph_1_8						\
	gulx = (Unsgn32) ulc.x - dst_base_x;				\
	guly = (Unsgn32) ulc.y - dst_base_y;				\
	glrx = gulx + glyph->gl_WIDTH - 1;

#define Setup_X_Clip_Range						\
	gshulx = dst_left.x - dst_base_x;				\
	gshlrx = dst_right.x - dst_base_x;

#define Setup_Y_Clip_Range						\
	gshuly = dst_left.y - dst_base_y;				\
	gshlry = y_max - 1 - dst_base_y;

#define Setup_Clip_to_Shape						\
	FBC_ST (fbc, fbc_CLIPMINX, gshulx);				\
	FBC_ST (fbc, fbc_CLIPMINY, gshuly);				\
	FBC_ST (fbc, fbc_CLIPMAXX, gshlrx);				\
	FBC_ST (fbc, fbc_CLIPMAXY, gshlry);

#define Setup_Clip_to_Bounding_Box					\
	FBC_ST (fbc, fbc_CLIPMINX, gbbulx);				\
	FBC_ST (fbc, fbc_CLIPMINY, gbbuly);				\
	FBC_ST (fbc, fbc_CLIPMAXX, gbblrx);				\
	FBC_ST (fbc, fbc_CLIPMAXY, gbblry);
	
#define	Fill_Glyph_Fast							\
	if (glyph->gl_WIDTH <= 32)					\
	  {								\
	    Cg6_Fill_Glyph_Opt32_1_8;					\
	  }								\
	else								\
	  {								\
	    FBC_ST (fbc, fbc_CLIPMINX, gulx);				\
	    FBC_ST (fbc, fbc_CLIPMINY, guly);				\
	    FBC_ST (fbc, fbc_CLIPMAXX, glrx);				\
	    FBC_ST (fbc, fbc_CLIPMAXY, (guly + glyph->gl_HEIGHT -1));	\
	    Cg6_Fill_Glyph_1_8;						\
	    FBC_ST (fbc, fbc_CLIPMINX, gbbulx);				\
	    FBC_ST (fbc, fbc_CLIPMINY, gbbuly);				\
	    FBC_ST (fbc, fbc_CLIPMAXX, gbblrx);				\
	    FBC_ST (fbc, fbc_CLIPMAXY, gbblry);				\
	  }

#define	Fill_TGX_Glyph_Fast						\
	if (glyph->gl_WIDTH <= 32)					\
	  {								\
	    TGX_Fill_Glyph_Opt32_1_8;					\
	  }								\
	else								\
	  {								\
	    FBC_ST (fbc, fbc_CLIPMINX, gulx);				\
	    FBC_ST (fbc, fbc_CLIPMINY, guly);				\
	    FBC_ST (fbc, fbc_CLIPMAXX, glrx);				\
	    FBC_ST (fbc, fbc_CLIPMAXY, (guly + glyph->gl_HEIGHT -1));	\
	    Cg6_Fill_Glyph_1_8;						\
	    FBC_ST (fbc, fbc_CLIPMINX, gbbulx);				\
	    FBC_ST (fbc, fbc_CLIPMINY, gbbuly);				\
	    FBC_ST (fbc, fbc_CLIPMAXX, gbblrx);				\
	    FBC_ST (fbc, fbc_CLIPMAXY, gbblry);				\
	  }

#define	Fill_Glyph							\
	if (glyph->gl_WIDTH <= 32)					\
	  {								\
	    Cg6_Fill_Glyph_Opt32_1_8;					\
	  }								\
	else								\
	  {								\
	    Cg6_Fill_Glyph_1_8;						\
	  }

#define	End_Solid_Glyph							\
	    } }

/*
 * Cg6_Fill_Glyph_1_8
 *	Generic version
 */
#define Cg6_Fill_Glyph_1_8						\
  {									\
FAST	Unsgn32	*gdata = (Unsgn32 *) ((Unsgn32) (glyph + 1) & ~3L);	\
FAST	Unsgn8	*nxt_gdata;						\
FAST	Sgn32	w;							\
FAST	Sgn32	dlx = gulx;						\
FAST	Sgn32	y = guly;						\
FAST	Sgn32	glb = glyph->gl_LINEBYTES;				\
FAST	Sgn32	height = glyph->gl_HEIGHT;				\
									\
	FBC_ST (fbc, fbc_AUTOINCY, 0);					\
	FBC_ST (fbc, fbc_AUTOINCX, 32);					\
	/* assume caller has set fbc clip window to glyph extent */	\
   									\
	while (height--)						\
	  {								\
	    nxt_gdata = (Unsgn8 *) ((Unsgn32)gdata + glb);		\
	    FBC_ST (fbc, fbc_Y0, y++);					\
	    if ((w = ((Unsgn32)gdata & 3)) > 0)				\
	      {								\
		gdata = (Unsgn32 *) ((Unsgn32)gdata & ~3L);		\
		w <<= 3;						\
	        FBC_ST (fbc, fbc_X0, dlx - w);				\
	        FBC_ST (fbc, fbc_X1, dlx - w + 31);			\
		w += glyph->gl_WIDTH;					\
	      }								\
	    else							\
	      {								\
	        FBC_ST (fbc, fbc_X0, dlx);				\
	        FBC_ST (fbc, fbc_X1, dlx + 31);				\
		w = glyph->gl_WIDTH;					\
	      }								\
	    while (w > 0)						\
	      {								\
		*fbc_font = *gdata++;					\
		w -= 32;						\
	      } 							\
	    gdata = (Unsgn32 *) nxt_gdata;				\
	}								\
  }


/*
 * Cg6_Fill_Glyph_Opt32_1_8 
 * 
 * Optimized for glyphs between 1 and 32 pixels wide.
 * 
 * Non-portable increments in use. Must all be changed to the following:
 * 	gdata += sizeof (Sgn32) / sizeof (Unsgn8 *);
 */
#define	Cg6_Fill_Glyph_Opt32_1_8					\
  {									\
FAST	Unsgn32	*gdata = (Unsgn32 *) ((Unsgn32) (glyph + 1) & ~3L);	\
FAST	Unsgn32	gw;							\
FAST	Sgn32	height = glyph->gl_HEIGHT;				\
									\
	FBC_ST (fbc, fbc_AUTOINCX, 0);					\
	FBC_ST (fbc, fbc_AUTOINCY, 1);					\
	FBC_ST (fbc, fbc_X0, gulx);					\
	FBC_ST (fbc, fbc_X1, glrx);					\
	FBC_ST (fbc, fbc_Y0, guly);					\
									\
	switch (glyph->gl_LINEBYTES)					\
	  {								\
	    case 4:							\
	      {								\
		while (height >= 8)					\
		  {							\
			height -= 8;					\
			*fbc_font = *gdata++;				\
			*fbc_font = *gdata++;				\
			*fbc_font = *gdata++;				\
			*fbc_font = *gdata++;				\
			*fbc_font = *gdata++;				\
			*fbc_font = *gdata++;				\
			*fbc_font = *gdata++;				\
			*fbc_font = *gdata++;				\
		  }							\
		switch(height)						\
		  {							\
		    case 7:						\
			*fbc_font = *gdata++;				\
		    case 6:						\
			*fbc_font = *gdata++;				\
		    case 5:						\
			*fbc_font = *gdata++;				\
		    case 4:						\
			*fbc_font = *gdata++;				\
		    case 3:						\
			*fbc_font = *gdata++;				\
		    case 2:						\
			*fbc_font = *gdata++;				\
		    case 1:						\
			*fbc_font = *gdata;				\
		    case 0:						\
			break;						\
		  }							\
	      }								\
	    break;							\
									\
	    case 2: 							\
	      {								\
		while (height >= 8)					\
		  {							\
			height -= 8;					\
			gw = *gdata++;					\
			*fbc_font = gw;					\
			*fbc_font = (gw << 16);				\
			gw = *gdata++;					\
			*fbc_font = gw;					\
			*fbc_font = (gw << 16);				\
			gw = *gdata++;					\
			*fbc_font = gw;					\
			*fbc_font = (gw << 16);				\
			gw = *gdata++;					\
			*fbc_font = gw;					\
			*fbc_font = (gw << 16);				\
		  }							\
		switch(height >> 1)					\
		  {							\
		    case 3:						\
			gw = *gdata++;					\
			*fbc_font = gw;					\
			*fbc_font = (gw << 16);				\
		    case 2:						\
			gw = *gdata++;					\
			*fbc_font = gw;					\
			*fbc_font = (gw << 16);				\
		    case 1:						\
			gw = *gdata++;					\
			*fbc_font = gw;					\
			*fbc_font = (gw << 16);				\
		    case 0:						\
			break;						\
		  }							\
		if (height & 1)	/* odd # of lines remaining */		\
			*fbc_font = *gdata;				\
	    } 								\
	    break;							\
									\
	    case 1: 							\
	      {								\
		while (height >= 4)					\
		  {							\
			height -= 4;					\
			gw = *gdata++;					\
	    		*fbc_font = gw;					\
			*fbc_font = (gw <<= 8);				\
			*fbc_font = (gw <<= 8);				\
			*fbc_font = (gw <<= 8);				\
		  }							\
									\
		if (height)						\
		  {							\
		    gw = *gdata++;					\
		    *fbc_font = gw;					\
		    if (--height)					\
		      {							\
			*fbc_font = (gw <<= 8);				\
			if (--height)					\
			  {						\
			    *fbc_font = (gw <<= 8);			\
			  }						\
		      } 						\
		  }							\
	      }								\
	    break;							\
									\
	    default:							\
	    break;							\
	}	/* sw */						\
  } /* Cg6_Fill_Glyph_Opt32_1_8 */

/*
 * TGX_Fill_Glyph_Opt32_1_8 
 * 
 * Optimized for glyphs between 1 and 32 pixels wide.
 * 
 * Non-portable increments in use. Must all be changed to the following:
 * 	gdata += sizeof (Sgn32) / sizeof (Unsgn8 *);
 */
#define	TGX_Fill_Glyph_Opt32_1_8					\
  {									\
FAST	Unsgn32	*gdata = (Unsgn32 *) ((Unsgn32) (glyph + 1) & ~3L);	\
FAST	Unsgn32	gw;							\
FAST	Sgn32	height = glyph->gl_HEIGHT;				\
									\
	FBC_ST (fbc, fbc_AUTOINCX, 0);					\
	FBC_ST (fbc, fbc_AUTOINCY, 1);					\
	FBC_ST (fbc, fbc_X0, gulx);					\
	FBC_ST (fbc, fbc_X1, glrx);					\
	FBC_ST (fbc, fbc_Y0, guly);					\
									\
	switch (glyph->gl_LINEBYTES)					\
	  {								\
	    case 4:							\
	      {								\
		while (height >= 8)					\
		  {							\
			height -= 8;					\
			*fbc_font = *gdata++;				\
			*fbc_font = *gdata++;				\
			*fbc_font = *gdata++;				\
			*fbc_font = *gdata++;				\
			*fbc_font = *gdata++;				\
			*fbc_font = *gdata++;				\
			*fbc_font = *gdata++;				\
			*fbc_font = *gdata++;				\
		  }							\
		switch(height)						\
		  {							\
		    case 7:						\
			*fbc_font = *gdata++;				\
		    case 6:						\
			*fbc_font = *gdata++;				\
		    case 5:						\
			*fbc_font = *gdata++;				\
		    case 4:						\
			*fbc_font = *gdata++;				\
		    case 3:						\
			*fbc_font = *gdata++;				\
		    case 2:						\
			*fbc_font = *gdata++;				\
		    case 1:						\
			*fbc_font = *gdata;				\
		    case 0:						\
			break;						\
		  }							\
	      }								\
	    break;							\
									\
	    case 2: 							\
	      {								\
		while (height > 4)					\
		  {							\
			gw = *gdata++;					\
			height -= 4;					\
			fbc_font[6] = gw;				\
			gw = *gdata++;					\
			fbc_font[6] = gw;				\
		  }							\
		if (height > 2)						\
		  {							\
			gw = *gdata++;					\
			height -= 2;					\
			fbc_font[6] = gw;				\
		  }							\
		gw = *gdata;						\
		fbc_font[16 + height] = gw;				\
	    } 								\
	    break;							\
									\
	    default:							\
	    break;							\
	}	/* sw */						\
  } /* TGX_Fill_Glyph_Opt32_1_8 */
