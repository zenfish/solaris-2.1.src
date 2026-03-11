#ifndef lint
static  char sccsid[] = "@(#)rawtest.c 1.28 92/05/26 Copyright Sun Micro";
#endif

/*
 * Copyright (c) 1989 by Sun Microsystems, Inc.
 */

#include <stdio.h>
#include <errno.h>
#ifndef	 SVR4
#include <fstab.h>
#endif
#include <sys/types.h>
#include <sys/file.h>
#ifdef   SVR4
#include <sys/dkio.h>
#include <sys/mntent.h>
#include <sys/mnttab.h>
#include <sys/fcntl.h>
#else
#include <sun/dkio.h>
#include <mntent.h>
#endif
#include "sdrtns.h"				/* sundiag standard header file */
#include "rawtest.h"				/* fdtest defines */
#include "rawtest_msg.h"			/* messages header file */

#include "../../../lib/include/libonline.h"     /* online library include */

double  drand48();
long 	limit, offset, baseblk, nblk ;
int	loop, stus = 0 ,chkin = 0 ;
 /*
  * This progam writes random data on the raw device, and then reads and
  * compares them. If any error occurs, the process logs them and stops. 
  */
main(argc, argv)
    int argc;
    char *argv[];
{
   	versionid = "1.28";	/* SCCS version id */
	device_name = device_diskname;
	device = device_file;
	srand48(getpid());
	test_init(argc, argv, process_rawdisk_args, routine_usage, test_usage_msg);
	send_message(0,VERBOSE,"device_name=%s",device_name);
	if ( init_db() < 0 )
            send_message(-1, ERROR, "fail initialize shared memory");
	dev_test();
	test_end();
}

process_rawdisk_args(argv, arrcount)
char    *argv[];
int     arrcount;
{
	if (strncmp(argv[arrcount],"D=", 2) == 0)   /* sundiag */
	{
	    strncpy(device_name, &argv[arrcount][2], 20);  
	}
	else if (strncmp(argv[arrcount],"W", 1) == 0)	
	    /* get R/W test type */ 
	    ok_to_write = 1;
	else if (strncmp(argv[arrcount],"P=", 2) == 0)
	{
	    partition = argv[arrcount][2] ;
#           ifdef SVR4
	    if ( partition >= 'a' && partition <= 'h' )
		partition -= ( 'a' - '0' ) ;
#	    endif
	}
	else if (strncmp(argv[arrcount],"S=", 2) == 0)   /* sundiag */
	{
	    /* get user specified test size in MB */
	    spec_size = atoi(&argv[arrcount][2]); 
	}
	else
	    return (FALSE);
	return (TRUE);
}

routine_usage()
{
    (void) send_message(0, CONSOLE, routine_msg);
}

/* dev_test() -
 * Begin the actual test.
 */
dev_test()
{
	
#	ifdef SVR4
	if ( strncmp(device_name,"disket",6) == 0 )
	    sprintf(device,"/dev/r%s", device_name);
	else
	    sprintf(device,"/dev/rdsk/%ss%c", device_name,partition);
#	else
	if ( strncmp(device_name,"fd",2) == 0 ) /* fix bug#1079933 Hai 1/31/92 */
	    partition = ( partition > 'c' ? 'c' : partition);
	sprintf(device,"/dev/r%s%c", device_name,partition);
#	endif

	send_message(0, VERBOSE, start_test_msg, "disk", device);
	if ( ok_to_write )
	{	/* First check if device is unmounted */
		if ( check_mtab(device_name,partition) )
		{	/* Mounted filesystem on device ! */
			send_message(-MOUNTED_ERROR, ERROR, mnt_err_msg);
		}
		do_nblock_io(O_RDWR);
	}
	else
	{
		/*send_message(0, VERBOSE, read_end_msg);*/
		do_nblock_io(O_RDONLY);
		send_message(0, VERBOSE, test_pass_msg);
	}
}

