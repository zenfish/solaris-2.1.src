#ifndef lint
static  char sccsid[] = "@(#)test_cmap.c 1.22 92/05/13 Copyr 1990 Sun Micro";
#endif

#include <sys/types.h>
#include <stdio.h>
#include <shapes.h>
#include <sh_CMAP.h>
#include <sh_RAS.h>
#include <stdio.h>
#include <sys/file.h>
#include <sys/fcntl.h>
#include <sys/filio.h>
#include "sdrtns.h"

#define SIZE_OF_CMAP 256

#define RED_FAILED 1
#define GREEN_FAILED 2
#define BLUE_FAILED 3
#define FD_GET_FAILED 4

extern check4abort(), clean_up();
Unsgn8          *r, *g, *b, *tmp ;
CMAP_RGB_UNPACKED_DATA  cmap_data ; /*
Unsgn8 *cmap_data ;  */
COL_type count;
static char msg[40];

/* As obvious from the function name, the function loads the colormap
   with a value of increasing R,G, and B to give a gray scale effect */

load_gray(cmap)
CMAP cmap;
{
	Unsgn8 *op;
	int i;
	
	func_name = "load_gray";
	TRACE_IN
        cmap_data.index =0;
        cmap_data.count =SIZE_OF_CMAP;
        cmap_data.red= (Unsgn8 *) malloc(3* SIZE_OF_CMAP* sizeof(Unsgn8));
        if (!cmap_data.red) return(NULL);

        cmap_data.green = cmap_data.red + SIZE_OF_CMAP;
        cmap_data.blue = cmap_data.green + SIZE_OF_CMAP;

        op = cmap_data.red ;
        for (i=SIZE_OF_CMAP; i>0; i--)  *op++ = i;
        op = cmap_data.green ;
        for (i=SIZE_OF_CMAP; i>0; i--)  *op++ = i;
        op = cmap_data.blue ;
        for (i=SIZE_OF_CMAP; i>0; i--)  *op++ = i;

        Write_Cmap(cmap, &cmap_data, CMAP_UNPACKED_RGB) ;
	if( cmap_data.red) free(cmap_data.red) ; 
	TRACE_OUT
}

/* load function loads a value supplied by r,g,b arrays into the colormap */

load(cmap, r,g,b)
CMAP cmap;
Unsgn8 *r, *g, *b;
{
	Unsgn8 *op;
	int i;

/*
        func_name = "load";
        TRACE_IN */
	cmap_data.index =0;
	cmap_data.count =SIZE_OF_CMAP;
	cmap_data.red= (Unsgn8 *) malloc(3* SIZE_OF_CMAP* sizeof(Unsgn8));
	if (!cmap_data.red) return(NULL);
	cmap_data.green = cmap_data.red + SIZE_OF_CMAP;
	cmap_data.blue = cmap_data.green + SIZE_OF_CMAP;
	op = cmap_data.red ;
	for (i=SIZE_OF_CMAP; i>0; i--)  *op++ = *r++;
	op = cmap_data.green ;
	for (i=SIZE_OF_CMAP; i>0; i--)  *op++ = *g++;
	op = cmap_data.blue ;
	for (i=SIZE_OF_CMAP; i>0; i--)  *op++ = *b++;
	Write_Cmap(cmap, &cmap_data, CMAP_UNPACKED_RGB) ;
        Install_Cmap(cmap);
	if( cmap_data.red) free(cmap_data.red) ;
/*
	TRACE_OUT
*/
}

/* laod_cmap loads the colormap with pre-defined values. These values are
   shown in the function. */

