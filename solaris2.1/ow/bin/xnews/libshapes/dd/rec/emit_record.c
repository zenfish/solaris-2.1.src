#ident "@(#)emit_record.c	1.3 92/01/28 LIBSHAPES_DD_REC SMI"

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
 * Copyright (c) 1991 by Sun Microsystems, Inc and 
 *                       Linotype, AG.
 * NeWSplate recording interface.
 * These routines are called from recRecord.c to transform
 * shapes structures in to the proper compact representation
 * for recording, and then to write to the file descriptor.
 *
 */

/* if NEWSPLATE not defined, this library should be empty */
#ifdef NEWSPLATE

#include "graphics.h"
#include <di/shape.h>
#include "recording.h"
#include <NeWS/psio.h>

/* NeWSplate recoring interface */

/* Group 1 instructions */

emit_shape(p,shape)
    register PSFILE *p;
    SHAPE shape; 
{
    register ENTRY	*sptr;
    struct renderi_shape rish;

    if (Get_Shape(shape, SHAPE_EMPTY))	/* don't record null shape */
	   return;

    rish.instr.tw_g1code = OP_RENDERI;
    rish.instr.tw_hibits0 = 0;
    rish.instr.tw_hibits1 = 0;
    sptr = Get_Shape(shape, shape_data);
    rish.shape_ymin = shape->SHAPE_YMIN;
    rish.shape_ymax = shape->SHAPE_YMAX;
    /*
     * we drop the concept of a bounding box for now
     * & make use of a little optimization
     */
    rish.shape_xmin = shape->SHAPE_XMIN = sptr[2];
    rish.shape_xmax = shape->SHAPE_XMAX = sptr[3];

    /* determine type of shape */
    if (Get_Shape(shape, SHAPE_RECT))
	rish.instr.tw_type = T_SHAPE_rectangular;
    else if (ShapeSpecial(shape))
	rish.instr.tw_type = T_SHAPE_special;
    else {
	/* if normal, dont believe it, check it */
	if( test1x( sptr ) > 0 )
		rish.instr.tw_type = T_SHAPE_special;
	else
		rish.instr.tw_type = T_SHAPE_normal;
    }
 
    /*
     * write typeword & bounding box
     */
    psio_write(&rish,sizeof(struct renderi_shape),1,p);

    switch( rish.instr.tw_type ) {
	case T_SHAPE_special:
		special_sh(p,shape);
		break;
	case T_SHAPE_normal:
		normal_sh(p,shape);
		break;
	case T_SHAPE_rectangular:
		/* no data words */
		break;
    }
}

emit_glyph( p, gl_ref )
     register PSFILE *p;
     GLYPH_REF *gl_ref; 
{
     struct renderi_glyph rg;
     unsigned long   *data_p;
 
     data_p = (unsigned long *)(gl_ref->gr_glyph +1);
     rg.instr.tw_g1code = OP_RENDER;
     rg.instr.tw_type = T_GLYPH;
     rg.instr.tw_hibits0 = 0;
/*
     rg.instr.tw_cs = CS_GRAY;
     rg.instr.tw_depth = 0;
*/
     rg.instr.tw_hibits1 = 0;
     if( gl_ref->gr_x < 0 || gl_ref->gr_y < 0 ) {
	*(short *)&rg.x_pos = gl_ref->gr_x;
	*(short *)&rg.y_pos = gl_ref->gr_y;
	rg.instr.tw_type = T_GLYPH_x;
     }
     else {
	rg.x_pos = gl_ref->gr_x;
	rg.y_pos = gl_ref->gr_y;
     }
     rg.gl_id[1] = (unsigned short)(*data_p);
     rg.gl_id[0] = (unsigned short)((unsigned)(*data_p) >> 16);
     if (gl_ref->gr_glyph->gl_empty) {
	 psio_write( &rg, sizeof(struct render_glyph),1,p );
     } else {
	 rg.instr.tw_g1code = OP_RENDERI;
	 rg.gl_linebytes = gl_ref->gr_glyph->gl_LINEBYTES;
	 rg.gl_height = gl_ref->gr_glyph->gl_HEIGHT;
	 rg.gl_width = gl_ref->gr_glyph->gl_WIDTH;
	 psio_write( &rg, sizeof(struct renderi_glyph),1,p );
	 psio_write( data_p + 1, rg.gl_height*rg.gl_linebytes,1,p);
     }
}

