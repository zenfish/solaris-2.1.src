#ident "@(#)ct.c	1.47 92/01/27 LIBSHAPES_DI SMI"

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
 *	 @@@   @@@@@
 *	@        @
 *	@        @
 *	@        @  
 *	 @@@     @  
 *
 *	Colormap Translation (CT) Object Operators
 *
 ****/
#include "di/shapes.h"
#include "di/sh_SCR.h"
#include "di/sh_WID.h"
#include "sh_scr_dev.h"
#include "sh_RAS.h"
#include "sh_CT.h"
#include "sh_CMAP.h"
#include "sh_mpg.h"
#include "sh_cmap_grab.h"
#include "sh_GLOBAL.h"
#ifdef	SH_USER
#include "sh_palloc.h"
#include "sh_memaccount.h"
#else	/* SH_USER */
#include <palloc/palloc.h>
#include <palloc/memaccount.h>
#endif	/* SH_USER */

void ct_remove_lri();



    /* flag grabbed colormap as installed or not installed */
#ifndef SH_USER

#define	GRAB_INSTALL(ct, cmap)	do {			\
	Grabbedcmap	*infop ;			\
	if (infop = (Grabbedcmap *) Get_Ct((ct), CT_CMAP_GRAB)) {	\
	  sh_cm_lock(infop) ;				\
	  if( !infop->cm_installed ) {			\
	    infop->cm_installed = 1 ;			\
	    infop->cm_cmapnum = (cmap)->cmap_hwindex ;	\
	    infop->cm_ioctlbits = Get_Cmap((cmap), CMAP_IOCTL_INDEX) ;	\
	    infop->cm_load_method = 			\
		(infop->cm_sunwindows_inst_devname[0] != '\0'  &&	\
		 infop->cm_cmapnum == 0  &&		\
		 infop->cm_ioctlbits == 0 &&		\
		 cs_cmapgrab_sunwindows(Get_Ct((ct), CT_COLORMAP)))	\
			? SUNWINDOWS_IOCTL : HW_DEVICE_IOCTL;		\
	  }						\
	  sh_cmapgrab_grab_install(infop, (cmap)) ;	\
	  if (infop->cm_scount == infop->cm_count)	\
		infop->cm_scount = ++infop->cm_count;	\
	  else						\
	    ++infop->cm_count ;				\
	  sh_cm_unlock(infop) ;				\
	}						\
  } while(0) ;

#define	GRAB_UNINSTALL(ct, cmap)	do {			\
	Grabbedcmap	*infop ;			\
	if (infop = (Grabbedcmap *) Get_Ct((ct), CT_CMAP_GRAB)) {	\
	  sh_cm_lock(infop) ;				\
	  infop->cm_installed = 0 ;			\
	  sh_cmapgrab_grab_uninstall(infop, (cmap)) ;	\
	  if (infop->cm_scount == infop->cm_count)	\
		infop->cm_scount = ++infop->cm_count;	\
	  else						\
	    ++infop->cm_count ;				\
	  sh_cm_unlock(infop) ;				\
	}						\
  } while(0) ;

#else

#define	GRAB_INSTALL(ct, cmap)
#define	GRAB_UNINSTALL(ct, cmap)

#endif	/* SH_USER */

/****
 *
 * Create_Ct(scrras, vindex)
 * Creates a ct for the screen that uses the visual index vindex.
 *
 ****/
CT
sh_Create_Ct(scrras, vindex)
    RASTER scrras;
    u_int vindex;
{
	CT		ct;
	VISUAL_INFO 	vinfo;
	PER_VISUAL_INFO	dv;
        int		size;

	vinfo = Get_Raster(scrras, RAS_VISUAL_INFO);
	dv = &vinfo->vinfo[vindex];
	if ((vindex > vinfo->nvinfo) || (vindex < 0))
	  return NULL;

        if (!(ct = (CT) New_Obj(CLASS_CT, 0)))
	   return NULL;

	Set_Obj(ct, OBJ_CLASS_TYPE, Get_Obj(scrras, OBJ_CLASS_TYPE));
	if (ct = (CT) Init_Obj(ct, scrras, vindex))
	   Use_Obj(ct);

        size = ct->CT_screen->SCR_CMAP_SIZE;
	ct->CT_red = (Unsgn8 *)
	  palloc(NULL, sizeof(Unsgn8) * size *
		 (dv->direct ? 6 : 4));
	if (!ct->CT_red)
	  {
           Error_Internal(SH_OBJ_NO_MEM,
                "sh_Create_Ct: Allocation failed, no more memory.");
	   return (NULL);	/* OOM OK */
	  }
	MA_adjust(sh_shapes_family, CLASS_CT + 2,
		sizeof(Unsgn8) * size * (dv->direct ? 6 : 4));
	ct->CT_green = ct->CT_red + sizeof(Unsgn8) * size;
	ct->CT_blue = ct->CT_green + sizeof(Unsgn8) * size;
	ct->CT_allocs = ct->CT_blue + sizeof(Unsgn8) * size;
        
	/* does this vindex require rasters to be bound to ct's? */
	ct->CT_RAS_NEEDS_BINDING =
	  (vinfo->nvinfo > 1) || 	/* more than 1 pg */
	  (dv->number_hwcmaps > 1);	/* more than 1 hw cmap */

	return ct;
}

/*****
 *
 * remove_overload(list,dv)
 *
 * Removes this list from it's overload list
 *
 ****/
static void
remove_overload(list,dv)
    CT_LIST 		list;
    PER_VISUAL_INFO	dv;
{
    CT_LIST ovlist;
    int overloaded = 0;

    if (ovlist = list->ov_next) {
	overloaded = 1;
	ovlist->ov_prev = list->ov_prev;
	if (!Flavor_Overloaded(ovlist)) {
	    ovlist->parent->CT_overloads--;
	    if (ovlist->parent->CT_in_mri)
	      dv->overload_count--;
	}
    }
    if (ovlist = list->ov_prev) {
	overloaded = 1;
	ovlist->ov_next = list->ov_next;
	if (!Flavor_Overloaded(ovlist)) {
	    ovlist->parent->CT_overloads--;
	    if (ovlist->parent->CT_in_mri)
	      dv->overload_count--;
	}
    }
    list->ov_next = NULL;
    list->ov_prev = NULL;
    if (overloaded) {
	list->parent->CT_overloads--;
	if (list->parent->CT_in_mri)
	  dv->overload_count--;
    }
}
/*****
 *
 * insert_overload(new, old,dv)
 *
 * Inserts this new list into an existing old list's overload list
 *
 ****/
