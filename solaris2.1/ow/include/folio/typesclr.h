/*
 * @(#)typesclr.h 4.1 92/05/08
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

/*
---------------------------------------------------------------------
    	T Y P E   S C A L E R    
---------------------------------------------------------------------
*/
#ifdef COMMENT

    INITIALIZATION:
    	    <type_BootInit>
    Use this funtion to initialize the typescaler at boot time.
    	    <type_SetDevice>
    Use this funtion to declare the type of device that the
    characters will be rendered on.
    
    There are two distinct stages for using the typescaler, these
    are namely the character DEFINITION and character ACCESS stages.

    CHARACTER DEFINITION:
    	    <type_SetTrans>
    	    <type_SetPixelRatio>
    	    <type_SetFont>
    	    <type_SetSize>
    	    <type_SetCode>
    	The above functions create the current character. The current
    	character may be modified by issuing ANY of the above functions
    	and using the values set previously by the other functions.
    	<type_SetTrans> is used to set the current transformation, the
    	default is the identity transformation. The current pixel ratio 
    	(real pixel size over ideal pixel size for the device) can be set
    	using <type_SetPixelRatio>. The default pixel ratio is 1.0.

    CHARACTER ACCESS:
    	    <type_InitAccess>
	    <type_RestartAccess>
    	    <type_GetBBox>
            <type_GetFontBBox>
    	    <type_GetDisplacement>
    	    <type_GetAdvance>
	    <type_NextContour>
	    <type_NextArc>
    	    <type_MakeBitmap>
    	The above functions are used to access the character under the
    	current transformation. 
    	<type_InitAccess> must be called before calling any of the other
    	character access functions and only if the current character
    	and/or the current transformation has been modified.

    ADDITIONAL FUNCTIONS:
    	<type_GetSymbolCodes> - to get all symbol codes for current font file
	<type_Error>	      - to find out what went wrong

    Please see below for more detailed explanations for typescaler functions.
#endif /*COMMENT*/


/*
    The following definitions are used to configure work areas
    for the type scaler.  The sizes of these areas will generally
    affect the performance and limits of the type scaler.
*/
#define type_WORKAREASIZE   	((int32)((int32)142 * 1024))	/* size of work area */
#define type_FONTNAMESTORAGESIZE ((int32)0)	/* storage for unique font names */
#define type_EXECSTACKSIZE  	 ((int32)2000)	/* execution stack size in bytes */
#define type_OPSTACKSIZE    	 ((int32)1000)	/* no. of entries in operand stack */
#define type_LOCALSTACKSIZE 	 ((int32)5500)	/* no. of entries for local storage */
#define type_INDEXCACHESIZE 	   ((int32)10)	/* no. of diff. font headers cached */


/* Definition for the memory to be filled by type scaler 
    <origin> is lower left hand corner of bitmap in GRID dimensions
    <width> is in pixels *** MUST BE A MULTIPLE OF 32 ***
    <height> is the number of rows in the bitmap
    <bitmap> is a pointer to the actual bitmap in bit/pixels
*/
typedef struct _type_memory{
    pair_iXY	origin;	    
    int32   	width,height;
    uint32   	*bitmap; 
} type_memory;


/* 
---------------------------------------------------------------------
    	G E T     S Y M B O L S
--------------------------------------------------------------------- 
*/
/* 
    Get all symbol codes for the current font. A maximum of 
    <maxcount> symbol codes are placed in the given <codes> array.
    The return value contains the actual number of symbols in the
    file or <maxcount> whichever is less.
*/
extern int32	type_GetSymbolCodes(/*codes,maxcount*/);
/*    int32   *codes;	    */
/*    int32   maxcount;	    */

