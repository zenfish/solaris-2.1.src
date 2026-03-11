#pragma ident	"@(#)Converters.c	3.22	92/08/18 lib/libXol SMI"	/* olmisc:Converters.c 1.14	*/

/*
 *	Copyright (C) 1986,1991  Sun Microsystems, Inc
 *			All rights reserved.
 *		Notice of copyright on this source code
 *		product does not indicate publication.
 *
 * RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by
 * the U.S. Government is subject to restrictions as set forth
 * in subparagraph (c)(1)(ii) of the Rights in Technical Data
 * and Computer Software Clause at DFARS 252.227-7013 (Oct. 1988)
 * and FAR 52.227-19 (c) (June 1987).
 *
 *	Sun Microsystems, Inc., 2550 Garcia Avenue,
 *	Mountain View, California 94043.
 *
 */

/*	Copyright (c) 1990 UNIX System Laboratories, Inc.	*/
/*	Copyright (c) 1988 AT&T	*/
/*	  All Rights Reserved  	*/

/*	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF     	*/
/*	UNIX System Laboratories, Inc.                     	*/
/*	The copyright notice above does not evidence any   	*/
/*	actual or intended publication of such source code.	*/


#include <Xol/Converters.h>
#include <Xol/DynamicP.h>
#include <Xol/EventObj.h>
#include <Xol/OpenLookP.h>
#include <Xol/RootShellP.h>
#include <Xol/TextEdit.h>
#include <Xol/Util.h>

#include <X11/CoreP.h>
#include <X11/IntrinsicI.h>
#include <X11/Quarks.h>
#include <X11/StringDefs.h>
#include <X11/Xatom.h>

#define XK_LATIN1
#include <X11/keysymdef.h>

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>


/*
 * Macros:
 */

/*
 * Delimiters for words in a resource file.
 */
#define WORD_SEPS		" \t\n"		/* I18N */

/*
 * Things that help us ignore upper/lower case.
 */
#define	CASELESS_STREQU(A,B)	(caseless_strcmp((A), (B)) == 0)
#define LOWER_IT(X) \
	if ((X >= XK_A) && (X <= XK_Z))					\
		X += (XK_a - XK_A);					\
	else if ((X >= XK_Agrave) && (X <= XK_Odiaeresis))		\
		X += (XK_agrave - XK_Agrave);				\
	else if ((X >= XK_Ooblique) && (X <= XK_Thorn))			\
		X += (XK_oslash - XK_Ooblique)

/*
 * Local routines:
 */

static Boolean		CvtStringToDimension OL_ARGS((
	Display *		display,
	XrmValue *		args,
	Cardinal *		num_args,
	XrmValue *		from,
	XrmValue *		to,
	XtPointer *		converter_data
));
static Boolean		CvtStringToPosition OL_ARGS((
	Display *		display,
	XrmValue *		args,
	Cardinal *		num_args,
	XrmValue *		from,
	XrmValue *		to,
	XtPointer *		converter_data
));
static Boolean		CvtStringToGravity OL_ARGS((
	Display *		display,
	XrmValue *		args,
	Cardinal *		num_args,
	XrmValue *		from,
	XrmValue *		to,
	XtPointer *		converter_data
));
static Boolean		CvtStringToCardinal OL_ARGS((
	Display *		display,
	XrmValue *		args,
	Cardinal *		num_args,
	XrmValue *		from,
	XrmValue *		to,
	XtPointer *		converter_data
));
static Boolean		CvtStringToOlDefine OL_ARGS((
	Display *		display,
	XrmValue *		args,
	Cardinal *		num_args,
	XrmValue *		from,
	XrmValue *		to,
	XtPointer *		converter_data
));
static Boolean		CvtStringToModifiers OL_ARGS((
	Display *		display,
	XrmValue *		args,
	Cardinal *		num_args,
	XrmValue *		from,
	XrmValue *		to,
	XtPointer *		converter_data
));
static Boolean		CvtStringToFont OL_ARGS((
	Display *		display,
	XrmValue *		args,
	Cardinal *		num_args,
	XrmValue *		from,
	XrmValue *		to,
	XtPointer *		converter_data
));
static void		FreeFont OL_ARGS((
	XtAppContext		app,
	XrmValuePtr		to,
	XtPointer		closure,
	XrmValuePtr		args,
	Cardinal *		num_args
));
static Boolean		CvtStringToFontStruct OL_ARGS((
	Display *		display,
	XrmValue *		args,
	Cardinal *		num_args,
	XrmValue *		from,
	XrmValue *		to,
	XtPointer *		converter_data
));
static void		FreeFontStruct OL_ARGS((
	XtAppContext		app,
	XrmValuePtr		to,
	XtPointer		closure,
	XrmValuePtr		args,
	Cardinal *		num_args
));
static Boolean		IsScaledInteger OL_ARGS((
	String			val,
	int *			pint,
	Screen *		screen
));
static Boolean		IsInteger OL_ARGS((
	String			val,
	int *			pint
));
static Boolean		IsFont OL_ARGS((
	String			who,
	Screen *		screen,
	String			str,
	Font *			p_font,
	XtPointer *		p_converter_data
));
static String		MapFont OL_ARGS((
	Screen *		screen,
	String			str,
	Boolean			resFlag,
	Boolean			psFlag,
	Boolean                 boldFont
));
static Font		LoadFont OL_ARGS((
	Display *		display,
	String			name
));
static int		IgnoreBadName OL_ARGS((
	Display *		display,
	XErrorEvent *		event
));
static OlDefine		LookupOlDefine OL_ARGS((
	String			name,
	OlDefine	 	value,
	int			flag
));
static Boolean		FetchResource OL_ARGS((
	Display *		display,
	String			name,
	String			c_class,
	XrmRepresentation *	p_rep_type,
	XrmValue *		p_value
));
static int		caseless_strcmp OL_ARGS((
	register String		s1,
	register String		s2
));
static int		caseless_strncmp OL_ARGS((
	register String		s1,
	register String		s2,
	register int		n
));
static int		CompareISOLatin1 OL_ARGS((
	String			first,
	String			second,
	register int		count
));
static Boolean		CvtStringToPixel OL_ARGS((
	Display *		display,
	XrmValue *		args,
	Cardinal *		num_args,
	XrmValue *		from,
	XrmValue *		to,
	XtPointer *		closure_ret
));
static Boolean		CvtStringToOlEditMode OL_ARGS((
	Display *		display,
	XrmValue *		args,
	Cardinal *		num_args,
	XrmValue *		from,
	XrmValue *		to,
	XtPointer *		closure_ret
));
static void		FreePixel OL_ARGS((
	XtAppContext		app,
	XrmValuePtr		to,
	XtPointer		closure,
	XrmValuePtr		args,
	Cardinal *		num_args
));
static Boolean		CvtVisualToColormap OL_ARGS((
	Display *		display,
	XrmValue *		args,
	Cardinal *		num_args,
	XrmValue *		from,
	XrmValue *		to,
	XtPointer *		closure_ret
));

/*
 * Local data:
 */

typedef struct Fraction {
	long			numerator;
	long			denominator;
}			Fraction;

#define DECPOINT	'.'		/* I18N */
#define DIGIT(x)	(long)((x)-'0')	/* I18N */
#define PLUS		'+'		/* I18N */
#define MINUS		'-'		/* I18N */

#define IsZeroFraction(F) ((F).numerator == 0)
#define IsNegativeFraction(F) ((F).numerator < 0)

