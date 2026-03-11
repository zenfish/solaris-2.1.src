#ident "@(#)foliofam.c	24.38 92/09/04 LIBCSCRIPT SMI"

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
 * Folio font family operations.
 */

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>

#ifdef FOLIO

#include <sys/types.h>
#include <sys/stat.h>
#include "cv_common.h"
#include "textrend.h"
#include <cscript/cs_psfont.h>
#include <cscript/cs_context.h>
#include <math.h>
#include <string.h>

#undef abs
#undef max
#undef min

#include <folio/cdefs.h>
#include <folio/gdefs.h>
#include <folio/typesclr.h>
#include <folio.private/path.h>
#include <folio.private/arc.h>

#include <palloc/memaccount.h>
#include <Core/misc.h>		/* misc accouting types */

#include <NeWS/PostScript.h>

#define MAX_CLASS_NAME_LEN	20
#define MAX_DEVICE_NAME_LEN	100
#define USHRT_MAX  65535

extern unsigned core_family;

extern unsigned char ReverseBitsInByte[];

static RMATRIX unitmatrix[3][2] = { 1.0, 0.0, 0.0, 1.0, 0.0, 0.0};
static RMATRIX thousandmatrix[3][2] = { 1000.0, 0.0, 0.0, 1000.0, 0.0, 0.0};
FONTFAMILY folio_lastfamily;
static folio_initialized = 0;
static trans_dTrans trans;
static int class_is_set = 0;
static char cur_class[MAX_CLASS_NAME_LEN] = "SCREEN";
static char cur_device[MAX_DEVICE_NAME_LEN] = "/dev/fb";

struct f3_properties {
    char *name;
    int   len;
};
static struct f3_properties f3_props[]= {
    "FONTNAME_REGISTRY", 17,
    "FOUNDRY", 7,
    "FAMILY_NAME", 11,
    "WEIGHT_NAME", 11,
    "SLANT", 5,
    "SETWIDTH_NAME", 13,
    "ADD_STYLE_NAME", 14,
    "SPACING", 7,
    "CHARSET_REGISTRY", 16,
    "CHARSET_ENCODING", 16,
    0, 0
};

#ifdef NEWSHAPE
#define Real float
#else
#define Real fract
#endif

static void
folio_initialize_folio()
{
    type_BootInit();
    type_SetPixelRatio(1.0);
    type_SetSize(1.0);
    type_SetDevice(cur_class, cur_device);
    folio_initialized = 1;
}

folio_set_device_name(class, device)
    struct object *class;
    struct object *device;
{
    char class_buf[MAX_CLASS_NAME_LEN];
    char device_buf[MAX_DEVICE_NAME_LEN];
    int name_len;

    assert(is_string_type(class->type));
    assert(is_string_type(device->type));

    if (!folio_initialized)
	folio_initialize_folio();

    name_len = class->value.substring.length;
    if (name_len >= sizeof(class_buf))
	name_len = sizeof(class_buf) - 1;
    sprintf(class_buf, "%.*s", name_len,
	    corpus_of(getref(class))->corpus.string.chars
	    + class->value.substring.start);

    name_len = device->value.substring.length;
    if (name_len >= sizeof(device_buf))
	name_len = sizeof(device_buf) - 1;
    sprintf(device_buf, "%.*s", name_len,
	    corpus_of(getref(device))->corpus.string.chars
	    + device->value.substring.start);

    /* If the names are the same, don't bother (and don't return an error). */
    if (!strcmp(class_buf, cur_class) && !strcmp(device_buf, cur_device))
	return 1;

    /* The class can only be changed once (for now). */
    if (class_is_set)
	return 0;

    strcpy(cur_class, class_buf);
    strcpy(cur_device, device_buf);
    type_SetDevice(cur_class, cur_device);
    class_is_set = 1;

    /* Force a font revalidation. */
    folio_lastfamily = (FONTFAMILY) NULL;

    return 1;
}

folio_check_font(family)
    FONTFAMILY family;
{
    return folio_set_font(family);
}

