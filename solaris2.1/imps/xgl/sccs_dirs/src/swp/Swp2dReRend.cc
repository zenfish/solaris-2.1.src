/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)Swp2dReRend.cc 1.6     92/10/23 SMI"

#include "SwpCtx2dDef.h"
#include <math.h>
/*
 *
 *	
 *		integer 2D point generator for ellipses with rotation angle
 *
 * 	This code generates a point list for an ellipse.
 *		- xc, yc are the center of the ellipse
 *		- a, b are the major/minor axes of the ellipse (a = b
 *		  for a circle)
 *		- rot_ang is the angle in RADIANS that the MAJOR axis (a)
 *		  makes with the x-axis in MODEL COORDINATES
 *		- st_ang, end_ang are the starting and ending angle in
 *		  RADIANS for an arc of the ellipse (or circle)
 *		- ell_pts - a pointer to an array of integer points
 *
 * NOTE: The points are assumed to be in device coordinates (i.e. after
 * 	 transforming the point list)
 */

#define RAD_TO_DEG      57.295779513
#define DEG_TO_RAD      0.017453293

#ifndef PI
#define PI              3.141592654
#endif

#ifndef XGLI_ZERO_TOLERANCE
#define XGLI_ZERO_TOLERANCE     1.0e-30
#endif

#ifndef XGLI_NEAR_ZERO
#define XGLI_NEAR_ZERO( s) \
        (_ABS(s) < XGLI_ZERO_TOLERANCE)
#endif

#ifndef XGLI_ROUND
#define XGLI_ROUND(x)         ((int)(((x) > 0.0) ? (x) + 0.5 : (x) - 0.5))
#endif
                /* R ~= 1152 / 2 */
#define MAX_CIRCLE_RADIUS            600
#define XGLI_PIXELS_PER_SEGMENT      1
                /* ~ (2 * PI * R) / PIXELS_PER_SEGMENT */
#define MAX_PIXELS_IN_CIRCLE \
        ((int)( 7 * MAX_CIRCLE_RADIUS / XGLI_PIXELS_PER_SEGMENT))
#define MAX_PIXELS_IN_45_DEGREE_ARC  ((int)(MAX_PIXELS_IN_CIRCLE / 4))
#define BUFFER_MAX_PTS               (MAX_PIXELS_IN_CIRCLE)
#define SYM_MAX_PTS                  MAX_PIXELS_IN_45_DEGREE_ARC


#define GET_PTS_BUFFER(buff) ( (buff) ? (buff) :        \
    ((buff) = (Xgli_2d_gpoint *)malloc(BUFFER_MAX_PTS * sizeof(Xgli_2d_gpoint))))

#define MAXPOINTS 1000

static int
xgli_elliptical_arc(int, int, int, Xgl_pt_i2d*, Xgl_pt_i2d*, Xgli_point_list*,
			Xgl_usgn32);

static int
xgli_ellipse_pitteway (int, int, int, Xgli_point_list*, Xgl_usgn32);

static void
reverse_elliptical_arc(int, Xgl_pt_i2d*, Xgl_usgn32);

void
XglSwpCtx2dDef::createEllipticalArc(
Xgl_pt_flag_f2d	*center,	/* center point */
int 		a, 
int		b,		/* major and minor axes */
float		rot_ang,	/* rotation angle in radian */
float		st_ang,		/* start angle in radian */
float		end_ang,	/* end angle in radian */
Xgli_point_list*  pl)		/* ellipse points */
{
    register int	i, n;
    int			n_pts=0, q1, q2;
    Xgl_pt_i2d		stpt, endpt;
    int			st_angle, end_angle;
    Xgl_usgn32		step;

	step = sizeof(Xgl_pt_flag_i2d);

	st_angle  = XGLI_ROUND(st_ang * RAD_TO_DEG);
	end_angle = XGLI_ROUND(end_ang * RAD_TO_DEG);

	/* Punt if start angle equals to end angle */
	if (st_angle == end_angle)
		return;

	/* Arc greater than 360 degrees are drawn as circle */
	if (abs(end_angle - st_angle) >= 360) {
		n_pts = xgli_ellipse_pitteway(a, b, 0, pl, center->flag);
		goto translate_rotate;
	}
    
	/* Calculate starting and ending quadran */
	while (st_angle < 0)
		st_angle += 360;
	while (end_angle < 0)
		end_angle += 360;
	st_angle = (st_angle > 360) ? st_angle % 360 : st_angle;
	end_angle = (end_angle > 360) ? end_angle % 360 : end_angle;
	q1 = st_angle / 90 + 1;
	q2 = end_angle / 91 + 1;

	/* Simple cases */
	if ((q1 == q2)  && (end_angle > st_angle)) {
		/* Arc lies in a single quadran */
		if ((q1 == 2) || (q1 == 4)) {
			stpt.x  = XGLI_ROUND(a * cos(st_ang));
			stpt.y  = XGLI_ROUND(b * sin(st_ang));
			endpt.x = XGLI_ROUND(a * cos(end_ang));
			endpt.y = XGLI_ROUND(b * sin(end_ang));
		}
		else {
			stpt.x = XGLI_ROUND(a * cos(end_ang));
			stpt.y  = XGLI_ROUND(b * sin(end_ang));
			endpt.x = XGLI_ROUND(a * cos(st_ang));
			endpt.y = XGLI_ROUND(b * sin(st_ang));
		}
		n_pts = xgli_elliptical_arc(a, b, q1, &stpt, 
			&endpt, pl, center->flag);
		goto translate_rotate;
	}

	/* Arc spans across multiple quadrans */
	if (end_angle < st_angle) q2 += 4;
	/* Process partial quadran near start angle */
	switch (q1 % 4) {
	case 0 : /* fourth quadran */
		stpt.x  = XGLI_ROUND(a * cos(st_ang));
		stpt.y  = XGLI_ROUND(b * sin(st_ang));
		endpt.x = a;
		endpt.y = 0;
		n_pts = xgli_elliptical_arc(a, b, q1, &stpt, 
			&endpt, pl, center->flag);
	break;
	case 1 : /* first quadran */
		stpt.x  = 0;
		stpt.y  = b;
		endpt.x = XGLI_ROUND(a * cos(st_ang));
		endpt.y = XGLI_ROUND(b * sin(st_ang));
		n_pts = xgli_elliptical_arc(a, b, q1, &stpt, 
			&endpt, pl, center->flag);
		reverse_elliptical_arc(n_pts, (Xgl_pt_i2d*)pl->geom_ptr.base_ptr, step);
	break;
	case 2 : /* second quadran */
		stpt.x  = XGLI_ROUND(a * cos(st_ang));
		stpt.y  = XGLI_ROUND(b * sin(st_ang));
		endpt.x = -a;
		endpt.y = 0;
		n_pts = xgli_elliptical_arc(a, b, q1, &stpt, 
			&endpt, pl, center->flag);
	break;
	case 3 : /* third quadran */
		stpt.x  = 0;
		stpt.y  = -b;
		endpt.x = XGLI_ROUND(a * cos(st_ang));
		endpt.y = XGLI_ROUND(b * sin(st_ang));
		n_pts = xgli_elliptical_arc(a, b, q1, &stpt, 
			&endpt, pl, center->flag);
		reverse_elliptical_arc(n_pts, (Xgl_pt_i2d*)pl->geom_ptr.base_ptr, step);
	break;
	default: break;
	}
	
	/* Process full quadrans between start and end angles */
	for (i = q1 + 1; i < q2 ; i++) {
		switch (i % 4) {
		case 0:	/* fourth quadran */
			stpt.x  = 0;
			stpt.y = -b;
			endpt.x = a;
			endpt.y = 0;
			n_pts += xgli_elliptical_arc(a, b, i, &stpt, 
				&endpt, pl, center->flag);
		break;
		case 1:	/* first quadran */
			stpt.x = 0;
			stpt.y = b;
			endpt.x = a;
			endpt.y = 0;
			n = xgli_elliptical_arc(a, b, i, &stpt, 
				&endpt, pl, center->flag);
			reverse_elliptical_arc(n, (Xgl_pt_i2d*)XGLI_OFFSET(
				   pl->geom_ptr.base_ptr, n_pts * step), step);
			n_pts += n;
		break;
		case 2:	/* second quadran */
			stpt.x = 0;
			stpt.y = b;
			endpt.x = -a;
			endpt.y = 0;
			n_pts += xgli_elliptical_arc(a, b, i, &stpt, 
				&endpt, pl, center->flag);
		break;
		case 3:	/* third quadran */
			stpt.x = 0;
			stpt.y = -b;
			endpt.x = -a;
			endpt.y = 0;
			n = xgli_elliptical_arc(a, b, i, &stpt, 
				&endpt, pl, center->flag);
			reverse_elliptical_arc(n, (Xgl_pt_i2d*)XGLI_OFFSET(
                                   pl->geom_ptr.base_ptr, n_pts * step), step);
			n_pts += n;
		break;
		default: break;
		}
	}

	/* Process partial quadran near end angle */
	switch (q2 % 4) {
	case 0 : /* fourth quadran */
		stpt.x = 0;
		stpt.y = -b;
		endpt.x = XGLI_ROUND(a * cos(end_ang));
		endpt.y = XGLI_ROUND(b * sin(end_ang));
		n_pts += xgli_elliptical_arc(a, b, q2, &stpt, 
			&endpt, pl, center->flag);
	break;
	case 1 : /* first quadran */
		stpt.x = XGLI_ROUND(a * cos(end_ang));
		stpt.y = XGLI_ROUND(b * sin(end_ang));
		endpt.x = a;
		endpt.y = 0;
		n = xgli_elliptical_arc(a, b, q2, &stpt, 
			&endpt, pl, center->flag);
                reverse_elliptical_arc(n, (Xgl_pt_i2d*)XGLI_OFFSET(
                                   pl->geom_ptr.base_ptr, n_pts * step), step);
		n_pts += n;
	break;
	case 2 : /* second quadran */
		stpt.x = 0;
		stpt.y = b;
		endpt.x = XGLI_ROUND(a * cos(end_ang));
		endpt.y = XGLI_ROUND(b * sin(end_ang));
		n_pts += xgli_elliptical_arc(a, b, q2, &stpt, 
			&endpt, pl, center->flag);
	break;
	case 3 : /* third quadran */
		stpt.x = XGLI_ROUND(a * cos(end_ang));
		stpt.y = XGLI_ROUND(b * sin(end_ang));
		endpt.x = -a;
		endpt.y = 0;
		n = xgli_elliptical_arc(a, b, q2, &stpt, 
			&endpt, pl, center->flag);
                reverse_elliptical_arc(n, (Xgl_pt_i2d*)XGLI_OFFSET(
                                   pl->geom_ptr.base_ptr, n_pts * step), step);
		n_pts += n;
	break;
	default: break;
	}

translate_rotate :
	if (XGLI_NEAR_ZERO(rot_ang)) {
		/* Translate points to center */
/***		TRANSLATE ***/
	    register int		i;
	    register Xgl_pt_i2d		*ptr = (Xgl_pt_i2d*)(pl->geom_ptr.base_ptr);
	    register Xgl_usgn32		step = pl->geom_ptr.step_size;
	    for (i = 0; i < n_pts; i++) {
		ptr->x += (int)center->x;
		ptr->y =  (int)center->y - ptr->y;
		XGLI_INCR(ptr, Xgl_pt_i2d*, step);
	    }
	}
	else {
/***		TRANSFORM ***/
		/* Transform points to center + rotation angle */
		     float		mx[4];
		     double		drot = -(double)rot_ang;
	    register float		*f, x1, x2, y1, y2;
	    register Xgl_pt_i2d		*pt = (Xgl_pt_i2d*)(pl->geom_ptr.base_ptr);
	    register int		i;
	    register Xgl_usgn32		step = pl->geom_ptr.step_size;

	    mx[0] = cos(drot);		mx[2] = sin(drot);
	    mx[1] = -sin(drot);  	mx[3] = cos(drot);
	    for (i = 0; i < n_pts; i++) {
		f = mx;
		x1 = pt->x;
		y1 = pt->y;
		x2  = x1 * (*f++);
		x2 += (y1 * (*f++));
		pt->x = (Xgl_sgn32)x2 + (int)(center)->x;
		y2  = x1 * (*f++);
		y2 += (y1 * (*f));
		pt->y = (int)(center)->y - (Xgl_sgn32)y2;
		XGLI_INCR(pt, Xgl_pt_i2d*, step);
	    }
	}
}

