#ident "@(#)definefont.c	24.28 92/02/18 LIBNUCLEUS SMI"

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
#include <math.h>
#include <cscript/cscript.h>
#include <Core/misc.h>			/* misc accounting types */
#include <nucleus/account.h>
#include <folio/cdefs.h>
#include <folio/gdefs.h>


extern unsigned core_family;


extern struct object BuildChar;
extern struct object FontBBox;
extern struct object Metrics;
extern struct object Metrics2;
extern struct object CDevProc;

DICT *DictToFontMap;

FONT		targetfont;
GLYPH		thisglyph;
struct wglyph	*thiswglyph;
int		compute_size_only;
struct fpoint	charwidth;

PSFONT		rootfont = NULL;

extern enum error_type run_recursed_process();


static void
udf_initialize_font(f, dict)
    register FONT f;
    register DICT *dict;
{
    register struct object *ob;
    struct dpoint ll;
    struct dpoint ur;

    /* f has just been build, we're being given a
     * chance to alter it.  All we need do is set
     * the font bbox.
     */

    if (dict != NULL) {
	ob = FindObjectInDict(FontBBox, dict);

	assert(ob != NULL);
	assert(is_array_type(ob->type));
	assert(ob->value.subarray.length == 4);

	ob = corpus_of(*ob)->corpus.array.objects + ob->value.subarray.start;

	ll.x = ob[0].value.real * f->matrix[0][0]
	    + ob[1].value.real * f->matrix[1][0];
	ll.y = ob[0].value.real * f->matrix[0][1]
	    + ob[1].value.real * f->matrix[1][1];
	ur.x = ob[2].value.real * f->matrix[0][0]
	    + ob[3].value.real * f->matrix[1][0];
	ur.y = ob[2].value.real * f->matrix[0][1]
	    + ob[3].value.real * f->matrix[1][1];

	f->size.x = ceil(ur.x) - floor(ll.x);
	f->size.y = ceil(ur.y) - floor(ll.y);

	/*
	 * REMIND: udf_initialize_font doesn't handle rotation
	 * or zero matricies properly
	 */

	f->origin.x = -floor(ll.x);
	f->origin.y = ceil(ur.y);

	if (f->matrix[1][0] < 0) {
	    f->ascent.x = fractf(floor(ob[3].value.real * f->matrix[1][0]));
	    f->descent.x = fractf(ceil(ob[1].value.real * f->matrix[1][0]));
	} else {
	    f->ascent.x = fractf(ceil(ob[3].value.real * f->matrix[1][0]));
	    f->descent.x = fractf(floor(ob[1].value.real * f->matrix[1][0]));
	}
	if (f->matrix[1][1] < 0) {
	    f->ascent.y = fractf(floor(ob[3].value.real * f->matrix[1][1]));
	    f->descent.y = fractf(ceil(ob[1].value.real * f->matrix[1][1]));
	} else {
	    f->ascent.y = fractf(ceil(ob[3].value.real * f->matrix[1][1]));
	    f->descent.y = fractf(floor(ob[1].value.real * f->matrix[1][1]));
	}
    }
}

extern REF glyph_concretefont();
extern void glyph_buildfont();

static void
udf_buildchar(f, ci, glyph, dict, x, y, op)
    register FONT f;
    register CALC_INFO *ci;
    register int glyph;
    register DICT *dict;
#ifndef NEWSHAPE
    register int x;
    register int y;
#else
    register float x;
    register float y;