static void
insert_overload(new, old,dv)
    CT_LIST 		new, old;
    PER_VISUAL_INFO	dv;
{
    if (!Flavor_Overloaded(new)) {
	new->parent->CT_overloads++;
	if (new->parent->CT_in_mri)
	  dv->overload_count++;
    }

    if (!Flavor_Overloaded(old)) {
	old->parent->CT_overloads++;
	if (old->parent->CT_in_mri)
	  dv->overload_count++;
    }

    new->ov_next = old;
    if (new->ov_prev = old->ov_prev)
      new->ov_prev->ov_next = new;
    old->ov_prev = new;
}

#ifdef DEBUG
int
ct_check(ct)
    CT ct;
{
    /* Checks that all the nodes in the ct's lists really belong to this ct
     */

    CT_LIST 		list;
    CT_NODE 		node;
    int 		ovs;

    for( ovs=0, list = ct->CT_share; list ; list = list->next) {
	MPG mpg0;
	if (Flavor_Overloaded(list)) 
	    ovs++;
	if (list->list)
	  mpg0 = Get_Raster(list->list->ras, RAS_MPG);
	for (node = list->list; node; node = node->next) {
	    MPG mpg = Get_Raster(node->ras,RAS_MPG);
            if (mpg && mpg0) {
	        if ((mpg->ct != ct) ||
		    (mpg->wid != mpg0->wid) ||
		    (mpg->flavor != mpg0->flavor)) {
		    printf("Mpg mismatch for raster bound to ct\n");
		    return 0;
		}
	    }
	}
    }
    if (ovs != ct->CT_overloads) {
	printf("Overloads count incorrect.\n");
	return 0;
    }
    {
	/* Check that the overload_count in the lri */
	CT pct;
	int count = 0;
	PER_VISUAL_INFO dv = CT_PER_VISUAL_INFO(ct);
	
	for (pct = dv->lri; pct; pct = pct->CT_mri)
	  count += pct->CT_overloads;
	if (count != dv->overload_count) {
	    printf("mri list overload count incorrect\n");
	    return 0;
	}
    }
    for (node = ct->CT_unique; node; node = node->next) {
	MPG mpg = Get_Raster(node->ras,RAS_MPG);
	if (mpg) {
	    if ((mpg->visual_index != ct->CT_VINDEX) ||
	        (mpg->ct != ct)) {
		printf("Mpg mismatch for unique wid raster bound to ct\n");
	        return 0;
	    }
	}
    }

    return 1;
}
#endif /* DEBUG*/

/****
 *
 * Destroy_Ct(ct)
 * Destroys the ct object.
 *
 ****/
static void
destroy_ct(ct)
     CT ct;
{
    CT_LIST list, nextlist;
    CT_NODE node, nextnode;

    assert(ct_check(ct));

    /*
      If there are any back pointers, i.e. the share or unique lists are not
      empty and we would have to free the nodes.
      */
    
    /* Check for dangling entries */
    for ( list = ct->CT_share; list; list = nextlist) {
	remove_overload(list,CT_PER_VISUAL_INFO(ct));
	if (list->list) {
	    Error_Internal(SH_CT_DESTROY,"CT is not Empty");
	    for (node = list->list; node ; node = nextnode) {
		MPG mpg = Get_Raster(node->ras, RAS_MPG);
		if (mpg) mpg->ct = NULL;
		nextnode = node->next;
		MA_adjust(sh_shapes_family, CLASS_CT + 2,
			- sizeof(node));
		pfree(node);
	    }
	}

	nextlist = list->next;
	MA_adjust(sh_shapes_family, CLASS_CT + 2 ,
		- sizeof(list));
	pfree(list);
    }
    if (ct->CT_unique) {
	Error_Internal(SH_CT_DESTROY,"CT unique list is not Empty");	
	for (node = ct->CT_unique; node; node = nextnode) {
	    MPG mpg = Get_Raster(node->ras, RAS_MPG);	    
	    if (mpg) mpg->ct = NULL;
	    nextnode = node->next;
	    MA_adjust(sh_shapes_family, CLASS_CT + 2 ,
		- sizeof(node));
	    pfree(node);
	}
    }

    /* make sure no longer in list of installed cmaps */
    ct_remove_lri(ct, CT_PER_VISUAL_INFO(ct));

    if (ct->CT_red) {
	MA_adjust(sh_shapes_family, CLASS_CT + 2 ,
		sizeof(Unsgn8) * ct->CT_screen->SCR_CMAP_SIZE 
		* (ct->CT_screen->SCR_VISUAL_INFO->vinfo->direct ? -6 : -4));
	pfree(ct->CT_red);
    }

#ifndef SH_USER
    /* if colormap is grabbed, ungrab it */

    while ( Get_Ct(ct, CT_CMAP_GRAB) )  /* ungrab until clientcnt reaches 0 */
	Cmap_Grab_Ct(ct,1,0) ;	/* pass arbitrary value for flag argument */
#endif /* ~SH_USER */
}

/****
 *
 * Init_Obj(ct, scrras, vindex)
 * Initialize ct.
 *
 * returns:
 *   Object ID of CT
 *   NULL on error
 *
 ****/
static CT
init_ct(ct, scrras, vindex)
/*    --needs--			 */
FAST	CT	ct;
	RASTER	scrras;
	int	vindex;
{

    SCREEN	scr;
    MPG		mpg = Get_Raster(scrras, RAS_MPG);
    int		old_vindex;

    if (mpg) {
	old_vindex = mpg->visual_index;
	Set_Raster(scrras, RAS_VISUAL_INDEX, vindex);
	scr = scrras->ras_screen;
	Set_Raster(scrras, RAS_VISUAL_INDEX, old_vindex);
    } else
      scr = scrras->ras_screen;

    ct->CT_HW_CMAP = 0;
    ct->CT_overloads = 0;
    ct->CT_INSTALLED = 0;
    ct->CT_VINDEX = vindex;
    ct->CT_share = NULL;
    ct->CT_unique = NULL;
    ct->CT_mri = NULL;
    ct->CT_lri = NULL;
    ct->CT_screen = scr;
    ct->CT_red = NULL;
    ct->CT_CMAP_GRAB = NULL;
    ct->CT_COLORMAP = NULL;
    ct->CT_in_mri = 0;
    return ct;
}

/******
 *
 *  Get_Ct(ct,attr)
 *  Gets attributes
 *
 *******/