static void
reverse_elliptical_arc(
int n, 
Xgl_pt_i2d*	buf,
Xgl_usgn32	step)
{
    register int 		i, it;
             Xgl_pt_i2d		tmpt;

    it = n-- / 2;
    for (i = 0 ; i < it ; i++) {
	tmpt = *(Xgl_pt_i2d*)XGLI_OFFSET(buf, step * i);
	*(Xgl_pt_i2d*)XGLI_OFFSET(buf, step * i) = 
				*(Xgl_pt_i2d*)XGLI_OFFSET(buf, step * (n - i));
	*(Xgl_pt_i2d*)XGLI_OFFSET(buf, step * (n - i)) = tmpt;
    } 
}

/*
 * Utility functions for drawing ellipses
 */


/*  Private data types (use fract)  */

typedef int	fract;	  	     /* fraction -- sign and 15.16 */

typedef	struct cx_frpoint {	     /* cx_frpoint: pt in fract space */
	fract	x;
	fract	y;
} Cx_frpoint;

typedef struct cx_intpoint {  	     /* cx_intpoint: 
					pt in rounded fract space */
	int	x;
	int	y;
} Cx_intpoint;

typedef struct rational {	     /* rational: 
					any rational number, num/den */
	int	num;
	int	den;
} Rational;


/*  Homogeneous quadratic in two variables, used for implicit equation  */

typedef	struct cx_implicit {	     /* cx_implicit: quadratic coefficients */
	int	alpha;
	int	beta;
	int	gamma;
	int	delta;
	int	epsilon;
	int	zeta;
} Cx_implicit;

/*  Triangles to describe a conic  */

typedef	struct frconic  {	     /* frconic: a fractional triangle */
	struct	cx_frpoint A; 	     /* triangle (fract) */
	struct	cx_frpoint B;
	struct	cx_frpoint C;
	fract	sh;		     /* sharpness (fract) */
} Frconic;

typedef	struct intconic {	     /* intconic: an integer triangle */
	struct	cx_intpoint A;	     /* triangle (integer) */
	struct	cx_intpoint B;
	struct	cx_intpoint C;
	struct	rational    sh;	     /* sharpness (num/den) */
} Intconic;

typedef	struct frellipse {	     /* frellipse: a fractional double triangle */
	struct	frconic	cp1;	     /* triangle #1 */
	struct	frconic	cp2;	     /* triangle #2 */
} Frellipse;


/*  `fract' math macros  */

#define frrsh(i,n)		((i)>>(n))
#define frlsh(i,n)		((i)<<(n))
#define fracti(i)		((fract)((i)<<16))
#define floorfr(x)		((x)>>16)
#define roundfr(x)		(((x)+fraction(1,2))>>16)
#define frabs(x)		abs(x)
#define fraction(num, denom)	(fracti(num)/(denom))

#define FRHALFSQRT2		((fract)46341) /* exactly 0.707107543945312  */
#define MAXNUM			fracti(15)     /* max numerator rationalize */
#define MAXDEN			fracti(25)     /* max denominator rationalize */
#define EPSILON			fraction(1,256)
#define	TRI			200	       /* number temp triangles max */


Xgl_pt_i2d	*cx_pitteway();
struct frconic	*carve(),
		*carveh(),
		*carvev(),
		*carved(),
		*carves();
fract		turn();
void		subdivide(),
		discretize(),
		center(),
		rationalize();

#define	MIN(a,b)	((a) < (b)) ? (a) : (b)

#define  POINT_GEN(xx,yy)                                               \
		point_er->x = (xx);				\
		point_er->y = (yy);				\
		((Xgl_pt_flag_i2d*)point_er)->flag = flag;	\
		XGLI_INCR(point_er,Xgl_pt_i2d*,step);

