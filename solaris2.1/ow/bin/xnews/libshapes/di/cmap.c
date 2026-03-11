#ident "@(#)cmap.c	23.12 91/08/29 LIBSHAPES SMI"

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


/****
 *
 *	 @@@   @   @   @@@   @@@@
 *	@      @@ @@  @   @  @   @
 *	@      @ @ @  @@@@@  @@@@
 *	@      @   @  @   @  @
 *	 @@@   @   @  @   @  @
 *
 *	CMAP Object Operators
 *
 ****/
#include "di/shapes.h"
#include "sh_scr_dev.h"
#include "sh_SHAPE.h"		/* needed for sh_RAS.h */
#include "sh_RAS.h"
#include "sh_CMAP.h"
#include "di/cmap.h"
#include "di/sh_SCR.h"
#ifndef NO_SUNVIEW
/*
 * The only files Shapes needs below are cms.h and win_ioctl.h.  All the
 * others are needed for those two files to have all their needs defined.
 */
#include <sys/types.h>
#include <sys/time.h>
#ifdef SYSV
#include <unistd.h>

#include <sys/pixrect.h>
#include <sys/memreg.h>
#include <sys/rect.h>
#include <sys/rectlist.h>
#include <sys/cms.h>
#include <sys/win_screen.h>
#include <sys/win_input.h>
#include <sys/win_ioctl.h>
#else
#include <pixrect/pixrect_hs.h>
#include <pixrect/memreg.h>
#include <sunwindow/rect.h>
#include <sunwindow/rectlist.h>
#include <sunwindow/cms.h>
#include <sunwindow/win_screen.h>
#include <sunwindow/win_input.h>
#include <sunwindow/win_ioctl.h>
#endif
#endif /* NO_SUNVIEW */


#ifndef NO_SUNVIEW
/*
** Bug Workaround: 
**
** The Sunwindows window driver tries to be too smart: if the color values for 
** pixel 0 and pixel size-1 are the same, it changes one of them so that they
** contrast.  This may be fine for Sunview, but it is a completely invalid
** thing to do for OpenWindows.
**
** This routine works around this "bug" by reducing by 1 the blue intensity
** of pixel 0 if the colors are the same.  We choose the blue channel because
** the eye is the least sensitive to blue.
**
** This function is used in the Install_Cmap() function of the various 
** devices which support Sunview Binary Compatibility.
*/

void
sh_adjustcmapseg (cmsch)
struct cmschange *cmsch;

{
    int	size = cmsch->cc_cms.cms_size;

    if (cmsch->cc_map.cm_red[0]   == cmsch->cc_map.cm_red[size-1]   &&
	cmsch->cc_map.cm_green[0] == cmsch->cc_map.cm_green[size-1] &&
	cmsch->cc_map.cm_blue[0]  == cmsch->cc_map.cm_blue[size-1])	{

	/* change the blue for the least visible effect */
	if (cmsch->cc_map.cm_blue[0] > 0)
	    cmsch->cc_map.cm_blue[0]--;
	else
	    cmsch->cc_map.cm_blue[0] = 1;
    }
}
#endif /* NO_SUNVIEW */

/****
 *
 * Create_Cmap(root, input, size)
 * Creates a color map and gives it one reference.
 *
 * Temp_Cmap(root, input, size)
 * Creates a temporary color map (no references)
 *
 * returns:
 *   object ID or NULL on error.
 *
 * notes:
 * Create_Cmap and Temp_Cmap cannot be macro calls on top of
 * Create_Obj and Temp_Obj (like many other Create_XXX operators)
 * because the CMAP object requires three arguments for
 * full initialization (root, input and size). Create_Obj/Temp_Obj
 * allow for only two arguments to be passed to Init_Obj so we
 * must initialize the CMAP_SIZE attribute explicitly during
 * creation. Init_Obj will always invoke the init_cmap routine
 * in this module. RASTER-specific CMAP initialization is done
 * within init_cmap.
 *
 * Note that there is no single generic CMAP implementation.
 * The CMAP object is ALWAYS based on the SCREEN object
 * from which it is derived (the root argument). Each
 * different depth of memory raster has its own generic CMAP
 * implementation on which other CMAP implementations may be based.
 *
 ****/
CMAP
sh_Create_Cmap(root, input, size)
	OBJID	root;
	COL_type input;
	Unsgn16	size;
{
FAST	CMAP	cmap;

        if (!(cmap = (CMAP) New_Obj(CLASS_CMAP, 0)))
	   return (NULL);	/* OOM OK */
	cmap->CMAP_SIZE = size;
	if (cmap = (CMAP) Init_Obj(cmap, root, input))
	   Use_Obj(cmap);
	return (cmap);	/* OOM OK - Returns NULL from Init... */
}

CMAP
sh_Temp_Cmap(root, input, size)
	OBJID	root;
	COL_type input;
	Unsgn16	size;
{
FAST	CMAP	cmap;

        if (!(cmap = (CMAP) New_Obj(CLASS_CMAP, 0)))
	   return (NULL);	/* OOM OK */
	cmap->CMAP_SIZE = size;
	return ((CMAP) Init_Obj(cmap, root, input));	/* OOM OK - Returns
							   NULL from Init... */
}

