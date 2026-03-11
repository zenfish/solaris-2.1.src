#ident "@(#)tile.c	23.7 91/07/06 LIBFOLIO SMI"

/* from tile.c 2.7 90/03/22 */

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


#include	<server/server.h>
#include	<portable/portable.h>
#include	<portable/c_varieties.h>
#include	<server/osi.h>  

#ifdef COMMENT

    IMPLEMENTATION:

    TILE TYPES:
    ----------
    An intermediate representation of the tile, where each pixel is
    represented by a byte is stored in the <WorkArray>. The EOFILL,
    NZFILL and STROKE1 operations are performed on this array only.
    A byte/pixel is necessary for the NZFILL where the winding count
    is any positive or non-positive number (hopefully in the -128 to
    +128 range). Using the same tile representation for the EOFILL and
    STROKE1 operations help to keep most of the marking code common
    as well as to speed the process (at the expense of memory as usual) 
    since no bit compaction overhead is used while marking.

    The client, however, is returned a tile where each pixel is represented
    by a bit. This <FinalArray> is created by the <FillTile> function
    called after all the marking is completed. In this last stage, the 
    <WorkArray> is scan filled for the cases of EOFILL or NZFILL and the
    result is ORed with the <FDH & FDV> if "floobie dust" control is used.
    The final is result is compacted from a byte/pixel representation
    to a bit/pixel representation in the <FinalArray>. The filling, ORing
    and compaction operations are all performed on the fly w/o any 
    intermediate storage.

    MARKING:
    -------
    The same marking operations are used for EOFILL and NZFILL for the
    stated purpose of keeping the code common. The upward mark is <+1>
    and downward mark is <-1>.  The distinction between EOFILL and
    NZFILL comes into play in the filling stage.  For EOFILL a mark
    is assumed to be present if the pixel location has an ODD count.
    For the NZFILL case, a mark is present if the count is NONZERO.

    The mark for STROKE1 and the "floobie dust" control operations is
    direction independent and simply represented by a <1> at the
    current pixel location.

    THE ACTIVE BAND:
    ---------------
    The marking operations keep track of an active band in the tile
    where pixels may be turned on.  Maintaining an active band is
    simply a performance decision to speed up the clearing stages 
    for the next set of tile operations.

    <AllocateTile> <FillTile>
    -----------------------------------------
    These client interfaces are straightforward and explained in
    the respective routines below.

    <MarkTile>
    ----------
    The Marking operations are more complex. The complexity is simply due to
    the different marking positions and the boundary conditions when
    the same path is traveled using different modes.(see tile.h for
    some "marking" examples).

#endif /*COMMENT*/

#include "cdefs.h"
#include "common.h"
#include "rmbuffer.h"
#include "tile.h"

#ifdef DEBUGLEVEL2
#include "showtile.h"
#endif /*DEBUGLEVEL2*/

#ifdef DEBUG
int32	tile_debug;
#endif /*DEBUG*/

#define tile_NULL   0	
#define tile_UP	    1
#define tile_DOWN   2
#define tile_RIGHT  3
#define tile_LEFT   4

/* -----------  P O S I T I O N   D E F I N I T I O N S -------------- */  
#define MEMHEIGHT	    ((int32)(tile_BITDIMENSION+4))
#define MEMWIDTHINBYTES	    ((int32)(tile_BYTETILEWIDTHINBYTES+4))
#define MEMWIDTHINLONGS	    ((int32)(tile_BYTETILEWIDTHINLONGS+1))
#define MEMAREAINLONGS	    ((int32)(MEMHEIGHT * MEMWIDTHINLONGS))
#define tile_FLOOR 1

#define FDHptr(x,y)		(FDHmptr[y]+ x)
#define FDVptr(x,y)		(FDVmptr[y]+ x)
#define WorkArrayPtr(x,y)	(WRKmptr[y]+ x)
#define FinalArrayPtr(y)  (FinalArray + (tbox->hiy - (y))*tile_BITTILEWIDTHINLONGS)

uint32		FinalArray[tile_BITTILEAREAINLONGS];	/* BIT TILE */
int32		WorkArray[MEMAREAINLONGS];		/* BYTE TILE (INT32 ALIGNED) */
int32		FDHorMem[MEMAREAINLONGS];   
int32		FDVerMem[MEMAREAINLONGS];   
int8		*WRKmptr[MEMHEIGHT], *FDHmptr[MEMHEIGHT], *FDVmptr[MEMHEIGHT];

