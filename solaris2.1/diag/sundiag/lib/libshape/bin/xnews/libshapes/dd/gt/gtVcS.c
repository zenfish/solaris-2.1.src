#ident "@(#)gtVcS.c 1.9 91/07/07 LIBSHAPES_DD_GT SMI"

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


#ifndef SH_NO_GT

/*
 * GT zero width vector code
 *
 * Uses Hardware block fill function for horizontal and vertical vectors
 *
 * Diagonal vectors are drawn using direct frame buffer access
 * The code was copied from memory Shapes zero-width vector functions
 * in libshapes/dd/mem/memVcS2.c
 *
 * Assumes rop and plane mask have been loaded into H/W registers.
 * Functions in this file use ROP_SRC for all drawing
 *
 * Macros are compatible with GT simulator
 */

/*
 * TODO (from dd/mem/memVcS2.c):
 *
 * fix redundant m == ~0 test in VEC_V, VEC_XY op 0/15
 * Unroll VEC_XY
 */

#include "sh_pr_impl.h"

#include "di/sh_SCR.h"
#include "di/mpg.h"
#include "gt.h"
#include "gtRas.h"
#include "ras_mac.h"

#undef SUP1

/* types */
typedef	u_long	PIX1;
typedef	u_char	PIX8;
typedef	u_short	PIX16;
typedef	u_long	PIX32;

/* always use 32 bit tmp vars (SPARC compiler bogosity) */
typedef	PIX32	TMP1;
typedef	PIX32	TMP8;
typedef	PIX32	TMP16;
typedef	PIX32	TMP32;

/* left-, right-most bit of specified type */
#define	MSBIT(type)	((type) (1 << (sizeof (type) * 8 - 1)))
#define	LSBIT(type)	((type) 1)
#define	LEFTBIT(type)	ENDIAN(LSBIT,MSBIT)(type)
#define	RIGHTBIT(type)	ENDIAN(MSBIT,LSBIT)(type)

/* left and right shifts */
#define LSL(a,b)	((a) ENDIAN(>>,<<) (b))
#define LSR(a,b)	((a) ENDIAN(<<,>>) (b))
#define	LSL1(a)		IFSPARC(((a) + (a)), LSL((a),1))
#define	LSR1(a)		LSR((a),1)

#ifdef SUP1
/* depth 1 mask utilities */
#define	INITMASK(type,x) (LSR(LEFTBIT(type),(x)))
#define	SHIFTMASK(dir,m) ((m) = dir(LSL1,LSR1)(m))
#endif

/* Bresenham test */
#define	MINORSTEP(err)	((err) IFPIXRECT(>,>=) 0)

/* test for ~0 mask */
#ifndef GT_VEC_SW_PLANE_MASK
#define	NOMASK(depth,m)	(1)	/* mask in H/W */
#else
#define	NOMASK(depth,m)	(((PIX_T(depth)) (m)) == ((PIX_T(depth)) ~0))
#endif

/* misc. macros */
#define	YMAJOR()	(ymajor > 0)
#define	SWAPPED()	(ystep < 0)
#define	DRAWLEFT()	(xstep < 0)

#define	SWAP(a, b, t)	_STMT((t) = (a); (a) = (b); (b) = (t);)

#define	LABEL3(a,b,c)	_IDENT(_IDENT(_IDENT(_IDENT(a)_)b)_)c


/**************************************************************/

/* opcode dispatch macros */

/* For GT we only use ROP = SRC 0xC - real rop is in H/W register */

/* Not really CASE_OP anymore, All cases removed except for SRC */
#define	CASE_OP(macro,depth,cspeed,op,color,mask) _STMT( \
/*LABEL3(macro,depth,opC):*/ \
		macro(C,depth,cspeed,FAST,IFFALSE,IFTRUE); \
	 )