emit_vector(p, pts )
    register PSFILE *p;
    ENTRY *pts; /* ENTRY pts[4] */
{
    struct renderi_vect riv;
    riv.instr.tw_g1code = OP_RENDERI;
    riv.instr.tw_type = T_VECTOR;
    riv.instr.tw_hibits0 = 0;
    riv.instr.tw_hibits1 = 0;
    riv.vec_x0 = (unsigned short)pts[0];
    riv.vec_y0 = (unsigned short)pts[1];
    riv.vec_x1 = (unsigned short)pts[2];
    riv.vec_y1 = (unsigned short)pts[3];
    psio_write( &riv, sizeof(struct renderi_vect), 1,p);
}

emit_clipshape(p, shape )
    register PSFILE *p;
    SHAPE shape; 
{
    register ENTRY	*sptr;
    struct renderi_shape lics; /* load immediate clip shape. */

    if (Get_Shape(shape, SHAPE_EMPTY)) {
    	lics.instr.tw_g1code = OP_LOAD;
	lics.instr.tw_reg = R_CLIP_SHAPE_null;
	psio_write(&lics,sizeof(union typeword),1,p);
	return;
    }

    lics.instr.tw_g1code = OP_LOAD;
    lics.instr.tw_hibits0 = 0;
    lics.instr.tw_hibits1 = 0;
    lics.shape_ymin = shape->SHAPE_YMIN;
    lics.shape_ymax = shape->SHAPE_YMAX;
    lics.shape_xmin = shape->SHAPE_XMIN;
    lics.shape_xmax = shape->SHAPE_XMAX;
    /* determine type of shape */
    if (Get_Shape(shape, SHAPE_RECT))
	lics.instr.tw_reg = R_CLIP_SHAPE_rectangular;
    else if (ShapeSpecial(shape))
	lics.instr.tw_reg = R_CLIP_SHAPE_special;
    else {
	sptr = Get_Shape(shape, shape_start);
	/* if normal, dont believe it, check it */
	if( test1x( sptr ) > 0 )
		lics.instr.tw_reg = R_CLIP_SHAPE_special;
	else
		lics.instr.tw_reg = R_CLIP_SHAPE_normal;
    }
 
    /*
     * write typeword & bounding box
     */
    psio_write(&lics,sizeof(struct renderi_shape),1,p);
    
    switch( lics.instr.tw_reg ) {
	case R_CLIP_SHAPE_special:
		special_sh(p,shape);
		break;
	case R_CLIP_SHAPE_normal:
		normal_sh(p,shape);
		break;
	case R_CLIP_SHAPE_rectangular:
		/* no data words */
		break;
    }
}

emit_gray( stream, val)
	register PSFILE *stream;
	int val; 
{
	union typeword instr;
	unsigned short sval;

	instr.tw_g1code = OP_LOAD;
	instr.tw_cs = CS_GRAY;
	if( val < 256 ) {
		instr.tw_reg = R_COLOR_short;
		instr.tw_val = val;
		psio_write(&instr,sizeof(union typeword),1,stream);
	} else {
		instr.tw_reg = R_COLOR;
		instr.tw_val = val >> 16;
		psio_write(&instr,sizeof(union typeword),1,stream);
		sval = val;
		psio_write(&sval,sizeof(unsigned short),1,stream);
	}
}

emit_color_rgb( stream, r,g,b)
	register PSFILE *stream;
	unsigned char r,g,b; 
{
	struct color_rgb lc;

	lc.instr.tw_g1code = OP_LOAD;
	lc.instr.tw_reg = R_COLOR;
	lc.instr.tw_cs = CS_RGB;
	lc.instr.tw_val = r;
	lc.g = g;
	lc.b = b;
	psio_write(&lc,sizeof(struct color_rgb),1,stream);
}