/*
---------------------------------------------------------------------
	S E T      D E V I C E
--------------------------------------------------------------------- 
*/
extern bool	type_SetDevice(/*class, device*/);
/*	char	*class;		*/
/*	char	*device;	*/
/*
	Permits TS clients (xnews, NeWSPrint, makeafb etc.) to
	declare the device that will render the characters requested
	from TS in the following calls.
	The classes should be set to:
		NONE		if it can guarantee that the characters
				will not be rendered in any form that
				might affect the sensitivities of the
				font suppliers
		SCREEN		if characters are being rendered on the
				screen.  The device is one of the heads
				served by this instance of the server,
				namely, "/dev/fb"
		PRINTER		if characters are being rendered on the
				printer.  The device is one of the
				printers served...
		ANY		if it only allows characters from
				unprotected fonts to be rendered.
		PATHFORALL	if access to character outlines has
				to be verified.
		XP		if characters are being rendered on the
				high resolution devices such as
				image setters.
	A font is either protected or unprotected for the class
	SCREEN; ditto PRINTER, PATHFORALL,XP.  A font may be licensed or
	not licensed for a given device.  Access to a font is denied for
	a <class,device> iff the font is protected for the class and
	not licensed for the device.  Access to a font is always
	granted to the class NONE.  For the class ANY, only fonts that
	are unprotected for both screen and printer can go through.

	The device can be reset at any time, by calling type_SetDevice.
	Resetting the device makes the current font undefined and
	forces a type_SetFont before any new characters can be
	accessed.
*/
#define	type_NONECLASS		"NONE"
#define	type_SCREENCLASS	"SCREEN"
#define	type_PRINTERCLASS	"PRINTER"
#define	type_ANYCLASS		"ANY"
#define	type_PATHFORALLCLASS	"PATHFORALL"
#define type_XPCLASS		"XP"


/* 
---------------------------------------------------------------------
    	S E T      F O N T
--------------------------------------------------------------------- 
*/
/* 
    Set the current Font file name 
*/
extern bool	type_SetFont(/*name*/);
/*    char    *name;	*/

/* 
---------------------------------------------------------------------
    P A T H F O R A L L   P R O T E C T I O N
--------------------------------------------------------------------- 
*/
/* 
    Checks if the font is protected for the class PATHFORALL
*/
extern bool	type_IsProtected(/*class, device*/);
/*	char	*class;		*/
/*	char	*device;	*/

/* 
---------------------------------------------------------------------
    	S E T      S I Z E
--------------------------------------------------------------------- 
*/
/* 
    Set the current character size in units of 'em' 
*/
extern void	type_SetSize(/*size*/);
/*    FLOAT  size; */

/* 
---------------------------------------------------------------------
    	S E T     C O D E
--------------------------------------------------------------------- 
*/
/*  
    Set the current character code 
*/
extern void	type_SetCode(/*code*/);
/*    int32   code; */


/* 
---------------------------------------------------------------------
    	S E T   T R A N S F O R M A T I O N
--------------------------------------------------------------------- 
*/
/*
    Set the current transformation to the given <*trans>
*/
extern void	type_SetTrans(/*trans*/);
/*  trans_dTrans	*trans;	*/

/* 
---------------------------------------------------------------------
    	S E T   P I X E L R A T I O
--------------------------------------------------------------------- 
*/
/*
    Set the current pixel ratio <ratio> for the device
   pixelratio: (real pixel size over ideal pixel size)
*/
extern void	type_SetPixelRatio(/*ratio*/);
/*    FLOAT   ratio;	*/
/* 
---------------------------------------------------------------------
    	I N I T   &   R E S T A R T   A C C E S S
--------------------------------------------------------------------- 
*/
/*
    Initialize the current character under the current transformation.
    Must be called AFTER modifying the current character definition  and/or the
    current transformation AND  BEFORE accessing functions that operate 
    on the current character under the current transformation. 
    Returns FALSE if the current character definition is not valid.
*/
extern	bool	type_InitAccess();

/*
    Equivalent to the last <InitAccess> performed, but much faster because
    it merely resets pointers so that <NextContour> (see) makes current the
    first contour in the character.
*/
extern	void	type_RestartAccess();


/* 
---------------------------------------------------------------------
            G E T   F O N T  B B O X
--------------------------------------------------------------------- 
*/
/*
    Computes the bounding box <*bbox> for the font.
*/
extern	bool    type_GetFontBBox(/*trans,bbox*/);
/*trans_dTrans    *trans; */
/*bbox_dBBox              *bbox; */


