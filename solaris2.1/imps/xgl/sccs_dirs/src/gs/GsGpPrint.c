/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ident	"@(#)GsGpPrint.c	1.8	92/10/23 SMI"	/* SOURCE	*/

/*
 *
 * from XGL2.0 "@(#)gpb_print.c 2.2 88/02/07 5080 gfx lib. Copyr 1987 Sun Micro"
 *
 *
 *	 @@@   @@@@   @@@@	    @@@@   @@@@	   @@@	 @   @	@@@@@
 *	@      @   @  @	  @	    @	@  @   @    @	 @@  @	  @
 *	@ @@@  @@@@   @@@@	    @@@@   @@@@	    @	 @ @ @	  @
 *	@   @  @      @	  @	    @	   @  @	    @	 @  @@	  @
 *	 @@@@  @      @@@@   @@@@@  @	   @   @   @@@	 @   @	  @
 *
 *	GPB_PRINT - print a gp buffer
 *
 *	This routine accepts start & end pointers in memory and prints
 *	the gp buffer they point to.
 *
 *
 *	Routines provided here:
 *
 *
 *	gpb_print (start,end)
 *		short	*start, *end
 *
 *
 *
 *	Edward A. Falk
 *	Sun Microsystems
 *
 *	November, 1986
 *
 *      Revision History
 *      August, 1990        Dan Petersen  - Added new GP commands
 *
 *
 *
 *
 **********/

#include <stdio.h>

#ifdef _SOLARIS1
#include <pixrect/gp1cmds.h>
#else
#include <sys/gp1cmds.h>
#endif

#define GP_MOVE_FLAG	1
#define GP_END_FLAG	0x8000


typedef union {
	  char		 *ch;
	  float		 *fl;
	  short		 *sh;
	  int		 *in;
	} PTR;


	PTR		ptr;


#ifndef GP1_PUT_F

/*
 * MACROS DEFINED IN 4.x
 */

#ifdef	mc68000

#define GP1_PUT_I(p,a)	( *((long *)(p))++ = (long)(a) )
#define GP1_PUT_F(p,a)	( *((float *)(p))++ = (float)(a) )
#define GP1_GET_I(p,a)	( (a) = *((long *)(p))++ )
#define GP1_GET_F(p,a)	( (a) = *((float *)(p))++ )

#else	mc68000

#define GP1_PUT_I(p,a)	GP1_PUT_F(p,a)
#define GP1_PUT_F(p,a)	( ((short *)(p))++ = ((short *)&(a))[0],	\
			  ((short *)(p))++ = ((short *)&(a))[1] )
#define GP1_GET_I(p,a)	GP1_PUT_F(p,a)
#define GP1_GET_F(p,a)	( ((short *)&(a))[0] = ((short *)(p))++,	\
			  ((short *)&(a))[1] = ((short *)(p))++ )

#endif	mc68000

#endif	GP1_PUT_F

#ifndef GP2_XF_TRISTAR_FLT_3D_RGB
#  define GP2_XF_TRISTAR_FLT_3D_RGB	(0x7d << 8)
#endif


int		vpdbg = 2;	/* debug flag */