/* expand fast nomask cases */
#define	VEC_EXP(macro,op,depth,cspeed,ospeed,usetmp,nomask) \
	IFAND3(cspeed,ospeed,nomask,IFTRUET,IFFALSET)( \
		NOMASK(depth,m), \
		macro(op,depth,IFTRUE,usetmp,IFTRUE), \
		macro(op,depth,IFFALSE,usetmp,IFFALSE))

/**************************************************************/


/* depth 8/16/32 generic */
#define	VEC_XY(op,depth,cspeed,ospeed,usetmp,nomask) \
	VEC_EXP(_VEC_XY,op,depth,cspeed,ospeed,usetmp,nomask)

#define	_VEC_XY(op,depth,fast,usetmp,nomask) _STMT( \
	usetmp(TMP_T(depth) t; ,) \
	nomask( \
		k = _CAT(OP_ufgen,op)(k); \
	, \
		k = _CAT(OP_mfgen,op)(m,k); \
		m = _CAT(OP_mfmsk,op)(m); \
	) \
	IFAND3(IFUNROLL,fast,nomask, \
		_VEC_UXY(op,fast,usetmp,depth,nomask); \
	, \
	PR_LOOPVP(count, \
		nomask( \
			UPIXEL(op,*d,k); \
		, \
			MPIXEL(op,usetmp,*d,m,k,t); \
		) \
		if (MINORSTEP(err += maj_err)) { \
			PTR_INCR(PIX_T(depth) *, d, (int) min_step); \
			err -= min_err; \
		} \
		PTR_INCR(PIX_T(depth) *, d, (int) maj_step); ); ) )


/**************************************************************/

/*
 * unrolled generic loop
 * assumptions: op = 12, usetmp = no, nomask = yes, depth = 8
 */
#define	_VEC_UXY(op,speed,usetmp,depth,nomask) _STMT( \
	if (maj_step == 1) \
 		_VEC_UG(R); \
	else if (maj_step == -1) \
		_VEC_UG(L); \
	else \
		_VEC_UG(Y); \
	)

#define	_VEC_UG(a)	UNLOOP(count,_CAT(_UG_BEG,a),\
			_UG_BLOCK,_CAT(_UG_ARG,a),_CAT(_UG_INC,a),\
			_CAT(_UG_END,a))

#define	_UG_BEGY(n,u)
#define	_UG_BEGR(n,u)	(d -= (n))
#define	_UG_BEGL(n,u)	(d += (n))

#define	_UG_BLOCK(i,arg,inc) \
	arg(d,(i)) = k; \
	if ((err += maj_err) >= 0) { \
		d += (int) min_step; \
		err -= min_err; \
	} \
	inc(d)

#define	_UG_ARGY(p,i)	((p)[0])
#define	_UG_ARGR(p,i)	((p)[(i)])
#define	_UG_ARGL(p,i)	((p)[-(i)])

#define	_UG_INCY(p)	((p) += (int) maj_step)
#define	_UG_INCR(p)
#define	_UG_INCL(p)

#define	_UG_ENDY(n,u)
#define	_UG_ENDR(n,u)	(d += (u))
#define	_UG_ENDL(n,u)	(d -= (u))

/* unrolled loop (Duff's device) -- predecremented loop count */

#ifndef UNROLL
#ifndef GT_SIM		/* unrolled macros don't work with simulator */
#define	UNROLL		1
#endif
#endif

#if UNROLL
#define	IFUNROLL	IFTRUE
#else
#define	IFUNROLL	IFFALSE
#endif

#define	_UNROLL		16

