#ident "@(#)interp.c	1.3 91/12/17	LIBTYPE1 SMI"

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

#include	<Core/core.h>
#include	<palloc/memaccount.h>
#include	<Core/misc.h>

#include	<folio/cdefs.h>
#include	<folio/gdefs.h>
#include	<folio/frmath.h>

#include	"t1font.h"
#include	"interpst.h"
#include	"interp.h"
#include	"hints.h"
#include	"t1psaccess.h"

/*----------------------------------------------------------------
		INTERPRETATION CONVENTIONS
----------------------------------------------------------------*/

/*
 * The interpretation of a path consists of converting the charstring
 * defining a character into a path in "pseudo device coordinates".
 * The pseudo device coordinates are an intermediate step towards
 * the device coordinates  from the character coordinates consisting of
 * two independent scale factors, one for the x axis and the other
 * for the y axis. These factors are a given to the interpreter:
 * it is the responsibility of interpreter's client to break a
 * transformation into two pieces: the pure scales to be used by 
 * arbitrary the interpreter and the rest in an appropriate manner.
 * The hints are applied to grid fit characters to the pseudo
 * device cordinate grid.
 */


/*
 * Clearing the path
 */

static
void	t1_InitPath( path, freemem )
t1_TYPIntPath	*path;
bool		freemem;
{
	if ( freemem ) {
		if ( path->points != NULL ) 
			free(path->points);
		MA_adjust(misc_family, font_overhead,
			  (0 - (path->pcnt + path->pfree) * sizeof(int32)));
		path->pcnt = path->pfree = 0;
		if ( path->types != NULL ) 
			free(path->types);
		MA_adjust(misc_family, font_overhead,
			  (0 - (path->tcnt + path->tfree) * sizeof(int8)));
		path->tcnt = path->tfree = 0;
	} else {
		path->pfree += path->pcnt;
		path->pcnt = 0;
		path->tfree += path->tcnt;
		path->tcnt = 0;
	}
	path->dispx = path->dispy = FRZERO;
	path->advx = path->advy = FRZERO;
	path->nobbox = TRUE;
}


/*
 * CONVERSION FROM CHARACTER COORDS TO PSEUDO DEVICE COORDS
 * WHEN HINTS ARE NOT INVOLVED.
 */

static
fract	t1_ScaleX(x)
int32	x;
{
	t1_TYPIState	*s = &t1_InterpState;
	return( s->scalex * x );
}

static
fract	t1_ScaleY(y)
int32	y;
{
	t1_TYPIState	*s = &t1_InterpState;
	return( s->scaley * y );
}



/*----------------------------------------------------------------
	  MANIPULATION OF THE INTERMEDIATE PATH
----------------------------------------------------------------*/


/*
 * ADDING STUFF TO <points> AND <types> IN THE INTERMEDIATE PATH
 * The routines that do this work return FALSE iff no memory can be 
 * found to add the new elements.
 */


#define	t1_PINC	100
#define	t1_CINC	20


static
bool	t1_AddPoint(x,y)
fract		x,y;
{
	int32		tot;
	fract		*tmpp;
	t1_TYPIntPath	*p = &(t1_InterpState.path);
	if ( p->pfree < 2 ) {
		tot = (p->pcnt + p->pfree + t1_PINC) * sizeof(int32);
		if ( p->points == NULL )
			tmpp = (int32 *) malloc(tot);
		else
			tmpp = (int32 *) realloc(p->points, tot);
		if ( tmpp == NULL )
			return(FALSE);
		MA_adjust(misc_family, font_overhead, t1_PINC * sizeof(int32));
		p->points = tmpp;
		p->pfree += t1_PINC;
	}
	if ( p->nobbox )  {
		p->hix = p->lox = x;
		p->hiy = p->loy = y;
		p->nobbox = false;
	} else {
		if ( x > p->hix )
			p->hix = x;
		if ( x < p->lox )
			p->lox = x;
		if ( y > p->hiy )
			p->hiy = y;
		if ( y < p->loy )
			p->loy = y;
	}
	tmpp = p->points + p->pcnt;
	*tmpp = x;
	tmpp++;
	*tmpp = y;
	p->pcnt += 2;
	p->pfree -= 2;
	return(TRUE);
}