#endif
    register int op;
{
    register struct execution_environment *ee = current_process;
    register struct object *bc;
    register enum error_type err;
    REF ref;
    /*
     * REMIND - The global variables should be allocated on
     * the execution stack, but they aren't, so we have to
     * save and restore their values for nested calls.
     */
    FONT     oldtargetfont;
    GLYPH    oldthisglyph;
    struct wglyph *oldthiswglyph;
    int      oldcompute_size_only;
    struct fpoint oldcharwidth;
    PSFONT   oldrootfont = NULL;
#ifdef NEWSPLATE
extern short IN_RECORDING_MODE;
#endif

    if (ee->error_code != no_error_code) {
        handle_error(ee, ee->error_code);
	return;
    }

    /* Operand stack to hold two more items: the font
     * dictionary and the character index.
     */

    if (ee->ostack_ptr + 2 > ee->ostack_limit
            && handle_ostackoverflow(ee, 2)) {
	ee->error_code = stackoverflow_error_code;
    	return;
    }

    bc = FindObjectInDict(BuildChar, dict);
    if (bc == NULL) {
        handle_error(ee, invalidfont_error_code);
        ee->error_code = invalidfont_error_code;
        return;
    }

    ee->gontext = cs_gsave(ee->gontext);
    cs_newpath(ee->gontext);

    {
	RMATRIX matrix;
	matrix[0][0] =  f->matrix[0][0];
	matrix[0][1] = -f->matrix[0][1];
	matrix[1][0] =  f->matrix[1][0];
	matrix[1][1] = -f->matrix[1][1];
#ifdef NEWSHAPE
	matrix[2][0] =  x;
	matrix[2][1] =  y;
#else
	matrix[2][0] =  floatfr(x);
	matrix[2][1] =  floatfr(y);
#endif
	cs_setmatrix(ee->gontext, matrix);
    }

    if (ci && userfontmatch(dict, ci->curfont)) {
	set_typed_entity_object(ee->ostack_ptr, psfont_type,
				(ENTITY *) ci->curfont);
    } else {
	set_typed_entity_object(ee->ostack_ptr, dictionary_type,
				(ENTITY *) dict);
    }
    if (refcount_of(getref(ee->ostack_ptr)) ==
            softcount_of(getref(ee->ostack_ptr)))
        ee->ostack_ptr->soft = TRUE;
    object_incref(ee->ostack_ptr);

    set_integer_object(ee->ostack_ptr + 1, glyph);

    adj_ostack(2);

    oldtargetfont = targetfont;
    targetfont = f;
    oldthisglyph = thisglyph;
    thisglyph = NULL;
    oldthiswglyph = thiswglyph;
    thiswglyph = &f->glyphs[glyph];
    oldcompute_size_only = compute_size_only;
    compute_size_only = (op != BC_PAINT);
    oldcharwidth = charwidth;
    charwidth.x = 0;
    charwidth.y = 0;
    oldrootfont = rootfont;

    if (ci) {
	/* For currentfont & rootfont operater in BuildChar
	 * If ci is NULL, we assume that rootfont and curfont
	 * are the same and already loaded into the GC.
	 */
	assign_ref(ref, ci->curfont);
	cs_setfont(ee->gontext, ref);
	rootfont = ci->rootfont;
    }


    /* Recurse the interpreter to run BuildChar proc */

    err = run_recursed_process(ee, bc);

    rootfont = oldrootfont;
    targetfont = oldtargetfont;

    if (err != no_error_code) {
        handle_error(ee, err);
        ee->error_code = err;
	thisglyph = oldthisglyph;
	thiswglyph = oldthiswglyph;
	compute_size_only = oldcompute_size_only;
	charwidth = oldcharwidth;
        return;
    }

    if (cs_grestoreable(ee->gontext))
	ee->gontext = cs_grestore(ee->gontext);

    thiswglyph->width.x = charwidth.x;
    thiswglyph->width.y = charwidth.y;

    if (charwidth.y != 0 || charwidth.x < 0) {
	extern struct font_opsvector* encoding_table[];
	f->u.ops = &encoding_table[(unsigned)f->encoding][0];
	f->left_to_right = 0;
	f->monotonic = 0; /* For safety */
    }

    f->fixed_width = 0; /* Also for safety */

    if (thisglyph != NULL) {
   	extern FONT *cachetable;
	extern Sgn32 cachemark;
	extern Sgn32 cachesize;
	extern Sgn32 cachetablesize;
	unsigned     glyphsize;
	GLYPH        newglyph;
	int          left, top;
	Pool         *outer_pool;	/* make sure glyph in font pool */

#ifdef NEWSPLATE
/* the extra id bytes exist, but are not yet filled */
	if (IN_RECORDING_MODE) {
	    uint32 *id_p;

	    id_p = (uint32 *)(thisglyph+1);
	    *id_p = (uint32) (&f->glyphs[glyph]);
	}
#endif NEWSPLATE

	outer_pool = pset_default_pool(cs_font_pool);
	newglyph = (GLYPH)sh_Optimize_Glyph(thisglyph, &left, &top);
	(void)pset_default_pool(outer_pool);
	if (newglyph) {
	    Destroy_Glyph(thisglyph);
	    thisglyph = newglyph;
	    thiswglyph->origin.x -= left;
	    thiswglyph->origin.y -= top;
	}
	thiswglyph->glyph = thisglyph;

	/*
	 * Add the size of the new glyph to the size
	 * of the font and do proper accounting.
	 */
	glyphsize = Get_Glyph(thisglyph, GLYPH_SIZE);
	MA_destroy(sh_shapes_family, 0, glyphsize);
	FONTSIZE(f, glyphsize);
    }

    thisglyph = oldthisglyph;
    thiswglyph = oldthiswglyph;
    compute_size_only = oldcompute_size_only;
    charwidth = oldcharwidth;

    ee->error_code = no_error_code;
    return;
}


