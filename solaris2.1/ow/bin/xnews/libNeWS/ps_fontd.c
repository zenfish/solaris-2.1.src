#ident "@(#)ps_fontd.c	24.26 91/11/15 LIBNEWS SMI"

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
#include <Core/misc.h>		/* misc accounting types */
#include <palloc/memaccount.h>
#include <NeWS/PostScript.h>
#include <cscript/cscript.h>

					/* Basic fonts */
#define ix_FontMatrix           0
#define ix_FontType             1
#define ix_FontBBox             2
#define ix_Encoding             3
#define ix_FID                  4
					/* Built-in fonts */
#define ix_FontName             5
#define ix_PaintType            6
#define ix_FontInfo             7
#define ix_UniqueID             8
#define ix_CharStrings          9
#define ix_Private		10
					/* Contents of FontInfo dictionary */
    /* missing: /Notice		*/
    /* missing: /FullName	*/
    /* missing: /FamilyName	*/
    /* missing: /Weight		*/
    /* missing: /version	*/
#define ix_ItalicAngle          11
#define ix_isFixedPitch         12
#define ix_UnderlinePosition    13
#define ix_UnderlineThickness   14
					/* NeWS font extensions */
#define ix_PrinterMatched       15
#define ix_RowNumber		16
#define ix_RowOffset		17


extern struct object *get_font_encoding();
extern struct object *get_charstrings_entry();
extern struct object get_font_name();
extern struct object FontBBox;
extern struct object Encoding;
extern struct object FontName;
extern struct object PaintType;
extern struct object FontInfo;
extern struct object CharStrings;
extern struct object Private;
extern struct fontfamily_opsvector userdefined_ops;
extern struct fontfamily_opsvector compfont_ops;
extern struct fontfamily_opsvector folio_ops;
extern struct fontfamily_opsvector bitmap_ops;
extern struct fontfamily_opsvector t1_ops;


