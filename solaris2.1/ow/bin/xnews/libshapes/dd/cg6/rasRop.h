#ident "@(#)rasRop.h	23.5 91/12/09 SHAPES/CG6 SMI"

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
 *  Title:	rasRop.h - shapes cg6 specific ropio macros.
 * 
 *  Prologue: 	Macros for cg6 based pixel manipulation.
 *
 ****/
#ifndef	_ROP_CG6
#define	_ROP_CG6

/****
 *	FBC_DRAW() strobes fbc draw status register triggering
 *	a draw if data has status of FBC_DRAW_HARDWARE ie Not
 *	FBC_DRAW_EXCEPTION.
 ****/
#define FBC_DRAW()							\
    {									\
	if ((fbc_stat = FBC_RD(fbc, fbc_DRAWSTATUS)) < 0)		\
	  {								\
	    while (fbc_stat & FBC_DRAW_STATUS_FULL)			\
	      fbc_stat = FBC_RD(fbc, fbc_DRAWSTATUS);			\
	    if (fbc_stat < 0) ++fbc_err;				\
	  }								\
    }

/****
 *	FBC_BLIT() strobes fbc blit status register triggering
 *	a blit if data has status of FBC_BLIT_HARWARE ie Not
 *      FBC_DRAW_EXCEPTION.
 ****/
#define FBC_BLIT()							\
    {									\
	if  ((fbc_stat = FBC_RD(fbc, fbc_BLITSTATUS)) < 0)		\
	  {								\
	    while (fbc_stat & FBC_DRAW_STATUS_FULL)			\
	      fbc_stat = FBC_RD(fbc, fbc_BLITSTATUS);			\
	    if (fbc_stat < 0) ++fbc_err;				\
	  }								\
    }

/****
 *      Since primitive specific wrappers set up all private primitive
 *      data information, the rendering macros reduce to simply triggering
 *      the FBC by invoking FBC_DRAW, FBC_BLIT or FBC_FONT.
 ****/
#define Set_Pixel               FBC_DRAW
#define Fill_Scanline           FBC_DRAW
#define Fill_Quad	        FBC_DRAW
#define Fill_Rectangle          FBC_DRAW
#define Fill_Nxt_Rectangle      FBC_DRAW
#define Copy_Rectangle_Fast     FBC_BLIT

/****
 *
 *	Copy_Rectangle{1,8}8() copies a rectangle of 1/8 bit raster data
 *	from the private data pointer "sh_src_data" into the cg6 frame 
 *	bufer via the fbc font register.
 *
 *	Method: Font register is 32 bits wide so we can copy 4/32 pixels at
 *	a time. We progress horizonatally through the source data hence
 *	the x/y auto increment registers are set to 4/32 and 0 respectively.
 *	We want to access the source as words.
 *
 *	Local variable legend:
 *
 *	    height		# of scan lines to be copied.
 *	    cur_dy		current y coord of destination rectangle.
 *	    width		# of pixels per scan line to copy.
 *	    slb			# of bytes per complete scan line of source.
 *	    nxt_src_data	next scan line pixel of source data.
 *	    dcnt		fast working copy of width.
 *
 *  	Note: Source line bytes (slb) must be a multiple of 4.
 *
 */
