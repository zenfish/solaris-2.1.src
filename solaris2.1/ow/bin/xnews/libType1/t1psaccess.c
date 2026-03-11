#ident "@(#)t1psaccess.c	1.4 92/01/27	LIBTYPE1 SMI"

/*
 *************************************************************
 *                                                           *
 *   Copyright (c) 1989, 1987 by Sun Microsystems, Inc.      *
 *                                                           *
 *   This program is protected by Federal Copyright Law.     *
 *   No part of this program may be reproduced, stored in    *
 *   a retrieval system, translated, transcribed, or         *
 *   transmitted, in any form or by any means manual,        *
 *   electric, electronic, electro-magnetic, mechanical,     *
 *   optical, or otherwise, without prior explicit written   *
 *   permission from Sun Microsystems, Inc.                  *
 *                                                           *
 *************************************************************
 */

#include <Core/core.h>
#include <palloc/memaccount.h>

#include <folio/cdefs.h>
#include <folio/gdefs.h>
#include <folio/frmath.h>

#include "t1font.h"

#include <NeWS/PostScript.h>

#include "t1psaccess.h"

extern DICT	*EncodingDirectory;
struct object	StandardEncoding;

extern unsigned		core_family;

extern struct object	PaintType;
extern struct object	CharStrings;
extern struct object	Private;
extern struct object	FontBBox;
extern struct object	Metrics;

struct object	BlueValues;
struct object	OtherBlues;
struct object	FamilyBlues;
struct object	FamilyOtherBlues;
struct object	BlueScale;
struct object	BlueShift;
struct object	BlueFuzz;
struct object	StdHW;
struct object	StdVW;
struct object	StemSnapH;
struct object	StemSnapV;
struct object	LanguageGroup;
struct object	LenIV;
struct object	ForceBold;
struct object	Subrs;

static void
initialize_Type1()
{
	struct object	*standardenc;
	static initialized = 0;

	if (initialized)
		return;

	initialized = 1;

	t1_PathInitialize();

	standardenc = FindObjectInDict(new_name_from_str("StandardEncoding"),
				       EncodingDirectory);
	if (standardenc) {
		StandardEncoding = *standardenc;
	} else {
		fprintf(stderr, "Type 1 inialization error:\n");
		fprintf(stderr, "\tCannot find StandardEncoding.\n");
		fprintf(stderr, "\tAccented characters may not display.\n");
		clear_object(&StandardEncoding);
	}

	BlueValues		= new_name_from_str("BlueValues");
	OtherBlues		= new_name_from_str("OtherBlues");
	FamilyBlues		= new_name_from_str("FamilyBlues");
	FamilyOtherBlues	= new_name_from_str("FamilyOtherBlues");
	BlueScale		= new_name_from_str("BlueScale");
	BlueShift		= new_name_from_str("BlueShift");
	BlueFuzz		= new_name_from_str("BlueFuzz");
	StdHW			= new_name_from_str("StdHW");
	StdVW			= new_name_from_str("StdVW");
	StemSnapH		= new_name_from_str("StemSnapH");
	StemSnapV		= new_name_from_str("StemSnapV");
	LanguageGroup		= new_name_from_str("LanguageGroup");
	LenIV			= new_name_from_str("LenIV");
	ForceBold		= new_name_from_str("ForceBold");
	Subrs			= new_name_from_str("Subrs");
}

struct object *
t1dictfind(keyobj, dictobj)
	struct object keyobj;
	struct object *dictobj;
{
	DICT	*dict;

	dict = dict_of(getref(dictobj));
	return FindObjectInDict(keyobj, dict);
}

struct object
t1arrayget(index, array)
	unsigned int	index;
	struct object	*array;
{
	struct object nullobj;

	if (!is_array_type(array->type)
			|| index >= array->value.subarray.length) {
		clear_object(&nullobj);
		return nullobj;
	}
	return corpus_of(getref(array))->corpus.array.objects
			[array->value.subarray.start + index];
}