static
bool	t1_AddType(c)
int8		c;
{
	int32		tot;
	int8		*tmpp;
	t1_TYPIntPath	*p = &(t1_InterpState.path);
	if ( p->tfree < 1 ) {
		tot = (p->tcnt + p->tfree + t1_CINC) * sizeof(int8);
		if ( p->types == NULL )
			tmpp = (int8 *) malloc(tot);
		else
			tmpp = (int8 *) realloc(p->types, tot);
		if ( tmpp == NULL )
			return(FALSE);
		MA_adjust(misc_family, font_overhead, t1_CINC * sizeof(int8));
		p->types = tmpp;
		p->tfree += t1_CINC;
	}
	p->types[p->tcnt++] = c;
	p->tfree--;
	return(TRUE);
}


/*----------------------------------------------------------------
		STRING EXECUTION STACK
----------------------------------------------------------------*/

/*
 * During the course of executing a Type 1 font program, several strings
 * may need to be executed.  The primary string to be executed comes
 * from the initial CharString entry for the character.  Further strings
 * can be taken from the Subrs array, executed, and flow of control is
 * returned to the previous CharString.  If a character is defined as
 * an accented character, two other CharStrings may be interpreted for
 * the base and accent parts of the character.  All of these strings
 * are pushed onto an execution stack of Type 1 program strings.
 *
 * These routines push and pop the Type 1 execution strings.  The routine
 * that pushes the strings is also responsible for decoding the string.
 */

#define CHARSTRING_INIT_R	((unsigned short int) 4330)
#define CHARSTRING_C1		((unsigned short int) 52845)
#define CHARSTRING_C2		((unsigned short int) 22719)

t1_XecClear(s)
	t1_TYPIState	*s;
{
	s->xectp = &s->xecstack[-1];
	s->xecbp = &s->xecbase[-1];
}

t1_XecPush(s, str)
	t1_TYPIState	*s;
	struct object	*str;
{
	register unsigned char		*insp, *outsp;
	register unsigned int		leniv;
	register unsigned short int	r;
	register unsigned char		cipher;
	unsigned int			len;

	if (!str) {
		*(++s->xectp) = *(++s->xecbp) = NULL;
		return(TRUE);
	}

	if ((insp = t1stringaccess(str, &len)) == NULL)
		return(FALSE);

	leniv = (unsigned int) s->font->leniv;
	if (len <= leniv)
		return(TRUE);

	outsp = (unsigned char *) malloc(len - leniv);
	if (!outsp)
		return(FALSE);
	*(++s->xectp) = *(++s->xecbp) = outsp;

	r = CHARSTRING_INIT_R;
	while (len-- > 0) {
		cipher = *insp++;
		if (leniv == 0) {
			*outsp++ = (cipher ^ (r >> 8));
		} else
			leniv--;
		r = (cipher + r) * CHARSTRING_C1 + CHARSTRING_C2;
	}

	return(TRUE);
}

static
void t1_XecPop(s)
	t1_TYPIState	*s;
{
	if (*s->xecbp)
		free(*s->xecbp);
	s->xectp--;
	s->xecbp--;
}


/*----------------------------------------------------------------
		OPERATOR INTERPRETATION
----------------------------------------------------------------*/

