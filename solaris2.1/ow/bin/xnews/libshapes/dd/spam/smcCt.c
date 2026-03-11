#ident "@(#)smcCt.c 1.7 91/07/08 LIBSHAPES_DD_SPAM SMI"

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
 *-----------------------------------------------------------------------
 * smcCt.c
 * Operator specialization for spam/mdi ct
 *-----------------------------------------------------------------------
 */

#include "di/shapes.h"
#include "sh_win_grab.h"
#include "sh_scr_dev.h"
#include "di/sh_SCR.h"
#include "di/cmap.h"
#include "sh_RAS.h"
#include "sh_mpg.h"
#include "sh_CT.h"
#include "sh_draw.h"
#include "di/sh_WID.h"
#include "sh_cmap_grab.h"
#include "sh_GLOBAL.h"
#include "smc_disp.h"
#include "smc_plngrps.h"
#include "smc_spam.h"
#include "smc_ct.h"

/****
 * Init_Ct(ct, scrras, vindex)
 *  We initialize the alpha values too
 *
 ****/
static CT
init_ct(ct, scrras, vindex)
    CT		ct;
    RASTER	scrras;
    int		vindex;
{
    smc_screen_private 	p = screen_priv(scrras->ras_screen);
    smc_ct_private	ctp;

    if (NULL == (ct->CT_private = (char*)
		 palloc(NULL,sizeof(struct smc_ct_private_struct)))) {
	pfree(ct);
	return NULL;
    }
    ctp = ct_priv(ct);
    ctp->real_vindex = vindex;
    if (vindex != p->vis_24) 
      vindex = p->vis_8;
    Call_Class(SCR_DEV_GENERIC, CLASS_CT, CT_OP_Init)(ct,scrras,vindex);
    
#ifdef SMC_BLEND
    memset(ctp->alpha,255,sizeof(Unsgn8) * 256);
    ctp->left_ras = ctp->right_ras = 0;
#endif /*SMC_BLEND*/
    return ct;
}


/****
 *
 * Destroy_Ct(ct)
 * Destroys the ct object.
 * Need to free up the private structure
 ****/
static void
destroy_ct(ct)
     CT ct;
{
    smc_ct_private	ctp = ct_priv(ct);
    
    Call_Class(SCR_DEV_GENERIC, CLASS_CT, CT_OP_Destroy)(ct);
    pfree(ctp);
}
#ifdef SMC_BLEND
extern int smc_cmap_to_blend[];
static
blend_ct(left_ras,right_ras,rct)
    RASTER left_ras, right_ras;
    CT rct;
{
    /*We're blending so get hw colormap of partner */
    smc_raster_private	rpriv = ras_priv(right_ras);
    MPG 		lmpg = Get_Raster(left_ras,RAS_MPG);
    MPG			rmpg = Get_Raster(right_ras,RAS_MPG);
    CT			lct = lmpg->ct;
    int			rhw_cmap = Get_Ct(rct, CT_HW_CMAP);
    int 		lhw_cmap = Get_Ct(lct, CT_HW_CMAP);
    int			left_source, left_blend;
    smc_screen_private 	lp = screen_priv(lct->CT_screen);
    sl_u8 		xtab;
    int 		fd = Get_Screen(lct->CT_screen,SCR_DEV_FD);

    if (Get_Ct(lct,CT_VINDEX) == lp->vis_24) {
	left_blend = BLEND_DIRECT;
	left_source = SRC_TRUE;
    } else {
	left_blend = smc_cmap_to_blend[lhw_cmap];
	left_source = lmpg->plane_group;
    }
    xtab = (left_blend << 6) | (smc_cmap_to_blend[rhw_cmap] <<4) |
      (left_source << 2) | rmpg->plane_group;
    sl_mdi_xlut_set(fd,Get_Wid(rmpg->wid,WID_VALUE),1,&xtab);
}
#endif /*SMC_BLEND*/
/****
 *
 * set_ct(ct,attr,val)
 *
 * Specialized to go through the wids and set the widluts to use the
 * hardware cmap
 *
 *****/
