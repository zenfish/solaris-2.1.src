/* lpvi.c 3/10/90 Copyright Sun Micro */

/*
 * ---------------------------------------------------------------------------
 * |                        Filename     : lpvi.c                            |
 * |                        Originator   : Massoud Hammadi                   |
 * |                        Date         : March 10, 90                      |
 * ---------------------------------------------------------------------------
 */
                                                        
#ifndef lint
static  char sccsid[] = "@(#)lpvi.c 1.9 8/25/92 Copyright 1986 Sun Microsystems,Inc.";
#endif

#include <stdio.h>
#include <ctype.h>
#include <sys/errno.h>
#include <sys/types.h>
#include <sys/ioctl.h>
#include <sys/file.h>
#include <sys/wait.h>
#include <sys/param.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/fcntl.h>
#include <sys/ioccom.h>
#include <sys/filio.h>
#include <sys/mman.h>
#ifdef SVR4
#include <sys/signal.h>
#include <sys/stat.h>
#else
#include <signal.h>
#endif SVR4

#include "zebra.h"
#include "zebra_msg.h"
#include "sdrtns.h"
#include "../../../lib/include/libonline.h"        /* online library include */
#include "lpviio.h"
/*
#include <unbdev/lpvixeng.h>
*/
#ifdef SVR4
#include "/usr/openwin/share/include/pixrect/pixrect.h"
#include "/usr/openwin/share/include/pixrect/pr_io.h"
#include "/usr/openwin/share/include/pixrect/memvar.h"
#include "/usr/openwin/share/include/pixrect/rasterfile.h"
#else  
#include <pixrect/pixrect.h>
#include <pixrect/pr_io.h>
#include <pixrect/memvar.h>
#include <rasterfile.h>
#endif SVR4

 
#define MODE         (0666|IPC_CREAT)
#define OMODE1       (O_WRONLY)                      /* write only mode */
#define OMODE2       (O_RDWR)                        /* read and write mode */
#define TOTAL_PASS   20                              /* number of test loops */
#define X_MARGIN_BYTES_300  1500                     /* left margin default */
#define Y_MARGIN_SCANS_300  1500                     /* top margin default */
#define X_MARGIN_BYTES_400  2000                     /* left margin default */
#define Y_MARGIN_SCANS_400  2000                     /* top margin default */
#define DEF_IMG_BYTES_SCAN      307         /* letter */
#define DEF_IMG_SCANS_PAGE      3264        /* letter */
#define DEF_RESLN       300

static char dev_name[12];
static char img_name[20];
static char open_bpp[12];           /* string containig arg to open bpp dev */
long      strtol();
u_char    *vdbuff[3];                        /* pointers to bitmap patters */
u_long    tmar, lmar, res, do_sleep;         /* top and left margines */
int       lpvflg, wflg,  devflg, imgflg, fastflg, medflg, extflg;
int       errsave = 0;
int       start_flg = FALSE; 
FILE      *imgfd;
#ifdef SVR4
int       rfd;                     /* file descriptor for rasterfile */
#endif SVR4
int       fdv;                      /* file descriptor for SBus slot */
int       pidlpv[3], pidv;
extern int errno;

struct page{                             /* paper size structure for 300 res */
       char *p_size;
       u_long x_scan;
       u_long y_scan;
       }p300[] = {
           "B4", 2944, 4208,
           "A4", 2393, 3416,
           "B5", 2056, 2944,
           "LET", 2464, 3208,
           "LEG13", 2464, 3808,
           "LEG14", 2464, 4112
           };

struct page p400[] = {                  /* paper size structure for 400 res */
           "B4", 3928, 5608,
           "A4", 3184, 4552,
           "B5", 2744, 3928,
           "LET", 3280, 4280,
           "LEG13", 3280, 5080,
           "LEG14", 3280, 5480
           };

struct interface{
       char *device;
       }testing[] = {
           "lpvi0",
           "lpvi1",
           "lpvi2",
           "lpvi3",
           "bpp0",
           "bpp1",
           "bpp2",
           "bpp3",
           "bpp4"
           };

extern void printer_display1(), printer_display2(), printer_display3();
struct funcptr{
      void (*func)();
      }disfunc[] = {
         printer_display1,
         printer_display2,
         printer_display3
         };                     

struct lpvi_page pg_dim;                   /* lpvi page dimension structure */
struct lpvi_inq lp_inf;                           /* lpvi inquery structure */
struct lpvi_err lp_errs;                          /* lpvi error structure */
u_long image_height, image_width;    /* width and height of the bitmap image */
int starttest = 0;                                 /* flag to start the test */
static int flag1, flag2;
/*void startfunct()*/      /* function to start the test using SIGUSR1 signal */
/*
{
        starttest = 1;
        signal(SIGUSR1, SIG_IGN);
        signal(SIGUSR2, SIG_IGN);
}
*/
void startmemfunct()      /* function to start the test using SIGUSR2 signal */
{
        start_flg = TRUE;
        signal(SIGUSR2, SIG_IGN);
}

void exit_proc() {
         send_message(0, VERBOSE, "Process %d is being terminated\n",
                                                            getpid());
         signal(SIGINT, SIG_IGN); 
         exit(0); 
}

extern int      process_zebra_args();
extern int      routine_usage();

main(argc, argv)
int  argc;
char *argv[];
{
     int i = 0;
     versionid = "1.2";                         /* SCCS version id */
     

     lpvflg = wflg = fastflg = medflg= extflg = FALSE;
     devflg = imgflg = start_flg = FALSE;
     tmar = lmar = res = fdv = 0;
     device_name = dev_name;
     strcpy(test_name, "zebra"); 
     test_init(argc, argv, process_zebra_args, routine_usage, test_usage_msg);

     send_message(0, VERBOSE, start_test_msg, test_name, device_name); 
     dev_test();
     send_message(0, VERBOSE, end_test_msg, test_name, device_name);
     clean_up();
     test_end();                                      /* sundiag normal exit */
}




process_zebra_args(argv, arrcount)
char *argv[];
int arrcount;
{
     int   i;
     

     if (strncmp(argv[arrcount], "D=", 2) == 0){
      for (i = 0; i < 6; ++i) {
       if (strcmp(testing[i].device, &argv[arrcount][7]) == 0){
         devflg = TRUE;
         strcpy(dev_name, &argv[arrcount][2]);    
       }
      }
      if (!devflg)    return(FALSE);
     }
     else if (strcmp(argv[arrcount], "W") == 0){
              wflg = TRUE; 
     }
     else if (strncmp(argv[arrcount], "I=", 2) == 0){
         if (strcmp(&argv[arrcount][2], "default") == 0){
           imgflg = TRUE; 
         }
         else strcpy(img_name, &argv[arrcount][2]);
     }
     else if (strncmp(argv[arrcount], "M=", 2) == 0){
         if (strcmp(&argv[arrcount][2], "fast") == 0){
           fastflg = TRUE;
           do_sleep = 0;                            /* sleep for 0 second */
         }
         if (strcmp(&argv[arrcount][2], "medium") == 0){
           medflg = TRUE;
           do_sleep = (12 * 60);                     /* sleep for 6 minutes */  
         }
         if (strcmp(&argv[arrcount][2], "extended") == 0){
           extflg = TRUE;
           do_sleep = (30 * 60);                     /* sleep for 30 minutes */
         } 
     }
     else if (strncmp(argv[arrcount], "R=", 2) == 0){
         res = atoi(&argv[arrcount][2]);
     }else return(FALSE);

     return(TRUE);
}