/*
 * do_nblock_io(mode) -
 * buffer size is NBLOCKS*BLOCKSIZE, loops writing NBLOCKS blocks at a time.
 * O_RDWR mode -> fill buffer with pattern, seek and write buffer.
 * O_RDONLY mode -> seek and read buffer, check pattern.
 * End loop after you have written/read as many buffers as possible
 * that are <= nblks, or you have reached eof.
 */
static	int	do_nblock_io(mode)
    int mode;
{
#	ifdef SVR4
	struct dk_allmap map ;		/* disk info */
	struct dk_map *pt = map.dka_map ;
#	else
	struct dk_map map;		/* disk info */
#	endif

	which_io = "Big";
	open_dev(mode);

	getmajmin(device,&maj,&min);
#	ifdef SVR4
	if (ioctl(diskfd, DKIOCGAPART, pt) == -1) 
	    send_message(-IOCTL_ERROR, ERROR, ioctl_err_msg,
			device, errmsg(errno));
	pt += (min % NDKMAP) ;
	if ( spec_size > 0 ) /* user specify size */
	{
	    nblks = spec_size*2048 ;
	    if ( nblks > pt->dkl_nblk ) nblks = pt->dkl_nblk ;
	}
	else	/* otherwise use the whole partition as size */
	    nblks = pt->dkl_nblk ;
#	else
	if (ioctl(diskfd, DKIOCGPART, &map) == -1) 
	    send_message(-IOCTL_ERROR, ERROR, ioctl_err_msg,
			device, errmsg(errno));
	if ( spec_size > 0 ) /* user specified size(in MB) */
	{
	    nblks = spec_size*2048 ;
	    if ( nblks > map.dkl_nblk ) nblks = map.dkl_nblk ;
	}
	else
	    nblks = map.dkl_nblk ;
#	endif

	if (quick_test && nblks > 500)
		nblks = NBLOCKS;
	send_message(0,VERBOSE,"Testing %d of blocks",nblks);
	backup_buf = (u_char *)valloc(NBLOCKS*BLOCKSIZE);
	dev_buf = (u_char *)valloc(NBLOCKS*BLOCKSIZE);

	blk_base(device,min % NDKMAP,&baseblk,&nblk);

	/* get an random offset */
	send_message(0,VERBOSE,"rand=%f",drand48());
	offset = (nblk-nblks)*drand48();
	send_message(0,VERBOSE,"size=%d,nblks=%d,offset=%d",nblk,nblks,offset);

	blkno = baseblk + offset ;
	limit = blkno + nblks ;
	for (; blkno <= (limit - NBLOCKS); blkno += NBLOCKS) 
	{
		switch (mode) {
		case O_RDWR:
			loop = 0 ;
			do 
			{
			    enter_critical();
			    stus=blk_chkin(2,maj,min/8,blkno,blkno+NBLOCKS);
			    chkin = 1 ;
			    exit_critical();
			    if ( stus < 0 ) 
			    {
				loop++;
				/* increase timeout to fix bug#1081062(Hai)*/
				if ( loop > 100 )
				    send_message(-WRITE_ERROR,ERROR,"TIME OUT!");
				sleep(4) ;
			    }
			}
			while ( stus < 0 ) ;
			backup_data();
			pattern = (blkno << 4) + 1;
			(void)lfill(pattern);
			write_data();
		case O_RDONLY:
			read_data();
		    	break;
		}
		if ( ok_to_write )
		{
		    compare_data(pattern);
		    restore_data();
		    enter_critical();
		    blk_chkout(2,maj,min/8,blkno,blkno+NBLOCKS) ;
		    chkin = 0 ;
		    exit_critical();
		}
	}
	close_dev();
	return(0);
}

/*
 * open_dev(mode) - open the device as per mode: O_RDONLY, O_WRONLY,
 * or whatever, return file descriptor, return -1 if open failed, 0 if OK
 */
