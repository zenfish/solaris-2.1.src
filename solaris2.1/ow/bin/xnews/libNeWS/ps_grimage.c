#ident "@(#)ps_grimage.c	24.29 92/07/16 LIBNEWS SMI"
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

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h> 

#include <NeWS/PostScript.h>
#include <NeWS/visual.h>

#include "objectexec.h"

#ifdef	NEWSHAPE
#undef	floatfr
#define	floatfr(x) (x)
#endif	/* NEWSHAPE */

static unsigned char two_bit_lookup[4] = {
    0, 85, 170, 255
};

static unsigned char four_bit_lookup[16] = {
      0,  17,  34,  51,
     68,  85, 102, 119,
    136, 153, 170, 187,
    204, 221, 238, 255
};

#ifdef LITTLEENDIAN
unsigned char ReverseBitsInByte[256] =
{
    0x00, 0x80, 0x40, 0xc0, 0x20, 0xa0, 0x60, 0xe0,
    0x10, 0x90, 0x50, 0xd0, 0x30, 0xb0, 0x70, 0xf0,
    0x08, 0x88, 0x48, 0xc8, 0x28, 0xa8, 0x68, 0xe8,
    0x18, 0x98, 0x58, 0xd8, 0x38, 0xb8, 0x78, 0xf8,
    0x04, 0x84, 0x44, 0xc4, 0x24, 0xa4, 0x64, 0xe4,
    0x14, 0x94, 0x54, 0xd4, 0x34, 0xb4, 0x74, 0xf4,
    0x0c, 0x8c, 0x4c, 0xcc, 0x2c, 0xac, 0x6c, 0xec,
    0x1c, 0x9c, 0x5c, 0xdc, 0x3c, 0xbc, 0x7c, 0xfc,
    0x02, 0x82, 0x42, 0xc2, 0x22, 0xa2, 0x62, 0xe2,
    0x12, 0x92, 0x52, 0xd2, 0x32, 0xb2, 0x72, 0xf2,
    0x0a, 0x8a, 0x4a, 0xca, 0x2a, 0xaa, 0x6a, 0xea,
    0x1a, 0x9a, 0x5a, 0xda, 0x3a, 0xba, 0x7a, 0xfa,
    0x06, 0x86, 0x46, 0xc6, 0x26, 0xa6, 0x66, 0xe6,
    0x16, 0x96, 0x56, 0xd6, 0x36, 0xb6, 0x76, 0xf6,
    0x0e, 0x8e, 0x4e, 0xce, 0x2e, 0xae, 0x6e, 0xee,
    0x1e, 0x9e, 0x5e, 0xde, 0x3e, 0xbe, 0x7e, 0xfe,
    0x01, 0x81, 0x41, 0xc1, 0x21, 0xa1, 0x61, 0xe1,
    0x11, 0x91, 0x51, 0xd1, 0x31, 0xb1, 0x71, 0xf1,
    0x09, 0x89, 0x49, 0xc9, 0x29, 0xa9, 0x69, 0xe9,
    0x19, 0x99, 0x59, 0xd9, 0x39, 0xb9, 0x79, 0xf9,
    0x05, 0x85, 0x45, 0xc5, 0x25, 0xa5, 0x65, 0xe5,
    0x15, 0x95, 0x55, 0xd5, 0x35, 0xb5, 0x75, 0xf5,
    0x0d, 0x8d, 0x4d, 0xcd, 0x2d, 0xad, 0x6d, 0xed,
    0x1d, 0x9d, 0x5d, 0xdd, 0x3d, 0xbd, 0x7d, 0xfd,
    0x03, 0x83, 0x43, 0xc3, 0x23, 0xa3, 0x63, 0xe3,
    0x13, 0x93, 0x53, 0xd3, 0x33, 0xb3, 0x73, 0xf3,
    0x0b, 0x8b, 0x4b, 0xcb, 0x2b, 0xab, 0x6b, 0xeb,
    0x1b, 0x9b, 0x5b, 0xdb, 0x3b, 0xbb, 0x7b, 0xfb,
    0x07, 0x87, 0x47, 0xc7, 0x27, 0xa7, 0x67, 0xe7,
    0x17, 0x97, 0x57, 0xd7, 0x37, 0xb7, 0x77, 0xf7,
    0x0f, 0x8f, 0x4f, 0xcf, 0x2f, 0xaf, 0x6f, 0xef,
    0x1f, 0x9f, 0x5f, 0xdf, 0x3f, 0xbf, 0x7f, 0xff
};
#endif



