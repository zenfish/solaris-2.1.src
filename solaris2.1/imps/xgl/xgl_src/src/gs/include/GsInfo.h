/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_GSINFO_H
#define _XGLI_GSINFO_H

#pragma ident	"@(#)GsInfo.h	1.9	92/10/23 SMI"	/* SOURCE	*/

#include "GsGpReg.h"
#include "GsGpInfo.h"
#include "GsReg.h"

/* 
 * Sun designated number for GS (Egret, cg12) 
 * retrieved by ioctl FBIOGATTR call.
 */
#define XGLI_FB_TYPE_CG12       17

#ifndef CG12_HR
#define WIDTH_HR                1280

#define CG12_VOFF_OVERLAY_HR    0x00000000
#define CG12_VOFF_ENABLE_HR     0x00030000
#define CG12_VOFF_COLOR24_HR    0x00060000
#define CG12_VOFF_COLOR8_HR     0x00660000
#define CG12_VOFF_WID_HR        0x007e0000
#define CG12_VOFF_ZBUF_HR       0x00960000
#define CG12_VOFF_CTL_HR        0x00c60000
#define CG12_VOFF_SHMEM_HR      0x00c62000
#define CG12_FBCTL_SIZE_HR      CG12_VOFF_SHMEM_HR

#define CG12_HPAGE_OVERLAY_HR   0xe00
#define CG12_HPAGE_ENABLE_HR    0xe00
#define CG12_HPAGE_24BIT_HR     0xa00
#define CG12_HPAGE_8BIT_HR      0xa00
#define CG12_HPAGE_WID_HR       0xe00
#define CG12_HPAGE_ZBUF_HR      0x000
#endif

#define CG12_DBL_BUFF_0	0
#define CG12_DBL_BUFF_1 1

typedef struct cg12_info {

FB_INFO(void)

/* visual depth */
Xgl_boolean	is24bit;

/* high_res ? */
Xgl_boolean     is_hr;

/* Virtual mmap starting address */
caddr_t va;

/* pointer to overlay plane - start of mmap */
Xgl_usgn8   *overlay;

/* zbuffer stuff */
Xgl_usgn16  *zbuf_base;
Xgl_sgn32   zbuf_width;
Xgl_sgn32   hw_ctx_count;       /* cg12 supports up to 12 hw contexts */

struct cg12_ctl_sp  *ctl_sp;    /* cg12 control space */
Xgl_sgn32	shmem_mmapsize;	/* # of bytes for mmap of shared memory */
char            *gp_shmem;      /* pointer to shared memory */
unsigned char    minordev;	/* gp minor device number */
int              cg_index;	/* frame buffer unit index */

/* current register settings saved */
unsigned int eic_host_control;
unsigned int apu_hpage;
unsigned int apu_haccess;
unsigned int dpu_pln_sl_host;
unsigned int dpu_pln_rd_msk_host;
unsigned int dpu_pln_wr_msk_host;

} Cg12_info;

#define XGLI_CG12_INFO(p)   ((Cg12_info *) (p))

#define CG12_FBFROM_PW(pw) 0

/*
 * "SET_REG" macros
 */

#define CG12_SET_REG_TO_OVERLAY(FB) \
        FB->ctl_sp->apu.hpage = (FB->is_hr ?  CG12_HPAGE_OVERLAY_HR :CG12_HPAGE_OVERLAY);   \
        FB->ctl_sp->apu.haccess = CG12_HACCESS_OVERLAY;   \
        FB->ctl_sp->dpu.pln_sl_host = CG12_PLN_SL_OVERLAY;    \
        FB->ctl_sp->dpu.pln_wr_msk_host = CG12_PLN_WR_OVERLAY;    \
        FB->ctl_sp->dpu.pln_rd_msk_host = CG12_PLN_RD_OVERLAY;

#define CG12_SET_REG_TO_ENABLE(FB) \
        FB->ctl_sp->apu.hpage = (FB->is_hr ? CG12_HPAGE_ENABLE_HR : CG12_HPAGE_ENABLE);   \
        FB->ctl_sp->apu.haccess = CG12_HACCESS_ENABLE;   \
        FB->ctl_sp->dpu.pln_sl_host = CG12_PLN_SL_ENABLE;    \
        FB->ctl_sp->dpu.pln_wr_msk_host = CG12_PLN_WR_ENABLE;    \
        FB->ctl_sp->dpu.pln_rd_msk_host = CG12_PLN_RD_ENABLE;

#define CG12_SET_REG_TO_COLOR24(FB) \
        FB->ctl_sp->eic.host_control = 0;	\
        FB->ctl_sp->apu.hpage = (FB->is_hr ? CG12_HPAGE_24BIT_HR : CG12_HPAGE_24BIT);   \
        FB->ctl_sp->apu.haccess = CG12_HACCESS_24BIT;   \
        FB->ctl_sp->dpu.pln_sl_host = CG12_PLN_SL_24BIT;    \
        FB->ctl_sp->dpu.pln_rd_msk_host = CG12_PLN_RD_24BIT;    \
        FB->ctl_sp->dpu.pln_wr_msk_host = CG12_PLN_WR_24BIT;

