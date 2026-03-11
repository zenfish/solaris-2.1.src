#ident "@(#)halftone.c	1.16 92/02/14 LIBHALFTONE SMI"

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

#include <server/server.h>
#include <portable/portable.h>
#include <portable/c_varieties.h>
#include <server/osi.h>

#include <graphics/sh_fract.h>
#include <math.h>
#define FRONE  ((fract)0x00010000)

/*
 * This file is the Sun incarnation of the shared library interface
 * to halftoning.  It consists of the following functions:
 *
 * int
 * halftone_init(accuracy, device_xres, device_yres, frequency, angle, size, hep)
 *     int accuracy;
 *     float device_xres, device_yres;
 *     float *frequency, *angle;
 *     long *size;
 *     void **hep;
 * 
 * void
 * halftone_set_threshold(he, th)
 *     void *he;
 *     unsigned char *th;
 * 
 * void
 * halftone_get_coords(he, xp, yp)
 *     void *he;
 *     float *xp, *yp;
 * 
 * int
 * halftone_spot(he, flspot)
 *     void *he;
 *     float flspot;
 * 
 * void
 * halftone_get_threshold(he, threshold, width, height, offset)
 *     void *he;
 *     unsigned long *width, *height, *offset;
 *     unsigned char **threshold;
 * 
 * void
 * halftone_free_environment(he)
 *     void *he;
 *
 * int
 * halftone_config(int1, int2, str, len)
 *     int *int1;
 *     int *int2;
 *     char *str;
 *     int *len;
 */

extern void halftone_free_environment();
extern void halftone_get_threshold();
static void multi_halftone_cell();
static int htcompare();

#define	HALFTONE_HIRES_CELLS	16
#define	HALFTONE_LORES_CELLS	1

#ifdef  DEBUG
#include <stdio.h>
#ifdef __STDC__
#define assert(x) {if (!(x)){ osi_server_message(MESSAGE_WARNING, \
    "Assertion failed: [file %s, line %d: " #x "]\n", __FILE__, __LINE__); }}
#else
#define assert(x) {if (!(x)){ osi_server_message(MESSAGE_WARNING, \
				"Assertion failed [file %s, line %d] \"x\"\n", \
				__FILE__, __LINE__); }}
#endif
#else   /*DEBUG*/
#define assert(x)
#endif  /*DEBUG*/

#ifndef NULL
#define NULL    0
#endif  /*!NULL*/
 
#ifndef NO_POOL
#define NO_POOL 0
#endif  /*!NO_POOL*/

/* Intermediate structure used in building a threshold array */
struct ht_pixel {
    unsigned long index;	/* The index of this pixel before sorting */
    union {
	unsigned long value;  /* Value returned from spot function */
	struct {
#ifndef	LITTLEENDIAN
	    unsigned ID: 12;
	    unsigned thresh: 20;
#else	
	    unsigned thresh: 20;
	    unsigned ID: 12;
#endif	/* LITTLEENDIAN */
	}      fld;
    }     spot;
};

struct ht_env {
    struct ht_pixel *ht_info;	/* tmp storage to build the threshold array */
    struct ht_pixel *ht_cur_info; /* the current element in ht_info */
    double ht_x,
           ht_y,
           ht_x0,
           ht_y0,
           ht_Dx,
           ht_Dy;
    long ht_wh;			/* w * h = the length of threshold array */
    long  ht_Ncell;		/* ht_Ncell = ht_ncells << 16 */
    short ht_ncells;		/* ht_ncells <= 31 */
    short ht_ix;
    short ht_iy;
    short ht_min;
    short ht_max;
    short ht_xy;
    short ht_octant;
    unsigned char *ht_threshold;
};

#define	HTENV(x) (((struct ht_env *)he)->x)

static int default_hires_ncells = HALFTONE_HIRES_CELLS;
static int default_lores_ncells = HALFTONE_LORES_CELLS;

/*
 * Returns 0 if there is a memory allocation error, 1 on success.
 * If there is an error, it should clean up any previously allocated memory.
 * This is the only routine in the halftone library which should
 * allocate memory.
 */