routine_usage()
{
     (void) send_message(0, CONSOLE, routine_msg);
} 


routine_comm()
{
     (void) send_message(0, CONSOLE, test_usage_msg);
}



dev_test()
{
#ifdef SVR4
        int             status;
        caddr_t         base0, base;
        struct rasterfile      *rf;
        struct stat         stat_buf;
#else
     union wait        status;
#endif SVR4

     Pixrect           *pr;
     struct rasterfile rh;
     colormap_t        colormap;
     u_char            pg_size, buff[64], mem_cl[256];
     u_long            x, y, W, H, vsize, bsize, BYTEW[3], BYTEWP, BYTERP;
     u_long            Printer_X, temp, temp2, pe;
#ifndef SVR4
     char              *shmat(), *ccnt, lbuff0[2], lbuff1[2],lbuff2[2];
#endif SVR4
     int               i, j, k, retioct, result, mask, n;

     char    open_argument[15];      /* string containing arg to open() */
     char    *open_arg;              /* pointer to string above */
     int     size;                   /* size of mapped mem in bytes */
     int     rone = 0xFF;            /* expected values in memory */
     int     rzero = 0x00;
     int     bit_shift;

     func_name = "dev_test";
     TRACE_IN
     bsize = 80*12;

     if (wflg && (res != 0) && (fastflg || medflg || extflg)) {
       /* open the video laser printer interface */
       if((fdv = open(dev_name, OMODE2)) == -1) {
         errsave = errno;
         get_errslpv(fdv);
         send_message(OPEN_ERROR, ERROR, open_err_msg, dev_name);
       }
       send_message(0, VERBOSE, "opened %s fdv = %d\n", dev_name, fdv);

       /* get lpv paper size */
       if((retioct = ioctl(fdv, LPVIIOC_INQ, &lp_inf)) == -1) {
         errsave = errno;
         get_errslpv(fdv);
         send_message(IOCTL_ERROR, ERROR, ioctl_err_msg, dev_name);
       } 
       else{
         pg_size = lp_inf.papersize;
         switch(pg_size){
             case 0x00: errsave = errno;
                        send_message(NOTRAY, ERROR, paper_err_msg,
                                     device_name, errmsg(errsave));
                    break;
              case 0x01:
                    get_pg_size("B4");
                    break;
              case 0x02:
                    get_pg_size("A4");
                    break;
              case 0x03:
                    get_pg_size("LET");
                    break;
              case 0x05:
                    get_pg_size("B5");
                    break;
              case 0x06:
                    get_pg_size("LEG14");
                    break;
              case 0x07: 
                    get_pg_size("LEG13");
                    break;
         } /* switch */
       }/* else */
       
/*
       switch(pidv = fork()){
              case -1: errsave = errno;
                       send_message(0, ERROR, "%s: main:fork %s",
                                    device_name, errmsg(errsave));
                       break;
 
              case 0:  signal(SIGUSR2, startmemfunct);
                       signal(SIGINT, exit_proc);
                       send_message(0, VERBOSE,"%s:start DMA memory test\n",
                                              device_name);
                       while (start_flg == FALSE) {
                          if(ioctl(fdv, BPPIOC_GETPARMS, &bpp_trans) == -1) {
                              errsave = errno;  
                              send_message(0, ERROR, ioctl_err_msg,
                                           open_bpp, errmsg(errsave));
                              exit(errsave);
                          }
                          bpp_trans.read_handshake = BPP_SET_MEM;
 
*/
                          /* write ones to memory */
/*
                          if(ioctl(fdp, BPPIOC_SETPARMS, &bpp_trans) == -1) {
                              errsave = errno;
                              send_message(0, ERROR, ioctl_err_msg,
                                           open_bpp, errmsg(errsave));
                              exit(errsave);
                          }
                          if (read(fdp,mem_cl,256) != 256)
                             errsave = errno;
                          k = 0;
                          while ((mem_cl[k] == rone) && (k < 256))
                            ++k;
                          if (k < 256) {
                             send_message(0, ERROR, check_err_msg,
                                          rone, mem_cl[k], open_bpp);
                             exit(errsave);
                          }
                          bpp_trans.read_handshake = BPP_CLEAR_MEM;
 
*/
                          /* write zeroes to memory */
/*
                          if(ioctl(fdp, BPPIOC_SETPARMS, &bpp_trans) == -1) {
                              errsave = errno;
                              send_message(0, ERROR, ioctl_err_msg,
                                           open_bpp, errmsg(errsave));
                              exit(errsave);
                          }
                          if (read(fdp,mem_cl,256) != 256)
                            errsave = errno;
                          k = 0;
                          while (mem_cl[k] == rzero && k < 256)
                            ++k;
                          if (k < 256) {
                             send_message(0, ERROR, check_err_msg,
                                          rzero, mem_cl[k], open_bpp);
                             exit(errsave);
                          }
*/
                          /* give up resources to other lpvi devices */
/*
                          sleep(30);
                       }
                       send_message(0, VERBOSE,"%s:Finished DMA memory test\n",
                                                                device_name);
                       exit(0);
       }
*/
       if (imgflg) {
          /* set page dimentions in lpv driver structure */
          tmar = (res == 400) ? Y_MARGIN_SCANS_400 :Y_MARGIN_SCANS_300;
          lmar = (res == 400) ? X_MARGIN_BYTES_400 :X_MARGIN_BYTES_300;
          /* set height of page in pixels */
          pg_dim.page_length = (image_height - tmar);
          /* set width of page in pixels */
          pg_dim.page_width = (image_width - lmar);
          /* set width of image in bytes */
          pg_dim.bitmap_width = ((image_width - lmar)+7)/8;
          /* set top margin */
          pg_dim.top_margin = tmar;
          /* set left margin */
          pg_dim.left_margin = lmar;
          /* set resolution */
          pg_dim.resolution = res;
          
          if((retioct = ioctl(fdv, LPVIIOC_SETPAGE, &pg_dim)) == -1) {
            errsave = errno;
            get_errslpv(fdv);
            send_message(IOCTL_ERROR, ERROR, ioctl_err_msg, dev_name);
          }

          /* size of the image in byte */
          Printer_X = ((image_width - lmar)+7)/8;
          vsize = (((image_width - lmar)+7)/8) * (image_height - tmar);

          W = (image_width - lmar);
          H = (image_height - tmar);

          for (i = 1; i < 3; i++) {
            switch(pidlpv[i] = fork()){
              case -1: errsave = errno;
                       send_message(0, ERROR, "%s: main:fork %s", device_name,
                                    errmsg(errsave));
/*
                       kill(pidv, SIGUSR2);
*/
                       break;
              case 0: /* signal(SIGUSR1, startfunct); */
                      /* call exit routine to terminate the process */
                      signal(SIGINT, exit_proc);
/*
                      while (!starttest)
                         sleep(1);
                      kill(pidv, SIGUSR2);    
*/
                      /* allocate memory to bitmap buffers */
                      vdbuff[i] = (u_char *) malloc(vsize);
                      sleep(2);   /* give chance to malloc to set up memory */
                      if (vdbuff[i] != NULL) {
                         /* initialize bitmap buffers */
                         send_message(0, VERBOSE, "\n%s: Initializing.\n",
                                                              device_name);
                         for (k=0; k < vsize; k++) 
                            *(vdbuff[i]+k) = 0;

                         /* set the bitmap patterns */
                         disfunc[i].func(Printer_X, vsize); 

                         sleep(2);  /* wait until DMA process is terminated */
                         if ((BYTEW[i] = write(fdv,vdbuff[i],vsize)) !=  vsize){
                            if (i == 1)
                               errsave = errno;
                            send_message(0, VERBOSE, "%s: bytes written %d \n",
                                                           dev_name, BYTEW[i]);
                            if(BYTEW[i] == -1 || BYTEW[i] < vsize) {
                                free(vdbuff[i]);
                                get_errslpv(fdv);
                                exit(errsave);
                            } 
                         } 
                         else {
                            free(vdbuff[i]);
                            /* sleep depending on selected mode */ 
                            if (!errsave) 
                                sleep(do_sleep); 
                         }
                      }
                      else 
                        send_message(0, WARNING, "%s: Malloc couldn't allocate memory", device_name);
                      exit(0);
            }/* switch() */
          }

          signal(SIGUSR2, SIG_IGN);
/*
          signal(SIGUSR1, SIG_IGN);
          kill(pidlpv[1], SIGUSR1);
          kill(pidlpv[2], SIGUSR1);
*/
       }else {
/*
          kill(pidv, SIGUSR2);	
*/
          /* select rasterfile to which comply with resolution */
	  if (strcmp(img_name, "57fonts") == 0) {
	     if (res == 300)
	        strcpy(img_name, "57fonts.300");
	     else
                strcpy(img_name, "57fonts.400"); 
          }
          /* read rasterfile header */
          if ((imgfd = fopen(img_name, "r")) == NULL)
             send_message(OPEN_ERROR, ERROR, open_err_msg, img_name);
          if (result = pr_load_header(imgfd, &rh)) 
             send_message(GEN_ERROR, ERROR,
                          "zrf: error reading rf header  %x for %s\n",
                           result, device_name);

          /* read colormap and image */
          if (result = pr_load_colormap(imgfd, &rh, &colormap) ||
                  !(pr = pr_load_image(imgfd, &rh, &colormap))) 
             send_message(GEN_ERROR, ERROR,
                          "load: error loading image file  %x for %s\n",
                           result, device_name);

          /* initialize page dimentions for lpv driver structure */
          send_message(0, VERBOSE, "%s: Reading Raster file header\n",
                                                        dev_name); 
          pg_dim.top_margin = 1;
          pg_dim.left_margin = 0;
          tmar = 1;
          lmar = 0;

          /* set page dim from rasterfile header */
	  if ((rh.ras_width > image_width) && (rh.ras_height > image_height))
             send_message(-IOCTL_ERROR, ERROR,"%s: %s raster file too big\n",
                                       device_name, img_name);
          pg_dim.page_length = (rh.ras_height - tmar);   
          pg_dim.page_width = (rh.ras_width -lmar); 
          pg_dim.bitmap_width = ((rh.ras_width - lmar) + 7)/8;

          pg_dim.resolution = res;

          send_message(0, VERBOSE, "%s: top marginw = %d Left Margin = %d\n",
                              dev_name, pg_dim.top_margin, pg_dim.left_margin);

          /* set dimensions for printed page in driver */
          if ((result = ioctl(fdv, LPVIIOC_SETPAGE, &pg_dim)) == -1) {
             errsave = errno;
             get_errslpv(fdv);
             send_message(IOCTL_ERROR, ERROR,ioctl_err_msg,
                           device_name, img_name);
          }
   
          n = pg_dim.bitmap_width*pg_dim.page_length;
          send_message(0, VERBOSE, "%s: image_size = %d img_name = %s\n",
                                    dev_name, n, img_name); 

retry:    if ((result = write(fdv,
             ((struct mpr_data *)pr->pr_data)->md_image, n)) != n) {
                errsave = errno;
                get_errslpv(fdv);
                if (errsave == 0)
                   goto retry;
                else
                   send_message(WRITE_ERROR, ERROR, "EXITING:error=%d %s\n",
                                                  errsave, errmsg(errsave)); 
          }
          /* sleep depending on selected mode */   
          if (!errsave)    
             sleep(do_sleep);
        } 
    }
    while(wait(&status) != -1)
    ;
#ifdef SVR4
     send_message(0, VERBOSE, "status = %d\n", status);
     if ((status > 0) && (status <= 90) )
       send_message(WRITE_ERROR, ERROR, "EXITING:error=%d %s\n",
                    status, errmsg(status));
#else
    send_message(0, VERBOSE, "status = %d\n", status.w_retcode);
    if ((status.w_retcode > 0) && (status.w_retcode <= 90))
       send_message(WRITE_ERROR, ERROR, "EXITING:error=%d %s\n",
                    status.w_retcode, errmsg(status.w_retcode));
#endif SVR4
    TRACE_OUT
}