#define FR(x)		fraction(6,(x)*10)	/* sharpness correction */
static fract	shadjust[20] = {
	     0, FR( 1), FR( 2), FR( 3), FR( 4),
	FR( 5), FR( 6), FR( 7), FR( 8), FR( 9),
	FR(10), FR(11), FR(12), FR(13), FR(14),
	FR(15), FR(16), FR(17), FR(18), FR(19)
};

/*	sin() Table, 16 bits of fraction		*/
/*	sin(deg)=tab[deg] and cos(deg)=tab[deg+90]	*/

static fract trig_table[270] = {
	0,	/* 0 */  	1143,	/* 1 */  	2287,	/* 2 */
	3429,	/* 3 */  	4571,	/* 4 */  	5711,	/* 5 */
	6850,	/* 6 */  	7986,	/* 7 */  	9120,	/* 8 */
	10252,	/* 9 */  	11380,	/* 10 */ 	12504,	/* 11 */
	13625,	/* 12 */ 	14742,	/* 13 */ 	15854,	/* 14 */
	16961,	/* 15 */ 	18064,	/* 16 */ 	19160,	/* 17 */
	20251,	/* 18 */ 	21336,	/* 19 */ 	22414,	/* 20 */
	23486,	/* 21 */ 	24550,	/* 22 */ 	25606,	/* 23 */
	26655,	/* 24 */ 	27696,	/* 25 */ 	28729,	/* 26 */
	29752,	/* 27 */ 	30767,	/* 28 */ 	31772,	/* 29 */
	32767,	/* 30 */ 	33753,	/* 31 */ 	34728,	/* 32 */
	35693,	/* 33 */ 	36647,	/* 34 */ 	37589,	/* 35 */
	38521,	/* 36 */ 	39440,	/* 37 */ 	40347,	/* 38 */
	41243,	/* 39 */ 	42125,	/* 40 */ 	42995,	/* 41 */
	43852,	/* 42 */ 	44695,	/* 43 */ 	45525,	/* 44 */
	46340,	/* 45 */ 	47142,	/* 46 */ 	47929,	/* 47 */
	48702,	/* 48 */ 	49460,	/* 49 */ 	50203,	/* 50 */
	50931,	/* 51 */ 	51643,	/* 52 */ 	52339,	/* 53 */
	53019,	/* 54 */ 	53683,	/* 55 */ 	54331,	/* 56 */
	54963,	/* 57 */ 	55577,	/* 58 */ 	56175,	/* 59 */
	56755,	/* 60 */ 	57319,	/* 61 */ 	57864,	/* 62 */
	58393,	/* 63 */ 	58903,	/* 64 */ 	59395,	/* 65 */
	59870,	/* 66 */ 	60326,	/* 67 */ 	60763,	/* 68 */
	61183,	/* 69 */ 	61583,	/* 70 */ 	61965,	/* 71 */
	62328,	/* 72 */ 	62672,	/* 73 */ 	62997,	/* 74 */
	63302,	/* 75 */ 	63589,	/* 76 */ 	63856,	/* 77 */
	64103,	/* 78 */ 	64331,	/* 79 */ 	64540,	/* 80 */
	64729,	/* 81 */ 	64898,	/* 82 */ 	65047,	/* 83 */
	65176,	/* 84 */ 	65286,	/* 85 */ 	65376,	/* 86 */
	65446,	/* 87 */ 	65496,	/* 88 */ 	65526,	/* 89 */
	65536,	/* 90 */ 	65526,	/* 91 */ 	65496,	/* 92 */
	65446,	/* 93 */ 	65376,	/* 94 */ 	65286,	/* 95 */
	65176,	/* 96 */ 	65047,	/* 97 */ 	64898,	/* 98 */
	64729,	/* 99 */ 	64540,	/* 100 */ 	64331,  /* 101 */
	64103,	/* 102 */ 	63856,  /* 103 */ 	63589,  /* 104 */
	63302,	/* 105 */ 	62997,	/* 106 */ 	62672,  /* 107 */
	62328,	/* 108 */ 	61965,	/* 109 */ 	61583,	/* 110 */
	61183,	/* 111 */ 	60763,	/* 112 */ 	60326,	/* 113 */
	59870,	/* 114 */ 	59395,	/* 115 */ 	58903,	/* 116 */
	58393,	/* 117 */ 	57864,	/* 118 */ 	57319,	/* 119 */
	56755,	/* 120 */ 	56175,	/* 121 */ 	55577,	/* 122 */
	54963,	/* 123 */ 	54331,	/* 124 */ 	53683,	/* 125 */
	53019,	/* 126 */ 	52339,	/* 127 */ 	51643,	/* 128 */
	50931,	/* 129 */ 	50203,	/* 130 */ 	49460,	/* 131 */
	48702,	/* 132 */ 	47929,	/* 133 */ 	47142,	/* 134 */
	46340,	/* 135 */ 	45525,	/* 136 */ 	44695,	/* 137 */
	43852,	/* 138 */ 	42995,	/* 139 */ 	42125,	/* 140 */
	41243,	/* 141 */ 	40347,	/* 142 */ 	39440,	/* 143 */
	38521,	/* 144 */ 	37589,	/* 145 */ 	36647,	/* 146 */
	35693,	/* 147 */ 	34728,	/* 148 */ 	33753,	/* 149 */
	32767,	/* 150 */ 	31772,	/* 151 */ 	30767,	/* 152 */
	29752,	/* 153 */ 	28729,	/* 154 */ 	27696,	/* 155 */
	26655,	/* 156 */ 	25606,	/* 157 */ 	24550,	/* 158 */
	23486,	/* 159 */ 	22414,	/* 160 */ 	21336,	/* 161 */
	20251,	/* 162 */ 	19160,	/* 163 */ 	18064,	/* 164 */
	16961,	/* 165 */ 	15854,	/* 166 */ 	14742,	/* 167 */
	13625,	/* 168 */ 	12504,	/* 169 */ 	11380,	/* 170 */
	10252,	/* 171 */ 	9120,	/* 172 */ 	7986,	/* 173 */ 
	6850,	/* 174 */ 	5711,	/* 175 */ 	4571,	/* 176 */ 
	3429,	/* 177 */ 	2287,	/* 178 */ 	1143,	/* 179 */ 
	0,	/* 180 */ 	-1143,	/* 181 */ 	-2287,	/* 182 */
	-3429,	/* 183 */ 	-4571,	/* 184 */ 	-5711,	/* 185 */
	-6850,	/* 186 */ 	-7986,	/* 187 */ 	-9120,	/* 188 */
	-10252,	/* 189 */ 	-11380,	/* 190 */ 	-12504,	/* 191 */
	-13625,	/* 192 */ 	-14742,	/* 193 */ 	-15854,	/* 194 */
	-16961,	/* 195 */ 	-18064,	/* 196 */ 	-19160,	/* 197 */
	-20251,	/* 198 */ 	-21336,	/* 199 */ 	-22414,	/* 200 */
	-23486,	/* 201 */ 	-24550,	/* 202 */ 	-25606,	/* 203 */
	-26655,	/* 204 */ 	-27696,	/* 205 */ 	-28729,	/* 206 */
	-29752,	/* 207 */ 	-30767,	/* 208 */ 	-31772,	/* 209 */
	-32768,	/* 210 */ 	-33753,	/* 211 */ 	-34728,	/* 212 */
	-35693,	/* 213 */ 	-36647,	/* 214 */  	-37589,	/* 215 */
	-38521,	/* 216 */ 	-39440,	/* 217 */ 	-40347,	/* 218 */
	-41243,	/* 219 */ 	-42125,	/* 220 */ 	-42995,	/* 221 */
	-43852,	/* 222 */ 	-44695,	/* 223 */ 	-45525,	/* 224 */
	-46340,	/* 225 */ 	-47142,	/* 226 */ 	-47929,	/* 227 */
	-48702,	/* 228 */ 	-49460,	/* 229 */ 	-50203,	/* 230 */
	-50931,	/* 231 */ 	-51643,	/* 232 */ 	-52339,	/* 233 */
	-53019,	/* 234 */ 	-53683,	/* 235 */ 	-54331,	/* 236 */
	-54963,	/* 237 */ 	-55577,	/* 238 */ 	-56175,	/* 239 */
	-56755,	/* 240 */ 	-57319,	/* 241 */ 	-57864,	/* 242 */
	-58393,	/* 243 */ 	-58903,	/* 244 */ 	-59395,	/* 245 */
	-59870,	/* 246 */ 	-60326,	/* 247 */ 	-60763,	/* 248 */
	-61183,	/* 249 */ 	-61583,	/* 250 */ 	-61965,	/* 251 */
	-62328,	/* 252 */ 	-62672,	/* 253 */ 	-62997,	/* 254 */
	-63302,	/* 255 */ 	-63589,	/* 256 */ 	-63856,	/* 257 */
	-64103,	/* 258 */ 	-64331,	/* 259 */ 	-64540,	/* 260 */
	-64729,	/* 261 */ 	-64898,	/* 262 */ 	-65047,	/* 263 */
	-65176,	/* 264 */ 	-65286,	/* 265 */ 	-65376,	/* 266 */
	-65446,	/* 267 */ 	-65496,	/* 268 */ 	-65526 	/* 269 */
};

