#ident "@(#)sh_CT.h	1.15 91/07/07 LIBSHAPES/INCLUDE SMI"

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
 * sh_CT.h - Colormap translation object
 */

#ifndef _SH_CLASS_CT

/*
 * ct attributes
 */
enum {
    CT_INSTALLED,		/* Is the ct installed ? */
    CT_HW_CMAP,			/* The actual index used in the hardware */
    CT_VINDEX,			/* The visual index used when ct was created */
    CT_COLORMAP,		/* The server colormap kept as a void * */
    CT_RAS_NEEDS_BINDING,
    CT_FORCE_LOAD,		/* Bypass Sunview in loading the hw cmap */
} CT_attr ;

/* Auxilary  structures used for ct processing */
typedef struct ct_list {
    CT		parent;		/* Backpointer to the parent CT */
    struct ct_node *list;	/* Actual list held here */
    struct ct_list *next;	/* Next list in list of lists */
    struct ct_list *ov_next;	/* Next in the overload list */
    struct ct_list *ov_prev;	/* Next in the overload list */
} *CT_LIST;

typedef struct ct_node {
    RASTER 		ras;		/* Raster associated w/ node */
    void		*canvas;	/* Opaque pointer back to canvas */
    struct ct_node 	*next;		/* Next node of same flavor or other
					   unique node */
} *CT_NODE;

typedef enum {
    CT_INSERTED,		/* Insertion point returned */
    CT_NEW,			/* A new raster so alloc. a wid if possible */
    CT_FOUND,			/* This CT already exists */
    CT_UNIQUE			/* This raster has a unique wid */
  } CT_TYPE;

/*
 * CT operators.
 *
 * Create_Ct(r,v)			create ct
 * Destroy_Ct(cm)			destroy ct object
 * Init_Ct(ct)				initializes  ct data
 * Get_Ct(ct, attr)			get ct attribute
 * Set_Ct(ct, attr, val)		set ct attribute
 * Print_Ct(ct)				prints ct attributes
 * Install_Ct(ct)			install the ct (chooses a hwindex)
 * Uninstall_Ct(ct)			uninstalls the ct. Makes it mri
 * Load_Ct(ct,r,g,b,a)			loads contents into screen's cmap
 * Bind_Raster_Ct(ct,r,cv)		binds raster r to ct and canvas
 * Unbind_Raster_Ct(ct,r)		Removes r from ct's lists
 * Release_Overload_Ct(ct)		Allocs a new wid for nodes that are
 *					overloaded
 * Force_Overload_Ct(ct)		Frees up a wid by overloading
 * Cmap_Grab_Ct(ct,flag,enable)		Either turns on or off cmap_grabbing
 * Sync_Ct(ct,r,g,b,c)			Copies data from shared memory if
 *					it has changed
 * 
 */
#define	CT_OP_Destroy		0
#define	CT_OP_Init		1
#define	CT_OP_Get		2
#define	CT_OP_Set		3
#define	CT_OP_Print		4
#define	CT_OP_Install		5
#define	CT_OP_Uninstall	        6
#define	CT_OP_Load		7
#define	CT_OP_Bind_Raster	8
#define	CT_OP_Unbind_Raster	9
#define	CT_OP_Release_Overload	10
#define	CT_OP_Force_Overload	11
#define	CT_OP_Cmap_Grab		12
#define	CT_OP_Sync		13
#ifndef SH_NO_SMC
#define	CT_OP_Load_Cmap		14
#define	CT_OPERS		15
#else /*SH_NO_SMC*/
#define	CT_OPERS		14
#endif /*SH_NO_SMC*/
extern CT sh_Create_Ct();
#define	Create_Ct	   sh_Create_Ct
#define	Destroy_Ct(ct)	   Destroy_Obj(ct)

#ifndef SH_MONITOR

#define	Set_Ct(c,a,v)   ((void) GetOper_Obj(c, CT_OP_Set)(c, a, v))

#else	/* SH_MONITOR */

#define	Set_Ct(c,a,v)   ((void) GetOper_Obj(c, CT_OP_Set)((CT)sh_Monitor_Set_Ct(c), a, v))

#endif	/* SH_MONITOR */

#define Print_Ct(c)	   ((void) GetOper_Obj(c, CT_OP_Print)(c))
#define Install_Ct(c)	   ((void) GetOper_Obj(c, CT_OP_Install)(c))
#define Uninstall_Ct(c)    ((void) GetOper_Obj(c, CT_OP_Uninstall)(c))
#define Load_Ct(c,r,g,b,a) ((void) GetOper_Obj(c, CT_OP_Load)(c,r,g,b,a))
#ifndef SH_NO_SMC
#define Load_Cmap_Ct(c) ((void) GetOper_Obj(c, CT_OP_Load_Cmap)(c))
#endif /*SH_NO_SMC*/
#define Bind_Raster_Ct(c,r,cv) \
  	((int) GetOper_Obj(c, CT_OP_Bind_Raster)(c,r,cv))
#define Unbind_Raster_Ct(c,r) \
	((void *) GetOper_Obj(c, CT_OP_Unbind_Raster)(c,r))
#define Release_Overload_Ct(c)   ((void) GetOper_Obj(c, CT_OP_Release_Overload)(c))
#define Force_Overload_Ct(c)   ((int) GetOper_Obj(c, CT_OP_Force_Overload)(c))
#define Cmap_Grab_Ct(c,f,e) \
			((Grabbedcmap *) GetOper_Obj(c, CT_OP_Cmap_Grab)(c,f,e))
#define Sync_Ct(ct,r,g,b,c)   ((int) GetOper_Obj(ct, CT_OP_Sync)(ct,r,g,b,c))

struct class_CT
  {
#include "sh_CT.ah"
  };

/*
 * Get_Ct(ct, attr)
 * Fast way to access ct attributes.
 * This macro depends on the "attr" argument being a compile time constant.
 */
#ifndef	SH_MONITOR

#define	Get_Ct(c,a)	CAT(a,get)((CT)(c))

#else	/* SH_MONITOR */

#define	Get_Ct(c,a)	CAT(a,get)((CT)sh_Monitor_Get_Ct(c))

#endif	/* SH_MONITOR */


#define CT_INSTALLEDget(c)	((c)->CT_INSTALLED)
#define CT_HW_CMAPget(c)	((c)->CT_HW_CMAP)
#define CT_VINDEXget(c)		((c)->CT_VINDEX)
#define CT_RAS_NEEDS_BINDINGget(c) ((c)->CT_RAS_NEEDS_BINDING)
#define CT_COLORMAPget(c)       ((c)->CT_COLORMAP)
#define CT_CMAP_GRABget(c)	((c)->CT_CMAP_GRAB)
#define CT_FORCE_LOADget(c) 	((c)->CT_FORCE_LOAD)
/* Convenience Macros. These are not part of the shapes api but make
   life easier for ct utilities */

#define Flavor_Overloaded(f)	((f)->ov_next || (f)->ov_prev)

#define CT_CMAP(ct)    		((ct)->CT_screen->SCR_CMAPS[ct->CT_HW_CMAP])
#define CT_PER_VISUAL_INFO(ct)	(&(ct)->CT_screen->SCR_VISUAL_INFO->vinfo[ct->CT_VINDEX])

#define MAX_CMAP_SIZE 256	/* the max number of entries in a colormap */

#define	_SH_CLASS_CT
#endif	/* _SH_CLASS_CT */