static void
set_ct(ct, attr, value)
     CT ct;
     int attr;
     int value;
{
    CT_LIST 		list;
    CT_NODE 		node;
    MPG			mpg;
    int			fd;
    smc_screen_private 	p = screen_priv(ct->CT_screen);
    smc_ct_private	ctp = ct_priv(ct);
#ifdef SMC_BLEND
    smc_raster_private	rpriv;
    RASTER		ras;
#endif /*SMC_BLEND*/

    switch (attr) {
      case CT_HW_CMAP:
	
	ct->CT_HW_CMAP = value;
	/* Go through all rasters that share wids
	   and do one operation per flavor */
	fd = Get_Screen(ct->CT_screen,SCR_DEV_FD);

	if (ctp->real_vindex == p->vis_overlay) {
	    int		i;
	    sl_u8 	xtab;
#ifdef SMC_BLEND
	    MPG		lmpg;
	    CT		lct;	    
	    int		lhw_cmap;
	    int		left_source, left_blend;

	    if (ctp->left_ras) {
		lmpg = Get_Raster(ctp->left_ras,RAS_MPG);
		if (!lmpg || !(lct = lmpg->ct)) {
		    ctp->left_ras = ctp->right_ras = 0;
		    goto noblend;
		}
		lhw_cmap = Get_Ct(lct, CT_HW_CMAP);
		if (Get_Ct(lct,CT_VINDEX) == p->vis_24) {
		    left_blend = BLEND_DIRECT;
		    left_source = SRC_TRUE;
		} else {
		    left_blend = smc_cmap_to_blend[lhw_cmap];
		    left_source = lmpg->plane_group;
		}

		xtab =
		  (left_blend << 6) |
		    (smc_cmap_to_blend[value] << 4) |
		      (left_source<<2) | PG_X ;
	    } else
noblend:
#endif
	      xtab = (smc_cmap_to_blend[value] << 6) | (PG_X<<2);

	    for (i=0; i<p->num_overlay_colors; i++) {
		sl_mdi_xlut_set(fd,i,1,&xtab);
	    }
	    for (list=ct->CT_share; list != NULL; list = list->next) {
		if (list->list) {
		    mpg = Get_Raster(list->list->ras, RAS_MPG);

		    for(node = list->list; node != NULL; node = node->next) {
#ifdef DEBUG
			MPG nodempg = Get_Raster(node->ras, RAS_MPG);
			assert (nodempg->wid == mpg->wid);
#endif				/*DEBUG*/
			node->ras->RAS_CMAP =
			  node->ras->ras_screen->SCR_CMAPS[value];
		    }
		}
	    }
	} else if (Get_Ct(ct,CT_VINDEX) == p->vis_8) {
	    for (list=ct->CT_share; list != NULL; list = list->next) {
		if (list->list) {
		    mpg = Get_Raster(list->list->ras, RAS_MPG);
#ifdef SMC_BLEND
		    if (!ctp->left_ras || !ctp->left_ras->RAS_MPG ||
			!ctp->left_ras->RAS_MPG->ct) { 
			ctp->left_ras = ctp->right_ras = 0;
			smc_set_xlut(fd,value,0,0,Get_Wid(mpg->wid, WID_VALUE));
		    } else 
		      blend_ct(ctp->left_ras,ctp->right_ras,ct);
#else				/*SMC_BLEND*/
		    smc_set_xlut(fd,hw_cmap,0,0,Get_Wid(mpg->wid, WID_VALUE));
#endif				/*SMC_BLEND*/
		    for(node = list->list; node != NULL; node = node->next) {
#ifdef DEBUG
			MPG nodempg = Get_Raster(node->ras, RAS_MPG);
			assert (nodempg->wid == mpg->wid);
#endif				/*DEBUG*/
			node->ras->RAS_CMAP =
			  node->ras->ras_screen->SCR_CMAPS[value];
		    }
		}
	    }
	    /* Now do all the unique wid folks */
	    for (node=ct->CT_unique; node != NULL; node = node->next) {
		mpg = Get_Raster(node->ras, RAS_MPG);
#ifdef SMC_BLEND
		if (Get_Ct(ct,CT_VINDEX) == p->vis_8) {
		    rpriv = ras_priv(node->ras);
		    if (rpriv->partner) {
			blend_ct(rpriv->partner,node->ras,ct);
		    } else	/* For non-blended ct's */
		      smc_set_xlut(fd,value,0,0,
				   Get_Wid(mpg->wid, WID_VALUE));
		    
		}
#else
		if (Get_Ct(ct,CT_VINDEX) == p->vis_8)
		  smc_set_xlut(fd,hw_cmap,0,0,Get_Wid(mpg->wid, WID_VALUE));
#endif				/*SMC_BLEND*/
		/* When multibuffering is enabled do: */
		/*smc_set_xlut(fd,hw_cmap,wg_check_grab(node->ras),
		  mpg->display_buffer,
		  Get_Wid(mpg->wid,WID_VALUE)); */
		node->ras->RAS_CMAP =
		  node->ras->ras_screen->SCR_CMAPS[value];
	    }
	}


	break;

	default:
	Call_Class(SCR_DEV_GENERIC, CLASS_CT, CT_OP_Set)(ct,attr,value);
	break;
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
    smc_screen_private 	p = screen_priv(ct->CT_screen);
    int			vindex = Get_Ct(ct,CT_VINDEX);
    PER_VISUAL_INFO	dv = CT_PER_VISUAL_INFO(ct);
    CMAP		cmap;
    CMAP 		*pcmap;
    CT			bumped;
    int 		cmap_index;
    int			bump_overlays = 0;
    smc_ct_private	ctp = ct_priv(ct);
    smc_ct_private	bump_ctp;
    
    assert(ct_check(ct));
    pcmap = ct->CT_screen->SCR_CMAPS;

    /* Make a quick exit if we're already the most recently installed ct */
    if (ct->CT_INSTALLED && ct == dv->mri)
      return;
    /* make most recently installed by moving to head of installed list */
    ct_remove_lri(ct,dv);
    ct_insert_lri(ct,dv);

    if (!ct->CT_INSTALLED && (vindex != p->vis_24)) {
	/* Choose the next hw cmap and install it there
	   if there is an unused hardware map we grab it or we bump out the
	   least recently installed cmap and usurp its hw cmap. 
	   */
	cmap = NULL;
	bump_overlays = (ctp->real_vindex == p->vis_overlay);
	/* See if there is an unused hardware cmap;
	   This next statement should be specialized if hardware cmaps
	   are not sequenced but handed out by the driver */
	for (cmap_index=0; cmap_index < (int)dv->number_hwcmaps && 
			   pcmap[cmap_index]->cmap_hwcount > 0; cmap_index++);
	if (cmap_index < (int)dv->number_hwcmaps) {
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
		--cmap->cmap_hwcount;
		bump_ctp = ct_priv(bumped);
		bump_overlays |= (bump_ctp->real_vindex == p->vis_overlay);
	    } else {
		Error_Internal(SH_CT_INSTALL,
			       "HWCMAP not found");
		return;
	    }
	}
	if (bump_overlays) {
	    CMAP bumped_cmap;
	    /* Now make sure that ALL overlay visuals are bumped */
	    for(bumped=dv->lri; bumped ;
		bumped = bumped->CT_mri) {
		bump_ctp = ct_priv(bumped);
		if ((bumped != ct) &&
		    (bump_ctp->real_vindex == p->vis_overlay) &&
		    bumped->CT_INSTALLED){
		    bumped->CT_INSTALLED = 0;
		    ct_notify_rasters(bumped);
		    bumped_cmap = pcmap[bumped->CT_HW_CMAP];
		    --bumped_cmap->cmap_hwcount;
		}
	    }
	}

	/* at this point, we've found a hw cmap */
	assert(cmap);

	/* assign this hw cmap to the ct */
	Set_Ct(ct, CT_HW_CMAP, cmap_index);
	++cmap->cmap_hwcount;

        /* load values into this hw cmap */
#ifdef SMC_BLEND
	Load_Cmap_Ct(ct);
#else /*SMC_BLEND*/
        load_hw_cmap(ct);
#endif /*SMC_BLEND*/

        /* Make sure overload partners are bumped */
	ct_uninstall_overload_partners(ct);

    }

    /* mark as installed */
    ct->CT_INSTALLED = 1;

    /* send out ColormapNotify event(s) */
    ct_notify_rasters(ct);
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
    smc_screen_private 	p = screen_priv(ct->CT_screen);
    smc_ct_private	ctp = ct_priv(ct);
    int			real_vindex = ctp->real_vindex;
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

    /* colormap-grabber */
#ifndef SH_USER
    if( infop = (Grabbedcmap *) Get_Ct(ct, CT_CMAP_GRAB) )
      {
	  sh_cm_lock(infop) ;
	  infop->cm_installed = 0 ;
	  infop->cm_scount = ++infop->cm_count ;
	  sh_cm_unlock(infop) ;
      }
#endif	/* ~SH_USER */
    
    /* If this ct was the last one on this
       hardware cmap then look at all the supposedly installed ct's and
       install the cmap of the most recently installed one that has been
       bumped */
    cmap = ct->CT_screen->SCR_CMAPS[ct->CT_HW_CMAP];
    --cmap->cmap_hwcount;	/* Decrement the count on this hw */
    if (cmap->cmap_hwcount==0) {
	for (bumped = dv->mri; bumped && bumped->CT_INSTALLED;
	     bumped = bumped->CT_lri);
	if (bumped) {
	    /* We found one that's not installed */
	    ++cmap->cmap_hwcount;
	    bumped->CT_INSTALLED = 1;
	    ct_notify_rasters(bumped);
	    ct_uninstall_overload_partners(bumped);
	    if (bumped->CT_HW_CMAP != ct->CT_HW_CMAP ||
		real_vindex == p->vis_overlay) {
	        /* 
		** Cause the wid luts to be set for this cmap 
		** to hw cmap that has been freed.
		*  Always do it for overlay visuals because they are more
		*  volatile.
		*/
	        Set_Ct(bumped, CT_HW_CMAP, ct->CT_HW_CMAP);
	    }
#ifdef SMC_BLEND
	    Load_Cmap_Ct(bumped);
#else /*SMC_BLEND*/
	    load_hw_cmap(bumped);
#endif /*SMC_BLEND*/
        }
    }
}
/****
 *
 * Bind_Raster_Ct
 *
 ****/