/*
 * There are four kinds of operators:
 *	1 Path Operators
 *	2 Control Operators
 *	3 Hint Operators
 *	4 All others
 * The interpretation follows this outline.
 *
 * PATH OPERATORS
 *	These operators define lines, Bezier curves, change position 
 *	close paths, etc. There are two basic states in their 
 *	interpretation: (a) the current contour is empty except for 
 *	(possibly) the position of the first point and (b) the current 
 *	contour has at least one curve in it. Line or Bezier definitions 
 *	cause changes from (a) to (b). Move or closepath operators cause 
 *	changes from (b) to (a). The current position is defined in both 
 *	states. The starting point of a contour is only defined in (b).
 *
 * CONTROL OPERATORS
 *	All the state for the interpretation of these operators is in the
 *	execution stack as follows:
 *		at beg. of charstring:	| NULL chstr-ptr
 *		after callsubr:		| <Stack before call> subr-ptr
 *		after seac:		| NULL chstr-ptr NULL chstr-ptr
 *	In the case of seac, the relative displacement of the two 
 *	component character paths will be placed in the path itself.
 *	Thus return simply pops the stack and endchar must test if
 *	it is the end of a simple character or of part of a seac call
 *	and act accordingly -- popping till NULL, then continuing
 *	if something else is there.
 *
 * HINT OPERATORS
 *	The hints are used to create a structure that "distorts"
 *	the way coordinates are translated from character space
 *	(i.e., the numbers obtained by interpreting the charstring)
 *	and pseudo device coordinates. The effect of the hints is to
 *	modify the scale factors in a non linear fashion to achieve
 *	grid alignment of important features.
 */


/*
 * The next routine converts a character name into a pointer to 
 * the beginning of the appropriate charstring for the character in the 
 * font. It uses the interpretation state for all info it needs other 
 * than the character name. The returned pointer will be NULL iff
 * no character associated with the index can be found.
 */


static
struct object t1_GetCharString ( name )
struct object	name;
{
	t1_TYPIState	*s = &t1_InterpState;
	struct object	*charstring;
	struct object	nullobj;

	charstring = t1dictfind(name, s->hires ? &s->font->CharStrings2
					       : &s->font->CharStrings);

	if (!charstring) {
		zero_ref(nullobj);
		nullobj.value.integer = 0;
		return nullobj;
	} else
		return *charstring;
}


/*
 * The following routinees are used to construct the intermediate path
 * in more or less obvious ways. Those that may fail because of memory
 * allocation return a boolean value that tells the fate of their
 * attempt.
 */

static
bool	t1_Contour()
{
	t1_TYPIState	*s = &t1_InterpState;
	s->cbegin = FALSE;
	s->emptyp = FALSE;
	if ( ! t1_AddType(t1_CONTOUR) )
		return(FALSE);
	s->cstartx = s->currx; s->cstarty = s->curry;
	s->fcstartx = t1_ScaleAndFitX(s->currx);
	s->fcstarty = t1_ScaleAndFitY(s->curry);
	return( t1_AddPoint( s->fcstartx, s->fcstarty ) );
}


static
bool	t1_Line(x,y)
int32	x,y;	/* endpoint in absolute character coordinates */
{
	t1_TYPIState	*s = &t1_InterpState;
	s->emptyp = FALSE;
	if ( s->cbegin ) {
		if ( !t1_Contour() )
			return(FALSE);
	}
	s->currx = x; s->curry = y;
	if ( ! t1_AddType(t1_LINE) )
		return(FALSE);
	return( t1_AddPoint( t1_ScaleAndFitX( x ), t1_ScaleAndFitY( y ) ) );
}


static
bool	t1_Bezier(x1,y1,x2,y2,x3,y3)
int32	x1,y1,x2,y2,x3,y3;	/* endpoints in abs coordinates */
{
	t1_TYPIState	*s = &t1_InterpState;
	s->emptyp = FALSE;
	if ( s->cbegin ) {
		if ( !t1_Contour() )
			return(FALSE);
	}
	s->currx = x3; s->curry = y3;
	if ( ! t1_AddType(t1_BEZIER) )
		return(FALSE);
	if ( ! t1_AddPoint( t1_ScaleAndFitX(x1), t1_ScaleAndFitY(y1) ) )
		return(FALSE);
	if ( ! t1_AddPoint( t1_ScaleAndFitX(x2), t1_ScaleAndFitY(y2) ) )
		return(FALSE);
	return( t1_AddPoint( t1_ScaleAndFitX(x3), t1_ScaleAndFitY(y3) ) );
}


