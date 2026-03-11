/*	dbuf.c	For doublebuffer testing of Quadro family Lego's.
*/
#ifndef lint
static  char sccsid[] = "@(#)test_font.c 1.9 92/04/22 Copyr 1990 Sun Micro";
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
#define L_FBC_R32W8L1 ( 0x20 / sizeof(int) )
#define L_FBC_R32W8L2 ( 0x24 / sizeof(int) )
#define L_FBC_R32W8L3 ( 0x28 / sizeof(int) )
#define L_FBC_R32W8L4 ( 0x2c / sizeof(int) )
#define L_FBC_R32W16L1 ( 0x30 / sizeof(int) )
#define L_FBC_R32W16L2 ( 0x34 / sizeof(int) )
#define L_FBC_R16W8L1 ( 0x38 / sizeof(int) ) /* Not to be tested on sparc */
#define L_FBC_R16W8L2 ( 0x3c / sizeof(int) ) /* Not to be tested on sparc */
#define L_FBC_R8W8L1 ( 0x40 / sizeof(int) )
#define L_FBC_R16W16L1 ( 0x44 / sizeof(int) )
#define L_FBC_R32W32L1 ( 0x4c / sizeof(int) )

/* In the TurboGX, or the 300K version of the Lego ASIC, the font
   drawing has been enhanced. Now possible are modes that are more
   efficient.
 
        We can use various modes:
                a. 32 bit data access, 8 bit stride, 1/8 bit draw, 1 row
                b. 32 bit data access, 8 bit stride, 1/8 bit draw, 2 rows
                  and so on.
        e.g if we were to draw a 6x10 charachter, we would do two access
        for AutoInc's everytime we draw a charachter. Now,we have Pitch,
        that is shown by - and font shown by ..:
 
                ......--......--
                ......--......--
                ......--......--
                ......--......--
                ......--......--
                ......--......--
                ......--......--
                ......--......--
                ......--......--
                ......--......--

        Pitch X =2, Pitch Y = 10. AutoIncX= 0, AutoIncY= 1 or -1 if we load
        upwards.

        Thus for the same we would have required 10+2 cycles, now we require
        4 in the beginning (2 Auto + 2 Pitch) and 2 writes every charachter
        ( 2 R32W8L4, and 1 R32W8L2).
*/

int font_8=0;
extern int *fbc, *thc, *tec, *dac, *fhc;
int     dblstateflag, save_st[29];

