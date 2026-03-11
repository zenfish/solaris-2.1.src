#ident "@(#)gtMpg.c 1.35 92/05/07 LIBSHAPES_DD_GT SMI"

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


#ifndef SH_NO_GT


/* Initialization code for GT multi-plane groups */

#ifdef GT_SIM
#define USE_LUTS
#endif

#include <sys/ioctl.h>
#include "di/shapes.h"
#include "di/sh_SCR.h"
#include "sh_RAS.h"
#include "sh_mpg.h"
#include "di/sh_WID.h"
#ifdef GT_SIM
#include "di/mpg_wid.h"
#endif /* GT_SIM */
#include "di/mpg.h"
#include "gt.h"
#include "gtRas.h"
#ifdef SYSV
#include <sys/fbio.h>
#else
#include "fbio.h"
#endif
#include "gt_lut.h"

#ifdef GT_SIM
WID_TABLE gt_wid_soft_table, gt_wid_hard_table;
#endif /*GT_SIM*/

Unsgn32 gt_dummy_extern;

static char GT_SOFT_8_BUF_TO_DRW_PG[] = {
	OVER_PG_B,		/* 0 */
	OVER_PG_A,		/* 1 */
	BLUE_PG_B,		/* 2 */
	BLUE_PG_A,		/* 3 */
	GREEN_PG_B,		/* 4 */
	GREEN_PG_A,		/* 5 */
	RED_PG_B,		/* 6 */
	RED_PG_A		/* 7 */
}; 

static char GT_SOFT_8_MONO_BUF_TO_DRW_PG[] = {
	OVER_PG_B_MONO,		/* 0 */
	OVER_PG_A_MONO,		/* 1 */
	BLUE_PG_B_MONO,		/* 2 */
	BLUE_PG_A_MONO,		/* 3 */
	GREEN_PG_B_MONO,	/* 4 */
	GREEN_PG_A_MONO,	/* 5 */
	RED_PG_B_MONO,		/* 6 */
	RED_PG_A_MONO		/* 7 */
}; 

static char GT_HARD_8_BUF_TO_DRW_PG[] = {
	RED_PG_A,	 	/* 0 */
	RED_PG_B,	 	/* 1 */
	GREEN_PG_A,		/* 2 */
	GREEN_PG_B,		/* 3 */
	BLUE_PG_A,	 	/* 4 */
	BLUE_PG_B,	 	/* 5 */
	OVER_PG_A,	 	/* 6 */
	OVER_PG_B		/* 7 */
};

static char GT_HARD_8_MONO_BUF_TO_DRW_PG[] = {
	RED_PG_A_MONO,	 	/* 0 */
	RED_PG_B_MONO,	 	/* 1 */
	GREEN_PG_A_MONO,	/* 2 */
	GREEN_PG_B_MONO,	/* 3 */
	BLUE_PG_A_MONO,	 	/* 4 */
	BLUE_PG_B_MONO,	 	/* 5 */
	OVER_PG_A_MONO,	 	/* 6 */
	OVER_PG_B_MONO	 	/* 7 */
};

static char GT_SOFT_8_BUF_TO_MOVE_PG[] = {
	OVER_PG_B,		/* 0 */
	OVER_PG_A,		/* 1 */
	IMAGE_PG_B,		/* 2 */
	IMAGE_PG_A,		/* 3 */
	IMAGE_PG_B,		/* 4 */
	IMAGE_PG_A,	 	/* 5 */
	IMAGE_PG_B,	 	/* 6 */
	IMAGE_PG_A		/* 7 */
}; 

static char GT_SOFT_8_MONO_BUF_TO_MOVE_PG[] = {
	OVER_PG_B_MONO,		/* 0 */
	OVER_PG_A_MONO,		/* 1 */
	IMAGE_PG_B_MONO,	/* 2 */
	IMAGE_PG_A_MONO,	/* 3 */
	IMAGE_PG_B_MONO,	/* 4 */
	IMAGE_PG_A_MONO,	/* 5 */
	IMAGE_PG_B_MONO,	/* 6 */
	IMAGE_PG_A_MONO		/* 7 */
}; 

