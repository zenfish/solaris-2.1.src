#ident "@(#)cg12gpsi.c	1.27 91/11/15 SHAPES/CG12 SMI"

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


#ifndef SH_NO_CG12
#if	defined(EGRET_ACCELERATION) || defined(EGRET_GLYPH_ACCELERATION)

#include <sys/types.h>
#include <sys/ioctl.h>
#ifdef SYSV
#include <pixrect/gpio.h>
#else
#include <sun/gpio.h>
#endif /* SYSV */
#include <pixrect/pixrect.h>
#include <pixrect/pr_planegroups.h>
#include <pixrect/gp1cmds.h>
#include <pixrect/cg12_var.h>

#include "di/shapes.h"
#include "sh_glyph.h"
#include "sh_CTX.h"
#include "sh_RAS.h"
#include "sh_CURSOR.h"
#include "sh_SHAPE.h"
#include "di/fb_render.h"
#include "cg12_plngrps.h"
#define ONE 1
#define PUT_FLOAT(p,a) { \
     float val;  \
     val= (a);   \
     GP1_PUT_F((p),(val)); \
     }

typedef struct {
	int ioctl_fd;
        u_int bitvec;
	u_int offset;
        u_int statblk;
	u_int mindev;
	u_int color;
	u_int planemask;
	u_int rop;
	u_int plngrp;
	u_int clip_size;
	u_int free_blocks;
	u_int space_avail;
        struct gp1_shmem *gpshmem;
	u_int *off_screen;
	u_short *ptr;	
	}EG_CTX;

typedef struct {
	int x;
	int y;
	}XY_PNTS;
typedef struct {
	int x;
	int y;
	}XYCOORD;
typedef struct {
	short x;
	short y;
	}XYSHORT;
typedef struct {
	XYSHORT min;
	XYSHORT max;
	}CLIP;

Unsgn16	sh_gp_rop_tab[] = {
	PIX_DST & PIX_NOT(PIX_DST),
	PIX_NOT(PIX_SRC | PIX_DST),
	PIX_NOT(PIX_SRC) & PIX_DST,	
	PIX_NOT(PIX_SRC),
	PIX_SRC & PIX_NOT(PIX_DST),	
	PIX_NOT(PIX_DST),
	PIX_SRC ^ PIX_DST,
	PIX_NOT(PIX_SRC & PIX_DST),
	PIX_SRC & PIX_DST,
	PIX_NOT(PIX_SRC) ^ PIX_DST,
	PIX_DST,
	PIX_NOT(PIX_SRC) | PIX_DST,
	PIX_SRC,
	PIX_SRC | PIX_NOT(PIX_DST),
	PIX_SRC | PIX_DST,
	PIX_DST | PIX_NOT(PIX_DST)
	};




#define PUT_SHORT(p,i)		(*(p)++ = (short) i)
#define SET_EGRET_PLANEMASK 1
#define SET_EGRET_COLOR 2
#define SET_EGRET_ROP 3
#define DIRECT_COLOR 32
#define RECT_CMD_SIZE 20
#define COPY_CMD_SIZE 20
#define CONTEXT_CMD_SIZE 50
#define TEX_CMD_SIZE 28
#define VEC_CMD_SIZE 28
#define PGON_CMD_SIZE 3
#define ZERO 0
#define ONE 1
#define FLT_ZERO 0.0

static EG_CTX egctx;
static u_short *cur_gptr;
static float xfs= 0.0, xscale = 1.0;
static float yfs= 0.0, yscale = 1.0;
static float zfs=0.0, zscale= (float)0xffff;
static u_int bcol;
static u_int cur_rop;
static u_int color;
static u_int planemask;

gp3_load_context(attrs)
FBATTR *attrs;
{
    u_short            *ptr;

    bcol = attrs->bcol;
    cur_rop = attrs->rop;
    color = egctx.color = attrs->col;
    planemask = egctx.planemask = attrs->plane_enable;
    egctx.rop = sh_gp_rop_tab[attrs->rop];
    /*
     * only effect the plane groups we actually accelerate.
     * avoid overlay, zbuffer etc.
     */
    switch (egctx.plngrp)
    {
	case PIXPG_WID:
	case PIXPG_8BIT_COLOR:
	case PIXPG_24BIT_COLOR:
	    if (egctx.plngrp != PIXPG_24BIT_COLOR)
	    {
		color = egctx.color &
		    ((egctx.plngrp == PIXPG_WID) ? 0x3f : 0xff);
		color = (color << 16) | (color << 8) | color;
		planemask = (egctx.planemask << 16) | (egctx.planemask << 8) |
		    egctx.planemask;
	    }
	    /* Work around for inoperative op code 0xA. */
	    if (attrs->rop == 5)
	    {
		if ((attrs->bcol == 0 && attrs->col == 1) ||
		    (attrs->bcol == 2 && attrs->col == 1))
		    egctx.rop = sh_gp_rop_tab[6];
	    }
    }
}