#define	Copy_Rectangle88(sulx, slrx, dulx, duly, dlrx, dlry)		\
    {									\
FAST	Unsgn8	*nxt_src_data;						\
FAST	Sgn32	odd_cnt, dcnt, save_X0, save_X1;			\
	Sgn32	height = ((dlry) - (duly));				\
	Sgn32	cur_dy = (duly);					\
	Sgn32	width = ((dlrx) - (dulx) + 1);				\
	Unsgn32	slb = (Unsgn32)(sh_src_ras->RAS_LINEBYTES);		\
	Sgn32	cnt;							\
									\
	FBC_ST (fbc, fbc_AUTOINCY, 0);					\
	FBC_ST (fbc, fbc_AUTOINCX, 4);					\
   									\
	/* set clip window to shape element incase of alignment */	\
	FBC_ST (fbc, fbc_CLIPMINX, (dulx));				\
	FBC_ST (fbc, fbc_CLIPMINY, (duly));				\
	FBC_ST (fbc, fbc_CLIPMAXX, (dlrx));				\
	FBC_ST (fbc, fbc_CLIPMAXY, (dlry));				\
									\
	odd_cnt = ((Unsgn32) sh_src_data) & 3L;				\
	if (odd_cnt)							\
	  {								\
	    sh_src_data = (Unsgn8 *) ((Unsgn32)sh_src_data & ~3L);	\
	    save_X0 = (dulx) - odd_cnt;					\
	    save_X1 = (dulx) - odd_cnt + 3;				\
	  }								\
	else								\
	  { 								\
	    save_X0 = (dulx);						\
	    save_X1 = (dulx) + 3;					\
	  }								\
	cnt = odd_cnt + width;						\
									\
	while (height--)						\
	  {								\
	    nxt_src_data = (Unsgn8 *) ((Unsgn32)sh_src_data + slb);	\
	    FBC_ST (fbc, fbc_Y0, cur_dy++);				\
	    FBC_ST (fbc, fbc_X0, save_X0);				\
	    FBC_ST (fbc, fbc_X1, save_X1);				\
	    dcnt = cnt;							\
									\
	    while (dcnt >= 16)						\
	      {								\
		FBC_ST (fbc, fbc_FONT, *(Unsgn32 *)sh_src_data);	\
		sh_src_data = (Unsgn8 *)((Unsgn32 *)sh_src_data + 1);	\
		FBC_ST (fbc, fbc_FONT, *(Unsgn32 *)sh_src_data);	\
		sh_src_data = (Unsgn8 *)((Unsgn32 *)sh_src_data + 1);	\
		FBC_ST (fbc, fbc_FONT, *(Unsgn32 *)sh_src_data);	\
		sh_src_data = (Unsgn8 *)((Unsgn32 *)sh_src_data + 1);	\
		FBC_ST (fbc, fbc_FONT, *(Unsgn32 *)sh_src_data);	\
		sh_src_data = (Unsgn8 *)((Unsgn32 *)sh_src_data + 1);	\
		dcnt -= 16;						\
	      }								\
									\
	    while (dcnt > 0)						\
	      {								\
		FBC_ST (fbc, fbc_FONT, *(Unsgn32 *)sh_src_data);	\
		sh_src_data = (Unsgn8 *)((Unsgn32 *)sh_src_data + 1);	\
		dcnt -= 4;						\
	      }								\
									\
	    sh_src_data = nxt_src_data;					\
	  }								\
    }

/*
 *
 */
#define	Copy_Rectangle18(sulx, slrx, dulx, duly, dlrx, dlry)		\
    {									\
FAST	Unsgn8	*nxt_src_data;						\
FAST	Sgn32	odd_cnt, dcnt, save_X0, save_X1;			\
	Sgn32	height = ((dlry) - (duly));				\
	Sgn32	cur_dy = (duly);					\
	Sgn32	width = ((dlrx) - (dulx) + 1);				\
	Unsgn32	slb = (Unsgn32)(sh_src_ras->RAS_LINEBYTES);		\
	Sgn32	cnt;							\
									\
	FBC_ST (fbc, fbc_AUTOINCY, 0);					\
	FBC_ST (fbc, fbc_AUTOINCX, 32);					\
   									\
	/* set clip window to shape element incase of alignment */	\
	FBC_ST (fbc, fbc_CLIPMINX, (dulx));				\
	FBC_ST (fbc, fbc_CLIPMINY, (duly));				\
	FBC_ST (fbc, fbc_CLIPMAXX, (dlrx));				\
	FBC_ST (fbc, fbc_CLIPMAXY, (dlry));				\
									\
	if ((odd_cnt=((((Unsgn32)sh_src_data)&3)<<3) + ((sulx)&7)) > 0)	\
	  {								\
	    sh_src_data = (Unsgn8 *) ((Unsgn32)sh_src_data & ~3L);	\
	    save_X0 = (dulx) - odd_cnt;					\
	    save_X1 = (dulx) - odd_cnt + 31;				\
	  }								\
	else								\
	  { 								\
	    save_X0 = (dulx);						\
	    save_X1 = (dulx) + 31;					\
	  }								\
	cnt = odd_cnt + width;						\
									\
	while (height--)						\
	  {								\
	    nxt_src_data = (Unsgn8 *) ((Unsgn32)sh_src_data + slb);	\
	    FBC_ST (fbc, fbc_Y0, cur_dy++);				\
	    FBC_ST (fbc, fbc_X0, save_X0);				\
	    FBC_ST (fbc, fbc_X1, save_X1);				\
	    dcnt = cnt;							\
									\
	    while (dcnt >= 128)						\
	      {								\
	        FBC_ST (fbc, fbc_FONT, *(Unsgn32 *)sh_src_data);	\
		sh_src_data = (Unsgn8 *)((Unsgn32 *)sh_src_data + 1);	\
	        FBC_ST (fbc, fbc_FONT, *(Unsgn32 *)sh_src_data);	\
		sh_src_data = (Unsgn8 *)((Unsgn32 *)sh_src_data + 1);	\
	        FBC_ST (fbc, fbc_FONT, *(Unsgn32 *)sh_src_data);	\
		sh_src_data = (Unsgn8 *)((Unsgn32 *)sh_src_data + 1);	\
	        FBC_ST (fbc, fbc_FONT, *(Unsgn32 *)sh_src_data);	\
		sh_src_data = (Unsgn8 *)((Unsgn32 *)sh_src_data + 1);	\
	        dcnt -= 128;						\
	      }								\
									\
	    while (dcnt > 0)						\
	      {								\
	        FBC_ST (fbc, fbc_FONT, *(Unsgn32 *)sh_src_data);	\
		sh_src_data = (Unsgn8 *)((Unsgn32 *)sh_src_data + 1);	\
	        dcnt -= 32;						\
	      }								\
									\
	    sh_src_data = nxt_src_data;					\
	  }								\
    }