static int
bind_raster_ct(ct,ras,cv)
    CT ct;
    RASTER ras;
    void *cv;
{
    MPG			mpg = Get_Raster(ras, RAS_MPG);
    smc_screen_private 	p = screen_priv(ras->ras_screen);
    smc_ct_private	ctp = ct_priv(ct);
#ifdef SMC_BLEND
    if (mpg->visual_index == p->vis_8 ||
	mpg->visual_index == p->vis_overlay) {
	smc_raster_private rpriv = ras_priv(ras);
	if (rpriv->partner) {
	    ctp->right_ras = ras;
	    ctp->left_ras = rpriv->partner;
	}
    }
#endif				/*SMC_BLEND*/
    if (mpg->visual_index == p->vis_24)
      Assign_Obj(&mpg->wid, p->wid_24);
    else if (mpg->visual_index == p->vis_overlay) {
	/* The generic bind_raster_ct cannot figure out that the overlay
	 *   visual is also mhc and it doesn't need to get a new wid.
	 * But it really doesn't have that much to do anyway just prep the
	 * raster if this is the first time and add it to the list */
	WID		old_wid;
	CT_NODE		new;
	CT_LIST		list;

	mpg = Get_Raster(ras, RAS_MPG);
    
	assert(mpg->ct == NULL);
	mpg->ct = ct;
	old_wid = mpg->wid;

	ct_add_raster(ct, ras, cv, &new, &list);

	Assign_Obj(&mpg->wid,p->wid_overlay);
	if ((mpg->wid != old_wid) && Get_Global(GLOBAL_RAS_MPG_PREP))
	  Get_Global(GLOBAL_RAS_MPG_PREP)(cv);
	return 1;
    }
    return
      (int)Call_Class(SCR_DEV_GENERIC, CLASS_CT, CT_OP_Bind_Raster)(ct,ras,cv);
}
    