static
bool	t1_ClosePath()
{
	t1_TYPIState	*s = &t1_InterpState;
	if ( s->emptyp ) /* nothing to close */
		return( TRUE );
	s->emptyp = FALSE;
	s->cbegin = TRUE;
	if ( ! t1_AddType(t1_LINE) )
		return(FALSE);
	return( t1_AddPoint(s->fcstartx,s->fcstarty));
}	



/*
 * INTERPRETATION OF OPERATORS
 */


/*
 * Implementation of the Flex feature and of hint replacement.
 *
 * The Flex feature is best thought as a "conditional curve"; the
 * data for it in the intermediate path is as follows (all integers): 
 * the <height> of the Flex (1 number), followed by the <threshold>,
 * (again 1 number) followed by two complete Beziers including two
 * Bezier markers in the <types> array and six coordinate pairs <x,y> 
 * representing six points in the <points> array. The data is to be 
 * interpreted in this manner: if <height> in device coordinates is 
 * greater than <threshold>/100 then the feature is made up of the two 
 * Beziers that follow the Flex marker and data and otherwise the feature 
 * is a straight line with the last of the six points (the end point of 
 * the second Bezier) as argument.
 * 
 * Hint replacement is represented by a single marker in the
 * path <types> that says that new hints are coming w/o any associated 
 * data in the points array.
 */

/*
 * Local state. Too hackish to put in global state 
 */

static
int32	flexcoords[14];	/* 6 Flex pts plus initial pt */
			
#define	flexptx(n)	(flexcoords[2*(n)])
#define	flexpty(n)	(flexcoords[(2*(n))+1])
#define	addflexpt(n,x,y) {flexcoords[2*(n)]=x;flexcoords[(2*(n))+1]=y;}

static
bool	t1_InterpretOtherSubr(idx)
int32	idx;	/* which OtherSubr */
{
	t1_TYPIState	*s = &t1_InterpState;
	fract		height,
			threshold;
	static	int	pcnt;
	static	bool	getit;
	switch ( idx ) {
	case 0:	/* end of the Flex data, update the path */
		threshold = fraction(t1_OthSbGet(s),100);
		if ( flexptx(0) == flexptx(6) )
			 /* horizontal Flex */
			height = t1_ScaleY(abs(flexpty(0) - flexpty(3)));
		else if ( flexpty(0) == flexpty(6) )
			 /* vertical Flex */
			height = t1_ScaleX(abs(flexptx(0) - flexptx(3)));
		else
			return(FALSE);
		if ( height >= threshold ) {
			if ( ! t1_Bezier(flexptx(1),flexpty(1),
					 flexptx(2),flexpty(2),
					 flexptx(3),flexpty(3) ) )
				return(FALSE);
			return(t1_Bezier(flexptx(4),flexpty(4),
					 flexptx(5),flexpty(5),
					 flexptx(6),flexpty(6) ) );
		} else
			return(t1_Line(flexptx(6),flexpty(6)));
	case 1:	/* beginning of the Flex part */
		s->inflex = TRUE;
		if ( s->cbegin ) {
			if ( !t1_Contour() )
				return(FALSE);
		}
		addflexpt(0,s->currx,s->curry);
		pcnt = 1;
		getit = FALSE;
		return(TRUE);
	case 2:	/* current position is next two numbers of Flex data */
		if ( !getit ) /* ignore the "reference point" */
			getit = TRUE;
		else {
			addflexpt(pcnt,s->currx,s->curry);
			pcnt++;
		}
		return(TRUE);
	case 3:	/* hint replacement */
		t1_NewStemStructure();
		return(TRUE);
	default: /* OOPS!!! */
		return(FALSE);
	}
}