static Fraction		NewFraction OL_ARGS(( int , int ));
static Fraction		StrToFraction OL_ARGS(( String , String * ));
static Fraction		MulFractions OL_ARGS(( Fraction , Fraction ));
static int		FractionToInt OL_ARGS(( Fraction ));

typedef struct Units {
	/*
	 * Multiply a number with this modifier (e.g. "1 inch")...
	 */
	const char *		modifier;
	/*
	 * ...by this factor, to get the equivalent number of millimeters.
	 * [The special factor 0 means units are in pixels.]
	 */
	Fraction		factor;
	/*
	 * If this flag is set, the modifier sets the orientation.
	 */
	OlDefine		axis;
}			Units;

static Units			units[] = {
	{ "i",            254,10,    0 },	/* 25.4 */
	{ "in",           254,10,    0 },	/* 25.4 */
	{ "inch",         254,10,    0 },	/* 25.4 */
	{ "inches",       254,10,    0 },	/* 25.4 */
	{ "m",           1000,1,     0 },
	{ "meter",       1000,1,     0 },
	{ "meters",      1000,1,     0 },
	{ "c",             10,1,     0 },
	{ "cent",          10,1,     0 },
	{ "centimeter",    10,1,     0 },
	{ "centimeters",   10,1,     0 },
	{ "mm",             1,1,     0 },
	{ "millimeter",     1,1,     0 },
	{ "millimeters",    1,1,     0 },
	{ "p",           2540,7227,  0 },	/* 25.4 / 72.27 */
	{ "pt",          2540,7227,  0 },	/* 25.4 / 72.27 */
	{ "point",       2540,7227,  0 },	/* 25.4 / 72.27 */
	{ "points",      2540,7227,  0 },
	{ "pixel",          0,0,     0 },
	{ "pixels",         0,0,     0 },
	{ "hor",            0,0,     OL_HORIZONTAL },
	{ "horz",           0,0,     OL_HORIZONTAL },
	{ "horizontal",     0,0,     OL_HORIZONTAL },
	{ "ver",            0,0,     OL_VERTICAL },
	{ "vert",           0,0,     OL_VERTICAL },
	{ "vertical",       0,0,     OL_VERTICAL },
	{ 0 }
};

typedef struct NameValue {
	String			name;
	int			value;
}			NameValue;

NameValue		gravities[] = {
	{ "forget",      ForgetGravity        },
	{ "northwest",   NorthWestGravity     },
	{ "north",       NorthGravity         },
	{ "northeast",   NorthEastGravity     },
	{ "west",        WestGravity          },
	{ "center",      CenterGravity        },
	{ "east",        EastGravity          },
	{ "southwest",   SouthWestGravity     },
	{ "south",       SouthGravity         },
	{ "southeast",   SouthEastGravity     },
	{ "static",      StaticGravity        },
	{ "unmap",       UnmapGravity         },
	{ "eastwest",    Ol_EastWestGravity   },
	{ "northsouth",  Ol_NorthSouthGravity },
	{ "all",         Ol_AllGravity        },
	{ 0 }
};

static int (*PrevErrorHandler) OL_ARGS(( Display * , XErrorEvent * ));

static Boolean		GotBadName;

/*
 * OlDefine hash table:
 */

#define ADD_TO_TABLE	1
#define LOOKUP_VALUE	2

#define HASH_SIZE	127			/* value 2^n - 1	*/
#define	TABLE_SIZE	(HASH_SIZE+1)
#define HASH_QUARK(q)	((int) ((q) & (XrmQuark) HASH_SIZE))

typedef struct OlDefineNode {
	XrmQuark		quark;
	OlDefine		value;
}			OlDefineNode;

typedef struct Bucket {
	OlDefineNode *		array;
	Cardinal		elements;
}			Bucket;

static Bucket		define_table[TABLE_SIZE];

#if	defined(XtSpecificationRelease) && XtSpecificationRelease >= 5 
#define	XtQString	_XtQString
#endif

/**
 ** OlRegisterConverters()
 **/

void
OlRegisterConverters OL_NO_ARGS()
{
	/*
	 * Look in Xt/Converters.c.
	 */
	extern OLconst XtConvertArgRec	screenConvertArg[];
	extern OLconst XtConvertArgRec	colorConvertArgs[];

	static Boolean		registered	= False;


	if (!registered) {
		XtSetTypeConverter (
			XtRString,
			XtRDimension,
			CvtStringToDimension,
			screenConvertArg,
			1,
			XtCacheByDisplay,
			(XtDestructor)0
		);
		XtSetTypeConverter (
			XtRString,
			XtRPosition,
			CvtStringToPosition,
			screenConvertArg,
			1,
			XtCacheByDisplay,
			(XtDestructor)0
		);
		XtSetTypeConverter (
			XtRString,
			XtRGravity,
			CvtStringToGravity,
			(XtConvertArgList)0,
			0,
			XtCacheAll,
			(XtDestructor)0
		);
		XtSetTypeConverter (
			XtRString,
			XtRCardinal,
			CvtStringToCardinal,
			(XtConvertArgList)0,
			0,
			XtCacheAll,
			(XtDestructor)0
		);
		XtSetTypeConverter (
			XtRString,
			XtROlDefine,
			CvtStringToOlDefine,
			(XtConvertArgList)0,
			0,
			XtCacheAll,
			(XtDestructor)0
		);
		XtSetTypeConverter (
			XtRString,
			XtRModifiers,
			CvtStringToModifiers,
			(XtConvertArgList)0,
			0,
			XtCacheNone,
			(XtDestructor)0
		);
		XtSetTypeConverter (
			XtRString,
			XtRFont,
			CvtStringToFont,
			screenConvertArg,
			1,
			XtCacheByDisplay,
			FreeFont
		);
		XtSetTypeConverter (
			XtRString,
			XtRFontStruct,
			CvtStringToFontStruct,
			screenConvertArg,
			1,
			XtCacheByDisplay,
			FreeFontStruct
		);
		XtSetTypeConverter (
			XtRString,
			XtRPixel,
			CvtStringToPixel,
			colorConvertArgs,
			2,
			XtCacheByDisplay,
			FreePixel
		);
		XtSetTypeConverter (
			XtRVisual,
			XtRColormap,
			CvtVisualToColormap,
			screenConvertArg,
			1,
			XtCacheByDisplay,
			(XtDestructor)0
		);
		XtSetTypeConverter(XtRString, 
				XtROlEditMode, 
				CvtStringToOlEditMode,
               			(XtConvertArgList)NULL, 
				(Cardinal)0, 
				XtCacheNone, 
				(XtDestructor)NULL);

		OlRegisterColorTupleListConverter ();

		registered = True;
	}
	return;
} /* OlRegisterConverters() */

/**
 ** _OlAddOlDefineType()
 ** _OlRegisterOlDefineType() - Obsolete
 **/

void
_OlAddOlDefineType OLARGLIST(( name, value ))
	OLARG (String,		name)
	OLGRA (OlDefine,	value)
{
	(void)LookupOlDefine (name, value, ADD_TO_TABLE);
	return;
} /* _OlAddOlDefineType() */

void
_OlRegisterOlDefineType OLARGLIST(( app_context, name, value ))
	OLARG (XtAppContext,	app_context)	/* App. Context or NULL	*/
	OLARG (String,		name)		/* OlDefine's name	*/
	OLGRA (OlDefine,	value)		/* OlDefine's value	*/
{
	(void)LookupOlDefine (name, value, ADD_TO_TABLE);
} /* END OF _OlRegisterOlDefineType() */

