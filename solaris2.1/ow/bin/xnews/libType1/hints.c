#ident "@(#)hints.c	1.2 92/01/31	LIBTYPE1 SMI"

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

#include	<math.h>
#include	<stdio.h>

#include	<Core/core.h>
#include	<folio/cdefs.h>
#include	<folio/gdefs.h>
#include	<folio/frmath.h>

#include	"t1font.h"
#include	"interpst.h"
#include	"hints.h"


/*
This file deals with the hint interpretation. The process is a two
step affair, where the font-wide information is used to affect
the stem definitions and the stem definitions affect how the
character space coordinates get transformed into raster space
coordinates.
*/


/*----------------------------------------------------------------
		MISCELLANEOUS JUNK
----------------------------------------------------------------*/


/*
Pair of (character-space, raster-space> coordinates that correspond
to each other. A collection of these is used in lieu of a transformation
to map character space coordinates to user space coordinates. 
*/

typedef	struct {
	int32	chsp;	/* char space coordinate */
	fract	rssp;	/* corresponding raster space coordinate */
} t1_TYP2xf;


#define	t1_FRHUGE	((int32)FRHUGE/4)
#define	t1_FRHUGENEG	((int32)FRHUGENEG/4)
#define	t1_INTHUGE	((int32)0x7fffffff/4)
#define	t1_INTHUGENEG	((int32)0x80000000/4)

t1_TYP2xf	_RGT = { t1_INTHUGE, t1_FRHUGE },
		_LFT = { t1_INTHUGENEG, t1_FRHUGENEG };


/*
A couple of useful tests and operations on fract quantities
*/

#define	frisodd(x)	((x) & FRONE)
#define	frhlfrnd(x)	(frround((x)-FRHALF)+FRHALF)


/*----------------------------------------------------------------
		FONT-WIDE STEM WIDTH ADJUSTEMENT
----------------------------------------------------------------*/

/*
The discussion below is largely theoretical for a simple reason. Even
though the Type1 Font Format describes data that can be used to control
stem widths in a font-wide basis, none of the Type1 fonts that I have seen 
actually specify anything but a skeleton of the data.

The data provided by the Type1 font consists of a collection of stem 
widths in character space, with one of the values being "the dominant" 
stem width. Stem widths should be integers in raster space, so each of 
the widths given should be associated to an integer in raster units.

The obvious way to perform this association is to scale the character
space width and round the result. As the scale becomes smaller and smaller
and one has fewer and fewer integers to work with, one may want to do
something more intelligent such as clustering the character space widths
around raster values. 

The following routine reads the font data and creates the approrpiate
data structures to adjust stem widths (see below).
*/


static
t1_TYP2xf	DHstem,
		DVstem;

static
void t1_InitStemAdjustment()
{
	t1_TYPIState	*s = &t1_InterpState;
	DHstem.chsp = round(s->font->stdhw);
	DHstem.rssp = frround( DHstem.chsp * s->scaley );
	if ( (DHstem.rssp < FRONE) && (DHstem.chsp != 0) ) 
		DHstem.rssp = FRONE;
	DVstem.chsp = round(s->font->stdvw);
	DVstem.rssp = frround( DVstem.chsp * s->scalex );
	if ( (DVstem.rssp < FRONE) && (DVstem.chsp != 0) ) 
		DVstem.rssp = FRONE;
}


/*
Stem Width Adjustment consists of turning a character space width into
a raster space width. The trick is that the raster space  width has to 
be an integer.

This is done using the pairs of coordinates computed from the font
stem data. If the width (in character units) of the stem being adjusted
is in the list, then its associated raster value (the width in raster 
units) should be used. If it is not, then something sensible 
should be done: for example, the raster width should be obtained by 
interpolation between the raster values for the character space widths 
that bracket its width in character space, or the difference between the 
character space stem width and the nearest character space width in the 
table should be scaled, rounded, and added to the raster width that
correcponds to the nearest character space width.

Because no Type 1 font that I have ever seen specifies anything but the 
"dominant" width, it is hard to say what ATM does with this data. I
have chosen to more or less ignore the whole issue and simply transform
and round the difference between the stem width and the dominat width
and add the result to the dominant width in raster units to compute the
stem width in raster units.

*/