void xgli_gs_gpb_print(pointer, end_ptr)
	short	*pointer, *end_ptr;
{


	int		i, n, exit_at_eocl;
	unsigned short	op, op2, arg;

	static char    *gpopcodes[] = {
	  "EOCL", "USE_CONTEXT", "PR_VEC", "PR_ROP_NF",
	  "PR_ROP_FF", "PR_PGON_SOL", "SET_ZBUF", "SET_HIDDEN_SURF",
	  "SET_MAT_NUM", "MUL_POINT_FLT_2D", "MUL_POINT_FLT_3D",
	  "XF_PGON_FLT_3D", "XF_PGON_FLT_2D", "corendcvec_3d",
	  "cgivec", "SET_CLIP_LIST", "SET_FB_NUM",
	  "SET_VWP_3D", "SET_VWP_2D", "SET_ROP", "SET_CLIP_PLANES",
	  "MUL_POINT_INT_2D", "MUL_POINT_INT_3D", "SET_FB_PLANES",
	  "SET_MAT_3D", "xfvec_3d", "passthru", "xfvec_2d",
	  "SET_COLOR", "SET_MAT_2D", "XF_PGON_INT_3D", "zoom",
	  "MUL_MAT_2D", "MUL_MAT_3D", "GET_MAT_2D", "GET_MAT_3D",
	  "PROC_LINE_FLT_3D", "PROC_PGON_FLT_3D", "PROC_PGON_FLT_2D",
	  "NOP",
	  "PR_LINE", "PR_POLYLINE", "SET_LINE_TEX", "SET_LINE_WIDTH",
	  "CGI_LINE", "XF_LINE_FLT_2D", "XF_LINE_FLT_3D", "XF_LINE_INT_3D",
	  "PR_PGON_TEX", "PR_ROP_TEX1", "PR_ROP_TEX8", "SET_PGON_TEX_BLK",
	  "SET_PGON_TEX", "SET_PGON_TEX_ORG_SCR",
	  "SET_PGON_TEX_ORG_XF_2D", "SET_PGON_TEX_ORG_XF_3D",
	  "SET_BKGND_COLOR", "XF_LINE_INT_2D", "XF_PGON_INT_2D",
	  "PROC_PGON_INT_2D", "PROC_LINE_FLT_2D", "PROC_LINE_INT_2D",
	  "PROC_LINE_INT_3D", "PROC_PGON_INT_3D", "SET_PICK_ID",
	  "SET_PICK_WINDOW", "GET_PICK",

	  "SET_PICK", "CLEAR_PICK", "XF_POINT_INT_2D", "XF_POINT_INT_3D",
	  "XF_POINT_FLT_2D", "XF_POINT_FLT_3D", "CLEAR_CONTEXT",
	  "SET_DEPTH_CUE", "SET_DEPTH_CUE_COLORS", "SET_DEPTH_CUE_PARAMETERS",
	  "na", "na", "na", "SET_RGB_COLOR", "PROC_PGON_FLT_3D_RGB", "na",
	  "XF_PGON_FLT_3D_RGB", "na", "SET_LIGHT", "na", "SET_REFLECTANCE",
	  "SET_EYE", "na", "SET_DITHER", "SET_LIGHT_OPTIONS", "na", "na", "na",
	  "na", "na", "na", "SET_DB_PLANES_RGB", "XF_SHADE_LINE_FLT_3D",
	  "SET_FB_PLANES_RGB", "XF_RECT_FLT_2D", "SET_TEXT_TYPE",
	  "SET_TEXT_PRECISION", "SET_TEXT_PATH", "SET_TEXT_FONT",
	  "SET_TEXT_EXPANSION", "SET_TEXT_SPACING", "SET_TEXT_MAP",
	  "LOAD_FONT", "text_attributes", "TEXT_INT_2D", "TEXT_FLT_2D",
	  "TEXT_INT_3D", "TEXT_FLT_3D", "SET_TEXT_MAT_NUM", "SET_CMAP_OFFSET",
	  "XF_TRISTRIP_FLT_3D_RGB", "na", "na", "na", "na", "na", "na", "na",
	  "XF_TRISTAR_FLT_3D_RGB"
	};

#define GPOP_MAX	      (sizeof(gpopcodes) / sizeof(char *))

	static char    *ptype[] = {"CONSTANT", "GOURAUD", "TEX",
				   "DIVIDE QUADS"};


	if (pointer == NULL)
	  return;
	if (end_ptr == NULL)
	{
	  exit_at_eocl = 1;
	  end_ptr = pointer + 0xFFFF;
	  /* Actually we should print until end of shared memory */
	}
	else
	{
	  exit_at_eocl = 0;
	}

	ptr.sh = pointer;
	while (ptr.sh < end_ptr)	/* til buffer end */
	{
	  op = (unsigned short) *ptr.sh++;
	  op2 = op >> 8;
	  arg = op & 0xff;
	  op &= 0xff00;
	  if (op2 > GPOP_MAX)		/* illegal opcode */
	  {
	    fprintf(stderr, "? %#4.4x\n", op);
	    continue;
	  }
	  fprintf(stderr, "GP?_%s", gpopcodes[op2]);
	  switch (op)
	  {
	  default:			/* opcode, no args */
	    fprintf(stderr, " | %#x\n", arg);
	    break;

/*
 * EOCL | [ FREEBLKS ]
 * (int) bit vector of blocks
 */
	  case GP1_EOCL:		/* end it all */
	    if (arg == GP1_FREEBLKS)
	    {
	      GP1_GET_I(ptr.sh, n);
	      fprintf(stderr, "\t| GP1_FREEBLKS, bv = %#8.8x\n", n);
	    }
	    else
	      fprintf(stderr, "\n");

	    if (exit_at_eocl)
	      return;
	    else
	      break;


/*
 * PR_VEC | mask
 * (short) cg2 index
 * (short) op
 * (short) color
 * (short) x_left
 * (short) y_top
 * (short) width
 * (short) height
 * (short) x0
 * (short) y0
 * (short) x1
 * (short) y1
 */
	  case GP1_PR_VEC:
	    {
	      short	      indx, rop, color, x, y, w, h, x0, y0, x1, y1;
	      indx = *ptr.sh++;
	      rop = *ptr.sh++;
	      color = *ptr.sh++;
	      x = *ptr.sh++;
	      y = *ptr.sh++;
	      w = *ptr.sh++;
	      h = *ptr.sh++;
	      x0 = *ptr.sh++;
	      y0 = *ptr.sh++;
	      x1 = *ptr.sh++;
	      y1 = *ptr.sh++;
	      fprintf(stderr, "\t| mask=%#x\n", arg);
	      fprintf(stderr, "cg2 index = %d\trop=%#x\tcolor=%#x\n", indx, rop, color);
	      fprintf(stderr, "x,y=(%d,%d)\tw,h=(%d,%d)\n", x, y, w, h);
	      fprintf(stderr, "x0,y0=(%d,%d)\tx1,y1=(%d,%d)\n", x0, y0, x1, y1);
	    }
	    break;


/*
 * PR_LINE | mask
 * (short) cg2 index
 * (short) op
 * (short) color
 * (short) x_left
 * (short) y_top
 * (short) width
 * (short) height
 * (short) x0
 * (short) y0
 * (short) x1
 * (short) y1
 * (short) width
 * (short) pattern[0]
 *	...
 * (short) pattern[n]
 * (short) null
 * (short) offset	| -- not present if pattern is empty
 * (short) options	|
 */
	  case GP1_PR_LINE:
	    {
	      short	      indx, rop, color, x, y, w, h, x0, y0, x1, y1;
	      short	      width, offset;
	      unsigned short  options;
	      indx = *ptr.sh++;
	      rop = *ptr.sh++;
	      color = *ptr.sh++;
	      x = *ptr.sh++;
	      y = *ptr.sh++;
	      w = *ptr.sh++;
	      h = *ptr.sh++;
	      x0 = *ptr.sh++;
	      y0 = *ptr.sh++;
	      x1 = *ptr.sh++;
	      y1 = *ptr.sh++;
	      width = *ptr.sh++;
	      fprintf(stderr, "\t| mask=%#x\n", arg);
	      fprintf(stderr, "cg2 index = %d\trop=%#x\tcolor=%#x\twidth=%d\n",
		     indx, rop, color, width);
	      fprintf(stderr, "x,y=(%d,%d)\tw,h=(%d,%d)\n", x, y, w, h);
	      fprintf(stderr, "x0,y0=(%d,%d)\tx1,y1=(%d,%d)\n", x0, y0, x1, y1);
	      if ((x = *ptr.sh++) != 0)
	      {
		do
		{
		  fprintf(stderr, "%d ", x);
		  x = *ptr.sh++;
		} while (x != 0);
		putchar('\n');
		offset = *ptr.sh++;
		options = *ptr.sh++;
		fprintf(stderr, "offset=%d\toptions=%#4.4x\n", offset, options);
	      }
	    }
	    break;


/*
 * PR_POLYLINE | mask
 * (short) cg2 index
 * (short) op
 * (short) color
 * (short) x_left
 * (short) y_top
 * (short) width
 * (short) height
 * (short) dx
 * (short) dy
 * (short) width
 * (short) pattern[0]
 *	...
 * (short) pattern[n]
 * (short) null
 * (short) offset	| -- not present if pattern is empty
 * (short) options	|
 * (short) x0
 * (short) y0
 *	...
 * (short) xn
 * (short) yn
 */
	  case GP1_PR_POLYLINE:
	    {
	      short	      indx, rop, color, x, y, w, h, dx, dy;
	      short	      width, offset;
	      unsigned short  options;
	      indx = *ptr.sh++;
	      rop = *ptr.sh++;
	      color = *ptr.sh++;
	      x = *ptr.sh++;
	      y = *ptr.sh++;
	      w = *ptr.sh++;
	      h = *ptr.sh++;
	      dx = *ptr.sh++;
	      dy = *ptr.sh++;
	      width = *ptr.sh++;
	      fprintf(stderr, "\t| mask=%#x\n", arg);
	      fprintf(stderr, "cg2 index = %d\trop=%#x\tcolor=%#x\twidth=%d\n",
		     indx, rop, color, width);
	      fprintf(stderr, "x,y=(%d,%d)\tw,h=(%d,%d)\n", x, y, w, h);
	      fprintf(stderr, "dx,dy=(%d,%d)\n", dx, dy);
	      if ((x = *ptr.sh++) != 0)
	      {
		do
		{
		  fprintf(stderr, "%d ", x);
		  x = *ptr.sh++;
		} while (x != 0);
		putchar('\n');
		offset = *ptr.sh++;
		options = *ptr.sh++;
		fprintf(stderr, "offset=%d\toptions=%#4.4x\n", offset, options);
	      }
	      n = *ptr.sh;
	      if (vpdbg > 1)
		for (i = 0; i < n; ++i)
		{
		  x = *ptr.sh++;
		  y = *ptr.sh++;
		  fprintf(stderr, "%d\t%d\t%d\n", i, x, y);
		}
	      else
		ptr.sh += n * 2;
	    }
	    break;


/*
 * PR_ROP_FF | mask
 * (short) cg2 index
 * (short) op
 * (short) x_left
 * (short) y_top
 * (short) width
 * (short) height
 * (short) dx
 * (short) dy
 * (short) dw
 * (short) dh
 * (short) x_left
 * (short) y_top
 * (short) width
 * (short) height
 * (short) sx
 * (short) sy
 */
	  case GP1_PR_ROP_FF:
	    {
	      short	      indx, rop, x, y, w, h, dx, dy, dw, dh;
	      indx = *ptr.sh++;
	      rop = *ptr.sh++;
	      x = *ptr.sh++;
	      y = *ptr.sh++;
	      w = *ptr.sh++;
	      h = *ptr.sh++;
	      dx = *ptr.sh++;
	      dy = *ptr.sh++;
	      dw = *ptr.sh++;
	      dh = *ptr.sh++;
	      fprintf(stderr, "\t| mask=%#x\n", arg);
	      fprintf(stderr, "cg2 index = %d\trop=%#x\n", indx, rop);
	      fprintf(stderr, "x,y=(%d,%d)\tw,h=(%d,%d)\n", x, y, w, h);
	      fprintf(stderr, "dx,dy=(%d,%d)\tdw,dh=(%d,%d)\n", dx, dy, dw, dh);
	      x = *ptr.sh++;
	      y = *ptr.sh++;
	      w = *ptr.sh++;
	      h = *ptr.sh++;
	      dx = *ptr.sh++;
	      dy = *ptr.sh++;
	      fprintf(stderr, "x,y=(%d,%d)\tw,h=(%d,%d)\n", x, y, w, h);
	      fprintf(stderr, "sx,sy=(%d,%d)\n", dx, dy);
	    }
	    break;

/*
 * PR_PGON_SOL | mask
 * (short) cg2 index
 * (short) op
 * (short) x_left
 * (short) y_top
 * (short) width
 * (short) height
 * (short) dx
 * (short) dy
 * (short) nbnds
 * (short) npts[0]
 *	...
 * (short) npts[nbnds-1]
 * (short) x0
 * (short) y0
 *	...
 * (short) xn
 * (short) yn
 */
	  case GP1_PR_PGON_SOL:
	    {
	      short	      indx, rop, x, y, w, h, dx, dy;
	      int	      nb, ne, nt = 0, i;
	      indx = *ptr.sh++;
	      rop = *ptr.sh++;
	      x = *ptr.sh++;
	      y = *ptr.sh++;
	      w = *ptr.sh++;
	      h = *ptr.sh++;
	      dx = *ptr.sh++;
	      dy = *ptr.sh++;
	      fprintf(stderr, "\t| mask=%#x\n", arg);
	      fprintf(stderr, "cg2 index = %d\trop=%#x\n", indx, rop);
	      fprintf(stderr, "x,y=(%d,%d)\tw,h=(%d,%d)\n", x, y, w, h);
	      fprintf(stderr, "dx,dy=(%d,%d)\n", dx, dy);
	      fprintf(stderr, "%d bounds\n", nb = *ptr.sh++);
	      for (i = 1; i <= nb; ++i)
	      {
		fprintf(stderr, "bound %d, %d edges\n", i, ne = *ptr.sh++);
		nt += ne;
	      }
	      i = 0;
	      if (vpdbg > 1)
		while (nt--)
		{
		  x = *ptr.sh++;
		  y = *ptr.sh++;
		  fprintf(stderr, "%d\t%d\t%d\n", ++i, x, y);
		}
	      else
		ptr.sh += 2 * nt;
	    }
	    break;

/*
 * SET_ROP
 * (short) pixrect-style raster op
 */
	  case GP1_SET_ROP:
	    fprintf(stderr, "\t%#x\n", *ptr.sh++);
	    break;

/*
 * SET_LINE_WIDTH width, 0
 */
	  case GP1_SET_LINE_WIDTH:
	    {
	      int	      width, opt;
	      width = *ptr.sh++, opt = *ptr.sh++;
	      fprintf(stderr, "\t%d, %d\n", width, opt);
	    }
	    break;

/*
 * SET_LINE_TEX pattern options offset
 */
	  case GP1_SET_LINE_TEX:
	    {
	      int	      i;

	      i = 0;
	      while (n = *ptr.sh++)	/* another texture word? */
	      {
		if (--i < 0)		/* 8 columns? */
		{
		  fprintf(stderr, "\n"); /* start another line */
		  i = 7;
		}
		fprintf(stderr, "  %d", (short) n);
	      }
	      n = *ptr.sh++;
	      fprintf(stderr, "\n  offset = %d, options = %d\n", n, *ptr.sh++);
	    }
	    break;
#ifdef OLD_STUFF
/*
 * SET_EF_TEX <16 word texture>
 */
	  case GP1_SET_EF_TEX:
	    {
	      int	      i, j;

	      fprintf(stderr, "\n");
	      for (j = 0; ++j <= 4;)
	      {
		for (i = 0; ++i <= 4;)
		  fprintf(stderr, "  %#4.4x", (short) * ptr.sh++);
		fprintf(stderr, "\n");
	      }
	    }
	    break;
#endif

/*
 * SET_PGON_TEX_ORG_SCR sx, sy
 * SET_PGON_TEX_ORG_XF_2D sx, sy
 * SET_PGON_TEX_ORG_XF_3D sx, sy, sz
 * SET_PGON_TEX depth, width, height, pattern
 */
	  case GP1_SET_PGON_TEX_ORG_SCR:
	    n = *ptr.sh++;
	    fprintf(stderr, " %d, %d\n", n, *ptr.sh++);
	    break;

	  case GP1_SET_PGON_TEX_ORG_XF_2D:
	    {
	      float	      f1, f2;

	      GP1_GET_F(ptr.sh, f1);
	      GP1_GET_F(ptr.sh, f2);
	      fprintf(stderr, " %f, %f\n", f1, f2);
	    }
	    break;

	  case GP1_SET_PGON_TEX_ORG_XF_3D:
	    {
	      float	      f1, f2, f3;

	      GP1_GET_F(ptr.sh, f1);
	      GP1_GET_F(ptr.sh, f2);
	      GP1_GET_F(ptr.sh, f3);
	      fprintf(stderr, " %f, %f, %f\n", f1, f2, f3);
	    }
	    break;

	  case GP1_SET_PGON_TEX:
	    {
	      int	      i, s, d, w, h;

	      d = *ptr.sh++;
	      w = *ptr.sh++;
	      h = *ptr.sh++;
	      fprintf(stderr, " depth=%d, width=%d, height=%d", d, w, h);
	      s = (d == 1) ? h * ((w + 15) >> 4) : (h * w + 1) >> 1;
	      i = 0;
	      while (--s >= 0)	/* for each texture word */
	      {
		if (--i < 0)		/* 8 columns? */
		{
		  fprintf(stderr, "\n\t");	/* start another line */
		  i = 7;
		}
		else
		  putchar(',');
		fprintf(stderr, "%#4.4x", (short) * ptr.sh++);
	      }
	      fprintf(stderr, "\n");
	    }
	    break;

/*
 * PR_ROP_NF | pixel planes mask
 * (short) frame buffer index
 * (short) raster op / color
 * clip rectangle (in device coordinates)
 *	(short) x origin of upper left corner
 *	(short) y origin of upper left corner
 *	(short) width in pixels
 *	(short) height in pixels
 * destination rectangle (with respect to clip rectangle)
 *	(short) x origin of upper left corner
 *	(short) y origin of upper left corner
 *	(short) width in pixels
 *	(short) height in pixels
 */
	  case GP1_PR_ROP_NF:
	    {
	      short	      indx, rop, x, y, w, h, dx, dy;
	      int	      nb, ne, nt = 0, i;
	      indx = *ptr.sh++;
	      rop = *ptr.sh++;
	      x = *ptr.sh++;
	      y = *ptr.sh++;
	      w = *ptr.sh++;
	      h = *ptr.sh++;
	      dx = *ptr.sh++;
	      dy = *ptr.sh++;

	      fprintf(stderr, " | mask=%#x\n", arg);
	      fprintf(stderr, "cg2 index = %d\trop=%#x\n", indx, rop);
	      fprintf(stderr, "x,y=(%d,%d)\tw,h=(%d,%d)\n", x, y, w, h);
	      fprintf(stderr, "dx,dy=(%d,%d)\n", dx, dy);
	      break;
	    }

/*
 * MUL_MAT_2D / MUL_MAT_3D
 * (short) matrix A
 * (short) matrix B
 * (short) matrix C
 */
	  case GP1_MUL_MAT_2D:
	  case GP1_MUL_MAT_3D:
	    {
	      int	      a, b, c;

	      a = *ptr.sh++;
	      b = *ptr.sh++;
	      c = *ptr.sh++;
	      fprintf(stderr, "\t%d, %d, %d\n", a, b, c);
	    }
	    break;

/*
 * SET_MAT_2D | matrix
 * (float) Mat[1,1]
 * (float) Mat[1,2]
 * (float) Mat[2,1]
 *	...
 * (float) Mat[3,2]
 */
	  case GP1_SET_MAT_2D:	/* matrix should follow */
	    fprintf(stderr, " | %d\n", arg);
mat2d:	    {
	      float	      m1, m2, m3, m4, m5, m6;

	      GP1_GET_F(ptr.sh, m1);
	      GP1_GET_F(ptr.sh, m2);
	      GP1_GET_F(ptr.sh, m3);
	      GP1_GET_F(ptr.sh, m4);
	      GP1_GET_F(ptr.sh, m5);
	      GP1_GET_F(ptr.sh, m6);

	      fprintf(stderr, "\t%f\t%f\n\t%f\t%f\n\t%f\t%f\n", m1, m2, m3, m4, m5, m6);
	      break;
	    }

/*
 * SET_MAT_3D | matrix
 * (float) Mat[1,1]
 * (float) Mat[1,2]
 *	...
 * (float) Mat[4,4]
 */
	  case GP1_SET_MAT_3D:	/* matrix should follow */
	    fprintf(stderr, " | %d\n", arg);
mat3d:	    {
	      float	      m1, m2, m3, m4;
	      for (n = 4; n--;) /* 4 x 4 matrix */
	      {
		GP1_GET_F(ptr.sh, m1);
		GP1_GET_F(ptr.sh, m2);
		GP1_GET_F(ptr.sh, m3);
		GP1_GET_F(ptr.sh, m4);
		fprintf(stderr, "\t%f\t%f\t%f\t%f\n", m1, m2, m3, m4);
	      }
	    }
	    break;

/*
 * GET_MAT_2D | matrix
 * (short) ready flag
 * (float) Mat[1,1]
 * ...
 * (float) Mat[3, 2]
 */
	  case GP1_GET_MAT_2D:
	    fprintf(stderr, " | %d, ready flag = %d\n", arg, *ptr.sh++);
	    goto mat2d;

/*
 * GET_MAT_3D | matrix
 * (short) ready flag
 * (float) Mat[1,1]
 * ...
 * (float) Mat[4,4]
 */
	  case GP1_GET_MAT_3D:
	    fprintf(stderr, " | %d, ready flag = %d\n", arg, *ptr.sh++);
	    goto mat3d;

/*
 * SET_VPW_2D
 * SET_VPW_3D
 * (float) X scale factor
 * (float) X origin of upper left
 * (float) Y scale factor
 * (float) Y origin of upper left
 */
	  case GP1_SET_VWP_2D:	/* set viewing transform */
	    {
	      float	      x, y, dx, dy;
	      GP1_GET_F(ptr.sh, x);
	      GP1_GET_F(ptr.sh, dx);
	      GP1_GET_F(ptr.sh, y);
	      GP1_GET_F(ptr.sh, dy);
	      fprintf(stderr, "	%f,%f  %f,%f\n", x, dx, y, dy);
	    }
	    break;



	  case GP1_SET_VWP_3D:
	    {
	      float	      x, y, z, dx, dy, dz;
	      GP1_GET_F(ptr.sh, x);
	      GP1_GET_F(ptr.sh, dx);
	      GP1_GET_F(ptr.sh, y);
	      GP1_GET_F(ptr.sh, dy);
	      GP1_GET_F(ptr.sh, z);
	      GP1_GET_F(ptr.sh, dz);
	      fprintf(stderr, "	%.2f,%.2f  %.2f,%.2f  %.2f,%.2f\n",
		     x, dx, y, dy, z, dz);
	    }
	    break;

/*
 * XFVEC_2D
 * (short) number of vectors (each vector is 2 endpoints)
 * (float) X coordinate of endpoint 1 |
 * (float) Y coordinate of endpoint 1 |------ vector 1
 * (float) X coordinate of endpoint 2 |
 * (float) Y coordinate of endpoint 2 |
 *	...
 * (float) X coordinate of endpoint 2n - 1 |
 * (float) Y coordinate of endpoint 2n - 1 |------- vector n
 * (float) X coordinate of endpoint 2n     |
 * (float) Y coordinate of endpoint 2n     |
 */
	  case GP1_XFVEC_2D:		/* vector list */
	    {
	      int	      i;
	      float	      x1, y1, x2, y2;

	      fprintf(stderr, "\t%d vectors\n", n = *ptr.sh++);
	      i = 0;
	      while (--n >= 0)	/* print vector endpoints */
	      {
		GP1_GET_I(ptr.sh, x1);
		GP1_GET_I(ptr.sh, y1);
		GP1_GET_I(ptr.sh, x2);
		GP1_GET_I(ptr.sh, y2);
		if (vpdbg > 1)
		  fprintf(stderr, "%d\t%f\t%f\n%f\t%f\n", ++i, x1, y1, x2, y2);
	      }
	    }
	    break;

/*
 * XFVEC_3D
 * (short) number of vectors (each vector is 2 endpoints)
 * (float) X coordinate of endpoint 1 |
 * (float) Y coordinate of endpoint 1 |
 * (float) Z coordinate of endpoint 1 |------- vector 1
 * (float) X coordinate of endpoint 2 |
 * (float) Y coordinate of endpoint 2 |
 * (float) Z coordinate of endpoint 2 |
 *	...
 * (float) X coordinate of endpoint 2n - 1 |
 * (float) Y coordinate of endpoint 2n - 1 |
 * (float) Z coordinate of endpoint 2n - 1 |------- vector n
 * (float) X coordinate of endpoint 2n     |
 * (float) Y coordinate of endpoint 2n     |
 * (float) Z coordinate of endpoint 2n     |
 */
	  case GP1_XFVEC_3D:		/* vector list */
	    {
	      int	      i;
	      float	      x1, y1, z1, x2, y2, z2;

	      fprintf(stderr, "\t%d vectors\n", n = *ptr.sh++);
	      i = 0;
	      while (--n >= 0)	/* print vector endpoints */
	      {
		GP1_GET_F(ptr.sh, x1);
		GP1_GET_F(ptr.sh, y1);
		GP1_GET_F(ptr.sh, z1);
		GP1_GET_F(ptr.sh, x2);
		GP1_GET_F(ptr.sh, y2);
		GP1_GET_F(ptr.sh, z2);
		if (vpdbg > 1)
		  fprintf(stderr, "%d\t%f\t%f\t%f\n\t%f\t%f\t%f\n",
			 ++i, x1, y1, z1, x2, y2, z2);
	      }
	    }
	    break;

/*
 * XF_LINE_FLT_3D
 * (short) move/draw flag, END FLAG CLEAR
 * (float) X coordinate of vector 1
 * (float) Y coordinate of vector 1
 * (float) Z coordinate of vector 1
 *	...
 * (short) move/draw flag, END FLAG SET
 * (float) X coordinate of endpoint N
 * (float) Y coordinate of endpoint N
 * (float) Z coordinate of endpoint N
 */
	  case GP1_XF_LINE_FLT_3D:
	    {
	      int	      i, n;
	      float	      x, y, z;

	      fprintf(stderr, "\n");
	      i = 0;
	      do
	      {
		n = *ptr.sh++;
		GP1_GET_F(ptr.sh, x);
		GP1_GET_F(ptr.sh, y);
		GP1_GET_F(ptr.sh, z);
		if (vpdbg > 1)
		  fprintf(stderr, "%d\t%s\t%f\t%f\t%f\n", ++i,
			 (n & GP_MOVE_FLAG) ? "move" : "draw", x, y, z);
	      }
	      while (!(n & GP_END_FLAG)  &&  ptr.sh < end_ptr) ;
	    }
	    break;
/*
 * XF_LINE_FLT_2D
 * (short) move/draw flag, END FLAG CLEAR
 * (float) X coordinate of vector 1
 * (float) Y coordinate of vector 1
 *	...
 * (short) move/draw flag, END FLAG SET
 * (float) X coordinate of endpoint N
 * (float) Y coordinate of endpoint N
 */
	  case GP1_XF_LINE_FLT_2D:
	    {
	      int	      i, n;
	      float	      x, y;

	      fprintf(stderr, "\n");
	      i = 0;
	      do
	      {
		n = *ptr.sh++;
		GP1_GET_F(ptr.sh, x);
		GP1_GET_F(ptr.sh, y);
		if (vpdbg > 1)
		  fprintf(stderr, "%d\t%s\t%f\t%f\n", ++i,
			 (n & GP_MOVE_FLAG) ? "move" : "draw", x, y);
	      }
	      while (!(n & GP_END_FLAG)  &&  ptr.sh < end_ptr) ;
	    }
	    break;

/*
 * XF_LINE_INT_3D
 * (short) move/draw flag, END FLAG CLEAR
 * (int) X coordinate of vector 1
 * (int) Y coordinate of vector 1
 * (int) Z coordinate of vector 1
 *	...
 * (short) move/draw flag, END FLAG SET
 * (int) X coordinate of endpoint N
 * (int) Y coordinate of endpoint N
 * (int) Z coordinate of endpoint N
 */
	  case GP1_XF_LINE_INT_3D:
	    {
	      int	      i, n;
	      int	      x, y, z;

	      fprintf(stderr, "\n");
	      i = 0;
	      do
	      {
		n = *ptr.sh++;
		GP1_GET_I(ptr.sh, x);
		GP1_GET_I(ptr.sh, y);
		GP1_GET_I(ptr.sh, z);
		if (vpdbg > 1)
		  fprintf(stderr, "%d\t%s\t%d\t%d\t%d\n", ++i,
			 (n & GP_MOVE_FLAG) ? "move" : "draw", x, y, z);
	      }
	      while (!(n & GP_END_FLAG)  &&  ptr.sh < end_ptr) ;
	    }
	    break;
/*
 * XF_LINE_INT_2D
 * (short) move/draw flag, END FLAG CLEAR
 * (int) X coordinate of vector 1
 * (int) Y coordinate of vector 1
 *	...
 * (short) move/draw flag, END FLAG SET
 * (int) X coordinate of endpoint N
 * (int) Y coordinate of endpoint N
 */
	  case GP1_XF_LINE_INT_2D:
	    {
	      int	      i, n;
	      int	      x, y;

	      fprintf(stderr, "\n");
	      i = 0;
	      do
	      {
		n = *ptr.sh++;
		GP1_GET_I(ptr.sh, x);
		GP1_GET_I(ptr.sh, y);
		if (vpdbg > 1)
		  fprintf(stderr, "%d\t%s\t%d\t%d\n", ++i,
			 (n & GP_MOVE_FLAG) ? "move" : "draw", x, y);
	      }
	      while (!(n & GP_END_FLAG)  &&  ptr.sh < end_ptr) ;
	    }
	    break;

/*
 * CORENDCVEC_3D
 * (short) number of vectors (each vector is 2 endpoints)
 * (int) X coordinate of endpoint 1 |
 * (int) Y coordinate of endpoint 1 |
 * (int) Z coordinate of endpoint 1 |------- vector 1
 * (int) X coordinate of endpoint 2 |
 * (int) Y coordinate of endpoint 2 |
 * (int) Z coordinate of endpoint 2 |
 *	...
 * (int) X coordinate of endpoint 2n - 1 |
 * (int) Y coordinate of endpoint 2n - 1 |
 * (int) Z coordinate of endpoint 2n - 1 |------- vector n
 * (int) X coordinate of endpoint 2n     |
 * (int) Y coordinate of endpoint 2n     |
 * (int) Z coordinate of endpoint 2n     |
 */
	  case GP1_CORENDCVEC_3D:	/* vector list */
	    {
	      int	      i;
	      int	      x1, y1, z1, x2, y2, z2;

	      fprintf(stderr, "\t%d vectors\n", n = *ptr.sh++);
	      i = 0;
	      while (--n >= 0)	/* print vector endpoints */
	      {
		GP1_GET_I(ptr.sh, x1);
		GP1_GET_I(ptr.sh, y1);
		GP1_GET_I(ptr.sh, z1);
		GP1_GET_I(ptr.sh, x2);
		GP1_GET_I(ptr.sh, y2);
		GP1_GET_I(ptr.sh, z2);
		if (vpdbg > 1)
		  fprintf(stderr, "%d\t%d\t%d\t%d\n\t%d\t%d\t%d\n",
			 ++i, x1, y1, z1, x2, y2, z2);
	      }
	      break;
	    }

/*
 * CGIVEC
 * (short) number of vectors (each vector is 2 endpoints)
 * (int) X coordinate of endpoint 1 |
 * (int) Y coordinate of endpoint 1 |------ vector 1
 * (int) X coordinate of endpoint 2 |
 * (int) Y coordinate of endpoint 2 |
 *	...
 * (int) X coordinate of endpoint 2n - 1 |
 * (int) Y coordinate of endpoint 2n - 1 |------- vector n
 * (int) X coordinate of endpoint 2n     |
 * (int) Y coordinate of endpoint 2n     |
 */
	  case GP1_CGIVEC:		/* vector list */
	    {
	      int	      i;
	      int	      x1, y1, x2, y2;

	      fprintf(stderr, "\t%d vectors\n", n = *ptr.sh++);
	      i = 0;
	      while (--n >= 0)	/* print vector endpoints */
	      {
		GP1_GET_I(ptr.sh, x1);
		GP1_GET_I(ptr.sh, y1);
		GP1_GET_I(ptr.sh, x2);
		GP1_GET_I(ptr.sh, y2);
		if (vpdbg > 1)
		  fprintf(stderr, "%d\t%d\t%d\n\t%d\t%d\n", ++i, x1, y1, x2, y2);
	      }
	      break;
	    }

/*
 * MUL_POINT_FLT_2D
 * (short) number of points
 * (float) X coordinate of point 1
 * (float) Y coordinate of point 1
 * (short) done flag
 *	...
 * (float) X coordinate of endpoint N
 * (float) Y coordinate of endpoint N
 * (short) done flag
 */
	  case GP1_MUL_POINT_FLT_2D:	/* transform a point list */
	    {
	      int	      i, n2, done;
	      float	      x, y;

	      fprintf(stderr, "\t%d points\n", n = *ptr.sh++);
	      i = 0;
	      n2 = n;
	      if (vpdbg <= 1 && n2 > 5)
		n2 = 5;
	      n -= n2;
	      while (--n2 >= 0) /* print points */
	      {
		GP1_GET_F(ptr.sh, x);
		GP1_GET_F(ptr.sh, y);
		done = *ptr.sh++;
		fprintf(stderr, "%d\t%f\t%f\t%d\n", ++i, x, y, done);
	      }
	      if (n > 0)
	      {
		fprintf(stderr, "\t...\n");
		ptr.fl += 2 * n;
		ptr.sh += n;
	      }
	    }
	    break;

/*
 * MUL_POINT_FLT_3D
 * (short) number of points
 * (float) X coordinate of point 1
 * (float) Y coordinate of point 1
 * (float) Z coordinate of point 1
 * (float) W coordinate of point 1
 * (short) done flag
 *	...
 * (float) X coordinate of endpoint N
 * (float) Y coordinate of endpoint N
 * (float) Z coordinate of endpoint N
 * (float) W coordinate of endpoint N
 * (short) done flag
 */
	  case GP1_MUL_POINT_FLT_3D:	/* transform a point list */
	    {
	      int	      i, n2, done;
	      float	      x, y, z, w;

	      fprintf(stderr, "\t%d points\n", n = *ptr.sh++);
	      i = 0;
	      n2 = n;
	      if (vpdbg <= 1 && n2 > 5)
		n2 = 5;
	      n -= n2;
	      while (--n2 >= 0) /* print points */
	      {
		GP1_GET_F(ptr.sh, x);
		GP1_GET_F(ptr.sh, y);
		GP1_GET_F(ptr.sh, z);
		GP1_GET_F(ptr.sh, w);
		done = *ptr.sh++;
		fprintf(stderr, "%d\t%f\t%f\t%f\t%f\t%d\n", ++i, x, y, z, w, done);
	      }
	      if (n)
	      {
		fprintf(stderr, "\t...\n");
		ptr.fl += 4 * n;
		ptr.sh += n;
	      }
	    }
	    break;

/*
 * MUL_POINT_INT_3D
 * (short) number of points
 * (int) X coordinate of point 1
 * (int) Y coordinate of point 1
 * (int) Z coordinate of point 1
 * (int) W coordinate of point 1
 * (short) done flag
 *	...
 * (int) X coordinate of endpoint N
 * (int) Y coordinate of endpoint N
 * (int) Z coordinate of endpoint N
 * (int) W coordinate of endpoint N
 * (short) done flag
 */
	  case GP1_MUL_POINT_INT_3D:	/* transform a point list */
	    {
	      int	      i, n2, done;
	      int	      x, y, z, w;

	      fprintf(stderr, "\t%d points\n", n = *ptr.sh++);
	      i = 0;
	      n2 = n;
	      if (vpdbg <= 1 && n2 > 5)
		n2 = 5;
	      n -= n2;
	      while (--n2 >= 0) /* print points */
	      {
		GP1_GET_I(ptr.sh, x);
		GP1_GET_I(ptr.sh, y);
		GP1_GET_I(ptr.sh, z);
		GP1_GET_I(ptr.sh, w);
		done = *ptr.sh++;
		fprintf(stderr, "%d\t%d\t%d\t%d\t%d\t%d\n", ++i, x, y, z, w, done);
	      }
	      if (n)
	      {
		fprintf(stderr, "\t...\n");
		ptr.in += 4 * n;
		ptr.sh += n;
	      }
	      break;
	    }

/*
 * MUL_POINT_INT_2D
 * (short) number of points
 * (int) X coordinate of point 1
 * (int) Y coordinate of point 1
 * (short) done flag
 *	...
 * (int) X coordinate of endpoint N
 * (int) Y coordinate of endpoint N
 * (short) done flag
 */
	  case GP1_MUL_POINT_INT_2D:	/* transform a point list */
	    {
	      int	      i, n2, done;
	      int	      x, y;

	      fprintf(stderr, "\t%d points\n", n = *ptr.sh++);
	      i = 0;
	      n2 = n;
	      if (vpdbg <= 1 && n2 > 5)
		n2 = 5;
	      n -= n2;
	      while (--n2 >= 0) /* print points */
	      {
		GP1_GET_I(ptr.sh, x);
		GP1_GET_I(ptr.sh, y);
		done = *ptr.sh++;
		fprintf(stderr, "%d\t%d\t%d\t%d\n", ++i, x, y, done);
	      }
	      if (n)
	      {
		fprintf(stderr, "\t...\n");
		ptr.in += 2 * n;
		ptr.sh += n;
	      }
	    }
	    break;

/*
 * PROC_LINE_FLT_3D
 * (short) number of vectors (each vector is 2 endpoints)
 * (short) clip flag		      |
 * (float) X coordinate of endpoint 1 |
 * (float) Y coordinate of endpoint 1 |
 * (float) Z coordinate of endpoint 1 |------- vector 1
 * (float) X coordinate of endpoint 2 |
 * (float) Y coordinate of endpoint 2 |
 * (float) Z coordinate of endpoint 2 |
 * (short) done flag		      |
 *	...
 * (short) clip flag			   |
 * (float) X coordinate of endpoint 2n - 1 |
 * (float) Y coordinate of endpoint 2n - 1 |
 * (float) Z coordinate of endpoint 2n - 1 |------- vector n
 * (float) X coordinate of endpoint 2n     |
 * (float) Y coordinate of endpoint 2n     |
 * (float) Z coordinate of endpoint 2n     |
 * (short) done flag			   |
 */
	  case GP1_PROC_LINE_FLT_3D:	/* transform a vector list */

	      /* this is tricky, the input is floating-point, but the
		 output is integer.  The format depends on whether or
		 not the 'done' flag is set.  We kludge and let
		 PROC_LINE_INT_3D handle this as a special case */

/*
 * PROC_LINE_INT_3D
 * (short) number of vectors (each vector is 2 endpoints)
 * (short) clip flag		    |
 * (int) X coordinate of endpoint 1 |
 * (int) Y coordinate of endpoint 1 |
 * (int) Z coordinate of endpoint 1 |------- vector 1
 * (int) X coordinate of endpoint 2 |
 * (int) Y coordinate of endpoint 2 |
 * (int) Z coordinate of endpoint 2 |
 * (short) done flag		    |
 *	...
 * (short) clip flag			 |
 * (int) X coordinate of endpoint 2n - 1 |
 * (int) Y coordinate of endpoint 2n - 1 |
 * (int) Z coordinate of endpoint 2n - 1 |------- vector n
 * (int) X coordinate of endpoint 2n     |
 * (int) Y coordinate of endpoint 2n     |
 * (int) Z coordinate of endpoint 2n     |
 * (short) done flag			 |
 */
	  case GP1_PROC_LINE_INT_3D:	/* transform a vector list */
	    {
	      int	      i, clip, done;

	      fprintf(stderr, "\t%d vectors\n", n = *ptr.sh++);
	      i = 0;
	      while (--n >= 0)	/* print vector endpoints */
		if (op == GP1_PROC_LINE_INT_3D || *(ptr.sh + 13) == 0)
		{
		  int		  x1, y1, z1, x2, y2, z2;
		  clip = *ptr.sh++;
		  GP1_GET_I(ptr.sh, x1);
		  GP1_GET_I(ptr.sh, y1);
		  GP1_GET_I(ptr.sh, z1);
		  GP1_GET_I(ptr.sh, x2);
		  GP1_GET_I(ptr.sh, y2);
		  GP1_GET_I(ptr.sh, z2);
		  done = *ptr.sh++;
		  fprintf(stderr, "%3d  %4d  %4d  %4d  %4d  %4d  %4d  %#x  %d\n",
			 ++i, x1, y1, z1, x2, y2, z2, clip, done);
		}
		else
		{
		  float		  x1, y1, z1, x2, y2, z2;
		  clip = *ptr.sh++;
		  GP1_GET_F(ptr.sh, x1);
		  GP1_GET_F(ptr.sh, y1);
		  GP1_GET_F(ptr.sh, z1);
		  GP1_GET_F(ptr.sh, x2);
		  GP1_GET_F(ptr.sh, y2);
		  GP1_GET_F(ptr.sh, z2);
		  done = *ptr.sh++;
		  fprintf(stderr, 
		    "%3d  %- 8g  %- 8g  %- 8g  %- 8g  %- 8g  %- 8g  %#x  %d\n",
		     ++i, x1, y1, z1, x2, y2, z2, clip, done);
		}
	    }
	    break;

/*
 * PROC_LINE_FLT_2D
 * (short) number of vectors (each vector is 2 endpoints)
 * (short) clip flag		      |
 * (float) X coordinate of endpoint 1 |
 * (float) Y coordinate of endpoint 1 |
 * (float) X coordinate of endpoint 2 |
 * (float) Y coordinate of endpoint 2 |
 * (short) done flag		      |
 *	...
 * (short) clip flag			   |
 * (float) X coordinate of endpoint 2n - 1 |
 * (float) Y coordinate of endpoint 2n - 1 |
 * (float) X coordinate of endpoint 2n     |
 * (float) Y coordinate of endpoint 2n     |
 * (short) done flag			   |
 */
	  case GP1_PROC_LINE_FLT_2D:	/* transform a vector list */
	      /* this is tricky, the input is floating-point, but the
		 output is integer.  The format depends on whether or
		 not the 'done' flag is set.  We kludge and let
		 PROC_LINE_INT_2D handle this as a special case */
/*
 * PROC_LINE_INT_2D
 * (short) number of vectors (each vector is 2 endpoints)
 * (short) clip flag		    |
 * (int) X coordinate of endpoint 1 |
 * (int) Y coordinate of endpoint 1 |
 * (int) X coordinate of endpoint 2 |
 * (int) Y coordinate of endpoint 2 |
 * (short) done flag		    |
 *	...
 * (short) clip flag			 |
 * (int) X coordinate of endpoint 2n - 1 |
 * (int) Y coordinate of endpoint 2n - 1 |
 * (int) X coordinate of endpoint 2n     |
 * (int) Y coordinate of endpoint 2n     |
 * (short) done flag			 |
 */
	  case GP1_PROC_LINE_INT_2D:	/* transform a vector list */
	    {
	      int	      i, clip, done;

	      fprintf(stderr, "\t%d vectors\n", n = *ptr.sh++);
	      i = 0;
	      while (--n >= 0)	/* print vector endpoints */
		if (op == GP1_PROC_LINE_INT_2D || *(ptr.sh + 9) == 0)
		{
		  int	      x1, y1, x2, y2;
		  clip = *ptr.sh++;
		  GP1_GET_I(ptr.sh, x1);
		  GP1_GET_I(ptr.sh, y1);
		  GP1_GET_I(ptr.sh, x2);
		  GP1_GET_I(ptr.sh, y2);
		  done = *ptr.sh++;
		  fprintf(stderr, "%3d  %4d  %4d  %4d  %4d  %#x  %d\n",
			 ++i, x1, y1, x2, y2, clip, done);
		}
		else
		{
		  float	      x1, y1, x2, y2;
		  clip = *ptr.sh++;
		  GP1_GET_F(ptr.sh, x1);
		  GP1_GET_F(ptr.sh, y1);
		  GP1_GET_F(ptr.sh, x2);
		  GP1_GET_F(ptr.sh, y2);
		  done = *ptr.sh++;
		  fprintf(stderr, "%3d  %- 8g  %- 8g  %- 8g  %- 8g  %#x  %d\n",
			 ++i, x1, y1, x2, y2, clip, done);
		}
	    }
	    break;

/*
 * GP1_PROC_PGON_INT_3D | [ SHADE_CONSTANT, SHADE_GOURAUD or SHADE_TEX ]
 * (short) number of edges
 * (short) number of vertices for edge 1
 * (short) number of vertices for edge 2
 *	...
 * (int) X coordinate of vertex 1 |
 * (int) Y coordinate of vertex 1 |
 * (int) Z coordinate of vertex 1 |
 * (short) color | G shaded only  |
 * (short) 0     |		  |
 *	...			  |---- edge 1
 * (int) X coordinate of vertex n |
 * (int) Y coordinate of vertex n |
 * (int) Z coordinate of vertex n |
 * (short) color | G shaded only  |
 * (short) 0     |		  |
 *	...
 * (int) X coordinate of vertex 1 |
 * (int) Y coordinate of vertex 1 |
 * (int) Z coordinate of vertex 1 |
 * (short) color | G shaded only  |
 * (short) 0     |		  |
 *	...			  |---- edge 2
 * (int) X coordinate of vertex n |
 * (int) Y coordinate of vertex n |
 * (int) Z coordinate of vertex n |
 * (short) color | G shaded only  |
 * (short) 0     |		  |
 * (short) maxshorts
 * (short) GP1_EOCL
 */

	case GP1_PROC_PGON_INT_2D:
	case GP1_PROC_PGON_INT_3D:
	case GP1_PROC_PGON_FLT_2D:
	case GP1_PROC_PGON_FLT_3D:
	    {
		int	dflag = (op == GP1_PROC_PGON_INT_3D) ||
				(op == GP1_PROC_PGON_FLT_3D) ;
		int	fflag = (op == GP1_PROC_PGON_FLT_2D) ||
				(op == GP1_PROC_PGON_FLT_3D) ;
		fprintf(stderr, " | SHADE_%s\n", ptype[arg]);
		show_poly(arg, dflag, fflag) ;
		fprintf(stderr, "ready flag = %d\n", n = *ptr.sh++) ;
		fprintf(stderr, "%4.4x\n", *ptr.sh++) ;
		if(n == 0  &&  ptr.sh < end_ptr)
		{
		  puts("processed polygon:") ;
		  show_poly(arg, dflag, 0) ;
		}
	    }
	    break ;


#ifdef	COMMENT
	case GP1_PROC_PGON_INT_3D:
	    fprintf(stderr, "\tSHADE_%s\n", ptype[arg]);
	    show_poly(arg, 1, 0) ;
	    fprintf(stderr, "ready flag = %d\n", n = *ptr.sh++) ;
	    fprintf(stderr, "%4.4x\n", *ptr.sh++) ;
	    if(n == 0  &&  ptr.sh < end_ptr)
	    {
	      puts("processed polygon:") ;
	      show_poly(arg, 1, 0) ;
	    }
	    break ;




	case GP1_PROC_PGON_FLT_2D:
	    fprintf(stderr, "\tSHADE_%s\n", ptype[arg]);
	    show_poly(arg, 0, 1) ;
	    fprintf(stderr, "ready flag = %d\n", n = *ptr.sh++) ;
	    fprintf(stderr, "%4.4x\n", *ptr.sh++) ;
	    if(n == 0  &&  ptr.sh < end_ptr)
	    {
	      puts("processed polygon:") ;
	      show_poly(arg, 0, 0) ;
	    }
	    break ;


	case GP1_PROC_PGON_FLT_3D:
	    fprintf(stderr, "\tSHADE_%s\n", ptype[arg]);
	    show_poly(arg, 1, 1) ;
	    fprintf(stderr, "ready flag = %d\n", n = *ptr.sh++) ;
	    fprintf(stderr, "%4.4x\n", *ptr.sh++) ;
	    if(n == 0  &&  ptr.sh < end_ptr)
	    {
	      puts("processed polygon:") ;
	      show_poly(arg, 1, 0) ;
	    }
	    break ;
#endif	COMMENT




/*
 * XF_PGON_INT_3D | [ SHADE_CONSTANT, SHADE_GOURAUD or SHADE_TEX ]
 * (short) number of edges
 * (short) number of vertices for edge 1
 * (short) number of vertices for edge 2
 *	...
 * (int) X coordinate of vertex 1 |
 * (int) Y coordinate of vertex 1 |
 * (int) Z coordinate of vertex 1 |
 * (short) color | G shaded only  |
 * (short) 0     |		  |
 *	...			  |---- edge 1
 * (int) X coordinate of vertex n |
 * (int) Y coordinate of vertex n |
 * (int) Z coordinate of vertex n |
 * (short) color | G shaded only  |
 * (short) 0     |		  |
 *	...
 * (int) X coordinate of vertex 1 |
 * (int) Y coordinate of vertex 1 |
 * (int) Z coordinate of vertex 1 |
 * (short) color | G shaded only  |
 * (short) 0     |		  |
 *	...			  |---- edge 2
 * (int) X coordinate of vertex n |
 * (int) Y coordinate of vertex n |
 * (int) Z coordinate of vertex n |
 * (short) color | G shaded only  |
 * (short) 0     |		  |
 */
	  case GP1_XF_PGON_INT_3D:	/* 3D polygon */
	    fprintf(stderr, "\tSHADE_%s\n", ptype[arg]);
	    show_poly(arg, 1, 0) ;
	    break;

/*
 * XF_PGON_INT_2D | [ SHADE_CONSTANT or SHADE_TEX ]
 * (short) number of edges
 * (short) number of vertices for edge 1
 * (short) number of vertices for edge 2
 *	...
 * (int) X coordinate of vertex 1 |
 * (int) Y coordinate of vertex 1 |
 *	...			  |---- edge 1
 * (int) X coordinate of vertex n |
 * (int) Y coordinate of vertex n |
 *	...
 * (int) X coordinate of vertex 1 |
 * (int) Y coordinate of vertex 1 |
 *	...			  |---- edge 2
 * (int) X coordinate of vertex n |
 * (int) Y coordinate of vertex n |
 */
	  case GP1_XF_PGON_INT_2D:	/* 2D polygon */
	    fprintf(stderr, "\tSHADE_%s\n", ptype[arg]);
	    show_poly(arg, 0, 0) ;
	    break;

/*
 * XF_PGON_FLT_3D | [ SHADE_CONSTANT, SHADE_GOURAUD or SHADE_TEX ]
 * (short) number of edges
 * (short) number of vertices for edge 1
 * (short) number of vertices for edge 2
 *	...
 * (float) X coordinate of vertex 1 |
 * (float) Y coordinate of vertex 1 |
 * (float) Z coordinate of vertex 1 |
 * (short) color | G shaded only    |
 * (short) 0     |		    |
 *	...			    |---- edge 1
 * (float) X coordinate of vertex n |
 * (float) Y coordinate of vertex n |
 * (float) Z coordinate of vertex n |
 * (short) color | G shaded only    |
 * (short) 0     |		    |
 *	...
 * (float) X coordinate of vertex 1 |
 * (float) Y coordinate of vertex 1 |
 * (float) Z coordinate of vertex 1 |
 * (short) color | G shaded only    |
 * (short) 0     |		    |
 *	...			    |---- edge 2
 * (float) X coordinate of vertex n |
 * (float) Y coordinate of vertex n |
 * (float) Z coordinate of vertex n |
 * (short) color | G shaded only    |
 * (short) 0     |		    |
 */
	  case GP1_XF_PGON_FLT_3D:	/* 3D polygon */
	    fprintf(stderr, "\tSHADE_%s\n", ptype[arg]);
	    show_poly(arg, 1, 1) ;
	    break;

/*
 * XF_PGON_FLT_2D
 * (short) number of edges
 * (short) number of vertices for edge 1
 * (short) number of vertices for edge 2
 *	...
 * (float) X coordinate of vertex 1 |
 * (float) Y coordinate of vertex 1 |
 *	...			    |---- edge 1
 * (float) X coordinate of vertex n |
 * (float) Y coordinate of vertex n |
 *	...
 * (float) X coordinate of vertex 1 |
 * (float) Y coordinate of vertex 1 |
 *	...			    |---- edge 2
 * (float) X coordinate of vertex n |
 * (float) Y coordinate of vertex n |
 */
	  case GP1_XF_PGON_FLT_2D:	/* 2D polygon */
	    fprintf(stderr, "\tSHADE_%s\n", ptype[arg & 0x07]);
	    show_poly(arg, 0, 1) ;
	    break;

/*
 * SET_CLIP_LIST
 * (short) # of rectangles
 * (short) X position of upper left |
 * (short) Y position of upper left |----- rectangle 1
 * (short) X dimension		    |
 * (short) Y dimension		    |
 * ...
 */
	  case GP1_SET_CLIP_LIST:	/* clip list */
	    {
	      int	      i;

	      i = 0;
	      n = *ptr.sh++;		/* how many rectangles */
	      fprintf(stderr, "\t%d\n", n);
	      while (--n >= 0)
	      {
		int		x, y, dx, dy;

		x = *ptr.sh++;
		y = *ptr.sh++;
		dx = *ptr.sh++;
		dy = *ptr.sh++;
		fprintf(stderr, "%d\t%d,%d  %d,%d\n", ++i, x, y, dx, dy);
	      }
	    }
	    break;
/*
 * SET_ZBUF
 * (short) value to store in Z buffer
 * (short) X position of upper left
 * (short) Y position of upper left
 * (short) X dimension
 * (short) Y dimension
 */
	  case GP1_SET_ZBUF:		/* Z buffer */
	    {
	      int	      x, y, dx, dy;

	      n = *ptr.sh++;
	      x = *ptr.sh++;
	      y = *ptr.sh++;
	      dx = *ptr.sh++;
	      dy = *ptr.sh++;
	      fprintf(stderr, "\t%d  %d,%d  %d,%d\n", n, x, y, dx, dy);
	    }
	    break;

/*#ifdef GP1_SET_PICK_ID*/
	  case GP1_SET_PICK_ID:
	    {
	      int	      a;
	      GP1_GET_I(ptr.sh, a);
	      fprintf(stderr, "\t%d\n", a);
	    }
	    break;

	  case GP1_SET_PICK_WINDOW:
	    {
	      int	      x, y, dx, dy;

	      x = *ptr.sh++;
	      y = *ptr.sh++;
	      dx = *ptr.sh++;
	      dy = *ptr.sh++;
	      fprintf(stderr, "\t%d,%d,%d,%d\n", x, y, dx, dy);
	    }
	    break;

	  case GP1_GET_PICK:
	    {
	      int	      a, b, c;

	      GP1_GET_I(ptr.sh, a);
	      b = *ptr.sh++;
	      c = *ptr.sh++;
	      fprintf(stderr, "\tid=%d\tcount=%d\tflag=%d\n", a, b, c);
	    }
	    break;
/*#endif*/

/*
 * SET_PICK | [PICK_OFF|PICK_DRAW|PICK_NODRAW]
 */

	  case GP1_SET_PICK:

	    if (arg == GP1_PICK_OFF)
	      fprintf(stderr, "\t| PICK_OFF\n");
	    else if (arg == GP1_PICK_DRAW)
	      fprintf(stderr, "\t| PICK_DRAW\n");
	    else
	      fprintf(stderr, "\t| PICK_NODRAW\n");

	    break;
/*
 * XF_POINT_FLT_2D
 * (short) scale
 * (short) dx
 * (short) dy
 * (short) marker_type
 * (short) npts
 * (float) x[1]
 * (float) y[1]
 *  .   .    .
 * (float) x[npts]
 * (float) y[npts]
 */

	  case GP1_XF_POINT_FLT_2D:
	    {
	      short scale, dx, dy, marker_type, npts, i;
	      float x, y;

	      scale = *ptr.sh++;
	      dx = *ptr.sh++;
	      dy = *ptr.sh++;
	      marker_type = *ptr.sh++;

	      fprintf(stderr, "\nscale = %d\tdx = %d\tdy = %d\n", scale, dx, dy);

	      switch (marker_type) {
		case GP1_MARKER_LINE:
		  npts = *ptr.sh++;
		  fprintf(stderr, "LINE: %d vertices:\n", npts);
		  while (npts--) {
		      if (*ptr.sh++)
			  fprintf(stderr, "Move: ");
		      else
			  fprintf(stderr, "Draw: ");
		      dx = *ptr.sh++;
		      dy = *ptr.sh++;
		      fprintf(stderr, "%d, %d\n", dx, dy);
		  }
		  break;

		case GP1_MARKER_POLY:
		  fprintf(stderr, "PGON");
		  break;

		case GP1_MARKER_CIRC:
		  fprintf(stderr, "CIRC");
		  break;

		case GP1_MARKER_FILL_CIRC:
		  fprintf(stderr, "FILL_CIRC");
		  break;

		case GP1_MARKER_PHIGS_DOT:
		  fprintf(stderr, "PHIGS_DOT");
		  break;

		case GP1_MARKER_PHIGS_PLUS:
		  fprintf(stderr, "PHIGS_PLUS");
		  break;

		case GP1_MARKER_PHIGS_STAR:
		  fprintf(stderr, "PHIGS_STAR");
		  break;

		case GP1_MARKER_PHIGS_CIRCLE:
		  fprintf(stderr, "PHIGS_CIRCLE");
		  break;

		case GP1_MARKER_PHIGS_CROSS:
		  fprintf(stderr, "PHIGS_CROSS");
		  break;

		case GP1_MARKER_PHIGS_SQUARE:
		  fprintf(stderr, "PHIGS_SQUARE");
		  break;

		case GP1_MARKER_PHIGS_BOW_NE:
		  fprintf(stderr, "PHIGS_BOW_NE");
		  break;

		case GP1_MARKER_PHIGS_BOW_NW:
		  fprintf(stderr, "PHIGS_BOW_NW");
		  break;

		default:
		  fprintf(stderr, "Unkown Marker Type");
		}

	      npts = *ptr.sh++;
	      fprintf(stderr, "\nnpts = %d\n", npts);

	      for (i = 0; i < npts; i++)
		{
	
		  GP1_GET_F (ptr.sh, x);
		  GP1_GET_F (ptr.sh, y);
		  fprintf(stderr, "  x[%d] = %f\ty[%d] = %f\n", i + 1, x, i + 1, y);
		}
	    }
	    break;


/*
 * XF_POINT_FLT_3D
 * (short) scale
 * (short) dx
 * (short) dy
 * (short) marker_type
 * (short) npts
 * (float) x[1]
 * (float) y[1]
 * (float) z[1]
 *  .   .    .
 * (float) x[npts]
 * (float) y[npts]
 * (float) z[npts]
 */

	  case GP1_XF_POINT_FLT_3D:
	    {
	      short scale, dx, dy, marker_type, npts, i;
	      float x, y, z;

	      scale = *ptr.sh++;
	      dx = *ptr.sh++;
	      dy = *ptr.sh++;
	      marker_type = *ptr.sh++;
	      npts = *ptr.sh++;

	      fprintf(stderr, "\nscale = %d\tdx = %d\tdy = %d\n", scale, dx, dy);

	      switch (marker_type)
		{
		case GP1_MARKER_LINE:
		  fprintf(stderr, "LINE");
		  break;

		case GP1_MARKER_POLY:
		  fprintf(stderr, "PGON");
		  break;

		case GP1_MARKER_CIRC:
		  fprintf(stderr, "CIRC");
		  break;

		case GP1_MARKER_FILL_CIRC:
		  fprintf(stderr, "FILL_CIRC");
		  break;

		case GP1_MARKER_PHIGS_DOT:
		  fprintf(stderr, "PHIGS_DOT");
		  break;

		case GP1_MARKER_PHIGS_PLUS:
		  fprintf(stderr, "PHIGS_PLUS");
		  break;

		case GP1_MARKER_PHIGS_STAR:
		  fprintf(stderr, "PHIGS_STAR");
		  break;

		case GP1_MARKER_PHIGS_CIRCLE:
		  fprintf(stderr, "PHIGS_CIRCLE");
		  break;

		case GP1_MARKER_PHIGS_CROSS:
		  fprintf(stderr, "PHIGS_CROSS");
		  break;

		case GP1_MARKER_PHIGS_SQUARE:
		  fprintf(stderr, "PHIGS_SQUARE");
		  break;

		case GP1_MARKER_PHIGS_BOW_NE:
		  fprintf(stderr, "PHIGS_BOW_NE");
		  break;

		case GP1_MARKER_PHIGS_BOW_NW:
		  fprintf(stderr, "PHIGS_BOW_NW");
		  break;

		default:
		  fprintf(stderr, "Unkown Marker Type");
		}

	      fprintf(stderr, "\n npts = %d\n", npts);

	      for (i = 0; i < npts; i++)
		{
	
		  GP1_GET_F (ptr.sh, x);
		  GP1_GET_F (ptr.sh, y);
		  GP1_GET_F (ptr.sh, z);
		  fprintf(stderr, "  x[%d] = %f\ty[%d] = %f\tz[%d] = %f\n",
			  i + 1, x, i + 1, y, i + 1, z);
		}
	    }
	    break;

/*
 * SET_DEPTH_CUE | [DEPTH_CUE_OFF|DEPTH_CUE_ON]
 */

	  case GP1_SET_DEPTH_CUE:

	    if (arg == GP1_DEPTH_CUE_OFF)
	      fprintf(stderr, "\t| DEPTH_CUE_OFF\n");
	    else
	      fprintf(stderr, "\t| DEPTH_CUE_ON\n");

	    break;
/*
 * SET_DEPTH_CUE_COLORS | RGB_COLOR_TRIPLE
 * (float) front_red
 * (float) front_green
 * (float) front_blue
 * (float) back_red
 * (float) back_green
 * (float) back_blue
 *
 * SET_DEPTH_CUE_COLORS | [RGB_COLOR_PACK | INDEX_COLOR]
 * (int) front_color
 * (int) back_color
 */

	  case GP1_SET_DEPTH_CUE_COLORS:
	    {
	      float r, g, b;
	      int f, bk;

	      if (arg == GP2_INDEX_COLOR)
		fprintf(stderr, "\t| INDEX_COLOR\n");
	      else if (arg == GP2_RGB_COLOR_TRIPLE)
		fprintf(stderr, "\t| RGB_COLOR_TRIPLE\n");
	      else
		fprintf(stderr, "\t| RGB_COLOR_PACK\n");

	      if (arg == GP2_RGB_COLOR_TRIPLE)
		{
		  GP1_GET_F (ptr.sh, r);
		  GP1_GET_F (ptr.sh, g);
		  GP1_GET_F (ptr.sh, b);
		  fprintf(stderr, "  Front\tred: %f\tgreen: %f\tblue: %f\n", r, g, b);

		  GP1_GET_F (ptr.sh, r);
		  GP1_GET_F (ptr.sh, g);
		  GP1_GET_F (ptr.sh, b);
		  fprintf(stderr, "  Back\tred: %f\tgreen: %f\tblue: %f\n", r, g, b);
		}
	      else
		{
		  GP1_GET_I (ptr.sh, f);
		  GP1_GET_I (ptr.sh, bk);
		  fprintf(stderr, "  Front: %#x\tBack: %#x\n", f, bk);
		}
	    }
	    break;

/* SET_DEPTH_CUE_PARAMETERS
 * (float) front_scale
 * (float) front_plane
 * (float) back_scale
 * (float) back_plane
 * (float) back_red
 * (float) back_green
 * (float) back_blue
 */

	  case GP2_SET_DEPTH_CUE_PARAMETERS:
	    {
	      float fp, fs, bp, bs, r, g, b;

	      GP1_GET_F (ptr.sh, fs);
	      GP1_GET_F (ptr.sh, fp);
	      GP1_GET_F (ptr.sh, bs);
	      GP1_GET_F (ptr.sh, bp);
	      GP1_GET_F (ptr.sh, r);
	      GP1_GET_F (ptr.sh, g);
	      GP1_GET_F (ptr.sh, b);

	      fprintf(stderr, "\n  front_plane: %f\tfront_scale: %f\n", fp, fs);
	      fprintf(stderr, "  back_plane: %f\tback_scale: %f\n", bp, bs);
	      fprintf(stderr, "  back_red: %f\tback_green: %f\tback_blue: %f\n", r, g, b);
	    }
	    break;

/*
 * SET_RGB_COLOR | RGB_COLOR_TRIPLE
 * (float) red
 * (float green
 * (float) blue
 *
 * SET_RGP_COLOR | RGB_COLOR_PACK
 * (int) null:8 red:8 green:8 blue:8
 */
	  case GP2_SET_RGB_COLOR:
	    {
	      float r, g, b;
	      unsigned int i;

	      if (arg == GP2_RGB_COLOR_TRIPLE)
		{
		  fprintf(stderr, "\t| RGB_COLOR_TRIPLE\n");
		  GP1_GET_F (ptr.sh, r);
		  GP1_GET_F (ptr.sh, g);
		  GP1_GET_F (ptr.sh, b);
		  fprintf(stderr, "red: %f\tgreen: %f\tblue %f\n", r, g, b);
		}
	      else
		{
		  fprintf(stderr, "\t| RGB_COLOR_PACK\n");
		  GP1_GET_I (ptr.sh, i);
		  fprintf(stderr, "Packed color: %#x\n", i);
		}
	    }
	    break;

/*
 * PROC_PGON_FLT_3D_RGB
 */
	  case GP2_PROC_PGON_FLT_3D_RGB:
	    fprintf(stderr, "** Not yet implimented - rest of dump is garbage\n");
	    break;

/*
 * XF_PGON_FLT_3D_RGB
 * see pages 63 - 68
 */

	  case GP2_XF_PGON_FLT_3D_RGB:
	    {

	      float  x, y, z;

	      switch (arg)
		{
		case GP1_SHADE_CONSTANT:

		  fprintf(stderr, "\t| SHADE_CONSTANT\n");
		  show_poly (-1, 1, 1);
		  break;

		case GP1_SHADE_CONSTANT | GP2_DIVIDE_QUADS:

		  fprintf(stderr, "\t| SHADE_CONSTANT|DIVIDE_QUADS\n");
		  show_poly (-1, 1, 1);
		  break;

		case GP2_VERTEX_NORMALS:

		  fprintf(stderr, "\t| VERTEX_NORMALS\n");
		  show_poly_norm_or_color (arg);
		  break;

		case GP2_VERTEX_NORMALS | GP2_DIVIDE_QUADS:

		  fprintf(stderr, "\t| VERTEX_NORMALS|DIVIDE_QUADS\n");
		  show_poly_norm_or_color (arg & ~GP2_DIVIDE_QUADS);
		  break;

		case GP2_RGB_COLOR_TRIPLE:

		  fprintf(stderr, "\t| RGB_COLOR_TRIPLE\n");
		  show_poly_norm_or_color (arg);
		  break;

		case GP2_RGB_COLOR_TRIPLE | GP2_DIVIDE_QUADS:

		  fprintf(stderr, "\t| RGB_COLOR_TRIPLE|DIVIDE_QUADS\n");
		  show_poly_norm_or_color (arg & ~GP2_DIVIDE_QUADS);
		  break;

		case GP2_VERTEX_NORMALS | GP2_RGB_COLOR_TRIPLE:

		  fprintf(stderr, "\t| VERTEX_NORMALS|RGB_COLOR_TRIPLE\n");
		  show_poly_norm_or_color (arg);
		  break;

		case GP2_VERTEX_NORMALS | GP2_RGB_COLOR_TRIPLE | GP2_DIVIDE_QUADS:

		  fprintf(stderr, "\t| VERTEX_NORMALS|RGB_COLOR_TRIPLE|DIVIDE_QUADS\n");
		  show_poly_norm_or_color (arg & ~GP2_DIVIDE_QUADS);
		  break;

		case GP2_RGB_COLOR_PACK:

		  fprintf(stderr, "\t| RGB_COLOR_PACK\n");
		  show_poly_norm_or_color (arg);
		  break;

		case GP2_RGB_COLOR_PACK | GP2_DIVIDE_QUADS:

		  fprintf(stderr, "\t| RGB_COLOR_PACK|DIVIDE_QUADS\n");
		  show_poly_norm_or_color (arg & ~GP2_DIVIDE_QUADS);
		  break;

		case GP2_VERTEX_NORMALS | GP2_RGB_COLOR_PACK:

		  fprintf(stderr, "\t| (VERTEX_NORMALS|COLOR_PACK)\n");
		  show_poly_norm_or_color (arg);
		  break;

		case GP2_VERTEX_NORMALS | GP2_RGB_COLOR_PACK | GP2_DIVIDE_QUADS:

		  fprintf(stderr, "\t| VERTEX_NORMALS|COLOR_PACK|DIVIDE_QUADS\n");
		  show_poly_norm_or_color (arg & ~GP2_DIVIDE_QUADS);
		  break;

		case GP2_POLYGON_NORMAL:

		  fprintf(stderr, "\t| POLYGON_NORMAL\n");
		  
		  GP1_GET_F (ptr.sh, x);
		  GP1_GET_F (ptr.sh, y);
		  GP1_GET_F (ptr.sh, z);
		  fprintf(stderr, "P Norms:\tx:%f\ty:%f\tz:%f\n", x, y, z);

		  show_poly (-1, 1, 1);
		  break;

		case GP2_POLYGON_NORMAL | GP2_DIVIDE_QUADS:

		  fprintf(stderr, "\t| POLYGON_NORMAL|DIVIDE_QUADS\n");

		  GP1_GET_F (ptr.sh, x);
		  GP1_GET_F (ptr.sh, y);
		  GP1_GET_F (ptr.sh, z);
		  fprintf(stderr, "P Norms:\tx:%f\ty:%f\tz:%f\n", x, y, z);

		  show_poly (-1, 1, 1);
		  break;

		case GP2_POLYGON_NORMAL | GP2_VERTEX_NORMALS:

		  fprintf(stderr, "\t| POLYGON_NORMAL|VERTEX_NORMALS\n");

		  GP1_GET_F (ptr.sh, x);
		  GP1_GET_F (ptr.sh, y);
		  GP1_GET_F (ptr.sh, z);
		  fprintf(stderr, "P Norms:\tx:%f\ty:%f\tz:%f\n", x, y, z);

		  show_poly_norm_or_color (arg);
		  break;

		case GP2_POLYGON_NORMAL | GP2_VERTEX_NORMALS | GP2_DIVIDE_QUADS:

		  fprintf(stderr, "\t| POLYGON_NORMAL|VERTEX_NORMALS|DIVIDE_QUADS\n");

		  GP1_GET_F (ptr.sh, x);
		  GP1_GET_F (ptr.sh, y);
		  GP1_GET_F (ptr.sh, z);
		  fprintf(stderr, "P Norms:\tx:%f\ty:%f\tz:%f\n", x, y, z);

		  show_poly_norm_or_color (arg & ~GP2_DIVIDE_QUADS);
		  break;

		case GP2_POLYGON_NORMAL | GP2_RGB_COLOR_TRIPLE:

		  fprintf(stderr, "\t| POLYGON_NORMAL|RGB_COLOR_TRIPLE\n");

		  GP1_GET_F (ptr.sh, x);
		  GP1_GET_F (ptr.sh, y);
		  GP1_GET_F (ptr.sh, z);
		  fprintf(stderr, "P Norms:\tx:%f\ty:%f\tz:%f\n", x, y, z);

		  show_poly_norm_or_color (arg);
		  break;

		case GP2_POLYGON_NORMAL | GP2_RGB_COLOR_TRIPLE | GP2_DIVIDE_QUADS:

		  fprintf(stderr, "\t| POLYGON_NORMAL|RGB_COLOR_TRIPLE|DIVIDE_QUADS\n");

		  GP1_GET_F (ptr.sh, x);
		  GP1_GET_F (ptr.sh, y);
		  GP1_GET_F (ptr.sh, z);
		  fprintf(stderr, "P Norms:\tx:%f\ty:%f\tz:%f\n", x, y, z);

		  show_poly_norm_or_color (arg);
		  break;

		case GP2_POLYGON_NORMAL | GP2_VERTEX_NORMALS | GP2_RGB_COLOR_TRIPLE:

		  fprintf(stderr, "\t| POLYGON_NORMAL|VERTEX_NORMALS|RGB_COLOR_TRIPLE\n");

		  GP1_GET_F (ptr.sh, x);
		  GP1_GET_F (ptr.sh, y);
		  GP1_GET_F (ptr.sh, z);
		  fprintf(stderr, "P Norms:\tx:%f\ty:%f\tz:%f\n", x, y, z);

		  show_poly_norm_or_color (arg);
		  break;

		case GP2_POLYGON_NORMAL | GP2_VERTEX_NORMALS | GP2_RGB_COLOR_TRIPLE
		  | GP2_DIVIDE_QUADS:

		  fprintf(stderr, "\t| POLYGON_NORMAL|VERTEX_NORMALS|RGB_COLOR_TRIPLE\n");
		  fprintf(stderr, "|DIVIDE_QUADS");

		  GP1_GET_F (ptr.sh, x);
		  GP1_GET_F (ptr.sh, y);
		  GP1_GET_F (ptr.sh, z);
		  fprintf(stderr, "P Norms:\tx:%f\ty:%f\tz:%f\n", x, y, z);

		  show_poly_norm_or_color (arg & ~GP2_DIVIDE_QUADS);
		  break;

		case GP2_POLYGON_NORMAL | GP2_RGB_COLOR_PACK:

		  fprintf(stderr, "\t| POLYGON_NORMAL|COLOR_PACK\n");
		  GP1_GET_F (ptr.sh, x);
		  GP1_GET_F (ptr.sh, y);
		  GP1_GET_F (ptr.sh, z);
		  fprintf(stderr, "P Norms:\tx:%f\ty:%f\tz:%f\n", x, y, z);

		  show_poly_norm_or_color (arg);
		  break;

		case GP2_POLYGON_NORMAL | GP2_RGB_COLOR_PACK | GP2_DIVIDE_QUADS:

		  fprintf(stderr, "\t| POLYGON_NORMAL|COLOR_PACK|DIVIDE_QUADS\n");
		  GP1_GET_F (ptr.sh, x);
		  GP1_GET_F (ptr.sh, y);
		  GP1_GET_F (ptr.sh, z);
		  fprintf(stderr, "P Norms:\tx:%f\ty:%f\tz:%f\n", x, y, z);

		  show_poly_norm_or_color (arg & ~GP2_DIVIDE_QUADS);
		  break;

		case GP2_POLYGON_NORMAL | GP2_VERTEX_NORMALS
					| GP2_RGB_COLOR_PACK:

		  fprintf(stderr, "\t| POLYGON_NORMAL|VERTEX_NORMALS|COLOR_PACK\n");
		  GP1_GET_F (ptr.sh, x);
		  GP1_GET_F (ptr.sh, y);
		  GP1_GET_F (ptr.sh, z);
		  fprintf(stderr, "P Norms:\tx:%f\ty:%f\tz:%f\n", x, y, z);

		  show_poly_norm_or_color (arg);
		  break;

		case GP2_POLYGON_NORMAL | GP2_VERTEX_NORMALS
				        | GP2_RGB_COLOR_PACK
 					| GP2_DIVIDE_QUADS:

		  fprintf(stderr, "\t| POLYGON_NORMAL|VERTEX_NORMALS|COLOR_PACK");
		  fprintf(stderr, "|DIVIDE_QUADS\n");
		  GP1_GET_F (ptr.sh, x);
		  GP1_GET_F (ptr.sh, y);
		  GP1_GET_F (ptr.sh, z);
		  fprintf(stderr, "P Norms:\tx:%f\ty:%f\tz:%f\n", x, y, z);

		  show_poly_norm_or_color (arg & ~GP2_DIVIDE_QUADS);
		  break;


		default:
		  fprintf(stderr, "I am confused...rest of dump is garbage\n");
		}
	    }
	    break;

	  case GP2_SET_LIGHT:
	    {
	      float r, g, b, x, y, z;
	      short l_num;

	      switch (arg)
		{
		case GP2_LIGHT_AMBIENT:

		  fprintf(stderr, "\t| LIGHT_AMBIENT\n");
		  GP1_GET_F (ptr.sh, r);
		  GP1_GET_F (ptr.sh, g);
		  GP1_GET_F (ptr.sh, b);
		  fprintf(stderr, " Red: %f\tGreen: %f\tBlue: %f\n", r, g, b);
		  break;

		case GP2_LIGHT_DIRECTIONAL:

		  fprintf(stderr, "\t| LIGHT_DIRECTIONAL\n");
		  l_num = *ptr.sh++;
		  GP1_GET_F (ptr.sh, r);
		  GP1_GET_F (ptr.sh, g);
		  GP1_GET_F (ptr.sh, b);
		  GP1_GET_F (ptr.sh, x);
		  GP1_GET_F (ptr.sh, y);
		  GP1_GET_F (ptr.sh, z);
		  fprintf(stderr, " Light Number: %d\n", l_num);
		  fprintf(stderr, " Red: %f\tGreen: %f\tBlue: %f\n", r, g, b);
		  fprintf(stderr, " X: %f\tY: %f\tZ: %f\n", x, y, z);
		  break;

		case GP2_LIGHT_POSITIONAL:

		  fprintf(stderr, "\t| LIGHT_POSITIONAL\n");
		  l_num = *ptr.sh++;
		  GP1_GET_F (ptr.sh, r);
		  GP1_GET_F (ptr.sh, g);
		  GP1_GET_F (ptr.sh, b);
		  GP1_GET_F (ptr.sh, x);
		  GP1_GET_F (ptr.sh, y);
		  GP1_GET_F (ptr.sh, z);
		  fprintf(stderr, " Light Number: %d\n", l_num);
		  fprintf(stderr, " Red: %f\tGreen: %f\tBlue: %f\n", r, g, b);
		  fprintf(stderr, " X: %f\tY: %f\tZ: %f\n", x, y, z);
		  GP1_GET_F (ptr.sh, x);
		  GP1_GET_F (ptr.sh, y);
		  fprintf(stderr, " C1 attenuation: %f\tC2 attenuation %f\n", x, y);
		  break;

		case GP2_LIGHT_SPOT:

		  fprintf(stderr, "\t| LIGHT_SPOT\n");
		  l_num = *ptr.sh++;
		  GP1_GET_F (ptr.sh, r);
		  GP1_GET_F (ptr.sh, g);
		  GP1_GET_F (ptr.sh, b);
		  GP1_GET_F (ptr.sh, x);
		  GP1_GET_F (ptr.sh, y);
		  GP1_GET_F (ptr.sh, z);
		  fprintf(stderr, " Light Number: %d\n", l_num);
		  fprintf(stderr, " Red: %f\tGreen: %f\tBlue: %f\n", r, g, b);
		  fprintf(stderr, " Position - X: %f\tY: %f\tZ: %f\n", x, y, z);
		  GP1_GET_F (ptr.sh, x);
		  GP1_GET_F (ptr.sh, y);
		  GP1_GET_F (ptr.sh, z);
		  fprintf(stderr, " Direction -  X: %f\tY: %f\tZ: %f\n", x, y, z);
		  GP1_GET_F (ptr.sh, x);
		  GP1_GET_F (ptr.sh, y);
		  GP1_GET_F (ptr.sh, z);
		  fprintf(stderr, " Conc Exp: %f\tC1 attenuation: %f\tC2 attenuation %f\n",
			  x, y, z);
		  GP1_GET_F (ptr.sh, x);
		  fprintf(stderr, " Spread: %f\n", x);
		  break;

		default:
		  fprintf(stderr, "Aaahhhh what is this thing??\n");
		}
	    }
	    break;

	    case GP2_SET_REFLECTANCE:
	      {
		float kamb, kdiff, kspec, oexp, sr, sg, sb, dr, dg, db;

		if (arg == GP2_FRONT_PROPERTIES)
		  fprintf(stderr, "\t| FRONT_PROPERTIES\n");
		else
		  fprintf(stderr, "\t| BACK_PROPERTIES\n");

		GP1_GET_F (ptr.sh, kamb);
		GP1_GET_F (ptr.sh, kdiff);
		GP1_GET_F (ptr.sh, kspec);
		GP1_GET_F (ptr.sh, oexp);
		GP1_GET_F (ptr.sh, sr);
		GP1_GET_F (ptr.sh, sg);
		GP1_GET_F (ptr.sh, sb);
		GP1_GET_F (ptr.sh, dr);
		GP1_GET_F (ptr.sh, dg);
		GP1_GET_F (ptr.sh, db);
		fprintf(stderr, " Kamb: %f\tKdiff: %f\tKspec: %f\tOexp: %f\n",
			kamb, kdiff, kspec, oexp);
		fprintf(stderr, " Ospec red: %f\tOspec green: %f\tOspec blue: %f\n",
			sr, sg, sb);
		fprintf(stderr, " Odiff red: %f\tOdiff green: %f\tOdiff blue: %f\n",
			dr, dg, db);
	      }
	      break;

	    case GP2_SET_EYE:
	      {
		float x, y, z;

		if (arg == GP2_EYE_DIRECTIONAL)
		  fprintf(stderr, "\t| EYE_DIRECTIONAL\n");
		else
		  fprintf(stderr, "\t| EYE_POSITIONAL\n");

		GP1_GET_F (ptr.sh, x);
		GP1_GET_F (ptr.sh, y);
		GP1_GET_F (ptr.sh, z);
		fprintf(stderr, " eye_x: %f\teye_y: %f\teye_z: %f\n", x, y, z);
	      }
	      break;

	    case GP2_SET_DITHER:

	      fprintf(stderr, "\t| %d\n", arg);
	      break;

	    case GP2_SET_LIGHT_OPTIONS:
	      putchar('\n');
	      switch(*ptr.sh++) {

	        /*
		    Face rejection (culling)
	        */
	        case GP2_FACE_REJECTION:
		  fprintf(stderr, "\tFACE_REJECTION:");
		  switch(*ptr.sh++) {
		    case GP2_NO_FACE_REJ:
		      fprintf(stderr, "\tNO_FACE_REJ\n");
		      break;
		    case GP2_BACK_FACE_REJ:
		      fprintf(stderr, "\tBACK_FACE_REJ\n");
		      break;
		    case GP2_FRONT_FACE_REJ:
		      fprintf(stderr, "\tFRONT_FACE_REJ\n");
		      break;
		  }
		  break;

	        /*
		    Back Face shading (backface distinguishing)
	        */
	        case GP2_BACK_FACE_SHADE:
		  fprintf(stderr, "\tBACK_FACE_SHADE:\t%s\n",
			  *ptr.sh++ ? "Enable" : "Disable");
		  break;

	        /*
		    Light switches (on/off)
	        */
	        case GP2_LIGHT_ON:
		  fprintf(stderr, "\tLIGHT_ON:\t%d\n", *ptr.sh++);
		  break;
	        case GP2_LIGHT_OFF:
		  fprintf(stderr, "\tLIGHT_OFF:\t%d\n", *ptr.sh++);
		  break;

	        /*
		    Copy pnorm to vnorm (copy facet normal to each vertex)
	        */
	        case GP2_COPY_PNORM_TO_VNORM:
		  fprintf(stderr, "\tCOPY_PNORM_TO_VNORM:\t%s\n",
			  *ptr.sh++ ? "Enable" : "Disable");
		  break;

	        /*
		    Generate pnorm (calculate a normal for each facet)
	        */
	        case GP2_GENERATE_PNORMAL:
		  fprintf(stderr, "\tCOPY_PNORM_TO_VNORM:\t%s\n",
			  *ptr.sh++ ? "Enable" : "Disable");
		  break;

	        /*
		    Ignore Face (Control lighting on back, or front faces)
		    NB: This is the only light_option command that uses the
			argument byte.
	        */
	        case GP2_IGNORE_VERTEX_DATA:
		  fprintf(stderr, "IGNORE_%s_FACE\n", arg ? "BACK" : "FRONT");
		  fprintf(stderr, "IGNORE_VERTEX_DATA:\t%s\n",
			  *ptr.sh++ ? "Enable" : "Disable");
		  break;
	        case GP2_IGNORE_LIGHTING:
		  fprintf(stderr, "IGNORE_%s_FACE\n", arg ? "BACK" : "FRONT");
		  fprintf(stderr, "IGNORE_LIGHTING:\t%s\n",
			  *ptr.sh++ ? "Enable" : "Disable");
		  break;
	        case GP2_IGNORE_LIGHTING | GP2_IGNORE_VERTEX_DATA:
		  fprintf(stderr, "IGNORE_%s_FACE\n", arg ? "BACK" : "FRONT");
		  fprintf(stderr, "IGNORE_LIGHTING | IGNORE_VERTEX_DATA:\t%s\n",
			  *ptr.sh++ ? "Enable" : "Disable");
		  break;
	      }
	      break;

	      case GP2_XF_SHADE_LINE_FLT_3D:
	        {
		    int   n = 0;
		    unsigned short flag;
		    float x, y, z, r, g, b;

		    putchar('\n');
		    do {
		        flag = *ptr.sh++;
		        GP1_GET_F(ptr.sh, x);
		        GP1_GET_F(ptr.sh, y);
		        GP1_GET_F(ptr.sh, z);
		        GP1_GET_F(ptr.sh, r);
		        GP1_GET_F(ptr.sh, g);
		        GP1_GET_F(ptr.sh, b);
		        fprintf(stderr, "%d\t%s\t%f\t%f\t%f\n", ++n,
				 flag & 0x01 ? "Move" : "Draw",
				 x, y, z);
		        fprintf(stderr, "Color:\t\t%f\t%f\t%f\n", r, g, b);
		    } while (flag != 0x8000);
	        }
	        break;

	    case GP3_SET_DB_PLANES_RGB:
	    case GP3_SET_FB_PLANES_RGB:
	      {
		  int    planes;

		  GP1_GET_I(ptr.sh, planes);
		  fprintf(stderr, ": 0x%x\n", planes);
	      }
	      break;
	    case GP2_XF_RECT_FLT_2D:
	      {
	          float   ulx, uly, lrx, lry;

		  GP1_GET_F(ptr.sh, ulx);
		  GP1_GET_F(ptr.sh, uly);
		  GP1_GET_F(ptr.sh, lrx);
		  GP1_GET_F(ptr.sh, lry);
		  fprintf(stderr, "\n\tUpper Left:\tx:%f\ty:\t%f\n", ulx, uly);
		  fprintf(stderr, "\tLower Right:\tx:%f\ty:\t%f\n", lrx, lry);
	      }
	      break;

	    case GP2_XF_TRISTRIP_FLT_3D_RGB:
	      show_triangle(arg);
	      break;

	    case GP2_XF_TRISTAR_FLT_3D_RGB:
	      show_triangle(arg);
	      break;
	  }				/* switch */
	}				/* while */
}




