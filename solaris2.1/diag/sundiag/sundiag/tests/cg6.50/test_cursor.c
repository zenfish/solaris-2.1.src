#ifndef lint
static  char sccsid[] = "@(#)test_cursor.c 1.9 92/05/13 Copyr 1990 Sun Micro";
#endif

#include <stdio.h>
#include <shapes.h>
#include <sh_CMAP.h>
#include <sh_RAS.h>
#include <sh_CURSOR.h>
#include <stdio.h>
#include "sdrtns.h"

/* Cursor test - Get a cursor, install it. Move it around on
 * a proper background to show the effects of overlay. Update
 * colors. Destroy. This is just a visual test. No read back or
 * other verification is provided */
extern check4abort(), clean_up();

test_cursor(ras, ctx)
RASTER ras;
CONTEXT ctx;
{
	RASTER screen, cursor_image, cursor_mask;
	CURSER cursor;
        POINT p;
        COLOR   c[2];
        int     i, overlap_notification_required, x, y;
        COORD_2D dim;
	char *cur_write, *wptr;	

	func_name= "test_cursor";
	TRACE_IN
	cursor = Create_Cursor();
	cursor_image = Create_Raster( RAS_MEMORY, NULL);
	Set_Raster(cursor_image, RAS_DEPTH, 1);
        dim.x=32;
        dim.y=32;
        Set_Raster(cursor_image, RAS_DIM, &dim);
        cursor_mask = Create_Raster(RAS_MEMORY, NULL);
        Set_Raster(cursor_mask, RAS_DEPTH, 1);
        Set_Raster(cursor_mask, RAS_DIM, &dim);
	
/* If it is not an 8 bit raster, then do proper operation. 
        Set_Context(ctx, CTX_RASTER, cursor_image); 

        Set_Context(ctx, CTX_SHADE, CTX_SHADE_SOLID);
	Draw_F2D(ctx, PT_MOVE, 10.00, 1.25);
	Draw_F2D(ctx, PT_LINEREL, 20.00, 0.0);
	Draw_F2D(ctx, PT_LINEREL, 0.00, 10.25);
	Draw_F2D(ctx, PT_LINEREL, -20.00, 0.0);
	Draw_F2D(ctx, PT_LINEREL, 0.00, -10.25); */
	wptr = cur_write = (char *)malloc(32*4*sizeof(char));	
        for(i=0;i<128; i++)
        if((i<4)||(i>123))
        *wptr++ = 0xff;
        else if(i%4==0)
        *wptr++ = 0xc0;
        else if((i%4-3)==0)
        *wptr++ = 0x03;
	Write_Raster(cursor_image, cur_write, RAS_ALIGN_32|RAS_DEPTH_8); 
	Write_Raster(cursor_mask, cur_write, RAS_ALIGN_32|RAS_DEPTH_8);
        /* associate cursor with cursor image */
        Set_Cursor(cursor, CURS_IMAGE_RASTER, cursor_image);
        Set_Cursor(cursor, CURS_MASK_RASTER, cursor_mask);
        /* associate cursor with screen */
        Set_Cursor(cursor, CURS_RASTER, ras);
        overlap_notification_required = Get_Cursor(cursor, CURS_NEEDS_CUES);

        Color_Index(&c[0], 0); /* Foreground */
        Color_Index(&c[1], 1); /* Background */
        Set_Cursor(cursor, CURS_COLORS, c);

        if (overlap_notification_required)
            Set_Raster(ras, RAS_CURSOR_OVERLAP, ~0);

 x=100; y=200;
            dim.y = y;
        for(x=100;x<800;x++)
            { dim.x = x;
              Set_Cursor(cursor, CURS_ORG, &dim);
              for(i=0;i<2000;i++) ;}
        for(y=200;y<500;y++)
            { dim.y = y;
              Set_Cursor(cursor, CURS_ORG, &dim);
              for(i=0;i<2000;i++) ;}
/* Remove the cusrsor from the screen by taking it to a far away point */
	      dim.x=2000;
	      dim.y=2000;
              Set_Cursor(cursor, CURS_ORG, &dim);
	if (cur_write) free(cur_write);
	if (cursor) Destroy_Cursor(cursor);
        if (check4abort()) goto break_run;
	TRACE_OUT
	return(1);
break_run:
        clean_up(ctx);
        TRACE_OUT
}