/*
Adjustment of stem widths using the above structures. Returns
the stem width in raster units. It should be an integer expressed
as a fract
*/


static
fract t1_AdjustStemWidth( width, forcebold, hor )
int32	width;		/* in character units */
bool	forcebold,	/* TRUE iff one-pixel-wide stems are to be avoided */
	hor;		/* TRUE iff horizontal */
{
	t1_TYPIState	*s = &t1_InterpState;
	fract		tmp,
			delta;
	if ( hor ) {
		delta = s->scaley * (width - DHstem.chsp);
		tmp = DHstem.rssp + frround( delta );
	} else {
		delta = s->scalex * (width - DVstem.chsp);
		tmp = DVstem.rssp + frround( delta );
	}
	if ( tmp < FRONE ) 
		tmp = FRONE;
	if ( tmp == FRONE ) 
		return( forcebold ? FR2 : FRONE );
	else
		return( tmp );
}


#define	t1_AdjustHStemWidth(w,f)	t1_AdjustStemWidth(w,f,TRUE)
#define	t1_AdjustVStemWidth(w,f)	t1_AdjustStemWidth(w,f,FALSE)


/*----------------------------------------------------------------
		FONT-WIDE VERTICAL ALIGNMENT
----------------------------------------------------------------*/

/*
This section uses the information in a font dictionary and a "nominal
scale" factor (from character to raster coordinates) to create the 
data structures used to execute horizontal stem definitions. The data 
structures are essentially two arrays of "alignment zones" one for "top
alignment zones" and the other for "bottom alignment zones". Each 
alignment zone consists of two values, a "flat" and an "overshoot", 
both expressed in character coordinates. These two values are taken
from the "BlueValues" and "OtherBlues" of the font definition, and
they plus plus the "BlueFuzz" value determine whether a given Y 
coordinate in character space is controlled by a particular alignment 
zone.

Alignment zones are used to transform the coordinates of horizontal 
stem definitions from character space into raster space in a special 
way. This is done by associating a raster space value with both the
flat and overshoot elements of a zone, which I will call "rflat" and
"rovershoot" respectively. If a Y coordinate is controlled 
by an alignment zone, then the values of "BlueScale" and "BlueShift" 
in the font definition determine whether the Y is converted to rflat 
or rraster or interpolated between the two values.

The top of stems are affected only by top alignment zones and the
bottom of stems by bottom alignment zones.

Thus the function of the alignment data is to convert a Y coordinate
in character space into a coordinate in raster space. The alignment
data is used to build the stem structure described below.
*/




t1_TYP2xf	TopZ[t1_BLUESZ + 2],
		BotZ[t1_OBLUESZ + 6];

int32		TopSz,
		BotSz;

bool		BScale;	/* are we over Adobe's BlueScale size limit? */
int32		BShift, /* Adobe's BlueShift */
		BFuzz;	/* Adobe's Blue Fuzz */
		


#define	t1_Apart(y1,y2)		(((y2)-(y1))>(2*BFuzz))


static
void	t1_ClearZones() 
{
	TopZ[3] = TopZ[2] = BotZ[3] = BotZ[2] = _RGT;
	TopZ[1] = TopZ[0] = BotZ[1] = BotZ[0] = _LFT;
	TopSz = BotSz = 4;
}


static
void	t1_AddZone( fst, sec, scale, pair, sz, top )
int32		fst,	/* character space coordinates of zone boundaries */
		sec;	/* assumes sec > fst */
