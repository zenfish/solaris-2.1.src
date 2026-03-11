#ident "@(#)sh_access.h	23.5 91/07/07 LIBSHAPES/INCLUDE SMI"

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
 * sh_access.h - ace rules for accessing shapes data structures
 */

#include <shapes.h>
#include <sh_SHAPE.h>
#include <di/shape.h>

/* UNALIGNED_OK can be defined true on architectures that
   allow reads and write of longs to be aligned on short boundaries */
#if defined(mc68000) | defined(VAX) | defined(i386)
#define UNALIGNED_OK 1
#else
#define UNALIGNED_OK 0
#endif

#ifdef SH_NO_DEPTH8
#define SH_SUPPORTED_DEPTHS (1)
#else
#ifdef SH_NO_DEPTH32
#define SH_SUPPORTED_DEPTHS (1,8)
#define SH_SUPPORTED_SHADE_DEPTHS (8)
#else
#define SH_SUPPORTED_DEPTHS (1,8,32)
#define SH_SUPPORTED_SHADE_DEPTHS (8,32)
#define SH_SUPPORTED_ZBUF_DEPTHS (32)
#endif
#endif

#ifdef i386			/* sun386 configuration */
#ifdef SH_NO_DEPTH32
#define SH_SUPPORTED_FILL_DEPTHS (1)
#define SH_SUPPORTED_VECT_DEPTHS (1)
#else
#define SH_SUPPORTED_FILL_DEPTHS (1,32)
#define SH_SUPPORTED_VECT_DEPTHS (1,32)
#endif
#else				/* default */
#define SH_SUPPORTED_FILL_DEPTHS SH_SUPPORTED_DEPTHS
#define SH_SUPPORTED_VECT_DEPTHS SH_SUPPORTED_DEPTHS
#endif

#ifndef LITTLEENDIAN

#ifndef BIGENDIAN
/* ENDIANness wasn't defined, make a guess: */

#if defined(i386) | defined(VAX)
#define LITTLENDIAN
#else
#define BIGENDIAN
#endif

#endif

#endif

#ifdef LITTLEENDIAN
$replace PIXBIT($0);
$with(1 << ($0 & 0xF));
$replace PIXLEFT($0);
$with(($0) >> 1);
$replace PIXRIGHT($0);
$with(unsigned short) (($0) << 1);
$replace SHIFTLEFT($0,$1);	/* visually left is logically right */
$with $0>>$1;
$replace SHIFTRIGHT($0,$1);
$with $0<<$1;
$replace BIGLITTLE($0,$1);
$with $1;

#else			/* BIGENDIAN */

$replace PIXBIT($0);
$with(0x8000 >> ($0 & 0xF));
$replace PIXLEFT($0);
$with(unsigned short) (($0) << 1);
$replace PIXRIGHT($0);
$with(($0) >> 1);
$replace SHIFTLEFT($0,$1);	/* visually left */
$with $0<<$1;
$replace SHIFTRIGHT($0,$1);
$with $0>>$1;
$replace BIGLITTLE($0,$1);
$with $0;
#endif

$replace ras_xoffset($0, $1);	/* (ras,x) */
$with ($0)->RAS_ORG.x - ($0)->ras_base.x + ($1);
$replace ras_yoffset($0, $1);	/* (ras,y) */
$with ($0)->RAS_ORG.y - ($0)->ras_base.y + ($1);
/* _no means "no offset".  ie. the x an y coordinates already have the appropriate
   offset added in to them */
$replace ras_rowaddr_no($0, $1);/* (ras,y) */
$with(($0)->RAS_DATA) + ((short) ($0)->RAS_LINEBYTES)
      * ((short)$1);