folio_set_font(family)
    FONTFAMILY family;
{
    if (!folio_initialized)
	folio_initialize_folio();

    if (folio_lastfamily != family) {
	char        fname[400];

	if (family->directory == 0 || family->FolioName == 0)
	    return 0;
	(void) sprintf(fname, "%s/%s", family->directory, family->FolioName);
	if (!type_SetFont(fname)) {
	    switch (type_Error()) {
	    case type_OPENERR:
		current_process->error_detail = ".f3b font file not found";
		break;
	    case type_INVALIDERR:
		current_process->error_detail = "corrupted .f3b font file";
		break;
	    case type_DENIEDERR:
		current_process->error_detail = "access denied (no license)";
		break;
	    case type_MEMERR:
		current_process->error_detail = "out of memory";
		break;
	    default:
		current_process->error_detail = NULL;
		break;
	    }
	    /*
	     * Even though the setfont failed, Folio has cleared
	     * their internal font name, so we must clear our
	     * concept of the "last font" to keep in synch.
	     */
	    folio_lastfamily = 0;
	    return 0;
	}
	folio_lastfamily = family;
    }
    return 1;
}

folio_set_matrix(matrix)
    RMATRIX matrix;
{
    if (!folio_initialized)
	folio_initialize_folio();

    if (trans.a != matrix[0][0] || trans.b != matrix[0][1]
	    || trans.c != matrix[1][0] || trans.d != matrix[1][1]) {
	trans.a = matrix[0][0];
	trans.b = matrix[0][1];
	trans.c = matrix[1][0];
	trans.d = matrix[1][1];
	trans.dx = 0.0;
	trans.dy = 0.0;
	type_SetTrans(&trans);
    }
    return 1;
}

folio_set_properties(font, psfont)
FONT    font;
PSFONT	psfont;
{
    struct foliohdr {
    		int         magic;
        	int         offset;
        	char        lf;
        	char        name[5000];
    } foliohdr;

    XFONT_PROP	*props;
    XFONT_PROP	*new_props;
    char        fname[400];
    int		fd;
    int		nprops = 6;
    Unsgn32	nchars;
    Unsgn32	index;
    Unsgn16	*remap;
    register	j;
    fract 	sum = 0;
    register	char	*fs;
    register	char	*start;
    struct	wglyph	*wg;
    CALC_INFO	ci;

    if (font->properties)
	return;

    /* Generate X11 numeric properties */
    props = (XFONT_PROP *) palloc(cs_font_pool, nprops*sizeof(XFONT_PROP));
    if (props == (XFONT_PROP *)0) {
	current_process->error_detail = NULL;
	return;
    }
    props[0].name = MakeAtom("PIXEL_SIZE", 10, 1);
    props[0].value = irint(font->matrix[1][1]);
    props[1].name = MakeAtom("POINT_SIZE", 10, 1);
    props[1].value = irint(font->matrix[1][1] * 10);
    props[2].name = MakeAtom("RESOLUTION_X", 12, 1);
    props[2].value = 72;
    props[3].name = MakeAtom("RESOLUTION_Y", 12, 1);
    props[3].value = 72;
    props[4].name = MakeAtom("AVERAGE_WIDTH", 13, 1);
    set_calc_info(ci, psfont, psfont, -1, 0, 0);
    if (font->encoding == RowEncoding) {
	/*
	 * For a row encoded font, only a subset of the glyphs
	 * appear to X11 applications, so only check those glyphs
	 * and use the remap of the font, since it indicates which
	 * glyphs are to be visible from X11.
	 */
	remap = psfont->remap;
	nchars = (psfont->row == USHRT_MAX ? 0 : 256);
    } else {
	remap = 0;
	nchars = font_get_nglyphs(font);
    }
    if (nchars) {
      for (index = 0; index < nchars; index++) {
	wg = font_get_mapped_wglyph_X_1d(font, &ci, index, remap, 0, 0,
					 BC_WIDTH_AND_SIZE_ONLY);
	assert(wg != NULL);
	sum += wg->width.x;
      }
      props[4].value = roundfr(frmul(frdiv(sum, fracti(font->nglyphs)),
				     fracti(10)));
    } else {
      /* AVERAGE_WIDTH is set to 0 here, and changed later in fontinfo.c
	 after it has been calculated. */
      props[4].value = 0;
    }
    props[5].name = 0;
    props[5].value = 0;

    font->propalloc = 1;
    font->properties = props;

    /* REMIND:  The following code to parse property information from the F3
     * file should be replaced by a generalized call to TypeScaler.
     */
    sprintf(fname, "%s/%s", font->fam.family->directory,
			    font->fam.family->FolioName);
    if ((fd = open (fname, 0)) < 0) {
	return;
    }
    j = read(fd, &foliohdr, sizeof foliohdr - 1);
    close (fd);
    if (j <= 0) {
	return;
    }
    ((char *) &foliohdr)[j] = 0;
    for (fs = foliohdr.name; *fs; fs++)
	if (*fs == '\n') {
	    for (j = 0; f3_props[j].name; j++)
	        if (strncmp(fs + 1, f3_props[j].name, f3_props[j].len) == 0) {
    		    new_props = (XFONT_PROP *) palloc(cs_font_pool,
				(nprops + 1)*sizeof(XFONT_PROP));
    		    if (new_props == (XFONT_PROP *)0) {
			return;
    		    }
		    new_props[0].name = MakeAtom(f3_props[j].name,
						 f3_props[j].len, 1);
		    fs += f3_props[j].len + 1;
		    while ((*fs == ' ') || (*fs == '\t')) 
			fs++;

		    /* Empty property */
		    if (*fs == '\n' || !*fs) {
		        new_props[0].value = MakeAtom("", 0, 1);

		    /* Integer property -- no atom necessary */
		    /* special case for CHARSET_ENCODING since not quoted */
		    } else if (isdigit(*fs) && 
		        (strcmp("CHARSET_ENCODING", f3_props[j].name) != 0)) {
			start = fs;
			do {
			    fs++;
			} while (isdigit(*fs));
		        new_props[0].value = atoi(start);

		    /* Quoted string -- strip quotes before atomizing */
		    } else if (*fs == '"') {
			fs++;
			start = fs;
			do {
			    fs++;
			} while (*fs && (*fs != '"') && (*fs != '\n'));
		        new_props[0].value = MakeAtom(start, fs - start, 1);

		    /* Assume anything else is an unquoted but valid string */
		    } else {
			start = fs;
			do {
			    fs++;
			} while (*fs && *fs != '\n');
		        new_props[0].value = MakeAtom(start, fs - start, 1);
		    }

		    if (*fs == '\n')
			fs--;

		    xnewscopy((char *)&new_props[1], (char *)props,
			   nprops*sizeof(XFONT_PROP));
		    pfree(props);
		    props = new_props;
		    font->properties = props;
		    nprops++;
		}
	}
}