/*ARGSUSED*/
int
halftone_init(accuracy, device_xres, device_yres, freq, angl, size, hep)
    int accuracy;
    float device_xres, device_yres;
    float *freq, *angl;
    long *size;
    void **hep;
{
    register double x, y, dd;
    register int ht_Nx, ht_Ny;
    register struct ht_env *he;
    register float frequency = *freq;
    register float angle = *angl;
    long hsize;

    if ((he = (struct ht_env *) palloc(NO_POOL, sizeof(struct ht_env))) == NULL)
	return 0;

    memset((char *) he, 0, sizeof(struct ht_env));
 
    angle = fmod(angle, 360.0);
    if (angle < 0) angle += 360.0;
    dd = fmod(angle, 90.0);
    if (dd == 45.0 || dd == 0.0) accuracy =0;
    HTENV(ht_octant) = dd > 45.0;
    angle *= 3.141592654 / 180.0;	/* convert degree to radian */

    HTENV(ht_ncells) = accuracy ? default_hires_ncells : default_lores_ncells;
    if (frequency < 1.0)		/* frequency too high or too low */
	frequency = 1.0;

    if (frequency > device_xres)
	frequency = device_xres;

    dd = HTENV(ht_ncells) * device_xres / frequency;
    x = dd * cos((double) angle);
    y = dd * sin((double) angle);

    HTENV(ht_ix) = irint(x);
    HTENV(ht_iy) = irint(y);
    ht_Nx = HTENV(ht_ix) < 0 ? -HTENV(ht_ix) : HTENV(ht_ix);
    ht_Ny = HTENV(ht_iy) < 0 ? -HTENV(ht_iy) : HTENV(ht_iy);

    HTENV(ht_xy) = ht_Nx + ht_Ny;
    HTENV(ht_max) = ht_Nx > ht_Ny ? ht_Nx : ht_Ny;
    HTENV(ht_min) = ht_Nx > ht_Ny ? ht_Ny : ht_Nx;
    HTENV(ht_wh) = ht_Nx * ht_Nx + ht_Ny * ht_Ny;
    hsize = HTENV(ht_wh) * sizeof(struct ht_pixel);

    if ((HTENV(ht_info) = (struct ht_pixel *) palloc(NO_POOL, hsize)) == NULL) {
	pfree(he);
	return 0;
    }

    memset((char *) HTENV(ht_info), 0, hsize);

    /* denom represents 2.0/ht_wh in 16.16 fixed point format,
     * multiplying the factor ht_Ncell here is to make fract conversion 
     * cheaper and modulo ht_Ncell in halftone_get_coords() cheaper 
     */  

    HTENV(ht_Ncell) = 2*fracti(HTENV(ht_ncells));
    dd = HTENV(ht_Ncell) / (double) HTENV(ht_wh);
    HTENV(ht_Dx) = dd * HTENV(ht_ix);  /* r * cos (angle) */  
    HTENV(ht_Dy) = dd * HTENV(ht_iy);  /* r * sin ( angle) */
    
    /* ix0 = iy0 = 0.5 - 0.5(Ny+Nx) */
    /* x0 =  ix0 * cos(a) + iy0 * sin(a) */
    /* y0 = -ix0 * sin(a) + iy0 * cos(a) */
    dd = 0.5 * ( 1.0 - ht_Nx - ht_Ny);
    HTENV(ht_x0) = dd *( HTENV(ht_Dx) + HTENV(ht_Dy));
    HTENV(ht_y0) = dd *( HTENV(ht_Dx) - HTENV(ht_Dy));
    HTENV(ht_ix) = HTENV(ht_iy) = 0;
    HTENV(ht_x) = HTENV(ht_x0);
    HTENV(ht_y) = HTENV(ht_y0);
    HTENV(ht_cur_info) = HTENV(ht_info);
    /* initialize index for later sorting the threshold array */
    for (hsize=0; hsize < HTENV(ht_wh); hsize++)  
        HTENV(ht_info)[hsize].index = hsize; 
    *hep = (void *) he;
    *size = HTENV(ht_wh);
    /* REMIND: actual frequency & angle not set yet, and angle is in radians */
    srand48(1);  /* seeds random number generator */
    return 1;
} /* end of halftone_init() */


void
halftone_set_threshold(he, th)
    register void *he;
    unsigned char *th;
{
    HTENV(ht_threshold) = th;
}