static char GT_HARD_8_BUF_TO_MOVE_PG[] = {
	IMAGE_PG_A,	 	/* 0 */
	IMAGE_PG_B,	 	/* 1 */
	IMAGE_PG_A,		/* 2 */
	IMAGE_PG_B,		/* 3 */
	IMAGE_PG_A,	 	/* 4 */
	IMAGE_PG_B,	 	/* 5 */
	OVER_PG_A,	 	/* 6 */
	OVER_PG_B		/* 7 */
};

static char GT_HARD_8_MONO_BUF_TO_MOVE_PG[] = {
	IMAGE_PG_A_MONO,	/* 0 */
	IMAGE_PG_B_MONO,	/* 1 */
	IMAGE_PG_A_MONO,	/* 2 */
	IMAGE_PG_B_MONO,	/* 3 */
	IMAGE_PG_A_MONO,	/* 4 */
	IMAGE_PG_B_MONO,	/* 5 */
	OVER_PG_A_MONO,	 	/* 6 */
	OVER_PG_B_MONO	 	/* 7 */
};


static char GT_SOFT_24_BUF_TO_PG[] = {
	IMAGE_PG_B,		/* 0 */
	IMAGE_PG_A		/* 1 */
}; 

static char GT_SOFT_24_MONO_BUF_TO_PG[] = {
	IMAGE_PG_B_MONO,	/* 0 */
	IMAGE_PG_A_MONO		/* 1 */
}; 

static char GT_HARD_24_BUF_TO_PG[] = {
	IMAGE_PG_A,	 	/* 0 */
	IMAGE_PG_B	 	/* 1 */
};

static char GT_HARD_24_MONO_BUF_TO_PG[] = {
	IMAGE_PG_A_MONO,	/* 0 */
	IMAGE_PG_B_MONO	 	/* 1 */
};


