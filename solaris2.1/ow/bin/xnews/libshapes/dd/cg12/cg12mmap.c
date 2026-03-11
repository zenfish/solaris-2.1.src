#ident "@(#)cg12mmap.c	1.27 91/11/15 SHAPES/CG12 SMI"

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
  

#ifdef SYSV
#include <pixrect/cg12reg.h>		/* CG12_*			 */
#else
#include <sbusdev/cg12reg.h>		/* CG12_*			 */
#endif /* SYSV */
#include <sys/types.h>			/* mmap,uint			 */
#include <sys/mman.h>			/* mmap				 */
#include <sys/ioctl.h>			/* FBIO				 */
#ifdef SYSV
#include <sys/fbio.h>			/* FBIO				 */
#else
#include <sun/fbio.h>			/* FBIO				 */
#endif
#include <pixrect/pixrect.h>		/* GP_SHMEMSIZE			 */
#include <pixrect/pixrect_hs.h>		/* GP_SHMEMSIZE			 */

#include "cg12_plngrps.h"		/* *_PG				 */
#include "shapes.h"			/* RASTER			 */
#include "sh_win_grab.h"		/* wx_*				 */

struct cg12_ctl_sp *cg12_ctl;
static int          cg12_current_pg;
extern int          cg12_hr;

unsigned char      *
cg12mmap(fd, plngrp)
u_int               fd;
u_int               plngrp;
{
    static int          first = 1;
    static unsigned char *cg12_space;

    if (first)
    {
	struct fbgattr      attr;

	first = 0;
	ioctl(fd, FBIOGATTR, &attr);
	cg12_space = (unsigned char *) mmap((char *) 0,
	    attr.fbtype.fb_size + attr.sattr.dev_specific[GP_SHMEMSIZE],
	    PROT_READ | PROT_WRITE, MAP_PRIVATE | _MAP_NEW, fd, 0);
	cg12_ctl = (struct cg12_ctl_sp *)
	    (cg12_space + (cg12_hr ? CG12_VOFF_CTL_HR : CG12_VOFF_CTL));
    }

    switch (plngrp)
    {
	case OVERLAY_PG:
	    return (unsigned char *) cg12_space;

	case OVERLAY_E_PG:
	    return (unsigned char *) (cg12_space +
		(cg12_hr ? CG12_VOFF_ENABLE_HR : CG12_VOFF_ENABLE));

	case COLOR8_PG:
	    return (unsigned char *) (cg12_space +
		(cg12_hr ? CG12_VOFF_COLOR8_HR : CG12_VOFF_COLOR8));

	case COLOR24_PG:
	    return (unsigned char *) (cg12_space +
		(cg12_hr ? CG12_VOFF_COLOR24_HR : CG12_VOFF_COLOR24));

	case WID_PG:
	case COLOR4_PG:
	case WID2_PG:
	    return (unsigned char *) (cg12_space +
		(cg12_hr ? CG12_VOFF_WID_HR : CG12_VOFF_WID));

	case ZBUF_PG:
	    return (unsigned char *) (cg12_space +
		(cg12_hr ? CG12_VOFF_ZBUF_HR : CG12_VOFF_ZBUF));

	default:
	    return (unsigned char *) (cg12_space +
		(cg12_hr ? CG12_VOFF_SHMEM_HR : CG12_VOFF_SHMEM));
    }
}