void
halftone_get_coords(he, xp, yp)
    register void *he;
    float *xp, *yp;
{
    double drand48();
    register fract x, y;

    if (HTENV(ht_ncells) > 1) {
	/* add 2% noise level, -1.0 <= drand48() <=1.0 */
        x = HTENV(ht_x) + 0.02 * drand48() * HTENV(ht_Dx);
        y = HTENV(ht_y) + 0.02 * drand48() * HTENV(ht_Dy);
	/* modulo ht_Ncell */
	if ( x <0) x+= HTENV(ht_Ncell);
	else if ( x >= HTENV(ht_Ncell))  x -= HTENV(ht_Ncell);
	if ( y <0) y+= HTENV(ht_Ncell);
	else if ( y >= HTENV(ht_Ncell))  y -= HTENV(ht_Ncell);
	assert( x>=0 && x < HTENV(ht_Ncell));
	assert( y>=0 && y < HTENV(ht_Ncell));
	/* pack x, y 5 bits cell ID in the 11 msb bits of spot ID */
	HTENV(ht_cur_info)->spot.fld.ID =
				    ((y >> 17 & 0x1F) << 5) + (x >> 17 & 0x1F);
    } else {
        x = HTENV(ht_x);
        y = HTENV(ht_y);
	/* default HTENV(ht_cur_info)->spot.fld.ID = 0; */
    }

    /* mod 2 on the x and y and - 1.0, spot value in between 1.0 to -1.0 */
    y = (y & 0x1FFFF) - FRONE;
    x = (x & 0x1FFFF) - FRONE;

    do {
	if (++HTENV(ht_ix) < HTENV(ht_xy)) {
	    /* inner loop: incrementally move right one pixel */
	    HTENV(ht_x) += HTENV(ht_Dx);
	    HTENV(ht_y) -= HTENV(ht_Dy);
	}
	else {
	    /* outer loop: incrementally move down one scanline */
	    ++HTENV(ht_iy);
	    HTENV(ht_ix) = 0;
	    HTENV(ht_x0) += HTENV(ht_Dy);
	    HTENV(ht_y0) += HTENV(ht_Dx);
	    HTENV(ht_x) = HTENV(ht_x0);
	    HTENV(ht_y) = HTENV(ht_y0);
	}
    } while (HTENV(ht_iy) >= HTENV(ht_min) && HTENV(ht_iy) < HTENV(ht_max) &&
	     (HTENV(ht_octant) && HTENV(ht_ix) < HTENV(ht_min) ||
	      !HTENV(ht_octant) && HTENV(ht_ix) >= HTENV(ht_max)));

    *xp = floatfr(x);  
    *yp = floatfr(y);
    assert( *xp >= -1.0 && *xp <= 1.0);
    assert( *yp >= -1.0 && *yp <= 1.0);
} /* end of halftone_get_coords() */


/*
 * halftone_spot() is called after the evaluation of the spot function
 * with coordinates calculated by halftone_get_coords().  It returns 1
 * if there are more coordinates to evaluate, 0 otherwise.
 */
int
halftone_spot(he, flspot)
    register void *he;
    register float flspot;
{
    register fract spot = fractf(flspot);

    assert( flspot >= -1.0 && flspot <= 1.0);
    spot += FRONE;	/* make spot value ranges from 0.0 to 2.0 */

    /*
     * pick 2 int_bits and 16 fract_bits of spot value, pack the 18 bits
     * in between 11 msb cell ID 
     */
    HTENV(ht_cur_info)->spot.fld.thresh = spot & 0xFFFFF;
    ++HTENV(ht_cur_info);

    if (HTENV(ht_iy) >= HTENV(ht_max)) {
	assert(HTENV(ht_cur_info) == HTENV(ht_info) + HTENV(ht_wh));
	return 0;
    }

    return 1;
} /* end of halftone_spot() */


