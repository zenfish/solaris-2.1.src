#ifndef lint
static  char sccsid[] = "@(#)test_rop.c 1.3 92/04/20 Copyr 1990 Sun Micro";
#endif

#include <shapes.h>
#include <stdio.h>
#include <sdrtns.h>
#define SCALE 13.0

RASTER flag_ras, stipple_ras;

#define SSCALE 14.0
spinnaker(ctx, bow_x, bow_y)
register CONTEXT ctx;
register float bow_x, bow_y;
{
Curve(ctx, PATH_CURVE_BEZIER, 3);
Draw_F2D(ctx, PT_MOVE, bow_x - SSCALE*3.0, bow_y);
Draw_F2H(ctx, PT_CURVE, bow_x -SSCALE*8.5, bow_y-SSCALE*6.5 , 0.4);
Draw_F2D(ctx, PT_CURVE, bow_x, bow_y - SSCALE*7.0);
 
Draw_F2H(ctx, PT_CURVE, bow_x+ SSCALE*8.5, bow_y - SSCALE*6.5 , 0.4);
Draw_F2D(ctx, PT_CURVE, bow_x + SSCALE*3.0, bow_y);
 
Draw_F2H(ctx, PT_CURVE,  bow_x,  bow_y - SSCALE*2.0, 0.75);
Draw_F2D(ctx, PT_CURVE, bow_x - SSCALE*3.0, bow_y);
Close(ctx);
}
 
#define FSCALE 13.0
flag(ctx,x, y)
register CONTEXT ctx;
         float   x, y;
{
COLOR *c;
int i;
 
/*
 * use direct color
 */
        c = (COLOR *)malloc(sizeof(COLOR));
for (i = 1; i <= 13; i++)
  {
/*
   if (i % 2)   Color(ctx, Color_RGB(c, 1.0, 0.0, 0.0));
   else         Color(ctx, Color_RGB(c, 1.0, 1.0, 1.0));
*/
   Draw_F2D(ctx, PT_MOVE, x , y+3.0*(i-1)*FSCALE/13.0);
   Draw_F2D(ctx, PT_LINEREL, 5.0*FSCALE, 0.0);
   Draw_F2D(ctx, PT_LINEREL, 0.0, 3*FSCALE/13.0);
   Draw_F2D(ctx, PT_LINEREL, -5.0*FSCALE, 0.0);
   Close(ctx);
  }

/*Color(ctx, Color_RGB(c, 0.0, 0.0, 1.0)); */
Draw_F2D(ctx, PT_MOVE, x, y);
Draw_F2D(ctx, PT_LINEREL, 5.0*FSCALE/2.0, 0.0);
Draw_F2D(ctx, PT_LINEREL, 0.0, 3*FSCALE*7/13.0);
Draw_F2D(ctx, PT_LINEREL, -5.0*FSCALE/2.0, 0.0);
Close(ctx);
}

create_rasters(ctx)
CONTEXT ctx;
{
CMAP cmap;
COLOR *c;
POINT cp;
RASTER ras;
/*
 * Create a raster with an ON-OFF pattern
 */
        c = (COLOR *)malloc(sizeof(COLOR));
stipple_ras = Create_Raster(RAS_MEMORY, 0);
Set_Raster(stipple_ras, RAS_DEPTH, 8);
Set_Raster(stipple_ras, RAS_DIM, Coord_2D (&cp, 2, 2));
cmap = Create_Cmap(stipple_ras, COL_INDEX, 1 << 8);
Set_Raster(stipple_ras, RAS_CMAP, cmap);
Set_Context(ctx, CTX_RASTER, stipple_ras);
Set_Context(ctx, CTX_COLOR, Color_Index(c, 0xFF));
Set_Context(ctx, CTX_BACK_COLOR, Color_Index(c, 255));
Set_Context(ctx, CTX_SHADE, CTX_SHADE_OFF);
Clear_Context(ctx);
Draw_I2D(ctx, PT_MOVE, 0, 0); Draw_I2D(ctx, PT_LINE, 1, 1);
Display_Context(ctx, CTX_RENDER_FLUSH);

/*
 * Put the flag in another raster
 */
flag_ras = Create_Raster(RAS_TYPE_MEMORY, 0);
Set_Raster(flag_ras, RAS_DEPTH, 8);
Set_Raster(flag_ras, RAS_DIM, Coord_2D(&cp, (10.0 + 5.0*SCALE), (6.0  + 3.0*SCALE)));
Set_Raster(flag_ras, RAS_CMAP, 0);
Set_Context(ctx, CTX_RASTER, flag_ras); 
Set_Context(ctx, CTX_SHADE, CTX_SHADE_SOLID);
Set_Context(ctx, CTX_BACK_COLOR, Color_Index(c, 128));
Clear_Context(ctx);  
flag(ctx, 5.0, 3.0);
Display_Context(ctx, CTX_RENDER_FLUSH);

/*
 * Restore context
 */
ras = Get_Context(ctx, CTX_RASTER);
Set_Context(ctx, CTX_RASTER, ras);
Set_Context(ctx, CTX_COLOR, Color_Index(c, 4)        );
Set_Context(ctx, CTX_BACK_COLOR, Color_Index(c, 64));
}

flag_screen(ctx)
CONTEXT ctx;
{
Set_Context(ctx, CTX_FILL_STYLE, CTX_FILL_TEXTURED);

Set_Context(ctx, CTX_ROP, CTX_ROP_XOR); 
Set_Context(ctx, CTX_FILL_RASTER, flag_ras);
spinnaker(ctx, 75.0, 180.0);
spinnaker(ctx, 250.0, 185.0);
Display_Context(ctx, CTX_RENDER_FLUSH);
getchar();

Set_Context(ctx, CTX_ROP, CTX_ROP_AND); 
Set_Context(ctx, CTX_FILL_RASTER, stipple_ras);
spinnaker(ctx, 75.0, 180.0);
spinnaker(ctx, 250.0, 185.0);
Display_Context(ctx, CTX_RENDER_FLUSH);
getchar();

Set_Context(ctx, CTX_ROP, CTX_ROP_XOR); 
Set_Context(ctx, CTX_FILL_RASTER, flag_ras);
spinnaker(ctx, 75.0, 180.0);
spinnaker(ctx, 250.0, 185.0);
Display_Context(ctx, CTX_RENDER_FLUSH);
}


test_rop(ctx)
CONTEXT ctx;
{
TRANSFORM VT;
POINT p;
COLOR *c;
RASTER ras;
extern boat();

TRACE_IN
printf("In the test_rop routine\n");
c = (COLOR *)malloc(sizeof(COLOR));
ras = Get_Context(ctx, CTX_RASTER);
Set_Raster(ras, RAS_CMAP, 0);
Set_Context(ctx, CTX_BACK_COLOR, Color_Index(c, 8)    );
Set_Context(ctx, CTX_COLOR,  Color_Index(c, 127)       );
Clear_Context(ctx);

create_rasters(ctx);

Set_Context(ctx, CTX_PIPELINE, CTX_APPLY_VIEW | CTX_APPLY_RENDER);
VT = Get_Context(ctx, CTX_VIEW_TRANSFORM);
Scale_Transform(VT, Point_F2D(&p, 2.0, 2.0));

Set_Context(ctx, CTX_SHADE, CTX_SHADE_SOLID);
boat(ctx, 75.0, 180.0);
boat(ctx, 250.0, 185.0);
Display_Context(ctx, CTX_RENDER_FLUSH);
getchar();

flag_screen(ctx);
getchar();
	TRACE_OUT
}