unsigned char *
t1stringaccess(string, length)
	struct object	*string;
	unsigned int	*length;
{
	if (!is_string_type(string->type)) {
		*length = 0;
		return NULL;
	}
	*length = string->value.substring.length;
	return corpus_of(getref(string))->corpus.string.chars
			+ string->value.substring.start;
}

#define GETMETRIC(dest, obj)			\
    if ((obj)->type == integer_type)		\
	(dest) = (obj)->value.integer;		\
    else if ((obj)->type == real_type)		\
	(dest) = (obj)->value.real;

void
t1applyMetrics(name, dictobj, wvx, wvy, sbx, sby)
	struct object	*name;
	struct object	*dictobj;
	int32		*wvx;
	int32		*wvy;
	int32		*sbx;
	int32		*sby;
{
	DICT		*metricsdict;
	struct object	*metricsvalue;
	struct object	*obj;

	metricsdict = dict_of(getref(dictobj));
	metricsvalue = FindObjectInDict(*name, metricsdict);
	if (metricsvalue) {
		switch (metricsvalue->type) {
		CaseArrayType:
		    obj = corpus_of(getref(metricsvalue))->corpus.array.objects
			+ metricsvalue->value.subarray.start;
		    switch (metricsvalue->value.subarray.length) {
		    case 2:
			GETMETRIC(*sbx, obj + 0);
			GETMETRIC(*wvx, obj + 1);
			break;
		    case 4:
			GETMETRIC(*sbx, obj + 0);
			GETMETRIC(*sby, obj + 1);
			GETMETRIC(*wvx, obj + 2);
			GETMETRIC(*wvy, obj + 3);
			break;
		    }
		    break;
		case integer_type:
		    *wvx = metricsvalue->value.integer;
		    break;
		case real_type:
		    *wvx = metricsvalue->value.real;
		    break;
		}
	}
}

static enum error_type
t1loadboolparam(boolp, name, dict, defval)
	bool		*boolp;
	struct object	name;
	DICT		*dict;
	bool		defval;
{
	struct object	*value;

	value = FindObjectInDict(name, dict);
	if (value) {
		if (value->type != boolean_type)
			return typecheck_error_code;
		*boolp = value->value.boolean ? TRUE : FALSE;
	} else
		*boolp = defval;

	return no_error_code;
}

static enum error_type
t1loadintparam(intp, name, dict, defval)
	int32		*intp;
	struct object	name;
	DICT		*dict;
	int32		defval;
{
	struct object	*value;

	value = FindObjectInDict(name, dict);
	if (value) {
		switch (value->type) {
		case integer_type:
			*intp++ = value->value.integer;
			break;
		case real_type:
			*intp++ = value->value.real;
			break;
		default:
			return typecheck_error_code;
		}
	} else
		*intp = defval;

	return no_error_code;
}

static enum error_type
t1loadfloatparam(fltp, name, dict, defval)
	FLOAT		*fltp;
	struct object	name;
	DICT		*dict;
	FLOAT		defval;
{
	struct object	*value;

	value = FindObjectInDict(name, dict);
	if (value) {
		switch (value->type) {
		case integer_type:
			*fltp++ = value->value.integer;
			break;
		case real_type:
			*fltp++ = value->value.real;
			break;
		default:
			return typecheck_error_code;
		}
	} else
		*fltp = defval;

	return no_error_code;
}

static enum error_type
t1loadintarray(arrayp, name, dict, maxlength)
	int32		*arrayp;
	struct object	name;
	DICT		*dict;
	int32		maxlength;
{
	int32		length;
	int32		*intp;
	struct object	*value;
	struct object	*element;

	value = FindObjectInDict(name, dict);
	if (!value) {
		*arrayp = 0;
		return no_error_code;
	}

	if (!is_array_type(value->type))
		return typecheck_error_code;

	length = value->value.subarray.length;
	if (maxlength == 1) {
		if (length != 1)
			return rangecheck_error_code;
	} else if (length > maxlength - 1)
		return rangecheck_error_code;

	element = corpus_of(getref(value))->corpus.array.objects
			+ value->value.subarray.start;
	intp = arrayp;
	if (maxlength > 1)
		*intp++ = length;
	while (--length >= 0) {
		switch (element->type) {
		case integer_type:
			*intp = element->value.integer;
			break;
		case real_type:
			*intp = element->value.real;
			break;
		default:
			return typecheck_error_code;
		}
		element++;
		intp++;
	}

	return no_error_code;
}