static int
copyarea_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *dx;
    register struct object *dy;
    register double xval, yval;

    /* dx dy => - */

    check_ostackunderflow(2);
    dx = ee->ostack_ptr-2;
    dy = ee->ostack_ptr-1;

    if ((dx->type != real_type && dx->type != integer_type) ||
	(dy->type != real_type && dy->type != integer_type)) {
      declare_error(typecheck);
    }

    xval = (dx->type == integer_type) ?
      dx->value.integer:dx->value.real;

    yval = (dy->type == integer_type) ?
      dy->value.integer:dy->value.real;

    cs_shiftarea(ee->gontext, xval, yval);

    adj_ostack(-2);
    JUMP_OLD;
}


static int
eocopyarea_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *dx;
    register struct object *dy;
    double xval, yval;

    /* dx dy => - */

    check_ostackunderflow(2);
    dx = ee->ostack_ptr-2;
    dy = ee->ostack_ptr-1;

    if ((dx->type != real_type && dx->type != integer_type) ||
	(dy->type != real_type && dy->type != integer_type)) {
      declare_error(typecheck);
    }

    xval = (dx->type == integer_type) ?
      dx->value.integer:dx->value.real;

    yval = (dy->type == integer_type) ?
      dy->value.integer:dy->value.real;

    cs_eoshiftarea(ee->gontext, xval, yval);

    adj_ostack(-2);
    JUMP_OLD;
}


static int
getbbox_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *bboxobj;
    register struct object *bool;
    POINT_2D       min_pt;
    POINT_2D       max_pt;
    register int ret;

    /* canvas|string boolean => llx lly urx ury */ 

    check_ostackunderflow(2);
    check_ostackoverflow(2);

    bboxobj = ee->ostack_ptr-2;
    bool    = ee->ostack_ptr-1;

    if (bool->type != boolean_type) {
        declare_error(typecheck);
    }

    switch (bboxobj->type) {
    CaseStringType:

	if (is_ref_zero(cs_currentfont(ee->gontext))) {
	    declare_error(invalidfont);
	}

	assert(ee->error_code == no_error_code);
        ret = cs_cstringbbox(ee->gontext, (unsigned char *)
                 (corpus_of(*bboxobj)->corpus.string.chars
                  + bboxobj->value.substring.start),
                   ((int) bboxobj->value.substring.length),
                   &min_pt, &max_pt);

        if (ee->error_code != no_error_code) {
            ee->error_code = no_error_code;
            assert(ee->estack_ptr > ee->estack_base);
            assert(ee->estack_ptr[-1].p == handle_error_cont);
            JUMP_NEW;
	} else if (ret < 0) {
	    declare_error(rangecheck);
        }

        /* NOTE: user defined font might have moved stacks */

        bboxobj = ee->ostack_ptr-2;
        bool    = ee->ostack_ptr-1;

        break;

    case xn_canvas_type:
    case orphan_canvas_type:
        cs_canvasbbox(ee->gontext, getref(bboxobj), &min_pt, &max_pt);
        break;

#ifdef notyet
    case shape_type:
        cs_shapebbox(ee->gontext, corpus_of(*bboxobj)->corpus.shape,
                 &min_pt, &max_pt);
        break;
#endif

    default:
        declare_error(typecheck);
    }

    object_decref(bboxobj);

    if (bool->value.boolean == FALSE) {
        max_pt.x -= min_pt.x;
        max_pt.y -= min_pt.y;
    }

    set_real_object(&ee->ostack_ptr[-2], floatfr(min_pt.x));
    set_real_object(&ee->ostack_ptr[-1], floatfr(min_pt.y));
    set_real_object(&ee->ostack_ptr[0],  floatfr(max_pt.x));
    set_real_object(&ee->ostack_ptr[1],  floatfr(max_pt.y));

    adj_ostack(2);
    JUMP_OLD;
}