/*****
 *
 *  Unbind_Raster(ct,ras)
 *
 *  Need to specialize this for the case of the overlay rasters which do not
 *  live in any lists.
 *
 *****/
static void *
unbind_raster_ct(ct, ras)
     CT ct;
     RASTER ras;
{
#ifdef SMC_BLEND
    MPG			mpg = Get_Raster(ras, RAS_MPG);
    smc_screen_private 	p = screen_priv(ras->ras_screen);
    smc_ct_private	ctp = ct_priv(ct);

    if (mpg->visual_index == p->vis_overlay || mpg->visual_index == p->vis_8
	&& ctp->right_ras == ras) {
	ctp->left_ras = 0;
	ctp->right_ras = 0;
    }
#endif				/*SMC_BLEND*/
    return
      (void *)Call_Class(SCR_DEV_GENERIC, CLASS_CT,
			 CT_OP_Unbind_Raster)(ct,ras);
}

#ifdef SMC_BLEND 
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
    smc_screen_private 			p = screen_priv(scr);
    smc_ct_private			ctp = ct_priv(ct);
    
    /* transfer data from ct to the CMAP object */
    cmap = scr->SCR_CMAPS[ct->CT_HW_CMAP];
    data.red = ct->CT_red;
    data.green = ct->CT_green;
    data.blue = ct->CT_blue;
    data.allocs = ct->CT_allocs;
    data.count = ct->CT_screen->SCR_CMAP_SIZE;
    data.index = 0;
    Write_Cmap(cmap,&data,CMAP_UNPACKED_MASKED_RGB);

    /* Instead of calling InstallCmap(cmap)
       we do the equivalent code here so that the alpha values get loaded
       */
    if (cmap->cmap_vindex != p->vis_24) {

	/* This is called with rbg for some obscure reason */
	/* XXX - We don`t use the spamlib version of this
	   sl_mdi_clut_set because it would cause us to pack the bytes. */
	mdi_set_clut(ct->CT_HW_CMAP, 0, cmap->CMAP_SIZE,
		     (Unsgn8 *)cmap->cmap_data,
		     (Unsgn8 *)cmap->cmap_data + 2*cmap->CMAP_SIZE,
		     (Unsgn8 *)cmap->cmap_data + cmap->CMAP_SIZE,
		     ctp->alpha);
	/* notify server level of hardware colormap update
	   Because the server cannot accomodate the fact that a load on any
	   cmap may need to cause an updatecolors_cursor we force the notify
	   to call the updatecolors_cursor by relying on the fact that the
	   cursor's raster doesn't have a CT and hence it cannot have anything
	   but the cmap associated with clut0.
	   XXX REMIND PS disabled notify altogether for hardware
	   cursor usage */
	   
	if (Get_Global(GLOBAL_CT_LOAD_NOTIFY)) {
	    if ((p->curs_fg_clut == p->curs_bg_clut &&
		 p->curs_fg_clut == ct->CT_HW_CMAP) ||
		(p->curs_fg_clut != p->curs_bg_clut)) 
	      cmap = scr->SCR_CMAPS[0];
	    
	    Get_Global(GLOBAL_CT_LOAD_NOTIFY)(ct, Get_Ct(ct, CT_COLORMAP),
					      cmap);
	}
    }

