/*	dbuf.c	For doublebuffer testing of Quadro family Lego's.
*/
#ifndef lint
static  char sccsid[] = "@(#)dbuf.c 1.10 92/08/24 Copyr 1990 Sun Micro";
#endif

#include <sys/types.h>
#include <stdio.h>
#include <shapes.h>
#include <sh_CTX.h>
#include "lego.h"
#include "macro.h"
#include <stdio.h>
#include <sys/file.h>
#include <sys/fcntl.h>
#include <signal.h>
#include <sgtty.h>
#include "fbio.h"
#include "cg6var.h"
#include "sdrtns.h"


#define L_FHC_CONFIG             ( 0x000 / sizeof(int) )

int 	*fbc;
/*	int 	*fhc_base;		*/
int 	*fhc;
int 	*thc;
int 	*dac;
int testing_secondary_buffer = FALSE;
int width;
int height;


unsigned char buff0red[256], buff0grn[256], buff0blu[256];
unsigned char buff1red[256], buff1grn[256], buff1blu[256];
extern red1[256], grn1[256], blu1[256];

int temp[28];
save()
{
	int i=0;

	if (!fbc) {printf("fbc not mapped.\n");return(-1);}
	if (!fhc) {printf("fhc not mapped.\n");return(-1);}
	if (!thc) {printf("thc not mapped.\n");return(-1);}
	if (!dac) {printf("dac not mapped.\n");return(-1);}

	temp[i++]=read_lego_fhc ( fhc + L_FHC_CONFIG );
	temp[i++]=read_lego_thc ( thc + L_THC_HCMISC );
	temp[i++]=read_lego_fbc ( fbc + L_FBC_FCOLOR );
	temp[i++]=read_lego_fbc ( fbc + L_FBC_BCOLOR );
	temp[i++]=read_lego_fbc ( fbc + L_FBC_MISC );
        temp[i++]=read_lego_fbc(fbc + L_FBC_RASTEROFFX); 
        temp[i++]=read_lego_fbc(fbc + L_FBC_RASTEROFFY);
        temp[i++]=read_lego_fbc(fbc + L_FBC_AUTOINCX);  
        temp[i++]=read_lego_fbc(fbc + L_FBC_AUTOINCY); 
        temp[i++]=read_lego_fbc(fbc + L_FBC_CLIPMINX);
        temp[i++]=read_lego_fbc(fbc + L_FBC_CLIPMINY);
        temp[i++]=read_lego_fbc(fbc + L_FBC_CLIPMAXX);
        temp[i++]=read_lego_fbc(fbc + L_FBC_CLIPMAXY);
        temp[i++]=read_lego_fbc(fbc + L_FBC_CLIPCHECK);
        temp[i++]=read_lego_fbc(fbc + L_FBC_FCOLOR);  
        temp[i++]=read_lego_fbc(fbc + L_FBC_BCOLOR); 
        temp[i++]=read_lego_fbc(fbc + L_FBC_RASTEROP); 
        temp[i++]=read_lego_fbc(fbc + L_FBC_PLANEMASK);
        temp[i++]=read_lego_fbc(fbc + L_FBC_PIXELMASK);
        temp[i++]=read_lego_fbc(fbc + L_FBC_PATTALIGN); 
        temp[i++]=read_lego_fbc(fbc + L_FBC_PATTERN0); 
        temp[i++]=read_lego_fbc(fbc + L_FBC_PATTERN1);
        temp[i++]=read_lego_fbc(fbc + L_FBC_PATTERN2);  
        temp[i++]=read_lego_fbc(fbc + L_FBC_PATTERN3); 
        temp[i++]=read_lego_fbc(fbc + L_FBC_PATTERN4);
        temp[i++]=read_lego_fbc(fbc + L_FBC_PATTERN5); 
        temp[i++]=read_lego_fbc(fbc + L_FBC_PATTERN6);
        temp[i++]=read_lego_fbc(fbc + L_FBC_PATTERN7); 

}