static show_poly_norm_or_color(arg)
	unsigned short	arg;
{
	int	i, j, nv = 0, nb, n, k;
	int	ix, iy, iz;
	float	x, y, z ;
	short	*bnd_ptr ;

	nb = *ptr.sh++;
	fprintf(stderr, "%d bound(s)\n", nb);
	bnd_ptr = ptr.sh ;
	ptr.sh += nb ;
	for(i=0; i<nb; ++i)
	{
	  fprintf(stderr, "Bound %d, %d edges\n", i, nv = *bnd_ptr++);
	  if(vpdbg > 1)
	  {
	    for(j=0; j<nv; ++j)
	      {
		GP1_GET_F(ptr.sh, x);
		GP1_GET_F(ptr.sh, y);
		GP1_GET_F(ptr.sh, z);
		fprintf(stderr, "%d\t%f\t%f\t%f\n", j, x, y, z);

		switch (arg)
		  {
		  case GP2_VERTEX_NORMALS:
		  case GP2_POLYGON_NORMAL | GP2_VERTEX_NORMALS:

		    GP1_GET_F (ptr.sh, x);
		    GP1_GET_F (ptr.sh, y);
		    GP1_GET_F (ptr.sh, z);
		    fprintf(stderr, " Norms:\t%f\t%f\t%f\n", x, y, z);
		    break;

		  case GP2_RGB_COLOR_TRIPLE:
		  case GP2_POLYGON_NORMAL | GP2_RGB_COLOR_TRIPLE:

		    GP1_GET_F (ptr.sh, x);
		    GP1_GET_F (ptr.sh, y);
		    GP1_GET_F (ptr.sh, z);
		    fprintf(stderr, " Color:\tr:%f\tg:%f\tb:%f\n", x, y, z);
		    break;

		  case GP2_RGB_COLOR_TRIPLE | GP2_VERTEX_NORMALS:
		  case GP2_POLYGON_NORMAL | GP2_RGB_COLOR_TRIPLE | GP2_VERTEX_NORMALS:

		    GP1_GET_F (ptr.sh, x);
		    GP1_GET_F (ptr.sh, y);
		    GP1_GET_F (ptr.sh, z);
		    fprintf(stderr, " Color:\tr:%f\tg:%f\tb:%f\n", x, y, z);

		    GP1_GET_F (ptr.sh, x);
		    GP1_GET_F (ptr.sh, y);
		    GP1_GET_F (ptr.sh, z);
		    fprintf(stderr, " Norms:\tx:%f\ty:%f\tz:%f\n", x, y, z);
		    break;

		  case GP2_RGB_COLOR_PACK:
		  case GP2_POLYGON_NORMAL | GP2_RGB_COLOR_PACK:

		    GP1_GET_I (ptr.sh, k);
		    fprintf(stderr, "Packed color: %#x\n", k);
		    break;

		  case GP2_RGB_COLOR_PACK | GP2_VERTEX_NORMALS:
		  case GP2_POLYGON_NORMAL | GP2_VERTEX_NORMALS
					  | GP2_RGB_COLOR_PACK:

		    GP1_GET_I (ptr.sh, k);
		    fprintf(stderr, " Packed color: %#x\n", k);

		    GP1_GET_F (ptr.sh, x);
		    GP1_GET_F (ptr.sh, y);
		    GP1_GET_F (ptr.sh, z);
		    fprintf(stderr, " Norms:\t:%f\t:%f\t:%f\n", x, y, z);
		    break;
		  }
	      }
	  }
	  else
	  {
	    switch (arg)
	      {
	      case GP2_RGB_COLOR_TRIPLE | GP2_VERTEX_NORMALS:

		ptr.sh += nv*12*sizeof(float)/sizeof(short);
		break;

	      case GP2_POLYGON_NORMAL | GP2_RGB_COLOR_TRIPLE | GP2_VERTEX_NORMALS:

		ptr.sh += nv*18*sizeof(float)/sizeof(short);
		break;

	      case GP2_RGB_COLOR_PACK:

		ptr.sh += nv*8*sizeof(float)/sizeof(short);
		break;

	      case GP2_POLYGON_NORMAL | GP2_RGB_COLOR_PACK:

		ptr.sh += nv*14*sizeof(float)/sizeof(short);
		break;

	      case GP2_RGB_COLOR_PACK | GP2_VERTEX_NORMALS:

		ptr.sh += nv*14*sizeof(float)/sizeof(short);
		break;

	      case GP2_POLYGON_NORMAL | GP2_VERTEX_NORMALS
		| GP2_RGB_COLOR_PACK:

		ptr.sh += nv*20*sizeof(float)/sizeof(short);
		break;

	      case GP2_POLYGON_NORMAL:

		ptr.sh += nv*12*sizeof(float)/sizeof(short);
		break;

	      default:
		ptr.sh += nv*6*sizeof(float)/sizeof(short);
	      }
	  }
	}
      }

