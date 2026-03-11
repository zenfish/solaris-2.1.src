#pragma ident "@(#)typesclr.c	1.2 92/07/16 LIBTYPESCLR SMI"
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

#include <stdio.h>
#include "cdefs.h"
#include "common.h"
#include "rmbuffer.h"
#include "tile.h"
#include "arc.h"
#include "path.h"
#include "typesclr.h"
#include "f3path.h"
#include "frmath.h"

trans_dTrans	type_trans; 	    /* current transformation */
path_handler	*type_path; 	    /* current path handler */
FLOAT	    	type_pixelratio;    /* real pixel size over ideal pixel size */
bool		type_fillandstroke;	/* set fill and stroke mode */

/*
---------------------------------------------------------------------
        G E T     S Y M B O L S
---------------------------------------------------------------------
*/
/*
    Get all symbol codes for the given font <*fontname>. A maximum of
    <maxcount> symbol codes  are placed in the given <codes> array.
    The return value contains the actual number of symbols in the
    file or <maxcount> whichever is less.
*/
int32   type_GetSymbolCodes(codes,maxcount)
    int32   *codes;
    int32   maxcount;
{
    return(f3_GetSymbolCodes(codes,maxcount));
}

/*
---------------------------------------------------------------------
        S E T      D E V I C E
---------------------------------------------------------------------
*/
/*
	Permits TS clients (xnews, NeWSPrint, makeafb etc.) to
	declare the device that will render the characters requested
	from TS
*/             
bool    type_SetDevice(class, device)
	char	*class;
	char	*device;
{              
	return(f3_SetDevice(class, device));
}

/*
---------------------------------------------------------------------
        S E T      F O N T
---------------------------------------------------------------------
*/
/*
    Set the current Font file name
    Returns FALSE if it can no longer store font names.
*/             
bool    type_SetFont(fontname)
    char    *fontname;
{              
    return(f3_SetFont(fontname));
}


/*
---------------------------------------------------------------------
       P A T H F O R A L L   P R O T E C T I O N 
---------------------------------------------------------------------
*/
/*
	Checks permission for the class PATHFORALL
	Returns true if the font is protected
*/
bool    type_IsProtected(class, device)
	char	*class;
	char	*device;
{              
	return(f3_IsProtected(class, device));
}

/*
---------------------------------------------------------------------
        S E T      S I Z E
---------------------------------------------------------------------
*/
/*
    Set the current character size in units of 'em'
*/
void    type_SetSize(size)
    FLOAT  size;
{
    f3_SetSize(size);
}


/*
---------------------------------------------------------------------
        S E T     C O D E
---------------------------------------------------------------------
*/
/*
    Set the current character code
*/
void    type_SetCode(code)
    int32   code;
{
    f3_SetCode(code);
}


/* --------	S E T   T R A N S F O R M A T I O N	--------
    Set the current transformation to the given <*trans>
----------------------------------------------------------------
*/
void	type_SetTrans(trans)
    trans_dTrans	*trans;
{
    type_trans = *trans;
    type_trans.dx = 0;
    type_trans.dy = 0;
}

/* --------	S E T   P I X E L R A T I O	--------
    Set the current pixel ratio <ratio> for the device
   pixelratio: (real pixel size over ideal pixel size)
--------------------------------------------------------
*/
void	type_SetPixelRatio(ratio)
    FLOAT   ratio;
{
    type_pixelratio = ratio;
}

/* --------	S E T   F I L L A N D S T R O K E	--------
    Set the fill mode to be fillandstroke. The characters will be 
	filled and then stroked, resulting in a thicker filled character.
--------------------------------------------------------------------- 
*/
void	type_SetFillAndStroke()
{
    type_fillandstroke = true;
}

/* --------    	I N I T   &   R E S T A R T   A C C E S S	    --------

    InitAccess:
    Initialize the current character under the current transformation.
    Must be called AFTER modifying the current character definition  and/or the
    current transformation AND  BEFORE accessing functions that operate 
    on the current character under the current transformation. 
    Returns FALSE if the current character definition is not valid.

    RestartAccess:
    Equivalent to the last <InitAccess> performed, but much faster because
    it merely resets pointers so that <NextContour> (see) makes current the
    first contour in the character.

--------------------------------------------------------------------- 
*/
bool	type_InitAccess()
{
    /* initialize path traversal */
    if ( ! (*type_path->InitTraversal)(&type_trans,type_pixelratio,(bool)TRUE) )
    	return(FALSE);
    return(TRUE);
}

void	type_RestartAccess()
{
	(*type_path->RestartTraversal)();
}

/*
---------------------------------------------------------------------
            G E T   F O N T  B B O X
---------------------------------------------------------------------
*/
/*
        Computes the bounding box <*bbox> for the font.
*/

bool    type_GetFontBBox(trans,bbox)
trans_dTrans    *trans;
bbox_dBBox              *bbox;
{
    return(f3_GetFontBBox(trans,bbox));
}