int32   	tile_filltype;   	/* see tile.h types */
int32   	tile_fdusttype;    	/* see tile.h for types */
bbox_iBBox	tile_bbox;	    	/* bounding box for tile */
bbox_iBBox	tile_rmbbox;	    	/* bounding box for rook move */
int32		activeband_hiy;		/* bounding for active region */
int32		activeband_loy;		
bool    	tile_empty;	    	/* true if tile is empty */
bool		tile_NeedTrivialReject;
void null_proc() {}
void (*MarkTile_proc)();    
/* ----------- S T A T E   D E F I N I T I O N S ----------- */  
typedef struct {
    bool    	start;	    	/* TRUE: contour was started */
    int32	x, y;	    	/* current X,Y, position */
    int32	dir;   	    	/* current direction one of the above*/
    int32	endp; 	    	/* number of moves in current direction */
    int32   	firstx, firsty,	firstdir, firstendp; 	/* for first segment */
} tile_moveState;

tile_moveState	tile_mstate;

/* -------------  C L E A N   U P   ------------- */
    
static void ClearLongArray( lp, size )
    Rint32   *lp;
    Rint32  size;
{
	while (size-- > 0) *lp ++ =0;
}

/* -----------  B O O T   I N I T  ---------------- */
void	tile_BootInit( )
{

    Rint32	j;
    int8	*Wptr, *Uptr, *Vptr;
#ifdef DEBUG
    tile_debug = FALSE;
#endif /*DEBUG*/
    /* clear tile arrays */
    ClearLongArray(FinalArray, tile_BITTILEAREAINLONGS);
    ClearLongArray(WorkArray,	MEMAREAINLONGS);
    ClearLongArray(FDHorMem,	MEMAREAINLONGS);
    ClearLongArray(FDVerMem,	MEMAREAINLONGS);
    Wptr = (int8 *)WorkArray;   
    Uptr = (int8 *)FDHorMem;    
    Vptr = (int8 *)FDVerMem;
    for (j=0; j<MEMHEIGHT; j++) {
	WRKmptr[j] = Wptr;	 FDHmptr[j] = Uptr;	    FDVmptr[j] = Vptr;
	Wptr += MEMWIDTHINBYTES; Uptr += MEMWIDTHINBYTES;   Vptr += MEMWIDTHINBYTES;
    }
    tile_empty = TRUE;
}

/* -------------- A L L O C A T  E   T I L E --------------
    Allocates a new tile given a position and marking/filling modes.
    <*origin> is the lower left corner of tile in GRID coordinates.
    <filltype> is one of even-odd fill, non-zero winding fill or
    	    	one pixel stroke
    <fdusttype> is one of no floobiedust control, righthanded or
    	     	lefthanded floobie dust control
*/

static void tile_SimpleFill();
static void tile_FillAndFdust();

void	tile_InitandAllocate(origin, filltype, fdusttype)
    pair_iXY	*origin;
    int32   	filltype, fdusttype;
{
    Rint32   	*lp, size, hiy, height;
    bbox_iBBox	*tbox;

    tile_filltype = filltype;
    tile_fdusttype = fdusttype;
    if ( fdusttype == tile_RIGHTFDUST || fdusttype == tile_LEFTFDUST ) 
	    { MarkTile_proc = tile_FillAndFdust; tile_NeedTrivialReject = FALSE;}
    else    { MarkTile_proc = tile_SimpleFill; tile_NeedTrivialReject = TRUE;}
	

    tbox = & tile_bbox;
    hiy = activeband_hiy; 
    if (tile_empty) {
	tile_rmbbox.lox = tile_rmbbox.loy = tile_FLOOR;
	tile_rmbbox.hix = tile_rmbbox.hiy = tile_BITDIMENSION + tile_FLOOR;
    } else { /* tile not empty */
	height = hiy - activeband_loy;
	size = height * tile_BITTILEWIDTHINLONGS;
	lp = (int32 *) FinalArrayPtr(hiy);	
	ClearLongArray(lp, size);
	/* remember to clear the bands above AND below the the tile */
	size = (height + 2) * MEMWIDTHINLONGS;
	hiy = (tbox->hiy - hiy) * MEMWIDTHINLONGS;
	lp = (int32 *) (WorkArray + hiy);	ClearLongArray(lp, size);
	lp = (int32 *) (FDHorMem + hiy);	ClearLongArray(lp, size);
	lp = (int32 *) (FDVerMem + hiy);	ClearLongArray(lp, size);
    } 
    tbox->lox = origin->x;	/* update new tile bounding box */
    tbox->loy = origin->y;
    tbox->hix = tbox->lox + tile_BITDIMENSION;
    tbox->hiy = tbox->loy + tile_BITDIMENSION;
    activeband_hiy = tbox->loy;	
    activeband_loy = tbox->hiy;
    tile_empty = TRUE;

#ifdef DEBUGLEVEL2
    if ( tile_debug) {
    	if (stile_display != stile_NULLTILE)
    	    stile_ShowTileGrid( origin,tile_BITDIMENSION,tile_BITDIMENSION );
    }
#endif /*DEBUGLEVEL2*/
} 

