/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)PixRectMem.cc 1.7 92/10/23 SMI"	/* SOURCE */


#include "xgli/PixRectMem.h"



XglPixRectMem::XglPixRectMem()
{
    // initialize superclass members.

    width = height = depth = 0;
    isMemoryFlag = TRUE;


    // initial my members
    lineBytes = 0;
    baseAddress = NULL;
}




/* pointer casting macros */
#define	P8(p)	((Xgl_usgn8 *)(p))
#define	P16(p)	((Xgl_usgn16 *)(p))
#define	P32(p)	((Xgl_usgn32 *)(p))
#define	P48(p)	((Xgli_usgn48 *)(p))

/* leftmost bit in a byte */
#define	LEFT_BIT	(128)


Xgl_usgn32
XglPixRectMem::getValue(
			    Xgl_usgn32 x,
			    Xgl_usgn32 y) const
{
    register	void*	scan_line;

    scan_line = (void*) (((char *)baseAddress) + (lineBytes * y));

    switch (depth) {
      case 1:
	return (P8(scan_line)[x >> 3] >> (~x & 7)) & 1;

      case 8:
	return P8(scan_line)[x];
	
      case 16:
	return P16(scan_line)[x];

      case 32:
	return P32(scan_line)[x];

      case 48:
	return 0;
    }

}

void
XglPixRectMem::setValue(
			    Xgl_usgn32 x,
			    Xgl_usgn32 y,
			    Xgl_usgn32 value)
{
    register	void*	scan_line;

    scan_line = (void*) (((char *)baseAddress) + (lineBytes * y));

    switch (depth) {
      case 1:
	if (value & 1)
	    P8(scan_line)[x >> 3] |= (Xgl_usgn8)  (LEFT_BIT >> (x & 7));
	else
	    P8(scan_line)[x >> 3] &= (Xgl_usgn8) (~LEFT_BIT >> (x & 7));
	break;
      case 8:
	P8(scan_line)[x] = (Xgl_usgn8) value;
	break;
      case 16:
	P16(scan_line)[x] = (Xgl_usgn16) value;
	break;
      case 32:
	P32(scan_line)[x] = value;
	break;
    }
}


void
XglPixRectMem::fillRectangle(Xgl_usgn32 xmin,
			     Xgl_usgn32 xmax,
			     Xgl_usgn32 ymin,
			     Xgl_usgn32 ymax,
			     Xgl_usgn32 val)
{
    if (depth != 32) {
	XglPixRect::fillRectangle(xmin, xmax, ymin, ymax, val);
	return;
    }

    char	*scan_line = (char*) (((char *)baseAddress) + (lineBytes*ymin));
    Xgl_usgn32	*x_start;
    Xgl_usgn32	x, y;

    // TODO: take these adjustments to xmax and ymax out!  This is currently
    // done only to simulate a x<xmax and y<ymax tests (as opposed to x<=xmax
    // and y<=ymax).  Core dumps occured in XGL 3.0 FCS if these decrements
    // were removed. (russp)
    xmax--;
    ymax--;

    for ( y=ymin ; y<=ymax ; y++ ) {
	x_start = &((Xgl_usgn32 *)scan_line)[xmin];
	for ( x=xmin+3 ; x<=xmax ; x+=4, x_start+=4 ) {
	    x_start[0] = val;
	    x_start[1] = val;
	    x_start[2] = val;
	    x_start[3] = val;
	}
	switch (x-xmax) {
	    case 1: x_start[0]=val; x_start++;
	    case 2: x_start[0]=val; x_start++;
	    case 3: x_start[0]=val; x_start++;
	    case 4: break;
	}
	scan_line += lineBytes;
    }
}

void
XglPixRectMem::getValueByPointer(Xgl_usgn32 x,
				 Xgl_usgn32 y,
				 void* p)
{
    register	void*	scan_line;

    scan_line = (void*) (((char *)baseAddress) + (lineBytes * y));

    switch (depth) {
      case 1:
	*((Xgl_usgn32*)p) = (Xgl_usgn32) ((P8(scan_line)[x >> 3] >> (~x & 7)) & 1);

      case 8:
	*((Xgl_usgn8*)p) = P8(scan_line)[x];
	break;
	
      case 16:
	*((Xgl_usgn16*)p) = P16(scan_line)[x];
	break;

      case 32:
	*((Xgl_usgn32*)p) =  P32(scan_line)[x];
	break;
	
      case 48:
	*((Xgli_usgn48*)p) =  P48(scan_line)[x];
	break;
    }

}

void
XglPixRectMem::setValueByPointer(Xgl_usgn32 x,
				 Xgl_usgn32 y,
				 const void* p)
{
    register	void*	scan_line;

    scan_line = (void*) (((char *)baseAddress) + (lineBytes * y));

    switch (depth) {
      case 1:
	if (*((const Xgl_usgn32*)p) & 1)
	    P8(scan_line)[x >> 3] |= (Xgl_usgn8)  (LEFT_BIT >> (x & 7));
	else
	    P8(scan_line)[x >> 3] &= (Xgl_usgn8) (~LEFT_BIT >> (x & 7));
	break;
      case 8:
	P8(scan_line)[x] = *((const Xgl_usgn8*)p);
	break;
      case 16:
	P16(scan_line)[x] = *((const Xgl_usgn16*)p);
	break;
      case 32:
	P32(scan_line)[x] = *((const Xgl_usgn32*)p);
	break;
      case 48:
	P48(scan_line)[x] = *((const Xgli_usgn48*)p);
	break;
    }
}

void*
XglPixRectMem::getMemoryAddress(
			    Xgl_usgn32 x,
			    Xgl_usgn32 y) const
{
    register	void*	scan_line;

    if ((x == 0) && (y == 0))
	return baseAddress;
    
    scan_line = (void*) (((char *)baseAddress) + (lineBytes * y));

    switch (depth) {
      case 1:
	return (void*) &(P8(scan_line)[x >> 3]);

      case 8:
	return (void*) &(P8(scan_line)[x]);
	
      case 16:
	return (void*) &(P16(scan_line)[x]);

      case 32:
	return (void*) &(P32(scan_line)[x]);
	
      case 48:
	return (void*) &(P48(scan_line)[x]);

      default:
	return NULL;

    }
}


    