static	int	open_dev(mode)
    int mode;
{
    if ((diskfd = open(device, mode, 0666)) < 0)
        send_message(-OPEN_ERROR, ERROR, open_err_msg,device);
}

/*
 * close_dev() - close file descriptor for the
 * device. Return -1 if close failed, 0 if OK
 */
close_dev()
{
    if ((close(diskfd)) < 0) {
        send_message(0, ERROR, close_err_msg, "device");
        if (!run_on_error)
            exit(CLOSE_ERROR);
	return(-1);
    }
    return(0);
}
 
/*
 * backup_data() - write
 * data->buf of NBLOCKS*BLOCKSIZE to file descriptor for device.
 * return 0 if no error, exit if write failed.
 */
static	int	backup_data()
{
	int cc;
	get_filepos();
	if ((cc = read(diskfd, backup_buf, NBLOCKS*BLOCKSIZE)) != NBLOCKS*BLOCKSIZE) {
		if (cc == -1) {
			send_message(-READ_ERROR, ERROR, read_fail_msg,
			 which_io, blkno, blkno+126, errmsg(errno));
		 }else
			send_message(-READ_ERROR, ERROR, end_media_read_fail_msg,
			which_io, cc, blkno);
	}
	reset_filepos();
	return(0);
}      
 
/*
 * write_data() - write
 * data->buf of NBLOCKS*BLOCKSIZE to file descriptor for device.
 * return 0 if no error, exit if write failed.
 */
static	int	write_data()
{
    int cc;
    need_to_restore = 1;
    if ((cc = write(diskfd, dev_buf, NBLOCKS*BLOCKSIZE)) != NBLOCKS*BLOCKSIZE) {
	if (cc == -1) {
                send_message(-WRITE_ERROR, ERROR, write_fail_msg,
                 which_io, blkno, blkno+126, errmsg(errno));
         }else
		send_message(-WRITE_ERROR, ERROR, end_media_write_fail_msg,
		which_io, cc, blkno);
    }
    reset_filepos();
    return(0);
}      

/*
 * restore_data() - write
 * data->buf of NBLOCKS*BLOCKSIZE to file descriptor for device.
 * return 0 if no error, exit if write failed.
 */
static	int	restore_data()
{
    int cc;
    reset_filepos();
    need_to_restore = 0;
    if ((cc = write(diskfd, backup_buf, NBLOCKS*BLOCKSIZE)) != NBLOCKS*BLOCKSIZE){
	if (cc == -1) {
                send_message(-WRITE_ERROR, ERROR, write_fail_msg,
                 which_io, blkno, blkno+126, errmsg(errno));
         }else
		send_message(-WRITE_ERROR, ERROR, end_media_write_fail_msg,
		which_io, cc, blkno);
    }
    return(0);
}      
 
 
/*
 * read_data() - read
 * data->buf of NBLOCKS*BLOCKSIZE to file descriptor for device.
 * return 0 if no error, exit if read failed.
 */
static	int	read_data()
{
    int cc;
 
    if ((cc = read(diskfd, dev_buf, NBLOCKS*BLOCKSIZE)) != NBLOCKS*BLOCKSIZE) {
	if (cc == -1) {
                send_message(-READ_ERROR, ERROR, read_fail_msg,
                 which_io, blkno, blkno+126, errmsg(errno));
         }else
		send_message(-READ_ERROR, ERROR, end_media_read_fail_msg,
		which_io, cc, blkno);
    }
    return(0);
}

/*
 * compare_data(pattern) - compare
 * data->buf of NBLOCKS*BLOCKSIZE to pattern. If an error_offset is returned,
 * find the first error_byte, and record the info into an error message.
 * return 0 if no error, exit if compare failed.
 */
static	int	compare_data(pattern)
    u_long pattern;
{
    u_long error_offset;
 
    if ((error_offset = lcheck(pattern))) {
        send_message(-CHECK_ERROR, ERROR, check_err_msg, which_io, 
        "device", blkno+1, error_offset);
    }
    return(0);
}