static
bool	t1_InterpOpr(c)
unsigned char	c;
{
	int32		xb,yb,xc,yc,xd,yd;	/* for coordinates */
	int32		wvx,wvy,sbx,sby;	/* for metrics */
	struct object	csp;			/* for charstrings arrays */
	uint32		subrindex;
	t1_TYPIntPath	*p = &t1_InterpState.path;
	t1_TYPIState	*s = &t1_InterpState;
	switch (c) {
		case 1:	/*hstem*/
			yd = t1_OprndGet(s);
			yc = t1_OprndGet(s);
			t1_NewHStem( yc, yd );
			return(TRUE);
		case 3:	/*vstem*/
			xd = t1_OprndGet(s);
			xc = t1_OprndGet(s);
			t1_NewVStem( xc, xd );
			return(TRUE);
		case 4:	/*vmoveto*/
			if ( !s->inflex && !s->cbegin ) {
				if ( !t1_ClosePath() )
					return(FALSE);
			}
			s->curry += t1_OprndGet(s);
			return(TRUE);
		case 5:	/*rlineto*/
			yb = s->curry + t1_OprndGet(s);
			xb = s->currx + t1_OprndGet(s);
			return(t1_Line(xb,yb));
		case 6:	/*hlineto*/
			xb = s->currx + t1_OprndGet(s);
			return(t1_Line(xb,s->curry));
		case 7:	/*vlineto*/
			yb = s->curry + t1_OprndGet(s);
			return(t1_Line(s->currx,yb));
		case 8:	/*rrcurveto*/
			yd = t1_OprndGet(s);
			xd = t1_OprndGet(s); 
			yc = t1_OprndGet(s);
			xc = t1_OprndGet(s);
			yb = s->curry + t1_OprndGet(s);
			xb = s->currx + t1_OprndGet(s);
			yc += yb; xc += xb;
			yd += yc; xd += xc;
			return(t1_Bezier(xb,yb,xc,yc,xd,yd));
		case 9:	/*closepath*/
			return(t1_ClosePath());
		case 10:/*callsubr*/
			subrindex = t1_OprndGet(s);
			csp = t1arrayget(subrindex,
					 s->hires ? &s->font->subrs2
						  : &s->font->subrs);
			return(t1_XecPush(s, &csp));
		case 11:/*return*/
			t1_XecPop(s);
			return(TRUE);
		case 13:/*hsbw*/
			s->currx = s->curry = 0;
			wvy = 0;
			wvx = t1_OprndGet(s);
			sby = 0;
			sbx = t1_OprndGet(s);
			if (s->font->Metrics.type == dictionary_type) {
				t1applyMetrics(&s->name, &s->font->Metrics,
					       &wvx, &wvy, &sbx, &sby);
			}
			p->advx = t1_ScaleX(wvx);
			p->advy = t1_ScaleY(wvy);
			s->sidebx = sbx;
			s->sideby = sby;
			p->dispx = t1_ScaleX(s->sidebx);
			p->dispy = t1_ScaleY(s->sideby);
			return(TRUE);
		case 14:/*endchar*/
			if ( ! s->cbegin )
				if ( !t1_ClosePath() )
					return(FALSE);
			while ( t1_XecTop(s) != NULL ) {
				t1_XecPop(s);
			}
			t1_XecPop(s);
			if ( t1_XecIsEmpty(s) )
				return( t1_AddType(t1_END) );
			else { /* return from accent of seac */
				t1_NewStemStructure();
				s->deltax = s->deltay = FRZERO;
				return( TRUE );
			}
		case 15:/*empty path operand (undocumented)*/
			s->emptyp = TRUE;
			return( t1_AddType(t1_END) );
		case 21:/*rmoveto*/
			/* interpretation somewhat overloaded by Flex */
			if ( !s->inflex && !s->cbegin ) {
				if ( !t1_ClosePath() )
					return(FALSE);
			}
			s->curry += t1_OprndGet(s);
			s->currx += t1_OprndGet(s);
			return(TRUE);
		case 22:/*hmoveto*/
			if ( !s->inflex && !s->cbegin ) {
				if ( !t1_ClosePath() )
					return(FALSE);
			}
			s->currx += t1_OprndGet(s);
			return(TRUE);
		case 30:/*vhcurveto*/
			xd = t1_OprndGet(s);
			yc = t1_OprndGet(s);
			xc = s->currx + t1_OprndGet(s);
			yb = s->curry + t1_OprndGet(s);
			yc += yb; xd += xc;
			return(t1_Bezier(s->currx,yb,xc,yc,xd,yc));
		case 31:/*hvcurveto*/
			yd = t1_OprndGet(s);
			yc = s->curry + t1_OprndGet(s);
			xc = t1_OprndGet(s);
			xb = s->currx + t1_OprndGet(s);
			xc += xb; yd += yc;
			return(t1_Bezier(xb,s->curry,xc,yc,xc,yd));
		default:/*****NONSENSE****/
			return(FALSE);
	}
}