load_cmap(cmap)
CMAP cmap;
{
        Unsgn8 *op;
	Unsgn8 *og, *ob;
        int i;

        func_name = "load_cmap";
        TRACE_IN
        cmap_data.index =0;
        cmap_data.count =SIZE_OF_CMAP;
        cmap_data.red= (Unsgn8 *) malloc(3* SIZE_OF_CMAP* sizeof(Unsgn8));
        if (!cmap_data.red) return(NULL);

        cmap_data.green = cmap_data.red + SIZE_OF_CMAP;
        cmap_data.blue = cmap_data.green + SIZE_OF_CMAP;

        op = cmap_data.red ;
        og = cmap_data.green ;
        ob = cmap_data.blue ;
        for (i=0; i<SIZE_OF_CMAP; i++)  
		{ 
		  switch(i)
		   {
			case 0: 				/* Black */
				*op++=0; *og++=0; *ob++=0;  
				break;
			case 1:  				/* Red */
                        	*op++=255; *og++=0; *ob++=0; 
                        	break; 
			case 2:  				/* Orange */
                        	*op++=255; *og++=128; *ob++=0; 
                        	break; 
			case 4:  				/* Yellow */
                        	*op++=255; *og++=255; *ob++=0; 
                        	break; 
			case 8:  				/* Cyan */
                        	*op++=0; *og++=255; *ob++=255; 
                        	break; 
			case 16:  				/* Green */
                        	*op++=0; *og++=255; *ob++=0; 
                        	break; 
			case 32:  				/* Blue */
                        	*op++=0; *og++=0; *ob++=255; 
                        	break; 
			case 64:  				/* Pink */
                        	*op++=255; *og++=183; *ob++=183; 
                        	break; 
			case 128:  				/* Violet */
                        	*op++=255; *og++=0; *ob++=255; 
                        	break; 
			case 255:  				/* White */
                        	*op++=255; *og++=255; *ob++=255; 
                        	break; 
			default:
			*op++=i; *og++=i; *ob++=i;
			}
		}

        Write_Cmap(cmap, &cmap_data, CMAP_UNPACKED_RGB) ;
        Install_Cmap(cmap);
        if( cmap_data.red) free(cmap_data.red) ;
	TRACE_OUT
}

test_polygon(ctx, ras)
CONTEXT ctx;
RASTER ras;
{
	CMAP cmap;
	CMAP_RGB_UNPACKED_DATA  cmap_data ;
	char  *data;
	int ht, wt, k;
	Unsgn8          *op ;
	PATH path, path_store;
	int i, j;
	COLOR *c;
	char ch;
	RASTER child_raster;
        COORD_2D dim, org;
        int child_width, child_height, child_depth;
        char *mobs = (char *)NULL;
        char *mexp = (char *)NULL;
        unsigned mask=0xffffffff;
        int x_pos, y_pos, format;
        int n; /* register */
        char *wptr, *rptr;
        register int wt_ht_mul, val;
	CONTEXT ctx_store;

/* The purpose of the test is to test the colormap for cg6. This is
   done by writing a specific value to the colormap and reading it
   back. This happens to be a problem while using the pixrect (as
   done earlier) or shapes library calls. As these can write to a
   disk location and read from that location. The data from disk can
   be loaded to the actual hardware colormap but can not be read back.

   A more appropriate solution will probably be use ioctl calls to 
   do a read operation. 
*/
        func_name = "test_polygon";
	TRACE_IN
	ht = Get_Raster(ras, RAS_HEIGHT);
	wt = Get_Raster(ras, RAS_WIDTH);
	child_raster = Create_Raster(RAS_CHILD, ras);
	ctx_store= Create_Context(CTX_GENERIC, child_raster);
    	if (child_raster == NULL) {
        	sprintf(msg,"Error: Could not create child raster.\n" );
        	return(-1);
    	}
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
        	return(-1);
    	}   
 
    	/* create memory to read from frame buffer */
    	mexp = (char *)malloc((child_width * child_height * child_depth)/8 );
    	if (mexp == NULL) {
        	sprintf(msg,"Error:  ERROR_MALLOC_FAILED");
        	return(-1);
    	}
    	wt_ht_mul = (child_width * child_height);
    	wptr = (char *)mexp;
    	rptr = (char *)mobs;

	cmap = Create_Cmap(ras->ras_screen, COL_INDEX, SIZE_OF_CMAP);   
	c = (COLOR *) malloc(sizeof(COLOR));
	if(!cmap) {
	printf("Can not create CMAP\n"); return(-1);	}
	load_gray(cmap);
/* Actually write the colormap to the hardware colormap */
        Install_Cmap(cmap);
        path = Get_Context(ctx, CTX_PATH);
        Clear_Path( path, PATH_INIT);
        path_store = Get_Context(ctx_store, CTX_PATH);
        Clear_Path( path, PATH_INIT);
	Clear_Context(ctx);
	Clear_Context(ctx_store);

