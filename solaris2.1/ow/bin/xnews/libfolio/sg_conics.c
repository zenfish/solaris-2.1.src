#ident "@(#)sg_conics.c	23.4 91/07/06 LIBFOLIO SMI"

/* from conics.c 2.4 90/01/31 */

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

#include "cdefs.h"
#include "common.h"
#include "arc.h"
#include "rmbuffer.h"

/* conic - FIXEDPOINT integer representation */
typedef struct _iConic{
    pair_iXY	pa, pb, pc;	    
		/* n/d rational representation of sharpnes squared */
    int32   	sh2num,sh2den;  
		/* coefficients and differences for the conic equation */
		/* fn = Ax^2 + 2Bxy + Cy^2 + 2Dx + 2Ey */
    int32   A,B,C,D,E, fn,fx,fy,fxx,fxy,fyy;
} iConic;


/* ------------- ConicApproximateByRational ---------------------
    	Approximates a real number by a rational with bounded numerator
    	and denominator using Farey's sequence. The maximum values for the
    	numerator and denominator of the Farey rational used to approximate
    	the real number are constants.
*/

static void	
ConicApproximateByRational(s,n,d)
    fract	s;	/* sharpness in 16/16 fixed point */
    int32	*n,*d;	/* the numerator and denominator of the rational */
{
    Rint32   hn, ln, mn, hd, ld, md;
    Rint32   hsd, lsd, msd, sh, delta;	/* in 24/8 fixed point */
    int32    TOLERANCE;			/* stopping condition */

	sh = frsq(s);	/*sharpness square */
	/* convert sharpness to 24.8 fixed point from 16.16 fixed point*/
        sh = (sh+(1<<7)>>8);
	/* set tolerance to 2^ -5, since the error is samller when the sharpness
	   is higher loosen tolerance to 2^ -4 when s^2 >12.0 
	*/
        TOLERANCE = (sh > 3072 ) ? 5 : 4; 	
	/* search in the Farey sequence */
	/* set hn and ln to contain 8 fract bits to minimize inner loop cost */ 
	mn = sh >> 8;				/* mn = the floor of sh */
	ln = mn << 8;				/* ln contains 8 fract bits */
	if (((sh - ln) << TOLERANCE) <= sh) { 	/* check tolerance of ln */
	    *n = mn; *d = 1;    return; 
	}
	hn= ln + 256;				/* hn = the ceiling of sh */
	if (((hn - sh ) << TOLERANCE) <= sh) {	/* check tolerance of hn */
	    *n = mn+1; *d = 1;   return;	
	}
	ld = hd = 1;
	lsd = hsd = sh;
	mn = hn + ln;		
	md = hd + ld;
	do {
	    msd = hsd + lsd;
	    delta = (msd - mn);
	    if ( (abs(delta) << TOLERANCE) < msd ) break;	    	    
	    if ( delta <= 0 ) {		/* middle to low */
		    hn = mn; hd = md; hsd = msd;
	    } else {			/* middle to high */
		    ln = mn; ld = md; lsd = msd;
	    }
	    mn = hn + ln;
	    md = hd + ld;
	} while (1);
	*n = mn >> 8; /* drop the 8 fract bits*/
	*d = md;
}

/* ----------------------------------------------------------------- 
        The implicit equation is computed as  -4*n*ab*bc+d*ac*ac
    	where n/d is the sharpness squared and ab,ac and bc are the
    	equations of the obvious lines.
	Notice: the implicite form was computed with con->a at the origin
    	CAREFUL with precision for each coefficient ...
*/