/*ARGSUSED*/
static void
get_ct(ct,attr)
    CT ct;
    int attr;
{
}

/******
 *
 *  Set_Ct(ct,attr,value)
 *  Sets attributes
 *
 *******/
static void
set_ct(ct, attr, value)
     CT ct;
     int attr;
     int value;
{

    CT_LIST list;
    CT_NODE node;

    assert(ct_check(ct));

    switch (attr) {

    case CT_HW_CMAP:
	/* This code may be specialized by an implementation that allocates
	   cmaps through the driver.*/
	
	ct->CT_HW_CMAP = value;
	/* Go through all rasters that share wids
	   and do one operation per flavor */

	if (ct->CT_INSTALLED) {
	    for (list=ct->CT_share; list != NULL; list = list->next) 
	      if (list->list) 
		for(node = list->list; node != NULL; node = node->next) {
		    node->ras->RAS_CMAP =
		      node->ras->ras_screen->SCR_CMAPS[value];
		}

	    /* Now do all the unique wid folks */
	    for (node=ct->CT_unique; node != NULL; node = node->next)
	      node->ras->RAS_CMAP = node->ras->ras_screen->SCR_CMAPS[value];
	}
	break;

    case CT_COLORMAP:
	ct->CT_COLORMAP = (void *) value;
	break;

    case CT_FORCE_LOAD:
	ct->CT_FORCE_LOAD = value;
	break;
    }
}

/**********
 *
 * Print_Ct(ct)
 *
 *********/
static void
print_ct(ct)
    CT ct;
{
    CT_LIST list;
    CT_NODE node;

    printf("CT %x\n",ct);
    printf("CT_INSTALLED %d, CT_HW_CMAP %d\n",ct->CT_INSTALLED, ct->CT_HW_CMAP);
    printf("CT_VINDEX %d, CT_screen %x\n",ct->CT_VINDEX, ct->CT_screen);
    printf("CT_cmap_grab %x\n",ct->CT_CMAP_GRAB);
    printf("CT_mri %x, CT_lri %x",ct->CT_mri, ct->CT_lri);
    printf("CT_share\n");
    for (list = ct->CT_share; list; list = list->next) {
	for (node = list->list; node; node = node->next) {
	    printf("ras %x \n", node->ras);
	}
    }
    printf("CT_unique\n");
    for (node = ct->CT_unique; node; node = node->next) {
	printf("ras %x\n", node->ras);
    }
}

/*******
 *
 * ct_remove_lri(ct,dv);
 * Utility to remove a ct from the mri list. 
 *
 ********/
void
ct_remove_lri(ct,dv)
    CT 			ct;
    PER_VISUAL_INFO	dv;
{
    CT old_mri, old_lri;

    /* disconnect from neighbors in doubly linked list */
    if (old_lri = ct->CT_lri)
      old_lri->CT_mri = ct->CT_mri;
    if (old_mri = ct->CT_mri)
      old_mri->CT_lri = ct->CT_lri;
    ct->CT_mri = NULL;
    ct->CT_lri = NULL;

    /* update head or tail of the list (if necessary) */
    if (dv->mri == ct)
      dv->mri = old_lri;
    if (dv->lri == ct)
      dv->lri = old_mri;

    if (ct->CT_in_mri) {
	dv->overload_count -= ct->CT_overloads;
	ct->CT_in_mri = 0;
    }
}

void
ct_insert_lri(ct, dv)
    CT ct;
    PER_VISUAL_INFO	dv;
{
    ct->CT_lri = dv->mri;
    if (dv->mri)
      (dv->mri)->CT_mri = ct;
    ct->CT_mri = NULL;
    dv->mri = ct;
    if (dv->lri == NULL)
      dv->lri = ct;
    assert(ct->CT_in_mri==0);	/* insert_lri inconsistent with CT_in_mri */
    ct->CT_in_mri = 1;
    dv->overload_count += ct->CT_overloads;
}

/********
 *
 * ct_notify_rasters(ct)
 * performs the GLOBAL_CT_CANVAS_NOTIFY callback for each raster
 *
 ********/
void
ct_notify_rasters(ct)
    CT ct;
{
    void    (*notify_proc)() = Get_Global(GLOBAL_CT_CANVAS_NOTIFY);
    void    *colormap = Get_Ct(ct, CT_COLORMAP);
    CT_NODE node;
    CT_LIST list;

    /* No notification if server callback info not present */
    if (!notify_proc || !colormap)
	return;

    /* Single hw cmap case: notify only once */
    if (!Get_Ct(ct, CT_RAS_NEEDS_BINDING)) {
        notify_proc(ct, colormap, NULL);
	return;
    }

    /* Multiple hw cmap case: notify for each raster */
    
    /* Notify shared wid rasters */
    for (list = ct->CT_share; list; list = list->next)
        for (node = list->list; node; node = node->next)
	    if (node->canvas)
	        notify_proc(ct, colormap, node->canvas);

    /* Notify unique wid rasters */
    for (node = ct->CT_unique; node; node = node->next)
	if (node->canvas)
	    notify_proc(ct, colormap, node->canvas);
}
 
/*********
 *
 * load_hw_cmap(ct)
 *
 * Loads the ct data into it's assigned hardware colormap.
 *
 ********/
static void
load_hw_cmap(ct)
    CT ct;
{
    CMAP 				cmap;
    CMAP_RGB_UNPACKED_MASKED_DATA	data;
    int					winfd_save;
    SCREEN				scr = ct->CT_screen;
    
    /* transfer data from ct to the CMAP object */
    cmap = ct->CT_screen->SCR_CMAPS[ct->CT_HW_CMAP];
    data.red = ct->CT_red;
    data.green = ct->CT_green;
    data.blue = ct->CT_blue;
    data.allocs = ct->CT_allocs;
    data.count = cmap->CMAP_SIZE;
    data.index = 0;
    Write_Cmap(cmap,&data,CMAP_UNPACKED_MASKED_RGB);

    /* 
    ** HACK: when using Sunview binary compatibility, there are some cases
    ** where we want to definitely, positively load the colormap--no ifs, ands, 
    ** or buts--and we don't want Sunview to preempt us.  When the cursor is
    ** on another screen, Sunview decides to be cute and to not load the hardware.
    ** So here we temporarily disable Sunview mode and go directly to the hardware.
    */
    if (ct->CT_FORCE_LOAD) {
	winfd_save = Get_Screen(scr, SCR_WIN_FD);

	/* disable Sunview by zonking the fd */
	Set_Screen(scr, SCR_WIN_FD, -1);	
    }

    /*
    ** load data from CMAP into hardware or the Sunwindows window driver.
    **
    ** Note: the term "install" here is an archaic misnomer.
    */
    Install_Cmap(cmap);

    if (ct->CT_FORCE_LOAD) {
	/* restore the fd */
	Set_Screen(scr, SCR_WIN_FD, winfd_save); 
    }

    /* notify server level of hardware colormap update */
    if (Get_Global(GLOBAL_CT_LOAD_NOTIFY))
      Get_Global(GLOBAL_CT_LOAD_NOTIFY)(ct, Get_Ct(ct, CT_COLORMAP), cmap);

}