/*---------------------------------------------------------------------------*/
                   /* function to get lpv page size */
/*---------------------------------------------------------------------------*/
get_pg_size(psize)
char *psize;
{
   struct page *keypage;
   int done;
   
   func_name = "get_pg_size";
   TRACE_IN 
   done = FALSE; 
   if (res == 300)
     keypage = &p300[0];
   else
     keypage = &p400[0];
   while(!done)
   {
     if (strcmp(keypage->p_size, psize) == 0)
     {
       image_width = keypage->x_scan;   
       image_height = keypage->y_scan;
       done = TRUE;
     }
     else
       ++keypage;
   }
   TRACE_OUT
}




/*---------------------------------------------------------------------------*/
/*function to report lpv and bpp detailed info on the current error condition*/
/*---------------------------------------------------------------------------*/
get_errslpv(fdvp)
int fdvp;
{
    int retioct;

    func_name = "get_errslpv";
    TRACE_IN
    if (errsave == EIO) { 
       if((retioct = ioctl(fdvp, LPVIIOC_INQ, &lp_inf)) != -1)
       {
          send_message(0, FATAL, "%s:\n\n\
          \t-> Paper size: %x, Counters: %d, Print Engine: %s\n",
                       device_name, lp_inf.papersize,
                       lp_inf.counters, lp_inf.engine);
       }
       /* output laser printer error code and error messages */ 
       if((retioct = ioctl(fdvp, LPVIIOC_GETERR, &lp_errs)) != -1)
       { 
          switch (lp_errs.err_code) {
              case 0x01:
                     send_message(0, FATAL, "%s:\n\n\
                     \t-> Error Code: %x, Error in Main Motor\n",
                                   device_name, lp_errs.err_code);
                     break;
              case 0x02: 
                     send_message(0, FATAL, "%s:\n\n\
                     \t-> Error Code: %x, ROS out of order\n",
                                device_name, lp_errs.err_code);  
                     break;
              case 0x03:
                     send_message(0, FATAL, "%s:\n\n\
                     \t-> Error Code: %x, FUSER out of order\n",
                                  device_name, lp_errs.err_code);   
                     break;
              case 0x04:
                     send_message(0, FATAL, "%s:\n\n\
                     \t-> Error Code: %x, XERO fail happened\n",
                                  device_name, lp_errs.err_code);   
                     break;
              case 0x05: 
                     send_message(0, FATAL, "%s:\n\n\
                     \t-> Error Code: %x, Interlock open\n",
                                  device_name, lp_errs.err_code);  
                     break; 
              case 0x06:  
                     send_message(0, FATAL, "%s:\n\n\
                     \t-> Error Code: %x, No Tray Installed\n",
                                  device_name, lp_errs.err_code);   
                     break; 
              case 0x07: 
                     send_message(0, FATAL, "%s:\n\n\
                     \t-> Error Code: %x, No paper exists in selected tray\n",
                                  device_name, lp_errs.err_code);   
                     break;
              case 0x08:
                     send_message(0, FATAL, "%s:\n\n\
                     \t-> Error Code: %x, Exit JAM\n",
                                  device_name, lp_errs.err_code);   
                     break;
              case 0x09: 
                     send_message(0, FATAL, "%s:\n\n\
                     \t-> Error Code: %x, Misfeed JAM\n",
                                  device_name, lp_errs.err_code);  
                     break; 
              case 0x0a:  
                     send_message(0, WARNING, "%s:\n\n\
                    \t-> Error Code: %x, Drum cartridge is nearly exhausted\n",
                                  device_name, lp_errs.err_code);   
                     break; 
              case 0x0b: 
                     send_message(0, WARNING, "%s:\n\n\
                     \t-> Error Code: %x, Deve module is nearly exhausted\n",
                                  device_name, lp_errs.err_code);   
                     break;
              case 0x0c:
                     send_message(0, FATAL, "%s:\n\n\
                     \t-> Error Code: %x, No Drum cartridge\n",
                                  device_name, lp_errs.err_code);   
                     break;
              case 0x0d: 
                     send_message(0, FATAL, "%s:\n\n\
                     \t-> Error Code: %x, No Deve cartridge\n",
                                  device_name, lp_errs.err_code);   
                     break;  
              case 0x0e:   
                     send_message(0, FATAL, "%s:\n\n\
                     \t-> Error Code: %x, Drum cartridge exhausted\n",
                                  device_name, lp_errs.err_code);    
                     break;  
              case 0x0f:   
                     send_message(0, FATAL, "%s:\n\n\
                     \t-> Error Code: %x, Deve cartridge exhausted\n",
                                  device_name, lp_errs.err_code);    
                     break; 
              case 0x10:  
                     send_message(0, WARNING, "%s:\n\n\
                     \t-> Error Code: %x, Printer is warmming-up\n",
                                  device_name, lp_errs.err_code);
                     break;
              case 0x11:   
                     send_message(0, FATAL, "%s:\n\n\
                     \t-> Error Code: %x, Timeout: no response from printer\n",
                                  device_name, lp_errs.err_code);
                     break;
          }
          switch (lp_errs.err_code) {
             case 0x10:
/*
                  while (ioctl(fdvp, LPVIIOC_TESTIO) == EIO)
                     get_errslpv(fdvp);
*/
                  send_message(0, WARNING, "%s: Wait for printer ready signal, and restart the test\n", dev_name);
                  break; 
             case 0x01: case 0x04: case 0x05: case 0x06: case 0x07: case 0x08:
             case 0x0c: case 0x0d: case 0x0e: case 0x0f: case 0x011:
                  send_message(0, FATAL, "%s: EIO Error\n", dev_name);
                  break;
          }
       }
    } 
    else 
        send_message(0, ERROR, "%s %d\n", errmsg(errsave), errsave);  

    TRACE_OUT
}



