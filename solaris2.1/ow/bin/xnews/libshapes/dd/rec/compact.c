#ident "@(#)compact.c	1.8 91/07/08 LIBSHAPES_DD_REC SMI"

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
  


/*
 * converts a 'shape' into a compact representation
 * Adjacent Rectangle Encoding (ARE)
 */

/* if NEWSPLATE not defined, this library should be empty */
#ifdef NEWSPLATE

#include <graphics.h>
#include <di/shape.h>
#include "compact.h"
#include <NeWS/psio.h>

struct CHUNK chunk;

/*
 * Delta values are global for convenience
 * dx0[] and dx1[] are use with normal shapes
 * scalar values dy,dX0,dX1 are sufficient with special shapes
 */
static ENTRY dx0[ MAX_COLMN ];
static ENTRY dx1[ MAX_COLMN ];
static ENTRY dy,dX0,dX1;



/*
 * Test shape for single x-spans.
 *
 * Returns number of rectangles,
 * returns negative value if more than one xspan found.
 */
test1x( sptr )
	ENTRY *sptr; {
	register n = 0;


	while( *sptr != Y_EOL ) {
		sptr += 4;
		if( *sptr++ == X_EOL )
			n++;
		else
			return -n;
	}
	return n;
}

/*
 * Transform a special Shape into a compact (relative) Representation.
 */
static union {
	struct NIBBLE *nib;
	char  *chr;
	short *wrd;
} ptr;

static
read_sp( p,shape, sptr, m)
     register PSFILE *p;
	SHAPE shape;
	ENTRY *sptr; {
	short dn;

	if( sptr[0] == Y_EOL )
		return EOS;

	if( m == M_INIT ) {
		if( sptr[0] != shape->SHAPE_YMIN ) {
			flush_sp(p,m);
			dn = sptr[0] - shape->SHAPE_YMIN;
			psio_write(&dn,2,1,p);
		}
		dX0 = sptr[2] - shape->SHAPE_XMIN;
		dX1 = sptr[3] - shape->SHAPE_XMAX;
	} else {
		if( sptr[0] != sptr[-4] ) {
			/* y0 != y1' means discontinuity */
			flush_sp(p,m);
			dn = sptr[0] - sptr[-4];
			psio_write(&dn,2,1,p);
		}
		dX0 = sptr[2] - sptr[-3];
		dX1 = sptr[3] - sptr[-2];
	}
	if( (dy = sptr[1] - sptr[0]) != 1 )
		return M_REL3;
	if( METHOD1(dX0,dX1) )
		return M_REL1;
	if( METHOD2(dX0,dX1) )
		return M_REL2;
	return M_REL3;
}

/*
 * determine storage method for the rectangle pointed to by sptr
 */
unsigned short
method( sptr )
	ENTRY *sptr; {
	register dx0,dx1;

	if( sptr[0] == Y_EOL )
		return EOS;

	dx0 = sptr[2] - sptr[-3];
	dx1 = sptr[3] - sptr[-2];
	if( (sptr[1] - sptr[0]) != 1 )
		return M_REL3;
	if( METHOD1(dx0,dx1) )
		return M_REL1;
	if( METHOD2(dx0,dx1) )
		return M_REL2;
	return M_REL3;
}

static void
flush_sp( p, m )
	PSFILE *p;
	unsigned short m; {
	int cnt;

	if( cnt = ptr.chr - &chunk.buf[0].dx ) {
		chunk.head.method = m;
		switch(m) {
			case M_REL1:
				chunk.head.count = cnt;
				if( cnt & 1 ) cnt++;
				break;
			case M_REL2:
				chunk.head.count = cnt/2;
				break;
			case M_REL3:
				cnt = 2*sizeof(short);
				break;
		}
		psio_write(&chunk,cnt+2,1,p);
		chunk.head.count = 0;
		ptr.chr = &chunk.buf[0].dx;
	}
}