void
folio_initialize_font(font, dir)
    FONT        font;
    char       *dir;
{
    FONTFAMILY  family = font->fam.family;
    bbox_dBBox  ubbox;
    bbox_iBBox  bbox;
    pair_dXY    disp;
    int         bboxcode = -1;
    float       tc, td;

    if (!folio_set_font(family)) {
	/* We can't return an error from here, so ignore the details. */
	current_process->error_detail = NULL;
	return;
    }

    if (is_array_type(family->encoding.array.type)) {
	if (family->encoding.array.value.subarray.length >= 1) {
	    struct corpus *nec;
	    struct object *necp;
	    struct object *obj;
	    extern struct object BBoxGlyph;

	    nec = corpus_of(family->encoding.array);
	    necp = nec->corpus.array.objects +
		family->encoding.array.value.subarray.start;
	    if (necp->type == dictionary_type) {
		obj = FindObjectInDict(BBoxGlyph, dict_of(getref(necp)));
		if (obj && obj->type == integer_type) {
		    bboxcode = obj->value.integer;
		    if (bboxcode >= 0)
			bboxcode += font->verticaloffset;
		}
	    }
	}
    }

    folio_set_matrix(font->matrix);
    if (bboxcode >= 0) {
	type_SetCode(bboxcode);
	if (type_InitAccess()) {
	    type_GetBBox(&bbox);
	    type_GetDisplacement(&disp);

	    bbox.lox = floor(bbox.lox + disp.x);
	    bbox.loy = floor(bbox.loy + disp.y);
	    bbox.hix = ceil(bbox.hix + disp.x);
	    bbox.hiy = ceil(bbox.hiy + disp.y);
	} else {
	    bboxcode = -1;
	}
    }
    if (bboxcode < 0) {
	bbox_dBBox  dbbox;

	if (!f3_GetFontBBox(&trans, &dbbox))
	    return;

	/*
	 * This is basically a guess as to what the size of characters
	 * in this font will really be, since the folio fill code may
	 * go outside this box.  So we add one pixel all around.
	 */
	bbox.lox = (int) floor(dbbox.lox) - 1;
	bbox.loy = (int) floor(dbbox.loy) - 1;
	bbox.hix = (int) ceil(dbbox.hix) + 1;
	bbox.hiy = (int) ceil(dbbox.hiy) + 1;
    }
    font->size.x = bbox.hix - bbox.lox;
    font->size.y = bbox.hiy - bbox.loy;
    font->origin.x = -bbox.lox;
    font->origin.y = font->size.y + bbox.loy;

    if (bboxcode >= 0) {
	folio_set_matrix(thousandmatrix);
	if (type_InitAccess()) {
	    type_GetBBox(&bbox);
	    type_GetDisplacement(&disp);

	    /*
	     * Folio pads the glyph bounding boxes by a pixel to
	     * account for pixelization anomalies when rendering.
	     * Subtract the pixel for more accurate ascents.
	     */
	    ubbox.lox = ((bbox.lox + 1) + disp.x) / 1000.0;
	    ubbox.loy = ((bbox.loy + 1) + disp.y) / 1000.0;
	    ubbox.hix = ((bbox.hix - 1) + disp.x) / 1000.0;
	    ubbox.hiy = ((bbox.hiy - 1) + disp.y) / 1000.0;
	} else {
	    bboxcode = -1;
	}
    }
    if (bboxcode < 0) {
	folio_set_matrix(unitmatrix);
	f3_GetFontBBox(&trans, &ubbox);
    }
    tc = font->matrix[1][0];
    td = font->matrix[1][1];
    if (tc < 0) {
	font->ascent.x = fractf(floor(ubbox.hiy * tc));
	font->descent.x = fractf(ceil(ubbox.loy * tc));
    } else {
	font->ascent.x = fractf(ceil(ubbox.hiy * tc));
	font->descent.x = fractf(floor(ubbox.loy * tc));
    }
    if (td < 0) {
	font->ascent.y = fractf(floor(ubbox.hiy * td));
	font->descent.y = fractf(ceil(ubbox.loy * td));
    } else {
	font->ascent.y = fractf(ceil(ubbox.hiy * td));
	font->descent.y = fractf(floor(ubbox.loy * td));
    }

    /* Properties supplied on demand in folio_set_property(). */
    font->properties = 0;
    font->propalloc = 0;
}