/* ------------   	    G E T   B B O X	------------
    Computes the Grid fitted bounding box <*bbox> for the current 
    character transformed by the current transformation. This 
    information may be used to set the dimension of the bitmap to be 
    filled by <type_MakeBitmap>
--------------------------------------------------------------------- 
*/
void	type_GetBBox(bbox)
    bbox_iBBox	*bbox;
{
    (*type_path->GetBBox)(bbox);
    /* enlarge bbox to include special marking/filling cases */
    bbox->lox -= 1;
    bbox->loy -= 1;
    bbox->hix += 1;
    bbox->hiy += 1;
}

/* ------------   	    G E T   D I S P L A C E M E N T	------------
    Returns the displacement <*disp> for the current character transformed 
    by the current transformation.
--------------------------------------------------------------------- 
*/
void	type_GetDisplacement(disp)
    pair_dXY	*disp;
{
	FLOAT		factor;
	pair_frXY	frdisp;

	factor = (FLOAT)(1 << type_path->LShift);
	(*type_path->GetDisp)(&frdisp);
	pair_Convert16FixedToDouble(disp,&frdisp);
	pair_XYScale(disp,disp,factor);
}


/*
    Returns the fixed point displacement <*disp> for the current character
    transformed by the current transformation.
*/
void	type_GetFrDisplacement(disp)
    pair_frXY	*disp;
{
    (*type_path->GetDisp)(disp);
}
/* ------------    G E T   A D V A N C E   ------------
    Get the advance width of the current character under the current 
    transformation, remember to add this to the current position for 
    the next character.
--------------------------------------------------------------------- 
*/
void	type_GetAdvance(advance)
    pair_dXY	*advance;
{
	trans_frTrans	autorel;
	pair_frXY	fradvance;
	FLOAT		factor;

	factor = (FLOAT)(1 << type_path->LShift);
	(*type_path->GetAutoRelative)(&autorel);
	fradvance.x = autorel.dx;
	fradvance.y = autorel.dy;
	pair_Convert16FixedToDouble(advance,&fradvance);
	pair_XYScale(advance,advance,factor);
}


/*  --------------------------------------------------------------
    Get the advance width of the current character,in fixed point,
    under the current transformation, remember to add this to the 
    current position for the next character.
*/
void	type_GetFrAdvance(advance)
    pair_frXY	*advance;
{
    trans_frTrans    autorel;

    (*type_path->GetAutoRelative)(&autorel);
    advance->x = autorel.dx;
    advance->y = autorel.dy;
}

/* -----------    	G E T   F D U S T    T Y P E	-----------
    Map client dust control type to dust control type for tile handler.
--------------------------------------------------------------------- 
*/
int32	type_GetFDustType(fdusttype)
    int32   fdusttype;
{
    switch ((int)fdusttype) {
    	case path_NOFDUST:  	return(tile_NOFDUST);
    	case path_RIGHTFDUST:  	return(tile_RIGHTFDUST);
    	case path_LEFTFDUST:  	return(tile_LEFTFDUST);
    }
}

/* edm Jun 20, 91 */
/* ----------		G E T   F I L L    M O D E	-------------
    Map path fill mode to the one expected by the tile handler
   ------------------------------------------------------------------ */
int32	type_GetFillMode(pathmode)
int32	pathmode;
{
	switch ((int)pathmode) {
	case path_EOFILL:	return(tile_EOFILL);
	case path_NZFILL:	return(tile_NZFILL);
	default:		return(tile_NOFILL);
	}
}

/*------------------------------------------------------------
    Process one arc segment (a line, conic or a bezier) to
    generate Marks on the current tile to be later filled.
*/
extern	bool	    tile_NeedTrivialReject;
extern	bbox_iBBox  tile_bbox;	    	/* bounding box for tile */

void type_ProcessArc(type_path)
path_handler	*type_path;
{
	arc_frSegment   arcSeg, *arc;
	bbox_iBBox  *tbbox;

	arc = &arcSeg;
	tbbox = &tile_bbox;
	while ((*type_path->NextSubpath)()) {
    	    tile_StartContour();
    	    while ((*type_path->NextArc)(arc)) {
		arc->shift = type_path->LShift;		/* initial shifting */
		arc->bbox.lox = arc->bbox.loy = 0;	/* initially no displaycement */
		arc_GetArcBbox(arc);		/* get bounding box of the arc */
		if (tile_NeedTrivialReject && (arc->bbox.lox > tbbox->hix ||
		    arc->bbox.loy > tbbox->hiy || arc->bbox.hiy < tbbox->loy))
			continue;	    /* trivial_reject and skip based on bbox */
		switch(arc->type){
		    case arc_LINETYPE:	    arc_ProcessLine(arc);   break;
		    case arc_CONICTYPE:	    arc_ProcessConic(arc);  break;
		    case arc_BEZIERTYPE:    arc_ProcessBezier(arc);	
		}
	    }
    	    tile_EndContour();
	}
}