static
bool	t1_InterpOpr2(c)
unsigned char	c;
{
	int32		x,y,d,d2,d3,e1,e2,e3,idx,cnt;
	int32		wvx,wvy,sbx,sby;
	struct object	accpt, basept;
	t1_TYPIState	*s = &t1_InterpState;
	t1_TYPIntPath	*p = &(t1_InterpState.path);
	switch (c) {
		case 0:	/*dotsection*/
			return(TRUE);
		case 1:	/*vstem3*/
			d = t1_OprndGet(s);
			e1 = t1_OprndGet(s);
			/* first stem */
			d2 = t1_OprndGet(s);
			e2 = t1_OprndGet(s);
			/* second stem */
			d3 = t1_OprndGet(s);
			e3 = t1_OprndGet(s);
			/* third stem */
			if ( t1_NewV3Stem( e1, d, e2, d2, e3, d3 ) )
				p->dispx -= FRHALF;
			return(TRUE);
		case 2:	/*hstem3*/
			d = t1_OprndGet(s);
			e1 = t1_OprndGet(s);
			/* first stem */
			d2 = t1_OprndGet(s);
			e2 = t1_OprndGet(s);
			/* second stem */
			d3 = t1_OprndGet(s);
			e3 = t1_OprndGet(s);
			/* third stem */
			t1_NewH3Stem( e1, d, e2, d2, e3, d3 );
			return(TRUE);
		case 6:	/*seac*/
			accpt = t1arrayget(t1_OprndGet(s),&StandardEncoding);
			accpt = t1_GetCharString(accpt);
			basept = t1arrayget(t1_OprndGet(s),&StandardEncoding);
			basept = t1_GetCharString(basept);
			y = t1_OprndGet(s);
			x = t1_OprndGet(s);
			d = t1_OprndGet(s);
			if (is_ref_zero(accpt) || is_ref_zero(basept))
				return(FALSE);
			s->deltax = frround(t1_ScaleX(x));
			s->deltay = frround(t1_ScaleY(y));
			t1_XecPop(s);
			if ( t1_XecTop(s) != NULL )
				return(FALSE);
			t1_XecPush(s,&basept);
			t1_XecPush(s,NULL);
			t1_XecPush(s,&accpt);
			return(TRUE);
		case 7:	/*sbw*/
			s->currx = s->curry = 0;
			wvy = t1_OprndGet(s); 
			wvx = t1_OprndGet(s);
			sby = t1_OprndGet(s);
			sbx = t1_OprndGet(s);
			if (s->font->Metrics.type == dictionary_type) {
				t1applyMetrics(&s->name, &s->font->Metrics,
					       &wvx, &wvy, &sbx, &sby);
			}
			p->advx = t1_ScaleX(wvx);
			p->advy = t1_ScaleY(wvy); 
			s->sidebx = sbx;
			s->sideby = sby;
			p->dispx = t1_ScaleX(s->sidebx);
			p->dispy = t1_ScaleY(s->sideby);
			return(TRUE);
		case 12:/*div*/
			y = t1_OprndGet(s);
			x = t1_OprndGet(s);
			if ( y == 0 )
				return(FALSE);
			t1_OprndPush(s,x/y);
			return(TRUE);
		case 16:/*callothersubr*/
			t1_OthSbClear(s);
			idx = t1_OprndGet(s);
			cnt = t1_OprndGet(s);
			while ( cnt-- )
				t1_OthSbPush(s,t1_OprndGet(s));
			t1_InterpretOtherSubr(idx);
			return(TRUE);
		case 17:/*pop*/
			if ( t1_OthSbIsEmpty(s) )
				return(FALSE);
			t1_OprndPush(s,t1_OthSbGet(s));
			return(TRUE);
		case 33:/*setcurrentpoint*/
			s->curry = t1_OprndGet(s) - s->sideby;
			s->currx = t1_OprndGet(s) - s->sidebx;
			return(TRUE);
		default:/*****NONSENSE*****/
			return(FALSE);
	}
}