extern REF glyph_concretefont();
extern void glyph_buildfont();

static void
folio_buildchar(font, ci, charindex, dir, px, py, op)
    FONT font;
    CALC_INFO *ci;
    unsigned short charindex;
    char       *dir;
    Real        px,
                py;
    enum ff_buildchar_op op;
{
    extern int		cachelimit;
    extern Sgn32 cachetablesize,/* for FONTSIZE macro */
                cachemark,	/* for FONTSIZE macro */
                cachesize;	/* for FONTSIZE macro */
    extern FONT *cachetable;	/* for FONTSIZE macro */
    extern struct sh_glyph EmptyGlyph;
    struct wglyph *g;
    bbox_iBBox  bbox;
    pair_dXY    pair,
                disp;
    type_memory mem;
    struct lpoint size;
    Sgn32	code;
    struct object name;
#ifdef NEWSPLATE
    extern short IN_RECORDING_MODE;
#endif /* NEWSPLATE */

    if (!folio_set_font(font->fam.family)) {
	/* We can't return an error from here, so ignore the details. */
	current_process->error_detail = NULL;
	return;
    }
    code = trfontcode(charindex, ci, font, &name);
    type_SetCode(code);

    if (instancedict_of(font->fam.family)) {
	struct rpoint pts[4];
	register int i, val;

	/*
	 * The user has modified the metrics, we
	 * have to do this the hard way.
	 */

	if (!ps_modify_metrics(font, ci, code, name,
			       &bbox, &pair, &disp))
	    return;
	cs_mdtransform(font->matrix,
		       pair.x * .001, pair.y * .001,
		       &pair.x, &pair.y);
	cs_mdtransform(font->matrix,
		       disp.x * .001, disp.y * .001,
		       &disp.x, &disp.y);
	cs_mdtransform(font->matrix,
		       bbox.lox * .001, bbox.loy * .001,
		       &pts[0].x, &pts[0].y);
	cs_mdtransform(font->matrix,
		       bbox.lox * .001, bbox.hiy * .001,
		       &pts[1].x, &pts[1].y);
	cs_mdtransform(font->matrix,
		       bbox.hix * .001, bbox.hiy * .001,
		       &pts[2].x, &pts[2].y);
	cs_mdtransform(font->matrix,
		       bbox.hix * .001, bbox.loy * .001,
		       &pts[3].x, &pts[3].y);
	bbox.lox = floor(pts[0].x);
	bbox.hix = ceil(pts[0].x);
	bbox.loy = floor(pts[0].y);
	bbox.hiy = ceil(pts[0].y);
	for (i = 1; i < 4; ++i) {
	    val = floor(pts[i].x);
	    if (bbox.lox > val)
		bbox.lox = val;
	    val = ceil(pts[i].x);
	    if (bbox.hix < val)
		bbox.hix = val;
	    val = floor(pts[i].y);
	    if (bbox.loy > val)
		bbox.loy = val;
	    val = ceil(pts[i].y);
	    if (bbox.hiy < val)
		bbox.hiy = val;
	}
	/* enlarge bbox to include special marking/filling cases */
	bbox.lox -= 1;
	bbox.loy -= 1;
	bbox.hix += 1;
	bbox.hiy += 1;
    } else {
	folio_set_matrix(font->matrix);
	if (!type_InitAccess()) {
	    /*
	     * Folio does not recognize this character code.
	     * Make sure we don't ask for this glyph again by
	     * setting the glyph to the empty glyph.
	     */
	    font->glyphs[charindex].glyph = &EmptyGlyph;
	    return;
	}
	type_GetBBox(&bbox);
	type_GetAdvance(&pair);
	type_GetDisplacement(&disp);
    }