/* The for loops draw polygons in different colors on the screen. The
   first set of for loops draws a gray-scale set of polygons. The colors
   are picked up with increasing intensity, CTX_SHADE_SOLID causes the
   drawing to be in solid colors specified by the colormap. */

   for(k=0; k<wt/125; k++) {
    for(i=0; i<ht/125; i++) {
	if (i>=10) j=i-10; else j=i;
        if (!Color_Index(c, (1<<j)%256)) printf("Could not get color\n");
        Set_Context(ctx, CTX_COLOR, c);
        Set_Context(ctx_store, CTX_COLOR, c);
        Set_Context(ctx, CTX_SHADE, CTX_SHADE_SOLID);
        Set_Context(ctx_store, CTX_SHADE, CTX_SHADE_SOLID);
        Draw_F2D(ctx, PT_MOVE, (float)k*125, (float)i*125);
        Draw_F2D(ctx_store, PT_MOVE, (float)k*125, (float)i*125);
        Draw_F2D(ctx, PT_LINEREL, 100.0, 0.0);
        Draw_F2D(ctx_store, PT_LINEREL, 100.0, 0.0);
        Draw_F2D(ctx, PT_LINEREL, -100.0, 100.0);
        Draw_F2D(ctx_store, PT_LINEREL, -100.0, 100.0);
        Draw_F2D(ctx, PT_LINEREL, 100.0, 0.0);
        Draw_F2D(ctx_store, PT_LINEREL, 100.0, 0.0);
        Draw_F2D(ctx, PT_LINEREL, -100.0, -100.0);
        Display_Context(ctx, CTX_RENDER_FLUSH);
        Display_Context(ctx_store, CTX_RENDER_FLUSH);
        Clear_Path( path, PATH_INIT);
        Clear_Path( path_store, PATH_INIT); 
	if (check4abort()) goto break_run;
    }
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
	}
	load_cmap(cmap);
	Install_Cmap(cmap); 
	path = Get_Context(ctx, CTX_PATH);

   for(k=0; k<wt/125; k++)
    for(i=0; i<ht/125; i++) {
	if (i>=10) j=i-10; else j=i;
	if (!Color_Index(c, (1<<j)%256)) printf("Could not get color\n");
/*
	Set_Context(ctx, CTX_COLOR, c);
	Set_Context(ctx, CTX_SHADE, CTX_SHADE_SOLID);
        Draw_F2D(ctx, PT_MOVE, (float)k*125, (float)i*125);
        Draw_F2D(ctx, PT_LINEREL, 100.0, 0.0);
        Draw_F2D(ctx, PT_LINEREL, -100.0, 100.0);
        Draw_F2D(ctx, PT_LINEREL, 100.0, 0.0);
        Draw_F2D(ctx, PT_LINEREL, -100.0, -100.0);
	Display_Context(ctx, CTX_RENDER_FLUSH);
	Clear_Path( path, PATH_INIT); */
        Set_Context(ctx, CTX_COLOR, c);
        Set_Context(ctx_store, CTX_COLOR, c);
        Set_Context(ctx, CTX_SHADE, CTX_SHADE_SOLID);
        Set_Context(ctx_store, CTX_SHADE, CTX_SHADE_SOLID);
        Draw_F2D(ctx, PT_MOVE, (float)k*125, (float)i*125);
        Draw_F2D(ctx_store, PT_MOVE, (float)k*125, (float)i*125);
        Draw_F2D(ctx, PT_LINEREL, 100.0, 0.0);
        Draw_F2D(ctx_store, PT_LINEREL, 100.0, 0.0);
        Draw_F2D(ctx, PT_LINEREL, -100.0, 100.0);
        Draw_F2D(ctx_store, PT_LINEREL, -100.0, 100.0);
        Draw_F2D(ctx, PT_LINEREL, 100.0, 0.0);
        Draw_F2D(ctx_store, PT_LINEREL, 100.0, 0.0);
        Draw_F2D(ctx, PT_LINEREL, -100.0, -100.0);
        Display_Context(ctx, CTX_RENDER_FLUSH);
        Display_Context(ctx_store, CTX_RENDER_FLUSH);
        Clear_Path( path, PATH_INIT);
        Clear_Path( path_store, PATH_INIT);
	if (check4abort()) goto break_run;
    }
/* Read data from child raster into mexp. This becomes expected data */
        Read_Raster(child_raster, mexp, format);
/* Read data from cg6 raster into mobs. This becomes observed data */
        Read_Raster(ras, mobs, format);
    	wptr = (char *)mexp;
    	rptr = (char *)mobs;
for(i=0; i<wt*ht;i++)
	if(*rptr++!=*wptr++)  {
	x_pos= (wptr-mexp)%wt;
	y_pos= (wptr-mexp)/ht;
	printf("x_pos: %d, y_pos: %d. *mobs: %x, *mexp: %x.\n", x_pos, y_pos, *rptr, *wptr);
	}