static void 
SetConicCoefficients(con)
    iConic	*con;
{
	Rint16		nax, nay, az, bx, by, cx, cy, dbx, dby;
	int32		m1, m2;

	bx = con->pc.y - con->pa.y,
	by = con->pa.x - con->pc.x;			/* bx, by : [+-150] */
	if (con->sh2num == 0) { 	/* straight line:  special case */
        straight:  	
	    con->A = con->B = con->C =0; con->D = bx; con->E = by;
	    return;
	}
	    /* expand determinants for a,b,c to get a = ax*x+ay*y+az etc.
        	con->A, con->B, con->C	: 2 * fractions 
        	con->D, con->E		: 3 * fractions 
        	con->F			: 4 * fractions 
	    */
	nax = con->pb.y - con->pc.y,
	nay = con->pc.x - con->pb.x;			/* ax, ay : [+-150] */
	nax *= con->sh2num,  nay *= con->sh2num;	/* nax, nay : [+-2250] */
	cx = con->pa.y - con->pb.y,
	cy = con->pb.x - con->pa.x;			/* cx, cy : [+-150] */
	m1 = nax * cy,  m2 = nay * cx;			/* naxcy, ncxay : long */
	if (m1 == m2)  goto straight;
	dbx = con->sh2den * bx; 			/* dbx : [+-3750] */
	dby = con->sh2den * by; 			/* dby : [+-3750] */
	con->B  =  dbx * by - 2 * ( m1 + m2 ); 
	con->A  =  dbx * bx - 4 * (nax * cx);
	con->C  =  dby * by - 4 * (nay * cy);
	az	= by * cx - cy * bx;			/* -az : [+-11250] */
	con->E  = 2 * con->sh2num * az;			/* con->E = -2 n cy az */
	con->D  =  con->E * cx;				/* con->D = -2 n cx az */
	con->E *=  cy;					/* zeta    =  0; */
	    /* derivatives df/dx=Ax+By+D in a and c (at least one
	     * must be non-zero and if both are non zero they must have
	     * the same sign) and use them to normalize the coefficients
	     * so that fd/dx @ a is >=0 and fd/dx @ c is >=0 
	     * Aince a =origin, ax=0, ay=0, use -by=c.x-a.x, and bx = c.y-a.y 
	     */
	if ((con->D < 0) || (( con->D -con->A*by + con->B*bx ) < 0) ) {
	    con->A = - con->A; con->B  = -con->B;	con->C = - con->C;
	    con->D = - con->D; con->E = - con->E;
	}
}

/* ------------------- SetConicTracingDifferences ------------------- 
        evaluate the tracing differences at (x+1/2,y+1/2) 
	when deciding where to go from (x,y)):
		fn = ((A*x+2*B*y+ 2D)*x)+((C*y+ 2E)*y) 
		fx = ((2*x+1)*A)+(2*B*y)+ 2D, fy = ((2*y+1)*C)+(2*B*x)+ 2E
		fxx = 2*A,  fxy = 2*B,	fyy = 2*C
*/

static void 
SetConicTracingDifferences(con, begpt, bitsoffract)
    iConic		*con;
    pair_iXY    	*begpt;	/* offset of begpt relative to conic.c */
    int32	    	bitsoffract;
{
    Rint32   A,B,C,D,E;
    
    A = con->A; B = con->B; C = con->C; D = con->D; E = con->E; 
    if ( bitsoffract == 0 ) {
	/* Remind: the implicite form was computed with con->a at the origin
	   compute initial tracing differences at <x=0.5, y=0.5> 
	*/
        con->fxx = 2*A;
        con->fxy = 2*B;
        con->fyy = 2*C;
        con->fx = 2 * (A + D) + B; 
        con->fy = 2 * (C + E) + B; 
        con->fn = D + E + ((A+ C+ 2*B) >> 2);
    } else {
    	/* 
    	    Align all finite differences to have 3*bitsoffract bits of fraction. 
	    Since fn has 4*bitsoffract bits, we compute fn >> bitsoffract 
	    so that the result is aligned with the other values.
	    compute tracing differences at <x=begpt.x+0.5, y=begpt.y+0.5> 
    	*/
    	Rint32   x0,y0;
    	y0 = (1 << bitsoffract) >>1;
    	x0 = begpt->x + y0;
    	y0 = begpt->y + y0;
        con->fxx = (2*A) << bitsoffract;
        con->fxy = (2*B) << bitsoffract;
        con->fyy = (2*C) << bitsoffract;
	con->fx =  2 * (x0 * A + y0* B + D) + (A << bitsoffract);
	con->fy =  2 * (y0 * C + x0* B + E) + (C << bitsoffract);
    	con->fn = ( (A*x0+2*B*y0+2*D) * x0 + (C*y0+2*E)*y0 ) >> bitsoffract;
    }
}

/*  --------------   C O N I C    T R A C I N G  ---------------------
    Given a <conic> segment that is already in a quadrant and a handle
    <bhdl> to a large enough rook move buffer, traces the conic and
    fills the buffer accordingly.
*/

#define	K0	160
#define	K1	80
#define	K2	40
#define K3	20
#define	K4	10