restore()
{
        int i=0;

        if (!fbc) {printf("fbc not mapped.\n");return(-1);}
        if (!fhc) {printf("fhc not mapped.\n");return(-1);}
        if (!thc) {printf("thc not mapped.\n");return(-1);}
        if (!dac) {printf("dac not mapped.\n");return(-1);}
        write_lego_fhc ( fhc + L_FHC_CONFIG, temp[i++] );
        write_lego_thc ( thc + L_THC_HCMISC, temp[i++] );
        write_lego_fbc ( fbc + L_FBC_FCOLOR, temp[i++] );
        write_lego_fbc ( fbc + L_FBC_BCOLOR, temp[i++] );
        write_lego_fbc ( fbc + L_FBC_MISC, temp[i++] );
        write_lego_fbc(fbc + L_FBC_RASTEROFFX,         temp[i++]);
        write_lego_fbc(fbc + L_FBC_RASTEROFFY,         temp[i++]);
        write_lego_fbc(fbc + L_FBC_AUTOINCX  ,         temp[i++]);
        write_lego_fbc(fbc + L_FBC_AUTOINCY  ,         temp[i++]);
        write_lego_fbc(fbc + L_FBC_CLIPMINX  ,         temp[i++]);
        write_lego_fbc(fbc + L_FBC_CLIPMINY  ,         temp[i++]);
        write_lego_fbc(fbc + L_FBC_CLIPMAXX  ,      temp[i++]);
        write_lego_fbc(fbc + L_FBC_CLIPMAXY  ,       temp[i++]);
        write_lego_fbc(fbc + L_FBC_CLIPCHECK ,temp[i++]);
        write_lego_fbc(fbc + L_FBC_FCOLOR    ,temp[i++]);
        write_lego_fbc(fbc + L_FBC_BCOLOR    ,temp[i++]);
        write_lego_fbc(fbc + L_FBC_RASTEROP  ,temp[i++]);
        write_lego_fbc(fbc + L_FBC_PLANEMASK ,temp[i++]);
        write_lego_fbc(fbc + L_FBC_PIXELMASK ,temp[i++]);
        write_lego_fbc(fbc + L_FBC_PATTALIGN ,temp[i++]);
        write_lego_fbc(fbc + L_FBC_PATTERN0  ,temp[i++]);
        write_lego_fbc(fbc + L_FBC_PATTERN1  ,temp[i++]);
        write_lego_fbc(fbc + L_FBC_PATTERN2  ,temp[i++]);
        write_lego_fbc(fbc + L_FBC_PATTERN3  ,temp[i++]);
        write_lego_fbc(fbc + L_FBC_PATTERN4  ,temp[i++]);
        write_lego_fbc(fbc + L_FBC_PATTERN5  ,temp[i++]);
        write_lego_fbc(fbc + L_FBC_PATTERN6  ,temp[i++]);
        write_lego_fbc(fbc + L_FBC_PATTERN7  ,temp[i++]);
        return(0);

}

dbuf(ctx, r)
CONTEXT ctx;
RASTER r;
{
	long	tmp;
        int     i, temp;
	RASTER ras;
	int  bc, fc;

	func_name = "dbuf";
	TRACE_IN
	height = Get_Raster(r, RAS_HEIGHT);	
	width = Get_Raster(r, RAS_WIDTH);
	fhc = map_lego_fhc() ;
	if(fhc == (int *)-1) return(-1);
	fbc = map_lego_fbc() ;
	if(fbc ==(int *) -1) return(-1);
 /* printf("\n *fhc: %x", *(fhc+ 0x0/(sizeof (int)) ) );  */
	dac = map_lego_dac() ;
	if(dac ==(int *) -1) return(-1);
	thc = map_lego_thc() ;
	if(thc ==(int *) -1) return(-1);

        temp = read_lego_fhc ( fhc + L_FHC_CONFIG );
	save();
	if (setup(height, width)==-1) {
		printf("\nResolution not supported for double buffering.");
		return( 0 ) ;
	}
	bc = read_lego_fbc( fbc + L_FBC_FCOLOR);
	fc = read_lego_fbc( fbc + L_FBC_BCOLOR);

/*	Set DB1 Mode */
	tmp = read_lego_thc ( thc + L_THC_HCMISC );
	tmp &= ~0x300000;
	tmp |= 0x100000;
	write_lego_thc ( thc + L_THC_HCMISC, tmp );

/*	Set Double Buffered Window */
	tmp = read_lego_fbc ( fbc + L_FBC_MISC );
	tmp &= ~0xc00000;
	tmp |= 0x400000;
	write_lego_fbc ( fbc + L_FBC_MISC, tmp );

	display_buff_0();
	write_buff_0_1();
	read_buff_0();

	set_fcolor(255);
	set_bcolor(155);
	set_fcolor(200);
	
	write_buff_1();
	set_fcolor(0);
        rectangle ( 0, 0, width, height ); 
	set_fcolor(30);

	test_cmap(ctx);  

	triangle ( 100, 100, 150, height -50, 50, height -50 );
	write_buff_0();
	set_fcolor(180);
	rectangle ( 0, 0, width/3, height/2 );
	rectangle ( width/2+300, height/2+100, width, height );
	for(i=0;i<100;i++)
	flip_buffer();

	sleep(3);
	flip_buffer();
	sleep(3);
	flip_buffer();
	sleep(3);

	for(i=0;i<100;i++)
	flip_buffer();
	set_fcolor(255);
	set_bcolor(0);

	use_buffer_1();
	testing_secondary_buffer=TRUE;
/*
	testfb_to_fb();
	test_blits();
        test_lines();
        test_polygons();
        init_cmapnfb( red1, grn1, blu1);
        testcolormap();
        clear_screen();
        test_sine();
*/
	
/*      Reset DB1 Mode */
        tmp = read_lego_thc ( thc + L_THC_HCMISC );
        tmp &= ~0x300000;
        write_lego_thc ( thc + L_THC_HCMISC, tmp );

/*      Set Double Buffered Window */
        tmp = read_lego_fbc ( fbc + L_FBC_MISC );
        tmp &= ~0xc00000;
	set_fcolor(fc);
	set_bcolor(bc);
        write_lego_fbc ( fbc + L_FBC_MISC, tmp );
        write_lego_fhc(fhc + L_FHC_CONFIG,temp&~0x200);

	testing_secondary_buffer=FALSE;
	restore();
	use_buffer_0();
	TRACE_OUT	
}