emit_transfer( stream, fmt, cs, data)
	register PSFILE *stream;
	unsigned fmt,cs;
	char *data; 
{
	union typeword tr;
	tr.tw_g1code = OP_LOAD;
	tr.tw_reg = R_TRANSFER;
	tr.tw_cs = cs;
	tr.tw_depth = 8 - 1;
	tr.tw_val = fmt;
	psio_write(&tr,sizeof(union typeword),1,stream);
	switch( fmt ) {
		case 0:
			switch( cs ) {
				case CS_GRAY:
					psio_write( data, 256, 1, stream);
					break;
				case CS_RGB:
					psio_write( data, 3*256, 1, stream);
					break;
				case CS_CMYK:
					psio_write( data, 4*256, 1, stream);
					break;
			}
			break;
		case 30: /* id */
		case 31: /* invert */
			break;
		default:
			fprintf(stderr,"emit_transfer: invalid fmt=%d\n",fmt);
	}
}

emit_screen( stream, width, height, displ, data)
	register PSFILE *stream;
	unsigned width,height,displ;
	char *data; 
{
        unsigned int length;
	struct screen_record sr;

	sr.instr.tw_g1code = OP_LOAD;
	sr.instr.tw_reg = R_SCREEN;
	sr.instr.tw_hibits0 = HIBITS(height,width);
	sr.instr.tw_hibits1 = HIBITS(0,displ);
	sr.height = height;
	sr.width = width;
	sr.displ = displ;
	if ((length=height*width)&1)
	  length++;
	psio_write(&sr,sizeof(struct screen_record),1,stream);
	psio_write( data,length,1,stream);
}

emit_raster(stream,depth,width,height,linebytes,data)
	PSFILE *stream;
	unsigned char depth;
	unsigned width,height;
	unsigned short linebytes;
	char *data; 
{
	struct raster_record rr;
	unsigned int length;

	rr.instr.tw_g1code = OP_LOAD;
	rr.instr.tw_reg = R_RASTER;
	rr.instr.tw_cs = CS_GRAY;
	rr.instr.tw_depth = depth -1;
	rr.instr.tw_hibits0 = HIBITS(width,height);
	rr.height = height;
	rr.width = width;
	rr.linebytes = linebytes;
	if ((length = height*linebytes)&1)
	  length++;
	psio_write(&rr,sizeof(struct raster_record),1,stream);
	psio_write( data, length,1,stream);
}

emit_image( stream, ctm, shape, ras_ref)
	register PSFILE *stream;
	float	*ctm;	/* we could pass TRANSFORM instead */
	SHAPE	shape;
	unsigned short ras_ref; 
{
	register ENTRY	*sptr;
	struct render_image image;

	image.instr.tw_g1code = ras_ref ? OP_RENDER : OP_RENDERI;
	image.instr.tw_hibits0 = 0;
	image.instr.tw_hibits1 = 0;
	image.ras_ref = ras_ref;
	xnewscopy( image.ctm, ctm, 6*sizeof(float) );
	image.shape_ymin = shape->SHAPE_YMIN;
	image.shape_ymax = shape->SHAPE_YMAX;
	/* determine type of shape */
	if (Get_Shape(shape, SHAPE_RECT))
		image.instr.tw_type = T_IMAGE_rectangular;
	else if (ShapeSpecial(shape)) {
		image.instr.tw_type = T_IMAGE_special;
		shape->SHAPE_XMIN = sptr[2];
		shape->SHAPE_XMAX = sptr[3];
	}
	else {
		sptr = Get_Shape(shape, shape_start);
		shape->SHAPE_XMIN = sptr[2];
		shape->SHAPE_XMAX = sptr[3];
		/* if normal, dont believe it, check it */
		if( test1x( sptr ) > 0 )
			image.instr.tw_type = T_IMAGE_special;
		else
			image.instr.tw_type = T_IMAGE_normal;
	}
	image.shape_xmin = shape->SHAPE_XMIN;
	image.shape_xmax = shape->SHAPE_XMAX;
 
	/*
	 * write typeword & bounding box
	 */
	psio_write(&image,sizeof(struct render_image),1,stream);
 
	switch( image.instr.tw_type ) {
		case T_IMAGE_special:
			special_sh(stream,shape);
			break;
		case T_IMAGE_normal:
			normal_sh(stream,shape);
			break;
		case T_IMAGE_rectangular:
			/* no data words */
			break;
    	}
}