static void
udf_charpath()
{
    return;
}


static void
udf_bbox()
{
    assert(FALSE);
}


struct fontfamily_opsvector userdefined_ops = {
    udf_initialize_font,
    glyph_concretefont,
    glyph_buildfont,
    udf_buildchar,
    udf_charpath,
    udf_bbox
};


#define GETMETRIC(dest, obj)			\
    if ((obj)->type == integer_type)		\
	(dest) = (obj)->value.integer;		\
    else if ((obj)->type == real_type)		\
	(dest) = (obj)->value.real;

#define GETBBOX(dest, func, obj)		\
    if ((obj)->type == integer_type)		\
	(dest) = (obj)->value.integer;		\
    else if ((obj)->type == real_type)		\
	(dest) = (func)((obj)->value.real);

static RMATRIX charmatrix[3][2] = { 1000.0, 0.0, 0.0, 1000.0, 0.0, 0.0};

ps_modify_metrics(f, ci, glyph, name, bbox, pair, disp)
    register FONT f;
    register CALC_INFO *ci;
    register int glyph;
    struct object name;
    bbox_iBBox  *bbox;
    pair_dXY    *pair;
    pair_dXY    *disp;
{
    register struct execution_environment *ee;
    register enum error_type err;
    register DICT *id;
    register struct object *metrics, *charmetrics, *cdp, *obj;
    pair_dXY    vpair, vector;
    int voff;

    id = instancedict_of(ci->curfont);
    if (!id)
	return 1;

    ee = current_process;
    if (ee->error_code != no_error_code) {
        handle_error(ee, ee->error_code);
	return 0;
    }

    folio_set_matrix(charmatrix);
    if (!type_InitAccess())
	return 0;
    type_GetBBox(bbox);
    if (voff = f->verticaloffset) {
	if (ci->rootfont->wmode) {
	    type_GetAdvance(&vpair);
	    type_GetDisplacement(&vector);
	    type_SetCode(glyph - voff);
	    if (!type_InitAccess())
		return 0;
	    type_GetAdvance(pair);
	    type_GetDisplacement(disp);
	} else {
	    type_GetAdvance(pair);
	    type_GetDisplacement(disp);
	    type_SetCode(glyph + voff);
	    if (!type_InitAccess())
		return 0;
	    type_GetAdvance(&vpair);
	    type_GetDisplacement(&vector);
	}
	type_SetCode(glyph);
	vector.x = disp->x - vector.x;
	vector.y = disp->y - vector.y;
    } else {
	type_GetAdvance(pair);
	type_GetDisplacement(disp);
	vpair = *pair;
	vector.x = 0.0;
	vector.y = 0.0;
    }

    if (ci->rootfont->wmode) {
	metrics = FindObjectInDict(Metrics2, id);
	if (metrics && metrics->type == dictionary_type) {
	    charmetrics = FindObjectInDict(name, dict_of(getref(metrics)));
	    if (charmetrics && is_array_type(charmetrics)
			    && charmetrics->value.subarray.length == 4) {
		obj = corpus_of(getref(charmetrics))->corpus.array.objects
		    + charmetrics->value.subarray.start;
		GETMETRIC(vpair.x, obj);
		GETMETRIC(vpair.y, obj + 1);
		GETMETRIC(vector.x, obj + 2);
		GETMETRIC(vector.y, obj + 3);
	    }
	}
    } else {
	metrics = FindObjectInDict(Metrics, id);
	if (metrics && metrics->type == dictionary_type) {
	    charmetrics = FindObjectInDict(name, dict_of(getref(metrics)));
	    if (charmetrics) {
		switch (charmetrics->type) {
		CaseArrayType:
		    obj = corpus_of(getref(charmetrics))->corpus.array.objects
			+ charmetrics->value.subarray.start;
		    switch (charmetrics->value.subarray.length) {
		    case 2:
			GETMETRIC(disp->x, obj);
			disp->x -= bbox->lox;
			GETMETRIC(pair->x, obj + 1);
			break;
		    case 4:
			GETMETRIC(disp->x, obj + 1);
			disp->y += disp->x;
			GETMETRIC(disp->x, obj);
			disp->x -= bbox->lox;
			GETMETRIC(pair->x, obj + 2);
			GETMETRIC(pair->y, obj + 3);
		    }
		    break;
		case integer_type:
		    pair->x = charmetrics->value.integer;
		    break;
		case real_type:
		    pair->x = charmetrics->value.real;
		    break;
		}
	    }
	}
    }

    cdp = FindObjectInDict(CDevProc, id);
    if (cdp) {
	/* Operand stack to hold eleven more items:
	 *
	 * the horizontal width vector (w0x, w0y)
	 * the character bbox (llx, lly, urx, ury)
	 * the vertical width vector (w1x, w1y)
	 * the horizontal to vertical origin vector (vx, vy)
	 * and the character's name
	 */

	if (ee->ostack_ptr + 11 > ee->ostack_limit
		&& handle_ostackoverflow(ee, 11)) {
	    ee->error_code = stackoverflow_error_code;
	    return 0;
	}

	set_real_object(ee->ostack_ptr + 0, pair->x);
	set_real_object(ee->ostack_ptr + 1, pair->y);
	set_integer_object(ee->ostack_ptr + 2, bbox->lox);
	set_integer_object(ee->ostack_ptr + 3, bbox->loy);
	set_integer_object(ee->ostack_ptr + 4, bbox->hix);
	set_integer_object(ee->ostack_ptr + 5, bbox->hiy);
	set_real_object(ee->ostack_ptr + 6, vpair.x);
	set_real_object(ee->ostack_ptr + 7, vpair.y);
	set_real_object(ee->ostack_ptr + 8, vector.x);
	set_real_object(ee->ostack_ptr + 9, vector.y);
	ee->ostack_ptr[10] = name;
	object_incref(ee->ostack_ptr + 10);

	adj_ostack(11);

	/* Recurse the interpreter to run CDevProc procedure */

	err = run_recursed_process(ee, cdp);

	if (err != no_error_code) {
	    handle_error(ee, err);
	    ee->error_code = err;
	    return 0;
	}

	/* Operand stack now holds ten items:
	 *
	 * the horizontal width vector (w0x, w0y)
	 * the character bbox (llx, lly, urx, ury)
	 * the vertical width vector (w1x, w1y)
	 * the horizontal to vertical origin vector (vx, vy)
	 */

	if (ee->ostack_ptr-10 < ee->ostack_base) {
	    ee->error_code = stackunderflow_error_code;
	    return 0;
	}

	GETMETRIC(pair->x, ee->ostack_ptr - 10);
	GETMETRIC(pair->y, ee->ostack_ptr - 9);
	GETBBOX(bbox->lox, floor, ee->ostack_ptr - 8);
	GETBBOX(bbox->loy, floor, ee->ostack_ptr - 7);
	GETBBOX(bbox->hix, ceil, ee->ostack_ptr - 6);
	GETBBOX(bbox->hiy, ceil, ee->ostack_ptr - 5);
	GETMETRIC(vpair.x, ee->ostack_ptr - 4);
	GETMETRIC(vpair.y, ee->ostack_ptr - 3);
	GETMETRIC(vector.x, ee->ostack_ptr - 2);
	GETMETRIC(vector.y, ee->ostack_ptr - 1);

	for (obj = ee->ostack_ptr - 10; obj < ee->ostack_ptr; obj++) {
	    object_decref(obj);
	}

	adj_ostack(-10);
    }

    folio_set_matrix(f->matrix);
    if (!type_InitAccess())
	return 0;

    if (ci->rootfont->wmode) {
	*pair = vpair;
	disp->x = disp->x - vector.x;
	disp->y = disp->y - vector.y;
    }

    ee->error_code = no_error_code;
    return 1;
}