void seg_TraceConic( conic )
    arc_frSegment	*conic; 	/* conic data in FIXEDPOINT 16.16  */ 
{
    /*
    	Computes the tracing differences needed for generating 
	the rook move sequence.
    	The conic <c> has its tangents all lie in the first quadrant and 
    	the control points coordinates small enough not to
    	overflow the integer arithmetic calculation.
    	The coordinates of <c> may contain a number of bits of fract. 
	The starting point for the trace ( for computing the initial value of the
    	tracing differences) is <conic->a> rounded to a GRID point.

    	    Main_move:   fn+=fx; fx+=fxx; fy+=fxy;
    	    Sec_move :   fn+=fy; fx+=fxy; fy+=fyy;
    	In what follows we peform the following tasks:
    	(i) 	compute the EXACT implicit equation of the conic referred 
    	    	to the grid coordinates (careful with fracts!),
    	(ii) 	compute the tracing differences at the starting point 
    	    	from the coefficients of the implicit equation of the conic
    	(iii) 	adjust the initial values of the finite differences so 
    	    	that when the tracing is at (x,y) the finite differences 
    	    	is evaluated at (x+0.5,y+0.5);
    	(iv) 	determine to which side of the arc (x direction or
    	    	y direction) lies the line df/dx = 0 so that we know which 
    	    	side of the tacing loop should have the anti-alias test, 
    */

    rm_bufferHandle	bhdl;
    Rbyte		*movesp;	/* pointer of sequence of rook moves */
    iConic		icon;    	/* coefficients & diffs for the conic equation */
    register iConic	*con;    	
    Rint32		xcnt,ycnt;    	/* number of moves to trace */
    pair_iXY		begpt, endpt, disp;	/* end points in integers */
    int32		bitsoffract;   	/* bits of precision for FIXEDPOINT #s */
    Rint32		dm, op;
    
        /* initialize rook move endpoints before translating conic */
    pair_RoundFixedToInt(&begpt, &conic->a);
    pair_RoundFixedToInt(&endpt, &conic->c);
    xcnt = endpt.x - begpt.x;	    if (xcnt<0) xcnt = -xcnt;
    ycnt = endpt.y - begpt.y;	    if (ycnt<0) ycnt = -ycnt;

        /*	
	Compute the precision for the FIXEDPOINT representation of
    	the conic AND for representing the square of sharpness 
	as rational number (n/d): <bitsoffract> ,  <num> and <den>
    	dim = largest dimension of conic;
   	bitsoffract = bits of bitsoffraction to represent conic equation <= 4;
		Assume :  4 * (num + den) <= (2 * dim)
    	Then the inequality to satisfy is:
		(dim^4) <=((2^31 - 1)/(8*2^(3*bitsoffract)*(2^(bitsoffract+1)+1)))
	Or, dim <= (((2^31 -1)/(8*2^(3*bitsoffract)*(2^(bitsoffract+1)+1)))^(1/4))
        */
    dm = max(xcnt, ycnt);
    if (dm <= K4)	    bitsoffract = 4;
    else if (dm <= K3)	    bitsoffract = 3;
    else if (dm <= K2)	    bitsoffract = 2;
    else if (dm <= K1)	    bitsoffract = 1;
    else		    bitsoffract = 0;	/* if <= K0)*/


	/* approximate sh2 with sh2num / sh2den */
    con = &icon;
    ConicApproximateByRational(conic->sh, &con->sh2num,&con->sh2den);

	/* convert the conic into FIXEDPOINT (32-bitsoffract).bitsoffract */
    dm = FIXED16 - bitsoffract;    /* number of bits to trucate */
    op = (1 << dm)>>1;		    /* rounding = add 0.5 before truncation */
    pair_Convert16FixedToVarFixed(&con->pa, &conic->a, op, dm);
    pair_Convert16FixedToVarFixed(&con->pb, &conic->b, op, dm);
    pair_Convert16FixedToVarFixed(&con->pc, &conic->c, op, dm);

    /* compute the offset between begpt and the first point of the conic */
    disp.x = (begpt.x << bitsoffract) - con->pa.x;
    disp.y = (begpt.y << bitsoffract) - con->pa.y;
    /* Apply simple transformation so the control pts are in the first quadrant.*/
    if (con->pc.x < con->pa.x) {
	con->pa.x = -con->pa.x; con->pb.x = -con->pb.x;  
	con->pc.x = -con->pc.x; disp.x = -disp.x;
    }
    if (con->pc.y < con->pa.y) {
	con->pa.y = -con->pa.y; con->pb.y = -con->pb.y;  
	con->pc.y = -con->pc.y; disp.y = -disp.y;
    }
    /* compute the implicit equation */    
    SetConicCoefficients(con);
    /* set the tracing differences */
    SetConicTracingDifferences(con, &disp, bitsoffract);
    {
        Rint32  fn,fx,fy;	    	    	    	    	    	    	
        Rint32   fxx,fxy,fyy, hfxx;	    	    	    	    	    	

        /*
    	Implement Pitteway tracing in the first quadrant. 
    	It is given the initial value of the tracing function
    	and the first and second order increments for moves in the main 
    	(positive x) and secondary (positive y) directions with the 
    	assumption that a main move changes the function by a non-negative
    	value, that is that df/dx is non-negative on the curve. 
        */    	

	bhdl = rm_AllocateBuffer( xcnt+ycnt+1 );
	movesp = rm_InitMovesp(bhdl); /* initialize & generate moves for conic */
        fn = con->fn;	    fx = con->fx;	fy = con->fy;  
        fxx = con->fxx;	    fxy = con->fxy;	fyy = con->fyy;	    	    	
        hfxx = fxx>>1;   	    	    	    	    	    	
    	    	    	    	    	    	    	    	    	
	if ( xcnt && ycnt ) { /* if conic is not a line */	    	    	
	    if (hfxx > 0) { /* if df/dx = 0 line is above conic segment */
		do {
		    if (fn<=0 || fx<hfxx) { 
			/* x move or cross both size of the curve */	
			fn += fx; fx += fxx; fy += fxy; 	    	    	
			*(movesp) ++ = rm_XMOVE;
			if (! --xcnt ) break;    	    	    	    	
		    } else {    /* y move */	
    	    	    	fn += fy; fx += fxy; fy += fyy;	    	    	
			*(movesp) ++ = rm_YMOVE;
    	    	    	if (! --ycnt ) break;    	    	    	
		    }
		}  while (1);
	    } else {  /* df/dx = 0 line is below conic segment */	    	
		do {
		    if (fn<0 && fx>=hfxx ) {
			/* x move and not cross both side of the curve */
    	    	    	fn += fx; fx += fxx; fy += fxy;	    	    	
			*(movesp) ++ = rm_XMOVE;
    	    	    	if (! --xcnt ) break;    	    	    	
		    } else {	    /* y move */ 
			fn += fy; fx += fxy; fy += fyy; 	    	    	
			*(movesp) ++ = rm_YMOVE;
			if (! --ycnt ) break;    	    	    	    	
		    }	    	    	    	    	    	    	
		} while (1);
	    }	    	    	    	    	    	    	    	
	}
	while ( xcnt-- > 0 ) 
	    *(movesp) ++ = rm_XMOVE;
	while ( ycnt-- > 0 ) 
	    *(movesp) ++ = rm_YMOVE;
    }
    *(movesp) = rm_FINISHED;
    tile_MarkTile( bhdl, &begpt, &endpt, conic->bbox.lox, conic->bbox.loy);
}