static int
readcanvas_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *readobj;
    register PSFILE 	*rfile;
    int			fd;
    REF			cv;
    char		*filename;

    /* string | file => - */

    check_ostackunderflow(1);

    readobj = &ee->ostack_ptr[-1];

    if (is_string_type(readobj->type)) {
	filename = (char *)ALLOCATE_LOCAL(readobj->value.substring.length+1);
 	if (filename == NULL) {
	    declare_error(VMerror);
	}

	obj_to_str(readobj, filename);

	fd = osi_open_rasterfile(filename, "r");

	assert(fd >= 0 || fd == -1 || fd == -2);
	switch (fd) {
	case -1:
	    DEALLOCATE_LOCAL(filename);
	    declare_error(undefinedfilename);
	case -2:
	    DEALLOCATE_LOCAL(filename);
	    declare_error(VMerror);
	default:
	    if ((rfile = psio_fdopen(fd, "r")) == 0) {
	    	DEALLOCATE_LOCAL(filename);
	    	declare_error(VMerror);
	    }
	    break;
	}
    } else if (is_file_type(readobj->type)) {
	rfile = corpus_of(*readobj)->corpus.file.inbuf;
	if (rfile == 0) {
	    declare_error(invalidaccess);
	}
    } else {
	declare_error(typecheck);
    }

    cv = cs_readimage(rfile);	

    if (is_string_type(readobj->type)) {
	DEALLOCATE_LOCAL(filename);
	psio_close(rfile);
    }

    /*
     * If cs_readimage() doesn't have enough swap to load the 24to8 filter or
     * even create the raster, it returns a cons'ed up REF which has a type ==
     * maximum_type.
     */
    if (cv.type == maximum_type) {
	declare_error(VMerror);
    }

    if (is_ref_zero(cv)) {
	declare_error(invalidaccess);
    }

    object_decref(readobj);
    set_object_from_ref(readobj, cv);

    JUMP_OLD;
}


static int
imagecanvas_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *canvas;

    /* canvas => - */

    check_ostackunderflow(1);
    canvas = &ee->ostack_ptr[-1];

    if (canvas->type != orphan_canvas_type && canvas->type != xn_canvas_type) {
	declare_error(typecheck);
    }

    if (!cs_imagecanvas(ee->gontext, getref(canvas), 0)) {
	declare_error(typecheck);
    }	

    object_decref(canvas);
    adj_ostack(-1);
    JUMP_OLD;
}

#define cs_getorphanraster(CV) (cs_get_retainedpart(CV))

static
get12pixel(byte, bitpos)
    register unsigned char *byte;
{
    return bitpos ? ((byte[0] & 0xF) << 4) | (byte[1] >> 4) : *byte;
}

static
get8pixel(byte, bitpos)
    register unsigned char *byte;
{
    return *byte;
}

static
get4pixel(byte, bitpos)
    register unsigned char *byte;
{
    return four_bit_lookup[bitpos?*byte&0xF:*byte>>4];
}

static
get2pixel(byte, bitpos)
    register unsigned char *byte;
{
    return two_bit_lookup[(*byte>>(6 - bitpos)) & 3];
}

static
get1pixel(byte, bitpos)
    register unsigned char *byte;
{
    register    R = 0;
    if (*byte & (0x80 >> bitpos))
	R = 0xFF;
    return R;
}

static int (*getpixeltbl[16])() = {
    0, get1pixel, get2pixel, 0, get4pixel, 0, 0, 0, get8pixel,
    0, 0, 0, get12pixel, 0, 0, 0
};