special_sh(p,shape)
	PSFILE *p;
	SHAPE shape; {
	register ENTRY *sptr;
	register char *endp;
	unsigned short prev_m,m;

	sptr = Get_Shape(shape, shape_start);
	chunk.head.count = 0;
	ptr.chr = &chunk.buf[0].dx;
	endp = ptr.chr + MAX_CHUNK;
	for( prev_m=M_INIT; (m=read_sp(p,shape,sptr,prev_m)) != EOS; sptr += 5 ) {
		if( m != prev_m ) {
			/* try to avoid 1-REL1's */
			if( m > prev_m || method( sptr+5 ) == m ) {
				flush_sp(p,prev_m);
				/* select new method */
				prev_m = m;
			}
			else	/* stick with previous method */
				m = prev_m;
		}
		switch(m) {
			case M_REL1:
				ptr.nib->dx0 = dX0;
				(*ptr.nib).dx1 = dX1; /* polymorhism */
				*ptr.chr++;
				break;
			case M_REL2:
				*ptr.chr++ = dX0;
				*ptr.chr++ = dX1;
				break;
			case M_REL3:
				chunk.head.count = dy;
				*ptr.wrd++ = dX0;
				*ptr.wrd++ = dX1;
				flush_sp(p,m);
				break;
		}
		if( ptr.chr == endp )
			flush_sp(p,m);
	}
	flush_sp( p,prev_m );
	psio_write(&m,2,1,p);
}

/*******************************************************************
 * compact a normal Shape Object
 */

/*
 * reads Shape rectangles and calculates
 * displacement relative to previous rect.
 *
 * Returns the number of x-intervals.
 */
static int
read_sh( p, shape, sptr, n)
     PSFILE *p;  
     SHAPE shape;
     ENTRY *sptr;
     unsigned short n;
{
    register i;
    register ENTRY *pptr;
    short xmax;
    short dn;
    
    /*
     * hide the lumber in this routine
     */
    if( sptr[0] == Y_EOL )
      return EOS;
    dy = sptr[1] - sptr[0];
    
    if( n > 0 ) {
	if( sptr[0] != sptr[-2*(n+1)] ) {
	    /* y0 != y1' means discontinuity */
	    flush_sh( p,n );
	    dn = sptr[0] - sptr[-2*(n+1)];
	    psio_write(&dn,2,1,p);
	}
	xmax = sptr[2*n+1];
	sptr += 2;
	pptr = sptr - 2*n - 3;
	for(i=0; *sptr != X_EOL; i++)  /* x0 != X_EOL */
	  if( i<n ) {
	      dx0[i] = *sptr++ - *pptr++;
	      dx1[i] = *sptr++ - *pptr++;
	  }
	  else {
	      dx0[i] = *sptr++ - xmax;
	      dx1[i] = *sptr++ - xmax;
	  }
    }
    else 
      /* this is the first x-span series in the shape */
      { 
	if( sptr[0] != shape->SHAPE_YMIN ) {
	    flush_sh(p,n);
	    dn = sptr[0] - shape->SHAPE_YMIN;
	    psio_write(&dn,2,1,p);
	}
	sptr += 2;
	dx0[0] = *sptr++          - shape->SHAPE_XMIN;
	dx1[0] = (xmax = *sptr++) - shape->SHAPE_XMAX;
	for( i=1; *sptr != X_EOL; i++) {
	    dx0[i] = *sptr++ - xmax;
	    dx1[i] = *sptr++ - xmax;
	}
    }
    return i;
}

static int
max_sh(dx0,dx1,n)
	ENTRY *dx0,*dx1;
	unsigned short n; {
	register i;
	int max = SH_YMIN;

	for(i=0; i<n; i++) {
		if( dx0[i] > max )
			max = dx0[i];
		if( dx1[i] > max )
			max = dx1[i];
	}
	return max;
}

