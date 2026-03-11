#ident "@(#)sh_CURSOR.h	23.12 91/07/07 LIBSHAPES/INCLUDE SMI"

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
 * sh_CURSOR.h - Cursor information for user level code
 * (needed by shapes.h).  The user does not actually know what the
 * CURSER object looks like.  It can only be accessed via the Xxx_Cursor
 * functions.
 */

#ifndef _SH_CLASS_CURS

#include "sh_mpg.h"

/*
 * Cursor attributes
 */
typedef enum
{
    CURS_RASTER,		/* screen raster associated with cursor */
    CURS_COLORS,		/* cursor frgd and bkgd colors */
    CURS_ORG,			/* current cursor position on screen raster */
    CURS_UPDATE,		/* updates cursor position on screen raster */
    CURS_HOT_SPOT,		/* cursor hot spot */
    CURS_IMAGE_RASTER,		/* raster containing cursor image */
    CURS_MASK_RASTER,		/* raster containing cursor 2D clip mask */
    CURS_NEEDS_CUES,		/* flag set if cursor needs cues */
    CURS_GRAB_PAGE		/* cursor grabber page pointer */
}    CURS_attr;


/*
 * Cursor rendering method
 */
#define	CURS_GENERIC  		0
#define	CURS_OVERLAY		1
#define	CURS_HARDWARE		2
#define	CURS_FORCED_HARDWARE 	3

#define CURS_MPG		4

#define	CHK_CURSOR_FLAG(ras)						\
  {									\
extern	CURSER  sh_cursor;						\
extern	Unsgn8  sh_cursor_is_visible;					\
	if (sh_cursor_is_visible && ras->RAS_CURSOR_OVERLAP		\
	    && (ras->ras_screen->SCR_DEV_FD ==				\
		sh_cursor->CURS_RASTER->ras_screen->SCR_DEV_FD)		\
	    && ((sh_cursor->curs_method == CURS_GENERIC) ||		\
	         (((sh_cursor->curs_method == CURS_MPG) &&		\
		    ras->RAS_MPG  &&					\
		  (sh_cursor->curs_planegroups &			\
		   ras->RAS_MPG->phys_planegroups)))))			\
		Remove_Cursor(sh_cursor);				\
  }


#define	CHK_CURSOR_FLAGS(ras1, ras2)					\
  {									\
extern	CURSER  sh_cursor;						\
extern	Unsgn8  sh_cursor_is_visible;					\
	if (sh_cursor_is_visible					\
	    && (ras2->ras_screen->SCR_DEV_FD ==				\
		sh_cursor->CURS_RASTER->ras_screen->SCR_DEV_FD)		\
	    && ((sh_cursor->curs_method == CURS_GENERIC)		\
		|| ((sh_cursor->curs_method == CURS_MPG)  &&		\
		  (ras1->RAS_MPG && (sh_cursor->curs_planegroups &	\
		   ras1->RAS_MPG->phys_planegroups)) ||			\
		   (ras2->RAS_MPG && (sh_cursor->curs_planegroups &	\
		   ras2->RAS_MPG->phys_planegroups))))		\
		   && (ras1->RAS_CURSOR_OVERLAP ||			\
		    ras2->RAS_CURSOR_OVERLAP))				\
		Remove_Cursor(sh_cursor);				\
   }  


/* check against bounding box in device space */
#define	CHK_CURSOR_DEV(ras, ymin, ymax, xmin, xmax)			\
  {									\
extern	CURSER  sh_cursor;						\
extern	Unsgn8  sh_cursor_is_visible;					\
	if ((sh_cursor_is_visible && ras->RAS_CURSOR_OVERLAP		\
	    && (ras->ras_screen->SCR_DEV_FD == 				\
		sh_cursor->CURS_RASTER->ras_screen->SCR_DEV_FD)		\
	    && ((sh_cursor->curs_method == CURS_GENERIC)		\
		|| ((sh_cursor->curs_method == CURS_MPG) &&		\
		    (ras->RAS_MPG && (ras->RAS_MPG->phys_planegroups &	\
		    sh_cursor->curs_planegroups)))))			\
	    && !((sh_cursor->CURS_ORG.y + sh_cursor->curs_dim.y < (ymin))\
	    || (sh_cursor->CURS_ORG.y > (ymax)))			\
	    && !((sh_cursor->CURS_ORG.x	+ sh_cursor->curs_dim.x < (xmin))\
	    || (sh_cursor->CURS_ORG.x > (xmax))))			\
		Remove_Cursor(sh_cursor);				\
  }


/* check against bounding box in raster space */
#define	CHK_CURSOR_RAS(ras, ymin, ymax, xmin, xmax)			\
  {									\
extern	CURSER  sh_cursor;						\
extern	Unsgn8  sh_cursor_is_visible;					\
	if ((sh_cursor_is_visible && ras->RAS_CURSOR_OVERLAP		\
	     && (ras->ras_screen->SCR_DEV_FD ==				\
		sh_cursor->CURS_RASTER->ras_screen->SCR_DEV_FD)		\
	    && ((sh_cursor->curs_method == CURS_GENERIC)		\
	    	        || ((sh_cursor->curs_method == CURS_MPG) &&	\
                    (ras->RAS_MPG && (ras->RAS_MPG->phys_planegroups &	\
		    sh_cursor->curs_planegroups)))))			\
	    && !((fracti(sh_cursor->CURS_ORG.y				\
		    + sh_cursor->curs_dim.y) < (ymin))			\
	    || (fracti(sh_cursor->CURS_ORG.y) > (ymax)))		\
	    && !((fracti(sh_cursor->CURS_ORG.x				\
		    + sh_cursor->curs_dim.x) < (xmin))			\
	    || (fracti(sh_cursor->CURS_ORG.x) > (xmax))))		\
		Remove_Cursor(sh_cursor);				\
  }