/* 
 * States for the charstring interpreter state machine
 */

#define	BASIC	0
#define	INTa	1
#define	INTb	2
#define	INTc1	3
#define	INTc2	4
#define	INTc3	5
#define	INTc4	6
#define	OPR	7



/*
 * The interpretation routine. The main loop interprets one byte at a 
 * time from the stream on the top of the execution stack. The possible
 * actions are:
 *	(1) Operand -- push it in the operand stack, 
 *	(2) Operator -- interpret it, possibly changing the xec stack
 *	(3) More info needed -- change the interpreter state and get more
 * The several manifest constants used in the routine below come from the 
 * encoding used by Adobe (see the B&W book, Chapter 6). I decided not to
 * hide them under symbolic names. The path returned is in the global
 * variable t1_IP. The function returns TRUE iff t1_IP contains a
 * valid intermediate form.
 */

bool	t1_InterpretCharString(sp)
struct object	*sp;	/* pointer to charstring */
{
	int32		number;
	unsigned char	c,	
			state = BASIC;
	bool		allok = TRUE;
	t1_TYPIState	*s = &t1_InterpState;
	t1_XecPush(s,sp);
	if ( t1_XecTop(s) == NULL )
		return(FALSE);
	do {
		c = *(t1_ReadAndBumpXecTop(s));
		if ( state == BASIC ) {
			if ( c < 32 ) { /* operator */
				if ( c == 12 ) 
					state = OPR;
				else 
					allok = t1_InterpOpr(c);
			} else if ( c < 247 ) {
				t1_OprndPush(s,(int32)((c)-139));
			} else if ( c < 251 ) {
				number = ((unsigned int32) (c) - 247) * 256;
				state = INTa;
			} else if ( c < 255 ) {
				number = ((unsigned int32) (c) - 251) * 256;
				state = INTb;
			} else {
				state = INTc1;
				number = 0;
			}
		} else if ( state == INTa ) {
			number += (unsigned int32) c + 108;
			t1_OprndPush(s,number);
			state = BASIC;
		} else if ( state == INTb ) {
			number += ((unsigned int32) c + 108);
			t1_OprndPush(s,-number);
			state = BASIC;
		} else if ( state == OPR ) {
			allok = t1_InterpOpr2(c);
			state = BASIC;
		} else if ( state == INTc1 ) {
			number = (unsigned int32) c;
			state = INTc2;
		} else if ( state == INTc2 ) {
			number <<= 8;
			number |= (unsigned int32) c;
			state = INTc3;
		} else if ( state == INTc3 ) {
			number <<= 8;
			number |= (unsigned int32) c;
			state = INTc4;
		} else if ( state == INTc4 ) {
			number <<= 8;
			number |= (unsigned int32) c;
			t1_OprndPush(s,number);
			state = BASIC;
		} else
			return(FALSE);;
	} while ( allok && !t1_XecIsEmpty(s) );
	while (!t1_XecIsEmpty(s)) {
		t1_XecPop(s);
	}
	return( allok );
}