fract		scale;	/* conversion to raster coordinates */
t1_TYP2xf	*pair;	/* array of <char, raster> coordinate pairs */
int32		*sz;	/* number of entries in the array */
bool		top;	/* TRUE iff a top zone */
{
	int32		cnt = *sz - 1;
	t1_TYP2xf	*tmp = pair + cnt;
	while ( cnt && (pair->chsp < sec) ) {
		pair += 2;
		cnt -= 2;
	}
	if ( t1_Apart( (pair-1)->chsp, fst ) && 
	     t1_Apart( sec, pair->chsp )  ) {
		/* in a properly constructed font this is always taken */
		do {
			*(tmp+2) = *tmp;
			tmp--;
		} while ( cnt-- );
		pair->chsp = fst;
		pair->rssp = frround( scale * fst );
		pair++;
		pair->chsp = sec;
		pair->rssp = frround( scale * sec );
		if ( !BScale ) {
			/* suppress overshoot */
			if ( top ) pair->rssp = (pair-1)->rssp;
			else (pair-1)->rssp = pair->rssp;
		}
		*sz = *sz + 2;
	}
}


#define	t1_AddTopZone(f,s,sc)	t1_AddZone(f,s,sc,&TopZ[0],&TopSz,TRUE)
#define	t1_AddBotZone(f,s,sc)	t1_AddZone(f,s,sc,&BotZ[0],&BotSz,FALSE)


#define	MINBLUESCALE	fractf(0.039625)


static
void t1_InitAlignments()
{
	t1_TYPIState	*s = &t1_InterpState;
	int32		cnt,
			*p;
	fract		sc = s->scaley;
	BFuzz = s->font->bluefuzz;
	BShift = s->font->blueshift;
	BScale = ( max( s->scalex, s->scaley ) >= MINBLUESCALE );
	t1_ClearZones();
	p = &(s->font->bluevalues[0]);
	cnt = (*p++) / 2;
	if ( cnt-- ) {
		t1_AddBotZone( *p, *(p+1), sc );
		p += 2;
		while ( cnt-- ) {
			t1_AddTopZone( *p, *(p+1), sc );
			p += 2;
		}
	}
	p = &(s->font->otherblues[0]);
	cnt = (*p++) / 2;
	while ( cnt-- ) {
		t1_AddBotZone( *p, *(p+1), sc );
		p += 2;
	}
}


/*
The following functions adjust a stem edge to the grid if it
falls in an appropriate alignment zone. The stem edge is represented
by a 2xf pair with the raster coordinate undefined and these
functions simply fill the rastre coordinate in. They return TRUE
if the edge falls in an alignment zone and FALSE otherwise.
*/
 
static
bool t1_AdjustTopEdge( edge, scale )
t1_TYP2xf	*edge;
fract		scale;
{
	t1_TYP2xf	*lo,
			*hi;
	if ( (TopSz < 4) )
		return( FALSE );
	hi = &TopZ[1];
	while ( (hi->chsp + BFuzz) < edge->chsp ) hi += 2;
	lo = hi - 1;
	if ( (lo->chsp - BFuzz) > edge->chsp ) 
		return( FALSE );
	if ( edge->chsp >= (lo->chsp + BShift) ) 
		edge->rssp = hi->rssp;
	else
		edge->rssp = lo->rssp + ((edge->chsp - lo->chsp) * scale);
	return( TRUE );
}


static
bool t1_AdjustBotEdge( edge, scale )
t1_TYP2xf	*edge;
fract		scale;
{
	t1_TYP2xf	*lo,
			*hi;
	if ( (BotSz < 4) )
		return( FALSE );
	hi = &BotZ[1];
	while ( (hi->chsp + BFuzz) < edge->chsp ) hi += 2;
	lo = hi - 1;
	if ( (lo->chsp - BFuzz) > edge->chsp ) 
		return( FALSE );
	if ( edge->chsp <= (hi->chsp - BShift) ) 
		edge->rssp = lo->rssp;
	else
		edge->rssp = hi->rssp + ((hi->chsp - edge->chsp) * scale);
	return( TRUE );
}


/*
Stem Adjustement is the process of creating two pairs of coordinates.
Each pair consists of the character space and raster space position
of one of the stem edges. The trick is that the raster space coordinates
of stem edges must be integers.

The adjustment happens as follows. For vertical stems or horizontal
stems with both edges outside of alignment zones, the stem width is
adjusted (see above) and then the edges are positioned so that the
center of the stem is displaced as little as possible from its
non-adjusted raster position.

For horizontal stems with one edge in an alignment zone, the width
is adjusted, the edge inthe alignment zone is positioned and the
position of the second edge is forced by these two numbers.

When a horizontal stem has two edges in alignment zones, the case is 
reduced to the previous one by selecting one of the edges to position
(more or less randomly).
*/



