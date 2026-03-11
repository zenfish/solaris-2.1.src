#ident "@(#)sh_WID.h 1.2 91/07/07 Copyright 1990 Sun Micro"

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
 * WID.h - Internal Wid object
 */

#ifndef _SH_CLASS_WID

/*
 * wid attributes
 *
 */
enum {
    WID_UNIQUE,		/* (SETTABLE) Whether the wid is shared or not */
    WID_PLANE_GROUP,	/* (GETTABLE only) The plane group of the raster*/
    WID_NUMBER,		/* (GETTABLE only) Number of wids allocated */
    WID_VALUE,		/* (GETTABLE only) The first wid allocated in the
			   			bunch */
} WID_attr;

#define NO_WID	((Unsgn16)0xffff)


/*
 * WID operators.
 *
 * Create_Wid(s,v)			creates the wid
 * Destroy_Wid(wid)			destroys all wids allocated in object
 * Get_Wid(wid,a)			gets attributes
 * Set_Wid(wid,a,v)			sets attributes. 
 * Alloc_Wid(wid,n)			allocates n wids for this object
 * Free_Wid(wid)			frees all the wids for this object
 */

#define WID_OP_Destroy		0
#define WID_OP_Alloc		1
#define WID_OP_Free		2
#define WID_OPERS		3

extern WID sh_Create_Wid();
#define Create_Wid		sh_Create_Wid

#define Destroy_Wid(w)		Destroy_Obj(w)

#define Set_Wid(w,a,v) 		CAT(a,set)(((WID)w),v)
#define Get_Wid(w,a) 		CAT(a,get)((WID)(w))
			  
#define Alloc_Wid(w,n)   	((int) GetOper_Obj(w, WID_OP_Alloc)(w,n))
#define Free_Wid(w)	   	((void) GetOper_Obj(w, WID_OP_Free)(w))

struct class_WID
  {
#include "sh_WID.ah"
  };

				 
#define WID_UNIQUEget(w)	((w)->WID_UNIQUE)
#define WID_PLANE_GROUPget(w)	((w)->WID_PLANE_GROUP)
#define WID_NUMBERget(w)	((w)->WID_NUMBER)
#define WID_VALUEget(w)		((w)->WID_VALUE)

#define WID_UNIQUEset(w,v)	((w)->WID_UNIQUE = v)

#endif /*~_sh_CLASS_WID*/