#define UNLOOP(n,beg,mac,arg,inc,end) _STMT( \
	register int nf = ~(n) & (_UNROLL - 1); \
	beg(nf,_UNROLL); \
	switch (nf) { \
	case 0:	do {	{ mac(0,arg,inc); } \
	case 1:		{ mac(1,arg,inc); } \
	case 2:		{ mac(2,arg,inc); } \
	case 3:		{ mac(3,arg,inc); } \
	case 4:		{ mac(4,arg,inc); } \
	case 5:		{ mac(5,arg,inc); } \
	case 6:		{ mac(6,arg,inc); } \
	case 7:		{ mac(7,arg,inc); } \
	case 8:		{ mac(8,arg,inc); } \
	case 9:		{ mac(9,arg,inc); } \
	case 10:	{ mac(10,arg,inc); } \
	case 11:	{ mac(11,arg,inc); } \
	case 12:	{ mac(12,arg,inc); } \
	case 13:	{ mac(13,arg,inc); } \
	case 14:	{ mac(14,arg,inc); } \
	case 15:	{ mac(15,arg,inc); } \
		end(n,_UNROLL); \
		} while (((n) -= _UNROLL) >= 0); \
	} )

/**************************************************************/

#ifdef GT_SIM
int mytemp;
#define	MPIXEL(op,usetmp,d,m,k,t) _STMT( 	\
	mytemp = GT_FB_RD_VAR_DEPTH(&(d), depth); \
	usetmp((t) = mytemp;,) \
	mytemp = _CAT(OP_mfill,op)(usetmp((t), mytemp), (m), (k));	\
	GT_FB_ST_VAR_DEPTH(&(d), mytemp, depth); )

#define	MPIXEL32(op,usetmp,d,m,k,t) _STMT( 	\
	mytemp = GT_FB_RD_32(&(d)); \
	usetmp((t) = mytemp;,) \
	mytemp = _CAT(OP_mfill,op)(usetmp((t), mytemp), (m), (k));	\
	GT_FB_ST_32(&(d), mytemp); )


#define	UPIXEL(op,d,k)		(mytemp = GT_FB_RD_VAR_DEPTH(&(d), depth),\
	mytemp = _CAT(OP_ufill,op)(mytemp, (k)), 		\
	GT_FB_ST_VAR_DEPTH(&(d),mytemp, depth))

#define	UPIXEL32(op,d,k)	(mytemp = GT_FB_RD_32(&(d)),	\
	mytemp = _CAT(OP_ufill,op)(mytemp, (k)), GT_FB_ST_32(&(d),mytemp))
	
#else	/* ~GT_SIM */

#define	MPIXEL(op,usetmp,d,m,k,t) _STMT( \
	usetmp((t) = (d);,) \
	(d) = _CAT(OP_mfill,op)(usetmp((t), (d)), (m), (k)); )

#define	UPIXEL(op,d,k)		((d) = _CAT(OP_ufill,op)((d), (k)))
#endif

/* use same code for ops 1/4/7/13 */
#undef	OP_mfill4
#define	OP_mfill4(d,m,k) ((d) ^ ((m) & (((d) ^ dinv) | (k))))

#undef	OP_mrop4
#define	OP_mrop4(d,m,s)	((d) ^ ((m) & (((d) ^ dinv) | (s))))


#define GT_VERTICAL_VECTOR(x, y, length) Fill_Rectangle(x, y, 1, length)

#define GT_HORIZONTAL_VECTOR(x, y, length) Fill_Rectangle(x, y, length, 1)

/**************************************************************/