#define CG12_SET_REG_TO_COLOR8(FB) \
		FB->ctl_sp->eic.host_control = 0;	\
        FB->ctl_sp->apu.hpage = (FB->is_hr ? CG12_HPAGE_8BIT_HR : CG12_HPAGE_8BIT);    \
        FB->ctl_sp->apu.haccess = CG12_HACCESS_8BIT;    \
        FB->ctl_sp->dpu.pln_sl_host = CG12_PLN_SL_8BIT; \
        FB->ctl_sp->dpu.pln_rd_msk_host = CG12_PLN_RD_8BIT; \
        FB->ctl_sp->dpu.pln_wr_msk_host = CG12_PLN_WR_8BIT;

#define CG12_SET_REG_TO_WID(FB) \
        FB->ctl_sp->apu.hpage = (FB->is_hr ? CG12_HPAGE_WID_HR : CG12_HPAGE_WID);    \
        FB->ctl_sp->apu.haccess = CG12_HACCESS_WID;    \
        FB->ctl_sp->dpu.pln_sl_host = CG12_PLN_SL_WID; \
        FB->ctl_sp->dpu.pln_rd_msk_host = CG12_PLN_RD_WID; \
        FB->ctl_sp->dpu.pln_wr_msk_host = CG12_PLN_WR_WID;

#define CG12_SET_REG_TO_ZBUF(FB) \
		FB->ctl_sp->eic.host_control = CG12_EIC_ZBUF;	\
        FB->ctl_sp->apu.hpage = (FB->is_hr ? CG12_HPAGE_ZBUF_HR : CG12_HPAGE_ZBUF);    \
        FB->ctl_sp->apu.haccess = CG12_HACCESS_ZBUF;    \
        FB->ctl_sp->dpu.pln_sl_host = CG12_PLN_SL_ZBUF; \
        FB->ctl_sp->dpu.pln_rd_msk_host = CG12_PLN_RD_ZBUF; \
        FB->ctl_sp->dpu.pln_wr_msk_host = CG12_PLN_WR_ZBUF;

#define CG12_SAVE_REG(FB)	\
		FB->eic_host_control = FB->ctl_sp->eic.host_control;	\
        FB->apu_hpage = FB->ctl_sp->apu.hpage;	\
        FB->apu_haccess = FB->ctl_sp->apu.haccess;	\
        FB->dpu_pln_sl_host = FB->ctl_sp->dpu.pln_sl_host;	\
        FB->dpu_pln_rd_msk_host = FB->ctl_sp->dpu.pln_rd_msk_host;	\
        FB->dpu_pln_wr_msk_host = FB->ctl_sp->dpu.pln_wr_msk_host;

#define CG12_RESTORE_REG(FB)	\
		FB->ctl_sp->eic.host_control = FB->eic_host_control;	\
        FB->ctl_sp->apu.hpage = FB->apu_hpage;	\
        FB->ctl_sp->apu.haccess = FB->apu_haccess;	\
        FB->ctl_sp->dpu.pln_sl_host = FB->dpu_pln_sl_host;	\
        FB->ctl_sp->dpu.pln_rd_msk_host = FB->dpu_pln_rd_msk_host;	\
        FB->ctl_sp->dpu.pln_wr_msk_host = FB->dpu_pln_wr_msk_host;

#define CG12_SETUP_PLANEMASK_COLOR8(FB, PLANEMASK) { \
        int	i; \
        i = PLANEMASK & 0xFF; \
        FB->ctl_sp->dpu.pln_wr_msk_host = i << 16 | i << 8 | i; \
        }

/* 
 * SET_REG macros for double buffering - assume the registers have been
 * set to COLOR24.
 */

#define CG12_SET_REG_TO_DRAW_DBL_0(FB) \
	FB->ctl_sp->eic.host_control |= CG12_EIC_DBL | CG12_EIC_RES1;	\
/* \
	FB->ctl_sp->apu.res2 = 0; \
*/ \
    FB->ctl_sp->eic.host_control &= ~CG12_EIC_RES0;	\
/* \
	FB->ctl_sp->apu.res2 = 0; \
*/ \
    FB->ctl_sp->eic.host_control &= ~CG12_EIC_READB;	\
    FB->ctl_sp->dpu.pln_rd_msk_host = 0xf0f0f0; \
    FB->ctl_sp->dpu.pln_wr_msk_host = 0xf0f0f0;

#define CG12_SET_REG_TO_DRAW_DBL_1(FB) \
	FB->ctl_sp->eic.host_control |= CG12_EIC_DBL | CG12_EIC_RES0;	\
/* \
	FB->ctl_sp->apu.res2 = 0; \
*/ \
    FB->ctl_sp->eic.host_control &= ~CG12_EIC_RES1;	\
/* \
	FB->ctl_sp->apu.res2 = 0; \
*/ \
    FB->ctl_sp->eic.host_control |= CG12_EIC_READB;	\
    FB->ctl_sp->dpu.pln_rd_msk_host = 0x0f0f0f; \
    FB->ctl_sp->dpu.pln_wr_msk_host = 0x0f0f0f;

#endif  /* _XGLI_GSINFO_H */