setup(height,width)
int height,width;
{
        int     count;
	int  config;

	func_name = "setup";
	TRACE_IN

	config= read_lego_fhc(fhc+L_FHC_CONFIG);
 if (width  ==1280)
	write_lego_fhc(fhc + L_FHC_CONFIG,config |0x11bb);
 else if (width == 1152)
        write_lego_fhc(fhc + L_FHC_CONFIG,config |0xbbb);
 else if (width == 1024)
        write_lego_fhc(fhc + L_FHC_CONFIG,config |0x1bb);
 else return(-1);
 

        /*write_lego_fbc(fbc + L_FBC_MISC      ,0x0012aa40); */
        write_lego_fbc(fbc + L_FBC_RASTEROFFX,         0);
        write_lego_fbc(fbc + L_FBC_RASTEROFFY,         0);
        write_lego_fbc(fbc + L_FBC_AUTOINCX  ,         0);
        write_lego_fbc(fbc + L_FBC_AUTOINCY  ,         0);
        write_lego_fbc(fbc + L_FBC_CLIPMINX  ,         0);
        write_lego_fbc(fbc + L_FBC_CLIPMINY  ,         0);
        write_lego_fbc(fbc + L_FBC_CLIPMAXX  ,      width);
        write_lego_fbc(fbc + L_FBC_CLIPMAXY  ,       height);
        write_lego_fbc(fbc + L_FBC_CLIPCHECK ,0x00000000);
        write_lego_fbc(fbc + L_FBC_FCOLOR    ,0x000000ff);
        write_lego_fbc(fbc + L_FBC_BCOLOR    ,0x00000000);
        write_lego_fbc(fbc + L_FBC_RASTEROP  ,0xa980cc00);
        write_lego_fbc(fbc + L_FBC_PLANEMASK ,0x000000ff);
        write_lego_fbc(fbc + L_FBC_PIXELMASK ,0xffffffff);
        write_lego_fbc(fbc + L_FBC_PATTALIGN ,0x00000000);
        write_lego_fbc(fbc + L_FBC_PATTERN0  ,0xffffffff);
        write_lego_fbc(fbc + L_FBC_PATTERN1  ,0xffffffff);
        write_lego_fbc(fbc + L_FBC_PATTERN2  ,0xffffffff);
        write_lego_fbc(fbc + L_FBC_PATTERN3  ,0xffffffff);
        write_lego_fbc(fbc + L_FBC_PATTERN4  ,0xffffffff);
        write_lego_fbc(fbc + L_FBC_PATTERN5  ,0xffffffff);
        write_lego_fbc(fbc + L_FBC_PATTERN6  ,0xffffffff);
        write_lego_fbc(fbc + L_FBC_PATTERN7  ,0xffffffff);
	TRACE_OUT
	return(0);
}

write_buff_0_1()

{
        long    tmp;

        busy();
        tmp = read_lego_fbc ( fbc + L_FBC_MISC );
        tmp &= ~0xf00;

        tmp |= 0x500;
        write_lego_fbc ( fbc + L_FBC_MISC, tmp );
}
write_buff_0()

{
        long    tmp;

        busy();
        tmp = read_lego_fbc ( fbc + L_FBC_MISC );
        tmp &= ~0xf00;

        tmp |= 0x600;
        write_lego_fbc ( fbc + L_FBC_MISC, tmp );
}