/*  NOTE:  `tri_carved' array is here to avoid huge stack allocation  */
/* 	   for automatic variables (kernel simulation dies).	      */

static struct	frconic tri_carved[TRI];		/* temp triangles */

static int
xgli_elliptical_arc(
int 		a, 
int		b,		/* major & minor axes */
int		q,		/* quadran */
Xgl_pt_i2d	*stpt, 
Xgl_pt_i2d	*endpt,		/* start and end points */
Xgli_point_list	*pl,		/* buffer */
Xgl_usgn32	flag)		/* edge flag for this arc */
{
    /*  Draw an ellipse as a (Xgl_pt_i2d *) of a given (a,b).	*/
    /*  This is a modification of Sheue-Ling's Bresenham	*/
    /*  Conic algorithm.  					*/

    register Xgl_pt_i2d		*ptr_pixel;
    register int            	x, y, n;
    register int            	err, R, D, dR, dD;
    register int            	S, T, P;
	     Xgl_usgn32		step;
 
    n = 0;
    err = 0;
    R = b * b;
    D = a * a  * (1 - 2 * b);
    dR = 2 * b * b;
    dD = 2 * a * a;
    ptr_pixel = (Xgl_pt_i2d*)pl->geom_ptr.current_ptr;
    step = pl->geom_ptr.step_size;

    switch (q % 4) {
      case 0 :  /* Fourth Quadran */
        x = 0;
        y = -b;
        while (y < endpt->y) {
            if (((S = err + R) < 0) || ((T = S + D) <= 0) && (S < -T)) {
            	err = S; R += dR; x++;
            } else if ((T <= 0) || ((P = err + D) <= 0) && (T < -P)) {
              	err = T; D += dD; R += dR; x++; y++;
            } else {
              	err = P; D += dD; y++;
            }
	    if (y >= stpt->y) {
              	ptr_pixel->x = x;
              	ptr_pixel->y = y;
		if(flag)
		    ((Xgl_pt_flag_i2d*)ptr_pixel)->flag = XGL_DRAW_EDGE;
		XGLI_INCR(ptr_pixel, Xgl_pt_i2d*, step);
              	n++;
	    }
        }
	break;
      case 1 : 	/* First Quadran */
	x = 0;
	y = b;
        while (y > endpt->y) {
            if (((S = err + R) < 0) || ((T = S + D) <= 0) && (S < -T)) {
                err = S; R += dR; x++;
            } else if ((T <= 0) || ((P = err + D) <= 0) && (T < -P)) {
                err = T; D += dD; R += dR; x++; y--;
            } else {
                err = P; D += dD; y--;
            }
	    if (y <= stpt->y) {
                ptr_pixel->x = x;
                ptr_pixel->y = y;
		if(flag)
		    ((Xgl_pt_flag_i2d*)ptr_pixel)->flag = XGL_DRAW_EDGE;
                XGLI_INCR(ptr_pixel, Xgl_pt_i2d*, step);
                n++;
	    }
        }
	break;
      case 2 : 	/* Second Quadran */
        x = 0;
        y = b;
        while (y > endpt->y) {
            if (((S = err + R) < 0) || ((T = S + D) <= 0) && (S < -T)) {
                err = S; R += dR; x--;
            } else if ((T <= 0) || ((P = err + D) <= 0) && (T < -P)) {
                err = T; D += dD; R += dR; x--; y--;
            } else {
                err = P; D += dD; y--;
            }
	    if (y <= stpt->y) {
                ptr_pixel->x = x;
                ptr_pixel->y = y;
                ((Xgl_pt_flag_i2d*)ptr_pixel)->flag = flag;
                XGLI_INCR(ptr_pixel, Xgl_pt_i2d*, step); 
                n++;
	    }
	}
	break;
      case 3 : 	/* Third Quadran */
	x = 0;
	y = -b;
        while (y < endpt->y) {
            if (((S = err + R) < 0) || ((T = S + D) <= 0) && (S < -T)) {
                err = S; R += dR; x--;
            } else if ((T <= 0) || ((P = err + D) <= 0) && (T < -P)) {
                err = T; D += dD; R += dR; x--; y++;
            } else {
                err = P; D += dD; y++;
            }
	    if (y >= stpt->y) {
               	ptr_pixel->x = x;
             	ptr_pixel->y = y;
                ((Xgl_pt_flag_i2d*)ptr_pixel)->flag = flag;
                XGLI_INCR(ptr_pixel, Xgl_pt_i2d*, step);
             	n++;
	    }
        }
	break;
    }
    ptr_pixel->x = endpt->x;
    ptr_pixel->y = endpt->y;
    ((Xgl_pt_flag_i2d*)ptr_pixel)->flag = flag; 
    XGLI_INCR(ptr_pixel, Xgl_pt_i2d*, step); 
    pl->geom_ptr.current_ptr = (void*)ptr_pixel;
    pl->current_num_points += ++n;
    return (n);
}
 

static fract
frmul(                         /* Compute a*b */
    register fract a, 
    register fract b)
{
    /*
     * A fract is a fixed point number that is 32 bits wide, the bottom 16
     * bits are the fractional part.  If you multiplied a & b together as
     * integers the product would be the MIDDLE 32 bits of the 64 bit
     * product.  Integer multiplication in C returns the low order bits,
     * so cross multiplications of the 16 bit halves need to be done.
     */
    register unsigned short ah,
                bh;
    register    neg = 0;
    if (a < 0)
        a = -a, neg = ~neg;
    if (b < 0)
        b = -b, neg = ~neg;
    ah = a >> 16;
    bh = b >> 16;
    a = (fract)(((unsigned long)((unsigned short)a * (unsigned short)b) >> 16)
         + ((ah * bh) << 16)
         + ah * (unsigned short)b
         + (unsigned short)a * bh);
    return neg ? -a : a;
}

static fract
frdiv(                         /* a/b */
    register fract a, 
    register fract b)
{                               /* Uses simple old-fashioned shift & subtract */    register    neg = 0;
    register    ret,
                bit;
    if (a < 0)
        a = -a, neg = ~neg;
    if (b < 0)
        b = -b, neg = ~neg;
    if (b == 0 || a == 0)
        return 0;
    ret = 0;
    bit = 0x10000;
    while (b < a && (b<<1)>0)
        b <<= 1, bit <<= 1;
    while (a && b) {
        if (a >= b) {
            a -= b;
            ret |= bit;
        }
        b >>= 1;
        bit >>= 1;
    }
    return neg ? -ret : ret;
}

static fract
frsqrt(                       /* sqrt(x) */
    register fract x)
{
    register    root,
                temp;
    if (x <= 0)
        return 0;
    root = temp = x;            /* Compute initial approximation */
    if (temp > fracti(1)) {
        while (temp > fracti(1))
            root >>= 1, temp >>= 2;
    }
    else {
        while (temp < fracti(1))
            root <<= 1, temp <<= 2;
    }
    /* Then three Newton/Raphson iterations */
    root = (root + frdiv(x, root)) >> 1;
    root = (root + frdiv(x, root)) >> 1;
    root = (root + frdiv(x, root)) >> 1;
    /* root = (root + frdiv(x, root)) >> 1; */
    return root;
}