$replace ras_pixeladdr_no($0, $1, $2, 1);	/* (ras,x,y,depth) */
$with (unsigned short *)(ras_rowaddr_no($0, $2) + (($1 >> 3) & ~1));
$replace ras_pixeladdr_no($0, $1, $2, 4);	/* (ras,x,y,depth) */
$with ras_rowaddr_no($0, $2) + ($1 >> 1);
$replace ras_pixeladdr_no($0, $1, $2, 8);	/* (ras,x,y,depth) */
$with ras_rowaddr_no($0, $2) + $1;
$replace ras_pixeladdr_no($0, $1, $2, 24);	/* (ras,x,y,depth) */
$with(ras_rowaddr_no($0, $2) + $1 * 3);
$replace ras_pixeladdr_no($0, $1, $2, 32);	/* (ras,x,y,depth) */
$with(ras_rowaddr_no($0, $2) + $1 * 4);
$replace ras_pixelskew_no($0, $1, 1);	/* (ras,x,depth) */
$with($1 & 0xF);
$replace ras_pixelskew_no($0, $1, 4);	/* (ras,x,depth) */
$with($1 & 1);
$replace initpixelpointer_no($0, $1, $2, $3, $4, 1); /* raster, ptr, mask, x, y, depth */
$with {
    $1 = ras_pixeladdr_no($0, $3, $4, 1);
    $2 = PIXBIT($3);
}
$replace initpixelpointer_no($0, $1, $2, $3, $4, $c5); /* raster, ptr, mask, x, y, depth */
$with $1 = ras_pixeladdr_no($0, $3, $4, $5);

$replace ras_rowaddr($0, $1);/* (ras,y) */
$with ras_rowaddr_no($0, ras_yoffset($0,$1));
$replace ras_pixeladdr($0, $1, $2, $3);	/* (ras,x,y,depth) */
$with ras_pixeladdr_no($0, ras_xoffset($0, $1), ras_yoffset($0, $2), $3);
$replace ras_pixelskew($0, $1, $2);	/* (ras,x,depth) */
$with ras_pixelskew_no($0, ras_xoffset($0, $1), $2);
$replace initpixelpointer($0, $1, $2, $3, $4, $5); /* raster, ptr, mask, x, y, depth */
$with initpixelpointer_no($0, $1, $2, ras_xoffset($0, $3), ras_yoffset($0, $4), $5);




$replace PIXPTR($0, 1);
$with {
    register unsigned short *$0;;
}
$replace PIXMASK($0, 1);
$with {
    register unsigned short $0;;
}
$replace RIGHTSTEP($0, $1, 1);
$with if    (($1 = PIXRIGHT($1)) == 0) {
$1 = PIXBIT(0);
$0++;
}
$replace LEFTSTEP($0, $1, 1);
$with if    (($1 = PIXLEFT($1)) == 0) {
$1 = PIXBIT(15);
$0--;
}


$replace PIXPTR($0, $c2);
$with {
    register unsigned char *$0;;
}
$replace PIXMASK($0, $c2);
$with 0;
$replace RIGHTSTEP($0, $1, $c2);
$with $0 += $2/8;
$replace LEFTSTEP($0, $1, $c2);
$with $0 -= $2/8;

$replace DOWNSTEP($0, $1, 1); $with $1 = (unsigned short *) (((int) $1) + $0->RAS_LINEBYTES);
$replace UPSTEP($0, $1, 1); $with $1 = (unsigned short *) (((int) $1) - $0->RAS_LINEBYTES);
$replace DOWNSTEP($0, $1, $c2); $with $1 += $0->RAS_LINEBYTES;
$replace UPSTEP($0, $1, $c2); $with $1 -= $0->RAS_LINEBYTES;
$replace DOWNSTEP_STRIDE($0, $1, 1); $with $1 = (unsigned short *) (((int) $1) + $0);
$replace UPSTEP_STRIDE($0, $1, 1); $with $1 = (unsigned short *) (((int) $1) - $0);
$replace DOWNSTEP_STRIDE($0, $1, $c2); $with $1 += $0;
$replace UPSTEP_STRIDE($0, $1, $c2); $with $1 -= $0;

$replace writepixel($0, $1, 1, $3, $4, $5);	/* ptr, mask, depth, op, pixel, plmask */
$with *$0 = bool($1, *$0, $3);
$replace writepixel($0, $1, 8, $3, $4, $5);	/* ptr, mask, depth, op, pixel, plmask */
$with *$0 = boolm($4, *$0, $3, $5);
$replace writepixel($0, $1, 32, $3, $4, $5);	/* ptr, mask, depth, op, pixel, plmask */
$with *(int *)$0 = boolm($4, *(int *)$0, $3, $5);