static show_poly(arg, dflag, floatflag)
	int	arg, dflag, floatflag ;
{
	int	i, j, nv = 0, nb, n;
	int	ix, iy, iz;
	float	x, y, z ;
	short	*bnd_ptr ;

	nb = *ptr.sh++;
	fprintf(stderr, "%d bound(s)\n", nb);
	bnd_ptr = ptr.sh ;
	ptr.sh += nb ;
	for(i=0; i<nb; ++i)
	{
	  fprintf(stderr, "Bound %d, %d edges\n", i, nv = *bnd_ptr++);
	  if(vpdbg > 1)
	  {
	    for(j=0; j<nv; ++j)
	    {
	      if(dflag)
	      {
		if(floatflag)
		{
		  GP1_GET_F(ptr.sh, x);
		  GP1_GET_F(ptr.sh, y);
		  GP1_GET_F(ptr.sh, z);
		  fprintf(stderr, "%d\t%f\t%f\t%f", j, x, y, z);
		}
		else
		{
		  GP1_GET_I(ptr.sh, ix);
		  GP1_GET_I(ptr.sh, iy);
		  GP1_GET_I(ptr.sh, iz);
		  fprintf(stderr, "%d\t%d\t%d\t%d", j, ix, iy, iz);
		}
		if (arg == GP1_SHADE_GOURAUD)
		{
		  n = *ptr.sh++;
		  fprintf(stderr, "\t%d:%d", n, *ptr.sh++);
		}
	      }
	      else
	      {
		if(floatflag)
		{
		  GP1_GET_F(ptr.sh, x);
		  GP1_GET_F(ptr.sh, y);
		  fprintf(stderr, "%d\t%f\t%f", j, x, y);
		}
		else
		{
		  GP1_GET_I(ptr.sh, ix);
		  GP1_GET_I(ptr.sh, iy);
		  fprintf(stderr, "%d\t%d\t%d", j, ix, iy);
		}
	      }
	      putchar('\n') ;
	    }
	  }
	  else
	  {
	    if(dflag)
	    {
	      ptr.sh += nv*3*sizeof(float)/sizeof(short) ;
	      if (arg == GP1_SHADE_GOURAUD)
		ptr.sh += nv*sizeof(long)/sizeof(short) ;
	    }
	    else
	    {
	      ptr.sh += nv*2*sizeof(float)/sizeof(short) ;
	    }
	  }
	}
}


