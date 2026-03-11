#ident "@(#)ps_font.c	24.45 92/07/30 LIBNEWS SMI"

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
#include <Core/misc.h>
#include <palloc/memaccount.h>
#include <cscript/cscript.h>
#include <string.h>

extern struct object *do_findfont();

extern DICT *FontDirectory;
extern DICT *EncodingDirectory;
extern DICT *DictToFontMap;
extern struct object BuildChar;
extern struct object FID;
extern struct object FontMatrix;
extern struct object FontType;
extern struct object FontBBox;
extern struct object Encoding;
extern struct object FontName;
extern struct object Private;
extern struct object FMapType;
extern struct object FDepVector;
extern struct object EscChar;
extern struct object SubsVector;
extern struct object WMode;
extern struct object Metrics;
extern struct object Metrics2;
extern struct object CDevProc;
extern struct fontfamily_opsvector userdefined_ops;
extern unsigned core_family;
extern int LoadingPostScriptFont;

extern PSFONT rootfont;

extern  unsigned        char    *FontPath;

extern int run_prim();
extern int findfilefont_cont();
extern int findfilefont_prim();

#ifndef object_to_double
#define object_to_double(p, d) {		\
    switch ((p)->type) {			\
    case integer_type:				\
        (d) = (p)->value.integer;		\
        break;					\
    case real_type:				\
        (d) = (p)->value.real;			\
        break;					\
    default:					\
        declare_error(typecheck);		\
    }						\
}
#endif /* object_to_double */


static int  enclist_used = 0;
static struct object *enclist;
struct object InvalidFont;


/*-
 * findfontfromdict()
 * forall the FontDirectory returning the REF of the psfont
 * which has dict as its instance dict.
 */
REF
findfontfromdict(dict)
    DICT       *dict;
{
    struct object dict_ptr;
    struct object *psfobj;

    set_typed_object(&dict_ptr, obptr_type);
    dict_ptr.value.obptr = (void *) dict;
    psfobj = FindObjectInDict(dict_ptr, DictToFontMap);

    return (psfobj ? getref(psfobj) : NULLREF);
}

static REF
new_fontfamily(key, ops, info)
    struct object *key;
    struct fontfamily_opsvector *ops;
    char	*info;
{
    register char *name;
    register    namelen;
    struct name_data *kwd;

    assert(!is_string_type(key->type));

    switch (key->type) {
    case name_type:
	kwd = (struct name_data *) entity_addr(*key);
	name = kwd->name;
	namelen = kwd->namelen;
	break;
    default:
	name = "?";
	namelen = 1;
	break;
    }

    return cs_definefont(name, namelen, ops, info);
}