/*
 * Cg6_Tex_Raster_Opt_1_8
 *
 *          Copy pixels from 1 bit deep texture map to 8 bit deep dest
 *	region.  Always copies left to right, top to bottom.  This routine
 *	operates on 32 bits simultaneously.
 *
 */
#define Cg6_Tex_Raster_Opt_1_8						\
  {									\
FAST	Sgn32	dcnt, n, rdl, rfl;					\
FAST	Unsgn32	fpxls;							\
FAST	Unsgn32	*fi = (Unsgn32 *) ((Unsgn32) fill_lft_adr & ~3L);	\
	Unsgn32	*fti = (Unsgn32 *) ((Unsgn32) fill_base_y_adr & ~3L);	\
	Sgn32	cnt = (dst_right.x - dst_left.x) >> 5;			\
	Sgn32	cury = dst_left.y;					\
	Unsgn32	rclp = dst_left.x + 31;					\
									\
	FBC_ST(fbc, fbc_CLIPMINX, dst_left.x);				\
	FBC_ST(fbc, fbc_CLIPMAXX, dst_right.x);				\
	if (rclp > dst_right.x) rclp = dst_right.x;			\
 									\
	rdl = y_max - dst_left.y;					\
	rfl = fh - fill.y;						\
									\
	while (rdl)							\
	  {								\
	    n = (rdl < rfl) ? rdl : rfl;				\
	    rdl -= n;							\
	    while (--n >= 0)						\
	      {								\
		fpxls = *fi;						\
		if (fill.x > 0)						\
		  {							\
			fpxls <<= fill.x;				\
			fpxls |= (*fi >> (32 - fill.x));		\
		  }							\
		FBC_ST(fbc, fbc_Y0, cury++);				\
		FBC_ST(fbc, fbc_X0, dst_left.x);			\
		FBC_ST(fbc, fbc_X1, rclp);				\
		dcnt = cnt;						\
		while (dcnt >= 4)					\
		  {							\
		    FBC_ST(fbc, fbc_FONT, fpxls);			\
		    FBC_ST(fbc, fbc_FONT, fpxls);			\
		    FBC_ST(fbc, fbc_FONT, fpxls);			\
		    FBC_ST(fbc, fbc_FONT, fpxls);			\
		    dcnt -= 4;						\
		  }							\
		while (dcnt-- >= 0)					\
		  {							\
		    FBC_ST(fbc, fbc_FONT, fpxls);			\
		  }							\
		fi = (Unsgn32 *) ((Unsgn8 *) fi + flb);			\
	      }								\
	    fi = fti;							\
	    rfl = fh;							\
	  }								\
  }