write_buff_1()

{
        long    tmp;

        busy();
        tmp = read_lego_fbc ( fbc + L_FBC_MISC );
        tmp &= ~0xf00;

        tmp |= 0x900;
        write_lego_fbc ( fbc + L_FBC_MISC, tmp );
}

read_buff_0()

{
        long    tmp;

        busy();
        tmp = read_lego_fbc ( fbc + L_FBC_MISC );
        tmp &= ~0x3000;
        tmp |= 0x1000;
        write_lego_fbc ( fbc + L_FBC_MISC, tmp );
}

read_buff_1()

{
        long    tmp;

        busy();
        tmp = read_lego_fbc ( fbc + L_FBC_MISC );
        tmp &= ~0x3000;
        tmp |= 0x2000;
        write_lego_fbc ( fbc + L_FBC_MISC, tmp );
}

display_buff_1()

{
        long    tmp;
        long    *hcmisc;
        long    *fhcconf;

        busy();
        tmp = read_lego_fhc ( fhc + L_FHC_CONFIG );
        tmp |= 0x200;
        write_lego_fhc ( fhc + L_FHC_CONFIG, tmp );
}

display_buff_0()

{

        long    tmp;

        busy();
        tmp = read_lego_fhc ( fhc + L_FHC_CONFIG );
        tmp &= ~0x200;
        write_lego_fhc ( fhc + L_FHC_CONFIG, tmp );
}

use_buffer_0()
{
	
	read_buff_0();
	write_buff_0();
	display_buff_0();
}
use_buffer_1()
{
	
	read_buff_1();
	write_buff_1();
	display_buff_1();
}
flip_buffer()

{
        long    tmp;

        busy();
	tmp = read_lego_fhc ( fhc+L_FHC_CONFIG);

        tmp = read_lego_fbc ( fbc + L_FBC_MISC );
        tmp |= 0x2000000;
        write_lego_fbc ( fbc + L_FBC_MISC, tmp );

        while ( read_lego_fbc ( fbc + L_FBC_MISC ) & 0x1000000 ) ;
}

sh()
{
 printf("\nRect1 - FBC: 0x%x", read_lego_fbc(fbc+L_FBC_MISC));
 printf("\nFHC: 0x%x", read_lego_fhc(fhc+L_FHC_CONFIG));
 printf("\nTHC: 0x%x", read_lego_thc(thc+L_THC_HCMISC));
}

extern int *map_lego_dfb();
test_fcopy()
{
        extern setup();
	unsigned long tmp; 
	int 	*dfb;
	Unsgn8 i,j;
 
        setup();
/*      Set DBN Mode */
        tmp = read_lego_thc ( thc + L_THC_HCMISC );
        tmp &= ~0x300000;
        tmp |= 0x200000;
        write_lego_thc ( thc + L_THC_HCMISC, tmp );
 
/*      Set Double Buffered Window */
        tmp = read_lego_fbc ( fbc + L_FBC_MISC );
        tmp &= ~0xc00000;
        tmp |= 0x400000;
        write_lego_fbc ( fbc + L_FBC_MISC, tmp );

        display_buff_0();
        write_buff_0_1();
        read_buff_0();

/*
        set_fcolor(255);
        set_bcolor(0);
*/
        set_bcolor(255);
        set_fcolor(0);
        write_buff_1();
        rectangle ( 0, 0, width, height ); 
        write_buff_0();
        rectangle ( 0, 0, width, height ); /* clear screen 
        set_fcolor(200);
        line (0, 0, width, height ); */

        write_buff_1();
        set_fcolor(30);
        triangle ( 100, 100, 150, height-100, 50, height-100 );
        rectangle ( 500, 20, width-100, height -250 );
        triangle ( 200, 600, width, height, 500, 900 );

        write_buff_0();
        set_fcolor(180);
        rectangle ( 0, 0, 400, 500 );
        rectangle ( width-200, height -120, width, height );

        read_buff_1();
        write_buff_0();

        write_lego_fbc ( fbc + L_FBC_RASTEROP, 0xa9806c60 );
        set_fcolor(255);
	dfb = map_lego_dfb();
/*
	for(i=0; i<(height-50); i++)
	for(j=0; j<(width-200); j++)
	if ( *(dfb+i+j) != *(dfb+0x200000+j+i))
	printf("x: %d , y: %d\n", j,i);
        blit(0,0,width-200,height-50, 0, 0, width-200, height-50);
        for (;;) {
                blitwait();
        }*/
}