/* -----------    	STROKE1   M A R K ----------- 
This routine Marks the WorkArray for EOfill/NZfill, 
and/or mark the FDHmem for single pixel STROKE1.
The filltype can be EOFILL, NZFILL, or NOFILL if stroking only
fdust_type can be RIGHT or LEFT FDUST, or NOFDUST if filling only.
There is no difference in marking for EOfill or NZfill.
There is difference in marking FDHmem for STROKE only, or FillAndStroke.
Elbow pixels ares eliminated when STROKE only,
No elbow pixels elimination in X when FillAndStroke to avoid gaps
*/

static void S1Mark()
{
    register	tile_moveState  *ms;
    Rint32	low, low0, high, x, y;
    Rint8	*bp;
    bbox_iBBox	*tbox;

    tbox = & tile_rmbbox;
    ms = &tile_mstate;    x = ms->x;   y=ms->y;
    if (ms->dir == tile_UP || ms->dir == tile_DOWN)
	goto y_moves;
	if ( tile_fdusttype == tile_NOFDUST) return;
	if (y < tile_FLOOR || y > tbox->hiy) return;
	if (ms->dir == tile_RIGHT) { low = x;  high = ms->endp; } 
	else { high = x; low = ms->endp;	}
	if ( low >= tbox->hix || high <= tile_FLOOR) return;
	    /* eliminate elbow pixel only when stroke only mode ; */
	if (tile_filltype==tile_NOFILL) {
	    if (ms->firstdir == tile_UP || ms->firstdir == tile_DOWN)	++low; 
	    else if (ms->dir == tile_LEFT) ++high; 
	}
	if (low < tile_FLOOR )	low = tile_FLOOR;
	if ( high > tbox->hix )	high = tbox->hix;
	bp = FDHptr(low, y); 
	while(low ++ < high)
	    *bp ++ = 1;
	return;
    y_moves:
	if (x > tbox->hix) return;
	if (ms->dir == tile_UP) 
	    { high = y; low = ms->endp; }
	else 
	    { low = y; high = ms->endp;}
	if ( high <= tile_FLOOR || low >= tbox->hiy) return;
	if ( low < tile_FLOOR) low = tile_FLOOR;
	low0 = low;
	if ( high > tbox->hiy )   high = tbox->hiy;
	if ( x >= tile_FLOOR && tile_fdusttype != tile_NOFDUST) {
	    bp = FDHptr(x, low);	/* stroke when ms->x >= lox */
	    while(low ++ < high) {
		*bp = 1;    bp += MEMWIDTHINBYTES;
	    }	    	    
	} 
	if ( tile_filltype == tile_NOFILL) return;
	if ( x < tile_FLOOR)    x = tile_FLOOR;
	bp = WorkArrayPtr(x, low0); 
	if (ms->dir == tile_UP) while (low0 ++ < high) {
	    ++(*bp);   bp += MEMWIDTHINBYTES;
	} else while (low0 ++ < high) {
	    --(*bp);   bp += MEMWIDTHINBYTES;
	}
}

