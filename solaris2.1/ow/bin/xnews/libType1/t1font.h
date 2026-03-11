#pragma ident "@(#)t1font.h	1.2 91/12/09	SMI"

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


/*
 * INTERNALIZING A TYPE 1 FONT
 *
 * A Type 1 font is represented internally in a form that makes
 * it easy to access the data needed to scale characters.
 * The values extracted from the font when it is internalized
 * are the following (see the "Adobe Type 1 Font Format" book 
 * for details of the meaning).
 *
 * FONT DICTIONARY
 *	/Encoding	Array of ....
 *			or the name "StandardEncoding"
 *	/PaintType	Hopefully 0... I cannot handle
 *			any other value meaningfully
 *	/FontMatrix	Array of six floats
 *	/FontBBox	Array of four integers
 *	/CharStrings	Charstring data (see CharStrings Dictionary below)
 *	/Private	Access to Private dictionary data (see below)
 *	/Metrics	User-specified metrics (optional)
 *
 * PRIVATE DICTIONARY
 * Subroutines/Macros
 *	/Subrs		Array of charstrings decrypted but still 
 *			encoded and represented as C strings
 * Alignment Information
 *	/BlueValues	Array of up to 7 integer pairs
 *	/OtherBlues	Array of up to 5 integer pairs, possibly empty.
 *	/FamilyBlues	Same as /BlueValues above (optional -- BlueValues)
 *	/FamilyOtherBlues Same as /OtherBlues above (optional -- OtherBlues)
 *	/BlueScale	Float (optional -- 0.0)
 *	/BlueShift	Integer (optional -- 7)
 *	/BlueFuzz	Integer (optional -- 1)
 * Global Stem Controls
 *	/StdHW		Float [actually array of 1 element] (optional -- 0.0)
 *	/StdVW		Float [actually array of 1 element] (optional -- 0.0)
 *	/StemSnapH	Array of up to 12 floats (optional -- empty)
 *	/StemSnapV	Array of up to 12 floats (optional -- empty)
 * Miscellaneous
 *	/ForceBold	Either "true" or "false" (optional -- false)
 *	/LanguageGroup	Integer (optional -- 0)
 *	/lenIV		Integer (optional -- 4)
 *
 * The internalized form of the font has a standard structure so that
 * internalized fonts can be dynamically allocated and destroyed.
 *
 */


/*----------------------------------------------------------------
		THE PSEUDO FONT DICTIONARY	
----------------------------------------------------------------*/

#define	t1_MATRIXSZ	6
#define	t1_BBOXSZ	4
#define	t1_BLUESZ	1+(2*7)	/* size (in pairs) plus up to seven pairs */
#define	t1_OBLUESZ	1+(2*5)	/* size (in pairs) plus up to five pairs */
#define	t1_SNAPSZ	12


typedef	struct	{
	int32			painttype;
	int32			fontbbox[t1_BBOXSZ];
	struct object		encoding;
	/* PRIVATE DICT */
	struct object		subrs,
				subrs2;		/* hires subrs */
	int32			bluevalues[t1_BLUESZ],
				otherblues[t1_OBLUESZ];
	int32			familyblues[t1_BLUESZ],
				familyotherblues[t1_OBLUESZ];
	FLOAT			bluescale;
	int32			blueshift,
				bluefuzz;
	FLOAT			stdhw,
				stdvw;
	FLOAT			stemsnaph[t1_SNAPSZ],	
				stemsnapv[t1_SNAPSZ];
	bool			forcebold;
	int32			languagegroup,
				leniv;
	/* CHARSTRING DICT */
	struct object		CharStrings,
				CharStrings2;	/* hires CharStrings */
	struct object		Metrics;	/* User-specified Metrics */
	bool			hiresdata; /* different hires outlines? */
} t1_TYPFont;