$replace shadepixel($0, 8, $2, $3);	/* ptr, depth, color, plmask */
$with *$0 = shadem($2, *$0, $3);
$replace shadepixel($0, 32, $2, $3);	/* ptr, depth, color, plmask */
$with *(int *)$0 = shadem($2, *(int *)$0, $3);

$replace shadepixelZ($0, 8, $2, $3, $4, 32, $5);/* xptr,depth,color,plmask,zptr,zdepth,z */
$with if (*(int *)$4 < $5) { *(int *)$4 = $5; *$0 = shadem($2, *$0, $3); }
$replace shadepixelZ($0, 32, $2, $3, $4, 32, $5);/* ptr,depth,color,plmask,zptr,zdepth,z */
$with  if (*(int *)$4 < $5) { *(int *)$4 = $5; *(int *)$0 = shadem($2, *(int *)$0, $3); }


/* turn rasteropcode into a constant OP with a switch statement */
$defprefix($ropswitch, $ropswitche);
$replace $ropswitche($c0, $1);
$with $let(OP,$0,$1);
$replace $ropswitche($0, $1);
$with $switchout($0, $0, (0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15), $1);

/*
 * short counter for mc68020 to generate 'dbra' instruction,
 * int on sparc so we don't get sign extension.
 */

#ifdef sparc
typedef long short_counter;
#else
typedef short short_counter;
#endif

/* shape iterator */
$defprefix($scanshape, $scanshapee);
$replace $scanshapee(sptr=$0, $1, $2);	/* sptr, offset_rastr, code */
$with {
    register ENTRY *sptr = $0;
    UENTRY x0,
                   y0,
                   x1,
                   y1;
    while ((y0 = *sptr++) != (UENTRY) Y_EOL) {
	y0 -= ($1)->RAS_ORG.y;
	y1 = *sptr++ - ($1)->RAS_ORG.y;
	while ((x0 = *sptr++) != (UENTRY) X_EOL) {
	    x0 -= ($1)->RAS_ORG.x;
	    x1 = *sptr++ - ($1)->RAS_ORG.x;
	    $2;
	}
    }
}
$replace $scanshapee($0, $1, $2);	/* shape, offset_rastr, code */
$with $scanshapee(sptr = Get_Shape($0, shape_data), $1, $2);

$replace $scanshapee(sptr=$0, $1);	/* shape, code */
$with {
    register ENTRY *sptr = $0;
    UENTRY x0,
                   y0,
                   x1,
                   y1;
    while ((y0 = *sptr++) != (UENTRY) Y_EOL) {
	y1 = *sptr++;
	while ((x0 = *sptr++) != (UENTRY) X_EOL) {
	    x1 = *sptr++;
	    $1;
	}
    }
}
$replace $scanshapee($0, $1);	/* shape, code */
$with $scanshapee(sptr = Get_Shape($0, shape_data), $1);

/* special shape iterator (only 1 xspan per yspan) */
$defprefix($scansshape, $scansshapee);
$replace $scansshapee(sptr=$0, $1, $2);	/* sptr, offset_rastr, code */
$with {
    register ENTRY *sptr = $0;
    UENTRY x0,
                   y0,
                   x1,
                   y1;
    while ((y0 = *sptr++) != (UENTRY) Y_EOL) {
	y0 -= ($1)->RAS_ORG.y;
	y1 = *sptr++ - ($1)->RAS_ORG.y;
	x0 = *sptr++ - ($1)->RAS_ORG.x;
	x1 = *sptr++ - ($1)->RAS_ORG.x;
	sptr++;
	$2;
    }
}
$replace $scansshapee($0, $1, $2);	/* shape, offset_rastr, code */
$with $scansshapee(sptr = Get_Shape($0, shape_data), $1, $2);

$replace $scansshapee(sptr=$0, $1);	/* shape, code */
$with {
    register ENTRY *sptr = $0;
    UENTRY x0,
                   y0,
                   x1,
                   y1;
    while ((y0 = *sptr++) != (UENTRY) Y_EOL) {
	y1 = *sptr++;
	x0 = *sptr++;
	x1 = *sptr++;
	sptr++;
	$1;
    }
}
$replace $scansshapee($0, $1);	/* shape, code */
$with $scansshapee(sptr = Get_Shape($0, shape_data), $1);