/*
 * Cg6_Tex_Raster_1_8
 *
 *          Copy pixels from 1 bit deep texture map to 8 bit deep dest
 *	region.  Always copies top to bottom, left to right.  This routine
 *	operates on 32 bits simultaneously.
 *
 */
#define Cg6_Tex_Raster_1_8						\
  {									\
FAST	Unsgn32	*fi = (Unsgn32 *) ((Unsgn32) fill_strt_adr & ~3L);	\
	Unsgn32	*fti = (Unsgn32 *) (((Unsgn32) fill_base_y_adr 		\
					+ (fill_strt.x >> 3)) & ~3L);	\
	Unsgn32	*fill_lft_int = (Unsgn32 *) ((Unsgn32) fill_lft_adr & ~3L);\
	Unsgn32	*fill_strt_int;						\
FAST	Sgn32	fill_cnt = fill_width - (fill.x & ~31);			\
FAST	Sgn32	n, rdl, rfl;						\
FAST	Sgn32	lpxl, npxl, rclp;					\
	Unsgn32	fill_lft_skew;						\
	Sgn32	lclp;							\
									\
	fill_lft_skew = fill_base_x & 0x1F;				\
	fill_strt_int = fi;						\
	lpxl = dst_left.x - (fill_strt.x & 0x1F);			\
	lclp = dst_left.x;						\
	FBC_ST(fbc, fbc_CLIPMINX, lclp);				\
	FBC_ST(fbc, fbc_CLIPMAXX, dst_right.x);				\
	while (lpxl <= dst_right.x)					\
	  {								\
	    if (fill_cnt > 32) rclp = lpxl + 31;			\
	    else rclp = lpxl + fill_cnt - 1;				\
	    if (rclp > dst_right.x) rclp = dst_right.x;			\
	    if (rclp >= lclp)						\
	      {								\
		FBC_ST(fbc, fbc_Y0, dst_left.y);			\
		FBC_ST(fbc, fbc_X0, lpxl);				\
		FBC_ST(fbc, fbc_X1, rclp);				\
									\
		rdl =  y_max - dst_left.y;				\
		rfl = fh - fill.y;					\
		while (rdl)						\
		  {							\
		    n = (rdl < rfl)					\
			? rdl : rfl;					\
		    rdl -= n;						\
		    while (--n >= 0)					\
		      {							\
			FBC_ST(fbc, fbc_FONT, *fi);			\
			fi = (Unsgn32 *) ((Unsgn8 *) fi			\
				+ flb);					\
		      }							\
		    fi = fti;						\
		    rfl = fh;						\
		  }							\
	      }								\
	    if (fill_cnt < 32) npxl = lpxl + fill_cnt;			\
	    else npxl = lpxl + 32;					\
	    fill_cnt -= (npxl - lpxl);					\
	    lpxl = npxl;						\
	    if (fill_cnt > 0)						\
	      {								\
		fti++;							\
		fi = ++fill_strt_int;					\
	      }								\
	    else							\
	      {								\
		fti = (Unsgn32 *) fill_base_y_adr;			\
		fill_strt_int = fill_lft_int;				\
		fi = fill_strt_int;					\
		fill_cnt = fill_width;					\
		if (fill_lft_skew)					\
		  {							\
		    lclp = lpxl;					\
		    FBC_ST(fbc, fbc_CLIPMINX, lclp);			\
		    lpxl -= fill_lft_skew;				\
		  }							\
	      }								\
	  }								\
  }



/*
 * Cg6_Tex_Raster_8_8
 *
 *          Copy pixels from 8 bit deep texture map to 8 bit deep dest
 *	region.  Always copies top to bottom, left to right.  This routine
 *	operates on 32 bits simultaneously.
 *
 */