static int
definefont_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *key;
    register struct object *stack_key;
    register struct object *font;
    register struct object *enc;
    register struct object *type;
    register struct object *mat;
    register struct object *wmode;
    register DICT *dict;
    register PSFONT psfont;
    REF fontref;
    struct object key_as_name;		
    struct object FID_value;
    struct object dict_ptr;
    struct object new;
    struct saveset *tmp_savelog_ptr;
    extern struct saveset *current_savelog;

    /* key font => font */

    check_ostackunderflow(2);

    stack_key = key = ee->ostack_ptr-2;
    font = ee->ostack_ptr-1;

    if (key->type == null_type) {
	declare_error(typecheck);
    }

    if (font->type != dictionary_type) {
	if (font->type == psfont_type) {
	    /* A psfont doesn't get a typecheck error since it is a dictionary
	     * It is an invalid font dictionary since it already has an /FID
	     */
	    declare_error(invalidfont);
	} else {
	    declare_error(typecheck);
	}
    }

    if (is_string_type(stack_key->type)) {
	key_as_name = *stack_key;
	key = &key_as_name;
	/* convert_string_to_name decrefs the object! */
    	object_incref(key);
        /* REMIND: could convert_string_to_name fail? */
        convert_string_to_name(key);
    }

    /* First check for all of the entries required in all fonts. */

    dict = dict_of(*font);

    if (FindObjectInDict(FID, dict)) {
	declare_error(invalidfont);
    }

    if (dict->used >= dict->max_size) {
	/*
	 * Need room for FID.
	 */
	declare_error(dictfull);
    }

    type = FindObjectInDict(FontType, dict);
    if (type == 0) {
        declare_error(invalidfont);
    }
    if (type->type != integer_type) {
	declare_error(typecheck);
    }

    enc = FindObjectInDict(Encoding, dict);
    if (enc == 0) {
        declare_error(invalidfont);
    }
    if (!is_array_type(enc->type)) {
	/* REMIND: forgive type 98 fonts for a NULL encoding until
	 * we can get our bitmap font encodings straightened out.
	 */
	if (!(type->value.integer == 98 && enc->type == null_type)) {
	    declare_error(typecheck);
	}
    }

    mat = FindObjectInDict(FontMatrix, dict);
    if (mat == 0) {
	declare_error(invalidfont);
    }

    switch (type->value.integer) {
    case 98:		/* redefining a built-in bitmap font */
    case 99: {		/* redefining a built-in Folio font */
	register struct object *private;
	extern unsigned short *findremap();

	private = FindObjectInDict(Private, dict);
	if (private == 0 || private->type != psfont_type) {
	    declare_error(invalidfont);
	}

	/* Make a copy of the old psfont. */
	fontref = cs_scalefont(getref(private), 1.0);
	psfont = (PSFONT) (entity_addr(fontref));

	if (FindObjectInDict(Metrics, dict)
		|| FindObjectInDict(Metrics2, dict)
		|| FindObjectInDict(CDevProc, dict)) {
	    register FONTFAMILY oldfam;
	    register FONTFAMILY newfam;
	    register int f3blen, famlen, dirlen;
	    REF famref;
	    extern struct fontfamily_opsvector folio_ops;

	    /*
	     * The user has defined new Metrics, we must use
	     * a brand new family.
	     */

	    oldfam = (FONTFAMILY) entity_addr(psfont->family);
	    famlen = strlen(oldfam->FamilyName);
	    f3blen = strlen(oldfam->FolioName);
	    dirlen = strlen(oldfam->directory);
	    famref = pnew(NO_POOL, cs_fontfamily_type,
			  (Unsgn32) sizeof(*newfam)
			  + famlen + f3blen + dirlen + 3);
	    newfam = (FONTFAMILY) entity_addr(famref);

	    newfam->directory = (char *) newfam + sizeof *newfam;
	    strcpy(newfam->directory, oldfam->directory);
	    newfam->FamilyName = newfam->directory + dirlen + 1;
	    strcpy(newfam->FamilyName, oldfam->FamilyName);
	    newfam->FolioName = newfam->FamilyName + famlen + 1;
	    strcpy(newfam->FolioName, oldfam->FolioName);
	    newfam->m.ops = &folio_ops;
	    newfam->printermatched = (struct cachedfont *) - 1;
	    newfam->encoding.array = oldfam->encoding.array;
	    object_incref(&newfam->encoding.array);
	    set_instancedict(newfam, dict);
	    /*
	     * No external counted references to the dict
	     * until the user drops his reference to it.
	     */
	    /* object_incref(font); */

	    decref(psfont->family);
	    psfont->family = famref;
	}

	/* Reencode the psfont. */
	psfont->remap = findremap(psfont, enc);

	/* The FontMatrix is handled below. */

	break;
    }
    case 0: {		/* defining a new composite font */
	register int i, nfonts;
	register struct object *maptype;
	register struct object *fdepvec;
	register struct object *obj;
	register struct object *escchar = 0;
	register struct object *subvec = 0;
	register struct corpus *corp;
	struct compfontfamily  *compfamily;
	extern struct fontfamily_opsvector compfont_ops;
	PSFONT	*fdeparray, *fptr;

	maptype = FindObjectInDict(FMapType, dict);
	if (maptype == 0) {
	    declare_error(invalidfont);
	}
	if (maptype->type != integer_type) {
	    declare_error(typecheck);
	}

	fdepvec = FindObjectInDict(FDepVector, dict);
	if (fdepvec == 0) {
	    declare_error(invalidfont);
	}
	if (!is_array_type(fdepvec->type)) {
	    declare_error(typecheck);
	}

	switch (maptype->value.integer) {
	case 2:
	case 4:
	case 5:
	    /* No more info needed for these map types. */
	    break;
	case 3:
	    escchar = FindObjectInDict(EscChar, dict);
	    if (escchar == 0) {
		struct object defesc;

		if ((int) dict->used + 1 >= (int) dict->max_size) {
		    /*
		     * Need room for EscChar and FID.
		     */
		    declare_error(dictfull);
		}

		set_integer_object(&defesc, 0377);
		define_object_in_dictionary(EscChar, defesc, dict,
					    (ENTITY *) 0);
		escchar = FindObjectInDict(EscChar, dict);
	    } else if (escchar->type != integer_type) {
		declare_error(typecheck);
	    }
	    break;
	case 6:
	    subvec = FindObjectInDict(SubsVector, dict);
	    if (subvec == 0) {
		declare_error(invalidfont);
	    }
	    if (!is_string_type(subvec->type)) {
		declare_error(typecheck);
	    }
	    /* subvec not writeable */
	    break;
	default:
	    declare_error(invalidfont);
	}

	corp = corpus_of(getref(enc));
	obj = corp->corpus.array.objects + enc->value.subarray.start;
	for (i = enc->value.subarray.length; --i >= 0; obj++) {
	    if (obj->type != integer_type) {
		declare_error(typecheck);
	    }
	}

	corp = corpus_of(getref(fdepvec));
	obj = corp->corpus.array.objects + fdepvec->value.subarray.start;
	nfonts = fdepvec->value.subarray.length;
	fdeparray = palloc(cs_font_pool, nfonts * sizeof(PSFONT));
	for (i = nfonts, fptr = fdeparray; --i >= 0; ++obj) {
	    REF			childfontref;
	    PSFONT		childpsfont;
	    COMPFONTFAMILY	childfamily;

	    switch (obj->type) {
	    case psfont_type:
		childfontref = getref(obj);
		break;
	    case dictionary_type:
		childfontref = findfontfromdict(dict_of(*obj));
		if (is_ref_zero(childfontref)) {
		    pfree(fdeparray);
		    declare_error(invalidfont);
		}
		break;
	    default:
		pfree(fdeparray);
		declare_error(typecheck);
	    }

	    childpsfont = (PSFONT) entity_addr(childfontref);

	    if (maptype->value.integer != 3) {
		/*
		 * Esc char mapped fonts must have an esc char
		 * mapped parent font.
		 */
		childfamily =
		    (COMPFONTFAMILY) entity_addr(childpsfont->family);
		if (childfamily->fmaptype == 3) {
		    pfree(fdeparray);
		    declare_error(invalidfont);
		}
	    }

	    *fptr++ = childpsfont;
	}
	for (i = nfonts, fptr = fdeparray; --i >= 0; ++fptr) {
	    REF	childfontref;
	    assign_ref(childfontref, *fptr);
	    incref(childfontref);
	}
	/* corp not writeable */

	fontref = new_fontfamily(key, &compfont_ops, (char *) NULL);

	psfont = (PSFONT) (entity_addr(fontref));
	compfamily = (struct compfontfamily *) (entity_addr(psfont->family));

	compfamily->printermatched = (struct cachedfont *) -1;
	compfamily->encoding.array = *enc;
	object_incref(enc);
	compfamily->fmaptype = maptype->value.integer;
	compfamily->numfonts = nfonts;
	compfamily->fdepvector = fdeparray;
	MA_adjust(core_family, cs_fontfamily_type, nfonts*sizeof(PSFONT));
	if (escchar) {
	    compfamily->enc.escchar = escchar->value.integer;
	} else if (subvec) {
	    compfamily->enc.subsvector = *subvec;
	    object_incref(subvec);
	}

	break;
    }
    case 1: {
	enum error_type	err;
	char *privatedata;
	extern enum error_type t1createfont();
	extern struct fontfamily_opsvector t1_ops;

	err = t1createfont(dict, enc, &privatedata);
	if (err != no_error_code) {
	    handle_error(ee, err);
	    JUMP_NEW;
	}

	fontref = new_fontfamily(key, &t1_ops, privatedata);
	psfont = (PSFONT) (entity_addr(fontref));

	break;
    }
    case 3: {	/* defining a user defined font */
	register int i;
	register struct object *bldchr;
	register struct object *BBox;
	extern struct fontfamily_opsvector userdefined_ops;

	if ((bldchr = FindObjectInDict(BuildChar, dict)) == 0) {
	    declare_error(invalidfont);
	}

	BBox = FindObjectInDict(FontBBox, dict);
	if (BBox == 0) {
	    declare_error(invalidfont);
	}
	if (!is_array_type(BBox->type) || BBox->value.subarray.length != 4) {
	    declare_error(typecheck);
	}

	BBox = corpus_of(getref(BBox))->corpus.array.objects +
		BBox->value.subarray.start;

	for ( i = 0; i < 4; i++) {
	    if (BBox[i].type != real_type && BBox[i].type != integer_type) {
		declare_error(typecheck);
	    }
	}

	for ( i = 0; i < 4; i++) {
	    if (BBox[i].type != real_type) {
		set_real_object(&BBox[i], BBox[i].value.integer);
	    }
	}

	fontref = new_fontfamily(key, &userdefined_ops, (char *) dict);

	/*
	 * No external counted references to the dict
	 * until the user drops his reference to it.
	 */
	/* object_incref(font); */   /* font family refers to the dict */

	psfont = (PSFONT) (entity_addr(fontref));

	break;
    }
    default:
	declare_error(invalidfont);
    }

    set_object_from_ref(&new, fontref);

    if (read_matrix(ee, mat, psfont->matrix) == NULL) {
	handle_error(ee, ee->error_code);
	JUMP_NEW;
    }

    psfont->simplescale = (psfont->matrix[0][0] == psfont->matrix[1][1]
			   && psfont->matrix[0][1] == 0
			   && psfont->matrix[1][0] == 0
			   && psfont->matrix[2][0] == 0
			   && psfont->matrix[2][1] == 0);

    if (type->value.integer >= 98) {
	psfont->matrix[0][0] *= 1000.0;
	if (psfont->simplescale) {
	    psfont->matrix[1][1] = psfont->matrix[0][0];
	} else {
	    psfont->matrix[0][1] *= 1000.0;
	    psfont->matrix[1][0] *= 1000.0;
	    psfont->matrix[1][1] *= 1000.0;
	}
    }

    wmode = FindObjectInDict(WMode, dict);
    if (wmode && wmode->type == integer_type) {
	psfont->wmode = wmode->value.integer;
    }

    set_typed_object(&FID_value, fontid_type);
    FID_value.value.integer = (int) psfont;
    define_object_in_dictionary(FID, FID_value, dict, (ENTITY *) 0);

    psfont->pad1 |= (!LoadingPostScriptFont ? (~0<<5) : (~1<<5));
    set_instancedict(psfont, dict);

    /*
     * No external counted references to the dict
     * until the user drops his reference to it.
     */
    /* object_incref(font); */           /* incref the dict */

    dict->access = readonly_access;

    define_object_in_dictionary(*key, new, FontDirectory, (ENTITY *) 0);

    tmp_savelog_ptr = current_savelog;
    current_savelog = NULL;
    set_typed_object(&dict_ptr, obptr_type);
    dict_ptr.value.obptr = (void *) dict;
    object_incref(&new);
    define_object_in_dictionary(dict_ptr, new, DictToFontMap, (ENTITY *) 0);
    if (current_savelog = tmp_savelog_ptr) {
	add_saveset(ee, font, &new, &FID_value);
    }

    object_decref(stack_key);

    *stack_key = *font;

    {
	register struct estack_ent *es = ee->estack_ptr - 1;
	register struct estack_ent *eb = ee->estack_base;

	while (es >= eb) {
	    if (es->p == findfilefont_cont) {
		if (es->cnt > 0) {
		    assert(es->cnt == 1);
		    object_decref(&es->ob1);
		}
		es->ob1 = *font;
		object_incref(&es->ob1);
		es->cnt = 1;
		break;
	    }

	    es--;
	}
    }

    adj_ostack(-1);

    JUMP_OLD;
}