void
gt_init_mpg_tables( scr )
	FAST SCREEN scr;
{
	int rval, temp;
	int i, j;
	unsigned int phys_planes;
	char *str;
	struct mpg_info *mpg_info;
	struct gt_scr_private* scr_priv;

	scr_priv = (struct gt_scr_private*) scr->SCR_PRIVATE;

	/* 
	 * Initialize mpg plane group lists.
	 */

	/* 8-bit drawables */

	for (i=0; i<8; i++) {
	    for (j=i; j>=0; j--) {
		if (scr_priv->monitor == GT_MONITOR_TYPE_STEREO) {

		    /* Soft 8-bit for stereo monitor */ 

		    mpg_info = &scr_priv->gt_8_soft_info[i];
		    phys_planes =
		        gt_pg_to_phys_planes[GT_SOFT_8_MONO_BUF_TO_MOVE_PG[j]];

		    if ( (phys_planes & mpg_info->mpg_all_planes) == 0 ) {
		        mpg_insert_planegroup( 
			    mpg_info, 
			    GT_SOFT_8_MONO_BUF_TO_DRW_PG[j],
			    MPG_DRAWABLE, 
			    phys_planes,
			    MPG_NOP, 0
		        );
		    } 
		    else mpg_info->mpg_drawing_planegroup = 
			GT_SOFT_8_MONO_BUF_TO_DRW_PG[j];


		    /* Hard 8-bit for stereo monitor */

		    mpg_info = &scr_priv->gt_8_hard_info[i];
		    phys_planes =
		        gt_pg_to_phys_planes[GT_HARD_8_MONO_BUF_TO_MOVE_PG[j]];

		    if ( (phys_planes & mpg_info->mpg_all_planes) == 0 ) {
		        mpg_insert_planegroup( 
			    mpg_info, 
			    GT_HARD_8_MONO_BUF_TO_DRW_PG[j], 
			    MPG_DRAWABLE, 
		    	    phys_planes,
			    MPG_NOP, 0
		        );
		    }
		    else mpg_info->mpg_drawing_planegroup = 
			GT_HARD_8_MONO_BUF_TO_DRW_PG[j];
		}
		else {
		    /* Soft 8-bit for standard monitor */

		    mpg_info = &scr_priv->gt_8_soft_info[i];
		    phys_planes = 
			gt_pg_to_phys_planes[GT_SOFT_8_BUF_TO_MOVE_PG[j]];

		    if ( (phys_planes & mpg_info->mpg_all_planes) == 0 ) { 
		        mpg_insert_planegroup( 
			    mpg_info,
			    GT_SOFT_8_BUF_TO_DRW_PG[j], 
			    MPG_DRAWABLE, 
			    phys_planes, 
			    MPG_NOP, 
			    0
		        );
		    }
		    else mpg_info->mpg_drawing_planegroup =
			GT_SOFT_8_BUF_TO_DRW_PG[j];


		    /* Hard 8-bit for standard monitor */

		    mpg_info = &scr_priv->gt_8_hard_info[i], 
		    phys_planes = 
			gt_pg_to_phys_planes[GT_HARD_8_BUF_TO_MOVE_PG[j]];

		    if ( (phys_planes & mpg_info->mpg_all_planes) == 0 ) { 
		        mpg_insert_planegroup( 
		     	    mpg_info,
			    GT_HARD_8_BUF_TO_DRW_PG[j], 
			    MPG_DRAWABLE, 
			    phys_planes, 
			    MPG_NOP, 
			    0
		        );
		    }
		    else mpg_info->mpg_drawing_planegroup =
			GT_HARD_8_BUF_TO_DRW_PG[j];
		}
	    }

	    mpg_insert_planegroup( &scr_priv->gt_8_soft_info[i], 
				    SOFT_WID_PG, 
                                    MPG_ENABLE, 0, MPG_FILL_WID, 0);
	    /* 
	     * If 8-bit soft buffers overlap image area, fill the hard wid 
	     * plane with zero's so hardware clipped windows don't overlap. 
	     */

	    if (i > 1)
                mpg_insert_planegroup( &scr_priv->gt_8_soft_info[i], 
				        HARD_WID_PG, 
                                        MPG_CLIPPING, 0, MPG_FILL, 0);

            mpg_insert_planegroup( &scr_priv->gt_8_hard_info[i], 
				    SOFT_WID_PG, 
                                    MPG_ENABLE, 0, MPG_FILL, 0);

	    mpg_insert_planegroup( &scr_priv->gt_8_hard_info[i], 
				    HARD_WID_PG, 
                                    MPG_CLIPPING, 0, MPG_FILL_WID, 0);
	}



	/* 24 - bit drawables */


	for (i=0; i<2; i++) {
	    for (j=i; j>=0; j--) {
		if (scr_priv->monitor == GT_MONITOR_TYPE_STEREO) {

		    mpg_insert_planegroup( 
			&scr_priv->gt_24_soft_info[i], 
			GT_SOFT_24_MONO_BUF_TO_PG[j],
			MPG_DRAWABLE, 
			gt_pg_to_phys_planes[GT_SOFT_24_MONO_BUF_TO_PG[j]],
			MPG_NOP, 0
		    );

	            mpg_insert_planegroup( 
			&scr_priv->gt_24_hard_info[i], 
			GT_HARD_24_MONO_BUF_TO_PG[j],
			MPG_DRAWABLE, 
			gt_pg_to_phys_planes[GT_HARD_24_MONO_BUF_TO_PG[j]],
			MPG_NOP, 0
		    );
		}
		else {
		    mpg_insert_planegroup( 
			&scr_priv->gt_24_soft_info[i], 
			GT_SOFT_24_BUF_TO_PG[j],
			MPG_DRAWABLE, 
			0, 
			MPG_NOP, 0
		    );

	            mpg_insert_planegroup( 
			&scr_priv->gt_24_hard_info[i], 
			GT_HARD_24_BUF_TO_PG[j],
			MPG_DRAWABLE, 
			0, 
			MPG_NOP, 0
		    );
		}
	    }

            mpg_insert_planegroup( &scr_priv->gt_24_soft_info[i], 
				    SOFT_WID_PG, 
                                    MPG_ENABLE, 0, MPG_FILL_WID, 0);

            mpg_insert_planegroup( &scr_priv->gt_24_soft_info[i], 
				    HARD_WID_PG, 
                                    MPG_CLIPPING, 0, MPG_FILL, 0);

            mpg_insert_planegroup( &scr_priv->gt_24_hard_info[i], 
				    SOFT_WID_PG, 
                                    MPG_ENABLE, 0, MPG_FILL, 0);

            mpg_insert_planegroup( &scr_priv->gt_24_hard_info[i], 
				    HARD_WID_PG, 
                                    MPG_CLIPPING, 0, MPG_FILL_WID, 0);
	}

#ifndef	SH_USER
	scr_priv->wid_24_soft = Create_Wid(scr, GT_SOFT_24_PG, 1);
	scr_priv->wid_24_hard = Create_Wid(scr, GT_HARD_24_PG, 1);
#endif	/* SH_USER */


	/* 32 - bit drawables */

	mpg_insert_planegroup( &scr_priv->gt_32_A_info[0], 
			        IMAGE_OVER_PG_A,
			        MPG_DRAWABLE, 0, MPG_NOP, 0);

	mpg_insert_planegroup( &scr_priv->gt_32_B_info[0], 
			        IMAGE_OVER_PG_B,
			        MPG_DRAWABLE, 0, MPG_NOP, 0);



	/* initialize window lookup tables */

#ifdef GT_SIM
	/* This is priceless on the simulator */
	gt_delay_wlut_posting(TRUE);
#endif

#ifndef	SH_USER
	gt_set_wlut( scr, scr_priv->wid_24_soft, 
		      GT_PG_TO_DBUF(GT_SOFT_24_PG), 
		      GT_CLUT_INDEX_24BIT, FALSE, 0, 
		      TRUE, HKPP_FCS_DISABLE);


	gt_set_wlut( scr, scr_priv->wid_24_hard, 
		      GT_PG_TO_DBUF(GT_HARD_24_PG), 
		      GT_CLUT_INDEX_24BIT, FALSE, 0, 
		      FALSE, HKPP_FCS_DISABLE);
#endif	/* SH_USER */

#ifdef GT_SIM
	/* This actually posts the above updates */
	gt_delay_wlut_posting(FALSE);
#endif

	/* initialize gt hardware timeout (in seconds) */

	if (str = (char *) getenv("GT_HW_TIMEOUT")) {
	    scr_priv->gt_hw_timeout = atoi(str);
	} else 
	    scr_priv->gt_hw_timeout = GT_HW_TIMEOUT;

	scr_priv->gt_fe_froozen = FALSE;
}

