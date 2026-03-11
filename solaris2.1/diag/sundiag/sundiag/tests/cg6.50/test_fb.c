#ifndef lint
static  char sccsid[] = "@(#)test_fb.c 1.11 92/04/20 Copyr 1990 Sun Micro";
#endif

#include <stdio.h>
#include <shapes.h>
#include <sh_CMAP.h>
#include <sh_RAS.h>
#include <stdio.h>
#include "sdrtns.h"

/* Frame buffer test. It loads the colormap, and writes a walking 
   one's pattern. The screens are divided into eight equal vertical
   segments. Each segment is written with a different value. The values
   are assigned in a way to have a walking one's pattern. */

static char msg[40];
extern check4abort();
extern clean_up();

test_fb(ctx)
CONTEXT ctx;
{
	CMAP cmap;
	RASTER mem_exp, child_raster;
	PATH path;
	RASTER ras;
	COORD_2D dim, org;
	unsigned char *data, *initial_ptr;
	COLOR *c;
	int x_pos, y_pos, format;
	int i, j, k, n; /* register */
	char *wptr, *rptr;
	register int pps, val;
	extern load_cmap();
	int child_width, child_height, child_depth;
    	char *mwrite = (char *)NULL;
	char *mread = (char *)NULL;
	unsigned mask=0xffffffff;

	func_name = "test_fb";
	TRACE_IN
	sprintf(msg, "Testing Frame buffer\n");
        path = Get_Context(ctx, CTX_PATH);
        Clear_Path( path, PATH_INIT);
        Draw_F2D(ctx, PT_LINEREL, 0.0, 0.0);
        Draw_F2D(ctx, PT_LINEREL, -100.0, 100.0);
        Draw_F2D(ctx, PT_LINEREL, 100.0, 0.0);
        Draw_F2D(ctx, PT_LINEREL, -100.0, -100.0);

	c = (COLOR *)malloc(sizeof(COLOR));
	ras = Get_Context(ctx, CTX_RASTER);
    	dim.x = Get_Raster(ras, RAS_WIDTH);
    	dim.y = Get_Raster(ras, RAS_HEIGHT);
	mem_exp = Create_Raster(RAS_MEMORY, 0);
	cmap= Get_Raster(ras, RAS_CMAP);
	if (cmap)
	load_cmap(cmap);
	else { sprintf(msg, "Could not get cmap.\n");
		send_message(0, FATAL, msg); }
	Set_Raster(mem_exp, RAS_DEPTH, Get_Raster(ras, RAS_DEPTH));
	Set_Raster(mem_exp, RAS_DIM, &dim);
        if (!Color_Index(c, 2)) { sprintf(msg,"Could not get color\n");
				 send_message(0, FATAL, msg); }
	Set_Context(ctx, CTX_BACK_COLOR, c);
	Clear_Context(ctx);
	sleep(1);
        if (!Color_Index(c, 4)) { sprintf(msg,"Could not get color\n");
				  send_message(0, FATAL, msg); }
	Set_Context(ctx, CTX_BACK_COLOR, c);
	Clear_Context(ctx);
	sleep(1);
        if (!Color_Index(c, 64)) { sprintf(msg,"Could not get color\n");
				   send_message(0, FATAL, msg); }
	Set_Context(ctx, CTX_BACK_COLOR, c);
	Clear_Context(ctx);
	sleep(1);
        if (!Color_Index(c, 128)) {sprintf(msg,"Could not get color\n");
				   send_message(0, FATAL, msg); }
	Set_Context(ctx, CTX_BACK_COLOR, c);
	Clear_Context(ctx);
	sleep(1);

    child_raster = Create_Raster(RAS_CHILD, ras);
    if (child_raster == NULL) {
        sprintf(msg,"Error: Could not create child raster.\n" );
	send_message(0, FATAL, msg);
	return(-1);
    }
        dim.x = child_width = (int)Get_Raster(ras, RAS_WIDTH)/(int)Get_Raster(ras, RAS_DEPTH);
        dim.y = child_height = Get_Raster(ras, RAS_HEIGHT);
    	Set_Raster(child_raster, RAS_DIM, &dim);	
	child_depth = (int)Get_Raster(child_raster, RAS_DEPTH);
    /* Read and  Write format */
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
    /* create memory to write random pattern */
    mwrite = (char *)malloc((child_width * child_height * child_depth)/8 );
    if (mwrite == NULL) {
        sprintf(msg,"Error:  ERROR_MALLOC_FAILED");
	send_message(0, FATAL, msg);
        return(-1);
    }

    /* create memory to read from frame buffer */
    mread = (char *)malloc((child_width * child_height * child_depth)/8 );
    if (mread == NULL) {
        sprintf(msg,"Error:  ERROR_MALLOC_FAILED");
	send_message(0, FATAL, msg);
        return(-1);
    }
    pps = (child_width * child_height);
    wptr = (char *)mwrite;
     for(i = 1; i <= 0x80; i <<= 1)
      {
	  org.x = 0;
	if(format==(RAS_ALIGN_32|RAS_DEPTH_8))
	  val = (char ) i; 
	else if (format==(RAS_ALIGN_32|RAS_DEPTH_32))
	  val = (i<<16)|(i<<8)|i; 
	for(j=0; j<child_depth; j++)
	{
	  org.y = 0;
          Set_Raster(child_raster, RAS_ORG, &org);
          if (!Color_Index(c, 1<<j)) { sprintf(msg,"Could not get color\n");
					send_message(0, FATAL, msg); }
	  Set_Context(ctx, CTX_BACK_COLOR, c);
	  if(format==(RAS_ALIGN_32|RAS_DEPTH_8))
    	    wptr = (char *)mwrite;
	  else if (format==(RAS_ALIGN_32|RAS_DEPTH_32))
	    wptr = mwrite;
	  org.x = org.x+child_width;
	  if(format==(RAS_ALIGN_32|RAS_DEPTH_8))
          { if (val == 0x80)
           	val = 0x1;
            else
                val <<= 1;}
	  else if (format==(RAS_ALIGN_32|RAS_DEPTH_32))
	   { if (val == 0x808080)
                val = 0x010101;
            else
                val <<= 1;   /* ??? */
  	   }
    	  for (n = 0 ; n < pps - 1 ; n++) 
/*	  if(format==(RAS_ALIGN_32|RAS_DEPTH_8))
    	    *wptr++ = (char *)val;
	  else if (format==(RAS_ALIGN_32|RAS_DEPTH_32)) */
	    *wptr++ = val;
	  Write_Raster(child_raster, mwrite, format);
          Read_Raster(child_raster, mread, format);
          wptr = mwrite;
          rptr = mread;
          for (k = 0 ; k < pps ; k++) {
              if ((*wptr ^ *rptr) & mask) {
 		x_pos = (i-1)*child_width+(wptr-mwrite)%child_width;
 		y_pos = (wptr-mwrite)/child_width;
 		printf("Screen location x: %d, y: %d, Obs: 0x%x, Exp: 0x%x\n", x_pos, y_pos, *rptr, *wptr);
                 }
                wptr++;
                rptr++;
              }
	if (check4abort()) goto break_run;
           } /* for j loop */
	} /* for i loop */
	Clear_Path(Get_Context(ctx, CTX_PATH), PATH_INIT);
	TRACE_OUT
	return(1);
break_run:
	clean_up(ctx); 
	TRACE_OUT
}
		