/*
 * userfontmatch(dict, psfont)
 * check if the indicated dict is the user defined font dictionary
 * for the given font structure.
 */
int
userfontmatch(dict, psfont)
    DICT        *dict;
    PSFONT      psfont;
{
    struct object dict_ptr;
    struct object *psfobj;

    set_typed_object(&dict_ptr, obptr_type);
    dict_ptr.value.obptr = (void *) dict;
    psfobj = FindObjectInDict(dict_ptr, DictToFontMap);

    return (psfobj && (PSFONT) entity_addr(getref(psfobj)) == psfont);
}


static int
findfont_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *name;
    register struct object *font;
    register PSFONT psfont;
    register DICT *idict;
    struct object dictobj;

    /* key => font */

    check_ostackunderflow(1);

    name = ee->ostack_ptr-1;

    switch (name->type) {
    case null_type:
        declare_error(typecheck);
    CaseStringType:
        convert_string_to_existing_name(name);
	break;
    default:
        break;
    }

    if ((font = do_findfont(name)) == NULL) {
	declare_error(invalidfont);
    }

    psfont = psf_ref(*font);
    idict = instancedict_of(psfont);
    if (idict && userfontmatch(idict, psfont)) {
	clear_object(&dictobj);
	assign_ref(dictobj, idict);
	object_incref(&dictobj);       /* incref the dict object */
	object_decref(font);           /* decref the font object */
	font = &dictobj;
    }

    object_decref(name);

    *name = *font;

    JUMP_OLD;
}