/**
 ** _OlCvtStringToGravity() - Obsolete
 **/

void
_OlCvtStringToGravity OLARGLIST(( args, num_args, from, to ))
	OLARG (XrmValue *,	args)
	OLARG (Cardinal *,	num_args)
	OLARG (XrmValue *,	from)
	OLGRA (XrmValue *,	to)
{

	CvtStringToGravity (
		toplevelDisplay,
		args,
		num_args,
		from,
		to,
		(XtPointer *)0
	);
	return;
} /* _OlCvtStringToGravity() */

/**
 ** _OlCvtStringToOlDefine() - Obsolete
 **/

void
_OlCvtStringToOlDefine OLARGLIST(( args, num_args, from, to ))
	OLARG (XrmValue *,	args)
	OLARG (Cardinal *,	num_args)
	OLARG (XrmValue *,	from)
	OLGRA (XrmValue *,	to)
{
	extern Display *	toplevelDisplay;

	CvtStringToOlDefine (
		toplevelDisplay,
		args,
		num_args,
		from,
		to,
		(XtPointer *)0
	);
	return;
} /* _OlCvtStringToOlDefine() */

/**
 ** CvtStringToDimension()
 **/

/*ARGSUSED5*/
static Boolean
CvtStringToDimension OLARGLIST(( display, args, num_args, from, to, converter_data ))
	OLARG (Display *,	display)
	OLARG (XrmValue *,	args)
	OLARG (Cardinal *,	num_args)
	OLARG (XrmValue *,	from)
	OLARG (XrmValue *,	to)
	OLGRA (XtPointer *,	converter_data)
{
	DeclareConversionClass(display, "stringToDimension", (String)0);

	int			i;

	Screen *		screen;


	if (*num_args != 1)
		ConversionError (
			"wrongParameters",
			"String to Dimension conversion needs Screen* argument",
			(String *)0,
			(Cardinal *)0
		);
		/*NOTREACHED*/

	screen = *((Screen **)(args[0].addr));

	/*
	 * MORE: This will fail with huge input numbers.
	 */
	if (!IsScaledInteger((String)from->addr, &i, screen) || i < 0) {
		static String		_args[2]  = { 0 , 0 };
		Cardinal		_num_args = 1;

		_args[0] = (String)from->addr;
		ConversionWarning (
			"illegalString",
			"String to Dimension given illegal string: %s",
			_args,
			&_num_args
		);
		return (False);
	}

	ConversionDone (Dimension, (Dimension)i);
} /* CvtStringToDimension */

/**
 ** CvtStringToPosition()
 **/

/*ARGSUSED5*/
static Boolean
CvtStringToPosition OLARGLIST(( display, args, num_args, from, to, converter_data ))
	OLARG (Display *,	display)
	OLARG (XrmValue *,	args)
	OLARG (Cardinal *,	num_args)
	OLARG (XrmValue *,	from)
	OLARG (XrmValue *,	to)
	OLGRA (XtPointer *,	converter_data)
{
	DeclareConversionClass(display, "stringToPosition", (String)0);

	int			i;

	Screen *		screen;


	if (*num_args != 1)
		ConversionError (
			"wrongParameters",
			"String to Position conversion needs Screen* argument",
			(String *)0,
			(Cardinal *)0
		);
		/*NOTREACHED*/

	screen = *((Screen **)(args[0].addr));

	if (!IsScaledInteger((String)from->addr, &i, screen)) {
		static String		_args[2]  = { 0 , 0 };
		Cardinal		_num_args = 1;

		_args[0] = (String)from->addr;
		ConversionWarning (
			"illegalString",
			"String to Position given illegal string: %s",
			_args,
			&_num_args
		);
		return (False);
	}

	ConversionDone (Position, (Position)i);
} /* CvtStringToPosition */

/**
 ** CvtStringToGravity()
 **/

/*ARGSUSED5*/
static Boolean
CvtStringToGravity OLARGLIST(( display, args, num_args, from, to, converter_data ))
	OLARG (Display *,	display)
	OLARG (XrmValue *,	args)
	OLARG (Cardinal *,	num_args)
	OLARG (XrmValue *,	from)
	OLARG (XrmValue *,	to)
	OLGRA (XtPointer *,	converter_data)
{
	DeclareConversionClass(display, "stringToGravity", (String)0);

	int			i;

	NameValue *		p;


	/*
	 * This converter used to convert the list of gravities to
	 * quarks, then compare quarks instead of strings. Now that
	 * we use the XtCacheAll feature, quarkification becomes less
	 * important, as we will come here only once per gravity value
	 * (at most!)
	 */

	if (*num_args != 0)
		ConversionError (
			"wrongParameters",
			"String to Gravity conversion needs no arguments",
			(String *)0,
			(Cardinal *)0
		);
		/*NOTREACHED*/

	for (p = gravities; p->name; p++)
		if (CASELESS_STREQU((String)from->addr, p->name))
			break;

	if (!p->name) {
		static String		_args[2]  = { 0 , 0 };
		Cardinal		_num_args = 1;

		_args[0] = (String)from->addr;
		ConversionWarning (
			"illegalString",
			"String to Gravity given illegal string: %s",
			_args,
			&_num_args
		);
		return (False);
	}

	ConversionDone (int, p->value);
} /* CvtStringToGravity() */

/**
 ** CvtStringToCardinal()
 **/

/*ARGSUSED5*/
static Boolean
CvtStringToCardinal OLARGLIST(( display, args, num_args, from, to, converter_data ))
	OLARG (Display *,	display)
	OLARG (XrmValue *,	args)
	OLARG (Cardinal *,	num_args)
	OLARG (XrmValue *,	from)
	OLARG (XrmValue *,	to)
	OLGRA (XtPointer *,	converter_data)
{
	DeclareConversionClass(display, "stringToCardinal", (String)0);

	int			i;


	if (*num_args != 0)
		ConversionError (
			"wrongParameters",
			"String to Cardinal conversion needs no arguments",
			(String *)0,
			(Cardinal *)0
		);
		/*NOTREACHED*/

	/*
	 * MORE: This will fail with huge input numbers.
	 */
	if (!IsInteger((String)from->addr, &i) || i < 0) {
		static String		_args[2]  = { 0 , 0 };
		Cardinal		_num_args = 1;

		_args[0] = (String)from->addr;
		ConversionWarning (
			"illegalString",
			"String to Cardinal given illegal string: %s",
			_args,
			&_num_args
		);
		return (False);
	}

	ConversionDone (Cardinal, (Cardinal)i);
} /* CvtStringToCardinal() */

/**
 ** CvtStringToOlDefine()
 **/

/*ARGSUSED5*/
static Boolean
CvtStringToOlDefine OLARGLIST(( display, args, num_args, from, to, converter_data ))
	OLARG (Display *,	display)
	OLARG (XrmValue *,	args)
	OLARG (Cardinal *,	num_args)
	OLARG (XrmValue *,	from)
	OLARG (XrmValue *,	to)
	OLGRA (XtPointer *,	converter_data)
{
	DeclareConversionClass(display, "stringToOlDefine", (String)0);

	OlDefine		value;


	if (*num_args != 0)
		ConversionError (
			"wrongParameters",
			"String to OlDefine conversion needs no arguments",
			(String *)0,
			(Cardinal *)0
		);
		/*NOTREACHED*/


	value = LookupOlDefine((String)from->addr, (OlDefine)0, LOOKUP_VALUE);
	if (!value) {
		static String		_args[2]  = { 0 , 0 };
		Cardinal		_num_args = 1;

		_args[0] = (String)from->addr;
		ConversionWarning (
			"illegalString",
			"String to OlDefine given illegal string: %s",
			_args,
			&_num_args
		);
		return (False);
	}

	ConversionDone (OlDefine, value);
} /* CvtStringToOlDefine() */

