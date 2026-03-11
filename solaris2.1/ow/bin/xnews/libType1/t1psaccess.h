#pragma ident "@(#)t1psaccess.h	1.2 91/12/17	SMI"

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


/*----------------------------------------------------------------
		INTERFACE TO THE POSTSCRIPT INTERPRETER
----------------------------------------------------------------*/



/*
 * Return a value from a dictionary.
 */

extern	struct object	*t1dictfind( /* key, dict */ );
/*	struct object	key;	*/
/*	struct object	*dict;	*/


/*
 * Return a value from an array.
 */

extern	struct object	t1arrayget( /* index, array */ );
/*	unsigned int	index;	*/
/*	struct object	*array;	*/


/*
 * Return the contents of a string.
 */

extern	unsigned char	*t1stringaccess( /* string, length */ );
/*	struct object	*string;	*/
/*	unsigned int	*length;	*/


/*
 * Read the values from the /Metrics dict and substitute their values.
 */

extern	void		t1applyMetrics( /* name, dict, wvx, wvy, sbx, sby */ );
/*	stuct object	*name;		*/
/*	stuct object	*dict;		*/
/*	int32		*wvx;		*/
/*	int32		*wvy;		*/
/*	int32		*sbx;		*/
/*	int32		*sby;		*/


/*
 * Create a t1font structure from a PostScript dictionary.
 */

extern	enum error_type	t1createfont( /* fontdict, encoding, retfont */ );
/*	DICT		*fontdict;	*/
/*	struct object	*encoding;	*/
/*	t1_TYPFont	**retfont;	*/


/*
 * Destroy the t1font structure associated with a Type 1 font family.
 */

extern	void		t1destroyfont( /* t1font */ );
/*	t1_TYPFont	*t1font;	*/


/*
 * The array that defines the Adobe Standard Encoding.
 */

extern struct object	StandardEncoding;