/* ***********************************************************************
    show_tri: Print out the contents of the buffer corresponding to a
	triangle strip, or triangle star command.
 *********************************************************************** */

static show_triangle(opts)

int   opts;
{
    int   n = *ptr.sh++;
    int   i, c;
    float x, y, z;

    /*
	Print out the options word in symbolic format.
    */
    if (opts & GP2_STRIP_NORMAL)
	fprintf(stderr, " |\n\tGP2_STRIP_NORMAL");
    if (opts & GP2_FACET_NORMALS)
	fprintf(stderr, " |\n\tGP2_FACET_NORMALS");
    if (opts & GP2_VERTEX_NORMALS)
	fprintf(stderr, " |\n\tGP2_VERTEX_NORMALS");

    /*
	Only one color representation type may be specified.
    */
    if (opts & GP2_RGB_COLOR_PACK)
	fprintf(stderr, " |\n\tGP2_RGB_COLOR_PACK");
    else if (opts & GP2_RGB_COLOR_TRIPLE)
	fprintf(stderr, " |\n\tGP2_RGB_COLOR_TRIPLE");

    fprintf(stderr, "\n%d points\n", n);

    /*
	Print out the triangle strip normal
    */
    if (opts & GP2_STRIP_NORMAL) {
	GP1_GET_F(ptr.sh, x);
	GP1_GET_F(ptr.sh, y);
	GP1_GET_F(ptr.sh, z);
	fprintf(stderr, "Strip normal:\tx:%f\ty:%f\tz:%f\n", x, y, z);
    }

    for (i = 0; i < n; i++) {
	GP1_GET_F(ptr.sh, x);
	GP1_GET_F(ptr.sh, y);
	GP1_GET_F(ptr.sh, z);
	fprintf(stderr, "%d\t%f\t%f\t%f\n", i, x, y, z);

	/*
	    See if a color has been given.  This might be either in RGB
	    format, or packed integer...
	*/
	if (opts & GP2_RGB_COLOR_TRIPLE) {
	    GP1_GET_F(ptr.sh, x);
	    GP1_GET_F(ptr.sh, y);
	    GP1_GET_F(ptr.sh, z);
	    fprintf(stderr, "Color:\tr:%f\tg:%f\tb:%f\n", x, y, z);
	} else if (opts & GP2_RGB_COLOR_PACK) {
	    GP1_GET_I(ptr.sh, c);
	    fprintf(stderr, "Color:\tr:%x\tg:%x\tb:%x\n", (c & 0x0000ff),
						 (c & 0x00ff00) >> 8,
						 (c & 0xff0000) >> 16);
	}

	/*
	    Vertex normal is next...
	*/
	if (opts & GP2_VERTEX_NORMALS) {
	    GP1_GET_F(ptr.sh, x);
	    GP1_GET_F(ptr.sh, y);
	    GP1_GET_F(ptr.sh, z);
	    fprintf(stderr, "Vertex Normal:\tx:%f\ty:%f\tz:%f\n", x, y, z);
	}

	/*
	    Finally, a facet normal (but only for the first n-2 vertices)
	*/
	if (opts & GP2_FACET_NORMALS) {
	    GP1_GET_F(ptr.sh, x);
	    GP1_GET_F(ptr.sh, y);
	    GP1_GET_F(ptr.sh, z);
	    if (i < (n-2))
	        fprintf(stderr, "Facet Normal:\tx:%f\ty:%f\tz:%f\n", x, y, z);
	}
	putchar('\n');
    }
}