/* bool(src,dst,opcode) */
$replace bool($0, $1, 0);
$with 0;
$replace bool($0, $1, CTX_ROP_NOT(CTX_ROP_SRC | CTX_ROP_DST));
$with ~($0 | $1);
$replace bool($0, $1, CTX_ROP_NOT(CTX_ROP_SRC) & CTX_ROP_DST);
$with ~$0 & $1;
$replace bool($0, $1, CTX_ROP_NOT(CTX_ROP_SRC));
$with ~$0;
$replace bool($0, $1, CTX_ROP_SRC & CTX_ROP_NOT(CTX_ROP_DST));
$with $0 & ~$1;
$replace bool($0, $1, CTX_ROP_NOT(CTX_ROP_DST));
$with ~$1;
$replace bool($0, $1, CTX_ROP_SRC ^ CTX_ROP_DST);
$with $0 ^ $1;
$replace bool($0, $1, CTX_ROP_NOT(CTX_ROP_SRC & CTX_ROP_DST));
$with ~($0 & $1);
$replace bool($0, $1, CTX_ROP_SRC & CTX_ROP_DST);
$with $0 & $1;
$replace bool($0, $1, CTX_ROP_NOT(CTX_ROP_SRC) ^ CTX_ROP_DST);
$with ~$0 ^ $1;
$replace bool($0, $1, CTX_ROP_DST);
$with $1;
$replace bool($0, $1, CTX_ROP_NOT(CTX_ROP_SRC) | CTX_ROP_DST);
$with ~$0 | $1;
$replace bool($0, $1, CTX_ROP_SRC);
$with $0;
$replace bool($0, $1, CTX_ROP_SRC | CTX_ROP_NOT(CTX_ROP_DST));
$with $0 | ~$1;
$replace bool($0, $1, CTX_ROP_SRC | CTX_ROP_DST);
$with $0 | $1;
$replace bool($0, $1, CTX_ROP_NOT(0));
$with ~0;

/* apply boolean under mask: boolm(a,b,op,mask)
   returns bool(a,b,op) for the 1 bits in mask, b for the zero bits */
$replace boolm($0, $1, $2, ~0);
$with bool($0,$1,$2);
$replace boolm($0, $1, $2, 0);
$with $1;
$replace boolm($0, $1, CTX_ROP_NOT(0), $3);
$with $1 | $3;
$replace boolm($0, $1, CTX_ROP_DST, $3);
$with $1;
$replace boolm($0, $1, $c2, $3);
$with bool($0, $1, $2) & $3 | $1 & ~$3;

/* apply shading under mask: shadem(a,b,mask)
   returns a for the 1 bits in mask, b for the zero bits */
$replace shadem($0, $1, ~0);
$with $0;
$replace shadem($0, $1, 0);
$with $1;
$replace shadem($0, $1, $2);
$with $0 & $2 | $1 & ~$2;


#define FASTOPS (CTX_ROP_SRC, CTX_ROP_SRC^CTX_ROP_DST, 0, 0xF)
#define FASTMONOOPS (CTX_ROP_SRC|CTX_ROP_DST, CTX_ROP_SRC^CTX_ROP_DST, ~CTX_ROP_SRC&CTX_ROP_DST)
#define FASTBINOPS (CTX_ROP_SRC|CTX_ROP_DST, CTX_ROP_SRC^CTX_ROP_DST, ~CTX_ROP_SRC&CTX_ROP_DST)

$defprefix($fastrops,$fastropse);
/* fastrops(ropcode, depth, code) */
$replace $fastrops($0, 1, $2);
$with $switchoute($0, FASTMONOOPS, $2);
$replace $fastrops($0, $c1, $2);
$with $specialcasee($0, FASTOPS, $2);
extern char mono_remap0[16];
extern char mono_remap1[16];

/* PIXROP(newrop,oldrop,oldcolor,depth); declares newrop */
$replace PIXROP($0, $1, $2, 1);
$with {
    int $0 = $2 ? mono_remap1[$1] : mono_remap0[$1];
};
$replace PIXROP($0, $1, $2, $c3);
$with {
    int $0 = $1;
};

/* PIXCOLOR(newcol,oldcol,depth); declares newcol */
$replace PIXCOLOR($0, $1, 1);
$with {
    int $0 = $1;
};
$replace PIXCOLOR($0, $1, $c2);
$with {
    register int $0 = $1;
};