gp3_set_plngrp(plane_group)
u_int               plane_group;
{
    switch (plane_group)
    {
	case COLOR4_PG:
	case WID_PG:
	case WID2_PG:
	    egctx.plngrp = PIXPG_WID;
	    break;

	case COLOR8_PG:
	    egctx.plngrp = PIXPG_8BIT_COLOR;
	    break;

	case COLOR24_PG:
	    egctx.plngrp = PIXPG_24BIT_COLOR;
	    break;

	case ZBUF_PG:
	    egctx.plngrp = PIXPG_ZBUF;
	    break;

	default:
	    break;
    }
}

u_int *cg12_memadr()
{
   return( egctx.off_screen);
}
cg12_flush_gp(free_blocks)
int free_blocks;
{
u_short *ptr;
int status;
/*
 *   Add EOCL.
 */
     ptr= cur_gptr;
     if(free_blocks)
     {
         PUT_SHORT(ptr, GP1_EOCL | GP1_FREEBLKS);
         GP1_PUT_I(ptr,egctx.bitvec);
     }
     else
     {
         PUT_SHORT(ptr, GP1_EOCL );
     }
     egctx.free_blocks= free_blocks;
/*
 *	Post buffer using beginning pointer.
 */
#ifdef GPSI_DEBUG
 printf("gp1_post space left= %d bitvec=%x\n",egctx.space_avail,egctx.bitvec);
#endif
     status= gp1_post(egctx.gpshmem,egctx.offset,egctx.ioctl_fd);
     if(status < 0)
     {
	fprintf(stderr,"gp1_post failed!\n");
	exit(-1);
     }
     /*
     cur_gptr = (u_short *) egctx.gpshmem+egctx.offset;
     */
     cur_gptr = &((u_short *) egctx.gpshmem)[egctx.offset];
}
gp3_alloc(blocks)
int blocks;
{
	if(egctx.free_blocks)
	{
#ifdef GPSI_DEBUG
	printf("gp1_alloc called with blocks=%d\n",blocks);
#endif
         while(( egctx.offset =
	 gp1_alloc(egctx.gpshmem,blocks,&egctx.bitvec,egctx.mindev,egctx.ioctl_fd))
	  ==0);
#ifdef GPSI_DEBUG
	  printf("gp1_alloc returned offset= %d, bitvec=%x\n",egctx.offset,egctx.bitvec);
#endif
	  }
     cur_gptr = &((u_short *) egctx.gpshmem)[egctx.offset];
     egctx.space_avail= (blocks*512) - 4;
#ifdef GPSI_DEBUG
	printf(" space_avail=%d\n",egctx.space_avail);
#endif

}
gp3_fillrect(x,y,dx,dy)
int x,y,dx,dy;
{
u_short *ptr;
     if(egctx.space_avail < RECT_CMD_SIZE) 
     {
#ifdef GPSI_DEBUG
     printf("FILLRECT: command buffer overflow\n");
#endif
	cg12_flush_gp(1);
        gp3_alloc(1);
     }
     if(x < 0)x=0;
     if(y < 0)y=0;
     ptr = cur_gptr;
     PUT_SHORT(ptr,GP3_PR_ROP24_NF);
     PUT_SHORT(ptr, (egctx.plngrp << 8) | egctx.rop);
     PUT_SHORT(ptr,(short)x);
     PUT_SHORT(ptr,(short)y);
     PUT_SHORT(ptr,(short)dx);
     PUT_SHORT(ptr,(short)dy);
     GP1_PUT_I(ptr,color);
     GP1_PUT_I(ptr,planemask);
     cur_gptr= ptr;
     egctx.space_avail -= RECT_CMD_SIZE;
}
#ifdef PGON_TESTING
gp3_fillpoly(pnts,count)
XY_PNTS *pnts;
u_int count;
{
u_short *ptr;
static u_short nbnds=1;
static float x_coord,y_coord;
static int x1,y1,x2,y2;
u_int n;
     if(egctx.space_avail < (PGON_CMD_SIZE + count*4)) 
     {
	cg12_flush_gp(1);
        gp3_alloc(1);
     }
     ptr= cur_gptr;
     PUT_SHORT(ptr, GP2_XF_PGON_FLT_3D_RGB | GP1_SHADE_CONSTANT);
     PUT_SHORT(ptr,nbnds);
     PUT_SHORT(ptr,(short)count);
     for(n=0;n<count;n++)
     {
	x_coord= (float)pnts->x;
	y_coord= (float) pnts->y;
        PUT_FLOAT(ptr,x_coord);
        PUT_FLOAT(ptr,y_coord);
	PUT_FLOAT(ptr,FLT_ZERO);
	pnts++;
     }
     cur_gptr= ptr;
     egctx.space_avail -= (PGON_CMD_SIZE + (count*6));
}
#endif