static int
scalefont_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *font;
    register struct object *value;
    REF newfontref;
    REF oldfontref;
    PSFONT oldpsfont;
    PSFONT newpsfont;
    DICT *idict;
    double scale;

    /* font scale => font' */

    check_ostackunderflow(2);

    font = ee->ostack_ptr-2;
    value = ee->ostack_ptr-1;

    object_to_double(value, scale);

    switch (font->type) {
    case psfont_type:
        oldfontref = getref(font);
        break;
    case dictionary_type:
        oldfontref = findfontfromdict(dict_of(*font));
        if (is_ref_zero(oldfontref)) {
            declare_error(invalidfont);
	}
        break;
    default:
        declare_error(typecheck);
    }

    /* Compute the new font; Then set the object on the
     * operand stack to reference the new font.
     */
    oldpsfont = psf_ref(oldfontref);
    newfontref = cs_scalefont(oldfontref, scale);
    newpsfont = psf_ref(newfontref);

    /*
     * If there is an instancedict then this font is userdefined and
     * we need to copy the instancedict pointer and incref the dict.
     */
    if (idict = instancedict_of(oldpsfont)) {
        REF idictref;
        set_instancedict(newpsfont, idict);
        assign_ref(idictref, idict);
        incref(idictref);
    }

    object_decref(font);

    set_object_from_ref(font, newfontref);

    adj_ostack(-1);

    JUMP_OLD;
}


static int
makefont_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *font;
    register struct object *matrix;
    REF newfontref;
    REF oldfontref;
    DICT *idict;
    RMATRIX m;

    /* font matrix => font' */

    check_ostackunderflow(2);

    font = ee->ostack_ptr-2;
    matrix = ee->ostack_ptr-1;

    switch (font->type) {
    case psfont_type:
        oldfontref = getref(font);
        break;
    case dictionary_type:
        oldfontref = findfontfromdict(dict_of(*font));
        if (is_ref_zero(oldfontref)) {
            declare_error(invalidfont);
        }
        break;
    default:
        declare_error(typecheck);
    }

    if (read_matrix(ee, matrix, m) == NULL) {
	handle_error(ee, ee->error_code);
	JUMP_NEW;
    }

    object_decref(matrix);

    newfontref = cs_makefont(oldfontref, m);

    /*
     * If there was an instancedict in the old font it was userdefined thus we
     * need to copy the instancedict pointer and incref the dict.
     */
    if (idict = instancedict_of(psf_ref(oldfontref))) {
        REF         idictref;
        set_instancedict(psf_ref(newfontref), idict);
        assign_ref(idictref, idict);
        incref(idictref);
    }

    object_decref(font);

    set_object_from_ref(font, newfontref);

    adj_ostack(-1);

    JUMP_OLD;
}


static int
encodefont_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *font;
    register struct object *encoding;
    struct object oldfont;
    struct object newfont;
    REF ref;

    /* font array => font */
    /* font name => font */

    check_ostackunderflow(2);

    font = ee->ostack_ptr-2;
    encoding = ee->ostack_ptr-1; 

    switch (font->type) {
    case psfont_type:
        oldfont = *font;
        break;
    case dictionary_type:
        ref = findfontfromdict(dict_of(*font));
        if (is_ref_zero(ref)) {
            declare_error(invalidfont);
        }
        set_object_from_ref(&oldfont, ref);
        break;
    default:
        declare_error(typecheck);
    }

    if (!encodefont(&oldfont, encoding, &newfont)) {
        declare_error(typecheck);
    }

    object_decref(font);
    object_decref(encoding);

    *font = newfont;

    adj_ostack(-1);

    JUMP_OLD;
}