/* -----------    	F D U S T   M A R K ----------- 
This routine Marks the WorkArray for EOfill/NZfill, and 
mark the FDHmem and FDVmem for floobie dust 
The routine assumes the filltype=EOFILL/NZFILL, fdust_type=RIGHT/LEFTFDUST
There is no difference in marking the WorkArray for EOfill or NZfill.
There is difference in marking the FDmem for RIGHT or LEFT FDUST
*/
static void FDMark()
{
    register	tile_moveState  *ms;
    Rint32	low, low0, high, x, rmlength, fdust_righthanded;
    Rint8	*bp,	*np;
    bbox_iBBox	*tbox;

    tbox = & tile_rmbbox;
    ms = &tile_mstate;    x = ms->x;
    fdust_righthanded = (tile_fdusttype == tile_RIGHTFDUST);
    if (ms->dir == tile_UP || ms->dir == tile_DOWN)
	goto y_moves;
	if (ms->y < tile_FLOOR || ms->y > tbox->hiy) return;
	if (ms->dir == tile_RIGHT)
	    { low = x; high = ms->endp;}
	else
	    { high = x; low = ms->endp; fdust_righthanded = ! fdust_righthanded;}
	if (high <= tile_FLOOR || low >= tbox->hix) return;
	rmlength = high - low;	if (rmlength > 255 ) rmlength = 255;
	if (low < tile_FLOOR ) low = tile_FLOOR;
	if (high > tbox->hix) high = tbox->hix;
	if (fdust_righthanded) {
	    bp = FDHptr( low, ms->y);    np = bp - MEMWIDTHINBYTES;
    	} else {
	    np = FDHptr( low, ms->y);    bp = np - MEMWIDTHINBYTES;
    	}
	while(low ++ < high) {
    	    if (rmlength > *np) {
    	    	*bp++ = rmlength;	*np++ = 0;
	    } else {
    	    	*bp++ = 0; 	    	np++;
    	    }
    	}
	return;
    y_moves:
	if (x > tbox->hix) return;
	if (ms->dir ==tile_UP) 
	    { high = ms->y; low = ms->endp;}
	else 
	    { low = ms->y; high = ms->endp; fdust_righthanded = ! fdust_righthanded;}
	if (high <= tile_FLOOR || low >= tbox->hiy) return;
	rmlength = high - low;	if (rmlength > 255 ) rmlength = 255;
	if (low < tile_FLOOR) low = tile_FLOOR;	
	low0 = low;
	if (high > tbox->hiy) high = tbox->hiy;
	if (x < tile_FLOOR ) 
	    { x = tile_FLOOR;	goto fill_only; }
    	if (fdust_righthanded) 
	    { bp = FDVptr( x, low);  	np = bp-1;}
    	else 
    	    { np = FDVptr( x, low);  	bp = np-1;}
	while(low++ < high) {			    /* performing fdust mode */
	    if (rmlength > *np) {
    	    	*bp = rmlength;    	    	*np = 0;
    	    } else 
    	    	*bp = 0;
	    bp += MEMWIDTHINBYTES;    np += MEMWIDTHINBYTES;
    	}
    fill_only:
	bp = WorkArrayPtr(x, low0);	    /* performing fill mode */
	if (ms->dir == tile_UP) while (low0 ++ < high) {
	    ++(*bp);   bp += MEMWIDTHINBYTES;
	} else while (low0 ++ < high) {
	    --(*bp);   bp += MEMWIDTHINBYTES;
	}
}

/* ---------- 	F D U S T   S T A R T   C O N T O U R  ---------- */
void	tile_StartContour()
{
    	tile_mstate.start = TRUE;
	tile_mstate.firstdir = tile_NULL;
}

/* ---------- F D U S T   E N D   C O N T O U R ---------- */
void	tile_EndContour()
{
    	if (tile_mstate.start) return;
	if ( tile_mstate.dir != tile_mstate.firstdir) {
    		FDMark();
    		tile_mstate.x = tile_mstate.firstx; 
    		tile_mstate.y = tile_mstate.firsty;
    		tile_mstate.dir = tile_mstate.firstdir;
    	}
	tile_mstate.endp = tile_mstate.firstendp;
	FDMark();
}

/* ------------  	F D U S T   M A R K  ------------ */