/****
 *
 * Init_Obj(cmap, root, input)
 * Initialize color map. The ROOT must be a SCREEN.
 *
 * returns:
 *   Object ID of CMAP
 *   NULL on error
 *
 * notes:
 * The implementation of a CMAP object ALWAYS depends on the SCREEN
 * it is associated with. After initializing the CMAP, we change
 * the OBJ_CLASS_TYPE field of the CMAP to be the same as it's
 * SCREEN. If that SCREEN does not use the generic CMAP
 * implementation (the one in this module), a non-generic CMAP
 * initialization routine will be invoked by Init_Obj.
 * Otherwise, Init_Obj just returns. The creation/initialization
 * call tree for a CMAP object looks like:
 *	Create_Cmap/Temp_Cmap
 *	Init_Obj - init_cmap
 *	Init_Obj - device-specific CMAP initialization
 *
 ****/
static CMAP
init_cmap(cmap, root, input)
/*    --needs--			 */
FAST	CMAP	cmap;
	OBJID	root;
	COL_type input;
{
	cmap->CMAP_INPUT = input;
	cmap->CMAP_OUTPUT = COL_RGB;
	if (!cmap->CMAP_SIZE) 
	    cmap->cmap_data = NULL;
	else {
	    int data_size = 3 * cmap->CMAP_SIZE;
	    if (!(cmap->cmap_data = New_Obj(CLASS_CMAP_DATA, data_size))) {
		   Error_Internal(SH_CMAP_CREATE,
			"Install_Cmap: Cannot create color map data.");
		   return (NULL);
	    }
	    memset((caddr_t)cmap->cmap_data, 0, data_size);
        }
	Set_Obj(cmap, OBJ_CLASS_ID, CLASS_CMAP);
	switch (Get_Obj(root, OBJ_BASE))
	  {
	   case CLASS_SCR:
	   cmap->cmap_screen = (SCREEN) root;
	   cmap->cmap_vindex = ((SCREEN)root)->SCR_VINDEX;
	   Set_Obj(cmap, OBJ_CLASS_TYPE, Get_Obj(root, OBJ_CLASS_TYPE));
	   cmap = (CMAP) Init_Obj(cmap, root, input);
	   return (cmap);	/* OOM OK - Returns NULL from Init... */

	   default:
	   Error_Internal(SH_CMAP_ROOT,
			"Init_Cmap: Root must be SCREEN");
bad:	   Destroy_Obj(cmap);
	   return (NULL);
	  }
}


/****
 *
 * Destroy_Cmap(cmap)
 * Destroy color map.
 *
 ****/
static
destroy_cmap(cmap)
/*    --needs--			 */
	CMAP cmap;
{
	if (cmap->cmap_data)
	    Destroy_Obj(cmap->cmap_data);
}

#ifdef	DEBUG
/****
 *
 * Print_Cmap(cmap)
 * Print color map info (not data).
 *
 ****/
static
print_cmap(cmap)
/*    --needs--			 */
	CMAP cmap;
{
	printf("CMAP input ");
	switch (cmap->CMAP_INPUT)
	  {
	   case COL_INDEX: printf("INDEX "); break;
	   case COL_RGB: printf("RGB "); break;
	   case COL_HSV: printf("HSV "); break;
	   default: printf("??? "); break;
	  }
	printf(", output = ");
	switch (cmap->CMAP_OUTPUT)
	  {
	   case COL_INDEX: printf("INDEX "); break;
	   case COL_RGB: printf("RGB "); break;
	   case COL_HSV: printf("HSV "); break;
	   default: printf("??? "); break;
	  }
	printf(", size=%d\n", cmap->CMAP_SIZE);
}

#else	/* DEBUG */
static print_cmap() {}

#endif	/* DEBUG */

/****
 *
 * Get_Cmap(cmap, attr)
 * Get color map attribute.
 *
 * Color map attributes are:
 *   CMAP_INPUT         input color type
 *   CMAP_OUTPUT        output color type
 *   CMAP_SIZE          size of color map
 *   CMAP_DEPTH		depth of color map sample
 *
 ****/
static
get_cmap(cmap, attr)
/*    --needs--			 */
FAST	CMAP	cmap;
	CMAP_attr attr;
{
	switch (attr)
       {
	case CMAP_INPUT: return ((int) cmap->CMAP_INPUT);
	case CMAP_OUTPUT: return ((int) cmap->CMAP_OUTPUT);
	case CMAP_SIZE: return ((int) cmap->CMAP_SIZE);
	case CMAP_IOCTL_INDEX: return 0 ;
	default:
	Error_Internal(SH_CMAP_ATTR, "Get_Cmap: Illegal color map attribute.");
	return (0);
       }
}




/****
 *
 * Remove_Cmap(cm)
 * Remove the given color map.
 *
 ****/
/*ARGSUSED*/
static
remove_cmap(cmap)
/*    --needs--			 */
FAST	CMAP	cmap;
{
}


/****
 *
 * Install_Cmap(cm)
 * 
 * GENERIC devices does not provide colormap installation, so this
 * function is a no-op.  It is the responsibility of any subclass 
 * which has a hardware colormap to override this.
 ****/
/*ARGSUSED*/
static void
install_cmap(cmap)
/*    --needs--			 */
FAST	CMAP	cmap;
{
}


/****
 *
 * Default Dispatch functions for CMAP operations
 * (assumes 1 bit)
 *
 ****/
extern	int	sh_write_cmap8();
extern	int	sh_read_cmap8();
extern	void	sh_set_cmap8();
	
	CLASS_OPER sh_Ops_Cmap[] = {
(CLASS_OPER)	destroy_cmap,
(CLASS_OPER)	init_cmap,
(CLASS_OPER)	get_cmap,
(CLASS_OPER)	sh_set_cmap8,
(CLASS_OPER)	print_cmap,
(CLASS_OPER)	install_cmap,
(CLASS_OPER)	remove_cmap,
(CLASS_OPER)	sh_read_cmap8,
(CLASS_OPER)	sh_write_cmap8,
};