/**
 ** CvtStringToModifiers()
 **/

static Boolean
#if	OlNeedFunctionPrototypes
CvtStringToModifiers (
	Display *		display,
	XrmValue *		args,
	Cardinal *		num_args,
	XrmValue *		from,
	XrmValue *		to,
	XtPointer *		converter_data
)
#else
CvtStringToModifiers (display, args, num_args, from, to, converter_data)
	Display *		display;
	XrmValue *		args;
	Cardinal *		num_args;
	XrmValue *		from;
	XrmValue *		to;
	XtPointer *		converter_data;
#endif
{
	DeclareConversionClass(display, "stringToModifiers", (String)0);

	static char		dummy_detail[]	= { LBRA , 'a', RBRA, 0 };
	static char		prefixed_key_buf[20];

	Modifiers		modifiers	= 0;


	if (*num_args)
		ConversionError (
			"wrongParameters",
			"String to Modifiers conversion needs no args",
			(String *)0,
			(Cardinal *)0
		);
		/*NOTREACHED*/

	if (from->addr) {
		XrmValue		_from;
		XrmValue		_to;

		String			prefixed_key;

		Cardinal		len;

		Boolean			success;

		OlKeyDef *		kd;


		len = Strlen((String)from->addr) + XtNumber(dummy_detail);
		if (len > XtNumber(prefixed_key_buf))
			prefixed_key = XtMalloc(len);
		else
			prefixed_key = prefixed_key_buf;

		strcpy (prefixed_key, (String)from->addr);
		strcat (prefixed_key, dummy_detail);

		_from.addr = (XtPointer)prefixed_key;
		_from.size = len;
		_to.addr   = 0;
		success = XtCallConverter(
			display,
			_OlStringToOlKeyDef,
			(ArgList)0,
			(Cardinal)0,
			&_from,
			&_to,
			(XtCacheRef)0
		);

		if (prefixed_key != prefixed_key_buf)
			XtFree (prefixed_key);

		if (!success)
			return (False);

		kd = (OlKeyDef *)_to.addr;
		if (kd->used != 1) {
			static String		_args[2]  = { 0 , 0 };
			Cardinal		_num_args = 1;

			_args[0] = (String)from->addr;
			ConversionWarning (
				"illegalSyntax",
				"String to Modifiers found multiple keys: %s",
				_args,
				&_num_args
			);
			return (False);
		}

		modifiers = kd->modifier[0];

	} else {
		ConversionWarning (
			"nullString",
			"String to Modifiers given null string",
			(String *)0,
			(Cardinal *)0
		);
		return (False);
	}

	ConversionDone (Modifiers, modifiers);
} /* CvtStringToModifiers */

/**
 ** CvtStringToFont()
 ** FreeFont()
 **/

static Boolean
CvtStringToFont OLARGLIST(( display, args, num_args, from, to, converter_data ))
	OLARG (Display *,	display)
	OLARG (XrmValue *,	args)
	OLARG (Cardinal *,	num_args)
	OLARG (XrmValue *,	from)
	OLARG (XrmValue *,	to)
	OLGRA (XtPointer *,	converter_data)
{
	DeclareConversionClass (display, "stringToFont", (String)0);

	Font			f;

	Screen *		screen;


	if (*num_args != 1)
		ConversionError (
			"wrongParameters",
			"String to Font conversion needs Screen* argument",
			(String *)0,
			(Cardinal *)0
		);
		/*NOTREACHED*/

	screen = *((Screen **)(args[0].addr));

	if (!IsFont("Font", screen, (String)from->addr, &f, converter_data))
		ConversionError (
			"noFont",
			"Unable to load any usable ISO 8859-1 font",
			(String *)0,
			(Cardinal *)0
		);

	ConversionDone (Font, f);
} /* CvtStringToFont */

static void
FreeFont OLARGLIST(( app, to, closure, args, num_args ))
	OLARG (XtAppContext,	app)
	OLARG (XrmValuePtr,	to)
	OLARG (XtPointer,	closure)
	OLARG (XrmValuePtr,	args)
	OLGRA (Cardinal *,	num_args)
{
	DeclareDestructionClass (app, "freeFont", (String)0);

	Screen *		screen;

#define free_the_font	(Boolean)closure


	if (*num_args != 1)
		DestructionError (
			"wrongParameters",
			"Free Font needs Screen* argument",
			(String *)0,
			(Cardinal *)0
		);
		/*NOTREACHED*/

	screen = *((Screen **)(args[0].addr));

	if (free_the_font)
		XUnloadFont (DisplayOfScreen(screen), *(Font*)to->addr);

#undef free_the_font
	return;
} /* FreeFont */

/**
 ** CvtStringToFontStruct()
 ** FreeFontStruct()
 **/

static Boolean
#if	OlNeedFunctionPrototypes
CvtStringToFontStruct (
	Display *		display,
	XrmValue *		args,
	Cardinal *		num_args,
	XrmValue *		from,
	XrmValue *		to,
	XtPointer *		converter_data
)
#else
CvtStringToFontStruct (display, args, num_args, from, to, converter_data)
	Display *		display;
	XrmValue *		args;
	Cardinal *		num_args;
	XrmValue *		from;
	XrmValue *		to;
	XtPointer *		converter_data;
#endif
{
	DeclareConversionClass (display, "stringToFontStruct", (String)0);

	XFontStruct *		fs;

	Font			f;

	Screen *		screen;


	if (*num_args != 1)
		ConversionError (
			"wrongParameters",
			"String to FontStruct conversion needs Screen* argument",
			(String *)0,
			(Cardinal *)0
		);
		/*NOTREACHED*/

	screen = *((Screen **)(args[0].addr));

	if (!IsFont("FontStruct", screen, (String)from->addr, &f, converter_data))
		ConversionError (
			"noFont",
			"Unable to load any usable ISO 8859-1 font",
			(String *)0,
			(Cardinal *)0
		);

	/*
	 * Slight problem here: If the font ID returned is ``static''
	 * (as marked by the "converter_data"), then the following
	 * will never be freed. The problem is that Xlib doesn't
	 * provide a way to back out of the String -> Font -> FontStruct
	 * steps without trashing the Font as well as the FontStruct.
	 * But currently this will happen only once (Font can be static
	 * only for Xt default font), so not a big deal.
	 */
	if (!(fs = XQueryFont(display, f)))
		ConversionError (
			"badQueryFont",
			"XQueryFont failed on good font ID",
			(String *)0,
			(Cardinal *)0
		);

	ConversionDone (XFontStruct *, fs);
} /* CvtStringToFontStruct */