/*
 * Assign new mpg_info based on current mpg data 
 */

void
gt_assign_mpg_info(ras)
	RASTER ras;
{
	struct mpg_info *old_mpg_info;
	struct gt_mpg_info *mpg_priv;
	struct gt_scr_private* scr_priv;
	MPG mpg = Get_Raster(ras, RAS_MPG);
	int bc = mpg->buffer_count;

	old_mpg_info = (struct mpg_info*) mpg->mpg_info;
	mpg_priv = (struct gt_mpg_info*) mpg->private;
	scr_priv = (struct gt_scr_private*) ras->ras_screen->SCR_PRIVATE;

	switch(mpg->visual_index) {

	case VIS_8_BIT:
            if (mpg->flavor == VIS_SOFT )
        	mpg->mpg_info = (char *) &scr_priv->gt_8_soft_info[bc - 1];
	    else
                mpg->mpg_info = (char *) &scr_priv->gt_8_hard_info[bc - 1];

            break;

        case VIS_24_BIT:
            if (mpg->flavor == VIS_SOFT) 
        	mpg->mpg_info = (char *) &scr_priv->gt_24_soft_info[bc - 1];
	    else
		mpg->mpg_info = (char *) &scr_priv->gt_24_hard_info[bc - 1];
	    break;

	case VIS_32_BIT_A:
            mpg->mpg_info = (char *) &scr_priv->gt_32_A_info[0];
            break;

        case VIS_32_BIT_B:
            mpg->mpg_info = (char *) &scr_priv->gt_32_B_info[0];
            break;

	default:
#ifdef DEBUG
	    fprintf( stderr, "gt_assign_mpg_info, unkown visual (%d)\n", 
		     mpg->visual_index );
#endif
            break;
	}

	/*
         * If unique mpg_info was replaced, free the old mpg_info
         */
 
	if ( mpg_priv->unique_mpg_info &&
             old_mpg_info != (struct mpg_info*) mpg->mpg_info ) {
 
            mpg_info_free(old_mpg_info);
            mpg_priv->unique_mpg_info = FALSE;
	}


        /* add Z_buf information if required. */
 
        if (mpg_priv->z_buf) {
            mpg_priv->z_buf = FALSE;
            Set_Raster(ras, RAS_Z_BUFFER, TRUE);
        }


	/* add FCS information if required */

	if (mpg_priv->number_fcs > 0) {
	    /* 
             * If this raster doesn't have a unique mpg_info structure,
             * create one now.
             */

            old_mpg_info = (struct mpg_info*) mpg->mpg_info;
 
            if ( !mpg_priv->unique_mpg_info &&
                 !(mpg->mpg_info = (char *)mpg_info_copy(mpg->mpg_info))) {
                mpg->mpg_info = (char *) old_mpg_info;
                return;
            }

	    mpg_priv->unique_mpg_info = TRUE;


	    /* Add FCS planegroups */

	    if (scr_priv->monitor == GT_MONITOR_TYPE_STEREO) {
	        mpg_insert_planegroup( mpg->mpg_info, 
				       FCS_PG_A_MONO,
                        	       MPG_CLIPPING, 
				       gt_pg_to_phys_planes[FCS_PG_A_MONO],
				       MPG_NOP, 
				       0 );

                mpg_insert_planegroup( mpg->mpg_info, 
				       FCS_PG_B_MONO,
                        	       MPG_CLIPPING, 
				       gt_pg_to_phys_planes[FCS_PG_B_MONO], 
				       MPG_NOP, 
				       0 );
	    } else {
	        mpg_insert_planegroup( mpg->mpg_info, 
				       FCS_PG_A,
                                       MPG_CLIPPING, 
				       0, 
				       MPG_NOP, 
				       0 );

                mpg_insert_planegroup( mpg->mpg_info, 
				       FCS_PG_B,
                                       MPG_CLIPPING, 
				       0, 
				       MPG_NOP, 
				       0 );
	    }
	}
}

