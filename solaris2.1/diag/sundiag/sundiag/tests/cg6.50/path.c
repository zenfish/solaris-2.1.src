#ifndef lint
static  char sccsid[] = "@(#)path.c 1.10 92/04/20 Copyr 1990 Sun Micro";
#endif

#include <shapes.h>
#include <stdio.h>
#include "sdrtns.h"

PATH scene_path, clip_path;
 COLOR c;
SHAPE scene_shape;

rect(ctx, x, y, dx, dy)
CONTEXT ctx;
float x, y, dx, dy;
{
Draw_F2D(ctx, PT_MOVE, x, y);
Draw_F2D(ctx, PT_LINEREL, dx, 0);
Draw_F2D(ctx, PT_LINEREL,  0, dy);
Draw_F2D(ctx, PT_LINEREL, -dx, 0);
}

set_up_clip(ctx)
CONTEXT ctx;
{
SHAPE clip_shape;

clip_path = Create_Path(PATH_GENERIC, 0);

Set_Context(ctx, CTX_PATH, clip_path);

Set_Context(ctx, CTX_SHADE, CTX_SHADE_SOLID);
Color(ctx, Color_RGB(&c, 0.0, 0.0, 1.0));

rect(ctx, 50.0, 50.0, 250.0, 350.0);
rect(ctx, 350.0, 50.0, 250.0, 350.0);
rect(ctx, 350.0, 450.0, 250.0, 350.0); 
rect(ctx, 50.0, 450.0, 250.0, 350.0); 
clip_shape = Create_Shape(SHAPE_GENERIC, 0);
Path_Shape(clip_shape, clip_path, ctx->CTX_AREA_STYLE);
Set_Context(ctx, CTX_PATH, clip_path);
Set_Context(ctx, CTX_PATH, 0);
}

create_scene(ctx)
CONTEXT ctx;
{
SHAPE val;
scene_path = Create_Path(PATH_GENERIC, 0);
Set_Context(ctx, CTX_PATH, scene_path);
scene_shape = Create_Shape(SHAPE_GENERIC, 0);
Color(ctx, Color_RGB(&c, 1.0, 1.0, 1.0));
boat(ctx, 75.0, 180.0);
boat(ctx, 150.0, 185.0);
boat(ctx, 250.0, 185.0);
sea(ctx);
Path_Shape(scene_shape, scene_path, ctx->CTX_AREA_STYLE);
val=Copy_Shape(scene_shape, 0, 70, 90);
Display_Shape(val, ctx, SHAPE_NOCLIP);
}

void test2(ctx)
CONTEXT ctx;
{
 TRANSFORM trans;
 POINT p;
 float f;

TRACE_IN
printf("In the test2 routine\n");
Set_Context(ctx, CTX_PIPELINE, CTX_APPLY_VIEW | CTX_APPLY_RENDER);
trans = Get_Context(ctx, CTX_VIEW_TRANSFORM);

Set_Context(ctx, CTX_BACK_COLOR, Color_RGB(&c, 0.0, 1.0, 0.0));
Clear_Context(ctx);

set_up_clip(ctx);
create_scene(ctx);

for (f=0.5; f < 3.5; f+=0.5) {
    Identity_Transform(trans);
    Set_Context(ctx, CTX_SHADE, CTX_SHADE_SOLID);
    Set_Context(ctx, CTX_COLOR, Color_RGB(&c, 1.0, 1.0, 0.0));
    Display_Path(clip_path, ctx);
    Scale_Transform(trans, Point_F2D(&p, f, f)); 
    Display_Context(ctx, CTX_RENDER_FLUSH);
    Set_Context(ctx, CTX_COLOR, Color_RGB(&c, 1.0, 1.0, 1.0));
    Display_Path(scene_path, ctx);
   }
	TRACE_OUT
}

test3(ctx, x, y)
CONTEXT ctx;
float x, y; 
{
int i, j ;
PATH path, polygon_path;
SHAPE val, polygon_shape;

TRACE_IN
printf("In the test3 routine\n");
/*
polygon_path=Create_Path(PATH_GENERIC, 0);
Set_Context(ctx, CTX_PATH, polygon_path);
polygon_shape = Create_Shape(SHAPE_GENERIC, 0);
path = Create_Path(PATH_GENERIC, 0);
Set_Context(ctx, CTX_PATH, path);
*/
Color(ctx, Color_RGB(&c, 1.00, 1.0, 1.0));
Set_Context(ctx, CTX_SHADE, CTX_SHADE_SOLID);

	Draw_F2D(ctx, PT_MOVE, x, y);
	Draw_F2D(ctx, PT_LINEREL, 100.0, 0.0);
	Draw_F2D(ctx, PT_LINEREL, -100.0, 100.0);
	Draw_F2D(ctx, PT_LINEREL, 100.0, 0.0);
	Draw_F2D(ctx, PT_LINEREL, -100.0, -100.0);

/*
Path_Shape(polygon_shape, polygon_path, ctx->CTX_AREA_STYLE);
Display_Shape(polygon_shape, ctx, SHAPE_NOCLIP);
for(j=0;j<900/125;j++)
for(i=0; i<1152/125;i++)
{
val=Copy_Shape(polygon_shape, 0, i*125, j*125);
Display_Shape(val, ctx, SHAPE_NOCLIP);
}
*/
/*
Display_Path(polygon_path, ctx);
*/
Display_Context(ctx, CTX_RENDER_FLUSH);
TRACE_OUT
}