/*
Takes as input a stem represented by two 2fx pairs in which the
raster coordinates are undefined and fills the raster coordinates
in. 
*/

static
void t1_AdjustHStem( first, second, scale, force )
t1_TYP2xf	*first,	/* edge of the adjusted stem (bottom or left) */
		*second;/* edge of the stem (top or right) */
fract		scale;
bool		force;	/* TRUE iff one pixel stems not allowed */
{
	fract	tmp,
		rswidth;
	rswidth = t1_AdjustHStemWidth(second->chsp - first->chsp, force);
	if ( t1_AdjustTopEdge( second, scale ) )
		first->rssp = second->rssp - rswidth;
	else if ( t1_AdjustBotEdge( first, scale ) )
		second->rssp = first->rssp + rswidth;
	else {
		tmp = ( (first->chsp + second->chsp) * scale ) / 2;
		if ( frisodd( rswidth ) ) 
			tmp = frhlfrnd( tmp );
		else
			tmp = frround( tmp );
		rswidth /= 2;
		first->rssp = tmp - rswidth;
		second->rssp = tmp + rswidth;
	}
}


static
void t1_AdjustVStem( first, second, scale, force )
t1_TYP2xf	*first,	/* edge of the adjusted stem (bottom or left) */
		*second;/* edge of the stem (top or right) */
fract		scale;
bool		force;	/* TRUE iff one pixel stems not allowed */
{
	fract	tmp,
		rswidth;
	rswidth = t1_AdjustVStemWidth(second->chsp - first->chsp, force);
	tmp = ( (first->chsp + second->chsp) * scale ) / 2;
	if ( frisodd( rswidth ) ) 
		tmp = frhlfrnd( tmp );
	else
		tmp = frround( tmp );
	rswidth /= 2;
	first->rssp = tmp - rswidth;
	second->rssp = tmp + rswidth;
}


/*----------------------------------------------------------------
		PER-CHARACTER STEM STRUCTURE
----------------------------------------------------------------*/

/*
As a result of executing a character program, a path in character coordinate
space is generated. This path must be transformed into raster coordinates,
before being turned into a bitmap. It is during this transformation that
the "character level" hints are applied. This is done with the aid of
the "stem structures" -- one horizontal and one vertical -- described 
below.

The horizontal and vertical stem structures are identical except for
the method used to construct them: the horizontal structure is built
using the alignment structure described above, while the vertical
stem structure does not use the alignment data. After they have been
created they are undistinguishable.

A stem structure consists of an arbitrary number of stems. Each stem
has two "edges" which we call "first" and "second" (left and right 
respectively for vertical stems, bottom and top for horizontal).
Each edge has a pair of coordinates, a character space coordinate
and a raster space coordinate. These two pairs of coordinates for
each stem are created by the process of stem adjustment described
earlier. Stems do not overlap and must be separated by a distance 
of 2*BlueFuzz + 1 or more.
*/


/*
The horizontal and vertical stems. Represented much like the alignment
zones seen earlier.
*/


#define	t1_MXSTEMCNT	30

t1_TYP2xf	HorS[t1_MXSTEMCNT],
		VerS[t1_MXSTEMCNT];

int32		HorSz,
		VerSz;



void t1_NewStemStructure()
{
	HorS[3] = HorS[2] = VerS[3] = VerS[2] = _RGT;
	HorS[1] = HorS[0] = VerS[1] = VerS[0] = _LFT;
	HorSz = VerSz = 4;
}


static
void t1_InsertStem( first, second, hor )
t1_TYP2xf	first,
		second;