static void
FreeFontStruct OLARGLIST(( app, to, closure, args, num_args ))
	OLARG (XtAppContext,	app)
	OLARG (XrmValuePtr,	to)
	OLARG (XtPointer,	closure)
	OLARG (XrmValuePtr,	args)
	OLGRA (Cardinal *,	num_args)
{
	DeclareDestructionClass(app, "freeFontStruct", (String)0);

	Screen *		screen;

#define free_the_font	(Boolean)closure


	if (*num_args != 1)
		DestructionError (
			"wrongParameters",
			"Free FontStruct needs Screen* argument",
			(String *)0,
			(Cardinal *)0
		);
		/*NOTREACHED*/

	screen = *((Screen **)(args[0].addr));

	if (free_the_font)
		XFreeFont (DisplayOfScreen(screen), *(XFontStruct**)to->addr);

#undef free_the_font
	return;
} /* FreeFontStruct */

/**
 ** IsScaledInteger()
 **/

static Boolean
IsScaledInteger OLARGLIST(( val, pint, screen ))
	OLARG (String,		val)
	OLARG (int *,		pint)
	OLGRA (Screen *,	screen)
{
	Boolean			ret;

	OlDefine		axis	= OL_HORIZONTAL;

	String			pri_val	= Strdup(val);
	String			rest	= 0;
	String			word;

	Fraction		d;

	Units			*pu;


	d = StrToFraction(pri_val, &rest);
	if (rest && *rest) {

		rest += strspn(rest, WORD_SEPS);
		while ((word = strtok(rest, WORD_SEPS))) {

			for (pu = units; pu->modifier; pu++)
				if (CASELESS_STREQU(pu->modifier, word))
					break;
			if (!pu->modifier) {
				ret = FALSE;
				goto Return;
			}

			if (pu->axis)
				axis = pu->axis;
			else if (IsZeroFraction(pu->factor))
				goto Pixels;
			else
				d = MulFractions(d, pu->factor);
			rest = 0;

		}
		if (IsZeroFraction(d))
			*pint = 0;
		else {
			Fraction		mmtopixel;

			mmtopixel =
				(axis == OL_HORIZONTAL?
					NewFraction(
						WidthOfScreen(screen),
						WidthMMOfScreen(screen)
					)
				      : NewFraction(
						HeightOfScreen(screen),
						HeightMMOfScreen(screen)
					)
				);

			*pint = FractionToInt(MulFractions(d, mmtopixel));

			/*
			 * The value wasn't zero before the conversion
			 * to pixels, so don't let it be zero now. This
			 * ensures that all non-zero dimensions/positions
			 * are visible on the screen.
			 */
			if (*pint == 0)
				if (IsNegativeFraction(d))
					*pint = -1;
				else
					*pint = 1;
		}
		ret = TRUE;
	} else {
Pixels:		*pint = FractionToInt(d);
		ret = TRUE;
	}

Return:
	XtFree (pri_val);
	return (ret);
} /* IsScaledInteger() */

/**
 ** IsInteger()
 **/

static Boolean
IsInteger OLARGLIST(( val, pint ))
	OLARG (String,		val)
	OLGRA (int *,		pint)
{
	String			rest	= 0;


	*pint = strtol(val, &rest, 0);
	return (!(rest && *rest));
} /* IsInteger() */

/**
 ** IsFont()
 **/

static Boolean
#if	OlNeedFunctionPrototypes
IsFont (
	String			who,
	Screen *		screen,
	String			str,
	Font *			p_font,
	XtPointer *		p_converter_data
)
#else
IsFont (who, screen, str, p_font, p_converter_data)
	String			who;
	Screen *		screen;
	String			str;
	Font *			p_font;
	XtPointer *		p_converter_data;
#endif
{
	XrmRepresentation	type;
	XrmValue		value;

	Display *		display = DisplayOfScreen(screen);
	String			try;
	String                  defaultFont;

#define p_free_the_font (Boolean *)p_converter_data


	/*
	 * Assume we'll allocate the font.
	 */
	*p_free_the_font = True;

	/*
	 * If we were given a non-null font name other than
	 * the Xt default font OR the OL default bold font, try fetching it.
	 */
	if (str && *str && !CASELESS_STREQU(str, XtDefaultFont)
			&& !CASELESS_STREQU(str, (String)OlDefaultBoldFont)) {
		if (*p_font = LoadFont(display, str))
			return (True);
		XtDisplayStringConversionWarning (display, str, who);
	}

	/*
	 * Either we were asked to fetch the Xt default font or
	 * the font requested isn't known by the X server. Try
	 * the Xt default font.
	 */
	if (FetchResource(display, "xtDefaultFont", "XtDefaultFont", &type, &value)) {
		if (type == XtQString) {
			*p_font = LoadFont(display, (char *)value.addr);
			if (*p_font)
				return (True);
			else {
				XtDisplayStringConversionWarning (
					display,
					(String)value.addr,
					"Font"
				);
			}

#if	defined(XtSpecificationRelease) && XtSpecificationRelease >= 5
		} else if (type == XrmPermStringToQuark(XtRFont)) {
#else
		} else if (type == XtQFont) {
#endif
			*p_font = *(Font*)value.addr;
			*p_free_the_font = False;
			return (True);

#if	defined(XtSpecificationRelease) && XtSpecificationRelease >= 5
		} else if (type == XrmPermStringToQuark(XtRFontStruct)) {
#else
		} else if (type == XtQFontStruct) {
#endif
			*p_font = ((XFontStruct*)value.addr)->fid;
			*p_free_the_font = False;
			return (True);
		}
	}
	
	/*
	 * If a font wasn't specified and the Xt Default Font
	 * resource hasn't been set, use the Olit Default Font.
	 *
	 * The Olit default font has been "resource-ified" thru the
	 * application resource "XtNolDefaultFont". It is important
	 * that this resource be specified in XLFD format - for all
	 * the following processing to occur correctly. The default
	 * for this is a scalable 75x75 font - might want to change it
	 * if the hand tuned fonts are changed to the more appropriate
	 * 83x83. 
	 * If the resolution fields are "*" or "?" , we assume that the
	 * user wants resolution-independent fonts; we provide it based
	 * on the screen's H/V resolutions.  Else we retain the
	 * specified values. The Bold font is obtained by replacing the
	 * WEIGHT_NAME field with "Bold".
	 * We try to load the processed XLFD name . If this fails, we
	 * assume that the server does'nt support scalable fonts.
	 *
	 */
	defaultFont = _OlGetOlDefaultFont(screen);
	if (CASELESS_STREQU(str, (String)OlDefaultBoldFont)) {
		try = MapFont(screen, defaultFont, True, True, True);
		if ((*p_font = LoadFont(display, try)))
			return (True);

		try = MapFont(screen, defaultFont, False, True, True);
		if ((*p_font = LoadFont(display, try)))
			return (True);
	}
	try = MapFont(screen, defaultFont, True, True, False);
	if ((*p_font = LoadFont(display, try)))
		return (True);

	try = MapFont(screen, defaultFont, False, True, False);
	if ((*p_font = LoadFont(display, try)))
		return (True);

	/*
	 * Last resort is to find any reasonable font.
	 */
	*p_font = LoadFont(display, "-*-*-*-R-*-*-*-120-*-*-*-*-ISO8859-1");
	if (*p_font)
		return (True);

	return (False);

#undef p_free_the_font
#undef display
} /* IsFont */

/**
 ** MapFont()
 **/