cg12_setpln(plngrp)
int                 plngrp;
{
    cg12_current_pg = plngrp;
    switch (plngrp)
    {
	case OVERLAY_PG:
	    /* !!! see cgtwelve.c EIC-COMMENTS before changing !!! */
	    cg12_ctl->eic.host_control = CG12_EIC_HSEM;
	    /* !!! */
	    cg12_ctl->apu.hpage = 
		(cg12_hr ? CG12_HPAGE_OVERLAY_HR : CG12_HPAGE_OVERLAY);
	    cg12_ctl->apu.haccess = CG12_HACCESS_OVERLAY;
	    cg12_ctl->dpu.pln_sl_host = CG12_PLN_SL_OVERLAY;
	    cg12_ctl->dpu.pln_wr_msk_host = CG12_PLN_WR_OVERLAY;
	    cg12_ctl->dpu.pln_rd_msk_host = CG12_PLN_RD_OVERLAY;
	    break;
	case OVERLAY_E_PG:
	    /* !!! see cgtwelve.c EIC-COMMENTS before changing !!! */
	    cg12_ctl->eic.host_control = CG12_EIC_HSEM;
	    /* !!! */
	    cg12_ctl->apu.hpage = 
		(cg12_hr ? CG12_HPAGE_ENABLE_HR : CG12_HPAGE_ENABLE);
	    cg12_ctl->apu.haccess = CG12_HACCESS_ENABLE;
	    cg12_ctl->dpu.pln_sl_host = CG12_PLN_SL_ENABLE;
	    cg12_ctl->dpu.pln_wr_msk_host = CG12_PLN_WR_ENABLE;
	    cg12_ctl->dpu.pln_rd_msk_host = CG12_PLN_RD_ENABLE;
	    break;
	case COLOR8_PG:
	    /* !!! see cgtwelve.c EIC-COMMENTS before changing !!! */
	    cg12_ctl->eic.host_control = CG12_EIC_HSEM;
	    /* !!! */
	    cg12_ctl->apu.hpage = 
		(cg12_hr ? CG12_HPAGE_8BIT_HR : CG12_HPAGE_8BIT);
	    cg12_ctl->apu.haccess = CG12_HACCESS_8BIT;
	    cg12_ctl->dpu.pln_sl_host = CG12_PLN_SL_8BIT;
	    cg12_ctl->dpu.pln_wr_msk_host = CG12_PLN_WR_8BIT;
	    cg12_ctl->dpu.pln_rd_msk_host = CG12_PLN_RD_8BIT;
	    break;
	case COLOR24_PG:
	    /* !!! see cgtwelve.c EIC-COMMENTS before changing !!! */
	    cg12_ctl->eic.host_control = CG12_EIC_HSEM;
	    /* !!! */
	    cg12_ctl->apu.hpage = 
		(cg12_hr ? CG12_HPAGE_24BIT_HR : CG12_HPAGE_24BIT);
	    cg12_ctl->apu.haccess = CG12_HACCESS_24BIT;
	    cg12_ctl->dpu.pln_sl_host = CG12_PLN_SL_24BIT;
	    cg12_ctl->dpu.pln_wr_msk_host = CG12_PLN_WR_24BIT;
	    cg12_ctl->dpu.pln_rd_msk_host = CG12_PLN_RD_24BIT;
	    break;
	case WID_PG:
	    /* !!! see cgtwelve.c EIC-COMMENTS before changing !!! */
	    cg12_ctl->eic.host_control = CG12_EIC_HSEM;
	    /* !!! */
	    cg12_ctl->apu.hpage = 
		(cg12_hr ? CG12_HPAGE_WID_HR : CG12_HPAGE_WID);
	    cg12_ctl->apu.haccess = CG12_HACCESS_WID;
	    cg12_ctl->dpu.pln_sl_host = CG12_PLN_SL_WID;
	    cg12_ctl->dpu.pln_wr_msk_host = CG12_PLN_WR_WID;
	    cg12_ctl->dpu.pln_rd_msk_host = CG12_PLN_RD_WID;
	    break;
	case WID2_PG:
	    /* !!! see cgtwelve.c EIC-COMMENTS before changing !!! */
	    cg12_ctl->eic.host_control = CG12_EIC_HSEM;
	    /* !!! */
	    cg12_ctl->apu.hpage = 
		(cg12_hr ? CG12_HPAGE_WID_HR : CG12_HPAGE_WID);
	    cg12_ctl->apu.haccess = CG12_HACCESS_WID;
	    cg12_ctl->dpu.pln_sl_host = CG12_PLN_SL_WID;
	    cg12_ctl->dpu.pln_wr_msk_host = 0x00300000;
	    cg12_ctl->dpu.pln_rd_msk_host = 0x00300000;
	    break;
	case COLOR4_PG:
	    /* !!! see cgtwelve.c EIC-COMMENTS before changing !!! */
	    cg12_ctl->eic.host_control = CG12_EIC_HSEM;
	    /* !!! */
	    cg12_ctl->apu.hpage = 
		(cg12_hr ? CG12_HPAGE_WID_HR : CG12_HPAGE_WID);
	    cg12_ctl->apu.haccess = CG12_HACCESS_WID;
	    cg12_ctl->dpu.pln_sl_host = CG12_PLN_SL_WID;
	    cg12_ctl->dpu.pln_wr_msk_host = 0x000f0000;
	    cg12_ctl->dpu.pln_rd_msk_host = 0x000f0000;
	    break;
	case ZBUF_PG:
	    /* !!! see cgtwelve.c EIC-COMMENTS before changing !!! */
	    cg12_ctl->eic.host_control = (CG12_EIC_HSEM | CG12_EIC_ZBUF);
	    /* !!! */
	    cg12_ctl->apu.hpage = 
		(cg12_hr ? CG12_HPAGE_ZBUF_HR : CG12_HPAGE_ZBUF);
	    cg12_ctl->apu.haccess = CG12_HACCESS_ZBUF;
	    cg12_ctl->dpu.pln_sl_host = CG12_PLN_SL_ZBUF;
	    cg12_ctl->dpu.pln_wr_msk_host = CG12_PLN_WR_ZBUF;
	    cg12_ctl->dpu.pln_rd_msk_host = CG12_PLN_RD_ZBUF;
	    break;
    }
#ifdef	EGRET_ACCELERATION
    gp3_set_plngrp(plngrp);
#endif
}

