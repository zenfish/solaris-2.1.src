#ident "@(#)sh_SCR.h	23.13 91/07/07 LIBSHAPES/INCLUDE/DI SMI"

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
 * SCREEN.H - Internal SCREEN object info
 */

#ifndef _SH_CLASS_SCR
#define	FB_NAME_SIZE	20
#define	MAX_FB_OPEN	20

/****
 *
 * SCREEN Class
 * Virtual device descriptor. Contains a device-independent part and
 * a private, device-dependent part.
 *
 ****/
#define	SCR_OP_Destroy	0
#define	SCR_OP_Init	1
#define	SCR_OP_Get	2
#define	SCR_OP_Set	3
#define	SCR_OP_Print	4
#define	SCR_OP_Attach	5
#define	SCR_OP_Close	6
#define	SCR_OP_Copy	7
#define	SCR_OPERS	8

#define	Create_Screen(n,o) ((SCREEN) Create_Obj(CLASS_SCR, n, o))
#define	Destroy_Screen	    Destroy_Obj
#define Close_Screen(s)	    (GetOper_Obj(s, SCR_OP_Close)(s))
#define Attach_Screen(s, r) ((RASTER) (GetOper_Obj(s, SCR_OP_Attach)(s, r)))

typedef	unsigned int	(*INT_FUNC)();	/* EXTCUR_IMAGE_LOCK_FUN handle */

/* Attributes */
typedef enum
{
  SCR_VISUAL_INFO
  } SCR_attr;
/*
 * Get_Screen(scr, attr)
 * Fast way to access screen attributes.
 * This macro depends on the "attr" argument being a compile time constant.
 */
#define	Get_Screen(s,a)	CAT(a,get)((SCREEN) (s))
#define	Set_Screen(s,a,v) CAT(a,set)((SCREEN) (s), v)

#define	SCR_NAMEget(s)		((s)->SCR_NAME)
#define	SCR_DEPTHget(s)		((s)->SCR_DEPTH)
#define	SCR_WIDTHget(s)		((s)->SCR_WIDTH)
#define	SCR_HEIGHTget(s)	((s)->SCR_HEIGHT)
#define	SCR_ACCESSABLE_WIDTHget(s)	((s)->SCR_ACCESSABLE_WIDTH)
#define	SCR_ACCESSABLE_HEIGHTget(s)	((s)->SCR_ACCESSABLE_HEIGHT)
#define	SCR_LINEBYTESget(s)	((s)->SCR_LINEBYTES)
#define	SCR_CMAPget(s)		((s)->SCR_CMAP)
#define	SCR_CMAP_SIZEget(s)	((s)->SCR_CMAP_SIZE)
#define	SCR_WIN_FDget(s)	((s)->SCR_WIN_FD)
#define	SCR_DEV_FDget(s)	((s)->SCR_DEV_FD)
#define	SCR_DEV_TYPEget(s)	((s)->SCR_DEV_TYPE)
#define	SCR_PHYS_DEVget(s)	((s)->SCR_PHYS_DEV)
#define	SCR_VIRT_DEVget(s)	((s)->SCR_VIRT_DEV)
#define	SCR_MAX_PLANE_MASKget(s) ((s)->SCR_MAX_PLANE_MASK)
#define	SCR_DB_RAS_COUNTget(s)  ((s)->SCR_DB_RAS_COUNT)
#define	SCR_RAS_STARTget(s)	((s)->SCR_RAS_START)
#define	SCR_PATH_FUNget(s)	((s)->SCR_PATH_FUN)
#define	SCR_STROKE_FUNget(s)	((s)->SCR_STROKE_FUN)
#define	SCR_DASH_FUNget(s)	((s)->SCR_DASH_FUN)
#define	SCR_FILL_FUNget(s)	((s)->SCR_FILL_FUN)
#define	SCR_COPY_FUNget(s)	((s)->SCR_COPY_FUN)
#define	SCR_GLYPH_FUNget(s)	((s)->SCR_GLYPH_FUN)
#define	SCR_TRANS_FUNget(s)	((s)->SCR_TRANS_FUN)
#define	SCR_EXTERN_CURSORget(s)	((s)->SCR_EXTERN_CURSOR)
#define SCR_EXTCUR_IMAGE_LOCKget(s)        ((s)->SCR_EXTCUR_IMAGE_LOCK)
#define SCR_EXTCUR_IMAGE_LOCK_FUNget(s)    ((s)->SCR_EXTCUR_IMAGE_LOCK_FUN)
#define SCR_EXTCUR_IMAGE_LOCK_HANDLEget(s) ((s)->SCR_EXTCUR_IMAGE_LOCK_HANDLE)
#define	SCR_RACHE_ENABLEDget(s)	((s)->SCR_RACHE_ENABLED)
#define	SCR_RACHE_OFFget(s)	((s)->SCR_RACHE_OFF)
#define	SCR_HAS_HDBget(s)	((s)->SCR_HAS_HDB)
#define SCR_VISUAL_INFOget(r)  ((VISUAL_INFO) GetOper_Obj(r, SCR_OP_Get)(r, SCR_VISUAL_INFO))