/*
 * Create and initialize the raster mpg structure.
 */

MPG
gt_init_mpg(ras)
	RASTER	ras;
{
	int i;
	FAST MPG mpg;
	struct gt_mpg_info* priv;

#ifndef	ADD_OOM_CHECKS
	mpg = (MPG) malloc(sizeof(struct sh_mpg));
#else
	if (!(mpg = (MPG) malloc(sizeof(struct sh_mpg)))) return(NULL);
#endif	ADD_OOM_CHECKS
	ras->RAS_MPG = mpg;

	memset(mpg,0,sizeof(struct sh_mpg));

	mpg->visual_index = NO_VISUAL_INFO;
	mpg->plane_group = NO_PG;
	mpg->flavor = VIS_SOFT;

	mpg->buffer_count = 1;
	mpg->write_buffer= 0;
	mpg->read_buffer= 0;
	mpg->display_buffer= 0;

	/* initialize private gt_mpg_info structure */

#ifndef	ADD_OOM_CHECKS
	priv = (struct gt_mpg_info *) malloc(sizeof(struct gt_mpg_info));
#else
	if (!(priv = (struct gt_mpg_info *) malloc(sizeof(struct gt_mpg_info)))) return(NULL);
#endif	ADD_OOM_CHECKS
	mpg->private = (char*) priv;

	priv->hw_clip = FALSE;
	priv->z_buf = FALSE;
	priv->stereo = FALSE;
	priv->unique_mpg_info = FALSE;
	priv->number_fcs = 0;

	for (i=0; i<GT_NUM_FCS; i++) 
	    priv->fcs[i] = HKPP_FCS_DISABLE;

	return(mpg);
}  


