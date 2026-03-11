#ident "@(#)fontdict.c	24.35 92/09/01 LIBNUCLEUS SMI"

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
#include <Core/misc.h>		/* misc accounting types */
#include <palloc/memaccount.h>
#include <cscript/cscript.h>
#include <X11/X.h>

#define USHRT_MAX 65535

/* The PostScript repository for all fonts */
DICT *FontDirectory;
struct object FontDirectoryObj;

 /* The PostScript repository for all font encodings */
DICT *EncodingDirectory;

 /* The current list of font file directories. */
unsigned char *FontPath;

 /*
  * The PostScript repository for all external font encodings.  This is used
  * in accounting for the fact that some fonts have encodings in their
  * external stored (eg. on files) versions that differs from the PostScript
  * encoding that they should use
  */
DICT       *ExternalEncodingDirectory;

 /* The default CharStrings dictionary for fonts without remaps */
struct object EmptyCharStrings;

extern void convert_string_to_name();
extern struct fontfamily_opsvector userdefined_ops;

struct object BuildChar;
struct object FID;
struct object FontType;
struct object FontMatrix;
struct object FontBBox;
struct object Encoding;
struct object FontName;
struct object FontInfo;
struct object CharStrings;
struct object Private;
struct object FMapType;
struct object FDepVector;
struct object EscChar;
struct object SubsVector;
struct object PaintType;
struct object WMode;
struct object VerticalOffset;
struct object GlyphCount;
struct object GlyphSlots;
struct object Metrics;
struct object Metrics2;
struct object CDevProc;
struct object space;
struct object notdef;
struct object MatrixValues;
struct object MatrixRows;
struct object BBoxGlyph;


#define CSET_LEN 256
#define MAX_CC 65535

struct map_cache {
    struct object src_encoding;
    struct object dst_encoding;
    struct object charstrings;
    int offset;
    struct map_cache *next;
    unsigned short remap[CSET_LEN];
};

struct map_cache *map_cache;
unsigned short notdef_remap[CSET_LEN] = {0};

struct map16_cache {
    struct object dst_encoding;
    struct map16_cache *next;
    unsigned short *remap[CSET_LEN];
};

struct map16_cache *map16_cache;

REF font_vm;
int LoadingPostScriptFont;

REF
load_postscript_font(name, namelen, key)
    char		*name;
    int			namelen;
    struct object	*key;
{
    struct execution_environment *ne;
    char *err_str = NULL;
    struct object fileobj;
    struct object newproc;
    struct object userdict;
    struct execution_environment *outer_process;
    int outer_timeout;
    REF outer_vm;
    Pool *outer_pool;
    struct saveset *outer_savelog;
    struct object *obj;
    enum error_type err;

    extern struct object defaulterrordict;
    extern int current_timeout;
    extern struct saveset *current_savelog;

    /*
     * We need to recurse the interpreter to run the PostScript
     * file which will define the font for us.  We need to create
     * the executable PS file object and the process to parse it.
     */

    /*
     * Set up the font VM environment.
     */
    outer_vm = current_vm;
    outer_pool = current_pool;

    current_vm = font_vm;
    current_pool = corpus_of(font_vm)->corpus.vm.vm_pool;
    (void) pset_default_pool(current_pool);

    /*
     * Convert the file name into an executable PS file object.
     */
    fileobj = open_file(name, namelen, "r", &err_str);
    if (fileobj.type == null_type) {
	current_process->error_detail = err_str;
	current_vm = outer_vm;
	current_pool = outer_pool;
	(void) pset_default_pool(current_pool);
	return NULLREF;
    }
    fileobj.executable = 1;

    /*
     * Create the font parsing process.
     */
    ne = create_process();
    if (!ne) {
	object_decref(&fileobj);
	current_vm = outer_vm;
	current_pool = outer_pool;
	(void) pset_default_pool(current_pool);
	return NULLREF;
    }
    set_typed_entity_object(&newproc, process_type, ne);

    /*
     * Create a userdict for the process.
     */
    if (ne->dstack_ptr == ne->dstack_limit) {
	if (grow_dstack(ne, 1)) {
	    object_decref(&newproc);
	    object_decref(&fileobj);
	    current_vm = outer_vm;
	    current_pool = outer_pool;
	    (void) pset_default_pool(current_pool);
	    return NULLREF;
	}
    }
    if (new_composite(NO_POOL, &userdict, dictionary_type,
		      30000, (char *)NULL) == NULL) {
	object_decref(&newproc);
	object_decref(&fileobj);
	current_vm = outer_vm;
	current_pool = outer_pool;
	(void) pset_default_pool(current_pool);
	return NULLREF;
    }
    ne->dstack_userdict->dict = getref(&userdict);
    ne->dstack_ptr++;

    /*
     * The estack of the process points at an empty slot,
     * but run_recursed_process preserves the "current"
     * slot, so move the exec stack ptr back to the end_exec.
     */
    ne->estack_ptr--;

    ne->errordict = getref(&defaulterrordict);
    incref(ne->errordict);

    ne->detail_desired = 1;

    ne->process_state = runnable_process;

    outer_process = current_process;
    outer_timeout = current_timeout;
    outer_savelog = current_savelog;

    current_process = ne;
    current_timeout = ne->timeout;
    current_savelog = ne->savelog;