#define	SCR_CMAPset(s,v)	((s)->SCR_CMAP= v)
#define	SCR_WIN_FDset(s,v)	((s)->SCR_WIN_FD = v)
#define	SCR_EXTERN_CURSORset(s,v) ((s)->SCR_EXTERN_CURSOR = v)
#define SCR_EXTCUR_IMAGE_LOCKset(r,v) \
                ((void) GetOper_Obj(r, SCR_OP_Set)(r, RAS_EXTCUR_IMAGE_LOCK, v))
#define SCR_EXTCUR_IMAGE_LOCK_FUNset(s,v) \
                ((s)->SCR_EXTCUR_IMAGE_LOCK_FUN = (INT_FUNC *)v)
#define SCR_EXTCUR_IMAGE_LOCK_HANDLEset(s,v) \
                ((s)->SCR_EXTCUR_IMAGE_LOCK_HANDLE = (unsigned char *)v)
#define	SCR_RACHE_ENABLEDset(s,v) ((s)->SCR_RACHE_ENABLED = v)
#define	SCR_RACHE_OFFset(s,v)	((s)->SCR_RACHE_OFF = v)
#define	SCR_HAS_HDBset(s,v)	((s)->SCR_HAS_HDB = v)

#ifdef NEWSPLATE
#define	SCR_LINEBYTESset(s,v)	((s)->SCR_LINEBYTES = v)
#define	SCR_WIDTHset(s,v)	((s)->SCR_WIDTH = v)
#define	SCR_ACCESSABLE_WIDTHset(s,v)	((s)->SCR_ACCESSABLE_WIDTH = v)
#define	SCR_HEIGHTset(s,v)	((s)->SCR_HEIGHT = v)
#define	SCR_ACCESSABLE_HEIGHTset(s,v)	((s)->SCR_ACCESSABLE_HEIGHT = v)
#define SCR_DEPTHset(s,v)	((s)->SCR_DEPTH = v)
#endif /* NEWSPLATE */

#define Copy_Screen(s) 		((SCREEN) GetOper_Obj(s,SCR_OP_Copy)(s))

struct class_SCR
  {
#include "sh_SCR.ah"
  };

/*
 * SCRDEV - Screen device descriptor
 * Normal Sun FBs can be opened by a generic routine (sunfb_open)
 * Special ones such as the CG4, or TAAC require different open 
 * routines. This structure is used to define a device name, open func, 
 * close func tripple used to initialize such special devices.
 */
typedef struct
  {
   char   *sd_name;	/* screen device name */
   SCREEN (*sd_open)();	/* screen open routine */
  } SCRDEV;

extern	SCREEN	sh_Scr_Virt[];
extern	SCRDEV	sh_Scr_Dev[];
#ifndef	ADD_OOM_CHECKS
extern  void	Create_Screen_Cmaps();
#else
extern  int	Create_Screen_Cmaps();
#endif	ADD_OOM_CHECKS

#define	_SH_CLASS_SCR
#endif	/* _SH_CLASS_SCR */
