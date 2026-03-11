#ifndef lint
static  char sccsid[] = "@(#)test_boat.c 1.8 92/04/20 Copyr 1990 Sun Micro";
#endif

#include <shapes.h>
#include <stdio.h>
#include "sdrtns.h"
#include <math.h>
#include <sh_CTX.h>
#define OCEAN_PTS       31

POINT p;

struct { float x, y; } ocean_data[] = {
  0.0, 200.0,    20.0, 180.0,    40.0, 200.0,
 60.0, 180.0,    80.0, 200.0,   100.0, 180.0,
120.0, 200.0,   140.0, 180.0,   160.0, 200.0,
180.0, 180.0,   200.0, 200.0,   220.0, 180.0,
240.0, 200.0,   260.0, 180.0,   280.0, 200.0,
300.0, 180.0,   320.0, 200.0,   340.0, 180.0,
360.0, 200.0,   380.0, 180.0,   400.0, 200.0,
420.0, 180.0,   440.0, 200.0,   460.0, 180.0,
480.0, 200.0,   500.0, 180.0,   520.0, 200.0,
540.0, 180.0,   560.0, 200.0,   580.0, 180.0,
580.0, 180.0
};

float pat_data[] = { 13.0, 4.0, -1.0 };

void
sea(ctx)
register CONTEXT  ctx;
{
register int i;
Set_Context(ctx, CTX_SHADE, CTX_SHADE_OFF);

Draw_F2D(ctx, PT_MOVE, ocean_data[0].x, ocean_data[0].y);
for (i = 1; i < OCEAN_PTS; i++)
   Draw_F2D(ctx, PT_LINE, ocean_data[i].x, ocean_data[i].y);
}

void
boat(ctx,bow_x, bow_y)
register CONTEXT ctx;
register float bow_x, bow_y;
{
/* jib */
Draw_F2D(ctx, PT_MOVE, bow_x, bow_y);
Draw_F2D(ctx, PT_LINEREL, -25.0, -25.0);
Draw_F2D(ctx, PT_LINEREL, 50.0, -75.0);
Draw_F2D(ctx, PT_LINEREL, -25.0, 100.0);
/* mainsail */
Draw_F2D(ctx, PT_MOVEREL, 5.0, -15.0);
Draw_F2D(ctx, PT_LINEREL, 30.0, -120.0);
Draw_F2D(ctx, PT_LINEREL, 40.0, 110.0);
Draw_F2D(ctx, PT_LINEREL, -70.0, 10.0);
}

void 
test_boat(ctx)
CONTEXT ctx;
{

	TRACE_IN
	printf("In the test_boat routine\n");
	Set_Context(ctx, CTX_SHADE, CTX_SHADE_SOLID);

	boat(ctx, 75.0, 180.0);
	boat(ctx, 250.0, 185.0);

/*
pat = Create_Path(PAT_RANGE, (float *)pat_data);
Set_Context(ctx, CTX_LINE_PATTERN, pat);
Set_Context(ctx, CTX_LINE_STYLE, CTX_LINE_DASHED);
*/
	sea(ctx);

        Display_Context(ctx, CTX_RENDER_FLUSH);
	printf("Displayed sea and boats\n");
	TRACE_OUT
}

#define PI 3.14159

rotate_boat(ctx, size)
register CONTEXT ctx;
register float   size;
{
register int       i;
register TRANSFORM model;
PATH scene_path;

scene_path = Create_Path(PATH_GENERIC, 0);
Set_Context(ctx, CTX_PATH, scene_path);
Set_Context(ctx, CTX_PIPELINE, CTX_APPLY_CONSTRUCT| CTX_APPLY_RENDER | CTX_APPLY_VIEW|CTX_APPLY_MODEL);
        boat(ctx, 750.0, 180.0);

model = Get_Context(ctx, CTX_VIEW_TRANSFORM);
Set_Context(ctx, CTX_SHADE, CTX_SHADE_SOLID);
        boat(ctx, 750.0, 180.0);
for (i = 0; i < 4; ++i)
  {
/*
Scale_Transform(model, Point_F2D(&p, 1.1, 1.1));  
   Rotate_Transform(model, TRANS_AXIS_Z, M_PI/3); 
        boat(ctx, 750.0, 180.0); */
Scale_Transform(model, Point_F2D(&p, 1.1, 1.1));  
   Display_Context(ctx, CTX_RENDER_FLUSH);
  }
Display_Context(ctx, CTX_RENDER_FLUSH);
}

void test1(ctx)
CONTEXT ctx;
{
	register TRANSFORM model;
	PATH	path;

path = Create_Path(PATH_GENERIC, 0);
Set_Context(ctx, CTX_PATH, path);
rotate_boat(ctx, 100.);
getchar();
}