#ifndef SH_USER
    /* sync with colormap-grabber */
    { Grabbedcmap				*infop;

      if (infop = (Grabbedcmap *) Get_Ct(ct, CT_CMAP_GRAB)) {
	int	start, len ;
	u_short	*rp,*gp,*bp ;
	u_char	*fp, *rp2,*gp2,*bp2 ;

	sh_cm_lock(infop) ;
	if( !infop->cm_installed ) {
	  infop->cm_installed = 1 ;
	  infop->cm_cmapnum = cmap->cmap_hwindex ;
	  infop->cm_ioctlbits = Get_Cmap(cmap, CMAP_IOCTL_INDEX) ;
	}
	sh_cmapgrab_grab_install(infop, cmap) ;
	infop->cm_scount = ++infop->cm_count ;
	sh_cm_unlock(infop) ;
      }
    }
#endif /* ~SH_USER */
}
#endif /*SMC_BLEND*/
/****
 *
 * Dispatch functions CT operations
 *
 ****/
	
CLASS_OPER ops_ct_smc[CT_OPERS] = {
    (CLASS_OPER)	destroy_ct,	/* destroy */
    (CLASS_OPER)	init_ct,	/* init */
    (CLASS_OPER)	NULL,		/* get */
    (CLASS_OPER)	set_ct,		/* set */
    (CLASS_OPER)	NULL,		/* print */
    (CLASS_OPER)	install_ct,	/* install */
    (CLASS_OPER)	uninstall_ct,	/* uninstall */
    (CLASS_OPER)	NULL,		/* load */
    (CLASS_OPER)	bind_raster_ct,	/* bind_raster */
    (CLASS_OPER)	unbind_raster_ct, /* unbind */
    (CLASS_OPER)	NULL,		/* release_overload*/
    (CLASS_OPER)	NULL,		/*force_overload_ct*/
    (CLASS_OPER)	NULL,		/*cmap_grab_ct*/
    (CLASS_OPER)	NULL,		/*sync_ct*/
#ifdef SMC_BLEND
    (CLASS_OPER)	load_hw_cmap,
#endif /*SMC_BLEND*/
  };