    if (is_dict(&outer_process->override_dict)) 
      cleanup_bypass(outer_process);

    LoadingPostScriptFont++;
    err = run_recursed_process(ne, &fileobj);
    LoadingPostScriptFont--;

    if (is_dict(&outer_process->override_dict)) 
      setup_bypass(outer_process);

    current_process = outer_process;
    current_timeout = outer_timeout;
    current_vm = outer_vm;
    current_pool = outer_pool;
    current_savelog = outer_savelog;

    (void) pset_default_pool(current_pool);

    object_decref(&fileobj);
    object_decref(&newproc);
    free_process(ne);

    if (err != no_error_code)
	return NULLREF;

    obj = FindObjectInDict(*key, FontDirectory);
    if (!obj || obj->type != psfont_type)
	return NULLREF;

    object_incref(obj);
    return (getref(obj));
}


int
do_findfilefont(result, key)
    register struct object *result;
    register struct object *key;
{
    REF         fref;
    register PSFONT f;
    struct object nameob, get_font_name();

    assert(is_string_type(result->type));

    fref = cs_findfilefont((char *)
			   (corpus_of(getref(result))->corpus.string.chars
			    + result->value.substring.start),
			   (int) result->value.substring.length, key);

    if (is_ref_zero(fref)) {
	return FALSE;
    }

    object_decref(result);
    set_object_from_ref(result, fref);
    f = (PSFONT) entity_addr(fref);

    nameob = get_font_name(f);
    object_incref(result);
    define_object_in_dictionary(nameob, *result, FontDirectory, (ENTITY *) 0);

    return TRUE;
}


struct object *
do_findfont(key)
    register struct object *key;
{
    register struct object *obj;
    struct object savekey, saveobj;
    register    limit = 10;

    /* BUG:  do_findfont mods FontDirectory without regard to 'save' */

    while (limit-- > 0) {
	obj = FindObjectInDict(*key, FontDirectory);

	if (obj == NULL)
	    return NULL;

	switch (obj->type) {
	case psfont_type:
	    goto out;
	case name_type:
	    key = obj;
	    break;
	CaseStringType:
	    savekey = *key;
	    saveobj = *obj;
	    object_incref(&saveobj);
	    if (!do_findfilefont(&saveobj, &savekey))
		return NULL;
	    key = &savekey;
	    obj = FindObjectInDict(savekey, FontDirectory);
	    object_decref(obj);
	    *obj = saveobj;
	    break;
	default:
	    return NULL;
	}
    }

    return NULL;

out:
    assert(current_process && obj && obj->type == psfont_type);
    {
	GRAPHICS_CONTEXT gc = gc_ref(current_process->gontext);
	REF         oldfontref;
	PSFONT      oldpsfont;

	oldfontref = getref(obj);
	oldpsfont = psf_ref(oldfontref);

	if (gc->printermatch != oldpsfont->printermatch) {
	    REF         newfontref;
	    PSFONT      newpsfont;
	    DICT       *idict;
	    static struct object ret;

	    newfontref = cs_scalefont(oldfontref, 1.0);
	    newpsfont = psf_ref(newfontref);

	    /*
	     * If there was an instancedict in the old font it was userdefined
	     * thus we need to copy the instancedict ptr and incref the dict.
	     */
	    if (idict = instancedict_of(oldpsfont)) {
		REF         idictref;
		set_instancedict(newpsfont, idict);
		assign_ref(idictref, idict);
		incref(idictref);
	    }
	    newpsfont->printermatch = gc->printermatch;
	    set_object_from_ref(&ret, newfontref);
	    obj = &ret;		/* the return object MUST be copied (ret is
				 * static) */
	} else
	    object_incref(obj);
    }

    return obj;
}


#ifndef NEWS_ONLY
/*
 * Lookup a font from the PostScript FontDirectory.  Used only by X11
 * This does not incref the font.  if you are going to use it, or store
 * it somewhere, be sure to incref it yourself.
 */
REF
ps_findfont(name, nml)
    char       *name;
{
    struct object key;
    register struct object *value;

    key = get_name_from_buf(name, nml);
    if (key.type == null_type)
	return NULLREF;
    value = do_findfont(&key);
    if (value == 0 || is_string_type(value->type))
	return NULLREF;
    return (getref(value));	/* return the REF referencing the psfont */
}
#endif


/*
 * Compare two objects for equality.
 * For arrays and strings, their contents are compared.
 */
equal_object_contents(a, b)
    register struct object *a,
               *b;
{
    if (a == b)
	return 1;
    if (a == 0 || b == 0)
	return 0;
    if (equal_object(a, b))
	return 1;
    if (a->type != b->type)
	return 0;
    switch (a->type) {
    default:
	return 0;
    CaseArrayType:{
	    register    n = a->value.subarray.length;
	    if (n != b->value.subarray.length)
		return 0;
	    a = corpus_of(getref(a))->corpus.array.objects
		+ a->value.subarray.start;
	    b = corpus_of(getref(b))->corpus.array.objects
		+ b->value.subarray.start;
	    while (--n >= 0) {
		if (!equal_object(a, b))
		    return 0;
		a++;
		b++;
	    }
	    return 1;
	}
    CaseStringType:{
	    register unsigned char *ap, *bp;
	    register n = a->value.substring.length;
	    if (n != b->value.substring.length)
		return 0;
	    ap = corpus_of(getref(a))->corpus.string.chars
		+ a->value.substring.start;
	    bp = corpus_of(getref(b))->corpus.string.chars
		+ b->value.substring.start;
	    while (--n >= 0) {
		if (*ap != *bp)
		    return 0;
		ap++;
		bp++;
	    }
	    return 1;
	}
    }
}