static String
MapFont OLARGLIST(( screen, str, resFlag, psFlag, boldFlag))
	OLARG (Screen *,	screen)
	OLARG (String,		str)
	OLARG (Boolean,		resFlag)
	OLARG (Boolean,		psFlag)
	OLGRA (Boolean,         boldFlag) 
{

#define XLFD_WEIGHT_NAME         3
#define XLFD_PIXEL_SIZE		 7
#define XLFD_POINT_SIZE		 8
#define XLFD_RESOLUTION_X	 9
#define XLFD_RESOLUTION_Y	10
#define _XLFD_MAX_ELEMENT	14
#define _XLFD_MAX_LENGTH	(Cardinal)255
#define XFNDelim		'-'
#define ASTERISK		'*'
#define QUESTION_MARK		'?'

	Dimension		H;
	Dimension		V;

	String			xlfd_parts[_XLFD_MAX_ELEMENT + 1];

	register Cardinal	i;
	static char		copy[_XLFD_MAX_LENGTH + 1];
	register String		p	= copy;
	register Cardinal	n	= _XLFD_MAX_ELEMENT + 1;
	register Cardinal	bytes;


	/*
	 * All legal XLFD names are limited in length.
	 */
	if (Strlen(str) > _XLFD_MAX_LENGTH)
		return (str);

	/*
	 * Parse the string into it's XLFD components.
	 * Note: No null terminators, please, as we don't own the
	 * string buffer.
	 */
	{
		register String		p;
		register String		part;
		register Cardinal	n	= _XLFD_MAX_ELEMENT + 1;

		p = str-1;	/* -1 because of ++ inside loop */
		i = 0;
		do {
			part = ++p;
			p = strchr(p, XFNDelim);
			xlfd_parts[i] = part;
		} while (++i < n && p);

		/*
		 * All legal XLFD names have a fixed number of components.
		 */
		if (i != _XLFD_MAX_ELEMENT + 1)
			return (str);
	}

	/*
	 * If the resolution flag is set and
	 * the resolution information is present,
	 * assume the client or user doesn't want us to
	 * convert the name.
	 */
	if (resFlag) {
		switch (*(xlfd_parts[XLFD_RESOLUTION_X])) {
		case XFNDelim:
		case ASTERISK:
		case QUESTION_MARK:
			break;
		default:
			resFlag = False;
			break;
		}
		switch (*(xlfd_parts[XLFD_RESOLUTION_Y])) {
		case XFNDelim:
		case ASTERISK:
		case QUESTION_MARK:
			break;
		default:
			resFlag = False;
			break;
		}
	}

	/*
	 * If the point size flag is set and
	 * the point size information is present,
	 * assume the client or user doesn't want us to
	 * convert the name.
	 */
	if (psFlag) {
		switch (*(xlfd_parts[XLFD_POINT_SIZE])) {
		case XFNDelim:
		case ASTERISK:
		case QUESTION_MARK:
			break;
		default:
			psFlag = False;
			break;
		}
		switch (*(xlfd_parts[XLFD_PIXEL_SIZE])) {
		case XFNDelim:
		case ASTERISK:
		case QUESTION_MARK:
			break;
		default:
			psFlag = False;
			break;
		}
	}

	/*
	 * Calculate the screen resolution from the Screen structure.
	 */
#define DPI(DOTS,MM)	(Cardinal)( ((DOTS) * 254) / ((MM) * 10) )
	H = DPI(WidthOfScreen(screen), WidthMMOfScreen(screen));
	V = DPI(HeightOfScreen(screen), HeightMMOfScreen(screen));

	/*
	 * Copy the font name replacing the point size and 
	 * resolution fields with the optimum values.
	 *
	 * Skip the font name registry, we assume it's null.
	 */
	*p++ = XFNDelim;
	for (i = 1; i < n; i++) {
		if (psFlag && (i == XLFD_POINT_SIZE)) {
			(void) sprintf(p, "%d0-", _OlGetScale(screen));
			p += strlen(p);
		} else if (resFlag && (i == XLFD_RESOLUTION_X)) {
			(void) sprintf(p, "%d-", H);
			p += strlen(p);
		} else if (resFlag && (i == XLFD_RESOLUTION_Y)) {
			(void) sprintf(p, "%d-", V);
			p += strlen(p);
		} else if (boldFlag && (i == XLFD_WEIGHT_NAME)) {
			(void) sprintf(p, "Bold-");
			p += 5;
		} else if (i == _XLFD_MAX_ELEMENT) {
			strcpy (p, xlfd_parts[i]);
		} else {
			bytes = xlfd_parts[i+1] - xlfd_parts[i];
			strncpy (p, xlfd_parts[i], bytes);
			p += bytes;
		}
	}

#ifdef DEBUG
	fprintf(stderr, "MapFont: OlDefaultFont is %s\n", copy);
#endif

	return (copy);

} /* MapFont */

/**
 ** LoadFont()
 **/

static Font
#if	OlNeedFunctionPrototypes
LoadFont (
	Display *		display,
	String			name
)
#else
LoadFont (display, name)
	Display *		display;
	String			name;
#endif
{
	Font			f	= 0;

#if	defined(THIS_WORKS)
	char **			list;

	int			nfonts	= 0;


	/*
	 * We avoid a protocol error by looking first before loading.
	 */
	list = XListFonts(display, name, 1, &nfonts);
	if (nfonts && list)
		f = XLoadFont(display, list[0]);
	if (list)
		XFreeFontNames (list);
#else
	PrevErrorHandler = XSetErrorHandler(IgnoreBadName);

	GotBadName = False;

	f = XLoadFont(display, name);
	XFlush (display);
	XSync (display, False);

	if (GotBadName)
		f = 0;

	(void)XSetErrorHandler (PrevErrorHandler);
#endif

	return (f);
} /* LoadFont */

/**
 ** IgnoreBadName()
 **/

static int
IgnoreBadName OLARGLIST(( display, event ))
	OLARG (Display *,	display)
	OLGRA (XErrorEvent *,	event)
{
	if (event->error_code == BadName) {
		GotBadName = True;
		return (0);
	} else
		return ((*PrevErrorHandler)(display, event));
}

/**
 ** LookupOlDefine()
 **/

#define BUF_SIZE		512	/* number of characters	*/

#define LOWER_CASE(S,D) \
    {									\
	register char *	source	= (S);					\
	register char *	dest	= (D);					\
	register unsigned int	uich;					\
									\
	for (; (uich = *source) != 0; source++, dest++) {		\
		LOWER_IT (uich);					\
		*dest = (char)uich;					\
	}								\
	*dest = 0;							\
    }

static OlDefine
LookupOlDefine OLARGLIST(( name, value, flag ))
	OLARG (String,		name)
	OLARG (OlDefine, 	value)
	OLGRA (int,		flag)
{
	char		buf[BUF_SIZE];		/* local buffer		*/
	char *		c_name;			/* lower-cased name	*/
	Cardinal	length = (Cardinal) strlen(name);
	OlDefineNode *	self;
	Bucket *	bucket;
	XrmQuark	quark;

	c_name = (char *) (length < (Cardinal)BUF_SIZE ? buf :
			XtMalloc(length * sizeof(char)));

	LOWER_CASE(name, c_name)

	quark = XrmStringToQuark( (flag == ADD_TO_TABLE &&
				c_name[0] == 'o' &&
				c_name[1] == 'l' &&
				c_name[2] == '_' ? (c_name + 3) : c_name));

	if (c_name != buf) {			/* Free the buffer	*/
		XtFree(c_name);
	}

	bucket = &define_table[HASH_QUARK(quark)];

	self = bucket->array;

	if (flag == ADD_TO_TABLE || self != (OlDefineNode *) NULL) {
		Cardinal i;
					/* Is the quark in the array ?	*/

		for (i=0; i < bucket->elements; ++i) {
			if (self[i].quark == quark) {
				return(self[i].value);
			}
		}

				/* If we're here, we didn't find the
				 * value in the table.			*/

		if (flag == ADD_TO_TABLE) {
			++bucket->elements;

			bucket->array = (OlDefineNode *)
				XtRealloc((char *)bucket->array,
				(bucket->elements * sizeof(OlDefineNode)));
			
			self	= &bucket->array[bucket->elements - 1];
			self->quark = quark;
			self->value = value;
			return(self->value);
		}
	}
	return(0);

} /* LookupOlDefine() */