static int
printermatchfont_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *font;
    register struct object *matched;
    PSFONT oldpsfont;
    PSFONT newpsfont;
    REF newfontref;
    REF oldfontref;
    int newmatch;

    /* font bool => font */

    check_ostackunderflow(2);

    font = ee->ostack_ptr-2;
    matched = ee->ostack_ptr-1;

    if (matched->type != boolean_type) {
        declare_error(typecheck);
    }

    newmatch = matched->value.boolean;

    switch (font->type) {
    case psfont_type:
        oldfontref = getref(font);
        break;
    case dictionary_type:
        oldfontref = findfontfromdict(dict_of(*font));
        if (is_ref_zero(oldfontref)) {
 	    declare_error(invalidfont);
        }
        break;
    default:
        declare_error(typecheck);
    }

    oldpsfont = psf_ref(oldfontref);
    if (oldpsfont->printermatch != newmatch) {
        DICT       *idict;

        newfontref = cs_scalefont(oldfontref, 1.0);
        newpsfont = psf_ref(newfontref);

        /*
         * If there was an instancedict in the old font it was userdefined
         * thus we need to copy the instancedict pointer and incref the dict.
         */
        if (idict = instancedict_of(oldpsfont)) {
            REF         idictref;
            set_instancedict(newpsfont, idict);
	    assign_ref(idictref, idict);
            incref(idictref);
        }
        newpsfont->printermatch = newmatch;

        object_decref(font);
        set_object_from_ref(font, newfontref);
    }

    adj_ostack(-1);

    JUMP_OLD;
}


static int
findfilefont_cont(ee)
    register struct execution_environment *ee;
{
    check_ostackoverflow(1);

    if (estack_cnt == 0) {
	declare_error(invalidfont);
    }

    assert(estack_cnt == 1);

    *ee->ostack_ptr = estack_ob1;

    adj_ostack(1);

    JUMP_OLD;
}

static int
findfilefont_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *string;
    register int namelen;
    struct object nullobj;

    /* string => font */

    check_ostackunderflow(1);

    string = ee->ostack_ptr-1;

    if (!is_string_type(string->type)) {
        declare_error(typecheck);
    }

    clear_object(&nullobj);
    if (!do_findfilefont(string, &nullobj)) {
	declare_error(invalidfont);
    }

    JUMP_OLD;
}


static int
registerencoding_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *index;
    register struct object *encoding;
    register int inx;

    /* int encoding => - */

    index = ee->ostack_ptr-2;
    encoding = ee->ostack_ptr-1;
 
    if (index->type != integer_type
        || (!is_array_type(encoding->type) && encoding->type != dictionary_type)) {
        declare_error(typecheck);
    }

    inx = index->value.integer;

    if (inx >= enclist_used) {
        register    newsize = inx + 5;
        register    newbytes = newsize * sizeof enclist[0];
        if (enclist == 0) {
            enclist = (struct object *) palloc(cs_font_pool, newbytes);
            MA_adjust(misc_family, font_overhead, newbytes);
            memset((char *)enclist, 0, newbytes);
        } else {
            enclist = (struct object *) prealloc(enclist, newbytes);
            MA_adjust(misc_family, font_overhead,
                      (newsize - enclist_used) * sizeof enclist[0]);
            memset((char *)enclist + enclist_used, 0,
                   (newsize - enclist_used) * sizeof enclist[0]);
        }
        enclist_used = newsize;
    }

    object_decref(enclist + inx);

    enclist[inx] = *encoding;

    adj_ostack(-2);

    JUMP_OLD;
}


static int
setfont_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *font;
    REF ref;

    /* font => - */

    check_ostackunderflow(1);

    font = ee->ostack_ptr-1;

    switch (font->type) {
    case psfont_type:
        ref = getref(font);
        break;
    case dictionary_type:
        ref = findfontfromdict(dict_of(*font));
        if (is_ref_zero(ref)) {
	    if (!equal_object(font, &InvalidFont)) {
		declare_error(invalidfont);
	    }
	}
        break;
    default: {
        declare_error(typecheck);
		}
    }

    cs_setfont(ee->gontext, ref);

    object_decref(font); 

    adj_ostack(-1);

    JUMP_OLD;
}


static int
currentfont_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *stack_ptr;
    REF curfont;
    PSFONT psfont;
    DICT *idict;

    /* - => font */

    check_ostackoverflow(1);

    stack_ptr = ee->ostack_ptr;

    if (is_ref_zero(cs_currentfont(ee->gontext))) {
	*stack_ptr = InvalidFont;
    } else {
	/*
	 * Make stack_ptr reference the current font by copying
	 * its ref information (entity pointer).
	 */

	curfont = cs_currentfont(ee->gontext);
	psfont  = psf_ref(curfont);

	if ((idict = instancedict_of(psfont))
		    && userfontmatch(idict, psfont)) {
	    clear_object(stack_ptr);
	    assign_ref(*stack_ptr, idict);
	} else {
	    set_object_from_ref(stack_ptr, curfont);
	}
    }

    object_incref(stack_ptr);

    adj_ostack(1);
    
    JUMP_OLD;
}