unsigned short *
findremap(psf, encodingname)
    register PSFONT psf;
    struct object *encodingname;
{
    unsigned short newenc[CSET_LEN];
    int         enclen,
                objlen;
    register    inx,
                finx;
    register struct object *encobj;
    register struct object *fontobj;
    register    fcode, slot, codeoffset = 0, numslots;
    register struct map_cache *mp;
    register struct object *desiredencoding;
    register struct object *nativeencoding;
    register struct object *slots = NULL;
    register FONTFAMILY fam;
    extern unsigned short *findremap16();

    if (psf->row == USHRT_MAX) 
      return findremap16(psf);

    if (encodingname == 0)
	return psf->remap;
    if (encodingname->type == name_type) {
	desiredencoding = FindObjectInDict(*encodingname, EncodingDirectory);
	if (desiredencoding == 0)
	    return psf->remap;
    } else
	desiredencoding = encodingname;

    fam = (FONTFAMILY) entity_addr(psf->family);
    nativeencoding = &fam->encoding.array;
    if (nativeencoding == 0)
	return psf->remap;

    if (psf->row && is_array_type(nativeencoding->type)) {
	register int encsize, rownum;
	register struct object *necp, *slotobj;
	struct object NativeEncObj;

	encsize = nativeencoding->value.subarray.length;
	necp = corpus_of(*nativeencoding)->corpus.array.objects +
	    nativeencoding->value.subarray.start;
	if (encsize < 1 || necp->type != dictionary_type)
	    return psf->remap;
	slotobj = FindObjectInDict(GlyphSlots, dict_of(getref(necp)));
	if (!slotobj || !is_array_type(slotobj->type))
	    return psf->remap;
	slots = corpus_of(*slotobj)->corpus.array.objects +
	    slotobj->value.subarray.start;
	numslots = slotobj->value.subarray.length;
	rownum = psf->row;
	clear_object(&NativeEncObj);
	while (--encsize > 0) {
	    ++necp;
	    if (is_string_type(necp->type) && --rownum == 0)
		break;
	    else if (necp->type == name_type)
		NativeEncObj = *necp;
	    else if (necp->type == integer_type)
		codeoffset = necp->value.integer;
	}
	nativeencoding = FindObjectInDict(NativeEncObj,
					  ExternalEncodingDirectory);

	if (nativeencoding == 0)
	    return psf->remap;
    }

    if ((!is_array_type(desiredencoding->type))
	    || !is_array_type(nativeencoding->type))
	return psf->remap;
    if (ispacked_array_corpus(corpus_of(*desiredencoding)))
	(void) unpack(corpus_of(*desiredencoding), FALSE);
    if (ispacked_array_corpus(corpus_of(*nativeencoding)))
	(void) unpack(corpus_of(*nativeencoding), FALSE);
    if (equal_object(nativeencoding, desiredencoding))
	return 0;
    for (mp = map_cache; mp; mp = mp->next)
	if (equal_object(&mp->src_encoding, desiredencoding)
		&& equal_object(&mp->dst_encoding, nativeencoding)
		&& mp->offset == codeoffset)
	    return mp->remap;
    for (mp = map_cache; mp; mp = mp->next)
	if (equal_object_contents(&mp->src_encoding, desiredencoding)
		&& equal_object(&mp->dst_encoding, nativeencoding)
		&& mp->offset == codeoffset)
	    return mp->remap;
    enclen = desiredencoding->value.substring.length;
    if (enclen > CSET_LEN)
	enclen = CSET_LEN;
    encobj = corpus_of(getref(desiredencoding))->corpus.array.objects +
	desiredencoding->value.substring.start;
    for (inx = CSET_LEN; --inx >= 0;)
	newenc[inx] = 0;
    assert(is_array_type(nativeencoding->type));
    objlen = nativeencoding->value.substring.length;
    fontobj = corpus_of(getref(nativeencoding))->corpus.array.objects +
	nativeencoding->value.substring.start;
    for (inx = enclen; --inx >= 0;) {
	fcode = 0;
	slot = 1;
	for (finx = 0; finx < objlen; finx++) {
	    if (equal_object(encobj + inx, fontobj + finx)) {
		if (psf->row) {
		    assert(slots);
		    if (fcode + codeoffset < numslots)
			newenc[inx] = slots[fcode + codeoffset].value.integer;
		} else
		    newenc[inx] = slot;
		break;
	    } else if (fontobj[finx].type == integer_type) {
		fcode = fontobj[finx].value.integer;
	    } else {
		slot++;
		fcode++;
	    }
	}
    }
    mp = (struct map_cache *)
	palloc(cs_font_pool, sizeof *map_cache);
    MA_adjust(misc_family, font_overhead, sizeof *map_cache);
    xnewscopy((char *) mp->remap, (char *) newenc, sizeof mp->remap);
    mp->src_encoding = *desiredencoding;
    object_incref(&mp->src_encoding);
    mp->dst_encoding = *nativeencoding;
    object_incref(&mp->dst_encoding);
    clear_object(&mp->charstrings);
    mp->offset = codeoffset;
    mp->next = map_cache;
    map_cache = mp;
    return mp->remap;
}