/* Load the colormap with various color values and draw lines */
        load_cmap(cmap);
        Install_Cmap(cmap);
        path = Get_Context(ctx, CTX_PATH);
	Clear_Context(ctx);
   for(k=0; k<=wt/100; k++)
    for(i=0; i<=ht/100; i++) {
        if (i>=8) j=i-8; else j=i;
        if (!Color_Index(c, (1<<j)%256)) printf("Could not get color\n");
        Set_Context(ctx, CTX_COLOR, c);
        Set_Context(ctx, CTX_SHADE, CTX_SHADE_OFF);
        Draw_F2D(ctx, PT_MOVE, (float)k*100, (float)i*100);
        Draw_F2D(ctx, PT_LINEREL, 100.0, -100.0);
        Draw_F2D(ctx, PT_LINEREL, 0.0, 100.0);
        Draw_F2D(ctx, PT_LINEREL, -100.0, -100.0);
        Display_Context(ctx, CTX_RENDER_FLUSH);
        Clear_Path( path, PATH_INIT);
	if (check4abort()) goto break_run;
    }
	if( cmap) Remove_Cmap(cmap);
	Clear_Path( path, PATH_INIT);
	if (mexp) free(mexp);
	if (mobs) free(mobs);
	TRACE_OUT
	return(1);
break_run:
	clean_up(ctx);
}	