static int
setfontmem_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *memsize;
    register int size;

    /* num => - */

    check_ostackunderflow(1);

    memsize = ee->ostack_ptr-1; 

    if (memsize->type != integer_type) {
        declare_error(typecheck);
    }

    size = memsize->value.integer;

    if (size < 0) {
        declare_error(rangecheck);
    }

    cs_setfontmem(size);

    adj_ostack(-1);

    JUMP_OLD;
}


static int
currentfontmem_prim(ee)
    register struct execution_environment *ee;
{
    register int size;

    /* - => num */

    check_ostackoverflow(1);

    size = cs_currentfontmem();

    set_integer_object(ee->ostack_ptr, size);

    adj_ostack(1);

    JUMP_OLD;
}


static int
setfontpath_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *patharray;
    register struct corpus *pathcorp;
    register struct object *direlement;
    register struct corpus *dircorp;
    register int numelements, dirsize, pathsize;
    register unsigned char *newfontpath, *p;

    /* array => - */

    check_ostackunderflow(1);

    patharray = ee->ostack_ptr-1; 

    if (!is_array_type(patharray->type)) {
        declare_error(typecheck);
    }

    if (!is_readable(patharray)) {
	declare_error(invalidaccess);
    }

    pathcorp = corpus_of(*patharray);
    direlement = pathcorp->corpus.array.objects
	    + patharray->value.subarray.start;
    numelements = patharray->value.subarray.length;

    pathsize = 0;

    while (--numelements >= 0) {
	if (!is_string_type(direlement->type)) {
	    declare_error(typecheck);
	}
        if (!is_readable(direlement)) {
	    declare_error(invalidaccess);
        }
	pathsize += direlement->value.substring.length + 1;
	direlement++;
    }

    p = newfontpath = palloc(NO_POOL, pathsize);
    if (!newfontpath) {
	declare_error(VMerror);
    }

    clean_font_directory();

    direlement = pathcorp->corpus.array.objects
	    + patharray->value.subarray.start;
    numelements = patharray->value.subarray.length;

    if (numelements == 0) {
	free(newfontpath);
	if(SetDefaultFontPath()) {
	    declare_error(VMerror);
	}
    } else {
	while (--numelements >= 0) {
	    dircorp = corpus_of(*direlement);
	    dirsize = direlement->value.substring.length;
	    xnewscopy((char *)p, (char *)dircorp->corpus.string.chars
				+ direlement->value.substring.start,
		      dirsize);
	    p[dirsize] = '\0';
	    if (process_families_list(p)) {
		free(newfontpath);
		declare_error(VMerror);
	    }
	    p += dirsize;
	    *p++ = ':';
	    direlement++;
	}
	*--p = '\0';
	FontPath = newfontpath;
    }

    object_decref(patharray); 

    adj_ostack(-1);

    JUMP_OLD;
}


static int
currentfontpath_prim(ee)
    register struct execution_environment *ee;
{
    struct object patharray;
    struct object dirstring;
    register struct object *element;
    register struct corpus *corp;
    register struct corpus *dircorp;
    register int numelements, pathsize, start, len;
    register unsigned char *dir, *dirend;

    /* - => array */

    check_ostackoverflow(1);

    dir = FontPath;
    numelements = 0;
    while (dir) {
	numelements++;
	dir = (unsigned char *) strchr((char *)dir, ':');
	if (dir)
	    dir++;
    }

    corp = new_composite(NO_POOL, &patharray, array_type,
			 numelements, (char *)NULL);

    if (!corp) {
	declare_error(VMerror);
    }

    pathsize = strlen((char *)FontPath);
    dircorp = new_composite(NO_POOL, &dirstring, string_type,
			     pathsize, FontPath);

    if (!dircorp) {
	object_decref(&patharray);
	declare_error(VMerror);
    }

    dir = FontPath;
    start = 0;
    element = corp->corpus.array.objects;

    while (--numelements >= 0) {
	dirend = (unsigned char *) strchr((char *)dir, ':');
	len = dirend ? (dirend - dir) : pathsize - start;
	*element = dirstring;
	element->value.substring.start = start;
	element->value.substring.length = len;
	object_incref(element);
	dir += len + 1;
	start += len + 1;
	element++;
    }

    object_decref(&dirstring);

    *ee->ostack_ptr = patharray;

    adj_ostack(1);

    JUMP_OLD;
}


#define FONTASCENT 	0
#define FONTDESCENT	1
#define FONTHEIGHT	2

#define signum(x)	(((x) > 0) ? 1 : (((x) < 0) ? -1 : 0))