unsigned short *
findremap16(psfont)
    register PSFONT psfont;
{
    FONTFAMILY  fam = (FONTFAMILY) entity_addr(psfont->family);
    struct map16_cache *mp;
    struct object *necp;
    struct object *rowp;
    struct object *rowencoding;
    struct object *matrixrows;
    struct object *matrixvalues;
    unsigned short *newenc[CSET_LEN];
    int encsize, rowlen, inx, finx, rownum;
    struct object encname;
    struct psfont fake_psfont;

    rowencoding = &fam->encoding.array;
    if (!is_array_type(rowencoding->type)) {
	/*
	 * No special encoding, must not be a RowEncoding font.
	 * Leave the existing remap vector alone.
	 */
	return psfont->remap;
    }
    for (mp = map16_cache; mp; mp = mp->next) {
	if (equal_object(&mp->dst_encoding, rowencoding)) {
	    /* Entry already created for this encoding, just return it. */
	    return (unsigned short *) mp->remap;
	}
    }
    encsize = rowencoding->value.subarray.length;
    necp = corpus_of(*rowencoding)->corpus.array.objects +
	rowencoding->value.subarray.start;
    if (encsize < 1 || necp->type != dictionary_type) {
	/*
	 * The family encoding isn't a row encoding.
	 * Leave the existing remap vector alone.
	 */
	return psfont->remap;
    }
    matrixrows = FindObjectInDict(MatrixRows, dict_of(getref(necp)));
    if (!matrixrows || !is_array_type(matrixrows->type)) {
	/*
	 * The family encoding is a row encoding, but there is no row
	 * specification.  Use a NULL remap and do normal matrix manipulation.
	 */
	return (unsigned short *) NULL;
    }
    rowlen = matrixrows->value.subarray.length;
    rowp = corpus_of(*matrixrows)->corpus.array.objects +
	matrixrows->value.subarray.start;
    fake_psfont = *psfont;
    fake_psfont.remap = notdef_remap;
    for (inx = 0; inx < CSET_LEN; inx++, rowp++) {
	newenc[inx] = notdef_remap;
	if (inx < rowlen && is_string_type(rowp->type)) {
	    clear_object(&encname);
	    fake_psfont.offset = 0;
	    fake_psfont.row = 0;
	    for (finx = 1; finx < encsize; finx++) {
		switch (necp[finx].type) {
		case name_type:
		    encname = necp[finx];
		    break;
		case integer_type:
		    fake_psfont.offset = necp[finx].value.integer;
		    break;
		CaseStringType:
		    ++fake_psfont.row;
		    if (equal_object(rowp, &necp[finx])
			    || equal_object_contents(rowp, &necp[finx])) {
			newenc[inx] = findremap(&fake_psfont, &encname);
			/* End the for loop. */
			finx = encsize;
		    }
		    break;
		}
	    }
	}
    }
    mp = (struct map16_cache *)
	palloc(cs_font_pool, sizeof *map16_cache);
    MA_adjust(misc_family, font_overhead, sizeof *map16_cache);
    xnewscopy((char *) mp->remap, (char *) newenc, sizeof mp->remap);
    mp->dst_encoding = *rowencoding;
    object_incref(&mp->dst_encoding);
    mp->next = map16_cache;
    map16_cache = mp;

    /*
     * See if a MatrixValues entry exists in the map file and
     * calculate one if not.
     */
    matrixvalues = FindObjectInDict(MatrixValues, dict_of(getref(necp)));
    if (!matrixvalues) {
	int minrow, maxrow, mincol, maxcol;
	unsigned short *remap;

	for (minrow = 0; minrow < CSET_LEN; minrow++) {
	    if (newenc[minrow] != notdef_remap)
		break;
	}

	for (maxrow = CSET_LEN - 1; maxrow >= 0; maxrow--) {
	    if (newenc[maxrow] != notdef_remap)
		break;
	}

	mincol = CSET_LEN;
	maxcol = 0;
	for (inx = minrow; inx <= maxrow; inx++) {
	    remap = newenc[inx];
	    for (finx = 0; finx < mincol; finx++) {
		if (remap[finx]) {
		    mincol = finx;
		    break;
		}
	    }
	    for (finx = CSET_LEN - 1; finx > maxcol; finx--) {
		if (remap[finx]) {
		    maxcol = finx;
		    break;
		}
	    }
	}

	if (mincol < maxcol && minrow < maxrow) {
	    struct corpus *mvcorp;
	    struct object temp;

	    mvcorp = new_composite(NO_POOL, &temp, array_type,
				   4, (char *)NULL);
	    if (mvcorp) {
		matrixvalues = mvcorp->corpus.array.objects;
		set_integer_object(&matrixvalues[0], minrow);
		set_integer_object(&matrixvalues[1], maxrow);
		set_integer_object(&matrixvalues[2], mincol);
		set_integer_object(&matrixvalues[3], maxcol);

		define_object_in_dictionary(MatrixValues, temp,
					    dict_of(getref(necp)),
					    (ENTITY *) 0);
	    }
	}
    }

    /*
     * Return the newly constructed RowEncoding 16bit remap vector.
     */
    return (unsigned short *) mp->remap;
}