static REF  cshow_curfontref;
static FONT cshow_curfont = NULL;

void
ps_cleanup_cshow()
{
    decref(cshow_curfontref);
    zero_ref(cshow_curfontref);
    cshow_curfont = NULL;
}


void
ps_do_cshow(f, ci, glyph, proc, x, y)
    register FONT f;
    register CALC_INFO *ci;
    register int glyph;
    struct object *proc;
#ifndef NEWSHAPE
    register int x;
    register int y;
#else
    register float x;
    register float y;
#endif
{
    register struct execution_environment *ee = current_process;
    register enum error_type err;
    /*
     * REMIND - The global variables should be allocated on
     * the execution stack, but they aren't, so we have to
     * save and restore their values for nested calls.
     */
    PSFONT   oldrootfont;
    REF	     oldcurrentfont;

    if (ee->error_code != no_error_code) {
        handle_error(ee, ee->error_code);
	return;
    }

    /* Operand stack to hold three more items:
     * the character code and the x,y width vector for the character
     */

    if (ee->ostack_ptr + 3 > ee->ostack_limit
            && handle_ostackoverflow(ee, 3)) {
	ee->error_code = stackoverflow_error_code;
    	return;
    }

    set_integer_object(ee->ostack_ptr + 0, glyph);
    set_typed_object(ee->ostack_ptr + 1, real_type);
    set_typed_object(ee->ostack_ptr + 2, real_type);

#ifndef NEWSHAPE
    cs_flidtransform(ee->gontext, floatfr(x), floatfr(y),
		     &ee->ostack_ptr[1].value.real,
		     &ee->ostack_ptr[2].value.real);
#else
    cs_flidtransform(ee->gontext, x, y,
		     &ee->ostack_ptr[1].value.real,
		     &ee->ostack_ptr[2].value.real);
#endif 

    adj_ostack(3);

    oldrootfont = rootfont;
    oldcurrentfont = cs_currentfont(ee->gontext);
    incref(oldcurrentfont);

    if (ci) {
	/* For currentfont & rootfont operater in BuildChar
	 * If ci is NULL, we assume that rootfont and curfont
	 * are the same and already loaded into the GC.
	 */
	rootfont = ci->rootfont;
	if (rootfont != ci->curfont) {
	    if (cshow_curfont != f) {
		register GRAPHICS_CONTEXT gc;
		register PSFONT pf;
		static RMATRIX invertCTM;
		static OBJ_KEY CTMkey;

		gc = (GRAPHICS_CONTEXT) (entity_addr(ee->gontext));
		decref(cshow_curfontref);
		assign_ref(cshow_curfontref, ci->curfont);

		cshow_curfontref = cs_scalefont(cshow_curfontref, 1.0);
		pf = (PSFONT) entity_addr(cshow_curfontref);
		pf->wmode = rootfont->wmode;

		if (CTMkey != Get_Obj(gc_get_transform(gc), OBJ_KEY)) {
		    RMATRIX CTM;

		    CTMkey = Get_Obj(gc_get_transform(gc), OBJ_KEY);
		    Read_3x2_Transform(gc_get_transform(gc), CTM, TRANS_FLT);
		    if (!cs_invertmatrix(CTM, invertCTM)) {
			invertCTM[0][0] = 1.0;
			invertCTM[1][1] = -1.0;
			invertCTM[0][1]
			    = invertCTM[1][0]
				= invertCTM[2][0]
				    = invertCTM[2][1] = 0.0;
		    }
		}

		pf->matrix[0][0] = f->matrix[0][0] * invertCTM[0][0]
		    + f->matrix[0][1] * invertCTM[1][0];
		pf->matrix[0][1] = - f->matrix[0][0] * invertCTM[0][1]
		    - f->matrix[0][1] * invertCTM[1][1];
		pf->matrix[1][0] = f->matrix[1][0] * invertCTM[0][0]
		    + f->matrix[1][1] * invertCTM[1][0];
		pf->matrix[1][1] = - f->matrix[1][0] * invertCTM[0][1]
		    - f->matrix[1][1] * invertCTM[1][1];
		/*
		 * REMIND - There is no way to invert and get the translation
		 * components back.  This is a bug that cannot be solved
		 * by this inversion trick.
		 */
		pf->matrix[2][0] = 0;
		pf->matrix[2][1] = 0;
		pf->simplescale =
		    pf->matrix[1][0] == 0
		    && pf->matrix[0][1] == 0
		    && pf->matrix[2][0] == 0
		    && pf->matrix[2][1] == 0
		    && pf->matrix[0][0] == pf->matrix[1][1];
	    }
	    cs_setfont(ee->gontext, cshow_curfontref);
	}
    } else {
	rootfont = NULL;
    }


    /* Recurse the interpreter to run cshow proc */

    err = run_recursed_process(ee, proc);

    rootfont = oldrootfont;
    cs_setfont(ee->gontext, oldcurrentfont);
    decref(oldcurrentfont);

    if (err != no_error_code) {
        handle_error(ee, err);
        ee->error_code = err;
        return;
    }

    ee->error_code = no_error_code;
    return;
}

initialize_definefont()
{
    DictToFontMap = (DICT *) new_composite(NO_POOL, (struct object *) NULL,
        dictionary_type, INFINITE_DICT_SIZE, (char *) NULL);
}