int
xgli_ellipse_sincos(
int		a, 
int		b,		/* major & minor axes */
float		st_ang,		/* start angle in radian*/
float		end_ang,	/* end angle in radian */
Xgli_point_list     *pl)      	/* buffer */
{

    register Xgl_pt_i2d	*pt;
    register int	i, start, end;
    register float	theta, inc;
    register Xgl_usgn32 step;

    pt = (Xgl_pt_i2d*)pl->geom_ptr.current_ptr;
    step = pl->geom_ptr.step_size;
    start = XGLI_ROUND(st_ang * RAD_TO_DEG);
    end = XGLI_ROUND(end_ang * RAD_TO_DEG);

    while (start < 0)
	start += 360;
    while (end < 0)
	end += 360;
    while (end < start)
	end += 360;
    inc = DEG_TO_RAD; 
    for (i = start, theta = start * inc; i <= end ; i++, 
					XGLI_INCR(pt, Xgl_pt_i2d*, step)) {
	pt->x = (int)(a * cos(theta));
	pt->y = (int)(b * sin(theta));
	theta += inc;
    }
    return (end - start + 1);
}

static Xgl_pt_i2d *
enchain(Xgl_pt_i2d*, struct frconic*, int, int, Xgl_usgn32);

static int
xgli_ellipse_pitteway (
int  	a, 
int	b,		/* major and minor axis */
int   	angle,		/* rotation angle */
Xgli_point_list* pl,	/* point buffer */
Xgl_usgn32	flag)	/* edge flag for this ellipse */

{

	/*  Draw an ellipse as a (Xgl_pt_i2d *) of a given (a,b).	*/
	/*  This is a modification of Vaughan Pratt's Pitteway	*/
	/*  Conic algorithm.  The variable `curve' MUST be +1	*/
	/*  to force triangle carving at diagonals.		*/
	/*  This is a mod of the pr_curve generating version.	*/


	Xgl_pt_i2d *next_pixel_table, *pixel_table;
	register fract	 a_cos_theta, b_sin_theta, 
			 a_sin_theta, b_cos_theta; 
		 fract	 sin_theta, cos_theta;
	register Xgl_pt_i2d *half_pixel,
			 *ptr_pixel,
			 *point_er;		/* for point() */
	register int	 count=0;

	struct frellipse cp;
	Xgl_usgn32	step = sizeof(Xgl_pt_flag_i2d);

	while (angle < 0)
		angle += 360;
	sin_theta = trig_table[angle % 180];
	cos_theta = trig_table[(angle + 90) % 180];
	a_cos_theta = (fract) (a * cos_theta);	/* useful constants for rot */
	b_sin_theta = (fract) (b * sin_theta);
	a_sin_theta = (fract) (a * sin_theta);
	b_cos_theta = (fract) (b * cos_theta);

	/*  Compute the two triangles for the bezier for the upper half of    */
	/*  the rotated ellipse.  The lower half will be found via symmetry.  */

	cp.cp1.A.x =  a_cos_theta;
	cp.cp1.A.y =  a_sin_theta;

	cp.cp1.B.x = -b_sin_theta+a_cos_theta;
	cp.cp1.B.y =  b_cos_theta+a_sin_theta;

	cp.cp1.C.x = -b_sin_theta;
	cp.cp1.C.y =  b_cos_theta;

	cp.cp1.sh  =  FRHALFSQRT2;


	cp.cp2.A.x =  cp.cp1.C.x;
	cp.cp2.A.y =  cp.cp1.C.y;

	cp.cp2.B.x = -b_sin_theta-a_cos_theta;
	cp.cp2.B.y =  b_cos_theta-a_sin_theta;

	cp.cp2.C.x = -a_cos_theta;
	cp.cp2.C.y = -a_sin_theta;

	cp.cp2.sh  =  cp.cp1.sh;

	/*  Now compute the top half ellipse and place coordinates in the    */
	/*  array starting at *next_pixel_table.  Return with		     */
	/*  *next_pixel_table pointing PAST the last valid coordinate pair.  */

	next_pixel_table = pixel_table = (Xgl_pt_i2d*)pl->geom_ptr.base_ptr;
	next_pixel_table = enchain ((Xgl_pt_i2d*)(pl->geom_ptr.base_ptr),
				     (struct frconic *) &cp, 2, 1, flag);

	/*  Now compute via symmetry the bottom half of the ellipse  */

	point_er = half_pixel = next_pixel_table;
	for (ptr_pixel = pixel_table, count = 0; ptr_pixel < half_pixel;count++)
 	{
		POINT_GEN (-(ptr_pixel->x), -(ptr_pixel->y));
		XGLI_INCR(ptr_pixel, Xgl_pt_i2d*, step);
	}

	pl->current_num_points = count = count * 2;
	pl->geom_ptr.current_ptr = (void*) next_pixel_table;

	return count;
}

static struct frconic *
carve(struct frconic*, struct frconic*, int, int);

static void
discretize(register struct intconic*, register struct frconic*);

static void
center(register struct intconic*);

static Xgl_pt_i2d *
cx_pitteway(Xgl_pt_i2d*, struct	cx_implicit*, struct intconic*,
				int, int, int, int, int, Xgl_usgn32);

static void
implicitize(register struct cx_implicit*, register struct intconic*);

/* enchain:  discretize src[0:n] (a "polyconic") into a Xgl_pt_i2d*
 *
 *	     there are `n' triangles
 *
 * curve = -1: break at diagonals, for use as boundary
 *	    0: for use as boundary
 *	    1: for use by pr_curve (*must* break at diagonals)
 *
 *
 *
 */

static Xgl_pt_i2d *
enchain(
Xgl_pt_i2d  *dst,
struct frconic *src,
int    		n, 
int		curve,
Xgl_usgn32	flag)
{
	struct	cx_implicit	im;
	struct	frconic		*tp, *tlim;	/* temp triangles */
	struct	intconic	ic;		/* integer coords */
	int   			curve1;		/* flags */

	int			px, py,		/* start real pixel each tri */
				ix, iy;		/* increments each axis */

	Xgl_pt_i2d		*dstp;		/* for cx_pitteway loop */



	dstp = dst;				/* multiple triangles */


	/*  Carve src into separate triangles, t->tlim.        */
	/*  Based on horizontal and vertical tangents,         */
	/*  diagonals, and whether abs(dx) and abs(dx) <= 150  */

	tlim = carve(tri_carved, src, n, curve);

	/*  Do the job for each temp triangle  */

	for (tp = tri_carved; tp < tlim; tp++) {


                /*  For cx_pitteway():                             */
                /*                                                 */
		/*  curve1 = 0  if curve = 0 or -1 	 	   */
		/*  	     +1 if curve = 1 and dx>dy  (x major)  */
		/*           -1 if curve = 1 and dx<=dy (y major)  */

		curve1 = curve > 0?
				(frabs(tp->C.x-tp->A.x)>frabs(tp->C.y-tp->A.y))?
					1: -1:
				0;

		/*  Round triangle coords (A,B,C) to ic and rationalize  */
		/*  (get numerator/denominator) the sharpness factor     */
		discretize(&ic, tp);


		/*  start up coordinates  */
		px = ic.A.x,   py = ic.A.y;


		/*  Retranslate triangle to center (A+C)/2  */
		center(&ic);



		/*  Normalize direction to left and down  */
		/*  Set right and up flags to remember	  */
		if (ic.C.x - ic.A.x > 0) {		/* right */
			ic.A.x = -ic.A.x, ic.B.x = -ic.B.x, ic.C.x = -ic.C.x;
			ix = 1;
		} else
			ix = -1;
		if (ic.C.y - ic.A.y > 0) {		/* up */
			ic.A.y = -ic.A.y, ic.B.y = -ic.B.y, ic.C.y = -ic.C.y;
			iy = 1;
		} else
			iy = -1;

		/*  Compute coefficients of the 2nd order polynomial  */
		/*  (alpha)*x*x + 2*(beta)*x*y + (gamma)*y*y +	      */
		/*  2*(delta)*x + 2*(epsilon)*y + (zeta) = 0	      */
		implicitize(&im, &ic);


		/*  Finally, compute Xgl_pt_i2d array using Pitteway  */
		/*  Return past last one used, each triangle	 */
		dstp = cx_pitteway(dstp,
				   &im, &ic, curve1,
				   px, py, ix, iy, flag);

	}

	return dstp;

}