static fract
fontprop(ee, psfontref, which)
    register struct execution_environment *ee;
    REF psfontref;
    int which;
{
    REF ftmp;
    POINT ascent;
    POINT descent;
    register fract val;
    PSFONT psfont;
    int neg;
    fract transy;
    int xsign;
    int ysign;

    psfont = (PSFONT) entity_addr(psfontref);
    transy = fractf(psfont->matrix[2][1]);
    ysign = signum(psfont->matrix[1][1]);
    xsign = signum(psfont->matrix[1][0]);

    ftmp = cs_concretefont(psfontref, ee->gontext);

    cs_fontprop(ftmp, &ascent, &descent);

    ascent.b.t = PT_MOVEREL_B2D;
    ascent.b.y = -ascent.b.y;
    InversePoint_Transform(cs_get_transform(ee->gontext), &ascent);
    neg = signum(ascent.b.y) * ysign;
    if (!neg)
	neg = signum(ascent.b.x) * xsign;
    ascent.b.y = frhypotenuse(ascent.b.x, ascent.b.y);
    if (neg < 0)
	ascent.b.y = -ascent.b.y;
    ascent.b.y += transy;

    descent.b.t = PT_MOVEREL_B2D;
    descent.b.y = -descent.b.y;
    InversePoint_Transform(cs_get_transform(ee->gontext), &descent);
    neg = signum(descent.b.y) * ysign;
    if (!neg)
	neg = signum(descent.b.x) * xsign;
    descent.b.y = frhypotenuse(descent.b.x, descent.b.y);
    if (neg > 0)
	descent.b.y = -descent.b.y;
    descent.b.y -= transy;

    switch (which) {
    case FONTHEIGHT:
        val = descent.b.y + ascent.b.y;
        break;
    case FONTASCENT:
        val = ascent.b.y;
        break;
    case FONTDESCENT:
  	val = descent.b.y;
        break;
    }

    return val;
}


static int
fontascent_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *font;
    REF psfontref;
    register fract val;

    /* font => number */

    check_ostackunderflow(1);

    font = ee->ostack_ptr-1;

    switch (font->type) {
    case psfont_type:
        psfontref = getref(font);
        break;
    case dictionary_type:
        psfontref = findfontfromdict(dict_of(*font));
        if (is_ref_zero(psfontref)) {
            declare_error(invalidfont);
        }
        break;
    default:
        declare_error(typecheck);
    }

    val = fontprop(ee, psfontref, FONTASCENT);

    object_decref(font);

    set_real_object(font, floatfr(val));

    JUMP_OLD;
}


static int
fontdescent_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *font;
    REF psfontref;
    register fract val;

    /* font => number */

    check_ostackunderflow(1);

    font = ee->ostack_ptr-1;

    switch (font->type) {
    case psfont_type:
        psfontref = getref(font);
        break;
    case dictionary_type:
        psfontref = findfontfromdict(dict_of(*font));
        if (is_ref_zero(psfontref)) {
            declare_error(invalidfont);
        }
        break;
    default:
        declare_error(typecheck);
    }

    val = fontprop(ee, psfontref, FONTDESCENT);

    object_decref(font);

    set_real_object(font, floatfr(val));

    JUMP_OLD;
}


static int
fontheight_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *font;
    REF psfontref;
    register fract val;

    /* font => number */

    check_ostackunderflow(1);

    font = ee->ostack_ptr-1;

    switch (font->type) {
    case psfont_type:
        psfontref = getref(font);
        break;
    case dictionary_type:
        psfontref = findfontfromdict(dict_of(*font));
        if (is_ref_zero(psfontref)) {
            declare_error(invalidfont);
        }
        break;
    default:
        declare_error(typecheck);
    }

    val = fontprop(ee, psfontref, FONTHEIGHT);

    object_decref(font);

    set_real_object(font, floatfr(val));

    JUMP_OLD;
}

static int
fontwidths_prim(ee)
    register struct execution_environment *ee;
{
    struct object psfontarg;
    struct object arrayarg;
    register struct corpus *c;
    register PSFONT psfont;
    REF		psfontref;
    register FONT font;
    REF         fref;
    register struct object *element;
    register    i;
    register    limit;
    CALC_INFO	ci;
    float xval, yval;

    /* font array => [subarray of width pairs] */

    check_ostackunderflow(2);

    psfontarg = ee->ostack_ptr[-2];
    arrayarg = ee->ostack_ptr[-1];

    if (!is_array_type(arrayarg.type)) {
	declare_error(typecheck);
    }

    switch (psfontarg.type) {
    case psfont_type:
        psfontref = getref(&psfontarg);
        break;
    case dictionary_type:
        psfontref = findfontfromdict(dict_of(psfontarg));
        if (is_ref_zero(psfontref)) {
            declare_error(invalidfont);
        }
        break;
    default:
        declare_error(typecheck);
    }

    if (!is_writeable(&arrayarg)) {
	declare_error(invalidaccess);
    }

    psfont = (PSFONT) (entity_addr(psfontref));

    fref = cs_concretefont(psfontref, ee->gontext);
    font = (FONT) (entity_addr(fref));

    if (psfont->remap)
	limit = 256;
    else {
	limit = font->nglyphs;
	if (limit > 256)
	    limit = 256;
    }

    if ((int)arrayarg.value.subarray.length < limit * 2) {
	declare_error(rangecheck);
    }

    arrayarg.value.subarray.length = limit * 2;

    c = corpus_of(arrayarg);

    if (c->corpus.array.interest_backptr != NULL) {
        declare_error(invalidaccess);
    }

    element = c->corpus.array.objects
	    + arrayarg.value.subarray.start;

    ci.curfont = psfont;
    ci.rootfont = psfont;

    for (i = 0; i < limit; i++) {
	register int charcode;

	object_decref(element);
	object_decref(element+1);

	if (psfont->remap)
	    charcode = psfont->remap[i];
	else
	    charcode = i;

	if (charcode < (int)font->nglyphs) {
	    register struct wglyph *wg = &font->glyphs[charcode];

	    if (wg->glyph == 0 && wg->width.x == fracti(0)
		    && wg->width.y == fracti(0)) {
		fontfamily_buildchar(font->fam.family, font, &ci,
				     charcode,
				     font->fam.family->directory,
				     0, 0, BC_WIDTH_ONLY);
	    }

	    cs_flidtransform(ee->gontext,
		floatfr(wg->width.x), floatfr(wg->width.y),
                &xval, &yval);
	} else {
	  xval = 0.0;
	  yval = 0.0;
	}

	set_real_object(element, xval);
	set_real_object(element+1, yval);

	element += 2;
    }

    object_decref(&psfontarg);

    adj_ostack(-1);

    ee->ostack_ptr[-1] = arrayarg;

    JUMP_OLD;
}