static void tile_FillAndFdust(dir, xstart, ystart, endp )
    int32   dir, xstart, ystart, endp;
{
    register tile_moveState  *ms;

    ms = &tile_mstate;
    if (ms->start) {
	if (ms->firstdir == tile_NULL) {
	    ms->firstx = xstart;    ms->firsty = ystart;
    	    ms->firstdir = dir;	    ms->firstendp = endp;
	} else {
	    if ( dir == ms->firstdir)
		ms->firstendp = endp;
	    else {
		ms->start = FALSE;
		ms->x = xstart;	    ms->y = ystart;
		ms->dir = dir;	    ms->endp = endp;
	    }
	}
    } else {
	if ( dir != ms->dir) {
	    FDMark();
	    ms->x = xstart;	ms->y = ystart;    ms->dir = dir;
	}	
	ms->endp = endp;
    }
}

static void tile_SimpleFill(dir, xstart, ystart, endp )
    int32   dir, xstart, ystart, endp;
{
	register tile_moveState  *ms;
	/* Warning not to set this flag off ms->start = FALSE; 
	   to prevent tile_EndContour() being executed */
	ms = &tile_mstate;
	ms->x = xstart;	    ms->y = ystart;
	ms->dir = dir;	    ms->endp = endp;	
	S1Mark();
	ms->firstdir = dir;
}

void	tile_MarkTile( bhdl,  rm_begpt, rm_endpt, xdisp, ydisp)
    rm_bufferHandle 	bhdl;
    pair_iXY		*rm_begpt, *rm_endpt;
    int32		xdisp, ydisp;
{ 
    Rbyte    	*movesp, oldmove, newmove;
    Rint32	endp, xpos, ypos, xdir, ydir;

/* DEBUGLEVEL2
#ifdef DEBUGLEVEL2
    if (tile_debug)
    	stile_ShowRMSequence( bhdl );
#endif 
*/
    xpos = rm_begpt->x;    ypos = rm_begpt->y;   endp = rm_endpt->y;    
    xdir = ( xpos > rm_endpt->x ) ? tile_LEFT : tile_RIGHT;
    xpos += xdisp; ypos +=ydisp;  endp += ydisp;   /* global displacement */
    /*    UpdateActiveBand in between ypos, bhdl->endpos.y */
    tile_empty = FALSE;
    if (ypos > endp)	{   
	if (activeband_hiy < ypos) activeband_hiy = ypos; 	
	if (activeband_loy > endp) activeband_loy = endp;
	ydir = tile_DOWN;
    } else {   
	if (activeband_hiy < endp) activeband_hiy = endp;
	if (activeband_loy > ypos) activeband_loy = ypos; 
	ydir = tile_UP;
    }

    /* transform the coordinate so the upper left corner <lox, hiy> map directly to
	<1,1> of the memory space to reduce the transformation per innerloop
	x' = x - tile_bbox.lox + 1;    y' = tile_bbox.hiy -y + 1;
    */
    xpos = xpos - tile_bbox.lox + 1;    ypos = tile_bbox.hiy -ypos + 1;
    movesp = rm_InitMovesp(bhdl);	oldmove = rm_GetMove(movesp);
    while (oldmove != rm_FINISHED)  {
	endp = 1;
	while ( (newmove = rm_GetMove(movesp)) == oldmove) ++endp;
	if (oldmove == rm_XMOVE){
	    endp = (xdir == tile_RIGHT) ? (xpos + endp) : (xpos -endp);
	    MarkTile_proc( xdir, xpos, ypos, endp);    
	    xpos = endp;
	} else {
	    endp = (ydir == tile_UP) ? (ypos - endp) : (ypos + endp);
	    MarkTile_proc( ydir, xpos, ypos, endp);   
	    ypos = endp;
	}
	oldmove = newmove;
    } 
}    

/* ------------ T I L E    F I L L E R   D E F I N I T I O N S ------------ 
    Implicit declarations for the macros below
    Rint8   	<*sourcep>  	    pointer to work array 
    Rint8   	<*FDHp>  	    pointer to floobie dust array
    Ruint32   	<*destptr>  	    pointer to final array 
    Ruint32  	<dest>  	    32 bit final pattern
    Ruint32  	<bitpos>  	    one bit position in 32 bit word
    Rint8   	<prevstate> 	    previous state for filling next element 
*/