static struct frconic *
carvev(register struct frconic*, register struct frconic*, int);

static fract
turn(fract, fract, fract, fract);

static void
subdivide(register struct frconic*, register struct frconic*, fract,
	register struct frconic*);

/****
 ****	carve
 ****
 ****		Carve source integer triangles into smaller triangles
 ****		at vertical and horizontal tangents and at diagonals
 ****		and to make sure that abs(dx) and abs(dy) are <= 150
 ****		and 1/5 < sharpness < 3.87.
 ****
 ****		There are `n' input triangles.
 ****
 ****		Uses carve{v,h,d,s}
 ****
 ****/

static struct frconic *
carve(
	struct frconic *dst, 
	struct frconic *src,
	int n,
	int diag)
{
	register struct frconic *d, *s;

	for (d = dst, s = src; s < src + n; s++)
		d = carvev(d, s, diag);

	return d;
}


static struct frconic *
carveh(register struct frconic*, register struct frconic*, int);

static struct frconic *
carves(register struct frconic*, register struct frconic*);

static struct frconic *
carved(register struct frconic*, register struct frconic*);

static struct frconic *
carvev(
	register struct frconic *dst, 
	register struct frconic *s,
	int diag)
{
	struct frconic a1, a2;
	fract t;
	if ((s->A.x < s->B.x && s->B.x > s->C.x) ||
	    (s->A.x > s->B.x && s->B.x < s->C.x)) {
		/* subdivide at a vertical tangent */
		t = turn(s->A.x, s->B.x, s->C.x, s->sh);	/* get slope */
		if (t == fracti(0) || t == fracti(1))
			goto whole;		/* A or C x lineup B */
		subdivide(&a1, &a2, t, s);	/* 2 arcs, cut at `t' */
		a1.B.x = a2.B.x = a1.C.x;	/* straighten up vert */
		return carveh(carveh(dst,&a1,diag),&a2,diag); /* carve both */
	} else
whole:		return carveh(dst,s,diag);/* carve only 1 horiz/vert line */
}



static struct frconic *
carveh(
	register struct frconic *dst, 
	register struct frconic *s,
	int diag)
{
	struct frconic a1, a2;
	fract t;
	if ((s->A.y < s->B.y && s->B.y > s->C.y) ||
		   (s->A.y > s->B.y && s->B.y < s->C.y)) {
		/* subdivide at a horizontal tangent */
		t = turn(s->A.y, s->B.y, s->C.y, s->sh);
		if (t == fracti(0) || t == fracti(1))
			goto whole;
		subdivide(&a1, &a2, t, s);
		a1.B.y = a2.B.y = a1.C.y;	/* straighten up hor */
		return diag?carved(carved(dst,&a1),&a2): /* both at diagonal */
			      carves(carves(dst, &a1), &a2);
	} else
whole:		return diag? carved(dst, s):
			      carves(dst, s);
}


static struct frconic *
carved(
	register struct frconic *dst, 
	register struct frconic *s)
{
	struct frconic a1, a2;
	int d, w;
	register fract t, xN, yN, shadj;
	if ((frabs(s->B.x-s->A.x) < frabs(s->B.y-s->A.y)) !=
	    (frabs(s->C.x-s->B.x) < frabs(s->C.y-s->B.y))) {
		/* subdivide at a diagonal */
		d = (s->C.x-s->A.x ^ s->C.y-s->A.y) >= 0;
		t = d? turn(s->A.x-s->A.y, s->B.x-s->B.y, s->C.x-s->C.y, s->sh):
		       turn(s->A.x+s->A.y, s->B.x+s->B.y, s->C.x+s->C.y, s->sh);
		if (t == fracti(0) || t == fracti(1))
			goto whole;
		subdivide(&a1, &a2, t, s);
		/* measure discretization error of a1.C */
		xN = a1.C.x - fracti(roundfr(a1.C.x));
		yN = a1.C.y - fracti(roundfr(a1.C.y));
		if (( d && frabs(xN-yN) > fraction(3,4)) ||
		    (!d && frabs(xN+yN) > fraction(3,4))) {
			/* too large, pick a better pixel for a1->C to be in */
			if (frabs(xN) > frabs(yN))
				a1.C.x += xN<0? -fraction(51,100)-xN:
						 fraction(51,100)+xN;
			else
				a1.C.y += yN<0? -fraction(51,100)-yN:
						 fraction(51,100)+yN;
			a2.A = a1.C;
			if ((w = abs(floorfr(a1.B.x-a2.B.x))) < 20) {
				shadj = shadjust[w];
				shadj = MIN(shadj, a1.sh); /* just in case */
				shadj = MIN(shadj, a2.sh);
				if (frabs(a1.C.x-a1.B.x)+frabs(a1.C.y-a1.B.y) <
				    frabs(a1.C.x-a2.B.x)+frabs(a1.C.y-a2.B.y))
					shadj = -shadj;	/* moved towards a1 */
				a1.sh += shadj, a2.sh -= shadj;
			}
		}
		return carves(carves(dst, &a1), &a2);
	} else
whole:		return carves(dst, s);
}


static struct frconic *
carves(		/* last pass, check dx, dy, sharpness */
	register struct frconic *dst, 
	register struct frconic *s)
{
	struct frconic a1, a2;
	if (s->sh != 0 && (frabs(s->C.x - s->A.x) > fracti(150) ||
			   frabs(s->C.y - s->A.y) > fracti(150) ||
		           s->sh > fraction(387,100)	      ||
			   s->sh < fraction(1,5))) {
		subdivide(&a1, &a2, fraction(1,2), s);
		return carves(carves(dst, &a1), &a2);
	} else {
		*dst = *s;
		return dst+1;
	}
}



/****
 ****	turn
 ****
 ****		Compute half arc tangent of the triangle
 ****
 ****		Returns 0 if A lines up with B
 ****			1 if C lines up with B
 ****			slope if otherwise
 ****
 ****		Assumes 0 <= r <= 1
 ****
 ****
 ****  Following Siggraph-85, last line of p.153, problem is to solve
 ****  S(A-B)(1-t)^2+(A-C)(1-t)t+S(B-C)t^2 = 0.  LHS/(S(1-t)^2) is
 ****  c + ((a+c)/S)l + al^2 where a = B-C, c = A-B, a+c = A-C, l = t/(1-t).
 ****  f |c|<=|a| set r = c/a and solve r + 2bl + l^2 = 0
 ****  where b = (1+r)/2S (and dually if c>a), thus:
 ****  
 ****/

static fract
turn(
	fract A, 
	fract B, 
	fract C,
	fract S)
{
	fract a, b, c, r, l, t, twoS;
	if ((c = A-B) == 0)
		return fracti(0);
	if ((a = B-C) == 0)
		return fracti(1);
	if (S >= fracti(1000))		/* very sharp */
		return fraction(1, 2);
	twoS = frlsh(S, 1);
	if (frabs(c) <= frabs(a)) {
		if (S == fracti(0) || (r = frdiv(c,a)) == 0)
			return fracti(0);
		b = frdiv(fracti(1) + r, twoS);
		l = (frabs(r) < fraction(1,256))? -frdiv(r, frlsh(b, 1))
					 : frsqrt(frmul(b,b) - r) - b;
		t = frdiv(l, fracti(1) + l);
	} else {
		if (S == fracti(0) || (r = frdiv(a,c)) == 0)
			return fracti(1);
		b = frdiv(fracti(1) + r, twoS);
		l = (frabs(r) < fraction(1,256))? -frdiv(r, frlsh(b, 1))
					 : frsqrt(frmul(b,b) - r) - b;
		t = frdiv(fracti(1), fracti(1) + l);
	}
	return t;
}

/****
 ****	subdivide
 ****
 ****		Take an arc a and fract t and form two arcs, a1 and a2
 ****
 ****
 ****/