/*****
 * ct_uninstall_overload_partners(ct)
 * Makes all ct's that are overload partners of all lists  of this ct
 * uninstalled
 *****/
void
ct_uninstall_overload_partners(ct)
    CT		ct;
{
    CT_LIST 	list, l;
    CT		partner;
    Grabbedcmap	*infop ;

    if (ct->CT_overloads > 0) {
	for (list = ct->CT_share; list; list=list->next)
	  if (Flavor_Overloaded(list)) {
	      for (l = list->ov_next; l ; l=l->ov_next) {
		  partner = l->parent;
		  if (partner->CT_INSTALLED) {
		      CT_CMAP(partner)->cmap_hwcount--;
		      partner->CT_INSTALLED = 0;
		      ct_notify_rasters(partner);
		      GRAB_UNINSTALL(partner, CT_CMAP(partner)) ;
		  }
	      }
	      for (l = list->ov_prev; l ; l=l->ov_prev) {
		  partner = l->parent;
		  if (partner->CT_INSTALLED) {
		      CT_CMAP(partner)->cmap_hwcount--;
		      partner->CT_INSTALLED = 0;
		      ct_notify_rasters(partner);
		      GRAB_UNINSTALL(partner, CT_CMAP(partner)) ;
		  }
	      }
	  }
    }
}
/*******
 *
 * Install_Ct(ct)
 *
 * Places the ct at the head of the most recently installed list (mri)
 * If the ct was uninstalled prior to this call then we choose a hardware
 * colormap and install the cmap there.
 * 
 * This routine may be specialized if all hardware colormaps on a visual are
 * not sequentially allocated from zero.
 *
 *******/
static void
install_ct(ct)
    CT ct;
{
    PER_VISUAL_INFO	dv = CT_PER_VISUAL_INFO(ct);
    CMAP		cmap;
    CMAP 		*pcmap;
    CT			bumped;
    u_int 		cmap_index;
    Grabbedcmap		*infop ;

    
    assert(ct_check(ct));

    /* Make a quick exit if we're already the most recently installed ct */
    if (ct->CT_INSTALLED && ct == dv->mri)
      return;

    /* make most recently installed by moving to head of installed list */
    ct_remove_lri(ct,dv);
    ct_insert_lri(ct,dv);

    if (!ct->CT_INSTALLED) {

	/* Choose the next hw cmap and install it there
	   if there is an unused hardware map we grab it or we bump out the
	   least recently installed cmap and usurp its hw cmap. 
	   */
	cmap = NULL;
	pcmap = ct->CT_screen->SCR_CMAPS;

	/* See if there is an unused hardware cmap;
	   This next statement should be specialized if hardware cmaps
	   are not sequenced but handed out by the driver */
	for (cmap_index=0; cmap_index < dv->number_hwcmaps && 
			   pcmap[cmap_index]->cmap_hwcount > 0; cmap_index++);
	if (cmap_index < dv->number_hwcmaps) {
	    /* We found one */
	    cmap = pcmap[cmap_index];
	}

	if (!cmap) {
	    /* We will have to use the least recently installed cmap
	       that actually has a hardware cmap.
	       */
	    for (bumped=dv->lri; bumped && !bumped->CT_INSTALLED;
		 bumped = bumped->CT_mri);
	    if (bumped) {
		bumped->CT_INSTALLED = 0;
		ct_notify_rasters(bumped);
		cmap_index = bumped->CT_HW_CMAP;
		cmap = pcmap[cmap_index];
		GRAB_UNINSTALL(bumped, cmap) ;
		--cmap->cmap_hwcount;
	    } else {
		Error_Internal(SH_CT_INSTALL,
			       "HWCMAP not found");
		return;
	    }
	}

	/* at this point, we've found a hw cmap */
	assert(cmap);

	/* assign this hw cmap to the ct */
	Set_Ct(ct, CT_HW_CMAP, cmap_index);
	++cmap->cmap_hwcount;

        /* load values into this hw cmap */
#ifndef SH_NO_SMC
	Load_Cmap_Ct(ct);
#else /*SH_NO_SMC*/
        load_hw_cmap(ct);
#endif /*SH_NO_SMC*/
	/* mark as installed */
        ct->CT_INSTALLED = 1;

	/* send out ColormapNotify event(s) */
        ct_notify_rasters(ct);

        /* Make sure overload partners are bumped */
	ct_uninstall_overload_partners(ct);

	GRAB_INSTALL(ct, cmap) ; /* don't tell cmap grabber client that the
				  * map is installed, untill all others have
				  * been uninstalled
				  */

    }

    assert(ct->CT_INSTALLED);
}

/*********
 *
 * Uninstall_Ct(ct)
 *
 * Sets a ct's install flag to 0. If the ct had been installed it tries to
 * pass on the installed flag to another installed one which doesn't have a 
 * hardware colormap.
 *
 *********/