struct object
get_font_name(psfont)
    register PSFONT psfont;
{
    register DICT *idict = instancedict_of(psfont);
    register struct object *name;

    if (idict && (name = FindObjectInDict(FontName, idict))) {
	return *name;
    } else {
	FONTFAMILY  fam = (FONTFAMILY) entity_addr(psfont->family);
	char *namestr, namebuf[1024];
	register struct object *o;
	register int size, row;

	namestr = fam->FamilyName;
	if ((row = psfont->row)
	    && is_array_type(fam->encoding.array.type)
	    && (size = fam->encoding.array.value.subarray.length)) {
	    o = corpus_of(getref(&fam->encoding.array))->corpus.array.objects
		+ fam->encoding.array.value.subarray.start;
	    if (o->type == dictionary_type) {
		while (--size > 0) {
		    switch ((++o)->type) {
		    CaseStringType:
			if (--row <= 0) {
			    size = 0;
			    strcpy(namebuf, namestr);
			    namestr = namebuf + strlen(namebuf);
			    strncpy(namestr,
				    corpus_of(*o)->corpus.string.chars
				    + o->value.substring.start,
				    o->value.substring.length);
			    namestr[o->value.substring.length] = '\0';
			    namestr = namebuf;
			}
			break;
		    }
		}
	    }
	}
	return new_name_from_str(namestr);
    }
}

struct object *
get_font_encoding(psfont, native)
    register PSFONT psfont;
{
    register struct object *enc;
    register struct map_cache *mp;

    if (psfont->remap) {
        for (mp = map_cache; mp; mp = mp->next)
            if (psfont->remap == mp->remap) {
		if (native)
		    enc = &mp->dst_encoding;
		else
		    enc = &mp->src_encoding;
                break;
            }
    } else {
        enc = &((FONTFAMILY)entity_addr(psfont->family))->encoding.array;
    }

    return enc;
}

struct object *
get_charstrings_entry(psfont)
    register PSFONT psfont;
{
    register struct map_cache *mp = (struct map_cache *)0;
    register struct map_cache *mp2;
    register struct object *enc;
    register DICT *csdict;
    register struct object *o;
    register int i;
    struct saveset *tmp_savelog_ptr;
    extern struct saveset *current_savelog;
    struct object val;

    if (!psfont->remap)
	return &EmptyCharStrings;

    mp = map_cache;
    while (mp && (psfont->remap != mp->remap)) {
	mp = mp->next;
    }

    if (!mp)
	return &EmptyCharStrings;

    if (mp->charstrings.type != null_type)
	return &mp->charstrings;

    mp2 = map_cache;
    while (mp2) {
	if (equal_object(&mp->dst_encoding, &mp2->dst_encoding)) {
	    if (mp2->charstrings.type != null_type) {
		mp->charstrings = mp2->charstrings;
		object_incref(&mp->charstrings);
		return &mp->charstrings;
	    }
	}
	mp2 = mp2->next;
    }

    /*
     * Construct a new charstrings here.
     * Don't want CharStrings trashed by new restores so
     * NULL current_savelog to keep it out of save set.
     */
    enc = &mp->dst_encoding;

    csdict = (DICT *) new_composite(current_pool, &mp->charstrings,
				    dictionary_type, 
				    (int)enc->value.subarray.length + 1,
				    (char *) NULL);
    if (csdict == NULL)
	return NULL;

    tmp_savelog_ptr = current_savelog;
    current_savelog = NULL;

    o = corpus_of(getref(enc))->corpus.array.objects
	+ enc->value.subarray.start;
    set_integer_object(&val, 0);
    define_object_in_dictionary(notdef, val, csdict, (ENTITY *) 0);
    val.value.integer++;

    for (i = 0; i < (int)enc->value.subarray.length; i++, o++) {
	if (o->type == name_type) {
	    define_object_in_dictionary(*o, val, csdict,
					(ENTITY *) 0);
	    val.value.integer++;
	} else if (o->type == integer_type) {
	    val = *o;
	}
    }

    /* reset current_savelog */
    current_savelog = tmp_savelog_ptr; 

    return &mp->charstrings;
}


/* map an internal font code into an external font code */
trfontcode(charcode, ci, font, name)
    register unsigned int charcode;
    register CALC_INFO *ci;
    register FONT font;
    struct object *name;
{
    register PSFONT psfont = ci->curfont;
    register FONTFAMILY fam = (FONTFAMILY) entity_addr(psfont->family);
    register struct object *o;
    register struct object *slotobj = NULL;
    register struct map_cache *mp;
    register    left,
                icode,
                ocode,
		vertoffset = font->verticaloffset;

    clear_object(name);

    if (fam == 0 || !is_array_type(fam->encoding.array.type))
	return charcode;
    o = corpus_of(getref(&fam->encoding.array))->corpus.array.objects
	+ fam->encoding.array.value.subarray.start;
    left = fam->encoding.array.value.subarray.length;
    if (left && o->type == dictionary_type) {
	slotobj = FindObjectInDict(GlyphSlots, dict_of(getref(o)));
    }

    mp = map_cache;
    while (mp && (psfont->remap != mp->remap)) {
	mp = mp->next;
    }