    g = &font->glyphs[charindex];
    if (g->width.x == 0 && g->width.y == 0) {
	g->width.x = fractf(pair.x);
	g->width.y = -fractf(pair.y);
	if (g->width.y != 0 || g->width.x < 0) {
	    font->left_to_right = 0;
	    font->monotonic = 0; /* For safety */
	}
    }

    if (charindex == 0) {
	/* Handle /.notdef case. */
	g->glyph = &EmptyGlyph;
	return;
    }

    /*
     * For the WIDTH_AND_SIZE_ONLY and PAINT ops, build a glyph.
     */

    if (op != BC_WIDTH_ONLY) {
	size.x = bbox.hix - bbox.lox;
	size.y = bbox.hiy - bbox.loy;

	g->origin.x = irint(-disp.x) - bbox.lox;
	g->origin.y = irint(disp.y) + bbox.hiy;

	if ((size.x * size.y) / 8 <= cachelimit) {
	    Pool	*outer_pool;	/* make sure glyph in font pool */
	    Uns32	glyphsize;
	    GLYPH	newglyph;
	    int diff, left, top;

	    mem.origin.x = bbox.lox;
	    mem.origin.y = bbox.loy;
	    mem.height = size.y;
	    mem.width = (size.x + 31) & ~31;

	    outer_pool = pset_default_pool(cs_font_pool);
/* if NEWSPLATE, Create_Glyph will add 4 extra bytes to glyph */
/* data area for a unique id */
	    g->glyph = Create_Glyph(RAS_OPT_SPEED | RAS_ALIGN_32,
				    size.x,
				    size.y);
	    (void)pset_default_pool(outer_pool);

#ifdef NEWSPLATE
	    if (IN_RECORDING_MODE) { /* temporary hack */
		uint32      *id_p;

		id_p = (uint32 *) (g->glyph + 1);
		*id_p = (uint32) (&font->glyphs[charindex]);
		mem.bitmap = (uint32 *) (id_p + 1);
	    } else
#endif /* NEWSPLATE */
		mem.bitmap = (uint32 *) (g->glyph + 1);

	    memset((char *) mem.bitmap, 0, (mem.width >> 3) * mem.height);
	    type_MakeBitmap(&mem, FALSE);
#ifdef LITTLEENDIAN
	    {
#define R	ReverseBitsInByte
		unsigned long *p   = (unsigned long *) mem.bitmap;
		int	           cnt = mem.height * (mem.width >> 5);
		while (--cnt >= 0) {
		    unsigned long w = *p;
		    *p = (R[w >> 24])
			| (R[(w >> 16) & 0xFF] << 8)
			| (R[(w >> 8) & 0xFF] << 16)
			| (R[w & 0xFF] << 24);
		    p++;
		}
	    }
#endif

	    outer_pool = pset_default_pool(cs_font_pool);
	    newglyph = (GLYPH)sh_Optimize_Glyph(g->glyph, &left, &top);
	    outer_pool = pset_default_pool(cs_font_pool);
	    if (newglyph) {
		Destroy_Glyph(g->glyph);
		g->glyph = newglyph;
		g->origin.x -= left;
		g->origin.y -= top;
		size.x = Get_Glyph(newglyph, GLYPH_WIDTH);
		size.y = Get_Glyph(newglyph, GLYPH_HEIGHT);
	    }

	    /*
	     * Add the size of the new glyph to the size of the font
	     * and do appropriate accounting.  All done in the macro.
	     */
	    glyphsize = Get_Glyph(g->glyph, GLYPH_SIZE);
	    MA_destroy(sh_shapes_family, 0, glyphsize);
	    FONTSIZE(font, glyphsize);

	    /* Just in case, adjust the font size and origin if needed. */

	    if ((diff = g->origin.y - font->origin.y) > 0) {
		font->origin.y += diff;
		font->size.y += diff;
	    }
	    if ((diff = (size.y - g->origin.y)
		 - (font->size.y - font->origin.y)) > 0)
		font->size.y += diff;

	    if ((diff = g->origin.x - font->origin.x) > 0) {
		font->origin.x += diff;
		font->size.x += diff;
	    }
	    if ((diff = (size.x - g->origin.x)
		 - (font->size.x - font->origin.x)) > 0)
		font->size.x += diff;

	} else { /* the glyph is too big to cache */

	    this_glyph_size = size;

	    if (op == BC_PAINT) {
		GRAPHICS_CONTEXT gc;
		REF         gcref;
		CONTEXT     ctx;
		void (*chpath) ();

		gc = (GRAPHICS_CONTEXT)(entity_addr(current_process->gontext));
		gcref = cs_create_copy_of_context(gc);
		gc = (GRAPHICS_CONTEXT)(entity_addr(gcref));
		cv_newpath(gc);
		ctx = gc_get_context(gc);
#ifndef NEWSHAPE
		Draw_F2D(ctx, PT_MOVE, floatfr(px), floatfr(py));
#else
		Draw_F2D(ctx, PT_MOVE, px, py);
#endif
		ctx->CTX_PATH->path_mark =	
	ctx->CTX_PATH->path_cur =
		ctx->CTX_PATH->path_penofs =
		    ctx->ctx_buf_ptr - ctx->ctx_buf_top;
		ctx->ctx_buf_ptr->b.t = PATH_END;
		chpath = font->fam.family->m.ops->charpath;
		if (chpath != 0)
		    (*chpath) (gc, font, ci, charindex);
		renderPath(gc, CTX_SHADE_SOLID, CTX_FILL_NONZERO);
		cv_kill_only_context(gc);
	    }
	}
    }
#ifdef DEBUGWIDTHS
    else {
	fract       error;
	type_GetAdvance(&pair);
	error = g->width.x - fractf(pair.x);
	if (error < 0)
	    error = -error;
	if (error > fraction(1, 8))
	    Printf("Width error on '%c', size=%g, right=%g, wrong=%g\n",
		   charindex, font->matrix[0][0],
		   floatfr(g->width.x), pair.x);
    }
#endif
}