static void
uninstall_ct(ct)
    CT ct;
{
    PER_VISUAL_INFO	dv = CT_PER_VISUAL_INFO(ct);
    CMAP		cmap;
    CT			bumped;
    Grabbedcmap		*infop ;

    assert(ct_check(ct));

    /* remove from list of explicitly installed cts */
    ct_remove_lri(ct, dv);

    /* do nothing more if ct was already uninstalled */
    if (!ct->CT_INSTALLED)
        return;

    ct->CT_INSTALLED = 0;
    ct_notify_rasters(ct);

    cmap = ct->CT_screen->SCR_CMAPS[ct->CT_HW_CMAP];

    /* colormap-grabber */
    GRAB_UNINSTALL(ct, cmap) ;
    
    /* If this ct was the last one on this
       hardware cmap then look at all the supposedly installed ct's and
       install the cmap of the most recently installed one that has been
       bumped */
    --cmap->cmap_hwcount;	/* Decrement the count on this hw */
    if (cmap->cmap_hwcount==0) {
	for (bumped = dv->mri; bumped && bumped->CT_INSTALLED;
	     bumped = bumped->CT_lri);
	if (bumped) {
	    /* We found one that's not installed */
	    Grabbedcmap     *infop ;

	    ++cmap->cmap_hwcount;
	    bumped->CT_INSTALLED = 1;
	    ct_notify_rasters(bumped);
	    ct_uninstall_overload_partners(bumped);
	    if (bumped->CT_HW_CMAP != ct->CT_HW_CMAP) {
	        /* 
		** Cause the wid luts to be set for this cmap 
		** to hw cmap that has been freed.
		*/
	        Set_Ct(bumped, CT_HW_CMAP, ct->CT_HW_CMAP);
	    }
	    if (infop = (Grabbedcmap *) Get_Ct(bumped, CT_CMAP_GRAB)) {
		void *dummy;

		sh_cm_lock(infop) ;
		if((infop->cm_scount != infop->cm_count) ||
		    (infop->cm_clientype == 0)) {
			sync_ct(bumped, &dummy, &dummy, &dummy, &dummy);
			++infop->cm_count;	/* bump cm_count so a future
						 * call from cs_cmapgrab_sync
						 * will still pick up changes
						 * into the X11 colormap
						 */
		}
	    }
#ifndef SH_NO_SMC
	    Load_Cmap_Ct(bumped);
#else /*SH_NO_SMC*/
	    load_hw_cmap(bumped);
#endif /*SH_NO_SMC*/
	    if (infop) {
		GRAB_INSTALL(bumped, cmap);
		sh_cm_unlock(infop);
	    }
        }
    }
}

/****
 *
 * Load_Ct(ct,r,g,b,alloc)
 *
 * the ct is installed, write data to the CMAP object associated with the ct's
 * hardware cmap index
 *
 * Keeps the values for future installs
 ****/
static void
load_ct(ct,r,g,b,alloc)
    CT 		ct;
    Unsgn8	*r,*g,*b;
    Unsgn8	*alloc;
{
    
    Grabbedcmap		*infop ;
    SCREEN		screen = ct->CT_screen;
    int			nrgb = screen->SCR_CMAP_SIZE;
    PER_VISUAL_INFO	dv = CT_PER_VISUAL_INFO(ct);
    int			direct = dv->direct;

    assert(ct_check(ct));

    xnewscopy(ct->CT_red,    r,     nrgb * sizeof(Unsgn8));
    xnewscopy(ct->CT_green,  g,     nrgb * sizeof(Unsgn8));
    xnewscopy(ct->CT_blue,   b,     nrgb * sizeof(Unsgn8));
    xnewscopy(ct->CT_allocs, alloc, nrgb * sizeof(Unsgn8) * (direct ? 3 : 1));

#ifndef SH_USER
    if( infop = (Grabbedcmap *) Get_Ct(ct,CT_CMAP_GRAB) ) {
	sh_cm_lock(infop) ;
    }
#endif	/* ~SH_USER */

    if (ct->CT_INSTALLED) 
#ifndef SH_NO_SMC
	Load_Cmap_Ct(ct);
#else /*SH_NO_SMC*/
	load_hw_cmap(ct);
#endif /*SH_NO_SMC*/

#ifndef SH_USER
    if(infop) {
	  sh_cmapgrab_grab_load(infop, ct->CT_screen->SCR_CMAPS[ct->CT_HW_CMAP],
		r,g,b,nrgb) ;
	  sh_cm_unlock(infop) ;
      }
#endif	/* ~SH_USER */
}
    
/********************************
 * Utilities used in bind_raster
 *
 * ct_find_raster finds which list a raster resides in.
 * It returns the list insertion point, list pointer, node insertion point and
 * node pointer. This allows the calling routine to do list maintainence
 * without the need for a doubly linked list.
 *
 *********************************/
static void
ct_find_raster(ct, ras, pins_list, plist, pinsertion, pfound)
     CT 	ct;
     RASTER  	ras;
     CT_LIST 	*pins_list, *plist;	/* Pointers specify where to return */
     CT_NODE 	*pinsertion, *pfound;	/* values */
{
    
    CT_LIST ins_list, list;		/* Cache the return values for */
    CT_NODE insertion, found;		/* register usage */	

    MPG mpg = Get_Raster(ras, RAS_MPG);
    
    list = NULL;
    insertion = NULL;
    found = NULL;
    ins_list = NULL;
    
    if (mpg && mpg->wid && Get_Wid(mpg->wid,WID_UNIQUE)) {
	/* Look in the unique list */
	found = ct->CT_unique;
	if (found && (found->ras != ras)) {
	    /* If we're not at the first node then look at the rest */
	    insertion = found;
	    found = found->next;
	    while (found && (found->ras != ras)) {
		insertion = found;
		found = found->next;
	    }
	}
    } else {

	ins_list = NULL;
	list = ct->CT_share;

	/* First look for a list of the same flavor as the raster */
	while(list) {
	    MPG lmpg = Get_Raster(list->list->ras,RAS_MPG);
	    if (!mpg || (lmpg->flavor == mpg->flavor)) {
		found = list->list;
		insertion = NULL;
		/* Found at head of list ? */
		if (found->ras == ras) break;
		/* Otherwise check rest of list */
		insertion = found;
		found = found->next;
		while(found && (found->ras != ras)) {
		    insertion = found;
		    found = found->next;
		}
		break;
	    }
	    ins_list = list;
	    list = list->next;
	}
    }

    *pins_list = ins_list;
    *plist = list;
    *pfound = found;
    *pinsertion = insertion;

}

