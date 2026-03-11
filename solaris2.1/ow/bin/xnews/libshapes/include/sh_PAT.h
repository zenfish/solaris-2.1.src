#ident "@(#)sh_PAT.h	23.7 92/02/25 LIBSHAPES/INCLUDE SMI"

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
 * PAT.H PATTERN object information
 */

#ifndef	_SH_CLASS_PAT
extern float	sh_pat_ofs;

/*
 * PAT_TYPE  PATTERN object type attribute values
 */
#define	PAT_RANGE	0	/* textured line range */
#define	PAT_RANGE_FLOAT	0	/* textured line range */
#define	PAT_RANGE_FRACT	1	/* textured line range */

#define PAT_SPACE_USER	0.0
#define PAT_SPACE_DEVICE 1.0

typedef Unsgn8 PAT_type;

/*
 * PATTERN object attributes
 */
typedef enum {
   PAT_TYPE,		/* type of pattern */
   PAT_OFFSET,		/* offset of pattern */
   PAT_DATA,		/* pattern data area */
   PAT_SIZE,		/* pattern size */
   PAT_SPACE		/* the final frontier */
#ifndef SH_NO_SMC /* These ifdefs should not be exposed at the interface level*/
   ,
   PAT_BIT_DATA,	/* Digitized bit data */
   PAT_BIT_LENGTH	/* length in bits of bit data */
#endif /*SH_NO_SMC*/
} PAT_attr;

#define	PAT_ATTRS ((int) PAT_DATA)

/*
 * External PATTERN operators
 *
 * Create_Pat(type, data)	create PATTERN object
 * Destroy_Pat(pat)		destroy pattern
 * Get_Pat(pat, attr)		get pattern attribute
 * Set_Pat(pat, attr, val)	set pattern attribute
 * Read_Pat(pat, data, type)	read pattern data
 * Write_Pat(pat, data, type)	write pattern data
 * Print_Pat(pat)		print pattern
 * Copy_Pat(src,dst)		copy pattern
 */
#define	PAT_OP_Destroy	0
#define	PAT_OP_Init	1
#define	PAT_OP_Get	2
#define	PAT_OP_Set	3
#define	PAT_OP_Print	4
#define	PAT_OP_Read	5
#define	PAT_OP_Write	6
#define	PAT_OP_Copy	7
#define	PAT_OPERS	8

#define	Create_Pat(t, d) ((PATTERN) Create_Obj(CLASS_PAT, t, d))
#define	Temp_Pat(t, d)	 ((PATTERN) Temp_Obj(CLASS_PAT, t, d))
#define	Destroy_Pat(p)	 Destroy_Obj(p)
#define	Read_Pat(p,d,t)  ((PATTERN) GetOper_Obj(p, PAT_OP_Read)(p,d,t))
#define	Write_Pat(p,d,t) ((PATTERN) GetOper_Obj(p, PAT_OP_Write)(p,d,t))
#define	Print_Pat(p) 	 ((void) GetOper_Obj(p, PAT_OP_Print)(p))
#define	Set_Pat(p,a,v)	 ((void) GetOper_Obj(p, PAT_OP_Set)(p,a,v))
#define Copy_Pat(s,d)	 ((PATTERN) GetOper_Obj(s, PAT_OP_Copy)(s,d))

#define Static_Pat(pat, type, data) {	\
	Class_Obj(pat, CLASS_PAT);		\
	Set_Obj(pat, OBJ_FLAGS, OBJ_NOKILL);	\
        return ((PATTERN) Init_Obj(pat, type, data)); }

/*
 * Pattern "Get" macros
 * Fetching the pattern attributes are implemented with macros
 */
#define Get_Pat(p,a) 		CAT(a,get)((PATTERN) p)
#define PAT_OFFSETget(p)	((p)->PAT_OFFSET)
#define PAT_TYPEget(p)		((p)->PAT_TYPE)
#define PAT_SIZEget(p)		((p)->PAT_SIZE)
#define PAT_DATAget(p)		((p)->PAT_DATA)
#ifndef SH_NO_SMC
#define PAT_BIT_DATAget(p)	((p)->PAT_BIT_DATA)
#define PAT_BIT_LENGTHget(p)	((p)->PAT_BIT_LENGTH)
#endif /*SH_NO_SMC*/
#define PAT_SPACEget(p)		((p)->PAT_SPACE)

struct class_PAT
  {
#include "sh_PAT.ah"
  };

#define	_SH_CLASS_PAT
#endif	/* _SH_CLASS_PAT */