test4(ctx, sib_ctx)
CONTEXT ctx;
CONTEXT sib_ctx;
{
TRACE_IN
	Set_Context(ctx, CTX_SHADE, CTX_SHADE_SOLID);

        Draw_F2D(ctx, PT_MOVE, 100.0, 100.0);
        Draw_F2D(ctx, PT_LINEREL, 100.0, 0.0);
        Draw_F2D(ctx, PT_LINEREL, -100.0, 100.0);
        Draw_F2D(ctx, PT_LINEREL, 100.0, 0.0);
        Draw_F2D(ctx, PT_LINEREL, -100.0, -100.0);
    Display_Context(ctx, CTX_RENDER_FLUSH);

	Set_Context(sib_ctx, CTX_SHADE, CTX_SHADE_SOLID);

        Draw_F2D(ctx, PT_MOVE, 300.0, 300.0);
        Draw_F2D(ctx, PT_LINEREL, 100.0, 0.0);
        Draw_F2D(ctx, PT_LINEREL, -100.0, 100.0);
        Draw_F2D(ctx, PT_LINEREL, 100.0, 0.0);
        Draw_F2D(ctx, PT_LINEREL, -100.0, -100.0);
    Display_Context(sib_ctx, CTX_RENDER_FLUSH);
TRACE_OUT
}

PATH make_path(ctx)
CONTEXT ctx;
{
int i, j ;
PATH path, polygon_path;
SHAPE val, polygon_shape;
 
polygon_path=Create_Path(PATH_GENERIC, 0);
Set_Context(ctx, CTX_PIPELINE, CTX_APPLY_CONSTRUCT| CTX_APPLY_RENDER);
Set_Context(ctx, CTX_PATH, polygon_path);
Set_Context(ctx, CTX_SHADE, CTX_SHADE_SOLID);
 
        Draw_F2D(ctx, PT_MOVE, 10, 10);
        Draw_F2D(ctx, PT_LINEREL, 100.0, 0.0);
        Draw_F2D(ctx, PT_LINEREL, -100.0, 100.0);
        Draw_F2D(ctx, PT_LINEREL, 100.0, 0.0);
        Draw_F2D(ctx, PT_LINEREL, -100.0, -100.0);
 
Display_Path(polygon_path,ctx);
return((PATH)polygon_path);
}


polymarker(ctx, mark, n, pts)
register CONTEXT ctx;
         PATH    mark;
register int     n;
register float   *pts;
{
register PATH_ITEM   *pi;
         PATH    positions;
         PATH    marker;
         PATHREADER pr;
         CTX_pipeline pipe;
/*
 * Transform all the input points using the current viewing
 * pipeline and save them in a path
 */
pipe = Get_Context(ctx, CTX_PIPELINE);
Set_Context(ctx, CTX_PATH, positions = Create_Path(PATH_GENERIC, 0));
/*
Set_Context(ctx, CTX_PIPELINE, pipe | CTX_APPLY_RENDER);
*/
if (n <= 1) return;
do
  {
   Draw_F2D(ctx, PT_MOVE, *pts, *(pts + 1));
   pts += 2;
  }
while (--n != 10);

/*
 * Read back the transformed coordinates from the path and draw
 * the marker at each position
 */
Set_Context(ctx, CTX_PIPELINE, 0); 
Set_Context(ctx, CTX_PATH, 0);
Read_Path(positions, &pr, PATH_READ_POINTS);
marker = (PATH) Create_Obj( CLASS_PATH, 0);
mark = make_path(ctx);
Assign_Obj( &marker, mark);
switch (Get_Obj(marker, OBJ_CLASS_ID))
  {
   case CLASS_PATH:                     /* marker is a path */
   while (pi = Next_Path(&pr))
     {
      Set_Context(ctx, CTX_PEN, pi);
      Display_Context(ctx, CTX_RENDER_FLUSH);	
     }
   break;

/*
   case CLASS_RASTER:               
   while (pi = Next_Path(&pr))
     {
      Set_Context(ctx, CTX_PEN, pi);
      Display_Raster(marker, ctx);
     }
   break;
*/
  }
Destroy_Path(positions);
Set_Context(ctx, CTX_PIPELINE, pipe);
}