/*----------------------------------------------------------------
		INTERFACE TO THE CLIENT
----------------------------------------------------------------*/


/*
 * Setting a current font as state for future requests
 */

bool	t1_SetCurrFont( font )
	t1_TYPFont	*font;
{
	t1_TYPIState	*s = &t1_InterpState;
	s->font = font;
	return( s->font != NULL );
}


/*
 * Interpreting the current path definition so that the rest of the
 * functions below do work.
 */

#define	t1_MINHIRESSC		300	

#define	t1_HiResScale(sx,sy)	(min(sx,sy)>=((FRONE*t1_MINHIRESSC)/1000))


t1_TYPFont	*LastFont = NULL;
fract		LastScX	= FRHUGE,
		LastScY = FRHUGE;

bool	t1_InterpretChar( name, scx, scy )
struct object		name;		/* the key */
fract			scx, scy;	/* scaling factors in units/em */
{
	t1_TYPIState	*s = &t1_InterpState;
	t1_InitPath(&s->path,FALSE);
	t1_XecClear(s);
	t1_XecPush(s,NULL);
	t1_OprndClear(s);
	s->currx = s->curry = 0;
	s->cstartx = s->cstarty = 0;
	s->scalex = scx;
	s->scaley = scy;
	s->deltax = FRZERO;
	s->deltay = FRZERO;
	s->cbegin = TRUE;
	s->emptyp = TRUE;
	s->inflex = FALSE;
	s->hires = s->font->hiresdata && t1_HiResScale(scx,scy);
	s->name = name;
	if ( (s->font != LastFont)||(scx != LastScX)||(scy != LastScY) ) {
		LastFont = s->font;
		LastScX = scx;
		LastScY = scy;
		t1_InitHints();
	}
	t1_NewStemStructure();
	return( t1_InterpretCharString( t1_GetCharString( name ) ) );
}



/*
 * For obtaining the bounding box, displacement and advance of 
 * the current character in pseudo device coordinates.
 */

void	t1_CurrCharBBox( bbox )
bbox_frBBox	*bbox;
{
	t1_TYPIntPath	*p = &t1_InterpState.path;
	bbox->lox = p->lox;
	bbox->loy = p->loy;
	bbox->hix = p->hix;
	bbox->hiy = p->hiy;
}

void	t1_CurrCharDisp( disp )
pair_frXY	*disp;
{
	t1_TYPIntPath	*p = &t1_InterpState.path;
	disp->x = p->dispx;
	disp->y = p->dispy;
}

void	t1_CurrCharAdvance( adv )
pair_frXY	*adv;
{
	t1_TYPIntPath	*p = &t1_InterpState.path;
	adv->x = p->advx;
	adv->y = p->advy;
}


/*
 * For obtaining the path of the current character
 * in pseudo device coordinates.
 */

void	t1_CurrCharPath( points, pcnt, types, tcnt )
fract	**points;	/* return ptr to sequence of <X,Y> points in path */
int32	*pcnt;		/* number of elements in the point sequence */
int8	**types;	/* return array saying how to interpret <points> */
int32	*tcnt;		/* number of elements in the type sequence */
{
	t1_TYPIntPath	*p = &t1_InterpState.path;
	*points = p->points;
	*pcnt = p->pcnt;
	*types = p->types;
	*tcnt = p->tcnt;
}