    if (!mp) {
	register struct object *slotp;
	register int numslots;

	/* There was no regular encoding, it could be a map16 encoding. */

	/* We need the slotobj if we are going to resolve a map16 encoding. */
	if (!slotobj)
	    return charcode;

	if (!charcode) {
	    /*
	     * Handle notdef's by returning the character code of the
	     * glyph assigned to the first slot.
	     */
	    charcode = 1;
	}

	slotp = corpus_of(getref(slotobj))->corpus.array.objects
	    + slotobj->value.subarray.start;
	numslots = slotobj->value.subarray.length;
	ocode = 0;
	while (--numslots >= 0) {
	    if (charcode == slotp->value.integer) {
		return ocode + vertoffset;
	    }
	    ocode++;
	    slotp++;
	}
	return 0;
    }

    if (left && o->type == dictionary_type) {
	/*
	 * We are looking at the master encoding for the row font.
	 * Let's point at the particular row encoding for this row.
	 */
	o = corpus_of(getref(&mp->dst_encoding))->corpus.array.objects
	    + mp->dst_encoding.value.subarray.start;
	left = mp->dst_encoding.value.subarray.length;
    }
    if (charcode == 0) {
	/*
	 * This is either a /.notdef character or an unencoded
	 * character.  Try to use a space character instead.
	 */
	*name = notdef;
	ocode = 0;
	while (--left >= 0) {
	    if (o->type == integer_type)
		ocode = o->value.integer;
	    else if (equal_object(o, &space))
		return ocode + mp->offset + vertoffset;
	    else {
		if (!charcode)
		    /*
		     * If worse comes to worst, use the first charcode.
		     */
		    charcode = ocode;
		ocode++;
	    }
	    o++;
	}
	return charcode + mp->offset + vertoffset;
    }
    if (slotobj) {
	register struct object *slotp;
	register int numslots;

	slotp = corpus_of(getref(slotobj))->corpus.array.objects
	    + slotobj->value.subarray.start;
	numslots = slotobj->value.subarray.length;
	ocode = mp->offset;
	while (--left >= 0) {
	    if (o->type == integer_type)
		ocode = o->value.integer + mp->offset;
	    else if (ocode < numslots &&
		     charcode == slotp[ocode].value.integer) {
		*name = *o;
		return ocode + vertoffset;
	    } else
		ocode++;
	    o++;
	}
	return 0;
    } else {
	icode = 1;
	ocode = 0;
	while (--left >= 0) {
	    if (o->type == integer_type)
		ocode = o->value.integer;
	    else if (icode == charcode) {
		*name = *o;
		return ocode + mp->offset + vertoffset;
	    } else
		icode++, ocode++;
	    o++;
	}
	return 0;
    }
}

encodefont(oldfont, desiredencoding, newfont)
    struct object *oldfont,
               *desiredencoding,
               *newfont;
{
    REF         newfontref;
    register PSFONT oldpsfont;
    register PSFONT newpsfont;
    DICT       *idict;
    register unsigned short *desired_remap = 0;

    if (oldfont->type != psfont_type)
	return 0;
    oldpsfont = psf_ref(getref(oldfont));
    desired_remap = findremap(oldpsfont, desiredencoding);
    if (oldpsfont->remap == desired_remap) {
	*newfont = *oldfont;
	object_incref(newfont);
	return 1;
    }
    newfontref = cs_scalefont(getref(oldfont), 1.0);
    newpsfont = psf_ref(newfontref);
    set_object_from_ref(newfont, newfontref);

    /*
     * If there was an instancedict in the old font it was userdefined thus we
     * need to copy the instancedict pointer and incref the dict.
     */
    if (idict = instancedict_of(oldpsfont)) {
	REF         idictref;
	set_instancedict(newpsfont, idict);
	assign_ref(idictref, idict);
	incref(idictref);
    }
    newpsfont->remap = desired_remap;
    return 1;
}