extern path_handler *type_path;

static void
folio_charpath(gc, f, ci, charindex)
    GRAPHICS_CONTEXT	gc;
    FONT	f;
    CALC_INFO *ci;
    unsigned short charindex;
{
    CONTEXT     ctx = gc_get_context(gc);
    POINT_F2D base, origin, pen;
    int		degree = 0;
    pair_dXY    advance;
    pair_dXY    displacement;
    bbox_iBBox  bbox;
    struct object name;
    Sgn32	code;

    origin = *(POINT_F2D *) Get_Context(ctx, CTX_PATH_RASTER_PEN);
#ifndef NEWSHAPE
    if (Point_Type(&origin) == PT_BIN2D) {
	float x, y;
	x = floatfr(((POINT_B2D *)&origin)->x);
	y = floatfr(((POINT_B2D *)&origin)->y);
	Point_F2D(&origin, x, y);
    }
#endif /* NEWSHAPE */

    if (!folio_set_font(f->fam.family)) {
	/* We can't return an error from here, so ignore the details. */
	current_process->error_detail = NULL;
	return;
    }
    code = trfontcode(charindex, ci, f, &name);
    type_SetCode(code);
    Update_Path(ctx->CTX_PATH, ctx);
	if (instancedict_of(f->fam.family)) {
	    /*
	     * The user has modified the metrics, we
	     * have to do this the hard way.
	     */

	    if (!ps_modify_metrics(f, ci, code, name,
				   &bbox, &advance, &displacement))
		return;
	    cs_mdtransform(f->matrix,
			   advance.x * .001, advance.y * .001,
			   &advance.x, &advance.y);
	    cs_mdtransform(f->matrix,
			   displacement.x * .001, displacement.y * .001,
			   &displacement.x, &displacement.y);
	} else {
	    folio_set_matrix(f->matrix);
	    if (!type_InitAccess())
		return;
	    type_GetAdvance(&advance);
	    type_GetDisplacement(&displacement);
	}
	base = origin;
	base.x += displacement.x;
	base.y -= displacement.y;
	Point_F2D(&pen, -1.0E20, -1.0E20);
	while ((*type_path->NextSubpath) ()) {
	    arc_frSegment frarc;

	    while ((*type_path->NextArc) (&frarc)) {
		float	ax, ay, bx, by, cx, cy, dx, dy;
		float	shift = (1 << type_path->LShift) / 65536.0;

		switch (frarc.type) {
		case arc_BEZIERTYPE:
		    dx =  frarc.d.x * shift + base.x;
		    dy = -frarc.d.y * shift + base.y;
		    /* NO BREAK */
		case arc_CONICTYPE:
		    cx =  frarc.c.x * shift + base.x;
		    cy = -frarc.c.y * shift + base.y;
		    /* NO BREAK */
		case arc_LINETYPE:
		    bx =  frarc.b.x * shift + base.x;
		    by = -frarc.b.y * shift + base.y;
		    ax =  frarc.a.x * shift + base.x;
		    ay = -frarc.a.y * shift + base.y;
		    break;
		}

		if (ax != pen.x || ay != pen.y) {
		    Draw_F2D(ctx, PT_MOVE, ax, ay);
		}

		switch (frarc.type) {
		case arc_LINETYPE:
		    Draw_F2D(ctx, PT_LINE, bx, by);
		    Point_F2D(&pen, bx, by);
		    break;
		case arc_CONICTYPE:
		    if (degree != 3) {
			degree = 3;
			Curve(ctx, PATH_CURVE_BEZIER, 3);
		    }
		    Draw_F2H(ctx, PT_CURVE, bx, by, floatfr(frarc.sh));
		    Draw_F2H(ctx, PT_CURVE, cx, cy, 1.0);
		    Point_F2D(&pen, cx, cy);
		    break;
		case arc_BEZIERTYPE:
		    if (degree != 4) {
			degree = 4;
			Curve(ctx, PATH_CURVE_BEZIER, 4);
		    }
		    Draw_F2D(ctx, PT_CURVE, bx, by);
		    Draw_F2D(ctx, PT_CURVE, cx, cy);
		    Draw_F2D(ctx, PT_CURVE, dx, dy);
		    Point_F2D(&pen, dx, dy);
		    break;
		default:
		    assert(0);
		}
	    }
	    CloseSubpath(ctx);
	}
	origin.x += advance.x;
	origin.y -= advance.y;
    Draw_F2D(ctx, PT_MOVE, origin.x, origin.y);
    ctx->CTX_PATH->path_mark =
    ctx->CTX_PATH->path_cur =
    ctx->CTX_PATH->path_penofs =
	ctx->ctx_buf_ptr - ctx->ctx_buf_top;
    ctx->ctx_buf_ptr->b.t = PATH_END;
    if (type_IsProtected("PATHFORALL", "")) {
	Protect_Path(ctx->CTX_PATH);
    }
}