static int
min_sh(dx0,dx1,n)
	ENTRY *dx0,*dx1;
	unsigned short n; {
	register i;
	int min = SH_YMAX;

	for(i=0; i<n; i++) {
		if( dx0[i] < min )
			min = dx0[i];
		if( dx1[i] < min )
			min = dx1[i];
	}
	return min;
}

/*
 * determine method of representation:
 * M_REL1
 * M_REL2
 * M_REL3
 */
static unsigned short
method_sh( n )
	unsigned short n; {
	int max_dx,min_dx;

	if( n == 0 ) {
		printf("method_sh: n=0\n");
		return M_REL0;
	}
	if( dy != 1 )
		return M_REL3;

	min_dx = min_sh(dx0,dx1,n);
	max_dx = max_sh(dx0,dx1,n);

	if( METHOD1(max_dx,min_dx) )
		return M_REL1;
	if( METHOD2(max_dx,min_dx) )
		return M_REL2;
	return M_REL3;
}

static void
flush_sh(p, n )
   register PSFILE *p;
	unsigned short n; {
	int size;

	if( chunk.head.count == 0 )
		return;

	size = n*chunk.head.count;
	switch( chunk.head.method ) {
		case M_REL1:
			if( size & 1 ) size++;
			break;
		case M_REL2:
			size *= 2;
			break;
		case M_REL3:
			size = n*2*sizeof(short);
			break;
	}
	psio_write(&chunk.head,2,1,p);
	psio_write(&n,2,1,p);
	psio_write(chunk.buf,size,1,p);
	chunk.head.count = 0;
}

/*
 * store rect in relative representation into chunk buffer,
 * flush buffer if necessary.
 */
static void
write_sh( p,prev_n, n)
     register PSFILE *p;
	unsigned short prev_n,n; {
	register i,pos;
	short *pptr;
	unsigned short m;

	m = method_sh( n );
	if( m != chunk.head.method ) {
		flush_sh( p,prev_n );
		chunk.head.method = m;
	}
	switch( m ) {
		case M_REL0:
			flush_sh( p,prev_n );
			chunk.head.count = n;
			break;
		case M_REL1:
			/* if no space left in buffer .. */
			if( chunk.head.count + n > MAX_CHUNK )
				flush_sh(p,prev_n);
			pos = n*chunk.head.count;
			for(i=0; i<n; i++) {
				chunk.buf[pos+i].nibble.dx0 = dx0[i];
				chunk.buf[pos+i].nibble.dx1 = dx1[i];
			}
			chunk.head.count++;
			break;
		case M_REL2:
			if( chunk.head.count + n > MAX_CHUNK/2 )
				flush_sh(p,prev_n);
			pos = 2*n*chunk.head.count;
			for(i=0; i<n; i++) {
				chunk.buf[pos+2*i].dx = dx0[i];
				chunk.buf[pos+2*i+1].dx = dx1[i];
			}
			chunk.head.count++;
			break;
		case M_REL3:
			chunk.head.count = dy;
			pptr = (short *)&chunk.buf[0].dx;
			for(i=0; i<n; i++) {
				*pptr++ = dx0[i];
				*pptr++ = dx1[i];
			}
			flush_sh( p,n );
			break;
	}
}

/*
 *  deal with normal Shapes
 * remember:
 * the size of a RECT struct within a Shape is 2*n + 3,
 * where n is the number of x-intervals.
 *
 */
normal_sh( p,shape )
    register PSFILE *p;
	SHAPE shape; {
	ENTRY *sptr;
	unsigned short n,prev_n;

	sptr = Get_Shape(shape, shape_start);
	chunk.head.count = 0;
	chunk.head.method = 0;

	for( prev_n = 0; (n=read_sh(p,shape,sptr,prev_n)) != EOS; prev_n = n) {
		if( n != prev_n )
			flush_sh( p,prev_n );
		write_sh( p,prev_n, n);
		sptr += (2*n+3);
	}
	flush_sh( p,prev_n );
	psio_write(&n,2,1,p);
}

#endif /* NEWSPLATE */



