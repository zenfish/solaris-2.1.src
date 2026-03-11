#ifndef lint
static  char sccsid[] = "@(#)test_lines.c 1.11 92/05/13 Copyr 1990 Sun Micro";
#endif

#include <stdio.h>
#include <shapes.h>
#include <sh_CMAP.h>
#include <sh_RAS.h>
#include <stdio.h>
#include "sdrtns.h"

#define FSCALE 13.0
#define SCALE 13

static char msg[80];
test_lines(ctx, ras)
CONTEXT ctx;
RASTER ras;
{
        CMAP cmap;
        PATH path, path_store;
        RASTER line_ras, child_raster;
        COORD_2D dim, org;
        unsigned char *data, *initial_ptr;
        COLOR *c;
        int i, j, k, ht, wt;
        extern load_cmap() ;
	POINT p, cp;
/**********************************************************************
   Following variables are copied from test_polygons routine. They
   are used for checking the validity of the test. 
*********************************************************************/
        int child_width, child_height, child_depth;
        char *mobs = (char *)NULL;
        char *mexp = (char *)NULL;
        unsigned mask=0xffffffff;
        int x_pos, y_pos, format;
        int n; /* register */
        char *wptr, *rptr;
        register int wt_ht_mul, val;
        CONTEXT ctx_store;

	func_name = "test_lines";
	TRACE_IN
	/*printf("In the test_lines routine\n");*/
        ht = Get_Raster(ras, RAS_HEIGHT);
        wt = Get_Raster(ras, RAS_WIDTH);
	Clear_Context(ctx);
        child_raster = Create_Raster(RAS_CHILD, ras);
        if (child_raster == NULL) {
                sprintf(msg,"Error: Could not create child raster.\n" );
		send_message(0, FATAL, msg);
                return(-1);
        }
        ctx_store= Create_Context(CTX_GENERIC, child_raster);
        path = Get_Context(ctx, CTX_PATH);
        path_store = Get_Context(ctx_store, CTX_PATH);
	Set_Context(ctx, CTX_SHADE, CTX_SHADE_SOLID);
        dim.x = child_width = wt ;
        dim.y = child_height = ht ;
        Set_Raster(child_raster, RAS_DIM, &dim);
        child_depth = (int)Get_Raster(child_raster, RAS_DEPTH);
    switch (child_depth) {
        case 1:
                format = RAS_ALIGN_32|RAS_DEPTH_1;
                break;
        case 8:
                format = RAS_ALIGN_32|RAS_DEPTH_8;
                break;
        case 32:
                format = RAS_ALIGN_32|RAS_DEPTH_32;
                break;
        default:
                format = RAS_ALIGN_32;
    }
        mobs = (char *)malloc((wt * ht * child_depth)/8 );
        if (mobs == NULL) {
                sprintf(msg,"Error:  ERROR_MALLOC_FAILED");
		send_message(0, FATAL, msg);
                return(-1);
        }

        /* create memory to read from frame buffer */
        mexp = (char *)malloc((child_width * child_height * child_depth)/8 );
        if (mexp == NULL) {
                sprintf(msg,"Error:  ERROR_MALLOC_FAILED");
		send_message(0, FATAL, msg);
                return(-1);
        }
        wt_ht_mul = (child_width * child_height);
        wptr = (char *)mexp;
        rptr = (char *)mobs;

        cmap =  Get_Raster(ras, RAS_CMAP);
        c = (COLOR *) malloc(sizeof(COLOR));
        if(!cmap) {
        printf("Can not create CMAP\n"); return(-1);    }
        load_cmap(cmap);
        Install_Cmap(cmap);

	/* always do after creating or re-alloc'ing a raster  */
        if (!Color_Index(c, 255)) printf("Could not get color\n");
        Set_Context(ctx, CTX_COLOR, c);
	Clear_Context(ctx);  
   for(k=0; k<wt/125; k++)
    for(i=0; i<ht/125; i++) {
        if (i>=8) j=i-8; else j=i;
        if (!Color_Index(c, (1<<j)%256)) printf("Could not get color\n");
        Set_Context(ctx, CTX_COLOR, c);
        Set_Context(ctx, CTX_SHADE, CTX_SHADE_OFF);
        Draw_F2D(ctx, PT_MOVE, (float)k*100, (float)i*100);
        Draw_F2D(ctx, PT_LINEREL, 100.0, 100.0);
        Draw_F2D(ctx, PT_MOVE, 0.0, -100.0);
        Draw_F2D(ctx, PT_LINEREL, -100.0, 100.0);
        Draw_F2D(ctx, PT_MOVE, 0.0, -100.0);
        Display_Context(ctx, CTX_RENDER_FLUSH);
        Clear_Path( path, PATH_INIT);
	if (check4abort()) goto break_run;
	}
   for(k=0; k<wt/125; k++)
    for(i=0; i<ht/125; i++) {
        if (i>=8) j=i-8; else j=i;
        if (!Color_Index(c, (1<<j)%256)) printf("Could not get color\n");
        Set_Context(ctx_store, CTX_COLOR, c);
        Set_Context(ctx_store, CTX_SHADE, CTX_SHADE_OFF);
        Draw_F2D(ctx_store, PT_MOVE, (float)k*100, (float)i*100);
        Draw_F2D(ctx_store, PT_LINEREL, 100.0, 100.0);
        Draw_F2D(ctx_store, PT_MOVE, 0.0, -100.0);
        Draw_F2D(ctx_store, PT_LINEREL, -100.0, 100.0);
        Display_Context(ctx_store, CTX_RENDER_FLUSH);
        Clear_Path( path_store, PATH_INIT); 
	if (check4abort()) goto break_run;
    }
/* Read data from child raster into mexp. This becomes expected data */
        Read_Raster(child_raster, mexp, format);
/* Read data from cg6 raster into mobs. This becomes observed data */
        Read_Raster(ras, mobs, format);
for(i=0; i<wt*ht;i++)
        if(*rptr++!=*wptr++)  {
        x_pos= (wptr-mexp)%wt;
        y_pos= (wptr-mexp)/ht;
        printf("x_pos: %d, y_pos: %d. *mobs: %x, *mexp: %x.\n", x_pos, y_pos, *rptr, *wptr);
	if (check4abort()) goto break_run;
        }
        if (cmap) Remove_Cmap(cmap);
	if (mobs) free(mobs);
	if (mexp) free(mexp);

	TRACE_OUT
	return(1);
break_run:

	clean_up(ctx);
	TRACE_OUT
}