bool		hor;
{
	t1_TYP2xf	*p,
			*lst;
	int32		*cnt;
	if ( hor ) {
		p = &HorS[1];
		lst = &HorS[HorSz-1];
		cnt = &HorSz;
	} else {
		p = &VerS[1];
		lst = &VerS[VerSz-1];
		cnt = &VerSz;
	}
	while ( p->chsp < first.chsp ) p += 2;
	if ( (p-1)->chsp > second.chsp ) {
		/* a correct font will always take this branch */
		do {
			*(lst+2) = *lst;
			*(lst+1) = *(lst-1);
			lst -= 2;
		} while ( lst >= p );
		*p-- = second;
		*p = first;
		*cnt += 2;
	}
/*	t1_PrintStemInfo( stderr );
*/
}


void t1_NewStem( edge, width, hor )
int32	edge,	/* position of one edge of the stem in char units */
	width;	/* width of the stem in char units */
bool	hor;	/* TRUE iff a horizontal stem */
{
	t1_TYPIState	*s = &t1_InterpState;
	bool		forceb = s->font->forcebold;
	t1_TYP2xf	first,
			second;
	if ( width > 0 ) {
		first.chsp = edge;
		second.chsp = edge + width;
	} else {
		second.chsp = edge;
		first.chsp = edge + width;
	}
	if ( hor )
		t1_AdjustHStem( &first, &second, s->scaley, forceb );
	else
		t1_AdjustVStem( &first, &second, s->scalex, forceb );
	t1_InsertStem( &first, &second, hor );
}



/*
Returns TRUE iff it has to position the rightmost stem one
pixel further from 0 than normal to preserve the spacing
*/

bool t1_New3Stem( e1, w1, e2, w2, e3, w3, hor )
int32	e1, w1, e2, w2, e3, w3;
bool	hor;
{
	t1_TYPIState	*s = &t1_InterpState;
	bool		forceb = s->font->forcebold;
	t1_TYP2xf	s1f, s1s,
			s2f, s2s,
			s3f, s3s;
	fract		fdelta, 
			sdelta;
	bool		enlarged = FALSE;
	/* sort so <e1,w1> is the smallest stem and <e3,w3> the largest */
	if ( min( e2, e3 ) < e1 ) {
		int32	tmpe, tmpw;
		if ( e2 < e3 ) {
			tmpe = e2; tmpw = w2;
			e2 = e1; w2 = w1;
			e1 = tmpe; w1 = tmpw;
		} else {
			tmpe = e3; tmpw = w3;
			e3 = e1; w3 = w1;
			e1 = tmpe; w1 = tmpw;
		}
	}
	if ( e2 > e3 ) {
		int32	tmpe, tmpw;
		tmpe = e3; tmpw = w3;
		e3 = e2; w3 = w2;
		e2 = tmpe; w2 = tmpw;
	}
	if ( w1 > 0 ) {
		s1f.chsp = e1;	s1s.chsp = e1 + w1;
	} else {
		s1s.chsp = e1;	s1f.chsp = e1 + w1;
	}
	if ( w2 > 0 ) {
		s2f.chsp = e2;	s2s.chsp = e2 + w2;
	} else {
		s2s.chsp = e2;	s2f.chsp = e2 + w2;
	}
	if ( w3 > 0 ) {
		s3f.chsp = e3;	s3s.chsp = e3 + w3;
	} else {
		s3s.chsp = e3;	s3f.chsp = e3 + w3;
	}
	/* adjust all three stems independently */
	if ( hor ) {
		t1_AdjustHStem( &s1f, &s1s, s->scaley, forceb );
		t1_AdjustHStem( &s2f, &s2s, s->scaley, forceb );
		t1_AdjustHStem( &s3f, &s3s, s->scaley, forceb );
	} else {
		t1_AdjustVStem( &s1f, &s1s, s->scalex, forceb );
		t1_AdjustVStem( &s2f, &s2s, s->scalex, forceb );
		t1_AdjustVStem( &s3f, &s3s, s->scalex, forceb );
	}
	fdelta = s2f.rssp - s1s.rssp;
	sdelta = s3f.rssp - s2s.rssp;
	if ( fdelta != sdelta ) {
		fract	tmp;
		tmp = frround( (fdelta - sdelta) / 2 );
		s2f.rssp -= tmp;
		s2s.rssp -= tmp;
		fdelta -= tmp;
		sdelta += tmp;
		tmp = fdelta - sdelta;
		if ( tmp > FRZERO ) {
			s3f.rssp += FRONE;
			s3s.rssp += FRONE;
			enlarged = TRUE;
		} else if ( tmp < FRZERO ) {
			s2f.rssp += FRONE;
			s2s.rssp += FRONE;
			s3f.rssp += FRONE;
			s3s.rssp += FRONE;
			enlarged = TRUE;
		}
	}
	t1_InsertStem( &s1f, &s1s, hor );
	t1_InsertStem( &s2f, &s2s, hor );
	t1_InsertStem( &s3f, &s3s, hor );
	return( !hor && enlarged );
}