/**
 ** NewFraction()
 ** StrToFraction()
 ** MulFractions()
 ** FractionToInt()
 **/

static Fraction
NewFraction OLARGLIST(( numerator, denominator ))
	OLARG (int,		numerator)
	OLGRA (int,		denominator)
{
	Fraction		ret;

	ret.numerator   = (long)numerator;
	ret.denominator = (long)denominator;
	return (ret);
}

static Fraction
StrToFraction OLARGLIST(( str, p_rest ))
	OLARG (String,		str)
	OLGRA (String *,	p_rest)
{
	Fraction		ret;

	Boolean			negative	= False;
	Boolean			in_fraction	= False;


	ret.numerator   = 0;
	ret.denominator = 1;

	/*
	 * Just in case we don't have a number here....
	 */
	if (p_rest)
		*p_rest = str;

	while (isspace(*str))
		str++;

	switch (*str) {
	case MINUS:
		negative = True;
		/*FALLTHROUGH*/
	case PLUS:
		str++;
	}

	if (!isdigit(*str) && *str != DECPOINT)
		return (ret);

	do {
		if (*str == DECPOINT)
			in_fraction = True;
		else {
			ret.numerator = ret.numerator * 10L + DIGIT(*str);
			if (in_fraction)
				ret.denominator *= 10L;
		}
	} while (isdigit(*++str) || *str == DECPOINT);

	if (p_rest)
		*p_rest = str;

	if (negative)
		ret.numerator = -ret.numerator;

	return (ret);
}

static Fraction
MulFractions OLARGLIST(( a, b ))
	OLARG (Fraction,	a)
	OLGRA (Fraction,	b)
{
	Boolean			negative = False;


	a.numerator *= b.numerator;
	a.denominator *= b.denominator;

	/*
	 * Save some grief with "long" overflow. If the denominator
	 * is really big, reduce both numerator and denominator to
	 * bring the denominator down to a reasonable size. Essentially
	 * what we're doing here is throwing away the least significant
	 * bits, leaving enough approximately 4 significant DIGITS.
	 * We check the denominator, because we don't want to reduce
	 * it to zero.
	 *
	 * ASSUMPTION: We're not chaining many calculations with these
	 * Fractions, so we don't worry about accumulated error.
	 */
	if (a.numerator < 0) {
		negative = True;
		a.numerator = -a.numerator;
	}
	while (a.denominator > 8192) {
		a.numerator   >>= 1;
		a.denominator >>= 1;
	}
	if (negative)
		a.numerator = -a.numerator;

	return (a);
}

static int
FractionToInt OLARGLIST(( a ))
	OLGRA (Fraction,	a)
{
	long			half = a.denominator / 2;

	if (a.denominator < 1)
		return (0);	/* undefined */
	if (a.numerator < half)
		return (0);
	else
		return ((a.numerator + half) / a.denominator);
}

/**
 ** FetchResource()
 **/

static Boolean
FetchResource OLARGLIST(( display, name, c_class, p_rep_type, p_value ))
	OLARG (Display *,	display)
	OLARG (String,		name)
	OLARG (String,		c_class)
	OLARG (XrmRepresentation *, p_rep_type)
	OLGRA (XrmValue *,	p_value)
{
	XrmName			xrm_name[2];
	XrmClass		xrm_class[2];


	xrm_name[0]  = XrmStringToName(name);
	xrm_name[1]  = 0;
	xrm_class[0] = XrmStringToClass(c_class);
	xrm_class[1] = 0;
	return (XrmQGetResource(
		XtDatabase(display),
		xrm_name,
		xrm_class,
		p_rep_type,
		p_value
	));
}

/**
 ** caseless_strcmp()
 ** caseless_strncmp()
 **/

static int
caseless_strcmp OLARGLIST(( s1, s2 ))
	OLARG (register String,	s1)
	OLGRA (register String,	s2)
{
	if (s1 == s2)
		return (0);
	return (CompareISOLatin1(s1, s2, 0));
} /* caseless_strcmp() */

static int
caseless_strncmp OLARGLIST(( s1, s2, n ))
	OLARG (register String,	s1)
	OLARG (register String,	s2)
	OLGRA (register int,	n)
{
	if (s1 == s2)
		return (0);
	return (CompareISOLatin1(s1, s2, n));
} /* caseless_strncmp() */

/**
 ** CompareISOLatin1()
 **/

/*
 * Stolen shamelessly (but why should it have been necessary?)
 * from Xt/Converters.c. Reformatted to fit the local style,
 * to move the good stuff into the macro LOWER_IT, and added
 * the "count" argument.
 */

static int
CompareISOLatin1 OLARGLIST(( first, second, count ))
	OLARG (String,		first)
	OLARG (String,		second)
	OLGRA (register int,	count)
{
	register unsigned char *ap	   = (unsigned char *)first;
	register unsigned char *bp	   = (unsigned char *)second;

	register Boolean	dont_count = (count == 0);


	for (; (dont_count || --count >= 0) && *ap && *bp; ap++, bp++) {
		register unsigned char	a  = *ap;
		register unsigned char	b  = *bp;

		if (a != b) {
			LOWER_IT (a);
			LOWER_IT (b);
			if (a != b)
				break;
		}
	}
	return ((int)*bp - (int)*ap);
}