/* -----------    	   T Y P E   S C A L E R    -----------

    NextContour:
    If there is another contour, make it current and return TRUE; otherwise
    return FALSE. The first call after <InitAccess> or <RestartAccess>
    makes the first contour the current one.

    NextArc:
    If there is another arc in the current contour, place it in <*arcp> and
    return TRUE; otherwise return FALSE. The first call after <NextContour>
    retrieves the first arc of the current contour.

    MakeBitmap:
    Transform the current character using the current transformation and
    generate a bitmap defined by <mem>. If only an outline of the
    character is required set <outline> to TRUE otherwise set it to FALSE.

--------------------------------------------------------------------- 
*/

bool	type_NextContour()
{
	return((*type_path->NextSubpath)());
}

bool	type_NextArc(arcp)
arc_dArc	*arcp;
{
	arc_frSegment	frarc;
	float		factor;

	if (!(*type_path->NextArc)(&frarc))
		return(FALSE);

	arcp->type = frarc.type;
	pair_Convert16FixedToDouble(&arcp->a,&frarc.a);
	pair_Convert16FixedToDouble(&arcp->b,&frarc.b);
	pair_Convert16FixedToDouble(&arcp->c,&frarc.c);
	pair_Convert16FixedToDouble(&arcp->d,&frarc.d);
	arcp->sh = floatfr(frarc.sh);

	if (type_path->LShift != 0) {	
		factor = (float)(1 << type_path->LShift);
		pair_XYScale(&arcp->a,&arcp->a,factor);
		pair_XYScale(&arcp->b,&arcp->b,factor);
		pair_XYScale(&arcp->c,&arcp->c,factor);
		pair_XYScale(&arcp->d,&arcp->d,factor);
	}

	return(TRUE);
}

void    type_MakeBitmap(mem,outline)
    type_memory     *mem;
    bool            outline;
{
    Ruint32         *tile, *bitmap, *btmp0, *btmp1;
    Rint32          height, width, j, k;
    pair_iXY        tileorigin, *origin;
    int32           mem_hix, mem_widthinlong;
    int32           filltype, fdusttype;
    int32           tileinc, bitmapinc;

    
    /*  Process the path for each tile touched by the given memory */

/* edm Jun 20, 91 */
    filltype =	outline ?
			tile_NOFILL :
			type_GetFillMode((*type_path->GetFillMode)());
    fdusttype = (outline || type_fillandstroke) ?
			tile_STROKE1 :
			type_GetFDustType((*type_path->GetDustControl)());
/**/
    
    mem_widthinlong = mem->width>>5;
    mem_hix = mem->origin.x + mem->width;
    origin = &tileorigin;
    origin->y = mem->origin.y + mem->height;
    btmp0 = mem->bitmap;
    height = tile_BITDIMENSION;
    while (origin->y > mem->origin.y) {
        origin->x = mem->origin.x;
        origin->y -= tile_BITDIMENSION;
        if ( origin->y < mem->origin.y ) 
            height = tile_BITDIMENSION - mem->origin.y + origin->y;
        /* position the bitmap pointer given the tile position */
        btmp1 = btmp0;
        width = tile_LONGWORDDIMENSION;
        tileinc = 0;
        bitmapinc = mem_widthinlong - width;
        while ( origin->x < mem_hix) {
            tile_InitandAllocate(origin, filltype, fdusttype);
            type_ProcessArc(type_path);
            origin->x += tile_BITDIMENSION;
            bitmap = btmp1;
            /* fill bitmap iff tile is not empty */
            if ( (tile = tile_FillTile()) != NULL ) {
                if (origin->x > mem_hix) {
                    tileinc = (origin->x - mem_hix)/32;
                    width = tile_LONGWORDDIMENSION - tileinc;
                    bitmapinc = mem_widthinlong - width;
                }
                for (k=height; k>0; k--) {
                    for (j=width; j>0; j--) 
                        *bitmap++ |= *tile++;
                    tile  += tileinc;
                    bitmap += bitmapinc;
                }
            }
            (*type_path->RestartTraversal)();
            btmp1 += tile_LONGWORDDIMENSION;
        }
        btmp0 += tile_BITDIMENSION * mem_widthinlong;
    }
}

/*
--------------------------------------------------------------------
           S E T  C A C H E  L I M I T
--------------------------------------------------------------------
*/                       
void    type_SetCacheLimit(limit)
int32   limit;
{
        f3_SetCacheLimit(limit);
}


/*  -----------    	   B O O T  I N I T	-----------
    Boot time initialization for typescaler
    Returns FALSE if typescaler can not initialize
    under current configuration;
--------------------------------------------------------------------- 
*/
bool	type_BootInit()
{
	trans_Identity(&type_trans);
	type_path = &f3_handler;
	type_pixelratio = 1.0;
	type_fillandstroke = false;

	if ( ! f3_PathInitialize() )
	    return(FALSE);
	tile_BootInit();
	return(TRUE);
}


/*
---------------------------------------------------------------------
			E R R O R
--------------------------------------------------------------------- 
*/
int32	type_Error()
{
	return (f3_ExtError());
}