save_state()
{
        
        int i=0;
 
        func_name = "save_state";
        TRACE_IN
        if(fhc==NULL) fhc = map_lego_fhc() ;
        if(fbc==NULL) fbc = map_lego_fbc() ;
        if(dac==NULL) dac = map_lego_dac() ;
        if(thc==NULL) thc = map_lego_thc() ;
 
        save_st[i++]= read_lego_fhc(fhc+L_FHC_CONFIG);
        save_st[i++]= read_lego_fbc(fbc + L_FBC_RASTEROFFX);
        save_st[i++]= read_lego_fbc(fbc + L_FBC_RASTEROFFY);
        save_st[i++]= read_lego_fbc(fbc + L_FBC_AUTOINCX);
        save_st[i++]= read_lego_fbc(fbc + L_FBC_AUTOINCY);
        save_st[i++]= read_lego_fbc(fbc + L_FBC_CLIPMINX);
        save_st[i++]= read_lego_fbc(fbc + L_FBC_CLIPMINY);
        save_st[i++]= read_lego_fbc(fbc + L_FBC_CLIPMAXX);
        save_st[i++]= read_lego_fbc(fbc + L_FBC_CLIPMAXY);
        save_st[i++]= read_lego_fbc(fbc + L_FBC_CLIPCHECK);
 
        save_st[i++]= read_lego_fbc(fbc + L_FBC_FCOLOR);
        save_st[i++]= read_lego_fbc(fbc + L_FBC_BCOLOR);
        save_st[i++]= read_lego_fbc(fbc + L_FBC_RASTEROP);
        save_st[i++]= read_lego_fbc(fbc + L_FBC_PLANEMASK);
        save_st[i++]= read_lego_fbc(fbc + L_FBC_PIXELMASK);
        save_st[i++]= read_lego_fbc(fbc + L_FBC_PATTALIGN);
        save_st[i++]= read_lego_fbc(fbc + L_FBC_PATTERN0);
        save_st[i++]= read_lego_fbc(fbc + L_FBC_PATTERN1);
        save_st[i++]= read_lego_fbc(fbc + L_FBC_PATTERN2);
        save_st[i++]= read_lego_fbc(fbc + L_FBC_PATTERN3);
        save_st[i++]= read_lego_fbc(fbc + L_FBC_PATTERN4);
        save_st[i++]= read_lego_fbc(fbc + L_FBC_PATTERN5);
        save_st[i++]= read_lego_fbc(fbc + L_FBC_PATTERN6);
        save_st[i++]= read_lego_fbc(fbc + L_FBC_PATTERN7);
        save_st[i++]= read_lego_thc( thc + L_THC_HCMISC);
        save_st[i++]= read_lego_fbc( fbc + L_FBC_MISC) ;

	dblstateflag=TRUE;
        TRACE_OUT
        return(0);

}
restore_state()
{
        int i =0, tmp;
 
        func_name = "restore_state";
        TRACE_IN
 
        if (!dblstateflag) return(0);
        if(fhc==NULL) fhc = map_lego_fhc() ;
        if(fbc==NULL) fbc = map_lego_fbc() ;
        if(dac==NULL) dac = map_lego_dac() ;
        if(thc==NULL) thc = map_lego_thc() ;
 
	busy();
        write_lego_fhc(fhc+L_FHC_CONFIG, save_st[i++]);
        write_lego_fbc(fbc + L_FBC_RASTEROFFX, save_st[i++]);
        write_lego_fbc(fbc + L_FBC_RASTEROFFY, save_st[i++]);
        write_lego_fbc(fbc + L_FBC_AUTOINCX  , save_st[i++]);
        write_lego_fbc(fbc + L_FBC_AUTOINCY  , save_st[i++]);
        write_lego_fbc(fbc + L_FBC_CLIPMINX  , save_st[i++]);
        write_lego_fbc(fbc + L_FBC_CLIPMINY  , save_st[i++]);
        write_lego_fbc(fbc + L_FBC_CLIPMAXX  , save_st[i++]);
        write_lego_fbc(fbc + L_FBC_CLIPMAXY  , save_st[i++]);
        write_lego_fbc(fbc + L_FBC_CLIPCHECK , save_st[i++]);
        write_lego_fbc(fbc + L_FBC_FCOLOR    , save_st[i++]);
        write_lego_fbc(fbc + L_FBC_BCOLOR    , save_st[i++]);
        write_lego_fbc(fbc + L_FBC_RASTEROP  , save_st[i++]);
        write_lego_fbc(fbc + L_FBC_PLANEMASK , save_st[i++]);
        write_lego_fbc(fbc + L_FBC_PIXELMASK , save_st[i++]);
        write_lego_fbc(fbc + L_FBC_PATTALIGN , save_st[i++]);
        write_lego_fbc(fbc + L_FBC_PATTERN0  , save_st[i++]);
        write_lego_fbc(fbc + L_FBC_PATTERN1  , save_st[i++]);
        write_lego_fbc(fbc + L_FBC_PATTERN2  , save_st[i++]);
        write_lego_fbc(fbc + L_FBC_PATTERN3  , save_st[i++]);
        write_lego_fbc(fbc + L_FBC_PATTERN4  , save_st[i++]);
        write_lego_fbc(fbc + L_FBC_PATTERN5  , save_st[i++]);
        write_lego_fbc(fbc + L_FBC_PATTERN6  , save_st[i++]);
        write_lego_fbc(fbc + L_FBC_PATTERN7  , save_st[i++]);
        write_lego_thc(thc + L_THC_HCMISC, save_st[i++]);
        write_lego_fbc(fbc + L_FBC_MISC, save_st[i++]);
 
        TRACE_OUT
        return(0);
}

font_err_chk(autox, autoy, x, y, x1, data)
int autox, autoy, x,y,x1;
char data;
{
        unsigned int xpos, ypos;
        char * addr, *tmp;
	char *addr_ch;
        extern int width;
        int fnt,i,r;
	extern clear_screen(), save_state(), restore_state();
 return(0);
/*
        xpos= x +autox/4;
        ypos = y+ autoy-1;

        addr = (char *) map_lego_dfb();
	addr_ch = (char *) map_lego_dfb();
	data = 0xff;
        if(font_8==0) fnt=8; else fnt=1;
    for(i=0;i<fnt;i++)
        {
	tmp = addr+(char)xpos+(char)ypos*(char)width/4;
	r = tmp;
	r = r%4;
	switch(r)
	 {
		case 0: break;
		case 1: tmp = tmp+3; break;
		case 2: tmp = tmp+2; break;
		case 3: tmp = tmp+1; break;
 	}
        if (((char)*tmp&data)!=data) {
     errorprint(-2, "Error in Font drawing in Color%d mode. Exp(0x%x), Obs(0x%x).", fnt,(char)data, *tmp);}

	xpos+=4;
}
*/
}