/*
A character space coordinate is converted into a raster space coordinate
using the stem structure as follows

     *  If the character space coordinate falls on a stem edge, then it 
	is transformed to the edge's raster coordinate.
     *  If the character coordinate falls within the two edges of a stem,
	its value is interpolated between the raster values for the edges.
     *  If the value falls outside of a stem, then its value is interpolated
	between the raster values of closests edges that bracket the
	character space position.

The allowed operations on the stem structures are the addition of
a new stem and the "replacement" which re initializes the structure
to not have any stems.
*/


#define	TOOFAR(c,e,w)	(abs((c)-(e)) > (w))


fract t1_ScaleAndFit( c, scale, delta, isx )
int32		c;	/* the character space coordinate */
fract		scale,	/* basic transformation scale */
		delta;	/* displacement in raster space */
bool		isx;	/* TRUE iff an x coordinate */
{
	t1_TYP2xf	*p,
			*o;
	fract		tmp;
	if ( isx ) p = &VerS[2]; else p = &HorS[2];
	while ( c > p->chsp ) p++;
	o = p - 1;
	if ( c == p->chsp ) 
		tmp = ( p->rssp + delta);
	else if ( (p->chsp == t1_INTHUGE) && (o->chsp == t1_INTHUGENEG) ) 
		tmp = ( (scale * c) + delta );
	else if ( p->chsp == t1_INTHUGE ) {
		if ( TOOFAR( c, o->chsp, o->chsp - (o-1)->chsp ) ) 
			tmp = ( (scale * c) + delta );
		else
			tmp = ( o->rssp + ((c - o->chsp) * scale) + delta );
	} else if ( o->chsp == t1_INTHUGENEG ) {
		if ( TOOFAR( c, p->chsp, (p+1)->chsp - p->chsp ) )
			tmp = ( (scale * c) + delta );
		else
			tmp = ( p->rssp - ((p->chsp - c) * scale) + delta);
	} else {
		int32		dch = p->chsp - o->chsp;
		fract		drs = p->rssp - o->rssp;
		if ( (p->chsp - c) > (c - o->chsp) ) 
			p = o;
		tmp = ( p->rssp + 
			frmul( fracti(c - p->chsp) / dch, drs ) + 
			delta );
	}
/*	t1_PrintCoordXf( stderr, c, (scale * c) + delta, tmp, isx );
*/	return( tmp );
}




/*----------------------------------------------------------------
		INITIALIZATION
----------------------------------------------------------------*/


void t1_InitHints( )
{
	t1_InitStemAdjustment();
	t1_InitAlignments();
	t1_NewStemStructure();
/*	t1_PrintFontWideInfo( stderr );
*/
}


/*----------------------------------------------------------------
		DEBUGGING STUFF
----------------------------------------------------------------*/


static
t1_PrintFract( fp, fr )
FILE	*fp;
fract	fr;
{
	fract	tmp;
	fr = abs( fr );
	tmp = frfloor( fr );
	fr -= tmp;
	fprintf( fp, "% d.", floorfr( tmp ) );
	fprintf( fp, "%04d", (int32)(fr*10000)/(int32)FRONE );
}


static
t1_PrintCoordXf( fp, c, fr1, fr2, isx )
FILE	*fp;
int32	c;
fract	fr1,
	fr2;