CT_TYPE
ct_add_raster(ct, ras, canvas, new_node, new_list)
    CT ct;
    RASTER ras;
    void *canvas;
    CT_NODE *new_node;
    CT_LIST *new_list;
{
    /* Add this raster to the appropriate list */
    
    CT_NODE
      found,		/* Node that was found for insertion */
      insertion,	/* Insertion point where found_node was found */
      new;		/* New node to insert */
    
    CT_LIST
      ins_list,		/* Predecessor to where list was found */
      list;		/* List node where we're inserting */
    
    CT_TYPE ret;	/* returned value */
    
    MPG mpg;
    
    /* First find either the right insertion point or that we already
       have this raster */
    ct_find_raster(ct, ras, &ins_list, &list, &insertion, &found);
    
    if (found) {
	/* Already added */
	*new_node = found;
	*new_list = list;
	return CT_FOUND;
    }
    
    new = (CT_NODE) palloc(NULL, sizeof (struct ct_node));
    if (!new)
    {
      Error_Internal(SH_OBJ_NO_MEM,
          "ct_add_raster: Allocation failed, no more memory.");
    return (NULL);	/* OOM OK */
    }
    MA_adjust(sh_shapes_family, CLASS_CT + 2,
   		sizeof (struct ct_node));
    *new_node = new;
    *new_list = list;
    new->ras = ras;
    new->canvas = canvas;
    mpg = Get_Raster(ras, RAS_MPG);
    
    /* Do list insertion */
    if (mpg && mpg->wid && Get_Wid(mpg->wid,WID_UNIQUE)) {
	new->next = ct->CT_unique;	
	ct->CT_unique = new;
	ret = CT_UNIQUE;
    }
    else if (insertion) {
	/* We have an insertion point but haven't found the raster */
	new->next = insertion->next;
	insertion->next = new;
	ret = CT_INSERTED;
    } else {
	/* We need to add a new flavor to the ct */
	list = (CT_LIST) palloc(NULL, sizeof (struct ct_list));
        if (!list)
        {
           Error_Internal(SH_OBJ_NO_MEM,
              "ct_add_raster: Allocation failed, no more memory.");
            return (NULL);	/* OOM OK */
        }
        MA_adjust(sh_shapes_family, CLASS_CT + 2,
	    sizeof (struct ct_list));
	*new_list = list;
	list->parent = ct;
	list->next = NULL;
	list->ov_next = NULL;
	list->ov_prev = NULL;
	list->next = ct->CT_share;
	ct->CT_share = list;
	new->next = NULL;
	list->list = new;
	ret = CT_NEW;
    }
    return ret;
}

/*****
 *
 *  overload_ct(skipct, ctlist, flavor, over_overload, retnode, retlist)
 *
 *  Searches this list from ctlist (going from this passed-in ctlist through the
 *  more recently installed (mri) links) for a node with the same flavor
 *  as that passed in while skipping skipct.
 *
 *  over_overload = 1 ==>  will accept nodes that are already overloaded
 *
 *  Returns 1 if a node is found and 0 if it isn't.
 *
 *  If found the node's address is passed in retnode and the list in retlist
 *****/
static int
overload_ct(skipct, ctlist, flavor, over_overload, retnode, retlist)
    CT		skipct;
    CT 		ctlist;
    int 	flavor;
    int		over_overload;
    CT_NODE 	*retnode;
    CT_LIST	*retlist;
{
    CT 			ct;
    CT_LIST 		list;
    CT_NODE 		node;

    if (ctlist) { 
	for (ct=ctlist; ct ; ct = ct->CT_mri) {
	    if (ct == skipct) continue;
	    for (list = ct->CT_share; list; list = list->next) {
		if (over_overload || !Flavor_Overloaded(list)) {
		    node = list->list;
		    if (node) {
			MPG nmpg = Get_Raster(node->ras, RAS_MPG);
			if (!nmpg || (nmpg->flavor == flavor)) {
			    *retnode = node;
			    *retlist = list;
			    return 1;
			}
		    }
		}
	    }
	}
    }
    return 0;
}
/******
 * Bind_Raster_Ct(ct,ras,cv)
 *
 * binds a raster to a ct.  If a shared list already exists with the same
 * flavor as this raster then insert the raster into that list. Otherwise
 * create a new list.
 *
 * If the raster has a unique wid then it goes in the CT_unique list.
 *
 * If the bind was successful return non-zero otherwise return zero.
 *
 ******/
static int
bind_raster_ct(ct,ras,cv)
    CT ct;
    RASTER ras;
    void *cv;
{

    CT_NODE 		new;
    CT_LIST		list;
    MPG 		mpg, ctmpg;
    WID 		old_wid, new_wid;
    PER_VISUAL_INFO 	dv = CT_PER_VISUAL_INFO(ct);
    int			has_mhc;

    mpg = Get_Raster(ras, RAS_MPG);
    
    if (mpg) {
	assert(mpg->ct == NULL);
	mpg->ct = ct;
	old_wid = mpg->wid;
    }
    has_mhc = dv->number_hwcmaps > 1;

    switch (ct_add_raster(ct, ras, cv, &new, &list)) {
		
      case CT_INSERTED:  
	/* We have to give this raster the ct's wid */
	ctmpg = Get_Raster(list->list->ras, RAS_MPG);
	if (ctmpg && has_mhc) 
	  Assign_Obj(&mpg->wid, ctmpg->wid);
	break;
		
      case CT_NEW:
	/* This is first raster of this flavor so we have to create a
	   non-default wid for it */
	if (mpg && has_mhc) {
	    new_wid = Create_Wid(ct->CT_screen, mpg->plane_group, 1);
	    if (new_wid) {
		Destroy_Wid(mpg->wid);
		mpg->wid = new_wid;
	    } else {
		CT_NODE		sh_node;
		CT_LIST		sh_list;
	    
		/*The search strategy is to try to find a ct with the same
		  flavor. If that doesn't work then try to find one of the
		  same flavor while considering those that are already
		  overloaded */

		if (overload_ct(ct, dv->lri,
				mpg->flavor, 0, &sh_node, &sh_list) ||
		    overload_ct(ct, dv->lri,
				mpg->flavor, 1, &sh_node, &sh_list)) {
		    /* An existing wid is found, overload it */
		    MPG shared_mpg = Get_Raster(sh_node->ras, RAS_MPG);
		    Assign_Obj(&mpg->wid, shared_mpg->wid);
		    /* Link this list into the overload list */
		    insert_overload(list, sh_list, dv);
		} else {
		    Force_Overload_Ct(ct);
		    new_wid = Create_Wid(ct->CT_screen, mpg->plane_group, 1);
		    if (new_wid) {
			Destroy_Wid(mpg->wid);
			mpg->wid = new_wid;
		    } else {
			/* Remove the newly added raster because it
			   doesn't have a wid */
			Unbind_Raster_Ct(ct,ras);
			return 0;
		    }
		}
	    }
	    /* Since this is the first usage of this wid we must set the lut */
	    Set_Ct(ct, CT_HW_CMAP, ct->CT_HW_CMAP);
	}
	break;
    }
    if (mpg && has_mhc && (mpg->wid != old_wid) &&
	Get_Global(GLOBAL_RAS_MPG_PREP))
      Get_Global(GLOBAL_RAS_MPG_PREP)(new->canvas);
    assert(ct_check(ct));
    return 1;
}
    