static
int buildimage_cont(ee) /* cvref,proc,pos,remaining */
    register struct execution_environment *ee;
{

    CHECK_FOR_TIMEOUT;

    if ((estack_ob1.value.integer & ((unsigned long)1 << 31)) == 0) {
	register unsigned char *rasptr;
	int         (*getpixel) ();
	int         len;
	unsigned char *str;
	int         bitpos;
	int         remrow;
	int         psdepth;
	RASTER      ras;
	COORD_2D   *ras_dim;
	int         ras_width;
	int         pos;
	int         remaining;
	int	    rasoffset = 0;
	int	    rasdepth;
	register unsigned char *origptr;

	check_ostackunderflow(1);

	ras = cs_getorphanraster(getref(&estack_ob1));
	ras_dim = Get_Raster(ras, RAS_DIM);
	ras_width = cfloorfr(ras_dim->x);
	if (ras->RAS_DEPTH == 8)
	   rasoffset = (Get_Raster(ras, RAS_YORG) - ras->ras_base.y) 
	   * Get_Raster(ras, RAS_LINEBYTES) + 
	  (Get_Raster(ras, RAS_XORG) - ras->ras_base.x); 

	psdepth = (estack_ob1.value.integer >> 16) & 0xfff;
	getpixel = getpixeltbl[psdepth & 0xF];

	if (is_array_type(ee->ostack_ptr[-1].type)) {
	    register struct object *this;
	    int         cnt;
	    int         nsamples = (psdepth >> 8) & 0xF;
	    if (ee->ostack_ptr[-1].value.subarray.length != nsamples) {
		declare_error(rangecheck);
	    }
	    len = -1;
	    this = &corpus_of(ee->ostack_ptr[-1])->corpus.array.objects
		[ee->ostack_ptr[-1].value.subarray.start];
	    for (cnt = nsamples; --cnt >= 0; this++)
		if (!is_string_type(this->type)) {
		    declare_error(typecheck);
		} else if (len < 0)
		    len = this->value.substring.length;
		else if (this->value.substring.length != len) {
		    declare_error(rangecheck);
		}
	    if ((psdepth & 0xFF) == 12 && len % 3 != 0)
		declare_error(rangecheck);
	    remaining = estack_ob4.value.integer;
	    if (len <= 0)
		remaining = 0;
	    this = &corpus_of(ee->ostack_ptr[-1])->corpus.array.objects
		[ee->ostack_ptr[-1].value.subarray.start];
	    psdepth &= 0xF;
	    if (remaining > 0){
		for (cnt = 0; cnt < nsamples; cnt++, this++) {
		    str = corpus_of(*this)->corpus.string.chars
			+ this->value.substring.start;
		    len = this->value.substring.length;
		    remrow = estack_ob1.value.integer & 0x0000ffff;
		    pos = estack_ob3.value.integer + 3 - cnt;
		    if (ras->RAS_DEPTH == 8)
		    {
		      origptr = rasptr = (unsigned char *) 
			(Get_Raster(ras, RAS_DATA)) + rasoffset + 
			((pos/((ras_width+3) & ~3))*Get_Raster(ras, RAS_LINEBYTES)) +
			(pos % ((ras_width+3) & ~3));
		    }else
		    rasptr = (unsigned char *) (Get_Raster(ras, RAS_DATA) + pos);
		    bitpos = 0;
		    remaining = estack_ob4.value.integer;
		    while ((bitpos >> 3) < len) {
			*rasptr = (*getpixel) (&str[bitpos >> 3], bitpos & 7);
			rasptr += 4;
			bitpos += psdepth;
			if (--remrow <= 0) {
			    remrow = ras_width;
			    bitpos = ((bitpos + 7) >> 3) << 3;
			    if ((remaining -= remrow) <= 0)
				break;
			}
		    }
		    if (ras->RAS_DEPTH == 8)
		       pos = pos + ((rasptr - origptr) & ~3);
		    else
		    pos = (rasptr - (unsigned char *) Get_Raster(ras, RAS_DATA)) & ~3;
		}
	   } /* remaining */
	} else {
	    if (!is_string_type(ee->ostack_ptr[-1].type)) {
		declare_error(typecheck);
	    }
	    str = (unsigned char *) corpus_of(ee->ostack_ptr[-1])->corpus.string.chars
		+ ee->ostack_ptr[-1].value.substring.start;
	    len = ee->ostack_ptr[-1].value.substring.length;
	    if ((psdepth & 0xFF) == 12 && len % 3 != 0)
		declare_error(rangecheck);
	    bitpos = 0;
	    remrow = estack_ob1.value.integer & 0x0000ffff;
	    pos = estack_ob3.value.integer;
	    if (ras->RAS_DEPTH == 8){
	       origptr = rasptr = (unsigned char *) 
			(Get_Raster(ras, RAS_DATA)) + rasoffset + 
			((pos/(((ras_width+3) & ~3)))*Get_Raster(ras, RAS_LINEBYTES)) +
			(pos % ((ras_width+3) & ~3));
	   }else
	    rasptr = (unsigned char *) (Get_Raster(ras, RAS_DATA) + pos);
	    remaining = estack_ob4.value.integer;

	    if (len <= 0)
		remaining = 0;
	    else
		switch (psdepth) {
		case (3 << 8) + 12:
		case (3 << 8) + 8:
		case (3 << 8) + 4:
		case (3 << 8) + 2:
		case (3 << 8) + 1:
		    psdepth &= 0xF;
		    while ((bitpos >> 3) < len) {
			*(unsigned char *) ((int) rasptr ^ 3) =
			    (*getpixel) (&str[bitpos >> 3], bitpos & 7);
			bitpos += psdepth;
			if (((int) rasptr & 3) == 2)
			    rasptr++;	/* skip K */
			rasptr++;
			if (((int) rasptr & 3) == 0 && --remrow <= 0) {
			    remrow = ras_width;
			    bitpos = ((bitpos + 7) >> 3) << 3;
			    if ((remaining -= remrow) <= 0)
				break;
			}
		    }
		    break;
		case (4 << 8) + 12:
		case (4 << 8) + 8:
		case (4 << 8) + 4:
		case (4 << 8) + 2:
		case (4 << 8) + 1:
		    psdepth &= 0xF;
		    while ((bitpos >> 3) < len) {
			*(unsigned char *) ((int) rasptr ^ 3) =
			    (*getpixel) (&str[bitpos >> 3], bitpos & 7);
			bitpos += psdepth;
			rasptr++;
			if (((int) rasptr & 3) == 0 && --remrow <= 0) {
			    remrow = ras_width;
			    bitpos = ((bitpos + 7) >> 3) << 3;
			    if ((remaining -= remrow) <= 0)
				break;
			}
		    }
		    break;
		case 8:
		case 4:
		case 2:
		    psdepth &= 0xF;
		    while ((bitpos >> 3) < len) {
			*rasptr++ = (*getpixel) (&str[bitpos >> 3], bitpos & 7);
			bitpos += psdepth;
			if (--remrow <= 0) {
			    remrow = ras_width;
			    bitpos = ((bitpos + 7) >> 3) << 3;
			    while ((int) rasptr & 3)
				*rasptr++ = 0;
			    if ((remaining -= remrow) <= 0)
				break;
			}
		    }
		    break;
		case 1:
		    while (--len >= 0) {
#ifndef LITTLEENDIAN
			*rasptr++ = ~*str++;
#else
			*rasptr++ = ReverseBitsInByte[~*str++];
#endif
			if ((remrow -= 8) <= 0) {
			    remrow = ras_width;
			    while ((int) rasptr & 3)
				*rasptr++ = 0;
			    if ((remaining -= remrow) <= 0)
				break;
			}
		    }
		}
	  if (ras->RAS_DEPTH == 8)
	    pos += (rasptr - origptr);
	  else
	    pos = rasptr - (unsigned char *) Get_Raster(ras, RAS_DATA);
	}
	estack_ob1.value.integer = (estack_ob1.value.integer & 0x7fff0000) + remrow;
	estack_ob3.value.integer = pos;
	estack_ob4.value.integer = remaining;
	object_decref(ee->ostack_ptr - 1);
	adj_ostack(-1);

	if (remaining <= 0) {
	    register int rw, cnt = 0;

	    if ((estack_ob1.value.integer >> 24) == 4) {	/* CMYK image: fixup */
		if (Get_Raster(ras, RAS_DEPTH) == 8){
		   rasptr = origptr = (unsigned char *)
				Get_Raster(ras, RAS_DATA)+rasoffset;
		   cnt = Get_Raster(ras, RAS_LINEBYTES);
		   ras_width++;
		   rw = ras_width;
		} else
		   rasptr = (unsigned char *) Get_Raster(ras, RAS_DATA);
		pos = ras_width * cfloorfr(ras_dim->y);

		/*-TRICK: The following relies on the fact that in 8 bit arithmetic
		 *	  255-v == ~v
		 *	   This depends on the definition of twos complement
		 *	   subtraction:a - b == a + ~b + 1
		 *	   255 - v = 255 + ~v + 1
		 *		   = ~v since 255 + 1 == 0 mod 256
		 *	   There are also some odd tricks regarding
		 *	   overflow...
		 */

		while (--pos >= 0) {
		    register unsigned long w;
		    register    K;

		    if (cnt){
			if ( rw <= 0 ){
		 	  rw = ras_width;
			  origptr += cnt;
			  rasptr = origptr;
			}else 
			  rw -= 4;
		    }

		    w = *(unsigned long *) rasptr;
		    K = w >> 24;

		    if (K) {
			/*
			 * Here we add K into each component and set K to 0.
			 * This is a trifle painful since we have to
			 * compensate for overflow.
			 */
			register    nw;
			nw = (w & 255) + K;
			if (nw > 255)
			    nw = 255;
			nw |= (w & (255 << 8)) + (K << 8);
			if (nw >= (1 << 16))
			    nw = (nw & 0xFF) | 0xFF00;
			w = nw + (w & (255 << 16)) + (K << 16);
			if (w >= (1 << 24))
			    w = (w & 0xFFFF) | 0xFF0000;
		    }
		    *(unsigned long *) rasptr = w ^ 0xFFFFFF;
		    rasptr += 4;
		}
	    }
	    ee->ostack_ptr[0] = estack_ob1;
	    ee->ostack_ptr[0].value.integer = 0;
	    object_decref(&estack_ob2);
	    adj_ostack(1);
	    JUMP_OLD;
	}
    }
    estack_ob1.value.integer &= ~((unsigned long)1 << 31); /* turn off first */
    check_estackoverflow(2);
    {
	struct object *proc = &estack_ob2;
	OBJECT_EXEC(proc, FALSE, TRUE, TRUE);
    }
}