/*
 * Cursor Locking Macros
 * These macros are used to tell the cursor code that rendering is going
 * on somewhere within Shapes and not to try to update the cursor during
 * the mouse movement interrupt routine.  If the semaphor is clear then
 * the cursor code will attempt cursor updates when the server requests
 * them, if it is set then the cursor code will reject cursor updates.
 * Since the cursor is locked only when a raster is about to be rendered
 * into and this raster may not be the current immediate mode raster,
 * Lock_Cursor also resets immediate mode status which will force
 * the immediate mode macros to reinstall their context.
 */

extern	Unsgn8	sh_cursor_lock;
extern	Sgn32	sh_imm_status;

#ifdef	SH_NO_CURSOR

#define	Lock_Cursor							\
	sh_imm_status = 0

#define	Unlock_Cursor

#else	/* SH_NO_CURSOR */

#define	Lock_Cursor							\
	sh_cursor_lock += 1;						\
	sh_imm_status = 0

#define	Unlock_Cursor							\
	sh_cursor_lock -= 1

#endif	/* SH_NO_CURSOR */


/*
 * CURSOR operators
 *
 * Destroy_Cursor(curs)		destroy cursor object
 * Get_Cursor(curs, attr)	get cursor attribute
 * Set_Cursor(curs, attr, val)	set cursor attribute
 *
 * INTERNAL
 * Install_Cursor(curs)		install cursor for new screen raster
 * Remove_Cursor(curs)		remove cursor, restoring screen image
 * Display_Cursor(curs)		Display cursor on screen
 * UpdateColors_Cursor(curs)	Update cursor device-dependent colors based
 *				    on new attributes.
 */
#define		CURS_OP_Destroy		0
#define		CURS_OP_Init		1
#define		CURS_OP_Get		2
#define		CURS_OP_Set		3

#define		CURS_OP_Install		4
#define		CURS_OP_Remove		5
#define		CURS_OP_Display		6
#define		CURS_OP_UpdateColors	7
#define		CURS_OPERS		8


#define Create_Cursor()	((CURSER) Create_Obj(CLASS_CURS, 0, 0))
#define Temp_Cursor()  	((CURSER) Temp_Obj(CLASS_CURS, 0, 0))
#define	Destroy_Cursor	Destroy_Obj

#ifndef	SH_MONITOR

#define	Get_Cursor(c,a) CAT(a,get) ((CURSER) (c))

#else	/* SH_MONITOR */

#define	Get_Cursor(c,a) CAT(a,get) ((CURSER)sh_Monitor_Get_Cursor(c))

#endif	/* SH_MONITOR */

#define	CURS_RASTERget(c)	((c)->CURS_RASTER)
#define	CURS_COLORSget(c)	((Color *)GetOper_Obj(c, CURS_OP_Get) \
					(c,CURS_COLORS))
#define	CURS_ORGget(c)		((c)->CURS_ORG)
#define	CURS_HOT_SPOTget(c)	((c)->CURS_HOT_SPOT)
#define	CURS_IMAGE_RASTERget(c)	((c)->CURS_IMAGE_RASTER)
#define	CURS_MASK_RASTERget(c)	((c)->CURS_MASK_RASTER)
#define	CURS_NEEDS_CUESget(c)	((c)->CURS_NEEDS_CUES)
#define CURS_GRAB_PAGEget(c)	((c)->CURS_GRAB_PAGE)

#ifndef	SH_MONITOR

#define	Set_Cursor(c,a,v)	(*GetOper_Obj(c,CURS_OP_Set)) (c,a,v)

#else	/* SH_MONITOR */

#define	Set_Cursor(c,a,v)	(*GetOper_Obj(c,CURS_OP_Set)) ((CURSER)sh_Monitor_Set_Cursor(c),a,v)

#endif	/* SH_MONITOR */

#define	Install_Cursor(c)	(*GetOper_Obj(c,CURS_OP_Install)) (c)
#define	Remove_Cursor(c) 	(*GetOper_Obj(c,CURS_OP_Remove)) (c)
#define	Display_Cursor(c)	(*GetOper_Obj(c,CURS_OP_Display)) (c)
#define UpdateColors_Cursor(c)	(*GetOper_Obj(c,CURS_OP_UpdateColors)) (c)

/* 
 * Return values of UpdateColors_Cursor.
 */
#define CURS_UPDATE_IMAGE	0
#define CURS_NO_UPDATE_IMAGE	1

/*
 * Internal CURSER object structure
 */

struct	class_CURSER
{
#include "sh_CURSOR.ah"
};

#define	_SH_CLASS_CURS
#endif	/* _SH_CLASS_CURS */