/*---------------------------------------------------------------------------*/
                   /* function to print Horizontal Lines */
/*---------------------------------------------------------------------------*/
void
printer_display1 (Xbyte, msize)
u_long  Xbyte, msize;
{
     register        i, j, k;
     u_char          *memory, *fbaddr, pattern;

     func_name = "printer_display1";
     TRACE_IN
     fbaddr = vdbuff[0];
     pattern = 0xFF;
     memory = fbaddr;
 
     for (i = 0; i < (msize - (40*Xbyte)); i += (20*Xbyte)) {
         for (k = 0; k < Xbyte; k++) {
           *(memory + k) = pattern;
         }
         memory += Xbyte;
         if (i < (msize - (40*Xbyte)))
          memory += (20*Xbyte);
     }
     TRACE_OUT
}




/*---------------------------------------------------------------------------*/
                  /* function to print Vertical Lines */
/*---------------------------------------------------------------------------*/
void
printer_display2 (Xbyte, msize)
u_long  Xbyte, msize;
{
     register        i, j, k;
     int             dx; 
     u_char          *memory, *fbaddr, pattern;
 
 
     func_name = "printer_display2";
     TRACE_IN
     
     dx = (res == 400) ? 53 :41;
     fbaddr = vdbuff[1];
     pattern = 0x80;
     memory = fbaddr;
 
    for (i = 0; i < (msize - Xbyte); i += Xbyte) {
      for (j = 0; j < dx; j++) {
          *(memory + (3*j)) = pattern;
      }
      if (i < (msize - 2*Xbyte))
         memory += Xbyte;
    }
    TRACE_OUT
}