static int
buildimage_prim(ee)    /* w h b/s mat proc       =>  cv */
		       /* w h b/s mat proc cmap  =>  cv */
    register struct execution_environment *ee;
{
    register struct object *proc;
    register struct object *matrix;
    register struct object *depth;
    register struct object *height;
    register struct object *width;
    register int psdepth;
    register int h;
    register int w;
    RMATRIX     cv_matrix;
    REF         cvref;
    int         rasterdepth;
    int         visdepth;
    int         given_cmap = 0;
    REF         cmapref;
    COLORMAP    cmap;

    check_ostackunderflow(5);

    if (ee->ostack_ptr[-1].type != colormap_type) {

	/*
	 * * 1st polymorphic form:   w h b/s mat proc =>  cv *
	 * 
	 * Bucket-of-pixels: output canvas will be assigned a linear gray gramp.
	 */
	proc = ee->ostack_ptr - 1;
	matrix = proc - 1;
	depth = matrix - 1;
	height = depth - 1;
	width = height - 1;

    } else {

	/*
	 * * 2nd polymorphic form:  w h b/s mat proc cmap  =>  cv *
	 * 
	 * Bucket-of-colors: output canvas will be assigned given colormap.
	 */
	check_ostackunderflow(6);
	cmapref = getref(&ee->ostack_ptr[-1]);
	proc = ee->ostack_ptr - 2;
	matrix = proc - 1;
	depth = matrix - 1;
	height = depth - 1;
	width = height - 1;

	cmap = cmap_ref(cmapref);
	given_cmap = 1;

	if (CMAP_IS_ZOMBIE(cmap)) {
	    declare_error(typecheck);
        }
    }

    if (!is_array_type(matrix->type)) {
	declare_error(typecheck);
    }
#define is_not_number(x) ((x)->type != real_type && (x)->type != integer_type)

    if (is_not_number(depth) || is_not_number(height) ||
	    is_not_number(width)) {
	declare_error(typecheck);
    }
#undef is_not_number
#define coerce_to_int(x) (((x)->type == integer_type) ? \
			  (x)->value.integer : \
			  (x)->value.real)

    psdepth = coerce_to_int(depth);	/* psdepth = (ncolors << 8) + depth */
    h = coerce_to_int(height);
    w = coerce_to_int(width);