void
cs_folio_get_bbox(family, lox, loy, hix, hiy)
    FONTFAMILY family;
    float *lox;
    float *loy;
    float *hix;
    float *hiy;
{
    bbox_dBBox ubbox;
    int        bboxcode = -1;

    if (!folio_set_font(family)) {
	/* We can't return an error from here, so ignore the details. */
	current_process->error_detail = NULL;
	return;
    }

    if (is_array_type(family->encoding.array.type)) {
	if (family->encoding.array.value.subarray.length >= 1) {
	    struct corpus *nec;
	    struct object *necp;
	    struct object *obj;
	    extern struct object BBoxGlyph;

	    nec = corpus_of(family->encoding.array);
	    necp = nec->corpus.array.objects +
		family->encoding.array.value.subarray.start;
	    if (necp->type == dictionary_type) {
		obj = FindObjectInDict(BBoxGlyph, dict_of(getref(necp)));
		if (obj && obj->type == integer_type
			&& obj->value.integer >= 0) {
		    folio_set_matrix(thousandmatrix);
		    type_SetCode(obj->value.integer);
		    if (type_InitAccess()) {
			bbox_iBBox  bbox;
			pair_dXY    disp;

			type_GetBBox(&bbox);
			type_GetDisplacement(&disp);

			/*
			 * Folio pads the glyph bounding boxes by a pixel to
			 * account for pixelization anomalies when rendering.
			 * Subtract the pixel for more accurate FontBBox.
			 */
			*lox = ((bbox.lox + 1) + disp.x) / 1000.0;
			*loy = ((bbox.loy + 1) + disp.y) / 1000.0;
			*hix = ((bbox.hix - 1) + disp.x) / 1000.0;
			*hiy = ((bbox.hiy - 1) + disp.y) / 1000.0;
			return;
		    }
		}
	    }
	}
    }

    folio_set_matrix(unitmatrix);

    f3_GetFontBBox(&trans, &ubbox);

    *lox = ubbox.lox;
    *loy = ubbox.loy;
    *hix = ubbox.hix;
    *hiy = ubbox.hiy;
}