cg12_init_for_copying(infop)
WXINFO             *infop;
{
    if (infop)
    {
	if (infop->wx_dbuf.read_buffer == WX_DB_A)
	{
	    /* !!! see cgtwelve.c EIC-COMMENTS before changing !!! */
	    cg12_ctl->eic.host_control &= ~CG12_EIC_READB;
	    cg12_ctl->apu.res2 = 0;
	    /* !!! */
	}
	else if (infop->wx_dbuf.read_buffer == WX_DB_B)
	{
	    /* !!! see cgtwelve.c EIC-COMMENTS before changing !!! */
	    cg12_ctl->eic.host_control |= CG12_EIC_READB;
	    cg12_ctl->apu.res2 = 0;
	    /* !!! */
	}
    }
}					/* end cg12_init_for_copying */


/*
 * cg12_getpln - gets the actual planegroup the hardware is accessing at the
 * moment. This is a temorary measure until we have ALL device state stored
 * somewhere so that we can save/change/restore the device state at will
 */
int
cg12_getpln()
{
    return (cg12_current_pg);
}

#define CG12_OS_PLN_WR_MASK 0x000F0F0F
#define CG12_OS_HACCESS 0x22
static u_int        current_haccess, current_pln_wrt_msk;

cg12_save_regs()
{
    current_haccess = cg12_ctl->apu.haccess;
    current_pln_wrt_msk = cg12_ctl->dpu.pln_wr_msk_host;
}

cg12_nibble_mask()
{
    cg12_ctl->apu.hpage = (cg12_hr ? CG12_HPAGE_24BIT_HR : CG12_HPAGE_24BIT);
    cg12_ctl->apu.haccess = CG12_OS_HACCESS;
    cg12_ctl->dpu.pln_wr_msk_host = CG12_OS_PLN_WR_MASK;
}

cg12_restore_regs()
{
    cg12_ctl->apu.haccess = current_haccess;
    cg12_ctl->dpu.pln_wr_msk_host = current_pln_wrt_msk;
}