static int
rootfont_prim(ee)
    register struct execution_environment *ee;
{
    register struct object *stack_ptr;
    REF curfont;
    PSFONT psfont;
    DICT *idict;

    /* - => font */

    check_ostackoverflow(1);

    stack_ptr = ee->ostack_ptr;

    /*
     * Make stack_ptr reference the current font by copying
     * its ref information (entity pointer).
     */
    if (rootfont != NULL){
	psfont = rootfont;
	assign_ref(curfont, psfont);
    } else {
	curfont = cs_currentfont(ee->gontext);
	psfont  = psf_ref(curfont);
    }

    if (is_ref_zero(curfont)) {
	*stack_ptr = InvalidFont;
    } else {
	if ((idict = instancedict_of(psfont))
		&& userfontmatch(idict, psfont)) {
	    clear_object(stack_ptr);
	    assign_ref(*stack_ptr, idict);
	} else {
	    set_object_from_ref(stack_ptr, curfont);
	}
    }

    object_incref(stack_ptr);

    adj_ostack(1);
    
    JUMP_OLD;
}

void
initialize_ps_font()
{
    struct corpus *corp;
    DICT *dict;
    struct object temp;
    struct object notdefenc;
    int i;

    define_operator("definefont", definefont_prim);		
    define_operator("findfont", findfont_prim);			
    define_operator("scalefont", scalefont_prim);		
    define_operator("makefont", makefont_prim);			
    define_operator("setfont", setfont_prim);			
    define_operator("currentfont", currentfont_prim);		
    define_operator("rootfont", rootfont_prim);

    /* Create an invalid font for use when a font hasn't been set yet. */
    dict = (DICT *) new_composite(cs_font_pool, &InvalidFont,
				  dictionary_type, 5, (char *)NULL);

    /* FID == ??? (doesn't matter and 0 is as invalid as you can get) */
    set_typed_object(&temp, fontid_type);
    temp.value.integer = 0;
    define_object_in_dictionary(FID, temp, dict, (ENTITY *) 0);

    /* FontType = -1 */
    set_integer_object(&temp, -1);
    define_object_in_dictionary(FontType, temp, dict, (ENTITY *) 0);

    /* FontMatrix = [1 0 0 1 0 0] */
    corp = new_composite(cs_font_pool, &temp, array_type, 6, (char *)NULL);
    set_integer_object(&corp->corpus.array.objects[0], 1);
    set_integer_object(&corp->corpus.array.objects[1], 0);
    set_integer_object(&corp->corpus.array.objects[2], 0);
    set_integer_object(&corp->corpus.array.objects[3], 1);
    set_integer_object(&corp->corpus.array.objects[4], 0);
    set_integer_object(&corp->corpus.array.objects[5], 0);
    define_object_in_dictionary(FontMatrix, temp, dict, (ENTITY *) 0);

    /* FontBBox = [0 0 0 0] */
    corp = new_composite(cs_font_pool, &temp, array_type, 4, (char *)NULL);
    set_integer_object(&corp->corpus.array.objects[0], 0);
    set_integer_object(&corp->corpus.array.objects[1], 0);
    set_integer_object(&corp->corpus.array.objects[2], 0);
    set_integer_object(&corp->corpus.array.objects[3], 0);
    define_object_in_dictionary(FontBBox, temp, dict, (ENTITY *) 0);

    /* Encoding = NotDefEncoding */
    notdefenc = new_name_from_str("NotDefEncoding");
    temp = *FindObjectInDict(notdefenc, EncodingDirectory);
    object_incref(&temp);
    define_object_in_dictionary(Encoding, temp, dict, (ENTITY *) 0);
    dict->access = readonly_access;
}


dno_ps_font(NeWSPackage)
    DICT *NeWSPackage;
{
    define_package_operator("encodefont", encodefont_prim, NeWSPackage);
    define_package_operator("printermatchfont", printermatchfont_prim,
	NeWSPackage);
    define_package_operator("findfilefont", findfilefont_prim, NeWSPackage);
    define_debug_operator(".findfilefont_cont", findfilefont_cont);    
    define_package_operator("registerencoding", registerencoding_prim,
	NeWSPackage);
    define_package_operator("setfontmem", setfontmem_prim, NeWSPackage);
    define_package_operator("currentfontmem", currentfontmem_prim, NeWSPackage);
    define_package_operator("setfontpath", setfontpath_prim, NeWSPackage);
    define_package_operator("currentfontpath", currentfontpath_prim,
	NeWSPackage);
    define_package_operator("fontascent", fontascent_prim, NeWSPackage);
    define_package_operator("fontdescent", fontdescent_prim, NeWSPackage);
    define_package_operator("fontheight", fontheight_prim, NeWSPackage);
    define_package_operator("fontwidths", fontwidths_prim, NeWSPackage);
}