sh_gt_DC_Vectors(ras, opts, onpts, type, xoff, yoff)
	RASTER ras;
	Sgn16 *opts;
	int onpts;
	int type;	/* 0 = abs lines, 1 = rel lines, 2 = abs segs */
	Sgn32 xoff, yoff;
{
	u_int depth;			/* depth code 0..3 */
	int color;			/* foreground color */
	u_long planes;			/* plane mask */
	caddr_t image;			/* dst image pointer */
	int linebytes;			/* dst bytes per line */

	int notlast;			/* do not draw last pixel */

	ENTRY *shp;			/* clip shape pointer */
	int cx0, cy0, cx1, cy1;		/* clip rectangle */

	int x0, y0, x1, y1;		/* vector coords */
	int xn, yn;			/* next x, y */

	Sgn16 *pts;
	int npts;


	onpts--;
	xoff -= ras->ras_base.x;
	yoff -= ras->ras_base.y;

	image = (caddr_t) ras->RAS_DATA;
	linebytes = ras->RAS_LINEBYTES;

	notlast = Get_Context(FB_ctx, CTX_LINE_CAP) == CTX_CAP_NOTLAST;

	/*
 	 * Decode depth, color
	 */
	{
		register int rcolor;
		register int rdepth = ras->RAS_DEPTH;

		rcolor = FB_col;

		if (FB_disp & FB_DRAW_PLANES)
		    planes = FB_plane_enable;
		else
		    planes = ~0;

		switch (rdepth) {
#if SUP8
		case 8:
		    depth = 1;
		    break;
#endif SUP8
#if SUP16
		case 16:
		    depth = 2;
		    break;
#endif SUP16
#if SUP32
		case 32:
		    depth = 3;
		    break;
#endif SUP32
		default:
		    return PIX_ERR;
		}

		color = rcolor;
	}

	Begin_Solid_Raster(ras);


	/*
	 * Loop over clip rectangles
	 */
	shp = Get_Shape(Get_Raster(ras, ras_clip_shape), shape_data);

	while ((cy0 = shp[0]) != Y_EOL) {
		cy1 = shp[1];
		while ((cx0 = shp[2]) != X_EOL) {
			cx1 = shp[3];
			shp += 2;

			/*
			 * Loop over vectors
			 */

			npts = onpts;
			pts = opts;

			x0 = pts[0] + xoff;
			y0 = pts[1] + yoff;

			while (1) {
				if (type == 1) {
					xoff = x0;
					yoff = y0;
				}

				xn = x1 = pts[2] + xoff;
				yn = y1 = pts[3] + yoff;
				

{	/***************** draw vector */

	register int dx, dy;		/* delta x, delta y */
	register LOOP_T count;		/* pixel count minus 1 */

	/* vertical vectors */
	if ((dx = x1 - x0) == 0) {
		/* trivial reject -- x */
		if (x0 < cx0 || x0 >= cx1)
			goto nextvec;

		/* always draw downward */
		if (y0 < y1)
			y1 -= notlast;
		else {
			register int t;

			SWAP(y0, y1, t);
			y0 += notlast;
		}

		/* clip to y bounds */
		if (y0 < cy0)
			y0 = cy0;

		if (y1 >= cy1)
			y1 = cy1 - 1;

		/* reject */
		if ((dy = y1 - y0) < 0)
			goto nextvec;

		GT_VERTICAL_VECTOR(x0, y0, dy+1); /* length is dy+1 */

	}
	/* horizontal vectors */
	else if ((dy = y1 - y0) == 0) {

		/* trivial reject -- y */
		if (y0 < cy0 || y0 >= cy1)
			goto nextvec;

		/* always draw left to right */
		if (x0 < x1)
			x1 -= notlast;
		else {
			register int t;

			SWAP(x0, x1, t);
			x0 += notlast;
		}

		/* clip to x bounds */
		if (x0 < cx0)
			x0 = cx0;

		if (x1 >= cx1)
			x1 = cx1 - 1;

		/* reject */
		if ((dx = x1 - x0) < 0)
			goto nextvec;

		GT_HORIZONTAL_VECTOR(x0, y0, dx+1); /* length = dx+1 */
	}
	/* diagonal vectors */
	else {
		int ymajor;	/* > 0 means y major */
		int xstep;	/* > 0 means left to right */
		int ystep;	/* < 0 means endpoints swapped */

		register int err, maj_err, min_err;
		register int maj_step, min_step;
		register caddr_t daddr;

		Begin_Diagonal_Vector;

		/* always draw downward */
		if ((ystep = dy) < 0) {
			register int t;

			SWAP(x0, x1, t);
			SWAP(y0, y1, t);
			dy = -dy;
			dx = -dx;
		}

		/* compute x step */
		xstep = 1;
		if (dx < 0) {
			dx = -dx;
			xstep = -xstep;
		}

		/* compute Bresenham parameters */
		if ((ymajor = dy - dx) > 0) {
			count = dy;
			err = -dy;
			maj_err = dx << 1;
			min_err = dy << 1;
			maj_step = linebytes;
			min_step = xstep;

			if (DRAWLEFT())
				err--;
		}
		else {
			count = dx;
			err = -dx;
			maj_err = dy << 1;
			min_err = dx << 1;
			maj_step = xstep;
			min_step = linebytes;
		}

		/* chop off last pixel if necessary */
		if (notlast) {
			if (--count < 0)
				goto nextvec;

			if (SWAPPED())
				if (YMAJOR()) {
					y0++;
					if (MINORSTEP(err += maj_err)) {
						x0 += xstep;
						err -= min_err;
					}
				}
				else {
					x0 += xstep;
					if (MINORSTEP(err += maj_err)) {
						y0++;
						err -= min_err;
					}
				}
		}

		/* clip test */
		if (y0 < cy0 || y1 >= cy1 ||
			(DRAWLEFT() ?
				x1 < cx0 || x0 >= cx1 :
				x0 < cx0 || x1 >= cx1)) {
			BRES_CB cb;

			/* trivial reject */
			if (y1 < cy0 || y0 >= cy1 ||
				(DRAWLEFT() ?
					x0 < cx0 || x1 >= cx1 :
					x1 < cx0 || x0 >= cx1))
				goto nextvec;

			/* hard clipping */
			cb.oct = DRAWLEFT() ?
				(YMAJOR() ? 3 : 4) :
				(YMAJOR() ? 2 : 1) ;
			cb.dx = dx;
			cb.dy = dy;
			cb.xmin = (cx0) - x0;
			cb.ymin = (cy0) - y0;
			cb.xmax = (cx1) - x0 - 1;
			cb.ymax = (cy1) - y0 - 1;
			if (sh_clip_vec2d(&cb) == VECTOR_REJECT)
				goto nextvec;
			count = cb.count - 1;
			err = cb.err;
			x0 += cb.x1;
			y0 += cb.y1;
		}

		daddr = image + pr_product(y0, linebytes);

		{
			switch (depth) {

#define	G_CASE(depth,speed) { \
			register PIX_T(depth) *d; \
			register TMP_T(depth) m, k; \
			\
			d = (PIX_T(depth) *) daddr + x0; \
			k = color; \
			m = planes; \
			if (YMAJOR()) \
				min_step *= (depth) / 8; \
			else \
				maj_step *= (depth) / 8; \
			\
			CASE_OP(VEC_XY,depth,speed,op,k,m); \
			break; } \

			IFSUP8(default:
				case 1: G_CASE(8,FAST); ,)
			IFSUP16(case 2: G_CASE(16,SLOW); ,)
			IFSUP32(case 3: G_CASE(32,SLOW); ,)
			}
		}
	}
}	/***************** end of draw vector */

nextvec:

				if (type == 2) {
					if (npts <= 0)
						break;
					npts--;
					x0 = pts[4] + xoff;
					y0 = pts[5] + yoff;
					pts += 4;
				}
				else {
					if (--npts <= 0)
						break;
					x0 = xn;
					y0 = yn;
					pts += 2;
				}
			} /* vector loop */
		} /* x clip loop */
		shp += 3;	/* skip Y coords, X_EOL */
	} /* y clip loop */

	FB_pen.x = fracti(xn);
	FB_pen.y = fracti(yn);

	End_Solid_Raster;

	return 0;
}


sh_gt_Vect(ras, pt)
	RASTER ras;
	POINT_B2D *pt;
{
	Sgn16 pts[4];

	pts[0] = lfloorfr(FB_pen.x);
	pts[1] = lfloorfr(FB_pen.y);
	pts[2] = lfloorfr(pt->x);
	pts[3] = lfloorfr(pt->y);

	return sh_gt_DC_Vectors(ras, pts, 2, 0, (Sgn32) 0, (Sgn32) 0);
}
#endif /* SH_NO_GT */