/*****
 *
 *  Unbind_Raster(ct,ras)
 *
 *  If this raster is in one of the ct's lists it is removed.
 *
 *****/
static void *
unbind_raster_ct(ct, ras)
     CT ct;
     RASTER ras;
{
    CT_NODE
      found,			/* Node that raster was found in */
    insertion;			/* Insertion point where raster was found */
    
    
    CT_LIST
      list_ins,			/* Insertion point where list was found */
    list;			/* List node where raster was found */

    void 	*cv = NULL;	/* Returned canvas */

    MPG		mpg = Get_Raster(ras, RAS_MPG);

    if (!ras || (mpg && (mpg->ct != ct)))
      return NULL;
    
    ct_find_raster(ct, ras, &list_ins, &list, &insertion, &found);
    assert(found); /* System is corrupt if this node isn't found */
    cv = found->canvas;
    /* Remove it from the list or remove the list itself */
    if (insertion) {
	insertion->next = found->next;
    } else if (mpg && mpg->wid && Get_Wid(mpg->wid,WID_UNIQUE)) {
	/* We're at the head of the unique list */
	ct->CT_unique = found->next;
    } else if (list) {
	list->list = found->next;
	if (list->list == NULL) {
	    /* Since this list is history, remove the overload */
	    remove_overload(list,CT_PER_VISUAL_INFO(ct));
	    /* Remove the list itself */
	    if (list_ins) {
		list_ins->next = list->next;
	    } else {
		ct->CT_share = list->next;
	    }
            MA_adjust(sh_shapes_family, CLASS_CT + 2,
		- sizeof(list));
	    pfree(list);
	}
    } else
      assert(0);		/* Should never reach here */
    MA_adjust(sh_shapes_family, CLASS_CT + 2,
	- sizeof(found));
    pfree(found);
    if (mpg) mpg->ct = NULL;

    return cv;
}
/*****
 *
 * Release_Overload(ct)
 *
 * This operator is called with any ct. It goes through the
 * installed list starting from the  most recently installed moving to the
 * less recently installed nodes.
 *
 * It looks for lists of nodes that have been overloaded, when it finds one,
 * it allocates a new wid and assigns it to all the rasters in the list and
 * marks it as not overloaded. It then removes that list from the overload
 * list.
 *
 * Note, it only makes sense to call this from an mpg ct.
 *
 *
 ****/
static void
release_overload_ct(ct)
    CT ct;
{
    PER_VISUAL_INFO	dv = CT_PER_VISUAL_INFO(ct);
    CT			ctlist;
    CT_LIST		share;
    CT_NODE		node;
    WID			wid;
    MPG			mpg;

    for (ctlist = dv->mri; ctlist; ctlist = ctlist->CT_lri) {
	for (share = ctlist->CT_share; share; share = share->next) {
	    if (Flavor_Overloaded(share)) {
		node = share->list;
		if (node) {
		    /* First node is special because all shapes object
		       start off with one refernce (Use_Obj() called in create
		       function). Also we only create the wid once and then
		       make a reference to it from all rasters in the flavor */
		    mpg = Get_Raster(node->ras, RAS_MPG);
		    if (!(wid =
			  Create_Wid(ct->CT_screen, mpg->plane_group, 1))) {
			/* We're out of wid's so quit */
			return;
		    }
		    Destroy_Wid(mpg->wid);
		    mpg->wid = wid;
		    if (Get_Global(GLOBAL_RAS_MPG_PREP))
		      Get_Global(GLOBAL_RAS_MPG_PREP)(node->canvas);
		    for (node = node->next; node; node = node->next) {
			mpg = Get_Raster(node->ras, RAS_MPG);
			Assign_Obj(&mpg->wid,wid);
			if (Get_Global(GLOBAL_RAS_MPG_PREP))
			  Get_Global(GLOBAL_RAS_MPG_PREP)(node->canvas);
		    }
		}
		remove_overload(share,dv);
	    }
	}
	Set_Ct(ctlist, CT_HW_CMAP, ctlist->CT_HW_CMAP);
    }
}

/*****
 *
 *  Force_Overload_Ct(ct)
 *
 *
 *  This operator returns 1 if it gives up a wid and 0 otherwise.
 *  It first traverses the installed list to find a
 *  non-overloaded ct from which it can steal the wid.
 *
 *  
 *  Note, it only makes sense to call this for an mpg ct.
 *  
 *
 ******/
static int
force_overload_ct(ct)
    CT ct;
{
    PER_VISUAL_INFO	dv = CT_PER_VISUAL_INFO(ct);
    CT			p_ct;		/* previously installed ct */
    CT_LIST		p_list;		/* flavor list in pct 	   */  
    CT_NODE		p_node;		/* Node in p_list	*/
    MPG			p_mpg;		/* MPG for p_ras */

    CT_LIST		o_list;		/* flavor list in overload ct */
    CT_NODE		o_node;		/* node in overload ct */
    MPG			o_mpg;		/* An mpg from a raster in o_node */	

    for (p_ct = dv->lri; p_ct ; p_ct = p_ct->CT_mri) {
	for (p_list = p_ct->CT_share; p_list; p_list = p_list->next) {
	    if (!Flavor_Overloaded(p_list)) {
		p_mpg = Get_Raster(p_list->list->ras, RAS_MPG);

		if (overload_ct(p_ct, dv->lri,
				p_mpg->flavor, 0, &o_node, &o_list) ||
		    overload_ct(p_ct, dv->lri,
				p_mpg->flavor, 1,  &o_node, &o_list)) {
		    o_mpg = Get_Raster(o_node->ras, RAS_MPG);
		    insert_overload(p_list, o_list, dv);

		    /* Set up all the newly overloaded rasters with
		       their new wid */
		    for (p_node = p_list->list; p_node; p_node = p_node->next){
			p_mpg = Get_Raster(p_node->ras, RAS_MPG);
			Assign_Obj(&p_mpg->wid, o_mpg->wid);
			if (Get_Global(GLOBAL_RAS_MPG_PREP))
			  Get_Global(GLOBAL_RAS_MPG_PREP)(p_node->canvas);
		    }
		    return 1;

		}
	    }
	}
    }
    return 0;
}


/*****
 *
 *  Cmap_Grab_Ct(ct, flag, enable)
 *
 * Enable or disable colormap grabbing.  A reference count is kept, and
 * when there are no grabs, the grab info page is destroyed.
 *
 * flag: 0 for old-style, 1 for new-style grabs
 *
 * enable:
 *   returns infop on success, 0 on failure.
 *
 * disable:
 *   returns -1 on success, 0 on failure
 *
 *
 ******/