/* 
---------------------------------------------------------------------
    	    G E T   B B O X
--------------------------------------------------------------------- 
*/
/*
    Computes the Grid fitted bounding box <*bbox> for the current 
    character transformed by the current transformation. This information 
    may be used to set the dimension of the bitmap to be filled by
    <type_MakeBitmap>
*/
extern  void	type_GetBBox(/*bbox*/);
/*    bbox_iBBox	*bbox;	*/


/* 
---------------------------------------------------------------------
    	    G E T   D I S P L A C E M E N T
--------------------------------------------------------------------- 
*/
/*
    Returns the displacement <*disp> for the current character transformed 
    by the current transformation.
*/
extern void	type_GetDisplacement(/*disp*/);
/*    pair_dXY	*disp;	*/

/* 
---------------------------------------------------------------------
    	    G E T   A D V A N C E
--------------------------------------------------------------------- 
*/
/*
    Get the advance width of the current character under the current 
    transformation, remember to add this to the current position for 
    the next character.

*/
extern void	type_GetAdvance(/*advance*/);
/*    pair_dXY	*advance;   */

/* 
---------------------------------------------------------------------
    	   T Y P E   S C A L E R
--------------------------------------------------------------------- 
*/

/*
    If there is another contour, make it current and return TRUE; otherwise
    return FALSE. The first call after <InitAccess> or <RestartAccess>
    makes the first contour the current one.
*/
extern	bool	type_NextContour();

/*
    If there is another arc in the current contour, place it in <*arcp> and
    return TRUE; otherwise return FALSE. The first call after <NextContour>
    retrieves the first arc of the current contour.
*/
extern	bool	type_NextArc(/* arcp */);
/*    arc_dArc	*arcp;   */

/* 
    Transform the current character using the current transformation and
    generate a bitmap defined by <mem>. If only an outline of the
    character is required set <outline> to TRUE otherwise set it to FALSE.
*/
extern void	type_MakeBitmap(/*mem,outline*/);
/*    type_memory   *mem;   	*/
/*    bool    	    outline;	*/


/* 
---------------------------------------------------------------------
    	   S E T  C A C H E  L I M I T
--------------------------------------------------------------------- 
*/
/*
    The creation of a bitmap (or an outline, see MakeBitmap above) can be
    divided in two parts. First, certain global tables are obtained; these
    tables depend only on the font and the transformation, but not on the
    particular character. Second, the character outline itself is created
    and stroked or filled as required; this process makes use of the global
    tables mentioned before.

    Computing the global tables from scratch requires executing the font's
    "preamble" for the given transformation, a computationally intensive
    process. Furthermore, it is normally the case that several characters,
    not just one, are requested for a given font/transformation, so cacheing
    the global tables results in significant time savings.

    <SetCacheLimit> sets the amount of memory (in bytes) that can be
    allocated to the cache. The limit does not impose any restriction on
    the maximum allocation at any given time during the processing of a
    character (the system will take as much as needed) but rather after
    the character has been processed; at this time, global tables are decached
    one by one, in least-recently-used order, until the amount of storage
    allocated to them falls below the limit.

    The best values for the cache limit depend on conditions outside of
    TypeScaler. A minimum of 20K is recommended.
*/
extern	void type_SetCacheLimit(/*cachelimit*/);
/* 	int32	cachelimit */


/* 
---------------------------------------------------------------------
    	   B O O T  I N I T
--------------------------------------------------------------------- 
*/
/* 
    Boot time initialization for typescaler
    Returns FALSE if typescaler can not initialize
    under current configuration;
*/
extern bool	type_BootInit();


/* 
---------------------------------------------------------------------
    	   E R R O R
--------------------------------------------------------------------- 
*/
extern int32	type_Error();
/*
	Various TS functions return booleans to indicate their
	respective success or lack thereof.  This function returns
	a code describing what made the last one croak:

	1	unable to open the font
	2	invalid font (maybe due to corruption)
	3	font access denied (protected)
	4	insufficient memory to execute
	5	font not set (run type_SetFont)
 */



#define type_OPENERR	1		/* unable to open the font	*/
#define type_INVALIDERR	2		/* invalid font			*/
#define type_DENIEDERR	3		/* font access denied		*/
#define type_MEMERR	4		/* insufficient memory		*/
#define type_FSETERR	5		/* font not set			*/