emit_imagemask( stream, ctm, shape, ras_ref)
	register PSFILE *stream;
	float	*ctm;	/* we could pass TRANSFORM instead */
	SHAPE	shape;
	unsigned short ras_ref; 
{
	register ENTRY	*sptr;
	struct render_image image;

	image.instr.tw_g1code = ras_ref ? OP_RENDER : OP_RENDERI;
	image.instr.tw_hibits0 = 0;
	image.instr.tw_hibits1 = 0;
	image.ras_ref = ras_ref;
	xnewscopy( image.ctm, ctm, 6*sizeof(float) );
	image.shape_ymin = shape->SHAPE_YMIN;
	image.shape_ymax = shape->SHAPE_YMAX;
	image.shape_xmin = shape->SHAPE_XMIN;
	image.shape_xmax = shape->SHAPE_XMAX;
	/* determine type of shape */
	if (Get_Shape(shape, SHAPE_RECT))
		image.instr.tw_type = T_IMAGEMASK_rectangular;
	else if (ShapeSpecial(shape))
		image.instr.tw_type = T_IMAGEMASK_special;
	else {
		sptr = Get_Shape(shape, shape_start);
		/* if normal, dont believe it, check it */
		if( test1x( sptr ) > 0 )
			image.instr.tw_type = T_IMAGEMASK_special;
		else
			image.instr.tw_type = T_IMAGEMASK_normal;
	}
 
	/*
	 * write typeword & bounding box
	 */
	psio_write(&image,sizeof(struct render_image),1,stream);
 
	switch( image.instr.tw_type ) {
		case T_IMAGEMASK_special:
			special_sh(stream,shape);
			break;
		case T_IMAGEMASK_normal:
			normal_sh(stream,shape);
			break;
		case T_IMAGEMASK_rectangular:
			/* no data words */
			break;
    	}
}

/* Group 2 instructions */

emit_initpage(stream,w,h,flags,cs,depth)
	register PSFILE *stream;
	unsigned w,h,flags,cs,depth; 
{
	struct op_initpage inst;

	inst.instr.tw_g2code = OP_INITPAGE;
	inst.instr.tw_flags = flags;
	inst.instr.tw_cs = cs;
	inst.instr.tw_depth = depth - 1;
	inst.instr.tw_hibits0 = HIBITS(w,h);
	inst.width = w;
	inst.height = h;
	psio_write( &inst, sizeof( struct op_initpage ),1,stream );
}

emit_copypage(stream,n)
	register PSFILE *stream;
	unsigned n; 
{
	union typeword instr;
	instr.tw_g2code = OP_COPYPAGE;
	instr.tw_n = n;
	psio_write( &instr, sizeof( union typeword ),1,stream );
}

emit_sync(stream,n)
	register PSFILE *stream;
	unsigned n; 
{
	union typeword instr;
	instr.tw_g2code = OP_SYNC;
	instr.tw_n = n;
	psio_write( &instr, sizeof( union typeword ),1,stream );
}

/* Group 3 instructions */

emit_comment(stream,str)
	register PSFILE *stream;
	char *str; 
{
	union typeword instr;
	int len;
	/*
	 * a null terminated string is expected
	 */
	len = strlen(str) + 1;
	len += len & 1;
	instr.tw_g3code = OP_COMMENT;
	instr.tw_nw = len >> 1;
	psio_write( &instr, sizeof( union typeword ),1,stream );
	psio_write( str, len, 1, stream );
}

#endif /* NEWSPLATE */