gp3_copyrect(sx,sy,dx,dy,dw,dh)
u_int sx,sy,dx,dy,dw,dh;
{
u_short *ptr;
     if(egctx.space_avail < COPY_CMD_SIZE) 
     {
#ifdef GPSI_DEBUG
     printf("COPYRECT: command buffer overflow\n");
#endif
	cg12_flush_gp(1);
        gp3_alloc(1);
     }
     ptr= cur_gptr;
     PUT_SHORT(ptr,GP3_PR_ROP24_FF);
     PUT_SHORT(ptr, (egctx.plngrp << 8) | egctx.rop);
     PUT_SHORT(ptr,(short)dx);
     PUT_SHORT(ptr,(short)dy);
     PUT_SHORT(ptr,(short)dw);
     PUT_SHORT(ptr,(short)dh);
     PUT_SHORT(ptr,(short)sx);
     PUT_SHORT(ptr,(short)sy);
     GP1_PUT_I(ptr,planemask); /*planemask*/
     egctx.space_avail -= COPY_CMD_SIZE;
     cur_gptr = ptr;
}
gp3_vector(dx,dy,dw,dh,x1,y1,x2,y2)
short dx,dy,dw,dh,x1,y1,x2,y2;
{
u_short *ptr;
     if(egctx.space_avail < VEC_CMD_SIZE) 
     {
#ifdef GPSI_DEBUG
     printf("VECTOR: command buffer overflow\n");
#endif
	cg12_flush_gp(1);
        gp3_alloc(1);
     }
     ptr= cur_gptr;
     PUT_SHORT(ptr,GP3_PR_VEC24);
     PUT_SHORT(ptr, (egctx.plngrp << 8) | egctx.rop);
     PUT_SHORT(ptr,dx);
     PUT_SHORT(ptr,dy);
     PUT_SHORT(ptr,dw);
     PUT_SHORT(ptr,dh);
     PUT_SHORT(ptr,y1);
     PUT_SHORT(ptr,x1);
     PUT_SHORT(ptr,y2);
     PUT_SHORT(ptr,x2);
     GP1_PUT_I(ptr,color); /*color*/
     GP1_PUT_I(ptr,planemask); /*planemask*/
     egctx.space_avail -= VEC_CMD_SIZE;
     cur_gptr = ptr;
}
gp3_stipple(sx,sy,sw,sh,dx,dy,dw,dh)
u_int sx,sy,sw,sh,dx,dy,dw,dh;
{
u_short *ptr;
     if(egctx.space_avail < TEX_CMD_SIZE) 
     {
	cg12_flush_gp(1);
	gp3_alloc(1);
     }
     ptr= cur_gptr;
     PUT_SHORT(ptr,GP3_PR_ROP24_TEX);
     PUT_SHORT(ptr, (egctx.plngrp << 8) | egctx.rop);
     PUT_SHORT(ptr,(short)dx);
     PUT_SHORT(ptr,(short)dy);
     PUT_SHORT(ptr,(short)dw);
     PUT_SHORT(ptr,(short)dh);
     PUT_SHORT(ptr,(short)sx);
     PUT_SHORT(ptr,(short)sy);
     PUT_SHORT(ptr,(short)sw);
     PUT_SHORT(ptr,(short)sh);
     GP1_PUT_I(ptr,color); /*color*/
     GP1_PUT_I(ptr,planemask); /*planemask*/
     egctx.space_avail -= TEX_CMD_SIZE;
     cur_gptr = ptr;
}

gp3_mmap(fd)
int                 fd;
{
    static int          mapped = 0;
    struct fbgattr      attr;
    extern char        *cg12mmap();

    if (mapped)
	return;
    mapped = 1;

    egctx.ioctl_fd = fd;
    egctx.bitvec = 0;
    egctx.offset = 0;
    egctx.statblk = 0;
    if (ioctl(fd, GP1IO_GET_TRUMINORDEV, &egctx.mindev) == -1)
	fprintf(stderr, "gp3_mmap: Invalid minor device\n");
    egctx.color = 0x000000ff;
    egctx.planemask = 0xffffff;
    egctx.rop = PIX_SRC;
    egctx.plngrp = PIXPG_24BIT_COLOR;
    egctx.clip_size = 1;
    egctx.free_blocks = 1;
    egctx.space_avail = 0;
    egctx.gpshmem = (struct gp1_shmem *) cg12mmap(fd, NUM_PGS);
    ioctl(fd, FBIOGATTR, &attr);
    egctx.off_screen = (u_int *) (cg12mmap(fd, COLOR24_PG) +
	((attr.fbtype.fb_width * attr.fbtype.fb_height + CG12_DITHER_SIZE +
	    CG12_SOLID_PAT_SIZE + CG12_HOLLOW_PAT_SIZE) >> 3));
}

