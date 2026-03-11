#ifndef	SH_SMALL
#ifndef lint
static char sccsid[] = "@(#)memVcS3.c 23.3 91/03/13 SMI";
#endif

#ifdef REF
#include <ref/config.h>
#endif

#include <sys/types.h>
#include "shapes.h"
#include <di/shapes.h>
#include <di/fb_ctx.h>
#include <di/fb_render.h>

/****
 *
 * sh_fb_L3DQ(ras, p)		direct or indexed
 * DQVind(ras, p)		indexed color
 * DQVrgb(ras, p)		direct color
 *
 * Draw depth-cued vector. Use the Z components of the pen and P
 * to compute the color of the vector.
 *
 * Smaller Z values are closer, larger ones are farther away.
 * The object color is the color of the closest part of the object.
 * Things farther away will have color indexes smaller than the
 * object color.
 *
 * <real color> = <object color> + p1.z + (p2.z - p1.z) / 2
 *
 * For RGB color models, each RGB color component is computed
 * independently. In this case, it is assumed that the VDC has
 * been set up so that the Z values will map between 0 and 1.
 * This depth cueing routine knows about how COLOR_RGB values
 * are stored internally; that each component is a single byte
 * value between 0 and 255. It converts the fract Z value to a
 * range 0 - 255; the integer portion of the fract is discarded.
 *
 * The first time a depth-cued vector is drawn, it does not know
 * what color model is being used. When the color model is established,
 * the appropriate routine is selected so that it does not have to
 * be checked again for each vector.
 *
 ****/
#ifdef	i386
static
DQVind(ras, p)
     RASTER	ras;
     POINT_B3D	*p;
{
    FAST fract save_col = FB_col;

    FB_col += (FB_pen.z + p->z) >> (16 + 1);
    sh_386_fb_Vect(ras, p);
    FB_col = save_col;
}

static
DQVrgb(ras, p)
FAST RASTER	ras;
     POINT_B3D	*p;
{
    FAST fract z;
    FAST COLOR *cp = Get_Context(FB_ctx, CTX_COLOR);
    COLOR c;

    z = (FB_pen.z + p->z) >> (16 + 1 - 8);
    c.c_rgb.t = COL_RGB;
    c.c_rgb.r = cp->c_rgb.r + z;
    c.c_rgb.g = cp->c_rgb.g + z;
    c.c_rgb.b = cp->c_rgb.b + z;
    FB_col = Apply_Cmap(Get_Raster(ras, RAS_CMAP), &c);
    sh_386_fb_Vect(ras, p);
}

sh_386_fb_L3DQ(ras, p)
     RASTER	ras;
     POINT_B3D	*p;
{
FAST fract save_col = FB_col;

    FB_rnd_line = (RND_FUNC) DQVind;		/* force indexed mode */
    FB_col += (FB_pen.z + p->z) >> (16 + 1);	/* compute color index */
    sh_fb_Vect(ras, p);
    FB_col = save_col;
}

#else	/* not i386 */
static
DQVind(ras, p)
     RASTER	ras;
     POINT_B3D	*p;
{
    FAST fract save_col = FB_col;

    FB_col += (FB_pen.z + p->z) >> (16 + 1);
    sh_fb_Vect(ras, p);
    FB_col = save_col;
}

static
DQVrgb(ras, p)
FAST RASTER	ras;
     POINT_B3D	*p;
{
    FAST fract z;
    FAST COLOR *cp = Get_Context(FB_ctx, CTX_COLOR);
    COLOR c;

    z = (FB_pen.z + p->z) >> 1;
    if (ras->RAS_DIM.z != 1)
       z = frdiv(z, fracti(ras->RAS_DIM.z));
    c.c_rgb.t = COL_RGB;
    c.c_rgb.r = floorfr(cp->c_rgb.r * z);
    c.c_rgb.g = floorfr(cp->c_rgb.g * z);
    c.c_rgb.b = floorfr(cp->c_rgb.b * z);
    FB_col = Apply_Cmap(Get_Raster(ras, RAS_CMAP), &c);
    sh_fb_Vect(ras, p);
}

sh_fb_L3DQ(ras, p)
     RASTER	ras;
     POINT_B3D	*p;
{
FAST fract save_col = FB_col;

    if (Get_Cmap(Get_Raster(ras, RAS_CMAP), CMAP_INPUT) != COL_INDEX)
      {
       FB_rnd_line = (RND_FUNC) DQVrgb;		/* force direct mode */
       return (DQVrgb(ras, p));
      }
    FB_rnd_line = (RND_FUNC) DQVind;		/* force indexed mode */
    FB_col += (FB_pen.z + p->z) >> (16 + 1);	/* compute color index */
    sh_fb_Vect(ras, p);
    FB_col = save_col;
}
#endif	/* i386 */
#endif	/* SH_SMALL */