REF
ResolveFamilyEncoding(famref, key)
    REF famref;
    register struct object *key;
{
    register FONTFAMILY fam = (FONTFAMILY) entity_addr(famref);
    register char *name = fam->encoding.name;
    struct object *EncObj;
    struct object NameObj;
    register PSFONT psf;
    REF		psfref;

    if (name == 0
	    || name[0] == 0)
	name = "unknown";
    else if (strcmp(name, "roman") == 0)
	name = "latin";
    NameObj = new_name_from_str(name);
    EncObj = FindObjectInDict(NameObj, ExternalEncodingDirectory);
    if (EncObj == 0 || !is_array_type(EncObj->type)) {
	zero_object(&fam->encoding.array);
    } else {
	register struct object *encp;
	register int		encsize;
	register struct corpus *cp;

	fam->encoding.array = *EncObj;
	object_incref(EncObj);
	cp = corpus_of(*EncObj);
	encsize = EncObj->value.subarray.length;
	encp = cp->corpus.array.objects + EncObj->value.subarray.start;
	if (encsize > 0 && encp->type == dictionary_type) {
	    register int rownum;
	    REF	retref;
	    struct object RowNameObj;
	    struct object RowEncObj;
	    struct object psfobj;
	    char	rowname[1024], *rowsuffix;
	    DICT *infodict;
	    extern struct saveset *current_savelog;
	    struct saveset *outer_savelog;

	    infodict = dict_of(getref(encp));
	    if (!FindObjectInDict(GlyphSlots, infodict)) {
		register unsigned short *slots;
		register struct object *ne;
		register int glyphslot, code, maxcode;
		struct object temp;
		register struct corpus *tcp;

		slots = (unsigned short *)
		    ALLOCATE_LOCAL(MAX_CC * (sizeof (unsigned short)));
		memset(slots, 0, MAX_CC * (sizeof (unsigned short)));
		maxcode = 0;
		ne = NULL;
		while (--encsize > 0) {
		    ++encp;
		    switch(encp->type) {
		    case name_type:
			ne = FindObjectInDict(*encp,ExternalEncodingDirectory);
			if (ne && !is_array_type(ne->type)) {
			    ne = NULL;
			}
			break;
		    case integer_type: {
			register struct object *nep;
			register int i;

			if (!ne)
			    break;
			code = encp->value.integer;
			nep = corpus_of(getref(ne))->corpus.array.objects
			    + ne->value.subarray.start;
			i = ne->value.subarray.length;
			while (--i >= 0) {
			    if (nep->type == integer_type) {
				code = nep->value.integer
				    + encp->value.integer;
			    } else {
				if (code < MAX_CC) {
				    if (slots[code] == 0) {
					slots[code] = 1;
					if (maxcode < code)
					    maxcode = code;
				    }
				}
				code++;
			    }
			    nep++;
			}
			break;
		    }
		    default:
			break;
		    }
		}

		/*
		 * Now assign the slot numbers in increasing
		 * order of F3 character code.  Each non-zero
		 * entry in the slots array represents an F3
		 * character code that has been assigned.
		 */
		glyphslot = 1;
		for (code = 0; code <= maxcode; code++) {
		    if (slots[code])
			slots[code] = glyphslot++;
		}

		outer_savelog = current_savelog;
		current_savelog = NULL;

		set_integer_object(&temp, glyphslot);
		define_object_in_dictionary(GlyphCount, temp,
					    infodict, (ENTITY *) 0);

		tcp = new_composite(NO_POOL, &temp, array_type,
				    maxcode + 1, (char *)NULL);
		ne = corpus_of(getref(&temp))->corpus.array.objects;
		for (code = 0; code <= maxcode; code++) {
		    set_integer_object(&ne[code], slots[code]);
		}
		define_object_in_dictionary(GlyphSlots, temp,
					    infodict, (ENTITY *) 0);

		current_savelog = outer_savelog;
		DEALLOCATE_LOCAL(slots);

		encp = cp->corpus.array.objects + EncObj->value.subarray.start;
		encsize = EncObj->value.subarray.length;
	    }

	    zero_ref(retref);
	    clear_object(&RowEncObj);
	    rownum = 0;
	    strcpy(rowname, fam->FamilyName);
	    rowsuffix = rowname + strlen(rowname);
	    while (--encsize > 0) {
		++encp;
		switch(encp->type) {
		case name_type:
		    /*
		     * A new row encoding.
		     */
		    RowEncObj = *encp;
		    break;
		CaseStringType:
		    /*
		     * A new row suffix.
		     * Only create a font if we have a valid encoding,
		     * but increment the row number anyways so we remain
		     * in sync with future scans through the list.
		     */
		    ++rownum;
		    if (RowEncObj.type == null_type)
			break;
		    strncpy(rowsuffix, corpus_of(*encp)->corpus.string.chars
			    + encp->value.substring.start,
			    encp->value.substring.length);
		    rowsuffix[encp->value.substring.length] = '\0';
		    RowNameObj = new_name_from_str(rowname);
		    psfref = pnew(NO_POOL, psfont_type, 0);
		    psf = (PSFONT)(entity_addr(psfref));
		    psf->family = famref;
		    incref(psf->family);
		    psf->row = rownum;
		    psf->matrix[0][0] = 1;
		    psf->matrix[1][1] = 1;
		    psf->simplescale = 1;
		    psf->revision = -1;
		    psf->remap = findremap(psf, &RowEncObj);
		    if (is_ref_zero(retref)
			    || equal_object(&RowNameObj, key)) {
			decref(retref);
			retref = psfref;
			incref(retref);
		    }

		    set_object_from_ref(&psfobj, psfref);
		    outer_savelog = current_savelog;
		    current_savelog = NULL;
		    define_object_in_dictionary(RowNameObj, psfobj,
						FontDirectory, (ENTITY *) 0);
		    current_savelog = outer_savelog;

		    break;
		default:
		    break;
		}
	    }
           {
             /* Create a new rownameobj and psfont_type. This is
                go ing to do it for NeWS too, but it will never 
                be used. */
             struct object NewRowNameObj, newpsfobj;
             PSFONT newpsf;
             REF newpsfref;
         
             rowsuffix[0] = '\0';
             NewRowNameObj = new_name_from_str(rowname);
             newpsfref = pnew(NO_POOL, psfont_type, 0);
             newpsf = (PSFONT)(entity_addr(newpsfref));
             newpsf->family = famref;
             incref(newpsf->family);
             newpsf->row = USHRT_MAX;
             newpsf->matrix[0][0] = 1;
             newpsf->matrix[1][1] = 1;
             newpsf->simplescale = 1;
             newpsf->revision = -1;
             newpsf->remap = findremap(newpsf, EncObj);
             set_object_from_ref(&newpsfobj, newpsfref);
             outer_savelog = current_savelog;
             current_savelog = NULL;
             define_object_in_dictionary(NewRowNameObj, newpsfobj,
                                         FontDirectory, (ENTITY *) 0);
             current_savelog = outer_savelog;
             if (equal_object(&NewRowNameObj, key)) {
	       decref(retref);
	       retref = newpsfref;
	       incref(retref);
	     }
           }
	    if (!is_ref_zero(retref)) {
		/*
		 * Calculate the remap vector for the X11 row font
		 * so that the /MatrixValues will appear correctly.
		 */
		psf = (PSFONT)(entity_addr(retref));
		(void) findremap(psf, EncObj);
	    }
	    /*
	     * We have now increffed the family once for every psfont
	     * that we created.  Now, decref the original reference.
	     */
	    decref(famref);
	    return retref;
	}
    }

    psfref = pnew(NO_POOL, psfont_type, 0);
    psf = (PSFONT)(entity_addr(psfref));
    psf->family = famref;
    psf->matrix[0][0] = 1;
    psf->matrix[1][1] = 1;
    psf->simplescale = 1;
    psf->revision = -1;
    psf->remap = findremap(psf, &NameObj);
    return psfref;
}