static void
subdivide(
	register struct frconic *a1,
	register struct frconic *a2, 
	fract t,
	register struct frconic *a)
{
	fract S, St, Vx, Vy, Dx, Dy, Dz, Ex, Ey, Ez, Fx, Fy, Fz;
	fract rDz, rEz, rFz, sqrtrFz;
	S = a->sh;
	Vx = frmul(S, a->B.x), Vy = frmul(S, a->B.y);
	if (t == fraction(1,2)) {	/* common special case */
		St = frrsh(S, 1);
		Dx = frrsh(a->A.x + Vx, 1), Dy = frrsh(a->A.y + Vy, 1);
		Ex = frrsh(Vx + a->C.x, 1), Ey = frrsh(Vy + a->C.y, 1);
		Fx = frrsh(Dx + Ex,     1), Fy = frrsh(Dy + Ey,     1);
		Dz = Ez = Fz = fraction(1,2) + St;
		rDz = rEz = rFz = frdiv(fracti(1), Dz);
		a1->sh = a2->sh = frsqrt(Fz);
	} else {
		St = frmul(S, t);
		Dx = a->A.x + frmul(t, Vx     - a->A.x);
		Dy = a->A.y + frmul(t, Vy     - a->A.y);
		Ex = Vx     + frmul(t, a->C.x - Vx);
		Ey = Vy     + frmul(t, a->C.y - Vy);
		Fx = Dx     + frmul(t, Ex     - Dx);
		Fy = Dy     + frmul(t, Ey     - Dy);
		Dz = fracti(1) - t + St, Ez = S - St + t;
		rDz = frdiv(fracti(1), Dz), rEz = frdiv(fracti(1), Ez);
		rFz = frdiv(fracti(1), Dz + frmul(t, Ez-Dz));
		sqrtrFz = frsqrt(rFz);
		a1->sh  = frmul(Dz, sqrtrFz);
		a2->sh  = frmul(Ez, sqrtrFz);
	}
	a1->A   = a->A;
	a1->B.x = frmul(Dx, rDz), a1->B.y = frmul(Dy, rDz);
	a1->C.x = frmul(Fx, rFz), a1->C.y = frmul(Fy, rFz);
	a2->A   = a1->C;
	a2->B.x = frmul(Ex, rEz), a2->B.y =  frmul(Ey, rEz);
	a2->C   = a->C;
}


/****
 ****	discretize
 ****
 ****		Make integer (rounded) coordinate triangle
 ****
 ****/

static void
rationalize(struct rational*, fract);

static void
discretize(
	register struct intconic *ic,
	register struct frconic *rc)
{
	ic->A.x = roundfr(rc->A.x), ic->A.y = roundfr(rc->A.y);
	ic->B.x = roundfr(rc->B.x), ic->B.y = roundfr(rc->B.y);
	ic->C.x = roundfr(rc->C.x), ic->C.y = roundfr(rc->C.y);
	rationalize(&ic->sh, rc->sh);
}


/****
 ****	rationalize
 ****
 ****		Compute the numerator and denominator for a fraction
 ****
 ****/
static void
rationalize(
	struct rational *rats,
	fract s)
{
	register fract ul, um, ur, sl, sm, sr;
#ifndef mc68000
	register vl, vm, vr;
#else	mc68000
	register *vlA, *vmA, *vrA;
#	define vl ((int)vlA)
#	define vm ((int)vmA)
#	define vr ((int)vrA)
#endif	mc68000
	if (s == fracti(0)) {
		rats->num = 0;
		return;
	}
	ul = fracti(0), ur = fracti(1);
	vl = 1, vr = 0;
	sr = fracti(0), sl = frmul(s,s);
	for(;;) {
		um = ul, um += ur, vm = vl, vm += vr, sm = sl, sm += sr;
		if (um > MAXNUM || vm > MAXDEN) { /* bounded rational */
			if (sm < um)
				rats->num = floorfr(ul), rats->den = vl;
			else
				rats->num = floorfr(ur), rats->den = vr;
			return;
		}
		if (sm < um - EPSILON)
			ur = um, vr = vm, sr = sm;
		else if (sm > um + EPSILON)
			ul = um, vl = vm, sl = sm;
		else {
			rats->num = floorfr(um), rats->den = vm;
			return;
		}
	}
}


/****
 ****	center
 ****
 ****		Re-origin the triangle to the center of line AC
 ****
 ****/

static void
center(register struct intconic *ic)
{
	int x, y;
	x = (ic->A.x + ic->C.x) >> 1, y = (ic->A.y + ic->C.y) >> 1;
	ic->A.x -= x, ic->B.x -= x, ic->C.x -= x;
	ic->A.y -= y, ic->B.y -= y, ic->C.y -= y;
}



/****
 ****	implicitize
 ****
 ****		Compute 6 coefficients of the quadratic for the conic
 ****
 ****		Assures alpha >= 0 always
 ****
 ****/


/* assume arc fits in box [-150,150]x[-150,150], s <= 3
 * Result is exact, essential to preserve exact semantics when modifying code.
 */

static void
implicitize(
	register struct cx_implicit *imp,
	register struct intconic *m)
{
	short ax, ay, az, bx, by, bz, cx, cy, cz;
	register short nax, nay, dbx, dby, ncx, ncy;
	int naz, dbz, naxcy, naycx;
	/* NB: a>>1 = floor(a/2) even for negative a, depended on below */
	if (m->sh.num == 0) {		/* straight line:  special case */
straight:	imp->alpha = 0, imp->beta = 0, imp->gamma = 0;
		imp->delta = m->A.y - m->C.y, imp->epsilon = m->C.x - m->A.x;
		/* should reverse sign of delta HERE for upward arcs */
		imp->zeta = 2 * (((- imp->delta - imp->epsilon)>>1) -
			 (short)imp->delta*m->C.x - (short)imp->epsilon*m->C.y);
		return;
	}
	/* expand determinants for a,b,c to get a = ax*x+ay*y+az etc.  */
	ax = m->B.y - m->C.y, ay = m->C.x - m->B.x;	/* in [-150,150] */
	bx = m->C.y - m->A.y, by = m->A.x - m->C.x;	/* in [-150,150] */
	cx = m->A.y - m->B.y, cy = m->B.x - m->A.x;	/* in [-150,150] */
	az = m->B.x * m->C.y   -   m->C.x * m->B.y;	/* in [-11250,11250] */
	bz = m->C.x * m->A.y   -   m->A.x * m->C.y;	/* in [-11250,11250] */
	cz = m->A.x * m->B.y   -   m->B.x * m->A.y;	/* in [-11250,11250] */
	nax = m->sh.num * ax, nay = m->sh.num * ay;	/* in [-2250,2250] */
	ncx = m->sh.num * cx, ncy = m->sh.num * cy;	/* in [-2250,2250] */
	dbx = m->sh.den * bx, dby = m->sh.den * by; 	/* in [-3750,3750] */
	naz = m->sh.num * az, dbz = m->sh.den * bz; 	/* long */
	naxcy = nax * cy, naycx = nay * cx;
	if (naxcy == naycx)
		goto straight;
	/* expand d*b**2-n*4*a*c using inverse */
	imp->alpha   =  dbx * bx - 4 * (nax * cx);
	imp->gamma   =  dby * by - 4 * (nay * cy);
	imp->zeta    =  dbz * bz - 4 * (naz * cz);
	imp->beta    =  dbx * by - 2 * (naxcy + naycx);
	imp->delta   =  dbx * bz - 2 * (nax * cz + ncx * az);
	imp->epsilon =  dby * bz - 2 * (nay * cz + ncy * az);
	/* force +-+ sandwich.  */
	if (imp->alpha < 0) {		/* negate implicit form */
		imp->alpha   = - imp->alpha,   imp->beta  = - imp->beta;
		imp->gamma   = - imp->gamma,   imp->delta = - imp->delta;
		imp->epsilon = - imp->epsilon, imp->zeta  = - imp->zeta;
	}
}


/*  macros for the conic machines	 */
/*  these now fill in Xgl_pt_i2d arrays	 */
/*  note the use of `point_er'	 */
/*  note the use of `point_ct'	 */


/* these have been modified to remove the pitteway_botch  */
/* note that in trans2, a 3rd argument was added to I(_,axis)(<,q1,2) by Vic */
/* also note that `m' is unused, but is there to be alike Vaughan's mod */