/*---------------------------------------------------------------------------*/
                  /* function to print Grid pattern */
/*---------------------------------------------------------------------------*/
void
printer_display3 (Xbyte, msize)
u_long  Xbyte, msize;
{
    register        i, j, k, l;
    int             Printer_X, dx, offset;
    u_char          *memory, *fbaddr, pattern;
 
 
    func_name = "printer_display3";
    TRACE_IN
    dx = (res == 400) ? 4 : 3;
 
    fbaddr = vdbuff[2];
    pattern = 0x80;
    memory = fbaddr;
    i = offset = 0;
    while (memory < (fbaddr + msize - (120*Xbyte))) {
      if (!((memory-fbaddr)%120)) {
        for (l = 0; l < 120; l++) {
          for (j = 0; j < dx; j++) {
            for (k = 0; k < 20; k++) {
              *(memory + (2*j*20) + k + offset) = pattern;
            }
          }
          memory += Xbyte;
        }
        if (i == 0) {
          i++;
          offset = 20;
        }
        else {
          i = 0;
          offset = 0;
        }
      }
    }   
    TRACE_OUT
}




/*---------------------------------------------------------------------------*/
          /* function to reset all parameters and lpvi device */ 
/*---------------------------------------------------------------------------*/
clean_up()
{
  func_name = "clean_up";
  TRACE_IN
  
  /* start terminating all processes created by parent, this is necessary
   * when sundiag is terminating the test abnormally.
   */
  if (pidv > 0) {
    if (kill(pidv, SIGINT) == -1) {
       send_message(0, VERBOSE, "process %d is terminated: %s\n",
                     pidv, errmsg(errno));
    }
  }
  if (pidlpv[1] > 0) {
    if (kill(pidlpv[1], SIGINT) == -1) {
       send_message(0, VERBOSE, "process %d is terminated: %s\n",
                     pidlpv[1], errmsg(errno));
    }
  } 
  if (pidlpv[2] > 0) {
    if (kill(pidlpv[2], SIGINT) == -1) {  
       send_message(0, VERBOSE, "process %d is terminated: %s\n", 
                     pidlpv[2], errmsg(errno)); 
    }
  }
  if (!imgflg)
    close(imgfd);
  close(fdv);
  TRACE_OUT
}

/*---------------------------------------------------------------------------*/
	/* The following codes are copy from
        archytas:/usr/src.412/usr.lib/libpixrect/pr
   	and modified for SVR4ONLY
	*/
         
/*---------------------------------------------------------------------------*/
#ifdef SVR4

#define FD_COPY(p, q) bcopy((char *)(p), (char *)(q), sizeof(*(p)))

/*
 * Load the header from the specified stream.
 */
int
pr_load_header(input, rh)
	FILE *input;
	register struct rasterfile *rh;
{
	return input && rh &&
		fread((char *) rh, 1, sizeof *rh, input) == sizeof *rh &&
		rh->ras_magic == RAS_MAGIC 
		? 0 : PIX_ERR;
}

/*
 * Load the color map from the specified stream.
 */
int
pr_load_colormap(input, rh, user_colormap)
	FILE *input;
	register struct rasterfile *rh;
	colormap_t *user_colormap;
{
	register int len, error = PIX_ERR;
	register colormap_t *colormap;

	if (input == NULL || rh == 0)
		return error;

	if (colormap = user_colormap) {
		colormap_t local_colormap;

		len = colormap->length;

		/* 
		 * If type or length in colormap does not match rasterfile
		 * header, create a new colormap struct.
		 */
		if (rh->ras_maptype != colormap->type ||
			rh->ras_maplength != 
			len * (colormap->type == RMT_EQUAL_RGB ? 3 : 1)) {

			len = rh->ras_maplength;
			colormap = &local_colormap;

			colormap->map[0] = 0;
			if (len && !(colormap->map[0] = 
				(u_char *) malloc((unsigned) len)))
				return error;

			colormap->type = rh->ras_maptype;
			if (colormap->type == RMT_EQUAL_RGB) {
				len /= 3;
				colormap->map[1] = colormap->map[0] + len;
				colormap->map[2] = colormap->map[1] + len;
			}

			colormap->length = len;
		}

		/* read colormap data, if any */
		if (len == 0 || colormap->type == RMT_NONE ||
			fread((char *) colormap->map[0],
				1, len, input) == len && (
				colormap->type != RMT_EQUAL_RGB ||
				fread((char *) colormap->map[1], 
					1, len, input) == len &&
				fread((char *) colormap->map[2], 
					1, len, input) == len))
			error = 0;

		/* copy new colormap over user's */
		if (colormap == &local_colormap) 
			if (error) {
				if (colormap->map[0])
					(void) free((char *) colormap->map[0]);
			}
			else
				*user_colormap = *colormap;
	}
	else {
		/* user doesn't want colormap, discard it */

		len = rh->ras_maplength;
		while (--len >= 0 && getc(input) != EOF)
			/* nothing */ ;

		if (len < 0)
			error = 0;
	}

	return error;
}

/*
 * Load pixrect image from the specified header and stream.
 */
Pixrect *
pr_load_image(input, rh, colormap)
	FILE *input;
	register struct rasterfile *rh;
	colormap_t *colormap;
{
	Pixrect *pr = 0;
	register char *image;
	register int imagesize;
	Pixrect *mem32pr, *image24to32();

	if (input == NULL || rh == 0)
		return 0;

	imagesize = 
		mpr_linebytes(rh->ras_width, rh->ras_depth) * rh->ras_height;

	if (!(image = (char *)malloc((unsigned) imagesize)))
		return pr;

	if (!(pr = mem_point(rh->ras_width, rh->ras_height, 
		rh->ras_depth, (short *) image))) {
		(void) free(image);
		return pr;
	}

	mpr_d(pr)->md_primary = 1;


	switch (rh->ras_type) {
	case RT_OLD:
	case RT_STANDARD: 
		if (fread(image, 1, imagesize, input) == imagesize &&
		    rh->ras_depth != 24)
			return pr;
		if ((mem32pr = image24to32(rh, image)) != NULL) {
		    (void) pr_destroy(pr);
		    return mem32pr;
		}
		break;
	    
	case RT_BYTE_ENCODED: 
		if (read_encoded(input, rh->ras_length, 
			(u_char *) image, imagesize) == 0 &&
			rh->ras_depth != 24)
			return pr;
		if ((mem32pr = image24to32(rh, image)) != NULL) {
		    (void) pr_destroy(pr);
		    return mem32pr;
		}
		break;

	default:
		if (read_filter(input, rh, colormap, 
			(u_char *) image, imagesize) == 0 &&
			rh->ras_depth != 24)
			return pr;
		if ((mem32pr = image24to32(rh, image)) != NULL) {
		    (void) pr_destroy(pr);
		    return mem32pr;
		}
		break;
	}

	(void) pr_destroy(pr);

	return 0;
}