test_font()
{


        extern setup();
        extern int *map_lego_fbc(), *map_lego_tec(), *map_lego_thc();
        extern int width, height;
        extern save_state(), restore_state();
        long tmp;
        int i, ht, k, temp ;
        unsigned long j;
        int autoincx, autoincy, xbeg, ybeg, xend;

        func_name ="test_font";
        TRACE_IN

        if(fbc==NULL) fbc = map_lego_fbc() ;
        if(thc==NULL) thc = map_lego_thc() ;
        if(dac==NULL) thc = map_lego_dac() ;

        busy();
        save_state();

 	while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
        write_lego_fbc(fbc + L_FBC_RASTEROFFX,         0);
        write_lego_fbc(fbc + L_FBC_RASTEROFFY,         0);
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


/*  Color1 testing */


	autoincx=31; autoincy=0;
        write_lego_fbc(fbc + L_FBC_AUTOINCY,      autoincy );
        write_lego_fbc(fbc + L_FBC_AUTOINCX,      autoincx );
for(ht=0; ht <height/40;ht++) {
   for(j=0;j<width/40-1;j++){
 	while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
        write_lego_fbc(fbc + L_FBC_X0  ,ht*5+10+j*40);
        write_lego_fbc(fbc + L_FBC_Y0  , ht*40+10);
        write_lego_fbc(fbc + L_FBC_X1  , ht*5+(j+1)*40);
        write_lego_fbc(fbc + L_FBC_FONT  ,0xFFFFFFFF);
        }
        for(i=11;i<31;i++){
 	while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
        write_lego_fbc(fbc + L_FBC_Y0  , i+ht*40);
   for(j=0;j<width/40-1;j++){
 	while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
        write_lego_fbc(fbc + L_FBC_X0  ,ht*5+10+j*40);
        write_lego_fbc(fbc + L_FBC_X1  , ht*5+(j+1)*40);
        write_lego_fbc(fbc + L_FBC_FONT  ,0x80000003);} }
   for(j=0;j<width/40-1;j++){
 	while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
        write_lego_fbc(fbc + L_FBC_X0  ,ht*5+10+j*40);
        write_lego_fbc(fbc + L_FBC_Y0  , 31+ht*40);
        write_lego_fbc(fbc + L_FBC_X1  , ht*5+(j+1)*40);
        write_lego_fbc(fbc + L_FBC_FONT  ,0xFFFFFFFF);
        }
 }

        autoincx =31; autoincy=4; xbeg=20; ybeg=20; xend = xbeg+31;
 	while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
           write_lego_fbc(fbc + L_FBC_AUTOINCY,      autoincy );
           write_lego_fbc(fbc + L_FBC_AUTOINCX,      autoincx );
           write_lego_fbc(fbc + L_FBC_X0  ,xbeg);
           write_lego_fbc(fbc + L_FBC_Y0  ,ybeg);
           write_lego_fbc(fbc + L_FBC_X1  ,xend);
 k=1;
 autoincx=0; autoincy=k;

        for(i=0;i<7;i++){
 	   while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
           write_lego_fbc(fbc + L_FBC_AUTOINCY,      autoincy );
           write_lego_fbc(fbc + L_FBC_AUTOINCX,      autoincx );
           write_lego_fbc(fbc + L_FBC_FONT  ,0xFFFFFFFF);
           font_err_chk(autoincx, autoincy, xbeg, ybeg, xend, 0xFFFFFFFF);
 	   while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
           autoincy= k = k*2;}

           autoincy=2; autoincx=k=32; ybeg=300; xbeg=20;
 	   while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
           write_lego_fbc(fbc + L_FBC_Y0  ,ybeg);
           write_lego_fbc(fbc + L_FBC_X1  ,xend+4);
          ybeg=ybeg-1;
        temp = 0;

        for(i=0;i<8;i++){
           while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
           write_lego_fbc(fbc + L_FBC_AUTOINCY,      autoincy );
           write_lego_fbc(fbc + L_FBC_AUTOINCX,      autoincx );
           write_lego_fbc(fbc + L_FBC_FONT  ,0xFFFFFFFF);
        if (i==5)
           font_err_chk(autoincx, autoincy, xbeg, ybeg, xend, 0x0000FFFF);
        else if (i>=6)
        font_err_chk(autoincx, autoincy, xbeg, ybeg, xend, 0x000000FF);
        else font_err_chk(autoincx, autoincy, xbeg, ybeg, xend, 0xFFFFFFFF);
           ybeg = ybeg+autoincy;
           xbeg = xbeg+k;
           k=k/2;
           autoincx = k;
           }
        sleep(1);
	set_fcolor(255);
        set_bcolor(0);
        rectangle ( 0, 0, width, height );  
        /*clear_screen();*/
        font_8=1;
/*  Color8 testing */
        autoincy=4; autoincx=4;
 	while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
        write_lego_fbc(fbc + L_FBC_AUTOINCY,      autoincy );
        write_lego_fbc(fbc + L_FBC_AUTOINCX,      autoincx );
        xbeg=0x20; ybeg=0x95; xend=0x23;
 	while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
        tmp = read_lego_fbc(fbc+L_FBC_MISC);
 	while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
        write_lego_fbc(fbc + L_FBC_MISC,   (tmp&0xfff0ffff)|0x20000);
        write_lego_fbc(fbc + L_FBC_X0  , xbeg);
        write_lego_fbc(fbc + L_FBC_Y0  , ybeg);
        write_lego_fbc(fbc + L_FBC_X1  , xend);
 	while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
        write_lego_fbc(fbc + L_FBC_FONT  ,0x55555555);
 while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;

        xbeg=0x20-0x4; ybeg=0x95-0x3; xend=0x23;
        font_err_chk(autoincx, autoincy, xbeg, ybeg, xend, 0x55555555); xbeg+=autoincx; ybeg+=autoincy;
 	while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
        write_lego_fbc(fbc + L_FBC_FONT  ,0x55555555);
 	while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
        font_err_chk(autoincx, autoincy, xbeg, ybeg, xend, 0x55555555); xbeg+=autoincx; ybeg+=autoincy;
        write_lego_fbc(fbc + L_FBC_FONT  ,0x55555555);
 	while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
        font_err_chk(autoincx, autoincy, xbeg, ybeg, xend, 0x55555555); xbeg+=autoincx; ybeg+=autoincy;
        write_lego_fbc(fbc + L_FBC_FONT  ,0x55555555);
 	while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
        font_err_chk(autoincx, autoincy, xbeg, ybeg, xend, 0x55555555); xbeg+=autoincx; ybeg+=autoincy;
        write_lego_fbc(fbc + L_FBC_FONT  ,0x55555555);
 	while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
        font_err_chk(autoincx, autoincy, xbeg, ybeg, xend, 0x55555555); xbeg+=autoincx; ybeg+=autoincy;
        write_lego_fbc(fbc + L_FBC_FONT  ,0x55555555);
 	while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
        font_err_chk(autoincx, autoincy, xbeg, ybeg, xend, 0x55555555); xbeg+=autoincx; ybeg+=autoincy;
        write_lego_fbc(fbc + L_FBC_FONT  ,0x55555555);
 	while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
        font_err_chk(autoincx, autoincy, xbeg, ybeg, xend, 0x55555555); xbeg+=autoincx; ybeg+=autoincy;
        write_lego_fbc(fbc + L_FBC_FONT  ,0x55555555);
 	while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
        font_err_chk(autoincx, autoincy, xbeg, ybeg, xend, 0x55555555); xbeg+=autoincx; ybeg+=autoincy;

        autoincy=2;
        ybeg=ybeg+2; /* To take care of error chk as autoincy=2
                                    instead of 4 */

 	while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
        write_lego_fbc(fbc + L_FBC_AUTOINCY,         autoincy);
        write_lego_fbc(fbc + L_FBC_FONT  ,0xaaaaaaaa);
 	while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
        font_err_chk(autoincx, autoincy, xbeg, ybeg, xend, 0xaaaaaaaa); xbeg+=autoincx; ybeg+=autoincy;
        write_lego_fbc(fbc + L_FBC_FONT  ,0xaaaaaaaa);
 	while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
        font_err_chk(autoincx, autoincy, xbeg, ybeg, xend, 0xaaaaaaaa); xbeg+=autoincx; ybeg+=autoincy;
        write_lego_fbc(fbc + L_FBC_FONT  ,0xaaaaaaaa);
 	while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
        font_err_chk(autoincx, autoincy, xbeg, ybeg, xend, 0xaaaaaaaa); xbeg+=autoincx; ybeg+=autoincy;
        write_lego_fbc(fbc + L_FBC_FONT  ,0xaaaaaaaa);
 	while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
        font_err_chk(autoincx, autoincy, xbeg, ybeg, xend, 0xaaaaaaaa); xbeg+=autoincx; ybeg+=autoincy;
        write_lego_fbc(fbc + L_FBC_FONT  ,0xaaaaaaaa);
 	while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
        font_err_chk(autoincx, autoincy, xbeg, ybeg, xend, 0xaaaaaaaa); xbeg+=autoincx; ybeg+=autoincy;
        write_lego_fbc(fbc + L_FBC_FONT  ,0xaaaaaaaa);
 	while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
        font_err_chk(autoincx, autoincy, xbeg, ybeg, xend, 0xaaaaaaaa); xbeg+=autoincx; ybeg+=autoincy;
        write_lego_fbc(fbc + L_FBC_FONT  ,0xaaaaaaaa);
 	while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
        font_err_chk(autoincx, autoincy, xbeg, ybeg, xend, 0xaaaaaaaa); xbeg+=autoincx; ybeg+=autoincy;
        write_lego_fbc(fbc + L_FBC_FONT  ,0xaaaaaaaa);
 	while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
        font_err_chk(autoincx, autoincy, xbeg, ybeg, xend, 0xaaaaaaaa); xbeg+=autoincx; ybeg+=autoincy;

	set_fcolor(255);
        set_bcolor(0);
        rectangle ( 0, 0, width, height );  

        write_lego_fbc(fbc + L_FBC_AUTOINCX,         3);
        write_lego_fbc(fbc + L_FBC_AUTOINCY,         0);
   for(ht=0; ht <height/40;ht++) {
    for(j=0;j<width/40-1;j++){
 	while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
        write_lego_fbc(fbc + L_FBC_X0  ,ht*5+10+j*40);
        write_lego_fbc(fbc + L_FBC_Y0  , ht*40+10);
        write_lego_fbc(fbc + L_FBC_X1  , ht*5+j*40+13);
   for(k=0;k<8;k++)
 	while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
        write_lego_fbc(fbc + L_FBC_FONT  ,0xFFFFFFFF);
        }
        for(i=11;i<31;i++){
        write_lego_fbc(fbc + L_FBC_Y0  , i+ht*40);
   for(j=0;j<width/40-1;j++){
 	while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
        write_lego_fbc(fbc + L_FBC_X0  ,ht*5+10+j*40);
        write_lego_fbc(fbc + L_FBC_X1  , ht*5+13+j*40);
        write_lego_fbc(fbc + L_FBC_FONT  ,0xFF000000);
   for(k=0;k<6;k++)
 	while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
        write_lego_fbc(fbc + L_FBC_FONT  ,0x00000000);
 	while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
        write_lego_fbc(fbc + L_FBC_FONT  ,0x000000FF);} }
   for(j=0;j<width/40-1;j++){
 	while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
        write_lego_fbc(fbc + L_FBC_X0  ,ht*5+10+j*40);
        write_lego_fbc(fbc + L_FBC_Y0  , 31+ht*40);
        write_lego_fbc(fbc + L_FBC_X1  , ht*5+13+j*40);
   for(k=0;k<8;k++)
 	while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
        write_lego_fbc(fbc + L_FBC_FONT  ,0xFFFFFFFF);
 	while(read_lego_fbc(fbc+L_FBC_STATUS)&L_FBC_BUSY) ;
        }
 }

/*      Following code is used when 300K version of chip is used. This is
        basically used for Direct X acceleration.
*/

        tmp = read_lego_fbc(fbc+L_FBC_MISC);
        write_lego_fbc(fbc + L_FBC_MISC, tmp|0xf0000000);
        if (!(tmp&0xf0000000)) goto end;

        write_lego_fbc(fbc + L_FBC_AUTOINCX,         0x40000);
        write_lego_fbc(fbc + L_FBC_AUTOINCY,         0xa0001);

        /* Draw a 6x9 charachter - First a C and then an O*/
        write_lego_fbc(fbc + L_FBC_R32W8L4, 0xff818080);
        write_lego_fbc(fbc + L_FBC_R32W8L4, 0x80808081);
        write_lego_fbc(fbc + L_FBC_R32W8L2, 0xff000000);

        write_lego_fbc(fbc + L_FBC_R32W8L4, 0xff818181);
        write_lego_fbc(fbc + L_FBC_R32W8L4, 0x81818181);
        write_lego_fbc(fbc + L_FBC_R32W8L4, 0xff000000);

        /* Draw a 6x10 charachter - First a C and then an O*/

        write_lego_fbc(fbc + L_FBC_R32W8L4, 0xff818080);
        write_lego_fbc(fbc + L_FBC_R32W8L4, 0x80808080);
        write_lego_fbc(fbc + L_FBC_R32W8L2, 0x81ff0000);

        write_lego_fbc(fbc + L_FBC_R32W8L4, 0xff818181);
        write_lego_fbc(fbc + L_FBC_R32W8L4, 0x81818181);
        write_lego_fbc(fbc + L_FBC_R32W8L4, 0x81ff0000);

        /* Draw a 6x11 charachter - First a C and then an O*/

        write_lego_fbc(fbc + L_FBC_R32W8L4, 0xff818080);
        write_lego_fbc(fbc + L_FBC_R32W8L4, 0x80808080);
        write_lego_fbc(fbc + L_FBC_R32W8L2, 0x8081ff00);

        write_lego_fbc(fbc + L_FBC_R32W8L4, 0xff818181);
        write_lego_fbc(fbc + L_FBC_R32W8L4, 0x81818181);
        write_lego_fbc(fbc + L_FBC_R32W8L4, 0x8181ff00);

        /* Draw a 9x9 charachter - First a C and then an O*/

        write_lego_fbc(fbc + L_FBC_R32W16L2, 0xffff8000);
        write_lego_fbc(fbc + L_FBC_R32W16L2, 0x80008000);
        write_lego_fbc(fbc + L_FBC_R32W16L2, 0x80008000);
        write_lego_fbc(fbc + L_FBC_R32W16L2, 0x80008000);
        write_lego_fbc(fbc + L_FBC_R32W16L2, 0xffff0000);

        write_lego_fbc(fbc + L_FBC_R32W16L2, 0xffff8001);
        write_lego_fbc(fbc + L_FBC_R32W16L2, 0x80018001);
        write_lego_fbc(fbc + L_FBC_R32W16L2, 0x80018001);
        write_lego_fbc(fbc + L_FBC_R32W16L2, 0x80018001);
        write_lego_fbc(fbc + L_FBC_R32W16L2, 0xffff0000);

        /* Draw a 9x10 charachter - First a C and then an O*/

        write_lego_fbc(fbc + L_FBC_R32W16L2, 0xffff8000);
        write_lego_fbc(fbc + L_FBC_R32W16L2, 0x80008000);
        write_lego_fbc(fbc + L_FBC_R32W16L2, 0x80008000);
        write_lego_fbc(fbc + L_FBC_R32W16L2, 0x80008000);
        write_lego_fbc(fbc + L_FBC_R32W16L2, 0x8000ffff);

        write_lego_fbc(fbc + L_FBC_R32W16L2, 0xffff8001);
        write_lego_fbc(fbc + L_FBC_R32W16L2, 0x80018001);
        write_lego_fbc(fbc + L_FBC_R32W16L2, 0x80018001);
        write_lego_fbc(fbc + L_FBC_R32W16L2, 0x80018001);
        write_lego_fbc(fbc + L_FBC_R32W16L2, 0x8001ffff);

        /* Draw 32x32 charachter - First a C and then an O*/

        write_lego_fbc(fbc + L_FBC_R32W32L1, 0xffffffff);
    for(i=0;i<8;i++)
        write_lego_fbc(fbc + L_FBC_R32W32L1, 0x80000000);
        write_lego_fbc(fbc + L_FBC_R32W32L1, 0xffffffff);
        write_lego_fbc(fbc + L_FBC_R32W32L1, 0xffffffff);
    for(i=0;i<8;i++)
        write_lego_fbc(fbc + L_FBC_R32W32L1, 0x80000001);
        write_lego_fbc(fbc + L_FBC_R32W32L1, 0xffffffff);

        write_lego_fbc(fbc + L_FBC_MISC, tmp);
end:
	restore_state();
        TRACE_OUT
}