gp3_sync()
{
        gp1_sync(egctx.gpshmem,egctx.ioctl_fd);
}
#ifdef EGRET_GLYPH_ACCELERATION
gp3_batch_glyph(scr,dst,dim,gheight,gwidth,gly_count)
XYCOORD	*scr;		/* Screen Origin */
XYCOORD	*dst;		/* upper left corner of bounding box */
XYCOORD	*dim;		/* pixel dimensions of bounding box */
int gheight,gwidth, gly_count;
{
 
u_short *ptr;
u_short cur_dx,cur_dy;
int status;
FAST int n;

#ifdef GPSI_DEBUG
	printf("batch_glyph\n");
#endif DEBUG
	cg12_flush_gp(1);
	gp3_alloc(1);
	if(egctx.color==0) 
	{
		egctx.rop = sh_gp_rop_tab[2];
		color=bcol;
                if(egctx.plngrp==PIXPG_8BIT_COLOR)
		{
		     color=bcol& 0xff;
	             color = (color << 16)|(color<<8)|color;
		}
	}
	else
		egctx.rop= sh_gp_rop_tab[14];
	ptr=cur_gptr;
	PUT_SHORT(ptr,GP3_PR_ROP24_BATCH);
        PUT_SHORT(ptr, (egctx.plngrp << 8) | egctx.rop);
	PUT_SHORT(ptr,scr->x);
	PUT_SHORT(ptr,scr->y);
	PUT_SHORT(ptr,scr->x+dst->x);
	PUT_SHORT(ptr,scr->y+dst->y);
	PUT_SHORT(ptr,dim->x);
	PUT_SHORT(ptr,dim->y);
	PUT_SHORT(ptr,gwidth);
	PUT_SHORT(ptr,gheight);
	GP1_PUT_I(ptr,color);
	GP1_PUT_I(ptr,planemask);
	GP1_PUT_I(ptr,gly_count);
	PUT_SHORT(ptr,ZERO); 
	PUT_SHORT(ptr,ZERO); 
	for(n=1;n<gly_count;n++)
	{
	    PUT_SHORT(ptr,gwidth); /* No X offset */
	    PUT_SHORT(ptr,ZERO); 
	}

        PUT_SHORT(ptr, GP1_EOCL | GP1_FREEBLKS);
        GP1_PUT_I(ptr,egctx.bitvec); /*free allocated blocks*/
/*
 *	Restore proper PLN_WR_MASK_HOST bits.
 */
	cg12_restore_regs();

        status= gp1_post(egctx.gpshmem,egctx.offset,egctx.ioctl_fd);
	gp1_sync(egctx.gpshmem,egctx.ioctl_fd);
}
typedef struct 
		{
		unsigned ul : 4;
		unsigned ml : 4;
		unsigned mr : 4;
		unsigned lr : 4;
		}SHORT_NIBBLE;
union 
	{
		u_short word;
	        SHORT_NIBBLE nib;
	}bitdata_u;
	 
static int bit_swap[16] = {0,8,4,12,2,10,6,14,1,9,5,13,3,11,7,15};
/*
 **** NOTE **** revisit this routine for possible optimizing.
 */
/*
 * Inverse all nibble values to correct an Egret hardware bug.
 */
reverse_word(src,dst)
u_short *src;
u_short *dst;
{

	bitdata_u.word = *src;
	bitdata_u.nib.ul= bit_swap[bitdata_u.nib.ul];
	bitdata_u.nib.ml= bit_swap[bitdata_u.nib.ml];
	bitdata_u.nib.mr= bit_swap[bitdata_u.nib.mr];
	bitdata_u.nib.lr= bit_swap[bitdata_u.nib.lr];
	*dst= bitdata_u.word;
}
#endif
set_attrs(col,mask,rop)
int col,mask,rop;
{
FBATTR attrs;
	attrs.col=col;
	attrs.plane_enable=mask;
	attrs.rop=rop;
	gp3_load_context(&attrs);
}
#endif /* defined(EGRET_ACCELERATION) || defined(EGRET_GLYPH_ACCELERATION) */
#endif /*SH_NO_CG12*/