/*
 * Load pixrect image from the specified stream, header and colormap.
 * Don't filter nonstandard types.
 */
Pixrect *
pr_load_std_image(input, rh, colormap)
	FILE *input;
	register struct rasterfile *rh;
	register colormap_t *colormap;
{
	switch (rh->ras_type) {
	case RT_OLD:
	case RT_STANDARD:
	case RT_BYTE_ENCODED:
		return pr_load_image(input, rh, colormap);
	}

	return 0;
}

/*
 * Encode/decode functions for RT_BYTE_ENCODED images:
 *
 * The "run-length encoding" is of the form
 *
 *	<byte><byte>...<ESC><0>...<byte><ESC><count><byte>...
 *
 * where the counts are in the range 0..255 and the actual number of
 * instances of <byte> is <count>+1 (i.e. actual is 1..256). One- or
 * two-character sequences are left unencoded; three-or-more character
 * sequences are encoded as <ESC><count><byte>.  <ESC> is the character
 * code 128.  Each single <ESC> in the input data stream is encoded as
 * <ESC><0>, because the <count> in this scheme can never be 0 (actual
 * count can never be 1).  <ESC><ESC> is encoded as <ESC><1><ESC>. 
 *
 * This algorithm will fail (make the "compressed" data bigger than the
 * original data) only if the input stream contains an excessive number of
 * one- and two-character sequences of the <ESC> character.  
 */

#define ESCAPE		128

static int
dump_encoded(pr, out)
	register Pixrect *pr;
	register FILE *out;
{
	register u_char *in, c;
	register int incount;
	register int repeat;	/* repeat count - 1 */
	register int outcount;

	in = (u_char *) mpr_d(pr)->md_image;
	incount = mpr_prlinebytes(pr) * pr->pr_size.y;

	if (--incount < 0)
		return 0;

	c = *in++;
	outcount = 0;
	repeat = 0;

	/* if output file is null, just count output bytes */
	if (out == NULL) {
		while (1) {
			while (--incount >= 0 &&
				c == *in && repeat < 255) {
				repeat++;
				in++;
			}

			if (incount < 0)
				break;

			if (repeat < 2) {
				repeat++;
				outcount += repeat;
				if (c == ESCAPE)
					outcount++;
			}
			else 
				outcount += 3;

			repeat = 0;
			c = *in++;
		}
		if (repeat < 2) {
			repeat++;
			outcount += repeat;
			if (c == ESCAPE)
				outcount++;
		}
		else 
			outcount += 3;
	}
	/* output is non-null, write file */
	else {
		while (1) {
			while (--incount >= 0 &&
				c == *in && repeat < 255) {
				repeat++;
				in++;
			}

			if (incount < 0)
				break;

			if (repeat < 2) {
				if (c == ESCAPE) {
					putc(c, out);
					if (repeat) {
						putc(repeat, out);
						outcount += 2;
						repeat = 0;
					}
					else {
						c = 0;
						outcount++;
					}
				}
				do {
					putc(c, out);
					outcount++;
				} while (--repeat != -1);
			}
			else {
				putc(ESCAPE, out);
				putc(repeat, out);
				putc(c, out);
				outcount += 3;
			}

			repeat = 0;
			c = *in++;
		}
		if (repeat < 2) {
			if (c == ESCAPE) {
				putc(c, out);
				if (repeat) {
					putc(repeat, out);
					outcount += 2;
					repeat = 0;
				}
				else {
					c = 0;
					outcount++;
				}
			}
			do {
				putc(c, out);
				outcount++;
			} while (--repeat != -1);
		}
		else {
			putc(ESCAPE, out);
			putc(repeat, out);
			putc(c, out);
			outcount += 3;
		}
	}

	return outcount;
}

static int
read_encoded(in, incount, out, outcount)
	register FILE *in;
	register int incount;
	register u_char *out;
	register int outcount;
{
	register u_char c;
	register int repeat;

	while (1) {
		while (--incount >= 0 &&
			--outcount >= 0 && (c = getc(in)) != ESCAPE)
			*out++ = c;

		if (outcount < 0 || --incount < 0)
			break;

		if ((repeat = getc(in)) == 0)
			*out++ = c;
		else {
			if ((outcount -= repeat) < 0 || --incount < 0)
				break;

			c = getc(in);
			do {
				*out++ = c;
			} while (--repeat != -1);
		}
	}

	if (outcount < 0)
		incount--;
	else if (incount < -1)
		outcount--;

	if ((incount += 2) > 0)
		return incount;

	return -(++outcount);
}


/*
 * Raster file filter functions.
 */

#include <errno.h>
#include <setjmp.h>

#include <sys/signal.h>

#include <sys/time.h>
#include <sys/resource.h>
#include <sys/wait.h>

#define	PINFD		0	/* input side of pipe */
#define	POUTFD		1	/* output side of pipe */
#define	PIPSIZ		4096	/* size of a pipe (yuck) */

#ifdef SIG_ERR			/* yuck again */
#define	SV_HANDLER_TYPE	void
#else
#define	SV_HANDLER_TYPE	int
#endif

/* SIGPIPE catcher */
static caddr_t sigpipe_env;

static SV_HANDLER_TYPE
sigpipe_catch()
{
	if (sigpipe_env)
		;
}

static struct sigaction sigpipe_vec = {
	0,sigpipe_catch, 0, 0
};

/*
 * Write specified pixrect through filter then onto specified output.
 * Returns 0 or PIX_ERR.
 */
static int
dump_filtered(pr, out, rh, colormap, type)
	Pixrect *pr;
	FILE *out;
	struct rasterfile *rh;
	colormap_t *colormap;
	int type;
{
	int fds[2];
	FILE *filter = 0;
	int child = -1, pid;
	jmp_buf env;
	struct sigaction oldpipevec;
	int status;
	int oldmask =0;
	register int result = PIX_ERR;

	/* flush output file, create pipe */
	if (fflush(out) || pipe(fds) < 0)
		return result;

	/* create filter stream, start filter */
	if ((filter = fdopen(fds[POUTFD], "w")) != NULL)
		child = fork_filter(type, fds[PINFD], fileno(out));

	/* close unused pipe end */
	(void) close(fds[PINFD]);

	sigpipe_env = 0;

	(void) sigaction(SIGPIPE, &oldpipevec, (struct sigaction *) 0);

	if (filter)
		result |= fclose(filter);
	else
		(void) close(fds[POUTFD]);

	if (child > 0) {
		/* wait for child to exit, check status */
		while ((pid = wait(&status)) >= 0) 
			if (pid == child) {
				result |= status;
				break;
			}

		/* restore signals */
		(void) sigprocmask(oldmask);
	}

	return result ? PIX_ERR : 0;
}