#define EOTest		    (prevstate ^= (*sourcep++ & 0x1))	/* EOfill */
#define NZTest		    (prevstate += *sourcep++)		/* NZfill */
#define S1Test		    (*FDHp++)				/* stroke */
#define EOFDTest	    (*FDHp++ | *FDVp++ | (EOTest))	/* EOfill and FD */
#define NZFDTest	    (*FDHp++ | *FDVp++ | (NZTest))	/* NZfill and FD */

#define tile_FillWord(BitTest)   {					\
		prevstate=0;						\
		width = tile_BITTILEWIDTHINLONGS;			\
		while (width-- > 0) {					\
		    dest = 0;						\
		    bitpos = 020000000000;				\
		    do {						\
			if (BitTest) dest |= bitpos;			\
		    } while (bitpos = bitpos >> 1 ); 			\
		    *destptr++ = dest;					\
		}							\
}


/* --------------       F I L L   T I L E    (MAIN)     ------------------
    The final tile is represented by
    an array of unsigned 32 bit integers of width tile_BITTILEWIDTHINLONGS. 
    This final tile is represented using MEMORY coordinates where each bit 
    represents one pixel in the tile.
    Returns a pointer to the final tile.
    Returns NULL if tile is empty

    IMPLEMENTATION:
    The tile filler operates on a horizontal band of the tile 
    "the active band" where previous marking operations may have affected
    the tile.  Information from the <WorkArray> for EOFILL, NZFILL an STROKE1
    marking operations is combined if necessary with information from the
    floobiedust array <FDhmem><FDvmem> and compacted to represent the 
    <FinalArray> where each bit represents a pixel.

    The scan filling operations (for EOFILL and NZFILL) as well as the OR'ing
    for floobie dust information and the compaction from  a byte/pixel to
    a bit/pixel representation are done on the fly on an 32 pixel at a time basis.
*/

uint32 	*tile_FillTile()
{

    Rint8    	*sourcep, *FDHp, *FDVp, prevstate;
    Ruint32  	dest, bitpos, *destptr;
    Rint32    	width, height;
    bbox_iBBox	*tbox;

    if (tile_empty)
		    return(NULL);
    /* streght the band down by one pixel height to cover stroking */
    -- activeband_loy;  
    tbox = &tile_bbox;
    /* clip the band up and down by tile_bbox hiy and low */
    if (activeband_hiy > tile_bbox.hiy) activeband_hiy = tbox->hiy;
    if (activeband_loy < tile_bbox.loy) activeband_loy = tbox->loy;	
    destptr = (uint32 *) FinalArrayPtr( activeband_hiy);
    height = (tbox->hiy - activeband_hiy +1);
    sourcep = (int8 *) WRKmptr[ height ] + 1;
    FDHp    = (int8 *) FDHmptr[ height ] + 1;
    FDVp    = (int8 *) FDVmptr[ height ] + 1;
    height = activeband_hiy  - activeband_loy;
    if ( tile_filltype == tile_NZFILL) { 
	if (tile_fdusttype != tile_NOFDUST)
		    while (height-- > 0) {
			tile_FillWord(NZFDTest);    /* NZfill and (FDust or STROKE) */
			sourcep +=4;
			FDHp += 4;
			FDVp += 4;
		    }
	else	    while (height-- > 0) {  
			tile_FillWord(NZTest);	    /* NZfill only */
			sourcep +=4;
		    }
    } if ( tile_filltype == tile_EOFILL) { 
	if (tile_fdusttype != tile_NOFDUST)	    
		    while (height-- > 0) {	    /* EOfill and (FDust or STROKE) */
			tile_FillWord(EOFDTest);
			sourcep +=4;
			FDHp += 4;
			FDVp += 4;
		    }
	else	    while (height-- > 0) {	    /* EOfill only */
			tile_FillWord(EOTest);
			sourcep +=4;
		    }
    } else	    while (height-- > 0) {	    /* STROKE only */
			tile_FillWord(S1Test);
			FDHp += 4;
		    }

#ifdef DEBUGLEVEL2
    if (tile_debug) {
    	    stile_ShowTile( );
    }
#endif /*DEBUGLEVEL2*/

    return(&FinalArray[0]);
}