void
  folio_get_bbox_metrics(family, fmatrix, lox, loy, hix, hiy, width)
FONTFAMILY family;
RMATRIX fmatrix;
int *lox, *loy, *hix, *hiy, *width;
{
  
  bbox_iBBox ubbox;
  int        bboxcode = -1;
  pair_dXY  pair;
  
  if (!folio_set_font(family)) {
    /* We can't return an error from here, so ignore the details. */
    current_process->error_detail = NULL;
    return;
  }
  
  if (is_array_type(family->encoding.array.type)) {
    if (family->encoding.array.value.subarray.length >= 1) {
      struct corpus *nec;
      struct object *necp;
      struct object *obj;
      extern struct object BBoxGlyph;
      
      nec = corpus_of(family->encoding.array);
      necp = nec->corpus.array.objects +
	family->encoding.array.value.subarray.start;
      if (necp->type == dictionary_type) {
	obj = FindObjectInDict(BBoxGlyph, dict_of(getref(necp)));
	
	if (obj && obj->type == integer_type
	    && obj->value.integer >= 0) {
	  folio_set_matrix(fmatrix);
	  type_SetCode(obj->value.integer);
	  if (type_InitAccess()) {
	    bbox_iBBox  bbox;
	    pair_dXY    disp;
	    
	    type_GetBBox(&bbox);
	    type_GetAdvance(&pair);
	    type_GetDisplacement(&disp);
	    
	    *lox = (bbox.lox + irint(disp.x));
	    *loy = (bbox.loy + irint(disp.y));
	    *hix = (bbox.hix + irint(disp.x));
	    *hiy = (bbox.hiy + irint(disp.y));
	    *width = irint(pair.x);
	    return;
	  }
	}
      }
    }
  }
}

static void
oops()
{
    assert(1);
}

struct fontfamily_opsvector folio_ops = {
    folio_initialize_font,
    glyph_concretefont,
    glyph_buildfont,
    folio_buildchar,
    folio_charpath,
    oops
};

#else				/* ! FOLIO */

#include <Core/defs.h>

static void
oops()
{
    assert(1);
}

typedef void (*void_fun)();
struct fontfamily_opsvector {
	void_fun	fun1;
	void_fun	fun2;
	void_fun	fun3;
	void_fun	fun4;
	void_fun	fun5;
	void_fun	fun6;
};

cs_folio_get_bbox()
{
    assert(1);
}

struct fontfamily_opsvector folio_ops = {
    oops, oops, oops, oops, oops, oops
};

#endif				/* FOLIO */