static Boolean
CvtStringToPixel OLARGLIST(( display, args, num_args, from, to, closure_ret ))
	OLARG (Display *,	display)
	OLARG (XrmValue *,	args)
	OLARG (Cardinal *,	num_args)
	OLARG (XrmValue *,	from)
	OLARG (XrmValue *,	to)
	OLGRA (XtPointer *,	closure_ret)
{
	DeclareConversionClass(display, "stringToPixel", (String)0);

	String		str = (String)from->addr;
	XColor		screenColor;
	XColor		exactColor;
	Screen		*screen;
	XtPerDisplay	pd = _XtGetPerDisplay(display);
	Colormap	colormap;
	Status		status;
	char 		*blackpixel = "black",
			*whitepixel = "white";

	if (*num_args != 2)
		ConversionError (
			"wrongParameters",
			"String to pixel conversion needs screen and colormap arguments",
			(String *)0,
			(Cardinal *)0
			);

	screen = *((Screen **) args[0].addr);
	colormap = *((Colormap *) args[1].addr);

	if (CompareISOLatin1(str, XtDefaultBackground, 0) == 0) {
		if (pd->rv)
			str = blackpixel;
		else
			str = whitepixel;
	}
	if (CompareISOLatin1(str, XtDefaultForeground, 0) == 0) {
		if (pd->rv)
			str = whitepixel;
		else
			str = blackpixel;
	}

	if (*str == '#') {  /* some color rgb definition */

		status = XParseColor(DisplayOfScreen(screen), 
			colormap, (char*)str, &screenColor);

		if (status == 0) {
			static String _args[2]  = { 0 , 0 };
			Cardinal _num_args = 1;

			_args[0] = str;
			ConversionWarning ("badFormat",
				"RGB color specification \"%s\" has invalid format",
				_args, &_num_args);
			*closure_ret = False;
			return False;
		} else
			status = XAllocColor(
				DisplayOfScreen(screen),
				colormap, &screenColor);
	} else  /* some color name */

		status = XAllocNamedColor(DisplayOfScreen(screen),
			colormap, (char*)str, &screenColor, &exactColor);
	if (status == 0) {
		String		msg, type;
		static String	_args[2]  = { 0 , 0 };
		Cardinal	_num_args = 1;

		_args[0] = str;
		/* Server returns a specific error code but Xlib discards it.  Ugh */
		if (*str == '#' || XLookupColor(
			DisplayOfScreen(screen), colormap,
			(char*)str, &exactColor,
			&screenColor)) {
			type = "noColormap";
			msg = "Cannot allocate colormap entry for \"%s\"";
		} else {
			type = "badValue";
			msg = "Color name \"%s\" is not defined in server database";
		}

		ConversionWarning (type, msg, _args, &_num_args);
		*closure_ret = False;
		return False;
	} else {
		*closure_ret = (char*)True;
		ConversionDone (Pixel, screenColor.pixel);
	}
}

static void
FreePixel OLARGLIST(( app, to, closure, args, num_args ))
	OLARG (XtAppContext,	app)
	OLARG (XrmValuePtr,	to)
	OLARG (XtPointer,	closure)
	OLARG (XrmValuePtr,	args)
	OLGRA (Cardinal *,	num_args)
{
	DeclareDestructionClass (app, "freePixel", (String)0);

	Screen		*screen;
	Colormap	colormap;

	if (*num_args != 2)
		DestructionError (
			"wrongParameters",
			"Freeing a pixel requires screen and colormap arguments",
			(String *)0,
			(Cardinal *)0
			);

	screen = *((Screen **) args[0].addr);
	colormap = *((Colormap *) args[1].addr);

	if (closure) {
		XFreeColors( DisplayOfScreen(screen), colormap,
			(unsigned long*)to->addr, 1, (unsigned long)0);
	}
}

/*
 * Obtain a colormap for a given visual structure.
 * Since the converter does caching colormaps are
 * shared within an application.
 * 
 */
static Boolean
CvtVisualToColormap OLARGLIST(( display, args, num_args, from, to, closure_ret ))
	OLARG (Display *,	display)
	OLARG (XrmValue *,	args)
	OLARG (Cardinal *,	num_args)
	OLARG (XrmValue *,	from)
	OLARG (XrmValue *,	to)
	OLGRA (XtPointer *,	closure_ret)
{
	DeclareConversionClass(display, "visualToColormap", (String)0);

	Visual		*visual = *((Visual **)from->addr);
	Screen		*screen;
	Window		rootwin;
	Colormap	colormap;
	long		vinfo_mask;
	XVisualInfo	vinfo_template, *retVal;
	int		num;
	


	if (*num_args != 1)
		ConversionError (
			"wrongParameters",
			"Visual to colormap conversion needs screen arguments",
			(String *)0,
			(Cardinal *)0
			);

	screen = *((Screen **) args[0].addr);
	rootwin = RootWindowOfScreen(screen);

	/*
	 * Special case where Visual is the 
	 * default visual of screen.
	 */
	if (visual == DefaultVisualOfScreen (screen)) {
		colormap = DefaultColormapOfScreen (screen);
#if	OLIT_DEBUG
		printf("CvtVisualToColormap: sharing default colormap %X\n", colormap);
#endif	OLIT_DEBUG
		ConversionDone (Colormap, colormap);
	}

	/*
	 * validate visual
	 */
	vinfo_template.visual = visual;
	vinfo_mask = VisualNoMask;
	if ((retVal = XGetVisualInfo(display, vinfo_mask,
		&vinfo_template, &num)) == NULL) {
		ConversionWarning ("illegalVisual",
			"Visual to Colormap given illegal visual",
			(String *)0, (Cardinal *)0);
		return False;
	}
	XtFree(retVal);

	/*
	 * If it's a dynamic visual look for a 
	 * pre-allocated colormap to share.
	 */
	#ifdef	__cplusplus
	if (visual->c_class % 2) {
	#else
	if (visual->class %2) {
	#endif	/* __cplusplus */
		Atom		actual_type;
		int		actual_format;
		unsigned long	nitems, bytes_after;
		XStandardColormap *scm;

		/* get the property's size */
		XGetWindowProperty(display, rootwin,
			XA_RGB_DEFAULT_MAP, 0L, 1L, False,
			AnyPropertyType, &actual_type,
			&actual_format, &nitems, &bytes_after,
			(unsigned char **)&scm);

		/* get the entire property */
		XGetWindowProperty(display, rootwin,
			XA_RGB_DEFAULT_MAP, 0L,
			bytes_after/4 + 1, False,
			AnyPropertyType, &actual_type,
			&actual_format, &nitems, &bytes_after,
			(unsigned char **)&scm);

		/* search for match */
		nitems /= (sizeof(XStandardColormap)/4);
		for (; nitems > 0; ++scm, --nitems)
			if (scm->visualid == visual->visualid) {
				#ifdef	DEBUG
				printf("CvtVisualToColormap: sharing dynamic"
					" colormap %X\n", scm->colormap);
				#endif	/* DEBUG */
				ConversionDone(Colormap,
					scm->colormap);
			}
	}

	/* allocate new colormap */
	colormap = XCreateColormap(display, rootwin, visual,
		AllocNone);

	#ifdef	DEBUG
	#	ifdef	__cplusplus
	if (visual->c_class % 2)
	#	else
	if (visual->class %2)
	#	endif	/* __cplusplus */
		printf("CvtVisualToColormap: creating new dynamic colormap"
			" %X\n", colormap);
	else
		printf("CvtVisualToColormap: sharing new static colormap %X\n",
			colormap);
	#endif	/* DEBUG */

	ConversionDone(Colormap, colormap);
}

/*
 * CvtStringToOlEditMode
 *
 */

static Boolean
CvtStringToOlEditMode(dpy, args, num_args, from, to, converter_data)
Display		*dpy;
XrmValue	*args;
Cardinal	*num_args;
XrmValue	*from;
XrmValue	*to;
XtPointer	*converter_data;
{
static OlEditMode mode;
OlEditMode	  *mp;
char * p = from-> addr;

if (0 == strcmp(p, "textread") || 0 == strcmp(p, "oltextread"))
   mode = OL_TEXT_READ;
else
   if (0 == strcmp(p, "textedit") || 0 == strcmp(p, "oltextedit"))
      mode = OL_TEXT_EDIT;
   else
      {
      XtDisplayStringConversionWarning(dpy,from->addr,"EditMode");
      return False;
      }

mp = (OlEditMode *)(to->addr);
if (mp == (OlEditMode *)NULL || to->size != sizeof(OlEditMode)) {
	to-> addr = (caddr_t)&mode;
	to-> size = sizeof(OlEditMode);
} else {
	*mp = mode;
}

return(True);
} /* end of CvtStringToOlEditMode */