static enum error_type
font_magic(ee, psfont, which, value)
    register struct execution_environment *ee;
    register PSFONT psfont;
    register int which;
    register struct object *value;
{
    register DICT *idict = instancedict_of(psfont);
    FONTFAMILY  family = (FONTFAMILY) entity_addr(psfont->family);
    register iscompfont = (family->m.ops == &compfont_ops);
    register isuserdefined = (family->m.ops == &userdefined_ops);
    register isfolio = (family->m.ops == &folio_ops);
    register isbitmap = (family->m.ops == &bitmap_ops);
    register isType1 = (family->m.ops == &t1_ops);

    assert(psfont != NULL);
    assert(psfont->type == psfont_type);

    switch (which) {

    case GET_MAGIC(ix_FontMatrix):
	{
	    register struct object *matrix;
	    float ratio;

            matrix = new_composite(current_pool, value, array_type,
				   6, (char *) NULL)
		->corpus.array.objects;

	    if (matrix == NULL)
		return VMerror_error_code;

	    if (isfolio || isbitmap)
		ratio = 0.001;
	    else
		ratio = 1.0;

            set_real_object(matrix, psfont->matrix[0][0] * ratio);
            set_real_object(matrix + 1, psfont->matrix[0][1] * ratio);
            set_real_object(matrix + 2, psfont->matrix[1][0] * ratio);
            set_real_object(matrix + 3, psfont->matrix[1][1] * ratio);
            set_real_object(matrix + 4, psfont->matrix[2][0]);
            set_real_object(matrix + 5, psfont->matrix[2][1]);
        }
        break;

    case SET_MAGIC(ix_FontMatrix):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_FontType):
	if (isuserdefined)
            set_integer_object(value, 3);
        else if (iscompfont)
	    set_integer_object(value, 0);
        else if (isfolio)
            set_integer_object(value, 99);
	else if (isType1)
	    set_integer_object(value, 1);
	else {
	    assert(isbitmap);
            set_integer_object(value, 98);
	}
        break;

    case SET_MAGIC(ix_FontType):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_FontBBox):
	{
            register struct corpus *c;
	    register struct object *bbox;

#ifdef UNDEFINED_ERRORS
	    if (iscompfont)
		return undefined_error_code;
#endif

	    if (idict) {
		bbox = FindObjectInDict(FontBBox, idict);
	    } else
		bbox = 0;

	    if (bbox == 0) {
		c = new_composite(current_pool, value, array_type,
				  4, (char *) NULL);

		if (c == NULL)
		    return VMerror_error_code;

		bbox = c->corpus.array.objects;

		if (isfolio) {
                    set_typed_object(&bbox[0], real_type);
                    set_typed_object(&bbox[1], real_type);
                    set_typed_object(&bbox[2], real_type);
                    set_typed_object(&bbox[3], real_type);
		    cs_folio_get_bbox(family,
                        &bbox[0].value.real,
                        &bbox[1].value.real,
                        &bbox[2].value.real,
                        &bbox[3].value.real);
		    bbox[0].value.real *= 1000.0;
		    bbox[1].value.real *= 1000.0;
		    bbox[2].value.real *= 1000.0;
		    bbox[3].value.real *= 1000.0;
		} else {
		    set_real_object(&bbox[0], 0.0);
		    set_real_object(&bbox[1], 0.0);
		    set_real_object(&bbox[2], 0.0);
		    set_real_object(&bbox[3], 0.0);
		}

		value->executable = TRUE;      /* LaserWriter compatibility */
	    } else {
		*value = *bbox;
		object_incref(value);
	    }
        }
        break;

    case SET_MAGIC(ix_FontBBox):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_Encoding):
	{
	    register struct object *enc = 0;
	
	    if (idict) {
		enc = FindObjectInDict(Encoding, idict);
	    } else {
		enc = get_font_encoding(psfont, 0);
	    }
	    if (enc == 0) {
		clear_object(value);
	    } else {
		*value = *enc;
		object_incref(value);
		if (is_array_type(value->type)
			&& value->value.subarray.length > 256)
		    value->value.subarray.length = 256;
	    }
	}
        break;

    case SET_MAGIC(ix_Encoding):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_FID):
	set_typed_object(value, fontid_type);
        value->value.integer = (int) psfont;
        break;

    case SET_MAGIC(ix_FID):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_FontName):
	*value = get_font_name(psfont);
	object_incref(value);
        break;

    case SET_MAGIC(ix_FontName):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_PaintType):
	{
	    register struct object *pt;

#ifdef UNDEFINED_ERRORS
	    if (iscompfont)
		return undefined_error_code;
#endif

	    if (idict &&
		    (pt = FindObjectInDict(PaintType, idict))) {
		*value = *pt;
		object_incref(pt);
	    } else {
		set_integer_object(value, 3);
	    }
	}
        break;

    case SET_MAGIC(ix_PaintType):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_FontInfo):
	{
	    register struct object *info;

	    if (idict &&
		    (info = FindObjectInDict(FontInfo, idict))) {
		*value = *info;
	    } else {
#ifdef UNDEFINED_ERRORS
		if (isuserdefined)
		    return undefined_error_code;
#endif

		set_typed_entity_object(value, psfont_type, (ENTITY *) psfont);
	    }
	    object_incref(value);
	}
        break;

    case SET_MAGIC(ix_FontInfo):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_UniqueID):
	set_integer_object(value, (int) psfont);
        break;

    case SET_MAGIC(ix_UniqueID):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_CharStrings):
	{
	    struct object *obj = NULL;

#ifdef UNDEFINED_ERRORS
	    if (!isfolio && !isbitmap)
		return undefined_error_code;
#endif
            if (idict) {
		obj = FindObjectInDict(CharStrings, idict);
	    }
	    if (obj == NULL) {
	        obj = get_charstrings_entry(psfont);
	    }

	    if (obj == NULL)
		return VMerror_error_code;

	    *value = *obj;
	    object_incref(value);
	}
        break;

    case SET_MAGIC(ix_CharStrings):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_Private):
	{
	    register struct object *priv;

	    if (idict &&
		    (priv = FindObjectInDict(Private, idict))) {
		*value = *priv;
	    } else {
#ifdef UNDEFINED_ERRORS
		if (isuserdefined || iscompfont)
		    return undefined_error_code;
#endif

		set_typed_entity_object(value, psfont_type, (ENTITY *) psfont);
	    }
	    object_incref(value);
	}
        break;

    case SET_MAGIC(ix_Private):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_ItalicAngle):
	set_real_object(value, 0.0);
        break;

    case SET_MAGIC(ix_ItalicAngle):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_isFixedPitch):
	{
            register FONT f;
            REF         fref;
            REF         ftmp;

            assign_ref(fref, (ENTITY *) psfont);
            ftmp = cs_concretefont(fref, ee->gontext);
            f = (FONT) entity_addr(ftmp);
	    set_boolean_object(value, f->fixed_width);
        }
        break;

    case SET_MAGIC(ix_isFixedPitch):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_UnderlinePosition):
	/* guess 10% of character bbox height below baseline in char. space */
	set_real_object(value, -100.0);
	break;

    case SET_MAGIC(ix_UnderlinePosition):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_UnderlineThickness):
	/* guess 5% of character bbox height in character space */
	set_real_object(value, 50.0);
	break;

    case SET_MAGIC(ix_UnderlineThickness):
        return invalidaccess_error_code;

    case GET_MAGIC(ix_PrinterMatched):
 	set_boolean_object(value, psfont->printermatch);
        break;

    case SET_MAGIC(ix_PrinterMatched):
        return invalidaccess_error_code;

    default:
        return unregistered_error_code;
    }

    return no_error_code;
}


void
initialize_ps_fontdict()
{
    register DICT *md;
    struct object o;

    md = (DICT *) new_composite(NO_POOL, &o, dictionary_type, 20, (char *)NULL);

    magicdict_table[(int) psfont_type] = md;

    define_magic("FontMatrix",         md, font_magic, ix_FontMatrix); 
    define_magic("FontType",           md, font_magic, ix_FontType);   
    define_magic("FontBBox",           md, font_magic, ix_FontBBox);   
    define_magic("Encoding",           md, font_magic, ix_Encoding);   
    define_magic("FID",                md, font_magic, ix_FID);        

    define_magic("FontName",           md, font_magic, ix_FontName);   
    define_magic("PaintType",          md, font_magic, ix_PaintType);  
    define_magic("FontInfo",           md, font_magic, ix_FontInfo);   
    define_magic("UniqueID",           md, font_magic, ix_UniqueID);   
    define_magic("CharStrings",        md, font_magic, ix_CharStrings); 
    define_magic("Private",            md, font_magic, ix_Private);   

    define_magic("ItalicAngle",        md, font_magic, ix_ItalicAngle); 
    define_magic("isFixedPitch",       md, font_magic, ix_isFixedPitch); 
    define_magic("UnderlinePosition",  md, font_magic, ix_UnderlinePosition); 
    define_magic("UnderlineThickness", md, font_magic, ix_UnderlineThickness); 

    define_magic("PrinterMatched",     md, font_magic, ix_PrinterMatched); 
}