/*
 * Load pixrect image from the specified stream, header and colormap.
 * If the image must be filtered, the header and colormap will be modified.
 * Returns 0 if successful.
 */
static int
read_filter(in, rh, colormap, out, outcount)
	FILE *in;
	register struct rasterfile *rh;
	colormap_t *colormap;
	u_char *out;
	int outcount;
{
	struct {
		int state;	/* filter state */
#define	SINIT		-1	/* not started */
#define	SHEADER		0	/* writing/reading rasterfile header */
#define	SCOLORMAP	1	/* writing/reading colormap data */
#define	SIMAGE		2	/* writing/reading image data */
#define	SDONE		3	/* finished */

		int fd;		/* file descriptor */
		fd_set mask;	/* select() bit mask for fd */
		fd_set ready;	/* working copy of mask */
		char *p;	/* write/read pointer */
		int count;	/* write/read count */
		char *colormap;	/* colormap data array */
	} w, r;

	int incount;		/* image bytes left to be written to filter */
	register int n;		/* write/read result */
	int oldmask =0;		/* saved signal mask */
	int child = -1, pid;	/* filter pid, wait() result */
	jmp_buf env;		/* SIGPIPE catching environment */
	struct sigaction oldpipevec; /* saved SIGPIPE handler */
	int	status;

	struct rasterfile newrh; /* header read from filter */
	char buf[PIPSIZ];	/* buffer for reading input stream */

	static struct timeval	/* select() timeout value (100ms) */
		timeout = { 0, 100000 };
	struct timeval timeval;	/* working copy of timeout */
	int fdwidth = getdtablesize();


	/* initialize state variables for error recovery */
	w.state = SINIT;
	w.fd = -1;
	w.colormap = 0;
	w.count = 0;
	FD_ZERO(&w.mask);

	r.state = SINIT;
	r.fd = -1;
	r.count = 0;
	r.colormap = 0;
	FD_ZERO(&r.mask);

	/* get input byte count */
	incount = rh->ras_length;

	/* copy colormap data to byte array if necessary */
	if (colormap && 
		rh->ras_maptype != RMT_NONE && rh->ras_maplength > 0) {
		if (!(w.colormap = (char *)malloc((unsigned) rh->ras_maplength)))
			goto error;

		convert_colormap(colormap, w.colormap, 
			(struct rasterfile *) 0);
	}

	/* set up pipes and filter */
	{
		int fds[2][2];

		/* create pipe for writing to filter */
		if (pipe(fds[0]) < 0)
			goto error;

		w.fd = fds[0][POUTFD];
		FD_SET(w.fd, &w.mask);

		/* 
		 * create pipe for reading from filter,
		 * make sure pipe fds aren't too large,
		 * make pipe ends non-blocking,
		 * start filter process
		 */
		fds[1][POUTFD] = -1;
		if (pipe(fds[1]) >= 0) {
			r.fd = fds[1][PINFD];
			FD_SET(r.fd, &r.mask);
				child = fork_filter(rh->ras_type, 
					fds[0][PINFD], fds[1][POUTFD]);
		}

		/* close unused pipe ends */
		(void) close(fds[0][PINFD]);
		(void) close(fds[1][POUTFD]);

		/* quit if fork failed */
		if (child < 0)
			goto error;

		/* block signals in parent */
		oldmask =sighold(SIGINT);
/*
                oldmask = sigblock(sigmask(SIGINT) | sigmask(SIGQUIT));
*/

		sigpipe_env = (caddr_t) env;
		(void) sigaction(SIGPIPE, &sigpipe_vec, &oldpipevec);
	}

	/*
	 * The big loop.  Whenever possible write to filter, then read
	 * from it.  If it's not ready for either see if it exited.
	 */
	while (1) {
		extern int errno;

		FD_COPY(&w.mask, &w.ready);
		FD_COPY(&r.mask, &r.ready);
		timeval = timeout;

		switch (select(fdwidth,
			&r.ready, &w.ready, (fd_set *) NULL, &timeval)) {
		case -1:
			if (errno != EINTR)
				goto error;
			/* fall through */
		case 0:
			/* 
			 * select was interrupted or timed out; see if
			 * filter has exited
			 */
			while (pid = wait(&status) !=0) 
				if (pid < 0 || pid == child)
					goto error;
			break;
		}

		if (FD_ISSET(w.fd, &w.ready)) {
			if (w.count == 0)
				switch (++w.state) {
				case SHEADER:
					w.p = (char *) rh;
					w.count = sizeof *rh;
					break;
				case SCOLORMAP:
					if (w.p = w.colormap) {
						w.count = rh->ras_maplength;
						break;
					}
					w.state++;
					/* fall through */
				case SIMAGE:
					w.state++;
					/* fall through */
				case SDONE:
					/*
					 * If we wrote the whole image,
					 * clear mask so we won't bother 
					 * executing this code any more.
					 */
					if ((w.count = incount) == 0) {
						FD_ZERO(&w.mask);
						continue;
					}

					w.state--;
					w.p = buf;
					if (w.count > sizeof buf)
						w.count = sizeof buf;

					/*
					 * Buffer is empty, read something
					 * from the input stream.
					 */
					if (fread(buf, 1, w.count, in) !=
						w.count)
						goto error;

					incount -= w.count;
					break;
				}

			if ((n = write(w.fd, w.p, w.count)) < 0)
				if (errno != EWOULDBLOCK)
					goto error;
				else
					n = 0;

			w.count -= n;
			w.p += n;
		}

		if (FD_ISSET(r.fd, &r.ready)) {
			if (r.count == 0)
				switch (++r.state) {
				case SHEADER:
					r.p = (char *) &newrh;
					r.count = sizeof newrh;
					break;
				case SCOLORMAP:
					if (newrh.ras_maptype != RMT_NONE &&
						(r.count = 
						newrh.ras_maplength) > 0) {
						if (!(r.colormap = (char *)malloc(
							(unsigned) r.count)))
							goto error;

						r.p = r.colormap;
						break;
					}
					r.state++;
					/* fall through */
				case SIMAGE:
					r.p = (char *) out;
					r.count = outcount;
					break;
				case SDONE:
					goto done;
				}

			if ((n = read(r.fd, r.p, r.count)) < 0)
				if (errno != EWOULDBLOCK)
					goto error;
				else
					n = 0;

			r.count -= n;
			r.p += n;
		}
	}

	/*
	 * Successful completion -- copy rasterfile header and
	 * colormap struct over user's.
	 */

done:
	*rh = newrh;
	if (colormap) {
		convert_colormap(colormap, r.colormap, rh);
		r.colormap = 0;
	}

	/* error cleanup */
error:
	if (w.colormap)
		(void) free(w.colormap);

	if (r.colormap)
		(void) free(r.colormap);

	if (w.fd)
		(void) close(w.fd);

	if (r.fd)
		(void) close(r.fd);

	if (child >= 0) {
		/* restore SIGPIPE handler */
		sigpipe_env = 0;
		(void) sigaction(SIGPIPE, &oldpipevec, 
			(struct sigaction *) 0);

		/* force filter to exit */
		if (r.state != SDONE) {
			(void) kill(child, SIGTERM);
			(void) kill(child, SIGKILL);
		}

		/* reap it */
		while ((pid = wait(&status)) >= 0 && pid != child)
			/* nothing */ ;
		(void) sigprocmask(oldmask);
	}

	return r.state != SDONE;
}