/*
 * lfill : fills "count" bytes of memory, starting at "add" with "pattern"
 * ,32-bit (u_long) word at a time. The residue(after divided by
 * sizeof(u_long)) will not be filled.
 *
 * This function always return -1.
 */
static int lfill(pattern)
register u_long pattern;
{
    register u_char *add = dev_buf; 
    register u_long count = NBLOCKS*BLOCKSIZE;

    count /= sizeof(u_long);            /* to be sure */

    while (count-- != 0)
        *add++ = pattern;
}

/*
 * lcheck : compares "pattern", one 32-bit(u_long) word at a time, to the
 * contents of memory starting at "add" and extending for "count" bytes.
 *
 * return : the size of the buffer, in the unit of 32-bit(u_long), less the
 * offset from starting address to the first location that does not compare.
 * 0 if everything compares.
 *
 * note : the residue(after divided by sizeof(u_long)) won't be checked.
 */
static u_long lcheck(pattern)
register u_long pattern;
{
    register u_char *add = dev_buf; 
    register u_long count = NBLOCKS*BLOCKSIZE;
    register int i;
 
    count /= sizeof(u_long);            /* to be sure */
 
    for (i = 0; i < count; i++) {
        if (*add++ != pattern)
            return (i * sizeof(u_long));
    }
    return (0);                                /* everything compares */
}

check_mtab(name,p)
char	*name, p;
{
  	FILE	*mtabp;
	char	buf[50] ;
# 	ifdef SVR4
  	struct mnttab mnt;
  	int	maj,min,mtabmaj,mtabmin ;

  	sync();
	mtabsem_p();
  	mtabp = fopen(MNTTAB, "r");
	sprintf(buf,"/dev/dsk/%ss%c",name,p);
	getmajmin(buf,&maj,&min);
  	while ((getmntent(mtabp,&mnt)) != -1) 
	{
    	    if (!strcmp(mnt.mnt_fstype, MNTTYPE_UFS)) 
	    {
		/* 4.2 file system only */
		getmajmin(mnt.mnt_special,&mtabmaj,&mtabmin);
		if ( maj == mtabmaj && (min/8) == (mtabmin/8) ) {
		    mtabsem_v();
	      	    return(1);
		}
    	    }
  	}
# 	else
  	struct mntent	*mnt;
  	int length;

  	sync();
	mtabsem_p();
  	mtabp = setmntent(MOUNTED, "r");

	sprintf(buf,"%s%c",name,p);
  	length = strlen(buf);
  	while ((mnt = getmntent(mtabp)) != NULL) 
	{
    	    if (!strcmp(mnt->mnt_type, MNTTYPE_42)) 
	    {	
		/* 4.2 file system only */
      		if (!strncmp(mnt->mnt_fsname+5, buf, length))  {
		    /* the right drive */
		    mtabsem_v();
	  	    return(1);
		}
    	    }
  	}
# 	endif 
	mtabsem_v();
  	return(0);		/* not found! */
}

/*
 * get_filepos() -
 * get current file position.
 */
get_filepos()
{
#	ifdef SVR4
	filepos = lseek(diskfd, 0L,SEEK_CUR); /* get current file pos */
#	else
	filepos = lseek(diskfd, 0L,L_INCR); /* get current file pos */
#	endif SVR4
}

/*
 * reset_filepos() -
 * reset file position to filepos.
 */
reset_filepos()
{
#	ifdef SVR4
	lseek(diskfd, filepos, SEEK_SET); /* reset filepos */
#	else
	lseek(diskfd, filepos, L_SET);	/* reset filepos */
#	endif SVR4
}

/*
 * clean_up() -
 * Do some important chores before exitting.
 */
clean_up()
{
	if ( need_to_restore )
		restore_data();
	if ( backup_buf )
		free(backup_buf);
	if ( dev_buf )
		free(dev_buf);
	if ( chkin ) blk_chkout(2,maj,min/8,blkno,blkno+NBLOCKS) ;
}