#undef coerce_to_int

    if (w <= 0 || h <= 0) {
	declare_error(undefinedresult);
    }
    /* make sure depth of colormap visual matches requested depth */
    if (given_cmap && visual_get_visDepth(cmap->pVisual) != (psdepth & 0xFF)) {
	declare_error(typecheck);
    }
    if (psdepth == 24)
	psdepth = (3 << 8) + 8;	/* 24 bit images are RGB */
    if (psdepth == 32)
	psdepth = (4 << 8) + 8;	/* 32 bit images are CMYK */
    if (psdepth > 0x1FF) {	/* full color image */
	rasterdepth = 32;
	visdepth = 24;
	switch (psdepth & 0xFFF) {
	case (3 << 8) + 12:
	case (3 << 8) + 8:
	case (3 << 8) + 4:
	case (3 << 8) + 2:
	case (3 << 8) + 1:
	case (4 << 8) + 12:
	case (4 << 8) + 8:
	case (4 << 8) + 4:
	case (4 << 8) + 2:
	case (4 << 8) + 1:
	    break;
	default:
	    declare_error(rangecheck);
	}
    } else
	switch (psdepth &= 0xFF) {
	case 8:
	case 4:
	case 2:
	    rasterdepth = 8;
	    visdepth = 8;
	    break;
	case 1:
	    rasterdepth = 1;
	    visdepth = 1;
	    break;
	default:
	    declare_error(undefinedresult);
	}

    if (matrix->value.subarray.length == 0) {
	/* 
	 * Special case. Zero length matrix means that a 
	 * reasonable default matrix should be used 
	*/
	cv_matrix[0][0] = w;	cv_matrix[0][1] = 0;
	cv_matrix[1][0] = 0;	cv_matrix[1][1] = -h;
	cv_matrix[2][0] = 0;    cv_matrix[2][1] = h;
    }
    else {
	if (read_matrix(ee, matrix, cv_matrix) == NULL) {
	    assert(ee->error_code != no_error_code);
	    handle_error(ee, ee->error_code);
	    JUMP_NEW;
        } else if (cv_matrix[0][0] == 0 && cv_matrix[0][1] == 0 &&
	    cv_matrix[1][0] == 0 && cv_matrix[1][1] == 0 &&
	    cv_matrix[2][0] == 0 && cv_matrix[2][1] == 0) {
	    declare_error(undefinedresult); /* Matrix is singular */
        }
    }

    cvref = cs_create_orphan_canvas(rasterdepth, visdepth, w, h, cs_orphanscreen());
    if (is_ref_zero(cvref)) {
	declare_error(VMerror);
    }
    cs_setdefaultmatrix(cvref, cv_matrix);

    /* assign a colormap with linear ramps */
    {
	extern COLORMAP staticmaps_get_gray();
	OCANVAS     cv = ocv_ref(cvref);
	SCREENINFO  pScreen = cs_orphanscreen();

	/* if cmap not specified as arg, use colormap with linear ramp(s) */
	if (!given_cmap)
	    cmap = staticmaps_get_gray(cs_orphanscreen(), visdepth);

	if (!cv_set_colormap(cv, cmap)) {
	    declare_error(VMerror);
	}
    }

    /* 
    ** REMINDDDJ: if buildimage_cont fails (e.g. it encounters some data it doesn't like,
    ** it doesn't leave the original arguments on the stack (see the adj_ostack's below).
    ** This is not correct, but it's too risky to try to change right now.
    */
    object_decref(matrix);
    if (given_cmap)
        decref(cmapref);

    if (proc->type == null_type) {
	set_object_from_ref(width, cvref);
	adj_ostack(given_cmap ? -5 : -4);
	JUMP_OLD;
    } else {
	estack_p = buildimage_cont;
	estack_cnt = 4;
	set_object_from_ref(&estack_ob1, cvref);
	/* first,    psdepth,        remrow */
	estack_ob1.value.integer = ((unsigned long)1 << 31) + (psdepth<<16) + w;
	estack_ob2 = *proc;
	set_integer_object(&estack_ob3, 0);	/* pos */
	set_integer_object(&estack_ob4, w * h);	/* remaining */
	adj_ostack(given_cmap ? -6 : -5);
	JUMP_NEW;
    }
}