bool	isx;
{
	if ( isx )
		fprintf( fp, "\tX: %d\t", c );
	else
		fprintf( fp, "\tY: %d\t", c );
	t1_PrintFract( fp, fr1 );
	fprintf( fp, "\t");
	t1_PrintFract( fp, fr2 );
	fprintf( fp, "\n");
}


static
t1_Print2xf( fp, p )
FILE		*fp;
t1_TYP2xf	*p;
{
	fprintf( fp, "%d", p->chsp );
	t1_PrintFract( fp, p->rssp );
}


static
t1_PrintFontWideInfo( fp )
FILE	*fp;
{
	t1_TYPIState	*s = &t1_InterpState;
	int		cnt;
	t1_TYP2xf	*p;

	/* SCALES */
	fprintf( fp, "Scales: \n" );
	fprintf( fp, "\tHorizontal ");
	t1_PrintFract( fp, s->scalex );
	fprintf( fp, "\n" );
	fprintf( fp, "\tVertical " );
	t1_PrintFract( fp, s->scaley );
	fprintf( fp, "\n" );

	/* STEMS */
	fprintf( fp, "Stem Info:\n" );
	fprintf( fp, "\tHorizontal " );
	t1_Print2xf( fp, &DHstem );
	fprintf( fp, "\n" );
	fprintf( fp, "\tVertical " );
	t1_Print2xf( fp, &DVstem );
	fprintf( fp, "\n" );

	/* ALIGNMENT */
	fprintf( fp, "Alignment Info:\n");
	fprintf( fp, "\tBlueScale %s\n", BScale?"on":"off" );
	fprintf( fp, "\tBlueShift %d\n", BShift );
	fprintf( fp, "\tBlueFuzz  %d\n", BFuzz );
	cnt = (TopSz - 4) / 2;
	p = &TopZ[2];
	fprintf( fp, "\tTop Zones %d\n", cnt  );
	while ( cnt -- ) {
		fprintf( fp, "\t\t-----\n" );
		fprintf( fp, "\t\t" );
		t1_Print2xf( fp, p );
		fprintf( fp, "\n" );
		p++;
		fprintf( fp, "\t\t" );
		t1_Print2xf( fp, p );
		fprintf( fp, "\n" );
		p++;
	}
	fprintf( fp, "\t\t-----\n" );
	cnt = (BotSz - 4) / 2;
	p = &BotZ[2];
	fprintf( fp, "\tBot Zones %d\n", cnt );
	while ( cnt-- ) {
		fprintf( fp, "\t\t-----\n" );
		fprintf( fp, "\t\t" );
		t1_Print2xf( fp, p );
		fprintf( fp, "\n" );
		p++;
		fprintf( fp, "\t\t" );
		t1_Print2xf( fp, p );
		fprintf( fp, "\n" );
		p++;
	}
	fprintf( fp, "\t\t-----\n" );
}


static
t1_PrintStemInfo( fp )
FILE	*fp;
{
	t1_TYPIState	*s = &t1_InterpState;
	int		cnt;
	t1_TYP2xf	*p;

	fprintf( fp, "Stem Info:\n");
	cnt = (HorSz - 4) / 2;
	p = &HorS[2];
	fprintf( fp, "\tHorizontal %d\n", cnt );
	while ( cnt -- ) {
		fprintf( fp, "\t\t-----\n" );
		fprintf( fp, "\t\t" );
		t1_Print2xf( fp, p );
		fprintf( fp, "\n" );
		p++;
		fprintf( fp, "\t\t" );
		t1_Print2xf( fp, p );
		fprintf( fp, "\n" );
		p++;
	}
	fprintf( fp, "\t\t-----\n" );
	cnt = (VerSz - 4) / 2;
	p = &VerS[2];
	fprintf( fp, "\tVertical %d\n", cnt );
	while ( cnt-- ) {
		fprintf( fp, "\t\t-----\n" );
		fprintf( fp, "\t\t" );
		t1_Print2xf( fp, p );
		fprintf( fp, "\n" );
		p++;
		fprintf( fp, "\t\t" );
		t1_Print2xf( fp, p );
		fprintf( fp, "\n" );
		p++;
	}
	fprintf( fp, "\t\t-----\n" );
}