#define	seg_FRACTION	4	/* bits of fraction used */

/*
    Given a <line> segment and a handle <bhdl> to a large enough rook move 
    buffer, traces the line and  fills the buffer accordingly.
*/

void seg_TraceLine( line )
	arc_frSegment	*line;			/* end points are 16.16 fracts */
{
    /*
	The line is defined by two points which may not have integral coordinates.
    	The line will be transformed so that its slope lies in the
    	first quadrant to simplify the rook move generation: x is the 
    	"main" direction of tracing, y is the "secondary".
    	The function used for the tracing is 
    		    fn = 2*(dy*x - dx*y)
    	where the sign has been selected so that the function is positive
    	below the curve (hence moves in the main direction increase 
    	the function).  Because the move used to trace the line at a 
    	given point depends on the value of the function at the pixel center
    	that lies above and to the right of the grid point, the value
    	kept for tracing is modified accordingly -- when at (x,y) we
    	use the value at (x+0.5,y+0.5). Even though the tracing is always 
    	done in the first quadrant, the resolving ties (i.e., points that 
	fall in the line) is depending on the quadrant the lines lay originally. 
    	All the arithmetic used is 32-bit integer arithmetic, even when 
    	the numbers have fraction bits (they are represented as fixed 
    	point numbers). The largest number employed is approximate 2*D*D 
    	where D is the horizontal or vertical distance between the points 
    	that define the line. For 32-bit arithmetic, that means that
    	D <= 33,000. Thus if the numbers that define the line have f bits 
    	of fraction, they must be closer than 33,000/2^f.
    	   ****** CURRENT ALGORITHM USES 4 bits of fraction ******
	The bounding box of largest line traceable is therefore less than
	~2K pixels to a side.
    */

    rm_bufferHandle	bhdl;
    Rbyte		*movesp;	/* pointer to sequence of rook moves */
    pair_iXY		from, to;  	/* end points in FIXEDPOINT 28.4 */
    pair_iXY		tmp;		/* ifrom in FIXEDPOINT 28.4 */
    int32		op, dm;	    	/* operation to map line to 1st octant */
    pair_iXY		begpt, endpt;		/* end points in integers */

    /* round endpoints to integer pixel coordinates */
    pair_RoundFixedToInt(&begpt, &line->a);
    pair_RoundFixedToInt(&endpt, &line->b);

    /* represent endpoints in 28.4 FIXEDPOINT numbers */
    dm = FIXED16 - seg_FRACTION;    /* number of bits to trucate */
    op = (1 << dm)>>1;		    /* rounding = add 0.5 before truncation */
    pair_Convert16FixedToVarFixed(&from, &line->a, op, dm);
    pair_Convert16FixedToVarFixed(&to,   &line->b, op, dm);

    /* translate begpt to origin so the initial fn value can be computed at <0.5,0.5> */
    pair_XYShiftLeft(&tmp, &begpt, seg_FRACTION);
    pair_XYSubtract(&from, &from, &tmp);
    pair_XYSubtract(&to,   &to,	  &tmp);

    /* transform the line to the first quadrant */
    if (to.x < from.x) { to.x = -to.x; from.x = -from.x; }
    if (to.y < from.y) { to.y = -to.y; from.y = -from.y; }
    
    /* setup tracing information and trace */
    {
    	Rint32		xcnt,ycnt;	/* # of rook moves to be generated */
    	Rint32		fm,fn,fd;	/* local tracing values (Bresenham) */

    	/*  convert endpoints to a line equation of the form  px + qy + r 
	    p = (to.y - from.y);
	    q = (from.x - to.x);
	    r = (from.y)*(to.x) - (to.y)*(from.x);
    	    Evaluate initial function value fn = 2*(.05p + .05q + r).
    	    Remember: constant term d has 2*seg_FRACTION bits of fraction.
	    fm = 2p ;			    : change in fn for main move 
	    fd = 2q ;			    : change in fn for secondary move 
	    fn = p+q+2(r >> seg_FRACTION);  : initial tracing difference 
    	*/
	fm = from.y * to.x;  fd = to.y * from.x;		
	fn = fm - fd;					/* r */
	fm = (to.y - from.y);				/* p */
	fd = (from.x - to.x);				/* q */
    	fn = fm + fd + ((fn >> seg_FRACTION) << 1);	/* p + q + 2 r */
    	fd <<= 1;	    /* fd = 2q   df/dy in fn for secondary move */
    	fm <<= 1;	    /* fm = 2p,  df/dx in fn for main move */
	xcnt = endpt.x - begpt.x;	    if (xcnt<0) xcnt = -xcnt;
	ycnt = endpt.y - begpt.y;	    if (ycnt<0) ycnt = -ycnt;
	
	/*  ------- L I N E    T R A C I N G  ----------
    	Implements Bresenham's tracing. It is given the initial value of 
    	the tracing function and the increments for a move in the main and 
    	secondary directions.
	*/    	
	bhdl = rm_AllocateBuffer( xcnt+ycnt+1 );
    	movesp = rm_InitMovesp(bhdl);	/* initializing the rook move buffer */
	if (xcnt && ycnt) 
	    do {    	
		if (fn < 0) {
		    fn += fm;   *(movesp) ++ = rm_XMOVE;  
		    if ( ! --xcnt) break;	
		} else {  
		    fn += fd;   *(movesp) ++ = rm_YMOVE;
		    if ( ! --ycnt) break;	
		}   	    	
	    } while (1);
    	while (xcnt--)	    	    	    	
	    *(movesp) ++ = rm_XMOVE;  
	while (ycnt--)	    	    	    	
	    *(movesp) ++ = rm_YMOVE;
    }
    *(movesp) = rm_FINISHED;
    tile_MarkTile( bhdl, &begpt, &endpt, line->bbox.lox, line->bbox.loy);
}