#define Cg6_Tex_Raster_8_8						\
  {									\
FAST	Sgn32	cnt, dlta;						\
FAST	Sgn32	n, rdl, rfl;						\
FAST	Sgn32	lpxl, rclp;						\
	Sgn32	cury = dst_left.y;					\
									\
	FBC_ST(fbc, fbc_CLIPMINX, dst_left.x);				\
	FBC_ST(fbc, fbc_CLIPMAXX, dst_right.x);				\
									\
	rdl =  y_max - dst_left.y;					\
	rfl = fh - fill.y;						\
									\
	if ((fill_height < 17) && ((fill_width == 2) || (fill_width == 4)))\
	  {								\
FAST	    Unsgn8 *fa = fill_strt_adr;					\
	    Unsgn8 *fta = (Unsgn8 *)((Unsgn32) fill_base_y_adr		\
					+ fill_strt.x);			\
	    Unsgn8 *fla = fill_lft_adr;					\
	    Unsgn8 *fsa = fa;						\
FAST	    Unsgn32 fi;							\
	    Sgn32  i, scnt = (dst_right.x - dst_left.x) >> 2;		\
	    union { Unsgn32 pxls; Unsgn8 pxl[4]; } f[17];		\
	    rclp = dst_left.x + 3;					\
	    if (rclp > dst_right.x) rclp = dst_right.x;			\
	    for (i = fh; i > 0; i--)					\
	      {								\
		dlta = fill_width - fill.x;				\
		for (fi = 0; fi < 4; fi++)				\
		  {							\
		    f[rfl].pxl[fi] = *fa++;				\
		    if (--dlta <= 0)					\
		      {							\
			dlta = fill_width;				\
			fa = fla;					\
		      }							\
		  }							\
		if (--rfl == 0)						\
		  {							\
		    fla = fta - fill.x;					\
		    fsa = fta;						\
		    fa = fsa;						\
		    rfl = fh;						\
		  }							\
		else							\
		  {							\
		    fla = (Unsgn8 *)((Unsgn32) fla + flb);		\
		    fsa = (Unsgn8 *)((Unsgn32) fsa + flb);		\
		    fa = fsa;						\
		  }							\
	      }								\
	    rfl = fh - fill.y;						\
	    while (rdl)							\
	      {								\
		n = (rdl < rfl)	? rdl : rfl;				\
		rdl -= n;						\
		while (--n >= 0)					\
		  {							\
		    fi = f[rfl].pxls;					\
		    FBC_ST(fbc, fbc_Y0, cury++);			\
		    FBC_ST(fbc, fbc_X0, dst_left.x);			\
		    FBC_ST(fbc, fbc_X1, rclp);				\
		    cnt = scnt;						\
		    while (cnt >= 4)					\
		      {							\
		    	FBC_ST(fbc, fbc_FONT, fi);			\
		    	FBC_ST(fbc, fbc_FONT, fi);			\
		    	FBC_ST(fbc, fbc_FONT, fi);			\
		    	FBC_ST(fbc, fbc_FONT, fi);			\
			cnt -= 4;					\
		      }							\
		    while (cnt-- >= 0)					\
		      {							\
		    	FBC_ST(fbc, fbc_FONT, fi);			\
		      }							\
		    if (--rfl == 0) rfl = fh;				\
		  }							\
	      }								\
	  }								\
	else								\
	  {								\
FAST	    Unsgn32 *fi = (Unsgn32 *) ((Unsgn32) fill_strt_adr & ~3L);	\
	    Unsgn32 *fti = (Unsgn32 *) (((Unsgn32) fill_base_y_adr	\
					+ fill_strt.x) & ~3L);		\
	    Unsgn32 *fli = (Unsgn32 *) ((Unsgn32) fill_lft_adr & ~3L);	\
	    Unsgn32 *fsi = fi;						\
	    Unsgn32 fls = fill_base_x & 0x3;				\
	    while (rdl)							\
	      {								\
		n = (rdl < rfl)	? rdl : rfl;				\
		rdl -= n;						\
		rfl -= n;						\
		while (--n >= 0)					\
		  {							\
		    cnt = fill_width - fill.x;				\
		    lpxl = dst_left.x - (fill_strt.x & 0x3);		\
		    dlta = 4 - (fill_strt.x & 0x3);			\
		    if (cnt > 4)					\
		      {							\
			rclp = lpxl + 3;				\
		        if (rclp > dst_right.x) rclp = dst_right.x;	\
		        FBC_ST(fbc, fbc_Y0, cury++);			\
		        FBC_ST(fbc, fbc_X0, lpxl);			\
		        FBC_ST(fbc, fbc_X1, rclp);			\
		      }							\
		    else						\
		      {							\
			rclp = dst_left.x + cnt - 1;			\
			if (dlta > cnt) dlta = cnt;			\
			if (rclp > dst_right.x) rclp = dst_right.x;	\
			FBC_ST(fbc, fbc_Y0, cury++);			\
			FBC_ST(fbc, fbc_X0, lpxl);			\
			FBC_ST(fbc, fbc_X1, rclp);			\
			FBC_ST(fbc, fbc_FONT, *fi++);			\
			lpxl = dst_left.x + dlta;			\
			if ((cnt -= dlta) > 0)				\
			  {						\
			    rclp = lpxl + cnt - 1;			\
			    if (rclp > dst_right.x) rclp = dst_right.x;	\
			    FBC_ST(fbc, fbc_X0, lpxl);			\
			    FBC_ST(fbc, fbc_X1, rclp);			\
			    FBC_ST(fbc, fbc_FONT, *fi);			\
			    lpxl += cnt;				\
			  }						\
			fi = fli;					\
			cnt = fill_width;				\
			dlta = 4 - fls;					\
			rclp = lpxl + 3;				\
			if (cnt < 4)					\
			    rclp = lpxl + cnt - 1;			\
			if (fls)					\
			  {						\
			    FBC_ST(fbc, fbc_CLIPMINX, lpxl);		\
			    lpxl -= fls;				\
			  }						\
			if (rclp > dst_right.x)				\
			    rclp = dst_right.x;				\
			FBC_ST(fbc, fbc_X0, lpxl);			\
			FBC_ST(fbc, fbc_X1, rclp);			\
		      }							\
		    while (lpxl <= dst_right.x)				\
		      {							\
			FBC_ST(fbc, fbc_FONT, *fi++);			\
			if ((cnt -= dlta) > 0)				\
			  {						\
			    lpxl += 4;					\
			    rclp = lpxl + 3;				\
			    if (cnt < 4)				\
			      {						\
				dlta = cnt;				\
				rclp = lpxl + cnt - 1;			\
			      }						\
			    else dlta = 4;				\
			  }						\
			else						\
			  {						\
			    lpxl += (cnt + dlta);			\
			    fi = fli;					\
			    cnt = fill_width;				\
			    dlta = 4 - fls;				\
			    rclp = lpxl + 3;				\
			    if (cnt < 4)				\
				rclp = lpxl + cnt - 1;			\
			    if (fls)					\
			      {						\
				FBC_ST(fbc, fbc_CLIPMINX, lpxl);	\
				lpxl -= fls;				\
				if (cnt > 4) rclp = lpxl + 3;		\
			      }						\
			    if (rclp > dst_right.x)			\
			        rclp = dst_right.x;			\
			    FBC_ST(fbc, fbc_X0, lpxl);			\
			    FBC_ST(fbc, fbc_X1, rclp);			\
			  }						\
		      }							\
		    fsi = (Unsgn32 *) (((Unsgn32) fsi			\
				    + flb) & ~3L);			\
		    fli = (Unsgn32 *) (((Unsgn32) fli			\
				    + flb) & ~3L);			\
		    fi = fsi;						\
		  }							\
		if (!rfl)						\
		  {							\
		    fi = fti;						\
		    fsi = fi;						\
		    fli =  (Unsgn32 *) ((Unsgn32) fill_base_y_adr	\
				    + fill_base_x & ~3L);		\
		    rfl = fh;						\
		  }							\
	      }								\
	  }								\
  }



/*
 * Step_Pixel(dir): Move one step in direction 'dir'.
 */
#define Step_Pixel(d)   CAT(Step_Pixel_,d)
 
/*
 * Step_Pixel_East: Move one step East.
 */
#define Step_Pixel_East		FBC_ST_PTREL(fbc, 1, 0) 

/*
 * Step_Pixel_West: Move one step West.
 */
#define Step_Pixel_West		FBC_ST_PTREL(fbc, -1, 0) 
 
/*
 * Step_Pixel_South: Move one step South.
 */
#define Step_Pixel_South	FBC_ST_PTREL(fbc, 0, 1) 
 
#endif	_ROP_CG6
