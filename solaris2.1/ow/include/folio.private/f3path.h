/*
 * @(#)f3path.h 2.1 90/01/18
 *
 */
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

/*  	F3 PATH DEFINTION
 *
 *    	F3 paths are characters, symbols, logos, etc., described in the
 *	F3 language.
 *    	A path is defined by three items:
 *    	    - Font name: The name of the file where the item exists.
 *    	    - Character code: The number identifying the item inside the file.
 *    	    - Character size: A scale to be applied to the dimensions of the
 *	      item (the actual size depends also on the transformation, of
 *    	      course).
 */

typedef struct {
    	path_handler
    	    	*handler;
    	char	*name;
    	int 	 code;
    	FLOAT	 size;
	char	*class;
	char	*device;
}   	f3_PathTYPE;

extern	bool	f3_SetDevice( /* char *class; char *device */ );
extern	bool   	f3_SetFont( /* char *name */ );
extern	void	f3_SetSize( /* FLOAT size */ );
extern	void	f3_SetCode( /* int code */ );
/*  	Each function sets the respective component of the current F3 path
 *   	definition.
 */

extern	void	f3_SetGridFitting(  /* bool gridfit; bool controldust */ );
/* gridfit FALSE = no grid fitting; TRUE (default) = normal grid fitting */
/* control dust FALSE = no dust control; TRUE (default) = control dust	*/

/*  	PATH SAVING & RESTORING
 *
 *    	The current F3 path (ie, the one defined by the most recent settings of
 *    	font name, size and character code) can be sized, saved and restored by
 *    	the following functions.
 */

extern	int 	f3_SizeOfPath();
/*  	Returns the amount of memory required to save the current F3 path, in
 *   	bytes.
 */

extern	void	f3_SavePath( /* char *destp */ );
/*  	Stores the description of the current F3 path in consecutive, increasing
 *   	memory locations starting at <destp>. It is the caller's responsibility
 *    	to ensure that enough space (ie, f3_SizeOfPath() bytes) is available.
 */

extern	void	f3_RestorePath( /* char *sourcep */ );
/*  	Restores (ie, makes current) the F3 path stored at <sourcep>; the
 *	previous F3 path is destroyed.
 */

/*	FONT BOUNDING BOX
 */
extern	bool	 f3_GetFontBBox( /* trans_dTrans *t, bbox_dBBox *b */ );
/*	Returns in <*b> the maximal bounding box (in pixels) for the
	current font at the current size, under the transformation
	<*t>
 */

/*	MEMORY USAGE AND PERFORMANCE
 *
 *	Memory is allocated dynamically as required and deallocated when no
 *	longer useful. <f3_InitTraversal> will fail (NO_SPACE) if it cannot
 *	allocate enough memory.
 *	An F3 font has a preamble which constructs operators and initializes
 *	arrays which are later used by all characters; it takes more time
 *	to execute the preamble than to execute a character (2-3 times as
 *	much), so performance can be greatly improved if the state of the
 *	interpreter after the preamble is saved. The storage occupied by a
 *	preamble state depends, of course, on the font; typical cases are
 *	about 10-12KBytes.
 *	The amount of memory used for preamble cacheing is controlled by a
 *	"cache limit". Whenever a preamble is executed (ie, because the
 *	corresponding cached state does not exist), the storage used is
 *	added to a usage total; every time a character is finished (ie, when
 *	the preamble state is no longer required) zero or more preamble
 *	states are decached to bring the usage count below the cache limit.
 *	The limit is initially infinite and can be modified at any time by
 *	<f3_SetCacheLimit>.
 */

extern	void	f3_SetCacheLimit( /* long limit */ );
/*
 *	Sets the cache limit to <limit> bytes and immediately enforces it
 *	by decacheing zero or more preamble states.
 */


/*  	F3 HANDLER INITIALIZATION
 *
 *	An application using the F3 path handler must first initialize it
 *	by calling <f3_PathInitialize>.
 */
extern	bool	f3_PathInitialize();

extern	path_handler	f3_handler;

/*	F3 ERROR
 */
extern	int32	f3_ExtError();