#if     defined(__STDC__) && !defined(__LIBCPP__)
#define I(a,b)	a##b
#else   /* __STDC__ */
#define II(a)	a
#define I(a,b)	II(a)b
#endif

#define _left(rel,q1,m) {						\
		px += ix;						\
		if (x_is_major) {					\
		    if ((point_ct++ % XGLI_PIXELS_PER_SEGMENT) == 0) {	\
			POINT_GEN(px, py);				\
		    }							\
		}							\
		if (--nn < 0)						\
			goto cleanup;					\
		Fx -= Fxx, Fy -= Fyx;					\
		if ((F -= Fx) rel 0)					\
			goto q1;					\
}



#define _down(rel,q1,m) {						\
		py += iy;						\
		if (y_is_major) {					\
		    if ((point_ct++ % XGLI_PIXELS_PER_SEGMENT) == 0) {	\
			POINT_GEN(px, py);				\
		    }							\
		}							\
		if (--nn < 0)						\
			goto cleanup;					\
		Fx -= Fxy, Fy -= Fyy;					\
		if ((F -= Fy) rel 0)					\
			goto q1;					\
}


#define trans1(axis, q1, rel, q3)					\
	{   	                                                         \
		I(_,axis)(<,q1,1);                                       \
		if (Fx rel Fx_err)                                      \
			goto q3;                                        \
	}


#define trans2(axis, q1, rel, q2)					\
	for (;;) {							\
		I(_,axis)(<,q1,2);					\
		if (Fx rel Fx_err)					\
			goto q2;					\
	}


/****
 ****	cx_pitteway
 ****
 ****		Form the Xgl_pt_i2d array for the conic from the quadratic
 ****
 ****		Use Pitteway's algorithm, but FAST
 ****
 ****/

/* discretize implicit conic */
/* assumes tracking is down and to the left, with Y major */

/* returns pointer to next Xgl_pt_i2d item free */

/* curve = +1 x major
           -1 y major
           00 45 deg  */




static Xgl_pt_i2d *
cx_pitteway(
Xgl_pt_i2d	*dest,
struct	cx_implicit *impl,
struct	intconic *ic,			/*  centered !  */
int	curve,
int	px, 				/*  start pixel  */
int	py,
int	ix,				/*  delta pixel  */
int	iy,	
Xgl_usgn32	flag)

{	
	int		nn, manhattan,
			dx, dy,
			sx, sy,
			x_is_major, y_is_major;

	register Xgl_pt_i2d  *point_er;			/* for POINT_GEN() */
	static int	point_ct = 0;
	Xgl_usgn32	step = sizeof(Xgl_pt_flag_i2d);


	point_er = dest;


	/*  curve = 0  if curve = 0 or -1 	 	   */
	/*  	    +1 if curve = 1 and dx>dy  (x major)  */
	/*          -1 if curve = 1 and dx<=dy (y major)  */


	if (curve == 1) {			/* do this for faster tests */
		x_is_major = 1;
		y_is_major = 0;
	} else {
		x_is_major = 0;
		y_is_major = 1;
	}


	dx = ic->A.x - ic->C.x;		/* dx we're supposed to get */
	dy = ic->A.y - ic->C.y;		/* dy we're supposed to get */
	sx = px;			/* starting x now */
	sy = py;			/* starting y now */

	manhattan = dx + dy;		/* dx+dy */


	if (manhattan <= 0)
		return point_er;	/*  done  */

	nn = manhattan - 1;		/*  number pixels to do here  */




	/*  PHASE 1:  TRACK  */

	{

		register F, Fx, Fy, Fx_err;

#ifndef mc68000
		register Fxx, Fyy, Fxy;
		register struct cx_implicit *imp;
#else mc68000				/* put Fxx, Fyy, Fxy in 68k A-registers */
		register *FxxA, *FxyA, *FyyA;
#		define   Fxx ((int)FxxA)
#		define   Fxy ((int)FxyA)
#		define   Fyy ((int)FyyA)
#		define   imp ((struct cx_implicit *)y)
#endif mc68000
#		define   Fyx Fxy

		int 	 Fhx, Fhy;		/* ~ partials for half a step */

		register char *y;		/* for imp */




		/* initialize F and partials */

		imp = impl;
		Fhx = imp->alpha * ic->A.x + imp->beta * ic->A.y + imp->delta;
		Fhy = imp->beta * ic->A.x + imp->gamma * ic->A.y + imp->epsilon;
		Fx =  2 * Fhx + imp->alpha, Fy =  2 * Fhy + imp->gamma;
		Fxx = 2 * imp->alpha, Fxy = 2 * imp->beta, Fyy = 2 * imp->gamma;
		Fx_err = imp->alpha;


		/* move left and down to appropriate 1/2 pixel */

		switch (curve) {		/* +1=xmajor -1=ymajor */
		case -1:	/* steep octant: left 1/2, down 1 */
			Fx -= imp->alpha + Fxy;
			Fy -= imp->beta  + Fyy;
			F   = - Fhx - Fy + (imp->alpha >> 2); break;
		case 0:		/* quadrant: left 1/2, down 1/2 */
			Fx -= imp->alpha + imp->beta;
			Fy -= imp->beta  + imp->gamma;
			F   = - Fhx - Fhy +	/* delicate arithmetic! */
				((imp->beta+((imp->alpha+imp->gamma)>>1))>>1);
			break;
		case 1: 	/* shallow octant: left 1, down 1/2 */
			Fx -= Fxx + imp->beta;
			Fy -= Fyx + imp->gamma;
			F   = - Fx - Fhy + (imp->gamma >> 2); break;
		}


		y    = 0;	/* caution: on mc68000 this clobbers imp */


		/* enter conic machine at appropriate state */


		if (Fhy? Fhy < 0: Fyy >= 0) {
			if (F < 0)
				goto ODE;
			else if (Fx < Fx_err)
				goto DOE;
			else goto OED;
		} else {
			if (F < 0)
				goto EDO;
			else if (Fx < Fx_err)
				goto DEO;
			else goto EOD;
		}


		/* Conic Machines */
		/* Update px, py, and point_er */


		/* EO state machine */

EDO:		trans1(left, EDO, >, EOD); 
DEO:		trans2(down, EDO, >, EOD); 
EOD:		trans2(left, EDO, <, DEO); 

ODE:	
	py += iy;
	if (y_is_major) {
		if ((point_ct++ % XGLI_PIXELS_PER_SEGMENT) == 0) {
		    POINT_GEN(px, py);
		}
	}
	if (--nn < 0)
		goto cleanup;
	Fx -= Fxy;
	Fy -= Fyy;
	if ((F -= Fy) < 0)
		goto ODE;
	if (Fx < Fx_err)
		goto DOE;
OED:	for (;;) {
	    px += ix;
	    if (x_is_major) {
		if ((point_ct++ % XGLI_PIXELS_PER_SEGMENT) == 0) {
		    POINT_GEN(px, py);
		}
	    }
	    if (--nn < 0)
		goto cleanup;
	    Fx -= Fxx;
	    Fy -= Fyx;
	    if ((F -= Fx) < 0)
		goto ODE;
	    if (Fx < Fx_err)
		goto DOE;
	}
DOE:	for (;;) {
	    py += iy;
	    if (y_is_major) {
		if ((point_ct++ % XGLI_PIXELS_PER_SEGMENT) == 0) {
		    POINT_GEN(px, py);
		}
	    }
	    if (--nn < 0)
		goto cleanup;
	    Fx -= Fxy;
	    Fy -= Fyy;
	    if ((F -= Fy) < 0)
		goto ODE;
	    if (Fx > Fx_err)
		goto OED;
	}



	}


cleanup:

		/*  PHASE 2:  CLEANUP  */


	{

		register int	ddy;


		/*  For some reason, sometimes this pitteway implementation */
		/*  makes too many y's at the end of the list.		    */
		/*  We must convert these y's back to x's 		    */


		ddy = abs(sy - py) - abs(dy);	/* difference: actual-desired */

		if (ddy > 0) {				/* not enough entries */
			py -= iy * ddy;			/* back off the y's */
			for ( ; ddy-- ; ) {	/* must be x_is_major! */
				px += ix;		/* new x coord */
				POINT_GEN (px, py);	/* new point  */
			}

		}
	}

	return point_er;

}