static Grabbedcmap *
cmap_grab_ct(ct, flag, enable)
	CT	ct ;
	int	flag,
		enable ;
{
#ifndef SH_USER
	Grabbedcmap	*infop = (Grabbedcmap *) Get_Ct(ct, CT_CMAP_GRAB);
	Grabbedcmap	*sh_cmapgrab_grab_ct() ;
	int		sh_cmapgrab_release() ;
	SCREEN		screen = ct->CT_screen;
	int		nrgb = screen->SCR_CMAP_SIZE;

	if( enable )
	{
	  if( infop != NULL )		/* already grabbed? */
	  {
	    if( sh_cmapgrab_multigrab(infop) )
	    {
	      ++infop->cm_clientcnt ;
	      return infop ;
	    }
	    else
	      return NULL ;		/* sorry, no multiple grabs allowed */
	  }
	  if( (infop = sh_cmapgrab_grab_ct(ct, flag)) != NULL )
	  {
	    infop->cm_clientcnt = 1 ;
	    ct->CT_CMAP_GRAB = (Unsgn32 *) infop ;
	    sh_cmapgrab_grab_load(infop,
		ct->CT_screen->SCR_CMAPS[ct->CT_HW_CMAP],
		ct->CT_red, ct->CT_green, ct->CT_blue, nrgb) ;
	    return infop ;
	  }
	  else
	    return NULL ;
	}

	else
	{
	  if( infop == NULL )		/* wasn't grabbed in the first place */
	    return (Grabbedcmap *) 0 ;
	  if( --infop->cm_clientcnt > 0 )
	    return (Grabbedcmap *) -1 ;
	  else
	  {
	    ct->CT_CMAP_GRAB = 0 ;
	    return (Grabbedcmap *) sh_cmapgrab_release(infop, flag) ;
	  }
	}
#endif /* ~SH_USER */
}

/*******
 *
 *  Sync_Ct(ct, r, g, b, changed)
 *
 * This is called when the server wants to make sure that the color values in 
 * the ct object are the same as those in the shared memory if the colormap is
 * grabbed.   Arrays color values, along with an array of boolean change flags,
 * are also returned.
 *
 * First, if the colortable is installed, data from the shared memory
 *   area that describes the currently installed hardware values are copied
 *   into the Cmap object.
 *
 * Second, pointers to the shared memory area that describes the Ct object
 *   are returned to the caller, so that the caller may copy data into
 *   its own area.
 *
 *  Returns 1 if data has been read in from the shared memory, and
 *          0 if no data has been read in.  This can happen if the grabbing
 *	      client hasn't changed anything and also if cmap not grabbed.
 *
 *******/

static int
sync_ct(ct, r, g, b, changed)
    CT 		ct;
    Unsgn16	**r,**g,**b;
    Unsgn8	**changed;

{
    int				change = 0 ;

#ifndef SH_USER
    Grabbedcmap	*infop = (Grabbedcmap *) Get_Ct(ct, CT_CMAP_GRAB);
    CMAP_RGB_UNPACKED_MASKED_DATA data;
    CMAP			cmap;
    SCREEN			screen ;
    int				start, len ;
    Unsgn16			*rp,*gp,*bp ;
    Unsgn8			*fp, *rhp,*ghp,*bhp ;

    /* If cmap is grabbed, AND some client has made a change... */

    if (infop != NULL ) {
      sh_cm_lock(infop) ;

      if((infop->cm_scount != infop->cm_count) || (infop->cm_clientype == 0)) {
	screen = ct->CT_screen;

	/* just call sh_cmapgrab_get_ptrs() to get pointers for caller */

	sh_cmapgrab_get_ptrs(infop, &start, &len, &rp,&gp,&bp, &fp,
		&rhp,&ghp,&bhp) ;
	*r = rp ;
	*g = gp ;
	*b = bp ;
	*changed = fp ;

	/* copy shared memory to CT, shifted right */

	{
	  Unsgn8 *rc,*gc,*bc ;

	  rc = ct->CT_red ;
	  gc = ct->CT_green ;
	  bc = ct->CT_blue ;
	  for( len = ct->CT_screen->SCR_CMAP_SIZE;
	       --len >= 0;
	       ++rc, ++gc, ++bc, ++rp, ++gp, ++bp, ++fp)
	  {
	    if( *fp )
	    {
	      change = 1 ;
	      *rc = *rp >> 8 ;
	      *gc = *gp >> 8 ;
	      *bc = *bp >> 8 ;
	    }
	  }
	}

	/* write hardware data to cmap */

	if( ct->CT_INSTALLED ) {
	  cmap = screen->SCR_CMAPS[ct->CT_HW_CMAP];
	  data.red = rhp ;
	  data.green = ghp ;
	  data.blue = bhp ;
	  data.allocs = *changed ;
	  data.count = cmap->CMAP_SIZE;
	  data.index = 0;
	  Write_Cmap(cmap,&data,CMAP_UNPACKED_MASKED_RGB);
	}

	infop->cm_scount = infop->cm_count ;
      }
      /* set load method in case SunWindows status has changed */
      infop->cm_load_method =
	(infop->cm_sunwindows_inst_devname[0] != '\0'  &&
	 infop->cm_cmapnum == 0  &&
	 infop->cm_ioctlbits == 0 &&
	 cs_cmapgrab_sunwindows(Get_Ct((ct), CT_COLORMAP)))
		? SUNWINDOWS_IOCTL : HW_DEVICE_IOCTL;
      sh_cm_unlock(infop) ;
    }	    

#endif /* ~SH_USER */
    return change ;
}


CLASS_OPER sh_Ops_Ct[CT_OPERS] = {
    (CLASS_OPER)	destroy_ct,
    (CLASS_OPER)	init_ct,
    (CLASS_OPER)	get_ct,
    (CLASS_OPER)	set_ct,
    (CLASS_OPER)	print_ct,
    (CLASS_OPER)	install_ct,
    (CLASS_OPER)	uninstall_ct,
    (CLASS_OPER)	load_ct,
    (CLASS_OPER)	bind_raster_ct,
    (CLASS_OPER)	unbind_raster_ct,
    (CLASS_OPER)	release_overload_ct,
    (CLASS_OPER)	force_overload_ct,
    (CLASS_OPER)	cmap_grab_ct,
    (CLASS_OPER)	sync_ct,
#ifndef SH_NO_SMC
    (CLASS_OPER)	load_hw_cmap,
#endif /*SH_NO_SMC*/
  };


