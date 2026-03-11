This file is no longer used - it's contents are in sh_point.h

/****
 *
 * Copyright (c) 1988 by Sun Microsystems, Inc.
 * @(#)pt_type.h 23.3 91/03/27 Copyright 1988 Sun Micro
 *
 * PT_TYPE.H - POINT type extraction macros
 *
 * Coordinate Macros
 * TypeBin(t)	nonzero if binary coordinates 
 * TypeFlt(t)	nonzero if floating coordinates 
 * TypeDim(t)	returns dimensionality of coordinate 
 * TypeH(t)	nonzero if homogeneous coordinates (bin or float)
 * TypeAbs(t)	nonzero if coordinate is absolute
 * TypeRel(t)	nonzero if coordinate is relative
 * MakeBin(t)	force type to be binary
 * MakeFlt(t)	force type to be float
 *
 ****/
#ifndef	_SH_PT_INT

#define	TypeBin(t) (!((int) (t)&PT_FLT2D))
#define	TypeFlt(t) ((int) (t)&PT_FLT2D)
#define	TypeH(t) ((int) (t)&PT_BIN2H)
#define	TypeAbs(t) ((int) (t)<PT_MOVEREL)
#define	TypeRel(t) ((int) (t)&PT_REL)
#define	MakeBin(t) ((t) &= ~PT_FLT2D)
#define	MakeFlt(t) ((t) |= PT_FLT2D)

#define	_SH_PT_INT
#endif	/* _SH_PT_INT */