/* Fork a rasterfile filter with given standard input and output. */
static
fork_filter(type, infd, outfd)
int type, infd, outfd;
{
	char fullname[64], *basename = 0;
	int maxfd, fd;
	int child, pid, status;

	maxfd = getdtablesize();

	if ((child = vfork()) == 0) {
		/* child, set up standard in/out/error */
		if (dup2(infd, 0) >= 0 && 
			dup2(outfd, 1) >= 0 &&
			dup2(fileno(stderr), 2)) {

			/* close unneeded file descriptors */
			for (fd = 3; fd < maxfd; fd++)
				(void) close(fd);

			/* try to exec filter using user's path */
			(void) execlp(basename, basename, (char *) 0);

			/* now try standard directory */
			(void) execlp(fullname, fullname, (char *) 0);
		}
		_exit(127);
	}

	/* check for stillborn child */
	if (child > 0) 
		while (pid = wait(&status)) 
			if (pid < 0 || pid == child) {
				child = -1;
				break;
			}

	return child;
}

/*
 * Convert data in colormap struct to or from byte array.
 * rh = null:     copy data from struct to array
 *      non-null: load struct with pointers into array
 */
static int
convert_colormap(colormap, buf, rh)
	register colormap_t *colormap;
	register char *buf;
	register struct rasterfile *rh;
{
	register int len;

	if (rh == 0) {
		len = colormap->length;

		switch (colormap->type) {
		case RMT_NONE:
			break;

		case RMT_EQUAL_RGB:
			bcopy((char *) colormap->map[0], buf, len);
			buf += len;
			bcopy((char *) colormap->map[1], buf, len);
			buf += len;
			bcopy((char *) colormap->map[2], buf, len);
			break;

		case RMT_RAW:
		default:
			bcopy((char *) colormap->map[0], buf, len);
			break;
		}
	}
	else {
		switch (colormap->type = rh->ras_maptype) {
		case RMT_NONE:
			len = 0;
			break;

		case RMT_EQUAL_RGB:
			len = rh->ras_maplength / 3;
			colormap->map[0] = (u_char *) buf;
			buf += len;
			colormap->map[1] = (u_char *) buf;
			buf += len;
			colormap->map[2] = (u_char *) buf;
			break;

		case RMT_RAW:
		default:
			len = rh->ras_maplength;
			colormap->map[0] = (u_char *) buf;
			break;
		}
		colormap->length = len;
	}
}

/* convert 24-bit images to 32-bit */
static Pixrect        *
image24to32 (rh, image)
    struct rasterfile *rh;
    unsigned char  *image;
{
    Pixrect        *mem32pr;
    int             byte_perline;
    register union fbunit *mem32im;
    register union fbunit *save_im;
    register unsigned char *in_image;
    register int    i,
                    lines;

    /*
     * Use the least effort but inefficient method to convert the pixrect.
     * First we create a 32-bit memory pixrect, then assign each pixel into
     * the image area.  We could have do everything on a per-scanline basis
     * to conserve memory or, better off, use mmap to access the source
     * image.
     */
    mem32pr = mem_create (rh->ras_width, rh->ras_height,
			  32);
    if (mem32pr == NULL)
	return (Pixrect *) NULL;
    save_im = mem32im = (union fbunit *)
	mpr_d (mem32pr)->md_image;
    in_image = image;
    lines = (int) rh->ras_height;
    byte_perline = mpr_linebytes (rh->ras_width,
				  rh->ras_depth);
    while (--lines >= 0) {
	for (i = 0; i < rh->ras_width; i++, mem32im++) {
	    mem32im->channel.B = *in_image++;
	    mem32im->channel.G = *in_image++;
	    mem32im->channel.R = *in_image++;
	}
	save_im += mpr_d (mem32pr)->md_linebytes /
	    sizeof (union fbunit);
	image += byte_perline;
	in_image = image;
	mem32im = save_im;
    }
    return mem32pr;
}

/*
 * memory pixrects
 */
 
struct pixrectops mem_ops;

/*
 * Create a memory pixrect, allocate space, and clear it.
 */
Pixrect *
mem_create(w, h, depth)
        int w, h, depth;
{
        register Pixrect *pr;
        register struct mpr_data *md;
 
        if ((pr = mem_point(w, h, depth, (short *) 0)) == 0)
                return pr;
 
        md = mpr_d(pr);
 
        /*
         * If compiled for a 32-bit machine, pad linebytes to
         * a multiple of 4 bytes.
         */
#ifndef mc68010
        if (md->md_linebytes & 2 && md->md_linebytes > 2)
                md->md_linebytes += 2;
#endif mc68010
 
        if (!(md->md_image =
                (short *) malloc((unsigned) (h *=md->md_linebytes)))) {                (void) pr_destroy(pr);
                return 0;
        }
 
        bzero((char *) md->md_image, h);
        md->md_primary = 1;
 
        return pr;
}


Pixrect *
mem_point(w, h, depth, image)
        int w, h, depth;
        short *image;
{
        register Pixrect *pr;
        register struct mpr_data *md;
 
        if (!(pr = (Pixrect *)
                malloc(sizeof (Pixrect) + sizeof(struct mpr_data))))
                return pr;
 
        md = (struct mpr_data *) ((caddr_t) pr + sizeof (Pixrect));
 
        pr->pr_ops = &mem_ops;
        pr->pr_size.x = w;
        pr->pr_size.y = h;
        pr->pr_depth = depth;
        pr->pr_data = (caddr_t) md;
 
        md->md_linebytes = mpr_linebytes(w, depth);
        md->md_offset.x = 0;
        md->md_offset.y = 0;
        md->md_primary = 0;
        md->md_flags = 0;
        md->md_image = image;
 
        return pr;
}

/* memory pixrect specific functions */
 
mem_rop(dpr, dx, dy, w, h, op, spr, sx, sy)
        Pixrect *dpr, *spr;
        int dx, dy, w, h, op, sx, sy;
        { return 0; }
#endif SVR4