/* 
 * Allocate the specified number of fast clear plane sets. 
 * Return the set numbers in the supplied fcs array
 */

int
gt_fcs_alloc(fd, count, fcs)
	int fd;
	int count;
	char *fcs;
{
	int i, j, rval;
	struct fb_fcsalloc fcs_alloc;

	for (i=0; i<count; i++) {
#ifdef GT_SIM
	    fcs[i] = i;
#else
	    if (ioctl(fd, FB_FCSALLOC, &fcs_alloc) == -1) {
#ifdef DEBUG
	        fprintf(stderr, "gt_fcs_alloc: failed, %d, %d\n", count, i);
#endif
	        for (j=0; j<i; j++) {
	            fcs_alloc.index = fcs[j];
	            rval = ioctl(fd, FB_FCSFREE, &fcs_alloc);
#ifdef DEBUG
	            if (rval < 0)
		        fprintf(stderr,"FB_FCSFREE failed, %d\n", fcs[j]);
#endif /* DEBUG */
		}
	        return(FALSE);
	    }
	    else
	        fcs[i] = fcs_alloc.index;

#endif /* GT_SIM */
	}

	for (i=count; i <GT_NUM_FCS; i++)
	    fcs[i] = HKPP_FCS_DISABLE;
	

	return(TRUE);
}


void
gt_fcs_free(ras)
	RASTER ras;
{
	struct fb_fcsalloc fcs_alloc;
	struct gt_mpg_info* priv;
	int i, fd, rval;
	MPG mpg;

	mpg = Get_Raster(ras, RAS_MPG);
	priv = (struct gt_mpg_info *) mpg->private;

	fd = Get_Screen(ras->ras_screen, SCR_DEV_FD); 

	for (i=0; i< (int) priv->number_fcs; i++) {
#ifndef GT_SIM
	    fcs_alloc.index = priv->fcs[i];
	    rval = ioctl(fd, FB_FCSFREE, &fcs_alloc);
#ifdef DEBUG
	    if (rval < 0)
		fprintf(stderr,"gt_fcs_free: failed, %d\n", priv->fcs[i]);
#endif /* DEBUG */
#endif /* GT_SIM */
	    priv->fcs[i] = HKPP_FCS_DISABLE;
	}

	priv->number_fcs = 0;
}

/*
 * Allocate an 8-bit hardware color lookup table
 */

int
gt_clut_alloc(scr)
	SCREEN scr;
{
	int rval;
	VISUAL_INFO vinfo = scr->SCR_VISUAL_INFO;

#ifdef GT_SIM
	static int clut_index = -1;

	if (++clut_index < GT_NUM_INDEXED_CLUTS)
	   return(clut_index);
	else
	   return(-1);
#else
	struct fb_clutalloc fb_clut;

	fb_clut.flags = CLUT_8BIT; 
	fb_clut.index = 0;

	rval = ioctl(Get_Screen(scr, SCR_DEV_FD), FB_CLUTALLOC, &fb_clut);

	if ( rval >= 0 && fb_clut.index == 0 && 
	     vinfo->sv_support_level == SUNVIEW_INPUT_AND_APPS) { 
	    /* reserve clut 0 for SunView */
	    rval = ioctl(Get_Screen(scr, SCR_DEV_FD), FB_CLUTALLOC, &fb_clut);
	}

	if (rval < 0)
	    return(rval);
	else
	    return(fb_clut.index);

#endif /* GT_SIM */
}

#endif /* ~SH_NO_GT */