void
halftone_get_threshold(he, threshold, width, height, offset)
    register void *he;
    unsigned long *width, *height, *offset;
    unsigned char **threshold;
{
    register n;
    register struct ht_pixel *p;
    register ix = HTENV(ht_min), iy = HTENV(ht_max);
    register unsigned long brick_w, brick_h;
    register unsigned char *th;
    register long row;

    assert(HTENV(ht_info) != NULL);

    qsort(HTENV(ht_info), HTENV(ht_wh), sizeof(struct ht_pixel), htcompare);

    if (HTENV(ht_ncells) > 1) {		/* containing multi halftone cells */
	multi_halftone_cell(he);
    }
    else {
	register double drank = 255.0 / HTENV(ht_wh), thresh = 255.0;
	for (p = HTENV(ht_info), n = 0; n < HTENV(ht_wh); n++){
	    /* important : a float truncation to integer is done here */
	    HTENV(ht_info)[p++ ->index].spot.fld.thresh = ceil(thresh);
	    thresh -= drank;
	}
    }

    /* compute common divider of ix, iy */
    while (ix != iy && ix > 0 && iy > 0) {
	if (ix > iy)
	    ix = ix % iy;
	else
	    iy = iy % ix;
    }

    brick_h = ix > iy ? ix : iy;	/* set brick height */
    brick_w = HTENV(ht_wh) / brick_h;	/* set brick width */

    if (HTENV(ht_min) == 0 || HTENV(ht_min) == HTENV(ht_max)) {
	*offset = HTENV(ht_min);
	for (p=HTENV(ht_info), th=HTENV(ht_threshold), ix=HTENV(ht_wh);
								--ix>=0; ) {
	    *th++ = (unsigned char) ((p++)->spot.fld.thresh);
	}
    }
    else {
	register long row0, dhm;
	row = *offset = 0;
	dhm = HTENV(ht_octant) ? 
	      HTENV(ht_min) : HTENV(ht_max) - HTENV(ht_min);

	do {			/* computing threshold offset */
	    *offset += row < HTENV(ht_min) ? HTENV(ht_xy) : HTENV(ht_max);
	} while ((row = (row + dhm) % HTENV(ht_max)) > brick_h);

	if (HTENV(ht_octant) && row >= HTENV(ht_min))
	    *offset -= HTENV(ht_min);

	for (iy = 0, th = HTENV(ht_threshold); iy < brick_h; ++iy) {
	    row0 = row = iy;

	    do {
		if (row < HTENV(ht_min)) {
		    p = HTENV(ht_info) + row * HTENV(ht_xy);
		    for (ix=HTENV(ht_xy); --ix>=0; )
			*th++ = (unsigned char) ((p++)->spot.fld.thresh);
		}
		else {
		    p = HTENV(ht_info) + HTENV(ht_min) * HTENV(ht_xy) +
					(row - HTENV(ht_min)) * HTENV(ht_max);
		    for (ix=HTENV(ht_max); --ix>=0; )
			*th++ = (unsigned char) ((p++)->spot.fld.thresh);
		}
	    } while ((row = (row + dhm) % HTENV(ht_max)) != row0);
	}
    }

    *width = brick_w;
    *height = brick_h;
    *threshold = HTENV(ht_threshold);
} /* end of halftone_get_threshold() */


void
halftone_free_environment(he)
    register void *he;
{
    if (he == NULL)
	return;
    
    if (HTENV(ht_info))
	pfree(HTENV(ht_info));
    
    pfree(he);
} /* end of halftone_free_environment() */


/*
 * Return 0 on error, 1 otherwise.
 * First two request codes (0 and 1) are reserved to get/set halftone style.
 */
int
halftone_config(int1, int2, cp, len)
    int *int1;
    int *int2;
    char *cp;
    int *len;
{
    switch (*int1) {
    case 0:
	/* RESERVED: return halftone style in *cp */
	if (*len < 7)	/* won't fit */
	    return 0;

	strncpy(cp, "Sun 1.0", 7);
	*len = 7;
	break;
    case 1:
	/* RESERVED: set halftone style, trapped by setscreenconfig */
	break;
    case 2:
	*int2 = default_hires_ncells;
	break;
    case 3:
	default_hires_ncells = *int2;
	break;
    case 4:
	*int2 = default_lores_ncells;
	break;
    case 5:
	default_lores_ncells = *int2;
	break;
    default:
	return 0;
    }

    return 1;
} /* end of halftone_config() */


static int
htcompare(p1, p2)
    register struct ht_pixel *p1, *p2;
{
    return (p2->spot.value - p1->spot.value);
}


static void
multi_halftone_cell(he)
    register void *he;		/* pointer to the halftone environment */
{
    register long pix_cnt;
    register unsigned pID, p1ID;
    register struct ht_pixel *ht_info, *p, *p1;
    register double drank, threshold;
    register n;

    p = p1 = ht_info = HTENV(ht_info);
    pID = p->spot.fld.ID;			/* take the 10 msb cell ID */
    pix_cnt = HTENV(ht_wh);
    n = 1;

    /* after sorting, all the pixels with the same ID is grouped together */
    /* count the number of pixels in each group with the same ID */
    while (--pix_cnt > 0) {
	if ((p1ID = (++p1)->spot.fld.ID) == pID)
	    ++n;
	else {
	    drank = 255.0 / n;
	    threshold = 255.0;
	    while (p != p1) {
		    /* ADOBE compliance : float ceil to integer */
		    ht_info[p++ ->index].spot.fld.thresh = ceil(threshold);
		    threshold -= drank;
	    }
	    pID = p1ID;
	    n = 1;
	}
    }
    drank = 255.0 / n;
    threshold = 255.0;
    while (p != p1) {
	/* ADOBE compliance : float ceil to integer */
	ht_info[p ++->index].spot.fld.thresh = ceil(threshold);
	threshold -= drank;
    }
} /* end of multi_halftone_cell() */