static enum error_type
t1loadfloatarray(arrayp, name, dict, maxlength)
	FLOAT		*arrayp;
	struct object	name;
	DICT		*dict;
	int32		maxlength;
{
	int32		length;
	FLOAT		*fltp;
	struct object	*value;
	struct object	*element;

	value = FindObjectInDict(name, dict);
	if (!value) {
		*arrayp = 0;
		return no_error_code;
	}

	if (!is_array_type(value->type))
		return typecheck_error_code;

	length = value->value.subarray.length;
	if (maxlength == 1) {
		if (length != 1)
			return rangecheck_error_code;
	} else if (length > maxlength - 1)
		return rangecheck_error_code;

	element = corpus_of(getref(value))->corpus.array.objects
			+ value->value.subarray.start;
	fltp = arrayp;
	if (maxlength > 1)
		*fltp++ = length;
	while (--length >= 0) {
		switch (element->type) {
		case integer_type:
			*fltp = element->value.integer;
			break;
		case real_type:
			*fltp = element->value.real;
			break;
		default:
			return typecheck_error_code;
		}
		element++;
		fltp++;
	}

	return no_error_code;
}

enum error_type
t1createfont(fontdict, encoding, retfont)
	DICT		*fontdict;
	struct object	*encoding;
	t1_TYPFont	**retfont;
{
	t1_TYPFont	t1font, *fontp;
	struct object	*painttype;
	struct object	*charstrings;
	struct object	*private;
	DICT		*privatedict;
	struct object	*bluevalues;
	struct object	*subrs;
	struct object	*metrics;
	int32		tmpbbox[t1_BBOXSZ + 1];
	enum error_type	ret;

	initialize_Type1();

	painttype = FindObjectInDict(PaintType, fontdict);
	if (!painttype || painttype->type != integer_type)
		return invalidfont_error_code;
	t1font.painttype = painttype->value.integer;

	ret = t1loadintarray(&tmpbbox,
			     FontBBox, fontdict,
			     sizeof(tmpbbox) /
			     sizeof(tmpbbox[0]));
	if (ret != no_error_code)
		return ret;
	if (tmpbbox[0] != t1_BBOXSZ)
		return typecheck_error_code;
	xnewscopy(&t1font.fontbbox[0], &tmpbbox[1], sizeof(t1font.fontbbox));

	charstrings = FindObjectInDict(CharStrings, fontdict);
	if (!charstrings || charstrings->type != dictionary_type)
		return invalidfont_error_code;

	private = FindObjectInDict(Private, fontdict);
	if (!private || private->type != dictionary_type)
		return invalidfont_error_code;
	privatedict = dict_of(getref(private));

	bluevalues = FindObjectInDict(BlueValues, privatedict);
	if (!bluevalues)
		return invalidfont_error_code;
	ret = t1loadintarray(&t1font.bluevalues,
			     BlueValues, privatedict,
			     sizeof(t1font.bluevalues) /
			     sizeof(t1font.bluevalues[0]));
	if (ret != no_error_code)
		return ret;

	ret = t1loadintarray(&t1font.otherblues,
			     OtherBlues, privatedict,
			     sizeof(t1font.otherblues) /
			     sizeof(t1font.otherblues[0]));
	if (ret != no_error_code)
		return ret;

	ret = t1loadintarray(&t1font.familyblues,
			     FamilyBlues, privatedict,
			     sizeof(t1font.familyblues) /
			     sizeof(t1font.familyblues[0]));
	if (ret != no_error_code)
		return ret;

	ret = t1loadintarray(&t1font.familyotherblues,
			     FamilyOtherBlues, privatedict,
			     sizeof(t1font.familyotherblues) /
			     sizeof(t1font.familyotherblues[0]));
	if (ret != no_error_code)
		return ret;

	ret = t1loadfloatparam(&t1font.bluescale, BlueScale, privatedict, 0.0);
	if (ret != no_error_code)
		return ret;
	ret = t1loadintparam(&t1font.blueshift, BlueShift, privatedict, 7);
	if (ret != no_error_code)
		return ret;
	/*
	 * The Type 1 Font Format mentions that the default for BlueFuzz
	 * is 1, but 0 is used here.  I assume that is because Jacobo
	 * chose to ignore BlueFuzz in the default case.
	 */
	ret = t1loadintparam(&t1font.bluefuzz, BlueFuzz, privatedict, 0);
	if (ret != no_error_code)
		return ret;
	ret = t1loadfloatarray(&t1font.stdhw, StdHW, privatedict, 1);
	if (ret != no_error_code)
		return ret;
	ret = t1loadfloatarray(&t1font.stdvw, StdVW, privatedict, 1);
	if (ret != no_error_code)
		return ret;

	ret = t1loadfloatarray(&t1font.stemsnaph,
			       StemSnapH, privatedict,
			       sizeof(t1font.stemsnaph) /
			       sizeof(t1font.stemsnaph[0]));
	if (ret != no_error_code)
		return ret;

	ret = t1loadfloatarray(&t1font.stemsnapv,
			       StemSnapV, privatedict,
			       sizeof(t1font.stemsnapv) /
			       sizeof(t1font.stemsnapv[0]));
	if (ret != no_error_code)
		return ret;

	ret = t1loadintparam(&t1font.languagegroup,
			     LanguageGroup, privatedict, 0);
	if (ret != no_error_code)
		return ret;
	ret = t1loadintparam(&t1font.leniv,
			     LenIV, privatedict, 4);
	if (ret != no_error_code)
		return ret;
	ret = t1loadboolparam(&t1font.forcebold,
			      ForceBold, privatedict, FALSE);
	if (ret != no_error_code)
		return ret;

	subrs = FindObjectInDict(Subrs, privatedict);
	if (subrs) {
		if (!is_array_type(subrs->type))
			return invalidfont_error_code;

		t1font.subrs = *subrs;
		t1font.subrs2 = *subrs;
	} else {
		clear_object(&t1font.subrs);
		clear_object(&t1font.subrs2);
	}

	metrics = FindObjectInDict(Metrics, fontdict);
	if (metrics) {
		if (metrics->type != dictionary_type)
			return invalidfont_error_code;

		t1font.Metrics = *metrics;
	} else {
		clear_object(&t1font.Metrics);
	}

	t1font.encoding = *encoding;
	t1font.CharStrings = *charstrings;
	t1font.CharStrings2 = *charstrings;
	t1font.hiresdata = FALSE;

	*retfont = fontp = (t1_TYPFont *) malloc(sizeof *fontp);
	MA_adjust(core_family, cs_fontfamily_type, sizeof *fontp);
	if (!fontp)
		return VMerror_error_code;
	xnewscopy((char *) fontp, (char *) &t1font, sizeof *fontp);

	object_incref(&fontp->encoding);
	object_incref(&fontp->subrs);
	object_incref(&fontp->subrs2);
	object_incref(&fontp->CharStrings);
	object_incref(&fontp->CharStrings2);
	object_incref(&fontp->Metrics);

	return no_error_code;
}

void
t1destroyfont(t1font)
	t1_TYPFont	*t1font;
{
	object_decref(&t1font->encoding);
	object_decref(&t1font->subrs);
	object_decref(&t1font->subrs2);
	object_decref(&t1font->CharStrings);
	object_decref(&t1font->CharStrings2);
	object_decref(&t1font->Metrics);
	free(t1font);
	MA_adjust(core_family, cs_fontfamily_type, (0 - sizeof *t1font));
}