static int
imagemaskcanvas_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *canvas;
    register struct object *bool;

    /* boolean canvas => - */

    check_ostackunderflow(2);
    bool   = &ee->ostack_ptr[-2];
    canvas = &ee->ostack_ptr[-1];


    if ((canvas->type != xn_canvas_type && canvas->type != orphan_canvas_type)
					|| bool->type != boolean_type) {
	declare_error(typecheck);
    }

    if (!cs_imagecanvas(ee->gontext, getref(canvas), bool->value.boolean ? -1 : 1)) {
	declare_error(typecheck);
    }	

    object_decref(canvas);
    adj_ostack(-2);
    JUMP_OLD;
}


static enum error_type
writecanvas(ee, writeobj, whichwrite)
    register struct execution_environment *ee;
    register struct object *writeobj;
    int whichwrite;
{
    register PSFILE	*wfile;
    char		*filename;
    register int	fd;
    int			value;

    assert(is_file_type(writeobj->type) || is_string_type(writeobj->type));

    if (is_string_type(writeobj->type)) {
	filename = (char *)ALLOCATE_LOCAL(writeobj->value.substring.length);
	if (filename == NULL) {
	    return VMerror_error_code;
 	}

	obj_to_str(writeobj, filename);

	fd = osi_open_rasterfile(filename, "w");

        assert(fd >= 0 || fd == -1 || fd == -2);
        switch (fd) {
        case -1:
            DEALLOCATE_LOCAL(filename);
            return undefinedfilename_error_code;
        case -2:
            DEALLOCATE_LOCAL(filename);
            return VMerror_error_code;
        default:
            if ((wfile = psio_fdopen(fd, "w")) == 0) {
                DEALLOCATE_LOCAL(filename);
                return VMerror_error_code;
            }
            break;
        }
    } else {
	if ((wfile = corpus_of(*writeobj)->corpus.file.outbuf) == NULL)
	    return invalidaccess_error_code;
    }

    value = cs_writeimage(ee->gontext,wfile,~(whichwrite & 1),whichwrite & 2);

    if (is_string_type(writeobj->type)) {
	DEALLOCATE_LOCAL(filename);
	psio_close(wfile);
    }

    if (value == -1) {
	return invalidaccess_error_code;
    }

    if (value == -2) {
	return VMerror_error_code;
    }

    return no_error_code;
}