unsigned char red1[256], grn1[256], blu1[256];
unsigned char red2[256], grn2[256], blu2[256];
test_cmap(ctx)
CONTEXT ctx;
{

	unsigned int planes = 0xff;
        int i, j, k, knt;
	char msg[100];
	int fd=NULL;
	extern my_putcolormap(), my_getcolormap();

	func_name= "test_cmap";
	TRACE_IN
	
	fd = open(device_name, O_RDWR, 0666);
	if (fd==NULL) {sprintf(msg, "\nError while opening device");
	errorprint(-FD_GET_FAILED, msg);}
        /* set certain color map locations with data */

        /*
         * gray scale forward
         */
        for (i = 0; i <= 255; i++)
        {
                red1[i] = i; grn1[i] = i; blu1[i] = i;
        }
        my_putcolormap(fd, 0, 256, red1, grn1, blu1);
        my_getcolormap(fd, 0, 256, red2, grn2, blu2);

        checkmap();

        /*
         * gray scale backward
         */

        for (i = 0, j = 255; i <= 255; i++, j--)
        {
                red1[i] = j; grn1[i] = j; blu1[i] = j;
        }
        my_putcolormap(fd, 0, 256, red1, grn1, blu1);
        my_getcolormap(fd, 0, 256, red2, grn2, blu2);
 
        checkmap();
 
        /*
         * 5's and A's
         */
 
        for (i = 0; i <= 255; i += 2)
        {
                red1[i] = 0xaa; red1[i+1] = 0x55;
                grn1[i] = 0x55; grn1[i+1] = 0xaa;
                blu1[i] = 0xaa; blu1[i+1] = 0x55;
        }
 
        my_putcolormap(fd, 0, 256, red1, grn1, blu1);
        my_getcolormap(fd, 0, 256, red2, grn2, blu2);
 
        checkmap();
 
        /*
         * A's and 5's
         */
 
        for (i = 0; i <= 255; i += 2)
        {
                red1[i] = 0x55; red1[i+1] = 0xaa;
                grn1[i] = 0xaa; grn1[i+1] = 0x55;
                blu1[i] = 0x55; blu1[i+1] = 0xaa;
        }

        my_putcolormap(fd, 0, 256, red1, grn1, blu1);
        my_getcolormap(fd, 0, 256, red2, grn2, blu2);

        checkmap();

        /*
         * zoom through colors
         * the colors will be
         *
         *      red to cyan
         *      green to magenta
         *      blue to yellow
         *
         *      cyan to white
         *      magenta to white
         *      yellow to white
         *
         *      white to red
         *      white to green
         *      white to blue
         *
         *      red to black
         *      green to black
         *      blue to black
         *
         *      black to cyan
         *      black to magenta
         *      black to yellow
         *
         *      white to black
         *
         */

        /*      red to cyan     */
        k = 0; i = 0; j = 255;
        knt = 16;
        do {
                red1[k] = j; grn1[k] = i; blu1[k] = i;
                k++;
                i = k * 16 - 1;
                j = 255 - i;
        } while (k < knt);
        /*      green to magenta        */
        i = 0; j = 255;
        knt += 16;
        do {
                red1[k] = i; grn1[k] = j; blu1[k] = i;
                k++;
                i = k * 16 - 1;
                j = 255 - i;
        } while (k < knt);

        /*      blue to yellow  */
        i = 0; j = 255;
        knt += 16;
        do {
                red1[k] = i; grn1[k] = i; blu1[k] = j;
                k++;
                i = k * 16 - 1;
                j = 255 - i;
        } while (k < knt);

        /*      cyan to white   */
        i = 0;
        knt += 16;
        do {
                red1[k] = i; grn1[k] = 255; blu1[k] = 255;
                k++;
                i = k * 16 - 1;
        } while (k < knt);

        /*      majenta to white        */

        i = 0;
        knt += 16;
        do {
                red1[k] = 255; grn1[k] = i; blu1[k] = 255;
                k++;
                i = k * 16 - 1;
        } while (k < knt);

        /*      yellow to white */
        i = 0;
        knt += 16;
        do {
                red1[k] = 255; grn1[k] = 255; blu1[k] = i;
                k++;
                i = k * 16 - 1;
        } while (k < knt);

        /*      white to red    */
        j = 255;
        knt += 16;
        do {
                red1[k] = 255; grn1[k] = j; blu1[k] = j;
                k++;
                j = 255 - k * 16 - 1;
        } while (k < knt);
        /*      white to green  */
        j = 255;
        knt += 16;
        do {
                red1[k] = j; grn1[k] = 255; blu1[k] = j;
                k++;
                j = 255 - k * 16 - 1;
        } while (k < knt);
        /*      white to blue   */
        j = 255;
        knt += 16;
        do {
                red1[k] = j; grn1[k] = j; blu1[k] = 255;
                k++;
                j = 255 - k * 16 - 1;
        } while (k < knt);

        /*      red to black    */
        j = 255;
        knt += 16;
        do {
                red1[k] = j; grn1[k] = 0; blu1[k] = 0;                k++;
                j = 255 - k * 16 - 1;
        } while (k < knt);
        /*      green to black  */
        j = 255;
        knt += 16;
        do {
                red1[k] = 0; grn1[k] = j; blu1[k] = 0;
                k++;
                j = 255 -  k * 16 - 1;
        } while (k < knt);
        /*      blue to black   */
        j = 255;
        knt += 16;
        do {
                red1[k] = 0; grn1[k] = 0; blu1[k] = j;
                k++;
                j = 255 - k * 16 - 1;
        } while (k < knt);

        /*      black to cyan   */
        i = 0;
        knt += 16;
        do {
                red1[k] = 0; grn1[k] = i; blu1[k] = i;
                k++;
                i = k * 16 - 1;
        } while (k < knt);

        /*      black to magenta        */
        i = 0;
        knt += 16;
        do {
                red1[k] = i; grn1[k] = 0; blu1[k] = i;
                k++;
                i = k * 16 - 1;
        } while (k < knt);

        /*      black to yellow */
        i = 0;
        knt += 16;
        do {
                red1[k] = i; grn1[k] = i; blu1[k] = 0;
                k++;
                i = k * 16 - 1;
        } while (k < knt);

        /*      white to black  */
        j = 255;
        knt += 16;
        do {
                red1[k] = j; grn1[k] = j; blu1[k] = j;
                k++;
                j = 255 - k * 16 - 1;
        } while (k < knt);
        my_putcolormap(fd, 0, 256, red1, grn1, blu1);
        my_getcolormap(fd, 0, 256, red2, grn2, blu2);

        checkmap();

	TRACE_OUT
        return(0);
}

checkmap()
{
        int i;
	char msg[100];
	extern errorprint();

        func_name = "checkmap";
        TRACE_IN
        for (i = 0; i <= 255; i++)
        {
                if (red1[i] != red2[i])
                {
          sprintf(msg, "Colormap error - red, loc = %d, exp = %d, actual = %d.",
                                i, red1[i], red2[i]);
                        errorprint(-RED_FAILED, msg);
                }
                if (grn1[i] != grn2[i])
                {
          sprintf(msg, "Colormap error - green, loc = %d, exp = %d, actual = %d.",
                                i, grn1[i], grn2[i]);
                        errorprint(-GREEN_FAILED, msg);
                }
                if (blu1[i] != blu2[i])
                {
          sprintf(msg, "Colormap error - blue, loc = %d, exp = %d, actual = %d.",
                                i, blu1[i], blu2[i]);
                        errorprint(-BLUE_FAILED, msg);
                }
        }
	TRACE_OUT
        return(0);
}