#define ix_fontdirectory	0


static enum error_type
fontdirectory_magic(ee, nothing, which, value)
    register struct execution_environment *ee;
    register void *nothing;
    register int which;
    register struct object *value;
{
    switch (which) {

    case GET_MAGIC(ix_fontdirectory):
	if (LoadingPostScriptFont) {
	    if (new_composite(cs_font_pool, value, dictionary_type,
			      INFINITE_DICT_SIZE, (char *) NULL) == NULL) {
		return VMerror_error_code;
	    }
	} else {
	    *value = FontDirectoryObj;
	}
	object_incref(value);
	break;

    case SET_MAGIC(ix_fontdirectory):
	if (!LoadingPostScriptFont) {
	    object_decref(&FontDirectoryObj);
	    FontDirectoryObj = *value;
	    object_incref(&FontDirectoryObj);
	}
	break;

    default:
        return unregistered_error_code;
    }

    return no_error_code;
}

void
initialize_fontdict()
{
    struct object o;
    struct corpus *corp;
    int error;
    int i;

    FID = new_name_from_str("FID");
    Encoding = new_name_from_str("Encoding");
    FontBBox = new_name_from_str("FontBBox");
    BuildChar = new_name_from_str("BuildChar");
    FontMatrix = new_name_from_str("FontMatrix");
    FontType = new_name_from_str("FontType");
    FontName = new_name_from_str("FontName");
    FontInfo = new_name_from_str("FontInfo");
    CharStrings = new_name_from_str("CharStrings");
    Private = new_name_from_str("Private");
    FMapType = new_name_from_str("FMapType");
    FDepVector = new_name_from_str("FDepVector");
    EscChar = new_name_from_str("EscChar");
    SubsVector = new_name_from_str("SubsVector");
    PaintType = new_name_from_str("PaintType");
    WMode = new_name_from_str("WMode");
    VerticalOffset = new_name_from_str("VerticalOffset");
    GlyphCount = new_name_from_str("GlyphCount");
    GlyphSlots = new_name_from_str("GlyphSlots");
    Metrics = new_name_from_str("Metrics");
    Metrics2 = new_name_from_str("Metrics2");
    CDevProc = new_name_from_str("CDevProc");
    space = new_name_from_str("space");
    notdef = new_name_from_str(".notdef");
    MatrixValues = new_name_from_str("MatrixValues");
    MatrixRows = new_name_from_str("MatrixRows");
    BBoxGlyph = new_name_from_str("BBoxGlyph");

    FontDirectory = (DICT *) new_composite(NO_POOL, &FontDirectoryObj,
        dictionary_type, INFINITE_DICT_SIZE, (char *) NULL);
    object_incref(&FontDirectoryObj);
    define_magic("FontDirectory", system_dictionary,
		 fontdirectory_magic, ix_fontdirectory); 

    EncodingDirectory = (DICT *) new_composite(NO_POOL, &o,
        dictionary_type, 500, (char *) NULL);
    define_object(system_dictionary, "EncodingDirectory", o);
    object_incref(&o);

    corp = new_composite(cs_font_pool, &o, array_type, 256, (char *)NULL);
    for (i = 0; i < 256; i++)
	corp->corpus.array.objects[i] = notdef;
    set_access(&o, readonly_access);
    define_object(EncodingDirectory, "NotDefEncoding", o);

    ExternalEncodingDirectory = (DICT *) new_composite(NO_POOL, &o,
        dictionary_type, 500, (char *) NULL);
    define_object(system_dictionary, "ExternalEncodingDirectory", o);
    object_incref(&o);

    new_composite(NO_POOL, &EmptyCharStrings, dictionary_type, 500,
		  (char *)NULL);
    set_access(&EmptyCharStrings, readonly_access);

    error = SetDefaultFontPath();	
    if (error != Success) {
	osi_server_message(MESSAGE_ERROR,
			   "Cannot load font names. error code = %d", error);
	osi_server_shutdown(SHUTDOWN_FATAL, "SetDefaultFontPath() failed",
			    "fontdict.c:initialize_fontdict()");
    }

    font_vm = pnew(cs_font_pool, vm_type, corpus_size(vm));
    corpus_of(font_vm)->corpus.vm.vm_pool = cs_font_pool;

    LoadingPostScriptFont = 0;
}