static int
writescreen_prim(ee)
    register struct execution_environment *ee;
{

    register struct object *file_string;
    enum error_type err;

    /* file | string => */

    check_ostackunderflow(1);
    file_string = &ee->ostack_ptr[-1];

    if (!is_string_type(file_string->type) && !is_file_type(file_string->type)) {
	declare_error(typecheck);
    }

    if ((err = writecanvas(ee, file_string, 0)) != no_error_code) {
	handle_error(ee, err);
	JUMP_NEW;
    }

    object_decref(file_string);
    adj_ostack(-1);
    JUMP_OLD;
}


static int
eowritescreen_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *file_string;
    enum error_type err;

    /* file | string => - */

    check_ostackunderflow(1);
    file_string = &ee->ostack_ptr[-1];

    if (!is_string_type(file_string->type) && !is_file_type(file_string->type)) {
	declare_error(typecheck);
    }

    if ((err = writecanvas(ee, file_string, 1)) != no_error_code) {
	handle_error(ee, err);
	JUMP_NEW;
    }

    object_decref(file_string);
    adj_ostack(-1);
    JUMP_OLD;
}


static int
writecanvas_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *file_string;
    enum error_type err;

    /* file | string => - */

    check_ostackunderflow(1);
    file_string = &ee->ostack_ptr[-1];

    if (!is_string_type(file_string->type) && !is_file_type(file_string->type)) {
	declare_error(typecheck);
    }

    if ((err = writecanvas(ee, file_string, 2)) != no_error_code) {
	handle_error(ee, err);
	JUMP_NEW;
    }

    object_decref(file_string);
    adj_ostack(-1);
    JUMP_OLD;
}


static int
eowritecanvas_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *file_string;
    enum error_type err;

    /* file | string => - */

    check_ostackunderflow(1);
    file_string = &ee->ostack_ptr[-1];

    if (!is_string_type(file_string->type) && !is_file_type(file_string->type)) {
	declare_error(typecheck);
    }

    if ((err = writecanvas(ee, file_string, 3)) != no_error_code) {
	handle_error(ee, err);
	JUMP_NEW;
    }

    object_decref(file_string);
    adj_ostack(-1);
    JUMP_OLD;
}

static int
imagepath_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *which;
    register struct object *canvas;
    extern SHAPE sh_Mask_Shape();
    SHAPE       shape;
    RASTER      ras;
    OCANVAS     ocv;

    /* bool canvas => - */

    check_ostackunderflow(2);

    which = ee->ostack_ptr-2;
    canvas = ee->ostack_ptr-1;

    if (canvas->type != orphan_canvas_type ||
        which->type != boolean_type) {
        declare_error(typecheck);
    }

    ocv = ocv_ref(getref(canvas));
    if (canvas_get_depth(ocv) != 1) {
        declare_error(rangecheck);
    }

    ras = canvas_get_retainedpart(ocv);
    shape = sh_Mask_Shape(
                          Get_Raster(ras, RAS_DATA),
                          Get_Raster(ras, RAS_WIDTH),
                          Get_Raster(ras, RAS_HEIGHT),
                          Get_Raster(ras, RAS_LINEBYTES),
                          Get_Raster(ras, RAS_DEPTH),
                          which->value.boolean);
    cs_setpath(ee->gontext, shape);
    cs_destroyshape(shape);

    object_decref(canvas);

    adj_ostack(-2);

    JUMP_OLD;
}

void
initialize_ps_gr_image()
{

    define_debug_operator(".buildimage_cont", buildimage_cont);
}


dno_ps_grimage(NeWSPackage)
    DICT *NeWSPackage;
{
    define_package_operator("readcanvas", readcanvas_prim, NeWSPackage);
    define_package_operator("writecanvas", writecanvas_prim, NeWSPackage);
    define_package_operator("eowritecanvas", eowritecanvas_prim, NeWSPackage);
    define_package_operator("writescreen", writescreen_prim, NeWSPackage);
    define_package_operator("eowritescreen", eowritescreen_prim, NeWSPackage);

    define_package_operator("imagepath", imagepath_prim, NeWSPackage);
    define_package_operator("imagecanvas", imagecanvas_prim, NeWSPackage);
    define_package_operator("buildimage", buildimage_prim, NeWSPackage);
    define_package_operator("imagemaskcanvas", imagemaskcanvas_prim,
	NeWSPackage);	
    define_package_operator("getbbox", getbbox_prim, NeWSPackage);
    define_package_operator("copyarea", copyarea_prim, NeWSPackage);
    define_package_operator("eocopyarea", eocopyarea_prim, NeWSPackage);
}
